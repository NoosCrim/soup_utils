#ifndef SOUP_TYPE_TRAITS_HPP
#define SOUP_TYPE_TRAITS_HPP

#include "type.hpp"
#include <type_traits>

namespace soup::utils
{
    template<typename T, T v>
    using value_type = std::integral_constant<T, v>;

    template<bool v>
    using bool_type = value_type<bool, v>;

    using false_type = bool_type<false>;
    using true_type = bool_type<true>;

    template<typename A, typename B>
    static constexpr bool is_same_as = std::is_same_v<A,B>;
    template<typename FROM, typename TO>
    static constexpr bool is_convertible_to = std::is_convertible_v<FROM, TO>;

    template<typename T, typename... TP>
    static constexpr bool is_one_of = (std::is_same_v<T, TP> || ...);

    template<template<typename...> typename TEMPLATE, typename T>
    static constexpr bool is_specialisation_of = false;
    template<template<typename...> typename TEMPLATE, typename... TP>
    static constexpr bool is_specialisation_of<TEMPLATE, TEMPLATE<TP...>> = true;

    template<typename T, typename Type>
    static constexpr bool is_value_type = requires
        { 
            { T::value };
            is_same_as<decltype(T::value), Type>;
        };
}

#endif