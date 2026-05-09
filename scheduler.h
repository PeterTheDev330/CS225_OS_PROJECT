#ifndef SCHEDULING_H
#define SCHEDULING_H


#include "globals.h"
#include "process.h"

// Global scheduler queue
extern PCB schedulerQueue[MAX_PROCESSES];
extern int schedulerCount;

// Result storage to hold metrics after each algorithm runs
typedef struct{
   int pid;
   char name[30];
   int burstTime;
   int arrivalTime;
   int waitingTime;
   int turnaroundTime;
} SchedulingResult;

extern SchedulingResult fcfsResults[MAX_PROCESSES];
extern SchedulingResult priorityResults[MAX_PROCESSES];
extern int fcfsCount;
extern int priorityCount;

// Function prototype declarations 
void loadProcesses();         // done
void fcfsScheduling();        // done
void priorityScheduling();    // done
void compareSchedulers();     // done
void fcfsCalculate();         // done
void priorityCalculate();       // done
void printSchedulingResults();    // done 
void printSchedulerStatus();     // done
float calculateAvgWaiting(SchedulingResult results[], int count);         // done
float calculateAvgTurnaround(SchedulingResult results[], int count);         // done
float calculateCPUUtilization(SchedulingResult results[], int count);         // done

#endif