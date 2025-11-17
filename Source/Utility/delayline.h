/*
Copyright (c) 2020 Electrosmith, Corp

Use of this source code is governed by an MIT-style
license that can be found in the LICENSE file or at
https://opensource.org/licenses/MIT.
*/

#pragma once
#ifndef DSY_DELAY_H
#define DSY_DELAY_H
#include <stdlib.h>
#include <stdint.h>
namespace daisysp
{
/** Simple Delay line.
November 2019

Converted to Template December 2019

declaration example: (1 second of floats)

DelayLine<float, SAMPLE_RATE> del;

By: shensley
*/
template <typename T, size_t max_size>
class DelayLine
{
  public:
    DelayLine() {}
    ~DelayLine() {}
    /** initializes the delay line by clearing the values within, and setting delay to 1 sample.
    */
    void Init() { Reset(); }
    /** clears buffer, sets write ptr to 0, and delay to 1 sample.
    */
    void Reset()
    {
        for(size_t i = 0; i < max_size; i++)
        {
            line_[i] = T(0);
        }
        write_ptr_ = 0;
        delay_     = 1;
    }

    /** sets the delay time in samples
        If a float is passed in, a fractional component will be calculated for interpolating the delay line.
    */
    inline void SetDelay(size_t delay)
    {
        frac_  = 0.0f;
        delay_ = delay < max_size ? delay : max_size - 1;
    }

    /** sets the delay time in samples
        If a float is passed in, a fractional component will be calculated for interpolating the delay line.
    */
    inline void SetDelay(float delay)
    {
        int32_t int_delay = static_cast<int32_t>(delay);
        frac_             = delay - static_cast<float>(int_delay);
        delay_ = static_cast<size_t>(int_delay) < max_size ? int_delay
                                                           : max_size - 1;
    }

    /** writes the sample of type T to the delay line, and advances the write ptr
    */
    inline void Write(const T sample)
    {
        line_[write_ptr_] = sample;
        write_ptr_        = (write_ptr_ - 1 + max_size) % max_size;
    }

    /** returns the next sample of type T in the delay line, interpolated if necessary.
    */
    inline const T Read() const
    {
        T a = line_[(write_ptr_ + delay_) % max_size];
        T b = line_[(write_ptr_ + delay_ + 1) % max_size];
        return a + (b - a) * frac_;
    }

    /** Read from a set location */
    inline const T Read(float delay) const
    {
        int32_t delay_integral   = static_cast<int32_t>(delay);
        float   delay_fractional = delay - static_cast<float>(delay_integral);
        const T a = line_[(write_ptr_ + delay_integral) % max_size];
        const T b = line_[(write_ptr_ + delay_integral + 1) % max_size];
        return a + (b - a) * delay_fractional;
    }

    inline const T ReadHermite(float delay) const
    {
        int32_t delay_integral   = static_cast<int32_t>(delay);
        float   delay_fractional = delay - static_cast<float>(delay_integral);

        int32_t     t     = (write_ptr_ + delay_integral + max_size);
        const T     xm1   = line_[(t - 1) % max_size];
        const T     x0    = line_[(t) % max_size];
        const T     x1    = line_[(t + 1) % max_size];
        const T     x2    = line_[(t + 2) % max_size];
        const float c     = (x1 - xm1) * 0.5f;
        const float v     = x0 - x1;
        const float w     = c + v;
        const float a     = w + v + (x2 - x0) * 0.5f;
        const float b_neg = w + a;
        const float f     = delay_fractional;
        return (((a * f) - b_neg) * f + c) * f + x0;
    }

    inline const T ReadLagrange4(float delay) const
    {
        // adapted from faust
        const float   o    = 1.49999f;
        const float   dmo  = fmax(delay, o) - o;
        const int32_t id   = static_cast<int32_t>(dmo);
        const float   fd   = o + (dmo - static_cast<float>(id));
        const float   fdm1 = fd - 1.f;
        const float   fdm2 = fd - 2.f;
        const float   fdm3 = fd - 3.f;
        const float   fdm4 = fd - 4.f;

        const int32_t idt = (write_ptr_ + id + max_size);
        const T       d0  = line_[(idt) % max_size];
        const T       d1  = line_[(idt + 1) % max_size];
        const T       d2  = line_[(idt + 2) % max_size];
        const T       d3  = line_[(idt + 3) % max_size];
        const T       d4  = line_[(idt + 4) % max_size];

        return (d0 * (fdm1 * fdm2 * fdm3 * fdm4 / 24.0f))
               + (d1 * ((0.0f - fd * fdm2 * fdm3 * fdm4) / 6.0f))
               + (d2 * (fd * fdm1 * fdm3 * fdm4 / 4.0f))
               + (d3 * ((0.0f - fd * fdm1 * fdm2 * fdm4) / 6.0f))
               + (d4 * (fd * fdm1 * fdm2 * fdm3 / 24.0f));
    }

    inline const T ReadLagrange5(float delay) const
    {
        int32_t delayInt  = static_cast<int32_t>(delay);
        float   delayFrac = delay - static_cast<float>(delayInt);

        if(delayInt >= 2)
        {
            delayFrac += 2.f;
            delayInt -= 2;
        }

        auto index1 = (write_ptr_ + delayInt + max_size) % max_size;
        auto index2 = (index1 + 1) % max_size;
        auto index3 = (index2 + 1) % max_size;
        auto index4 = (index3 + 1) % max_size;
        auto index5 = (index4 + 1) % max_size;
        auto index6 = (index5 + 1) % max_size;

        auto value1 = line_[index1];
        auto value2 = line_[index2];
        auto value3 = line_[index3];
        auto value4 = line_[index4];
        auto value5 = line_[index5];
        auto value6 = line_[index6];

        auto d1 = delayFrac - 1.0f;
        auto d2 = delayFrac - 2.0f;
        auto d3 = delayFrac - 3.0f;
        auto d4 = delayFrac - 4.0f;
        auto d5 = delayFrac - 5.0f;

        auto c1 = -d1 * d2 * d3 * d4 * d5 / 120.0f;
        auto c2 = d2 * d3 * d4 * d5 / 24.0f;
        auto c3 = -d1 * d3 * d4 * d5 / 12.0f;
        auto c4 = d1 * d2 * d4 * d5 / 12.0f;
        auto c5 = -d1 * d2 * d3 * d5 / 24.0f;
        auto c6 = d1 * d2 * d3 * d4 / 120.0f;

        return value1 * c1
               + (float)delayFrac
                     * (value2 * c2 + value3 * c3 + value4 * c4 + value5 * c5
                        + value6 * c6);
    }

    inline const T Allpass(const T sample, size_t delay, const T coefficient)
    {
        T read  = line_[(write_ptr_ + delay) % max_size];
        T write = sample + coefficient * read;
        Write(write);
        return -write * coefficient + read;
    }

  private:
    float  frac_;
    size_t write_ptr_;
    size_t delay_;
    T      line_[max_size];
};
} // namespace daisysp
#endif
