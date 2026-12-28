    vpxor xmm0, xmm0, xmm0
    vpxor xmm5, xmm5, xmm5
    SPLATD mm1, ecx
    vpaddd ymm1, ymm1, [iota]
    vpbroadcastd ymm2, [int_eight]
    vpcmpeqd ymm4, ymm4, ymm4
.edges:
    mov eax, r14d
    sub eax, ecx
    mov edx, 8
    cmp eax, edx
    cmova eax, edx
    mov edx, 255
    bzhi edx, edx, eax
    vpcmpeqd ymm6, ymm5, [r8 + rcx * 4]
    vmovmskps eax, ymm6
    and eax, edx
    bzhi edx, edi, ebp
    pdep eax, edx, eax
    SPLATD mm6, eax
    vpand ymm6, ymm6, [lane_bits]
    vpcmpeqd ymm6, ymm6, [lane_bits]
    popcnt eax, eax
    vmovdqu ymm3, [r10 + rcx * 4 + 4]
    vpsubd ymm3, ymm3, [r10 + rcx * 4]
    vpabsd ymm3, ymm3
    vpand ymm3, ymm3, ymm6
    vpmaxud ymm3, ymm3, ymm0
    vpcmpeqd ymm6, ymm3, ymm0
    vpblendvb ymm4, ymm1, ymm4, ymm6
    vmovdqa ymm0, ymm3
    vpaddd ymm1, ymm1, ymm2
    add ecx, 8
    sub ebp, eax
    jz .searched
    cmp ecx, r14d
    jb .edges
.searched:
    vextracti128 xmm1, ymm0, 1
    vpmaxud xmm1, xmm1, xmm0
    vpshufd xmm2, xmm1, 0x4E
    vpmaxud xmm1, xmm1, xmm2
    vpshufd xmm2, xmm1, 0xB1
    vpmaxud xmm1, xmm1, xmm2
    vpbroadcastd ymm1, xmm1
    vpcmpeqd ymm1, ymm1, ymm0
    vpcmpeqd ymm2, ymm2, ymm2
    vpblendvb ymm4, ymm2, ymm4, ymm1
    vextracti128 xmm1, ymm4, 1
    vpminud xmm1, xmm1, xmm4
    vpshufd xmm2, xmm1, 0x4E
    vpminud xmm1, xmm1, xmm2
    vpshufd xmm2, xmm1, 0xB1
    vpminud xmm1, xmm1, xmm2
    vmovd esi, xmm1
