# Module 6 Assignment 1 — Virtual Memory Concepts and Challenges

This C++ simulator translates 32-bit virtual addresses using 4 KiB pages,
a two-level page table per process, and a shared four-entry LRU TLB.
Clock handles page replacement across 16 physical frames.

## Build

    g++ -std=c++17 -Wall -Wextra -Wpedantic -Wconversion main.cpp -o simulator

## Run

Each input line contains a decimal process ID and a hexadecimal virtual address.
For example, 1 0x1004 accesses virtual address 0x1004 for process 1.

| Command | Test | Expected result |
|---|---|---|
| `./simulator pid_test.txt` | Process isolation | 2 hits, 2 misses, 2 faults, 0 evictions |
| `./simulator eviction_test.txt` | Cross-process Clock eviction | 0 hits, 18 misses, 18 faults, 2 evictions |
| `./simulator tlb_lru_test.txt` | TLB replacement | 2 hits, 6 misses, 5 faults, 0 evictions |

Hits and misses refer to the TLB. Evictions count physical pages removed by Clock.
