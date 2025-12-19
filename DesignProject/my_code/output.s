section .data
    format_int db "%d", 0
    format_float db "%f", 0
    format_int_out db "%d", 10, 0
    format_float_out db "%f", 10, 0

section .bss

section .text
    global _start
    extern printf
    extern scanf

_start:

    ; Function prologue
    push rbp
    mov rbp, rsp
    ; Variable declaration
    mov eax, 158973520
    mov [rbp-8], eax
    ; Variable declaration
    mov eax, 159011888
    mov [rbp-8], eax
    ; Variable declaration
    mov eax, 159011984
    mov [rbp-8], eax
    ; Assignment statement
    mov eax, rax
    mov ebx, rbx
    movd xmm0, eax
    movd xmm1, ebx
    addss xmm0, xmm1
    movd ecx, xmm0
    mov [rbp-8], ecx
    ; Assignment statement
    mov eax, 159012384
    mov [rbp-8], eax
    mov eax, 60
    xor edi, edi
    syscall
    ; Function epilogue
    pop rbp
    ret
