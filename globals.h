#ifndef GLOBALS_H
#define GLOBALS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// System contants
#define MAX_PROCESSES 10
#define MEMORY_SIZE 1024 // in kb
#define MAX_MEMORY_BLOCKS 10
#define LOG_FILE "serc_log.txt"

// Process states
typedef enum{
   NEW, READY, RUNNING, WAITING, TERMINATED
} ProcessState;

// Memory Allocation Strategies
typedef enum{
   FIRST_FIT, BEST_FIT
} AllocationStrategy;

// Process Scheduling Algorithms 
typedef enum{
   FCFS, PRIORITY
} SchedulingAlgorithm;

// Process Control Block structure 
typedef struct{
   int pid;
   char name[30];
   ProcessState state;
   int priority;              // 1 = highest, 5 = lowest
   int burstTime;
   int arrivalTime;
   int remainingTime;
   int waitingTime;
   int turnaroundTime;
   int memoryRequired;
   int memoryBlockID;          // -1 if not yet allocated
} PCB;

// Memory block structure
typedef struct{
   int blockID;
   int totalSize;
   int freeSize;
   int isOccupied;            // 0 = free, 1 = occupied
   int occupiedByPID;         // -1 if free
} MemoryBlock;

int validateInput(int min, int max) {
   int choice;
   char buffer[100];
   
   while(1) {
      printf("\nEnter choice: ");
      
      if(fgets(buffer, sizeof(buffer), stdin) != NULL) {
         if(sscanf(buffer, "%d", &choice) == 1) {
            if(choice >= min && choice <= max) {
               return choice;
            }
         }
      }
      printf("Invalid input. Please enter option %d to %d: ", min, max);
   }
}

void clearBuffer(){
   int value;
   value = getchar();
   if(value != '\n' && value != EOF){
      while((value = getchar()) != '\n' && value != EOF);
   }
}

#endif