#include "memory.h"
#include "process.h"
#include "logger.h"
#include "deadlock.h"

// Definition of global memory table
MemoryBlock memoryTable[MAX_MEMORY_BLOCKS];
int memoryBlockCount = 0;

void initMemory(){
   
   // Memory block sizes are predefined here
   int blockSize[] = {100, 150, 200, 50, 250, 75, 100, 99};
   memoryBlockCount = 8;

   // Each memory block is now initialized 
   for(int i = 0; i < memoryBlockCount; i++){
      memoryTable[i].blockID = i;
      memoryTable[i].totalSize = blockSize[i];
      memoryTable[i].freeSize = blockSize[i];   // block starts fully free
      memoryTable[i].isOccupied = 0;            // 0 means free
      memoryTable[i].occupiedByPID = -1;        // -1 means no process yet
   }

   // And finally, the event is logged 
   logEvent("Memory system initialized with 8 blocks - 1024 KB total \n");

}

void printMemoryTable(){

   printf("=================================================================\n");
   printf("MEMORY TABLE \n");
   printf("=================================================================\n\n");
   printf("%-8s %-12s %-12s %-12s %-10s \n",
      "Block", "Total (KB)", "Free (KB)", "Status", "PID"
   );
   printf("%-8s %-12s %-12s %-12s %-10s \n",
      "--------", "----------", "----------", "----------", "--------"
   );

   // tracking totals for summary 
   int totalFree = 0;
   int totalUsed = 0;

   for(int i = 0; i < memoryBlockCount; i++){
      MemoryBlock *b = &memoryTable[i];

      // here, totals are accumulated 
      if(b -> isOccupied){
         totalUsed += b -> totalSize - b -> freeSize;
      }else{
         totalFree += b -> freeSize;
      }

      printf("%-8d %-12d %-12d %-12s %-10d \n", 
         b -> blockID,
         b -> totalSize,
         b -> freeSize, 
         b -> isOccupied ? "OCCUPIED" : "FREE",
         b -> occupiedByPID
      );
   }

      // Now, printing out the summary footer 
   printf("=================================================================\n");
   printf("Total Memory : %d KB \n", MEMORY_SIZE);
   printf("Used Memory : %d KB \n", totalUsed);
   printf("Free Memory : %d KB \n", totalFree);
   printf("=================================================================\n");

}

int firstFit(int memoryRequired){
      // a scan from the beginning of the memory block is initiated
      // this returns the first block that is dree and large enough 
      for(int i = 0; i < memoryBlockCount; i++){
         if(memoryTable[i].isOccupied == 0  && memoryTable[i].freeSize >= memoryRequired){
            return i;      // if found, return an inex immediately 
         }
      }

      return -1;     // in the case that there is no suitable block
}

int bestFit(int memoryRequired){

   int bestIndex = -1;
   int bestSize = MEMORY_SIZE + 1;     // here, we start with an impossibly large value 

   // And now, all blocks are scanned
   for(int i = 0; i < memoryBlockCount; i++){
      if(memoryTable[i].isOccupied == 0 && memoryTable[i].freeSize >= memoryRequired){

         // check if the block is smaller than the current best size
         if(memoryTable[i].freeSize < bestSize){
            bestSize = memoryTable[i].freeSize;
            bestIndex = i;
         }
      }
   }

   return bestIndex;       // -1 is returned if nothing was found 
}

int allocateMemory(int pid, int memoryRequired, AllocationStrategy strategy){

   // first step is to check if a process exists
   int processIndex = findProcess(pid);
   if(processIndex == -1){
      printf("\n[ERROR] No process found with PID %d. \n", pid);
      return -1;
   }

   PCB *p = &processTable[processIndex];

   // second, we check if a process does not have memory allocated to it already
   if(p -> memoryBlockID != -1){
      printf("\n[ERROR] Process %d already has memory allocated. \n", pid);

      return -1;

   }

   if(p -> state == TERMINATED){
      printf("\n[ERROR] Process %d (%s) is terminated.", pid, p -> name);
      printf("Cannot allocate memory to a terminated process. \n");

      return -1;
   }

   // now, checking if the memory required is valid is done here
   if(memoryRequired <= 0 || memoryRequired > MEMORY_SIZE){
      printf("\n[ERROR] Invalid memory size requested. \n");
      return -1;
   }

   // a suitable memory block is found according to the strategy used
   int blockIndex = -1;

   if(strategy == FIRST_FIT){
      printf("\n[MEMORY] Using First - Fit strategy... \n");
      blockIndex = firstFit(memoryRequired);
   }else if(strategy == BEST_FIT){
      printf("[MEMORY] Using Best - Fit strategy... \n");
      blockIndex = bestFit(memoryRequired);
   }

   // checking if a suitable block was found 
   if(blockIndex == -1){
      printf("\n[ERROR] No suitable memory block found for %d KB. \n", memoryRequired);
      printf("Try deallocating unused processes first. \n");
      return -1;
   }

   // at this point, all memory block fields are updated 
   MemoryBlock *b = &memoryTable[blockIndex];
   
   b -> isOccupied = 1;
   b -> occupiedByPID = pid;
   b -> freeSize = b -> totalSize - memoryRequired;

   // and now, the PCB is also updated 
   p -> memoryBlockID = blockIndex;

   int hasResources = 0;
   for(int i = 0; i < NUM_RESOURCES; i++){
      if(allocation[processIndex][i] > 0){
         hasResources = 1;
      }
   }
   if(p -> memoryBlockID != -1 && hasResources == 1){

      processTable[processIndex].state = READY;
      addToSchedulerQueue(processTable[processIndex].pid);

   }

   // the event is then logged to the log file
   char entry[100];

   sprintf(entry, "Process %d (%s) allocated Block %d (%d KB) - Strategy : %s", pid, p -> name, blockIndex, memoryRequired, strategy == FIRST_FIT ? "First Fit" : "Best Fit");
   logEvent(entry);

   // a confirmation to the user that the allocation was successful is outputed 
   printf("\n[SUCCESS] Memory allocated successfully. \n");
   printf("================================================================= \n");
   printf("Process   :  %d (%s)\n", pid, p -> name);
   printf("Block Assigned  :  %d\n", blockIndex);
   printf("Block Size :  %d KB\n", b -> totalSize);
   printf("Memory Used :  %d KB\n", memoryRequired);
   printf("Memory Remaining :  %d KB\n", b -> freeSize);
   printf("Strategy Used : %s\n", strategy == FIRST_FIT ? "First - Fit" : "Best - Fit");
   printf("================================================================= \n\n");
   printf(" Processes in system  :  %d / %d\n\n", processCount, MAX_PROCESSES);

   return blockIndex;
}

void deallocateMemory(int pid){

   // checking that a process exists 
   int processIndex = findProcess(pid);
   if(processIndex == -1){
      printf("\n[ERROR] No process found with PID %d. \n", pid);
      return;
   }

   PCB *p = &processTable[processIndex];

   // checking that process actually has memory allocated to it 
   if(processTable[processIndex].state == TERMINATED){
      printf("\n[ERROR] Process is already terminated. \n");

      return;

   }else if(p -> memoryBlockID == -1){
      printf("\n[ERROR] Process %d (%s) has no memory allocated. \n", pid, p -> name);

      return;

   }

   // now, get the block
   int blockIndex = p -> memoryBlockID;
   MemoryBlock *b = &memoryTable[blockIndex];

   // finally, reset the memory block back to free
   b -> isOccupied = 0;
   b -> occupiedByPID = -1;
   b -> freeSize = b -> totalSize;     // restore to full size

   // also, the PCB is reset 
   p -> memoryBlockID = -1;

   // the event of deallocation is also logged 
   char entry[100];
   sprintf(entry, "Process %d (%s) deallocated Block %d.", pid, p -> name, blockIndex);
   logEvent(entry);

   // confirmation of deallocation is now confirmed 
   printf("\n[SUCCESS] Memory deallocated successfully. \n");
   printf("================================================================= \n");
   printf("Process   :  %d (%s)\n", pid, p -> name);
   printf("Block Freed  :  %d\n", blockIndex);
   printf("Memory Freed :  %d KB\n", b -> totalSize);
   printf("================================================================ \n\n");

}
void deallocateMemorySilently(int pid){

   // checking that a process exists 
   int processIndex = findProcess(pid);

   PCB *p = &processTable[processIndex];

   // now, get the block
   int blockIndex = p -> memoryBlockID;
   MemoryBlock *b = &memoryTable[blockIndex];

   // finally, reset the memory block back to free
   b -> isOccupied = 0;
   b -> occupiedByPID = -1;
   b -> freeSize = b -> totalSize;     // restore to full size

   // also, the PCB is reset 
   p -> memoryBlockID = -1;

   // the event of deallocation is also logged 
   char entry[100];
   sprintf(entry, "Process %d (%s) deallocated Block %d.", pid, p -> name, blockIndex);
   logEvent(entry);

}

void calculateFragmentation(){

   int totalFree = 0, internalWaste = 0, freeBlockCount = 0, occupiedBlockCount = 0;

   printf("=================================================================\n");
   printf("MEMORY TABLE \n");
   printf("=================================================================\n\n");

   printf("%-8s %-12s %-12s %-12s %-15s\n", "Block", "Total (KB)", "Used (KB)", "Wasted (KB)", "Status");
 
   printf("%-8s %-12s %-12s %-12s %-15s\n", "--------", "----------", "---------", "-----------", "-------------"); 
   
   for(int i = 0; i < memoryBlockCount; i++){
      MemoryBlock *b = &memoryTable[i];

      int usedSize = b -> totalSize - b -> freeSize;
      int wastedSize = b -> isOccupied ? b -> freeSize : 0;

      if(b -> isOccupied){
         occupiedBlockCount++;
         internalWaste += wastedSize;
      }else{
         freeBlockCount++;
         totalFree += b -> freeSize;
      }

      printf("%-8d %-12d %-12d %-12d %-15s\n", 
         b -> blockID,
         b -> totalSize, 
         usedSize,
         wastedSize,
         b -> isOccupied ? "OCCUPIED" : "FREE"
      ); 
   }

   // deallocation summary 
   printf("=================================================================\n\n");
   printf("Total Blocks : %d\n", memoryBlockCount);
   printf("Occupied Blocks : %d\n", occupiedBlockCount);
   printf("Free Blocks : %d\n", freeBlockCount);
   printf("Total Freed Meory : %d\n", totalFree);
   printf("Internal Fragmentation : %d KB wasted inside blocks. \n", internalWaste);
   printf("=================================================================\n\n");

   // and now, the event is logged 
   char entry[100];
   sprintf(entry, "Fragmentation report: %d KB internal wasted across %d blocks", internalWaste, occupiedBlockCount);
}

