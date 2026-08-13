#ifndef SOUP_UNSAFE_OPTIONAL_HPP
#define SOUP_UNSAFE_OPTIONAL_HPP

#include "concepts.hpp"
#include "type.hpp"

namespace soup::utils
{
    // optional with no safety
    // only for use where external safety is provided
    // IT DOES NOT AUTOMATICALLY CALL DESTRUCTORS
    template<typename T>
    struct unsafe_optional
    {
    private:
        alignas(T) ui8 _data[sizeof(T)];
    public:
        constexpr T& get() { return *static_cast<T*>(static_cast<void*>(_data)); }
        constexpr const T& get() const 
        { 
            return *static_cast<const T*>(static_cast<const void*>(_data));
        }

        template<typename... ARGS>
        requires constructor_argument_match<T, ARGS...>
        inline void init(ARGS&&... args) { new (_data) T(forward<ARGS>(args)...); }
        inline void destroy() { get().~T(); }

        unsafe_optional() = default;
        template<typename... ARGS>
        requires constructor_argument_match<T, ARGS...>
        inline unsafe_optional(ARGS&&... args) { init(forward<ARGS>(args)...); }
        inline unsafe_optional(const unsafe_optional& other) { init(other.get()); }
        inline unsafe_optional(unsafe_optional&& other) { init(move(other.get())); }
        
        ~unsafe_optional() = default;

        inline  T& operator=(const T& other) { return get() = other; }
        inline T& operator=(T&& other) { return get() = move(other); }

        constexpr operator T&() { return get(); }
        constexpr operator const T&() const { return get(); }

        inline T& operator*() { return get(); }
        inline const T& operator*() const { return get(); }

        inline T& operator->() { return &get(); }
        inline const T& operator->() const { return &get(); }
        
        inline bool operator==(const unsafe_optional& other) const { return get() == other.get(); }
        inline bool operator!=(const unsafe_optional& other) const { return get() != other.get(); }

        inline bool operator==(const T& other) const { return get() == other; }
        inline bool operator!=(const T& other) const { return get() != other; }
    };
}

#endif