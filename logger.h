#ifndef LOGGER_H
#define LOGGER_H

#include "globals.h"
#include <time.h>

void initLog();         // done
void logEvent();
void logMemoryState();
void logSchedulingResults();
void viewLog();         // done
void closeLog();        // done


#endif