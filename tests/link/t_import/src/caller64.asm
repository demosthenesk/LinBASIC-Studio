; caller64.asm - issue #12 on x64: procedures of the assembler that call procedures of DLLs (user32, kernel32, and
; lbimp.dll through its import library lbimp.lib). nasm -f win64 caller64.asm -o ../win64/caller.obj (build.sh)
extern CharUpperA, lstrlenA, Add, Mul, Sub3, Neg, __imp_Add, __imp_Counter

section .text
global Upper                    ; Upper(s): CharUpperA(s), then lstrlenA(s)
Upper:
    push rbx
    sub rsp, 32
    mov rbx, rcx
    call CharUpperA
    mov rcx, rbx
    call lstrlenA
    add rsp, 32
    pop rbx
    ret

global ViaAdd
ViaAdd:
    sub rsp, 40
    call Add
    add rsp, 40
    ret

global ViaMul
ViaMul:
    sub rsp, 40
    call Mul
    add rsp, 40
    ret

global ViaSub3
ViaSub3:
    sub rsp, 40
    call Sub3
    add rsp, 40
    ret

global ViaNeg
ViaNeg:
    sub rsp, 40
    call Neg
    add rsp, 40
    ret

global ViaImp
ViaImp:
    sub rsp, 40
    call [rel __imp_Add]
    add rsp, 40
    ret

global ViaData
ViaData:
    mov rax, [rel __imp_Counter]
    mov eax, [rax]
    ret
