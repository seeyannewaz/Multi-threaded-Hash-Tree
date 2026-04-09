# Multi-threaded Hash Tree

A multi-threaded C program that computes the hash value of a file using a complete binary tree of threads. The program uses a 32-bit unsigned hash based on the Jenkins `one_at_a_time` hash function.

## Overview

Large files can take a long time to hash sequentially. This program speeds up hashing by splitting the file into blocks and assigning work across multiple threads. Each thread hashes its assigned block range, and parent threads combine their own hash with the hash values returned by their child threads until the root thread produces the final file hash.

## How it works

- The input file is divided into 4096-byte blocks.
- If the file has `n` blocks and the program creates `m` threads, each thread is assigned `n / m` consecutive blocks.
- Threads are organized as a complete binary tree.
- Thread numbering follows:
  - left child of thread `i` = `2*i + 1`
  - right child of thread `i` = `2*i + 2`
- Leaf threads compute the hash of their assigned blocks and return the value to their parent using `pthread_exit()`.
- Interior threads compute the hash of their own assigned blocks, wait for child hashes, concatenate the hash strings in the required order, and hash that concatenated string.
- The root thread returns the final hash value for the file.

## Requirements

- GCC with pthread support
- Unix/Linux environment
- Source file must be named `htree.c`

## Compile

Compile exactly like this:

```bash
gcc htree.c -o htree -Wall -Werror -std=gnu99 -pthread
```
The program should compile with no warnings or errors.

## Run

### Usage:
```bash
./htree filename num_threads
```

Where:

filename is the input file to hash
num_threads is the number of threads to create
Example:
```bash
./htree input.txt 4
Suggested development environment
```

A typical implementation may use:

fstat() to determine file size
mmap() to read the file efficiently
sprintf() to convert an unsigned integer hash value to a string before concatenation
POSIX threads for thread creation and synchronization
Experimental study

For each input file, measure the runtime using these thread counts:

1
4
16
32
64
128
256

You should produce:

A graph of time vs. number of threads
A graph of speedup vs. number of threads

Speedup is defined as:

speedup = (time taken for single thread) / (time taken for n threads)

You can then understand the observed speedup behavior.

## Running with many threads

If you need to run with 256 threads, increase the process/thread limit first:
```bash
ulimit -u 256
```

Error handling

The program handles errors carefully and should not:

core dump
hang indefinitely
terminate unexpectedly on bad input

The program checks the return values of system and library calls and print understandable error messages when something fails.