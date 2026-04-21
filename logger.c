#include "logger.h"
#include "process.h"
// #include "memory.h"           NOT YET IMPLEMENETED
// #include "Schedule.h"         NOT YET IMPLEMENETED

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
   fprintf(logFile, "==============================================\n");
   fprintf(logFile, "SERC MINI - OS \nSMART EMERGENCY RESPONSE CENTRE\n");
   fprintf(logFile, "Date / Time : %s\n", timestamp);
   fprintf(logFile, "==============================================\n\n");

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
void logMemoryState();
void logSchedulingResults();

void viewLog(){

   // Open the log file in read mode
   FILE *readFile = fopen(LOG_FILE, "r");

   // Now, we check if the opening was successful
   if(readFile == NULL){
      printf("\n[ERROR] Could not open log file. \n");
      return;
   }

   printf("==============================================\n");
   printf("SYSTEM LOG\n");
   printf("==============================================\n\n");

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

   printf("\n==============================================\n\n");
   fclose(readFile);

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
   fprintf(logFile, "==============================================\n");
   fprintf(logFile, "SERC MINI - OS \nSMART EMERGENCY RESPONSE CENTRE\n");
   fprintf(logFile, "Date / Time : %s\n", timestamp);
   fprintf(logFile, "==============================================\n\n");

   // Now, this information has to be flushed to the momery immediately 
   fflush(logFile);
   fclose(logFile);

   // For safety purposes, set to NULL
   logFile = NULL;

   printf("[LOG] Logger closed successfully.");

}
