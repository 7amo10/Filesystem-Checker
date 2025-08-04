#ifndef FS_H
#define FS_H

#include <stdint.h>

// Type definitions for compatibility
typedef uint32_t uint;
typedef uint16_t ushort;

// xv6 filesystem constants
#define ROOTINO  1   // root i-number
#define BSIZE 1024   // block size

// Number of direct blocks
#define NDIRECT 12

// File types
#define T_DIR  1   // Directory
#define T_FILE 2   // File
#define T_DEV  3   // Device

// Directory is a file containing a sequence of dirent structures.
#define DIRSIZ 14

// On-disk inode structure
struct dinode {
  short type;           // File type
  short major;          // Major device number (T_DEV only)
  short minor;          // Minor device number (T_DEV only)
  short nlink;          // Number of links to inode in file system
  uint size;            // Size of file (bytes)
  uint addrs[NDIRECT+1];   // Data block addresses
};

struct dirent {
  ushort inum;
  char name[DIRSIZ];
};

// Maximum number of blocks an inode can use
#define MAXFILE (NDIRECT + 256)

// Superblock structure
struct superblock {
  uint size;         // Size of file system image (blocks)
  uint nblocks;      // Number of data blocks
  uint ninodes;      // Number of inodes
  uint nlog;         // Number of log blocks
  uint logstart;     // Block number of first log block
  uint inodestart;   // Block number of first inode block
  uint bmapstart;    // Block number of first free map block
};

#endif // FS_H 