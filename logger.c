#include "logger.h"
#include "process.h"
#include "memory.h"         
#include "scheduler.h"         

// First, we create a file pointer that persists across all logger function calls
static FILE *logFile = NULL;


void initLog(){

   // Open the log file in append mode
   logFile = fopen(LOG_FILE, "a");

   // After opening, check if the file opened successfully
   if(logFile == NULL){
      printf("[ERROR] Could not open log file: %s\n", LOG_FILE);
      return;
   }
   
   // Get the current time stamp
   time_t now = time(NULL);
   struct tm *t = localtime(&now);
   char timestamp[30];
   strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);

   // Write the time session header
   fprintf(logFile, "\n");
   fprintf(logFile, "==================================================================================================================================\n");
   fprintf(logFile, "SERC MINI - OS \nSMART EMERGENCY RESPONSE CENTRE\n");
   fprintf(logFile, "Date / Time : %s\n", timestamp);
   fprintf(logFile, "==================================================================================================================================\n\n");

   // Now, this information has to be flushed to the momery immediately 
   fflush(logFile);

   printf("[LOG] Logger initialised. Writing to %s\n", LOG_FILE);

}

void logEvent(const char *event){

   // Check if the log file is open
   if(logFile == NULL){
      printf("[ERROR] Log file is not open. \n");
      return;
   }

   // Here, you get the current time stamp
   time_t now = time(NULL);
   struct tm *t = localtime(&now);
   char timestamp[30];
   strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);

   // Now, we write the timestamp event to the log file
   fprintf(logFile, "[%s] %s\n", timestamp, event);

   // The log is flushed now
   fflush(logFile);

}

void logMemoryState(){

   // first, a check is done to ensure the file is open 
   if(logFile == NULL){
      printf("\n[ERROR] Log file is not open. \n");
      return;
   }

   // now, the time stamp is retrieved 
   time_t now = time(NULL);
   struct tm *t = localtime(&now);
   char timestamp[30];
   strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);

   // the header is written at this point 
   fprintf(logFile, "\n[%s] MEMORY STATE SNAPSHOT \n", timestamp);
   fprintf(logFile, "%-8s %-12s %-12s %-12s %-10s\n", "Block", "Total (KB)", "Free (KB)", "Status", "PID");
   fprintf(logFile, "%-8s %-12s %-12s %-12s %-10s\n", "--------", "------------", "------------", "------------", "----------");

   // each memory block is now written 
   int totalFree =0;
   int totalUsed = 0;

   for(int i = 0; i < memoryBlockCount; i++){
      MemoryBlock *b = &memoryTable[i];

      if(b -> isOccupied){
         totalUsed += b -> totalSize - b -> freeSize;
      }else{
         totalFree += b -> freeSize;
      }

      fprintf(logFile, "%-8d %-12d %-12d %-12s %-10d\n",
         b -> blockID,
         b -> totalSize,
         b -> freeSize, 
         b -> isOccupied ? "OCCUPIED" : "FREE",
         b -> occupiedByPID
      );

      // and finally, a summary is written 
      fprintf(logFile, "Total Memory : %d KB\n", MEMORY_SIZE);
      fprintf(logFile, "Used Memory : %d KB\n", totalUsed);
      fprintf(logFile, "Free Memory : %d KB\n", totalFree);
      fprintf(logFile, "END OF MEMORY SNAPSHOT \n\n");

      // and the log is flushed 
      fflush(logFile);
   }
}

void logSchedulingResults(){

   // first, a check is done to ensure the file is open 
   if(logFile == NULL){
      printf("\n[ERROR] Log file is not open. \n");
      return;
   }

   // here, a check is initated to check if there is anything in the log file
   if(fcfsCount == 0 && priorityCount == 0){
      return;
   }

   // now, the time stamp is retrieved 
   time_t now = time(NULL);
   struct tm *t = localtime(&now);
   char timestamp[30];
   strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);

   // the header is written at this point 
   fprintf(logFile, "\n[%s] MEMORY STATE SNAPSHOT \n", timestamp);

   // FCFS results are written, if available 
   if(fcfsCount > 0){
      fprintf(logFile, "\nFCFS RESULTS \n");
      fprintf(logFile, "%-6s %-20s %-8s %-12s %-15s\n", "PID", "Name", "Burst (ms)", "Wait (ms)", "Turnaround (ms)");
      fprintf(logFile, "%-6s %-20s %-8s %-12s %-15s\n", "------", "--------------------", "--------", "------------", "---------------");
  
      for(int i = 0; i < fcfsCount; i++){
         printf("%-6d %-20s %-8d %-12d %-15d\n",
            fcfsResults[i].pid,
            fcfsResults[i].name,
            fcfsResults[i].burstTime,
            fcfsResults[i].waitingTime,
            fcfsResults[i].turnaroundTime
         );
      }

      fprintf(logFile, "Avg Waiting Time : %.2f ms \n", calculateAvgWaiting(fcfsResults, fcfsCount));
      fprintf(logFile, "Avg Turnaround Time : %.2f ms \n", calculateAvgTurnaround(fcfsResults, fcfsCount));
      fprintf(logFile, "CPU Utilization : %.2f%% \n", calculateCPUUtilization(fcfsResults, fcfsCount));      
   }

      // Priority results are written, if available 
   if(fcfsCount > 0){
      fprintf(logFile, "PRIORITY RESULTS \n");
      fprintf(logFile, "%-6s %-20s %-8s %-12s %-15s\n", "PID", "Name", "Burst (ms)", "Wait (ms)", "Turnaround (ms)");
      fprintf(logFile, "%-6s %-20s %-8s %-12s %-15s\n", "------", "--------------------", "--------", "------------", "---------------");


      for(int i = 0; i < priorityCount; i++){
         fprintf(logFile, "%-6d %-20s %-8d %-12d %-15d\n",
            priorityResults[i].pid,
            priorityResults[i].name,
            priorityResults[i].burstTime,
            priorityResults[i].waitingTime,
            priorityResults[i].turnaroundTime
         );
      }
      
      fprintf(logFile, "Avg Waiting Time : %.2f ms \n", calculateAvgWaiting(priorityResults, priorityCount));
      fprintf(logFile, "Avg Turnaround Time : %.2f ms \n", calculateAvgTurnaround(priorityResults, priorityCount));
      fprintf(logFile, "CPU Utilization : %.2f%% \n", calculateCPUUtilization(priorityResults, priorityCount));  
   }

   // comparison summary is written here, if both algorithms ran 
   if(fcfsCount > 0 && priorityCount > 0){
      float fcfsAvgWait = calculateAvgWaiting(fcfsResults, fcfsCount);
      float prioAvgWait = calculateAvgWaiting(priorityResults, priorityCount);

      fprintf(logFile, "\nCOMPARISON SUMMARY \n");
      fprintf(logFile, "FCFS Avg Wait : %.2f ms \n", fcfsAvgWait);
      fprintf(logFile, "Priority Avg Wait : %.2f ms \n", prioAvgWait);
      fprintf(logFile, "Better : ");

      if(fcfsAvgWait < prioAvgWait){
         fprintf(logFile, "FCFS (Lower wait by %.2f ms) \n", prioAvgWait - fcfsAvgWait);
      }else if(prioAvgWait < fcfsAvgWait){
         fprintf(logFile, "Priority (Lower wait by %.2f ms) \n", fcfsAvgWait - prioAvgWait);
      }else{
         fprintf(logFile, "TIE \n");
      }

   }

   fprintf(logFile, "END SCHEDULING SNAPSHOT \n\n");

   // and finally, the log is flushed 
   fflush(logFile);
}

void viewLog(){

   // Open the log file in read mode
   FILE *readFile = fopen(LOG_FILE, "r");

   // Now, we check if the opening was successful
   if(readFile == NULL){
      printf("\n[ERROR] Could not open log file. \n");
      return;
   }

   printf("==================================================================================================================================\n");
   printf("SYSTEM LOG\n");
   printf("==================================================================================================================================\n\n");

   // Here, we read and print every line
   char line[256];
   int lineCount = 0;

   while(fgets(line, sizeof(line), readFile) != NULL){
      printf("%s", line);
      lineCount++; 
   }

   // In cases where the log file is empty, it is handled here
   if(lineCount == 0){
      printf("\nLog file is empty. \n");
   }

   printf("\n==================================================================================================================================\n\n");
   fclose(readFile);

}

void clearLog(){
   // Here, we read and print every line
   char line[256];
   int lineCount = 0;

   // Open the log file in read mode
   FILE *readFile = fopen(LOG_FILE, "r");

   // Check if the file opened successfully
   if(logFile == NULL){
      printf("[ERROR] Could not open log file: %s\n", LOG_FILE);
      return;
   }

   while(fgets(line, sizeof(line), readFile) != NULL){
      lineCount++; 
   }

   // In cases where the log file is empty, it is handled here
   if(lineCount == 0){
      printf("\n[MESSAGE] Log file is aleady empty. \n");
   }else{
      // Open the log file in append mode
      logFile = fopen(LOG_FILE, "w");
      printf("\n[SUCCESS] Log file cleared successfully. \n");
   }

   // // Now, this information has to be flushed to the memory immediately 
   fflush(logFile);

}

void closeLog(){

   // Check if the file is already opened 
   if(logFile == NULL){
      printf("[ERROR] Log file is not open.\n");
      return;
   }

   // Get the closing time stamp
   time_t now = time(NULL);
   struct tm *t = localtime(&now);
   char timestamp[30];
   strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);

   // Write the closing time session footer
   fprintf(logFile, "\n");
   fprintf(logFile, "==================================================================================================================================\n");
   fprintf(logFile, "SERC MINI - OS \nSMART EMERGENCY RESPONSE CENTRE\n");
   fprintf(logFile, "Date / Time : %s\n", timestamp);
   fprintf(logFile, "==================================================================================================================================\n\n");

   // Now, this information has to be flushed to the momery immediately 
   fflush(logFile);
   fclose(logFile);

   // For safety purposes, set to NULL
   logFile = NULL;

   printf("[LOG] Logger closed successfully.");

}
