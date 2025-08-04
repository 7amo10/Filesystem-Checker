# xv6 Filesystem Checker - Quick Reference

## Quick Start

```bash
# Build the checker
make

# Check filesystem
./xcheck filesystem.img

# Repair lost inodes
./xcheck -r filesystem.img
```

## Command Line Options

| Option           | Description                   |
| ---------------- | ----------------------------- |
| `-r`             | Repair mode - fix lost inodes |
| `filesystem.img` | Path to xv6 filesystem image  |

## Error Messages Quick Reference

| Error                                             | Meaning                   | Action                  |
| ------------------------------------------------- | ------------------------- | ----------------------- |
| `bad inode`                                       | Invalid inode type        | Check filesystem format |
| `bad direct address in inode`                     | Invalid block pointer     | Filesystem corruption   |
| `bad indirect address in inode`                   | Invalid indirect block    | Filesystem corruption   |
| `root directory does not exist`                   | Root directory missing    | Critical corruption     |
| `directory not properly formatted`                | Missing . or .. entries   | Directory corruption    |
| `address used by inode but marked free in bitmap` | Bitmap inconsistency      | Run repair              |
| `bitmap marks block in use but it is not in use`  | Orphaned blocks           | Run repair              |
| `direct address used more than once`              | Block sharing violation   | Critical corruption     |
| `indirect address used more than once`            | Indirect block sharing    | Critical corruption     |
| `inode marked use but not found in a directory`   | Lost inode                | Use repair mode         |
| `inode referred to in directory but marked free`  | Invalid reference         | Filesystem corruption   |
| `bad reference count for file`                    | Link count mismatch       | Check hard links        |
| `directory appears more than once in file system` | Directory loop            | Critical corruption     |
| `parent directory mismatch`                       | Invalid parent-child      | Directory corruption    |
| `inaccessible directory exists`                   | Directory tree corruption | Critical corruption     |

## Exit Codes

| Code | Meaning                                   |
| ---- | ----------------------------------------- |
| 0    | Success - no errors found                 |
| 1    | Error - filesystem inconsistency detected |

## Filesystem Structure

```
xv6 Filesystem Layout:
┌─────────────┐
│ Superblock  │ ← Filesystem metadata
├─────────────┤
│ Inodes      │ ← File/directory metadata
├─────────────┤
│ Bitmap      │ ← Block allocation map
├─────────────┤
│ Data Blocks │ ← File contents
└─────────────┘
```

## Key Data Structures

### Inode (struct dinode)

- `type`: File type (T_FILE, T_DIR, T_DEV)
- `size`: File size in bytes
- `nlink`: Number of hard links
- `addrs[]`: Block pointers (direct + indirect)

### Directory Entry (struct dirent)

- `inum`: Inode number
- `name[]`: File/directory name

### Superblock (struct superblock)

- `size`: Total filesystem size
- `nblocks`: Number of data blocks
- `ninodes`: Number of inodes
- `inodestart`: First inode block
- `bmapstart`: First bitmap block

## Consistency Checks Performed

### Basic Checks (12)

1. ✅ Inode type validation
2. ✅ Block address validation
3. ✅ Root directory integrity
4. ✅ Directory format (. and .. entries)
5. ✅ Bitmap consistency (in-use blocks)
6. ✅ Bitmap usage (marked blocks)
7. ✅ Duplicate direct addresses
8. ✅ Duplicate indirect addresses
9. ✅ Inode references in directories
10. ✅ Directory inode validity
11. ✅ Reference count consistency
12. ✅ Directory link uniqueness

### Advanced Checks (2)

13. ✅ Parent directory relationships
14. ✅ Directory tree connectivity

## Testing

```bash
# Basic functionality test
make test

# Comprehensive test suite
./test.sh

# Manual testing
./xcheck test.img
```

## Troubleshooting

### Common Issues

**"image not found"**

- Check file path
- Ensure file exists
- Verify read permissions

**"bad inode"**

- Filesystem may be corrupted
- Check if image is valid xv6 format

**"root directory does not exist"**

- Critical corruption
- Filesystem may be unusable

**Permission denied**

- Run with appropriate permissions
- Check file ownership

### Performance Tips

- Use SSD for large filesystem images
- Ensure sufficient RAM for memory mapping
- Close other applications during repair

## Examples

### Basic Usage

```bash
# Check filesystem
./xcheck fs.img

# Check with verbose output
./xcheck fs.img 2>&1

# Repair lost inodes
./xcheck -r fs.img
```

### Error Handling

```bash
# No arguments
./xcheck
# → Usage: xcheck <file_system_image>

# File not found
./xcheck missing.img
# → ERROR: image not found.
```

### Success Case

```bash
./xcheck valid.img
# → (no output, exit code 0)
```

