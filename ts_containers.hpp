#pragma once

#include <atomic>
#include "utils/basic_types.hpp"
#include "utils/concepts.hpp"

// worker job queue
// lockless, cache friendly, supports job stealing
// requires: 
//   capacity <= half of size_ui max
//   capacity == 2^n

#ifndef CACHELINE_LENGTH
#define CACHELINE_LENGTH 128
#endif
namespace soup::utils::ts
{
    // bounded spmc queue with
    // one-side write and two-side read
    template<typename T, size_ui CAPACITY>
    struct steal_queue
    {
    private:
        static constexpr _capacity = CAPACITY;
        // outside access index
        alignas(CACHELINE_LENGTH) std::atomic<size_ui> _begin = 0;
        // owner's index
        alignas(CACHELINE_LENGTH) std::atomic<size_ui> _end = 0;
        
        // general structure data
        alignas(CACHELINE_LENGTH) struct
        {
            unsafe_optional<T> _data[CAPACITY];
            size_ui _mod_mask;
        };
    protected:
        inline T* get_ptr(size_ui i) { return _data + (i & _mod_mask); }
        inline T& get(size_ui i) { return _data[i & _mod_mask]; }
        // owner's push_back
        bool push(const T& v);
        
        template<typename... ARGS>
        requires utils::constructor_argument_match<T, ARGS...>
        bool emplace(ARGS... args);
        // owner's pop_back
        bool pop(T &);
    public:
        // pop_front for all
        bool steal(T &);

        size_ui capacity() const { return _capacity; }
    };

    template<typename T>
    bool steal_queue<T>::pop(T &out)
    {
        // post "reservation" of end element
        size_ui new_end = _end.fetch_sub(1, memory_order::release) - 1;
        std::atomic_thread_fence(memory_order::seq_cst);

        // check case
        size_ui old_begin = _begin.load(memory_order::acquire);
        size_i q_case = static_cast<size_i>(new_end - old_begin);

        switch(q_case)
        {
        // empty
        case -1:
            // reset end to state before decrement
            _end.store(old_begin, memory_order::release);
            return false;
        // 1 elem
        case 0:
            bool success;
            success = _begin.compare_exchange_strong(old_begin, old_begin + 1, memory_order::acq_rel);
            _end.store(new_end + 1, memory_order::acq_rel);
            if(success) 
                out = get(old_begin);
            return success;
        // more than 1 elem
        default:
            out = get(new_end);
            return true;
        }
    }
    template<typename T>
    bool steal_queue<T>::push(const T& v)
    {
        size_ui begin =  _begin.load(memory_order::acquire);
        size_ui end =    _end.load(memory_order::relaxed);
        size_i size = static_cast<size_i>(end - begin);

        if(size == _capacity)
            return false;
        
        get(end) = v;
        _end.store(end + 1, memory_order::release);
        
        return true;
    }

    template<typename... ARGS>
    requires utils::constructor_argument_match<T, ARGS...>
    bool steal_queue::emplace(ARGS... args)
    {
        size_ui begin =  _begin.load(memory_order::acquire);
        size_ui end =    _end.load(memory_order::relaxed);
        size_i size = static_cast<size_i>(end - begin);

        if(size == _capacity)
            return false;
        
        get(end) = v;
        _end.store(end + 1, memory_order::release);
        
        return true;
    }
    template<typename T>
    bool steal_queue<T>::steal(T &out)
    {
        T job;
        size_ui begin = _begin.load(memory_order::acquire);
        do
        {
            std::atomic_thread_fence(memory_order::seq_cst);
            size_ui end = _end.load(memory_order::acquire);
            size_i size = static_cast<size_i>(end - begin);
            if(size <= 0)
                return false;

            job = get(begin);
            
        } while(!_begin.compare_exchange_weak(begin, begin + 1, memory_order::acq_rel));

        out = job;
        return true;
    }
}