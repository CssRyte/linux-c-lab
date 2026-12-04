
#include "Process.h"
#include "TwoLevelPageTable.h"
#include "TLB.h"
#include "Clock.h"
#include "Scheduler.h"
#include "CPU.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <vector>
#include <string>
#include <iomanip>
#include <stdexcept>
#include <limits>
#include <cstdint>

struct ThreadMetrics {
    int firstCycle = 0;
    int lastCycle = 0;
    int executedCycles = 0;
};

SchedulingPolicy parsePolicy(const std::string& name) {

    if (name == "FCFS")
        return SchedulingPolicy::FCFS;

    if (name == "RR")
        return SchedulingPolicy::RoundRobin;

    if (name == "Priority")
        return SchedulingPolicy::Priority;

    if (name == "MLFQ")
        return SchedulingPolicy::MLFQ;

    throw std::invalid_argument(
        "Invalid scheduling policy"
    );
}

int main(int argc, char* argv[]) {

    try {

        // Command-line configuration.
        std::string policyName =
            argc > 1 ? argv[1] : "FCFS";

        int tlbSize =
            argc > 2 ? std::stoi(argv[2]) : 4;

        int frameCount =
            argc > 3 ? std::stoi(argv[3]) : 4;

        std::string traceFile =
            argc > 4 ? argv[4] : "input/trace.txt";

        std::string timelineFile =
            argc > 5 ? argv[5] : "timeline.csv";

        // Initialize simulator components.
        TLB tlb(tlbSize);
        Clock clock(frameCount);

        TwoLevelPageTable pageTable(frameCount);

        CPU cpu;

        Scheduler scheduler(
            parsePolicy(policyName), 4, 12
        );

        std::map<int, Process> processes;
        std::vector<int> processOrder;

        std::map<
            std::pair<int, int>, ThreadMetrics
        > threadMetrics;

        int totalAccesses = 0;
        int pageFaults = 0;

        // Open input trace.
        std::ifstream input(traceFile);

        if (!input) {
            throw std::runtime_error(
                "Cannot open trace file: " + traceFile
            );
        }

        std::string line;
        int lineNumber = 0;

        // Load processes and memory instructions.
        while (std::getline(input, line)) {

            lineNumber++;

            auto comment = line.find('#');

            if (comment != std::string::npos) {
                line.erase(comment);
            }

            std::istringstream stream(line);

            stream >> std::ws;

            if (stream.eof()) {
                continue;
            }

            int pid;
            int threadId;

            std::string addressString;
            char accessType;

            if (!(stream >> pid >> threadId
                         >> addressString >> accessType)) {

                throw std::runtime_error(
                    "Invalid trace line: " +
                    std::to_string(lineNumber)
                );
            }

            std::string extra;

            if (stream >> extra ||
                pid < 0 || threadId < 0 ||
                (accessType != 'R' && accessType != 'W')) {

                throw std::runtime_error(
                    "Invalid trace fields at line: " +
                    std::to_string(lineNumber)
                );
            }

            std::size_t parsed = 0;

            int base =
                addressString.rfind("0x", 0) == 0 ||
                addressString.rfind("0X", 0) == 0
                ? 16 : 10;

            auto addressValue = std::stoull(
                addressString, &parsed, base
            );

            if (addressString.front() == '-' ||
                parsed != addressString.size() ||
                addressValue >
                std::numeric_limits<unsigned int>::max()) {

                throw std::runtime_error(
                    "Invalid virtual address"
                );
            }

            unsigned int address =
                static_cast<unsigned int>(addressValue);

            auto result = processes.try_emplace(
                pid, pid, pid
            );

            if (result.second) {
                processOrder.push_back(pid);
            }

            Process& process = result.first->second;

            // Lower thread ID = higher initial priority.
            process.addThread(threadId, threadId);

            process.addAccess(
                threadId,
                address,
                accessType
            );
        }

        if (processes.empty()) {
            throw std::runtime_error(
                "Trace contains no memory accesses"
            );
        }

        // Register processes with the scheduler.
        for (int pid : processOrder) {

            scheduler.addProcess(
                processes.at(pid)
            );
        }

        // Create timeline data file.
        std::ofstream timeline(timelineFile);

        if (!timeline) {
            throw std::runtime_error(
                "Cannot create timeline file"
            );
        }

        timeline
            << "cycle,pid,thread,address,page,frame,"
            << "access,tlb_hit,page_fault,"
            << "context_switch,thread_switch,"
            << "queue_level,writeback\n";

        std::cout
            << "===== VIRTUAL MEMORY SIMULATOR =====\n"
            << "Policy: " << scheduler.getPolicyName()
            << '\n'
            << "TLB size: " << tlbSize << '\n'
            << "Physical frames: " << frameCount << '\n'
            << "Page size: "
            << TwoLevelPageTable::PAGE_SIZE << '\n'
            << "Processes: " << processes.size() << '\n'
            << "Trace file: " << traceFile << "\n\n";

        // Main simulation loop.
        while (scheduler.hasWork()) {

            ScheduledThread* scheduled = scheduler.next();

            if (scheduled == nullptr) {
                throw std::logic_error(
                    "Scheduler has work but no thread"
                );
            }

            Process& process = *scheduled->process;

            int pid = process.pid;
            int threadId = scheduled->threadId;
            int queueLevel = scheduled->queueLevel;

            MemoryAccess access =
                process.nextAccess(threadId);

            unsigned int address = access.address;

            bool isWrite =
                access.accessType == 'W';

            int pageNum =
                TwoLevelPageTable::getPageNumber(address);

            unsigned int offset =
                TwoLevelPageTable::getOffset(address);

            int frameNum = -1;

            bool pageFault = false;
            bool writeBack = false;

            totalAccesses++;

            // Step 1: Search the TLB.
            bool tlbHit = tlb.lookup(
                pid, pageNum, frameNum
            );

            if (!tlbHit) {

                // Step 2: Search the page table.
                if (pageTable.isInMemory(pid, pageNum)) {

                    frameNum =
                        pageTable.getFrame(pid, pageNum);

                } else {

                    // Step 3: Handle page fault.
                    pageFault = true;
                    pageFaults++;

                    FrameEntry evicted;

                    frameNum = clock.evictAndReplace(
                        pid,
                        pageNum,
                        evicted,
                        isWrite
                    );

                    // Remove outdated translations.
                    if (evicted.occupied) {

                        pageTable.removePage(
                            evicted.pid,
                            evicted.pageNumber
                        );

                        tlb.invalidate(
                            evicted.pid,
                            evicted.pageNumber
                        );

                        writeBack = evicted.modified;

                        std::cout
                            << "[EVICTION] PID "
                            << evicted.pid
                            << " Page "
                            << evicted.pageNumber
                            << " | Frame "
                            << frameNum
                            << " | Dirty: "
                            << evicted.modified
                            << '\n';

                        if (writeBack) {

                            std::cout
                                << "[WRITEBACK] "
                                << "Modified page saved\n";
                        }
                    }

                    pageTable.loadPage(
                        pid, pageNum, frameNum
                    );
                }

                // Cache the valid translation.
                tlb.insert(
                    pid, pageNum, frameNum
                );
            }

            // Update reference and modified bits.
            clock.accessFrame(frameNum, isWrite);

            std::uint64_t physicalAddress =
                static_cast<std::uint64_t>(frameNum) *
                TwoLevelPageTable::PAGE_SIZE + offset;

            int oldContextSwitches =
                cpu.getContextSwitches();

            int oldThreadSwitches =
                cpu.getThreadSwitches();

            // Execute one CPU cycle.
            cpu.execute(process, threadId);

            int cycle = cpu.getCyclesExecuted();

            bool contextSwitch =
                cpu.getContextSwitches() >
                oldContextSwitches;

            bool threadSwitch =
                cpu.getThreadSwitches() >
                oldThreadSwitches;

            // Record thread performance.
            auto& metrics =
                threadMetrics[{pid, threadId}];

            if (metrics.firstCycle == 0) {
                metrics.firstCycle = cycle;
            }

            metrics.lastCycle = cycle;
            metrics.executedCycles++;

            // Print simulation event.
            std::cout
                << "[Cycle " << cycle << "]"
                << " PID=" << pid
                << " TID=" << threadId
                << " VA=0x" << std::hex << address
                << " PA=0x" << physicalAddress
                << std::dec
                << " Page=" << pageNum
                << " Frame=" << frameNum
                << " Access=" << access.accessType
                << " TLB="
                << (tlbHit ? "HIT" : "MISS")
                << " Fault="
                << (pageFault ? "YES" : "NO")
                << " CS=" << contextSwitch
                << " TS=" << threadSwitch
                << " Q=" << queueLevel
                << '\n';

            // Record data for automated graphs.
            timeline
                << cycle << ','
                << pid << ','
                << threadId << ','
                << address << ','
                << pageNum << ','
                << frameNum << ','
                << access.accessType << ','
                << tlbHit << ','
                << pageFault << ','
                << contextSwitch << ','
                << threadSwitch << ','
                << queueLevel << ','
                << writeBack << '\n';

            // Update scheduling decisions.
            scheduler.tick();
        }

        // Calculate performance metrics.
        double faultRate =
            totalAccesses == 0 ? 0.0 :
            100.0 * pageFaults / totalAccesses;

        std::cout
            << "\n===== PERFORMANCE SUMMARY =====\n"
            << std::fixed << std::setprecision(2)
            << "Scheduling policy: "
            << scheduler.getPolicyName() << '\n'
            << "Total memory accesses: "
            << totalAccesses << '\n'
            << "TLB hits: " << tlb.getHits() << '\n'
            << "TLB misses: " << tlb.getMisses() << '\n'
            << "TLB hit rate: "
            << tlb.getHitRate() << "%\n"
            << "Page faults: " << pageFaults << '\n'
            << "Page fault rate: "
            << faultRate << "%\n"
            << "Page replacements: "
            << clock.getReplacements() << '\n'
            << "Dirty page writebacks: "
            << clock.getWriteBacks() << '\n'
            << "Context switches: "
            << cpu.getContextSwitches() << '\n'
            << "Thread switches: "
            << cpu.getThreadSwitches() << '\n';

        // Report scheduling fairness metrics.
        std::cout
            << "\n===== THREAD PERFORMANCE =====\n";

        double totalWaiting = 0;
        double totalResponse = 0;

        for (const auto& entry : threadMetrics) {

            const auto& m = entry.second;

            int response = m.firstCycle - 1;

            int waiting =
                m.lastCycle - m.executedCycles;

            totalWaiting += waiting;
            totalResponse += response;

            std::cout
                << "PID: " << entry.first.first
                << " | TID: " << entry.first.second
                << " | CPU cycles: " << m.executedCycles
                << " | Response: " << response
                << " | Waiting: " << waiting
                << " | Turnaround: " << m.lastCycle
                << '\n';
        }

        if (!threadMetrics.empty()) {

            std::cout
                << "Average waiting time: "
                << totalWaiting / threadMetrics.size()
                << '\n'
                << "Average response time: "
                << totalResponse / threadMetrics.size()
                << '\n';
        }

        cpu.printStats();
        tlb.printStats();
        pageTable.printStats();
        clock.printStats();

        std::cout
            << "\nTimeline saved to: "
            << timelineFile << '\n'
            << "Simulation completed successfully\n";

        return 0;

    } catch (const std::exception& error) {

        std::cerr
            << "Error: " << error.what() << '\n';

        return 1;
    }
}
