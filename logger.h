#ifndef LOGGER_H
#define LOGGER_H

#include "globals.h"
#include "process.h"
#include <time.h>

void initLog();         // done
void logEvent();        // done
void logMemoryState();  // done 
void logSchedulingResults();     // done
void viewLog();         // done
void clearLog();
void closeLog();        // done


#endif