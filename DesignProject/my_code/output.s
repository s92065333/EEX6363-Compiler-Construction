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
    mov eax, 10
    mov [rbp-8], eax
    ; Variable declaration
    ; Variable y declared (no initialization)
    ; Assignment statement
    mov eax, rax
    mov ebx, 1
    movd xmm0, eax
    movd xmm1, ebx
    addss xmm0, xmm1
    movd ecx, xmm0
    mov [rbp-8], ecx
    ; If statement
    mov eax, rax
    mov ebx, 5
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
    mov ebx, 20
    cmp eax, ebx
    setl al
    movzx ecx, al
    cmp ecx, 0
    je L3
    ; Assignment statement
    mov eax, rax
    mov ebx, 2
    movd xmm0, eax
    movd xmm1, ebx
    addss xmm0, xmm1
    movd edx, xmm0
    mov [rbp-8], edx
    jmp L2
L3:
    mov eax, 60
    xor edi, edi
    syscall
    ; Function epilogue
    add rsp, 8
    pop rbp
    ret
