#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "process.h"
// #include "main.c"

void processMenu(){
   
   int choice;

   printf("=========================================================\n");
   printf("PROCESS MANAGEMENT\n");
   printf("=========================================================\n\n");
   printf("Current Processes: \n");
   printf("---------------------------------------------------------\n");
   
   printf("\n");
   printf("%-6s %-20s %-12s %-8s %-8s\n", "PID", "Name", "State", "Priority", "Burst");
   printf("%-6s %-20s %-12s %-8s %-8s\n", "-----", "--------------------", "------------", "--------", "-------");
   
//  PCB* current = ready_queue.front;
//  while(current) {
//      printf("%-6d %-20s %-12s %-8d %-8d\n",
//             current->pid, current->name,
//             state_to_string(current->state),
//             current->priority, current->burst_time);
//      current = current->next;
//  }

   printf("---------------------------------------------------------\n\n\n");

   printf("[1] Create New Emergency Task \n");
   printf("[2] Suspend Process \n");
   printf("[3] Terminate Process \n");
   printf("[4] View Detailed Process Information \n");
   printf("[5] View Process Queue Status \n");
   printf("[6] Back to Main Menu \n");

   printf("Enter choice: ");

   // choice = get_menu_choice(1, 7);

   scanf("%d", &choice);

}
