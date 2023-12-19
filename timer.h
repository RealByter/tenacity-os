#ifndef INCLUDE_TIMER_H
#define INCLUDE_TIMER_H

#pragma once
#include "types.h"

void init_timer(uint32 freq, void (*function)(void*));

#endif