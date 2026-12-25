# Custom Heap Manager

**A standalone C++ memory-management system exploring the allocator fundamentals behind game engines and performance-sensitive applications.**

[![Language: C++](https://img.shields.io/badge/Language-C%2B%2B-00599C?logo=cplusplus&logoColor=white)](Heap_Manager/)
[![Platform: Windows](https://img.shields.io/badge/Platform-Windows-0078D4)](Heap_Manager.sln)
[![License: MIT](https://img.shields.io/badge/License-MIT-green)](LICENSE)

## Overview

Custom Heap Manager is a systems-programming project built to explore what happens beneath conventional memory allocation APIs. Instead of treating memory as an opaque resource, the implementation manages a caller-provided memory region, tracks block ownership, handles allocation and deallocation, and explores strategies for controlling fragmentation and metadata overhead.

The project combines a variable-size heap allocator, three fixed-size allocation pools, bit-level allocation tracking, and experimental C/C++ allocation hooks.

**My focus:** low-level memory architecture, pointer arithmetic, allocation policies, fragmentation management, and the engineering trade-offs behind predictable memory usage.

> This is an educational allocator implementation, not a production-ready replacement for the C or C++ runtime allocator.

## System architecture

```mermaid
flowchart TD
    A["Caller-provided memory region"] --> B["HeapManager"]
    B --> C["Variable-size blocks"]
    B --> D["Fixed-size allocator backing storage"]
    D --> E["16-byte pool"]
    D --> F["32-byte pool"]
    D --> G["96-byte pool"]
    E --> H["BitArray bookkeeping"]
    F --> H
    G --> H
    C --> I["Block splitting and coalescing"]
    J["Allocation hooks"] --> C
    J --> E
    J --> F
    J --> G
```

The central heap owns the managed memory region. Fixed-size allocator storage is carved from that region, while the allocation hooks select the relevant allocation path. Each fixed-size allocator maintains its own occupancy bitmap.

## Core systems

### 1. General-purpose heap allocator

**Challenge:** Variable-sized requests require a way to identify available memory, preserve unused space, and track the boundaries of active allocations.

**Engineering decision:** I chose an in-place, doubly linked block representation rather than a separately allocated descriptor pool. Each `MemoryBlock` header stores its payload size, free/allocated state, and links to neighboring blocks.

**Implementation**
- Initializes a caller-provided memory region as a free block.
- Traverses the block list using a first-fit allocation policy.
- Splits sufficiently large free blocks, retaining room for a new block header and useful remaining payload.
- Marks blocks as allocated or free and maintains neighboring links.
- Provides an experimental aligned-allocation overload and heap inspection utilities.

**Engineering impact:** The allocator makes memory ownership and available block sizes explicit, providing the foundation for reusable allocation, fragmentation recovery, and inspection.

Source: [HeapManager.h](Heap_Manager/HeapManager.h) · [HeapManager.cpp](Heap_Manager/HeapManager.cpp)

### 2. Fixed-size allocation pools

**Challenge:** Repeated small allocations do not necessarily need the flexibility or bookkeeping of variable-size allocation.

**Engineering decision:** I introduced dedicated size classes, trading reserved pool capacity and potential internal fragmentation for a simpler, uniform block-allocation path.

| Block size | Block count | Reserved payload |
| ---: | ---: | ---: |
| 16 bytes | 100 | 1,600 bytes |
| 32 bytes | 200 | 6,400 bytes |
| 96 bytes | 400 | 38,400 bytes |
| **Total** | **700** | **46,400 bytes** |

The figures above are derived from the initialization code and exclude allocator metadata and object overhead.

```mermaid
flowchart TD
    A["malloc(size)"] --> B{"Requested size"}
    B -->|"Up to 16 bytes"| C["16-byte pool"]
    B -->|"17–32 bytes"| D["32-byte pool"]
    B -->|"33–96 bytes"| E["96-byte pool"]
    B -->|"Over 96 bytes"| F["General heap"]
    C --> G["Find first clear bit"]
    D --> G
    E --> G
    G --> H{"Free block available?"}
    H -->|"Yes"| I["Mark occupied and return block"]
    H -->|"No"| J["Return nullptr"]
```

The routing diagram assumes the memory system has been initialized successfully. A selected pool returning `nullptr` does not currently trigger automatic fallback to the next size class or the general heap.

**Engineering impact:** Suitable small allocations can reuse predefined blocks without splitting variable-size heap regions for every request. Allocation cost still depends on the bitmap search.

Source: [FixedSizeAllocator.cpp](Heap_Manager/FixedSizeAllocator.cpp) · [MemorySystem.cpp](Heap_Manager/MemorySystem.cpp) · [Allocators.cpp](Heap_Manager/Allocators.cpp)

### 3. Fragmentation and coalescing

**Challenge:** Total free memory is not the same as the largest available contiguous region. Repeated allocation and deallocation can leave a heap unable to satisfy larger requests despite having free space.

**Engineering decision:** I implemented coalescing to consolidate neighboring free blocks without moving active allocations.

```text
Before coalescing:

[ FREE: A ] [ FREE: B ] [ ALLOCATED ] [ FREE: C ]

After coalescing:

[     FREE: A + B + reclaimed header     ] [ ALLOCATED ] [ FREE: C ]
```

- `Free()` marks the corresponding block free and invokes coalescing.
- `Collect()` traverses the heap and attempts to merge neighboring free blocks.
- `GetLargestFreeBlock()` reports the largest free payload.

**Engineering impact:** Adjacent free regions can be recovered as larger contiguous blocks without increasing heap capacity or relocating live allocations. Free blocks separated by active allocations cannot be combined.

Source: [HeapManager.cpp](Heap_Manager/HeapManager.cpp)

### 4. Bit-level allocation tracking

**Challenge:** Each fixed-size block needs only an occupied/free flag, so storing a larger independent value for every block would increase bookkeeping storage.

**Engineering decision:** I created a packed `BitArray` that represents each allocation state with one bit.

- Stores flags in a byte array using `(N + 7) / 8` bytes for `N` bits.
- Uses masks to set, clear, and query individual bits.
- Scans bytes for available entries and uses the MSVC `_BitScanForward` intrinsic to locate a clear bit.
- Maps the selected bit index to the block address using `base + index * blockSize`.

**Engineering impact:** Provides compact allocation-state metadata and a reusable bookkeeping utility for the fixed-size allocators. This reduces raw flag storage without implying constant-time allocation or measured speedups.

Source: [BitArray.h](Heap_Manager/BitArray.h) · [BitArray.cpp](Heap_Manager/BitArray.cpp)

## Engineering trade-offs

| Decision | Benefit | Trade-off |
| --- | --- | --- |
| In-place block headers | Direct access to allocation metadata | Headers consume part of the managed region |
| First-fit search | Straightforward allocation policy | Search may traverse many blocks |
| Fixed-size pools | Uniform allocation blocks | Reserved capacity and internal fragmentation |
| Coalescing | Recovers contiguous free memory | Collection and merging introduce processing work |
| Packed bitmaps | Compact occupancy tracking | Finding a free entry requires a search |

These decisions illustrate why allocator design depends on allocation patterns, memory budgets, and workload requirements rather than a single universally optimal strategy.

## Repository structure

```text
CustomHeapManager/
├── Heap_Manager.sln
├── Heap_Manager/
│   ├── HeapManager.h / .cpp         # General heap and block management
│   ├── FixedSizeAllocator.h / .cpp  # Fixed-size pools
│   ├── BitArray.h / .cpp            # Packed occupancy tracking
│   ├── MemorySystem.h / .cpp        # Initialization and cleanup
│   ├── Allocators.cpp              # Experimental allocation hooks
│   ├── HeapManagerProxy.h          # HeapManager API wrappers
│   ├── main.cpp                    # Allocation test harness
│   └── Heap_Manager.vcxproj          # Visual Studio project
└── LICENSE
```

## Build and run

### Requirements

- Windows
- Visual Studio 2022 with the **Desktop development with C++** workload
- MSVC v143 toolset and Windows SDK 10

```bash
git clone https://github.com/WARL0RD-11/CustomHeapManager.git
cd CustomHeapManager
```

1. Open [Heap_Manager.sln](Heap_Manager.sln) in Visual Studio.
2. Select the **Debug | x64** configuration.
3. Build the solution, then launch the console application from Visual Studio.

The supplied harness creates a 1 MiB backing region using the Windows process heap, initializes the memory system, and exercises randomized allocation/free operations, collection, and a larger subsequent allocation. Debug builds also request CRT memory-leak reporting.

The repository includes this test harness for exercising allocator behavior. No verified performance benchmarks are provided.

## Public interfaces

| Interface | Purpose |
| --- | --- |
| `HeapManager::alloc(size)` | Allocate variable-sized memory |
| `HeapManager::Free(ptr)` | Return a heap allocation |
| `HeapManager::Collect()` | Attempt to merge neighboring free blocks |
| `HeapManager::GetLargestFreeBlock()` | Inspect largest available contiguous payload |
| `HeapManager::DisplayHeap()` | Display block metadata |
| `HeapManager::ShowOutstandingAllocations()` | Inspect occupied heap blocks |
| `FixedSizeAllocator::alloc()` / `free(ptr)` | Allocate or return fixed-size blocks |
| `InitializeMemorySystem()` / `DestroyMemorySystem()` | Manage memory-system lifetime |

## Current limitations and future improvements

This project is intended to demonstrate allocator fundamentals and engineering trade-offs. Before using it as a general-purpose allocator, I would prioritize:

- Validating pointer ownership, block boundaries, alignment, minimum heap size, size arithmetic, and double-free handling.
- Correcting and testing the aligned-allocation path, including power-of-two alignment and padding/header placement.
- Adding pool-exhaustion fallback and initialization-failure cleanup.
- Making allocation hooks and test allocation/deallocation pairs consistently conform to the expected C/C++ semantics. In particular, array allocation currently uses a separate aligned allocation path, and the test harness mixes `malloc` with `delete[]` during cleanup.
- Adding focused allocator correctness tests, fragmentation workloads, and comparative performance benchmarks.
- Investigating thread safety and portability.

The constructor accepts a descriptor-count parameter, but the current implementation uses embedded block headers and does not implement a separate descriptor pool. No production-readiness, thread-safety, or benchmark claims are made.

## Relevance to game engine programming

This project explores the foundational concerns behind engine allocators, object pools, custom containers, and allocation-heavy gameplay systems: predictable allocation behavior, memory budgets, data representation, resource ownership, and the cost of runtime allocation.

It complements my Unreal Engine gameplay work by demonstrating the underlying C++ systems knowledge needed to reason about memory behavior beyond engine-managed objects.

## Author

**Nishant Verma — Gameplay & Systems Programmer**

[Portfolio](https://nishantverma11-portfolio.vercel.app/) · [GitHub](https://github.com/WARL0RD-11) · [LinkedIn](https://www.linkedin.com/in/nishant-verma-bb40b2247/)

## License

Released under the [MIT License](LICENSE).
