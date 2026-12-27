phase_paths:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
Lclaim_buffer:
    add x3, x25, free_buffers
    ldaxr x0, [x3]
    cbz x0, Lno_buffer
    rbit x1, x0
    clz x1, x1
    sub x2, x0, #1
    and x0, x0, x2
    stxr w2, x0, [x3]
    cbnz w2, Lclaim_buffer
    str w1, [x28, TC.buffer]
    add x3, x25, next_path
    mov w2, #1
    ldadd w2, w0, [x3]
    ldr w2, [x25, nlayers]
    cmp w0, w2
    b.hs Lend_paths
    str w0, [x28, TC.layer]
    bl path_layer
    bl send_layer
    b Lclaim_buffer
Lno_buffer:
    wfe
    b Lclaim_buffer
Lend_paths:
    mov x2, #1
    lsl x2, x2, x1
    add x3, x25, free_buffers
    stsetl x2, [x3]
    ldp x29, x30, [sp], #16
    ret

send_layer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    ldr w0, [x25, seam]
    cmp w0, #2
    b.ne Lemit_ready
    ldr w1, [x28, TC.layer]
    add x3, x25, emit_next
Lwait_turn:
    ldaxr w0, [x3]
    cmp w0, w1
    b.eq Lgot_turn
    wfe
    b Lwait_turn
Lgot_turn:
    clrex
Lemit_ready:
    ldr w21, [x28, TC.buffer]
    add w0, w21, #SLAB_COUNT
    mov x4, #(1 << OUT_BUF_SHIFT)
    bl open_slot
    mov x5, x0
    str x5, [sp, #-16]!
    bl emit_layer
    ldr w0, [x25, seam]
    cmp w0, #2
    b.ne Lemitted
    ldr w0, [x28, TC.npath]
    cbz w0, Ladvance
    ldr x0, [x28, TC.posx]
    str x0, [x25, last_xy]
Ladvance:
    ldr w0, [x28, TC.layer]
    add w0, w0, #1
    add x3, x25, emit_next
    stlr w0, [x3]
Lemitted:
    ldr x4, [sp], #16
    sub x5, x5, x4
    ldr w0, [x28, TC.layer]
    ldr w1, [x28, TC.buffer]
    ldr x2, [x25, layer_buffer]
    str x1, [x2, x0, lsl #3]
    ldr x2, [x25, layer_bytes]
    add x2, x2, x0, lsl #3
    stlr x5, [x2]
    bl drain
    ldp x29, x30, [sp], #16
    ret

pipeline:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
Lpipe:
    add x23, x25, progress
    ldar w22, [x23]
    ldr w19, [x25, nlayers]
    add x20, x25, next_path
    ldar w0, [x20]
    cmp w0, w19
    b.hs Lpipe_done
    add x1, x25, frontier
    ldar w1, [x1]
    ldr w3, [x25, reach_up]
    ldr w2, [x25, next_contour]
    cmp w2, w19
    b.hs Lpipe_path
    sub w4, w2, w0
    sub w4, w4, w3
    ldr w5, [x25, pipe_workers]
    cmp w4, w5, lsr #1
    b.le Lpipe_contour
Lpipe_path:
    add w3, w3, w0
    add w3, w3, #1
    cmp w3, w19
    csel w3, w3, w19, lo
    cmp w1, w3
    b.lo Lpipe_contour
Lpipe_buffer:
    add x3, x25, free_buffers
    ldaxr x4, [x3]
    cbz x4, Lpipe_full
    rbit x5, x4
    clz x5, x5
    sub x6, x4, #1
    and x4, x4, x6
    stxr w6, x4, [x3]
    cbnz w6, Lpipe_buffer
    add w6, w0, #1
    mov w7, w0
    casal w7, w6, [x20]
    cmp w7, w0
    b.ne Lpipe_lost
    str w5, [x28, TC.buffer]
    str w0, [x28, TC.layer]
    bl need_layer
    bl path_layer
    bl send_layer
    bl settle_layer
    b Lpipe
Lpipe_lost:
    mov x4, #1
    lsl x4, x4, x5
    stsetl x4, [x3]
    b Lpipe
Lpipe_full:
    clrex
Lpipe_contour:
    ldr w2, [x25, next_contour]
    cmp w2, w19
    b.hs Lpipe_wait
    add x3, x25, free_slabs
Lpipe_slab:
    ldaxr x4, [x3]
    cbz x4, Lpipe_wait
    rbit x6, x4
    clz x6, x6
    sub x7, x4, #1
    and x4, x4, x7
    stxr w7, x4, [x3]
    cbnz w7, Lpipe_slab
    mov w21, w6
    add x3, x25, next_contour
    mov w1, #1
    ldaddal w1, w0, [x3]
    cmp w0, w19
    b.hs Lpipe_unused
    str w0, [x28, TC.layer]
    mov w14, #LAYER_size
    ldr x13, [x25, layers]
    umaddl x13, w0, w14, x13
    str w21, [x13, LAYER.slab]
    str x13, [x28, TC.home]
    mov w0, w21
    ldr x4, [x25, slab_bytes]
    bl open_slot
    ldr x13, [x28, TC.home]
    str x0, [x13, LAYER.store]
    add x3, x0, #(1 << (SLAB_SHIFT - 12)), lsl #12
    add x3, x3, #4, lsl #12
    str x3, [x13, LAYER.raster]
    ldr x2, [x25, raster_size]
    movi v0.2d, #0
Lpipe_clear:
    stp q0, q0, [x3], #32
    stp q0, q0, [x3], #32
    subs x2, x2, #64
    b.ne Lpipe_clear
    bl contour_layer
    bl publish_layer
    b Lpipe
Lpipe_wait:
    ldaxr w0, [x23]
    cmp w0, w22
    b.ne Lpipe_changed
    wfe
    b Lpipe_wait
Lpipe_changed:
    clrex
    b Lpipe
Lpipe_unused:
    mov w0, w21
    bl free_slab
    b Lpipe
Lpipe_done:
    mov x0, x28
    mov x1, #THREAD_USED
    ldr w2, [x28, TC.tid]
    cbnz w2, Lpipe_unmap
    mov x2, #32768
    add x0, x0, x2
    sub x1, x1, x2
Lpipe_unmap:
    bl _munmap
Lpipe_settling:
    add x23, x25, progress
    ldar w22, [x23]
    add x0, x25, settled
    ldar w0, [x0]
    ldr w19, [x25, nlayers]
    cmp w0, w19
    b.hs Lpipe_release
Lpipe_settle_wait:
    ldaxr w0, [x23]
    cmp w0, w22
    b.ne Lpipe_settle_next
    wfe
    b Lpipe_settle_wait
Lpipe_settle_next:
    clrex
    b Lpipe_settling
Lpipe_release:
    add x3, x25, next_release
    mov w1, #1
    ldadd w1, w0, [x3]
    cmp w0, #(SLAB_COUNT + OUT_BUFS)
    b.hs Lpipe_released
    ldr x1, [x25, slots]
    ldr x2, [x1, x0, lsl #3]
    cbz x2, Lpipe_release
    ldr x1, [x25, slab_bytes]
    mov x3, #(1 << OUT_BUF_SHIFT)
    cmp w0, #SLAB_COUNT
    csel x1, x1, x3, lo
    mov x0, x2
    bl _munmap
    b Lpipe_release
Lpipe_released:
    ldp x29, x30, [sp], #16
    ret

open_slot:
    ldr x1, [x25, slots]
    add x1, x1, x0, lsl #3
    ldr x0, [x1]
    cbnz x0, Lslot_open
    stp x1, x30, [sp, #-16]!
    bl map_pages
    ldp x1, x30, [sp], #16
    str x0, [x1]
Lslot_open:
    ret

free_slab:
    lsr w1, w0, #6
    add x2, x25, free_slabs
    add x2, x2, x1, lsl #3
    mov x1, #1
    lsl x1, x1, x0
    stsetl x1, [x2]
    ret

publish_layer:
    ldr w0, [x28, TC.layer]
    ldr x3, [x25, layers]
    mov w4, #LAYER_size
    ldr w5, [x25, nlayers]
    umaddl x6, w0, w4, x3
    add x6, x6, LAYER.ready
    mov w1, #1
    stlr w1, [x6]
    add x7, x25, frontier
Lpublish_next:
    ldar w0, [x7]
    cmp w0, w5
    b.hs Lpublished
    umaddl x6, w0, w4, x3
    add x6, x6, LAYER.ready
    ldar w1, [x6]
    cbz w1, Lpublished
    add w1, w0, #1
    mov w2, w0
    casal w2, w1, [x7]
    cmp w2, w0
    b.ne Lpublish_next
    cmp w1, w5
    b.ne Lpublish_next
    stp x29, x30, [sp, #-16]!
    ldr x0, [x25, tris]
    and x0, x0, #-16384
    ldr w1, [x25, ntri]
    mov w2, #50
    mov x3, #96
    umaddl x1, w1, w2, x3
    bl _munmap
    ldr x0, [x25, crossed]
    ldr x1, [x25, crossed_bytes]
    bl _munmap
    ldp x29, x30, [sp], #16
Lpublished:
    add x7, x25, progress
    mov w1, #1
    staddl w1, [x7]
    ret

settle_layer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    ldr w0, [x28, TC.layer]
    ldr x3, [x25, layers]
    mov w4, #LAYER_size
    ldr w5, [x25, nlayers]
    umaddl x6, w0, w4, x3
    add x6, x6, LAYER.done
    mov w1, #1
    stlr w1, [x6]
    add x7, x25, settled
Lsettle_next:
    ldar w0, [x7]
    cmp w0, w5
    b.hs Lsettle_stop
    umaddl x6, w0, w4, x3
    add x6, x6, LAYER.done
    ldar w1, [x6]
    cbz w1, Lsettle_stop
    add w1, w0, #1
    mov w2, w0
    casal w2, w1, [x7]
    cmp w2, w0
    b.ne Lsettle_next
    ldr w1, [x25, reach_down]
    subs w0, w0, w1
    b.lo Lsettle_next
    umaddl x6, w0, w4, x3
    ldr w0, [x6, LAYER.slab]
    bl free_slab
    b Lsettle_next
Lsettle_stop:
    add x7, x25, progress
    mov w1, #1
    staddl w1, [x7]
    ldp x29, x30, [sp], #16
    ret

drain:
    stp x21, x22, [sp, #-16]!
    stp x23, x29, [sp, #-16]!
    str x30, [sp, #-16]!
    mov x29, sp
    sub sp, sp, #256
Lacquire:
    add x3, x25, write_lock
    mov w1, #1
    swpal w1, w0, [x3]
    cbnz w0, Ldrain_done
Ldrain_next:
    ldr w19, [x25, write_next]
    ldr w0, [x25, nlayers]
    cmp w19, w0
    b.hs Lunlock
    ldr x2, [x25, layer_bytes]
    add x2, x2, x19, lsl #3
    ldar x2, [x2]
    cbz x2, Lunlock
    cbnz w19, Lsend_layer
    bl open_output
    bl write_header
Lsend_layer:
    mov w20, #0
    mov x21, #0
    mov x22, #0
Ldrain_collect:
    ldr x2, [x25, layer_bytes]
    add x2, x2, x19, lsl #3
    ldar x2, [x2]
    cbz x2, Ldrain_flush
    ldr x0, [x25, layer_buffer]
    ldr x23, [x0, x19, lsl #3]
    ldr x4, [x25, slots]
    add x4, x4, x23, lsl #3
    ldr x4, [x4, #(SLAB_COUNT * 8)]
    add x16, sp, x20, lsl #4
    stp x4, x2, [x16]
    mov x1, #1
    lsl x1, x1, x23
    orr x21, x21, x1
    add x22, x22, x2
    add w19, w19, #1
    add w20, w20, #1
    cmp w20, #16
    b.hs Ldrain_flush
    ldr w0, [x25, nlayers]
    cmp w19, w0
    b.lo Ldrain_collect
Ldrain_flush:
    cmp w20, #1
    b.ne Ldrain_wv_init
    ldp x4, x2, [sp]
    bl write_out
    b Ldrain_released
Ldrain_wv_init:
    mov x23, sp
Ldrain_wv:
    ldr w0, [x25, out_fd]
    mov x1, x23
    mov w2, w20
    bl _writev
    cmp x0, #0
    b.le write_failed
    subs x22, x22, x0
    b.eq Ldrain_released
Ldrain_wv_adv:
    ldp x1, x2, [x23]
    cmp x0, x2
    b.lo Ldrain_wv_part
    sub x0, x0, x2
    add x23, x23, #16
    sub w20, w20, #1
    b Ldrain_wv_adv
Ldrain_wv_part:
    add x1, x1, x0
    sub x2, x2, x0
    stp x1, x2, [x23]
    b Ldrain_wv
Ldrain_released:
    add x3, x25, free_buffers
    stsetl x21, [x3]
    str w19, [x25, write_next]
    b Ldrain_next
Lunlock:
    add x3, x25, write_lock
    stlr wzr, [x3]
    ldr w19, [x25, write_next]
    ldr w0, [x25, nlayers]
    cmp w19, w0
    b.hs Ldrain_done
    ldr x2, [x25, layer_bytes]
    add x2, x2, x19, lsl #3
    ldar x2, [x2]
    cbnz x2, Lacquire
Ldrain_done:
    add sp, sp, #256
    ldr x30, [sp], #16
    ldp x23, x29, [sp], #16
    ldp x21, x22, [sp], #16
    ret

write_out:
    stp x21, x22, [sp, #-16]!
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    mov x21, x4
    mov x22, x2
Lwrite:
    ldr w0, [x25, out_fd]
    mov x1, x21
    mov x2, x22
    bl _write
    cmp x0, #0
    b.le write_failed
    add x21, x21, x0
    subs x22, x22, x0
    b.ne Lwrite
    ldp x29, x30, [sp], #16
    ldp x21, x22, [sp], #16
    ret
write_failed:
    address x4, x25, loc375_message
    b die

open_output:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    ldr x0, [x25, out_path]
    mov w1, #0x601
    mov w2, #0644
    str x2, [sp, #-16]!
    bl _open
    add sp, sp, #16
    tbnz w0, #31, Lopen_error
    str w0, [x25, out_fd]
    ldp x29, x30, [sp], #16
    ret
Lopen_error:
    address x4, x25, loc378_message
    b die

copy_bytes:
    cmp x1, #16
    b.lo Ltail
Lcopy:
    ldr q31, [x4], #16
    str q31, [x5], #16
    sub x1, x1, #16
    cmp x1, #16
    b.hs Lcopy
Ltail:
    cbz x1, Lcopied
Lbyte:
    ldrb w12, [x4], #1
    strb w12, [x5], #1
    subs x1, x1, #1
    b.ne Lbyte
Lcopied:
    ret

decimal:
    mov w12, #0x1759
    movk w12, #0xd1b7, lsl #16
    dup v1.4s, w12
    umull2 v2.2d, v0.4s, v1.4s
    umull v1.2d, v0.2s, v1.2s
    ushr v1.2d, v1.2d, #45
    ushr v2.2d, v2.2d, #45
    uzp1 v1.4s, v1.4s, v2.4s
    mov w12, #10000
    dup v2.4s, w12
    mls v0.4s, v1.4s, v2.4s
    shl v0.4s, v0.4s, #16
    orr v0.16b, v0.16b, v1.16b
    mov w12, #5243
    dup v1.8h, w12
    umull2 v2.4s, v0.8h, v1.8h
    umull v1.4s, v0.4h, v1.4h
    ushr v1.4s, v1.4s, #19
    ushr v2.4s, v2.4s, #19
    uzp1 v1.8h, v1.8h, v2.8h
    movi v2.8h, #100
    mls v0.8h, v1.8h, v2.8h
    shl v0.8h, v0.8h, #8
    orr v0.16b, v0.16b, v1.16b
    movi v1.16b, #205
    umull2 v2.8h, v0.16b, v1.16b
    umull v1.8h, v0.8b, v1.8b
    ushr v1.8h, v1.8h, #11
    ushr v2.8h, v2.8h, #11
    uzp1 v1.16b, v1.16b, v2.16b
    movi v2.16b, #10
    mls v0.16b, v1.16b, v2.16b
    movi v2.16b, #48
    add v0.16b, v0.16b, v2.16b
    add v1.16b, v1.16b, v2.16b
    zip2 v2.16b, v1.16b, v0.16b
    zip1 v0.16b, v1.16b, v0.16b
    adrp x13, Lformat@PAGE
    add x13, x13, Lformat@PAGEOFF
    ldp q3, q4, [x13]
    tbl v0.16b, {v0.16b}, v3.16b
    tbl v1.16b, {v2.16b}, v4.16b
    ldp q3, q4, [x13, #32]
    orr v0.16b, v0.16b, v3.16b
    orr v1.16b, v1.16b, v4.16b
    ret

sincos:
    adrp x12, Ltrig@PAGE
    add x12, x12, Ltrig@PAGEOFF
    ldp d2, d3, [x12]
    fmul d2, d0, d2
    frintn d2, d2
    fcvtns w13, d2
    fmsub d0, d2, d3, d0
    ldr d3, [x12, #16]
    fmsub d0, d2, d3, d0
    fmul d2, d0, d0
    dup v2.2d, v2.d[0]
    ldr q3, [x12, #32]
    add x12, x12, #48
    mov w14, #8
Lpoly:
    ldr q4, [x12], #16
    fmla v4.2d, v3.2d, v2.2d
    mov v3.16b, v4.16b
    subs w14, w14, #1
    b.ne Lpoly
    fmul d0, d3, d0
    dup d1, v3.d[1]
    tbz w13, #0, Lsign
    fneg d2, d0
    fmov d0, d1
    fmov d1, d2
Lsign:
    tbz w13, #1, Ltrig_done
    fneg d0, d0
    fneg d1, d1
Ltrig_done:
    ret

.data
.p2align 4
Lformat:
    .byte 2,3,4,255,5,6,7,255,10,11,12,255,13,14,15,255
    .byte 1,2,255,3,4,5,6,7,255,255,255,255,255,255,255,255
    .long 0x2e000000,0,0x2e000000,0,0x2e0000,0,0,0
Ltrig:
    .double 0.6366197723675814, 1.5707963267948966, 6.123233995736766e-17, 0.0
    .double 2.8114572543455206e-15, 4.779477332387385e-14
    .double -7.647163731819816e-13, -1.1470745597729725e-11
    .double 1.6059043836821613e-10, 2.08767569878681e-9
    .double -2.505210838544172e-8, -2.755731922398589e-7
    .double 2.7557319223985893e-6, 2.48015873015873e-5
    .double -0.0001984126984126984, -0.001388888888888889
    .double 0.008333333333333333, 0.041666666666666664
    .double -0.16666666666666666, -0.5
    .double 1.0, 1.0
.text
