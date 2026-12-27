add_loops:
    str w1, [x28]
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w21, [x4, #SET.nc]
    add x0, x25, #role_width
    ldr d29, [x0, x1, lsl #3]
    fcvt s0, d29
    str s0, [x28, #TC.save + 4]
    mov w19, #0
Ladd_loops_contour:
    cmp w19, w21
    b.hs Ladd_loops_done
    ldr w22, [x10, x19, lsl #2]
    ldr w23, [x11, x19, lsl #2]
    add w23, w23, w22
    add w19, w19, #1
    ldr w12, [x25, #seam]
    cbnz w12, Ladd_loops_rear
    mov w5, w22
    movz w4, #0x8000, lsl #16
Ladd_loops_aligned:
    ldr w0, [x9, x5, lsl #2]
    lsl w0, w0, #1
    ldr w13, [x8, x5, lsl #2]
    sub w0, w0, w13
    cmp w0, w4
    csel w1, w5, w1, gt
    csel w4, w0, w4, gt
    add w5, w5, #1
    cmp w5, w23
    b.lo Ladd_loops_aligned
    b Ladd_loops_copy
Ladd_loops_rear:
    add x16, x24, #int_min
    ld1r {v0.4s}, [x16]
    mov v1.16b, v0.16b
    mov w1, w22
Ladd_loops_high:
    mov w0, w23
    sub w0, w0, w1
    fmov s2, w0
    dup v2.4s, v2.s[0]
    mov v3.16b, v2.16b
    ldp q28, q29, [x24]
    cmgt v2.4s, v2.4s, v28.4s
    cmgt v3.4s, v3.4s, v29.4s
    add x16, x9, x1, lsl #2
    ldp q28, q29, [x16]
    smax v4.4s, v0.4s, v28.4s
    smax v5.4s, v1.4s, v29.4s
    bit v0.16b, v4.16b, v2.16b
    bit v1.16b, v5.16b, v3.16b
    add w1, w1, #8
    cmp w1, w23
    b.lo Ladd_loops_high
    mov v2.16b, v1.16b
    smax v0.4s, v0.4s, v2.4s
    ext v2.16b, v0.16b, v0.16b, #8
    smax v0.4s, v0.4s, v2.4s
    rev64 v2.4s, v0.4s
    smax v0.4s, v0.4s, v2.4s
    dup v0.4s, v0.s[0]
    mov v1.16b, v0.16b
    mov w1, w22
Ladd_loops_find:
    add x16, x9, x1, lsl #2
    ldp q28, q29, [x16]
    cmeq v2.4s, v0.4s, v28.4s
    cmeq v3.4s, v1.4s, v29.4s
    xtn v29.4h, v2.4s
    xtn2 v29.8h, v3.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    cbnz w0, Ladd_loops_found
    add w1, w1, #8
    b Ladd_loops_find
Ladd_loops_found:
    rbit w0, w0
    clz w0, w0
    add w1, w1, w0
Ladd_loops_copy:
    ldr w4, [x28, #TC.npoint]
    area x5, PV_X
    add x5, x5, x4, lsl #2
    area x20, PV_Y
    add x20, x20, x4, lsl #2
    mov w0, w1
Ladd_loops_first:
    add x16, x8, x0, lsl #2
    ldp q0, q1, [x16]
    add x16, x9, x0, lsl #2
    ldp q2, q3, [x16]
    add x16, x8, x0, lsl #2
    ldp q4, q5, [x16, #32]
    add x16, x9, x0, lsl #2
    ldp q6, q7, [x16, #32]
    stp q0, q1, [x5]
    stp q2, q3, [x20]
    stp q4, q5, [x5, #32]
    stp q6, q7, [x20, #32]
    add x5, x5, #64
    add x20, x20, #64
    add w0, w0, #16
    cmp w0, w23
    b.lo Ladd_loops_first
    mov w2, w23
    sub w2, w2, w0
    sxtw x2, w2
    add x5, x5, x2, lsl #2
    add x20, x20, x2, lsl #2
    mov w0, w22
Ladd_loops_second:
    add x16, x8, x0, lsl #2
    ldp q0, q1, [x16]
    add x16, x9, x0, lsl #2
    ldp q2, q3, [x16]
    add x16, x8, x0, lsl #2
    ldp q4, q5, [x16, #32]
    add x16, x9, x0, lsl #2
    ldp q6, q7, [x16, #32]
    stp q0, q1, [x5]
    stp q2, q3, [x20]
    stp q4, q5, [x5, #32]
    stp q6, q7, [x20, #32]
    add x5, x5, #64
    add x20, x20, #64
    add w0, w0, #16
    cmp w0, w1
    b.ls Ladd_loops_second
    mov w2, w23
    sub w2, w2, w22
    add w2, w2, #1
    ldr w1, [x28]
    ldr s0, [x28, #TC.save + 4]
    invoke add_path
    b Ladd_loops_contour
Ladd_loops_done:
    ret

coverage:
    mov w2, #0
    cbz x4, Lcoverage_done
    ldr w1, [x28, #TC.save + 24]
    ldr w13, [x4]
    sub w1, w1, w13
    ldr w13, [x4, #4]
    cmp w1, w13
    b.hs Lcoverage_done
    ldr w5, [x4, #4]
    add x5, x4, x5, lsl #2
    add x5, x5, #12
    add x16, x4, x1, lsl #2
    ldr w8, [x16, #12]
    add x16, x4, x1, lsl #2
    ldr w1, [x16, #8]
Lcoverage_pair:
    cmp w1, w8
    b.hs Lcoverage_done
    ldr w9, [x5, x1, lsl #2]
    add x16, x5, x1, lsl #2
    ldr w10, [x16, #4]
    add w1, w1, #2
    cmp w10, w0
    b.le Lcoverage_pair
    cmp w9, w11
    b.ge Lcoverage_done
    cmp w9, w0
    b.gt Lcoverage_air
    cmp w10, w11
    csel w11, w10, w11, lt
    add w2, w2, #1
    ret
Lcoverage_air:
    mov w11, w9
Lcoverage_done:
    ret

put_solid:
    ldr w12, [x28, #TC.pass]
    cbnz w12, Lput_solid_done
    ldr w1, [x28, #TC.owner]
    add x16, x28, x1, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    ldr w1, [x16]
    ldr w13, [x28, #TC.dir]
    cmp w1, w13
    b.eq Lput_solid_keep
    ldr w12, [x28, #TC.scoring]
    cbz w12, Lput_solid_done
Lput_solid_keep:
    str x5, [sp, #-16]!
    str x8, [sp, #-16]!
    str x9, [sp, #-16]!
    str x10, [sp, #-16]!
    str x0, [sp, #-16]!
    mov w0, w8
    ldr w11, [sp]
    mov w5, #3
    ldr w12, [x28, #TC.layer]
    cbz w12, Lput_solid_store
Lput_solid_next:
    ldr w11, [sp]
    ldr x4, [x28, #TC.save + 48]
    invoke coverage
    cbz w2, Lput_solid_unsupported
    ldr w13, [sp]
    cmp w11, w13
    b.eq Lput_solid_supported
    ldr w13, [x28, #TC.anchor]
    sub w11, w11, w13
    address w1, w0, 20000
    cmp w11, w1
    b.gt Lput_solid_supported
    ldr w10, [x28, #TC.anchor]
    add w11, w11, w10
    b Lput_solid_start_bridge
Lput_solid_supported:
    ldr w12, [x28, #TC.scoring]
    cbnz w12, Lput_solid_advance
    ldr x4, [x28, #TC.save + 40]
    invoke coverage
    mov w5, #5
    cbz w2, Lput_solid_store
    mov w5, #4
    ldr w12, [x28, #TC.small]
    cbnz w12, Lput_solid_store
    ldr x12, [x28, #TC.near_top]
    cbz x12, Lput_solid_store
    str x11, [sp, #-16]!
    ldr x4, [x28, #TC.near_top]
    invoke coverage
    cbz w2, Lput_solid_solid
    ldr x4, [x28, #TC.far_top]
    invoke coverage
    cbnz w2, Lput_solid_solid
    mov w5, #15
    b Lput_solid_spread
Lput_solid_solid:
    mov w5, #4
Lput_solid_spread:
    ldr x4, [sp], #16
    mov w1, w11
    sub w1, w1, w0
    ldr w13, [x28, #TC.anchor]
    cmp w1, w13
    b.hi Lput_solid_right
    cmp w11, w4
    b.eq Lput_solid_store
    cmp w5, #4
    b.ne Lput_solid_right
    mov w5, #15
Lput_solid_right:
    mov w1, w4
    sub w1, w1, w11
    ldr w13, [x28, #TC.anchor]
    cmp w1, w13
    csel w11, w4, w11, le
    b Lput_solid_store
Lput_solid_start_bridge:
    str x0, [sp, #-16]!
    mov w0, w11
    ldr w11, [sp, #16]
    ldr x4, [x28, #TC.save + 48]
    invoke coverage
    ldr x0, [sp], #16
Lput_solid_unsupported:
    mov w5, #7
    mov w2, #0
    ldr w13, [sp, #48]
    cmp w0, w13
    cset w2, gt
    ldr w13, [sp]
    cmp w11, w13
    b.ge Lput_solid_bridge
    add w2, w2, #2
    ldr w13, [x28, #TC.anchor]
    add w11, w11, w13
    ldr w13, [sp]
    cmp w11, w13
    ldr w13, [sp]
    csel w11, w13, w11, gt
Lput_solid_bridge:
    mov w1, w11
    sub w1, w1, w0
    mov w13, #60000
    cmp w1, w13
    b.hs Lput_solid_store
    mov w5, #3
Lput_solid_store:
    mov w1, w11
    sub w1, w1, w0
    add x16, x24, #solid_least
    ldr w13, [x16]
    cmp w1, w13
    b.lt Lput_solid_advance
    ldr w1, [x28, #TC.nsolid]
    movz w13, #0x1f, lsl #16
    cmp w1, w13
    b.hi too_complex
    cmp w5, #15
    b.ne Lput_solid_new
    ldr w13, [sp, #48]
    cmp w0, w13
    b.eq Lput_solid_new
    cbz w1, Lput_solid_new
    add x16, x28, x1, lsl #2
    movz x17, #0xd9fc, lsl #0
    movk x17, #0x170d, lsl #16
    add x16, x16, x17
    ldr w13, [x16]
    cmp w0, w13
    b.ne Lput_solid_new
    add x16, x28, x1, lsl #2
    movz x17, #0x1efc, lsl #0
    movk x17, #0x190e, lsl #16
    add x16, x16, x17
    ldr w13, [x16]
    cmp w5, w13
    b.ne Lput_solid_new
    add x16, x28, x1, lsl #2
    movz x17, #0xd9fc, lsl #0
    movk x17, #0x170d, lsl #16
    add x16, x16, x17
    str w11, [x16]
    b Lput_solid_advance
Lput_solid_new:
    add x16, x28, x1, lsl #2
    movz x17, #0xc8c0, lsl #0
    movk x17, #0x168d, lsl #16
    add x16, x16, x17
    str w0, [x16]
    add x16, x28, x1, lsl #2
    movz x17, #0xda00, lsl #0
    movk x17, #0x170d, lsl #16
    add x16, x16, x17
    str w11, [x16]
    add x16, x28, x1, lsl #2
    movz x17, #0x1f00, lsl #0
    movk x17, #0x190e, lsl #16
    add x16, x16, x17
    str w5, [x16]
    add x16, x28, x1, lsl #2
    movz x17, #0xeb40, lsl #0
    movk x17, #0x178d, lsl #16
    add x16, x16, x17
    str w20, [x16]
    ldr w5, [x28, #TC.owner]
    add x16, x28, x1, lsl #2
    movz x17, #0xfc80, lsl #0
    movk x17, #0x180d, lsl #16
    add x16, x16, x17
    str w5, [x16]
    add x16, x28, x1, lsl #2
    movz x17, #0xdc0, lsl #0
    movk x17, #0x188e, lsl #16
    add x16, x16, x17
    str w2, [x16]
    ldr w12, [x28, #TC.nsolid]
    add w12, w12, #1
    str w12, [x28, #TC.nsolid]
Lput_solid_advance:
    mov w0, w11
    ldr w13, [sp]
    cmp w0, w13
    b.lt Lput_solid_next
    add sp, sp, #16
    ldr x10, [sp], #16
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    ldr x5, [sp], #16
Lput_solid_done:
    ret

put_sparse:
    ldr w12, [x28, #TC.scoring]
    cbnz w12, Lput_sparse_done
    ldr w12, [x28, #TC.pass]
    cmp w12, #1
    b.eq Lput_sparse_straight
    ldr w12, [x25, #opt_top]
    cbz w12, Lput_sparse_base
    ldr w12, [x28, #TC.pass]
    cmp w12, #2
    b.eq Lput_sparse_clip
    ldr w12, [x25, #sparse_rate]
    movz w13, #0x1000, lsl #16
    cmp w12, w13
    b.hs Lput_sparse_base
    ldr w12, [x25, #pattern]
    cmp w12, #1
    mov w13, #3
    csinc w13, w13, wzr, ne
    ldrb w12, [x28, #TC.save + 24]
    tst w12, w13
    cset w12, ne
    strb w12, [x28, #TC.save + 29]
    b.eq Lput_sparse_clip
    ldrb w12, [x28, #TC.save + 28]
    cbnz w12, Lput_sparse_done
    ldr w12, [x25, #pattern]
    cmp w12, #2
    b.eq Lput_sparse_done
Lput_sparse_clip:
    str x0, [sp, #-16]!
    str x8, [sp, #-16]!
    str x9, [sp, #-16]!
    str x10, [sp, #-16]!
    str x11, [sp, #-16]!
    str x5, [sp, #-16]!
    str x2, [sp, #-16]!
Lput_sparse_piece:
    ldr x4, [x28, #TC.next_top]
    ldr w11, [sp, #32]
    invoke coverage
    ldr w12, [x25, #pattern]
    cmp w12, #2
    b.eq Lput_sparse_wave_piece
    cbnz w2, Lput_sparse_normal_piece
    ldrb w12, [x28, #TC.save + 29]
    cbnz w12, Lput_sparse_next
    b Lput_sparse_selected
Lput_sparse_normal_piece:
    ldrb w12, [x28, #TC.save + 28]
    cbnz w12, Lput_sparse_next
    b Lput_sparse_selected
Lput_sparse_wave_piece:
    add w2, w2, w2
    ldr w13, [x28, #TC.pass]
    cmp w2, w13
    b.ne Lput_sparse_next
Lput_sparse_selected:
    mov w1, w11
    sub w1, w1, w0
    add x16, x24, #solid_least
    ldr w13, [x16]
    cmp w1, w13
    b.lt Lput_sparse_next
    mov w2, #-1
    mov w10, w2
    ldr w13, [sp, #96]
    cmp w0, w13
    ldr w13, [sp, #48]
    csel w10, w13, w10, eq
    ldr w13, [sp, #32]
    cmp w11, w13
    ldr w13, [sp]
    csel w2, w13, w2, eq
    invoke Lput_sparse_keep
Lput_sparse_next:
    mov w0, w11
    ldr w13, [sp, #32]
    cmp w0, w13
    b.lt Lput_sparse_piece
    ldr x2, [sp], #16
    ldr x5, [sp], #16
    ldr x11, [sp], #16
    ldr x10, [sp], #16
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    ldr x0, [sp], #16
    ret
Lput_sparse_base:
    ldr w12, [x25, #pattern]
    cmp w12, #2
    b.ne Lput_sparse_straight
    ldr w12, [x25, #opt_top]
    cbnz w12, Lput_sparse_rate
    ldr w12, [x28, #TC.pass]
    cmp w12, #2
    b.eq Lput_sparse_keep
    ret
Lput_sparse_rate:
    ldrb w12, [x28, #TC.save + 28]
    cbz w12, Lput_sparse_clip
    ret
Lput_sparse_straight:
    ldrb w12, [x28, #TC.save + 28]
    cbnz w12, Lput_sparse_done
Lput_sparse_keep:
    ldr w1, [x28, #TC.nsparse]
    movz w13, #0xffc0, lsl #0
    movk w13, #0x1f, lsl #16
    cmp w1, w13
    b.hi too_complex
    area x4, SP_A
    str w0, [x4, x1, lsl #2]
    area x4, SP_B
    str w11, [x4, x1, lsl #2]
    area x4, SP_IA
    str w10, [x4, x1, lsl #2]
    area x4, SP_IB
    str w2, [x4, x1, lsl #2]
    area x4, SP_J
    str w20, [x4, x1, lsl #2]
    area x4, SP_KIND
    str wzr, [x4, x1, lsl #2]
    add w1, w1, #1
    str w1, [x28, #TC.nsparse]
Lput_sparse_done:
    ret

prepare_axes:
    ldr w21, [x28, #TC.layer]
    mov w22, w21
    ldr w13, [x25, #opt_top]
    add w22, w22, w13
    add w22, w22, #2
    ldr w13, [x25, #nlayers]
    cmp w22, w13
    ldr w13, [x25, #nlayers]
    csel w22, w13, w22, hi
    ldr w0, [x25, #opt_bottom]
    cmp w0, #1
    cinc w0, w0, lt
    subs w21, w21, w0
    b.pl Lprepare_axes_range
    mov w21, #0
Lprepare_axes_range:
    mov x13, #136
    mul x21, x21, x13
    mov x13, #136
    mul x22, x22, x13
    ldr x13, [x25, #layers]
    add x21, x21, x13
    ldr x13, [x25, #layers]
    add x22, x22, x13
    b Lprepare_axes_check
Lprepare_axes_busy:
    yield
Lprepare_axes_check:
    add x16, x21, #LAYER.h2
    ldar x0, [x16]
    cmp x0, #0
    b.gt Lprepare_axes_next
    b.mi Lprepare_axes_busy
    mov x13, #-1
    orr x2, x2, x13
    add x16, x21, #LAYER.h2
    mov x12, x0
    casal x0, x2, [x16]
    cmp x0, x12
    b.ne Lprepare_axes_check
    str x22, [sp, #-16]!
    str x21, [sp, #-16]!
    mov x4, x21
    mov w0, #3
    invoke hatch
    invoke persist_hatch
    ldr x4, [sp]
    str x0, [x4, #LAYER.h3]
    mov w0, #2
    invoke hatch
    invoke persist_hatch
    ldr x21, [sp], #16
    ldr x22, [sp], #16
    add x16, x21, #LAYER.h2
    stlr x0, [x16]
    ldr x0, [x28, #TC.persist]
    sub x0, x0, x28
    movz x1, #0x1ee0, lsl #16
    movk x1, #0x1, lsl #32
    cmp x0, x1
    b.hi too_complex
Lprepare_axes_next:
    add x21, x21, #136
    cmp x21, x22
    b.lo Lprepare_axes_check
    ret

fill:
    ldr w12, [x4, #SET.nc]
    cbnz w12, Lfill_some
    ret
Lfill_some:
    str wzr, [x28, #TC.pass]
    invoke prepare_core
    ldr w12, [x28, #TC.scoring]
    cbz w12, Lfill_normal
    invoke prepare_axes
    mov w13, #3
    str w13, [x28, #TC.solid_dir]
Lfill_score:
    ldr w0, [x28, #TC.solid_dir]
    ldr x4, [x28, #TC.core]
    invoke Lfill_pass
    invoke score_bridges
    ldr w12, [x28, #TC.solid_dir]
    subs w12, w12, #1
    str w12, [x28, #TC.solid_dir]
    b.pl Lfill_score
    str wzr, [x28, #TC.scoring]
    ldr x4, [x28, #TC.core]
    ldr w1, [x4, #SET.nc]
    mov w0, #0
Lfill_axes:
    sub w1, w1, #1
    add x16, x28, x1, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    ldr w2, [x16]
    mov w14, #1
    lsl w14, w14, w2
    orr w0, w0, w14
    cbnz w1, Lfill_axes
    ldr w2, [x28, #TC.direction]
    mov w14, #1
    lsl w14, w14, w2
    bic w0, w0, w14
    str w0, [x28, #TC.axes]
Lfill_extra:
    ldr w0, [x28, #TC.axes]
    cmp w0, #0
    rbit w0, w0
    clz w0, w0
    b.eq Lfill_normal
    add x16, x28, #TC.axes
    asr w13, w0, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w0
    bic w12, w12, w14
    str w12, [x16]
    ldr x4, [x28, #TC.core]
    invoke Lfill_pass
    invoke link_solid
    b Lfill_extra
Lfill_normal:
    ldr x4, [x28, #TC.core]
    ldr w0, [x28, #TC.direction]
    invoke Lfill_pass
    invoke link_solid
    ldr x12, [x25, #arg_infill]
    cbz x12, Lfill_done
    ldr w12, [x25, #pattern]
    cbnz w12, Lfill_pattern
    b link_sparse
Lfill_pattern:
    ldr w12, [x28, #TC.save + 60]
    cbnz w12, Lfill_done
    ldr w12, [x25, #pattern]
    cmp w12, #2
    b.eq Lfill_gyroid
    invoke link_sparse
    mov w13, #1
    str w13, [x28, #TC.pass]
    ldr x4, [x28, #TC.core]
    ldr w0, [x28, #TC.direction]
    mov w13, #1
    eor w0, w0, w13
    invoke Lfill_pass
    b link_sparse
Lfill_gyroid:
    invoke link_sparse
    invoke wave_plan
    mov w13, #2
    str w13, [x28, #TC.pass]
    ldr x4, [x28, #TC.core]
    ldr w0, [x28, #TC.wave_axis]
    invoke Lfill_pass
    str wzr, [x28, #TC.pass]
    b gyroid
Lfill_done:
    ret
Lfill_pass:
    str x4, [x28, #TC.src]
    invoke hatch
    str wzr, [x28, #TC.nsolid]
    str wzr, [x28, #TC.nsparse]
    ldr w0, [x28, #TC.layer]
    ldr x4, [x25, #layers]
    ldr w1, [x28, #TC.dir]
    ldr w12, [x28, #TC.pass]
    cmp w12, #2
    b.ne Lfill_index
    add w1, w1, #2
Lfill_index:
    mov w14, #136
    mul w2, w0, w14
    add x4, x4, x2
    add x4, x4, x1, lsl #3
    add x4, x4, #LAYER.h0
    address x5, x28, SCRATCH
    mov w8, #0
    mov w9, #0
    str xzr, [x28, #TC.save + 40]
    str xzr, [x28, #TC.save + 48]
    str xzr, [x28, #TC.far_top]
    str xzr, [x28, #TC.near_top]
    str xzr, [x28, #TC.next_top]
    movz w2, #0x3880, lsl #0
    movk w2, #0x1, lsl #16
    ldr w12, [x28, #TC.dir]
    cmp w12, #2
    add x16, x24, #shell_anchor
    ldr w13, [x16]
    csel w2, w13, w2, lo
    str w2, [x28, #TC.anchor]
    mov w1, #1
Lfill_above:
    add w2, w0, w1
    ldr w13, [x25, #nlayers]
    cmp w2, w13
    b.hs Lfill_above_out
    mov w14, #136
    mul w2, w1, w14
    ldr x10, [x4, x2]
    cmp w1, #1
    b.ne Lfill_above_far
    str x10, [x28, #TC.save + 40]
Lfill_above_far:
    ldr w13, [x25, #opt_bottom]
    cmp w0, w13
    b.ls Lfill_ordinary
    ldr d0, [x25, #arg_infill]
    ldr d29, [x24, #hundred]
    fcmp d0, d29
    b.ge Lfill_ordinary
    ldr w2, [x25, #opt_top]
    cmp w1, w2
    b.ne Lfill_near
    str x10, [x28, #TC.far_top]
Lfill_near:
    sub w2, w2, #1
    cmp w1, w2
    b.ne Lfill_ordinary
    str x10, [x28, #TC.near_top]
Lfill_ordinary:
    ldr w13, [x25, #opt_top]
    cmp w1, w13
    b.ls Lfill_roof
    str x10, [x28, #TC.next_top]
    b Lfill_above_done
Lfill_roof:
    str x10, [x5, x8, lsl #3]
    add w8, w8, #1
    add w1, w1, #1
    b Lfill_above
Lfill_above_out:
    ldr w13, [x25, #opt_top]
    cmp w1, w13
    b.hi Lfill_above_done
    add w9, w9, #1
Lfill_above_done:
    mov w1, #1
Lfill_below:
    mov w2, w0
    subs w2, w2, w1
    b.mi Lfill_below_out
    mov w14, #136
    mul w2, w1, w14
    negs x2, x2
    ldr x10, [x4, x2]
    cmp w1, #1
    b.ne Lfill_below_far
    str x10, [x28, #TC.save + 48]
Lfill_below_far:
    ldr w13, [x25, #opt_bottom]
    cmp w1, w13
    b.hi Lfill_below_done
    str x10, [x5, x8, lsl #3]
    add w8, w8, #1
    add w1, w1, #1
    b Lfill_below
Lfill_below_out:
    ldr w13, [x25, #opt_bottom]
    cmp w1, w13
    b.hi Lfill_below_done
    add w9, w9, #1
Lfill_below_done:
    ldr d0, [x25, #arg_infill]
    ldr d29, [x24, #hundred]
    fcmp d0, d29
    b.lt Lfill_sparse
    add w9, w9, #1
Lfill_sparse:
    ldr w13, [x28, #TC.scoring]
    orr w9, w9, w13
    str w8, [x28, #TC.save + 56]
    str w9, [x28, #TC.save + 60]
    mov w20, #0
Lfill_line:
    ldr w13, [x28, #TC.nlines]
    cmp w20, w13
    b.hs Lfill_lines_done
    ldr w0, [x28, #TC.nsolid]
    address x4, x28, LINE_SOLID
    str w0, [x4, x20, lsl #2]
    ldr w0, [x28, #TC.nsparse]
    address x4, x28, LINE_SPARSE
    str w0, [x4, x20, lsl #2]
    ldr w0, [x28, #TC.jbase]
    add w0, w0, w20
    str w0, [x28, #TC.save + 24]
    ldr w13, [x25, #sparse_rate]
    mul w0, w0, w13
    movz w13, #0xffff, lsl #0
    movk w13, #0x3fff, lsl #16
    and w0, w0, w13
    ldr w13, [x25, #sparse_rate]
    cmp w0, w13
    cset w12, hs
    strb w12, [x28, #TC.save + 28]
    address x4, x28, LINE_FIRST
    ldr w21, [x4, x20, lsl #2]
    add x16, x4, x20, lsl #2
    ldr w22, [x16, #4]
    sub w22, w22, w21
    lsr w22, w22, #1
    cbz w22, Lfill_line_next
    area x4, CROSS_SORT
    add x21, x4, x21, lsl #3
    area x8, IV_A
    area x9, IV_B
    area x10, IW_A
    area x11, IW_B
    mov w1, #0
    mov w19, #0
    ldr w12, [x28, #TC.save + 60]
    cbnz w12, Lfill_inner_done
    mov w19, w22
Lfill_load:
    lsl x0, x1, #4
    add x16, x21, x0
    ldr w2, [x16, #4]
    str w2, [x8, x1, lsl #2]
    add x16, x21, x0
    ldr w2, [x16, #12]
    str w2, [x9, x1, lsl #2]
    add w1, w1, #1
    cmp w1, w19
    b.lo Lfill_load
    str wzr, [x28, #TC.save + 64]
Lfill_neighbour:
    ldr w1, [x28, #TC.save + 64]
    ldr w13, [x28, #TC.save + 56]
    cmp w1, w13
    b.hs Lfill_inner_done
    ldr w12, [x28, #TC.save + 64]
    add w12, w12, #1
    str w12, [x28, #TC.save + 64]
    add x16, x28, x1, lsl #3
    address x16, x16, 78464
    ldr x4, [x16]
    ldr w1, [x28, #TC.save + 24]
    ldr w13, [x4]
    sub w1, w1, w13
    ldr w13, [x4, #4]
    cmp w1, w13
    b.hs Lfill_empty
    ldr w5, [x4, #4]
    add x5, x4, x5, lsl #2
    add x5, x5, #12
    add x16, x4, x1, lsl #2
    ldr w0, [x16, #12]
    str w0, [x28, #TC.save + 68]
    add x16, x4, x1, lsl #2
    ldr w23, [x16, #8]
    mov w1, #0
    mov w4, #0
Lfill_cross:
    cmp w1, w19
    b.hs Lfill_crossed
    ldr w13, [x28, #TC.save + 68]
    cmp w23, w13
    b.hs Lfill_crossed
    ldr w0, [x8, x1, lsl #2]
    ldr w2, [x5, x23, lsl #2]
    cmp w0, w2
    csel w0, w2, w0, lt
    str w0, [x10, x4, lsl #2]
    ldr w2, [x9, x1, lsl #2]
    add x16, x5, x23, lsl #2
    ldr w13, [x16, #4]
    cmp w2, w13
    b.lt Lfill_own_ends
    add x16, x5, x23, lsl #2
    ldr w2, [x16, #4]
    add w23, w23, #2
    b Lfill_ends
Lfill_own_ends:
    add w1, w1, #1
Lfill_ends:
    str w2, [x11, x4, lsl #2]
    cmp w2, w0
    cset w0, gt
    uxtb w0, w0
    add w4, w4, w0
    b Lfill_cross
Lfill_crossed:
    mov w19, w4
    mov x12, x8
    mov x8, x10
    mov x10, x12
    mov x12, x9
    mov x9, x11
    mov x11, x12
    cbnz w19, Lfill_neighbour
Lfill_empty:
    mov w19, #0
Lfill_inner_done:
    str x8, [x28, #TC.save + 72]
    str x9, [x28, #TC.save + 80]
    str w19, [x28, #TC.save + 88]
    mov w23, #0
    str wzr, [x28, #TC.owner]
Lfill_interval:
    ldr w8, [x21, #4]
    ldr w9, [x21]
    ldr w0, [x21, #12]
    str w0, [x28, #TC.save + 92]
    ldr w0, [x21, #8]
    str w0, [x28, #TC.save + 96]
    str w8, [x28, #TC.save + 100]
    add x21, x21, #16
    add x16, x28, x9, lsl #2
    movz x17, #0x46c0, lsl #0
    movk x17, #0x5db, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    add x16, x28, x0, lsl #2
    movz x17, #0x3580, lsl #0
    movk x17, #0x55b, lsl #16
    add x16, x16, x17
    ldr w1, [x16]
    cmp w1, #0
    b.pl Lfill_owner
    ldr w1, [x28, #TC.owner]
    add x16, x28, x0, lsl #2
    movz x17, #0x3580, lsl #0
    movk x17, #0x55b, lsl #16
    add x16, x16, x17
    str w1, [x16]
Lfill_owner:
    str w1, [x28, #TC.owner]
    add x16, x28, x1
    movz x17, #0x6940, lsl #0
    movk x17, #0x6db, lsl #16
    add x16, x16, x17
    ldrb w0, [x16]
    str w0, [x28, #TC.small]
    cbnz w0, Lfill_interval_end
Lfill_sub:
    ldr x5, [x28, #TC.save + 72]
    ldr x4, [x28, #TC.save + 80]
    ldr w13, [x28, #TC.save + 88]
    cmp w23, w13
    b.hs Lfill_interval_end
    ldr w0, [x5, x23, lsl #2]
    ldr w13, [x28, #TC.save + 100]
    cmp w0, w13
    b.ge Lfill_current
    add w23, w23, #1
    b Lfill_sub
Lfill_current:
    ldr w13, [x28, #TC.save + 92]
    cmp w0, w13
    b.ge Lfill_interval_end
    ldr w11, [x4, x23, lsl #2]
    add w23, w23, #1
Lfill_merge:
    ldr w13, [x28, #TC.save + 88]
    cmp w23, w13
    b.hs Lfill_last_inner
    ldr w1, [x5, x23, lsl #2]
    ldr w13, [x28, #TC.save + 92]
    cmp w1, w13
    b.ge Lfill_last_inner
    sub w1, w1, w11
    add x16, x24, #shell_least
    ldr w13, [x16]
    cmp w1, w13
    b.ge Lfill_not_last
    ldr w11, [x4, x23, lsl #2]
    add w23, w23, #1
    b Lfill_merge
Lfill_last_inner:
    ldr w1, [x28, #TC.save + 92]
    sub w1, w1, w11
    add x16, x24, #shell_least
    ldr w13, [x16]
    cmp w1, w13
    b.ge Lfill_not_last
    ldr w11, [x28, #TC.save + 92]
    ldr w2, [x28, #TC.save + 96]
    b Lfill_left
Lfill_not_last:
    add x16, x24, #shell_anchor
    ldr w13, [x16]
    sub w11, w11, w13
    mov w2, #-1
Lfill_left:
    mov w10, #-1
    ldr w13, [x28, #TC.save + 100]
    cmp w8, w13
    b.ne Lfill_anchor_left
    mov w1, w0
    sub w1, w1, w8
    add x16, x24, #shell_least
    ldr w13, [x16]
    cmp w1, w13
    b.ge Lfill_anchor_left
    mov w0, w8
    mov w10, w9
    b Lfill_sized
Lfill_anchor_left:
    add x16, x24, #shell_anchor
    ldr w13, [x16]
    add w0, w0, w13
Lfill_sized:
    mov w1, w11
    sub w1, w1, w0
    add x16, x24, #solid_least
    ldr w13, [x16]
    cmp w1, w13
    b.lt Lfill_sub
    str x11, [sp, #-16]!
    str x2, [sp, #-16]!
    invoke put_sparse
    cmp w0, w8
    b.le Lfill_no_solid
    mov w2, #-1
    invoke put_solid
Lfill_no_solid:
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    b Lfill_sub
Lfill_interval_end:
    ldr w0, [x28, #TC.save + 92]
    cmp w0, w8
    b.le Lfill_interval_next
    ldr w2, [x28, #TC.save + 96]
    invoke put_solid
Lfill_interval_next:
    subs w22, w22, #1
    b.ne Lfill_interval
Lfill_line_next:
    add w20, w20, #1
    b Lfill_line
Lfill_lines_done:
    ldr w0, [x28, #TC.nsolid]
    address x4, x28, LINE_SOLID
    str w0, [x4, x20, lsl #2]
    ldr w0, [x28, #TC.nsparse]
    address x4, x28, LINE_SPARSE
    str w0, [x4, x20, lsl #2]
    ret

put_point:
    ldr w0, [x28, #TC.jbase]
    add w0, w0, w1
    ldr w12, [x28, #TC.dir]
    cmp w12, #2
    b.lo Lput_point_diagonal
    ldr w13, [x25, #axis_step]
    mul w0, w0, w13
    mov w1, w2
    ldr w12, [x28, #TC.dir]
    cmp w12, #3
    b.eq Lput_point_xy
    mov w12, w1
    mov w1, w0
    mov w0, w12
    b Lput_point_xy
Lput_point_diagonal:
    ldr w13, [x25, #line_step]
    mul w0, w0, w13
    ldr w12, [x28, #TC.dir]
    cbnz w12, Lput_point_turned
    add w1, w2, w0
    movz w17, #0xa600, lsl #0
    movk w17, #0xfd9d, lsl #16
    add w1, w1, w17
    sub w2, w2, w0
    movz w17, #0x5a00, lsl #0
    movk w17, #0x262, lsl #16
    add w0, w2, w17
    b Lput_point_store
Lput_point_turned:
    add w1, w0, w2
    movz w17, #0xa600, lsl #0
    movk w17, #0xfd9d, lsl #16
    add w1, w1, w17
    sub w0, w0, w2
    movz w13, #0x5a00, lsl #0
    movk w13, #0x262, lsl #16
    add w0, w0, w13
Lput_point_store:
    asr w0, w0, #1
    asr w1, w1, #1
Lput_point_xy:
    ldr w2, [x28, #TC.save + 4]
    area x4, PV_X
    str w0, [x4, x2, lsl #2]
    area x4, PV_Y
    str w1, [x4, x2, lsl #2]
    add w2, w2, #1
    str w2, [x28, #TC.save + 4]
    ret

link_solid:
    mov w19, #0
Llink_solid_start:
    ldr w13, [x28, #TC.nsolid]
    cmp w19, w13
    b.hs Llink_solid_done
    area x4, SO_KIND
    ldr w12, [x4, x19, lsl #2]
    cmp w12, #0
    b.lt Llink_solid_start_next
    ldr w0, [x28, #TC.npoint]
    str w0, [x28, #TC.save + 4]
    ldr w0, [x4, x19, lsl #2]
    str w0, [x28, #TC.kind]
    mov w20, w19
    mov w23, #0
Llink_solid_walk:
    area x4, SO_KIND
    ldr w1, [x4, x20, lsl #2]
    mov w13, #-1
    str w13, [x4, x20, lsl #2]
    area x4, SO_A
    area x5, SO_B
    ldr w21, [x4, x20, lsl #2]
    ldr w22, [x5, x20, lsl #2]
    cbz w23, Llink_solid_forward
    mov w12, w21
    mov w21, w22
    mov w22, w12
Llink_solid_forward:
    area x4, SO_J
    ldr w1, [x4, x20, lsl #2]
    str x1, [sp, #-16]!
    mov w2, w21
    invoke put_point
    ldr w1, [sp]
    mov w2, w22
    invoke put_point
    ldr x1, [sp], #16
    add w1, w1, #1
    ldr w13, [x28, #TC.nlines]
    cmp w1, w13
    b.hs Llink_solid_finish
    address x4, x28, LINE_SOLID
    ldr w2, [x4, x1, lsl #2]
    add x16, x4, x1, lsl #2
    ldr w8, [x16, #4]
    area x4, SO_A
    area x5, SO_B
    mov w13, #1
    eor w23, w23, w13
    cmp w23, #0
    csel x5, x4, x5, eq
    area x4, SO_KIND
    movz w9, #0xffff, lsl #0
    movk w9, #0x7fff, lsl #16
    mov w10, #-1
Llink_solid_candidate:
    cmp w2, w8
    b.hs Llink_solid_picked
    ldr w0, [x28, #TC.kind]
    ldr w12, [x4, x2, lsl #2]
    cmp w12, w0
    b.ne Llink_solid_candidate_next
    ldr w0, [x5, x2, lsl #2]
    sub w0, w0, w22
    mov w1, w0
    negs w1, w1
    csel w1, w0, w1, mi
    cmp w1, w9
    csel w9, w1, w9, lt
    csel w10, w2, w10, lt
Llink_solid_candidate_next:
    add w2, w2, #1
    b Llink_solid_candidate
Llink_solid_picked:
    cmp w10, #0
    b.mi Llink_solid_finish
    add x16, x24, #solid_reach
    ldr w13, [x16]
    cmp w9, w13
    b.gt Llink_solid_finish
    mov w20, w10
    b Llink_solid_walk
Llink_solid_finish:
    ldr w4, [x28, #TC.npoint]
    ldr w2, [x28, #TC.save + 4]
    sub w2, w2, w4
    ldr w1, [x28, #TC.kind]
    add x0, x25, #role_width
    ldr d0, [x0, x1, lsl #3]
    ldr w12, [x28, #TC.layer]
    cbnz w12, Llink_solid_width
    ldr d29, [x25, #first_spacing]
    fsub d0, d0, d29
Llink_solid_width:
    fcvt s0, d0
    invoke add_path
Llink_solid_start_next:
    add w19, w19, #1
    b Llink_solid_start
Llink_solid_done:
    ret

link_sparse:
    mov w19, #0
Llink_sparse_start:
    ldr w13, [x28, #TC.nsparse]
    cmp w19, w13
    b.hs Llink_sparse_done
    area x4, SP_KIND
    ldr w12, [x4, x19, lsl #2]
    cmp w12, #0
    b.lt Llink_sparse_start_next
    ldr w0, [x28, #TC.npoint]
    str w0, [x28, #TC.save + 4]
    ldr w0, [x4, x19, lsl #2]
    str w0, [x28, #TC.kind]
    mov w20, w19
    mov w23, #0
Llink_sparse_walk:
    area x4, SP_KIND
    ldr w1, [x4, x20, lsl #2]
    mov w13, #-1
    str w13, [x4, x20, lsl #2]
    area x4, SP_A
    area x5, SP_B
    ldr w21, [x4, x20, lsl #2]
    ldr w22, [x5, x20, lsl #2]
    cbz w23, Llink_sparse_forward
    mov w12, w21
    mov w21, w22
    mov w22, w12
Llink_sparse_forward:
    area x4, SP_J
    ldr w1, [x4, x20, lsl #2]
    str x1, [sp, #-16]!
    mov w2, w21
    invoke put_point
    ldr w1, [sp]
    mov w2, w22
    invoke put_point
    ldr x1, [sp], #16
    add x16, x28, x20, lsl #2
    movz x17, #0x42c0, lsl #0
    movk x17, #0x1a8e, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    address x4, x28, LINE_SPARSE
    add x16, x4, x0, lsl #2
    ldr w2, [x16, #4]
    ldr w13, [x28, #TC.nsparse]
    cmp w2, w13
    b.hs Llink_sparse_finish
    add x16, x28, x2, lsl #2
    movz x17, #0x42c0, lsl #0
    movk x17, #0x1a8e, lsl #16
    add x16, x16, x17
    ldr w1, [x16]
    mov w2, w1
    sub w2, w2, w0
    ldr w0, [x25, #sparse_rate]
    mul x2, x2, x0
    lsr x2, x2, #1
    movz x13, #0x4000, lsl #16
    cmp x2, x13
    b.hs Llink_sparse_finish
    ldr w13, [x28, #TC.nlines]
    cmp w1, w13
    b.hs Llink_sparse_finish
    address x4, x28, LINE_SPARSE
    ldr w2, [x4, x1, lsl #2]
    add x16, x4, x1, lsl #2
    ldr w8, [x16, #4]
    area x4, SP_A
    area x5, SP_B
    mov w13, #1
    eor w23, w23, w13
    cmp w23, #0
    csel x5, x4, x5, eq
    area x4, SP_KIND
    movz w9, #0xffff, lsl #0
    movk w9, #0x7fff, lsl #16
    mov w10, #-1
Llink_sparse_candidate:
    cmp w2, w8
    b.hs Llink_sparse_picked
    ldr w0, [x28, #TC.kind]
    ldr w12, [x4, x2, lsl #2]
    cmp w12, w0
    b.ne Llink_sparse_candidate_next
    ldr w0, [x5, x2, lsl #2]
    sub w0, w0, w22
    mov w1, w0
    negs w1, w1
    csel w1, w0, w1, mi
    cmp w1, w9
    csel w9, w1, w9, lt
    csel w10, w2, w10, lt
Llink_sparse_candidate_next:
    add w2, w2, #1
    b Llink_sparse_candidate
Llink_sparse_picked:
    cmp w10, #0
    b.mi Llink_sparse_finish
    ldr w12, [x25, #pattern]
    cmp w12, #1
    b.eq Llink_sparse_finish
    ldr w12, [x28, #TC.dir]
    cmp w12, #2
    b.hs Llink_sparse_finish
    add x16, x24, #sparse_reach
    ldr w13, [x16]
    cmp w9, w13
    b.gt Llink_sparse_finish
    area x4, SP_IB
    area x5, SP_IA
    cmp w23, #0
    csel x4, x5, x4, eq
    ldr w0, [x4, x20, lsl #2]
    ldr w1, [x4, x10, lsl #2]
    invoke follow_edge
    cbz w0, Llink_sparse_finish
    mov w20, w10
    b Llink_sparse_walk
Llink_sparse_finish:
    ldr w4, [x28, #TC.npoint]
    ldr w2, [x28, #TC.save + 4]
    sub w2, w2, w4
    mov w1, #6
    add x0, x25, #role_width
    ldr d0, [x0, x1, lsl #3]
    fcvt s0, d0
    invoke add_path
Llink_sparse_start_next:
    add w19, w19, #1
    b Llink_sparse_start
Llink_sparse_done:
    ret

follow_edge:
    cmp w0, w1
    b.ne Lfollow_edge_apart
    cmp w0, #0
    b.mi Lfollow_edge_fail
    mov w0, #1
    ret
Lfollow_edge_apart:
    cmp w0, #0
    b.mi Lfollow_edge_fail
    cmp w1, #0
    b.mi Lfollow_edge_fail
    str x19, [sp, #-16]!
    str x20, [sp, #-16]!
    str x21, [sp, #-16]!
    str x22, [sp, #-16]!
    str x23, [sp, #-16]!
    str x10, [sp, #-16]!
    mov w21, w0
    mov w22, w1
    area x4, SP_J
    ldr w0, [x4, x20, lsl #2]
    ldr w13, [x28, #TC.jbase]
    add w0, w0, w13
    ldr w13, [x25, #line_step]
    mul w0, w0, w13
    scvtf d12, w0
    ldr w0, [x4, x10, lsl #2]
    ldr w13, [x4, x20, lsl #2]
    sub w0, w0, w13
    ldr w13, [x25, #line_step]
    mul w0, w0, w13
    scvtf d14, w0
    fadd d14, d14, d12
    ldr d29, [x24, #band_slack]
    fsub d12, d12, d29
    ldr d29, [x24, #band_slack]
    fadd d14, d14, d29
    str d12, [x28, #TC.band_lo]
    str d14, [x28, #TC.band_hi]
    ldr x4, [x28, #TC.src]
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    mov w19, #0
    ldr w20, [x4, #SET.nc]
Lfollow_edge_search:
    sub w2, w20, #1
    cmp w19, w2
    b.hs Lfollow_edge_owner
    add w2, w19, w20
    lsr w2, w2, #1
    ldr w12, [x10, x2, lsl #2]
    cmp w12, w21
    csel w20, w2, w20, hi
    csel w19, w2, w19, ls
    b Lfollow_edge_search
Lfollow_edge_owner:
    ldr w23, [x10, x19, lsl #2]
    ldr w11, [x11, x19, lsl #2]
    add w11, w11, w23
    cmp w22, w23
    b.lo Lfollow_edge_fail_pop
    cmp w22, w11
    b.hs Lfollow_edge_fail_pop
    ldr w2, [x28, #TC.save + 4]
    area x4, PV_X
    area x5, PV_Y
    sub w2, w2, #1
    ldr s10, [x4, x2, lsl #2]
    add x16, x5, x2, lsl #2
    ld1 {v10.s}[1], [x16]
    sxtl v10.2d, v10.2s
    scvtf v10.2d, v10.2d
    mov v0.16b, v10.16b
    movi v6.2d, #0
    movi v7.2d, #0
    movi v18.2d, #0
    movi v19.2d, #0
    mov w0, w21
    mov w1, #0
Lfollow_edge_ahead:
    add w0, w0, #1
    cmp w0, w11
    csel w0, w23, w0, eq
    ldr s2, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fsub v4.2d, v2.2d, v0.2d
    invoke Lfollow_edge_slope
    fadd d6, d6, d4
    mov v0.16b, v2.16b
    add w1, w1, #1
    ldr d29, [x24, #follow_limit]
    fcmp d6, d29
    b.gt Lfollow_edge_ahead_far
    cmp w0, w22
    b.ne Lfollow_edge_ahead
    b Lfollow_edge_ahead_done
Lfollow_edge_ahead_far:
    ldr d6, [x24, #plus_inf_d]
Lfollow_edge_ahead_done:
    mov w19, w1
    mov v0.16b, v10.16b
    movi v8.2d, #0
    movi v9.2d, #0
    movi v18.2d, #0
    movi v19.2d, #0
    mov w0, w21
    mov w1, #0
    add w20, w22, #1
    cmp w20, w11
    csel w20, w23, w20, eq
Lfollow_edge_back:
    ldr s2, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fsub v4.2d, v2.2d, v0.2d
    invoke Lfollow_edge_slope
    fadd d8, d8, d4
    mov v0.16b, v2.16b
    add w1, w1, #1
    ldr d29, [x24, #follow_limit]
    fcmp d8, d29
    b.gt Lfollow_edge_back_far
    cmp w0, w20
    b.eq Lfollow_edge_back_done
    cmp w0, w23
    csel w0, w11, w0, eq
    sub w0, w0, #1
    b Lfollow_edge_back
Lfollow_edge_back_far:
    ldr d8, [x24, #plus_inf_d]
Lfollow_edge_back_done:
    fminnm d4, d6, d8
    ldr d29, [x24, #follow_limit]
    fcmp d4, d29
    b.gt Lfollow_edge_fail_pop
    ldr w2, [x28, #TC.save + 4]
    fcmp d6, d8
    b.gt Lfollow_edge_emit_back
    mov w0, w21
Lfollow_edge_emit_ahead:
    add w0, w0, #1
    cmp w0, w11
    csel w0, w23, w0, eq
    ldr w1, [x8, x0, lsl #2]
    str w1, [x4, x2, lsl #2]
    ldr w1, [x9, x0, lsl #2]
    str w1, [x5, x2, lsl #2]
    add w2, w2, #1
    cmp w0, w22
    b.ne Lfollow_edge_emit_ahead
    b Lfollow_edge_emitted
Lfollow_edge_emit_back:
    mov w0, w21
Lfollow_edge_emit_back_next:
    ldr w1, [x8, x0, lsl #2]
    str w1, [x4, x2, lsl #2]
    ldr w1, [x9, x0, lsl #2]
    str w1, [x5, x2, lsl #2]
    add w2, w2, #1
    cmp w0, w20
    b.eq Lfollow_edge_emitted
    cmp w0, w23
    csel w0, w11, w0, eq
    sub w0, w0, #1
    b Lfollow_edge_emit_back_next
Lfollow_edge_emitted:
    str w2, [x28, #TC.save + 4]
    mov w0, #1
    b Lfollow_edge_out
Lfollow_edge_fail_pop:
    mov w0, #0
Lfollow_edge_out:
    ldr x10, [sp], #16
    ldr x23, [sp], #16
    ldr x22, [sp], #16
    ldr x21, [sp], #16
    ldr x20, [sp], #16
    ldr x19, [sp], #16
    ret
Lfollow_edge_fail:
    mov w0, #0
    ret
Lfollow_edge_slope:
    ext v12.16b, v2.16b, v2.16b, #8
    fadd d14, d12, d2
    ldr w12, [x28, #TC.dir]
    cbnz w12, Lfollow_edge_band
    fsub d14, d12, d2
    ldr d29, [x24, #bias_d]
    fadd d14, d14, d29
Lfollow_edge_band:
    ldr d29, [x28, #TC.band_lo]
    fcmp d14, d29
    b.lt Lfollow_edge_stray
    ldr d29, [x28, #TC.band_hi]
    fcmp d14, d29
    b.gt Lfollow_edge_stray
    ext v12.16b, v4.16b, v4.16b, #8
    fadd d14, d4, d12
    fsub d16, d12, d4
    ldr q29, [x24, #abs_mask]
    and v14.16b, v14.16b, v29.16b
    ldr q29, [x24, #abs_mask]
    and v16.16b, v16.16b, v29.16b
    ldr w12, [x28, #TC.dir]
    cbz w12, Lfollow_edge_sloped
    mov v12.16b, v14.16b
    mov v14.16b, v16.16b
    mov v16.16b, v12.16b
Lfollow_edge_sloped:
    fmul v4.2d, v4.2d, v4.2d
    faddp v4.2d, v4.2d, v4.2d
    fsqrt d4, d4
    ldr d29, [x24, #flat_ratio]
    fmul d14, d14, d29
    fcmp d16, d14
    b.ge Lfollow_edge_steep
    fadd d18, d18, d4
    ldr d29, [x24, #flat_limit]
    fcmp d18, d29
    b.le Lfollow_edge_steep
    ldr d29, [x24, #follow_limit]
    fadd d4, d4, d29
Lfollow_edge_steep:
    ret
Lfollow_edge_stray:
    ldr d4, [x24, #plus_inf_d]
    ret
