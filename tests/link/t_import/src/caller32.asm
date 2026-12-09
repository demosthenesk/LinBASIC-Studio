; caller32.asm - issue #12: procedures of the assembler (__stdcall, as POASM / MASM make them) that call procedures
; of DLLs: user32 and kernel32 of Windows (no import library given: LinBASIC Studio links them), and lbimp.dll
; through its import library lbimp.lib. nasm -f win32 caller32.asm -o ../win32/caller.obj (build.sh)
extern _CharUpperA@4            ; user32, called as POASM's invoke calls it
extern _lstrlenA@4              ; kernel32
extern _Add@8                   ; lbimp.dll: exported as Add
extern _Mul@8                   ; exported as Mul@8
extern _Sub3                    ; C, exported as Sub3
extern _Neg@4                   ; exported by its ordinal only
extern __imp__Add@8             ; the pointer of __declspec(dllimport)
extern __imp__Counter           ; a variable of the DLL

section .text
global _Upper@4                 ; Upper(s): CharUpperA(s), then lstrlenA(s)
_Upper@4:
    push dword [esp+4]
    call _CharUpperA@4
    push dword [esp+4]
    call _lstrlenA@4
    ret 4

global _ViaAdd@8
_ViaAdd@8:
    push dword [esp+8]
    push dword [esp+8]
    call _Add@8
    ret 8

global _ViaMul@8
_ViaMul@8:
    push dword [esp+8]
    push dword [esp+8]
    call _Mul@8
    ret 8

global _ViaSub3@4
_ViaSub3@4:
    push dword [esp+4]
    call _Sub3
    add esp, 4
    ret 4

global _ViaNeg@4
_ViaNeg@4:
    push dword [esp+4]
    call _Neg@4
    ret 4

global _ViaImp@8
_ViaImp@8:
    push dword [esp+8]
    push dword [esp+8]
    call [__imp__Add@8]
    ret 8

global _ViaData@0
_ViaData@0:
    mov eax, [__imp__Counter]
    mov eax, [eax]
    ret
