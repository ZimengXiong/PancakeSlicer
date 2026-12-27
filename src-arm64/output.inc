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
    ldr w0, [x28, TC.buffer]
    ldr x5, [x25, out_buffers]
    add x5, x5, x0, lsl #28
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

drain:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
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
    bl write_header
    ldr x2, [x25, layer_bytes]
    ldr x2, [x2]
Lsend_layer:
    ldr x0, [x25, layer_buffer]
    ldr x23, [x0, x19, lsl #3]
    ldr x4, [x25, out_buffers]
    add x4, x4, x23, lsl #28
    bl write_out
    mov x1, #1
    lsl x1, x1, x23
    add x3, x25, free_buffers
    stsetl x1, [x3]
    add w19, w19, #1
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
    ldp x29, x30, [sp], #16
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
    mov x4, #0x400000000
    bl map_pages
    str x0, [x25, out_buffers]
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
