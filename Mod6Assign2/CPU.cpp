
#include "CPU.h"

CPU::CPU()
    : cyclesExecuted(0),
      contextSwitches(0),
      threadSwitches(0),
      lastPid(-1),
      lastThreadId(-1) {
}

void CPU::execute(Process& p, int threadId) {

    if (!p.hasMoreAccesses(threadId)) {
        return;
    }

    // Detect switches after the initial dispatch.
    if (lastPid != -1) {

        // Switching between processes.
        if (lastPid != p.pid) {
            contextSwitches++;
        }

        // Switching between threads.
        if (lastPid != p.pid ||
            lastThreadId != threadId) {

            threadSwitches++;
        }
    }

    lastPid = p.pid;
    lastThreadId = threadId;

    // Execute one simulated CPU cycle.
    p.tick(threadId);

    cyclesExecuted++;
}

int CPU::getCyclesExecuted() const {
    return cyclesExecuted;
}

int CPU::getContextSwitches() const {
    return contextSwitches;
}

int CPU::getThreadSwitches() const {
    return threadSwitches;
}

void CPU::printStats() const {

    std::cout << "\n===== CPU STATISTICS =====\n";

    std::cout << "CPU cycles executed: "
              << cyclesExecuted << '\n';

    std::cout << "Context switches: "
              << contextSwitches << '\n';

    std::cout << "Thread switches: "
              << threadSwitches << '\n';
}
