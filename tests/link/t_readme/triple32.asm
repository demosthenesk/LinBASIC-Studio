; triple32.asm - 32-bit Windows, __stdcall: nasm -f win32 triple32.asm -o win32/triple.obj
section .text
global _Triple@4                ; the name of a __stdcall procedure with 4 bytes of arguments
_Triple@4:
    mov eax, [esp+4]            ; n
    lea eax, [eax+eax*2]        ; n * 3, the result in EAX
    ret 4                       ; __stdcall: the procedure removes its arguments
