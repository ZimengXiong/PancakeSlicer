    vpxor ymm3, ymm3, ymm3
.check:
    vmovdqu ymm0, [r12 + rcx]
    vmovdqu ymm1, [rsi + rcx]
    lea rax, [r12 + rcx]
    vpand ymm1, ymm1, [rax + r14]
    vpand ymm1, ymm1, [rax + r14 * 2]
    vpandn ymm1, ymm1, ymm0
    vptest ymm1, ymm1
    jnz .done
    vpsllq ymm5, ymm0, 1
    vmovdqu ymm7, [rax - 8]
    vpsrlq ymm7, ymm7, 63
    vpor ymm5, ymm5, ymm7
    vpsrlq ymm6, ymm0, 1
    vmovdqu ymm7, [rax + 8]
    vpsllq ymm7, ymm7, 63
    vpor ymm6, ymm6, ymm7
    vpor ymm5, ymm5, ymm6
    vpandn ymm5, ymm5, ymm0
    vptest ymm5, ymm5
    jnz .done
    vmovdqu ymm2, [rax + r13]
    sub rax, r13
    vpor ymm2, ymm2, [rax]
    vpandn ymm2, ymm2, ymm0
    vptest ymm2, ymm2
    jnz .done
    vpor ymm3, ymm3, ymm0
    add rcx, 32
    cmp rcx, r14
    jb .check
    vptest ymm3, ymm3
    jz .done
