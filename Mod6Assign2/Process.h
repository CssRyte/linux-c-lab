
#ifndef PROCESS_H
#define PROCESS_H

#include <map>
#include <deque>
#include <vector>
#include <cstddef>

struct MemoryAccess {
    unsigned int address;
    char accessType;
};

struct ThreadState {
    int threadId;
    int priority;
    int cpuBurstRemaining = 0;
    std::deque<MemoryAccess> memoryAccesses;
};

class Process {
public:
    int pid;
    int priority;
    int cpuBurstRemaining = 0;

    std::map<int, ThreadState> threads;
    std::vector<int> threadOrder;

    Process(int pid, int priority);

    void addThread(int threadId, int threadPriority);

    void addAccess(int threadId,
                   unsigned int address,
                   char accessType);

    bool hasMoreAccesses() const;

    bool hasMoreAccesses(int threadId) const;

    MemoryAccess nextAccess(int threadId) const;

    void tick(int threadId);
};

#endif
