#pragma once
#include "types.h"

uint32 test_spinlock(uint32* lock);
void acquire_spinlock(uint32* lock);
void release_spinlock(uint32* lock);