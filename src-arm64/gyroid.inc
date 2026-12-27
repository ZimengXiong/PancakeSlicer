wave_plan:
    ldr d0, [x25, #space_inner]
    ldr d29, [x24, #gyro_factor]
    fmul d0, d0, d29
    ldr d29, [x25, #arg_infill]
    fdiv d0, d0, d29
    ldr d29, [x24, #units]
    fmul d0, d0, d29
    ldr d29, [x24, #bias_d]
    fminnm d0, d0, d29
    fcvtns w0, d0
    str w0, [x28, #TC.wave_pitch]
    ldr w1, [x28, #TC.layer]
    ldr w13, [x25, #height_um]
    mul w1, w1, w13
    ldr w13, [x25, #first_um]
    add w1, w1, w13
    mov w14, #100
    mul w1, w1, w14
    scvtf d2, w1
    ldr d29, [x24, #pi]
    fmul d2, d2, d29
    fdiv d2, d2, d0
    fmov d0, d2
    invoke sincos
    str d1, [x28, TC.wave_c]
    str d0, [x28, TC.wave_s]
    ldr d2, [x28, #TC.wave_c]
    ldr d4, [x28, #TC.wave_s]
    ldr q29, [x24, #abs_mask]
    and v2.16b, v2.16b, v29.16b
    ldr q29, [x24, #abs_mask]
    and v4.16b, v4.16b, v29.16b
    fcmp d2, d4
    mov w0, #2
    cinc w0, w0, lt
    mov w13, #1
    eor w0, w0, w13
    str w0, [x28, #TC.wave_axis]
    ret

wave_polynomial:
    ld1r {v10.2d}, [x16]
    mov v11.16b, v10.16b
Lwave_term:
    sub x16, x16, #8
    ld1r {v12.2d}, [x16]
    mov v13.16b, v12.16b
    fmla v12.2d, v10.2d, v6.2d
    fmla v13.2d, v11.2d, v7.2d
    mov v10.16b, v12.16b
    mov v11.16b, v13.16b
    subs w17, w17, #1
    b.ne Lwave_term
    ret

wave_table:
    str x30, [sp, #-16]!
    add x16, x24, #sign_both
    ld1r {v30.2d}, [x16]
    mov v31.16b, v30.16b
    add x16, x24, #pi2
    ld1r {v28.2d}, [x16]
    mov v29.16b, v28.16b
    add x16, x24, #pi
    ld1r {v26.2d}, [x16]
    mov v27.16b, v26.16b
    add x16, x24, #one
    ld1r {v24.2d}, [x16]
    mov v25.16b, v24.16b
    add x16, x24, #half
    ld1r {v22.2d}, [x16]
    mov v23.16b, v22.16b
    add x16, x28, #TC.wave_c
    ld1r {v20.2d}, [x16]
    mov v21.16b, v20.16b
    add x16, x28, #TC.wave_s
    ld1r {v18.2d}, [x16]
    mov v19.16b, v18.16b
    movi v16.2d, #0
    movi v17.2d, #0
    ldr w12, [x28, #TC.wave_axis]
    cmp w12, #3
    b.eq Lwave_table_horizontal
    mov v16.16b, v28.16b
    mov v17.16b, v29.16b
    mov v0.16b, v20.16b
    mov v1.16b, v21.16b
    eor v20.16b, v18.16b, v30.16b
    eor v21.16b, v19.16b, v31.16b
    mov v18.16b, v0.16b
    mov v19.16b, v1.16b
Lwave_table_horizontal:
    and v6.16b, v20.16b, v30.16b
    and v7.16b, v21.16b, v31.16b
    eor v6.16b, v6.16b, v30.16b
    eor v7.16b, v7.16b, v31.16b
    address x16, x28, SCRATCH
    stp q6, q7, [x16]
    fmul v20.2d, v20.2d, v20.2d
    fmul v21.2d, v21.2d, v21.2d
    ldr w12, [x28, #TC.wave_pitch]
    scvtf d4, w12
    ldr d14, [x24, #pi]
    fdiv d4, d4, d14
    dup v4.2d, v4.d[0]
    mov v5.16b, v4.16b
    address x16, x28, SCRATCH+32
    stp q4, q5, [x16]
    add x16, x24, #sample_pitch
    ld1r {v2.2d}, [x16]
    mov v3.16b, v2.16b
    fdiv v2.2d, v2.2d, v4.2d
    fdiv v3.2d, v3.2d, v5.2d
    address x16, x28, SCRATCH+64
    stp q2, q3, [x16]
    mov w1, #0
Lwave_table_block:
    ldr w0, [x28, #TC.jbase]
    add w0, w0, w1
    fmov s0, w0
    dup v0.4s, v0.s[0]
    ldr q14, [x24]
    add v0.4s, v0.4s, v14.4s
    sxtl2 v1.2d, v0.4s
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    address x16, x28, SCRATCH+64
    ldp q14, q15, [x16]
    fmul v0.2d, v0.2d, v14.2d
    fmul v1.2d, v1.2d, v15.2d
    fadd v2.2d, v0.2d, v28.2d
    fadd v3.2d, v1.2d, v29.2d
    add x16, x24, #inv_two_pi
    ld1r {v12.2d}, [x16]
    mov v13.16b, v12.16b
    fmul v6.2d, v0.2d, v12.2d
    fmul v7.2d, v1.2d, v13.2d
    frintn v6.2d, v6.2d
    frintn v7.2d, v7.2d
    add x16, x24, #two_pi
    ld1r {v12.2d}, [x16]
    mov v13.16b, v12.16b
    fmls v0.2d, v6.2d, v12.2d
    fmls v1.2d, v7.2d, v13.2d
    and v8.16b, v0.16b, v30.16b
    and v9.16b, v1.16b, v31.16b
    bic v0.16b, v0.16b, v30.16b
    bic v1.16b, v1.16b, v31.16b
    fsub v6.2d, v26.2d, v0.2d
    fsub v7.2d, v27.2d, v1.2d
    fminnm v0.2d, v0.2d, v6.2d
    fminnm v1.2d, v1.2d, v7.2d
    fmul v6.2d, v0.2d, v0.2d
    fmul v7.2d, v1.2d, v1.2d
    add x16, x24, #sin_coeff + 48
    mov w17, #6
    bl wave_polynomial
    fmul v0.2d, v0.2d, v10.2d
    fmul v1.2d, v1.2d, v11.2d
    eor v0.16b, v0.16b, v8.16b
    eor v1.16b, v1.16b, v9.16b
    add x16, x24, #inv_two_pi
    ld1r {v12.2d}, [x16]
    mov v13.16b, v12.16b
    fmul v6.2d, v2.2d, v12.2d
    fmul v7.2d, v3.2d, v13.2d
    frintn v6.2d, v6.2d
    frintn v7.2d, v7.2d
    add x16, x24, #two_pi
    ld1r {v12.2d}, [x16]
    mov v13.16b, v12.16b
    fmls v2.2d, v6.2d, v12.2d
    fmls v3.2d, v7.2d, v13.2d
    and v8.16b, v2.16b, v30.16b
    and v9.16b, v3.16b, v31.16b
    bic v2.16b, v2.16b, v30.16b
    bic v3.16b, v3.16b, v31.16b
    fsub v6.2d, v26.2d, v2.2d
    fsub v7.2d, v27.2d, v3.2d
    fminnm v2.2d, v2.2d, v6.2d
    fminnm v3.2d, v3.2d, v7.2d
    fmul v6.2d, v2.2d, v2.2d
    fmul v7.2d, v3.2d, v3.2d
    add x16, x24, #sin_coeff + 48
    mov w17, #6
    bl wave_polynomial
    fmul v2.2d, v2.2d, v10.2d
    fmul v3.2d, v3.2d, v11.2d
    eor v2.16b, v2.16b, v8.16b
    eor v3.16b, v3.16b, v9.16b
    ldr w12, [x28, #TC.wave_axis]
    cmp w12, #3
    b.eq Lwave_table_solve
    mov v4.16b, v0.16b
    mov v5.16b, v1.16b
    mov v0.16b, v2.16b
    mov v1.16b, v3.16b
    mov v2.16b, v4.16b
    mov v3.16b, v5.16b
Lwave_table_solve:
    mov v4.16b, v20.16b
    mov v5.16b, v21.16b
    fmla v4.2d, v0.2d, v0.2d
    fmla v5.2d, v1.2d, v1.2d
    fsqrt v4.2d, v4.2d
    fsqrt v5.2d, v5.2d
    fdiv v4.2d, v24.2d, v4.2d
    fdiv v5.2d, v25.2d, v5.2d
    fmul v0.2d, v0.2d, v4.2d
    fmul v1.2d, v1.2d, v5.2d
    fmul v2.2d, v2.2d, v4.2d
    fmul v3.2d, v3.2d, v5.2d
    fmul v2.2d, v2.2d, v18.2d
    fmul v3.2d, v3.2d, v19.2d
    address x16, x28, SCRATCH
    ldp q14, q15, [x16]
    eor v0.16b, v0.16b, v14.16b
    eor v1.16b, v1.16b, v15.16b
    address x16, x28, SCRATCH
    ldp q14, q15, [x16]
    eor v2.16b, v2.16b, v14.16b
    eor v3.16b, v3.16b, v15.16b
    and v8.16b, v0.16b, v30.16b
    and v9.16b, v1.16b, v31.16b
    bic v0.16b, v0.16b, v30.16b
    bic v1.16b, v1.16b, v31.16b
    fminnm v0.2d, v0.2d, v24.2d
    fminnm v1.2d, v1.2d, v25.2d
    fcmge v14.2d, v22.2d, v0.2d
    fcmge v15.2d, v23.2d, v1.2d
    not v14.16b, v14.16b
    not v15.16b, v15.16b
    fmul v6.2d, v0.2d, v0.2d
    fmul v7.2d, v1.2d, v1.2d
    fsub v10.2d, v24.2d, v0.2d
    fsub v11.2d, v25.2d, v1.2d
    fmul v10.2d, v10.2d, v22.2d
    fmul v11.2d, v11.2d, v23.2d
    bit v6.16b, v10.16b, v14.16b
    bit v7.16b, v11.16b, v15.16b
    fsqrt v10.2d, v6.2d
    fsqrt v11.2d, v7.2d
    bit v0.16b, v10.16b, v14.16b
    bit v1.16b, v11.16b, v15.16b
    add x16, x24, #asin_coeff + 64
    mov w17, #8
    bl wave_polynomial
    fmul v0.2d, v0.2d, v10.2d
    fmul v1.2d, v1.2d, v11.2d
    fadd v10.2d, v0.2d, v0.2d
    fadd v11.2d, v1.2d, v1.2d
    fsub v10.2d, v28.2d, v10.2d
    fsub v11.2d, v29.2d, v11.2d
    bit v0.16b, v10.16b, v14.16b
    bit v1.16b, v11.16b, v15.16b
    eor v0.16b, v0.16b, v8.16b
    eor v1.16b, v1.16b, v9.16b
    and v8.16b, v2.16b, v30.16b
    and v9.16b, v3.16b, v31.16b
    bic v2.16b, v2.16b, v30.16b
    bic v3.16b, v3.16b, v31.16b
    fminnm v2.2d, v2.2d, v24.2d
    fminnm v3.2d, v3.2d, v25.2d
    fcmge v14.2d, v22.2d, v2.2d
    fcmge v15.2d, v23.2d, v3.2d
    not v14.16b, v14.16b
    not v15.16b, v15.16b
    fmul v6.2d, v2.2d, v2.2d
    fmul v7.2d, v3.2d, v3.2d
    fsub v10.2d, v24.2d, v2.2d
    fsub v11.2d, v25.2d, v3.2d
    fmul v10.2d, v10.2d, v22.2d
    fmul v11.2d, v11.2d, v23.2d
    bit v6.16b, v10.16b, v14.16b
    bit v7.16b, v11.16b, v15.16b
    fsqrt v10.2d, v6.2d
    fsqrt v11.2d, v7.2d
    bit v2.16b, v10.16b, v14.16b
    bit v3.16b, v11.16b, v15.16b
    add x16, x24, #asin_coeff + 64
    mov w17, #8
    bl wave_polynomial
    fmul v2.2d, v2.2d, v10.2d
    fmul v3.2d, v3.2d, v11.2d
    fadd v10.2d, v2.2d, v2.2d
    fadd v11.2d, v3.2d, v3.2d
    fsub v10.2d, v28.2d, v10.2d
    fsub v11.2d, v29.2d, v11.2d
    bit v2.16b, v10.16b, v14.16b
    bit v3.16b, v11.16b, v15.16b
    eor v2.16b, v2.16b, v8.16b
    eor v3.16b, v3.16b, v9.16b
    fadd v0.2d, v0.2d, v16.2d
    fadd v1.2d, v1.2d, v17.2d
    fadd v4.2d, v0.2d, v2.2d
    fadd v5.2d, v1.2d, v3.2d
    fsub v0.2d, v0.2d, v2.2d
    fsub v1.2d, v1.2d, v3.2d
    address x16, x28, SCRATCH+32
    ldp q14, q15, [x16]
    fmul v4.2d, v4.2d, v14.2d
    fmul v5.2d, v5.2d, v15.2d
    address x16, x28, SCRATCH+32
    ldp q14, q15, [x16]
    fmul v0.2d, v0.2d, v14.2d
    fmul v1.2d, v1.2d, v15.2d
    fcvtns v4.2d, v4.2d
    xtn v4.2s, v4.2d
    fcvtns v5.2d, v5.2d
    xtn2 v4.4s, v5.2d
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fcvtns v1.2d, v1.2d
    xtn2 v0.4s, v1.2d
    add x16, x28, x1, lsl #2
    address x16, x16, WAVE_A
    str q4, [x16]
    add x16, x28, x1, lsl #2
    address x16, x16, WAVE_B
    str q0, [x16]
    add w1, w1, #4
    ldr w13, [x28, #TC.nlines]
    cmp w1, w13
    b.lo Lwave_table_block
    ldr x30, [sp], #16
    ret

gyroid:
    ldr w1, [x28, #TC.nsparse]
    cbz w1, Lgyroid_done
    invoke wave_table
    ldr w1, [x28, #TC.nsparse]
    movz w0, #0xffff, lsl #0
    movk w0, #0x7fff, lsl #16
    mov w2, #0
Lgyroid_bounds:
    sub w1, w1, #1
    add x16, x28, x1, lsl #2
    area_add x16, x16, SP_A
    ldr w4, [x16]
    add x16, x28, x1, lsl #2
    area_add x16, x16, SP_B
    ldr w5, [x16]
    cmp w4, w0
    csel w0, w4, w0, lt
    cmp w5, w2
    csel w2, w5, w2, gt
    cbnz w1, Lgyroid_bounds
    ldr w21, [x28, #TC.wave_pitch]
    add w2, w2, w21
    add w2, w2, w21
    str w2, [x28, #TC.wave_hi]
    udiv w22, w0, w21
    sub w22, w22, #2
    and w23, w22, #-2
    sub w23, w23, #2
    mul w23, w23, w21
    ldr w15, [x28, #TC.nlines]
    add w15, w15, #127
    lsr w15, w15, #6
    lsl w15, w15, #3
    sub w2, w2, w23
    udiv w2, w2, w21
    add w2, w2, #4
    umull x2, w2, w15
    cmp x2, #((SP_A - LEN) >> 12), lsl #12
    b.hi too_complex
    area x9, LEN
    mov x0, x9
Lgyroid_clear:
    str xzr, [x0], #8
    subs x2, x2, #8
    b.ne Lgyroid_clear
    area x3, SP_J
    area x4, SP_A
    area x5, SP_B
    area x6, WAVE_A
    area x7, WAVE_B
    lsl w14, w21, #1
    ldr w19, [x28, #TC.nsparse]
Lgyroid_interval:
    sub w19, w19, #1
    ldr w1, [x3, x19, lsl #2]
    ldr w8, [x4, x19, lsl #2]
    ldr w10, [x5, x19, lsl #2]
    lsr w11, w1, #6
    add x11, x9, x11, lsl #3
    mov x12, #1
    lsl x12, x12, x1
    sub w8, w8, #1
    ldr w0, [x6, x1, lsl #2]
    add w0, w0, w23
    sub w2, w8, w0
    udiv w2, w2, w14
    add w2, w2, #1
    madd w0, w2, w14, w0
    cmp w0, w10
    b.gt Lgyroid_odd
    lsl w2, w2, #1
    madd x2, x2, x15, x11
Lgyroid_even_bit:
    ldr x13, [x2]
    orr x13, x13, x12
    str x13, [x2]
    add w0, w0, w14
    add x2, x2, x15, lsl #1
    cmp w0, w10
    b.le Lgyroid_even_bit
Lgyroid_odd:
    ldr w0, [x7, x1, lsl #2]
    add w0, w0, w23
    add w0, w0, w21
    sub w2, w8, w0
    udiv w2, w2, w14
    add w2, w2, #1
    madd w0, w2, w14, w0
    cmp w0, w10
    b.gt Lgyroid_marked
    add w2, w2, w2
    add w2, w2, #1
    madd x2, x2, x15, x11
Lgyroid_odd_bit:
    ldr x13, [x2]
    orr x13, x13, x12
    str x13, [x2]
    add w0, w0, w14
    add x2, x2, x15, lsl #1
    cmp w0, w10
    b.le Lgyroid_odd_bit
Lgyroid_marked:
    cbnz w19, Lgyroid_interval
    and w0, w22, #1
    add w0, w0, #2
    madd x9, x0, x15, x9
    mul w23, w22, w21
    ldr w14, [x28, #TC.nlines]
Lgyroid_wave:
    tst w22, #1
    csel x8, x7, x6, ne
    mov w19, #0
Lgyroid_scan:
    cmp w19, w14
    b.hs Lgyroid_next
    lsr w0, w19, #3
    ldr x0, [x9, x0]
    and w1, w19, #7
    lsr x0, x0, x1
    cbz x0, Lgyroid_skip
    rbit x0, x0
    clz x0, x0
    add w19, w19, w0
    mov w11, w19
Lgyroid_end:
    lsr w0, w11, #3
    ldr x0, [x9, x0]
    mvn x0, x0
    and w1, w11, #7
    lsr x0, x0, x1
    cbnz x0, Lgyroid_found
    sub w11, w11, w1
    add w11, w11, #64
    b Lgyroid_end
Lgyroid_skip:
    sub w19, w19, w1
    add w19, w19, #64
    b Lgyroid_scan
Lgyroid_found:
    rbit x0, x0
    clz x0, x0
    add w11, w11, w0
    sub w0, w11, w19
    cmp w0, #5
    b.lo Lgyroid_resume
    ldr w20, [x28, #TC.npoint]
    ldr w10, [x8, x19, lsl #2]
    add w10, w10, w23
    cbz w19, Lgyroid_regular
    sub w0, w19, #1
    ldr w1, [x8, x0, lsl #2]
    add w1, w1, w23
    mov w4, #-10000
    invoke Lgyroid_locate
    b Lgyroid_inner
Lgyroid_regular:
    mov w4, #0
    mov w1, w10
    invoke Lgyroid_point
Lgyroid_inner:
    add w19, w19, #3
    add w0, w19, #1
    cmp w0, w11
    b.hs Lgyroid_last
    ldr w10, [x8, x19, lsl #2]
    add w10, w10, w23
    b Lgyroid_regular
Lgyroid_last:
    sub w19, w11, #1
    ldr w10, [x8, x19, lsl #2]
    add w10, w10, w23
    cmp w11, w14
    b.hs Lgyroid_open
    ldr w1, [x8, x11, lsl #2]
    add w1, w1, w23
    mov w4, #10000
    invoke Lgyroid_locate
    b Lgyroid_finish
Lgyroid_open:
    mov w1, w10
    mov w4, #0
    invoke Lgyroid_point
Lgyroid_finish:
    ldr w4, [x28, #TC.npoint]
    sub w2, w20, w4
    mov w1, #6
    ldr d29, [x25, #width_inner]
    fcvt s0, d29
    invoke add_path
Lgyroid_resume:
    add w19, w11, #1
    b Lgyroid_scan
Lgyroid_next:
    add x9, x9, x15
    add w22, w22, #1
    add w23, w23, w21
    ldr w13, [x28, #TC.wave_hi]
    cmp w23, w13
    b.lt Lgyroid_wave
Lgyroid_done:
    ret
Lgyroid_locate:
    address x16, x28, LINE_SPARSE
    ldr w2, [x16, x19, lsl #2]
    area x16, SP_B
Lgyroid_seek:
    ldr w0, [x16, x2, lsl #2]
    cmp w10, w0
    b.le Lgyroid_clip
    add w2, w2, #1
    b Lgyroid_seek
Lgyroid_clip:
    add x16, x28, x2, lsl #2
    area_add x16, x16, SP_A
    ldr w0, [x16]
    cmp w1, w0
    b.lt Lgyroid_cut
    add x16, x28, x2, lsl #2
    area_add x16, x16, SP_B
    ldr w0, [x16]
    cmp w1, w0
    b.gt Lgyroid_cut
    add w1, w1, w10
    asr w1, w1, #1
    asr w4, w4, #1
    b Lgyroid_point
Lgyroid_cut:
    sub w1, w1, w10
    mov w5, w0
    sub w0, w0, w10
    mul w0, w0, w4
    sdiv w0, w0, w1
    mov w4, w0
    mov w1, w5
Lgyroid_point:
    ldr w0, [x28, #TC.jbase]
    add w0, w0, w19
    mov w12, #10000
    mul w0, w0, w12
    add w0, w0, w4
    ldr w12, [x28, #TC.wave_axis]
    cmp w12, #3
    b.eq Lgyroid_xy
    mov w12, w0
    mov w0, w1
    mov w1, w12
Lgyroid_xy:
    movz w13, #0xffc0, lsl #0
    movk w13, #0x7, lsl #16
    cmp w20, w13
    b.hi too_complex
    add x16, x28, x20, lsl #2
    area_add x16, x16, PV_X
    str w0, [x16]
    add x16, x28, x20, lsl #2
    area_add x16, x16, PV_Y
    str w1, [x16]
    add w20, w20, #1
    ret
