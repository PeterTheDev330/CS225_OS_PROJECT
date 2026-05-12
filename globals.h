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
#define SCHEDULING_SPEED 1000    // millisecond per burst unit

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

int validateInput(int min, int max);
void clearBuffer();
int getPositiveInt(int min, int max, const char* prompt);

#endif