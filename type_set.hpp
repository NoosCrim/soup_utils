#ifndef SOUP_TYPE_SET_HPP
#define SOUP_TYPE_SET_HPP

#include "basic_types.hpp"
#include "concepts.hpp"

// ============================================================================
// type_set<TP...>
//
// A compile-time set of unique types.
//
//   type_set<typename...>            : set storing unique types given in list
//
//   type_set_add<Set, T...>          : new set with T... inserted (dupes ignored)
//   type_set_merge<Set, Other>       : union of Set and Other
//   type_set_intersect<Set, Other>   : types present in both Set and Other
//   type_set_subtract<Set, Other>    : types in Set but not in Other
//   type_set_filter<Set, Predicate>  : subset of Set for which Predicate<T>::value is true
//
// type_set's member aliases (Set::add<...>, Set::merge<...>, etc.) are
// thin forwarders onto these - so there is exactly one implementation of
// each operation, usable either as `type_set_add<Set, T>` or `Set::add<T>`.
//
// Plain queries that don't represent a set-to-set operation - size,
// contains<T>, id_of<T>, get<I> - are members only; they aren't part of the
// free metafunction API.
//
// Implementation notes:
//   - type_set_impl<TP...> is never used directly; type_set<TP...> (an alias
//     for type_set_impl<>::add<TP...>) is the public entry point, since it
//     deduplicates the initial argument list.
//   - Every recursive helper below uses a "lazy cond_t" pattern: instead of
//     resolving both branches of a conditional up front (which would force
//     eager instantiation of both, even the one not taken), each branch is
//     wrapped in a plain struct exposing a `::type` member. cond_t picks
//     between the (uninstantiated) struct types, and only the winner's
//     `::type` is ever accessed - deferring recursion until it's needed.
// ============================================================================

namespace soup::utils
{
    namespace internal
    {
        template<typename... TP>
        struct type_set_impl;
    }

    // ------------------------------------------------------------------
    // Trait / concept: is a given type a type_set_impl<...> instantiation?
    // ------------------------------------------------------------------

    template<typename T>
    struct is_type_set : public false_type {};

    template<typename... TP>
    struct is_type_set<internal::type_set_impl<TP...>> : public true_type {};

    template<typename T>
    concept type_set_type = is_type_set<T>::value;

    // concept checking whether T is part of Set
    template<typename T, typename Set>
    concept from_type_set = requires
    {
        requires type_set_type<Set>;
        { Set::template contains<T> } -> convertible_to<bool>;
        requires Set::template contains<T>;
    };

    // ------------------------------------------------------------------
    // Forward declarations of helpers
    // ------------------------------------------------------------------

    namespace internal
    {
        template<type_set_type Set, from_type_set<Set> T>
        struct type_set_id_of_helper;

        template<type_set_type Set, size_ui ID>
        requires requires
        {
            { Set::size } -> convertible_to<size_ui>;
            Set::size > ID;
        }
        struct type_set_get_helper;

        template<type_set_type, typename...>
        struct type_set_add_helper;

        template<type_set_type, type_set_type>
        struct type_set_merge_helper;

        template<type_set_type, template<typename> typename>
        struct type_set_filter_helper;
    }

    // ============================================================
    // Logical set-operation metafunctions (free-function API)
    //
    // These are the canonical implementations - type_set_impl's own
    // add / merge / filter / intersect / subtract member aliases just
    // forward to these rather than re-implementing anything.
    // ============================================================

    // unique types within Set and Types...
    template<type_set_type Set, typename... Types>
    using type_set_add = typename
        internal::type_set_add_helper<Set, Types...>::type;

    // unique types within Set and Other
    template<type_set_type Set, type_set_type Other>
    using type_set_merge = typename
        internal::type_set_merge_helper<Set, Other>::type;

    // types present in Set matching predicate Filter<T>::value
    template<type_set_type Set, template<typename> typename Filter>
    using type_set_filter = typename
        internal::type_set_filter_helper<Set, Filter>::type;

    // types present in both Set and Other
    template<type_set_type Set, type_set_type Other>
    using type_set_intersect =
        type_set_filter<Set, Other::template contains_filter>;

    // types in Set that are NOT in Other
    template<type_set_type Set, type_set_type Other>
    using type_set_subtract =
        type_set_filter<Set, Other::template contains_not_filter>;

    // ------------------------------------------------------------------
    // type_set_impl: the set itself.
    //
    // { size / contains / id_of / get } are plain queries (no "other set"
    // involved), so they talk to the internal helpers directly. 
    //
    // { add / merge / filter / intersect / subtract } are logical set 
    // operations, so they forward to the free metafunctions above
    // instead of duplicating any recursion here.
    // ------------------------------------------------------------------

    template<typename... TP>
    struct internal::type_set_impl
    {
    public:
        type_set_impl() = delete;
        ~type_set_impl() = delete;

        static constexpr size_ui size = sizeof...(TP);

        template<typename T>
        static constexpr bool contains = (same_as<T, TP> || ...);

        template<typename Type> requires contains<Type>
        static constexpr size_ui id_of =
            type_set_id_of_helper<type_set_impl, Type>::value;

        // Predicates usable with `filter`, e.g. `Other::contains_filter`
        template<typename T>
        using contains_filter = bool_type<contains<T>>;
        template<typename T>
        using contains_not_filter = bool_type<!contains<T>>;

        template<size_ui I> requires (I < size)
        using get = typename
            type_set_get_helper<type_set_impl, I>::type;

        template<typename... Types>
        using add = type_set_add<type_set_impl, Types...>;

        template<type_set_type Other>
        using merge = type_set_merge<type_set_impl, Other>;

        template<template<typename> typename Filter>
        using filter = type_set_filter<type_set_impl, Filter>;

        template<type_set_type Other>
        using intersect = type_set_intersect<type_set_impl, Other>;

        template<type_set_type Other>
        using subtract = type_set_subtract<type_set_impl, Other>;
    };

    // ============================================================
    // id_of: index of a type within the set
    // ============================================================

    // Primary template is intentionally unreachable: `from_type_set<Set>`
    // guarantees T is present, so recursion below always bottoms out via
    // the single-element-match case in the specialisation, never here.
    template<type_set_type Set, from_type_set<Set> T>
    struct internal::type_set_id_of_helper
    {
        static_assert(0, "unachievable: T must be a member of Set");
    };

    template<typename First, typename... Rest, typename T>
    struct internal::type_set_id_of_helper<internal::type_set_impl<First, Rest...>, T>
    {
    private:
        using search_set = cond_t<same_as<First, T>, 
            identity<type_set_impl<T>>, 
            identity<type_set_impl<Rest...>>
        >;
        using selected = search_set::type;
    public:
        static constexpr size_ui value =
            same_as<First, T> ? 
                0 : 
                (1 + type_set_id_of_helper<selected, T>::value);
    };

    // ============================================================
    // get: type at a given index
    // ============================================================

    // Primary template is intentionally unreachable: the `I < size`
    // constraint on the public `get` alias rejects out-of-range indices
    // before this helper is ever instantiated with an invalid ID.
    template<type_set_type Set, size_ui ID>
    requires requires
    {
        { Set::size } -> convertible_to<size_ui>;
        Set::size > ID;
    }
    struct internal::type_set_get_helper
    {
        static_assert(0, "unachievable: ID must be < Set::size");
    };

    template<typename First, typename... Rest, size_ui ID>
    struct internal::type_set_get_helper<internal::type_set_impl<First, Rest...>, ID>
    {
    private:
        using current = identity<First>;

        // NOTE: ID - 1 underflows (size_ui is unsigned) when ID == 0, but
        // that's harmless - `next` is only named here, never instantiated
        // via `::type`, unless ID == 0 is false.
        using next = type_set_get_helper<type_set_impl<Rest...>, ID - 1>;

        using selected = cond_t<ID == 0, current, next>;

    public:
        using type = typename selected::type;
    };

    // ============================================================
    // add: insert types, skipping ones already present
    // ============================================================

    template<type_set_type Set, typename... Types>
    struct internal::type_set_add_helper
    {
        // base case: nothing left to add - return the accumulator as-is
        using type = Set;
    };

    template<typename... Types, typename First, typename... Rest>
    struct internal::type_set_add_helper<internal::type_set_impl<Types...>, First, Rest...>
    {
    private:
        using ifDuplicate = type_set_add_helper<type_set_impl<Types...>, Rest...>;
        using ifNew       = type_set_add_helper<type_set_impl<Types..., First>, Rest...>;

        using selected = cond_t<
            type_set_impl<Types...>::template contains<First>,
            ifDuplicate,
            ifNew
        >;

    public:
        using type = typename selected::type;
    };

    // ============================================================
    // merge: union of two sets
    // ============================================================

    template<type_set_type Set, type_set_type Other>
    struct internal::type_set_merge_helper
    {
        static_assert(0, "unachievable: handled by the specialisation below");
    };

    template<typename... Types1, typename... Types2>
    struct internal::type_set_merge_helper<
        internal::type_set_impl<Types1...>,
        internal::type_set_impl<Types2...>>
    {
        using type = typename type_set_impl<Types1...>::template add<Types2...>;
    };

    // ============================================================
    // filter: keep only types matching a predicate
    // ============================================================

    template<type_set_type, template<typename> typename Filter>
    struct internal::type_set_filter_helper
    {
        // base case: empty set filters to an empty set
        using type = internal::type_set_impl<>;
    };

    template<typename First, typename... Rest, template<typename> typename Filter>
    struct internal::type_set_filter_helper<internal::type_set_impl<First, Rest...>, Filter>
    {
    private:
        using rest_filtered = typename type_set_impl<Rest...>::template filter<Filter>;

        using filter_pass = identity<typename type_set_impl<First>::template merge<rest_filtered>>;
        using filter_fail = identity<rest_filtered>;

        using selected = cond_t<Filter<First>::value, filter_pass, filter_fail>;

    public:
        using type = typename selected::type;
    };

    // ------------------------------------------------------------------
    // Public entry point. Goes through `add` (rather than naming
    // type_set_impl<TP...> directly) so the initial argument list is
    // deduplicated, guaranteeing every type_set is a true set.
    // ------------------------------------------------------------------

    template<typename... TP>
    using type_set = internal::type_set_impl<>::add<TP...>;
}

#endif
