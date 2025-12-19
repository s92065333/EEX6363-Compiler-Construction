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
    sub rsp, 8
    ; Variable declaration
    mov eax, 779662240
    mov [rbp-8], eax
    ; Variable declaration
    movss xmm0, dword [float_const_0]
    movd eax, xmm0
    movd xmm0, eax
    movss [rbp-8], xmm0
    ; Assignment statement
    mov eax, rax
    mov ebx, 779662752
    movd xmm0, eax
    movd xmm1, ebx
    addss xmm0, xmm1
    movd ecx, xmm0
    mov [rbp-8], ecx
    ; Assignment statement
    mov eax, rax
    movss xmm0, dword [float_const_0]
    movd ebx, xmm0
    movd xmm0, eax
    movd xmm1, ebx
    mulss xmm0, xmm1
    movd ecx, xmm0
    movd xmm0, ecx
    movss [rbp-8], xmm0
    ; If statement
    mov eax, rax
    mov ebx, 779663072
    cmp eax, ebx
    setg al
    movzx ecx, al
    cmp ecx, 0
    je L0
    ; Write statement
    mov eax, rax
    mov rdi, format_int_out
    mov rsi, eax
    xor eax, eax
    call printf
    jmp L1
L0:
L1:
    ; While statement
L2:
    mov eax, rax
    movss xmm0, dword [float_const_0]
    movd ebx, xmm0
    movd xmm0, eax
    movd xmm1, ebx
    comiss xmm0, xmm1
    setl al
    movzx ecx, al
    cmp ecx, 0
    je L3
    ; Assignment statement
    mov eax, rax
    movss xmm0, dword [float_const_0]
    movd ebx, xmm0
    movd xmm0, eax
    movd xmm1, ebx
    addss xmm0, xmm1
    movd edx, xmm0
    movd xmm0, edx
    movss [rbp-8], xmm0
    jmp L2
L3:
    ; Write statement
    mov eax, rax
    movd xmm0, eax
    mov rdi, format_float_out
    mov eax, 1
    call printf
    mov eax, 60
    xor edi, edi
    syscall
    ; Function epilogue
    add rsp, 8
    pop rbp
    ret

    ; Float constants (should be in .data section)
    float_const_0 dd 0.0000000000
