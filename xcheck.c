#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <errno.h>
#include "include/fs.h"

// Global variables
char *fs_image = NULL;
struct superblock *sb = NULL;
struct dinode *inodes = NULL;
uint *bitmap = NULL;
int repair_mode = 0;
size_t image_size = 0;

// Function prototypes
void usage_error(void);
void error_exit(const char *msg);
void check_bad_inode(void);
void check_bad_addresses(void);
void check_root_directory(void);
void check_directory_format(void);
void check_bitmap_consistency(void);
void check_duplicate_addresses(void);
void check_inode_references(void);
void check_reference_counts(void);
void check_directory_links(void);
void check_parent_directory_mismatch(void);
void check_directory_tree_integrity(void);
void repair_lost_inodes(void);
int is_valid_block(uint block);
int is_inode_in_use(uint inum);
int get_inode_type(uint inum);
uint get_inode_size(uint inum);
uint get_inode_nlink(uint inum);
uint* get_inode_addrs(uint inum);
int is_bitmap_marked(uint block);
void mark_bitmap(uint block);
void unmark_bitmap(uint block);
int find_lost_found_dir(void);
void add_to_lost_found(uint inum);
void traverse_directory(uint inum, int *visited, int *parent_links);
int get_block_from_inode(uint inum, int block_index);
void check_indirect_block(uint indirect_block, int *used_blocks, int *duplicate_blocks);

int main(int argc, char *argv[]) {
    int fd;
    struct stat st;
    
    // Parse command line arguments
    if (argc < 2) {
        usage_error();
    }
    
    if (strcmp(argv[1], "-r") == 0) {
        repair_mode = 1;
        if (argc < 3) {
            usage_error();
        }
        argv[1] = argv[2];
    }
    
    // Open and map the filesystem image
    fd = open(argv[1], repair_mode ? O_RDWR : O_RDONLY);
    if (fd < 0) {
        error_exit("image not found.");
    }
    
    if (fstat(fd, &st) < 0) {
        close(fd);
        error_exit("image not found.");
    }
    
    image_size = st.st_size;
    fs_image = mmap(NULL, image_size, 
                   repair_mode ? PROT_READ | PROT_WRITE : PROT_READ, 
                   MAP_SHARED, fd, 0);
    close(fd);
    
    if (fs_image == MAP_FAILED) {
        error_exit("Failed to map image.");
    }
    
    // Set up pointers to filesystem structures
    sb = (struct superblock*)fs_image;
    inodes = (struct dinode*)(fs_image + sb->inodestart * BSIZE);
    bitmap = (uint*)(fs_image + sb->bmapstart * BSIZE);
    
    // Perform all checks
    check_bad_inode();
    check_bad_addresses();
    check_root_directory();
    check_directory_format();
    check_bitmap_consistency();
    check_duplicate_addresses();
    check_inode_references();
    check_reference_counts();
    check_directory_links();
    
    // Advanced checks (contest features)
    check_parent_directory_mismatch();
    check_directory_tree_integrity();
    
    // Repair mode
    if (repair_mode) {
        repair_lost_inodes();
    }
    
    // Cleanup
    munmap(fs_image, image_size);
    
    if (!repair_mode) {
        exit(0);  // Success
    }
    
    return 0;
}

void usage_error(void) {
    fprintf(stderr, "Usage: xcheck <file_system_image>\n");
    exit(1);
}

void error_exit(const char *msg) {
    fprintf(stderr, "ERROR: %s\n", msg);
    if (!repair_mode) {
        exit(1);
    }
}

int is_valid_block(uint block) {
    return block < sb->nblocks;
}

int is_inode_in_use(uint inum) {
    if (inum < 1 || inum >= sb->ninodes) return 0;
    return inodes[inum].type != 0;
}

int get_inode_type(uint inum) {
    if (inum < 1 || inum >= sb->ninodes) return 0;
    return inodes[inum].type;
}

uint get_inode_size(uint inum) {
    if (inum < 1 || inum >= sb->ninodes) return 0;
    return inodes[inum].size;
}

uint get_inode_nlink(uint inum) {
    if (inum < 1 || inum >= sb->ninodes) return 0;
    return inodes[inum].nlink;
}

uint* get_inode_addrs(uint inum) {
    if (inum < 1 || inum >= sb->ninodes) return NULL;
    return inodes[inum].addrs;
}

int is_bitmap_marked(uint block) {
    if (block >= sb->nblocks) return 0;
    uint word = block / 32;
    uint bit = block % 32;
    return (bitmap[word] >> bit) & 1;
}

void mark_bitmap(uint block) {
    if (block >= sb->nblocks) return;
    uint word = block / 32;
    uint bit = block % 32;
    bitmap[word] |= (1 << bit);
}

void unmark_bitmap(uint block) {
    if (block >= sb->nblocks) return;
    uint word = block / 32;
    uint bit = block % 32;
    bitmap[word] &= ~(1 << bit);
}

int get_block_from_inode(uint inum, int block_index) {
    if (!is_inode_in_use(inum)) return 0;
    uint *addrs = get_inode_addrs(inum);
    if (block_index < NDIRECT) {
        return addrs[block_index];
    } else {
        if (addrs[NDIRECT] == 0) return 0;
        uint *indirect = (uint*)(fs_image + addrs[NDIRECT] * BSIZE);
        return indirect[block_index - NDIRECT];
    }
}

void check_bad_inode(void) {
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i)) {
            int type = get_inode_type(i);
            if (type != T_FILE && type != T_DIR && type != T_DEV) {
                error_exit("bad inode.");
            }
        }
    }
}

void check_bad_addresses(void) {
    for (uint i = 1; i < sb->ninodes; i++) {
        if (!is_inode_in_use(i)) continue;
        
        uint *addrs = get_inode_addrs(i);
        uint size = get_inode_size(i);
        
        // Check direct blocks
        for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < size; j++) {
            if (addrs[j] != 0 && !is_valid_block(addrs[j])) {
                error_exit("bad direct address in inode.");
            }
        }
        
        // Check indirect block
        if (addrs[NDIRECT] != 0) {
            if (!is_valid_block(addrs[NDIRECT])) {
                error_exit("bad indirect address in inode.");
            }
            
            // Check blocks in indirect block
            uint *indirect = (uint*)(fs_image + addrs[NDIRECT] * BSIZE);
            for (int j = 0; j < 256 && (uint)((NDIRECT + j) * BSIZE) < size; j++) {
                if (indirect[j] != 0 && !is_valid_block(indirect[j])) {
                    error_exit("bad indirect address in inode.");
                }
            }
        }
    }
}

void check_root_directory(void) {
    // Root inode is 1
    if (!is_inode_in_use(ROOTINO) || get_inode_type(ROOTINO) != T_DIR) {
        error_exit("root directory does not exist.");
    }
    
    // Check that root directory has . and .. entries pointing to itself
    struct dinode *root = &inodes[ROOTINO];
    uint *addrs = root->addrs;
    if (addrs[0] == 0) {
        error_exit("root directory does not exist.");
    }
    
    struct dirent *dir = (struct dirent *)(fs_image + addrs[0] * BSIZE);
    int found_dot = 0, found_dotdot = 0;
    
    for (size_t i = 0; i < BSIZE / sizeof(struct dirent); i++) {
        if (dir[i].inum == 0) break; // End of directory entries
        if (strcmp(dir[i].name, ".") == 0 && dir[i].inum == ROOTINO) {
            found_dot = 1;
        }
        if (strcmp(dir[i].name, "..") == 0 && dir[i].inum == ROOTINO) {
            found_dotdot = 1;
        }
    }
    
    if (!found_dot || !found_dotdot) {
        error_exit("root directory does not exist.");
    }
}

void check_directory_format(void) {
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_DIR) {
            struct dinode *d = &inodes[i];
            uint *addrs = d->addrs;
            if (addrs[0] == 0) continue; // Empty directory
            
            struct dirent *dir = (struct dirent *)(fs_image + addrs[0] * BSIZE);
            int found_dot = 0, found_dotdot = 0;
            
            for (size_t j = 0; j < BSIZE / sizeof(struct dirent); j++) {
                if (dir[j].inum == 0) break; // End of directory entries
                if (strcmp(dir[j].name, ".") == 0 && dir[j].inum == i) {
                    found_dot = 1;
                }
                if (strcmp(dir[j].name, "..") == 0) {
                    found_dotdot = 1;
                }
            }
            
            if (!found_dot || !found_dotdot) {
                error_exit("directory not properly formatted.");
            }
        }
    }
}

void check_bitmap_consistency(void) {
    // Check 1: For in-use inodes, each address in use is also marked in use in the bitmap
    for (uint i = 1; i < sb->ninodes; i++) {
        if (!is_inode_in_use(i)) continue;
        
        uint *addrs = get_inode_addrs(i);
        uint size = get_inode_size(i);
        
        // Check direct blocks
        for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < size; j++) {
            if (addrs[j] != 0 && !is_bitmap_marked(addrs[j])) {
                error_exit("address used by inode but marked free in bitmap.");
            }
        }
        
        // Check indirect blocks
        if (addrs[NDIRECT] != 0) {
            if (!is_bitmap_marked(addrs[NDIRECT])) {
                error_exit("address used by inode but marked free in bitmap.");
            }
            
            uint *indirect = (uint*)(fs_image + addrs[NDIRECT] * BSIZE);
            for (int j = 0; j < 256 && (uint)((NDIRECT + j) * BSIZE) < size; j++) {
                if (indirect[j] != 0 && !is_bitmap_marked(indirect[j])) {
                    error_exit("address used by inode but marked free in bitmap.");
                }
            }
        }
    }
    
    // Check 2: For blocks marked in-use in bitmap, the block should actually be in-use
    for (uint block = 0; block < sb->nblocks; block++) {
        if (is_bitmap_marked(block)) {
            int found = 0;
            
            // Check if this block is used by any inode
            for (uint i = 1; i < sb->ninodes; i++) {
                if (!is_inode_in_use(i)) continue;
                
                uint *addrs = get_inode_addrs(i);
                uint size = get_inode_size(i);
                
                // Check direct blocks
                for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < size; j++) {
                    if (addrs[j] == block) {
                        found = 1;
                        break;
                    }
                }
                
                if (found) break;
                
                // Check indirect blocks
                if (addrs[NDIRECT] != 0) {
                    uint *indirect = (uint*)(fs_image + addrs[NDIRECT] * BSIZE);
                    for (int j = 0; j < 256 && (uint)((NDIRECT + j) * BSIZE) < size; j++) {
                        if (indirect[j] == block) {
                            found = 1;
                            break;
                        }
                    }
                }
                
                if (found) break;
            }
            
            if (!found) {
                error_exit("bitmap marks block in use but it is not in use.");
            }
        }
    }
}

void check_duplicate_addresses(void) {
    int *used_blocks = calloc(sb->nblocks, sizeof(int));
    int *duplicate_blocks = calloc(sb->nblocks, sizeof(int));
    
    if (!used_blocks || !duplicate_blocks) {
        error_exit("memory allocation failed.");
    }
    
    // Check direct addresses
    for (uint i = 1; i < sb->ninodes; i++) {
        if (!is_inode_in_use(i)) continue;
        
        uint *addrs = get_inode_addrs(i);
        uint size = get_inode_size(i);
        
        for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < size; j++) {
            if (addrs[j] != 0) {
                if (used_blocks[addrs[j]]) {
                    duplicate_blocks[addrs[j]] = 1;
                } else {
                    used_blocks[addrs[j]] = 1;
                }
            }
        }
    }
    
    // Check for duplicate direct addresses
    for (uint block = 0; block < sb->nblocks; block++) {
        if (duplicate_blocks[block]) {
            error_exit("direct address used more than once.");
        }
    }
    
    // Reset arrays for indirect addresses
    memset(used_blocks, 0, sb->nblocks * sizeof(int));
    memset(duplicate_blocks, 0, sb->nblocks * sizeof(int));
    
    // Check indirect addresses
    for (uint i = 1; i < sb->ninodes; i++) {
        if (!is_inode_in_use(i)) continue;
        
        uint *addrs = get_inode_addrs(i);
        uint size = get_inode_size(i);
        
        if (addrs[NDIRECT] != 0) {
            uint *indirect = (uint*)(fs_image + addrs[NDIRECT] * BSIZE);
            for (int j = 0; j < 256 && (uint)((NDIRECT + j) * BSIZE) < size; j++) {
                if (indirect[j] != 0) {
                    if (used_blocks[indirect[j]]) {
                        duplicate_blocks[indirect[j]] = 1;
                    } else {
                        used_blocks[indirect[j]] = 1;
                    }
                }
            }
        }
    }
    
    // Check for duplicate indirect addresses
    for (uint block = 0; block < sb->nblocks; block++) {
        if (duplicate_blocks[block]) {
            error_exit("indirect address used more than once.");
        }
    }
    
    free(used_blocks);
    free(duplicate_blocks);
}

void check_inode_references(void) {
    int *inode_referenced = calloc(sb->ninodes, sizeof(int));
    int *inode_in_directory = calloc(sb->ninodes, sizeof(int));
    
    if (!inode_referenced || !inode_in_directory) {
        error_exit("memory allocation failed.");
    }
    
    // Mark all in-use inodes
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i)) {
            inode_referenced[i] = 1;
        }
    }
    
    // Check which inodes are referenced in directories
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_DIR) {
            struct dinode *d = &inodes[i];
            uint *addrs = d->addrs;
            
            for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < d->size; j++) {
                if (addrs[j] == 0) continue;
                
                struct dirent *dir = (struct dirent *)(fs_image + addrs[j] * BSIZE);
                for (size_t k = 0; k < BSIZE / sizeof(struct dirent); k++) {
                    if (dir[k].inum == 0) break;
                    if (dir[k].inum < sb->ninodes) {
                        inode_in_directory[dir[k].inum] = 1;
                    }
                }
            }
        }
    }
    
    // Check 1: For all inodes marked in use, each must be referred to in at least one directory
    for (uint i = 1; i < sb->ninodes; i++) {
        if (inode_referenced[i] && !inode_in_directory[i]) {
            error_exit("inode marked use but not found in a directory.");
        }
    }
    
    // Check 2: For each inode number that is referred to in a valid directory, it is actually marked in use
    for (uint i = 1; i < sb->ninodes; i++) {
        if (inode_in_directory[i] && !inode_referenced[i]) {
            error_exit("inode referred to in directory but marked free.");
        }
    }
    
    free(inode_referenced);
    free(inode_in_directory);
}

void check_reference_counts(void) {
    int *actual_links = calloc(sb->ninodes, sizeof(int));
    
    if (!actual_links) {
        error_exit("memory allocation failed.");
    }
    
    // Count actual links in directories
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_DIR) {
            struct dinode *d = &inodes[i];
            uint *addrs = d->addrs;
            
            for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < d->size; j++) {
                if (addrs[j] == 0) continue;
                
                struct dirent *dir = (struct dirent *)(fs_image + addrs[j] * BSIZE);
                for (size_t k = 0; k < BSIZE / sizeof(struct dirent); k++) {
                    if (dir[k].inum == 0) break;
                    if (dir[k].inum < sb->ninodes) {
                        actual_links[dir[k].inum]++;
                    }
                }
            }
        }
    }
    
    // Check reference counts for regular files
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_FILE) {
            uint expected_links = get_inode_nlink(i);
            if ((uint)actual_links[i] != expected_links) {
                error_exit("bad reference count for file.");
            }
        }
    }
    
    free(actual_links);
}

void check_directory_links(void) {
    int *directory_links = calloc(sb->ninodes, sizeof(int));
    
    if (!directory_links) {
        error_exit("memory allocation failed.");
    }
    
    // Count directory links
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_DIR) {
            struct dinode *d = &inodes[i];
            uint *addrs = d->addrs;
            
            for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < d->size; j++) {
                if (addrs[j] == 0) continue;
                
                struct dirent *dir = (struct dirent *)(fs_image + addrs[j] * BSIZE);
                for (size_t k = 0; k < BSIZE / sizeof(struct dirent); k++) {
                    if (dir[k].inum == 0) break;
                    if (dir[k].inum < sb->ninodes && get_inode_type(dir[k].inum) == T_DIR) {
                        directory_links[dir[k].inum]++;
                    }
                }
            }
        }
    }
    
    // Check that each directory appears only once (excluding . and .. entries)
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_DIR) {
            if (directory_links[i] > 1) {
                error_exit("directory appears more than once in file system.");
            }
        }
    }
    
    free(directory_links);
}

void check_parent_directory_mismatch(void) {
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_DIR) {
            struct dinode *d = &inodes[i];
            uint *addrs = d->addrs;
            
            for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < d->size; j++) {
                if (addrs[j] == 0) continue;
                
                struct dirent *dir = (struct dirent *)(fs_image + addrs[j] * BSIZE);
                for (size_t k = 0; k < BSIZE / sizeof(struct dirent); k++) {
                    if (dir[k].inum == 0) break;
                    if (strcmp(dir[k].name, "..") == 0) {
                        // Check if parent directory contains this directory
                        uint parent_inum = dir[k].inum;
                        if (parent_inum < sb->ninodes && is_inode_in_use(parent_inum) && 
                            get_inode_type(parent_inum) == T_DIR) {
                            
                            struct dinode *parent = &inodes[parent_inum];
                            uint *parent_addrs = parent->addrs;
                            int found = 0;
                            
                            for (int l = 0; l < NDIRECT && (uint)(l * BSIZE) < parent->size; l++) {
                                if (parent_addrs[l] == 0) continue;
                                
                                struct dirent *parent_dir = (struct dirent *)(fs_image + parent_addrs[l] * BSIZE);
                                for (size_t m = 0; m < BSIZE / sizeof(struct dirent); m++) {
                                    if (parent_dir[m].inum == 0) break;
                                    if (parent_dir[m].inum == i) {
                                        found = 1;
                                        break;
                                    }
                                }
                                if (found) break;
                            }
                            
                            if (!found) {
                                error_exit("parent directory mismatch.");
                            }
                        }
                    }
                }
            }
        }
    }
}

void check_directory_tree_integrity(void) {
    int *visited = calloc(sb->ninodes, sizeof(int));
    int *parent_links = calloc(sb->ninodes, sizeof(int));
    
    if (!visited || !parent_links) {
        error_exit("memory allocation failed.");
    }
    
    // Start from root and traverse the directory tree
    traverse_directory(ROOTINO, visited, parent_links);
    
    // Check if any directory is not reachable from root
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_DIR && !visited[i]) {
            error_exit("inaccessible directory exists.");
        }
    }
    
    free(visited);
    free(parent_links);
}

void traverse_directory(uint inum, int *visited, int *parent_links) {
    if (visited[inum]) return;
    visited[inum] = 1;
    
    struct dinode *d = &inodes[inum];
    uint *addrs = d->addrs;
    
    for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < d->size; j++) {
        if (addrs[j] == 0) continue;
        
        struct dirent *dir = (struct dirent *)(fs_image + addrs[j] * BSIZE);
        for (size_t k = 0; k < BSIZE / sizeof(struct dirent); k++) {
            if (dir[k].inum == 0) break;
            if (dir[k].inum < sb->ninodes && is_inode_in_use(dir[k].inum) && 
                get_inode_type(dir[k].inum) == T_DIR) {
                traverse_directory(dir[k].inum, visited, parent_links);
            }
        }
    }
}

int find_lost_found_dir(void) {
    // Look for lost_found directory in root
    struct dinode *root = &inodes[ROOTINO];
    uint *addrs = root->addrs;
    
    for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < root->size; j++) {
        if (addrs[j] == 0) continue;
        
        struct dirent *dir = (struct dirent *)(fs_image + addrs[j] * BSIZE);
        for (size_t k = 0; k < BSIZE / sizeof(struct dirent); k++) {
            if (dir[k].inum == 0) break;
            if (strcmp(dir[k].name, "lost_found") == 0) {
                return dir[k].inum;
            }
        }
    }
    return 0;
}

void add_to_lost_found(uint inum) {
    int lost_found_inum = find_lost_found_dir();
    if (lost_found_inum == 0) {
        error_exit("lost_found directory not found.");
    }
    
    struct dinode *lost_found = &inodes[lost_found_inum];
    uint *addrs = lost_found->addrs;
    
    // Find an empty slot in the directory
    for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < lost_found->size; j++) {
        if (addrs[j] == 0) continue;
        
        struct dirent *dir = (struct dirent *)(fs_image + addrs[j] * BSIZE);
        for (size_t k = 0; k < BSIZE / sizeof(struct dirent); k++) {
            if (dir[k].inum == 0) {
                // Found empty slot, add the lost inode
                dir[k].inum = inum;
                snprintf(dir[k].name, DIRSIZ, "lost_%d", inum);
                return;
            }
        }
    }
    
    error_exit("no space in lost_found directory.");
}

void repair_lost_inodes(void) {
    int *inode_referenced = calloc(sb->ninodes, sizeof(int));
    int *inode_in_directory = calloc(sb->ninodes, sizeof(int));
    
    if (!inode_referenced || !inode_in_directory) {
        error_exit("memory allocation failed.");
    }
    
    // Mark all in-use inodes
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i)) {
            inode_referenced[i] = 1;
        }
    }
    
    // Check which inodes are referenced in directories
    for (uint i = 1; i < sb->ninodes; i++) {
        if (is_inode_in_use(i) && get_inode_type(i) == T_DIR) {
            struct dinode *d = &inodes[i];
            uint *addrs = d->addrs;
            
            for (int j = 0; j < NDIRECT && (uint)(j * BSIZE) < d->size; j++) {
                if (addrs[j] == 0) continue;
                
                struct dirent *dir = (struct dirent *)(fs_image + addrs[j] * BSIZE);
                for (size_t k = 0; k < BSIZE / sizeof(struct dirent); k++) {
                    if (dir[k].inum == 0) break;
                    if (dir[k].inum < sb->ninodes) {
                        inode_in_directory[dir[k].inum] = 1;
                    }
                }
            }
        }
    }
    
    // Find and repair lost inodes
    for (uint i = 1; i < sb->ninodes; i++) {
        if (inode_referenced[i] && !inode_in_directory[i]) {
            add_to_lost_found(i);
        }
    }
    
    free(inode_referenced);
    free(inode_in_directory);
} 