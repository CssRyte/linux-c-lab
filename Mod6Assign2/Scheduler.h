
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "Process.h"
#include <array>
#include <deque>
#include <optional>

enum class SchedulingPolicy {
    FCFS,
    RoundRobin,
    Priority,
    MLFQ
};

struct ScheduledThread {
    Process* process;
    int threadId;
    int priority;

    int queueLevel = 0;
    int quantumUsed = 0;
    int waitingTime = 0;
};

class Scheduler {
private:
    SchedulingPolicy policy;

    int quantum;
    int agingThreshold;

    std::array<int, 3> mlfqQuantums;

    std::array<
        std::deque<ScheduledThread>, 3
    > readyQueues;

    std::optional<ScheduledThread> running;

    void applyAging();

    int getHighestReadyQueue() const;

public:
    explicit Scheduler(
        SchedulingPolicy policy,
        int quantum = 4,
        int agingThreshold = 12
    );

    void addProcess(Process& process);

    bool hasWork() const;

    ScheduledThread* next();

    void tick();

    const char* getPolicyName() const;
};

#endif
