#include "BitArray.h"
#include <cassert>
#include <cstring> 
#include <intrin.h> 

BitArray::BitArray(size_t i_NumBits)
    : m_Size(i_NumBits), m_NumElements((i_NumBits + 7) / 8) 
{
    m_BitArray = new uint8_t[m_NumElements];
    ClearAll();
}

BitArray::~BitArray()
{
    delete[] m_BitArray; 
}

bool BitArray::GetFirstClearBit(size_t& o_Index) const
{
    for (size_t byteIndex = 0; byteIndex < m_NumElements; ++byteIndex)
    {
        uint8_t currentByte = m_BitArray[byteIndex];

        if (currentByte != 0xFF)
        {
            unsigned long bitIndex;
            if (_BitScanForward(&bitIndex, ~currentByte))
            {
                o_Index = byteIndex * 8 + bitIndex;
                if (o_Index < m_Size)
                    return true;
            }
        }
    }

    return false; 
}

bool BitArray::IsBitSet(size_t i_Index) const
{
    assert(i_Index < m_Size);
    size_t byteIndex = i_Index / 8;
    size_t bitOffset = i_Index % 8;
    return (m_BitArray[byteIndex] & (1 << bitOffset)) != 0;
}

void BitArray::SetBit(size_t i_Index)
{
    assert(i_Index < m_Size);
    size_t byteIndex = i_Index / 8;
    size_t bitOffset = i_Index % 8;
    m_BitArray[byteIndex] |= (1 << bitOffset);
}

void BitArray::ClearBit(size_t i_Index)
{
    assert(i_Index < m_Size); 
    size_t byteIndex = i_Index / 8;
    size_t bitOffset = i_Index % 8;
    m_BitArray[byteIndex] &= ~(1 << bitOffset);
}

void BitArray::ClearAll()
{
    std::memset(m_BitArray, 0, m_NumElements);
}

size_t BitArray::GetBitCount() const
{
    return m_Size; 
}
