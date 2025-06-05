#include "HeapManager.h"
#include "FixedSizeAllocator.h"
#include "HeapManagerProxy.h"
#include "stdio.h"
#include "inttypes.h"
#include "malloc.h"

extern FixedSizeAllocator* s_pAllocators[3];
extern HeapManager* s_pHeapManager;

void* __cdecl malloc(size_t i_size) 
{
    if (i_size <= 16 && s_pAllocators[0] != nullptr) return s_pAllocators[0]->alloc();
    if (i_size <= 32 && s_pAllocators[1] != nullptr) return s_pAllocators[1]->alloc();
    if (i_size <= 96 && s_pAllocators[2] != nullptr) return s_pAllocators[2]->alloc();
    return s_pHeapManager->alloc(i_size);
}

void  __cdecl free(void* i_ptr) 
{
    // Loop through FixedSizeAllocators explicitly
    for (int i = 0; i < 3; ++i) {
        if (s_pAllocators[i] && s_pAllocators[i]->isAllocated(i_ptr)) 
        {
            s_pAllocators[i]->free(i_ptr);
            return;
        }
    }
    // If not managed by FixedSizeAllocator, free using HeapManager
    HeapManagerProxy::free(s_pHeapManager, i_ptr);
}

void* operator new(size_t i_size)
{
    // replace with calls to your HeapManager or FixedSizeAllocators
    printf("new %zu\n", i_size);
    if (s_pHeapManager)
    {
        return s_pHeapManager->alloc(i_size);
    }
    return _aligned_malloc(i_size, 4);
}

void operator delete(void* i_ptr)
{
    // replace with calls to your HeapManager or FixedSizeAllocators
    printf("delete 0x%" PRIXPTR "\n", reinterpret_cast<uintptr_t>(i_ptr));
    if (s_pHeapManager && s_pHeapManager->IsAllocated(i_ptr))
    {
        HeapManagerProxy::free(s_pHeapManager, i_ptr);
        //s_pHeapManager->Free(i_ptr);
        return;
    }
    return _aligned_free(i_ptr);
}

void* operator new[](size_t i_size)
{
    // replace with calls to your HeapManager or FixedSizeAllocators
    printf("new [] %zu\n", i_size);
    return _aligned_malloc(i_size, 4);
}

void operator delete[](void* i_ptr)
{
    // replace with calls to your HeapManager or FixedSizeAllocators
    printf("delete [] 0x%" PRIXPTR "\n", reinterpret_cast<uintptr_t>(i_ptr));

    for (int i = 0; i < 3; ++i) {
        if (s_pAllocators[i] && s_pAllocators[i]->isAllocated(i_ptr))
        {
            s_pAllocators[i]->free(i_ptr);
            return;
        }
    }
    if (HeapManagerProxy::Contains(s_pHeapManager, i_ptr))
    {
        HeapManagerProxy::free(s_pHeapManager, i_ptr);
        return;
    }
    // If not managed by FixedSizeAllocator, free using HeapManager
   
    return _aligned_free(i_ptr);
}