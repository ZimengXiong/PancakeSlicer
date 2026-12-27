    vbroadcastsd ymm15, xmm15
    vpbroadcastd xmm14, [int_bias]
    neg eax
    SPLATD mm13, eax
    mov dword [T + TC.ncross], 0
    mov dword [T + TC.nlines], 0
    test r12d, r12d
    jnz .some
    mov dword [T + TC.jbase], 0
    lea rax, [T + LINE_FIRST]
    mov qword [rax], 0
    ret
.some:
    vpbroadcastd xmm12, [int_max]
    vpbroadcastd xmm11, [int_min]
    xor ebx, ebx
.level_contour:
    mov ecx, [r10 + rbx * 4]
    mov edx, [r11 + rbx * 4]
    add edx, ecx
.level:
    vmovdqu xmm0, [r8 + rcx * 4]
    vmovdqu xmm1, [r9 + rcx * 4]
    vpaddd xmm3, xmm1, xmm0
    vpsubd xmm2, xmm1, xmm0
    vpaddd xmm2, xmm2, xmm14
    vpblendvb xmm2, xmm2, xmm3, xmm13
    cmp dword [T + TC.dir], 2
    jb .diagonal
    vmovdqa xmm2, xmm1
    cmp dword [T + TC.dir], 3
    jne .diagonal
    vmovdqa xmm2, xmm0
.diagonal:
    vcvtdq2pd ymm2, xmm2
    vmulpd ymm2, ymm2, ymm15
    vroundpd ymm2, ymm2, 10
    vcvttpd2dq xmm2, ymm2
    vmovdqu [rdi + rcx * 4], xmm2
    mov eax, edx
    sub eax, ecx
    vmovd xmm3, eax
    vpbroadcastd xmm3, xmm3
    vpcmpgtd xmm3, xmm3, [iota]
    vpminsd xmm0, xmm12, xmm2
    vpmaxsd xmm1, xmm11, xmm2
    vpblendvb xmm12, xmm12, xmm0, xmm3
    vpblendvb xmm11, xmm11, xmm1, xmm3
    add ecx, 4
    cmp ecx, edx
    jbe .level
    inc ebx
    cmp ebx, r12d
    jb .level_contour
    vmovdqa xmm0, xmm12
    vpshufd xmm1, xmm0, 0x4E
    vpminsd xmm0, xmm0, xmm1
    vpshufd xmm1, xmm0, 0xB1
    vpminsd xmm0, xmm0, xmm1
    vmovd r14d, xmm0
    vmovdqa xmm0, xmm11
    vpshufd xmm1, xmm0, 0x4E
    vpmaxsd xmm0, xmm0, xmm1
    vpshufd xmm1, xmm0, 0xB1
    vpmaxsd xmm0, xmm0, xmm1
