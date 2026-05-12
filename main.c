#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "globals.h"
#include "menu.h"
#include "process.h"
#include "memory.h"
#include "scheduler.h"
#include "logger.h"
#include "deadlock.h"

int main(){

   initLog();     // The logger is started at this point, before anything else.
   initMemory();  // The memory block is initialized here, only once.

   static int pid;
   int choice;

   while(1){

      choice = menu();

      switch(choice){
         case 1:
            // process management
            system("cls");

            int processChoice;

            do{
               processChoice = processMenu();

               switch(processChoice){
                  case 1:{
                     // create Process;

                     char name[30];
                     int taskNumber, priority, burstTime, memoryRequired;

                     system("cls");

                     // Show a process table of all the processes that are currently scheduled for processing 
                     // printProcessTable();

                     printf("\n================================================================= \n");
                     printf("CREATE EMERGENCY TASK ");
                     printf("\n================================================================= \n\n");
                     printProcessTable();
                     printf("1. Ambulance Dispatch \n2. Police Unit \n3. Fire Brigade \n\n");
                     printf("Enter Task Number: ");
                     // getPositiveInt(1, 3, "Enter Task Number: ");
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

                     // processChoice = processMenu();

                     break;
                  }
                  case 2:{
                     // suspend process
                     system("cls");

                     printf("\n================================================================= \n");
                     printf("SUSPEND A TASK ");
                     printf("\n================================================================= \n");
                     printProcessTable();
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
                  case 3:{
                  // resume process
                     system("cls");

                     printf("\n================================================================= \n");
                     printf("RESUME A TASK ");
                     printf("\n================================================================= \n");
                     printProcessTable();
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
                  }
                  case 4:{
                     // terminate process

                     system("cls");

                     printf("\n================================================================= \n");
                     printf("TERMINATE A TASK ");
                     printf("\n================================================================= \n");
                     printProcessTable();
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
                  }
                  case 5:{
                     // view detailed process information
                     system("cls");

                     int pid;

                     printf("\n================================================================= \n");
                     printf("DETAILED PROCESS DETAILS ");
                     printf("\n================================================================= \n");
                     // printProcessTable();
                     if(processCount == 0){
                        printf("[ERROR] No process in the system.\n");
                        break;
                     }
                     printProcessTable();
                     printf("-----------------------------------------------------------------\n");

                     printf("Enter process PID: ");
                     scanf("%d", &pid);
                     while(getchar() != '\n');
                     printf("-----------------------------------------------------------------\n");

                     system("cls");

                     viewDetails(pid);

                     system("pause");
                     system("cls");

                     break;
                  }
                  case 6:{
                     // view process queue status 
                     system("cls");

                     printf("\n================================================================= \n");
                     printf("READY PROCESS QUEUE ");
                     printf("\n================================================================= \n");

                     viewProcessQueue();

                     system("pause");
                     system("cls");

                     break;
                  }
                  case 7:{
                     // back to main menu
                     system("cls");

                     break;
                  }
                  default:{
                     // invalid choice
                     break;
                  }
               }


               // if(processChoice != 7){
               //    system("cls");
               // }
            }while(processChoice != 7);

            break;
         case 2:
            // cpu schdeuling
            system("cls");

            int schedulingChoice;

            do{
               schedulingChoice = schedulingMenu();

               switch(schedulingChoice){
                  case 1:{
                     // run FCFS

                     system("cls");

                     printf("\n=================================================================\n");
                     printf("FCFS SCHEDULING ");
                     printf("\n=================================================================\n");

                     fcfsScheduling();

                     system("pause");
                     system("cls");
                     
                     break;
                  }
                  case 2:{
                     // run Priorit 

                     system("cls");

                     printf("\n=============================================================================\n");
                     printf("PRIORITY SCHEDULING ");
                     printf("\n=============================================================================\n");

                     priorityScheduling();

                     system("pause");
                     system("cls");
                     
                     break;
                  }
                  case 3:{
                     // compare algorithms

                     system("cls");

                     printf("\n===============================================================================================\n");
                     printf("CPU SCHEDULING COMPARISON ");
                     printf("\n===============================================================================================\n");

                     compareSchedulers();

                     system("pause");
                     system("cls");
                     
                     break;
                  }
                  case 4:{
                     // view scheduling results 

                     system("cls");

                     printf("\n=============================================================================\n");
                     printf("SAVED SCHEDULING RESULTS ");
                     printf("\n=============================================================================\n");

                     printSchedulingResults();

                     system("pause");
                     system("cls");
                     
                     break;
                  }
                  case 5:{
                     // back to main menu

                     // system("pause");
                     system("cls");
                     
                     break;
                  }
                  default:{
                     // invalid inputs

                     break;
                  }
               }

            }while(schedulingChoice != 5);

            break;

         case 3:
            // memory management 

            system("cls");

            int memoryChoice;

            do{
               memoryChoice = memoryMenu();

               switch(memoryChoice){
                  case 1:{
                     // allocate memory 

                     int pid, strategy;

                     system("cls");

                     printf("\n================================================================= \n");
                     printf("ALLOCATE MEMORY ");
                     printf("\n================================================================= \n");

                     if(processCount == 0){
                        printf("\n[ERROR] No process in the system. \n");
                        break;
                     }

                     // showing the process table so the user can easily see available PIDs
                     printProcessTable();

                     printf("Enter PID to allocate memory: ");
                     scanf("%d", &pid);
                     while(getchar() != '\n');

                     // now, a process is searched to be allocated the memory requirements 
                     int i = findProcess(pid);

                     if(i == -1){
                        printf("\n[ERROR] PID %d not found. \n", pid);

                        system("pause");
                        system("cls");

                        break;
                     }

                     // show the available allocation strategies 
                     printf("\nSelect allocation strategy. \n");
                     printf("\n1. First - Fit \n2. Best - Fit \n\n");
                     printf("Enter choice: ");
                     scanf("%d", &strategy);
                     while(getchar() != '\n');

                     if(strategy == 1){
                        allocateMemory(pid, processTable[i].memoryRequired, FIRST_FIT);
                     }else if(strategy == 2){
                        allocateMemory(pid, processTable[i].memoryRequired, BEST_FIT);
                     }else{
                        printf("\n[ERROR] Invalid strategy choice. \n");
                     }

                     system("pause");
                     system("cls");

                     break;
                  }
                  case 2:{
                     // deallocate memory

                     int pid; 

                     system("cls");

                     printf("\n================================================================= \n");
                     printf("DEALLOCATE MEMORY ");
                     printf("\n================================================================= \n");

                     if(processCount == 0){
                        printf("[ERROR] No process in the system. \n");
                        break;
                     }

                     printMemoryTable();

                     printf("Enter PID to deallocate: ");
                     scanf("%d", &pid);
                     while(getchar() != '\n');

                     deallocateMemory(pid);

                     system("pause");
                     system("cls");

                     break;

                  }
                  case 3:{
                     // view fragmentation
                     system("cls");

                     printf("\n================================================================= \n");
                     printf("CALCULATE MEMORY FRAGMENTATION ");
                     printf("\n================================================================= \n");

                     calculateFragmentation();

                     system("pause");
                     system("cls");

                     break;
                  }
                  case 4:{
                     // back to menu

                     // system("pause");
                     system("cls");

                     break;
                  }
                  default:{
                     // invalid choice
                     break;
                  }
               }
                  
            }while(memoryChoice != 4);
            
            break;
         case 4:
            
             // deadlock handling 
               system("cls");
               int deadlockChoice;

               do {
                 deadlockChoice = deadlockMenu();

               switch(deadlockChoice) {
                  case 1:
                     detectDeadlock();

                     system("pause");
                     system("cls");
                     break;
                  case 2:
                     preventDeadlock();

                     system("pause");
                     system("cls");
                     break;
                  case 3:
                     recoverDeadlock();

                     system("pause");
                     system("cls");
                     break;
                  case 4:
                     printf("Returning to main menu...\n");

                     // system("pause");
                     system("cls");
                     break;
                  default:
                     printf("Invalid choice!\n");
            }
            // if(deadlockChoice != 4) {
            //       system("pause");
            //       system("cls");
            // }
            } while(deadlockChoice != 4);

            break;
         case 5:
            // system log
            system("cls");
            int logChoice;

            do{

               logChoice = logMenu();

               switch(logChoice){
                  case 1:{
                     system("cls");

                     viewLog();

                     system("pause");
                     system("cls");

                     break;
                  }
                  case 2:{
                     system("cls");

                     clearLog();

                     system("pause");
                     system("cls");

                     break;
                  }
                  case 3:{
                     system("cls");

                     // back to main menu
                     break;
                  }
                  default:{
                     // invalid choices 

                     break;
                  }

               }

               if(logChoice != 3) {
                  // system("pause");
                  system("cls");
               }
            } while(logChoice != 3);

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