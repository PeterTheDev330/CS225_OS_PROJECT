// deadlock.h
#ifndef DEADLOCK_H
#define DEADLOCK_H

#include "globals.h"
#include "process.h"

#define NUM_RESOURCES 5

//Resource names for display are declared here
extern char resourceNames[NUM_RESOURCES][20];

// Now, here, Banker's Algorithm data structures are declared 
extern int totalResources[NUM_RESOURCES];
extern int availableResources[NUM_RESOURCES];
extern int maximumResources[MAX_PROCESSES][NUM_RESOURCES];
extern int allocation[MAX_PROCESSES][NUM_RESOURCES];
extern int neededResources[MAX_PROCESSES][NUM_RESOURCES];

// Function declarations are done here
void initDeadlock();      // done
void printResourceTable();    // done
void printAllocationTable();     // done
int requestResources(int pid, int request[]);  // done
void releaseResources(int pid);     // done
void releaseResourcesSilently(int pid);   // done
int isSafeState();         // done
int getTaskType(char *name);     // done

#endif