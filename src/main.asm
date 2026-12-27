section .text
global _start

_start:
    mov rbp, rsp
    MARK 0
    call check_cpu
    call parse_args
    call count_cpus
    call map_input
    call make_arena
    cmp dword [ntri], SMALL_MESH
    ja .large
    cmp dword [opt_threads], 0
    jne .large
    mov dword [small_mesh], 1
    mov dword [nthreads], 1
.large:
    MARK 1
    mov T, [arena]
    lea rsp, [T + STACK_TOP - 64]
    call worker
    call write_footer
    MARK 8
%ifdef STATS
    call print_stats
%endif
    xor edi, edi
    mov eax, SYS_exit_group
    syscall

spawn_children:
    mov ebx, [T + TC.tid]
    lea ebx, [rbx * 2 + 1]
    lea ebp, [rbx + 2]
.spawn:
    cmp ebx, [nthreads]
    jae .done
    mov r12, THREAD_BYTES
    imul r12, rbx
    add r12, [arena]
    lea rsi, [r12 + STACK_TOP - 64]
    mov edi, THREAD_FLAGS
    xor edx, edx
    xor r10d, r10d
    xor r8d, r8d
    mov eax, SYS_clone
    syscall
    test eax, eax
    jz .child
    js .no_thread
    inc ebx
    cmp ebx, ebp
    jb .spawn
.done:
    ret
.no_thread:
    FAIL "panasm: cannot start a thread"
.child:
    mov T, r12
    mov [T + TC.tid], ebx
    call worker
    xor edi, edi
    mov eax, SYS_exit
    syscall

worker:
    call thread_setup
    cmp dword [late_start], 0
    jne .helper
    call spawn_children
    MARK_MAIN 2
    call phase_bbox
    lea rax, [plan_layers]
    call barrier
    MARK_MAIN 3
    call phase_count
    lea rax, [plan_segments]
    call barrier
    MARK_MAIN 4
    call phase_cut
    xor eax, eax
    call barrier
    cmp dword [small_mesh], 0
    je .together
    call size_team
    mov dword [late_start], 1
.helper:
    call spawn_children
.together:
    MARK_MAIN 5
    call phase_contours
    lea rax, [open_output]
    call barrier
    MARK_MAIN 6
    call phase_paths
    xor eax, eax
    call barrier
    MARK_MAIN 7
    ret

barrier:
    mov ebx, [bar_gen]
    mov ecx, 1
    lock xadd [bar_cnt], ecx
    inc ecx
    cmp ecx, [nthreads]
    jne .wait
    test rax, rax
    jz .release
    call rax
.release:
    mov dword [bar_cnt], 0
    lock inc dword [bar_gen]
    lea rdi, [bar_gen]
    jmp wake_all
.wait:
    mov ecx, SPIN
.spin:
    cmp [bar_gen], ebx
    jne .done
    pause
    dec ecx
    jnz .spin
.sleep:
    cmp [bar_gen], ebx
    jne .done
    lea rdi, [bar_gen]
    mov edx, ebx
    call futex_wait
    jmp .sleep
.done:
    ret

futex_wait:
    mov esi, FUTEX_WAIT_PRIVATE
    xor r10d, r10d
    mov eax, SYS_futex
    syscall
    ret

wake_all:
    mov esi, FUTEX_WAKE_PRIVATE
    mov edx, 0x7FFFFFFF
    mov eax, SYS_futex
    syscall
    ret

thread_setup:
    mov rax, PERSIST_OFF
    add rax, T
    mov [T + TC.persist], rax
%macro BIND_SET 2
    lea rax, [T + %2_X]
    mov [T + TC.%1 + SET.x], rax
    lea rax, [T + %2_Y]
    mov [T + TC.%1 + SET.y], rax
    lea rax, [T + %2_CS]
    mov [T + TC.%1 + SET.cs], rax
    lea rax, [T + %2_CN]
    mov [T + TC.%1 + SET.cn], rax
%endmacro
    BIND_SET setA, A
    BIND_SET setE, E
    BIND_SET setN0, N0
    BIND_SET setN1, N1
    BIND_SET setRaw, RAW
    ret

check_cpu:
    mov eax, 7
    xor ecx, ecx
    cpuid
    not ebx
    not ecx
    test ebx, 1 << 3 | 1 << 5 | 1 << 8 | 1 << 16 | 1 << 17 | 1 << 21 | 1 << 30 | 1 << 31
    jnz .missing
    test ecx, 1 << 1 | 1 << 6
    jnz .missing
    xor ecx, ecx
    xgetbv
    not eax
    test al, 0xE6
    jnz .missing
    ret
.missing:
    FAIL "panasm: this CPU lacks AVX-512 F, DQ, BW, VL, IFMA, VBMI or VBMI2"

size_team:
    mov rax, [layer_first]
    mov ecx, [nlayers]
    mov rax, [rax + rcx * 8]
    lea rdx, [rcx * 8]
    lea rdx, [rdx * 8]
    add rax, rdx
    xor edx, edx
    mov ecx, 2048
    div rcx
    inc rax
    mov ecx, [ncpus]
    cmp rax, rcx
    cmova rax, rcx
    mov [nthreads], eax
    ret

count_cpus:
    mov eax, [opt_threads]
    test eax, eax
    jnz .store
    xor edi, edi
    mov esi, 1024
    lea rdx, [cpu_mask]
    mov eax, SYS_sched_getaffinity
    syscall
    lea rsi, [cpu_mask]
    xor eax, eax
    mov ecx, 128
.word:
    popcnt rdx, [rsi]
    add eax, edx
    add rsi, 8
    dec ecx
    jnz .word
    test eax, eax
    jnz .store
    inc eax
.store:
    mov ecx, MAX_THREADS
    cmp eax, ecx
    cmova eax, ecx
    mov [ncpus], eax
    mov [nthreads], eax
    ret

parse_args:
    cmp qword [rbp], 3
    jb .usage
    mov rax, [rbp + 16]
    mov [in_path], rax
    mov rax, [rbp + 24]
    mov [out_path], rax
    lea rbx, [rbp + 32]
.option:
    mov rsi, [rbx]
    test rsi, rsi
    jz .check
    mov rdi, [rbx + 8]
    test rdi, rdi
    jz .usage
    add rbx, 16
    lea r8, [option_table]
.match:
    mov rdx, [r8]
    test rdx, rdx
    jz .usage
    mov rcx, rsi
.char:
    mov al, [rcx]
    cmp al, [rdx]
    jne .next
    inc rcx
    inc rdx
    test al, al
    jnz .char
    call parse_number
    jc .usage
    vucomisd xmm0, [r8 + 16]
    jb .range
    vucomisd xmm0, [r8 + 24]
    ja .range
    mov rdx, [r8 + 8]
    vmovsd [rdx], xmm0
    jmp .option
.next:
    add r8, 32
    jmp .match
.check:
    vcvtsd2si eax, [arg_walls]
    mov [opt_walls], eax
    vcvtsd2si eax, [arg_top]
    mov [opt_top], eax
    vcvtsd2si eax, [arg_bottom]
    mov [opt_bottom], eax
    vcvtsd2si eax, [arg_threads]
    mov [opt_threads], eax
    ret
.range:
    FAIL "panasm: option value out of range"
.usage:
    FAIL "usage: panasm in.stl out.gcode [--layer-height 0.2] [--walls 2] [--infill 15] [--top 4] [--bottom 4] [--scale 1] [--bed 350] [--threads 0]"

parse_number:
    vxorpd xmm0, xmm0, xmm0
    vmovsd xmm1, [one]
    vmovsd xmm3, [ten_d]
    xor ecx, ecx
    xor r9d, r9d
.digit:
    movzx eax, byte [rdi]
    inc rdi
    test al, al
    jz .end
    cmp al, '.'
    je .dot
    sub al, '0'
    cmp al, 9
    ja .bad
    inc r9d
    vcvtsi2sd xmm2, xmm2, eax
    vfmadd213sd xmm0, xmm3, xmm2
    test ecx, ecx
    jz .digit
    vmulsd xmm1, xmm1, xmm3
    jmp .digit
.dot:
    test ecx, ecx
    jnz .bad
    inc ecx
    jmp .digit
.end:
    test r9d, r9d
    jz .bad
    vdivsd xmm0, xmm0, xmm1
    clc
    ret
.bad:
    stc
    ret

map_input:
    mov rdi, [in_path]
    xor esi, esi
    xor edx, edx
    mov eax, SYS_open
    syscall
    test eax, eax
    js .cannot
    mov ebx, eax
    mov edi, eax
    lea rsi, [stat_buf]
    mov eax, SYS_fstat
    syscall
    test eax, eax
    js .cannot
    mov rsi, [stat_buf + 48]
    cmp rsi, 84
    jl .bad
    xor edi, edi
    mov edx, 1
    mov r10d, 2
    mov r8d, ebx
    xor r9d, r9d
    mov eax, SYS_mmap
    syscall
    cmp rax, -4096
    jae .cannot
    mov ecx, [rax + 80]
    test ecx, ecx
    jle .bad
    imul rdx, rcx, 50
    add rdx, 84
    cmp rdx, [stat_buf + 48]
    ja .bad
    mov [ntri], ecx
    add rax, 96
    mov [tris], rax
    ret
.cannot:
    FAIL "panasm: cannot read the input file"
.bad:
    FAIL "panasm: the input is not a binary STL"

map_pages:
    xor edi, edi
    mov edx, 3
    mov r10d, 0x4022
    or r8, -1
    xor r9d, r9d
    mov eax, SYS_mmap
    syscall
    cmp rax, -4096
    jae .fail
    ret
.fail:
    FAIL "panasm: out of memory"

make_arena:
    mov eax, [nthreads]
    mov rsi, THREAD_BYTES
    imul rsi, rax
    add rsi, 1 << 21
    mov r12, rsi
    call map_pages
    mov rdi, rax
    mov rsi, r12
    mov r13, rax
    mov edx, MADV_NOHUGEPAGE
    mov eax, SYS_madvise
    syscall
    lea rax, [r13 + (1 << 21) - 1]
    and rax, -(1 << 21)
    mov [arena], rax
    ret

die:
    pop rsi
    xor edx, edx
.scan:
    inc edx
    cmp byte [rsi + rdx], 0
    jne .scan
    mov edi, 2
    mov eax, SYS_write
    syscall
    mov edi, 1
    mov eax, SYS_exit_group
    syscall
