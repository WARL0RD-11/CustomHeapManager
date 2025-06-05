#include "MemorySystem.h"
#include "HeapManager.h"
#include "FixedSizeAllocator.h"
#include <cstdio>

// Global variables for memory system
 HeapManager* s_pHeapManager = nullptr;
 FixedSizeAllocator* s_pAllocators[3] = { nullptr, nullptr, nullptr };

bool InitializeMemorySystem(void* i_pHeapMemory, size_t i_sizeHeapMemory, unsigned int i_OptionalNumDescriptors) 
{
    printf("Initializing Memory System...\n");

    // Check if the memory passed to HeapManager is valid
    if (i_pHeapMemory == nullptr || i_sizeHeapMemory == 0) 
    {
        printf("Error: Invalid memory pointer or heap size.\n");
        return false;
    }

    // Initialize HeapManager
    s_pHeapManager = new HeapManager(i_pHeapMemory, i_sizeHeapMemory, i_OptionalNumDescriptors);
    if (!s_pHeapManager) 
    {
        printf("Error: Failed to initialize HeapManager.\n");
        return false;
    }

    // Log HeapManager initialization success
    printf("HeapManager successfully created at: %p\n", s_pHeapManager);

    // Allocate memory for FixedSizeAllocators
    void* blockMemory = s_pHeapManager->alloc(16 * 100);
    if (!blockMemory) 
    {
        printf("Failed to allocate memory for FixedSizeAllocator (16-byte blocks).\n");
        return false;
    }
    s_pAllocators[0] = new FixedSizeAllocator(16, 100, blockMemory);

    blockMemory = s_pHeapManager->alloc(32 * 200);
    if (!blockMemory) 
    {
        printf("Failed to allocate memory for FixedSizeAllocator (32-byte blocks).\n");
        return false;
    }
    s_pAllocators[1] = new FixedSizeAllocator(32, 200, blockMemory);

    blockMemory = s_pHeapManager->alloc(96 * 400);
    if (!blockMemory) 
    {
        printf("Failed to allocate memory for FixedSizeAllocator (96-byte blocks).\n");
        return false;
    }
    s_pAllocators[2] = new FixedSizeAllocator(96, 400, blockMemory);

    printf("Memory System Initialized Successfully.\n");
    return true;
}

void Collect() 
{
    s_pHeapManager->Collect();
}

void DestroyMemorySystem() 
{
    printf("Destroying Memory System...\n");
    for (auto& allocator : s_pAllocators) {
        delete allocator;
        allocator = nullptr;
    }
    if (s_pHeapManager) 
    {
        delete s_pHeapManager;
        s_pHeapManager = nullptr;
        printf("HeapManager destroyed successfully.\n");
    }
    else 
    {
        printf("HeapManager was already null.\n");
    }
}
