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
    call plan_chunks
    cmp dword [ntri], SMALL_MESH
    ja .large
    cmp dword [opt_threads], 0
    je .small
    cmp dword [nthreads], 1
    je .large
    cmp dword [ntri], 4096
    ja .large
.small:
    mov dword [small_mesh], 1
    mov dword [nthreads], 1
.large:
    MARK 1
    mov T, [arena]
    lea rsp, [T + STACK_TOP - 64]
    call worker
    mov eax, [lost_chains]
    or eax, [stat_broken]
    lea rsi, [lost_msg]
    mov edx, lost_msg_len
    jnz .warn
    cmp dword [repairs], 0
    je .footer
    lea rsi, [repair_msg]
    mov edx, repair_msg_len
.warn:
    mov edi, 2
    mov eax, SYS_write
    syscall
.footer:
    cmp dword [floating], 0
    je .finish
    mov edi, 2
    lea rsi, [float_msg]
    mov edx, float_msg_len
    mov eax, SYS_write
    syscall
.finish:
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
    cmp dword [ntri], SPAN_ROOM
    ja .roomy
    lea rax, [T + SEGS]
    mov [T + TC.overflow], rax
.roomy:
    call phase_bbox
    lea rax, [plan_layers]
    call barrier
    MARK_MAIN 3
    call phase_count
    lea rax, [plan_segments]
    call barrier
    MARK_MAIN 4
    call warm_crossed
    call phase_cut
    lea rax, [map_buffers]
    call barrier
    cmp dword [small_mesh], 0
    je .together
    cmp dword [opt_threads], 0
    jne .explicit
    call size_team
    jmp .spawn
.explicit:
    mov eax, [ncpus]
    mov [nthreads], eax
.spawn:
    mov dword [late_start], 1
.helper:
    call spawn_children
.together:
    MARK_MAIN 5
    cmp dword [supports], 0
    jne .supported
    call pipeline
    jmp .finish
.supported:
    call phase_contours
    lea rax, [plan_columns]
    call barrier
    call release_mesh
    call phase_columns
    xor eax, eax
    call barrier
    call phase_ribs
    xor eax, eax
    call barrier
    MARK_MAIN 6
    call phase_paths
.finish:
    cmp dword [late_start], 0
    jne .fin_bar
    cmp dword [nthreads], 1
    jbe .fin_bar
    mov eax, [nlayers]
    mov rcx, [layer_first]
    cmp qword [rcx + rax * 8], 500000
    jb .fin_bar
    cmp qword [rcx + rax * 8], 1500000
    jb .own
    call release_done
.own:
    lea rdi, [T + STACK_TOP + 4096]
    and rdi, -4096
    mov rsi, PERSIST_OFF
    add rsi, T
    sub rsi, rdi
    call drop_pages
.fin_bar:
    lea rax, [write_footer]
    call barrier
    MARK_MAIN 7
    cmp dword [late_start], 0
    jne .fin_done
    cmp dword [nthreads], 1
    jbe .fin_done
    mov eax, [nlayers]
    mov rcx, [layer_first]
    cmp qword [rcx + rax * 8], 1500000
    jb .fin_done
    call release_shared
    xor eax, eax
    call barrier
.fin_done:
    ret

release_mesh:
    mov eax, [nlayers]
    mov rcx, [layer_first]
    cmp qword [rcx + rax * 8], 500000
    jb release_done.done
release_done:
.claim:
    mov edx, 1
    lock xadd [next_release], edx
    shl rdx, RELEASE_SHIFT
    mov rdi, [tris]
    mov ecx, [ntri]
    imul rcx, rcx, 50
    call .piece
    mov rdi, [crossed]
    mov eax, [nlayers]
    mov rcx, [layer_first]
    mov rcx, [rcx + rax * 8]
    shl rcx, 2
    call .piece
.done:
    ret
.piece:
    lea rsi, [rdi + rcx]
    add rdi, 4095
    and rdi, -4096
    and rsi, -4096
    sub rsi, rdi
    jbe .skip
    cmp rdx, rsi
    jae .past
    add rdi, rdx
    sub rsi, rdx
    mov eax, 1 << RELEASE_SHIFT
    cmp rsi, rax
    cmova rsi, rax
    call drop_pages
    pop rax
    jmp .claim
.past:
    add rsi, (1 << RELEASE_SHIFT) - 1
    and rsi, -(1 << RELEASE_SHIFT)
    sub rdx, rsi
.skip:
    ret

release_shared:
    mov rdi, PERSIST_OFF
    add rdi, T
    mov rsi, [T + TC.overflow]
    sub rsi, rdi
    add rsi, 4095
    and rsi, -4096
    jz .kept
    call drop_pages
.kept:
    mov rdi, [model_grid]
    mov esi, [top_raster]
    inc esi
    imul rsi, [raster_size]
    call drop_slice
    mov rdi, [keep]
    mov esi, KEEP_DROP
    call drop_slice
    mov ebx, [T + TC.tid]
.chunk:
    cmp ebx, [top_chunk]
    ja .done
    mov edi, ebx
    imul rdi, rdi, OUT_BYTES
    add rdi, [out_buffers]
    mov esi, OUT_BYTES
    call drop_pages
    add ebx, [nthreads]
    jmp .chunk
.done:
    ret

drop_slice:
    add rdi, 4095
    and rdi, -4096
    mov rax, rsi
    xor edx, edx
    mov ecx, [nthreads]
    shl rcx, 12
    div rcx
    inc rax
    shl rax, 12
    mov ecx, [T + TC.tid]
    imul rcx, rax
    cmp rcx, rsi
    jae .done
    sub rsi, rcx
    cmp rsi, rax
    cmova rsi, rax
    add rdi, rcx
    and rsi, -4096
    jnz drop_pages
.done:
    ret

drop_pages:
    mov edx, MADV_DONTNEED
    mov eax, SYS_madvise
    syscall
    ret

pipeline:
    mov eax, [next_path]
    mov edx, [frontier]
    mov ebx, [nlayers]
    cmp eax, ebx
    jae .done
    mov ecx, [next_contour]
    cmp ecx, ebx
    jae .path
    sub ecx, eax
    sub ecx, [reach_up]
    cmp ecx, [contour_lead]
    jle .contour
.path:
    mov ecx, [reach_up]
    lea ecx, [rax + rcx + 1]
    cmp ecx, ebx
    cmova ecx, ebx
    cmp edx, ecx
    jb .pending
    lea ecx, [rax + 1]
    lock cmpxchg [next_path], ecx
    jne pipeline
    mov [T + TC.layer], eax
    call path_task
    jmp pipeline
.pending:
    add ecx, [contour_limit]
    cmp [next_contour], ecx
    jae .wait
.contour:
    cmp [next_contour], ebx
    jae .wait
    mov eax, 1
    lock xadd [next_contour], eax
    cmp eax, ebx
    jae .wait
    mov [T + TC.layer], eax
    call contour_layer
    call finish_contour
    jmp pipeline
.wait:
    TRACE 0
    mov ebx, edx
    mov ecx, SPIN
.spin:
    cmp [frontier], ebx
    jne pipeline
    pause
    dec ecx
    jnz .spin
    lock inc dword [frontier_waiters]
    lea rdi, [frontier]
    mov edx, ebx
    call futex_wait
    lock dec dword [frontier_waiters]
    jmp pipeline
.done:
    TRACE 0
    ret

publish_layer:
    mov eax, [T + TC.layer]
    lea rsi, [layer_ready]
    mov ecx, 1
    xchg [rsi + rax], cl
.advance:
    mov eax, [frontier]
    cmp eax, [nlayers]
    jae .advanced
    cmp byte [rsi + rax], 0
    je .advanced
    lea ecx, [rax + 1]
    lock cmpxchg [frontier], ecx
    jmp .advance
.advanced:
    cmp dword [frontier_waiters], 0
    je .quiet
    lea rdi, [frontier]
    jmp wake_all
.quiet:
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
    mov [T + TC.overflow], rax
    mov dword [T + TC.block], -1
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
%ifdef AVX2
%include "src-avx2/cpu.inc"
%else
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
%endif

size_team:
    mov rax, [layer_first]
    mov ecx, [nlayers]
    mov rax, [rax + rcx * 8]
    lea rdx, [rcx * 8]
    lea rdx, [rdx * 8]
    add rax, rdx
    xor edx, edx
    mov ecx, 4096
    div rcx
    inc rax
    mov ecx, [ncpus]
    cmp ecx, 8
    jbe .cap
    mov ecx, 8
.cap:
    cmp rax, rcx
    cmova rax, rcx
    mov [nthreads], eax
    mov [contour_lead], eax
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
    jnz .counted
    inc eax
.counted:
    cmp eax, 8
    jbe .store
    call count_shared
.store:
    mov ecx, MAX_THREADS
    cmp eax, ecx
    cmova eax, ecx
    mov [ncpus], eax
    mov [nthreads], eax
    ret

count_shared:
    mov ebx, eax
    lea rdi, [siblings_path]
    xor esi, esi
    xor edx, edx
    mov eax, SYS_open
    syscall
    test eax, eax
    js .done
    mov edi, eax
    lea rsi, [stat_text]
    mov edx, 32
    mov eax, SYS_read
    syscall
    cmp eax, 3
    jl .done
    mov byte [rsi + rax], 0
    xor ecx, ecx
    xor r8d, r8d
.digit:
    movzx eax, byte [rsi]
    inc rsi
    sub eax, '0'
    cmp eax, 9
    ja .number
    imul ecx, ecx, 10
    add ecx, eax
    jmp .digit
.number:
    cmp eax, ',' - '0'
    je .second
    cmp eax, '-' - '0'
    jne .last
.second:
    test r8d, r8d
    jnz .last
    lea r8d, [rcx + 1]
    xor ecx, ecx
    jmp .digit
.last:
    test r8d, r8d
    jz .done
    inc ecx
    sub ecx, r8d
    jle .done
    mov r8d, ecx
    lea rsi, [cpu_mask]
    mov ecx, r8d
    mov r9d, ebx
.cpu:
    bt [rsi], ecx
    jnc .next
    mov r10d, ecx
    sub r10d, r8d
    bt [rsi], r10d
    jnc .next
    mov eax, ecx
    xor edx, edx
    div r8d
    and eax, 1
    sub r9d, eax
.next:
    inc ecx
    cmp ecx, 8192
    jb .cpu
    mov eax, 8
    cmp r9d, eax
    cmovb r9d, eax
    cmp r9d, ebx
    cmovb ebx, r9d
.done:
    mov eax, ebx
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
    add rbx, 8
    lea r8, [option_table]
.match:
    mov edx, [r8]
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
    mov edx, [r8 + 4]
    lea rax, [supports]
    cmp rdx, rax
    jne .value
    mov dword [supports], 1
    jmp .option
.value:
    mov rdi, [rbx]
    test rdi, rdi
    jz .usage
    add rbx, 8
    lea r10, [pattern_names]
    lea rax, [pattern]
    cmp rdx, rax
    je .enum
    lea r10, [seam_names]
    lea rax, [seam]
    cmp rdx, rax
    je .enum
    call parse_number
    jc .usage
    vucomisd xmm0, [r8 + 8]
    jb .range
    vucomisd xmm0, [r8 + 16]
    ja .range
    mov edx, [r8 + 4]
    vmovsd [rdx], xmm0
    lea rax, [arg_bed]
    cmp rdx, rax
    jne .option
    vmovsd [bed_x], xmm0
    vmovsd [bed_y], xmm0
    jmp .option
.enum:
    xor ecx, ecx
.try:
    mov rsi, rdi
.test:
    mov al, [r10]
    cmp al, [rsi]
    jne .skip
    inc rsi
    inc r10
    test al, al
    jnz .test
    mov [rdx], ecx
    jmp .option
.skip:
    cmp byte [r10], 0
    lea r10, [r10 + 1]
    jne .skip
    inc ecx
    cmp ecx, 3
    jb .try
    jmp .usage
.next:
    add r8, 24
    jmp .match
.check:
%macro INTEGER 2
    vcvtsd2si eax, [%1]
    vcvtsi2sd xmm0, xmm0, eax
    vucomisd xmm0, [%1]
    jne .range
    mov [%2], eax
%endmacro
    INTEGER arg_walls, opt_walls
    INTEGER arg_top, opt_top
    INTEGER arg_bottom, opt_bottom
    INTEGER arg_threads, opt_threads
    INTEGER skirts, skirt_count
    mov eax, [opt_top]
    inc eax
    mov [reach_up], eax
    mov eax, [opt_bottom]
    cmp eax, 1
    adc eax, 0
    mov [reach_down], eax
    mov eax, [opt_top]
    or eax, [opt_bottom]
    jnz .width
    cmp qword [arg_infill], 0
    sete [shell_only]
.width:
    cmp qword [arg_width], 0
    je .height
    mov rax, [arg_width]
    mov [width_inner], rax
    mov [width_outer], rax
.height:
    vmovsd xmm0, [width_inner]
    vmulsd xmm0, xmm0, [units]
    vmulsd xmm0, xmm0, [half]
    vcvtsd2si eax, xmm0
    add eax, 500
    mov [support_margin], eax
    cmp qword [arg_first], 0
    jne .ready
    mov rax, [arg_height]
    mov [arg_first], rax
.ready:
%macro SCALE_INT 3
    vmovsd xmm0, [%1]
    vmulsd xmm0, xmm0, [%2]
    vcvtsd2si eax, xmm0
    mov [%3], eax
%endmacro
%macro QUANTIZE 3
    SCALE_INT %1, %2, %3
    vcvtsi2sd xmm0, xmm0, eax
    vdivsd xmm0, xmm0, [%2]
    vmovsd [%1], xmm0
%endmacro
    QUANTIZE arg_height, thousand, height_um
    QUANTIZE arg_first, thousand, first_um
    QUANTIZE hop, thousand, hop_um
    QUANTIZE retract, thousand, retract_um
    QUANTIZE retract_speed, sixty, retract_f
    QUANTIZE travel_speed, sixty, travel_f
    SCALE_INT fan, pwm, fan_pwm
    SCALE_INT bed_x, units, bed_limit
    SCALE_INT bed_y, units, bed_limit + 4
    cmp qword [bed_z], 0
    jne .limit
    mov eax, 400
    cmp dword [bed_limit], 35000000
    jne .generic
    cmp dword [bed_limit + 4], 32000000
    jne .generic
    mov eax, 325
.generic:
    vcvtsi2sd xmm0, xmm0, eax
    vmovsd [bed_z], xmm0
.limit:
    QUANTIZE bed_z, thousand, z_limit
    vmovsd xmm0, [max_flow]
    vmulsd xmm0, xmm0, [per_filament]
    vmulsd xmm0, xmm0, [sixty]
    vmovsd [flow_limit], xmm0
    vmovsd xmm0, [arg_first]
    vmulsd xmm1, xmm0, [round_loss]
    vmovsd [first_loss], xmm1
    vmulsd xmm0, xmm0, [per_filament]
    vmovsd [first_flow], xmm0
    vmovsd xmm0, [per_hundred]
    vmulsd xmm0, xmm0, [per_hundred]
    vmulsd xmm0, xmm0, [ten_d]
    vdivsd xmm0, xmm0, [travel_speed]
    vmovsd [cost_travel], xmm0
    vmovsd xmm0, [retract]
    vdivsd xmm0, xmm0, [retract_speed]
    vmovsd xmm1, [hop]
    vdivsd xmm1, xmm1, [twelve]
    vaddsd xmm0, xmm0, xmm1
    vaddsd xmm0, xmm0, xmm0
    vmovsd [cost_retract], xmm0
    vmovsd xmm0, [speed]
    vmovsd xmm1, [outer_speed]
    vmovsd [role_speed], xmm1
    vmovsd [role_speed + ROLE_INNER * 8], xmm0
    vmovsd [role_speed + ROLE_SOLID * 8], xmm0
    vmovsd [role_speed + ROLE_SPARSE * 8], xmm0
    mov ecx, ROLES - 1
    lea rsi, [role_speed]
.cap:
    vminsd xmm1, xmm0, [rsi + rcx * 8]
    vmovsd [rsi + rcx * 8], xmm1
    dec ecx
    jnz .cap
    vminsd xmm0, xmm0, [outer_speed]
    vminsd xmm0, xmm0, [role_speed + ROLE_OVERHANG * 8]
    vmovsd [role_speed + ROLE_OVERHANG * 8], xmm0
    fld qword [angle]
    fmul qword [radians]
    fsincos
    fstp dword [rot_c]
    fstp dword [rot_s]
    ret
.range:
    FAIL "panasm: option value out of range"
.usage:
    FAIL "usage: panasm in.stl out.gcode [--layer-height mm] [--first-layer-height mm] [--line-width mm] [--walls n] [--top-layers n] [--bottom-layers n] [--infill 0..100] [--infill-pattern rectilinear|grid|gyroid] [--scale n] [--rotate-z degrees] [--bed-x mm] [--bed-y mm] [--bed-z mm] [--max-volumetric-speed mm3/s] [--threads 0..24] [--nozzle-temp C] [--bed-temp C] [--speed mm/s] [--outer-wall-speed mm/s] [--first-layer-speed mm/s] [--travel-speed mm/s] [--retract mm] [--retract-speed mm/s] [--z-hop mm] [--fan-speed 0..100] [--brim-width mm] [--skirt-loops n] [--supports] [--seam aligned|rear|nearest]"

parse_number:
    xor r11d, r11d
    cmp byte [rdi], '-'
    sete r11b
    add rdi, r11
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
    test r11d, r11d
    jz .positive
    vxorpd xmm0, xmm0, [sign_both]
.positive:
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

try_pages:
    xor edi, edi
    mov edx, 3
    mov r10d, 0x4022
    or r8, -1
    xor r9d, r9d
    mov eax, SYS_mmap
    syscall
    cmp rax, -4096
    ret

map_pages:
    call try_pages
    jb .ok
    FAIL "panasm: out of memory"
.ok:
    ret

map_small:
    push rsi
    call map_pages
    pop rsi
    cmp dword [ncpus], 1
    je .done
    push rax
    mov rdi, rax
    mov edx, MADV_NOHUGEPAGE
    mov eax, SYS_madvise
    syscall
    pop rax
.done:
    ret

warm_crossed:
    mov eax, 1
    lock xadd [next_warm], eax
    cmp eax, [warm_pages]
    jae .wait
    shl rax, 21
    add rax, [crossed]
    mov byte [rax], 0
    lock inc dword [warm_ready]
    jmp warm_crossed
.wait:
    mov eax, [warm_pages]
.spin:
    cmp [warm_ready], eax
    je .ready
    pause
    jmp .spin
.ready:
    ret

make_arena:
    mov eax, [nthreads]
    mov rsi, THREAD_BYTES
    imul rsi, rax
    add rsi, 1 << 21
    mov r12, rsi
    lea rsi, [rsp - 16]
    mov edi, RLIMIT_AS
    mov eax, SYS_getrlimit
    syscall
    mov rsi, r12
    test eax, eax
    js .reserve
    mov rax, KEEP_BLOCKS * BLOCK_BYTES + 4 * OUT_BYTES + (1 << 30)
    add rax, rsi
    add rax, [stat_buf + 48]
    cmp rax, [rsp - 16]
    ja .single
.reserve:
    call try_pages
    jb .ready
.single:
    mov dword [nthreads], 1
    mov dword [ncpus], 1
    mov rsi, THREAD_BYTES + (1 << 21)
    mov r12, rsi
    call map_pages
.ready:
    mov r13, rax
    lea r14, [r13 + (1 << 21) - 1]
    and r14, -(1 << 21)
    mov [arena], r14
    mov rdi, r13
    mov rsi, r12
    mov edx, MADV_NOHUGEPAGE
    mov eax, SYS_madvise
    syscall
    ret

die:
%ifndef AVX2
    pop rsi
%endif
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
