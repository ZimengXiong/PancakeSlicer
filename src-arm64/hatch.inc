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
    add x16, x25, #axis_inverse
    ldr d30, [x16]
    add x16, x25, #axis_step_d
    ldr x1, [x16]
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
    add x16, x28, #TC.pitch
    str x1, [x16]
    dup v30.2d, v30.d[0]
    mov v31.16b, v30.16b
    add x16, x24, #int_bias
    ld1r {v28.4s}, [x16]
    negs w0, w0
    fmov s26, w0
    dup v26.4s, v26.s[0]
    mov v27.16b, v26.16b
    str wzr, [x28, #TC.ncross]
    str wzr, [x28, #TC.nlines]
    cmp w21, #0
    b.ne Lhatch_some
    str wzr, [x28, #TC.jbase]
    address x0, x28, LINE_FIRST
    str xzr, [x0]
    ret
Lhatch_some:
    add x16, x24, #int_max
    ld1r {v24.4s}, [x16]
    add x16, x24, #int_min
    ld1r {v22.4s}, [x16]
    mov w19, #0
Lhatch_level_contour:
    ldr w1, [x10, x19, lsl #2]
    ldr w2, [x11, x19, lsl #2]
    add w2, w2, w1
Lhatch_level:
    add x16, x8, x1, lsl #2
    ldr q0, [x16]
    add x16, x9, x1, lsl #2
    ldr q2, [x16]
    add v6.4s, v2.4s, v0.4s
    sub v4.4s, v2.4s, v0.4s
    add v4.4s, v4.4s, v28.4s
    bit v4.16b, v6.16b, v26.16b
    ldr w12, [x28, #TC.dir]
    cmp w12, #2
    b.lo Lhatch_diagonal
    mov v4.16b, v2.16b
    ldr w12, [x28, #TC.dir]
    cmp w12, #3
    b.ne Lhatch_diagonal
    mov v4.16b, v0.16b
Lhatch_diagonal:
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    fmul v4.2d, v4.2d, v30.2d
    fmul v5.2d, v5.2d, v31.2d
    frintp v4.2d, v4.2d
    frintp v5.2d, v5.2d
    fcvtzs v4.2d, v4.2d
    xtn v4.2s, v4.2d
    fcvtzs v5.2d, v5.2d
    xtn2 v4.4s, v5.2d
    add x16, x5, x1, lsl #2
    str q4, [x16]
    mov w0, w2
    sub w0, w0, w1
    fmov s6, w0
    dup v6.4s, v6.s[0]
    ldr q20, [x24]
    cmgt v6.4s, v6.4s, v20.4s
    smin v0.4s, v24.4s, v4.4s
    smax v2.4s, v22.4s, v4.4s
    bit v24.16b, v0.16b, v6.16b
    bit v22.16b, v2.16b, v6.16b
    add w1, w1, #4
    cmp w1, w2
    b.ls Lhatch_level
    add w19, w19, #1
    cmp w19, w21
    b.lo Lhatch_level_contour
    mov v0.16b, v24.16b
    ext v2.16b, v0.16b, v0.16b, #8
    smin v0.4s, v0.4s, v2.4s
    rev64 v2.4s, v0.4s
    smin v0.4s, v0.4s, v2.4s
    fmov w23, s0
    mov v0.16b, v22.16b
    ext v2.16b, v0.16b, v0.16b, #8
    smax v0.4s, v0.4s, v2.4s
    rev64 v2.4s, v0.4s
    smax v0.4s, v0.4s, v2.4s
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
    stp q0, q1, [x4]
    add x16, x4, #32
    stp q0, q1, [x16]
    add x4, x4, #64
    subs w1, w1, #1
    b.pl Lhatch_clear
    mov w19, #0
    mov w20, #0
Lhatch_contour:
    ldr w1, [x10, x19, lsl #2]
    ldr w2, [x11, x19, lsl #2]
    add w2, w2, w1
Lhatch_scan:
    add x16, x5, x1, lsl #2
    ldp q0, q1, [x16]
    add x16, x5, x1, lsl #2
    add x16, x16, #32
    ldp q2, q3, [x16]
    add x16, x5, x1, lsl #2
    add x16, x16, #4
    ldp q20, q21, [x16]
    cmeq v0.4s, v0.4s, v20.4s
    cmeq v1.4s, v1.4s, v21.4s
    add x16, x5, x1, lsl #2
    add x16, x16, #36
    ldp q20, q21, [x16]
    cmeq v2.4s, v2.4s, v20.4s
    cmeq v3.4s, v3.4s, v21.4s
    xtn v20.4h, v0.4s
    xtn2 v20.8h, v1.4s
    xtn v20.8b, v20.8h
    fmov x12, d20
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    xtn v20.4h, v2.4s
    xtn2 v20.8h, v3.4s
    xtn v20.8b, v20.8h
    fmov x12, d20
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x4, x12, #56
    lsl w4, w4, #8
    orr w0, w0, w4
    mov w13, #65535
    eor w0, w0, w13
    mov w4, w2
    sub w4, w4, w1
    cmp w4, #16
    b.hs Lhatch_full
    mov w12, #-1
    lsl w12, w12, w4
    cmp w4, #32
    csel w12, w12, wzr, lo
    bic w0, w0, w12
Lhatch_full:
    cmp w0, #0
    b.eq Lhatch_scan_next
Lhatch_edge:
    rbit w4, w0
    clz w4, w4
    sub w12, w0, #1
    and w0, w0, w12
    add w4, w4, w1
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x19, [sp, #-16]!
    ldr w0, [x8, x4, lsl #2]
    ldr w1, [x9, x4, lsl #2]
    add x16, x8, x4, lsl #2
    ldr w2, [x16, #4]
    add x16, x9, x4, lsl #2
    ldr w19, [x16, #4]
    ldr w12, [x28, #TC.dir]
    cmp w12, #2
    b.hs Lhatch_axial
    ldr w12, [x28, #TC.dir]
    cmp w12, #0
    b.ne Lhatch_turned
    sub w1, w1, w0
    add w22, w1, w0, lsl #1
    movz w17, #0x5a00, lsl #0
    movk w17, #0x262, lsl #16
    add w0, w1, w17
    sub w19, w19, w2
    add w2, w19, w2, lsl #1
    movz w13, #0x5a00, lsl #0
    movk w13, #0x262, lsl #16
    add w19, w19, w13
    b Lhatch_mapped
Lhatch_turned:
    movz w17, #0x5a00, lsl #0
    movk w17, #0x262, lsl #16
    add w22, w1, w17
    sub w22, w22, w0
    add w0, w0, w1
    movz w17, #0x5a00, lsl #0
    movk w17, #0x262, lsl #16
    add w1, w19, w17
    sub w1, w1, w2
    add w19, w19, w2
    mov w2, w1
    b Lhatch_mapped
Lhatch_axial:
    ldr w12, [x28, #TC.dir]
    cmp w12, #3
    b.ne Lhatch_horizontal
    mov w12, w0
    mov w0, w1
    mov w1, w12
    mov w12, w2
    mov w2, w19
    mov w19, w12
Lhatch_horizontal:
    mov w22, w0
    mov w0, w1
Lhatch_mapped:
    scvtf d0, w22
    scvtf d2, w0
    scvtf d4, w2
    scvtf d6, w19
    fsub d4, d4, d0
    fsub d6, d6, d2
    fdiv d4, d4, d6
    ldr w0, [x5, x4, lsl #2]
    add x16, x5, x4, lsl #2
    ldr w1, [x16, #4]
    mov w2, w0
    cmp w0, w1
    csel w0, w1, w0, gt
    csel w1, w2, w1, gt
Lhatch_line_body:
    scvtf d8, w0
    add x16, x28, #TC.pitch
    ldr d20, [x16]
    fmul d8, d8, d20
    fsub d8, d8, d2
    fmadd d8, d4, d8, d0
    fcvtns w2, d8
    mov w19, w0
    sub w19, w19, w23
    address x22, x28, LINE_COUNT
    ldr w12, [x22, x19, lsl #2]
    add w12, w12, #1
    str w12, [x22, x19, lsl #2]
    area x22, CROSS_LINE
    str w19, [x22, x20, lsl #2]
    lsl x2, x2, #32
    orr x2, x2, x4
    area x22, CROSS_KEY
    str x2, [x22, x20, lsl #3]
    add w20, w20, #1
    add w0, w0, #1
    cmp w0, w1
    b.lo Lhatch_line_body
    ldr x19, [sp], #16
    ldr x2, [sp], #16
    ldr x1, [sp], #16
    ldr x0, [sp], #16
    movz w13, #0x1f, lsl #16
    cmp w20, w13
    b.hi too_complex
    cmp w0, #0
    b.ne Lhatch_edge
Lhatch_scan_next:
    add w1, w1, #16
    cmp w1, w2
    b.lo Lhatch_scan
    add w19, w19, #1
    cmp w19, w21
    b.lo Lhatch_contour
    str w20, [x28, #TC.ncross]
    address x4, x28, LINE_COUNT
    address x5, x28, LINE_FIRST
    ldr w2, [x28, #TC.nlines]
    mov w0, #0
    mov w1, #0
Lhatch_prefix:
    str w0, [x5, x1, lsl #2]
    ldr w8, [x4, x1, lsl #2]
    str w0, [x4, x1, lsl #2]
    add w0, w0, w8
    add w1, w1, #1
    cmp w1, w2
    b.ls Lhatch_prefix
    area x8, CROSS_LINE
    area x9, CROSS_KEY
    area x10, CROSS_SORT
    mov w1, #0
    cmp w20, #0
    b.eq Lhatch_sorted
Lhatch_scatter:
    ldr w0, [x8, x1, lsl #2]
    ldr x2, [x9, x1, lsl #3]
    ldr w19, [x4, x0, lsl #2]
    str x2, [x10, x19, lsl #3]
    add w19, w19, #1
    str w19, [x4, x0, lsl #2]
    add w1, w1, #1
    cmp w1, w20
    b.lo Lhatch_scatter
    mov w19, #0
Lhatch_sort_line:
    ldr w1, [x5, x19, lsl #2]
    add x16, x5, x19, lsl #2
    ldr w2, [x16, #4]
    add x8, x10, x1, lsl #3
    add x9, x10, x2, lsl #3
    add x4, x8, #8
Lhatch_insert:
    cmp x4, x9
    b.hs Lhatch_sort_next
    ldr x0, [x4]
    mov x1, x4
Lhatch_shift:
    ldr x2, [x1, #-8]
    cmp x2, x0
    b.ls Lhatch_place
    str x2, [x1]
    sub x1, x1, #8
    cmp x1, x8
    b.ne Lhatch_shift
Lhatch_place:
    str x0, [x1]
    add x4, x4, #8
    b Lhatch_insert
Lhatch_sort_next:
    add w19, w19, #1
    ldr w13, [x28, #TC.nlines]
    cmp w19, w13
    b.lo Lhatch_sort_line
Lhatch_sorted:
    ret

persist_hatch:
    ldr x5, [x28, #TC.persist]
    add x16, x28, #TC.save + 120
    str x5, [x16]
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
    cmp w1, #0
    b.eq Lpersist_hatch_done
Lpersist_hatch_cross:
    ldr w0, [x4, #4]
    str w0, [x5]
    add x4, x4, #8
    add x5, x5, #4
    subs w1, w1, #1
    b.ne Lpersist_hatch_cross
Lpersist_hatch_done:
    add x5, x5, #67
    mov x13, #-64
    and x5, x5, x13
    str x5, [x28, #TC.persist]
    add x16, x28, #TC.save + 120
    ldr x0, [x16]
    ret
