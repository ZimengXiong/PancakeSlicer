simplify:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w21, [x4, #SET.nc]
    ldr d28, [x28, #TC.eps]
    ldr d26, [x28, #TC.eps2]
    add x6, x24, #invlen_table
    dup v26.2d, v26.d[0]
    ldr d25, [x24, #sweep_reach]
    fmul d25, d26, d25
    dup v25.2d, v25.d[0]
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
    ldr w0, [x8, x1, lsl #2]
    ldr w4, [x9, x1, lsl #2]
    scvtf d0, w0
    scvtf d1, w4
    str w0, [x8, x5, lsl #2]
    str w4, [x9, x5, lsl #2]
    add w23, w5, #1
    mov w7, #0
Lsimplify_open_next:
    add w1, w1, #1
    ldr w12, [x8, x1, lsl #2]
    ldr w13, [x9, x1, lsl #2]
    scvtf d4, w12
    scvtf d5, w13
Lsimplify_open_again:
    fsub d6, d4, d0
    fsub d7, d5, d1
    fmul d8, d6, d6
    fmul d9, d7, d7
    fadd d8, d8, d9
    cmp w1, w20
    b.eq Lsimplify_end
    mov w0, w1
    fcmp d8, d26
    b.le Lsimplify_open_next
    fmov d22, d8
    fmov x15, d8
    ubfx x14, x15, #46, #7
    lsl x4, x15, #12
    cbz x4, Lsimplify_open_pow2
Lsimplify_open_interp:
    add x16, x6, x14, lsl #3
    ldp w12, w13, [x16]
    ubfx x4, x15, #37, #9
    lsr x15, x15, #52
    sub w15, w15, #1
    mov w14, #1532
    sub w15, w14, w15, lsr #1
    msub w12, w4, w13, w12
    lsr w12, w12, #9
    add x15, x12, x15, lsl #16
    lsl x15, x15, #36
Lsimplify_open_inv:
    fmov d14, x15
    fmul d14, d14, d28
    fmul d16, d7, d14
    fmul d17, d6, d14
    fadd d10, d6, d16
    fsub d11, d7, d17
    fsub d12, d6, d16
    fadd d13, d7, d17
Lsimplify_cone_next:
    add w1, w1, #1
    ldr w12, [x8, x1, lsl #2]
    ldr w13, [x9, x1, lsl #2]
    scvtf d4, w12
    scvtf d5, w13
    fsub d6, d4, d0
    fsub d7, d5, d1
    fmul d8, d6, d6
    fmul d9, d7, d7
    fadd d8, d8, d9
    fmul d16, d10, d7
    fmul d17, d11, d6
    fmul d18, d12, d7
    fmul d19, d13, d6
    fcmp d16, d17
    fccmp d19, d18, #8, ge
    fccmp d8, d22, #8, ge
    b.lt Lsimplify_corner
    cmp w1, w20
    b.eq Lsimplify_end
    mov w0, w1
    fmov d22, d8
    fmov x15, d8
    ubfx x14, x15, #46, #7
    lsl x4, x15, #12
    cbz x4, Lsimplify_cone_pow2
Lsimplify_cone_interp:
    add x16, x6, x14, lsl #3
    ldp w12, w13, [x16]
    ubfx x4, x15, #37, #9
    lsr x15, x15, #52
    sub w15, w15, #1
    mov w14, #1532
    sub w15, w14, w15, lsr #1
    msub w12, w4, w13, w12
    lsr w12, w12, #9
    add x15, x12, x15, lsl #16
    lsl x15, x15, #36
Lsimplify_cone_inv:
    fmov d14, x15
    fmul d14, d14, d28
    fmul d16, d7, d14
    fmul d17, d6, d14
    fsub d20, d6, d16
    fadd d21, d7, d17
    fadd d18, d6, d16
    fsub d19, d7, d17
    mov w7, #0
    fmul d14, d19, d10
    fmul d15, d18, d11
    fcmp d14, d15
    fcsel d10, d18, d10, gt
    fcsel d11, d19, d11, gt
    fmul d14, d13, d20
    fmul d15, d12, d21
    fcmp d14, d15
    fcsel d12, d20, d12, gt
    fcsel d13, d21, d13, gt
    b Lsimplify_cone_next
Lsimplify_open_pow2:
    tbz x15, #52, Lsimplify_open_interp
    lsr x15, x15, #52
    mov w14, #1534
    sub w15, w14, w15, lsr #1
    lsl x15, x15, #52
    b Lsimplify_open_inv
Lsimplify_cone_pow2:
    tbz x15, #52, Lsimplify_cone_interp
    lsr x15, x15, #52
    mov w14, #1534
    sub w15, w14, w15, lsr #1
    lsl x15, x15, #52
    b Lsimplify_cone_inv
Lsimplify_corner:
    ldr w4, [x8, x0, lsl #2]
    ldr w12, [x9, x0, lsl #2]
    scvtf d0, w4
    scvtf d1, w12
    str w4, [x8, x23, lsl #2]
    str w12, [x9, x23, lsl #2]
    add w23, w23, #1
    add w7, w7, #1
    cmp w7, #2
    b.lo Lsimplify_open_again
    sub w12, w20, w0
    cmp w12, #5
    b.lo Lsimplify_open_again
Lsimplify_run:
    add x12, x8, x0, lsl #2
    add x13, x9, x0, lsl #2
    add x15, x8, x23, lsl #2
    add x16, x9, x23, lsl #2
    ld1 {v8.d}[1], [x12]
    ld1 {v9.d}[1], [x13]
    sshll2 v10.2d, v8.4s, #0
    sshll2 v11.2d, v9.4s, #0
    scvtf v10.2d, v10.2d
    scvtf v11.2d, v11.2d
Lsimplify_run_loop:
    ldr q12, [x12, #8]
    ldr q13, [x13, #8]
    ext v14.16b, v8.16b, v12.16b, #12
    ext v15.16b, v9.16b, v13.16b, #12
    mov v8.16b, v12.16b
    mov v9.16b, v13.16b
    mov v0.16b, v10.16b
    mov v3.16b, v11.16b
    sshll v1.2d, v12.2s, #0
    sshll2 v10.2d, v12.4s, #0
    sshll v4.2d, v13.2s, #0
    sshll2 v11.2d, v13.4s, #0
    scvtf v1.2d, v1.2d
    scvtf v10.2d, v10.2d
    scvtf v4.2d, v4.2d
    scvtf v11.2d, v11.2d
    ext v6.16b, v0.16b, v1.16b, #8
    ext v7.16b, v1.16b, v10.16b, #8
    ext v16.16b, v3.16b, v4.16b, #8
    ext v17.16b, v4.16b, v11.16b, #8
    fsub v6.2d, v6.2d, v0.2d
    fsub v7.2d, v7.2d, v1.2d
    fsub v16.2d, v16.2d, v3.2d
    fsub v17.2d, v17.2d, v4.2d
    fsub v0.2d, v1.2d, v0.2d
    fsub v1.2d, v10.2d, v1.2d
    fsub v3.2d, v4.2d, v3.2d
    fsub v4.2d, v11.2d, v4.2d
    fmul v18.2d, v6.2d, v6.2d
    fmul v19.2d, v7.2d, v7.2d
    fmla v18.2d, v16.2d, v16.2d
    fmla v19.2d, v17.2d, v17.2d
    fmul v20.2d, v0.2d, v0.2d
    fmul v21.2d, v1.2d, v1.2d
    fmla v20.2d, v3.2d, v3.2d
    fmla v21.2d, v4.2d, v4.2d
    fmul v22.2d, v6.2d, v3.2d
    fmul v23.2d, v7.2d, v4.2d
    fmls v22.2d, v16.2d, v0.2d
    fmls v23.2d, v17.2d, v1.2d
    fmul v2.2d, v6.2d, v0.2d
    fmul v5.2d, v7.2d, v1.2d
    fmla v2.2d, v16.2d, v3.2d
    fmla v5.2d, v17.2d, v4.2d
    fmul v22.2d, v22.2d, v22.2d
    fmul v23.2d, v23.2d, v23.2d
    fmul v22.2d, v22.2d, v18.2d
    fmul v23.2d, v23.2d, v19.2d
    fmul v6.2d, v2.2d, v2.2d
    fmul v7.2d, v5.2d, v5.2d
    fmul v6.2d, v6.2d, v25.2d
    fmul v7.2d, v7.2d, v25.2d
    fcmgt v22.2d, v22.2d, v6.2d
    fcmgt v23.2d, v23.2d, v7.2d
    fcmlt v2.2d, v2.2d, #0.0
    fcmlt v5.2d, v5.2d, #0.0
    fcmgt v0.2d, v18.2d, v20.2d
    fcmgt v1.2d, v19.2d, v21.2d
    orr v22.16b, v22.16b, v2.16b
    orr v23.16b, v23.16b, v5.16b
    orr v0.16b, v0.16b, v22.16b
    orr v1.16b, v1.16b, v23.16b
    fcmgt v3.2d, v18.2d, v26.2d
    fcmgt v4.2d, v19.2d, v26.2d
    and v0.16b, v0.16b, v3.16b
    and v1.16b, v1.16b, v4.16b
    uzp1 v0.4s, v0.4s, v1.4s
    xtn v0.4h, v0.4s
    fmov x14, d0
    cmn x14, #1
    b.ne Lsimplify_run_end
    str q14, [x15], #16
    str q15, [x16], #16
    add x12, x12, #16
    add x13, x13, #16
    add w0, w0, #4
    add w23, w23, #4
    sub w14, w20, w0
    cmp w14, #5
    b.hs Lsimplify_run_loop
    b Lsimplify_run_over
Lsimplify_run_end:
    mvn x14, x14
    rbit x14, x14
    clz x14, x14
    lsr w14, w14, #4
    add w0, w0, w14
    add w23, w23, w14
    mov w7, #0
    cbz w14, Lsimplify_run_over
    str s14, [x15]
    str s15, [x16]
    subs w14, w14, #1
    b.eq Lsimplify_run_over
    add x12, x15, #4
    add x13, x16, #4
    st1 {v14.s}[1], [x12]
    st1 {v15.s}[1], [x13]
    subs w14, w14, #1
    b.eq Lsimplify_run_over
    add x12, x15, #8
    add x13, x16, #8
    st1 {v14.s}[2], [x12]
    st1 {v15.s}[2], [x13]
Lsimplify_run_over:
    ldr w4, [x8, x0, lsl #2]
    ldr w12, [x9, x0, lsl #2]
    scvtf d0, w4
    scvtf d1, w12
    mov w1, w0
    b Lsimplify_open_next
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
    ldr q20, [x24]
    add x12, x8, x5, lsl #2
    add x13, x9, x5, lsl #2
    ldr q6, [x12], #16
    ldr q7, [x13], #16
    sub v6.4s, v6.4s, v16.4s
    sub v7.4s, v7.4s, v18.4s
    mov w4, w1
    subs w4, w4, #4
    b.lt Lsimplify_area_tail
Lsimplify_area:
    ldr q8, [x12], #16
    ldr q9, [x13], #16
    sub v8.4s, v8.4s, v16.4s
    sub v9.4s, v9.4s, v18.4s
    ext v1.16b, v6.16b, v8.16b, #4
    ext v3.16b, v7.16b, v9.16b, #4
    smlal v12.2d, v6.2s, v3.2s
    smlal2 v13.2d, v6.4s, v3.4s
    smlsl v12.2d, v1.2s, v7.2s
    smlsl2 v13.2d, v1.4s, v7.4s
    mov v6.16b, v8.16b
    mov v7.16b, v9.16b
    subs w4, w4, #4
    b.ge Lsimplify_area
    cmn w4, #4
    b.eq Lsimplify_area_sum
Lsimplify_area_tail:
    add w4, w4, #4
    dup v4.4s, w4
    cmgt v4.4s, v4.4s, v20.4s
    ldr q8, [x12]
    ldr q9, [x13]
    sub v8.4s, v8.4s, v16.4s
    sub v9.4s, v9.4s, v18.4s
    ext v1.16b, v6.16b, v8.16b, #4
    ext v3.16b, v7.16b, v9.16b, #4
    and v6.16b, v6.16b, v4.16b
    and v1.16b, v1.16b, v4.16b
    smlal v12.2d, v6.2s, v3.2s
    smlal2 v13.2d, v6.4s, v3.4s
    smlsl v12.2d, v1.2s, v7.2s
    smlsl2 v13.2d, v1.4s, v7.4s
Lsimplify_area_sum:
    add v12.2d, v12.2d, v13.2d
    addp d12, v12.2d
    abs d12, d12
    scvtf d0, d12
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
    cbz w1, Lmake_blocks_done
    mov w0, #0x7fffffff
    mov w2, #0x80000000
    fmov s28, w0
    ins v28.s[1], w0
    ins v28.s[2], w2
    ins v28.s[3], w2
    movi v26.2d, #0
    mov x5, x19
Lmake_blocks_fill:
    stp q28, q26, [x5], #32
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
    add x5, x19, x5, lsl #5
    str w0, [x5, #24]
    ldr w0, [x9, x2, lsl #2]
    add w4, w2, w1
    ldr w12, [x9, x4, lsl #2]
    stp w0, w12, [x5, #16]
    mov w0, w4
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
    smin v6.4s, v6.4s, v7.4s
    smin v6.4s, v6.4s, v0.4s
    sminv s6, v6.4s
    smax v8.4s, v8.4s, v9.4s
    smax v8.4s, v8.4s, v0.4s
    smaxv s8, v8.4s
    str s6, [x5]
    str s8, [x5, #8]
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
    smin v6.4s, v6.4s, v7.4s
    smin v6.4s, v6.4s, v0.4s
    sminv s6, v6.4s
    smax v8.4s, v8.4s, v9.4s
    smax v8.4s, v8.4s, v0.4s
    smaxv s8, v8.4s
    str s6, [x5, #4]
    str s8, [x5, #12]
    add w2, w2, #16
    cmp w2, w22
    b.lo Lmake_blocks_block
    b Lmake_blocks_contour
Lmake_blocks_done:
    ret

.macro miter_quad last
    ldp q4, q5, [x2], #32
    ldp q6, q7, [x3], #32
    ext v0.16b, v16.16b, v4.16b, #8
    ext v1.16b, v4.16b, v5.16b, #8
    mov v16.16b, v5.16b
    ext v2.16b, v26.16b, v6.16b, #8
    ext v3.16b, v6.16b, v7.16b, #8
    mov v26.16b, v7.16b
    fmul v8.2d, v0.2d, v4.2d
    fmul v9.2d, v1.2d, v5.2d
    fmul v10.2d, v0.2d, v6.2d
    fmul v11.2d, v1.2d, v7.2d
    fmla v8.2d, v2.2d, v6.2d
    fmla v9.2d, v3.2d, v7.2d
    fmls v10.2d, v2.2d, v4.2d
    fmls v11.2d, v3.2d, v5.2d
    fadd v12.2d, v8.2d, v31.2d
    fadd v13.2d, v9.2d, v31.2d
    fdiv v14.2d, v30.2d, v12.2d
    fdiv v15.2d, v30.2d, v13.2d
    fadd v2.2d, v2.2d, v6.2d
    fadd v3.2d, v3.2d, v7.2d
    fadd v0.2d, v0.2d, v4.2d
    fadd v1.2d, v1.2d, v5.2d
    ldr q12, [x12], #16
    ldr q13, [x13], #16
    sshll v4.2d, v12.2s, #0
    sshll2 v5.2d, v12.4s, #0
    sshll v6.2d, v13.2s, #0
    sshll2 v7.2d, v13.4s, #0
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmls v4.2d, v14.2d, v2.2d
    fmls v5.2d, v15.2d, v3.2d
    fmla v6.2d, v14.2d, v0.2d
    fmla v7.2d, v15.2d, v1.2d
    fmul v10.2d, v14.2d, v10.2d
    fmul v11.2d, v15.2d, v11.2d
    ldp q2, q3, [x0], #32
    ext v0.16b, v27.16b, v2.16b, #8
    ext v1.16b, v2.16b, v3.16b, #8
    mov v27.16b, v3.16b
    fcmgt v12.2d, v10.2d, #0.0
    fcmgt v13.2d, v11.2d, #0.0
    fabs v10.2d, v10.2d
    fabs v11.2d, v11.2d
    fminnm v0.2d, v0.2d, v2.2d
    fminnm v1.2d, v1.2d, v3.2d
    fcmge v0.2d, v0.2d, v10.2d
    fcmge v1.2d, v1.2d, v11.2d
    fcmge v2.2d, v8.2d, v28.2d
    fcmge v3.2d, v9.2d, v28.2d
    fcmge v8.2d, v8.2d, v29.2d
    fcmge v9.2d, v9.2d, v29.2d
    and v0.16b, v0.16b, v2.16b
    and v1.16b, v1.16b, v3.16b
    bif v0.16b, v8.16b, v12.16b
    bif v1.16b, v9.16b, v13.16b
.if \last
    uzp1 v2.4s, v0.4s, v1.4s
    orn v3.16b, v2.16b, v17.16b
    xtn v3.4h, v3.4s
    fmov x16, d3
    cmn x16, #1
    b.ne Lraw_offset_uneven_tail
.else
    and v2.16b, v0.16b, v1.16b
    xtn v2.2s, v2.2d
    fmov x16, d2
    cmn x16, #1
    b.ne Lraw_offset_uneven_quad
.endif
    fcvtns v4.2d, v4.2d
    fcvtns v5.2d, v5.2d
    fcvtns v6.2d, v6.2d
    fcvtns v7.2d, v7.2d
    uzp1 v4.4s, v4.4s, v5.4s
    uzp1 v6.4s, v6.4s, v7.4s
    ushl v0.4s, v18.4s, v20.4s
    ushl v1.4s, v18.4s, v21.4s
    and v1.16b, v1.16b, v22.16b
    sub v4.4s, v4.4s, v23.4s
    sub v6.4s, v6.4s, v23.4s
    add v4.4s, v4.4s, v0.4s
    add v6.4s, v6.4s, v1.4s
    lsl x17, x4, #2
    str q4, [x6, x17]
    str q6, [x7, x17]
    str q19, [x15, x17]
.endm

raw_offset:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w0, [x4, #SET.nc]
    str w0, [x28, #TC.save]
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
    ldr d0, [x28, #TC.offset]
    ldr w15, [x28, #TC.track]
    fcmp d0, #0.0
    b.ne Lraw_offset_contour
    cbnz w15, Lraw_offset_contour
    ldr w23, [x28, #TC.save]
    cbz w23, Lraw_offset_done
    area x6, RAW_X
    area x7, RAW_Y
    add x16, x24, #jitter_mul
    ld1r {v24.4s}, [x16]
    shl v25.4s, v24.4s, #2
    shl v26.4s, v24.4s, #3
    add x16, x28, #TC.jitter
    ld4r {v20.4s, v21.4s, v22.4s, v23.4s}, [x16]
    neg v20.4s, v20.4s
    neg v21.4s, v21.4s
    ldr q27, [x24]
    ldr w14, [x28, #TC.seed]
Lraw_zero_contour:
    ldr w21, [x10, x19, lsl #2]
    ldr w22, [x11, x19, lsl #2]
    add w19, w19, #1
    ldr w4, [x28, #TC.setRaw + SET.ns]
    add w0, w4, w14
    dup v18.4s, w0
    add v18.4s, v18.4s, v27.4s
    mul v18.4s, v18.4s, v24.4s
    add v19.4s, v18.4s, v25.4s
    add x12, x8, x21, lsl #2
    add x13, x9, x21, lsl #2
    add x2, x6, x4, lsl #2
    add x3, x7, x4, lsl #2
    subs w1, w22, #8
    b.lt Lraw_zero_tail
Lraw_zero_8:
    ldp q4, q5, [x12], #32
    ldp q6, q7, [x13], #32
    ushl v0.4s, v18.4s, v20.4s
    ushl v1.4s, v18.4s, v21.4s
    ushl v2.4s, v19.4s, v20.4s
    ushl v3.4s, v19.4s, v21.4s
    and v1.16b, v1.16b, v22.16b
    and v3.16b, v3.16b, v22.16b
    sub v4.4s, v4.4s, v23.4s
    sub v5.4s, v5.4s, v23.4s
    sub v6.4s, v6.4s, v23.4s
    sub v7.4s, v7.4s, v23.4s
    add v4.4s, v4.4s, v0.4s
    add v5.4s, v5.4s, v2.4s
    add v6.4s, v6.4s, v1.4s
    add v7.4s, v7.4s, v3.4s
    stp q4, q5, [x2], #32
    stp q6, q7, [x3], #32
    add v18.4s, v18.4s, v26.4s
    add v19.4s, v19.4s, v26.4s
    subs w1, w1, #8
    b.ge Lraw_zero_8
Lraw_zero_tail:
    adds w1, w1, #8
    b.eq Lraw_zero_close
Lraw_zero_4:
    ldr q4, [x12], #16
    ldr q6, [x13], #16
    ushl v0.4s, v18.4s, v20.4s
    ushl v1.4s, v18.4s, v21.4s
    and v1.16b, v1.16b, v22.16b
    sub v4.4s, v4.4s, v23.4s
    sub v6.4s, v6.4s, v23.4s
    add v4.4s, v4.4s, v0.4s
    add v6.4s, v6.4s, v1.4s
    str q4, [x2], #16
    str q6, [x3], #16
    add v18.4s, v18.4s, v25.4s
    subs w1, w1, #4
    b.gt Lraw_zero_4
Lraw_zero_close:
    mov w0, w4
    mov w1, w22
    add x5, x28, #TC.setRaw
    stp x8, x9, [sp, #-16]!
    invoke close_contour
    ldp x8, x9, [sp], #16
    cmp w19, w23
    b.lo Lraw_zero_contour
    ret
Lraw_offset_contour:
    ldr w13, [x28, #TC.save]
    cmp w19, w13
    b.hs Lraw_offset_done
    ldr w21, [x10, x19, lsl #2]
    ldr w22, [x11, x19, lsl #2]
    add w22, w22, w21
    add w19, w19, #1
    mov w1, w21
    add x16, x24, #one
    ld1r {v30.2d}, [x16]
    area x5, UX
    area x20, UY
    area x23, LEN
    add x12, x8, x21, lsl #2
    add x13, x9, x21, lsl #2
    add x2, x5, x21, lsl #3
    add x3, x20, x21, lsl #3
    add x0, x23, x21, lsl #3
    ldr q22, [x12], #16
    ldr q23, [x13], #16
    ldr w15, [x28, #TC.track]
    mov v26.16b, v30.16b
    mov v27.16b, v30.16b
    cbz w15, Lraw_offset_dir_notrack
    area x6, FX
    area x7, FY
    area x14, FL
    add x6, x6, x21, lsl #2
    add x7, x7, x21, lsl #2
    add x14, x14, x21, lsl #2
Lraw_offset_direction:
    ldr q24, [x12], #16
    ldr q25, [x13], #16
    ext v0.16b, v22.16b, v24.16b, #4
    ext v2.16b, v23.16b, v25.16b, #4
    sub v0.4s, v0.4s, v22.4s
    sub v2.4s, v2.4s, v23.4s
    mov v22.16b, v24.16b
    mov v23.16b, v25.16b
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
    fdiv v7.2d, v30.2d, v5.2d
    fmul v0.2d, v0.2d, v6.2d
    fmul v1.2d, v1.2d, v7.2d
    fmul v2.2d, v2.2d, v6.2d
    fmul v3.2d, v3.2d, v7.2d
    stp q0, q1, [x2], #32
    stp q2, q3, [x3], #32
    stp q4, q5, [x0], #32
    fmin v26.2d, v26.2d, v4.2d
    fmin v27.2d, v27.2d, v5.2d
    fcvtn v0.2s, v0.2d
    fcvtn2 v0.4s, v1.2d
    fcvtn v2.2s, v2.2d
    fcvtn2 v2.4s, v3.2d
    fcvtn v4.2s, v4.2d
    fcvtn2 v4.4s, v5.2d
    str q0, [x6], #16
    str q2, [x7], #16
    str q4, [x14], #16
    add w1, w1, #4
    cmp w1, w22
    b.lo Lraw_offset_direction
    b Lraw_offset_dir_wrap
Lraw_offset_dir_notrack:
    ldr q24, [x12], #16
    ldr q25, [x13], #16
    ext v0.16b, v22.16b, v24.16b, #4
    ext v2.16b, v23.16b, v25.16b, #4
    sub v0.4s, v0.4s, v22.4s
    sub v2.4s, v2.4s, v23.4s
    mov v22.16b, v24.16b
    mov v23.16b, v25.16b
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
    fdiv v7.2d, v30.2d, v5.2d
    fmul v0.2d, v0.2d, v6.2d
    fmul v1.2d, v1.2d, v7.2d
    fmul v2.2d, v2.2d, v6.2d
    fmul v3.2d, v3.2d, v7.2d
    stp q0, q1, [x2], #32
    stp q2, q3, [x3], #32
    stp q4, q5, [x0], #32
    fmin v26.2d, v26.2d, v4.2d
    fmin v27.2d, v27.2d, v5.2d
    add w1, w1, #4
    cmp w1, w22
    b.lo Lraw_offset_dir_notrack
Lraw_offset_dir_wrap:
    fmin v26.2d, v26.2d, v27.2d
    fminp d26, v26.2d
    fcmp d26, #0.0
    b.ne Lraw_offset_directed
    movi v0.2d, #0
    movi v1.2d, #0
    mov w1, w22
Lraw_offset_carry_from:
    cmp w1, w21
    b.eq Lraw_offset_carry_all
    sub w1, w1, #1
    ldr x0, [x23, x1, lsl #3]
    cbz x0, Lraw_offset_carry_from
    ldr d0, [x5, x1, lsl #3]
    ldr d1, [x20, x1, lsl #3]
Lraw_offset_carry_all:
    area x6, FX
    area x7, FY
    mov w1, w21
Lraw_offset_carry_edge:
    ldr x0, [x23, x1, lsl #3]
    cbz x0, Lraw_offset_carry_set
    ldr d0, [x5, x1, lsl #3]
    ldr d1, [x20, x1, lsl #3]
    b Lraw_offset_carry_next
Lraw_offset_carry_set:
    str d0, [x5, x1, lsl #3]
    str d1, [x20, x1, lsl #3]
    cbz w15, Lraw_offset_carry_next
    fcvt s2, d0
    fcvt s3, d1
    str s2, [x6, x1, lsl #2]
    str s3, [x7, x1, lsl #2]
Lraw_offset_carry_next:
    add w1, w1, #1
    cmp w1, w22
    b.lo Lraw_offset_carry_edge
Lraw_offset_directed:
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
    area x6, RAW_X
    area x7, RAW_Y
    area x15, RAW_SRC
    add x16, x28, #TC.offset
    ld1r {v30.2d}, [x16]
    movi v28.2d, #0
    add x16, x24, #one
    ld1r {v31.2d}, [x16]
    add x16, x24, #abs_mask
    ld1r {v29.2d}, [x16]
    mov w1, w21
    ldr d0, [x28, #TC.offset]
    fcmp d0, #0.0
    b.eq Lraw_offset_corner
Lraw_offset_even:
    ldr w13, [x28, #TC.seed]
    add w13, w13, w4
    dup v18.4s, w13
    ldr q19, [x24]
    add v18.4s, v18.4s, v19.4s
    dup v17.4s, w1
    add v19.4s, v19.4s, v17.4s
    add x16, x24, #jitter_mul
    ld1r {v24.4s}, [x16]
    mul v18.4s, v18.4s, v24.4s
    shl v24.4s, v24.4s, #2
    movi v25.4s, #4
    add x16, x28, #TC.jitter
    ld4r {v20.4s, v21.4s, v22.4s, v23.4s}, [x16]
    neg v20.4s, v20.4s
    neg v21.4s, v21.4s
    add x16, x24, #spike_cos
    ld1r {v28.2d}, [x16]
    add x16, x24, #bevel_cos
    ld1r {v29.2d}, [x16]
    add x2, x5, x1, lsl #3
    add x3, x20, x1, lsl #3
    add x0, x23, x1, lsl #3
    sub x16, x2, #8
    ld1 {v16.d}[1], [x16]
    sub x16, x3, #8
    ld1 {v26.d}[1], [x16]
    sub x16, x0, #8
    ld1 {v27.d}[1], [x16]
    add x12, x8, x1, lsl #2
    add x13, x9, x1, lsl #2
    sub w14, w22, w1
    subs w14, w14, #4
    b.lt Lraw_offset_tail
Lraw_offset_quad:
    miter_quad 0
    add v18.4s, v18.4s, v24.4s
    add v19.4s, v19.4s, v25.4s
    add w4, w4, #4
    add w1, w1, #4
    subs w14, w14, #4
    b.ge Lraw_offset_quad
    cmn w14, #4
    b.eq Lraw_offset_finish
Lraw_offset_tail:
    add w14, w14, #4
    dup v17.4s, w14
    ldr q14, [x24]
    cmgt v17.4s, v17.4s, v14.4s
    miter_quad 1
    add w4, w4, w14
    b Lraw_offset_finish
Lraw_offset_uneven_quad:
    uzp1 v2.4s, v0.4s, v1.4s
    mov w2, #15
    b Lraw_offset_uneven_pack
Lraw_offset_uneven_tail:
    mov w2, #15
    mov w12, #-1
    lsl w12, w12, w14
    bic w2, w2, w12
Lraw_offset_uneven_pack:
    xtn v2.4h, v2.4s
    xtn v2.8b, v2.8h
    fmov x12, d2
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    and w0, w0, w2
    address x16, x28, SCRATCH
    stp q4, q5, [x16]
    address x16, x28, SCRATCH+64
    stp q6, q7, [x16]
    str w0, [x28, #TC.save + 16]
    str w2, [x28, #TC.save + 20]
    mov w2, #0
    b Lraw_offset_lane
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
    fadd v12.2d, v8.2d, v31.2d
    fadd v13.2d, v9.2d, v31.2d
    fcmeq v20.2d, v30.2d, v28.2d
    not v20.16b, v20.16b
    fdiv v14.2d, v30.2d, v12.2d
    fdiv v15.2d, v30.2d, v13.2d
    and v14.16b, v14.16b, v20.16b
    and v15.16b, v15.16b, v20.16b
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
    fcmgt v1.2d, v11.2d, v28.2d
    and v10.16b, v10.16b, v29.16b
    and v11.16b, v11.16b, v29.16b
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
    fcmge v12.2d, v8.2d, v6.2d
    fcmge v13.2d, v9.2d, v6.2d
    and v4.16b, v4.16b, v12.16b
    and v5.16b, v5.16b, v13.16b
    add x16, x24, #bevel_cos
    ld1r {v6.2d}, [x16]
    fcmge v12.2d, v8.2d, v6.2d
    fcmge v13.2d, v9.2d, v6.2d
    bif v4.16b, v12.16b, v0.16b
    bif v5.16b, v13.16b, v1.16b
    fcmeq v6.2d, v30.2d, v28.2d
    orr v4.16b, v4.16b, v6.16b
    orr v5.16b, v5.16b, v6.16b
    sub w0, w22, w1
    mov w2, #4
    cmp w0, w2
    csel w0, w2, w0, hi
    mov w2, #15
    mov w12, #-1
    lsl w12, w12, w0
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
    ldr w13, [x28, #TC.seed]
    add w0, w4, w13
    dup v0.4s, w0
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
    add x16, x6, x4, lsl #2
    str q24, [x16]
    add x16, x7, x4, lsl #2
    str q26, [x16]
    dup v0.4s, w1
    add v0.4s, v0.4s, v22.4s
    add x16, x15, x4, lsl #2
    str q0, [x16]
    fmov s31, w2
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w2, v31.b[0]
    add x16, x24, #one
    ld1r {v31.2d}, [x16]
    add w4, w4, w2
    add w1, w1, #4
    cmp w1, w22
    b.hs Lraw_offset_finish
    ldr d0, [x28, #TC.offset]
    fcmp d0, #0.0
    b.eq Lraw_offset_corner
    b Lraw_offset_even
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
    address x16, x16, SCRATCH
    ldr d0, [x16]
    add x16, x28, x2, lsl #3
    address x16, x16, SCRATCH+64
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
    add x16, x28, #TC.offset
    ld1r {v30.2d}, [x16]
    movi v28.2d, #0
    add x16, x24, #one
    ld1r {v31.2d}, [x16]
    add x16, x24, #abs_mask
    ld1r {v29.2d}, [x16]
    cmp w1, w22
    b.hs Lraw_offset_finish
    ldr d0, [x28, #TC.offset]
    fcmp d0, #0.0
    b.eq Lraw_offset_corner
    b Lraw_offset_even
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
