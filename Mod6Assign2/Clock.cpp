
#include "Clock.h"
#include <stdexcept>

Clock::Clock(int frameCount)
    : clockHand(0),
      replacements(0),
      writeBacks(0) {

    if (frameCount <= 0) {
        throw std::invalid_argument(
            "Frame count must be positive"
        );
    }

    frames.resize(frameCount);
}

int Clock::selectVictim() {

    std::size_t n = frames.size();

    // Use an empty frame if available.
    for (std::size_t i = 0; i < n; i++) {

        std::size_t index = (clockHand + i) % n;

        if (!frames[index].occupied) {
            return static_cast<int>(index);
        }
    }

    // Advanced Clock replacement.
    while (true) {

        // Pass 1: Search for (R=0, M=0).
        for (std::size_t i = 0; i < n; i++) {

            std::size_t index = (clockHand + i) % n;

            FrameEntry& frame = frames[index];

            if (!frame.referenced &&
                !frame.modified) {

                return static_cast<int>(index);
            }
        }

        // Pass 2: Search for (R=0, M=1).
        // Give referenced pages a second chance.
        for (std::size_t i = 0; i < n; i++) {

            std::size_t index = (clockHand + i) % n;

            FrameEntry& frame = frames[index];

            if (!frame.referenced &&
                frame.modified) {

                return static_cast<int>(index);
            }

            frame.referenced = false;
        }
    }
}

int Clock::evictAndReplace(
    int pid,
    int pageNum,
    FrameEntry& evicted,
    bool isModified) {

    int frameNum = selectVictim();

    // Save the previous frame contents.
    evicted = frames[frameNum];

    if (evicted.occupied) {

        replacements++;

        if (evicted.modified) {
            writeBacks++;
        }
    }

    // Load the new page.
    frames[frameNum] = {
        pid,
        pageNum,
        true,
        isModified,
        true
    };

    // Advance the clock hand.
    clockHand =
        (frameNum + 1) % frames.size();

    return frameNum;
}

void Clock::accessFrame(
    int frameNum,
    bool isModified) {

    if (frameNum < 0 ||
        static_cast<std::size_t>(frameNum)
        >= frames.size()) {

        throw std::out_of_range(
            "Invalid frame number"
        );
    }

    FrameEntry& frame = frames[frameNum];

    if (!frame.occupied) {

        throw std::runtime_error(
            "Cannot access an empty frame"
        );
    }

    frame.referenced = true;

    if (isModified) {
        frame.modified = true;
    }
}

int Clock::getReplacements() const {
    return replacements;
}

int Clock::getWriteBacks() const {
    return writeBacks;
}

void Clock::printStats() const {

    std::cout
        << "\n===== CLOCK STATISTICS =====\n";

    std::cout << "Physical frames: "
              << frames.size() << '\n';

    std::cout << "Page replacements: "
              << replacements << '\n';

    std::cout << "Dirty page writebacks: "
              << writeBacks << '\n';

    std::cout << "Clock hand: "
              << clockHand << '\n';

    std::cout << "\n===== FRAME CONTENTS =====\n";

    for (std::size_t i = 0; i < frames.size(); i++) {

        const FrameEntry& frame = frames[i];

        std::cout << "Frame " << i;

        if (!frame.occupied) {

            std::cout << " | EMPTY\n";

            continue;
        }

        std::cout
            << " | PID: " << frame.pid
            << " | Page: " << frame.pageNumber
            << " | R: " << frame.referenced
            << " | M: " << frame.modified
            << '\n';
    }
}
