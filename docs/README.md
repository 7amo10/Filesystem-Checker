
# File System Checker (xcheck)

A comprehensive filesystem consistency checker for the xv6 filesystem. This project implements a robust checker that can detect various filesystem inconsistencies and optionally repair certain types of corruption.

## Features

### Basic Checker (12 Checks)
1. **Bad Inode Check**: Validates that each inode is either unallocated or has a valid type (T_FILE, T_DIR, T_DEV)
2. **Bad Address Check**: Ensures all block addresses in inodes point to valid datablocks
3. **Root Directory Check**: Verifies root directory exists with inode number 1 and proper self-referencing
4. **Directory Format Check**: Confirms each directory contains proper `.` and `..` entries
5. **Bitmap Consistency Check**: Validates that blocks used by inodes are marked in-use in bitmap
6. **Bitmap Usage Check**: Ensures blocks marked in-use in bitmap are actually used
7. **Duplicate Direct Address Check**: Prevents multiple inodes from using the same direct block
8. **Duplicate Indirect Address Check**: Prevents multiple inodes from using the same indirect block
9. **Inode Reference Check**: Ensures all in-use inodes are referenced in directories
10. **Directory Inode Check**: Verifies inodes referenced in directories are marked in-use
11. **Reference Count Check**: Validates hard link counts for regular files
12. **Directory Link Check**: Ensures directories appear only once in the filesystem

### Advanced Checker (Contest Features)
13. **Parent Directory Mismatch Check**: Validates proper parent-child directory relationships
14. **Directory Tree Integrity Check**: Ensures all directories are reachable from root (no loops)

### Repair Mode
- **Lost Inode Recovery**: Automatically moves orphaned inodes to `lost_found` directory
- **Non-blocking Operation**: Continues processing even when errors are encountered

## Building the Project

```bash
# Build the checker
make

# Clean build artifacts
make clean

# Run basic tests
make test
```

## Usage

### Basic Checking
```bash
# Check filesystem consistency
./xcheck filesystem.img

# Check with verbose output (errors only)
./xcheck filesystem.img 2>&1
```

### Repair Mode
```bash
# Repair lost inodes by moving them to lost_found directory
./xcheck -r filesystem.img
```

### Error Handling
- **No arguments**: Prints usage message and exits with code 1
- **File not found**: Prints "image not found." and exits with code 1
- **Consistency errors**: Prints specific error message and exits with code 1
- **Success**: Exits with code 0 (no output)

## Implementation Details

### Architecture
- **Memory-mapped I/O**: Uses `mmap()` for efficient filesystem image access
- **Modular Design**: Each check is implemented as a separate function
- **Error Handling**: Comprehensive error detection with specific error messages
- **Repair Capability**: Can modify filesystem images in repair mode

### Key Data Structures
- `struct superblock`: Filesystem metadata
- `struct dinode`: On-disk inode format
- `struct dirent`: Directory entry format
- Bitmap: Block allocation tracking

### Algorithm Overview
1. **Image Mapping**: Memory-map the filesystem image for efficient access
2. **Structure Setup**: Initialize pointers to superblock, inodes, and bitmap
3. **Consistency Checks**: Perform all 14 checks in sequence
4. **Repair Operations**: If in repair mode, fix lost inodes
5. **Cleanup**: Unmap memory and exit

## Error Messages

The checker outputs specific error messages for each type of inconsistency:

- `ERROR: bad inode.`
- `ERROR: bad direct address in inode.`
- `ERROR: bad indirect address in inode.`
- `ERROR: root directory does not exist.`
- `ERROR: directory not properly formatted.`
- `ERROR: address used by inode but marked free in bitmap.`
- `ERROR: bitmap marks block in use but it is not in use.`
- `ERROR: direct address used more than once.`
- `ERROR: indirect address used more than once.`
- `ERROR: inode marked use but not found in a directory.`
- `ERROR: inode referred to in directory but marked free.`
- `ERROR: bad reference count for file.`
- `ERROR: directory appears more than once in file system.`
- `ERROR: parent directory mismatch.`
- `ERROR: inaccessible directory exists.`

## Background

This project is based on the xv6 filesystem, a simple Unix-like filesystem used for educational purposes. The checker implements concepts similar to the Unix `fsck` utility, ensuring filesystem consistency after crashes or corruption.

### Key Concepts
- **Inode-based Filesystem**: Files and directories are represented by inodes
- **Block Allocation**: Bitmap tracks which blocks are in use
- **Directory Structure**: Directories contain entries pointing to inodes
- **Hard Links**: Multiple directory entries can point to the same inode

## Testing

The project includes basic testing capabilities:

```bash
# Test usage error handling
./xcheck

# Test file not found handling
./xcheck nonexistent.img

# Test with valid filesystem image
./xcheck fs.img
```

## Dependencies

- GCC compiler
- Standard C library
- POSIX system calls (`mmap`, `open`, `stat`, etc.)

## License

This project is part of the Operating Systems: Three Easy Pieces course materials.

## Contributing

This is an educational project. For improvements or bug reports, please refer to the original OSTEP project guidelines.

