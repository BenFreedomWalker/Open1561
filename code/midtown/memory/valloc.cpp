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

define_dummy_symbol(memory_valloc);

#include "valloc.h"

#include "allocator.h"
#include "core/virtual_memory.h"

asSafeHeap SAFEHEAP {};

asSafeHeap::~asSafeHeap()
{
    Kill();
}

void asSafeHeap::Init(isize heap_size, i32 num_heaps)
{
    const isize allocation_granularity = static_cast<isize>(platform::AllocationGranularity());
    heap_size = (heap_size + allocation_granularity - 1) & -allocation_granularity;

    heap_size_ = heap_size;
    num_heaps_ = (num_heaps > 1) ? num_heaps : 0;

    heap_ = static_cast<u8*>(platform::AllocatePages(heap_size_ * (num_heaps_ ? num_heaps_ : 1), !num_heaps_));
    if (!heap_)
        Quitf("Failed to allocate safe heap.");

    Activate();
}

void asSafeHeap::Kill()
{
    if (heap_)
    {
        Deactivate();

        if (!platform::FreePages(heap_, heap_size_ * (num_heaps_ ? num_heaps_ : 1)))
            Errorf("Failed to release safe heap.");

        heap_ = nullptr;
    }
}

static mem::cmd_param PARAM_safeheap {"safeheap"};

void asSafeHeap::Restart()
{
    if (!PARAM_safeheap.get_or(true))
    {
        ALLOCATOR.DumpStats();
        return;
    }

    Deactivate();

    if (num_heaps_)
    {
        heap_index_ = (heap_index_ + 1) % num_heaps_;
    }

    Activate();
}

void asSafeHeap::Activate()
{
    current_heap_ = heap_ + (heap_size_ * heap_index_);

    if (num_heaps_)
    {
        if (!platform::CommitPages(current_heap_, heap_size_))
            Quitf("Failed to commit safe heap.");
    }

    ALLOCATOR.Init(current_heap_, heap_size_);
}

void asSafeHeap::Deactivate()
{
    ALLOCATOR.Kill();

    if (num_heaps_)
    {
        if (!platform::DecommitPages(current_heap_, heap_size_))
            Errorf("Failed to decommit safe heap.");
    }

    current_heap_ = 0;
}
