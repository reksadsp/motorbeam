#pragma once

#ifndef AFK_TYPES_H
#define AFK_TYPES_H

#include <cstdint>
#include <cmath>

#ifdef ESP_PLATFORM
    using FloatType = float;
#else
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
    using FloatType = double;
#endif
//------------------------------------------------------------------------
// Fixed Points arithmetics Class
//------------------------------------------------------------------------
template<typename IntType = int32_t, int FRACTIONAL_BITS = 16>
class FixedPoint {
private:
    IntType value;
    static constexpr IntType SCALE = static_cast<IntType>(1) << FRACTIONAL_BITS;
public:
    FixedPoint() : value(0) {}
    FixedPoint(float f) 
    {
        value = static_cast<IntType>(f * (1 << FRACTIONAL_BITS));
    }
    FixedPoint(double d) 
    {
        value = static_cast<IntType>(d * (1 << FRACTIONAL_BITS));
    }
    FixedPoint(int i) 
    {
        value = static_cast<IntType>(i * (1 << FRACTIONAL_BITS));
    }
    FixedPoint(uint32_t u) 
    {
        value = static_cast<IntType>(u) << FRACTIONAL_BITS;
    }
    // Data conversions to FixedPoint
    operator float() const 
    {
        return static_cast<float>(value) / SCALE;
    }
    operator double() const 
    {
        return static_cast<double>(value) / SCALE;
    }
    operator int() const 
    {
        return static_cast<int>(value) / SCALE;
    }
    static FixedPoint fromRaw(IntType raw) {
        FixedPoint fp;
        fp.value = raw;
        return fp;
    }
    // Arithmetics
    FixedPoint operator+(FixedPoint rhs) const 
    {
        return fromRaw(this->value + rhs.value);
    }
    FixedPoint operator-(FixedPoint rhs) const 
    {
        return fromRaw(this->value - rhs.value);
    }
    FixedPoint operator*(FixedPoint rhs) const 
    {
        int64_t result = static_cast<int64_t>(this->value) * rhs.value;
        return fromRaw(static_cast<int32_t>(result >> FRACTIONAL_BITS));
    }
    FixedPoint operator/(FixedPoint rhs) const 
    {
        int64_t numerator = static_cast<int64_t>(this->value) << FRACTIONAL_BITS;
        return fromRaw(static_cast<int32_t>(numerator / rhs.value));
    }
    FixedPoint operator*=(FixedPoint rhs) const 
    {
        int64_t result = static_cast<int64_t>(this->value) * rhs.value;
        return fromRaw(static_cast<int32_t>(result >> FRACTIONAL_BITS));
    }
    FixedPoint operator+=(FixedPoint rhs) const 
    {
        return fromRaw(this->value + rhs.value);
    }
    FixedPoint operator-=(FixedPoint rhs) const 
    {
        return fromRaw(this->value - rhs.value);
    }
    FixedPoint operator/=(FixedPoint rhs) const 
    {
        int64_t numerator = static_cast<int64_t>(this->value) << FRACTIONAL_BITS;
        return fromRaw(static_cast<int32_t>(numerator / rhs.value));
    }
    bool operator==(FixedPoint rhs) const { return value == rhs.value; }
    bool operator!=(FixedPoint rhs) const { return value != rhs.value; }
    bool operator<(FixedPoint rhs) const { return value < rhs.value; }
    bool operator<=(FixedPoint rhs) const { return value <= rhs.value; }
    bool operator>(FixedPoint rhs) const { return value > rhs.value; }
    bool operator>=(FixedPoint rhs) const { return value >= rhs.value; }
        FixedPoint& operator-=(FixedPoint rhs) {
        value -= rhs.value;
        return *this;
    }

    friend FixedPoint operator*(uint64_t lhs, FixedPoint rhs) {
        FixedPoint result;
        result.value = static_cast<IntType>((lhs * static_cast<uint64_t>(rhs.value)) >> FRACTIONAL_BITS);
        return result;
    }

    friend bool operator<(FixedPoint lhs, double rhs) {
        return static_cast<double>(lhs) < rhs;
    }
};
//------------------------------------------------------------------------
// Integer Fixed Point Types
//------------------------------------------------------------------------
using FP32 = FixedPoint<int32_t, 16>;  // Q16.32 format
using FP16 = FixedPoint<int32_t, 16>;  // Q16.32 format
using FP8 = FixedPoint<int8_t, 8>;     // Q8.8 format
//------------------------------------------------------------------------
// Audio Types
//------------------------------------------------------------------------
typedef FP32 Sample32_t;			///< 32-bit precision audio sample
typedef FP16 Sample16_t;			///< 16-bit precision audio sample
typedef FP8 Sample8_t;			    ///< 8-bit precision audio sample
#ifndef ESP_PLATFORM
    }}} // namespaces
#endif
#endif