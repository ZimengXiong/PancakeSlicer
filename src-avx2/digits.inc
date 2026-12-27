%macro COORDINATE 2
    mov ecx, 7
    cmp %2, '0'
    jne %%write
    shr %1, 8
    dec ecx
    cmp %2, '0'
    jne %%write
    shr %1, 8
    dec ecx
%%write:
    mov [OUT], %1
    add OUT, rcx
%endmacro

%macro MOVE_LINE 1
    vmovd xmm0, eax
    vpinsrd xmm0, xmm0, edx, 1
%if %1
    vpinsrd xmm0, xmm0, [r14 + r8 * 4], 2
%endif
    vpmovzxdq ymm0, xmm0
    vpmuludq ymm1, ymm0, [div_10000]
    vpsrlq ymm1, ymm1, 45
    vpmulld ymm2, ymm1, [mul_10000]
    vpsubd ymm0, ymm0, ymm2
    vpslld ymm0, ymm0, 16
    vpor ymm0, ymm0, ymm1
    vpmulhuw ymm1, ymm0, [div_100]
    vpsrlw ymm1, ymm1, 3
    vpmullw ymm2, ymm1, [mul_100]
    vpsubw ymm0, ymm0, ymm2
    vpsllw ymm0, ymm0, 8
    vpor ymm0, ymm0, ymm1
    vpshufb ymm0, ymm0, [pairs]
    vpmulhuw ymm1, ymm0, [div_10]
    vpmullw ymm2, ymm1, [mul_10]
    vpsubw ymm0, ymm0, ymm2
    vpsllw ymm0, ymm0, 8
    vpor ymm0, ymm0, ymm1
    vpaddb ymm0, ymm0, [zeros]
    vpshufb ymm0, ymm0, [decimal_order]
    vpor ymm0, ymm0, [decimal_points]
    vmovq rax, xmm0
    vpextrq rdx, xmm0, 1
%if %1
    mov dword [OUT], 'G1 X'
%else
    mov dword [OUT], 'G0 X'
%endif
    add OUT, 4
    COORDINATE rax, al
    mov word [OUT], ' Y'
    add OUT, 2
    COORDINATE rdx, dl
%if %1
    mov word [OUT], ' E'
    add OUT, 2
    vextracti128 xmm0, ymm0, 1
    vmovq rax, xmm0
    cmp al, '0'
    jne %%two
    shr rax, 8
    mov [OUT], rax
    add OUT, 7
    jmp %%end
%%two:
    mov [OUT], rax
    add OUT, 8
%%end:
    mov byte [OUT], 10
    inc OUT
%endif
%endmacro
