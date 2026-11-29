; lbxs64.asm - the same for x64: nasm -f win64 -o ../win64/lbxs.obj (the argument in ECX),
; nasm -f elf64 -DLINUX -o ../linux/lbxs.o (in EDI)
section .text
global LbxTriple
LbxTriple:
%ifdef LINUX
    lea eax, [rdi+rdi*2]
%else
    lea eax, [rcx+rcx*2]
%endif
    ret
