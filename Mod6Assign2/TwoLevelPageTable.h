
#ifndef TWOLEVELPAGETABLE_H
#define TWOLEVELPAGETABLE_H

#include <map>
#include <utility>
#include <iostream>

class TwoLevelPageTable {
private:
    // (PID, outer page) -> inner page table
    std::map<std::pair<int, int>,
             std::map<int, int>> firstLevel;

    int pageCount;

    int getOuterPage(int pageNum) const;
    int getInnerPage(int pageNum) const;

public:
    static constexpr unsigned int PAGE_SIZE = 4096;

    explicit TwoLevelPageTable(int pageCount);

    bool isInMemory(int pid, int pageNum) const;

    int getFrame(int pid, int pageNum) const;

    void loadPage(int pid, int pageNum, int frameNum);

    void removePage(int pid, int pageNum);

    void printStats() const;

    static unsigned int getPageNumber(unsigned int address);

    static unsigned int getOffset(unsigned int address);
};

#endif
