simplify:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w21, [x4, #SET.nc]
    add x16, x28, #TC.eps
    ld1r {v28.2d}, [x16]
    ldr d26, [x28, #TC.eps2]
    ldr q30, [x24, #sign_both]
    movi v24.2d, #0
    movi v25.2d, #0
    mov w5, #16
    mov w19, #0
    mov w22, #0
Lsimplify_contour:
    cmp w19, w21
    b.hs Lsimplify_done
    ldr w1, [x10, x19, lsl #2]
    ldr w20, [x11, x19, lsl #2]
    add w19, w19, #1
    cmp w20, #3
    b.lo Lsimplify_contour
    add w20, w20, w1
    ldr s0, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    ldr w0, [x8, x1, lsl #2]
    str w0, [x8, x5, lsl #2]
    ldr w0, [x9, x1, lsl #2]
    str w0, [x9, x5, lsl #2]
    add w23, w5, #1
    mov w2, #0
Lsimplify_next:
    add w1, w1, #1
    ldr s4, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ld1 {v4.s}[1], [x16]
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
Lsimplify_again:
    fsub v6.2d, v4.2d, v0.2d
    fmul v8.2d, v6.2d, v6.2d
    faddp v8.2d, v8.2d, v8.2d
    cbz w2, Lsimplify_open
    ext v14.16b, v6.16b, v6.16b, #8
    fmul v16.2d, v10.2d, v14.2d
    fmul v18.2d, v12.2d, v14.2d
    dup v29.2d, v16.d[1]
    fsub d16, d16, d29
    dup v16.2d, v16.d[0]
    dup v29.2d, v18.d[1]
    fsub d18, d18, d29
    dup v18.2d, v18.d[0]
    fcmp d16, d24
    b.lt Lsimplify_corner
    fcmp d18, d24
    b.gt Lsimplify_corner
    fcmp d8, d22
    b.lt Lsimplify_corner
Lsimplify_open:
    cmp w1, w20
    b.eq Lsimplify_end
    mov w0, w1
    fcmp d8, d26
    b.le Lsimplify_next
    mov v22.16b, v8.16b
    str x2, [sp, #-16]!
    fmov x0, d8
    lsl x4, x0, #12
    cbnz x4, Lsimplify_interpolate
    mov x13, #52
    mov x14, #1
    lsl x14, x14, x13
    and x12, x0, x14
    cbz x12, Lsimplify_interpolate
    lsr x0, x0, #52
    lsr w0, w0, #1
    negs w0, w0
    add w0, w0, #1534
    lsl x0, x0, #52
    b Lsimplify_inv_ready
Lsimplify_interpolate:
    lsr x0, x0, #37
    mov w4, w0
    mov w13, #511
    and w4, w4, w13
    lsr w0, w0, #9
    mov w2, w0
    mov w13, #127
    and w2, w2, w13
    add x16, x24, x2, lsl #2
    ldr w2, [x16, #invlen_table]
    str x1, [sp, #-16]!
    mov w1, w2
    mov w13, #1023
    and w1, w1, w13
    mul w4, w4, w1
    ldr x1, [sp], #16
    mov w13, #-1024
    and w2, w2, w13
    lsr w2, w2, #3
    sub w2, w2, w4
    lsr w2, w2, #9
    lsr w0, w0, #6
    sub w0, w0, #1
    lsr w0, w0, #1
    negs w0, w0
    add w0, w0, #1532
    lsl w0, w0, #16
    add w0, w0, w2
    lsl x0, x0, #36
Lsimplify_inv_ready:
    fmov d14, x0
    mov w0, w1
    ldr x2, [sp], #16
    fmul d14, d14, d28
    dup v14.2d, v14.d[0]
    ext v16.16b, v6.16b, v6.16b, #8
    fmul v16.2d, v16.2d, v14.2d
    fsub d29, d6, d16
    fadd v20.2d, v6.2d, v16.2d
    ins v20.d[0], v29.d[0]
    eor v16.16b, v16.16b, v30.16b
    fsub d29, d6, d16
    fadd v18.2d, v6.2d, v16.2d
    ins v18.d[0], v29.d[0]
    cbnz w2, Lsimplify_narrow
    mov v10.16b, v18.16b
    mov v12.16b, v20.16b
    mov w2, #1
    b Lsimplify_next
Lsimplify_narrow:
    ext v14.16b, v18.16b, v18.16b, #8
    fmul v14.2d, v14.2d, v10.2d
    dup v29.2d, v14.d[1]
    fsub d14, d14, d29
    dup v14.2d, v14.d[0]
    fcmp d14, d24
    b.le Lsimplify_keep_lo
    mov v10.16b, v18.16b
Lsimplify_keep_lo:
    ext v14.16b, v12.16b, v12.16b, #8
    fmul v14.2d, v14.2d, v20.2d
    dup v29.2d, v14.d[1]
    fsub d14, d14, d29
    dup v14.2d, v14.d[0]
    fcmp d14, d24
    b.le Lsimplify_next
    mov v12.16b, v20.16b
    b Lsimplify_next
Lsimplify_corner:
    ldr s0, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    ldr w4, [x8, x0, lsl #2]
    str w4, [x8, x23, lsl #2]
    ldr w4, [x9, x0, lsl #2]
    str w4, [x9, x23, lsl #2]
    add w23, w23, #1
    mov w2, #0
    b Lsimplify_again
Lsimplify_end:
    mov w1, w23
    sub w1, w1, w5
    fcmp d8, d26
    b.gt Lsimplify_count
    sub w1, w1, #1
Lsimplify_count:
    cmp w1, #3
    b.lo Lsimplify_contour
    add w2, w5, w1
    ldr w4, [x8, x5, lsl #2]
    str w4, [x8, x2, lsl #2]
    add x16, x8, x2, lsl #2
    ldr w4, [x16, #-4]
    add x16, x8, x5, lsl #2
    str w4, [x16, #-4]
    ldr w4, [x9, x5, lsl #2]
    str w4, [x9, x2, lsl #2]
    add x16, x9, x2, lsl #2
    ldr w4, [x16, #-4]
    add x16, x9, x5, lsl #2
    str w4, [x16, #-4]
    add x16, x8, x5, lsl #2
    ld1r {v16.4s}, [x16]
    add x16, x9, x5, lsl #2
    ld1r {v18.4s}, [x16]
    movi v12.2d, #0
    movi v13.2d, #0
    movi v14.2d, #0
    movi v15.2d, #0
    mov w4, w5
Lsimplify_area:
    mov w0, w2
    sub w0, w0, w4
    fmov s10, w0
    dup v10.4s, v10.s[0]
    mov v11.16b, v10.16b
    ldp q20, q21, [x24]
    cmgt v10.4s, v10.4s, v20.4s
    cmgt v11.4s, v11.4s, v21.4s
    add x16, x8, x4, lsl #2
    ldr q0, [x16]
    add x16, x9, x4, lsl #2
    ldr q2, [x16]
    add x16, x8, x4, lsl #2
    ldr q4, [x16, #4]
    add x16, x9, x4, lsl #2
    ldr q6, [x16, #4]
    sub v0.4s, v0.4s, v16.4s
    sub v2.4s, v2.4s, v18.4s
    sub v4.4s, v4.4s, v16.4s
    sub v6.4s, v6.4s, v18.4s
    sxtl2 v1.2d, v0.4s
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    sxtl2 v3.2d, v2.4s
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmul v0.2d, v0.2d, v6.2d
    fmul v1.2d, v1.2d, v7.2d
    fmls v0.2d, v2.2d, v4.2d
    fmls v1.2d, v3.2d, v5.2d
    sxtl2 v9.2d, v10.4s
    sxtl v8.2d, v10.2s
    and v0.16b, v0.16b, v8.16b
    and v1.16b, v1.16b, v9.16b
    fadd v12.2d, v12.2d, v0.2d
    fadd v13.2d, v13.2d, v1.2d
    mov v10.16b, v11.16b
    add x16, x8, x4, lsl #2
    ldr q0, [x16, #16]
    add x16, x9, x4, lsl #2
    ldr q2, [x16, #16]
    add x16, x8, x4, lsl #2
    ldr q4, [x16, #20]
    add x16, x9, x4, lsl #2
    ldr q6, [x16, #20]
    sub v0.4s, v0.4s, v16.4s
    sub v2.4s, v2.4s, v18.4s
    sub v4.4s, v4.4s, v16.4s
    sub v6.4s, v6.4s, v18.4s
    sxtl2 v1.2d, v0.4s
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    sxtl2 v3.2d, v2.4s
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmul v0.2d, v0.2d, v6.2d
    fmul v1.2d, v1.2d, v7.2d
    fmls v0.2d, v2.2d, v4.2d
    fmls v1.2d, v3.2d, v5.2d
    sxtl2 v9.2d, v10.4s
    sxtl v8.2d, v10.2s
    and v0.16b, v0.16b, v8.16b
    and v1.16b, v1.16b, v9.16b
    fadd v14.2d, v14.2d, v0.2d
    fadd v15.2d, v15.2d, v1.2d
    add w4, w4, #8
    cmp w4, w2
    b.lo Lsimplify_area
    fadd v0.2d, v12.2d, v14.2d
    fadd v1.2d, v13.2d, v15.2d
    mov v2.16b, v1.16b
    fadd v0.2d, v0.2d, v2.2d
    faddp v0.2d, v0.2d, v0.2d
    ldr q29, [x24, #abs_mask]
    and v0.16b, v0.16b, v29.16b
    ldr d29, [x28, #TC.min_area]
    fcmp d0, d29
    b.lt Lsimplify_contour
    str w5, [x10, x22, lsl #2]
    str w1, [x11, x22, lsl #2]
    add w22, w22, #1
    add w5, w2, #17
    mov w13, #-16
    and w5, w5, w13
    b Lsimplify_contour
Lsimplify_done:
    mov x4, x10
    mov w0, w22
    mov w1, w5
    ret

make_blocks:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w21, [x4, #SET.nc]
    ldr w1, [x4, #SET.ns]
    lsr w1, w1, #4
    str w1, [x28, #TC.nblocks]
    add x16, x24, #int_max
    ld1r {v28.4s}, [x16]
    mov v29.16b, v28.16b
    add x16, x24, #int_min
    ld1r {v30.4s}, [x16]
    mov v31.16b, v30.16b
    movi v26.2d, #0
    movi v27.2d, #0
    mov x5, x19
    add w1, w1, #7
    lsr w1, w1, #3
Lmake_blocks_fill:
    stp q28, q29, [x5]
    address x16, x5, BSTRIDE*3
    stp q30, q31, [x16]
    address x16, x5, BSTRIDE*6
    stp q26, q27, [x16]
    add x5, x5, #32
    subs w1, w1, #1
    b.ne Lmake_blocks_fill
    mov w20, #0
Lmake_blocks_contour:
    cmp w20, w21
    b.hs Lmake_blocks_done
    ldr w2, [x10, x20, lsl #2]
    ldr w22, [x11, x20, lsl #2]
    add w22, w22, w2
    add w20, w20, #1
Lmake_blocks_block:
    mov w1, w22
    sub w1, w1, w2
    mov w0, #16
    cmp w1, w0
    csel w1, w0, w1, hi
    mov w0, #65535
    mov w12, #-1
    lsl w12, w12, w1
    cmp w1, #32
    csel w12, w12, wzr, lo
    bic w0, w0, w12
    lsr w5, w2, #4
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*6
    str w0, [x16]
    ldr w0, [x9, x2, lsl #2]
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*4
    str w0, [x16]
    add w0, w2, w1
    ldr w4, [x9, x0, lsl #2]
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*5
    str w4, [x16]
    fmov s12, w1
    dup v12.4s, v12.s[0]
    mov v13.16b, v12.16b
    ldp q20, q21, [x24]
    cmgt v14.4s, v12.4s, v20.4s
    cmgt v15.4s, v13.4s, v21.4s
    add x16, x24, #iota + 32
    ldp q20, q21, [x16]
    cmgt v16.4s, v12.4s, v20.4s
    cmgt v17.4s, v13.4s, v21.4s
    add x16, x8, x0, lsl #2
    ld1r {v0.4s}, [x16]
    mov v1.16b, v0.16b
    add x16, x8, x2, lsl #2
    ldp q20, q21, [x16]
    mov v2.16b, v0.16b
    mov v3.16b, v1.16b
    bit v2.16b, v20.16b, v14.16b
    bit v3.16b, v21.16b, v15.16b
    add x16, x8, x2, lsl #2
    ldp q20, q21, [x16, #32]
    mov v4.16b, v0.16b
    mov v5.16b, v1.16b
    bit v4.16b, v20.16b, v16.16b
    bit v5.16b, v21.16b, v17.16b
    smin v6.4s, v2.4s, v4.4s
    smin v7.4s, v3.4s, v5.4s
    smax v8.4s, v2.4s, v4.4s
    smax v9.4s, v3.4s, v5.4s
    smin v6.4s, v6.4s, v0.4s
    smin v7.4s, v7.4s, v1.4s
    smax v8.4s, v8.4s, v0.4s
    smax v9.4s, v9.4s, v1.4s
    mov v10.16b, v7.16b
    smin v6.4s, v6.4s, v10.4s
    ext v10.16b, v6.16b, v6.16b, #8
    smin v6.4s, v6.4s, v10.4s
    rev64 v10.4s, v6.4s
    smin v6.4s, v6.4s, v10.4s
    mov v10.16b, v9.16b
    smax v8.4s, v8.4s, v10.4s
    ext v10.16b, v8.16b, v8.16b, #8
    smax v8.4s, v8.4s, v10.4s
    rev64 v10.4s, v8.4s
    smax v8.4s, v8.4s, v10.4s
    str s6, [x19, x5, lsl #2]
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*2
    str s8, [x16]
    add x16, x9, x0, lsl #2
    ld1r {v0.4s}, [x16]
    mov v1.16b, v0.16b
    add x16, x9, x2, lsl #2
    ldp q20, q21, [x16]
    mov v2.16b, v0.16b
    mov v3.16b, v1.16b
    bit v2.16b, v20.16b, v14.16b
    bit v3.16b, v21.16b, v15.16b
    add x16, x9, x2, lsl #2
    ldp q20, q21, [x16, #32]
    mov v4.16b, v0.16b
    mov v5.16b, v1.16b
    bit v4.16b, v20.16b, v16.16b
    bit v5.16b, v21.16b, v17.16b
    smin v6.4s, v2.4s, v4.4s
    smin v7.4s, v3.4s, v5.4s
    smax v8.4s, v2.4s, v4.4s
    smax v9.4s, v3.4s, v5.4s
    smin v6.4s, v6.4s, v0.4s
    smin v7.4s, v7.4s, v1.4s
    smax v8.4s, v8.4s, v0.4s
    smax v9.4s, v9.4s, v1.4s
    mov v10.16b, v7.16b
    smin v6.4s, v6.4s, v10.4s
    ext v10.16b, v6.16b, v6.16b, #8
    smin v6.4s, v6.4s, v10.4s
    rev64 v10.4s, v6.4s
    smin v6.4s, v6.4s, v10.4s
    mov v10.16b, v9.16b
    smax v8.4s, v8.4s, v10.4s
    ext v10.16b, v8.16b, v8.16b, #8
    smax v8.4s, v8.4s, v10.4s
    rev64 v10.4s, v8.4s
    smax v8.4s, v8.4s, v10.4s
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*1
    str s6, [x16]
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*3
    str s8, [x16]
    add w2, w2, #16
    cmp w2, w22
    b.lo Lmake_blocks_block
    b Lmake_blocks_contour
Lmake_blocks_done:
    ret

raw_offset:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w0, [x4, #SET.nc]
    str w0, [x28]
    mov w19, #0
    str wzr, [x28, #TC.setRaw + SET.nc]
    mov w13, #16
    str w13, [x28, #TC.setRaw + SET.ns]
    ldr w0, [x28, #TC.tries]
    mov w1, #1
    cmp w0, w1
    csel w0, w1, w0, hi
    lsl w0, w0, #4
    add x1, x24, #jitter_table
    ldr q0, [x1, x0]
    str q0, [x28, #TC.jitter]
Lraw_offset_contour:
    ldr w13, [x28]
    cmp w19, w13
    b.hs Lraw_offset_done
    ldr w21, [x10, x19, lsl #2]
    ldr w22, [x11, x19, lsl #2]
    add w22, w22, w21
    add w19, w19, #1
    mov w1, w21
    add x16, x24, #one
    ld1r {v30.2d}, [x16]
    mov v31.16b, v30.16b
    area x5, UX
    area x20, UY
    area x23, LEN
Lraw_offset_direction:
    add x16, x8, x1, lsl #2
    ldr q0, [x16, #4]
    add x16, x9, x1, lsl #2
    ldr q2, [x16, #4]
    add x16, x8, x1, lsl #2
    ldr q22, [x16]
    sub v0.4s, v0.4s, v22.4s
    add x16, x9, x1, lsl #2
    ldr q22, [x16]
    sub v2.4s, v2.4s, v22.4s
    sxtl2 v1.2d, v0.4s
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    sxtl2 v3.2d, v2.4s
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    fmul v4.2d, v0.2d, v0.2d
    fmul v5.2d, v1.2d, v1.2d
    fmla v4.2d, v2.2d, v2.2d
    fmla v5.2d, v3.2d, v3.2d
    fsqrt v4.2d, v4.2d
    fsqrt v5.2d, v5.2d
    fdiv v6.2d, v30.2d, v4.2d
    fdiv v7.2d, v31.2d, v5.2d
    fmul v0.2d, v0.2d, v6.2d
    fmul v1.2d, v1.2d, v7.2d
    fmul v2.2d, v2.2d, v6.2d
    fmul v3.2d, v3.2d, v7.2d
    add x16, x5, x1, lsl #3
    stp q0, q1, [x16]
    add x16, x20, x1, lsl #3
    stp q2, q3, [x16]
    add x16, x23, x1, lsl #3
    stp q4, q5, [x16]
    fcvtn v0.2s, v0.2d
    fcvtn2 v0.4s, v1.2d
    fcvtn v2.2s, v2.2d
    fcvtn2 v2.4s, v3.2d
    fcvtn v4.2s, v4.2d
    fcvtn2 v4.4s, v5.2d
    area x0, FX
    add x16, x0, x1, lsl #2
    str q0, [x16]
    area x0, FY
    add x16, x0, x1, lsl #2
    str q2, [x16]
    area x0, FL
    add x16, x0, x1, lsl #2
    str q4, [x16]
    add w1, w1, #4
    cmp w1, w22
    b.lo Lraw_offset_direction
    add x16, x5, x22, lsl #3
    ldr x0, [x16, #-8]
    add x16, x5, x21, lsl #3
    str x0, [x16, #-8]
    add x16, x20, x22, lsl #3
    ldr x0, [x16, #-8]
    add x16, x20, x21, lsl #3
    str x0, [x16, #-8]
    add x16, x23, x22, lsl #3
    ldr x0, [x16, #-8]
    add x16, x23, x21, lsl #3
    str x0, [x16, #-8]
    ldr w4, [x28, #TC.setRaw + SET.ns]
    str w4, [x28, #TC.save + 8]
    mov w1, w21
Lraw_offset_corner:
    add x16, x5, x1, lsl #3
    sub x16, x16, #8
    ldp q0, q1, [x16]
    add x16, x20, x1, lsl #3
    sub x16, x16, #8
    ldp q2, q3, [x16]
    add x16, x5, x1, lsl #3
    ldp q4, q5, [x16]
    add x16, x20, x1, lsl #3
    ldp q6, q7, [x16]
    fmul v8.2d, v0.2d, v4.2d
    fmul v9.2d, v1.2d, v5.2d
    fmla v8.2d, v2.2d, v6.2d
    fmla v9.2d, v3.2d, v7.2d
    fmul v10.2d, v0.2d, v6.2d
    fmul v11.2d, v1.2d, v7.2d
    fmls v10.2d, v2.2d, v4.2d
    fmls v11.2d, v3.2d, v5.2d
    add x16, x24, #one
    ld1r {v12.2d}, [x16]
    mov v13.16b, v12.16b
    fadd v12.2d, v8.2d, v12.2d
    fadd v13.2d, v9.2d, v13.2d
    add x16, x28, #TC.offset
    ld1r {v30.2d}, [x16]
    mov v31.16b, v30.16b
    movi v28.2d, #0
    movi v29.2d, #0
    fcmeq v20.2d, v30.2d, v28.2d
    fcmeq v21.2d, v31.2d, v29.2d
    not v20.16b, v20.16b
    not v21.16b, v21.16b
    fdiv v14.2d, v30.2d, v12.2d
    fdiv v15.2d, v31.2d, v13.2d
    and v14.16b, v14.16b, v20.16b
    and v15.16b, v15.16b, v21.16b
    fadd v16.2d, v2.2d, v6.2d
    fadd v17.2d, v3.2d, v7.2d
    fadd v18.2d, v0.2d, v4.2d
    fadd v19.2d, v1.2d, v5.2d
    add x16, x8, x1, lsl #2
    ldr q24, [x16]
    sxtl2 v25.2d, v24.4s
    sxtl v24.2d, v24.2s
    scvtf v24.2d, v24.2d
    scvtf v25.2d, v25.2d
    add x16, x9, x1, lsl #2
    ldr q26, [x16]
    sxtl2 v27.2d, v26.4s
    sxtl v26.2d, v26.2s
    scvtf v26.2d, v26.2d
    scvtf v27.2d, v27.2d
    fmls v24.2d, v14.2d, v16.2d
    fmls v25.2d, v15.2d, v17.2d
    fmla v26.2d, v14.2d, v18.2d
    fmla v27.2d, v15.2d, v19.2d
    fmul v10.2d, v14.2d, v10.2d
    fmul v11.2d, v15.2d, v11.2d
    fcmgt v0.2d, v10.2d, v28.2d
    fcmgt v1.2d, v11.2d, v29.2d
    add x16, x24, #abs_mask
    ld1r {v2.2d}, [x16]
    mov v3.16b, v2.16b
    and v10.16b, v10.16b, v2.16b
    and v11.16b, v11.16b, v3.16b
    add x16, x23, x1, lsl #3
    sub x16, x16, #8
    ldp q4, q5, [x16]
    add x16, x23, x1, lsl #3
    ldp q22, q23, [x16]
    fminnm v4.2d, v4.2d, v22.2d
    fminnm v5.2d, v5.2d, v23.2d
    fcmge v4.2d, v4.2d, v10.2d
    fcmge v5.2d, v5.2d, v11.2d
    add x16, x24, #spike_cos
    ld1r {v6.2d}, [x16]
    mov v7.16b, v6.16b
    fcmge v6.2d, v8.2d, v6.2d
    fcmge v7.2d, v9.2d, v7.2d
    and v4.16b, v4.16b, v6.16b
    and v5.16b, v5.16b, v7.16b
    add x16, x24, #bevel_cos
    ld1r {v6.2d}, [x16]
    mov v7.16b, v6.16b
    fcmge v6.2d, v8.2d, v6.2d
    fcmge v7.2d, v9.2d, v7.2d
    bif v4.16b, v6.16b, v0.16b
    bif v5.16b, v7.16b, v1.16b
    fcmeq v6.2d, v30.2d, v28.2d
    fcmeq v7.2d, v31.2d, v29.2d
    orr v4.16b, v4.16b, v6.16b
    orr v5.16b, v5.16b, v7.16b
    mov w0, w22
    sub w0, w0, w1
    mov w2, #4
    cmp w0, w2
    csel w0, w2, w0, hi
    mov w2, #15
    mov w12, #-1
    lsl w12, w12, w0
    cmp w0, #32
    csel w12, w12, wzr, lo
    bic w2, w2, w12
    uzp1 v22.4s, v4.4s, v5.4s
    xtn v22.4h, v22.4s
    xtn v22.8b, v22.8h
    fmov x12, d22
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    and w0, w0, w2
    cmp w0, w2
    b.ne Lraw_offset_mixed
    movi v2.4s, #128, lsl #24
    fcmeq v0.2d, v24.2d, v24.2d
    fcvtns v24.2d, v24.2d
    bif v24.16b, v2.16b, v0.16b
    xtn v24.2s, v24.2d
    fcmeq v0.2d, v25.2d, v25.2d
    fcvtns v25.2d, v25.2d
    bif v25.16b, v2.16b, v0.16b
    xtn2 v24.4s, v25.2d
    fcmeq v0.2d, v26.2d, v26.2d
    fcvtns v26.2d, v26.2d
    bif v26.16b, v2.16b, v0.16b
    xtn v26.2s, v26.2d
    fcmeq v0.2d, v27.2d, v27.2d
    fcvtns v27.2d, v27.2d
    bif v27.16b, v2.16b, v0.16b
    xtn2 v26.4s, v27.2d
    mov w0, w4
    ldr w13, [x28, #TC.seed]
    add w0, w0, w13
    fmov s0, w0
    dup v0.4s, v0.s[0]
    ldr q22, [x24]
    add v0.4s, v0.4s, v22.4s
    add x16, x24, #jitter_mul
    ld1r {v2.4s}, [x16]
    mul v0.4s, v0.4s, v2.4s
    add x16, x28, #TC.jitter
    ld1r {v2.4s}, [x16]
    add x16, x28, #TC.jitter + 4
    ld1r {v4.4s}, [x16]
    add x16, x28, #TC.jitter + 8
    ld1r {v6.4s}, [x16]
    add x16, x28, #TC.jitter + 12
    ld1r {v8.4s}, [x16]
    neg v2.4s, v2.4s
    ushl v2.4s, v0.4s, v2.4s
    neg v4.4s, v4.4s
    ushl v4.4s, v0.4s, v4.4s
    and v4.16b, v4.16b, v6.16b
    sub v2.4s, v2.4s, v8.4s
    sub v4.4s, v4.4s, v8.4s
    add v24.4s, v24.4s, v2.4s
    add v26.4s, v26.4s, v4.4s
    add x16, x28, x4, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    str q24, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x3580, lsl #0
    movk x17, #0x55b, lsl #16
    add x16, x16, x17
    str q26, [x16]
    fmov s0, w1
    dup v0.4s, v0.s[0]
    ldr q22, [x24]
    add v0.4s, v0.4s, v22.4s
    add x16, x28, x4, lsl #2
    movz x17, #0x46c0, lsl #0
    movk x17, #0x5db, lsl #16
    add x16, x16, x17
    str q0, [x16]
    fmov s31, w2
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w2, v31.b[0]
    add w4, w4, w2
    add w1, w1, #4
    cmp w1, w22
    b.lo Lraw_offset_corner
    b Lraw_offset_finish
Lraw_offset_mixed:
    address x16, x28, SCRATCH
    stp q24, q25, [x16]
    address x16, x28, SCRATCH+64
    stp q26, q27, [x16]
    str w0, [x28, #TC.save + 16]
    str w2, [x28, #TC.save + 20]
    mov w2, #0
Lraw_offset_lane:
    add x16, x28, #TC.save + 16
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w2
    and w12, w12, w14
    cbz w12, Lraw_offset_complex
    add x16, x28, x2, lsl #3
    address x16, x16, 78464
    ldr d0, [x16]
    add x16, x28, x2, lsl #3
    address x16, x16, 78528
    ldr d2, [x16]
    invoke Lraw_offset_store
    b Lraw_offset_lane_next
Lraw_offset_complex:
    add x16, x5, x1, lsl #3
    ldr d4, [x16, #-8]
    add x16, x20, x1, lsl #3
    ldr d6, [x16, #-8]
    ldr d8, [x5, x1, lsl #3]
    ldr d10, [x20, x1, lsl #3]
    ldr w12, [x8, x1, lsl #2]
    scvtf d12, w12
    ldr w12, [x9, x1, lsl #2]
    scvtf d14, w12
    ldr d16, [x28, #TC.offset]
    fmsub d6, d16, d6, d12
    fmadd d4, d16, d4, d14
    fmsub d10, d16, d10, d12
    fmadd d8, d16, d8, d14
    add x16, x5, x1, lsl #3
    ldr d18, [x16, #-8]
    add x16, x20, x1, lsl #3
    ldr d20, [x16, #-8]
    ldr d22, [x5, x1, lsl #3]
    ldr d24, [x20, x1, lsl #3]
    fmul d26, d18, d24
    fmsub d26, d20, d22, d26
    fmul d28, d26, d16
    movi v30.2d, #0
    movi v31.2d, #0
    fcmp d28, d30
    b.le Lraw_offset_outer
    mov v0.16b, v6.16b
    mov v2.16b, v4.16b
    invoke Lraw_offset_store
    mov v0.16b, v12.16b
    mov v2.16b, v14.16b
    invoke Lraw_offset_store
    mov v0.16b, v10.16b
    mov v2.16b, v8.16b
    invoke Lraw_offset_store
    b Lraw_offset_lane_next
Lraw_offset_outer:
    fmul d28, d18, d22
    fmadd d28, d20, d24, d28
    ldr d23, [x24, #one]
    fadd d28, d28, d23
    ldr d23, [x24, #tiny]
    fmaxnm d28, d28, d23
    ldr q23, [x24, #abs_mask]
    and v26.16b, v26.16b, v23.16b
    fdiv d26, d26, d28
    ldr d30, [x24, #one]
    mov v28.16b, v30.16b
    fmadd d28, d26, d26, d28
    fsqrt d28, d28
    fadd d28, d28, d30
    fdiv d26, d26, d28
    ldr q23, [x24, #abs_mask]
    and v16.16b, v16.16b, v23.16b
    fmul d26, d26, d16
    mov v0.16b, v6.16b
    mov v2.16b, v4.16b
    fmadd d0, d26, d18, d0
    fmadd d2, d26, d20, d2
    invoke Lraw_offset_store
    mov v0.16b, v10.16b
    mov v2.16b, v8.16b
    fmsub d0, d26, d22, d0
    fmsub d2, d26, d24, d2
    invoke Lraw_offset_store
Lraw_offset_lane_next:
    add w1, w1, #1
    add w2, w2, #1
    add x16, x28, #TC.save + 20
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w2
    and w12, w12, w14
    cbnz w12, Lraw_offset_lane
    cmp w1, w22
    b.lo Lraw_offset_corner
Lraw_offset_finish:
    ldr w0, [x28, #TC.save + 8]
    mov w1, w4
    sub w1, w1, w0
    str x8, [sp, #-16]!
    str x9, [sp, #-16]!
    str x5, [sp, #-16]!
    add x5, x28, #TC.setRaw
    invoke close_contour
    ldr x5, [sp], #16
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    b Lraw_offset_contour
Lraw_offset_done:
    ret
Lraw_offset_store:
    mov w0, w4
    ldr w13, [x28, #TC.seed]
    add w0, w0, w13
    movz w14, #0x79b1, lsl #0
    movk w14, #0x9e37, lsl #16
    mul w0, w0, w14
    str x2, [sp, #-16]!
    str x1, [sp, #-16]!
    ldr w1, [x28, #TC.jitter]
    lsr w2, w0, w1
    ldr w1, [x28, #TC.jitter + 4]
    lsr w0, w0, w1
    ldr w13, [x28, #TC.jitter + 8]
    and w0, w0, w13
    fcmp d0, d0
    fcvtns w1, d0
    mov w12, #0x80000000
    csel w1, w1, w12, vc
    add w2, w2, w1
    ldr w13, [x28, #TC.jitter + 12]
    sub w2, w2, w13
    fcmp d2, d2
    fcvtns w1, d2
    mov w12, #0x80000000
    csel w1, w1, w12, vc
    add w0, w0, w1
    ldr w13, [x28, #TC.jitter + 12]
    sub w0, w0, w13
    area x1, RAW_X
    str w2, [x1, x4, lsl #2]
    area x1, RAW_Y
    str w0, [x1, x4, lsl #2]
    ldr x1, [sp], #16
    ldr x2, [sp], #16
    area x0, RAW_SRC
    str w1, [x0, x4, lsl #2]
    add w4, w4, #1
    ret

reject_collapsed:
    ldr x8, [x21]
    ldr x9, [x21, #SET.y]
    ldr x10, [x21, #SET.cs]
    ldr x11, [x21, #SET.cn]
    ldr x0, [x28, #TC.parent]
    ldr x22, [x0]
    ldr x23, [x0, #SET.y]
    ldr d0, [x28, #TC.save + 128]
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    fcvtns w20, d0
    mov w19, #0
    mov w5, #0
Lreject_collapsed_loop:
    ldr w13, [x21, #SET.nc]
    cmp w19, w13
    b.hs Lreject_collapsed_done
    ldr w0, [x10, x19, lsl #2]
    ldr w1, [x11, x19, lsl #2]
    add w19, w19, #1
    cmp w1, #8
    b.hi Lreject_collapsed_keep
    add w2, w1, w0
    mov w4, w0
    ldr s0, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v0.s}[1], [x16]
    mov v2.16b, v0.16b
Lreject_collapsed_bounds:
    ldr s4, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v4.s}[1], [x16]
    smin v0.4s, v0.4s, v4.4s
    smax v2.4s, v2.4s, v4.4s
    add w4, w4, #1
    cmp w4, w2
    b.lo Lreject_collapsed_bounds
    sub v2.4s, v2.4s, v0.4s
    fmov w4, s2
    lsr w4, w4, #1
    cmp w4, w20
    b.hi Lreject_collapsed_keep
    umov w4, v2.s[1]
    lsr w4, w4, #1
    cmp w4, w20
    b.hi Lreject_collapsed_keep
    add v2.4s, v2.4s, v0.4s
    add v2.4s, v2.4s, v0.4s
    sshr v2.4s, v2.4s, #1
    ldr x2, [x28, #TC.parent]
    ldr w4, [x2, #SET.nc]
    str x19, [sp, #-16]!
    str x5, [sp, #-16]!
Lreject_collapsed_parent:
    subs w4, w4, #1
    b.mi Lreject_collapsed_clear
    ldr x19, [x2, #SET.cs]
    ldr w5, [x19, x4, lsl #2]
    ldr x19, [x2, #SET.cn]
    ldr w19, [x19, x4, lsl #2]
Lreject_collapsed_match:
    ldr s0, [x22, x5, lsl #2]
    add x16, x23, x5, lsl #2
    ld1 {v0.s}[1], [x16]
    sub v0.4s, v0.4s, v2.4s
    abs v0.4s, v0.4s
    rev64 v4.4s, v0.4s
    smax v4.4s, v0.4s, v4.4s
    fmov w8, s4
    cmp w8, w20
    ldr x8, [x21]
    b.lo Lreject_collapsed_reject
    add w5, w5, #1
    subs w19, w19, #1
    b.ne Lreject_collapsed_match
    b Lreject_collapsed_parent
Lreject_collapsed_reject:
    ldr x5, [sp], #16
    ldr x19, [sp], #16
    b Lreject_collapsed_loop
Lreject_collapsed_clear:
    ldr x5, [sp], #16
    ldr x19, [sp], #16
Lreject_collapsed_keep:
    str w0, [x10, x5, lsl #2]
    str w1, [x11, x5, lsl #2]
    add w5, w5, #1
    b Lreject_collapsed_loop
Lreject_collapsed_done:
    str w5, [x21, #SET.nc]
    ret
