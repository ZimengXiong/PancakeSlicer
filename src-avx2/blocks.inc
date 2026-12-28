%macro BLOCK_ENDS 3
    vpbroadcastd ymm0, [%1 + rax * 4]
    vpblendvb ymm1, ymm0, [%1 + rdx * 4], ymm7
    vpblendvb ymm2, ymm0, [%1 + rdx * 4 + 32], ymm8
    vpminsd ymm%3, ymm1, ymm2
    vpmaxsd ymm%2, ymm1, ymm2
    vpminsd ymm%3, ymm%3, ymm0
    vpmaxsd ymm%2, ymm%2, ymm0
    vpxor ymm%3, ymm%3, ymm15
%endmacro

%macro ONE_WAY 2
    vmovdqu ymm0, [%1 + rdx * 4]
    vmovdqu ymm1, [%1 + rdx * 4 + 4]
    vmovdqu ymm2, [%1 + rdx * 4 + 32]
    vmovdqu ymm3, [%1 + rdx * 4 + 36]
    vpcmpgtd ymm4, ymm1, ymm0
    vpcmpgtd ymm5, ymm3, ymm2
    vpcmpgtd ymm0, ymm0, ymm1
    vpcmpgtd ymm2, ymm2, ymm3
    vpackssdw ymm4, ymm4, ymm5
    vpackssdw ymm0, ymm0, ymm2
    vpacksswb ymm4, ymm4, ymm0
    vpor ymm4, ymm4, [r14 + rcx]
    vextracti128 xmm5, ymm4, 1
    vpand xmm4, xmm4, xmm5
    vpcmpeqq xmm%2, xmm4, xmm15
%endmacro

%macro MAKE_BLOCKS 1
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov r12d, [rsi + SET.nc]
    mov ecx, [rsi + SET.ns]
    shr ecx, 4
    mov [T + TC.nblocks], ecx
    vpbroadcastd ymm14, [int_max]
    vpbroadcastd ymm15, [int_min]
    vpxor xmm13, xmm13, xmm13
    mov rdi, rbx
    add ecx, 31
    shr ecx, 4
    add ecx, ecx
%%fill:
    vmovdqa [rdi + B_X0], ymm14
    vmovdqa [rdi + B_Y0], ymm14
    vmovdqa [rdi + B_X1], ymm15
    vmovdqa [rdi + B_Y1], ymm15
    vmovdqa [rdi + B_MASK], ymm13
    add rdi, 32
    dec ecx
    jnz %%fill
    vpcmpeqd ymm15, ymm15, ymm15
    xor ebp, ebp
%if %1
    xor esi, esi
    lea r14, [spare_lanes]
%endif
%%contour:
    cmp ebp, r12d
    jae %%done
    mov edx, [r10 + rbp * 4]
    mov r13d, [r11 + rbp * 4]
    add r13d, edx
    inc ebp
%%block:
    mov ecx, r13d
    sub ecx, edx
    mov eax, 16
    cmp ecx, eax
    cmova ecx, eax
    mov eax, 0xFFFF
    bzhi eax, eax, ecx
    mov edi, edx
    shr edi, 4
    mov [rbx + rdi * 4 + B_MASK], eax
    mov eax, [r9 + rdx * 4]
    mov [rbx + rdi * 4 + B_YS], eax
    lea eax, [rdx + rcx]
    SPLATD mm7, ecx
    vpcmpgtd ymm8, ymm7, [iota + 32]
    vpcmpgtd ymm7, ymm7, [iota]
%if %1
    shl ecx, 5
    ONE_WAY r8, 9
    ONE_WAY r9, 10
    vpor xmm9, xmm9, xmm10
    vmovmskpd ecx, xmm9
    mov [T + LOOPS + rsi * 4], edi
    cmp ecx, 1
    adc esi, 0
%endif
    mov ecx, [r9 + rax * 4]
    mov [rbx + rdi * 4 + B_YE], ecx
    BLOCK_ENDS r8, 3, 4
    BLOCK_ENDS r9, 5, 6
    vpunpckldq ymm0, ymm3, ymm4
    vpunpckhdq ymm1, ymm3, ymm4
    vpunpckldq ymm2, ymm5, ymm6
    vpunpckhdq ymm3, ymm5, ymm6
    vpmaxsd ymm0, ymm0, ymm1
    vpmaxsd ymm2, ymm2, ymm3
    vpunpcklqdq ymm1, ymm0, ymm2
    vpunpckhqdq ymm3, ymm0, ymm2
    vpmaxsd ymm1, ymm1, ymm3
    vextracti128 xmm0, ymm1, 1
    vpmaxsd xmm0, xmm0, xmm1
    vpxor xmm0, xmm0, [odd_lanes]
    vmovd [rbx + rdi * 4 + B_X1], xmm0
    vpextrd [rbx + rdi * 4 + B_X0], xmm0, 1
    vpextrd [rbx + rdi * 4 + B_Y1], xmm0, 2
    vpextrd [rbx + rdi * 4 + B_Y0], xmm0, 3
    add edx, 16
    cmp edx, r13d
    jb %%block
    jmp %%contour
%%done:
%if %1
    mov [T + TC.nloops], esi
%endif
    ret
%endmacro
