#pragma once
#include "types.h"

void init_system_api();
uint8 set_syscall(uint32 i, void* func);
void sysapi_toggle_debug(uint8 enable);