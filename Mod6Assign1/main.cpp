#include <cstdint>
#include <iostream>
#include <optional>
#include <unordered_map>
#include <list>
#include <iterator>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>

struct AddressParts {
    std::uint32_t outerIndex;
    std::uint32_t innerIndex;
    std::uint32_t offset;
};

AddressParts splitAddress(std::uint32_t address) {
    return {
        address >> 22,
        (address >> 12) & 0x3FFu,
        address & 0xFFFu
    };
}

class TwoLevelPageTable {
    using InnerTable = std::unordered_map<std::uint32_t, std::uint32_t>;
    std::unordered_map<std::uint32_t, InnerTable> outerTable;

public:
    void mapPage(std::uint32_t address, std::uint32_t frame) {
        const AddressParts parts = splitAddress(address);
        outerTable[parts.outerIndex][parts.innerIndex] = frame;
    }

    std::optional<std::uint32_t> lookupFrame(std::uint32_t address) const {
        const AddressParts parts = splitAddress(address);

        const auto outer = outerTable.find(parts.outerIndex);
        if (outer == outerTable.end()) {
            return std::nullopt;
        }

        const InnerTable& innerTable = outer->second;
        const auto entry = innerTable.find(parts.innerIndex);
        if (entry == innerTable.end()) {
            return std::nullopt;
        }

        return entry->second;
    }

    void unmapPage(std::uint32_t address) {
    const AddressParts parts = splitAddress(address);
    auto outer = outerTable.find(parts.outerIndex);

    if (outer == outerTable.end()) {
        return;
    }

    outer->second.erase(parts.innerIndex);
    if (outer->second.empty()) {
        outerTable.erase(outer);
    }
}
};

using PageKey = std::uint64_t;

PageKey makePageKey(std::uint32_t pid, std::uint32_t address) {
    return (static_cast<PageKey>(pid) << 32) | (address >> 12);
}

class TLB {
    struct Entry {
        PageKey page;
        std::uint32_t frame;
    };

    std::size_t capacity;
    std::list<Entry> entries;

public:
    explicit TLB(std::size_t maxEntries) : capacity(maxEntries) {}

    std::optional<std::uint32_t> lookup(PageKey page) {
        for (auto it = entries.begin(); it != entries.end(); ++it) {
            if (it->page == page) {
                entries.splice(entries.begin(), entries, it);
                return it->frame;
            }
        }
        return std::nullopt;
    }

    void insert(PageKey page, std::uint32_t frame) {
        if (capacity == 0) {
            return;
        }

        invalidate(page);
        if (entries.size() == capacity) {
            entries.pop_back();
        }
        entries.push_front({page, frame});
    }

    void invalidate(PageKey page) {
        entries.remove_if([page](const Entry& entry) {
            return entry.page == page;
        });
    }
};

class Clock {
    struct Frame {
        std::optional<PageKey> page;
        bool referenced = false;
    };

    std::vector<Frame> frames;
    std::size_t hand = 0;

public:
    // The simulator must have at least one physical frame.
    explicit Clock(std::size_t frameCount) : frames(frameCount) {
        if (frames.empty()) {
            throw std::invalid_argument("Clock requires at least one frame");
        }
    }

    struct Placement {
        std::uint32_t frame;
        std::optional<PageKey> evictedPage;
    };

    void touch(std::uint32_t frame) {
        frames.at(frame).referenced = true;
    }

    Placement load(PageKey page) {
        while (frames[hand].page.has_value() && frames[hand].referenced) {
            frames[hand].referenced = false;
            hand = (hand + 1) % frames.size();
        }

        const auto chosen = static_cast<std::uint32_t>(hand);
        const auto oldPage = frames[hand].page;

        frames[hand] = {page, true};
        hand = (hand + 1) % frames.size();

        return {chosen, oldPage};
    }
};


int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: ./simulator <trace-file>\n";
        return 1;
    }

    std::ifstream input(argv[1]);
    if (!input) {
        std::cerr << "Could not open " << argv[1] << '\n';
        return 1;
    }

    std::unordered_map<std::uint32_t, TwoLevelPageTable> pageTables;
    TLB tlb(4);
    Clock clock(16);

    unsigned hits = 0, misses = 0, faults = 0, evictions = 0;
    std::string line;
    unsigned lineNumber = 0;

    while (std::getline(input, line)) {
        ++lineNumber;
        std::istringstream row(line);
        row >> std::ws;
        if (row.eof() || row.peek() == '#') {
            continue;
        }

        std::uint32_t pid, address;
        if (!(row >> std::dec >> pid >> std::hex >> address)) {
            std::cerr << "Invalid PID or address on line " << lineNumber << '\n';
            return 1;
        }
        row >> std::ws;
        if (!row.eof() && row.peek() != '#') {
            std::cerr << "Unexpected data on line " << lineNumber << '\n';
            return 1;
        }

        auto& pageTable = pageTables[pid];
        const PageKey key = makePageKey(pid, address);
        auto frame = tlb.lookup(key);

        std::cout << "PID " << pid << " VA 0x" << std::hex << address << std::dec;

        if (frame.has_value()) {
            ++hits;
            std::cout << " -> TLB hit";
        } else {
            ++misses;
            std::cout << " -> TLB miss";
            frame = pageTable.lookupFrame(address);

            if (!frame.has_value()) {
                ++faults;
                std::cout << " -> page fault";
                const auto placement = clock.load(key);
                frame = placement.frame;

                if (placement.evictedPage.has_value()) {
                    ++evictions;
                    const PageKey victim = *placement.evictedPage;
                    const auto victimPid = static_cast<std::uint32_t>(victim >> 32);
                    const auto victimPage = static_cast<std::uint32_t>(victim);

                    pageTables.at(victimPid).unmapPage(victimPage << 12);
                    tlb.invalidate(victim);

                    std::cout << " -> evict PID " << victimPid
                              << " page " << victimPage;
                }

                pageTable.mapPage(address, *frame);
            } else {
                std::cout << " -> page-table hit";
            }

            tlb.insert(key, *frame);
        }

        clock.touch(*frame);
        const auto physical = (*frame << 12) | splitAddress(address).offset;

        std::cout << " -> frame " << *frame
                  << " -> PA 0x" << std::hex << physical << std::dec << '\n';
    }

    std::cout << "TLB hits: " << hits << " | TLB misses: " << misses
              << " | Page faults: " << faults
              << " | Evictions: " << evictions << '\n';
}