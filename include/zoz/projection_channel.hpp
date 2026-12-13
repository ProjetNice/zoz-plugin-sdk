#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace zoz::sdk::projection {

struct ChannelSpec {
    std::uint64_t owner_generation{}, resource_id{};
    std::uint32_t capacity{};
};
// qpc uses QueryPerformanceCounter on the local machine.
struct FrameStamp {
    std::uint64_t source_generation{}, viewport_generation{}, frame_id{}, qpc{};
};
struct Snapshot {
    FrameStamp stamp{};
    std::uint64_t sequence{};
    std::vector<std::uint8_t> payload;
};
inline constexpr std::uint32_t ChannelVersion = 1;
inline constexpr std::size_t SlotCount = 3, MaxSubscribers = 8;
inline constexpr std::uint32_t MaxCapacity = 16 * 1024 * 1024;

// Borrowed handles. In another process pass only its own restricted duplicates
// over the negotiated session or via an explicit process-creation handle list.
struct ChannelHandles {
    HANDLE mapping{}, changed{};
    std::array<HANDLE, SlotCount> slots{};
};
struct WriterHandles {
    HANDLE mapping{};
    std::array<HANDLE, SlotCount> slots{};
    std::uint32_t event_count{};
    std::array<HANDLE, MaxSubscribers> events{};
};
enum class ReadResult { Fresh, Unchanged, Busy, Invalid };
enum class PublishResult { Published, Full, Invalid };
struct ReadStats { std::uint64_t received{}, skipped{}, busy{}, invalid{}; };
struct PublishStats { std::uint64_t published{}, full{}, invalid{}, notification_failures{}; std::uint32_t high_water_bytes{}; };

namespace detail {
class Handle {
public:
    Handle() = default;
    explicit Handle(HANDLE value) : value_(value) {
        if (!value_ || value_ == INVALID_HANDLE_VALUE) throw std::runtime_error("Projection channel handle creation failed");
    }
    Handle(Handle&& other) noexcept : value_(std::exchange(other.value_, nullptr)) {}
    Handle& operator=(Handle&& other) noexcept {
        if (this != &other) {
            if (value_) CloseHandle(value_);
            value_ = std::exchange(other.value_, nullptr);
        }
        return *this;
    }
    ~Handle() { if (value_) CloseHandle(value_); }
    HANDLE get() const { return value_; }
private:
    HANDLE value_{};
};
inline Handle Copy(HANDLE src, DWORD access) {
    HANDLE copy{};
    if (!src || src == INVALID_HANDLE_VALUE ||
        !DuplicateHandle(GetCurrentProcess(), src, GetCurrentProcess(), &copy, access, FALSE, 0))
        throw std::runtime_error("Cannot duplicate projection channel handle");
    return Handle(copy);
}
struct Unmap { void operator()(void* value) const { UnmapViewOfFile(value); } };
using View = std::unique_ptr<void, Unmap>;
inline View Map(HANDLE mapping, DWORD access, std::size_t size) {
    View view(MapViewOfFile(mapping, access, 0, 0, size));
    if (!view) throw std::runtime_error("Cannot map negotiated projection channel size/access");
    return view;
}

// The fixed offsets and stride are computed from the private negotiated spec.
// The global word selects a slot only after its complete header and bytes exist.
inline constexpr std::uint32_t Magic = 0x3143505a; // ZPC1, Windows little endian
inline constexpr std::uint32_t ClockQpc = 1;
struct alignas(8) Prefix {
    std::uint32_t magic, version, prefix_bytes, slot_header_bytes;
    std::uint64_t owner, resource;
    std::uint32_t capacity, slots, clock, writer_claimed;
    std::uint64_t latest;
};
struct alignas(8) Record {
    std::uint32_t version, header_bytes, length, clock;
    std::uint64_t owner, resource, sequence;
    FrameStamp stamp;
};
static_assert(sizeof(Prefix) == 56 && offsetof(Prefix, latest) == 48);
static_assert(sizeof(Record) == 72 && offsetof(Record, stamp) == 40);
static_assert(sizeof(void*) == 8 && std::atomic_ref<std::uint64_t>::is_always_lock_free,
              "Projection channels require lock-free aligned 64-bit loads from a read-only view");
inline std::size_t Stride(ChannelSpec spec) {
    if (!spec.owner_generation || !spec.resource_id || !spec.capacity || spec.capacity > MaxCapacity)
        throw std::invalid_argument("Invalid projection channel specification");
    return (sizeof(Record) + spec.capacity + 7u) & ~std::size_t{7};
}
inline std::size_t Size(ChannelSpec spec) { return sizeof(Prefix) + SlotCount * Stride(spec); }
inline std::byte* Slot(void* view, std::size_t stride, unsigned index) {
    return static_cast<std::byte*>(view) + sizeof(Prefix) + stride * index;
}
inline std::atomic_ref<std::uint64_t> Latest(void* view) {
    return std::atomic_ref(static_cast<Prefix*>(view)->latest);
}
inline bool ValidView(void* view, ChannelSpec spec) {
    // Dynamic state follows the immutable prefix and is accessed atomically.
    Prefix p{};
    std::memcpy(&p, view, offsetof(Prefix, writer_claimed));
    return p.magic == Magic && p.version == ChannelVersion && p.prefix_bytes == sizeof(Prefix) &&
        p.slot_header_bytes == sizeof(Record) && p.owner == spec.owner_generation && p.resource == spec.resource_id &&
        p.capacity == spec.capacity && p.slots == SlotCount && p.clock == ClockQpc;
}
inline bool ValidStamp(FrameStamp stamp) {
    return stamp.source_generation && stamp.viewport_generation && stamp.frame_id && stamp.qpc;
}
class TryLock {
public:
    explicit TryLock(HANDLE mutex) : mutex_(mutex), result_(WaitForSingleObject(mutex, 0)) {}
    TryLock(const TryLock&) = delete;
    ~TryLock() { if (owns()) ReleaseMutex(mutex_); }
    bool owns() const { return result_ == WAIT_OBJECT_0 || result_ == WAIT_ABANDONED; }
    bool busy() const { return result_ == WAIT_TIMEOUT; }
private:
    HANDLE mutex_;
    DWORD result_;
};
inline constexpr DWORD MutexAccess = SYNCHRONIZE | MUTEX_MODIFY_STATE;
using Locks = std::array<Handle, SlotCount>;
inline Locks CopyLocks(const std::array<HANDLE, SlotCount>& handles) {
    Locks locks;
    for (std::size_t i = 0; i < locks.size(); ++i) locks[i] = Copy(handles[i], MutexAccess);
    return locks;
}
inline std::array<HANDLE, SlotCount> BorrowLocks(const Locks& locks) {
    std::array<HANDLE, SlotCount> handles{};
    for (std::size_t i = 0; i < locks.size(); ++i) handles[i] = locks[i].get();
    return handles;
}
}

class Reader {
public:
    static Reader Open(ChannelSpec spec, const ChannelHandles& h) { return Reader(spec,h); }
    const ChannelSpec& Spec() const { return spec_; }
    HANDLE ChangedEvent() const { return changed_.get(); } // Auto-reset, one per subscriber. Read before first wait.
    const ReadStats& Stats() const { return stats_; }
    // One owning thread. Busy means retry the same notification on the next
    // dispatch/tick. A newer publication is not required for that retry.
    ReadResult Read(Snapshot& out) {
        if (!detail::ValidView(view_.get(), spec_)) return Invalid();
        const auto word = detail::Latest(view_.get()).load(std::memory_order_acquire);
        if (!word) return sequence_ ? Invalid() : ReadResult::Unchanged;
        const auto sequence = word >> 2;
        const auto index = static_cast<unsigned>(word & 3);
        if (!sequence || index >= SlotCount || sequence < sequence_) return Invalid();
        if (sequence == sequence_) return ReadResult::Unchanged;
        detail::TryLock lock(locks_[index].get());
        if (!lock.owns()) return lock.busy() ? Busy() : Invalid();
        if (detail::Latest(view_.get()).load(std::memory_order_acquire) != word) return Busy();
        const auto* bytes = detail::Slot(view_.get(), stride_, index);
        detail::Record record{};
        std::memcpy(&record, bytes, sizeof(record));
        if (record.version != ChannelVersion || record.header_bytes != sizeof(record) ||
            record.owner != spec_.owner_generation || record.resource != spec_.resource_id ||
            record.clock != detail::ClockQpc || record.sequence != sequence || !detail::ValidStamp(record.stamp) ||
            record.length > spec_.capacity) return Invalid();
        out.payload.resize(record.length);
        if (record.length) std::memcpy(out.payload.data(), bytes + sizeof(record), record.length);
        out.sequence = sequence;
        out.stamp = record.stamp;
        stats_.skipped += sequence - sequence_ - 1;
        ++stats_.received;
        sequence_ = sequence;
        return ReadResult::Fresh;
    }
private:
    Reader(ChannelSpec spec,const ChannelHandles& h)
        : spec_(spec), stride_(detail::Stride(spec)), view_(detail::Map(h.mapping, FILE_MAP_READ, detail::Size(spec))),
          locks_(detail::CopyLocks(h.slots)), changed_(detail::Copy(h.changed, SYNCHRONIZE)) {
        if (!detail::ValidView(view_.get(), spec)) throw std::invalid_argument("Projection reader version or identity mismatch");
    }
    ReadResult Busy() { ++stats_.busy; return ReadResult::Busy; }
    ReadResult Invalid() { ++stats_.invalid; return ReadResult::Invalid; }
    ChannelSpec spec_;
    std::size_t stride_;
    detail::View view_;
    detail::Locks locks_;
    detail::Handle changed_;
    std::uint64_t sequence_{};
    ReadStats stats_;
};

namespace detail {
struct SubscriptionState {
    Handle signal{CreateEventW(nullptr,FALSE,FALSE,nullptr)};
};
// Publish does not wait for any subscriber. Keep the latest complete slot
// intact while writing; a crashed writer leaves the preceding version readable.
template<class Notify>
PublishResult Publish(void* view, ChannelSpec spec, const Locks& locks, std::uint64_t& sequence, unsigned& last,
                      PublishStats& stats, FrameStamp stamp, std::span<const std::uint8_t> data,
                      std::span<const std::uint8_t> suffix, Notify notify) {
    if (!ValidStamp(stamp) || data.size() > spec.capacity || suffix.size() > spec.capacity-data.size() ||
        sequence == (UINT64_MAX >> 2)) {
        ++stats.invalid; return PublishResult::Invalid;
    }
    for (unsigned attempt = 1; attempt <= SlotCount; ++attempt) {
        const auto index = static_cast<unsigned>((last + attempt) % SlotCount);
        if (sequence && index == last) continue;
        {
            TryLock lock(locks[index].get());
            if (!lock.owns()) {
                if (lock.busy()) continue;
                ++stats.invalid; return PublishResult::Invalid;
            }
            auto* bytes = Slot(view, Stride(spec), index);
            Record record{ChannelVersion,sizeof(Record),static_cast<std::uint32_t>(data.size()+suffix.size()),ClockQpc,
                          spec.owner_generation,spec.resource_id,sequence + 1,stamp};
            std::memcpy(bytes, &record, sizeof(record));
            if (!data.empty()) std::memcpy(bytes + sizeof(record), data.data(), data.size());
            if (!suffix.empty()) std::memcpy(bytes + sizeof(record) + data.size(), suffix.data(), suffix.size());
            ++sequence;
            last = index;
            Latest(view).store((sequence << 2) | index, std::memory_order_release);
            ++stats.published;
            stats.high_water_bytes = (std::max)(stats.high_water_bytes, record.length);
        }
        notify();
        return PublishResult::Published;
    }
    ++stats.full; return PublishResult::Full;
}
}
class Subscription {
public:
    ChannelHandles Handles() const { return {mapping_.get(), changed_.get(), detail::BorrowLocks(locks_)}; }
private:
    friend class Publisher;
    Subscription(HANDLE mapping,const detail::Locks& locks,std::shared_ptr<detail::SubscriptionState> state)
        : mapping_(detail::Copy(mapping, SECTION_MAP_READ)), changed_(detail::Copy(state->signal.get(), SYNCHRONIZE)),
          locks_(detail::CopyLocks(detail::BorrowLocks(locks))), state_(std::move(state)) {}
    detail::Handle mapping_, changed_;
    detail::Locks locks_;
    std::shared_ptr<detail::SubscriptionState> state_;
};
class WriterLease {
public:
    WriterHandles Handles() const {
        WriterHandles h{mapping_.get(),detail::BorrowLocks(locks_),count_};
        for (std::size_t i = 0; i < count_; ++i) h.events[i] = events_[i].get();
        return h;
    }
private:
    friend class Publisher;
    detail::Handle mapping_;
    detail::Locks locks_;
    std::array<detail::Handle,MaxSubscribers> events_;
    std::uint32_t count_{};
};
class Writer {
public:
    static Writer Open(ChannelSpec spec,const WriterHandles& handles) { return Writer(spec,handles); }
    const PublishStats& Stats() const { return stats_; }
    PublishResult Publish(FrameStamp stamp,std::span<const std::uint8_t> data) {
        return detail::Publish(view_.get(),spec_,locks_,sequence_,last_,stats_,stamp,data,{},[&]{
            for (std::uint32_t i = 0; i < count_; ++i)
                if (!SetEvent(events_[i].get())) ++stats_.notification_failures;
        });
    }
private:
    Writer(ChannelSpec spec,const WriterHandles& h)
        : spec_(spec), view_(detail::Map(h.mapping,FILE_MAP_WRITE,detail::Size(spec))),
          locks_(detail::CopyLocks(h.slots)), count_(h.event_count) {
        if (count_ > MaxSubscribers) throw std::invalid_argument("Too many projection listeners");
        if (!detail::ValidView(view_.get(), spec)) throw std::invalid_argument("Projection writer version or identity mismatch");
        if (detail::Latest(view_.get()).load(std::memory_order_acquire))
            throw std::invalid_argument("Writer lease requires a new channel");
        for (std::uint32_t i = 0; i < count_; ++i) events_[i] = detail::Copy(h.events[i], EVENT_MODIFY_STATE);
        auto& claimed = static_cast<detail::Prefix*>(view_.get())->writer_claimed;
        std::uint32_t available = 0;
        if (!std::atomic_ref(claimed).compare_exchange_strong(available,1))
            throw std::invalid_argument("Projection writer lease was already claimed");
    }
    ChannelSpec spec_;
    detail::View view_;
    detail::Locks locks_;
    std::array<detail::Handle,MaxSubscribers> events_;
    std::uint32_t count_;
    std::uint64_t sequence_{};
    unsigned last_{};
    PublishStats stats_{};
};
// All Publisher methods run on a single owner thread. Keep one Subscription
// alive for each registered reader. Recreate the channel on publisher restart.
class Publisher {
public:
    static Publisher Create(ChannelSpec spec) { return Publisher(spec); }
    Subscription Subscribe() {
        if (exported_) throw std::logic_error("External writer subscriber set is sealed");
        std::erase_if(listeners_, [](const auto& weak){ return weak.expired(); });
        if (listeners_.size() == MaxSubscribers) throw std::length_error("Too many projection subscribers");
        auto state = std::make_shared<detail::SubscriptionState>();
        Subscription subscription(mapping_.get(),locks_,state);
        listeners_.push_back(state);
        return subscription;
    }
    // Bind exactly once to the session's child, before its first publication.
    WriterLease ExportWriter() {
        if (exported_ || sequence_) throw std::logic_error("Projection writer lease already in use");
        WriterLease lease;
        lease.mapping_ = detail::Copy(mapping_.get(), SECTION_MAP_READ | SECTION_MAP_WRITE);
        lease.locks_ = detail::CopyLocks(detail::BorrowLocks(locks_));
        for (const auto& weak : listeners_) if (const auto state = weak.lock())
            lease.events_[lease.count_++] = detail::Copy(state->signal.get(), EVENT_MODIFY_STATE);
        exported_ = true;
        return lease;
    }
    const PublishStats& Stats() const { return stats_; }
    // A header and separately owned pixels can occupy one slot without assembling a temporary image.
    PublishResult Publish(FrameStamp stamp,std::span<const std::uint8_t> data,std::span<const std::uint8_t> suffix={}) {
        if (exported_) { ++stats_.invalid; return PublishResult::Invalid; }
        return detail::Publish(view_.get(),spec_,locks_,sequence_,last_,stats_,stamp,data,suffix,[&]{
            for (const auto& weak : listeners_) if (const auto state = weak.lock())
                if (!SetEvent(state->signal.get())) ++stats_.notification_failures;
        });
    }
private:
    explicit Publisher(ChannelSpec spec)
        : spec_(spec), mapping_(CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,
                            static_cast<DWORD>(detail::Size(spec)),nullptr)),
          view_(detail::Map(mapping_.get(),FILE_MAP_WRITE,detail::Size(spec))) {
        for (auto& lock : locks_) lock = detail::Handle(CreateMutexW(nullptr,FALSE,nullptr));
        const detail::Prefix header{detail::Magic,ChannelVersion,sizeof(detail::Prefix),sizeof(detail::Record),
                                   spec.owner_generation,spec.resource_id,spec.capacity,SlotCount,detail::ClockQpc,0,0};
        std::memcpy(view_.get(), &header, sizeof(header));
    }
    ChannelSpec spec_;
    detail::Handle mapping_;
    detail::View view_;
    detail::Locks locks_;
    std::vector<std::weak_ptr<detail::SubscriptionState>> listeners_;
    std::uint64_t sequence_{};
    unsigned last_{};
    PublishStats stats_{};
    bool exported_{};
};

} // namespace zoz::sdk::projection
