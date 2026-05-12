#include <stdio.h>
#include <stdlib.h>

#include "globals.h"

int validateInput(int min, int max) {
   int choice;
   char buffer[100];
   
   while(1) {
      printf("\nEnter choice: ");
      
      if(fgets(buffer, sizeof(buffer), stdin) != NULL) {
         if(sscanf(buffer, "%d", &choice) == 1) {
            if(choice >= min && choice <= max) {
               return choice;
            }
         }
      }
      printf("Invalid input. Please enter option %d to %d. ", min, max);
   }
}

void clearBuffer(){
   int value;
   value = getchar();
   if(value != '\n' && value != EOF){
      while((value = getchar()) != '\n' && value != EOF);
   }
}

int getPositiveInt(int min, int max, const char* prompt){
   int value;
   char buffer[100];

   while(1){
      printf("%s", prompt);
      if(fgets(buffer, sizeof(buffer), stdin) != NULL){
         if(sscanf(buffer, "%d", &value) == 1){
            if(value >= min && value <= max){
               return value;
            }
         }
         printf("Invalid input. Please, enter a number between %d and %d: ", min, max);
      }
   }
}