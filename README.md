# File Backup and Deduplication Tool

EECE 7205 – Iteration 4

A C++ command-line backup tool (`dedupctl`) that reduces redundant storage using whole-file deduplication, fixed-size chunking, and content-defined chunking (CDC). The application supports algorithm comparison, backup, restoration, and SHA-256 integrity verification.

### Team Members

- Michael Choi
- Amy Ziccarello
- Lingtong Ge

## 1. Build and Execution

### Requirements

- C++17-compatible compiler
- CMake 3.15+ (optional)
- No external libraries required

### Compilation

```bash
git clone https://github.com/mfchoi0419/file-backup-deduplication.git
cd file-backup-deduplication
```

Using g++:

```bash
g++ -std=c++17 -Wall -Wextra -O2 -Iinclude src/*.cpp -o dedupctl
```

Alternatively, using CMake:

```bash
cmake -S . -B build
cmake --build build
```

For CMake builds, adjust the executable path accordingly.

### Usage

```bash
# Generate sample dataset
./dedupctl gen corpus

# Compare all three strategies
./dedupctl compare corpus

# Backup using CDC (default)
./dedupctl backup corpus store

# Backup using a specific strategy
./dedupctl backup corpus store_whole --strategy whole
./dedupctl backup corpus store_fixed --strategy fixed
./dedupctl backup corpus store_cdc --strategy cdc

# Restore files
./dedupctl restore store restored

# Verify restored files (macOS/Linux)
diff -r corpus restored
echo $?

# Display file information
./dedupctl info <file>
```

A `diff` exit code of 0 indicates successful file comparison.

## 2. Deduplication Strategies

| Strategy | Description | Limitation |
|---|---|---|
| Whole-File | Hashes entire files | Only detects exact file duplicates |
| Fixed-Size | Divides files into 8 KiB chunks | Sensitive to boundary shifts |
| CDC | Uses a rolling hash to determine variable chunk boundaries | Additional computational overhead |

CDC improves resistance to insertions and deletions but does not necessarily achieve the highest savings on every dataset.

## 3. Architecture and Source Files

| File | Purpose |
|---|---|
| `src/main.cpp` | CLI and error handling |
| `src/sha256.cpp` | SHA-256 hashing |
| `src/chunker.cpp` | Chunking algorithms |
| `src/hash_index.cpp` | Hash index and storage management |
| `src/dedup_engine.cpp` | Deduplication, backup, and restoration |
| `include/` | Header files |
| `CMakeLists.txt` | Build configuration |

### Data Structures

- Vector: File contents and chunk references.
- Hash Map: Efficient duplicate detection.
- Bloom Filter: Reduces unnecessary hash map lookups.
- Manifest: Stores metadata and chunk references for restoration.

## 4. Complexity Analysis

Let:

- B = Total input bytes
- n = Number of files
- C = Total chunks
- U = Unique chunks

| Strategy | Expected Time | Space Upper Bound |
|---|---|---|
| Whole-File | O(B + n) | O(B + n) |
| Fixed-Size | O(B + n + C) | O(B + n + C) |
| CDC | O(B + n + C) | O(B + n + C) |

These estimates assume average constant-time hash map operations and constant-time rolling hash updates, excluding filesystem and sorting overhead.

The hash index requires O(U) space.

## 5. Experimental Results

### Sample Corpus (8 Files, 2.75 MiB)

| Strategy | Physical Size | Savings | Unique Chunks | Time |
|---|---|---|---|---|
| Whole-File | 2.25 MiB | 18.18% | 7 | 34.6 ms |
| Fixed-Size | 1.30 MiB | 52.84% | 167 | 28.0 ms |
| CDC | 1.07 MiB | 61.17% | 121 | 29.6 ms |

### Larger Dataset (100 Files, 100 MiB)

| Strategy | Physical Size | Savings | Unique Chunks | Time |
|---|---|---|---|---|
| Whole-File | 50 MiB | 50.00% | 50 | 977.9 ms |
| Fixed-Size | 50 MiB | 50.00% | 6400 | 976.0 ms |
| CDC | 50 MiB | 50.00% | 5030 | 1054.2 ms |

These timings represent individual comparison runs on macOS with an Apple M1 Pro using C++17 and `-O2` optimization.

### Reproducing Results

```bash
./dedupctl gen corpus
./dedupctl compare corpus
```

Generate the larger dataset on macOS/Linux using a new or empty directory:

```bash
mkdir -p tests/large

for i in $(seq 1 50); do
    dd if=/dev/urandom of=tests/large/file_${i}.bin bs=1048576 count=1
    cp tests/large/file_${i}.bin tests/large/copy_${i}.bin
done

./dedupctl compare tests/large
```

Random content may produce different CDC chunk counts.

### Correctness Testing

| ID | Test Case | Result |
|---|---|---|
| T1 | Identical files | PASS |
| T2 | Unique files | PASS |
| T3 | Partially duplicated files | PASS |
| T4 | File insertion | PASS |
| T5 | Empty file | PASS |
| T6 | Empty directory | PASS |
| T7 | Small file | PASS |
| T8 | Incomplete final chunk | PASS |
| T9 | Invalid directory | PASS |
| T10 | Backup and restoration | PASS |
| T11 | Larger dataset | PASS |

**Result: 11/11 tests passed.**

All valid restoration tests achieved 100% SHA-256 verification accuracy and passed independent byte-for-byte comparisons.

## 6. Iteration 4 Improvements

- Implemented content-defined chunking.
- Expanded algorithm comparison and performance testing.
- Completed eleven correctness tests.
- Verified restoration across all three strategies.
- Corrected CMake header discovery.
- Improved restoration input validation and error handling.
- Completed regression testing.

Restoration validation fix: [ab34f11](https://github.com/mfchoi0419/file-backup-deduplication/commit/ab34f117a8068fdf6c190ecf17990bd58d7eafaa)

## 7. Known Limitations

- Input files are loaded into memory.
- Storage measurements exclude metadata and filesystem overhead.
- Deduplication effectiveness depends on the dataset.
- SHA-256 collisions are not independently resolved.
- Comparison conclusions are currently hardcoded.
- Corrupted backup data and cross-platform execution have not been exhaustively tested.

### Future Improvements

- Streaming file processing.
- Dynamic comparison conclusions.
- Expanded error handling and scalability testing.
