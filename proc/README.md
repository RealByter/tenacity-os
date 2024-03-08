gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -c -g -mpreferred-stack-boundary=2 -Wl,-Tlink.ld -o proc proc.c

OR

gcc -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -static -c -g -mpreferred-stack-boundary=2 -o proc proc.c
ld -T link.ld -melf_i386 proc -o proc.elf

AND THEN

cd ..
cat ./proc/proc.elf disk.img > temp.file && mv temp.file disk.img