%macro PUT_COORD3 3
    mov ecx, 0x10624DD3
    imul rcx, %2
    shr rcx, 38
    imul %3, ecx, 1000
    sub %1, %3
    mov %3, [rbx + rcx * 8]
    mov [OUT], %3
    mov ecx, [rbx + rcx * 8 + 4]
    add OUT, rcx
    mov %3, [r12 + %2 * 4]
    mov [OUT], %3
%endmacro

%macro MOVE_LINE 1
%if %1
    mov dword [OUT], 'G1 X'
    add OUT, 4
    mov r9d, edx
    PUT_COORD3 eax, rax, r10d
    mov word [OUT + 4], ' Y'
    add OUT, 6
    mov eax, r9d
    PUT_COORD3 eax, rax, r10d
    mov word [OUT + 4], ' E'
    add OUT, 6
    mov eax, [r14 + r8 * 4]
    mov ecx, 0xA7C5AC48
    imul rcx, rax
    shr rcx, 48
    imul r10d, ecx, 100000
    sub eax, r10d
    mov r10d, [rbx + rcx * 8]
    mov [OUT], r10d
    mov ecx, [rbx + rcx * 8 + 4]
    add OUT, rcx
    mov ecx, 0x10624DD3
    imul rcx, rax
    shr rcx, 38
    imul r10d, ecx, 1000
    sub eax, r10d
    mov ecx, [r13 + rcx * 4]
    mov [OUT], ecx
    mov eax, [r12 + rax * 4]
    shr eax, 8
    or eax, 0x0A000000
    mov [OUT + 3], eax
    add OUT, 7
%else
    push rbx
    push r12
    lea rbx, [lut_int]
    lea r12, [lut_dot]
    mov dword [OUT], 'G0 X'
    add OUT, 4
    mov r9d, edx
    PUT_COORD3 eax, rax, r10d
    mov word [OUT + 4], ' Y'
    add OUT, 6
    mov eax, r9d
    PUT_COORD3 eax, rax, r10d
    add OUT, 4
    pop r12
    pop rbx
%endif
%endmacro
