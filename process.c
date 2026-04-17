#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "process.h"
// #include "main.c"

PCB processTable[MAX_PROCESSES];
int processCount = 0;
static int nextPID = 1;



// These are called helper functions 
const char *getStateName(ProcessState state){
   switch(state){
      case NEW:   return "New"; break;
      case READY: return "Ready"; break;
      case RUNNING: return "Running"; break;
      case WAITING: return "Waiting"; break;
      case TERMINATED: return "Terminated"; break;
      default: return "Unknown"; break;
   }
}

int findProcess(int pid){
   for(int i = 0; i < processCount; i++){
      if(processTable[i].pid == pid){
         return i;
      }
      return -1;           // implying not found
   }
}

void taskName(int taskNumber, char *name, size_t nameSize){
   if(taskNumber == 1){
      strncpy(name, "Ambulance Dispatch", nameSize - 1);
   }else if(taskNumber == 2){
      strncpy(name, "Police Unit", nameSize - 1);
   }else if(taskNumber == 3){
      strncpy(name, "Fire Brigade", nameSize - 1);
   }else{
      printf("Unknown Task.....");
   }

   name[nameSize - 1] = '\0';
}
// Helper functions end here

void createProcess(char *name, int priority, int burstTime, int memoryRequired){

   // First, verify that the table is not full
   if(processCount >= MAX_PROCESSES){
      printf("\n[ERROR] Could not create process. \n");
      printf("Maximum limit of %d processes is reached.\n", MAX_PROCESSES);

      return;
   }

   // Collection of the pointer to the next free slot
   PCB *p = &processTable[processCount];

   // Now, all PCB fields are assigned details 
   p -> pid = nextPID++;
   // p -> pid = processCount + 1;
   strncpy(p -> name, name, 30);
   p -> name[30] = '\0';
   p -> state = READY;
   p -> priority = priority;
   p -> burstTime = burstTime;
   p -> arrivalTime = processCount;
   p -> remainingTime = burstTime;
   p -> waitingTime = 0;
   p -> turnaroundTime = 0;
   p -> memoryRequired = memoryRequired;
   p -> memoryBlockID = -1;

   processCount++;

   printf("\n[SUCCESS] Emergency Task created successfully. \n");
   printf("=========================================================== \n");
   printf(" PID   :  %d\n", p -> pid);
   printf(" Name  :  %s\n", p -> name);
   printf(" State :  %s\n", getStateName(p -> state));
   printf(" Priority :  %d %s\n", p -> priority, 
            p -> priority == 1 ? "(Critical)" : 
            p -> priority == 2 ? "(High)" : 
            p -> priority == 3 ? "(Medium)" : 
            p -> priority == 4 ? "(Low)" : "(Minimal)");
   printf(" Burst Time  :  %d ms\n", p -> burstTime);
   printf(" Memory Needed  :  %d KB\n", p -> memoryRequired);
   printf(" Arrival Order  :  %d\n", p -> arrivalTime);
   printf("=========================================================== \n");
   printf(" Processes in system  :  %d / %d\n\n", processCount, MAX_PROCESSES);


}

void suspendProcess(int pid){

   int i = findProcess(pid);
   
   if(i == -1){
      printf("\n[ERROR] No process found with PID %d: \n", pid);
      return;
   }

   PCB *p = &processTable[i];

   if(p -> state == WAITING){
      printf("\n[ERROR] Process %d is already suspended.\n", pid);
      return;
   }

   if(p -> state == TERMINATED){
      printf("\n[ERROR] Process %d is already terminated.\n", pid);
      return;
   }

   p -> state = WAITING;

   printf("\n[SUCCESS] Process %d (%s) has been suspended.\n", p -> pid, p -> name);
}

void printProcessTable(){
   // printf("============================================================");
   printf("Current Processes: \n");
   printf("------------------------------------------------------------\n");
   
   if(processCount == 0){
      printf("No proecsses in the system. \n");
      printf("------------------------------------------------------------\n");
      return;
   }

   printf("\n");
   printf("%-6s %-20s %-12s %-8s %-8s\n", "PID", "Name", "State", "Priority", "Burst (ms)");
   printf("%-6s %-20s %-12s %-8s %-8s\n", "-----", "--------------------", "------------", "--------", "----------");
   
   for(int i = 0; i < processCount; i++){
      PCB *p = &processTable[i];

      if(p -> state == TERMINATED) continue;

      printf("%-6d %-13s %12s %-15d %-15d\n", 
         p -> pid, 
         p -> name,
         getStateName(p -> state),
         p -> priority,
         p -> burstTime
      );
   }

}