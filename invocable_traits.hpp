#ifndef SOUP_INVOCABLE_TRAITS_HPP
#define SOUP_INVOCABLE_TRAITS_HPP

#include "type.hpp"

namespace soup::utils
{
    template<typename>
    struct invocable_traits
    {
        // whether type is invocable
        static constexpr bool is_invocable = false;
    };
    
    template<typename RET_T, typename... ARGS_TP>
    struct invocable_traits<RET_T(ARGS_TP...)> 
    {
        // whether type is invocable
        static constexpr bool is_invocable = true;
        // return type of invocable
        using return_type = RET_T;
        // instantiation of tuple that contains argument types of invocable
        using args_tuple = tuple<ARGS_TP...>;
        // function type signature expressed as function type
        using signature = RET_T(ARGS_TP...);
    };

    template<typename RET_T, typename... ARGS_TP>
    struct invocable_traits<RET_T(*)(ARGS_TP...)> : 
        public invocable_traits<RET_T(ARGS_TP...)>{};

    template<typename T, typename RET_T, typename... ARGS_TP>
    struct invocable_traits<RET_T(T::*)(ARGS_TP...)> : 
        public invocable_traits<RET_T(ARGS_TP...)>
    {
        // type of object the function is member of
        using member_of = T;
    };

    template<typename T> requires requires {{&T::operator()};}
    struct invocable_traits<T> : invocable_traits<decltype(&T::operator())>{};

    template<typename T>
    struct invocable_traits<T&> : invocable_traits<T>{};

    template<typename T>
    struct invocable_traits<T&&> : invocable_traits<T>{};

    template<typename T>
    struct invocable_traits<const T> : invocable_traits<T>{};

    template<typename T, typename... ARGS_TP>
    constexpr bool is_constructor_argument_match = requires(ARGS_TP&&... args)
    {
        {T{forward<ARGS_TP>(args)...}};
    };
}

#endif