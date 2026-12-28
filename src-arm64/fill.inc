add_loops:
    str w1, [x28, #TC.save]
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
    add x16, x24, #int_min
    ld1r {v0.4s}, [x16]
    mov v1.16b, v0.16b
    movi v16.2d, #0xffffffffffffffff
    mov v17.16b, v16.16b
    ldp q14, q15, [x24]
    dup v6.4s, w22
    add v7.4s, v6.4s, v15.4s
    add v6.4s, v6.4s, v14.4s
    movi v2.4s, #8
    dup v3.4s, w23
    mov w5, w22
Ladd_loops_aligned:
    add x16, x9, x5, lsl #2
    ldp q28, q29, [x16]
    add x16, x8, x5, lsl #2
    ldp q30, q31, [x16]
    shl v28.4s, v28.4s, #1
    shl v29.4s, v29.4s, #1
    sub v28.4s, v28.4s, v30.4s
    sub v29.4s, v29.4s, v31.4s
    cmgt v4.4s, v28.4s, v0.4s
    cmgt v5.4s, v29.4s, v1.4s
    cmgt v12.4s, v3.4s, v6.4s
    cmgt v13.4s, v3.4s, v7.4s
    and v4.16b, v4.16b, v12.16b
    and v5.16b, v5.16b, v13.16b
    bit v0.16b, v28.16b, v4.16b
    bit v1.16b, v29.16b, v5.16b
    bit v16.16b, v6.16b, v4.16b
    bit v17.16b, v7.16b, v5.16b
    add v6.4s, v6.4s, v2.4s
    add v7.4s, v7.4s, v2.4s
    add w5, w5, #8
    cmp w5, w23
    b.lo Ladd_loops_aligned
    smax v2.4s, v0.4s, v1.4s
    smaxv s2, v2.4s
    dup v2.4s, v2.s[0]
    cmeq v0.4s, v0.4s, v2.4s
    cmeq v1.4s, v1.4s, v2.4s
    orn v16.16b, v16.16b, v0.16b
    orn v17.16b, v17.16b, v1.16b
    umin v16.4s, v16.4s, v17.4s
    uminv s16, v16.4s
    fmov w1, s16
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
    ldr w1, [x28, #TC.save]
    ldr s0, [x28, #TC.save + 4]
    invoke add_path
    b Ladd_loops_contour
Ladd_loops_done:
    ret

coverage:
    mov w2, #0
    ldp x1, x8, [x3]
    cbnz x1, Lcoverage_pair
    cbz x4, Lcoverage_done
    ldr w1, [x28, #TC.save + 24]
    ldp w13, w5, [x4]
    sub w1, w1, w13
    cmp w1, w5
    b.hs Lcoverage_done
    add x5, x4, x5, lsl #2
    add x5, x5, #12
    add x16, x4, x1, lsl #2
    ldp w1, w8, [x16, #8]
    add x1, x5, x1, lsl #2
    add x8, x5, x8, lsl #2
    stp x1, x8, [x3]
Lcoverage_pair:
    cmp x1, x8
    b.hs Lcoverage_done
    ldp w9, w10, [x1]
    cmp w10, w0
    b.gt Lcoverage_found
    add x1, x1, #8
    str x1, [x3]
    b Lcoverage_pair
Lcoverage_found:
    cmp w9, w11
    b.ge Lcoverage_done
    cmp w9, w0
    b.gt Lcoverage_air
    cmp w10, w11
    csel w11, w10, w11, lt
    mov w2, #1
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
    area_add x16, x16, CORE_AXIS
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
    add x3, x28, #TC.cover_below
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
    add x3, x28, #TC.cover_above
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
    add x3, x28, #TC.cover_near
    ldr x4, [x28, #TC.near_top]
    invoke coverage
    cbz w2, Lput_solid_solid
    add x3, x28, #TC.cover_far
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
    add x3, x28, #TC.cover_below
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
    sub w10, w10, w11
    lsr w10, w10, #1
    ldr w13, [x28, #TC.anchor]
    cmp w10, w13
    csel w10, w13, w10, hi
    add w11, w11, w10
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
    movz w13, #0x1, lsl #16
    movk w13, #0xf000, lsl #0
    cmp w1, w13
    b.hi too_complex
    ldr w12, [x28, #TC.scoring]
    cbnz w12, Lput_solid_new
    ldr w13, [sp, #48]
    cmp w0, w13
    b.eq Lput_solid_new
    cbz w1, Lput_solid_new
    add x16, x28, x1, lsl #2
    area_add x16, x16, SO_B-4
    ldr w13, [x16]
    cmp w0, w13
    b.ne Lput_solid_new
    add x16, x28, x1, lsl #2
    area_add x16, x16, SO_KIND-4
    ldr w13, [x16]
    cmp w5, w13
    b.eq Lput_solid_combine
    cmp w5, #7
    b.hs Lput_solid_new
    cmp w13, #7
    b.hs Lput_solid_new
    ldr w12, [x28, #TC.anchor]
    cmp w5, #4
    b.eq Lput_solid_right_solid
    cmp w13, #4
    b.ne Lput_solid_new
    area x4, SO_A-4
    ldr w13, [x4, x1, lsl #2]
    sub w13, w0, w13
    cmp w13, w12, lsl #1
    b.hi Lput_solid_new
    str w5, [x16]
    b Lput_solid_combine
Lput_solid_right_solid:
    sub w13, w11, w0
    cmp w13, w12, lsl #1
    b.hi Lput_solid_new
Lput_solid_combine:
    area x4, SO_B-4
    str w11, [x4, x1, lsl #2]
    ldr w13, [x28, #TC.save + 92]
    cmp w11, w13
    b.ne Lput_solid_advance
    area x4, SO_IB-4
    ldr w13, [x4, x1, lsl #2]
    and w13, w13, #1
    str w13, [x4, x1, lsl #2]
    b Lput_solid_advance
Lput_solid_new:
    add x16, x28, x1, lsl #2
    area_add x16, x16, SO_A
    str w0, [x16]
    add x16, x28, x1, lsl #2
    area_add x16, x16, SO_B
    str w11, [x16]
    add x16, x28, x1, lsl #2
    area_add x16, x16, SO_KIND
    str w5, [x16]
    add x16, x28, x1, lsl #2
    area_add x16, x16, SO_J
    str w20, [x16]
    ldr w5, [x28, #TC.owner]
    add x16, x28, x1, lsl #2
    area_add x16, x16, SO_IA
    str w5, [x16]
    ldr w12, [x28, #TC.scoring]
    cbnz w12, Lput_solid_held
    ldr w13, [x28, #TC.save + 100]
    cmp w0, w13
    cset w2, ne
    ldr w13, [x28, #TC.save + 92]
    cmp w11, w13
    orr w13, w2, #2
    csel w2, w2, w13, eq
Lput_solid_held:
    add x16, x28, x1, lsl #2
    area_add x16, x16, SO_IB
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
    ldr w12, [x28, #TC.grounded]
    ldr w13, [x25, #supports]
    orr w12, w12, w13
    cbnz w12, Lput_sparse_transition
    ldr w12, [x25, #sparse_rate]
    mov w13, #0x10000000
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
    b Lput_sparse_skip
Lput_sparse_transition:
    ldr w12, [x25, #sparse_rate]
    mov w13, #0x20000000
    cmp w12, w13
    b.hs Lput_sparse_base
    ldrb w12, [x28, #TC.save + 24]
    tst w12, #1
    cset w12, eq
    strb w12, [x28, #TC.save + 29]
    b.ne Lput_sparse_clip
Lput_sparse_skip:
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
    add x3, x28, #TC.cover_next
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
    movk w13, #0x1, lsl #16
    cmp w1, w13
    b.hi too_complex
    area x4, SP_A
    str w0, [x4, x1, lsl #2]
    area x4, SP_B
    str w11, [x4, x1, lsl #2]
    area x4, SP_J
    str w20, [x4, x1, lsl #2]
    ldr w12, [x28, #TC.pass]
    cmp w12, #2
    b.eq Lput_sparse_stored
    area x4, SP_IA
    str w10, [x4, x1, lsl #2]
    area x4, SP_IB
    str w2, [x4, x1, lsl #2]
    area x4, SP_KIND
    str wzr, [x4, x1, lsl #2]
Lput_sparse_stored:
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
    mov x13, #LAYER_size
    mul x21, x21, x13
    mov x13, #LAYER_size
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
    str x21, [x28, #TC.home]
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
Lprepare_axes_next:
    add x21, x21, #LAYER_size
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
    area_add x16, x16, CORE_AXIS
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
    invoke fit_bridge_rows
    invoke link_solid
    b Lfill_extra
Lfill_normal:
    ldr x4, [x28, #TC.core]
    ldr w0, [x28, #TC.direction]
    invoke Lfill_pass
    ldr w12, [x28, #TC.npoint]
    ldr w13, [x28, #TC.npath]
    str w12, [x28, #TC.save + 176]
    str w13, [x28, #TC.save + 180]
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
    ldr w12, [x28, #TC.nsparse]
    ldr w13, [x28, #TC.nsolid]
    cmp w13, #0
    cinc w12, w12, eq
    str w12, [x28, #TC.save + 184]
    invoke link_sparse
    invoke wave_plan
    mov w13, #2
    str w13, [x28, #TC.pass]
    ldr x4, [x28, #TC.core]
    ldr w0, [x28, #TC.wave_axis]
    invoke Lfill_pass
    str wzr, [x28, #TC.pass]
    ldr w12, [x28, #TC.save + 184]
    cbnz w12, gyroid
    ldr w12, [x28, #TC.grounded]
    cbz w12, gyroid
    ldr w12, [x28, #TC.nsparse]
    cbz w12, Lfill_done
    ldr w12, [x28, #TC.npath]
    str x12, [sp, #-16]!
    invoke gyroid
    ldr x12, [sp], #16
    ldr w13, [x28, #TC.npath]
    cmp w12, w13
    b.ne Lfill_done
    ldr w12, [x28, #TC.save + 176]
    ldr w13, [x28, #TC.save + 180]
    str w12, [x28, #TC.npoint]
    str w13, [x28, #TC.npath]
    mov w13, #3
    str w13, [x28, #TC.pass]
    ldr x4, [x28, #TC.core]
    ldr w0, [x28, #TC.direction]
    invoke Lfill_pass
    b link_solid
Lfill_done:
    ret
Lfill_pass:
    str x4, [x28, #TC.src]
    mov w13, #1
    str w13, [x28, #TC.with_ids]
    invoke hatch
    str wzr, [x28, #TC.with_ids]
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
    mov w14, #LAYER_size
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
    mov w14, #LAYER_size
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
    add x16, x5, x8, lsl #5
    ldp w12, w13, [x10]
    stp w12, w13, [x16]
    add x12, x10, x13, lsl #2
    add x12, x12, #12
    stp x10, x12, [x16, #8]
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
    mov w14, #LAYER_size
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
    add x16, x5, x8, lsl #5
    ldp w12, w13, [x10]
    stp w12, w13, [x16]
    add x12, x10, x13, lsl #2
    add x12, x12, #12
    stp x10, x12, [x16, #8]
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
    ldr w13, [x28, #TC.pass]
    cmp w13, #3
    b.ne Lfill_classified
    str wzr, [x28, #TC.pass]
    mov w9, #1
Lfill_classified:
    add x16, x24, #shell_anchor
    ldr w13, [x16]
    str w13, [x28, #TC.save + 104]
    cbnz w9, Lfill_footprint_done
    ldr w12, [x25, #opt_top]
    cbz w12, Lfill_footprint_done
    ldr w15, [x25, #opt_walls]
    ldr w12, [x28, #TC.pass]
    cmp w12, #2
    b.ne Lfill_footprint
    ldr w13, [x28, #TC.anchor]
    mov w12, #10000
    add w13, w13, w12
    str w13, [x28, #TC.save + 104]
    ldr w13, [x25, #axis_step]
    mov w12, #5000
    madd w15, w15, w13, w12
    mov w12, #10000
    udiv w15, w15, w12
Lfill_footprint:
    ldr x10, [x28, #TC.save + 40]
    ldp w12, w13, [x10]
    add x16, x5, x8, lsl #5
    add x14, x10, x13, lsl #2
    add x14, x14, #12
    add w11, w12, w15
    sub w12, w12, w15
    stp w11, w13, [x16]
    stp x10, x14, [x16, #8]
    stp w12, w13, [x16, #32]
    stp x10, x14, [x16, #40]
    add w8, w8, #2
Lfill_footprint_done:
    str w8, [x28, #TC.save + 56]
    str w9, [x28, #TC.save + 60]
    str wzr, [x28, #TC.save + 84]
    ldr w12, [x28, #TC.pass]
    ldr w13, [x25, #pattern]
    cmp w13, #2
    cset w14, eq
    mov w15, #0
    cmp w12, #2
    b.eq Lfill_idle_set
    mov w15, #-1
    cbnz w12, Lfill_idle_set
    ldr w12, [x25, #opt_top]
    cbz w12, Lfill_idle_set
    ldr w12, [x28, #TC.grounded]
    ldr w11, [x25, #supports]
    orr w12, w12, w11
    ldr w11, [x25, #sparse_rate]
    cbz w12, Lfill_idle_air
    lsr w11, w11, #29
    cbnz w11, Lfill_idle_rate
    mov w15, #0x55555555
    b Lfill_idle_set
Lfill_idle_air:
    lsr w11, w11, #28
    cbnz w11, Lfill_idle_rate
    cmp w13, #1
    mov w15, #0xeeeeeeee
    mov w12, #0xaaaaaaaa
    csel w15, w12, w15, eq
    b Lfill_idle_set
Lfill_idle_rate:
    mov w14, #0
Lfill_idle_set:
    str w15, [x28, #TC.idle_mask]
    str w14, [x28, #TC.idle_all]
    mov w20, #0
    ldr q16, [x24]
    movi v17.2d, #0x00000000ffffffff
    movi v18.4s, #4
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
    add x16, x4, x20, lsl #2
    ldp w21, w22, [x16]
    sub w22, w22, w21
    lsr w22, w22, #1
    cbz w22, Lfill_line_next
    area x4, CROSS_SORT
    add x21, x4, x21, lsl #3
    area x8, IV_A
    area x10, IW_A
    mov w19, #0
    ldr w12, [x28, #TC.save + 60]
    cbnz w12, Lfill_bare
    ldr w12, [x28, #TC.pass]
    cmp w12, #1
    b.ne Lfill_load_inner
    ldrb w12, [x28, #TC.save + 28]
    cbnz w12, Lfill_inner_done
Lfill_load_inner:
    mov x16, x21
    mov x12, x8
    mov w1, w22
Lfill_load:
    ldr w2, [x16, #4]
    ldr w13, [x16, #12]
    add x16, x16, #16
    cmp w2, w13
    b.ge Lfill_load_skip
    stp w2, w13, [x12], #8
    add w19, w19, #1
Lfill_load_skip:
    subs w1, w1, #1
    b.ne Lfill_load
    cbz w19, Lfill_inner_done
    address x6, x28, SCRATCH
    mov w7, #0
    ldr w12, [x28, #TC.save + 84]
    area x17, IV_RANK
    cmp w19, w12
    csel x17, x17, xzr, ls
    ldr w15, [x28, #TC.save + 56]
    ldr w14, [x28, #TC.save + 24]
Lfill_neighbour:
    cmp w7, w15
    b.hs Lfill_inner_done
    add x16, x6, x7, lsl #5
    add w7, w7, #1
    ldp w13, w5, [x16]
    sub w1, w14, w13
    cmp w1, w5
    b.hs Lfill_empty
    ldp x4, x5, [x16, #8]
    add x16, x4, x1, lsl #2
    ldp w23, w0, [x16, #8]
    cmp w23, w0
    b.hs Lfill_empty
    add x0, x5, x0, lsl #2
    add x5, x5, x23, lsl #2
    sub x2, x0, x5
    bic x2, x2, #7
    add x0, x5, x2
    mov x12, x8
    mov w1, w19
    cbz x17, Lfill_rank
    mov x4, x17
Lfill_inside:
    ldr w3, [x4], #4
    ldp w9, w11, [x12], #8
    cmp x3, x2
    b.hs Lfill_rank_resume
    add x13, x5, x3
    ldp w16, w13, [x13]
    cmp w16, w9
    ccmp w11, w13, #0, le
    b.gt Lfill_rank_resume
    subs w1, w1, #1
    b.ne Lfill_inside
    b Lfill_neighbour
Lfill_rank_resume:
    sub x4, x4, #4
    sub x12, x12, #8
    mov x16, x5
    cmp x4, x17
    b.eq Lfill_rank_own
    ldr w3, [x4, #-4]
    add x16, x5, x3
    b Lfill_rank_own
Lfill_rank:
    area x17, IV_RANK
    mov x4, x17
    mov x16, x5
Lfill_rank_own:
    ldp w9, w11, [x12], #8
Lfill_rank_step:
    cmp x16, x0
    b.hs Lfill_clip
    ldp w3, w13, [x16], #8
    cmp w13, w9
    b.le Lfill_rank_step
    cmp w3, w9
    ccmp w11, w13, #0, le
    b.gt Lfill_clip
    sub x16, x16, #8
    sub x3, x16, x5
    str w3, [x4], #4
    subs w1, w1, #1
    b.ne Lfill_rank_own
    str w19, [x28, #TC.save + 84]
    b Lfill_neighbour
Lfill_clip:
    mov x17, #0
    str wzr, [x28, #TC.save + 84]
    add x1, x8, x19, lsl #3
    sub x12, x0, x5
    cmp x12, x19, lsl #3
    b.ne Lfill_merge_lists
    lsl w9, w19, #1
    sub w9, w9, #1
    mov x12, x8
    mov x13, x5
    mov x4, x10
    dup v6.4s, w9
    sub v6.4s, v6.4s, v16.4s
    movi v7.2d, #0xffffffffffffffff
Lfill_aligned:
    ldr q0, [x12]
    ldr q1, [x13]
    ldur q2, [x12, #4]
    ldur q3, [x13, #4]
    add x12, x12, #16
    add x13, x13, #16
    smin v4.4s, v0.4s, v1.4s
    smax v5.4s, v0.4s, v1.4s
    smin v2.4s, v2.4s, v3.4s
    add v2.4s, v2.4s, v17.4s
    cmge v2.4s, v2.4s, v5.4s
    cmle v3.4s, v6.4s, #0
    orr v2.16b, v2.16b, v3.16b
    and v7.16b, v7.16b, v2.16b
    bif v5.16b, v4.16b, v17.16b
    str q5, [x4], #16
    sub v6.4s, v6.4s, v18.4s
    subs w9, w9, #4
    b.gt Lfill_aligned
    uminv s7, v7.4s
    fmov w12, s7
    cbz w12, Lfill_merge_lists
    mov x12, x8
    mov x8, x10
    mov x10, x12
    b Lfill_neighbour
Lfill_merge_lists:
    mov x12, x8
    mov x4, x10
    ldp w9, w11, [x12], #8
    ldp w2, w13, [x5], #8
Lfill_cross:
    cmp w13, w9
    b.le Lfill_adv_nb
    cmp w11, w2
    b.le Lfill_adv_own
    cmp w9, w2
    csel w3, w2, w9, lt
    cmp w11, w13
    b.lt Lfill_ov_own
    cmp w13, w3
    b.le Lfill_adv_nb
    stp w3, w13, [x4], #8
    cmp x5, x0
    b.hs Lfill_crossed
    ldp w2, w13, [x5], #8
    b Lfill_cross
Lfill_ov_own:
    stp w3, w11, [x4], #8
    cmp x12, x1
    b.hs Lfill_crossed
    ldp w9, w11, [x12], #8
    b Lfill_cross
Lfill_adv_nb:
    cmp x5, x0
    b.hs Lfill_crossed
    ldp w2, w13, [x5], #8
    b Lfill_cross
Lfill_adv_own:
    cmp x12, x1
    b.hs Lfill_crossed
    ldp w9, w11, [x12], #8
    b Lfill_cross
Lfill_crossed:
    sub x4, x4, x10
    lsr w19, w4, #3
    mov x12, x8
    mov x8, x10
    mov x10, x12
    cbnz w19, Lfill_neighbour
Lfill_empty:
    mov w19, #0
    b Lfill_inner_done
Lfill_bare:
    ldr w12, [x28, #TC.scoring]
    cbz w12, Lfill_inner_done
    ldr x4, [x28, #TC.save + 48]
    cbz x4, Lfill_inner_done
    ldp w1, w2, [x4]
    ldr w3, [x28, #TC.save + 24]
    sub w3, w3, w1
    cmp w3, w2
    b.hs Lfill_inner_done
    add x5, x4, x2, lsl #2
    add x5, x5, #12
    add x4, x4, x3, lsl #2
    ldp w1, w2, [x4, #8]
    eor w3, w1, w2
    tbnz w3, #0, Lfill_inner_done
    add x4, x5, x1, lsl #2
    add x5, x5, x2, lsl #2
    mov x6, x21
    mov w7, w22
Lfill_held:
    ldp w1, w2, [x6]
    ldr w3, [x6, #12]
    add x6, x6, #16
    add x16, x28, x1, lsl #2
    area_add x16, x16, CORE_ID
    ldr w1, [x16]
    add x16, x28, x1, lsl #2
    area_add x16, x16, CORE_OWNER
    ldr w1, [x16]
    tbnz w1, #31, Lfill_inner_done
Lfill_below_pair:
    cmp x4, x5
    b.hs Lfill_inner_done
    ldp w12, w13, [x4], #8
    cmp w13, w2
    b.le Lfill_below_pair
    cmp w12, w2
    ccmp w3, w13, #0, le
    b.gt Lfill_inner_done
    sub x4, x4, #8
    subs w7, w7, #1
    b.ne Lfill_held
    b Lfill_line_next
Lfill_inner_done:
    str x8, [x28, #TC.save + 72]
    str w19, [x28, #TC.save + 88]
    mov w23, #0
    str wzr, [x28, #TC.owner]
    str xzr, [x28, #TC.cover_below]
    str xzr, [x28, #TC.cover_above]
    str xzr, [x28, #TC.cover_near]
    str xzr, [x28, #TC.cover_far]
    str xzr, [x28, #TC.cover_next]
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
    area_add x16, x16, CORE_ID
    ldr w0, [x16]
    add x16, x28, x0, lsl #2
    area_add x16, x16, CORE_OWNER
    ldr w1, [x16]
    cmp w1, #0
    b.pl Lfill_owner
    ldr w1, [x28, #TC.owner]
    add x16, x28, x0, lsl #2
    area_add x16, x16, CORE_OWNER
    str w1, [x16]
Lfill_owner:
    str w1, [x28, #TC.owner]
    add x16, x28, x1
    area_add x16, x16, CORE_SMALL
    ldrb w0, [x16]
    str w0, [x28, #TC.small]
    cbnz w0, Lfill_interval_end
Lfill_sub:
    ldr x5, [x28, #TC.save + 72]
    ldr w13, [x28, #TC.save + 88]
    cmp w23, w13
    b.hs Lfill_interval_end
    add x16, x5, x23, lsl #3
    ldp w0, w11, [x16]
    ldr w13, [x28, #TC.save + 100]
    cmp w0, w13
    b.ge Lfill_current
    add w23, w23, #1
    b Lfill_sub
Lfill_current:
    ldr w13, [x28, #TC.save + 92]
    cmp w0, w13
    b.ge Lfill_interval_end
    add w23, w23, #1
    cmp w11, w13
    ccmp w0, w8, #0, eq
    b.ne Lfill_merge
    ldr w1, [x28, #TC.idle_mask]
    ldr w12, [x28, #TC.idle_all]
    ldrb w13, [x28, #TC.save + 28]
    orr w12, w12, w13
    ldr w13, [x28, #TC.save + 24]
    lsr w1, w1, w13
    tst w1, w12
    b.ne Lfill_interval_next
Lfill_merge:
    ldr w13, [x28, #TC.save + 88]
    cmp w23, w13
    b.hs Lfill_last_inner
    add x16, x5, x23, lsl #3
    ldp w1, w12, [x16]
    ldr w13, [x28, #TC.save + 92]
    cmp w1, w13
    b.ge Lfill_last_inner
    sub w1, w1, w11
    add x16, x24, #shell_least
    ldr w13, [x16]
    cmp w1, w13
    b.ge Lfill_not_last
    mov w11, w12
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
    ldr w13, [x28, #TC.save + 104]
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
    ldr w13, [x28, #TC.save + 104]
    add w0, w0, w13
Lfill_sized:
    sub w1, w11, w0
    ldr w12, [x28, #TC.grounded]
    cbz w12, Lfill_cantilever
    ldr w13, [x28, #TC.anchor]
    cmp w1, w13
    b.ge Lfill_cantilever
    ldr w13, [x28, #TC.save + 100]
    cmp w0, w13
    b.ne Lfill_sub
    ldr w13, [x28, #TC.save + 92]
    cmp w11, w13
    b.ne Lfill_sub
Lfill_cantilever:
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

fit_bridge_rows:
    ldr w0, [x28, #TC.dir]
    cmp w0, #2
    b.lo Lfit_rows_done
    ldr w4, [x25, #axis_step]
    ldr w5, [x28, #TC.jbase]
    mul w5, w5, w4
    str w5, [x28, #TC.save + 108]
    str w4, [x28, #TC.save + 112]
    ldr w12, [x28, #TC.nlines]
    cbz w12, Lfit_rows_done
    ldr x5, [x28, #TC.core]
    ldr w1, [x5, #SET.nc]
    cmp w1, #1
    b.ne Lfit_rows_done
    ldr x1, [x5, #SET.cn]
    ldr w1, [x1]
    cmp w1, #4
    b.ne Lfit_rows_done
    ldr x1, [x5, #SET.cs]
    eor w0, w0, #3
    ldr x5, [x5, x0, lsl #3]
    ldr w1, [x1]
    add x5, x5, x1, lsl #2
    ldp w10, w0, [x5]
    ldp w11, w2, [x5, #8]
    cswap w10, w11, w13
    cswap w0, w2, w13
    sub w0, w0, w10
    sub w2, w2, w11
    add w0, w0, #100
    add w2, w2, #100
    cmp w0, #200
    b.hi Lfit_rows_done
    cmp w2, #200
    b.hi Lfit_rows_done
    address x6, x28, LINE_SOLID
    ldr w8, [x6, #4]
    ldr w9, [x28, #TC.nsolid]
    cbz w8, Lfit_rows_done
    umull x0, w8, w12
    cmp x0, x9
    b.ne Lfit_rows_done
    area x19, SO_KIND
    area x20, SO_IB
    mov w1, w8
Lfit_rows_bridge:
    sub w1, w1, #1
    ldr w0, [x19, x1, lsl #2]
    cmp w0, #7
    b.ne Lfit_rows_next
    ldr w0, [x20, x1, lsl #2]
    cmp w0, #3
    b.eq Lfit_rows_verify
Lfit_rows_next:
    cbnz w1, Lfit_rows_bridge
    ret
Lfit_rows_verify:
    area x21, SO_J
    area x22, SO_A
    area x23, SO_B
    mov w1, #0
    mov w5, w8
    cmp w5, w9
    b.eq Lfit_rows_measure
Lfit_rows_repeat:
    ldr w0, [x21, x1, lsl #2]
    ldr w2, [x21, x5, lsl #2]
    add w0, w0, #1
    cmp w0, w2
    b.ne Lfit_rows_done
    ldr w0, [x22, x1, lsl #2]
    ldr w2, [x22, x5, lsl #2]
    cmp w0, w2
    b.ne Lfit_rows_done
    ldr w0, [x23, x1, lsl #2]
    ldr w2, [x23, x5, lsl #2]
    cmp w0, w2
    b.ne Lfit_rows_done
    ldr w0, [x19, x1, lsl #2]
    ldr w2, [x19, x5, lsl #2]
    cmp w0, w2
    b.ne Lfit_rows_done
    ldr w0, [x20, x1, lsl #2]
    ldr w2, [x20, x5, lsl #2]
    cmp w0, w2
    b.ne Lfit_rows_done
    add w1, w1, #1
    add w5, w5, #1
    cmp w5, w9
    b.lo Lfit_rows_repeat
Lfit_rows_measure:
    sub w11, w11, w10
    add w0, w4, w4, lsl #2
    cmp w11, w0, lsr #2
    b.lo Lfit_rows_done
    add w0, w11, w4
    sub w0, w0, #1
    udiv w0, w0, w4
    cmp w0, w12
    b.eq Lfit_rows_pitch
    sub w0, w0, #1
    cmp w0, w12
    b.ne Lfit_rows_done
    add w0, w9, w8
    mov w2, #131072
    sub w2, w2, #64
    cmp w0, w2
    b.hi Lfit_rows_done
    area x7, SO_IA
Lfit_rows_append:
    ldr w0, [x22, x1, lsl #2]
    str w0, [x22, x5, lsl #2]
    ldr w0, [x23, x1, lsl #2]
    str w0, [x23, x5, lsl #2]
    ldr w0, [x19, x1, lsl #2]
    str w0, [x19, x5, lsl #2]
    ldr w0, [x20, x1, lsl #2]
    str w0, [x20, x5, lsl #2]
    ldr w0, [x7, x1, lsl #2]
    str w0, [x7, x5, lsl #2]
    str w12, [x21, x5, lsl #2]
    add w1, w1, #1
    add w5, w5, #1
    cmp w1, w9
    b.lo Lfit_rows_append
    add w12, w12, #1
    str w12, [x28, #TC.nlines]
    str w5, [x28, #TC.nsolid]
    str w5, [x6, x12, lsl #2]
Lfit_rows_pitch:
    ldr d0, [x25, #space_inner]
    ldr d1, [x25, #arg_height]
    fmul d0, d0, d1
    ldr d1, [x24, #pi]
    fdiv d0, d0, d1
    fsqrt d0, d0
    ldr d1, [x25, #step_fill]
    fadd d0, d0, d1
    fadd d0, d0, d0
    ldr d1, [x25, #width_inner]
    ldr w0, [x25, #opt_walls]
    cmp w0, #1
    b.ne Lfit_rows_inner
    ldr d1, [x25, #width_outer]
Lfit_rows_inner:
    fsub d0, d0, d1
    ldr d1, [x24, #units]
    fmul d0, d0, d1
    fcvtns w0, d0
    add w0, w0, w11
    add w1, w12, #1
    add w0, w0, w1, lsr #1
    udiv w0, w0, w1
    str w0, [x28, #TC.save + 112]
    sub w12, w12, #1
    msub w11, w12, w0, w11
    add w10, w10, w11, asr #1
    str w10, [x28, #TC.save + 108]
Lfit_rows_done:
    ret

put_point:
    ldr w12, [x28, #TC.dir]
    cmp w12, #2
    b.lo Lput_point_diagonal
    ldr w13, [x28, #TC.save + 112]
    ldr w0, [x28, #TC.save + 108]
    madd w0, w1, w13, w0
    mov w1, w2
    ldr w12, [x28, #TC.dir]
    cmp w12, #3
    b.eq Lput_point_xy
    mov w12, w1
    mov w1, w0
    mov w0, w12
    b Lput_point_xy
Lput_point_diagonal:
    ldr w0, [x28, #TC.jbase]
    add w0, w0, w1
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
    strb wzr, [x28, #TC.save + 168]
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
    ldr w1, [x28, #TC.save + 4]
    area x6, PV_ROLE-1
    strb wzr, [x6, x1]
    area x4, SO_IA
    str w1, [x4, x20, lsl #2]
    area x4, SO_KIND
    ldr w13, [x28, #TC.npath]
    mvn w13, w13
    str w13, [x4, x20, lsl #2]
    lsl w2, w23, #1
    sub w2, w2, #1
    add w0, w20, w2
    ldr w12, [x28, #TC.nsolid]
    cmp w0, w12
    b.hs Llink_solid_connect
    add w2, w2, w10
    area x4, SO_IB
    add w12, w23, w10, lsl #1
    mvn w12, w12
    str w12, [x4, x20, lsl #2]
    add w12, w23, w2, lsl #1
    mvn w12, w12
    eor w12, w12, #1
    ldr w13, [x4, x0, lsl #2]
    cmp w12, w13
    b.ne Llink_solid_connect
    area x4, SO_A
    cbnz w23, Llink_solid_other
    area x4, SO_B
Llink_solid_other:
    ldr w12, [x4, x0, lsl #2]
    cmp w22, w12
    b.ne Llink_solid_connect
    ldr w12, [x5, x10, lsl #2]
    ldr w13, [x4, x2, lsl #2]
    cmp w12, w13
    b.ne Llink_solid_connect
    ldr w12, [x28, #TC.kind]
    cmp w12, #15
    b.ne Llink_solid_later
    area x4, SO_KIND
    ldr w13, [x4, x0, lsl #2]
    mvn w13, w13
    area x4, PA_R
    ldr w12, [x4, x13, lsl #2]
    cmp w12, #15
    b.eq Llink_solid_later
    area x4, PA_SPLIT
    mov w12, #4
    strb w12, [x4, x13]
    area x4, SO_IA
    ldr w13, [x4, x0, lsl #2]
    mov w12, #1
    strb w12, [x6, x13]
    b Llink_solid_connect
Llink_solid_later:
    mov w12, #1
    strb w12, [x6, x1]
    mov w12, #4
    strb w12, [x28, #TC.save + 168]
Llink_solid_connect:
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
    ldrb w12, [x28, #TC.save + 168]
    area x16, PA_SPLIT-1
    strb w12, [x16, x0]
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
    area_add x16, x16, SP_J
    ldr w0, [x16]
    address x4, x28, LINE_SPARSE
    add x16, x4, x0, lsl #2
    ldr w2, [x16, #4]
    ldr w13, [x28, #TC.nsparse]
    cmp w2, w13
    b.hs Llink_sparse_finish
    add x16, x28, x2, lsl #2
    area_add x16, x16, SP_J
    ldr w1, [x16]
    mov w2, w1
    sub w2, w2, w0
    sub w2, w2, #1
    ldr w0, [x25, #sparse_rate]
    mul x2, x2, x0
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
    ldr w2, [x5, x10, lsl #2]
    area x4, SP_J
    ldr w0, [x4, x20, lsl #2]
    ldr w1, [x4, x10, lsl #2]
    address x4, x28, LINE_SOLID
    add x16, x4, x0, lsl #2
    ldr w0, [x16, #4]
    ldr w1, [x4, x1, lsl #2]
    cmp w0, w1
    b.hs Llink_sparse_clear
    cmp w2, w22
    csel w8, w2, w22, lt
    csel w9, w22, w2, lt
    ldr w13, [x28, #TC.anchor]
    sub w8, w8, w13
    add w9, w9, w13
    area x4, SO_A
    area x5, SO_B
Llink_sparse_check:
    ldr w12, [x4, x0, lsl #2]
    ldr w13, [x5, x0, lsl #2]
    cmp w9, w12
    ccmp w8, w13, #0, ge
    b.le Llink_sparse_finish
    add w0, w0, #1
    cmp w0, w1
    b.lo Llink_sparse_check
Llink_sparse_clear:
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
    ldr w1, [x4, x10, lsl #2]
    invoke put_point
    sub w2, w2, #1
    str w2, [x28, #TC.save + 4]
    fmov s20, w0
    mov v20.s[1], w1
    sxtl v20.2d, v20.2s
    scvtf v20.2d, v20.2d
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
    mov v2.16b, v20.16b
    fsub v4.2d, v2.2d, v0.2d
    invoke Lfollow_edge_slope
    fadd d6, d6, d4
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
    b.eq Lfollow_edge_back_end
    cmp w0, w23
    csel w0, w11, w0, eq
    sub w0, w0, #1
    b Lfollow_edge_back
Lfollow_edge_back_end:
    mov v2.16b, v20.16b
    fsub v4.2d, v2.2d, v0.2d
    invoke Lfollow_edge_slope
    fadd d8, d8, d4
    b Lfollow_edge_back_done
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
