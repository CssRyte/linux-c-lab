
#include "TwoLevelPageTable.h"
#include <stdexcept>

TwoLevelPageTable::TwoLevelPageTable(int pageCount)
    : pageCount(pageCount) {

    if (pageCount <= 0) {
        throw std::invalid_argument(
            "Frame count must be positive"
        );
    }
}

int TwoLevelPageTable::getOuterPage(int pageNum) const {
    return pageNum >> 10;
}

int TwoLevelPageTable::getInnerPage(int pageNum) const {
    return pageNum & 0x3FF;
}

unsigned int TwoLevelPageTable::getPageNumber(
    unsigned int address) {

    return address / PAGE_SIZE;
}

unsigned int TwoLevelPageTable::getOffset(
    unsigned int address) {

    return address % PAGE_SIZE;
}

bool TwoLevelPageTable::isInMemory(
    int pid, int pageNum) const {

    return getFrame(pid, pageNum) != -1;
}

int TwoLevelPageTable::getFrame(
    int pid, int pageNum) const {

    int outer = getOuterPage(pageNum);
    int inner = getInnerPage(pageNum);

    auto outerIt = firstLevel.find({pid, outer});

    if (outerIt == firstLevel.end()) {
        return -1;
    }

    auto innerIt = outerIt->second.find(inner);

    if (innerIt == outerIt->second.end()) {
        return -1;
    }

    return innerIt->second;
}

void TwoLevelPageTable::loadPage(
    int pid, int pageNum, int frameNum) {

    if (frameNum < 0 || frameNum >= pageCount) {
        throw std::out_of_range("Invalid frame number");
    }

    int outer = getOuterPage(pageNum);
    int inner = getInnerPage(pageNum);

    firstLevel[{pid, outer}][inner] = frameNum;
}

void TwoLevelPageTable::removePage(
    int pid, int pageNum) {

    int outer = getOuterPage(pageNum);
    int inner = getInnerPage(pageNum);

    auto it = firstLevel.find({pid, outer});

    if (it != firstLevel.end()) {
        it->second.erase(inner);

        if (it->second.empty()) {
            firstLevel.erase(it);
        }
    }
}

void TwoLevelPageTable::printStats() const {
    std::cout << "\n===== TWO-LEVEL PAGE TABLE =====\n";

    int loadedPages = 0;

    for (const auto& outerEntry : firstLevel) {

        int pid = outerEntry.first.first;
        int outer = outerEntry.first.second;

        for (const auto& innerEntry : outerEntry.second) {

            int inner = innerEntry.first;
            int frame = innerEntry.second;

            int pageNum = (outer << 10) | inner;

            std::cout
                << "PID: " << pid
                << " | Page: " << pageNum
                << " | Outer: " << outer
                << " | Inner: " << inner
                << " | Frame: " << frame
                << '\n';

            loadedPages++;
        }
    }

    std::cout << "Loaded pages: " << loadedPages
              << '\n';

    std::cout << "Physical frames: " << pageCount
              << '\n';
}
