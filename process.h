#ifndef PROCESS_H
#define PROCESS_H
#include "globals.h"

// Global process table declarations
extern PCB processTable[MAX_PROCESSES];
extern int processCount;

// Function prototypes of the process management option 
void createProcess(char *name, int priority, int burstTime, int memoryRequired); // done
void printProcessTable();        // done 
void suspendProcess(int pid);    // done
void terminateProcess(int pid);
const char *getStateName(ProcessState state);   // done
int findProcess(int pid);  // done
void viewDetails();
void viewProcessQueue();
void taskName(int taskNumber, char *name, size_t nameSize);


#endif