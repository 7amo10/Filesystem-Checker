#!/usr/bin/env python3
"""
Simple xv6 filesystem image creator for testing
"""

import struct
import sys

# xv6 filesystem constants
BSIZE = 1024
ROOTINO = 1
NDIRECT = 12
DIRSIZ = 14

# File types
T_DIR = 1
T_FILE = 2
T_DEV = 3

# Filesystem parameters
FSSIZE = 1000  # Number of blocks
NINODES = 200  # Number of inodes

def write_superblock(f, size, nblocks, ninodes, nlog, logstart, inodestart, bmapstart):
    """Write superblock to file"""
    # struct superblock { uint size, nblocks, ninodes, nlog, logstart, inodestart, bmapstart; }
    f.write(struct.pack('<IIIIIII', size, nblocks, ninodes, nlog, logstart, inodestart, bmapstart))

def write_dinode(f, type_, major, minor, nlink, size, addrs):
    """Write dinode to file"""
    # struct dinode { short type, major, minor, nlink; uint size, addrs[NDIRECT+1]; }
    f.write(struct.pack('<hhhhI', type_, major, minor, nlink, size))
    for addr in addrs:
        f.write(struct.pack('<I', addr))

def write_dirent(f, inum, name):
    """Write directory entry to file"""
    # struct dirent { ushort inum; char name[DIRSIZ]; }
    name_bytes = name.encode('ascii')
    name_bytes = name_bytes[:DIRSIZ].ljust(DIRSIZ, b'\0')
    f.write(struct.pack('<H', inum))
    f.write(name_bytes)

def create_filesystem_image(filename):
    """Create a basic xv6 filesystem image"""
    
    # Calculate filesystem layout
    nlog = 10
    dinode_size = 64  # sizeof(struct dinode)
    ninodeblocks = (NINODES * dinode_size) // BSIZE + 1
    nbitmap = FSSIZE // (BSIZE * 8) + 1
    nmeta = 2 + nlog + ninodeblocks + nbitmap
    nblocks = FSSIZE - nmeta
    
    logstart = 2
    inodestart = logstart + nlog
    bmapstart = inodestart + ninodeblocks
    
    with open(filename, 'wb') as f:
        # Write superblock
        write_superblock(f, FSSIZE, nblocks, NINODES, nlog, logstart, inodestart, bmapstart)
        
        # Write log blocks (empty)
        for i in range(nlog):
            f.write(b'\0' * BSIZE)
        
        # Write inodes (initialize all as unused)
        for i in range(NINODES):
            write_dinode(f, 0, 0, 0, 0, 0, [0] * (NDIRECT + 1))
        
        # Initialize bitmap (all zeros)
        bitmap_words = [0] * (BSIZE // 4)  # 256 words of 32 bits each
        
        # Mark blocks 0 to nmeta-1 as used (superblock, log, inodes, bitmap)
        for i in range(nmeta):
            word = i // 32
            bit = i % 32
            bitmap_words[word] |= (1 << bit)
        
        # Mark root directory data block as used
        root_data_block = bmapstart + 1
        word = root_data_block // 32
        bit = root_data_block % 32
        bitmap_words[word] |= (1 << bit)
        
        # Mark lost_found directory data block as used
        lost_found_data_block = bmapstart + 2
        word = lost_found_data_block // 32
        bit = lost_found_data_block % 32
        bitmap_words[word] |= (1 << bit)
        
        # Write bitmap
        for word in bitmap_words:
            f.write(struct.pack('<I', word))
        
        # Write data blocks (empty)
        for i in range(nblocks):
            f.write(b'\0' * BSIZE)
        
        # Now create root directory
        f.seek(inodestart * BSIZE + ROOTINO * dinode_size)  # Go to root inode
        
        # Root inode
        addrs = [root_data_block] + [0] * NDIRECT  # First data block
        write_dinode(f, T_DIR, 0, 0, 1, 3 * 16, addrs)  # 3 dirents (. .. lost_found)
        
        # Write root directory contents
        f.seek(root_data_block * BSIZE)
        
        # . entry
        write_dirent(f, ROOTINO, ".")
        
        # .. entry  
        write_dirent(f, ROOTINO, "..")
        
        # lost_found entry
        write_dirent(f, 2, "lost_found")
        
        # Clear remaining directory entries
        for i in range(3, BSIZE // 16):
            write_dirent(f, 0, "")
        
        # Create lost_found directory
        f.seek(inodestart * BSIZE + 2 * dinode_size)  # Go to inode 2
        
        # lost_found inode
        addrs = [lost_found_data_block] + [0] * NDIRECT  # Second data block
        write_dinode(f, T_DIR, 0, 0, 1, 2 * 16, addrs)  # 2 dirents (. ..)
        
        # Write lost_found directory contents
        f.seek(lost_found_data_block * BSIZE)
        
        # . entry
        write_dirent(f, 2, ".")
        
        # .. entry
        write_dirent(f, ROOTINO, "..")
        
        # Clear remaining directory entries
        for i in range(2, BSIZE // 16):
            write_dirent(f, 0, "")
    
    print(f"Created xv6 filesystem image: {filename}")
    print(f"Size: {FSSIZE} blocks, {NINODES} inodes")
    print(f"Layout: superblock(1) + log({nlog}) + inodes({ninodeblocks}) + bitmap({nbitmap}) + data({nblocks})")
    print(f"Root data block: {root_data_block}, Lost+found data block: {lost_found_data_block}")

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Usage: python3 create_fs.py <image_file>")
        sys.exit(1)
    
    create_filesystem_image(sys.argv[1]) 