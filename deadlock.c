#include "deadlock.h"
#include <stdio.h>

// ====================== DETECT DEADLOCK ======================
void detectDeadlock() {
    int n = 3, m = 3;

    int alloc[3][3] = {{0,1,0}, {2,0,0}, {3,0,2}};
    int max[3][3]   = {{7,5,3}, {3,2,2}, {9,0,2}};
    int avail[3]    = {3, 3, 2};

    int need[3][3], finish[3] = {0}, safeSeq[3];
    int count = 0;

    for(int i = 0; i < n; i++)
        for(int j = 0; j < m; j++)
            need[i][j] = max[i][j] - alloc[i][j];

    printf("\n--- Deadlock Detection (Banker's Algorithm) ---\n");

    while(count < n) {
        int found = 0;
        for(int i = 0; i < n; i++) {
            if(finish[i] == 0) {
                int j;
                for(j = 0; j < m; j++) {
                    if(need[i][j] > avail[j]) break;
                }
                if(j == m) {
                    for(int k = 0; k < m; k++)
                        avail[k] += alloc[i][k];
                    safeSeq[count++] = i;
                    finish[i] = 1;
                    found = 1;
                    printf("Process P%d executed.\n", i);
                }
            }
        }
        if(found == 0) {
            printf("\n*** DEADLOCK DETECTED! ***\n");
            return;
        }
    }

    printf("\nSystem is in SAFE state.\nSafe Sequence: ");
    for(int i = 0; i < n; i++) printf("P%d ", safeSeq[i]);
    printf("\n");
}

// ====================== PREVENT DEADLOCK ======================
void preventDeadlock() {
    printf("\n--- Prevent Deadlock (Resource Request) ---\n");
    printf("This feature is under development.\n");
    // You can expand later
}

// ====================== RECOVER DEADLOCK ======================
void recoverDeadlock() {
    printf("\n--- Recover from Deadlock ---\n");
    printf("Choose a process to terminate:\n");
    printf("1. P0\n2. P1\n3. P2\n");
    int ch;
    scanf("%d", &ch);
    if(ch >= 1 && ch <= 3)
        printf("Process P%d terminated. Resources released.\n", ch-1);
    else
        printf("Invalid choice.\n");
}