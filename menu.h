#ifndef MENU_H
#define MENU_H

#include "globals.h"
#include "process.h"
#include "logger.h"
#include "memory.h"
#include "scheduler.h"
#include "deadlock.h"
#include <stdio.h>

int menu(){

   int choice;

   printf("=================================================================\n");
   printf("SERC MINI - OS \nSMART EMERGENCY RESPONSE CENTRE\n");
   printf("=================================================================\n\n");

   printf("[1] Process Management \n");
   printf("[2] CPU Scheduling \n");
   printf("[3] Memory Management \n");
   printf("[4] Deadlock Handling \n");
   printf("[5] System Logs \n");
   printf("[6] System Information \n");
   printf("[7] Exit \n");

   // printf("Enter choice: ");

   choice = validateInput(1, 7);

   return choice;
}

int processMenu(){
   
   int choice;

   printf("=================================================================\n");
   printf("PROCESS MANAGEMENT\n");
   printf("=================================================================\n\n");

   // Show a process table of all the processes that are currently scheduled for processing 
   printProcessTable();
   // printf("\n-----------------------------------------------------------------\n\n");

   printf("[1] Create New Emergency Task \n");
   printf("[2] Suspend Process \n");
   printf("[3] Resume Process \n");
   printf("[4] Terminate Process \n");
   printf("[5] View Detailed Process Information \n");
   printf("[6] View Process Queue Status \n");
   printf("[7] Back to Main Menu \n");

   // printf("Enter choice: ");

   choice = validateInput(1, 7);

   return choice;
   
}

int schedulingMenu(){

   int choice;

   printf("=================================================================\n");
   printf("CPU SCHEDULING \n");
   printf("=================================================================\n\n");

   // show a table of all the processes that are ready to be  scheduled 
   printSchedulerStatus();
   // printf("\n-----------------------------------------------------------------\n\n");

   // printf("[1] Load Process into Scheduler \n");
   printf("[1] Run FCFS Scheduler \n");
   printf("[2] Run Priority Scheduler \n");
   printf("[3] Compare Both Algorithms \n");
   printf("[4] View Scheduling Results \n");
   printf("[5] Back to Main Menu \n");

   choice = validateInput(1, 6);

   return choice;
   
}

int memoryMenu(){

   int choice;

   printf("=================================================================\n");
   printf("MEMORY MANAGEMENT \n");
   printf("=================================================================\n\n");

   // Show a memory allocation table
   printMemoryTable();
   printf("\n-----------------------------------------------------------------\n\n");

   printf("[1] Allocate Memory \n");
   printf("[2] Deallocate Memory \n");
   printf("[3] View Fragmentation \n");
   printf("[4] Back to Main Menu \n");

   // printf("Enter choice: ");

   choice = validateInput(1, 5);

   return choice;
}

int deadlockMenu(){

   int choice;

   printf("=================================================================\n");
   printf("DEADLOCK HANDLING\n");
   printf("=================================================================\n\n");

   printf("[1] Detect Deadlock \n");
   printf("[2] Prevent Deadlock \n");
   printf("[3] Recover from Deadlock \n");
   printf("[4] Back to Main Menu \n");

   choice = validateInput(1, 4);

   return choice;
}


int logMenu(){

   int choice;

   printf("=================================================================\n");
   printf("SYSTEM LOG \n");
   printf("=================================================================\n\n");

   // printf("\n-----------------------------------------------------------------\n\n");

   printf("[1] View System Log \n");
   printf("[2] Clear System Log \n");
   printf("[3] Back to Main Menu \n");

   // printf("Enter choice: ");

   choice = validateInput(1, 3);

   return choice;
}
#endif