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
    mov rsi, [r8 + rax * 8]
    mov rcx, [r8 + rax * 8 + 8]
    sub rcx, rsi
    shl rsi, 4
    add rsi, [segments]
    mov [T + TC.seg], rsi
    mov [T + TC.nseg], ecx
    mov dword [T + TC.setA + SET.nc], 0
    mov dword [T + TC.setA + SET.ns], 16
    test ecx, ecx
    jnz .some
    ret
.some:
    cmp ecx, SLOTS / 4
    ja too_complex
    mov r12d, ecx
    lea eax, [rcx * 2 + 15]
    bsr eax, eax
    inc eax
    mov r14d, 64
    sub r14d, eax
    mov ecx, eax
    mov r13d, 1
    shl r13d, cl
    lea r8, [T + TABLE]
    mov rdi, r8
    mov ecx, r13d
    shr ecx, 4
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
    shrx rax, rax, r14
.insert_probe:
    cmp dword [r8 + rax * 4], 0
    je .insert_put
    inc eax
    and eax, r13d
    jmp .insert_probe
.insert_put:
    lea edx, [rcx + 1]
    mov [r8 + rax * 4], edx
.insert_next:
    add rdi, 16
    inc ecx
    cmp ecx, r12d
    jb .insert

    lea r10, [T + SUCC]
    mov rdi, rsi
    xor ecx, ecx
    xor ebp, ebp
.link:
    mov r11, [rdi + 8]
    mov eax, -2
    cmp r11, [rdi]
    je .link_store
    mov rdx, r11
    imul rdx, rbx
    shrx rdx, rdx, r14
.link_probe:
    mov eax, [r8 + rdx * 4]
    test eax, eax
    jz .link_none
    js .link_step
    lea r15, [rax - 1]
    shl r15, 4
    cmp [rsi + r15], r11
    je .link_hit
.link_step:
    inc edx
    and edx, r13d
    jmp .link_probe
.link_hit:
    mov dword [r8 + rdx * 4], -1
    mov byte [r9 + rax - 1], 1
    jmp .link_store
.link_none:
    inc ebp
.link_store:
    mov [r10 + rcx * 4], eax
    add rdi, 16
    inc ecx
    cmp ecx, r12d
    jb .link
    lea T, [r8 - TABLE]

    mov dword [T + TC.nopen], 0
    mov dword [T + TC.nopenpt], 0
    test ebp, ebp
    jz .closed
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
