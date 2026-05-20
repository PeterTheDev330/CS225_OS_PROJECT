#ifndef MEMORY_H
#define MEMORY_H
#include "globals.h"

// Definition of global memory table
extern MemoryBlock memoryTable[MAX_MEMORY_BLOCKS];
extern int memoryBlockCount;

// Funcitons prototype declarations 
void initMemory();               // done
void printMemoryTable();         // done
int firstFit(int memoryRequired);   // done
int bestFit(int memoryRequired);    // done
int allocateMemory(int pid, int memoryRequired, AllocationStrategy strategy);   // done
void deallocateMemory(int pid);     // done
void deallocateMemorySilently(int pid);   // done
void calculateFragmentation();      // done


#endif