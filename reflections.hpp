#ifndef SOUP_REFLECTIONS_HPP
#define SOUP_REFLECTIONS_HPP

#include "concepts.hpp"

namespace soup::utils
{
    namespace internal
    {
        template<auto> struct is_constexpr_helper{};
    }
    template<auto V>
    concept constexpr_val = 
        requires{ typename internal::is_constexpr_helper<V>; };
}

#define SOUP_HAS_MEMBER(TYPE, MEMBER) (requires(TYPE v) { v.MEMBER; })
#define SOUP_HAS_MEMBER_TYPED(TYPE, MEMBER, T) \
    (requires(TYPE v) { {v.MEMBER} -> soup::utils::same_as<T> })
#define SOUP_HAS_MEMBER_TYPE(TYPE, MEMBER_TYPE) \
    (requires { typename TYPE::MEMBER_TYPE; })
#define SOUP_HAS_STATIC_MEMBER(TYPE, MEMBER) \
    (requires { TYPE::MEMBER; })
#define SOUP_HAS_STATIC_MEMBER_TYPED(TYPE, MEMBER, T) \
    (requires { { TYPE::MEMBER } -> soup::utils::same_as<T> })

#endif