%define ARC_LEAST 8
simplify:
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov r12d, [rsi + SET.nc]
    vmovsd xmm13, [T + TC.eps2]
    vxorpd xmm12, xmm12, xmm12
    vmulsd xmm14, xmm13, [sweep_grow]
    vmovsd [T + SCRATCH], xmm14
    mov edi, 16
    xor ebx, ebx
    xor r13d, r13d
.contour:
    cmp ebx, r12d
    jae .done
    mov ecx, [r10 + rbx * 4]
    mov ebp, [r11 + rbx * 4]
    inc ebx
    cmp ebp, 3
    jb .contour
    add ebp, ecx
    mov eax, [r8 + rcx * 4]
    mov [r8 + rdi * 4], eax
    vcvtsi2sd xmm0, xmm12, eax
    mov eax, [r9 + rcx * 4]
    mov [r9 + rdi * 4], eax
    vcvtsi2sd xmm1, xmm12, eax
    lea r14d, [rdi + 1]
    lea edx, [rcx + 1]
    mov [T + TC.streak], edx
    xor edx, edx
.next:
    inc ecx
    vcvtsi2sd xmm2, xmm12, dword [r8 + rcx * 4]
    vcvtsi2sd xmm3, xmm12, dword [r9 + rcx * 4]
.again:
    vsubsd xmm14, xmm2, xmm0
    vsubsd xmm15, xmm3, xmm1
    vmulsd xmm4, xmm14, xmm14
    vfmadd231sd xmm4, xmm15, xmm15
    test edx, edx
    jz .open
    vmulsd xmm7, xmm5, xmm15
    vmulsd xmm10, xmm6, xmm14
    vucomisd xmm7, xmm10
    jb .corner
    vmulsd xmm7, xmm8, xmm15
    vmulsd xmm10, xmm9, xmm14
    vucomisd xmm7, xmm10
    ja .corner
    vucomisd xmm4, xmm11
    jb .corner
.open:
    cmp ecx, ebp
    je .end
    mov eax, ecx
    vucomisd xmm4, xmm13
    jbe .next
    vmovapd xmm11, xmm4
%include "src-avx2/invlen.inc"
    vmulsd xmm7, xmm7, [T + TC.eps]
    vmulsd xmm10, xmm15, xmm7
    vmulsd xmm7, xmm14, xmm7
    test edx, edx
    jnz .narrow
    vaddsd xmm5, xmm14, xmm10
    vsubsd xmm6, xmm15, xmm7
    vsubsd xmm8, xmm14, xmm10
    vaddsd xmm9, xmm15, xmm7
    mov edx, 1
    jmp .next
.narrow:
    vaddsd xmm2, xmm14, xmm10
    vsubsd xmm3, xmm15, xmm7
    vsubsd xmm14, xmm14, xmm10
    vaddsd xmm15, xmm15, xmm7
    vmulsd xmm7, xmm3, xmm5
    vmulsd xmm10, xmm2, xmm6
    vcmpsd xmm7, xmm10, xmm7, 1
    vblendvpd xmm5, xmm5, xmm2, xmm7
    vblendvpd xmm6, xmm6, xmm3, xmm7
    vmulsd xmm7, xmm9, xmm14
    vmulsd xmm10, xmm8, xmm15
    vcmpsd xmm7, xmm10, xmm7, 1
    vblendvpd xmm8, xmm8, xmm14, xmm7
    vblendvpd xmm9, xmm9, xmm15, xmm7
    jmp .next
.corner:
    vcvtsi2sd xmm0, xmm12, dword [r8 + rax * 4]
    vcvtsi2sd xmm1, xmm12, dword [r9 + rax * 4]
    cmp r14d, eax
    je .in_place
    mov esi, [r8 + rax * 4]
    mov [r8 + r14 * 4], esi
    mov esi, [r9 + rax * 4]
    mov [r9 + r14 * 4], esi
.in_place:
    inc r14d
    xor edx, edx
    mov esi, [T + TC.streak]
    inc eax
    mov [T + TC.streak], eax
    sub esi, eax
    cmp esi, -ARC_LEAST
    jle .turning
    inc esi
    jnz .again
    cmp eax, ecx
    je .run
    jmp .again
.turning:
    push r10
    push r11
    lea ecx, [rax - 1]
.arc:
    mov esi, ecx
    vpbroadcastd xmm0, [r8 + rcx * 4]
    vpbroadcastd xmm1, [r9 + rcx * 4]
    inc ecx
    vcvtdq2pd ymm0, xmm0
    vcvtdq2pd ymm1, xmm1
    vcvtdq2pd ymm2, [r8 + rcx * 4]
    vcvtdq2pd ymm3, [r9 + rcx * 4]
    vsubpd ymm2, ymm2, ymm0
    vsubpd ymm3, ymm3, ymm1
    vbroadcastsd ymm4, xmm2
    vbroadcastsd ymm5, xmm3
    vbroadcastsd ymm6, [minus_inf_d]
    vbroadcastsd ymm7, [plus_inf_d]
    vxorpd xmm8, xmm8, xmm8
    mov r11d, 14
    jmp .arc_points
.arc_next:
    add ecx, 4
    mov r11d, 15
    vcvtdq2pd ymm2, [r8 + rcx * 4]
    vcvtdq2pd ymm3, [r9 + rcx * 4]
    vsubpd ymm2, ymm2, ymm0
    vsubpd ymm3, ymm3, ymm1
.arc_points:
    vmulpd ymm9, ymm2, ymm2
    vfmadd231pd ymm9, ymm3, ymm3
    vsqrtpd ymm10, ymm9
    vbroadcastsd ymm15, [T + TC.eps]
    vdivpd ymm10, ymm15, ymm10
    vmulpd ymm11, ymm4, ymm3
    vmulpd ymm12, ymm4, ymm2
    vfnmadd231pd ymm11, ymm5, ymm2
    vfmadd231pd ymm12, ymm5, ymm3
    vdivpd ymm11, ymm11, ymm12
    test r11d, 1
    jnz .arc_same
    vmulsd xmm15, xmm10, [wedge_slack]
    vmovsd [T + SCRATCH + 40], xmm15
.arc_same:
    vbroadcastsd ymm15, [one]
    vmovapd ymm13, ymm15
    vmovapd ymm14, ymm15
    vfmadd231pd ymm13, ymm10, ymm11
    vfnmadd231pd ymm14, ymm10, ymm11
    vsubpd ymm2, ymm11, ymm10
    vaddpd ymm3, ymm11, ymm10
    vdivpd ymm13, ymm2, ymm13
    vdivpd ymm14, ymm3, ymm14
    vpermpd ymm2, ymm13, 0x90
    vpermpd ymm3, ymm14, 0x90
    vblendpd ymm2, ymm2, [minus_inf_d], 1
    vblendpd ymm3, ymm3, [plus_inf_d], 1
    vpermpd ymm15, ymm2, 0x90
    vmaxpd ymm2, ymm2, ymm15
    vpermpd ymm15, ymm3, 0x90
    vminpd ymm3, ymm3, ymm15
    vpermpd ymm15, ymm2, 0x40
    vmaxpd ymm2, ymm2, ymm15
    vpermpd ymm15, ymm3, 0x40
    vminpd ymm3, ymm3, ymm15
    vmaxpd ymm13, ymm13, ymm2
    vminpd ymm14, ymm14, ymm3
    vmaxpd ymm2, ymm2, ymm6
    vminpd ymm3, ymm3, ymm7
    vpermpd ymm13, ymm13, 0xFF
    vpermpd ymm14, ymm14, 0xFF
    vmaxpd ymm6, ymm6, ymm13
    vminpd ymm7, ymm7, ymm14
    vsubpd ymm2, ymm11, ymm2
    vsubpd ymm3, ymm3, ymm11
    vminpd ymm2, ymm2, ymm3
    vpermpd ymm3, ymm9, 0x90
    vblendpd ymm3, ymm3, ymm8, 1
    vpermpd ymm8, ymm9, 0xFF
    vsubpd ymm3, ymm9, ymm3
    vbroadcastsd ymm15, [abs_mask]
    vandpd ymm11, ymm11, ymm15
    vbroadcastsd ymm15, [one]
    vsubpd ymm11, ymm15, ymm11
    vorpd ymm3, ymm3, ymm12
    vorpd ymm3, ymm3, ymm11
    vbroadcastsd ymm15, [T + SCRATCH + 40]
    vaddpd ymm13, ymm2, ymm15
    vsubpd ymm2, ymm2, ymm15
    vbroadcastsd ymm15, [arc_reach]
    vsubpd ymm10, ymm15, ymm10
    vorpd ymm13, ymm13, ymm3
    vorpd ymm2, ymm2, ymm3
    vorpd ymm2, ymm2, ymm10
    vmovmskpd edx, ymm13
    vmovmskpd eax, ymm2
    or eax, 16
    tzcnt eax, eax
    mov r10d, ebp
    sub r10d, ecx
    cmp eax, r10d
    ja .arc_end
    cmp eax, 4
    je .arc_next
    and edx, r11d
    bt edx, eax
    jnc .unsure
    lea eax, [rcx + rax - 1]
    mov ecx, eax
    sub ecx, esi
    mov esi, [r8 + rax * 4]
    mov [r8 + r14 * 4], esi
    mov esi, [r9 + rax * 4]
    mov [r9 + r14 * 4], esi
    inc r14d
    mov esi, eax
    cmp ecx, ARC_LEAST
    mov ecx, eax
    jae .arc
    jmp .unsure
.arc_end:
    pop r11
    pop r10
    vxorpd xmm12, xmm12, xmm12
    vmovsd xmm13, [T + TC.eps2]
    vcvtsi2sd xmm2, xmm12, dword [r8 + rbp * 4]
    vcvtsi2sd xmm3, xmm12, dword [r9 + rbp * 4]
    vsubsd xmm2, xmm2, xmm0
    vsubsd xmm3, xmm3, xmm1
    vmulsd xmm4, xmm2, xmm2
    vfmadd231sd xmm4, xmm3, xmm3
    jmp .end
.unsure:
    pop r11
    pop r10
    mov ecx, esi
    lea eax, [rsi + 1]
    mov [T + TC.streak], eax
    vxorpd xmm12, xmm12, xmm12
    vmovsd xmm13, [T + TC.eps2]
    vcvtsi2sd xmm0, xmm12, dword [r8 + rcx * 4]
    vcvtsi2sd xmm1, xmm12, dword [r9 + rcx * 4]
    xor edx, edx
    jmp .next
.run:
    mov eax, ebp
    sub eax, ecx
    jle .run_none
    mov esi, 4
    cmp eax, esi
    cmova eax, esi
    vmovdqu xmm0, [r8 + rcx * 4 - 4]
    vmovdqu xmm1, [r9 + rcx * 4 - 4]
    vmovdqu xmm2, [r8 + rcx * 4]
    vmovdqu xmm3, [r9 + rcx * 4]
    vmovdqu xmm4, [r8 + rcx * 4 + 4]
    vmovdqu xmm5, [r9 + rcx * 4 + 4]
    vpsubd xmm2, xmm2, xmm0
    vpsubd xmm3, xmm3, xmm1
    vpsubd xmm4, xmm4, xmm0
    vpsubd xmm5, xmm5, xmm1
    vcvtdq2pd ymm2, xmm2
    vcvtdq2pd ymm3, xmm3
    vcvtdq2pd ymm4, xmm4
    vcvtdq2pd ymm5, xmm5
    vmulpd ymm6, ymm2, ymm2
    vfmadd231pd ymm6, ymm3, ymm3
    vmulpd ymm7, ymm4, ymm4
    vfmadd231pd ymm7, ymm5, ymm5
    vmulpd ymm8, ymm2, ymm4
    vfmadd231pd ymm8, ymm3, ymm5
    vmulpd ymm9, ymm2, ymm5
    vfnmadd231pd ymm9, ymm3, ymm4
    vmulpd ymm9, ymm9, ymm9
    vmulpd ymm9, ymm9, ymm6
    vmulpd ymm10, ymm8, ymm8
    vbroadcastsd ymm11, [T + SCRATCH]
    vmulpd ymm10, ymm10, ymm11
    vcmppd ymm9, ymm9, ymm10, 14
    vcmppd ymm10, ymm7, ymm6, 1
    vorpd ymm9, ymm9, ymm10
    vcmppd ymm10, ymm8, ymm12, 1
    vorpd ymm9, ymm9, ymm10
    vbroadcastsd ymm11, xmm13
    vcmppd ymm10, ymm6, ymm11, 14
    vandpd ymm9, ymm9, ymm10
    vmovmskpd esi, ymm9
    not esi
    bts esi, eax
    tzcnt esi, esi
    jz .run_none
    cmp esi, 4
    je .run_copy4
    mov edx, esi
    cmp r14d, ecx
    jne .run_copy1
    add ecx, edx
    add r14d, edx
    xor edx, edx
    mov [T + TC.streak], ecx
    jmp .run_none
.run_copy1:
    mov eax, [r8 + rcx * 4]
    mov [r8 + r14 * 4], eax
    mov eax, [r9 + rcx * 4]
    mov [r9 + r14 * 4], eax
    inc ecx
    inc r14d
    dec edx
    jnz .run_copy1
    mov [T + TC.streak], ecx
    jmp .run_none
.run_copy4:
    cmp r14d, ecx
    je .run_placed
    vmovdqu xmm0, [r8 + rcx * 4]
    vmovdqu xmm1, [r9 + rcx * 4]
    vmovdqu [r8 + r14 * 4], xmm0
    vmovdqu [r9 + r14 * 4], xmm1
.run_placed:
    add ecx, 4
    add r14d, 4
    mov [T + TC.streak], ecx
    jmp .run
.run_none:
    vcvtsi2sd xmm0, xmm12, dword [r8 + rcx * 4 - 4]
    vcvtsi2sd xmm1, xmm12, dword [r9 + rcx * 4 - 4]
    dec ecx
    jmp .next
.end:
    mov ecx, r14d
    sub ecx, edi
    vucomisd xmm4, xmm13
    ja .count
    dec ecx
.count:
    cmp ecx, 3
    jb .contour
    lea edx, [rdi + rcx]
    mov esi, [r8 + rdi * 4]
    mov [r8 + rdx * 4], esi
    mov esi, [r8 + rdx * 4 - 4]
    mov [r8 + rdi * 4 - 4], esi
    mov esi, [r9 + rdi * 4]
    mov [r9 + rdx * 4], esi
    mov esi, [r9 + rdx * 4 - 4]
    mov [r9 + rdi * 4 - 4], esi
%include "src-avx2/area.inc"
    jb .contour
    mov [r10 + r13 * 4], edi
    mov [r11 + r13 * 4], ecx
    inc r13d
    lea edi, [rdx + 17]
    and edi, -16
    jmp .contour
.done:
    mov rsi, r10
    mov eax, r13d
    mov ecx, edi
    ret
