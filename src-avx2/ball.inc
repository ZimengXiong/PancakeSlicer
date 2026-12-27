%macro SEARCH_BOX 0
    lea edi, [rax + rdx]
    sub eax, edx
    SPLATD mm8, eax
    SPLATD mm10, edi
    lea edi, [rcx + rdx]
    sub ecx, edx
    SPLATD mm9, ecx
    SPLATD mm11, edi
%endmacro

    mov [T + SCRATCH + 128], eax
    mov [T + SCRATCH + 132], ecx
    vcvtsd2ss xmm12, xmm5, xmm5
    vcvtsd2ss xmm13, xmm1, xmm1
    vbroadcastss ymm12, xmm12
    vbroadcastss ymm13, xmm13
    vmovsd xmm6, [T + TC.md_rmax]
    vcvtsd2ss xmm14, xmm6, xmm6
    vbroadcastss ymm14, xmm14
    vmovss xmm15, [one_s]
    vfmadd231sd xmm3, xmm6, xmm5
    vfmadd231sd xmm4, xmm6, xmm1
    vcvtsd2si eax, xmm3
    vcvtsd2si ecx, xmm4
    vcvtsd2si edx, xmm6
    SEARCH_BOX
    vmovdqa [T + SCRATCH], ymm8
    vmovdqa [T + SCRATCH + 32], ymm9
    vmovdqa [T + SCRATCH + 64], ymm10
    vmovdqa [T + SCRATCH + 96], ymm11
    lea rbx, [T + SRC_BLOCKS]
    lea r10, [T + FX]
    lea r11, [T + FY]
    lea rdi, [T + FL]
    xor ecx, ecx
.scan:
    vmovdqa ymm8, [T + SCRATCH]
    vmovdqa ymm9, [T + SCRATCH + 32]
    vmovdqa ymm10, [T + SCRATCH + 64]
    vmovdqa ymm11, [T + SCRATCH + 96]
    OVERLAP eax, rbx + rcx * 4, ymm8, ymm9, ymm10, ymm11, 255
    jz .scan_next
.block:
    tzcnt edx, eax
    blsr eax, eax
    add edx, ecx
    mov esi, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
.half:
    vpbroadcastd ymm0, [T + SCRATCH + 128]
    vpbroadcastd ymm1, [T + SCRATCH + 132]
    vpsubd ymm0, ymm0, [r8 + rdx * 4]
    vpsubd ymm1, ymm1, [r9 + rdx * 4]
    vcvtdq2ps ymm0, ymm0
    vcvtdq2ps ymm1, ymm1
    vmovups ymm2, [r10 + rdx * 4]
    vmovups ymm3, [r11 + rdx * 4]
    vmulps ymm4, ymm2, ymm1
    vfnmadd231ps ymm4, ymm3, ymm0
    vmulps ymm5, ymm13, ymm2
    vfnmadd231ps ymm5, ymm12, ymm3
    vbroadcastss ymm11, [one_s]
    vsubps ymm6, ymm11, ymm5
    vdivps ymm6, ymm4, ymm6
    vmovaps ymm7, ymm0
    vfmadd231ps ymm7, ymm6, ymm12
    vmovaps ymm8, ymm1
    vfmadd231ps ymm8, ymm6, ymm13
    vmulps ymm7, ymm7, ymm2
    vfmadd231ps ymm7, ymm8, ymm3
    vcmpps ymm4, ymm4, ymm11, 14
    vbroadcastss ymm2, [half_s]
    vcmpps ymm2, ymm5, ymm2, 1
    vandps ymm4, ymm4, ymm2
    vxorps xmm3, xmm3, xmm3
    vcmpps ymm2, ymm7, ymm3, 13
    vandps ymm4, ymm4, ymm2
    vcmpps ymm2, ymm7, [rdi + rdx * 4], 2
    vandps ymm4, ymm4, ymm2
    vmulps ymm9, ymm0, ymm12
    vfmadd231ps ymm9, ymm1, ymm13
    vsubps ymm9, ymm3, ymm9
    vmulps ymm10, ymm0, ymm0
    vfmadd231ps ymm10, ymm1, ymm1
    vaddps ymm7, ymm9, ymm9
    vmulps ymm8, ymm7, ymm7
    vcmpps ymm2, ymm9, ymm11, 14
    vcmpps ymm8, ymm8, ymm10, 14
    vandps ymm2, ymm2, ymm8
    vdivps ymm10, ymm10, ymm7
    vbroadcastss ymm3, [plus_inf]
    vblendvps ymm6, ymm3, ymm6, ymm4
    vcmpps ymm4, ymm10, ymm6, 1
    vandps ymm2, ymm2, ymm4
    vblendvps ymm6, ymm6, ymm10, ymm2
    SPLATD mm0, esi
    vpand ymm0, ymm0, [lane_bits]
    vpxor xmm1, xmm1, xmm1
    vpcmpgtd ymm0, ymm0, ymm1
    vcmpps ymm4, ymm6, ymm14, 1
    vtestps ymm4, ymm0
    jz .next
    vblendvps ymm6, ymm3, ymm6, ymm0
    vextractf128 xmm7, ymm6, 1
    vminps xmm7, xmm7, xmm6
    vpermilps xmm8, xmm7, 0x4E
    vminps xmm7, xmm7, xmm8
    vpermilps xmm8, xmm7, 0xB1
    vminss xmm7, xmm7, xmm8
    vbroadcastss ymm14, xmm7
    vcmpps ymm4, ymm6, ymm14, 0
    vmovmskps r8d, ymm4
    tzcnt r8d, r8d
    vmovd xmm0, r8d
    vpermd ymm15, ymm0, ymm5
    vpermd ymm2, ymm0, ymm2
    vmovd r9d, xmm2
    test r9d, r9d
    jz .edge
    vpermd ymm9, ymm0, ymm9
    vdivss xmm9, xmm9, xmm14
    vsubss xmm15, xmm11, xmm9
    mov r8d, -1
    jmp .contact
.edge:
    add r8d, edx
.contact:
    mov [T + TC.contact], r8d
    mov r8, [T + TC.src]
    mov r9, [r8 + SET.y]
    mov r8, [r8 + SET.x]
.next:
    add edx, 8
    shr esi, 8
    jnz .half
    test eax, eax
    jnz .block
.scan_next:
    add ecx, 8
    cmp ecx, [T + TC.nblocks]
    jb .scan
    xor eax, eax
    vcvtss2sd xmm14, xmm14, xmm14
