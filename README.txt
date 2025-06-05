-----------u1530325 - NISHANT VERMA-----------FINAL EXAM - C++ GAME PROGRAMMING-----------

-X-

1. In my HeapManager.cpp, ~line 65,
-> I perform explicit null checks before performing operations so that no dereferences occur instead of blatantly assuming that "this" can never be null;

2. In my HeapManager.cpp, ~line 100,
-> I wrote code for aligned memory allocation which also takes into account the padding for the memory. The padding logic ensures that the splitting of blocks is done correctly without corruption of heap.

3. In my HeapManager, ~line 165,
-> I make use of Doubly linked list logic to merge free blocks adjacent to each other, both in forward as well as backward direction as other approaches might overlook the backward coalescing. 

4. In my BitArray.cpp, ~line  52 and ~line 60
-> I did not use memset because memset operates on entire blocks of memory. I made use of bitwise OR (|) since by using this, I can easily manipulate a single bit without even touching other bits in the Byte and therefore allowing me a control at bits which is very fine grained.

5.Throughout my Project, 
-> I made sure to follow a defensive programming style, implementing null checks at relevant locations, ensuring proper debugging output messages and making sure to handle memory fragmentation as optimally as I could. 