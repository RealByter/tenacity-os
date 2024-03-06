#pragma once
#include "types.h"

void acquire_spinlock(uint32* lock);
void release_spinlock(uint32* lock);