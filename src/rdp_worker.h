#pragma once
#include <algorithm>
#include <array>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <thread>

namespace wdc {
// Runs the RDP's half of a BOSS task beside the RSP's half, as the console does.
//
// The graphics worker (BOSS) calls submit() and drain(); `consume` runs on the
// worker's own thread, one batch at a time and in order. Ranges are copied,
// because BOSS reuses the DMEM and RDRAM that it builds commands in. Small
// ranges are joined into one batch, so a command may span the ranges of a batch
// or two batches, as it could span two ranges before.
//
// The worker reads guest RAM (textures) after submit() returns. So the device
// calls drain() before it signals anything that lets the game write there.
class RdpWorker {
public:
    // `memory` holds word-swapped commands from byte `start` to `end`, in whole 8-byte command words.
    using Consume = void (*)(void* context, uint8_t* memory, uint32_t start, uint32_t end);

    RdpWorker(Consume consume, void* context, void (*thread_started)() = nullptr)
        : consume_(consume), context_(context), batches_(std::make_unique<std::array<Batch, batch_count>>()),
          thread_([this, thread_started] {
              if (thread_started) thread_started();
              work();
          }) {}
    ~RdpWorker() {
        {
            std::lock_guard lock(mutex_);
            publish();
            stopping_ = true;
        }
        work_ready_.notify_one();
        thread_.join();
    }
    RdpWorker(const RdpWorker&) = delete;
    RdpWorker& operator=(const RdpWorker&) = delete;

    void submit(const uint8_t* memory, uint32_t start, uint32_t end) {
        while (start < end) {
            Batch& batch = (*batches_)[written_ % batch_count];
            const uint32_t bytes = std::min<uint32_t>(end - start, batch_bytes - filled_);
            std::memcpy(batch.bytes.data() + filled_, memory + start, bytes);
            const bool sync = has_full_sync(batch.bytes.data() + filled_, bytes);
            filled_ += bytes;
            start += bytes;
            // A full sync ends a picture, which the game may be waiting for.
            if (filled_ == batch_bytes || sync) flush();
            else if (filled_ >= eager_bytes) flush_if_idle();
        }
    }

    // Returns once everything submitted has been consumed.
    void drain() {
        if (filled_) flush();
        if (drained_) return;
        std::unique_lock lock(mutex_);
        wait_for(lock, written_);
        drained_ = true;
    }

private:
    static constexpr uint32_t batch_bytes = 0x4000, eager_bytes = 0x800;
    static constexpr std::size_t batch_count = 64;
    struct Batch {
        alignas(8) std::array<uint8_t, batch_bytes> bytes;
        uint32_t size = 0;
    };

    // Finds the command byte of a full sync at any 8-byte step. Data that looks
    // like one only sends its batch early.
    static bool has_full_sync(const uint8_t* bytes, uint32_t size) {
        for (uint32_t at = 0; at + 4 <= size; at += 8) {
            uint32_t word;
            std::memcpy(&word, bytes + at, 4);
            if ((word >> 24 & 63) == 0x29) return true;
        }
        return false;
    }
    void publish() { // with the lock
        if (!filled_) return;
        (*batches_)[written_ % batch_count].size = filled_;
        ++written_;
        filled_ = 0;
        drained_ = false;
    }
    void flush() {
        std::unique_lock lock(mutex_);
        publish();
        work_ready_.notify_one();
        // The next batch to fill must be free.
        if (written_ >= batch_count) wait_for(lock, written_ - batch_count + 1);
    }
    // Waits until `count` batches are consumed. The worker only wakes a
    // submitter whose wait is over: a wake costs more than a small batch.
    void wait_for(std::unique_lock<std::mutex>& lock, uint64_t count) {
        wanted_ = count;
        batch_done_.wait(lock, [this] { return consumed_ >= wanted_; });
        wanted_ = 0;
    }
    void flush_if_idle() {
        std::unique_lock lock(mutex_, std::try_to_lock);
        if (!lock || consumed_ != written_) return;
        publish();
        work_ready_.notify_one();
    }
    void work() {
        std::unique_lock lock(mutex_);
        for (;;) {
            work_ready_.wait(lock, [this] { return stopping_ || consumed_ != written_; });
            if (consumed_ == written_) return;
            Batch& batch = (*batches_)[consumed_ % batch_count];
            lock.unlock();
            consume_(context_, batch.bytes.data(), 0, batch.size);
            lock.lock();
            if (++consumed_ == wanted_) batch_done_.notify_one();
        }
    }

    const Consume consume_;
    void* const context_;
    std::unique_ptr<std::array<Batch, batch_count>> batches_;
    std::mutex mutex_;
    std::condition_variable work_ready_, batch_done_;
    uint64_t written_ = 0, consumed_ = 0; // batches, guarded by mutex_ (the submitter alone moves written_)
    uint64_t wanted_ = 0;                 // guarded by mutex_: the count a waiting submitter needs
    bool stopping_ = false;               // guarded by mutex_
    uint32_t filled_ = 0;                 // submitter: bytes in the batch being filled
    bool drained_ = true;                 // submitter
    std::thread thread_;
};
}
