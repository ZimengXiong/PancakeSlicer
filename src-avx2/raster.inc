%macro SPOT_CROSSINGS 0
    vmovd xmm3, eax
    vpbroadcastd ymm3, xmm3
    vmovd xmm4, edx
    vpbroadcastd ymm4, xmm4
    vbroadcastsd ymm5, [cell_inv]
    vmovd xmm6, ecx
    vpbroadcastd ymm6, xmm6
    vpbroadcastd ymm7, [raster_x]
    vpxor xmm8, xmm8, xmm8
    xor ecx, ecx
%%next:
    vcvtdq2pd ymm0, [r8 + rcx * 4]
    vcvtdq2pd ymm2, [r8 + rcx * 4 + 16]
    vmulpd ymm0, ymm0, ymm5
    vmulpd ymm2, ymm2, ymm5
    vcvtpd2dq xmm0, ymm0
    vcvtpd2dq xmm2, ymm2
    vinserti128 ymm0, ymm0, xmm2, 1
    vpsubd ymm1, ymm0, ymm7
    vpmaxud ymm8, ymm8, ymm1
    vpmulld ymm1, ymm3, [r9 + rcx * 4]
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm0, ymm0, ymm4
    vpminud ymm0, ymm0, ymm6
    vmovdqu [r8 + rcx * 4], ymm0
    add ecx, 8
    cmp ecx, ebp
    jb %%next
%endmacro
%macro FILL_WORDS 0
    vmovdqu ymm1, [rsi + rax]
    vptest ymm1, ymm1
    jz .flat
%assign span 1
%rep 6
    vpsllq ymm2, ymm1, span
    vpxor ymm1, ymm1, ymm2
%assign span span * 2
%endrep
    vmovmskpd r8d, ymm1
    lea r9d, [r8 * 2]
    xor r8d, r9d
    lea r9d, [r8 * 4]
    xor r8d, r9d
    lea r9d, [r8 * 2]
    xor r9d, r10d
    and r9d, 15
    shl r8d, 28
    sar r8d, 31
    xor r10d, r8d
    shl r9d, 5
    lea r8, [word_lanes]
    vpxor ymm1, ymm1, [r8 + r9]
    vpor ymm1, ymm1, [rdi + rax]
    vmovdqu [rdi + rax], ymm1
%endmacro
%macro ALL_WORDS 0
    vpcmpeqd ymm1, ymm1, ymm1
    vmovdqu [rdi + rax], ymm1
%endmacro
%macro OUTLINE_CONSTANTS 0
    lea eax, [r14 * 8]
    vmovd xmm14, eax
    vpbroadcastd xmm14, xmm14
    imul eax, [raster_y]
    add eax, [raster_x]
    vmovd xmm15, eax
    vpbroadcastd xmm15, xmm15
%endmacro
%macro SPOT 3
    vcvtpd2dq xmm%1, ymm%2
    vcvtpd2dq xmm4, ymm%3
    vpmulld xmm4, xmm4, xmm14
    vpaddd xmm%1, xmm%1, xmm4
    vpsubd xmm%1, xmm%1, xmm15
%endmacro
%macro PUT_SPOTS 1
    lea r11, [pack4]
    mov r12d, edx
    shl r12d, 4
    vmovdqa xmm10, [r11 + r12]
    vpermilps xmm10, xmm%1, xmm10
    vmovdqu [T + SPOTS + r10 * 4], xmm10
    popcnt r12d, edx
    add r10d, r12d
%endmacro
%macro SHORT_OUTLINE 0
    mov ecx, ebp
    sub ecx, esi
    jle .drawn
    mov eax, 4
    cmp ecx, eax
    cmova ecx, eax
    vbroadcastsd ymm6, [cell_inv]
    vcvtdq2pd ymm0, [r8 + rsi * 4]
    vcvtdq2pd ymm1, [r8 + rsi * 4 + 4]
    vcvtdq2pd ymm2, [r9 + rsi * 4]
    vcvtdq2pd ymm3, [r9 + rsi * 4 + 4]
    vmulpd ymm0, ymm0, ymm6
    vmulpd ymm1, ymm1, ymm6
    vmulpd ymm2, ymm2, ymm6
    vmulpd ymm3, ymm3, ymm6
    SPOT 8, 1, 3
    vsubpd ymm1, ymm1, ymm0
    vsubpd ymm3, ymm3, ymm2
    vbroadcastsd ymm6, [abs_mask]
    vandpd ymm4, ymm1, ymm6
    vandpd ymm5, ymm3, ymm6
    vmaxpd ymm4, ymm4, ymm5
    vcvttpd2dq xmm5, ymm4
    vpbroadcastd xmm12, [int_one]
    vpaddd xmm5, xmm5, xmm12
    vpbroadcastd xmm6, [int_seven]
    vpcmpgtd xmm6, xmm5, xmm6
    vmovmskps edx, xmm6
    bts edx, ecx
    tzcnt ecx, edx
    jz .long
    mov eax, 15
    bzhi eax, eax, ecx
    vcvtdq2pd ymm6, xmm5
    vdivpd ymm1, ymm1, ymm6
    vdivpd ymm3, ymm3, ymm6
    vpxor xmm7, xmm7, xmm7
%%step:
    SPOT 9, 0, 2
    mov edx, eax
    PUT_SPOTS 9
    vaddpd ymm0, ymm0, ymm1
    vaddpd ymm2, ymm2, ymm3
    vpaddd xmm7, xmm7, xmm12
    vpcmpeqd xmm6, xmm5, xmm7
    vmovmskps edx, xmm6
    and edx, eax
    jz %%step
    SPOT 9, 0, 2
    xor eax, edx
    vpcmpeqd xmm6, xmm9, xmm8
    vmovmskps r11d, xmm6
    andn r11d, r11d, edx
    lea r12d, [rsi + rcx]
    cmp r12d, ebp
    jae %%keep
    test r11d, r11d
    jz %%dropped
%%keep:
    PUT_SPOTS 9
%%dropped:
    test eax, eax
    jnz %%step
    add esi, ecx
%endmacro
