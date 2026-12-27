bridge_axis:
    ldr w0, [x28, #TC.layer]
    mov w2, w0
    mov w13, #1
    and w2, w2, w13
    str w2, [x28, #TC.direction]
    mov w13, #1
    str w13, [x28, #TC.grounded]
    cbz w0, Lbridge_axis_done
    ldr x1, [x25, #layers]
    add x1, x1, x0, lsl #8
    ldr w22, [x1, #LAYER.bdir]
    cbz w22, Lbridge_axis_done
    sub w22, w22, #1
    str wzr, [x28, #TC.grounded]
Lbridge_axis_done:
    ret

bridge_score:
    mov w22, #0
    mov w2, #0
Lbridge_axis_score:
    ldr x4, [x0]
    cbz x4, Lbridge_axis_next
    add w2, w2, #1
    ldr x13, [x0, x23]
    and x4, x4, x13
    add x16, x0, x23, lsl #1
    ldr x13, [x16]
    and x4, x4, x13
    lsr x5, x4, #1
    and x5, x5, x4
    mov x4, x5
    lsr x5, x5, #2
    and x5, x5, x4
    fmov d31, x5
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w5, v31.b[0]
    add w22, w22, w5
    cmp w22, #12
    b.hs Lbridge_score_done
Lbridge_axis_next:
    add x0, x0, #8
    subs x1, x1, #8
    b.ne Lbridge_axis_score
Lbridge_score_done:
    ret

prepare_core:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    mov w19, #0
    ldr w0, [x28, #TC.direction]
    str w19, [x28, #TC.axes]
    str w19, [x28, #TC.scoring]
    cmp w22, #12
    b.lo Lprepare_core_contour
    ldr w12, [x28, #TC.grounded]
    cbnz w12, Lprepare_core_contour
    mov w13, #1
    str w13, [x28, #TC.scoring]
Lprepare_core_contour:
    ldr w1, [x10, x19, lsl #2]
    ldr w2, [x11, x19, lsl #2]
    add w2, w2, w1
    mov w5, #0
Lprepare_core_edge:
    add x16, x28, x1, lsl #2
    area_add x16, x16, CORE_ID
    str w19, [x16]
    ldrsw x0, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ldrsw x20, [x16, #4]
    mul x0, x0, x20
    add x5, x5, x0
    ldrsw x0, [x9, x1, lsl #2]
    add x16, x8, x1, lsl #2
    ldrsw x20, [x16, #4]
    mul x0, x0, x20
    sub x5, x5, x0
    add w1, w1, #1
    cmp w1, w2
    b.lo Lprepare_core_edge
    movz x0, #0xb800, lsl #0
    movk x0, #0xd964, lsl #16
    movk x0, #0x45, lsl #32
    cmp x5, x0
    cset w12, lo
    add x16, x28, x19
    area_add x16, x16, CORE_SMALL
    strb w12, [x16]
    ldr w0, [x28, #TC.direction]
    add x16, x28, x19, lsl #2
    area_add x16, x16, CORE_AXIS
    str w0, [x16]
    add x16, x28, x19, lsl #3
    area_add x16, x16, CORE_SCORE
    str xzr, [x16]
    add x16, x28, x19, lsl #2
    area_add x16, x16, CORE_OWNER
    str w19, [x16]
    cmp x5, #0
    b.pl Lprepare_core_next
    mov w13, #-1
    add x16, x28, x19, lsl #2
    area_add x16, x16, CORE_OWNER
    str w13, [x16]
Lprepare_core_next:
    add w19, w19, #1
    ldr w13, [x4, #SET.nc]
    cmp w19, w13
    b.lo Lprepare_core_contour
    ret

score_bridges:
    ldr x4, [x28, #TC.core]
    ldr w1, [x4, #SET.nc]
    area x5, UX
    mov w0, #0
1:
    str x0, [x5], #8
    subs x1, x1, #1
    b.ne 1b
    mov w19, #0
Lscore_bridges_stroke:
    ldr w13, [x28, #TC.nsolid]
    cmp w19, w13
    b.hs Lscore_bridges_choose
    add x16, x28, x19, lsl #2
    area_add x16, x16, SO_KIND
    ldr w12, [x16]
    cmp w12, #7
    b.ne Lscore_bridges_next
    add x16, x28, x19, lsl #2
    area_add x16, x16, SO_IA
    ldr w2, [x16]
    add x16, x28, x19, lsl #2
    area_add x16, x16, SO_B
    ldr w0, [x16]
    add x16, x28, x19, lsl #2
    area_add x16, x16, SO_A
    ldr w13, [x16]
    sub w0, w0, w13
    ldr w12, [x28, #TC.dir]
    cmp w12, #2
    b.hs Lscore_bridges_axial
    scvtf d0, w0
    ldr d29, [x24, #root2]
    fdiv d0, d0, d29
    fcvtns w0, d0
Lscore_bridges_axial:
    add x16, x28, x19, lsl #2
    area_add x16, x16, SO_IB
    ldr w12, [x16]
    cmp w12, #3
    b.eq Lscore_bridges_held
    negs w0, w0
    sxtw x0, w0
Lscore_bridges_held:
    add x16, x28, x2, lsl #3
    area_add x16, x16, UX
    ldr x12, [x16]
    add x12, x12, x0
    add x16, x28, x2, lsl #3
    area_add x16, x16, UX
    str x12, [x16]
Lscore_bridges_next:
    add w19, w19, #1
    b Lscore_bridges_stroke
Lscore_bridges_choose:
    ldr w2, [x28, #TC.dir]
    ldr w1, [x4, #SET.nc]
Lscore_bridges_loop:
    sub w1, w1, #1
    add x16, x28, x1, lsl #3
    area_add x16, x16, UX
    ldr x0, [x16]
    add x16, x28, x1, lsl #3
    area_add x16, x16, CORE_SCORE
    ldr x13, [x16]
    cmp x0, x13
    b.le Lscore_bridges_skip
    add x16, x28, x1, lsl #3
    area_add x16, x16, CORE_SCORE
    str x0, [x16]
    add x16, x28, x1, lsl #2
    area_add x16, x16, CORE_AXIS
    str w2, [x16]
Lscore_bridges_skip:
    cbnz w1, Lscore_bridges_loop
    ret

mark_overhangs:
    ldr w12, [x28, #TC.grounded]
    cbnz w12, Lmark_overhangs_done
    area x8, PV_X
    area x9, PV_Y
    add x16, x24, #cell_inv
    ld1r {v12.2d}, [x16]
    ldr d14, [x25, #raster_x]
    dup v14.2d, v14.d[0]
    fmov d16, #1.0
    fmov d17, #4.0
    ldr q18, [x24, #half]
    ldr w23, [x25, #raster_stride]
    lsl w21, w23, #3
    ldr w0, [x28, #TC.layer]
    ldr x13, [x25, #layers]
    add x0, x13, x0, lsl #8
    ldur x0, [x0, #(LAYER.raster - LAYER_size)]
    str x0, [x28, #TC.save + 160]
    mov w19, #0
Lmark_overhangs_path:
    ldr w13, [x28, #TC.npath]
    cmp w19, w13
    b.hs Lmark_overhangs_done
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_R
    ldr w0, [x16]
    add w19, w19, #1
    cmp w0, #1
    b.hi Lmark_overhangs_path
Lmark_overhangs_wall:
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_W-4
    ldr w12, [x16]
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_S-4
    ldr w4, [x16]
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_C-4
    ldr w20, [x16]
    add w20, w20, w4
    ldr x5, [x28, #TC.save + 160]
    cbz w12, Lmark_overhangs_thin
    add x6, x5, x23
    area x7, SAMPLE_CELL
    area x3, SAMPLE_EDGE
    mov w15, #0
    mov w10, #0
    mov w11, #0
    ldr s0, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    fmul v0.2d, v0.2d, v12.2d
Lmark_overhangs_sample_edge:
    add w4, w4, #1
    ldr s2, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fmul v2.2d, v2.2d, v12.2d
    fsub v4.2d, v2.2d, v0.2d
    fmul v6.2d, v4.2d, v4.2d
    faddp d6, v6.2d
    fcmp d6, d16
    mov w1, #1
    b.lt Lmark_overhangs_step
    fcmp d6, d17
    b.lt Lmark_overhangs_double
    fsqrt d6, d6
    fcvtzs w1, d6
    add w1, w1, #1
    scvtf d6, w1
    dup v6.2d, v6.d[0]
    fdiv v4.2d, v4.2d, v6.2d
    b Lmark_overhangs_step
Lmark_overhangs_double:
    mov w1, #2
    fmul v4.2d, v4.2d, v18.2d
Lmark_overhangs_step:
    add w0, w1, w10
    mov w13, #0x1fffe0
    cmp w0, w13
    b.hi too_complex
    str w0, [x3, x4, lsl #2]
    fmul v8.2d, v4.2d, v18.2d
    tbz w1, #0, Lmark_overhangs_pair_sample
    fadd v6.2d, v0.2d, v8.2d
    fadd v0.2d, v0.2d, v4.2d
    fcvtzs v6.2d, v6.2d
    xtn v6.2s, v6.2d
    sub v6.2s, v6.2s, v14.2s
    fmov w0, s6
    umov w2, v6.s[1]
    madd w2, w2, w21, w0
    asr w13, w2, #3
    and w14, w2, #7
    ldrh w0, [x5, w13, sxtw]
    ldrh w12, [x6, w13, sxtw]
    orr w0, w0, w12
    lsr w0, w0, w14
    tst w0, #3
    csel w0, w2, wzr, eq
    orr w11, w11, w0
    cinc w15, w15, ne
    str w0, [x7, x10, lsl #2]
    add w10, w10, #1
    subs w1, w1, #1
    b.eq Lmark_overhangs_sampled
Lmark_overhangs_pair_sample:
    fadd v5.2d, v0.2d, v4.2d
    fadd v6.2d, v0.2d, v8.2d
    fadd v7.2d, v5.2d, v8.2d
    fadd v0.2d, v5.2d, v4.2d
    fcvtzs v6.2d, v6.2d
    fcvtzs v7.2d, v7.2d
    uzp1 v6.4s, v6.4s, v7.4s
    sub v6.4s, v6.4s, v14.4s
    fmov w0, s6
    umov w2, v6.s[1]
    umov w12, v6.s[2]
    umov w13, v6.s[3]
    madd w2, w2, w21, w0
    madd w13, w13, w21, w12
    asr w14, w2, #3
    asr w17, w13, #3
    ldrh w0, [x5, w14, sxtw]
    ldrh w12, [x6, w14, sxtw]
    ldrh w16, [x5, w17, sxtw]
    ldrh w17, [x6, w17, sxtw]
    orr w0, w0, w12
    orr w16, w16, w17
    and w12, w2, #7
    and w14, w13, #7
    lsr w0, w0, w12
    lsr w16, w16, w14
    tst w0, #3
    csel w0, w2, wzr, eq
    cinc w15, w15, ne
    tst w16, #3
    csel w16, w13, wzr, eq
    cinc w15, w15, ne
    orr w11, w11, w0
    orr w11, w11, w16
    add x12, x7, x10, lsl #2
    stp w0, w16, [x12]
    add w10, w10, #2
    subs w1, w1, #2
    b.ne Lmark_overhangs_pair_sample
Lmark_overhangs_sampled:
    mov v0.16b, v2.16b
    add w0, w4, #1
    cmp w0, w20
    b.lo Lmark_overhangs_sample_edge
    cbz w11, Lmark_overhangs_path
    cbnz w15, Lmark_overhangs_supported
    ldr w12, [x25, #supports]
    cbnz w12, Lmark_overhangs_supported
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_R-4
    ldr w12, [x16]
    cbnz w12, Lmark_overhangs_supported
    mov w13, #1
    str w13, [x25, #floating]
Lmark_overhangs_supported:
    area x22, SAMPLE_FLAG+16
    sub x5, x22, #16
    add w1, w10, #32
    movi v31.16b, #0
Lmark_overhangs_clear:
    str q31, [x5], #16
    subs x1, x1, #16
    b.hi Lmark_overhangs_clear
    mov w1, #0
    add x16, x7, x10, lsl #2
    ldr w2, [x16, #-4]
    ins v31.s[3], w2
    mov x13, #-1
Lmark_overhangs_pair:
    add x16, x7, x1, lsl #2
    ldp q0, q1, [x16]
    ldp q2, q3, [x16, #32]
    ext v4.16b, v31.16b, v0.16b, #12
    ext v5.16b, v0.16b, v1.16b, #12
    ext v6.16b, v1.16b, v2.16b, #12
    ext v7.16b, v2.16b, v3.16b, #12
    mov v31.16b, v3.16b
    cmeq v8.4s, v0.4s, #0
    cmeq v9.4s, v4.4s, #0
    cmeq v0.4s, v0.4s, v4.4s
    orr v8.16b, v8.16b, v9.16b
    orr v0.16b, v0.16b, v8.16b
    cmeq v8.4s, v1.4s, #0
    cmeq v9.4s, v5.4s, #0
    cmeq v1.4s, v1.4s, v5.4s
    orr v8.16b, v8.16b, v9.16b
    orr v1.16b, v1.16b, v8.16b
    cmeq v8.4s, v2.4s, #0
    cmeq v9.4s, v6.4s, #0
    cmeq v2.4s, v2.4s, v6.4s
    orr v8.16b, v8.16b, v9.16b
    orr v2.16b, v2.16b, v8.16b
    cmeq v8.4s, v3.4s, #0
    cmeq v9.4s, v7.4s, #0
    cmeq v3.4s, v3.4s, v7.4s
    orr v8.16b, v8.16b, v9.16b
    orr v3.16b, v3.16b, v8.16b
    uzp1 v0.8h, v0.8h, v1.8h
    uzp1 v2.8h, v2.8h, v3.8h
    uzp1 v0.16b, v0.16b, v2.16b
    shrn v0.8b, v0.8h, #4
    fmov x0, d0
    bic x0, x13, x0
    ands x0, x0, #0x1111111111111111
    b.eq Lmark_overhangs_next_pair
Lmark_overhangs_mark:
    rbit x2, x0
    clz x2, x2
    add w2, w1, w2, lsr #2
    cmp w2, w10
    b.hs Lmark_overhangs_wrap
    add x16, x22, x2
    str x13, [x16, #-6]
    str w13, [x16, #2]
    sub x12, x0, #1
    ands x0, x0, x12
    b.ne Lmark_overhangs_mark
Lmark_overhangs_next_pair:
    add w1, w1, #16
    cmp w1, w10
    b.lo Lmark_overhangs_pair
Lmark_overhangs_wrap:
    ldr x0, [x22, #-8]
    add x16, x22, x10
    ldr x12, [x16, #-8]
    orr x12, x12, x0
    add x16, x22, x10
    str x12, [x16, #-8]
    ldr x0, [x22, x10]
    ldr x12, [x22]
    orr x12, x12, x0
    str x12, [x22]
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_S-4
    ldr w4, [x16]
    ldr w20, [x28, #TC.npoint]
    mov w11, w20
    mov w1, #0
    area x6, PV_ROLE
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_R-4
    ldr w5, [x16]
    ldr w0, [x8, x4, lsl #2]
    str w0, [x8, x20, lsl #2]
    ldr w0, [x9, x4, lsl #2]
    str w0, [x9, x20, lsl #2]
Lmark_overhangs_group:
    add w4, w4, #1
    ldr w2, [x3, x4, lsl #2]
    mov w7, w1
Lmark_overhangs_part:
    add x16, x22, x1
    ldr q0, [x16]
    ldur q1, [x16, #1]
    eor v0.16b, v0.16b, v1.16b
    shrn v0.8b, v0.8h, #4
    fmov x0, d0
    rbit x0, x0
    clz x0, x0
    add w1, w1, w0, lsr #2
    cmp w0, #64
    cinc w1, w1, lo
    cmp w1, w2
    b.hs Lmark_overhangs_vertex
    cmp w0, #64
    b.eq Lmark_overhangs_part
    sub w0, w2, w7
    scvtf d0, w0
    dup v0.2d, v0.d[0]
    add x16, x8, x4, lsl #2
    ldur d2, [x16, #-4]
    add x16, x9, x4, lsl #2
    ldur d4, [x16, #-4]
    zip1 v6.2s, v2.2s, v4.2s
    zip2 v2.2s, v2.2s, v4.2s
    sxtl v4.2d, v6.2s
    sxtl v2.2d, v2.2s
    scvtf v4.2d, v4.2d
    scvtf v2.2d, v2.2d
    fsub v6.2d, v2.2d, v4.2d
    fdiv v6.2d, v6.2d, v0.2d
    sub w0, w1, w7
    scvtf d0, w0
    dup v0.2d, v0.d[0]
    fmla v4.2d, v0.2d, v6.2d
    fcvtns v4.2d, v4.2d
    xtn v4.2s, v4.2d
    fmov w14, s4
    umov w15, v4.s[1]
    b Lmark_overhangs_store
Lmark_overhangs_vertex:
    mov w1, w2
    ldr w14, [x8, x4, lsl #2]
    ldr w15, [x9, x4, lsl #2]
Lmark_overhangs_store:
    add x16, x22, x1
    ldrb w12, [x16, #-1]
    mov w0, #8
    cmp w12, #0
    csel w0, w5, w0, eq
    strb w0, [x6, x20]
    add w20, w20, #1
    cmp w20, #0x70, lsl #12
    b.hs too_complex
    str w14, [x8, x20, lsl #2]
    str w15, [x9, x20, lsl #2]
    cmp w1, w2
    b.lo Lmark_overhangs_part
    cmp w1, w10
    b.lo Lmark_overhangs_group
    add w20, w20, #1
    str w20, [x28, #TC.npoint]
    sub w20, w20, w11
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_S-4
    str w11, [x16]
    add x16, x28, x19, lsl #2
    area_add x16, x16, PA_C-4
    str w20, [x16]
    mov w13, #1
    add x16, x28, x19
    area_add x16, x16, PA_SPLIT-1
    strb w13, [x16]
    b Lmark_overhangs_path
Lmark_overhangs_thin:
    sub w0, w20, w4
    cmp w0, #2
    b.ne Lmark_overhangs_path
    sub w20, w20, #1
    area x16, PV_W
    ldr s0, [x16, x4, lsl #2]
    ldr s1, [x16, x20, lsl #2]
    fmin s0, s0, s1
    fcvt d0, s0
    ldr d1, [x25, #width_outer]
    fcmp d0, d1
    b.lo Lmark_overhangs_path
    mov w10, #0
Lmark_overhangs_tip:
    ldr s0, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    fmul v0.2d, v0.2d, v12.2d
    fcvtzs v0.2d, v0.2d
    xtn v0.2s, v0.2d
    sub v0.2s, v0.2s, v14.2s
    fmov w0, s0
    umov w2, v0.s[1]
    madd w2, w2, w21, w0
    sub w2, w2, #1
    add x13, x5, x2, lsr #3
    sub x14, x13, x23
    ldrh w0, [x14]
    ldrh w12, [x13]
    orr w0, w0, w12
    ldrh w12, [x13, x23]
    orr w0, w0, w12
    add x14, x13, x23, lsl #1
    ldrh w12, [x14]
    orr w0, w0, w12
    and w2, w2, #7
    lsr w0, w0, w2
    tst w0, #15
    cset w0, ne
    cbnz w10, Lmark_overhangs_both
    mov w10, #1
    mov w11, w0
    mov w4, w20
    b Lmark_overhangs_tip
Lmark_overhangs_both:
    cmp w0, w11
    b.eq Lmark_overhangs_path
    add w0, w0, #2
    add x16, x28, x19
    area_add x16, x16, PA_SPLIT-1
    strb w0, [x16]
    b Lmark_overhangs_path
Lmark_overhangs_done:
    ret
