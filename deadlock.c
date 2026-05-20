#include "deadlock.h"
#include <stdio.h>
#include <ctype.h>

#include "deadlock.h"
#include "logger.h"

#define NUM_RESOURCES 5

//Resource names for display are declared here
char resourceNames[NUM_RESOURCES][20] = {
    "Ambulances",
    "Medical Kits",
    "Police Cars",
    "Radio Channels",
    "Fire Trucks"
};

// Now, here, Banker's Algorithm data structures are declared 
int totalResources[NUM_RESOURCES];
int availableResources[NUM_RESOURCES];
int maximumResources[MAX_PROCESSES][NUM_RESOURCES];
int allocation[MAX_PROCESSES][NUM_RESOURCES];
int neededResources[MAX_PROCESSES][NUM_RESOURCES];



void initDeadlock(){

    // first, the total resources are set
    totalResources[0] = 5;  // Total Ambulances 
    totalResources[1] = 5;  // Total Medical Kits
    totalResources[2] = 4;  // Total Police Cars
    totalResources[3] = 6;  // Total Radio Channels
    totalResources[4] = 4;  // Total Fire Trucks

    // The available resources are set equal to the total
    for(int i = 0; i < NUM_RESOURCES; i++){
        availableResources[i] = totalResources[i];
    }

    // Now, all the matrices are zeroed out 
    for(int i = 0; i < MAX_PROCESSES; i++){
        for(int j = 0; j < NUM_RESOURCES; j++){
            maximumResources[i][j] = 0;
            allocation[i][j] = 0;
            neededResources[i][j] = 0;
        }
    }

    logEvent("Deadlock resource manager initialized. \n");

}

int getTaskType(char *name){

    // For easier comparison, the names are converted to lower case
    char lower[30];
    strncpy(lower, name, 29);
    lower[29] = '\0';

    for(int i = 0; lower[i]; i++){
        lower[i] = tolower(lower[i]);
    }

    if(strstr(lower, "ambulance") != NULL) return 0;
    if(strstr(lower, "police") != NULL) return 1;
    if(strstr(lower, "fire") != NULL) return 2;

    return -1;      // this implies the task in unknown 

}

void printResourceTable(){

    printf("\n=================================================================\n");
    printf("RESOURCES AVAILABLE ");
    printf("\n=================================================================\n");
    printf("%-15s %-10s %-10s %-10s \n", "Resource", "Available", "Total", "Used");
    printf("%-15s %-10s %-10s %-10s \n", "---------------", "----------", "----------", "----------");

    for(int i = 0; i < NUM_RESOURCES; i++){
        int used = totalResources[i] - availableResources[i];
        printf("%-15s %-10d %-10d %-10d \n", 
            resourceNames[i],
            availableResources[i],
            totalResources[i],
            used
        );
    }

    printf("\n=================================================================\n\n");

}

int requestResources(int pid, int request[]){

    // first, the process is located 
    int idx = findProcess(pid);
    if(idx == -1){
        printf("\n[ERROR] Process PID %d not found. \n", pid);

        return -1;
    }

    PCB *p = &processTable[idx];

    if(processTable[idx].state == TERMINATED){
        printf("\n[ERROR] Cannot allocate resources to terminated process. \n");

        return -1;
    }

    // the task type is detected here
    int taskType = getTaskType(p -> name);
    if(taskType == -1){
        printf("\n[ERROR] Unkown task type for process %s. \n", p -> name);
        printf("Name must contain 'Ambulance', 'Police' or 'Fire'. \n");

        return -1;
    }

    // now, the relevant resources are determined according to the task type
    int relevantResources[NUM_RESOURCES];
    for(int i = 0; i < NUM_RESOURCES; i++){
        relevantResources[i] = 0;
    }

    printf("\n[DEADLOCK] Process: %s (PID %d) \n", p -> name, p -> pid);
    printf("=================================================================\n");

    if(taskType ==  0){
        // Ambulance Dispatch - this task need Ambulances and Medical Kits 
        relevantResources[0] = 1;   // Ambulance
        relevantResources[1] = 1;   // Medical Kits
        printf("Task Type       :   Ambulance Dispatch \n");
        printf("Resources       :   Ambulances, Medical Kits \n");
    }else if(taskType == 1){
        // Police Unit - this task need Ambulances and Medical Kits 
        relevantResources[2] = 1;   // Police Cars
        relevantResources[3] = 1;   // Radio Channels
        printf("Task Type       :   Police Unit \n");
        printf("Resources       :   Police Cars, Radio Channels \n");
    }else if(taskType == 2){
        // Fire Brigade - this task need Ambulances and Medical Kits 
        relevantResources[4] = 1;   // Fire Trucks 
        printf("Task Type       :  Fire Brigade \n");
        printf("Resources       :  Fire Trucks \n");
    }

    printf("=================================================================\n");
    
    // first, collect the maximum demand for each process
    printf("\nEnter maximum demand for each resource: \n");
    for(int i = 0; i < NUM_RESOURCES; i++){
        if(relevantResources[i]){
            printf("Max %s needed: ", resourceNames[i]);
            scanf("%d", &maximumResources[idx][i]);
            while(getchar() != '\n');

            if(maximumResources[idx][i] > totalResources[i]){
                printf("[INFO] Clamped to %d. \n", totalResources[i]);
                maximumResources[idx][i] = totalResources[i];
            }
        }
    }

    // the actual request for each process is now collected
    printf("\n\nEnter actual request for each resource: \n");
    for(int i = 0; i < NUM_RESOURCES; i++){
        if(relevantResources[i]){
            printf("Request %s: ", resourceNames[i]);
            scanf("%d", &request[i]);
            while(getchar() != '\n');

            // now, validation is done to ensure that request <= maximum 
            if(request[i] > maximumResources[idx][i]){
                printf("[ERROR] Request exceeds maximum demand (%d). \n", maximumResources[idx][i]);

                return -1;
            }

            // then to validate that request <= available
            if(request[i] > availableResources[i]){
                printf("ERROR] Not enough %s available. Only %d left. \n", resourceNames[i], availableResources[i]);

                return -1;
            }
        }
    }

    // and so the allocation is done
    for(int i = 0; i < NUM_RESOURCES; i++){
        if(relevantResources[i]){
            availableResources[i] -= request[i];
            allocation[idx][i] += request[i];
            neededResources[idx][i] = maximumResources[idx][i] - allocation[idx][i];
        }
    }

    int hasResources = 0;
    for(int i = 0; i < NUM_RESOURCES; i++){
        if(allocation[idx][i] > 0){
            hasResources = 1;
        }
    }
    if(p -> memoryBlockID != -1 && hasResources == 1){
      
      processTable[idx].state = READY;
      addToSchedulerQueue(processTable[idx].pid);

   }
    // a safety check is now run
    printf("\n[DEADLOCK] Running Banker's Algorithm Safety check... \n");
    if(isSafeState()){

        printf("\n[SUCCESS] Resources granted to PID %d (%s). \n", pid, p -> name);
        printf("=================================================================\n");
        for(int i = 0; i < NUM_RESOURCES; i++){
            if(relevantResources[i] && request[i] > 0){
                printf("%-15s : %d allocated \n", resourceNames[i], request[i]);
            }
        }
        printf("=================================================================\n");

        char entry[100];
        sprintf(entry, "Resources granted to Process %d (%s) - Safe State confirmed. ", pid, p -> name);
        logEvent(entry);

        return 1;
    }else{

        // show unsafe state message and rollback 
        printf("\n[DENIED] Request denied - would cause unsafe state.\n");
        printf("Rolling back to allocation... \n");

        for(int i = 0; i < NUM_RESOURCES; i++){
            if(relevantResources[i]){
                availableResources[i] += request[i];
                allocation[idx][i] -= request[i];
                neededResources[idx][i] = maximumResources[idx][i] - allocation[idx][i];
            }
        }

        // logging the event now
        char entry[100];
        sprintf(entry, "Resource request DENIED for Process %d (%s) - Unafe State detetcted.", pid, p -> name);
        logEvent(entry);

        return 0;       // showing that request was denied 
    }
    
}

void releaseResources(int pid){

    // first step is to find the process
    int idx = findProcess(pid);
    if(idx == -1){
        printf("\n[ERROR] Process %d not found. \n", pid);
        return;
    }

    PCB *p = &processTable[idx];

    // here, the process is checked to see if it has resources 
    int hasResources = 0;
    for(int i = 0; i < NUM_RESOURCES; i++){
        if(allocation[idx][i] > 0){
            hasResources = 1;
            break;
        }
    }

    if(processTable[idx].state == TERMINATED){
        printf("\n[ERROR] Cannot release resources to terminated process. \n");

        return;    

    }else if(!hasResources){
        printf("\n[ERROR] Process %d (%s) has no resources allocated. \n", pid, p -> name);

        return;
    }

    // the resources being released, if any, are displayed 
    printf("\n[DEADLOCK] Releasing resources for Process %d (%s)... \n", pid, p -> name);
    printf("=================================================================\n");
    printf("%-15s %-12s \n", "Resource", "Released");
    printf("%-15s %-12s \n", "---------------", "------------");

    // and finally, all resources are released 
    for(int i = 0; i < NUM_RESOURCES; i++){
        if(allocation[idx][i] > 0){
            printf("%-15s %-12d \n", resourceNames[i], allocation[idx][i]);

            // and the released resource is added back to available resources
            availableResources[i] += allocation[idx][i];

            // finally, the allocation and the needed resources are reset
            allocation[idx][i] = 0;
            neededResources[idx][i] = 0;
            maximumResources[idx][i] = 0;
        }
    }

    printf("=================================================================\n");

    // a confirmation is shwon to the user
    printf("\n[SUCCESS] All resources released for  Process %d (%s). \n", pid, p -> name);
    printf("\nUpdated Availability: \n");
    for(int i = 0; i < NUM_RESOURCES; i++){
        printf("%-15s : %d / %d \n", resourceNames[i], availableResources[i], totalResources[i]);
    }

    printf("\n");

    // then the release is logged 
    char entry[100];
    sprintf(entry, "Resources released by Process %d (%s)", pid, p -> name);
    logEvent(entry);

}
void releaseResourcesSilently(int pid){

    // first step is to find the process
    int idx = findProcess(pid);

    PCB *p = &processTable[idx];

    // and finally, all resources are released 
    for(int i = 0; i < NUM_RESOURCES; i++){
        if(allocation[idx][i] > 0){
            // and the released resource is added back to available resources
            availableResources[i] += allocation[idx][i];

            // finally, the allocation and the needed resources are reset
            allocation[idx][i] = 0;
            neededResources[idx][i] = 0;
            maximumResources[idx][i] = 0;
        }
    }

    // then the release is logged 
    char entry[100];
    sprintf(entry, "Resources released by Process %d (%s)", pid, p -> name);
    logEvent(entry);

}

int isSafeState(){

    // here, working copies are created
    int work[NUM_RESOURCES];
    int finish[MAX_PROCESSES];

    // then, work starts as current available resources
    for(int i = 0; i < NUM_RESOURCES; i++){
        work[i] = availableResources[i];
    }

    // here, no process is finished just yet
    for(int i = 0; i < MAX_PROCESSES; i++){
        finish[i] = 0;
    }

    // the safe sequence array is displayed
    int safeSequence[MAX_PROCESSES];
    int safeCount = 0;

    // now, to find the safe sequence, the following is done
    int found = 1;
    while(found){
        found = 0;

        for(int i = 0; i < processCount; i++){

            // finished and terminated processes are skipped
            if(finish[i] == 1) continue;
            if(processTable[i].state == TERMINATED &&
                allocation[i][0] == 0 && 
                allocation[i][1] == 0 && 
                allocation[i][2] == 0 && 
                allocation[i][3] == 0 && 
                allocation[i][4] == 0
            ){
                finish[i] = 1;
                continue;
            }

            // a check is initiated to see if the need <= work
            int canFinish = 1;
            for(int j = 0; j < NUM_RESOURCES; j++){
                if(neededResources[i][j] > work[j]){
                    canFinish = 0;
                    break;
                }
            }

            // if a process can finish, the following is executed 
            if(canFinish){

                // here, the allocation is added back to work, after pretending that it finishes
                for(int j = 0; j < NUM_RESOURCES; j++){
                    work[j] += allocation[i][j];
                }

                // now, a process is marked as finished 
                // finish[i];
                finish[i] = 1;

                // and then it's added to the safe state sequence
                safeSequence[safeCount++] = processTable[i].pid;

                found = 1;
            }
        }
    }

    // and then checking if all the processes have finished executing
    int allFinished = 1;
    for(int i = 0; i < processCount; i++){
        if(finish[i] == 0){
            allFinished = 0;
            break;
        }
    }

    // finally, the results are displayed 
    if(allFinished){
        printf("\n[SAFE] System is in a SAFE STATE. \n");
        printf("Safe sequence: ");
        for(int i = 0; i < safeCount; i++){
            printf("PID %d", safeSequence[i]);
            if(i < safeCount - 1) printf (" -> ");
        }
        printf("\n");

        return 1;   // meaning its safe 

    }else{
        printf("\n[UNSAFE] System is in an UNSAFE STATE. \n");
        printf("Deadlock may occur. \n");

        return 0;   // meaning its unsafe 
    }
}


void printAllocationTable(){

    printf("\n================================================================================================================\n");
    printf("RESOURCE ALLOCATION TABLE");
    printf("\n================================================================================================================\n");

    printf("%-6s %-20s", "PID", "Name");
    for(int j = 0; j < NUM_RESOURCES; j++){
        printf("%-15s", resourceNames[j]);
    }
    printf("\n");

    printf("%-6s %-20s", "------", "------------------");
    for(int j = 0; j < NUM_RESOURCES; j++){
        printf("%-15s", "---------------");
    }
    printf("\n");

    // here comes the allocation matrix
    printf("\nALLOCATED: \n");
    for(int i = 0; i < processCount; i++){
        printf("%-6d %-20s", processTable[i].pid, processTable[i].name);
        for(int j = 0; j < NUM_RESOURCES; j++){
            printf("%-15d", allocation[i][j]);
        }
        printf("\n");

    }

    // here comes the maximum matrix
    printf("\nMAXIMUM: \n");
    for(int i = 0; i < processCount; i++){
        printf("%-6d %-20s", processTable[i].pid, processTable[i].name);
        for(int j = 0; j < NUM_RESOURCES; j++){
            printf("%-15d", maximumResources[i][j]);
        }
        printf("\n");

    }

    // here comes the needed matrix
    printf("\nNEEDED: \n");
    for(int i = 0; i < processCount; i++){
        printf("%-6d %-20s", processTable[i].pid, processTable[i].name);
        for(int j = 0; j < NUM_RESOURCES; j++){
            printf("%-15d", neededResources[i][j]);
        }
        printf("\n");

    }

    // here comes the resources that are available
    printf("\nAVAILABLE: \n");
    printf("\t\t\t   ");
    for(int j = 0; j < NUM_RESOURCES; j++){
        printf("%-15d", availableResources[j]);
    }

    printf("\n================================================================================================================\n\n");

}
