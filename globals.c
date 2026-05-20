#include <stdio.h>
#include <stdlib.h>

#include "globals.h"

void clearBuffer(){
   int value;
   value = getchar();
   if(value != '\n' && value != EOF){
      while((value = getchar()) != '\n' && value != EOF);
   }
}

int validateInput(int min, int max, const char* prompt){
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