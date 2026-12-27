    mov eax, 1
    cpuid
    not ecx
    test ecx, 1 << 12 | 1 << 23 | 1 << 27 | 1 << 28
    jnz .missing
    xor ecx, ecx
    xgetbv
    not eax
    test al, 6
    jnz .missing
    mov eax, 7
    xor ecx, ecx
    cpuid
    not ebx
    test ebx, 1 << 3 | 1 << 5 | 1 << 8
    jnz .missing
    ret
.missing:
    FAIL "panasm: AVX2, FMA, POPCNT and BMI1/2 required"
