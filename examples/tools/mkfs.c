#include "../../include/fs.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FSSIZE 1000 // Number of blocks in filesystem
#define NINODES 200 // Number of inodes

// Simple mkfs for xv6 filesystem
int main(int argc, char *argv[]) {
  int fd;
  struct superblock sb;
  struct dinode dinode;
  struct dirent dirent;
  uint *bitmap;
  char *buf;

  if (argc != 2) {
    fprintf(stderr, "Usage: mkfs <image_file>\n");
    exit(1);
  }

  // Create the image file
  fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd < 0) {
    perror("open");
    exit(1);
  }

  // Calculate filesystem layout
  int nlog = 10;
  int ninodeblocks = (NINODES * sizeof(struct dinode)) / BSIZE + 1;
  int nbitmap = FSSIZE / (BSIZE * 8) + 1;
  int nmeta = 2 + nlog + ninodeblocks + nbitmap;
  int nblocks = FSSIZE - nmeta;

  // Initialize superblock
  sb.size = FSSIZE;
  sb.nblocks = nblocks;
  sb.ninodes = NINODES;
  sb.nlog = nlog;
  sb.logstart = 2;
  sb.inodestart = sb.logstart + nlog;
  sb.bmapstart = sb.inodestart + ninodeblocks;

  // Write superblock
  write(fd, &sb, sizeof(sb));

  // Write log blocks (empty)
  buf = calloc(BSIZE, 1);
  for (int i = 0; i < nlog; i++) {
    write(fd, buf, BSIZE);
  }

  // Initialize and write inodes
  memset(&dinode, 0, sizeof(dinode));
  for (int i = 0; i < NINODES; i++) {
    write(fd, &dinode, sizeof(dinode));
  }

  // Write bitmap (mark blocks 0 to nmeta-1 as used)
  bitmap = calloc(BSIZE, 1);
  for (int i = 0; i < nmeta; i++) {
    bitmap[i / 32] |= (1 << (i % 32));
  }
  write(fd, bitmap, BSIZE);

  // Write data blocks (empty)
  for (int i = 0; i < nblocks; i++) {
    write(fd, buf, BSIZE);
  }

  // Now create root directory
  lseek(fd, sb.inodestart * BSIZE + ROOTINO * sizeof(struct dinode), SEEK_SET);

  // Root inode
  dinode.type = T_DIR;
  dinode.nlink = 1;
  dinode.size = 2 * sizeof(struct dirent);
  dinode.addrs[0] = sb.bmapstart + 1; // First data block
  dinode.addrs[1] = 0;                // No indirect block
  for (int i = 2; i < NDIRECT; i++) {
    dinode.addrs[i] = 0;
  }
  dinode.addrs[NDIRECT] = 0; // No indirect block
  write(fd, &dinode, sizeof(dinode));

  // Mark the root directory block as used
  lseek(fd, sb.bmapstart * BSIZE, SEEK_SET);
  bitmap[0] |= (1 << 1); // Mark block 1 as used
  write(fd, bitmap, BSIZE);

  // Write root directory contents
  lseek(fd, (sb.bmapstart + 1) * BSIZE, SEEK_SET);

  // . entry
  dirent.inum = ROOTINO;
  strcpy(dirent.name, ".");
  write(fd, &dirent, sizeof(dirent));

  // .. entry
  dirent.inum = ROOTINO;
  strcpy(dirent.name, "..");
  write(fd, &dirent, sizeof(dirent));

  // Clear remaining directory entries
  memset(&dirent, 0, sizeof(dirent));
  for (int i = 2; i < BSIZE / sizeof(struct dirent); i++) {
    write(fd, &dirent, sizeof(dirent));
  }

  // Create lost_found directory
  lseek(fd, sb.inodestart * BSIZE + 2 * sizeof(struct dinode), SEEK_SET);

  // lost_found inode
  dinode.type = T_DIR;
  dinode.nlink = 1;
  dinode.size = 2 * sizeof(struct dirent);
  dinode.addrs[0] = sb.bmapstart + 2; // Second data block
  dinode.addrs[1] = 0;
  for (int i = 2; i < NDIRECT; i++) {
    dinode.addrs[i] = 0;
  }
  dinode.addrs[NDIRECT] = 0;
  write(fd, &dinode, sizeof(dinode));

  // Mark the lost_found directory block as used
  lseek(fd, sb.bmapstart * BSIZE, SEEK_SET);
  bitmap[0] |= (1 << 2); // Mark block 2 as used
  write(fd, bitmap, BSIZE);

  // Write lost_found directory contents
  lseek(fd, (sb.bmapstart + 2) * BSIZE, SEEK_SET);

  // . entry
  dirent.inum = 2;
  strcpy(dirent.name, ".");
  write(fd, &dirent, sizeof(dirent));

  // .. entry
  dirent.inum = ROOTINO;
  strcpy(dirent.name, "..");
  write(fd, &dirent, sizeof(dirent));

  // Clear remaining directory entries
  memset(&dirent, 0, sizeof(dirent));
  for (int i = 2; i < BSIZE / sizeof(struct dirent); i++) {
    write(fd, &dirent, sizeof(dirent));
  }

  // Add lost_found to root directory
  lseek(fd, (sb.bmapstart + 1) * BSIZE + 2 * sizeof(struct dirent), SEEK_SET);
  dirent.inum = 2;
  strcpy(dirent.name, "lost_found");
  write(fd, &dirent, sizeof(dirent));

  // Update root directory size
  lseek(fd, sb.inodestart * BSIZE + ROOTINO * sizeof(struct dinode), SEEK_SET);
  dinode.size = 3 * sizeof(struct dirent);
  write(fd, &dinode, sizeof(dinode));

  free(buf);
  free(bitmap);
  close(fd);

  printf("Created xv6 filesystem image: %s\n", argv[1]);
  printf("Size: %d blocks, %d inodes\n", FSSIZE, NINODES);

  return 0;
}
