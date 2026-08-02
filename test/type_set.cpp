#define SOUP_USING_ALL_FIXED_TYPES
#include "../basic_types.hpp"
#include "../type_set.hpp"

namespace soup::utils::test
{
    // --- basic construction & size ---
    using Empty = type_set<>;
    static_assert(Empty::size == 0, "empty set should have size 0");

    using Single = type_set<ui8>;
    static_assert(Single::size == 1, "single set should have size 1");
    static_assert(same_as<Single::get<0>, ui8>, "get<0> on single set");

    using Basic = type_set<ui8, ui16, ui32>;
    static_assert(Basic::size == 3, "basic set size");
    static_assert(same_as<Basic::get<0>, ui8>,  "get<0>");
    static_assert(same_as<Basic::get<1>, ui16>, "get<1>");
    static_assert(same_as<Basic::get<2>, ui32>, "get<2>");

    // --- contains / id_of ---
    static_assert(Basic::contains<ui8>,  "should contain ui8");
    static_assert(Basic::contains<ui16>, "should contain ui16");
    static_assert(!Basic::contains<ui64>, "should not contain ui64");

    static_assert(Basic::id_of<ui8>  == 0, "id_of ui8");
    static_assert(Basic::id_of<ui16> == 1, "id_of ui16");
    static_assert(Basic::id_of<ui32> == 2, "id_of ui32");

    // --- add: dedup behaviour ---
    using AddNew = type_set<>::add<ui8, ui16>;
    static_assert(AddNew::size == 2, "add should insert new types");
    static_assert(same_as<AddNew, type_set<ui8, ui16>>, "add order preserved");

    using AddDup = type_set<ui8, ui16>::add<ui16, ui32>;
    static_assert(AddDup::size == 3, "add should skip duplicates");
    static_assert(same_as<AddDup, type_set<ui8, ui16, ui32>>, "add dedup result");

    using AddAllDup = type_set<ui8, ui16>::add<ui8, ui16>;
    static_assert(AddAllDup::size == 2, "add of only duplicates changes nothing");
    static_assert(same_as<AddAllDup, type_set<ui8, ui16>>, "add all-dup result");

    using AddNothing = type_set<ui8>::add<>;
    static_assert(same_as<AddNothing, type_set<ui8>>, "add<> is a no-op");

    // --- merge ---
    using A = type_set<ui8, ui16>;
    using B = type_set<ui32, ui64>;
    using C = type_set<ui16, ui32>; // overlaps both A and B

    using AB_union = A::merge<B>;
    static_assert(AB_union::size == 4, "disjoint merge size");
    static_assert(same_as<AB_union, type_set<ui8, ui16, ui32, ui64>>, "disjoint merge result");

    using AC_union = A::merge<C>;
    static_assert(AC_union::size == 3, "overlapping merge should dedup");
    static_assert(same_as<AC_union, type_set<ui8, ui16, ui32>>, "overlapping merge result");

    using SelfMerge = A::merge<A>;
    static_assert(same_as<SelfMerge, A>, "merging a set with itself is a no-op");

    using MergeEmpty = A::merge<type_set<>>;
    static_assert(same_as<MergeEmpty, A>, "merging with empty set is a no-op");

    // --- intersect ---
    using AB_intersection = A::intersect<B>;
    static_assert(AB_intersection::size == 0, "disjoint sets intersect to empty");
    static_assert(same_as<AB_intersection, type_set<>>, "disjoint intersect result");

    using AC_intersection = A::intersect<C>;
    static_assert(AC_intersection::size == 1, "overlapping intersect size");
    static_assert(same_as<AC_intersection, type_set<ui16>>, "overlapping intersect result");

    using SelfIntersect = A::intersect<A>;
    static_assert(same_as<SelfIntersect, A>, "self-intersect returns itself");

    using EmptyIntersect = A::intersect<type_set<>>;
    static_assert(same_as<EmptyIntersect, type_set<>>, "intersect with empty set is empty");

    // --- filter ---
    template<typename T>
    using is_ui8_or_ui32 = bool_type<same_as<T, ui8> || same_as<T, ui32>>;

    using Filtered = type_set<ui8, ui16, ui32, ui64>::filter<is_ui8_or_ui32>;
    static_assert(Filtered::size == 2, "filter should keep only matching types");
    static_assert(same_as<Filtered, type_set<ui8, ui32>>, "filter result");

    using FilteredNone = type_set<ui16, ui64>::filter<is_ui8_or_ui32>;
    static_assert(same_as<FilteredNone, type_set<>>, "filter matching nothing yields empty");

    using FilteredAll = type_set<ui8, ui32>::filter<is_ui8_or_ui32>;
    static_assert(same_as<FilteredAll, type_set<ui8, ui32>>, "filter matching everything is unchanged");

    using FilteredEmpty = type_set<>::filter<is_ui8_or_ui32>;
    static_assert(same_as<FilteredEmpty, type_set<>>, "filtering empty set stays empty");

    // --- subtract ---
    using Diff = type_set_subtract<A, C>;
    static_assert(same_as<Diff, type_set<ui8>>, "subtract should remove shared types");

    using DiffEmpty = type_set_subtract<A, A>;
    static_assert(same_as<DiffEmpty, type_set<>>, "subtracting self yields empty set");

    using DiffNothing = type_set_subtract<A, type_set<>>;
    static_assert(same_as<DiffNothing, A>, "subtracting empty set is a no-op");
    
    // --- type_set_type / is_type_set concept sanity ---
    static_assert(type_set_type<Basic>, "type_set_impl should satisfy type_set_type");
    static_assert(!type_set_type<ui8>, "plain type should not satisfy type_set_type");
    static_assert(is_type_set<Basic>::value, "is_type_set true for actual set");
    static_assert(!is_type_set<ui8>::value, "is_type_set false for non-set");
}