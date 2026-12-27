.macro hatch_edges kind, ids
1:
    ldr w0, [x7], #4
    add x12, x8, x0, lsl #2
    ldr d0, [x12]
    add x12, x9, x0, lsl #2
    ldr d1, [x12]
.ifc \kind, rising
    add v2.2s, v1.2s, v0.2s
    sub v3.2s, v1.2s, v0.2s
    add v3.2s, v3.2s, v24.2s
.endif
.ifc \kind, falling
    add v3.2s, v1.2s, v0.2s
    sub v2.2s, v1.2s, v0.2s
    add v2.2s, v2.2s, v24.2s
.endif
.ifc \kind, flat
    mov v2.8b, v0.8b
    mov v3.8b, v1.8b
.endif
.ifc \kind, upright
    mov v2.8b, v1.8b
    mov v3.8b, v0.8b
.endif
    sshll v2.2d, v2.2s, #0
    sshll v3.2d, v3.2s, #0
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    dup d4, v2.d[1]
    dup d5, v3.d[1]
    fsub d4, d4, d2
    fsub d5, d5, d3
    fdiv d4, d4, d5
    add x12, x5, x0, lsl #2
    ldp w1, w2, [x12]
    cmp w1, w2
    csel w12, w1, w2, lt
    csel w2, w2, w1, lt
    sub w2, w2, w12
    scvtf d6, w12
    sub w12, w12, w23
    ldr w13, [x14, w12, uxtw #2]
    add w13, w13, #1
    str w13, [x14, w12, uxtw #2]
    add w13, w12, w2
    ldr w16, [x14, w13, uxtw #2]
    sub w16, w16, #1
    str w16, [x14, w13, uxtw #2]
    cmp w2, #2
    b.hi 4f
    dup v6.2d, v6.d[0]
    dup v2.2d, v2.d[0]
    dup v3.2d, v3.d[0]
    fadd v0.2d, v6.2d, v19.2d
    fmul v0.2d, v0.2d, v18.2d
    fsub v0.2d, v0.2d, v3.2d
    fmla v2.2d, v0.2d, v4.d[0]
    fcvtns v16.2d, v2.2d
    xtn v16.2s, v16.2d
    add w13, w12, #1
    add x16, x15, x20, lsl #2
    stp w12, w13, [x16]
.if \ids
    dup v5.2s, w0
    zip1 v0.4s, v5.4s, v16.4s
    add x13, x17, x20, lsl #3
    str q0, [x13]
.else
    add x13, x17, x20, lsl #2
    str d16, [x13]
.endif
    add w20, w20, w2
    cmp w20, w11
    b.hi too_complex
    cmp x7, x4
    b.lo 1b
    b Lhatch_crossed
4:
    dup v6.2d, v6.d[0]
    dup v7.4s, w12
    add v7.4s, v7.4s, v20.4s
.if \ids
    dup v5.4s, w0
.endif
    dup v2.2d, v2.d[0]
    dup v3.2d, v3.d[0]
2:
    fadd v0.2d, v6.2d, v19.2d
    fadd v1.2d, v6.2d, v23.2d
    fmul v0.2d, v0.2d, v18.2d
    fmul v1.2d, v1.2d, v18.2d
    fsub v0.2d, v0.2d, v3.2d
    fsub v1.2d, v1.2d, v3.2d
    mov v16.16b, v2.16b
    mov v17.16b, v2.16b
    fmla v16.2d, v0.2d, v4.d[0]
    fmla v17.2d, v1.2d, v4.d[0]
    fcvtns v16.2d, v16.2d
    fcvtns v17.2d, v17.2d
    uzp1 v16.4s, v16.4s, v17.4s
    add x12, x15, x20, lsl #2
    str q7, [x12]
.if \ids
    zip1 v0.4s, v5.4s, v16.4s
    zip2 v1.4s, v5.4s, v16.4s
    add x13, x17, x20, lsl #3
    stp q0, q1, [x13]
.else
    add x13, x17, x20, lsl #2
    str q16, [x13]
.endif
    subs w2, w2, #4
    b.gt 3f
    add w20, w20, w2
    add w20, w20, #4
    cmp w20, w11
    b.hi too_complex
    cmp x7, x4
    b.lo 1b
    b Lhatch_crossed
3:
    add w20, w20, #4
    fadd v6.2d, v6.2d, v25.2d
    add v7.4s, v7.4s, v22.4s
    cmp w20, w11
    b.hi too_complex
    b 2b
.endm

.macro hatch_lvl_calc kind, dst
.ifc \kind, y
    add x16, x9, x1, lsl #2
    ldr q4, [x16]
.endif
.ifc \kind, x
    add x16, x8, x1, lsl #2
    ldr q4, [x16]
.endif
.ifc \kind, diag
    add x16, x8, x1, lsl #2
    ldr q0, [x16]
    add x16, x9, x1, lsl #2
    ldr q2, [x16]
    add v6.4s, v2.4s, v0.4s
    sub v4.4s, v2.4s, v0.4s
    add v4.4s, v4.4s, v28.4s
    bit v4.16b, v6.16b, v26.16b
.endif
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    fmul v4.2d, v4.2d, v30.2d
    fmul v5.2d, v5.2d, v30.2d
    frintp v4.2d, v4.2d
    frintp v5.2d, v5.2d
    fcvtzs v4.2d, v4.2d
    fcvtzs v5.2d, v5.2d
    uzp1 v4.4s, v4.4s, v5.4s
    add x16, x5, x1, lsl #2
    str q4, [x16]
.ifnc \dst, v4
    mov \dst\().16b, v4.16b
.endif
.endm

.macro hatch_lvl_loop kind
1:
    ldr w1, [x10, x19, lsl #2]
    ldr w3, [x11, x19, lsl #2]
    dup v16.4s, w1
    add v16.4s, v16.4s, v20.4s
    hatch_lvl_calc \kind, v18
    cmp w3, #4
    b.lo 4f
    smin v24.4s, v24.4s, v18.4s
    smax v22.4s, v22.4s, v18.4s
    add w1, w1, #4
    sub w3, w3, #4
    cmp w3, #4
    b.lo 3f
2:
    hatch_lvl_calc \kind, v4
    smin v24.4s, v24.4s, v4.4s
    smax v22.4s, v22.4s, v4.4s
    ext v1.16b, v18.16b, v4.16b, #4
    cmeq v0.4s, v18.4s, v1.4s
    bic v0.16b, v21.16b, v0.16b
    addv s0, v0.4s
    fmov w12, s0
    ldr q1, [x15, x12, lsl #4]
    ldrb w13, [x14, x12]
    tbl v1.16b, {v16.16b}, v1.16b
    str q1, [x20]
    add x20, x20, x13, lsl #2
    mov v18.16b, v4.16b
    add v16.4s, v16.4s, v19.4s
    add w1, w1, #4
    sub w3, w3, #4
    cmp w3, #4
    b.hs 2b
3:
    hatch_lvl_calc \kind, v4
    ext v1.16b, v18.16b, v4.16b, #4
    cmeq v0.4s, v18.4s, v1.4s
    bic v0.16b, v21.16b, v0.16b
    addv s0, v0.4s
    fmov w12, s0
    ldr q1, [x15, x12, lsl #4]
    ldrb w13, [x14, x12]
    tbl v1.16b, {v16.16b}, v1.16b
    str q1, [x20]
    add x20, x20, x13, lsl #2
    cbz w3, 5f
    add v16.4s, v16.4s, v19.4s
    mov v18.16b, v4.16b
4:
    dup v6.4s, w3
    cmgt v6.4s, v6.4s, v20.4s
    smin v0.4s, v24.4s, v18.4s
    smax v2.4s, v22.4s, v18.4s
    bit v24.16b, v0.16b, v6.16b
    bit v22.16b, v2.16b, v6.16b
    ext v1.16b, v18.16b, v18.16b, #4
    cmeq v0.4s, v18.4s, v1.4s
    bic v0.16b, v6.16b, v0.16b
    and v0.16b, v0.16b, v21.16b
    addv s0, v0.4s
    fmov w12, s0
    ldr q1, [x15, x12, lsl #4]
    ldrb w13, [x14, x12]
    tbl v1.16b, {v16.16b}, v1.16b
    str q1, [x20]
    add x20, x20, x13, lsl #2
5:
    add w19, w19, #1
    cmp w19, w21
    b.lo 1b
.endm

hatch:
    str w0, [x28, #TC.dir]
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w21, [x4, #SET.nc]
    area x5, LEVEL
    ldr d30, [x25, #line_inverse]
    ldr x1, [x25, #line_step_d]
    cmp w0, #2
    b.lo Lhatch_pitch
    ldr d30, [x25, #axis_inverse]
    ldr x1, [x25, #axis_step_d]
    cmp w0, #4
    b.lo Lhatch_pitch
    ldr d30, [x24, #cell_inv]
    ldr x1, [x24, #cell_units]
Lhatch_pitch:
    ldr w12, [x28, #TC.pass]
    cmp w12, #2
    b.ne Lhatch_chosen
    ldr d30, [x24, #sample_inv]
    ldr x1, [x24, #sample_pitch]
Lhatch_chosen:
    str x1, [x28, #TC.pitch]
    dup v30.2d, v30.d[0]
    add x16, x24, #int_bias
    ld1r {v28.4s}, [x16]
    negs w0, w0
    fmov s26, w0
    dup v26.4s, v26.s[0]
    str wzr, [x28, #TC.ncross]
    str wzr, [x28, #TC.nlines]
    cbnz w21, Lhatch_some
    str wzr, [x28, #TC.jbase]
    address x0, x28, LINE_FIRST
    str xzr, [x0]
    ret
Lhatch_some:
    add x16, x24, #int_max
    ld1r {v24.4s}, [x16]
    add x16, x24, #int_min
    ld1r {v22.4s}, [x16]
    ldr q20, [x24]
    area x7, CROSS_EDGE
    mov x20, x7
    add x15, x24, #lane_pack
    add x14, x24, #lane_total
    add x17, x24, #lane_bits
    ldr q21, [x17]
    movi v19.4s, #4
    ldr w6, [x28, #TC.dir]
    mov w19, #0
    cmp w6, #2
    b.lo Lhatch_lvl_diag_c
    cmp w6, #3
    b.eq Lhatch_lvl_x_c
Lhatch_lvl_y_c:
    hatch_lvl_loop y
    b Lhatch_lvl_done
Lhatch_lvl_x_c:
    hatch_lvl_loop x
    b Lhatch_lvl_done
Lhatch_lvl_diag_c:
    hatch_lvl_loop diag
Lhatch_lvl_done:
    sminv s0, v24.4s
    fmov w23, s0
    smaxv s0, v22.4s
    fmov w0, s0
    str w23, [x28, #TC.jbase]
    sub w0, w0, w23
    str w0, [x28, #TC.nlines]
    mov w13, #65504
    cmp w0, w13
    b.hi too_complex
    address x4, x28, LINE_COUNT
    add w1, w0, #16
    lsr w1, w1, #4
    movi v0.2d, #0
    movi v1.2d, #0
Lhatch_clear:
    stp q0, q1, [x4], #32
    stp q0, q1, [x4], #32
    subs w1, w1, #1
    b.pl Lhatch_clear
    movi v22.4s, #4
    mov x4, x20
    mov w20, #0
    area x15, CROSS_LINE
    area x17, CROSS_KEY
    address x14, x28, LINE_COUNT
    cmp x7, x4
    b.hs Lhatch_crossed
    ldr d18, [x28, #TC.pitch]
    dup v18.2d, v18.d[0]
    fmov v19.2d, #1.0
    fmov v23.2d, #2.0
    fmov v25.2d, #4.0
    movi d17, #0
    zip1 v19.2d, v17.2d, v19.2d
    fadd v23.2d, v23.2d, v19.2d
    movz w12, #0x5a00
    movk w12, #0x262, lsl #16
    dup v24.2s, w12
    movz w11, #0xf000
    movk w11, #0x3, lsl #16
    ldr w12, [x28, #TC.with_ids]
    cbnz w12, Lhatch_with_ids
    cmp w6, #1
    b.lo Lhatch_rising_0
    b.eq Lhatch_falling_0
    cmp w6, #3
    b.eq Lhatch_upright_0
    hatch_edges flat, 0
Lhatch_rising_0:
    hatch_edges rising, 0
Lhatch_falling_0:
    hatch_edges falling, 0
Lhatch_upright_0:
    hatch_edges upright, 0
Lhatch_with_ids:
    cmp w6, #1
    b.lo Lhatch_rising
    b.eq Lhatch_falling
    cmp w6, #3
    b.eq Lhatch_upright
    hatch_edges flat, 1
Lhatch_rising:
    hatch_edges rising, 1
Lhatch_falling:
    hatch_edges falling, 1
Lhatch_upright:
    hatch_edges upright, 1
Lhatch_crossed:
    str w20, [x28, #TC.ncross]
    address x4, x28, LINE_COUNT
    address x5, x28, LINE_FIRST
    ldr w2, [x28, #TC.nlines]
    mov w0, #0
    mov w1, #0
    mov w9, #0
Lhatch_prefix:
    str w0, [x5, x1, lsl #2]
    ldr w8, [x4, x1, lsl #2]
    str w0, [x4, x1, lsl #2]
    add w9, w9, w8
    add w0, w0, w9
    add w1, w1, #1
    cmp w1, w2
    b.ls Lhatch_prefix
    area x8, CROSS_LINE
    area x9, CROSS_KEY
    area x10, CROSS_SORT
    mov w1, #0
    cbz w20, Lhatch_sorted
    ldr w12, [x28, #TC.with_ids]
    cbz w12, sort_places
    sub w12, w20, #4
Lhatch_scatter4:
    cmp w1, w12
    b.gt Lhatch_scatter
    ldp w0, w2, [x8], #8
    ldp w13, w14, [x8], #8
    ldp x15, x16, [x9], #16
    ldp x17, x21, [x9], #16
    ldr w19, [x4, x0, lsl #2]
    str x15, [x10, x19, lsl #3]
    add w19, w19, #1
    str w19, [x4, x0, lsl #2]
    ldr w19, [x4, x2, lsl #2]
    str x16, [x10, x19, lsl #3]
    add w19, w19, #1
    str w19, [x4, x2, lsl #2]
    ldr w19, [x4, x13, lsl #2]
    str x17, [x10, x19, lsl #3]
    add w19, w19, #1
    str w19, [x4, x13, lsl #2]
    ldr w19, [x4, x14, lsl #2]
    str x21, [x10, x19, lsl #3]
    add w19, w19, #1
    str w19, [x4, x14, lsl #2]
    add w1, w1, #4
    b Lhatch_scatter4
Lhatch_scatter:
    cmp w1, w20
    b.hs Lhatch_scatter_done
    ldr w0, [x8], #4
    ldr x2, [x9], #8
    ldr w19, [x4, x0, lsl #2]
    str x2, [x10, x19, lsl #3]
    add w19, w19, #1
    str w19, [x4, x0, lsl #2]
    add w1, w1, #1
    b Lhatch_scatter
Lhatch_scatter_done:
    area x9, CROSS_KEY
    ldr w21, [x28, #TC.nlines]
    mov w19, #0
    str x30, [sp, #-16]!
Lhatch_sort_line:
    add x16, x5, x19, lsl #2
    ldp w1, w2, [x16]
    sub w0, w2, w1
    cmp w0, #1
    b.ls Lhatch_sort_next
    add x8, x10, x1, lsl #3
    cmp w0, #16
    b.hi Lhatch_sort_big
    cmp w0, #8
    b.hi Lhs_9_16
    cmp w0, #2
    b.ne Lhs_chk4
    ldp x0, x1, [x8]
    cswap x0, x1, x12
    stp x0, x1, [x8]
    b Lhatch_sort_next
Lhs_chk4:
    cmp w0, #4
    b.ne Lhs_chk6
    ldp x0, x1, [x8]
    ldp x2, x3, [x8, #16]
    cswap x0, x1, x12
    cswap x2, x3, x12
    cswap x0, x2, x12
    cswap x1, x3, x12
    cswap x1, x2, x12
    stp x0, x1, [x8]
    stp x2, x3, [x8, #16]
    b Lhatch_sort_next
Lhs_chk6:
    cmp w0, #6
    b.ne Lhs_chk8
    ldp x0, x1, [x8]
    ldp x2, x3, [x8, #16]
    ldp x4, x6, [x8, #32]
    cswap x0, x6, x12
    cswap x1, x3, x12
    cswap x2, x4, x12
    cswap x1, x2, x12
    cswap x3, x4, x12
    cswap x0, x3, x12
    cswap x2, x6, x12
    cswap x0, x1, x12
    cswap x2, x3, x12
    cswap x4, x6, x12
    cswap x1, x2, x12
    cswap x3, x4, x12
    stp x0, x1, [x8]
    stp x2, x3, [x8, #16]
    stp x4, x6, [x8, #32]
    b Lhatch_sort_next
Lhs_chk8:
    cmp w0, #8
    b.ne Lhs_ins_small
    ldp x0, x1, [x8]
    ldp x2, x3, [x8, #16]
    ldp x4, x6, [x8, #32]
    ldp x7, x11, [x8, #48]
    cswap x0, x1, x12
    cswap x2, x3, x12
    cswap x4, x6, x12
    cswap x7, x11, x12
    cswap x0, x2, x12
    cswap x1, x3, x12
    cswap x4, x7, x12
    cswap x6, x11, x12
    cswap x1, x2, x12
    cswap x6, x7, x12
    cswap x0, x4, x12
    cswap x3, x11, x12
    cswap x1, x6, x12
    cswap x2, x7, x12
    cswap x1, x4, x12
    cswap x3, x7, x12
    cswap x2, x4, x12
    cswap x3, x6, x12
    cswap x3, x4, x12
    stp x0, x1, [x8]
    stp x2, x3, [x8, #16]
    stp x4, x6, [x8, #32]
    stp x7, x11, [x8, #48]
    b Lhatch_sort_next
Lhs_9_16:
    mov x15, x8
    bl Lhs_sort_up16
    b Lhatch_sort_next
Lhs_ins_small:
    add x14, x8, x0, lsl #3
    add x4, x8, #8
Lhs_ins_loop:
    cmp x4, x14
    b.hs Lhatch_sort_next
    ldr x0, [x4]
    mov x1, x4
Lhs_ins_shift:
    ldr x2, [x1, #-8]
    cmp x2, x0
    b.ls Lhs_ins_place
    str x2, [x1]
    sub x1, x1, #8
    cmp x1, x8
    b.ne Lhs_ins_shift
Lhs_ins_place:
    str x0, [x1]
    add x4, x4, #8
    b Lhs_ins_loop
Lhatch_sort_big:
    lsl x23, x0, #3
    add x14, x8, x23
    mov x15, x8
    sub x16, x14, #128
    fmov d0, x8
    fmov d1, x23
    fmov d2, x16
    fmov d3, x14
Lhs_blk16:
    mov w0, #16
    bl Lhs_sort_up16
    add x15, x15, #128
    fmov x16, d2
    cmp x15, x16
    b.ls Lhs_blk16
    fmov x14, d3
    sub x0, x14, x15
    lsr x0, x0, #3
    cmp w0, #1
    b.ls Lhs_merge_init
    cmp w0, #8
    b.hi Lhs_t_9_15
    cmp w0, #2
    b.ne Lhs_t4
    ldp x0, x1, [x15]
    cswap x0, x1, x12
    stp x0, x1, [x15]
    b Lhs_merge_init
Lhs_t4:
    cmp w0, #4
    b.ne Lhs_t6
    ldp x0, x1, [x15]
    ldp x2, x3, [x15, #16]
    cswap x0, x1, x12
    cswap x2, x3, x12
    cswap x0, x2, x12
    cswap x1, x3, x12
    cswap x1, x2, x12
    stp x0, x1, [x15]
    stp x2, x3, [x15, #16]
    b Lhs_merge_init
Lhs_t6:
    cmp w0, #6
    b.ne Lhs_t8
    ldp x0, x1, [x15]
    ldp x2, x3, [x15, #16]
    ldp x4, x6, [x15, #32]
    cswap x0, x6, x12
    cswap x1, x3, x12
    cswap x2, x4, x12
    cswap x1, x2, x12
    cswap x3, x4, x12
    cswap x0, x3, x12
    cswap x2, x6, x12
    cswap x0, x1, x12
    cswap x2, x3, x12
    cswap x4, x6, x12
    cswap x1, x2, x12
    cswap x3, x4, x12
    stp x0, x1, [x15]
    stp x2, x3, [x15, #16]
    stp x4, x6, [x15, #32]
    b Lhs_merge_init
Lhs_t8:
    cmp w0, #8
    b.ne Lhs_tins
    ldp x0, x1, [x15]
    ldp x2, x3, [x15, #16]
    ldp x4, x6, [x15, #32]
    ldp x7, x11, [x15, #48]
    cswap x0, x1, x12
    cswap x2, x3, x12
    cswap x4, x6, x12
    cswap x7, x11, x12
    cswap x0, x2, x12
    cswap x1, x3, x12
    cswap x4, x7, x12
    cswap x6, x11, x12
    cswap x1, x2, x12
    cswap x6, x7, x12
    cswap x0, x4, x12
    cswap x3, x11, x12
    cswap x1, x6, x12
    cswap x2, x7, x12
    cswap x1, x4, x12
    cswap x3, x7, x12
    cswap x2, x4, x12
    cswap x3, x6, x12
    cswap x3, x4, x12
    stp x0, x1, [x15]
    stp x2, x3, [x15, #16]
    stp x4, x6, [x15, #32]
    stp x7, x11, [x15, #48]
    b Lhs_merge_init
Lhs_t_9_15:
    bl Lhs_sort_up16
    b Lhs_merge_init
Lhs_tins:
    add x4, x15, #8
Lhs_tins_loop:
    cmp x4, x14
    b.hs Lhs_merge_init
    ldr x0, [x4]
    mov x1, x4
Lhs_tins_shift:
    ldr x2, [x1, #-8]
    cmp x2, x0
    b.ls Lhs_tins_place
    str x2, [x1]
    sub x1, x1, #8
    cmp x1, x15
    b.ne Lhs_tins_shift
Lhs_tins_place:
    str x0, [x1]
    add x4, x4, #8
    b Lhs_tins_loop
Lhs_merge_init:
    fmov x8, d0
    fmov x23, d1
    mov x15, x8
    mov x16, x9
    mov x22, #128
Lhm_pass:
    mov x11, #0
Lhm_pair:
    add x3, x15, x11
    add x7, x16, x11
    add x0, x11, x22
    cmp x0, x23
    b.lo Lhm_two
    add x13, x15, x23
Lhm_tail_only:
    ldr x1, [x3], #8
    str x1, [x7], #8
    cmp x3, x13
    b.lo Lhm_tail_only
    b Lhm_pass_end
Lhm_two:
    add x13, x15, x0
    mov x4, x13
    add x11, x0, x22
    cmp x11, x23
    csel x11, x23, x11, hi
    add x17, x15, x11
    ldr x1, [x13, #-8]
    ldr x2, [x4]
    cmp x1, x2
    b.hi Lhm_loop
Lhm_fast_copy:
    sub x0, x17, x3
    cmp x0, #16
    b.lo Lhm_fc_8
Lhm_fc_16:
    ldr q0, [x3], #16
    str q0, [x7], #16
    sub x0, x0, #16
    cmp x0, #16
    b.hs Lhm_fc_16
Lhm_fc_8:
    cbz x0, Lhm_pair_next
    ldr x1, [x3], #8
    str x1, [x7], #8
    b Lhm_pair_next
Lhm_loop:
    ldr x1, [x3]
    ldr x2, [x4]
    cmp x1, x2
    csel x6, x1, x2, ls
    str x6, [x7], #8
    cset x12, ls
    add x3, x3, x12, lsl #3
    eor x12, x12, #1
    add x4, x4, x12, lsl #3
    cmp x3, x13
    ccmp x4, x17, #2, lo
    b.lo Lhm_loop
    cmp x3, x13
    b.hs Lhm_rem_b
Lhm_rem_a:
    ldr x1, [x3], #8
    str x1, [x7], #8
    cmp x3, x13
    b.lo Lhm_rem_a
    b Lhm_pair_next
Lhm_rem_b:
    cmp x4, x17
    b.hs Lhm_pair_next
Lhm_rem_b_loop:
    ldr x2, [x4], #8
    str x2, [x7], #8
    cmp x4, x17
    b.lo Lhm_rem_b_loop
Lhm_pair_next:
    cmp x11, x23
    b.lo Lhm_pair
Lhm_pass_end:
    mov x0, x15
    mov x15, x16
    mov x16, x0
    lsl x22, x22, #1
    cmp x22, x23
    b.lo Lhm_pass
    cmp x15, x8
    b.eq Lhatch_sort_next
    mov x3, x15
    mov x7, x8
    mov x0, x23
Lhm_wb_32:
    cmp x0, #32
    b.lo Lhm_wb_16
    ldp q0, q1, [x3], #32
    stp q0, q1, [x7], #32
    sub x0, x0, #32
    b Lhm_wb_32
Lhm_wb_16:
    cmp x0, #16
    b.lo Lhm_wb_8
    ldr q0, [x3], #16
    str q0, [x7], #16
    sub x0, x0, #16
Lhm_wb_8:
    cbz x0, Lhatch_sort_next
    ldr x1, [x3]
    str x1, [x7]
Lhatch_sort_next:
    add w19, w19, #1
    cmp w19, w21
    b.lo Lhatch_sort_line
    ldr x30, [sp], #16
Lhatch_sorted:
    ret

Lhs_sort_up16:
    tbnz w0, #0, Lhs_up16_odd
    fmov d4, x8
    fmov s5, w0
    ldp x0, x1, [x15]
    ldp x2, x3, [x15, #16]
    ldp x4, x6, [x15, #32]
    ldp x7, x11, [x15, #48]
    cswap x0, x1, x8
    cswap x2, x3, x8
    cswap x4, x6, x8
    cswap x7, x11, x8
    cswap x0, x2, x8
    cswap x1, x3, x8
    cswap x4, x7, x8
    cswap x6, x11, x8
    cswap x1, x2, x8
    cswap x6, x7, x8
    cswap x0, x4, x8
    cswap x3, x11, x8
    cswap x1, x6, x8
    cswap x2, x7, x8
    cswap x1, x4, x8
    cswap x3, x7, x8
    cswap x2, x4, x8
    cswap x3, x6, x8
    cswap x3, x4, x8
    fmov w8, s5
    cmp w8, #16
    b.ne Lhs_up16_not16
    ldp x12, x13, [x15, #64]
    ldp x14, x16, [x15, #80]
    ldp x17, x20, [x15, #96]
    ldp x22, x23, [x15, #112]
    cswap x12, x13, x8
    cswap x14, x16, x8
    cswap x17, x20, x8
    cswap x22, x23, x8
    cswap x12, x14, x8
    cswap x13, x16, x8
    cswap x17, x22, x8
    cswap x20, x23, x8
    cswap x13, x14, x8
    cswap x20, x22, x8
    cswap x12, x17, x8
    cswap x16, x23, x8
    cswap x13, x20, x8
    cswap x14, x22, x8
    cswap x13, x17, x8
    cswap x16, x22, x8
    cswap x14, x17, x8
    cswap x16, x20, x8
    cswap x16, x17, x8
    b Lhs_merge88
Lhs_up16_not16:
    cmp w8, #14
    b.ne Lhs_up16_not14
    ldp x12, x13, [x15, #64]
    ldp x14, x16, [x15, #80]
    ldp x17, x20, [x15, #96]
    mov x22, #-1
    mov x23, #-1
    cswap x12, x20, x8
    cswap x13, x16, x8
    cswap x14, x17, x8
    cswap x13, x14, x8
    cswap x16, x17, x8
    cswap x12, x16, x8
    cswap x14, x20, x8
    cswap x12, x13, x8
    cswap x14, x16, x8
    cswap x17, x20, x8
    cswap x13, x14, x8
    cswap x16, x17, x8
    b Lhs_merge88
Lhs_up16_not14:
    cmp w8, #12
    b.ne Lhs_up16_10
    ldp x12, x13, [x15, #64]
    ldp x14, x16, [x15, #80]
    mov x17, #-1
    mov x20, #-1
    mov x22, #-1
    mov x23, #-1
    cswap x12, x13, x8
    cswap x14, x16, x8
    cswap x12, x14, x8
    cswap x13, x16, x8
    cswap x13, x14, x8
    b Lhs_merge88
Lhs_up16_10:
    ldp x12, x13, [x15, #64]
    mov x14, #-1
    mov x16, #-1
    mov x17, #-1
    mov x20, #-1
    mov x22, #-1
    mov x23, #-1
    cswap x12, x13, x8
Lhs_merge88:
    cswap x0, x12, x8
    cswap x4, x17, x8
    cswap x4, x12, x8
    cswap x2, x14, x8
    cswap x7, x22, x8
    cswap x7, x14, x8
    cswap x2, x4, x8
    cswap x7, x12, x8
    cswap x14, x17, x8
    cswap x1, x13, x8
    cswap x6, x20, x8
    cswap x6, x13, x8
    cswap x3, x16, x8
    cswap x11, x23, x8
    cswap x11, x16, x8
    cswap x3, x6, x8
    cswap x11, x13, x8
    cswap x16, x20, x8
    cswap x1, x2, x8
    cswap x3, x4, x8
    cswap x6, x7, x8
    cswap x11, x12, x8
    cswap x13, x14, x8
    cswap x16, x17, x8
    cswap x20, x22, x8
    stp x0, x1, [x15]
    stp x2, x3, [x15, #16]
    stp x4, x6, [x15, #32]
    stp x7, x11, [x15, #48]
    stp x12, x13, [x15, #64]
    fmov w8, s5
    cmp w8, #10
    b.eq Lhs_up16_done
    stp x14, x16, [x15, #80]
    cmp w8, #12
    b.eq Lhs_up16_done
    stp x17, x20, [x15, #96]
    cmp w8, #14
    b.eq Lhs_up16_done
    stp x22, x23, [x15, #112]
Lhs_up16_done:
    fmov x8, d4
    ret
Lhs_up16_odd:
    add x14, x15, x0, lsl #3
    add x4, x15, #8
Lhs_odd_loop:
    cmp x4, x14
    b.hs Lhs_odd_done
    ldr x0, [x4]
    mov x1, x4
Lhs_odd_shift:
    ldr x2, [x1, #-8]
    cmp x2, x0
    b.ls Lhs_odd_place
    str x2, [x1]
    sub x1, x1, #8
    cmp x1, x15
    b.ne Lhs_odd_shift
Lhs_odd_place:
    str x0, [x1]
    add x4, x4, #8
    b Lhs_odd_loop
Lhs_odd_done:
    ret

.macro sort_columns a, b, c, d
    umin v16.4s, \a\().4s, \c\().4s
    umax v17.4s, \a\().4s, \c\().4s
    umin v18.4s, \b\().4s, \d\().4s
    umax v19.4s, \b\().4s, \d\().4s
    umin v20.4s, v16.4s, v18.4s
    umax v21.4s, v16.4s, v18.4s
    umin v22.4s, v17.4s, v19.4s
    umax v23.4s, v17.4s, v19.4s
    umin v16.4s, v21.4s, v22.4s
    umax v17.4s, v21.4s, v22.4s
    trn1 v18.4s, v20.4s, v16.4s
    trn2 v19.4s, v20.4s, v16.4s
    trn1 v21.4s, v17.4s, v23.4s
    trn2 v22.4s, v17.4s, v23.4s
    trn1 \a\().2d, v18.2d, v21.2d
    trn1 \b\().2d, v19.2d, v22.2d
    trn2 \c\().2d, v18.2d, v21.2d
    trn2 \d\().2d, v19.2d, v22.2d
.endm

.macro turn_lanes a
    rev64 \a\().4s, \a\().4s
    ext \a\().16b, \a\().16b, \a\().16b, #8
.endm

.macro settle_pair a, b
    trn1 v16.2d, \a\().2d, \b\().2d
    trn2 v17.2d, \a\().2d, \b\().2d
    umin v18.4s, v16.4s, v17.4s
    umax v19.4s, v16.4s, v17.4s
    trn1 v16.4s, v18.4s, v19.4s
    trn2 v17.4s, v18.4s, v19.4s
    umin v18.4s, v16.4s, v17.4s
    umax v19.4s, v16.4s, v17.4s
    zip1 \a\().4s, v18.4s, v19.4s
    zip2 \b\().4s, v18.4s, v19.4s
.endm

.macro split_pair a, b
    umin v16.4s, \a\().4s, \b\().4s
    umax \b\().4s, \a\().4s, \b\().4s
    mov \a\().16b, v16.16b
.endm

.macro split_to a, b, lo, hi
    umin \lo\().4s, \a\().4s, \b\().4s
    umax \hi\().4s, \a\().4s, \b\().4s
.endm

.macro sort_sixteen a, b, c, d
    sort_columns \a, \b, \c, \d
    turn_lanes \b
    turn_lanes \d
    split_to \a, \b, v20, v21
    split_to \c, \d, v22, v23
    settle_pair v20, v21
    settle_pair v22, v23
    turn_lanes v22
    turn_lanes v23
    split_to v20, v23, \a, \d
    split_to v21, v22, \b, \c
    split_to \a, \b, v20, v21
    split_to \d, \c, v22, v23
    settle_pair v20, v21
    settle_pair v22, v23
    mov \a\().16b, v20.16b
    mov \b\().16b, v21.16b
    mov \c\().16b, v22.16b
    mov \d\().16b, v23.16b
.endm

.macro sort_eight a, b
    ext v16.16b, \a\().16b, \a\().16b, #8
    ext v17.16b, \b\().16b, \b\().16b, #8
    umin v18.4s, \a\().4s, v16.4s
    umax v19.4s, \a\().4s, v16.4s
    umin v20.4s, \b\().4s, v17.4s
    umax v21.4s, \b\().4s, v17.4s
    trn1 \a\().2d, v18.2d, v19.2d
    trn1 \b\().2d, v20.2d, v21.2d
    rev64 v16.4s, \a\().4s
    rev64 v17.4s, \b\().4s
    umin v18.4s, \a\().4s, v16.4s
    umax v19.4s, \a\().4s, v16.4s
    umin v20.4s, \b\().4s, v17.4s
    umax v21.4s, \b\().4s, v17.4s
    trn1 \a\().4s, v18.4s, v19.4s
    trn1 \b\().4s, v20.4s, v21.4s
    ext v16.16b, \a\().16b, \a\().16b, #4
    ext v17.16b, \b\().16b, \b\().16b, #4
    uminp v18.2s, v16.2s, v16.2s
    umaxp v19.2s, v16.2s, v16.2s
    uminp v20.2s, v17.2s, v17.2s
    umaxp v21.2s, v17.2s, v17.2s
    ins \a\().s[1], v18.s[0]
    ins \a\().s[2], v19.s[0]
    ins \b\().s[1], v20.s[0]
    ins \b\().s[2], v21.s[0]
    turn_lanes \b
    split_pair \a, \b
    settle_pair \a, \b
.endm

sort_places:
    area x11, CROSS_X
    sub w12, w20, #4
Lplaces_scatter4:
    cmp w1, w12
    b.gt Lplaces_scatter
    ldp w0, w2, [x8], #8
    ldp w13, w14, [x8], #8
    ldp w15, w16, [x9], #8
    ldp w17, w21, [x9], #8
    ldr w19, [x4, x0, lsl #2]
    str w15, [x11, x19, lsl #2]
    add w19, w19, #1
    str w19, [x4, x0, lsl #2]
    ldr w19, [x4, x2, lsl #2]
    str w16, [x11, x19, lsl #2]
    add w19, w19, #1
    str w19, [x4, x2, lsl #2]
    ldr w19, [x4, x13, lsl #2]
    str w17, [x11, x19, lsl #2]
    add w19, w19, #1
    str w19, [x4, x13, lsl #2]
    ldr w19, [x4, x14, lsl #2]
    str w21, [x11, x19, lsl #2]
    add w19, w19, #1
    str w19, [x4, x14, lsl #2]
    add w1, w1, #4
    b Lplaces_scatter4
Lplaces_scatter:
    cmp w1, w20
    b.hs Lplaces_scattered
    ldr w0, [x8], #4
    ldr w2, [x9], #4
    ldr w19, [x4, x0, lsl #2]
    str w2, [x11, x19, lsl #2]
    add w19, w19, #1
    str w19, [x4, x0, lsl #2]
    add w1, w1, #1
    b Lplaces_scatter
Lplaces_scattered:
    ldr w21, [x28, #TC.nlines]
    ldp q24, q25, [x24]
    ldp q26, q27, [x24, #32]
    ldr w1, [x5], #4
Lplaces_line:
    ldr w2, [x5], #4
    sub w0, w2, w1
    add x3, x11, x1, lsl #2
    add x4, x10, x1, lsl #2
    mov w1, w2
    cmp w0, #4
    b.hi Lplaces_gt4
    cbz w0, Lplaces_next
    cmp w0, #2
    b.ne Lplaces_four
    ldp w12, w13, [x3]
    cmp w12, w13
    csel w14, w12, w13, ls
    csel w13, w13, w12, ls
    stp w14, w13, [x4]
Lplaces_next:
    subs w21, w21, #1
    b.ne Lplaces_line
    ret
Lplaces_four:
    dup v28.4s, w0
    ldr q0, [x3]
    cmhi v1.4s, v28.4s, v24.4s
    orn v0.16b, v0.16b, v1.16b
    ext v1.16b, v0.16b, v0.16b, #8
    umin v2.4s, v0.4s, v1.4s
    umax v3.4s, v0.4s, v1.4s
    zip1 v0.2s, v2.2s, v3.2s
    zip2 v1.2s, v2.2s, v3.2s
    umin v2.2s, v0.2s, v1.2s
    umax v3.2s, v0.2s, v1.2s
    ext v0.8b, v2.8b, v3.8b, #4
    uminp v1.2s, v0.2s, v0.2s
    umaxp v4.2s, v0.2s, v0.2s
    ins v2.s[1], v1.s[0]
    ins v2.s[2], v4.s[0]
    ins v2.s[3], v3.s[1]
    str q2, [x4]
    subs w21, w21, #1
    b.ne Lplaces_line
    ret
Lplaces_gt4:
    cmp w0, #16
    b.hi Lplaces_long
    dup v28.4s, w0
    cmp w0, #8
    b.hi Lplaces_medium
    ldp q0, q1, [x3]
    cmhi v5.4s, v28.4s, v25.4s
    orn v1.16b, v1.16b, v5.16b
    sort_eight v0, v1
    stp q0, q1, [x4]
    subs w21, w21, #1
    b.ne Lplaces_line
    ret
Lplaces_medium:
    ldp q0, q1, [x3]
    ldp q2, q3, [x3, #32]
    cmhi v6.4s, v28.4s, v26.4s
    cmhi v7.4s, v28.4s, v27.4s
    orn v2.16b, v2.16b, v6.16b
    orn v3.16b, v3.16b, v7.16b
    sort_sixteen v0, v1, v2, v3
    stp q0, q1, [x4]
    stp q2, q3, [x4, #32]
    subs w21, w21, #1
    b.ne Lplaces_line
    ret
Lplaces_long:
    mov w12, w0
Lplaces_block:
    cmp w12, #24
    b.ls Lplaces_block_le24
    ldp q0, q1, [x3]
    ldp q2, q3, [x3, #32]
    ldp q4, q5, [x3, #64]
    ldp q6, q7, [x3, #96]
    cmp w12, #32
    b.hs Lplaces_block_full
    sub w13, w12, #16
    dup v29.4s, w13
    cmhi v22.4s, v29.4s, v26.4s
    cmhi v23.4s, v29.4s, v27.4s
    orn v6.16b, v6.16b, v22.16b
    orn v7.16b, v7.16b, v23.16b
Lplaces_block_full:
    sort_sixteen v0, v1, v2, v3
    sort_sixteen v4, v5, v6, v7
    turn_lanes v4
    turn_lanes v5
    turn_lanes v6
    turn_lanes v7
    split_to v0, v7, v8, v15
    split_to v1, v6, v9, v14
    split_to v2, v5, v10, v13
    split_to v3, v4, v11, v12
    split_to v8, v10, v0, v2
    split_to v9, v11, v1, v3
    split_to v15, v13, v7, v5
    split_to v14, v12, v6, v4
    split_to v0, v1, v8, v9
    split_to v2, v3, v10, v11
    split_to v7, v6, v15, v14
    split_to v5, v4, v13, v12
    settle_pair v8, v9
    settle_pair v10, v11
    settle_pair v15, v14
    settle_pair v13, v12
    cmp w0, #32
    b.hi Lplaces_huge_step
    stp q8, q9, [x4]
    stp q10, q11, [x4, #32]
    stp q15, q14, [x4, #64]
    stp q13, q12, [x4, #96]
    subs w21, w21, #1
    b.ne Lplaces_line
    ret
Lplaces_block_le24:
    cmp w12, #16
    b.ls Lplaces_huge_tail
    ldp q0, q1, [x3]
    ldp q2, q3, [x3, #32]
    ldp q4, q5, [x3, #64]
    sub w13, w12, #16
    dup v29.4s, w13
    cmhi v20.4s, v29.4s, v24.4s
    cmhi v21.4s, v29.4s, v25.4s
    orn v4.16b, v4.16b, v20.16b
    orn v5.16b, v5.16b, v21.16b
    sort_sixteen v0, v1, v2, v3
    sort_eight v4, v5
    turn_lanes v4
    turn_lanes v5
    split_to v2, v5, v10, v13
    split_to v3, v4, v11, v12
    split_to v0, v10, v8, v2
    split_to v1, v11, v9, v3
    split_to v8, v9, v0, v1
    split_to v2, v3, v10, v11
    split_to v13, v12, v5, v4
    settle_pair v0, v1
    settle_pair v10, v11
    settle_pair v5, v4
    stp q0, q1, [x4]
    stp q10, q11, [x4, #32]
    stp q5, q4, [x4, #64]
    cmp w0, #32
    b.hi Lplaces_huge_merge
    subs w21, w21, #1
    b.ne Lplaces_line
    ret
Lplaces_huge_step:
    stp q8, q9, [x4], #32
    stp q10, q11, [x4], #32
    stp q15, q14, [x4], #32
    stp q13, q12, [x4], #32
    add x3, x3, #128
    subs w12, w12, #32
    b.hi Lplaces_block
    b Lplaces_huge_merge
Lplaces_huge_tail:
    dup v28.4s, w12
    cmp w12, #8
    b.hi Lplaces_ht_16
    cmp w12, #4
    b.hi Lplaces_ht_8
    cmp w12, #2
    b.ne Lplaces_ht_4
    ldp w13, w14, [x3]
    cmp w13, w14
    csel w15, w13, w14, ls
    csel w14, w14, w13, ls
    stp w15, w14, [x4]
    b Lplaces_huge_merge
Lplaces_ht_4:
    ldr q0, [x3]
    cmhi v1.4s, v28.4s, v24.4s
    orn v0.16b, v0.16b, v1.16b
    ext v1.16b, v0.16b, v0.16b, #8
    umin v2.4s, v0.4s, v1.4s
    umax v3.4s, v0.4s, v1.4s
    zip1 v0.2s, v2.2s, v3.2s
    zip2 v1.2s, v2.2s, v3.2s
    umin v2.2s, v0.2s, v1.2s
    umax v3.2s, v0.2s, v1.2s
    ext v0.8b, v2.8b, v3.8b, #4
    uminp v1.2s, v0.2s, v0.2s
    umaxp v4.2s, v0.2s, v0.2s
    ins v2.s[1], v1.s[0]
    ins v2.s[2], v4.s[0]
    ins v2.s[3], v3.s[1]
    str q2, [x4]
    b Lplaces_huge_merge
Lplaces_ht_8:
    ldp q0, q1, [x3]
    cmhi v5.4s, v28.4s, v25.4s
    orn v1.16b, v1.16b, v5.16b
    sort_eight v0, v1
    stp q0, q1, [x4]
    b Lplaces_huge_merge
Lplaces_ht_16:
    ldp q0, q1, [x3]
    ldp q2, q3, [x3, #32]
    cmhi v6.4s, v28.4s, v26.4s
    cmhi v7.4s, v28.4s, v27.4s
    orn v2.16b, v2.16b, v6.16b
    orn v3.16b, v3.16b, v7.16b
    sort_sixteen v0, v1, v2, v3
    stp q0, q1, [x4]
    stp q2, q3, [x4, #32]
Lplaces_huge_merge:
    lsl x0, x0, #2
    add x3, x10, x1, lsl #2
    add x4, x11, x1, lsl #2
    sub x3, x3, x0
    sub x4, x4, x0
    mov x13, #128
Lplaces_pass:
    mov x12, #0
Lplaces_runs:
    add x14, x12, x13
    cmp x14, x0
    csel x14, x14, x0, lo
    add x15, x14, x13
    cmp x15, x0
    csel x15, x15, x0, lo
    add x6, x3, x12
    add x7, x3, x14
    add x16, x4, x12
    mov x12, x15
    add x14, x3, x14
    add x15, x3, x15
Lplaces_step:
    cmp x6, x14
    b.hs Lplaces_right
    cmp x7, x15
    b.hs Lplaces_left
    ldr w2, [x6]
    ldr w17, [x7]
    cmp w2, w17
    csel w19, w2, w17, ls
    str w19, [x16], #4
    cset x19, ls
    add x6, x6, x19, lsl #2
    eor x19, x19, #1
    add x7, x7, x19, lsl #2
    b Lplaces_step
Lplaces_left:
    ldr w2, [x6], #4
    str w2, [x16], #4
    cmp x6, x14
    b.lo Lplaces_left
    b Lplaces_merged
Lplaces_right:
    cmp x7, x15
    b.hs Lplaces_merged
    ldr w2, [x7], #4
    str w2, [x16], #4
    b Lplaces_right
Lplaces_merged:
    cmp x12, x0
    b.lo Lplaces_runs
    mov x2, x3
    mov x3, x4
    mov x4, x2
    lsl x13, x13, #1
    cmp x13, x0
    b.lo Lplaces_pass
    add x4, x10, x1, lsl #2
    sub x4, x4, x0
    cmp x3, x4
    b.eq Lplaces_settled
Lplaces_copy:
    ldr w2, [x3], #4
    str w2, [x4], #4
    subs x0, x0, #4
    b.ne Lplaces_copy
Lplaces_settled:
    subs w21, w21, #1
    b.ne Lplaces_line
    ret

persist_hatch:
    ldr w1, [x28, #TC.nlines]
    ldr w2, [x28, #TC.ncross]
    add w1, w1, w2
    lsl w1, w1, #2
    add w1, w1, #76
    invoke reserve
    str x5, [x28, #TC.save + 120]
    ldr w0, [x28, #TC.jbase]
    str w0, [x5]
    ldr w1, [x28, #TC.nlines]
    str w1, [x5, #4]
    address x4, x28, LINE_FIRST
    add x5, x5, #8
    add w1, w1, #1
    lsl x1, x1, #2
    invoke copy_bytes
    ldr w1, [x28, #TC.ncross]
    area x4, CROSS_SORT
    lsl x1, x1, #2
    invoke copy_bytes
Lpersist_hatch_done:
    ldr x0, [x28, #TC.save + 120]
    ret
.p2align 6
