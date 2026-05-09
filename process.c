#include "process.h"
#include "logger.h"
#include "memory.h"

PCB processTable[MAX_PROCESSES];
int processCount = 0;
static int nextPID = 101;

// Global scheduler queue
extern PCB schedulerQueue[MAX_PROCESSES];
extern int schedulerCount;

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

int findProcess(int pidi){
   for(int i = 0; i < processCount; i++){
      if(processTable[i].pid == pidi){
         return i;
      }
   }
   return -1;           // implying PID not found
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

   // printProcessTable();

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
   strncpy(p -> name, name, 30);
   p -> name[29] = '\0';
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

   schedulerQueue[schedulerCount] = processTable[processCount - 1];  // copy all the ready processes into scheduler queue
   schedulerCount++;

   printf("\n[SUCCESS] Emergency Task created successfully. \n");
   printf("================================================================= \n");
   printf(" PID   :  %d\n", p-> pid);
   printf(" Name  :  %s\n", p-> name);
   printf(" State :  %s\n", getStateName(p-> state));
   printf(" Priority :  %d %s\n", p-> priority, 
            p-> priority == 1 ? "(Critical)" : 
            p-> priority == 2 ? "(High)" : 
            p-> priority == 3 ? "(Medium)" : 
            p-> priority == 4 ? "(Low)" : "(Minimal)");
   printf(" Burst Time  :  %d ms\n", p-> burstTime);
   printf(" Memory Needed  :  %d KB\n", p-> memoryRequired);
   printf(" Arrival Order  :  %d\n", p-> arrivalTime);
   printf("================================================================= \n");
   printf(" Processes in system  :  %d / %d\n\n", processCount, MAX_PROCESSES);

   char entry[100];
   sprintf(entry, "Process %d (%s) created - state : READY", p -> pid, p -> name);
   logEvent(entry);

}

void suspendProcess(int pid){

   // printProcessTable();

   int i = findProcess(pid);

   if(i == -1){
      printf("\n[ERROR] No process found with PID %d. \n", pid);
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

   for(int i = 0; i < schedulerCount; i++){
      if(schedulerQueue[i].pid == pid){
         for(int j = 0; j < schedulerCount;  j++){
            schedulerQueue[j] = schedulerQueue[j + 1];
         }

         schedulerCount--;

         break;
         
      }
   }

   printf("\n[SUCCESS] Process %d (%s) has been suspended.\n", p -> pid, p -> name);

   char entry[100];
   sprintf(entry, "Process %d (%s) suspended - state : WAITING", p -> pid, p -> name);
   logEvent(entry);

}

void resumeProcess(int pid){

   // printProcessTable();
   
   int i = findProcess(pid);

   if(i == -1){
      printf("\n[ERROR] No process found with PID %d. \n", pid);
      return;
   }

   PCB *p = &processTable[i];

   if(p -> state == READY){
      printf("\n[ERROR] Process %d is already resumed and ready.\n", pid);
      return;
   } 

   if(p -> state == TERMINATED){
      printf("\n[ERROR] Process %d is already terminated.\n", pid);
      return;
   }

   p -> state = READY;

   schedulerQueue[schedulerCount] = processTable[i];  // copy all the ready processes into scheduler queue
   schedulerCount++;

   printf("\n[SUCCESS] Process %d (%s) has been resumed.\n", p -> pid, p -> name);

   char entry[100];
   sprintf(entry, "Process %d (%s) resumed - state : READY", p -> pid, p -> name);
   logEvent(entry);



}

void terminateProcess(int pid){

   // printProcessTable();

   int i = findProcess(pid);

   if(i == -1){
      printf("\n[ERROR] No process found with PID %d. \n", pid);
      return;
   }

   PCB *p = &processTable[i];

   // deallocate memory first if allocated
   if(p -> memoryBlockID != -1){
      deallocateMemory(pid);
   }

   if(p -> state == TERMINATED){
      printf("\n[ERROR] Process %d is already terminated.\n", pid);
      return;
   }

   p -> state = TERMINATED;

   for(int i = 0; i < schedulerCount; i++){
      if(schedulerQueue[i].pid == pid){
         for(int j = 0; j < schedulerCount - 1;  j++){
            schedulerQueue[j] = schedulerQueue[j + 1];
         }

         schedulerCount--;

         break;
         
      }
   }

   printf("\n[SUCCESS] Process %d (%s) has been terminated.\n", p -> pid, p -> name);

   char entry[100];
   sprintf(entry, "Process %d (%s) terminated", p -> pid, p -> name);
   logEvent(entry);

}



void printProcessTable(){
   // printf("============================================================");
   printf("Current Processes: \n");
   printf("-----------------------------------------------------------------\n");
   
   if(processCount == 0){
      printf("No processes in the system. \n");
      printf("-----------------------------------------------------------------\n\n");
      return;
   }

   printf("\n");

   printf("%-5s %-22s %-13s %-10s %-12s\n", "PID", "Name", "State", "Priority", "Burst (ms)");
   printf("%-5s %-22s %-13s %-10s %-12s\n", "-----", "--------------------", "------------", "--------", "----------");
      
   for(int i = 0; i < processCount; i++){
      PCB *p = &processTable[i];

      if(p -> state == TERMINATED) continue;

      printf("%-5d %-22s %-13s %-10d %-12d\n", 
         p -> pid, 
         p -> name,
         getStateName(p -> state),
         p -> priority,
         p -> burstTime
      );

   }
   printf("\n-----------------------------------------------------------------\n\n");


}

void viewDetails(int pid){
   
   int i = findProcess(pid);
   if(i == -1){
      printf("\n[ERROR] No process found with PID %d.\n", pid);
      return;
   }

   PCB *p = &processTable[i];

   //Now displaying every PCB field 
   printf("\n-----------------------------------------------------------------\n");
   printf("Process Details");
   printf("\n-----------------------------------------------------------------\n");
   printf("PID                   : %d\n", p -> pid);
   printf("Name                  : %s\n", p -> name);
   printf("State                 : %s\n", getStateName(p -> state));
   printf("Priority              : %d %s\n", p -> priority,
         p -> priority == 1 ? "(Critical)"     :
         p -> priority == 2 ? "(High)"         :
         p -> priority == 3 ? "(Medium)"       : 
         p -> priority == 4 ? "(Low)"          : "(Minimal)"
   );
   printf("Burst Time            : %d ms\n", p -> burstTime);
   printf("Remaining Time        : %d ms\n", p -> remainingTime);
   printf("Arrival Order         : %d\n", p -> arrivalTime);
   printf("Waiting Time          : %d ms\n", p -> waitingTime);
   printf("Turnaround Time       : %d ms\n", p -> turnaroundTime);
   printf("Memoery Required      : %d KB\n", p -> memoryRequired);
   printf("Memeory Block         : ");

   // Here, we handled memory block, more cautiously 
   if(p -> memoryBlockID == -1){
      printf("\n[ERROR] Not Allocated.\n");
   }else{
      printf("Block %d\n", p -> memoryBlockID);
   }

   printf("=================================================================\n");

}

void viewProcessQueue(){

   // Count how many processes are in the READY state
   int readyCount = 0;
   for(int i = 0; i < processCount; i++){
      if(processTable[i].state == READY){
         readyCount++;
      }
   }

   // Show that the queue is empty 
   if(readyCount == 0){
      printf("\nNo processes currently in the ready queue.\n");
      printf("=================================================================\n\n");
      return;
   }

   printf("%-10s %-6s %-20s %-10s %-10s\n", "Position", "PID", "Name", "Priority", "Burst (ms)");
   printf("%-10s %-6s %-20s %-10s %-10s\n", "--------", "-----", "------------------", "--------", "---------");

   // Here, we print out only the processes that are in the READY state
   int position = 1;
   for(int i = 0; i < processCount; i++){
      PCB *p = &processTable[i];

      if(p -> state != READY) continue;

      printf("%-10d %-6d %-20s %-10d %-10d\n", 
            position, 
            p -> pid,
            p -> name,
            p -> priority,
            p -> burstTime
      );

      position++;
   }

   printf("=================================================================\n\n");
   printf("Processes waiting for CPU: %d\n\n", readyCount);
   
}