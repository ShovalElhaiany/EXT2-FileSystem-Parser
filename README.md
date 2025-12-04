# 🧩 EXT2 Filesystem Parser  
*A low-level educational project exploring the internals of the Linux EXT2 filesystem.*

This project was written as part of Infinity Labs’ **Cyber Research** program.  
It demonstrates how EXT2 works under the hood by implementing a raw filesystem parser in C — including direct block reading, inode inspection, path resolution, permission manipulation, and file extraction.

The project interacts with EXT2 as a **RAW binary filesystem**, without relying on OS utilities or high-level libraries.

---

## 📁 Project Structure

```

ext2/
├── ext2.c               # Implementation of the EXT2 parser
├── ext2.h               # Public API header
├── linux_ext2_fs.h      # Official EXT2 on-disk structure definitions
├── ext2_test.c          # Basic tests
├── ext2_test2.c         # Advanced tests
└── test_filesystem.ext2 # Sample filesystem image for testing

```

---

## 🔍 Features Implemented

### ✔ Open & Close EXT2 Filesystem
- Opens a raw EXT2 filesystem from disk or from a `.ext2` image  
- Loads superblock & group descriptors  
- Validates EXT2 metadata layout

### ✔ Path → Inode Resolution
`EXT2GetFileInode()`  
- Implements EXT2 directory traversal  
- Parses directory entries (`ext2_dir_entry`)  
- Resolves paths like:  
```

/folder/subfolder/file.txt

````

### ✔ Read File Data by Inode
`EXT2ReadBytes()`  
- Loads file contents directly from disk blocks  
- Supports:
- Direct blocks  
- Single indirect blocks  
- (If implemented) double / triple indirect  
- Handles arbitrary file offset and size

### ✔ Retrieve File Size
`EXT2GetFileSize()`  
- Reads inode metadata  
- Returns file size in bytes  
- Helps validate block allocation

### ✔ Modify File Permissions
`EXT2Chmod()`  
- Edits the inode’s mode bits  
- Demonstrates how permissions are stored on disk  
- Useful for *forensic* or *educational* file-system manipulation

### ✔ Read Raw Inode Structure
`EXT2ReadInode()`  
- Loads inode from correct block group  
- Useful for debugging & understanding EXT2 layout

---

## 🧠 Learning Objectives

This project was designed to teach:

- How EXT2 organizes data:
- Superblock  
- Block groups  
- Bitmaps  
- Inodes  
- Directory entries  
- Data blocks  
- How files are represented at disk level  
- How a Linux FS can be parsed manually using low-level C I/O  
- How permissions, metadata, and links work internally  
- How file content is resolved from its inode  

This is fundamental knowledge for:
- Operating Systems  
- Forensics  
- File recovery tools  
- Low-level security research  
- Kernel development  
- Malware development that interacts with disk formats  

---

## ▶️ Usage Example

### Open filesystem:
```c
ext2_t *fs = EXT2OpenFS("test_filesystem.ext2");
````

### Locate inode of a file:

```c
int inode = EXT2GetFileInode(fs, "/etc/passwd");
```

### Read file data:

```c
char buffer[1024];
EXT2ReadBytes(fs, inode, buffer, sizeof(buffer));
```

### Get file size:

```c
int size = EXT2GetFileSize(fs, inode);
```

### Change file permissions:

```c
EXT2Chmod(fs, inode, 0755);
```

### Cleanup:

```c
EXT2CloseFS(fs);
```

---

## 🧪 Testing

Two test files are included:

```bash
gcc ext2.c ext2_test.c -o ext2_test.out
./ext2_test.out
```

`test_filesystem.ext2` is a sample EXT2 image used for parsing and validation.

---

## ⚠️ Notes & Disclaimer

* The implementation works directly on **raw EXT2 structures**, not on mounted filesystems.
* Some EXT2 features (e.g., journaling in EXT3/EXT4) are not relevant here.
* For educational & research purposes only.

---

## 📬 About the Project

Developed as part of the **Infinity Labs Cyber Research Program**, focusing on:

* Operating system internals
* Low-level parsing
* Filesystem architecture
* Secure coding
* Reverse-engineering concepts
