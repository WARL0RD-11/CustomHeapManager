#include "HeapManager.h"  
#include "iostream"
#include "cstdio"   
#include "Windows.h" 
#include "assert.h"        

using namespace std;


HeapManager::HeapManager(void* HeapMemory, size_t HeapSize, size_t NumDescriptors)
	: m_pHeapMemory(HeapMemory), m_HeapSize(HeapSize), m_FreeList(nullptr)
{
    if (HeapMemory == nullptr) {
        printf("Error: Heap memory pointer is null in HeapManager constructor.\n");
        return;  // Exit early if memory is invalid
    }

    if (HeapSize == 0) {
        printf("Error: Heap size is zero in HeapManager constructor.\n");
        return;  // Exit early if heap size is invalid
    }

    // Log success of constructor call
    printf("HeapManager constructor called. HeapMemory: %p, HeapSize: %zu\n", HeapMemory, HeapSize);

    // Initialize the free list using the provided memory
    m_FreeList = reinterpret_cast<MemoryBlock*>(HeapMemory);
    m_FreeList->Size = HeapSize - sizeof(MemoryBlock);
    m_FreeList->IsFree = true;
    m_FreeList->Next = nullptr;
    m_FreeList->Prev = nullptr;

    printf("HeapManager initialized successfully.\n");
}

void HeapManager::SplitBlock(MemoryBlock* Block, size_t Size) 
{
    if (Block->Size > Size + sizeof(MemoryBlock) + s_MinumumToLeave) 
    {
        MemoryBlock* NewBlock = reinterpret_cast<MemoryBlock*>(reinterpret_cast<char*>(Block + 1) + Size);

        // Ensure block is within bounds of the heap
        if (!Contains(NewBlock) || reinterpret_cast<uintptr_t>(NewBlock) >= reinterpret_cast<uintptr_t>(m_pHeapMemory) + m_HeapSize) 
        {
            return;
        }

        NewBlock->Size = Block->Size - Size - sizeof(MemoryBlock);
        NewBlock->IsFree = true;
        NewBlock->Next = Block->Next;
        NewBlock->Prev = Block;

        if (Block->Next) 
        {
            Block->Next->Prev = NewBlock;
        }

        Block->Next = NewBlock;
        Block->Size = Size;
    }
}

void* HeapManager::alloc(size_t Size)
{
    if (this == nullptr) {
        printf("Error: HeapManager is null.\n");
        return nullptr;
    }
    MemoryBlock* Block = m_FreeList;

    while (Block) 
    {
        if (Block->IsFree && Block->Size >= Size) 
        { 
            SplitBlock(Block, Size);
            Block->IsFree = false;
            return reinterpret_cast<void*>(reinterpret_cast<char*>(Block + 1));
        }
        Block = Block->Next;
    }

    printf("HeapManager::alloc failed: No free block for size %zu\n", Size);
    return nullptr;

}

void* HeapManager::alloc(size_t Size, unsigned int Alignment)
{
    if (this == nullptr) {
        printf("Error: HeapManager is null.\n");
        return nullptr;
    }

    MemoryBlock* Block = m_FreeList;

    while (Block) 
    {
        if (Block->IsFree && Block->Size >= Size) 
        {
            uintptr_t BaseAddress = reinterpret_cast<uintptr_t>(Block + 1);
            uintptr_t AlignedAddress = (BaseAddress + Alignment - 1) & ~(Alignment - 1);
            size_t Padding = AlignedAddress - BaseAddress;

            size_t totalSizeNeeded = Size + Padding;
            if (Block->Size >= totalSizeNeeded) 
            {
                if (Padding > 0) 
                {
                    SplitBlock(Block, Padding);
                    Block = Block->Next; 
                }
                SplitBlock(Block, Size);
                Block->IsFree = false;
                return reinterpret_cast<void*>(AlignedAddress);
            }
        }
        Block = Block->Next;
    }
    printf("HeapManager::alloc failed: No free block for size %zu\n", Size);
    return nullptr;
}

void HeapManager::DisplayHeap()
{
    MemoryBlock* Block = m_FreeList;
    cout << "Heap Memory Blocks:" << endl;
    while (Block)
    {
        cout << "Block Address: " << Block << " | Size: " << Block->Size << " | Free: " << (Block->IsFree ? "Yes" : "No") << endl;
        Block = Block->Next;
    }
}

void HeapManager::Collect()
{
    MemoryBlock* Block = m_FreeList;
    while (Block) {
        if (Block->IsFree) 
        {
            Coalesce(Block);
        }
        Block = Block->Next;
    }
}

bool HeapManager::Free(void* ptr)
{
    if (!ptr)
    {
        return false;
    }

    MemoryBlock* Block = reinterpret_cast<MemoryBlock*>(reinterpret_cast<char*>(ptr) - sizeof(MemoryBlock));
    if (!Contains(Block))
    {
        return false;
    }

    Block->IsFree = true;
    Coalesce(Block);

    return true;
}

void HeapManager::Coalesce(MemoryBlock* Block)
{
    if (!Contains(Block))
    {
        return;
    }

    if (Block->Next && Contains(Block->Next) && Block->Next->IsFree) 
    {
        Block->Size += sizeof(MemoryBlock) + Block->Next->Size;
        Block->Next = Block->Next->Next;

        if (Block->Next) 
        {
            Block->Next->Prev = Block;
        }
    }

    if (Block->Prev && Contains(Block->Prev) && Block->Prev->IsFree) 
    {
        Block->Prev->Size += sizeof(MemoryBlock) + Block->Size;
        Block->Prev->Next = Block->Next;

        if (Block->Next) 
        {
            Block->Next->Prev = Block->Prev;
        }
    }
}

size_t HeapManager::GetLargestFreeBlock()
{
    size_t LargestSize = 0;
    MemoryBlock* Block = m_FreeList;
    while (Block)
    {
        if (Block->IsFree && Block->Size > LargestSize)
        {
            LargestSize = Block->Size;
        }
        Block = Block->Next;
    }
    return LargestSize;
}

bool HeapManager::Contains(void* ptr)
{
    uintptr_t start = reinterpret_cast<uintptr_t>(m_pHeapMemory);
    uintptr_t end = start + m_HeapSize;
    uintptr_t address = reinterpret_cast<uintptr_t>(ptr);
    return address >= start && address < end;
}

bool HeapManager::IsAllocated(void* ptr)
{
    MemoryBlock* Block = reinterpret_cast<MemoryBlock*>(reinterpret_cast<char*>(ptr) - sizeof(MemoryBlock));
    return !Block->IsFree;
}

void HeapManager::ShowFreeBlocks()
{
    MemoryBlock* Block = m_FreeList;
    std::cout << "Free Blocks:\n";
    while (Block) 
    {
        if (Block->IsFree) 
        {
            std::cout << "Block Size: " << Block->Size << "\n";
        }
        Block = Block->Next;
    }
}

void HeapManager::ShowOutstandingAllocations()
{
    MemoryBlock* Block = m_FreeList;
    std::cout << "Outstanding Allocations:\n";
    while (Block) 
    {
        if (!Block->IsFree) 
        {
            std::cout << "Allocated Block Size: " << Block->Size << "\n";
        }
        Block = Block->Next;
    }
}

void* HeapManager::Alignment(void* Address, unsigned int Alignment, size_t& Padding)
{
    uintptr_t BaseAddress = reinterpret_cast<uintptr_t>(Address);
    uintptr_t Misalignment = BaseAddress % Alignment;
    Padding = (Misalignment == 0) ? 0 : Alignment - Misalignment;
    return reinterpret_cast<void*>(BaseAddress + Padding);
}
