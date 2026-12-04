
#include "Process.h"
#include <stdexcept>

Process::Process(int pid, int priority)
    : pid(pid), priority(priority) {
}

void Process::addThread(int threadId,
                        int threadPriority) {
    if (threads.count(threadId) == 0) {
        ThreadState thread;

        thread.threadId = threadId;
        thread.priority = threadPriority;

        threads.emplace(threadId, thread);
        threadOrder.push_back(threadId);
    }
}

void Process::addAccess(int threadId,
                        unsigned int address,
                        char accessType) {

    if (accessType != 'R' && accessType != 'W') {
        throw std::invalid_argument("Invalid access type");
    }

    if (threads.count(threadId) == 0) {
        addThread(threadId, priority);
    }

    threads.at(threadId).memoryAccesses.push_back(
        {address, accessType}
    );

    threads.at(threadId).cpuBurstRemaining++;
    cpuBurstRemaining++;
}

bool Process::hasMoreAccesses() const {
    return cpuBurstRemaining > 0;
}

bool Process::hasMoreAccesses(int threadId) const {
    auto it = threads.find(threadId);

    return it != threads.end() &&
           !it->second.memoryAccesses.empty();
}

MemoryAccess Process::nextAccess(int threadId) const {
    if (!hasMoreAccesses(threadId)) {
        throw std::runtime_error(
            "No remaining memory accesses"
        );
    }

    return threads.at(threadId).memoryAccesses.front();
}

void Process::tick(int threadId) {
    if (hasMoreAccesses(threadId)) {
        threads.at(threadId).memoryAccesses.pop_front();
        threads.at(threadId).cpuBurstRemaining--;
        cpuBurstRemaining--;
    }
}
