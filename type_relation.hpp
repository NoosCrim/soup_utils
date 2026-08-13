#ifndef SOUP_TYPE_RELATION_HPP
#define SOUP_TYPE_RELATION_HPP

#include "type_set.hpp"
namespace soup::utils
{
    template<typename T>
    struct type_relation
    {
        using related = type_set<>;
        template<typename Other>
        static constexpr bool related_to = related::contains<Other>;
    };
}

#endif