#ifndef SOUP_CONCEPTS_HPP
#define SOUP_CONCEPTS_HPP

#include "invocable_traits.hpp"
#include "type_traits.hpp"
#include "type.hpp"
#include <concepts>

namespace soup::utils
{
    template<typename D, typename B>
    concept derived_publicly = std::derived_from<D, B>;
    template<typename D, typename B>
    concept derived = std::is_base_of_v<B, D>;
    using std::same_as;
    using std::convertible_to;

    template<typename... TP>
    concept one_of = is_one_of<TP...>;

    template<typename T>
    concept invocable_type = invocable_traits<T>::invocable;

    template<typename T, typename... ARGS>
    concept invocable_on = requires(T t, ARGS&&... args)
    {
        {T(t)(forward<ARGS>(args)...)};
    };

    template<typename T, typename RET_T>
    concept invocable_returns_c = same_as<typename invocable_traits<T>::return_type, RET_T>;

    template<typename T, typename RET_T>
    concept invocable_returns_conversible_c = requires()
    {
        { invocable_traits<T>::return_type } -> same_as<RET_T>;
    };

    template<typename CHECKED_T, typename AGAINST>
    concept invocable_signature_same_c = requires()
    {
        { invocable_traits<CHECKED_T>::signature } -> same_as<typename invocable_traits<AGAINST>::signature>;
    };

    template<typename CHECKED_T, typename AGAINST>
    concept invocable_signature_similar_c = 
    requires(invocable_traits<AGAINST>::args_tuple args, CHECKED_T checked)
    {
        { apply(checked, args) } -> convertible_to<typename invocable_traits<AGAINST>::return_type>;
    };

    template<typename CHECKED_T, typename RET_T, typename... ARGS_TP>
    concept invocable_signature_exact = requires()
    {
        { invocable_traits<CHECKED_T>::signature } -> same_as<RET_T(ARGS_TP...)>;
    };

    template<typename CHECKED_T, typename RET_T, typename... ARGS_TP>
    concept invocable_signature_match = requires(CHECKED_T checked, ARGS_TP&&... args)
    {
        { checked(forward<ARGS_TP>(args)...) } -> convertible_to<RET_T>;
    };
    template<typename T, typename... ARGS_TP>
    concept constructor_argument_match = is_constructor_argument_match<T, ARGS_TP...>;

    template<typename T, typename Type>
    concept value_type_type = is_value_type<T, Type>;
}

#endif