#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "globals.h"
#include "menu.h"
#include "process.h"
// #include "process.c"
#include "logger.h"

int main(){

   initLog(); // The logger is started at this point, before anything else
   // initMemory()  TO BE ADDED AFTER memory.c

   static int pid;
   int choice;


   while(1) {
      // printf("\nPress any key to continue...\n");
      // clearBuffer();

      choice = menu();

      switch(choice){
         case 1:
            // process management
            system("cls");
            // clearBuffer();
            int processChoice = processMenu();

            switch(processChoice){
               case 1:
                  // create Process;

                  char name[30];
                  int taskNumber, priority, burstTime, memoryRequired;
                  
                  // printf("Process Management\n");
                  system("cls");
                  // clearBuffer();
                  // system("pause");

                  printf("\n================================================================== \n");
                  printf("CREATE EMERGENCY TASK ");
                  printf("\n================================================================== \n");

                  printf("1. Ambulance Dispatch \n2. Police Unit \n3. Fire Brigade \n");
                  printf("Enter Task Number: ");
                  scanf("%d", &taskNumber);
                  taskName(taskNumber, name, sizeof(name));

                  printf("Priority (1 = Critical, 2 = High, 3 = Medium, 4 = Low, 5 = Minimal): ");
                  scanf("%d", &priority);
                  if(priority < 1 || priority > 5){
                     printf("[ERROR] Priority must be between 1 and 5. \n");
                     break;
                  }

                  printf("Burst time (ms): ");
                  scanf("%d", &burstTime);
                  if(burstTime <= 0){
                     printf("[ERROR] Burst time must be greater than 0. \n");
                     break;
                  }

                  printf("Memory required (KB, max %d): ", MEMORY_SIZE);
                  scanf("%d", &memoryRequired);
                  if(memoryRequired <= 0 || memoryRequired > MEMORY_SIZE){
                     printf("[ERROR] Memory must be between 1 and %d KB. \n", MEMORY_SIZE);
                     break;
                  }

                  createProcess(name, priority, burstTime, memoryRequired);
                  system("pause");
                  system("cls");
                  break;
               case 2:{
                  // suspend process

                  printf("\n=============================================================== \n");
                  printf("SUSPEND A TASK ");
                  printf("\n=============================================================== \n");

                  if(processCount == 0){
                     printf("[ERROR] No processes in the system. \n");
                     break;
                  }

                  printf("\nEnter PID to suspend: ");
                  scanf("%d", &pid);

                  suspendProcess(pid);

                  system("pause");
                  system("cls");

                  break;
               }
               case 3:
               // resume process
                  printf("\n=============================================================== \n");
                  printf("RESUME A TASK ");
                  printf("\n=============================================================== \n");

                  if(processCount == 0){
                     printf("[ERROR] No processes in the system. \n");
                     break;
                  }

                  printf("\nEnter PID to resume: ");
                  scanf("%d", &pid);

                  resumeProcess(pid);

                  system("pause");
                  system("cls");

                  break;
               case 4:
                  // terminate process

                  printf("\n=============================================================== \n");
                  printf("TERMINATE A TASK ");
                  printf("\n=============================================================== \n");

                  if(processCount == 0){
                     printf("[ERROR] No processes in the system. \n");
                     break;
                  }

                  printf("\nEnter PID to terminate: ");
                  scanf("%d", &pid);

                  terminateProcess(pid);

                  system("pause");
                  system("cls");

                  break;
               case 5:{
                  // view detailed process information

                  int pid;

                  printf("\n=============================================================== \n");
                  printf("DETAILED PROCESS DETAILS ");
                  printf("\n=============================================================== \n");

                  if(processCount == 0){
                     printf("[ERROR] No process in the system.\n");
                     break;
                  }

                  printf("Enter process PID: ");
                  scanf("%d", &pid);
                  while(getchar() != '\n');
                  printf("----------------------------------------------------------------\n");

                  viewDetails(pid);

                  system("pause");
                  system("cls");

                  break;
               case 6:{
                  // view process queue status 

                  printf("\n=============================================================== \n");
                  printf("READY PROCESS QUEUE ");
                  printf("\n=============================================================== \n");

                  viewProcessQueue();

                  break;
               }
               case 7:
                  // back to main menu
                  break;
               default:
                  // invalid choice
                  break;
               }
            }
            // system("pause");
            // system("cls");
            break;
         case 2:
            // cpu schdeuling
            break;
         case 3:
            // memory management 
            break;
         case 4:
            // deadlock handling 
            break;
         case 5:
            // system log

            viewLog();

            system("pause");
            system("cls");
            
            break;
         case 6:  
            // system information
            break;
         case 7: 
            // exit
            closeLog(); // Now, the logger is closed on exit more cleanly 
            return 0;
         default:
            // invalid choice
            break;
      }

   }
    return 0;
}