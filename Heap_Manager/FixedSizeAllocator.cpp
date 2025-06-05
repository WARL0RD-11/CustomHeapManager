#include "FixedSizeAllocator.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

FixedSizeAllocator::FixedSizeAllocator(size_t i_BlockSize, size_t i_NumBlocks, void* i_pMemory)
    : m_BlockSize(i_BlockSize), m_NumBlocks(i_NumBlocks), m_pMemory(i_pMemory), m_BitArray(i_NumBlocks) 
{
    assert(m_BlockSize > 0 && m_NumBlocks > 0 && m_pMemory != nullptr);
    m_BitArray.ClearAll();
    printf("FixedSizeAllocator initialized: BlockSize = %zu, NumBlocks = %zu\n", i_BlockSize, i_NumBlocks);
}

FixedSizeAllocator::~FixedSizeAllocator() 
{
#ifdef _DEBUG
    for (size_t i = 0; i < m_NumBlocks; ++i) 
    {
        if (m_BitArray.IsBitSet(i)) 
        {
            printf("Memory leak detected: Block %zu is still allocated.\n", i);
        }
    }
#endif
}

void* FixedSizeAllocator::alloc() 
{
    size_t index;
    if (m_BitArray.GetFirstClearBit(index)) 
    {
        m_BitArray.SetBit(index);
        return static_cast<char*>(m_pMemory) + index * m_BlockSize;
    }
    return nullptr; // No free blocks
}

void FixedSizeAllocator::free(void* ptr) 
{
    uintptr_t start = reinterpret_cast<uintptr_t>(m_pMemory);
    uintptr_t end = start + m_BlockSize * m_NumBlocks;
    uintptr_t address = reinterpret_cast<uintptr_t>(ptr);

    assert(address >= start && address < end && "Pointer out of range");

    size_t index = (address - start) / m_BlockSize;
    m_BitArray.ClearBit(index);
}

bool FixedSizeAllocator::isAllocated(void* ptr) const 
{
    uintptr_t start = reinterpret_cast<uintptr_t>(m_pMemory);
    uintptr_t end = start + m_BlockSize * m_NumBlocks;
    uintptr_t address = reinterpret_cast<uintptr_t>(ptr);

    if (address < start || address >= end) 
    {
        return false;
    }

    size_t index = (address - start) / m_BlockSize;
    return m_BitArray.IsBitSet(index);
}
