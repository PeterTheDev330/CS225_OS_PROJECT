#include <stdio.h>
#include <stdlib.h>
#include "menu.h"
#include "process.h"

int currentTime = 0;

int main(){


    int choice;

    while(1) {

        choice = menu();

        switch(choice) {

            case 1:
               printf("Process Management\n");
               // processMenu();
               system("pause");
               system("cls");
               break;

            case 2:
               printf("Scheduling\n");
               system("pause");
               system("cls");
               break;

            case 3:
               printf("Memory Management\n");
               system("pause");
               system("cls");
               break;

            case 4:
               printf("Deadlock Handling\n");
               system("pause");
               system("cls");
               break;

            case 5:
               printf("System Logs\n");
               system("pause");
               system("cls");
               break;

            case 6:
               printf("System Info\n");
               system("pause");
               system("cls");
               break;

            case 7:
               return 0;

            default:
               printf("Invalid choice\n");
               system("pause");
               system("cls");
        }
    }

    return 0;
}