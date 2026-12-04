
#ifndef CLOCK_H
#define CLOCK_H

#include <vector>
#include <cstddef>
#include <iostream>

struct FrameEntry {
    int pid = -1;
    int pageNumber = -1;

    bool referenced = false;
    bool modified = false;
    bool occupied = false;
};

class Clock {
private:
    std::vector<FrameEntry> frames;

    std::size_t clockHand;

    int replacements;
    int writeBacks;

    int selectVictim();

public:
    explicit Clock(int frameCount);

    int evictAndReplace(
        int pid,
        int pageNum,
        FrameEntry& evicted,
        bool isModified
    );

    void accessFrame(
        int frameNum,
        bool isModified
    );

    int getReplacements() const;

    int getWriteBacks() const;

    void printStats() const;
};

#endif
