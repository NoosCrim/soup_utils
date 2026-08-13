#ifndef SOUP_TS_CONTAINERS_HPP
#define SOUP_TS_CONTAINERS_HPP

#include <atomic>
#include "utils/basic_types.hpp"
#include "utils/concepts.hpp"

// worker job queue
// lockless, cache friendly, supports job stealing
// implements the Le/Pop/Cohen/Nardelli (2013) C11 work-stealing deque
// requires:
//   capacity <= half of size_ui max
//   capacity == 2^n

#ifndef CACHELINE_LENGTH
#define CACHELINE_LENGTH 128
#endif

namespace soup::utils::ts
{
    // bounded spmc queue with
    // one-side write (owner) and two-side read (owner + thieves)
    //
    // mapping to the paper's names:
    //   _begin == paper's `top`    (steal end, shared)
    //   _end   == paper's `bottom` (push/pop end, owner-only)

    template<typename T, size_ui CAPACITY>
    struct steal_queue
    {
    public:
        // result of a single, non-retrying steal attempt (see passthrough_steal)
        enum steal_result
        {
            STEAL_SUCCESS, // out was written, element is yours
            STEAL_EMPTY,   // queue was observed empty, nothing to take
            STEAL_CONTEND,   // an element existed but another thief/the owner won it
        };
    private:
        static constexpr size_ui _capacity = CAPACITY;

        // owner's index
        alignas(CACHELINE_LENGTH) std::atomic<size_ui> _begin = 0;
        // thief's index
        alignas(CACHELINE_LENGTH) std::atomic<size_ui> _end = 0;
        // general structure data
        alignas(CACHELINE_LENGTH) struct
        {
            unsafe_optional<T> _data[CAPACITY];
            size_ui _mod_mask = CAPACITY - 1;
        };
    protected:
        inline T* get_ptr(size_ui i) { return _data + (i & _mod_mask); }
        inline T& get(size_ui i) { return _data[i & _mod_mask]; }

        // owner's push_back
        bool push(const T& v);

        template<typename... ARGS>
        requires utils::constructor_argument_match<T, ARGS...>
        bool emplace(ARGS&&... args);

        // owner's pop_back
        bool pop(T &);
    public:
        // pop_front for all (thieves).
        // Retries internally against this same victim until it either
        // succeeds or observes the queue as empty.
        bool steal(T &);

        // Single-attempt variant of steal
        // 3-state result rather than collapsing "empty" and "lost the
        // CAS race" into one false, so the caller can decide policy
        // e.g. retry the same victim only on contend, move to a new
        // victim on empty.
        steal_result passthrough_steal(T &);

        size_ui capacity() const { return _capacity; }
    };

    template<typename T, size_ui CAPACITY>
    bool steal_queue<T, CAPACITY>::pop(T &out)
    {
        size_ui new_end = _end.fetch_sub(1, std::memory_order::relaxed) - 1;

        // Pairs with the fence in steal().
        std::atomic_thread_fence(std::memory_order::seq_cst);

        size_ui old_begin = _begin.load(std::memory_order::relaxed);
        size_i q_case = static_cast<size_i>(new_end) - static_cast<size_i>(old_begin);

        if (q_case < 0)
        {
            // empty
            _end.store(new_end + 1, std::memory_order::relaxed);
            return false;
        }

        if (q_case == 0)
        {
            // exactly one element left: race any concurrent thief for it
            bool success = _begin.compare_exchange_strong(
                old_begin, old_begin + 1,
                std::memory_order::seq_cst, std::memory_order::relaxed);

            // bottom must be restored to old_begin + 1 either way
            _end.store(new_end + 1, std::memory_order::relaxed);

            if (success)
                out = get(old_begin);
            return success;
        }

        // more than one element: no thief can reach this slot, safe as-is
        out = get(new_end);
        return true;
    }

    template<typename T, size_ui CAPACITY>
    bool steal_queue<T, CAPACITY>::push(const T& v)
    {
        size_ui begin = _begin.load(std::memory_order::acquire);
        size_ui end   = _end.load(std::memory_order::relaxed);
        size_i size   = static_cast<size_i>(end - begin);

        if (size >= static_cast<size_i>(_capacity))
            return false;

        get(end) = v;
        _end.store(end + 1, std::memory_order::release);

        return true;
    }

    template<typename T, size_ui CAPACITY>
    template<typename... ARGS>
    requires utils::constructor_argument_match<T, ARGS...>
    bool steal_queue<T, CAPACITY>::emplace(ARGS&&... args)
    {
        size_ui begin = _begin.load(std::memory_order::acquire);
        size_ui end   = _end.load(std::memory_order::relaxed);
        size_i size   = static_cast<size_i>(end - begin);

        if (size >= static_cast<size_i>(_capacity))
            return false;

        get(end) = T(std::forward<ARGS>(args)...);
        _end.store(end + 1, std::memory_order::release);

        return true;
    }

    template<typename T, size_ui CAPACITY>
    bool steal_queue<T, CAPACITY>::steal(T &out)
    {
        size_ui begin = _begin.load(std::memory_order::acquire);

        while()
        {
            std::atomic_thread_fence(std::memory_order::seq_cst);

            size_ui end = _end.load(std::memory_order::acquire);
            size_i size = static_cast<size_i>(end) - static_cast<size_i>(begin);

            if (size <= 0)
                return false; // empty

            T job = get(begin);

            if (_begin.compare_exchange_weak(
                    begin, begin + 1,
                    std::memory_order::seq_cst, std::memory_order::relaxed))
            {
                out = job;
                return true; // success
            }
            // CAS failure refreshed `begin`; loop and retry
        }
    }

    template<typename T, size_ui CAPACITY>
    steal_queue<T, CAPACITY>::steal_result 
    steal_queue<T, CAPACITY>::passthrough_steal(T &out)
    {
        size_ui begin = _begin.load(std::memory_order::acquire);

        std::atomic_thread_fence(std::memory_order::seq_cst);

        size_ui end = _end.load(std::memory_order::acquire);
        size_i size = static_cast<size_i>(end) - static_cast<size_i>(begin);

        if (size <= 0)
            return STEAL_EMPTY;

        T job = get(begin);

        if (_begin.compare_exchange_weak(
                begin, begin + 1,
                std::memory_order::seq_cst, std::memory_order::relaxed))
        {
            out = job;
            return STEAL_SUCCESS;
        }

        return STEAL_CONTEND;
    }
}

#endif