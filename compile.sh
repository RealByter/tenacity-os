#!/bin/bash

# Check if the first argument is provided
if [ -z "$1" ]; then
    echo "Usage: $0 <c_code_file>"
    exit 1
fi

c_code_file="$1"

if [ ! -f c.img ]; then
    fallocate -l 10M c.img
fi

cd programs
gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -c -g -mpreferred-stack-boundary=2 -o string.o string.c
gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -c -g -mpreferred-stack-boundary=2 -o common.o common.c
gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -c -g -mpreferred-stack-boundary=2 -o program.o "$c_code_file"
ld -T link.ld -melf_i386 string.o common.o program.o -o program.elf

cd ..
dd if=./programs/program.elf of=c.img conv=notrunc seek=10 bs=1M