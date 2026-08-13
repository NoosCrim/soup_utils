#ifndef SOUP_TYPE_HPP
#define SOUP_TYPE_HPP

#include <tuple>

namespace soup::utils
{
    template<bool Cond, typename True, typename False>
    using cond_t = std::conditional_t<Cond, True, False>;

    using std::tuple;
    using std::apply;
    using std::forward;
    using std::move;
    template<typename T>
    struct identity
    {
        identity() = delete;
        using type = T;
    };
    template<typename T> using remove_c = std::remove_const_t<T>;
    template<typename T> using remove_v = std::remove_volatile_t<T>;
    template<typename T> using remove_cv = std::remove_cv_t<T>;
    template<typename T> using remove_ref = std::remove_reference_t<T>;
}

#endif