; triple64.asm - 64-bit Windows: nasm -f win64 triple64.asm -o win64/triple.obj
;                Linux:          nasm -f elf64 -DLINUX triple64.asm -o linux/triple.o
section .text
global Triple                   ; no decoration on 64-bit
Triple:
%ifdef LINUX
    lea eax, [rdi+rdi*2]        ; System V: the first argument in RDI
%else
    lea eax, [rcx+rcx*2]        ; Windows x64: the first argument in RCX
%endif
    ret
