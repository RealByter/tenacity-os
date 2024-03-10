#!/bin/bash

cd ..
if [ ! -f c.img ]; then
  fallocate -l 10M c.img
fi

cd proc

gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -c -g -mpreferred-stack-boundary=2 -o proc proc.c

ld -T link.ld -melf_i386 proc -o proc.elf

cd ..

dd if=./proc/proc.elf of=c.img conv=notrunc seek=10 bs=1M