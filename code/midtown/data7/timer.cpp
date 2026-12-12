/*
    Open1560 - An Open Source Re-Implementation of Midtown Madness 1 Beta
    Copyright (C) 2020 Brick

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

define_dummy_symbol(data7_timer);

#include "timer.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_timer.h>

#include <immintrin.h>
#include <thread>

// https://randomascii.wordpress.com/2012/06/05/in-praise-of-idleness/
// https://randomascii.wordpress.com/2013/04/02/sleep-variation-investigated/
// https://randomascii.wordpress.com/2020/10/04/windows-timer-resolution-the-great-rule-change/

f32 Timer::TicksToSeconds = 0.0f;
f32 Timer::TicksToMilliseconds = 0.0f;

Timer::Timer()
{
    if (TicksToSeconds == 0.0f)
        Init();

    Reset();
}

f32 Timer::WaitUntil(f32 target)
{
    while (true)
    {
        f32 now = Time();
        f32 wait = target - now;

        if (wait <= 0.0f)
            return now;

        if (wait >= 0.0015f) // 1.5 ms
        {
            // Leave the final millisecond to the short-wait loop.
            SDL_Delay(static_cast<i32>((wait - 0.001f) * 1000.0f));
        }
        else
        {
            // Yield when more than 1 ms remains; spin for the final millisecond.
            if (wait > 0.001f) // 1 ms
            {
                std::this_thread::yield();
            }
            else
            {
                for (u32 count = static_cast<u32>(wait * 1000000.0f); count; --count)
                {
                    _mm_pause();
                    _mm_pause();
                    _mm_pause();
                    _mm_pause();
                    _mm_pause();
                    _mm_pause();
                    _mm_pause();
                    _mm_pause();
                }
            }
        }
    }
}

void Timer::BeginBenchmark()
{
    if (!SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_TIME_CRITICAL))
        Errorf("SDL_SetCurrentThreadPriority failed: %s", SDL_GetError());
}

void Timer::EndBenchmark()
{
    if (!SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_NORMAL))
        Errorf("SDL_SetCurrentThreadPriority failed: %s", SDL_GetError());
}

void Timer::Sleep(i32 ms)
{
    SDL_Delay(ms);
}

ulong Timer::Ticks()
{
    return static_cast<ulong>(SDL_GetPerformanceCounter());
}

ARTS_NOINLINE void Timer::Init()
{
    u64 frequency = SDL_GetPerformanceFrequency();
    TicksToSeconds = 1.0f / frequency;
    TicksToMilliseconds = 1000.0f / frequency;
}
