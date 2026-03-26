#
#ifndef MENU_H
#define MENU_H

#include <stdio.h>

// int get_menu_choice(int min, int max) {
//    int choice;
//    char buffer[10];
    
//     while(1) {
//         printf("\nEnter choice: ", min, max);
        
//         if(fgets(buffer, sizeof(buffer), stdin) != NULL) {
//             if(sscanf(buffer, "%d", &choice) == 1) {
//                if(choice >= min && choice <= max) {
//                   return choice;
//                }
//             }
//         }
//         printf("Invalid input. Please enter option %d to %d.\n", min, max);
//     }
// }

int menu(){

   int choice;

   printf("==============================================\n");
   printf("SERC MINI - OS \nSMART EMERGENCY RESPONSE CENTRE\n");
   printf("==============================================\n\n");
   // printf("SYSTEM STATUS");
   // printf("==============================================\n\n");

   printf("[1] Process Management \n");
   printf("[2] CBU Scheduling \n");
   printf("[3] Memory Management \n");
   printf("[4] Deadlock Handling \n");
   printf("[5] System Logs \n");
   printf("[6] System Information \n");
   printf("[7] Exit \n");

   printf("Enter choice: ");

   // choice = get_menu_choice(1, 7);

   scanf("%d", &choice);

   return choice;
}

#endif