#ifndef SOUP_FIXED_TYPES_HPP
#define SOUP_FIXED_TYPES_HPP

#include <cstdint>
#include <stdfloat>

#ifdef SOUP_USING_ALL_FIXED_TYPES
    #define SOUP_USING_I8
    #define SOUP_USING_I16
    #define SOUP_USING_I32
    #define SOUP_USING_I64

    #define SOUP_USING_F16
    #define SOUP_USING_F32
    #define SOUP_USING_F64
    #define SOUP_USING_F128
#endif

#ifdef SOUP_USING_I8
using i8 = int8_t;
using ui8 = uint8_t;
#endif
 
#ifdef SOUP_USING_I16
using i16 = int16_t;
using ui16 = uint16_t;
#endif
 
#ifdef SOUP_USING_I32
using i32 = int32_t;
using ui32 = uint32_t;
#endif
 
#ifdef SOUP_USING_I64
using i64 = int64_t;
using ui64 = uint64_t;
using size_i = int64_t;
using size_ui = uint64_t;
#else
using size_i = int32_t;
using size_ui = uint32_t;
#endif
 
#ifdef SOUP_USING_F16
using f16 = std::float16_t;
#endif
 
#ifdef SOUP_USING_F32
using f32 = std::float32_t;
#endif
 
#ifdef SOUP_USING_F64
using f64 = std::float64_t;
#endif
 
#ifdef SOUP_USING_F128
using f128 = std::float128_t;
#endif

#endif