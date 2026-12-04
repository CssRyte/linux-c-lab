
#include "Scheduler.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

Scheduler::Scheduler(
    SchedulingPolicy policy,
    int quantum,
    int agingThreshold
)
    : policy(policy),
      quantum(quantum),
      agingThreshold(agingThreshold),
      mlfqQuantums{2, 4, 8} {

    if (quantum <= 0 || agingThreshold <= 0) {
        throw std::invalid_argument(
            "Invalid scheduler configuration"
        );
    }
}

void Scheduler::addProcess(Process& process) {

    for (int threadId : process.threadOrder) {

        if (!process.hasMoreAccesses(threadId)) {
            continue;
        }

        ScheduledThread thread{
            &process,
            threadId,
            process.threads.at(threadId).priority,
            0,
            0,
            0
        };

        // All new threads enter queue 0.
        readyQueues[0].push_back(thread);
    }
}

bool Scheduler::hasWork() const {

    if (running.has_value()) {
        return true;
    }

    for (const auto& queue : readyQueues) {

        if (!queue.empty()) {
            return true;
        }
    }

    return false;
}

int Scheduler::getHighestReadyQueue() const {

    for (int i = 0; i < 3; i++) {

        if (!readyQueues[i].empty()) {
            return i;
        }
    }

    return -1;
}

ScheduledThread* Scheduler::next() {

    // MLFQ: Preempt a lower-priority thread
    // when a higher-priority thread is ready.
    if (running.has_value() &&
        policy == SchedulingPolicy::MLFQ) {

        int highest = getHighestReadyQueue();

        if (highest != -1 &&
            highest < running->queueLevel) {

            std::cout
                << "[MLFQ] Preempting PID "
                << running->process->pid
                << " Thread "
                << running->threadId
                << '\n';

            readyQueues[running->queueLevel]
                .push_front(*running);

            running.reset();
        }
    }

    // Continue executing the current thread.
    if (running.has_value()) {
        return &running.value();
    }

    int level = getHighestReadyQueue();

    if (level == -1) {
        return nullptr;
    }

    auto& queue = readyQueues[level];

    // Priority Scheduling.
    if (policy == SchedulingPolicy::Priority) {

        auto highest = std::min_element(
            queue.begin(),
            queue.end(),

            [](const ScheduledThread& a,
               const ScheduledThread& b) {

                return a.priority < b.priority;
            }
        );

        running = *highest;

        queue.erase(highest);

    } else {

        // FCFS, Round Robin, and MLFQ.
        running = queue.front();

        queue.pop_front();
    }

    running->waitingTime = 0;

    return &running.value();
}

void Scheduler::applyAging() {

    // Promote threads that wait too long.
    for (int level = 1; level < 3; level++) {

        auto& queue = readyQueues[level];

        auto it = queue.begin();

        while (it != queue.end()) {

            it->waitingTime++;

            if (it->waitingTime >= agingThreshold) {

                ScheduledThread promoted = *it;

                promoted.queueLevel = level - 1;
                promoted.waitingTime = 0;
                promoted.quantumUsed = 0;

                std::cout
                    << "[MLFQ AGING] PID "
                    << promoted.process->pid
                    << " Thread "
                    << promoted.threadId
                    << " promoted from Q"
                    << level
                    << " to Q"
                    << promoted.queueLevel
                    << '\n';

                readyQueues[promoted.queueLevel]
                    .push_back(promoted);

                it = queue.erase(it);

            } else {

                ++it;
            }
        }
    }
}

void Scheduler::tick() {

    if (!running.has_value()) {
        return;
    }

    // Age waiting threads after each CPU cycle.
    if (policy == SchedulingPolicy::MLFQ) {
        applyAging();
    }

    running->quantumUsed++;

    // Remove a completed thread.
    if (!running->process->hasMoreAccesses(
            running->threadId)) {

        running.reset();

        return;
    }

    switch (policy) {

        case SchedulingPolicy::FCFS:

            // Continue until completion.
            break;

        case SchedulingPolicy::Priority:

            // Non-preemptive priority scheduling.
            break;

        case SchedulingPolicy::RoundRobin:

            if (running->quantumUsed >= quantum) {

                running->quantumUsed = 0;

                readyQueues[0].push_back(*running);

                running.reset();
            }

            break;

        case SchedulingPolicy::MLFQ:

            if (running->quantumUsed >=
                mlfqQuantums[running->queueLevel]) {

                int oldLevel = running->queueLevel;

                // Demote unless already at the bottom.
                if (running->queueLevel < 2) {

                    running->queueLevel++;

                    std::cout
                        << "[MLFQ DEMOTION] PID "
                        << running->process->pid
                        << " Thread "
                        << running->threadId
                        << " demoted from Q"
                        << oldLevel
                        << " to Q"
                        << running->queueLevel
                        << '\n';
                }

                running->quantumUsed = 0;
                running->waitingTime = 0;

                readyQueues[running->queueLevel]
                    .push_back(*running);

                running.reset();
            }

            break;
    }
}

const char* Scheduler::getPolicyName() const {

    switch (policy) {

        case SchedulingPolicy::FCFS:
            return "FCFS";

        case SchedulingPolicy::RoundRobin:
            return "Round Robin";

        case SchedulingPolicy::Priority:
            return "Priority";

        case SchedulingPolicy::MLFQ:
            return "MLFQ";
    }

    return "Unknown";
}
