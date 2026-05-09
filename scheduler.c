#include <windows.h>
#include "scheduler.h"
#include "process.h"
#include "logger.h"

// Global scheduler queue
PCB schedulerQueue[MAX_PROCESSES];
SchedulingResult fcfsResults[MAX_PROCESSES];
SchedulingResult priorityResults[MAX_PROCESSES];
int schedulerCount = 0;
int fcfsCount = 0;
int priorityCount = 0;

void loadProcesses(){

   schedulerCount = 0;  // reset queue first 

   for(int i = 0; i < processCount; i++){
      if(processTable[i].state == READY){
         schedulerQueue[schedulerCount] = processTable[i];  // copy all the ready processes into scheduler queue
         schedulerCount++;
      }
   }

   if(schedulerCount == 0){
      printf("\n[ERROR] No READY process(es) to load. \n");
      return;
   }

   printf("\n[SUCCESS] %d process(es) loaded into schheduler. \n", schedulerCount);

}

void fcfsScheduling(){
   // here, we check if processes have been loaded


   if(schedulerCount == 0){
      printf("\n[ERROR] No process loaded. Select Load Processes first. \n");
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
      // // waiting time
      // queue[i].waitingTime = currentTime - queue[i].arrivalTime;
      // if(queue[i].waitingTime < 0) queue[i].waitingTime = 0;

      // // turnaround time
      // queue[i].turnaroundTime = queue[i].waitingTime + queue[i].burstTime;

      // // clock simulation 
      // currentTime += queue[i].burstTime;

      // // finally, store the results 
      // fcfsResults[i].pid = queue[i].pid;
      // strncpy(fcfsResults[i].name, queue[i].name, 29);
      // fcfsResults[i].burstTime = queue[i].burstTime;
      // fcfsResults[i].arrivalTime = queue[i].arrivalTime;
      // fcfsResults[i].waitingTime = queue[i].waitingTime;
      // fcfsResults[i].turnaroundTime = queue[i].turnaroundTime;

      // // now, updating the actual process states to TERMINATED
      // int idx = findProcess(queue[i].pid);
      // if(idx != -1){
      //    processTable[idx].waitingTime = queue[i].waitingTime;
      //    processTable[idx].turnaroundTime = queue[i].turnaroundTime;
      //    processTable[idx].state = TERMINATED;
      // }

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
         processTable[idx].state = TERMINATED;
      }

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
   logEvent("FCFS Schudling complete. ");
   // logSchedulingResults();

}

void priorityScheduling(){
   // here, we check if processes have been loaded
   if(schedulerCount == 0){
      printf("\n[ERROR] No process loaded. Select Load Processes first. \n");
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
         if(queue[i].priority > queue[j + i].priority){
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
      // // waiting time
      // queue[i].waitingTime = currentTime - queue[i].arrivalTime;
      // if(queue[i].waitingTime < 0) queue[i].waitingTime = 0;

      // // turnaround time
      // queue[i].turnaroundTime = queue[i].waitingTime + queue[i].burstTime;

      // // clock simulation 
      // currentTime += queue[i].burstTime;

      // // finally, store the results 
      // priorityResults[i].pid = queue[i].pid;
      // strncpy(priorityResults[i].name, queue[i].name, 29);
      // priorityResults[i].burstTime = queue[i].burstTime;
      // priorityResults[i].arrivalTime = queue[i].arrivalTime;
      // priorityResults[i].waitingTime = queue[i].waitingTime;
      // priorityResults[i].turnaroundTime = queue[i].turnaroundTime;

      // // now, updating the actual process states to TERMINATED
      // int idx = findProcess(queue[i].pid);
      // if(idx != -1){
      //    processTable[idx].waitingTime = queue[i].waitingTime;
      //    processTable[idx].turnaroundTime = queue[i].turnaroundTime;
      //    processTable[idx].state = TERMINATED;
      // }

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
      // int idx = findProcess(queue[i].pid);
      if(idx != -1){
         processTable[idx].waitingTime = queue[i].waitingTime;
         processTable[idx].turnaroundTime = queue[i].turnaroundTime;
         processTable[idx].state = TERMINATED;
      }
      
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
      printf("%-6d %-20s %-8d %-10d%-12d %-15d\n",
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
   // logShedulingResults();

}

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

   for(int i = 0; i < count; i++){
      if(results[i].turnaroundTime > totalTime){
         totalTime = results[i].turnaroundTime;
      }
   }

   if(totalTime == 0) return 0.0;

   return ((totalBurst / totalTime) * 100.0);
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

void printSchedulingResults(){
   
   // the first step is to check if any task has been run
   if(fcfsCount == 0 && priorityCount == 0){
      printf("\n[ERROR] No scheduling results available. \n");
      printf("Run FCFS or Priority scheduler first. \n");
      return;
   }

   // printf("\n================================================================\n");
   // printf("SAVED SCHEDULING RESULTS ");
   // printf("\n================================================================\n");

   // now, FCFS results are displayed, if available
   if(fcfsCount > 0){
      printf("\nFCFS RESULTS \n");
      printf("%-8s %-22s %-10s %-14s %-17s\n", "PID", "Name", "Burst (ms)", "Wait (ms)", "Turnaround (ms)");
      printf("%-6s %-20s %-8s %-12s %-15s\n", "-------", "--------------------", "-------", "----------", "--------------");

      for(int i = 0; i < fcfsCount; i++){
         printf("%-8d %-22s %-10d %-14d %-17d\n", 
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
   }

   //then, Priority results are displayed, if any 
   if(priorityCount > 0){
      printf("\nPRIORITY RESULTS \n");
      printf("%-6s %-20s %-8s %-12s %-15s\n", "PID", "Name", "Burst (ms)", "Wait (ms)", "Turnaround (ms)");
      printf("%-6s %-20s %-8s %-12s %-15s\n", "-------", "--------------------", "-------", "----------", "--------------");

      for(int i = 0; i < priorityCount; i++){
         printf("%-6d %-20s %-8d %-12d %-15d\n",
            priorityResults[i].pid,
            priorityResults[i].name,
            priorityResults[i].burstTime,
            priorityResults[i].waitingTime,
            priorityResults[i].turnaroundTime
         );
      }

      printf("=================================================================\n");
      printf("Avg Waiting Time : %.2f ms \n", calculateAvgWaiting(priorityResults, priorityCount));
      printf("Avg Turnaround Time : %.2f ms \n", calculateAvgTurnaround(priorityResults, priorityCount));
      printf("CPU Utilization : %.2f%% \n", calculateCPUUtilization(priorityResults, priorityCount));
      printf("=================================================================\n");

   }
}

void fcfsCalculate(){

   PCB queue[MAX_PROCESSES];
   for(int i = 0; i < schedulerCount; i++){
      queue[i] = schedulerQueue[i];
   }

   int count = schedulerCount;

   // sorting tasks by arrival time
   for(int i = 0; i < count - 1; i++){
      for(int j = 0; j < count - i - 1; j++){
         if(queue[j].arrivalTime > queue[j + i].arrivalTime){
            PCB temp = queue[j];
            queue[j] = queue[j + i];
            queue[j + i] = temp;
         }
      }
   }

   // metrics are now calculate silently 
   int currentTime = 0;
   priorityCount = count;
   
   for(int i = 0; i < count; i++){
      // waiting time
      queue[i].waitingTime = currentTime - queue[i].arrivalTime;
      if(queue[i].waitingTime < 0) queue[i].waitingTime = 0;

      // turnaround time
      queue[i].turnaroundTime = queue[i].waitingTime + queue[i].burstTime;

      // clock simulation 
      currentTime += queue[i].burstTime;

      // finally, store the results 
      fcfsResults[i].pid = queue[i].pid;
      strncpy(fcfsResults[i].name, queue[i].name, 29);
      fcfsResults[i].burstTime = queue[i].burstTime;
      fcfsResults[i].arrivalTime = queue[i].arrivalTime;
      fcfsResults[i].waitingTime = queue[i].waitingTime;
      fcfsResults[i].turnaroundTime = queue[i].turnaroundTime;
   }
}
void priorityCalculate(){
  // now, the scheduler queue is copied into a local working array
   PCB queue[MAX_PROCESSES];
   for(int i = 0; i < schedulerCount; i++){
      queue[i] = schedulerQueue[i];
   }
   int count = schedulerCount;

   // the tasks are sorted by priority (buble sort, 1 = highest)
   for(int i = 0; i < count - 1; i++){
      for(int j = 0; j < count - i - 1; j++){
         if(queue[i].priority > queue[j + i].priority){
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
   }
}

void compareSchedulers(){

   // first step is to check that the processes are loaded 
   if(schedulerCount == 0){
      printf("\n[ERROR] No process(es) loaded. Select Load Processes first. \n");
      return;
   }

   printf("\n[SCHEDULER] Running comparison... \n");

   // now, both metrics calculations are run silently
   fcfsCalculate();
   priorityCalculate();

   // // comparison table header 
   // printf("\n================================================================\n");
   // printf("CPU SCHEDULING COMPARISON ");
   // printf("\n================================================================\n");
   printf("Process(es) Scheduled : %d\n" , schedulerCount);
   printf("\n-----------------------------------------------------------------\n");

   printf("%-5s %-18s %-7s %-10s %-10s %-10s %-10s\n", "PID", "Name", "Burst (ms)", "FCFS Wait (ms)", "FCFS TAT (ms)", "PRIO Wait (ms)", "PRIO TST");
   printf("%-5s %-18s %-7s %-10s %-10s %-10s %-10s\n", "-----", "--------------------", "-------", "----------", "----------", "----------", "----------");

   // here, the fcfsResults and priorityResults are macthed by PID
   for(int i = 0; i < fcfsCount; i++){
      
      // then, find matching priority by PID
      int prioWait = 0;
      int prioTAT = 0; 

      for(int j = 0; j < priorityCount; j++){
         if(priorityResults[j].pid == fcfsResults[i].pid){
            prioWait = priorityResults[j].waitingTime;
            prioTAT = priorityResults[j].turnaroundTime;
            break;
         }
      }

      printf("%-5d %-18s %-7d %-10d %-10d %-10d %-10d\n", 
         fcfsResults[i].pid,
         fcfsResults[i].name,
         fcfsResults[i].burstTime,
         fcfsResults[i].waitingTime,
         fcfsResults[i].turnaroundTime,
         prioWait,
         prioTAT
      );

   }

   // here, averages are calculated

   float fcfsAvgWait = calculateAvgWaiting(fcfsResults, fcfsCount);
   float fcfsAvgTAT = calculateAvgTurnaround(fcfsResults, fcfsCount);
   float fcfsCPU = calculateCPUUtilization(fcfsResults, fcfsCount);

   float prioAvgWait = calculateAvgWaiting(priorityResults, priorityCount);
   float prioAvgTAT = calculateAvgTurnaround(priorityResults, priorityCount);
   float prioCPU = calculateCPUUtilization(priorityResults, priorityCount);

   // summary is displayed here
   printf("\n=================================================================\n");
   printf("%-30s %-15s %-15s\n", "Metric", "FCFS", "Priority");
   printf("%-30s %-15s %-15s\n" "------------------------------", "---------------", "---------------");
   printf("%-30s %-15.2f %-15.2f\n", "Avg Waiting Time (ms)", fcfsAvgWait, prioAvgWait);
   printf("%-30s %-15.2f %-15.2f\n", "Avg Turnaround Time (ms)", fcfsAvgTAT, prioAvgTAT);
   printf("%-30s %-15.2f %-15.2f\n", "CPU Utilization (%)", fcfsCPU, prioCPU);

   //finally, here the better algorithm is shown 
   printf("\n=================================================================\n");
   printf("BETTER : ");
   if(fcfsAvgWait < prioAvgWait){
      printf("FCFS Scheduling \n");
      printf("Reason : Lower avg waiting time by %.2f ms \n", prioAvgWait - fcfsAvgWait);
   }else if(prioAvgWait < fcfsAvgWait){
      printf("Priority Scheduling \n");
      printf("Reason : Lower avg waiting time by %.2f ms \n", fcfsAvgWait - prioAvgWait);   
   }else{
      printf("TIE - Both algorithms performed equally \n");
   }
   printf("\n=================================================================\n\n");

   // processes are updated to TERMINATED 
   for(int i = 0; i < schedulerCount; i++){
      int idx = findProcess(schedulerQueue[i].pid);
      
      if(idx != 1){
         processTable[idx].state = TERMINATED;
      }
   }

   // finally, the event is logged 
   logEvent("Scheduling comparison completed - both FCFS and Proirity ran.");
   logSchedulingResults();

}