; lbxs32.asm - a procedure of the assembler (as POASM / MASM make it): __stdcall; nasm -f win32 -o ../win32/lbxs.obj
section .text
global _LbxTriple@4
_LbxTriple@4:
    mov eax, [esp+4]
    lea eax, [eax+eax*2]
    ret 4
