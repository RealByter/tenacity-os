#pragma once
#include "types.h"

void set_bit(uint32* bitmap, uint32 bit);
void unset_bit(uint32* bitmap, uint32 bit);
uint8 test_bit(uint32* bitmap, uint32 bit);
sint32 first_free_bit(uint32* bitmap, uint32 max_bits);
sint32 first_free_bits(uint32* bitmap, uint32 num, uint32 max_bits);