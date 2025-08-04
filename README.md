# xv6 Filesystem Checker

A comprehensive filesystem consistency checker for the xv6 filesystem, implementing all 14 required consistency checks plus advanced features and repair capabilities.

> This project is part of the [OSTEP (Operating Systems: Three Easy Pieces) projects](https://github.com/remzi-arpacidusseau/ostep-projects/tree/master/filesystems-checker).

## 🎯 Overview

This project implements a robust filesystem checker similar to Unix's `fsck` utility, designed specifically for the xv6 filesystem. The checker can detect various types of filesystem corruption and optionally repair certain types of issues.

## 🔧 Features

### ✅ **Basic Checker (12 Checks)**

1. **Bad Inode Validation** - Ensures valid inode types
2. **Address Validation** - Checks direct and indirect block pointers
3. **Root Directory Integrity** - Validates root directory structure
4. **Directory Format** - Verifies . and .. entries
5. **Bitmap Consistency** - Ensures bitmap matches block usage
6. **Bitmap Usage** - Validates marked blocks are actually used
7. **Duplicate Direct Addresses** - Prevents block sharing violations
8. **Duplicate Indirect Addresses** - Prevents indirect block sharing
9. **Inode References** - Ensures in-use inodes are referenced
10. **Directory Inode Validity** - Validates directory inode references
11. **Reference Counts** - Ensures correct hard link counts
12. **Directory Links** - Prevents directory loops

### 🚀 **Advanced Features (2 Additional Checks)**

13. **Parent Directory Mismatch** - Validates parent-child relationships
14. **Directory Tree Integrity** - Ensures tree connectivity (no loops)

### 🔧 **Repair Mode**

- **Lost Inode Recovery** - Moves orphaned inodes to `lost_found` directory
- **Non-blocking Operation** - Continues processing even when errors are encountered

## 📊 Workflow Diagram

```mermaid
graph TD
    A[Start: xcheck filesystem.img] --> B{Parse Arguments}
    B -->|No args| C[Show Usage Error]
    B -->|Invalid file| D[Show File Not Found Error]
    B -->|Valid file| E[Memory Map Filesystem Image]

    E --> F[Initialize Structures]
    F --> G[Setup Superblock, Inodes, Bitmap]

    G --> H[Run Consistency Checks]

    H --> I[Check 1: Bad Inode Types]
    I --> J[Check 2: Bad Addresses]
    J --> K[Check 3: Root Directory]
    K --> L[Check 4: Directory Format]
    L --> M[Check 5: Bitmap Consistency]
    M --> N[Check 6: Bitmap Usage]
    N --> O[Check 7: Duplicate Direct Addresses]
    O --> P[Check 8: Duplicate Indirect Addresses]
    P --> Q[Check 9: Inode References]
    Q --> R[Check 10: Directory Inode Validity]
    R --> S[Check 11: Reference Counts]
    S --> T[Check 12: Directory Links]
    T --> U[Check 13: Parent Directory Mismatch]
    U --> V[Check 14: Directory Tree Integrity]

    V --> W{Any Errors Found?}
    W -->|Yes| X[Print Error Message]
    W -->|No| Y[Success: Exit Code 0]

    X --> Z{Repair Mode?}
    Z -->|Yes| AA[Repair Lost Inodes]
    Z -->|No| BB[Exit Code 1]

    AA --> CC[Move Orphaned Inodes to lost_found]
    CC --> DD[Exit Code 0]

    C --> EE[Exit Code 1]
    D --> EE

    style A fill:#e1f5fe
    style Y fill:#c8e6c9
    style X fill:#ffcdd2
    style AA fill:#fff3e0
```

## 🚀 Quick Start

### **Build the Project**

```bash
make
```

### **Basic Usage**

```bash
# Check filesystem consistency
./xcheck filesystem.img

# Repair lost inodes
./xcheck -r filesystem.img

# Check with verbose output
./xcheck filesystem.img 2>&1
```

### **Error Handling**

```bash
# No arguments
./xcheck
# Output: Usage: xcheck <file_system_image>

# File not found
./xcheck nonexistent.img
# Output: ERROR: image not found.
```

## 📁 Project Structure

```
filesystems-checker/
├── xcheck.c                    # Main implementation (750 lines)
├── include/fs.h               # xv6 filesystem structures
├── Makefile                   # Build system
├── README.md                  # This file
├── docs/                      # Documentation
│   ├── PROJECT.md             # Implementation details
│   ├── QUICK_REFERENCE.md     # Quick reference guide
│   ├── TESTING_GUIDE.md       # Testing instructions
│   └── ...
├── tests/                     # Test scripts
│   ├── test.sh                # Basic tests
│   ├── demo.sh                # Comprehensive demo
│   └── quick_test.sh          # Quick test suite
├── examples/                  # Example files and tools
│   ├── create_fs.py           # Filesystem image creator
│   ├── tools/mkfs.c           # C-based mkfs tool
│   └── *.img                  # Test filesystem images
└── xcheck                     # Compiled binary
```

## 🧪 Testing

### **Run Basic Tests**

```bash
make test
```

### **Run Comprehensive Demo**

```bash
./tests/demo.sh
```

### **Run Quick Test Suite**

```bash
./tests/quick_test.sh
```

## 📋 Error Messages

The checker detects 16 different types of filesystem corruption:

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

## 🔧 Technical Details

### **Architecture**

- **Memory-mapped I/O**: Uses `mmap()` for efficient filesystem access
- **Modular Design**: Each check implemented as separate function
- **Comprehensive Error Handling**: Specific error messages for each type of corruption
- **Type Safety**: Proper handling of unsigned integers and type conversions

### **Performance**

- **Memory Usage**: Uses memory mapping for efficient access
- **Time Complexity**: O(n) where n is the number of inodes and blocks
- **Space Complexity**: O(n) for tracking used blocks and inodes

## 📚 Documentation

- **[Project Details](docs/PROJECT.md)** - Comprehensive implementation guide
- **[Quick Reference](docs/QUICK_REFERENCE.md)** - Fast reference for common operations
- **[Testing Guide](docs/TESTING_GUIDE.md)** - Complete testing instructions

## 🏗️ Building

### **Requirements**

- GCC compiler
- Standard C library
- POSIX system calls (`mmap`, `open`, `stat`, etc.)
- Linux/Unix environment

### **Build Commands**

```bash
# Build the checker
make

# Clean build artifacts
make clean

# Run tests
make test
```

## 🎯 Use Cases

### **Filesystem Consistency Checking**

- Detect corruption after system crashes
- Validate filesystem integrity
- Identify orphaned files and directories

### **System Administration**

- Pre-boot filesystem validation
- Automated filesystem maintenance
- Recovery from filesystem corruption

### **Educational Purposes**

- Understanding filesystem internals
- Learning about filesystem consistency
- Studying xv6 filesystem structure

## License

This project is based on the OSTEP (Operating Systems: Three Easy Pieces) course material. Please refer to the original course for licensing information.

