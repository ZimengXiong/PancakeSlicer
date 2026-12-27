_main:
    load_bases
    cmp w0, #3
    b.lo Lparse_args_usage
    sub x20, x1, #8
    bl parse_args
    bl init_dec_tables
    mov w0, #0x21
    mov w1, #0
    bl _pthread_set_qos_class_self_np
    ldr w0, [x25, opt_threads]
    cbnz w0, Lteam
    sub sp, sp, #16
    mov x0, #4
    str x0, [sp]
    adrp x0, Lpcpuname@PAGE
    add x0, x0, Lpcpuname@PAGEOFF
    add x1, x25, ncpus
    mov x2, sp
    mov x3, #0
    mov x4, #0
    bl _sysctlbyname
    cbnz w0, Lcpu_fallback
    ldr w0, [x25, ncpus]
    cbnz w0, Lcpu_got
Lcpu_fallback:
    mov x0, #4
    str x0, [sp]
    adrp x0, Lcpuname@PAGE
    add x0, x0, Lcpuname@PAGEOFF
    add x1, x25, ncpus
    mov x2, sp
    mov x3, #0
    mov x4, #0
    bl _sysctlbyname
    ldr w0, [x25, ncpus]
Lcpu_got:
    add sp, sp, #16
    cmp w0, #0
    csinc w0, w0, wzr, ne
    mov w1, #24
    cmp w0, w1
    csel w0, w0, w1, lo
Lteam:
    str w0, [x25, ncpus]
    str w0, [x25, nthreads]
    bl map_input
    ldr w0, [x25, nthreads]
    lsl x4, x0, #THREAD_SHIFT
    bl map_pages
    str x0, [x25, arena]
    mov x28, x0
    ldr w0, [x25, opt_threads]
    cbnz w0, Lrun
    ldr w0, [x25, ntri]
    mov w1, #24000
    cmp w0, w1
    b.ls Lsmall_input
    mov w1, #8
    add w0, w1, w0, lsr #15
    ldr w1, [x25, ncpus]
    cmp w0, w1
    csel w0, w0, w1, lo
    str w0, [x25, nthreads]
    b Lrun
Lsmall_input:
    mov w0, #1
    str w0, [x25, nthreads]
    str w0, [x25, small_mesh]
Lrun:
    bl worker
    mov w19, #1
Ljoin:
    ldr w0, [x25, nthreads]
    cmp w19, w0
    b.hs Lfinish
    add x0, x25, handles
    ldr x0, [x0, x19, lsl #3]
    mov x1, #0
    bl _pthread_join
    add w19, w19, #1
    b Ljoin
Lfinish:
    ldr w0, [x25, lost_chains]
    ldr w1, [x25, stat_broken]
    orr w0, w0, w1
    cbz w0, Lrepaired
    add x1, x24, lost_msg
    mov x2, #(role_text - lost_msg)
    b Lwarn
Lrepaired:
    ldr w0, [x25, repairs]
    cbz w0, Lwarn_island
    add x1, x24, repair_msg
    mov x2, #(lost_msg - repair_msg)
Lwarn:
    mov w0, #2
    bl _write
Lwarn_island:
    ldr w0, [x25, floating]
    cbz w0, Lfooter
    add x1, x24, float_msg
    mov x2, #(repair_msg - float_msg)
    mov w0, #2
    bl _write
Lfooter:
    bl write_footer
    ldr w0, [x25, out_fd]
    bl _close
    cbnz w0, write_failed
    b __exit

thread_main:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    stp x19, x20, [sp, #-16]!
    stp x21, x22, [sp, #-16]!
    stp x23, x24, [sp, #-16]!
    stp x25, x28, [sp, #-16]!
    str x26, [sp, #-16]!
    stp d8, d9, [sp, #-16]!
    stp d10, d11, [sp, #-16]!
    stp d12, d13, [sp, #-16]!
    stp d14, d15, [sp, #-16]!
    mov x28, x0
    load_bases
    bl worker
    mov x0, #0
    ldp d14, d15, [sp], #16
    ldp d12, d13, [sp], #16
    ldp d10, d11, [sp], #16
    ldp d8, d9, [sp], #16
    ldr x26, [sp], #16
    ldp x25, x28, [sp], #16
    ldp x23, x24, [sp], #16
    ldp x21, x22, [sp], #16
    ldp x19, x20, [sp], #16
    ldp x29, x30, [sp], #16
    ret

spawn_children:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    ldr w19, [x28, TC.tid]
    mov w20, #1
    add w19, w20, w19, lsl #1
    ldr w0, [x25, nthreads]
    cmp w19, w0
    b.hs Lspawn_done
    add w20, w19, #2
    sub sp, sp, #80
    mov x0, sp
    bl _pthread_attr_init
    mov x0, sp
    mov w1, #0x21
    mov w2, #0
    bl _pthread_attr_set_qos_class_np
Lspawn:
    ldr w0, [x25, nthreads]
    cmp w19, w0
    b.hs Lspawn_cleanup
    ldr x3, [x25, arena]
    add x3, x3, x19, lsl #THREAD_SHIFT
    str w19, [x3, TC.tid]
    add x0, x25, handles
    add x0, x0, x19, lsl #3
    mov x1, sp
    adr x2, thread_main
    bl _pthread_create
    cbnz w0, Lthread_error
    add w19, w19, #1
    cmp w19, w20
    b.lo Lspawn
Lspawn_cleanup:
    mov x0, sp
    bl _pthread_attr_destroy
    add sp, sp, #80
Lspawn_done:
    ldp x29, x30, [sp], #16
    ret
Lthread_error:
    adrp x4, Lthread_message@PAGE
    add x4, x4, Lthread_message@PAGEOFF
    b die

worker:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    bl thread_setup
    bl spawn_children
    ldr w0, [x25, late_start]
    cbnz w0, Lcontours
    bl phase_bbox
    ldr w1, [x28, TC.seen]
    ldr w2, [x25, ntri]
    adr x0, plan_layers
    mov w20, #1
    bl finish_stage
    bl phase_count
    ldr w2, [x25, nchunks]
    adr x0, plan_segments
    mov w20, #2
    bl finish_stage
    bl phase_list
    ldr w2, [x25, nchunks]
    mov x0, #0
    mov w20, #3
    bl finish_stage
    ldr w0, [x25, small_mesh]
    cbz w0, Lcontours
    ldr x0, [x25, layer_first]
    ldr w1, [x25, nlayers]
    ldr x0, [x0, x1, lsl #3]
    add x0, x0, x1, lsl #6
    add x0, x0, x0, lsl #1
    mov x1, #1
    add x0, x1, x0, lsr #14
    mov x2, #6
    cmp x0, x2
    csel x0, x0, x2, lo
    ldr w2, [x25, ncpus]
    cmp x0, x2
    csel x0, x0, x2, lo
    str w0, [x25, nthreads]
    str w1, [x25, late_start]
    bl spawn_children
Lcontours:
    ldr w0, [x25, pipelined]
    cbz w0, Lphases
    ldr w0, [x28, TC.tid]
    ldr w1, [x25, pipe_workers]
    cmp w0, w1
    b.hs Lworker_done
    bl pipeline
Lworker_done:
    ldp x29, x30, [sp], #16
    ret
Lphases:
    bl phase_contours
    bl sync_workers
    bl phase_need
    ldr w0, [x25, supports]
    cbz w0, Lready
    bl sync_workers
    bl phase_columns
    adr x0, ground_columns
    bl barrier
    bl phase_ribs
    adr x0, ground_ribs
    bl barrier
Lready:
    bl sync_workers
    bl phase_paths
    ldp x29, x30, [sp], #16
    ret

finish_stage:
    stp x20, x30, [sp, #-16]!
    add x3, x25, work_done
    ldaddal w1, w4, [x3]
    add w4, w4, w1
    cmp w4, w2
    b.ne Lstage_wait
    cbz w1, Lstage_wait
    str wzr, [x3]
    cbz x0, Lstage_open
    blr x0
Lstage_open:
    ldp x20, x30, [sp], #16
    add x3, x25, stage
    stlr w20, [x3]
    ret
Lstage_wait:
    ldp x20, x30, [sp], #16
    add x3, x25, stage
Lstage_poll:
    ldaxr w4, [x3]
    cmp w4, w20
    b.hs Lstage_ready
    wfe
    b Lstage_poll
Lstage_ready:
    clrex
    ret

sync_workers:
    mov x0, #0
barrier:
    add x3, x25, bar_gen
    ldar w19, [x3]
    add x4, x25, bar_cnt
    mov w1, #1
    ldaddal w1, w2, [x4]
    ldr w1, [x25, nthreads]
    add w2, w2, #1
    cmp w2, w1
    b.ne Lbar_wait
    cbz x0, Lrelease
    str x30, [sp, #-16]!
    blr x0
    ldr x30, [sp], #16
Lrelease:
    str wzr, [x25, bar_cnt]
    add x3, x25, bar_gen
    mov w1, #1
    ldaddl w1, wzr, [x3]
    ret
Lbar_wait:
    ldaxr w1, [x3]
    cmp w1, w19
    b.ne Lbar_done
    wfe
    b Lbar_wait
Lbar_done:
    clrex
    ret

map_input:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    ldr x0, [x25, in_path]
    mov w1, #0
    bl _open
    tbnz w0, #31, Lread_error
    mov w19, w0
    add x1, x25, stat_buf
    bl _fstat
    cbnz w0, Lread_error
    ldr x20, [x25, stat_buf + 96]
    cmp x20, #84
    b.lt Lbad_mesh
    mov x0, #0
    mov x1, x20
    mov w2, #1
    mov w3, #1
    mov w4, w19
    mov x5, #0
    bl _mmap
    cmn x0, #1
    b.eq Lread_error
    ldr w1, [x0, #80]
    cmp w1, #0
    b.le Lbad_mesh
    mov x2, #50
    mov x3, #84
    madd x2, x1, x2, x3
    cmp x2, x20
    b.hi Lbad_mesh
    str w1, [x25, ntri]
    add x0, x0, #96
    str x0, [x25, tris]
    mov w0, w19
    ldp x29, x30, [sp], #16
    b _close
Lread_error:
    address x4, x25, loc165_message
    b die
Lbad_mesh:
    address x4, x25, loc168_message
    b die

map_pages:
    mov x0, #0
    mov x1, x4
    mov w2, #3
    mov w3, #0x1002
    mov w4, #-1
    mov x5, #0
    invoke _mmap
    cmn x0, #1
    b.eq Lnomem
    ret
Lnomem:
    address x4, x25, loc171_message
die:
    mov x1, x4
    mov x2, #0
Lscan:
    ldrb w3, [x1, x2]
    cbz w3, Lprint
    add x2, x2, #1
    b Lscan
Lprint:
    mov w0, #2
    bl _write
    mov w0, #1
    b __exit

.data
Lthread_message:
    .asciz "panasm: cannot start a thread\n"
.text
