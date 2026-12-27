%define SLOT_TAG 0x7FF80000
%define SLOT_INDEX 0x7FFFF
close_contour:
    lea edx, [rax + rcx]
    mov r8, [rdi + SET.x]
    mov r9d, [r8 + rax * 4]
    mov [r8 + rdx * 4], r9d
    mov r9d, [r8 + rdx * 4 - 4]
    mov [r8 + rax * 4 - 4], r9d
    mov r8, [rdi + SET.y]
    mov r9d, [r8 + rax * 4]
    mov [r8 + rdx * 4], r9d
    mov r9d, [r8 + rdx * 4 - 4]
    mov [r8 + rax * 4 - 4], r9d
    mov r9d, [rdi + SET.nc]
    mov r8, [rdi + SET.cs]
    mov [r8 + r9 * 4], eax
    mov r8, [rdi + SET.cn]
    mov [r8 + r9 * 4], ecx
    inc r9d
    mov [rdi + SET.nc], r9d
    lea eax, [rdx + 17]
    and eax, -16
    mov [rdi + SET.ns], eax
    cmp eax, SLOTS - 65536
    ja too_complex
    ret

too_complex:
    FAIL "panasm: a layer has too many corners"

chain_layer:
    mov eax, [T + TC.layer]
    mov r8, [layer_first]
    mov rcx, [r8 + rax * 8 + 8]
    sub rcx, [r8 + rax * 8]
    mov dword [T + TC.setA + SET.nc], 0
    mov dword [T + TC.setA + SET.ns], 16
    test ecx, ecx
    jnz .some
    ret
.some:
    cmp ecx, SLOTS / 4
    ja too_complex
    call cut_layer
    mov r12d, ecx
    mov eax, ecx
    shr eax, 2
    or eax, 63
    bsr ecx, eax
    inc ecx
    lea rsi, [T + SEGS]
    mov r14d, 64
    sub r14d, ecx
    mov r13d, 1
    shl r13d, cl
    lea r8, [T + TABLE]
    mov rdi, r8
    mov ecx, r13d
    shr ecx, 1
    ZERO64
.clear_table:
    CLEAR64 rdi
    add rdi, 64
    dec ecx
    jnz .clear_table
    lea r9, [T + PRED]
    mov rdi, r9
    lea ecx, [r12 + 63]
    shr ecx, 6
.clear_pred:
    CLEAR64 rdi
    add rdi, 64
    dec ecx
    jnz .clear_pred
    dec r13d
    mov rbx, 0x9E3779B97F4A7C15
    mov rdi, rsi
    xor ecx, ecx
.insert:
    mov rax, [rdi]
    cmp rax, [rdi + 8]
    je .insert_next
    imul rax, rbx
    shrx rdx, rax, r14
    shr rax, 14
    and eax, SLOT_TAG
    lea eax, [rax + rcx - 0x80000000]
.insert_bucket:
    mov ebp, edx
    shl rbp, 5
    vmovdqa ymm0, [r8 + rbp]
    vmovmskps r11d, ymm0
    popcnt r11d, r11d
    cmp r11d, 8
    je .insert_full
    lea rbp, [rbp + r11 * 4]
    mov [r8 + rbp], eax
.insert_next:
    add rdi, 16
    inc ecx
    cmp ecx, r12d
    jb .insert
    jmp .inserted
.insert_full:
    inc edx
    and edx, r13d
    jmp .insert_bucket
.inserted:
    mov r12, rdi
    lea r10, [T + SUCC]
    mov rdi, rsi
    xor ebp, ebp
    vpbroadcastd ymm2, [slot_key]
    vpxor xmm3, xmm3, xmm3
.link:
    mov r11, [rdi + 8]
    mov eax, -2
    cmp r11, [rdi]
    je .link_store
    mov rax, r11
    imul rax, rbx
    shrx r15, rax, r14
    shr rax, 14
    and eax, SLOT_TAG
    or eax, 0x80000000
    vmovd xmm1, eax
    vpbroadcastd ymm1, xmm1
.link_bucket:
    shl r15, 5
    vpand ymm0, ymm2, [r8 + r15]
    vpcmpeqd ymm0, ymm0, ymm1
    vmovmskps eax, ymm0
    test eax, eax
    jz .link_absent
.link_try:
    tzcnt ecx, eax
    lea rcx, [r15 + rcx * 4]
    mov edx, [r8 + rcx]
    and edx, SLOT_INDEX
    shl rdx, 4
    cmp [rsi + rdx], r11
    jne .link_other
    mov dword [r8 + rcx], 1
    shr edx, 4
    mov byte [r9 + rdx], 1
    lea eax, [rdx + 1]
.link_store:
    mov [rdi + 8], eax
.link_store_zero:
    mov [r10], eax
    add r10, 4
    add rdi, 16
    cmp rdi, r12
    jb .link
    jmp .linked
.link_other:
    blsr eax, eax
    jnz .link_try
.link_absent:
    vpcmpeqd ymm0, ymm3, [r8 + r15]
    vmovmskps eax, ymm0
    test eax, eax
    jnz .link_none
    shr r15, 5
    inc r15d
    and r15d, r13d
    jmp .link_bucket
.link_none:
    inc ebp
    xor eax, eax
    jmp .link_store_zero
.linked:
    sub r12, rsi
    shr r12, 4
    lea T, [r8 - TABLE]

    mov dword [T + TC.nopen], 0
    mov dword [T + TC.nopenpt], 0
    test ebp, ebp
    jz .closed_fast
    lock inc dword [repairs]
    call collect_open
.closed:
    xor ebx, ebx
    mov r13, [T + TC.setA + SET.x]
    mov r14, [T + TC.setA + SET.y]
    lea r10, [T + SUCC]
.loop:
    mov eax, [r10 + rbx * 4]
    test eax, eax
    jle .loop_next
    mov ebp, [T + TC.setA + SET.ns]
    lea ecx, [rbp + r12]
    cmp ecx, SLOTS - 65536
    ja too_complex
    mov ecx, ebp
    mov eax, ebx
.point:
    mov edx, [r10 + rax * 4]
    cmp edx, -2
    je .loop_end
    mov dword [r10 + rax * 4], -2
    shl rax, 4
    mov r8d, [rsi + rax]
    mov r9d, [rsi + rax + 4]
    mov [r13 + rcx * 4], r8d
    mov [r14 + rcx * 4], r9d
    inc ecx
    lea eax, [rdx - 1]
    jmp .point
.loop_end:
    sub ecx, ebp
    cmp ecx, 3
    jb .loop_next
    mov eax, ebp
    lea rdi, [T + TC.setA]
    call close_contour
.loop_next:
    inc ebx
    cmp ebx, r12d
    jb .loop
    cmp dword [T + TC.nopen], 0
    jne join_open
    ret
.closed_fast:
    xor ebx, ebx
    mov r13, [T + TC.setA + SET.x]
    mov r14, [T + TC.setA + SET.y]
.floop:
    mov rax, rbx
    shl rax, 4
    mov edx, [rsi + rax + 8]
    test edx, edx
    jle .floop_next
    mov ebp, [T + TC.setA + SET.ns]
    lea ecx, [rbp + r12]
    cmp ecx, SLOTS - 65536
    ja too_complex
    mov ecx, ebp
.fpoint:
    mov dword [rsi + rax + 8], -2
    mov r8d, [rsi + rax]
    mov r9d, [rsi + rax + 4]
    mov [r13 + rcx * 4], r8d
    mov [r14 + rcx * 4], r9d
    inc ecx
    lea eax, [rdx - 1]
    shl rax, 4
    mov edx, [rsi + rax + 8]
    cmp edx, -2
    jne .fpoint
    sub ecx, ebp
    cmp ecx, 3
    jb .floop_next
    mov eax, ebp
    lea rdi, [T + TC.setA]
    call close_contour
.floop_next:
    inc ebx
    cmp ebx, r12d
    jb .floop
    ret

collect_open:
    lea r9, [T + PRED]
    lea r10, [T + SUCC]
    xor ebx, ebx
    xor edi, edi
    xor ebp, ebp
.head:
    cmp byte [r9 + rbx], 0
    jne .next
    cmp dword [r10 + rbx * 4], -2
    je .next
    lea rax, [T + OPEN_S]
    mov [rax + rdi * 4], ebp
    mov eax, ebx
    mov r14d, ebp
.point:
    mov edx, [r10 + rax * 4]
    mov dword [r10 + rax * 4], -2
    shl rax, 4
    mov r8, [rsi + rax]
    mov r11, [rsi + rax + 8]
    lea rcx, [T + OPEN_X]
    mov [rcx + rbp * 4], r8d
    shr r8, 32
    lea rcx, [T + OPEN_Y]
    mov [rcx + rbp * 4], r8d
    inc ebp
    lea eax, [rdx - 1]
    test edx, edx
    jg .point
    lea rcx, [T + OPEN_X]
    mov [rcx + rbp * 4], r11d
    shr r11, 32
    lea rcx, [T + OPEN_Y]
    mov [rcx + rbp * 4], r11d
    inc ebp
    mov eax, ebp
    sub eax, r14d
    lea rcx, [T + OPEN_C]
    mov [rcx + rdi * 4], eax
    inc edi
.next:
    inc ebx
    cmp ebx, r12d
    jb .head
    mov [T + TC.nopen], edi
    mov [T + TC.nopenpt], ebp
    ret

chain_length:
    push r8
    push r9
    mov r8, [T + TC.setA + SET.x]
    mov r9, [T + TC.setA + SET.y]
    vxorpd xmm5, xmm5, xmm5
    mov eax, ebp
    LOADPT xmm6, r8, r9, rax
.step:
    inc eax
    cmp eax, edi
    jae .done
    LOADPT xmm7, r8, r9, rax
    vsubpd xmm6, xmm7, xmm6
    vmulpd xmm6, xmm6, xmm6
    vhaddpd xmm6, xmm6, xmm6
    vsqrtsd xmm6, xmm6, xmm6
    vaddsd xmm5, xmm5, xmm6
    vmovapd xmm6, xmm7
    jmp .step
.done:
    pop r9
    pop r8
    ret

join_open:
    lea r8, [T + OPEN_S]
    lea r9, [T + OPEN_C]
    lea r10, [T + OPEN_X]
    lea r11, [T + OPEN_Y]
    xor ebx, ebx
.chain:
    cmp dword [r9 + rbx * 4], 0
    je .next
    mov ebp, [T + TC.setA + SET.ns]
    mov eax, [T + TC.nopenpt]
    add eax, ebp
    cmp eax, SLOTS - 65536
    ja too_complex
    mov edi, ebp
    mov eax, [r8 + rbx * 4]
    LOADPT xmm1, r10, r11, rax
    mov ecx, ebx
    xor r13d, r13d
.append:
    mov esi, [r8 + rcx * 4]
    mov edx, [r9 + rcx * 4]
    mov dword [r9 + rcx * 4], 0
    mov r14d, 1
    test r13d, r13d
    jz .copy
    lea esi, [rsi + rdx - 1]
    neg r14d
.copy:
    mov eax, [r10 + rsi * 4]
    mov r12, [T + TC.setA + SET.x]
    mov [r12 + rdi * 4], eax
    mov eax, [r11 + rsi * 4]
    mov r12, [T + TC.setA + SET.y]
    mov [r12 + rdi * 4], eax
    add esi, r14d
    inc edi
    dec edx
    jnz .copy
    sub esi, r14d
    LOADPT xmm2, r10, r11, rsi
    vsubpd xmm3, xmm1, xmm2
    vmulpd xmm3, xmm3, xmm3
    vhaddpd xmm3, xmm3, xmm3
    mov ecx, -1
    lea edx, [rbx + 1]
.search:
    cmp edx, [T + TC.nopen]
    jae .found
    cmp dword [r9 + rdx * 4], 0
    je .search_next
    mov eax, [r8 + rdx * 4]
    xor r14d, r14d
.test_end:
    LOADPT xmm4, r10, r11, rax
    vsubpd xmm4, xmm4, xmm2
    vmulpd xmm4, xmm4, xmm4
    vhaddpd xmm4, xmm4, xmm4
    vucomisd xmm4, xmm3
    jae .other_end
    vmovapd xmm3, xmm4
    mov ecx, edx
    mov r13d, r14d
.other_end:
    test r14d, r14d
    jnz .search_next
    inc r14d
    add eax, [r9 + rdx * 4]
    dec eax
    jmp .test_end
.search_next:
    inc edx
    jmp .search
.found:
    vucomisd xmm3, [gap_limit2]
    jbe .near
    call chain_length
    vmulsd xmm5, xmm5, xmm5
    vucomisd xmm3, xmm5
    ja .lost
.near:
    test ecx, ecx
    jns .append
.close:
    mov ecx, edi
    sub ecx, ebp
    cmp ecx, 3
    jb .lost
    mov eax, ebp
    lea rdi, [T + TC.setA]
    push r8
    push r9
    call close_contour
    pop r9
    pop r8
    jmp .next
.lost:
    lock inc dword [lost_chains]
.next:
    inc ebx
    cmp ebx, [T + TC.nopen]
    jb .chain
    ret
