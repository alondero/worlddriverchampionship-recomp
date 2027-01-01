// The RDP thread: every submitted byte arrives once and in order, whatever the
// sizes of the ranges, and drain() returns only after all of it was consumed.
#include "rdp_worker.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (condition) return;
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
}

struct Received {
    std::vector<uint8_t> bytes;
    std::atomic<unsigned> batches{0};
    std::atomic<bool> hold{false};
};

void consume(void* context, uint8_t* memory, uint32_t start, uint32_t end) {
    auto& received = *static_cast<Received*>(context);
    require(reinterpret_cast<uintptr_t>(memory) % 8 == 0, "a batch is not aligned to a command");
    require(start == 0 && end % 8 == 0 && end != 0, "a batch is not made of whole command words");
    while (received.hold) std::this_thread::yield();
    received.bytes.insert(received.bytes.end(), memory + start, memory + end);
    ++received.batches;
}

// Word-swapped commands whose first byte is never a full sync.
std::vector<uint8_t> commands(std::size_t size, std::minstd_rand& random) {
    std::vector<uint8_t> bytes(size);
    for (auto& byte : bytes) byte = uint8_t(random());
    for (std::size_t at = 3; at < size; at += 8) bytes[at] = 0x08;
    return bytes;
}
}

int main() {
    std::minstd_rand random(7);

    // Ranges of every size, also ones larger than all batches together, from a
    // source that is overwritten as soon as submit() returns.
    {
        Received received;
        wdc::RdpWorker worker(consume, &received);
        worker.drain(); // nothing to wait for
        std::vector<uint8_t> sent;
        for (unsigned task = 0; task < 40; ++task) {
            for (unsigned range = 0; range < 60; ++range) {
                const uint32_t size = task == 20 && range == 0 ? 0x180000 : uint32_t(random() % (range % 7 ? 40 : 4000) + 1) * 8;
                const uint32_t start = uint32_t(random() % 16) * 8;
                auto source = commands(start + size, random);
                sent.insert(sent.end(), source.begin() + start, source.end());
                worker.submit(source.data(), start, start + size);
                std::fill(source.begin(), source.end(), uint8_t(0xEE));
            }
            worker.drain();
            require(received.bytes == sent, "the drained bytes are not the submitted ones");
        }
    }

    // A full sync goes out at once: the game waits for its interrupt while the
    // microcode may have nothing more to send.
    {
        Received received;
        received.hold = true;
        wdc::RdpWorker worker(consume, &received);
        auto first = commands(0x1000, random), sync = commands(8, random);
        sync[3] = 0xE9;
        worker.submit(first.data(), 0, uint32_t(first.size())); // occupies the worker
        worker.submit(sync.data(), 0, 8);
        received.hold = false;
        const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (received.batches < 2 && std::chrono::steady_clock::now() < limit) std::this_thread::yield();
        require(received.batches == 2, "a full sync waited for more commands");
        worker.drain();
    }

    // The destructor finishes what was submitted.
    {
        Received received;
        auto source = commands(64, random);
        { wdc::RdpWorker worker(consume, &received); worker.submit(source.data(), 0, 64); }
        require(received.bytes == source, "commands were lost at the end");
    }
    std::puts("RDP worker passed");
}
