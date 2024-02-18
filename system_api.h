#pragma once
#include "types.h"

void init_system_api();
uint8 set_syscall(uint32 i, void* func);