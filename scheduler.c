#include <windows.h>
#include "scheduler.h"
#include "process.h"
#include "memory.h"
#include "deadlock.h"
#include "logger.h"

// Global scheduler queue
PCB schedulerQueue[MAX_PROCESSES];
SchedulingResult fcfsResults[MAX_PROCESSES];
SchedulingResult priorityResults[MAX_PROCESSES];
int schedulerCount = 0;
int fcfsCount = 0;
int priorityCount = 0;


// Helper functions are declared here 
float calculateAvgWaiting(SchedulingResult results[], int count){
   if(count == 0) return 0.0;

   float total = 0;
   for(int i = 0; i < count; i++){
      total += results[i].waitingTime;
   }
   return (total / count);
}
float calculateAvgTurnaround(SchedulingResult results[], int count){
   if(count == 0) return 0.0;

   float total = 0;
   for(int i = 0; i < count; i++){
      total += results[i].turnaroundTime;
   }
   return (total / count);
}
float calculateCPUUtilization(SchedulingResult results[], int count){
   if(count == 0) return 0.0;

   float totalBurst = 0;
   float totalTime = 0;

   for(int i = 0; i < count; i++){
      totalBurst += results[i].burstTime;
   }

   totalTime = totalBurst;

   if(totalTime == 0) return 0.0;

   return ((totalBurst / totalTime) * 100.0);
}


void fcfsScheduling(){
   // here, we check if processes have been loaded
   if(schedulerCount == 0){
      printf("\n[ERROR] No process(es) in the ready queue. \n");
      return;
   }

   printf("\n[SCHEDULER] Running FCFS Scheduling...\n");

   // now, the scheduler queue is copied into a local working array
   PCB queue[MAX_PROCESSES];
   for(int i = 0; i < schedulerCount; i++){
      queue[i] = schedulerQueue[i];
   }
   int count = schedulerCount;

   // the tasks are sorted by arrival time (buble sort)
   for(int i = 0; i < count - 1; i++){
      for(int j = 0; j < count - i - 1; j++){
         if(queue[i].arrivalTime > queue[j + i].arrivalTime){
            PCB temp = queue[j];
            queue[j] = queue[j + 1];
            queue[j + 1] = temp;
         }
      }
   }

   // the metrics are now calculated 
   int currentTime = 0;
   fcfsCount = count;

   for(int i = 0; i < count; i++){

 
      // showing the scheduling starting 
      printf("\n[CPU] Running PID %d (%s) ... \n", queue[i].pid, queue[i].name);
      printf("[CPU] Burst time: %d ms \n", queue[i].burstTime);

      // update state to RUNNING in real process table
      int idx = findProcess(queue[i].pid);
      if(idx != -1){
         processTable[idx].state = RUNNING;
      }

      // now, simulating the execution, shwoing progess 
      for(int t = 1; t <= queue[i].burstTime; t++){
         printf("\r[CPU] Progress : %d ms elapsed ", t, queue[i].burstTime);
         fflush(stdout);    // do a force print immediately 
         Sleep(SCHEDULING_SPEED);
      }
      printf("\n");

      // waiting time
      queue[i].waitingTime = currentTime - queue[i].arrivalTime;
      if(queue[i].waitingTime < 0) queue[i].waitingTime = 0;

      // turnaround time
      queue[i].turnaroundTime = queue[i].waitingTime + queue[i].burstTime;

      // clock simulation 
      currentTime += queue[i].burstTime;

      // finally, store the results 
      fcfsResults[i].pid = queue[i].pid;
      strncpy(fcfsResults[i].name, queue[i].name, 30);
      fcfsResults[i].burstTime = queue[i].burstTime;
      fcfsResults[i].arrivalTime = queue[i].arrivalTime;
      fcfsResults[i].waitingTime = queue[i].waitingTime;
      fcfsResults[i].turnaroundTime = queue[i].turnaroundTime;

      // now, updating the actual process states to TERMINATED
      // int idx = findProcess(queue[i].pid);
      if(idx != -1){
         processTable[idx].waitingTime = queue[i].waitingTime;
         processTable[idx].turnaroundTime = queue[i].turnaroundTime;

         // release deadlock resources
         releaseResourcesSilently(queue[i].pid);

         // release memory before terminating the process
         deallocateMemorySilently(queue[i].pid);
         

      }
      removeProcess(queue[i].pid);

      printf("\n[DONE] PID %d (%s) Completed. \n", queue[i].pid, queue[i].name);
      printf("Waiting Time : %d ms \n", queue[i].waitingTime);
      printf("Turnaround Time : %d ms \n", queue[i].turnaroundTime);

   }

   // now, printing the results
   printf("\n=================================================================\n");
   printf("FCFS SCHEDULING RESULTS ");
   printf("\n=================================================================\n");

   printf("%-6s %-20s %-8s %-12s %-15s\n", "PID", "Name", "Burst", "Wait (ms)", "Turnaround (ms)");
   printf("%-6s %-20s %-8s %-12s %-15s\n", "------", "--------------------", "-------", "----------", "--------------");

   for(int i = 0; i < fcfsCount; i++){
      printf("%-6d %-20s %-8d %-12d %-15d\n",
         fcfsResults[i].pid,
         fcfsResults[i].name,
         fcfsResults[i].burstTime,
         fcfsResults[i].waitingTime,
         fcfsResults[i].turnaroundTime
      );
   }

   printf("=================================================================\n");
   printf("Avg Waiting Time : %.2f ms \n", calculateAvgWaiting(fcfsResults, fcfsCount));
   printf("Avg Turnaround Time : %.2f ms \n", calculateAvgTurnaround(fcfsResults, fcfsCount));
   printf("CPU Utilization : %.2f%% \n", calculateCPUUtilization(fcfsResults, fcfsCount));
   printf("=================================================================\n");

   // log event now
   // logEvent("FCFS Schudling complete. ");

   // and now, the event is logged 
   char entry[100];
   sprintf(entry, "FCFS Scheduling for process %d (%s) complete.", queue[fcfsCount].pid, queue[fcfsCount].name);
   logEvent(entry);

}

void priorityScheduling(){
   // here, we check if processes have been loaded
   if(schedulerCount == 0){
      printf("\n[ERROR] No process(es) in the ready queue. \n");
      return;
   }

   printf("\n[SCHEDULER] Running Piority Scheduling...\n");

   // now, the scheduler queue is copied into a local working array
   PCB queue[MAX_PROCESSES];
   for(int i = 0; i < schedulerCount; i++){
      queue[i] = schedulerQueue[i];
   }
   int count = schedulerCount;

   // the tasks are sorted by priority (buble sort, 1 = highest)
   for(int i = 0; i < count - 1; i++){
      for(int j = 0; j < count - i - 1; j++){
         if(queue[j].priority > queue[j + 1].priority){
            PCB temp = queue[j];
            queue[j] = queue[j + 1];
            queue[j + 1] = temp;
         }
      }
   }


   // the metrics are now calculated 
   int currentTime = 0;
   priorityCount = count;

   for(int i = 0; i < count; i++){

      // showing the scheduling starting 
      printf("\n[CPU] Running PID %d (%s) ... \n", queue[i].pid, queue[i].name);
      printf("[CPU] Burst time: %d ms \n", queue[i].burstTime);

      // update state to RUNNING in real process table
      int idx = findProcess(queue[i].pid);
      if(idx != -1){
         processTable[idx].state = RUNNING;
      }

      // now, simulating the execution, shwoing progess 
      for(int t = 1; t <= queue[i].burstTime; t++){
         printf("\r[CPU] Progress : %d ms elapsed ", t, queue[i].burstTime);
         fflush(stdout);    // do a force print immediately 
         Sleep(SCHEDULING_SPEED);
      }
      printf("\n");

      // waiting time
      queue[i].waitingTime = currentTime - queue[i].arrivalTime;
      if(queue[i].waitingTime < 0) queue[i].waitingTime = 0;

      // turnaround time
      queue[i].turnaroundTime = queue[i].waitingTime + queue[i].burstTime;

      // clock simulation 
      currentTime += queue[i].burstTime;

      // finally, store the results 
      priorityResults[i].pid = queue[i].pid;
      strncpy(priorityResults[i].name, queue[i].name, 29);
      priorityResults[i].burstTime = queue[i].burstTime;
      priorityResults[i].arrivalTime = queue[i].arrivalTime;
      priorityResults[i].waitingTime = queue[i].waitingTime;
      priorityResults[i].turnaroundTime = queue[i].turnaroundTime;

      // now, updating the actual process states to TERMINATED
      if(idx != -1){
         processTable[idx].waitingTime = queue[i].waitingTime;
         processTable[idx].turnaroundTime = queue[i].turnaroundTime;

         // release deadlock resources
         releaseResourcesSilently(queue[i].pid);

         // release memory before terminating the process
         deallocateMemorySilently(queue[i].pid);
         
      }

      removeProcess(queue[i].pid);
      
      printf("\n[DONE] PID %d (%s) Completed. \n", queue[i].pid, queue[i].name);
      printf("Waiting Time : %d ms \n", queue[i].waitingTime);
      printf("Turnaround Time : %d ms \n", queue[i].turnaroundTime);
   }


   // now, printing the results
   printf("\n=============================================================================\n");
   printf("PRIORITY SCHEDULING RESULTS ");
   printf("\n=============================================================================\n");

   printf("%-6s %-20s %-8s %-10s %-12s %-15s\n", "PID", "Name", "Burst", "Priority", "Wait (ms)", "Turnaround (ms)");
   printf("%-6s %-20s %-8s %-10s %-12s %-15s\n", "------", "--------------------", "--------", "-------", "----------", "----------------");

   for(int i = 0; i < priorityCount; i++){
      printf("%-6d %-20s %-8d %-10d %-12d %-15d\n",
         priorityResults[i].pid,
         priorityResults[i].name,
         priorityResults[i].burstTime,
         queue[i].priority,
         priorityResults[i].waitingTime,
         priorityResults[i].turnaroundTime
      );
   }

   printf("=============================================================================\n");
   printf("Avg Waiting Time : %.2f ms \n", calculateAvgWaiting(priorityResults, priorityCount));
   printf("Avg Turnaround Time : %.2f ms \n", calculateAvgTurnaround(priorityResults, priorityCount));
   printf("CPU Utilization : %.2f%% \n", calculateCPUUtilization(priorityResults, priorityCount));
   printf("=============================================================================\n");

   // log event now
   logEvent("Priority Schudling complete. ");
   
}

void printSchedulerStatus(){

   printf("\n=================================================================\n");
   printf("PROCESSES AVAILABLE FOR SCHEDULING ");
   printf("\n=================================================================\n");

   // first, counting the ready processes in the queue
   int readyCount = 0;
   for(int i = 0; i < processCount; i++){
      if(processTable[i].state == READY){
         readyCount++;
      }
   }

   if(readyCount == 0){
      printf("\nNo process(es) available for scheduling. \n");
      printf("Create process(es) first from Process Management. \n");
   }else{
      printf("%-6s %-20s %-10s %-10s %-8s\n", "PID", "Name", "Priority", "Burst (ms)", "Arrival");
      printf("%-6s %-20s %-10s %-10s %-8s\n", "------", "--------------------", "--------", "---------", "-------");

      for(int i = 0; i < processCount; i++){
         if(processTable[i].state != READY) continue;

         PCB *p = &processTable[i];
         printf("%-6d %-20s %-10d %-10d %-8d\n", 
            p -> pid,
            p -> name,
            p -> priority,
            p -> burstTime, 
            p -> arrivalTime
         );
      }
   }

   printf("=================================================================\n");
   printf("Ready for scheduling : %d\n", readyCount);
   printf("Loaded into queue : %d\n", schedulerCount);
   printf("=================================================================\n");

}

int validateQueue() {

    printf("\n[SCHEDULER] Validating processes...\n");
    printf("==================================================\n");
    printf("  %-6s %-18s %-10s\n", "PID", "Name", "Status");
    printf("  %-6s %-18s %-10s\n", "------", "------------------", "----------");

    // remove non-READY processes from scheduler queue
    int i = 0;
    int skippedCount = 0;
    int readyCount   = 0;

    while (i < schedulerCount) {

        int idx = findProcess(schedulerQueue[i].pid);
        if (idx == -1) {
            i++;
            continue;
        }

        if (processTable[idx].state == READY) {
            // keep in queue
            printf("  %-6d %-18s %-10s\n", schedulerQueue[i].pid, schedulerQueue[i].name, "READY");
            readyCount++;
            i++;

        } else {
            // skip — remove from queue
            printf("  %-6d %-18s %-10s (%s)\n", schedulerQueue[i].pid, schedulerQueue[i].name, "SKIPPED", getStateName(processTable[idx].state));

            // shift queue left
            for (int k = i; k < schedulerCount - 1; k++) {
               schedulerQueue[k] = schedulerQueue[k + 1];
            }
            schedulerCount--;
            skippedCount++;
            // do not increment i
        }
    }

    printf("==================================================\n");

    // summary
    if (skippedCount > 0) {
        printf("[INFO] %d process(es) skipped not in READY state.\n", skippedCount);
        printf("Allocate memory AND resources to make them READY.\n");
    }

    // check if anything is left to schedule
    if (readyCount == 0) {
        printf("\n[ERROR] No processes are in READY state.\n");
        printf("No process can be scheduled.\n");
        printf("\n  To make a process READY:\n");
        printf("  1. Create a process\n");
        printf("  2. Allocate memory via Memory Management\n");
        printf("  3. Allocate resources via Deadlock Handling\n");
        printf("  4. Process state will automatically change to READY\n\n");
        return 0;
    }

    printf("[OK] %d process(es) ready to schedule.\n\n", readyCount);
    return 1;

}