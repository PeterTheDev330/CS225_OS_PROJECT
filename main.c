#include <stdio.h>
#include "menu.h"
#include "process.h"



int main(){


    int choice;

    while(1) {

        choice = menu();

        switch(choice) {

            case 1:
                printf("Process Management\n");
                break;

            case 2:
                printf("Scheduling\n");
                break;

            case 3:
                printf("Memory Management\n");
                break;

            case 4:
                printf("Deadlock Handling\n");
                break;

            case 5:
                printf("System Logs\n");
                break;

            case 6:
                printf("System Info\n");
                break;

            case 7:
                return 0;

            default:
                printf("Invalid choice\n");
        }
    }
    return 0;
}
   

   

 