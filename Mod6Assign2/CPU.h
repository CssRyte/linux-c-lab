
#ifndef CPU_H
#define CPU_H

#include "Process.h"
#include <iostream>

class CPU {
private:
    int cyclesExecuted;
    int contextSwitches;
    int threadSwitches;

    int lastPid;
    int lastThreadId;

public:
    CPU();

    void execute(Process& p, int threadId);

    int getCyclesExecuted() const;
    int getContextSwitches() const;
    int getThreadSwitches() const;

    void printStats() const;
};

#endif
