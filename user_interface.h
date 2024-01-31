#ifndef INCLUDE_USER_INTERFACE_H
#define INCLUDE_USER_INTERFACE_H

#pragma once
#include "frame_buffer.h"
#include "keyboard.h"
#include "types.h"

#define BUFFER_LEN 128

void printf(const char* str, ...);
void printInt(uint32 number);
void printString(const char* str);

void scanf(const char* str, ...);
int scanInt();
void scanString(char* str);
unsigned char scanChar();

#endif /* INCLUDE_USER_INTERFACE_H */