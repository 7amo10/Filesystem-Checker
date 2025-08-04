# xv6 Filesystem Checker Implementation

## Project Overview

This project implements a comprehensive filesystem consistency checker for the xv6 filesystem, similar to the Unix `fsck` utility. The checker can detect various types of filesystem corruption and optionally repair certain types of issues.

## Implementation Details

### Architecture

The checker uses memory-mapped I/O (`mmap()`) for efficient access to the filesystem image. This approach provides:

- Fast random access to any part of the filesystem
- Efficient memory usage
- Direct manipulation of filesystem structures

### Key Components

#### 1. Filesystem Structures (`include/fs.h`)

- `struct superblock`: Filesystem metadata (size, block counts, etc.)
- `struct dinode`: On-disk inode format with direct and indirect block pointers
- `struct dirent`: Directory entry format
- Type definitions for compatibility (`uint`, `ushort`)

#### 2. Core Functions (`xcheck.c`)

**Utility Functions:**

- `is_valid_block()`: Validates block numbers
- `is_inode_in_use()`: Checks if an inode is allocated
- `get_inode_*()`: Accessor functions for inode fields
- `is_bitmap_marked()`: Checks bitmap allocation status

**Consistency Checks:**

1. `check_bad_inode()`: Validates inode types
2. `check_bad_addresses()`: Ensures block addresses are valid
3. `check_root_directory()`: Verifies root directory integrity
4. `check_directory_format()`: Validates directory structure
5. `check_bitmap_consistency()`: Ensures bitmap consistency
6. `check_duplicate_addresses()`: Prevents block sharing
7. `check_inode_references()`: Validates inode references
8. `check_reference_counts()`: Ensures correct link counts
9. `check_directory_links()`: Prevents directory loops
10. `check_parent_directory_mismatch()`: Validates parent-child relationships
11. `check_directory_tree_integrity()`: Ensures tree connectivity

**Repair Functions:**

- `repair_lost_inodes()`: Moves orphaned inodes to `lost_found`
- `add_to_lost_found()`: Adds entries to recovery directory

### Error Detection Strategy

The checker implements a systematic approach to error detection:

1. **Structural Validation**: Checks filesystem layout and metadata
2. **Reference Validation**: Ensures all references are valid and consistent
3. **Bitmap Validation**: Verifies block allocation consistency
4. **Directory Tree Validation**: Ensures proper directory hierarchy
5. **Link Count Validation**: Validates hard link consistency

### Repair Capabilities

The repair mode can handle:

- **Lost Inodes**: Inodes marked as in-use but not referenced in any directory
- **Recovery**: Moves orphaned files to a `lost_found` directory for manual recovery

## Usage Examples

### Basic Checking

```bash
# Check filesystem consistency
./xcheck filesystem.img

# Check with error output
./xcheck filesystem.img 2>&1
```

### Repair Mode

```bash
# Repair lost inodes
./xcheck -r filesystem.img
```

### Error Handling

```bash
# No arguments
./xcheck
# Output: Usage: xcheck <file_system_image>

# File not found
./xcheck nonexistent.img
# Output: ERROR: image not found.
```

## Error Messages

The checker provides specific error messages for each type of inconsistency:

| Error                                             | Description                       |
| ------------------------------------------------- | --------------------------------- |
| `bad inode`                                       | Invalid inode type                |
| `bad direct address in inode`                     | Invalid direct block pointer      |
| `bad indirect address in inode`                   | Invalid indirect block pointer    |
| `root directory does not exist`                   | Root directory corruption         |
| `directory not properly formatted`                | Missing . or .. entries           |
| `address used by inode but marked free in bitmap` | Bitmap inconsistency              |
| `bitmap marks block in use but it is not in use`  | Orphaned blocks                   |
| `direct address used more than once`              | Block sharing violation           |
| `indirect address used more than once`            | Indirect block sharing            |
| `inode marked use but not found in a directory`   | Orphaned inode                    |
| `inode referred to in directory but marked free`  | Invalid reference                 |
| `bad reference count for file`                    | Link count mismatch               |
| `directory appears more than once in file system` | Directory loop                    |
| `parent directory mismatch`                       | Invalid parent-child relationship |
| `inaccessible directory exists`                   | Directory tree corruption         |

## Testing

The project includes comprehensive testing:

```bash
# Run basic tests
make test

# Run comprehensive test suite
./test.sh

# Test with actual filesystem images
./xcheck fs.img
```

## Performance Considerations

- **Memory Usage**: Uses memory mapping for efficient access
- **Time Complexity**: O(n) where n is the number of inodes and blocks
- **Space Complexity**: O(n) for tracking used blocks and inodes

## Limitations

1. **Read-only by default**: Only repairs when `-r` flag is used
2. **xv6-specific**: Designed for xv6 filesystem format
3. **Limited repair**: Only handles lost inode recovery
4. **No journaling**: Doesn't handle journaled filesystems

## Future Enhancements

1. **Extended repair capabilities**: Handle more types of corruption
2. **Performance optimizations**: Parallel processing for large filesystems
3. **Additional filesystem support**: Extend to other filesystem formats
4. **Interactive mode**: User-guided repair decisions
5. **Backup creation**: Automatic backup before repairs

## Dependencies

- GCC compiler
- Standard C library
- POSIX system calls
- Linux/Unix environment

## Building

```bash
# Build the checker
make

# Clean build artifacts
make clean

# Install system-wide
make install
```

## License

This project is based on the OSTEP (Operating Systems: Three Easy Pieces) course material. Please refer to the original course for licensing information.

