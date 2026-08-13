#ifndef SOUP_CONTAINERS_HPP
#define SOUP_CONTAINERS_HPP

#include "utils/type.hpp"
#include "utils/concepts.hpp"
//#include "type_reflection/type_reflection.hpp"

namespace soup::utils
{
    template<typename T>
    using flexible_array_member = T[1];

    template<typename T, size_ui N>
    struct uninitialized_array;
    
    template<typename T, size_ui N>
    struct alignas(alignof(T)) uninitialized_array
    {
    private:
        char data[N*sizeof(T)];
    public:
        static constexpr size_ui size = N;
        inline T& operator[](size_ui i)
        {
            return reinterpret_cast<T*>(data)[i];
        }
        inline const T& operator[](size_ui i) const
        {
            return reinterpret_cast<const T*>(data)[i];
        }
    };
}

#endif