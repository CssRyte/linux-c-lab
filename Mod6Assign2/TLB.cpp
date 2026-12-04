
#include "TLB.h"
#include <algorithm>
#include <stdexcept>
#include <iomanip>

TLB::TLB(int size)
    : currentTime(0),
      maxSize(size),
      hits(0),
      misses(0) {

    if (size <= 0) {
        throw std::invalid_argument(
            "TLB size must be positive"
        );
    }
}

bool TLB::lookup(int pid,
                 int pageNumber,
                 int& frameNumber) {

    currentTime++;

    for (auto& entry : tlbEntries) {

        if (entry.pid == pid &&
            entry.pageNumber == pageNumber) {

            entry.lastUsed = currentTime;
            frameNumber = entry.frameNumber;

            hits++;

            return true;
        }
    }

    misses++;
    frameNumber = -1;

    return false;
}

void TLB::insert(int pid,
                 int pageNumber,
                 int frameNumber) {

    currentTime++;

    // Update an existing entry.
    for (auto& entry : tlbEntries) {

        if (entry.pid == pid &&
            entry.pageNumber == pageNumber) {

            entry.frameNumber = frameNumber;
            entry.lastUsed = currentTime;

            return;
        }
    }

    TLBEntry newEntry{
        pid,
        pageNumber,
        frameNumber,
        currentTime
    };

    // Insert if space is available.
    if (static_cast<int>(tlbEntries.size()) < maxSize) {

        tlbEntries.push_back(newEntry);

        return;
    }

    // Find the least recently used entry.
    auto lru = std::min_element(
        tlbEntries.begin(),
        tlbEntries.end(),

        [](const TLBEntry& a, const TLBEntry& b) {

            return a.lastUsed < b.lastUsed;
        }
    );

    // Replace the least recently used entry.
    *lru = newEntry;
}

void TLB::invalidate(int pid, int pageNumber) {

    tlbEntries.erase(

        std::remove_if(
            tlbEntries.begin(),
            tlbEntries.end(),

            [pid, pageNumber](const TLBEntry& entry) {

                return entry.pid == pid &&
                       entry.pageNumber == pageNumber;
            }
        ),

        tlbEntries.end()
    );
}

int TLB::getHits() const {
    return hits;
}

int TLB::getMisses() const {
    return misses;
}

double TLB::getHitRate() const {

    int total = hits + misses;

    if (total == 0) {
        return 0.0;
    }

    return (static_cast<double>(hits) / total) * 100.0;
}

void TLB::printStats() const {

    std::cout << "\n===== TLB STATISTICS =====\n";

    std::cout << "TLB capacity: " << maxSize << '\n';

    std::cout << "TLB entries: "
              << tlbEntries.size() << '\n';

    std::cout << "TLB hits: " << hits << '\n';

    std::cout << "TLB misses: " << misses << '\n';

    std::cout << "TLB hit rate: "
              << std::fixed
              << std::setprecision(2)
              << getHitRate() << "%\n";

    std::cout << "\n===== TLB CONTENTS =====\n";

    for (const auto& entry : tlbEntries) {

        std::cout
            << "PID: " << entry.pid
            << " | Page: " << entry.pageNumber
            << " | Frame: " << entry.frameNumber
            << " | Last used: " << entry.lastUsed
            << '\n';
    }
}
