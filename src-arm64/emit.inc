init_dec_tables:
    adrp x0, Ldec_tbl@PAGE
    add x0, x0, Ldec_tbl@PAGEOFF
    add x1, x0, #4096
    add x2, x0, #8192
    add x3, x0, #12288
    mov w4, #0
    mov w5, #100
    mov w6, #10
    mov w15, #10
Lidt_loop:
    udiv w7, w4, w5
    msub w8, w7, w5, w4
    udiv w9, w8, w6
    msub w10, w9, w6, w8
    add w11, w7, #48
    add w12, w9, #48
    add w13, w10, #48
    mov w14, #46
    orr w14, w14, w11, lsl #8
    orr w14, w14, w12, lsl #16
    orr w14, w14, w13, lsl #24
    str w14, [x1, x4, lsl #2]
    orr w14, w11, w12, lsl #8
    orr w14, w14, w13, lsl #16
    orr w14, w14, w15, lsl #24
    str w14, [x2, x4, lsl #2]
    cbnz w7, Lidt_3
    cbnz w9, Lidt_2
    orr w14, w13, #0x01000000
    b Lidt_store
Lidt_2:
    orr w14, w12, w13, lsl #8
    orr w14, w14, #0x02000000
    b Lidt_store
Lidt_3:
    orr w14, w11, w12, lsl #8
    orr w14, w14, w13, lsl #16
    orr w14, w14, #0x03000000
Lidt_store:
    str w14, [x0, x4, lsl #2]
    cmp w4, #100
    b.hs Lidt_next
    mov w14, #0x2e30
    orr w14, w14, w12, lsl #16
    orr w14, w14, w13, lsl #24
    str w14, [x3, x4, lsl #2]
Lidt_next:
    add w4, w4, #1
    cmp w4, #1000
    b.lo Lidt_loop
    ret

put_uint:
    address x4, x28, SCRATCH+1024
    mov w8, #10
Lput_uint_digit:
    mov w2, #0
    udiv w12, w0, w8
    msub w2, w12, w8, w0
    mov w0, w12
    add w2, w2, #48
    sub x4, x4, #1
    strb w2, [x4]
    cbnz w0, Lput_uint_digit
    address x2, x28, SCRATCH+1024
    sub x2, x2, x4
    ldr q0, [x4]
    str q0, [x5]
    add x5, x5, x2
    ret

put_fixed:
    mov w2, #0
    mov w1, #1000
    udiv w12, w0, w1
    msub w2, w12, w1, w0
    mov w0, w12
    str x2, [sp, #-16]!
    invoke put_uint
    ldr x0, [sp], #16
    cbz w0, Lput_fixed_done
    mov w13, #46
    strb w13, [x5]
    mov w2, #0
    mov w1, #100
    udiv w12, w0, w1
    msub w2, w12, w1, w0
    mov w0, w12
    add w0, w0, #48
    strb w0, [x5, #1]
    mov w0, w2
    mov w2, #0
    mov w1, #10
    udiv w12, w0, w1
    msub w2, w12, w1, w0
    mov w0, w12
    add w0, w0, #48
    add w2, w2, #48
    strb w0, [x5, #2]
    strb w2, [x5, #3]
    add x5, x5, #4
Lput_fixed_trim:
    ldrb w12, [x5, #-1]
    cmp w12, #48
    b.ne Lput_fixed_done
    sub x5, x5, #1
    b Lput_fixed_trim
Lput_fixed_done:
    ret

nn_build:
    ldr w8, [x28, #TC.nn_n]
    add w8, w8, #15
    mov w13, #-16
    and w8, w8, w13
    str w8, [x28, #TC.nn_first]
    area x9, PA_R
    area x10, PA_S
    area x11, PA_C
    area x19, PV_X
    area x20, PV_Y
    area x5, NN_X0
    area x6, NN_Y0
    area x7, NN_X1
    area x15, NN_Y1
    area x16, NN_ID
    ldr w3, [x28, #TC.npath]
    mov w1, #0
Lnn_build_path:
    cmp w1, w3
    b.hs Lnn_build_done
    ldr w2, [x9, x1, lsl #2]
    mov w14, #1
    lsl w14, w14, w2
    tst w0, w14
    b.eq Lnn_build_next
    ldr w2, [x10, x1, lsl #2]
    ldr w4, [x11, x1, lsl #2]
    add w4, w4, w2
    sub w4, w4, #1
    ldr w12, [x19, x2, lsl #2]
    scvtf s0, w12
    ldr w12, [x20, x2, lsl #2]
    scvtf s2, w12
    ldr w12, [x19, x4, lsl #2]
    scvtf s4, w12
    ldr w12, [x20, x4, lsl #2]
    scvtf s6, w12
    str s0, [x5, x8, lsl #2]
    str s2, [x6, x8, lsl #2]
    str s4, [x7, x8, lsl #2]
    str s6, [x15, x8, lsl #2]
    str w1, [x16, x8, lsl #2]
    add w8, w8, #1
Lnn_build_next:
    add w1, w1, #1
    b Lnn_build_path
Lnn_build_done:
    str w8, [x28, #TC.nn_n]
    ldr w13, [x28, #TC.nn_first]
    sub w0, w8, w13
    mov w1, #16
    movz w12, #0x7fc0, lsl #16
Lnn_build_pad:
    str w12, [x5, x8, lsl #2]
    str w12, [x7, x8, lsl #2]
    add w8, w8, #1
    subs w1, w1, #1
    b.ne Lnn_build_pad
    ret

nn_find:
    area x8, NN_X0
    area x9, NN_Y0
    area x10, NN_X1
    area x11, NN_Y1
    ldr w12, [x28, #TC.posx]
    scvtf s0, w12
    ldr w12, [x28, #TC.posy]
    scvtf s2, w12
    dup v0.4s, v0.s[0]
    dup v2.4s, v2.s[0]
    add x16, x24, #plus_inf
    ld1r {v4.4s}, [x16]
    mov v5.16b, v4.16b
    mov v6.16b, v4.16b
    mov v7.16b, v4.16b
    dup v8.4s, w0
    mov v9.16b, v8.16b
    add x16, x24, #iota + 32
    ldp q26, q27, [x16]
    add v10.4s, v8.4s, v26.4s
    add v11.4s, v9.4s, v27.4s
    ldp q26, q27, [x24]
    add v8.4s, v8.4s, v26.4s
    add v9.4s, v9.4s, v27.4s
    add x16, x24, #int_sixteen
    ld1r {v12.4s}, [x16]
Lnn_find_scan:
    add x16, x8, x0, lsl #2
    ldp q26, q27, [x16]
    fsub v18.4s, v0.4s, v26.4s
    fsub v19.4s, v0.4s, v27.4s
    add x16, x9, x0, lsl #2
    ldp q26, q27, [x16]
    fsub v20.4s, v2.4s, v26.4s
    fsub v21.4s, v2.4s, v27.4s
    fmul v18.4s, v18.4s, v18.4s
    fmul v19.4s, v19.4s, v19.4s
    fmla v18.4s, v20.4s, v20.4s
    fmla v19.4s, v21.4s, v21.4s
    add x16, x10, x0, lsl #2
    ldp q26, q27, [x16]
    fsub v22.4s, v0.4s, v26.4s
    fsub v23.4s, v0.4s, v27.4s
    add x16, x11, x0, lsl #2
    ldp q26, q27, [x16]
    fsub v24.4s, v2.4s, v26.4s
    fsub v25.4s, v2.4s, v27.4s
    fmul v22.4s, v22.4s, v22.4s
    fmul v23.4s, v23.4s, v23.4s
    fmla v22.4s, v24.4s, v24.4s
    fmla v23.4s, v25.4s, v25.4s
    fminnm v18.4s, v18.4s, v22.4s
    fminnm v19.4s, v19.4s, v23.4s
    fcmgt v20.4s, v4.4s, v18.4s
    fcmgt v21.4s, v5.4s, v19.4s
    fminnm v4.4s, v18.4s, v4.4s
    fminnm v5.4s, v19.4s, v5.4s
    bit v14.16b, v8.16b, v20.16b
    bit v15.16b, v9.16b, v21.16b
    add x16, x8, x0, lsl #2
    ldp q26, q27, [x16, #32]
    fsub v18.4s, v0.4s, v26.4s
    fsub v19.4s, v0.4s, v27.4s
    add x16, x9, x0, lsl #2
    ldp q26, q27, [x16, #32]
    fsub v20.4s, v2.4s, v26.4s
    fsub v21.4s, v2.4s, v27.4s
    fmul v18.4s, v18.4s, v18.4s
    fmul v19.4s, v19.4s, v19.4s
    fmla v18.4s, v20.4s, v20.4s
    fmla v19.4s, v21.4s, v21.4s
    add x16, x10, x0, lsl #2
    ldp q26, q27, [x16, #32]
    fsub v22.4s, v0.4s, v26.4s
    fsub v23.4s, v0.4s, v27.4s
    add x16, x11, x0, lsl #2
    ldp q26, q27, [x16, #32]
    fsub v24.4s, v2.4s, v26.4s
    fsub v25.4s, v2.4s, v27.4s
    fmul v22.4s, v22.4s, v22.4s
    fmul v23.4s, v23.4s, v23.4s
    fmla v22.4s, v24.4s, v24.4s
    fmla v23.4s, v25.4s, v25.4s
    fminnm v18.4s, v18.4s, v22.4s
    fminnm v19.4s, v19.4s, v23.4s
    fcmgt v20.4s, v6.4s, v18.4s
    fcmgt v21.4s, v7.4s, v19.4s
    fminnm v6.4s, v18.4s, v6.4s
    fminnm v7.4s, v19.4s, v7.4s
    bit v16.16b, v10.16b, v20.16b
    bit v17.16b, v11.16b, v21.16b
    add v8.4s, v8.4s, v12.4s
    add v9.4s, v9.4s, v12.4s
    add v10.4s, v10.4s, v12.4s
    add v11.4s, v11.4s, v12.4s
    add w0, w0, #16
    cmp w0, w2
    b.lo Lnn_find_scan
    fminnm v0.4s, v4.4s, v6.4s
    fminnm v1.4s, v5.4s, v7.4s
    fminnm v0.4s, v0.4s, v1.4s
    fminnmv s0, v0.4s
    dup v2.4s, v0.s[0]
    fcmeq v4.4s, v4.4s, v2.4s
    fcmeq v5.4s, v5.4s, v2.4s
    xtn v26.4h, v4.4s
    xtn2 v26.8h, v5.4s
    xtn v26.8b, v26.8h
    fmov x12, d26
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    cbnz w0, Lnn_find_pick
    fcmeq v6.4s, v6.4s, v2.4s
    fcmeq v7.4s, v7.4s, v2.4s
    xtn v26.4h, v6.4s
    xtn2 v26.8h, v7.4s
    xtn v26.8b, v26.8h
    fmov x12, d26
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    mov v14.16b, v16.16b
    mov v15.16b, v17.16b
Lnn_find_pick:
    rbit w0, w0
    clz w0, w0
    lsl w12, w0, #2
    mov w13, #0x01010101
    mul w12, w12, w13
    mov w13, #0x100
    movk w13, #0x302, lsl #16
    add w12, w12, w13
    fmov s20, w12
    tbl v2.8b, {v14.16b, v15.16b}, v20.8b
    fmov w0, s2
    ret

take_path:
    area x14, NN_ID
    ldr w1, [x14, x0, lsl #2]
    area x8, NN_X0
    area x9, NN_Y0
    area x10, NN_X1
    area x11, NN_Y1
    ldr w12, [x28, #TC.posx]
    scvtf s0, w12
    ldr w12, [x28, #TC.posy]
    scvtf s2, w12
    ldr s29, [x8, x0, lsl #2]
    fsub s4, s0, s29
    ldr s29, [x9, x0, lsl #2]
    fsub s6, s2, s29
    fmul s4, s4, s4
    fmadd s4, s6, s6, s4
    ldr s29, [x10, x0, lsl #2]
    fsub s8, s0, s29
    ldr s29, [x11, x0, lsl #2]
    fsub s10, s2, s29
    fmul s8, s8, s8
    fmadd s8, s10, s10, s8
    mov w2, #0
    fcmp s8, s4
    cset w2, lt
    cmp w0, w3
    b.eq Ltake_path_nan
    ldr w12, [x8, x3, lsl #2]
    str w12, [x8, x0, lsl #2]
    ldr w12, [x9, x3, lsl #2]
    str w12, [x9, x0, lsl #2]
    ldr w12, [x10, x3, lsl #2]
    str w12, [x10, x0, lsl #2]
    ldr w12, [x11, x3, lsl #2]
    str w12, [x11, x0, lsl #2]
    ldr w12, [x14, x3, lsl #2]
    str w12, [x14, x0, lsl #2]
Ltake_path_nan:
    movz w12, #0x7fc0, lsl #16
    str w12, [x8, x3, lsl #2]
    str w12, [x10, x3, lsl #2]
    b emit_path

measure:
    movi v18.2d, #0
    movi v19.2d, #0
    area x8, PA_S
    area x9, PA_C
    area x10, PA_R
    area x11, PV_X
    area x19, PV_Y
    ldr w3, [x28, #TC.npath]
    add x5, x25, #role_speed
    ldp q26, q27, [x24]
    mov w1, #0
Lmeasure_path:
    cmp w1, w3
    b.hs Lmeasure_done
    ldr w2, [x8, x1, lsl #2]
    ldr w4, [x9, x1, lsl #2]
    sub w4, w4, #1
    area x16, PA_SPLIT
    ldrb w12, [x16, x1]
    cmp w12, #1
    b.eq Lmeasure_split
    cmp w4, #1
    b.ne Lmeasure_multi
    add x16, x11, x2, lsl #2
    ldp w12, w13, [x16]
    add x16, x19, x2, lsl #2
    ldp w14, w15, [x16]
    sub w13, w13, w12
    sub w15, w15, w14
    scvtf d0, w13
    scvtf d1, w15
    fmul d0, d0, d0
    fmadd d0, d1, d1, d0
    fsqrt d0, d0
    b Lmeasure_add_time
Lmeasure_multi:
    cmp w4, #4
    b.hi Lmeasure_long
    dup v10.4s, w4
    cmgt v10.4s, v10.4s, v26.4s
    add x16, x11, x2, lsl #2
    ldr q4, [x16, #4]
    ldr q24, [x16]
    sub v4.4s, v4.4s, v24.4s
    add x16, x19, x2, lsl #2
    ldr q6, [x16, #4]
    ldr q24, [x16]
    sub v6.4s, v6.4s, v24.4s
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmul v4.2d, v4.2d, v4.2d
    fmul v5.2d, v5.2d, v5.2d
    fmla v4.2d, v6.2d, v6.2d
    fmla v5.2d, v7.2d, v7.2d
    fsqrt v0.2d, v4.2d
    fsqrt v1.2d, v5.2d
    sxtl2 v9.2d, v10.4s
    sxtl v8.2d, v10.2s
    and v0.16b, v0.16b, v8.16b
    and v1.16b, v1.16b, v9.16b
    fadd v0.2d, v0.2d, v1.2d
    faddp v0.2d, v0.2d, v0.2d
    b Lmeasure_add_time
Lmeasure_long:
    movi v14.2d, #0
    movi v15.2d, #0
    movi v16.2d, #0
    movi v17.2d, #0
Lmeasure_segment:
    dup v10.4s, w4
    cmgt v11.4s, v10.4s, v27.4s
    cmgt v10.4s, v10.4s, v26.4s
    add x16, x11, x2, lsl #2
    ldr q4, [x16, #4]
    ldr q24, [x16]
    sub v4.4s, v4.4s, v24.4s
    add x16, x19, x2, lsl #2
    ldr q6, [x16, #4]
    ldr q24, [x16]
    sub v6.4s, v6.4s, v24.4s
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmul v4.2d, v4.2d, v4.2d
    fmul v5.2d, v5.2d, v5.2d
    fmla v4.2d, v6.2d, v6.2d
    fmla v5.2d, v7.2d, v7.2d
    fsqrt v0.2d, v4.2d
    fsqrt v1.2d, v5.2d
    add x16, x11, x2, lsl #2
    ldr q4, [x16, #20]
    ldr q24, [x16, #16]
    sub v4.4s, v4.4s, v24.4s
    add x16, x19, x2, lsl #2
    ldr q6, [x16, #20]
    ldr q24, [x16, #16]
    sub v6.4s, v6.4s, v24.4s
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmul v4.2d, v4.2d, v4.2d
    fmul v5.2d, v5.2d, v5.2d
    fmla v4.2d, v6.2d, v6.2d
    fmla v5.2d, v7.2d, v7.2d
    fsqrt v2.2d, v4.2d
    fsqrt v3.2d, v5.2d
    sxtl2 v9.2d, v10.4s
    sxtl v8.2d, v10.2s
    sxtl2 v10.2d, v11.4s
    sxtl v11.2d, v11.2s
    and v0.16b, v0.16b, v8.16b
    and v1.16b, v1.16b, v9.16b
    and v2.16b, v2.16b, v11.16b
    and v3.16b, v3.16b, v10.16b
    fadd v14.2d, v14.2d, v0.2d
    fadd v15.2d, v15.2d, v1.2d
    fadd v16.2d, v16.2d, v2.2d
    fadd v17.2d, v17.2d, v3.2d
    add w2, w2, #8
    subs w4, w4, #8
    b.gt Lmeasure_segment
    fadd v0.2d, v14.2d, v16.2d
    fadd v1.2d, v15.2d, v17.2d
    fadd v0.2d, v0.2d, v1.2d
    faddp v0.2d, v0.2d, v0.2d
Lmeasure_add_time:
    ldr w0, [x10, x1, lsl #2]
    ldr d24, [x5, x0, lsl #3]
    fdiv d0, d0, d24
    fadd d18, d18, d0
Lmeasure_next:
    ldr d24, [x24, #full_speed_time]
    fcmp d18, d24
    b.ge Lmeasure_done
    add w1, w1, #1
    b Lmeasure_path
Lmeasure_split:
    ldr s0, [x11, x2, lsl #2]
    add x16, x19, x2, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    add x20, x25, #role_speed
Lmeasure_piece:
    add x16, x28, x2
    area_add x16, x16, PV_ROLE
    ldrb w0, [x16]
    add w2, w2, #1
    ldr s2, [x11, x2, lsl #2]
    add x16, x19, x2, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fsub v0.2d, v0.2d, v2.2d
    fmul v0.2d, v0.2d, v0.2d
    faddp v0.2d, v0.2d, v0.2d
    fsqrt d0, d0
    ldr d24, [x20, x0, lsl #3]
    fdiv d0, d0, d24
    fadd d18, d18, d0
    mov v0.16b, v2.16b
    subs w4, w4, #1
    b.ne Lmeasure_piece
    b Lmeasure_next
Lmeasure_done:
    ldr d24, [x24, #per_unit]
    fmul d18, d18, d24
    ldr d24, [x24, #layer_seconds]
    fdiv d18, d18, d24
    ldr d24, [x24, #one]
    fminnm d18, d18, d24
    str d18, [x28, #TC.speed_scale]
    ret

put_nl:
    mov w13, #10
    strb w13, [x5]
    add x5, x5, #1
    ret

do_retract:
    ldr w12, [x25, #retract_um]
    cbz w12, retract_done
    add x16, x24, #text_retract
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #5
    b retract_amount

do_prime:
    ldr w12, [x25, #retract_um]
    cbz w12, retract_done
    add x16, x24, #text_prime
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #4

retract_amount:
    ldr w0, [x25, #retract_um]
    invoke put_fixed
    add x16, x24, #text_speed
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #2
    ldr w0, [x25, #retract_f]
    invoke put_uint
    b put_nl

retract_done:
    ret

lift:
    ldr w13, [x25, #z_limit]
    cmp w0, w13
    ldr w13, [x25, #z_limit]
    csel w0, w13, w0, hi
    add x16, x24, #text_lift
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #4
    invoke put_fixed
    add x16, x24, #text_lift_speed
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #6
    ret

emit_layer:
    str x5, [sp, #-16]!
    invoke measure
    ldr x5, [sp], #16
    str wzr, [x28, #TC.layer_z]
    ldr w12, [x25, #supports]
    cbz w12, Lemit_layer_main_header
    ldr w1, [x28, #TC.npath]
    area x4, PA_R
Lemit_layer_search:
    subs w1, w1, #1
    b.mi Lemit_layer_main_header
    ldr w12, [x4, x1, lsl #2]
    cmp w12, #14
    b.ne Lemit_layer_search
    add x16, x24, #text_layer
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #17
    ldr w0, [x28, #TC.layer]
    cbz w0, Lemit_layer_on_bed
    ldr w13, [x25, #height_um]
    ldr w12, [x25, #first_um]
    madd w0, w0, w13, w12
    sub w0, w0, w13, lsr #2
    b Lemit_layer_low_z
Lemit_layer_on_bed:
    ldr w0, [x25, #first_um]
    lsr w0, w0, #1
Lemit_layer_low_z:
    str w0, [x28, #TC.layer_z]
    invoke put_fixed
    add x16, x24, #text_height
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #9
    ldr w0, [x25, #height_um]
    ldr w12, [x28, #TC.layer]
    cmp w12, #0
    ldr w13, [x25, #first_um]
    csel w0, w13, w0, eq
    lsr w0, w0, #1
    invoke put_fixed
    invoke put_nl
    b Lemit_layer_layer_setup
Lemit_layer_main_header:
    add x16, x24, #text_layer
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #17
    ldr w0, [x28, #TC.layer]
    ldr w13, [x25, #height_um]
    mul w0, w0, w13
    ldr w13, [x25, #first_um]
    add w0, w0, w13
    invoke put_fixed
    add x16, x24, #text_height
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #9
    ldr w0, [x25, #height_um]
    ldr w12, [x28, #TC.layer]
    cmp w12, #0
    ldr w13, [x25, #first_um]
    csel w0, w13, w0, eq
    invoke put_fixed
    invoke put_nl
Lemit_layer_layer_setup:
    ldr w0, [x28, #TC.layer]
    ldr w13, [x25, #height_um]
    mul w0, w0, w13
    ldr w13, [x25, #first_um]
    add w0, w0, w13
    str w0, [x28, #TC.full_z]
    ldr w12, [x28, #TC.layer_z]
    cbnz w12, Lemit_layer_flow_setup
    str w0, [x28, #TC.layer_z]
Lemit_layer_flow_setup:
    ldr w0, [x25, #height_um]
    ldr x1, [x25, #flow_per_width]
    ldr x2, [x25, #cap_loss]
    ldr w12, [x28, #TC.layer]
    cbnz w12, Lemit_layer_normal
    ldr w0, [x25, #first_um]
    ldr x1, [x25, #first_flow]
    ldr x2, [x25, #first_loss]
Lemit_layer_normal:
    str w0, [x28, #TC.height]
    str x1, [x28, #TC.flow]
    str x2, [x28, #TC.loss]
    ldr w1, [x28, #TC.layer]
    cbz w1, Lemit_layer_no_fan
    cmp w1, #3
    b.hi Lemit_layer_no_fan
    add x16, x24, #text_fan
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #6
    ldr w0, [x25, #fan_pwm]
    mul w0, w0, w1
    add w0, w0, #1
    mov w2, #0
    mov w1, #3
    udiv w12, w0, w1
    msub w2, w12, w1, w0
    mov w0, w12
    invoke put_uint
    invoke put_nl
Lemit_layer_no_fan:
    ldr w12, [x28, #TC.npath]
    cbnz w12, Lemit_layer_some
    ret
Lemit_layer_some:
    invoke do_retract
    ldr w0, [x28, #TC.layer_z]
    ldr w13, [x25, #hop_um]
    add w0, w0, w13
    invoke lift
    ldr x0, [x25, #cost_retract]
    str x0, [x28, #TC.seconds]
    mov w13, #-1
    str w13, [x28, #TC.last_role]
    mov w13, #-1
    str w13, [x28, #TC.last_width]
    mov w13, #1
    str w13, [x28, #TC.save]
    movi v0.2d, #0
    movi v1.2d, #0
    str d0, [x28, #TC.filament]
    ldr w0, [x25, #bed_limit + 4]
    str w0, [x28, #TC.posy]
    ldr w0, [x25, #bed_limit]
    lsr w0, w0, #1
    str w0, [x28, #TC.posx]
    ldr w12, [x25, #seam]
    cmp w12, #2
    b.ne Lemit_layer_positioned
    ldr x0, [x25, #last_xy]
    str x0, [x28, #TC.posx]
Lemit_layer_positioned:
    ldr w0, [x28, #TC.layer_z]
    ldr w13, [x28, #TC.full_z]
    cmp w0, w13
    b.eq Lemit_layer_adhesion
    mov w0, #16384
    invoke emit_group
    add x16, x24, #text_layer
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #17
    ldr w0, [x28, #TC.full_z]
    invoke put_fixed
    add x16, x24, #text_height
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #9
    ldr w0, [x28, #TC.height]
    invoke put_fixed
    invoke put_nl
    ldr w0, [x28, #TC.full_z]
    str w0, [x28, #TC.layer_z]
    invoke lift
Lemit_layer_adhesion:
    ldr w12, [x28, #TC.layer]
    cbnz w12, Lemit_layer_supports
    mov w0, #2048
    invoke emit_group
    mov w0, #4096
    invoke emit_group
Lemit_layer_supports:
    ldr w12, [x25, #supports]
    cbz w12, Lemit_layer_walls
    mov w0, #9728
    invoke emit_group
Lemit_layer_walls:
    str x5, [sp, #-16]!
    str wzr, [x28, #TC.nn_n]
    mov w0, #2
    invoke nn_build
    str w0, [x28, #TC.save + 8]
    ldr w0, [x28, #TC.nn_n]
    str w0, [x28, #TC.save + 16]
    mov w0, #257
    invoke nn_build
    str w0, [x28, #TC.save + 12]
    ldr w0, [x28, #TC.nn_first]
    str w0, [x28, #TC.save + 20]
    ldr x5, [sp], #16
Lemit_layer_wall:
    add x16, x24, #plus_inf
    ld1r {v30.4s}, [x16]
    mov v28.16b, v30.16b
    ldr w12, [x28, #TC.save + 8]
    cbz w12, Lemit_layer_no_inner
    mov w0, #0
    ldr w2, [x28, #TC.save + 16]
    invoke nn_find
    mov w20, w0
    fsqrt s30, s0
Lemit_layer_no_inner:
    ldr w12, [x28, #TC.save + 12]
    cbz w12, Lemit_layer_no_outer
    ldr w0, [x28, #TC.save + 20]
    ldr w2, [x28, #TC.nn_n]
    invoke nn_find
    mov w19, w0
    fsqrt s28, s0
Lemit_layer_no_outer:
    ldr w0, [x28, #TC.save + 8]
    ldr w13, [x28, #TC.save + 12]
    adds w0, w0, w13
    b.eq Lemit_layer_walls_done
    add x16, x24, #inner_first
    ldr s29, [x16]
    fadd s28, s28, s29
    fcmp s30, s28
    b.gt Lemit_layer_outer
    ldr w12, [x28, #TC.save + 8]
    cbz w12, Lemit_layer_outer
    sub w12, w12, #1
    str w12, [x28, #TC.save + 8]
    ldr w3, [x28, #TC.save + 16]
    sub w3, w3, #1
    str w3, [x28, #TC.save + 16]
    mov w0, w20
    invoke take_path
    b Lemit_layer_wall
Lemit_layer_outer:
    ldr w12, [x28, #TC.save + 12]
    sub w12, w12, #1
    str w12, [x28, #TC.save + 12]
    ldr w3, [x28, #TC.nn_n]
    sub w3, w3, #1
    str w3, [x28, #TC.nn_n]
    mov w0, w19
    invoke take_path
    b Lemit_layer_wall
Lemit_layer_walls_done:
    ldr w12, [x28, #TC.grounded]
    ldr w13, [x25, #supports]
    orr w12, w12, w13
    mov w0, #33020
    cbz w12, Lemit_layer_mixed
    mov w0, #252
    invoke emit_group
    mov w0, #32768
Lemit_layer_mixed:
    invoke emit_group
    ldr w0, [x28, #TC.layer]
    ldr x1, [x25, #layer_filament]
    ldr d0, [x28, #TC.filament]
    str d0, [x1, x0, lsl #3]
    mov w14, #LAYER_size
    mul w0, w0, w14
    ldr x13, [x25, #layers]
    add x0, x0, x13
    ldr x1, [x28, #TC.seconds]
    str x1, [x0, #LAYER.time]
    ldr x1, [x28, #TC.first_xy]
    str x1, [x0, #LAYER.start]
    ldr x1, [x28, #TC.save + 32]
    str x1, [x0, #LAYER.end]
    ret

emit_group:
    str x5, [sp, #-16]!
    str wzr, [x28, #TC.nn_n]
    invoke nn_build
    ldr x5, [sp], #16
Lemit_group_rest:
    ldr w2, [x28, #TC.nn_n]
    cbz w2, Lemit_group_finished
    mov w0, #0
    invoke nn_find
    ldr w3, [x28, #TC.nn_n]
    sub w3, w3, #1
    str w3, [x28, #TC.nn_n]
    invoke take_path
    b Lemit_group_rest
Lemit_group_finished:
    ret

emit_path:
    area x8, PA_S
    ldr w4, [x8, x1, lsl #2]
    area x8, PA_C
    ldr w21, [x8, x1, lsl #2]
    area x8, PA_R
    ldr w22, [x8, x1, lsl #2]
    area x8, PA_W
    ldr s24, [x8, x1, lsl #2]
    add x16, x28, x1
    area_add x16, x16, PA_SPLIT
    ldrb w0, [x16]
    str x0, [sp, #-16]!
    str x19, [sp, #-16]!
    str x20, [sp, #-16]!
    area x8, PV_X
    area x9, PV_Y
    add x8, x8, x4, lsl #2
    add x9, x9, x4, lsl #2
    ldr w12, [x25, #seam]
    cmp w12, #2
    b.ne Lemit_path_selected
    invoke nearest_vertex
Lemit_path_selected:
    ldr x20, [sp], #16
    ldr x19, [sp], #16
    ldr x0, [sp], #16
    cbz w0, emit_span
    cmp w0, #4
    b.eq Lemit_path_links
    cmp w0, #1
    b.eq Lemit_path_roles
    ldr w12, [x8, x2, lsl #2]
    ldr w13, [x28, #TC.posx]
    sub w12, w12, w13
    add w12, w12, #100
    cmp w12, #200
    b.hi Lemit_path_orient
    ldr w12, [x9, x2, lsl #2]
    ldr w13, [x28, #TC.posy]
    sub w12, w12, w13
    add w12, w12, #100
    cmp w12, #200
    b.ls emit_span
Lemit_path_orient:
    sub w2, w0, #2
    b emit_span
Lemit_path_links:
    area x10, PV_ROLE-1
    add x10, x10, x4
    cbnz w2, Lemit_path_back
Lemit_path_front:
    mov w1, #2
Lemit_path_next_front:
    cmp w1, w21
    b.hs emit_span
    ldrb w12, [x10, x1]
    cbnz w12, Lemit_path_forward_piece
    add w1, w1, #2
    b Lemit_path_next_front
Lemit_path_forward_piece:
    sub w21, w21, w1
    add x12, x8, x1, lsl #2
    add x13, x9, x1, lsl #2
    add x10, x10, x1
    stp x12, x13, [sp, #-16]!
    stp x21, x10, [sp, #-16]!
    mov w21, w1
    b Lemit_path_part
Lemit_path_back:
    mov w1, w21
Lemit_path_next_back:
    subs w1, w1, #2
    b.eq emit_span
    ldrb w12, [x10, x1]
    cbz w12, Lemit_path_next_back
    stp x8, x9, [sp, #-16]!
    stp x1, x10, [sp, #-16]!
    add x8, x8, x1, lsl #2
    add x9, x9, x1, lsl #2
    sub w21, w21, w1
Lemit_path_part:
    stp x2, x4, [sp, #-16]!
    fmov w0, s24
    stp x0, x22, [sp, #-16]!
    invoke emit_span
    ldp x0, x22, [sp], #16
    fmov s24, w0
    ldp x2, x4, [sp], #16
    ldp x21, x10, [sp], #16
    ldp x8, x9, [sp], #16
    cbnz w2, Lemit_path_back
    b Lemit_path_front
Lemit_path_roles:
    add x10, x28, x4
    area_add x10, x10, PV_ROLE
    area x0, MD_X
    cmp x8, x0
    b.ne Lemit_path_run
    area x10, MD_W
Lemit_path_run:
    ldrb w22, [x10]
    mov w1, #1
Lemit_path_more:
    add w0, w1, #1
    cmp w0, w21
    b.hs emit_span
    ldrb w12, [x10, x1]
    cmp w12, w22
    b.ne Lemit_path_cut
    add w1, w1, #1
    b Lemit_path_more
Lemit_path_cut:
    sub w21, w21, w1
    str x21, [sp, #-16]!
    add x0, x8, x1, lsl #2
    str x0, [sp, #-16]!
    add x0, x9, x1, lsl #2
    str x0, [sp, #-16]!
    add x10, x10, x1
    str x10, [sp, #-16]!
    str x4, [sp, #-16]!
    fmov w0, s24
    str x0, [sp, #-16]!
    add w21, w1, #1
    invoke emit_span
    ldr x0, [sp], #16
    fmov s24, w0
    ldr x4, [sp], #16
    ldr x10, [sp], #16
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    ldr x21, [sp], #16
    mov w2, #0
    b Lemit_path_run

emit_span:
    str x19, [sp, #-16]!
    str x20, [sp, #-16]!
    add x16, x24, #per_hundred
    ld1r {v20.2d}, [x16]
    mov v21.16b, v20.16b
    area x10, UMX
    area x11, UMY
    cmp w21, #2
    b.ne Lemit_path_multi
    fcmp s24, #0.0
    b.eq Lemit_path_multi
    ldr d0, [x8]
    ldr d2, [x9]
    cbz w2, Lemit_p2_fwd
    rev64 v0.2s, v0.2s
    rev64 v2.2s, v2.2s
Lemit_p2_fwd:
    umov w12, v0.s[1]
    str w12, [x28, #TC.posx]
    umov w12, v2.s[1]
    str w12, [x28, #TC.posy]
    sxtl v0.2d, v0.2s
    sxtl v2.2d, v2.2s
    scvtf v0.2d, v0.2d
    scvtf v2.2d, v2.2d
    fmul v0.2d, v0.2d, v20.2d
    fmul v2.2d, v2.2d, v20.2d
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fcvtns v2.2d, v2.2d
    xtn v2.2s, v2.2d
    str d0, [x10]
    str d2, [x11]
    ldr d26, [x28, #TC.flow]
    ldr d28, [x28, #TC.loss]
    cmp w22, #15
    b.eq Lemit_p2_bead
    cmp w22, #13
    b.lo Lemit_p2_bead
    ldr d18, [x24, #half]
    fmul d26, d26, d18
    fmul d28, d28, d18
Lemit_p2_bead:
    str wzr, [x28, #TC.save + 40]
    fcvt d25, s24
    fsub d25, d25, d28
    fmul d25, d25, d26
    area x8, UMC
    str d25, [x8]
    fmov w12, s0
    umov w13, v0.s[1]
    sub w13, w13, w12
    fmov w14, s2
    umov w15, v2.s[1]
    sub w15, w15, w14
    scvtf d4, w13
    scvtf d6, w15
    fmul d4, d4, d4
    fmadd d4, d6, d6, d4
    fsqrt d0, d4
    fmul d18, d0, d25
    fcvtns w12, d18
    area x8, UME
    str w12, [x8]
    movi v20.2d, #0
    movi v21.2d, #0
    movi v22.2d, #0
    movi v23.2d, #0
    fmov d20, d0
    mov w19, #1
    b Lemit_path_len_done
Lemit_path_multi:
    mov w1, #0
    cbnz w2, Lemit_path_reversed
    mov w0, w21
    sub w0, w0, #1
    ldr w0, [x8, x0, lsl #2]
    str w0, [x28, #TC.posx]
    mov w0, w21
    sub w0, w0, #1
    ldr w0, [x9, x0, lsl #2]
    str w0, [x28, #TC.posy]
Lemit_path_forward:
    add x16, x8, x1, lsl #2
    ldr q0, [x16]
    sxtl2 v1.2d, v0.4s
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    add x16, x9, x1, lsl #2
    ldr q2, [x16]
    sxtl2 v3.2d, v2.4s
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    fmul v0.2d, v0.2d, v20.2d
    fmul v1.2d, v1.2d, v21.2d
    fmul v2.2d, v2.2d, v20.2d
    fmul v3.2d, v3.2d, v21.2d
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fcvtns v1.2d, v1.2d
    xtn2 v0.4s, v1.2d
    fcvtns v2.2d, v2.2d
    xtn v2.2s, v2.2d
    fcvtns v3.2d, v3.2d
    xtn2 v2.4s, v3.2d
    add x16, x10, x1, lsl #2
    str q0, [x16]
    add x16, x11, x1, lsl #2
    str q2, [x16]
    add w1, w1, #4
    cmp w1, w21
    b.lo Lemit_path_forward
    b Lemit_path_converted
Lemit_path_reversed:
    ldr w0, [x8]
    str w0, [x28, #TC.posx]
    ldr w0, [x9]
    str w0, [x28, #TC.posy]
    mov w0, w21
Lemit_path_backward:
    sxtw x19, w0
    add x16, x8, x19, lsl #2
    ldr q12, [x16, #-16]
    rev64 v0.4s, v12.4s
    ext v0.16b, v0.16b, v0.16b, #8
    add x16, x9, x19, lsl #2
    ldr q12, [x16, #-16]
    rev64 v2.4s, v12.4s
    ext v2.16b, v2.16b, v2.16b, #8
    sxtl2 v1.2d, v0.4s
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    sxtl2 v3.2d, v2.4s
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    fmul v0.2d, v0.2d, v20.2d
    fmul v1.2d, v1.2d, v21.2d
    fmul v2.2d, v2.2d, v20.2d
    fmul v3.2d, v3.2d, v21.2d
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fcvtns v1.2d, v1.2d
    xtn2 v0.4s, v1.2d
    fcvtns v2.2d, v2.2d
    xtn v2.2s, v2.2d
    fcvtns v3.2d, v3.2d
    xtn2 v2.4s, v3.2d
    add x16, x10, x1, lsl #2
    str q0, [x16]
    add x16, x11, x1, lsl #2
    str q2, [x16]
    sub w0, w0, #4
    add w1, w1, #4
    cmp w1, w21
    b.lo Lemit_path_backward
Lemit_path_converted:
    add x16, x28, #TC.flow
    ld1r {v26.2d}, [x16]
    mov v27.16b, v26.16b
    add x16, x28, #TC.loss
    ld1r {v28.2d}, [x16]
    mov v29.16b, v28.16b
    cmp w22, #15
    b.eq Lemit_path_bead
    cmp w22, #13
    b.lo Lemit_path_bead
    add x16, x24, #half
    ld1r {v18.2d}, [x16]
    mov v19.16b, v18.16b
    fmul v26.2d, v26.2d, v18.2d
    fmul v27.2d, v27.2d, v19.2d
    fmul v28.2d, v28.2d, v18.2d
    fmul v29.2d, v29.2d, v19.2d
Lemit_path_bead:
    area x20, UMC
    str wzr, [x28, #TC.save + 40]
    movi v0.2d, #0
    movi v1.2d, #0
    fcmp s24, s0
    b.ne Lemit_path_constant
    area x8, PV_W
    add x8, x8, x4, lsl #2
    mov w13, #1
    str w13, [x28, #TC.save + 40]
    mov w1, #0
    mov w0, w21
    ldr s24, [x8]
Lemit_path_widths:
    cbnz w2, Lemit_path_widths_back
    add x16, x8, x1, lsl #2
    ldr q0, [x16]
    fcvtl2 v1.2d, v0.4s
    fcvtl v0.2d, v0.2s
    b Lemit_path_widths_store
Lemit_path_widths_back:
    sxtw x19, w0
    add x16, x8, x19, lsl #2
    ldr q12, [x16, #-16]
    rev64 v0.4s, v12.4s
    ext v0.16b, v0.16b, v0.16b, #8
    fcvtl2 v1.2d, v0.4s
    fcvtl v0.2d, v0.2s
    sub w0, w0, #4
Lemit_path_widths_store:
    fsub v0.2d, v0.2d, v28.2d
    fsub v1.2d, v1.2d, v29.2d
    fmul v0.2d, v0.2d, v26.2d
    fmul v1.2d, v1.2d, v27.2d
    add x16, x20, x1, lsl #3
    stp q0, q1, [x16]
    add w1, w1, #4
    cmp w1, w21
    b.lo Lemit_path_widths
    mov w1, #0
    add x16, x24, #half
    ld1r {v18.2d}, [x16]
    mov v19.16b, v18.16b
Lemit_path_average:
    add x16, x20, x1, lsl #3
    ldp q0, q1, [x16]
    add x16, x20, x1, lsl #3
    add x16, x16, #8
    ldp q12, q13, [x16]
    fadd v0.2d, v0.2d, v12.2d
    fadd v1.2d, v1.2d, v13.2d
    fmul v0.2d, v0.2d, v18.2d
    fmul v1.2d, v1.2d, v19.2d
    add x16, x20, x1, lsl #3
    stp q0, q1, [x16]
    add w1, w1, #4
    cmp w1, w21
    b.lo Lemit_path_average
    b Lemit_path_flow
Lemit_path_constant:
    fcvt d0, s24
    fsub d0, d0, d28
    fmul d0, d0, d26
    dup v25.2d, v0.d[0]
    str d0, [x20]
Lemit_path_flow:
    area x8, UME
    sub w19, w21, #1
    movi v20.2d, #0
    movi v21.2d, #0
    movi v22.2d, #0
    movi v23.2d, #0
    movi v18.2d, #0
    movi v19.2d, #0
    movi v16.2d, #0
    movi v17.2d, #0
    movi v14.2d, #0
    movi v15.2d, #0
    ldr w6, [x28, #TC.save + 40]
    ldp q30, q31, [x24]
    cmp w19, #4
    b.hi Lemit_path_len_init
    ldr q4, [x10, #4]
    ldr q12, [x10]
    sub v4.4s, v4.4s, v12.4s
    ldr q6, [x11, #4]
    ldr q12, [x11]
    sub v6.4s, v6.4s, v12.4s
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmul v4.2d, v4.2d, v4.2d
    fmul v5.2d, v5.2d, v5.2d
    fmla v4.2d, v6.2d, v6.2d
    fmla v5.2d, v7.2d, v7.2d
    fsqrt v0.2d, v4.2d
    fsqrt v1.2d, v5.2d
    dup v10.4s, w19
    cmgt v10.4s, v10.4s, v30.4s
    sxtl2 v9.2d, v10.4s
    sxtl v8.2d, v10.2s
    and v20.16b, v0.16b, v8.16b
    and v21.16b, v1.16b, v9.16b
    cbnz w6, Lemit_p4_var
    fmul v0.2d, v0.2d, v25.2d
    fmul v1.2d, v1.2d, v25.2d
    b Lemit_p4_mask
Lemit_p4_var:
    ldp q12, q13, [x20]
    fmul v0.2d, v0.2d, v12.2d
    fmul v1.2d, v1.2d, v13.2d
Lemit_p4_mask:
    and v0.16b, v0.16b, v8.16b
    and v1.16b, v1.16b, v9.16b
    ext v5.16b, v0.16b, v1.16b, #8
    ext v4.16b, v1.16b, v0.16b, #8
    ins v4.d[0], v14.d[0]
    fadd v0.2d, v0.2d, v4.2d
    fadd v1.2d, v1.2d, v5.2d
    fadd v1.2d, v1.2d, v0.2d
    ext v18.16b, v1.16b, v1.16b, #8
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fcvtns v1.2d, v1.2d
    xtn2 v0.4s, v1.2d
    ext v4.16b, v17.16b, v0.16b, #12
    sub v4.4s, v0.4s, v4.4s
    str q4, [x8]
    b Lemit_path_len_done
Lemit_path_len_init:
    mov w1, #0
Lemit_path_lengths:
    add x16, x10, x1, lsl #2
    ldr q4, [x16, #4]
    ldr q12, [x16]
    sub v4.4s, v4.4s, v12.4s
    add x16, x11, x1, lsl #2
    ldr q6, [x16, #4]
    ldr q12, [x16]
    sub v6.4s, v6.4s, v12.4s
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmul v4.2d, v4.2d, v4.2d
    fmul v5.2d, v5.2d, v5.2d
    fmla v4.2d, v6.2d, v6.2d
    fmla v5.2d, v7.2d, v7.2d
    fsqrt v0.2d, v4.2d
    fsqrt v1.2d, v5.2d
    add x16, x10, x1, lsl #2
    ldr q4, [x16, #20]
    ldr q12, [x16, #16]
    sub v4.4s, v4.4s, v12.4s
    add x16, x11, x1, lsl #2
    ldr q6, [x16, #20]
    ldr q12, [x16, #16]
    sub v6.4s, v6.4s, v12.4s
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fmul v4.2d, v4.2d, v4.2d
    fmul v5.2d, v5.2d, v5.2d
    fmla v4.2d, v6.2d, v6.2d
    fmla v5.2d, v7.2d, v7.2d
    fsqrt v2.2d, v4.2d
    fsqrt v3.2d, v5.2d
    sub w0, w19, w1
    dup v10.4s, w0
    cmgt v11.4s, v10.4s, v31.4s
    cmgt v10.4s, v10.4s, v30.4s
    sxtl2 v9.2d, v10.4s
    sxtl v8.2d, v10.2s
    sxtl2 v10.2d, v11.4s
    sxtl v11.2d, v11.2s
    and v4.16b, v0.16b, v8.16b
    and v5.16b, v1.16b, v9.16b
    and v6.16b, v2.16b, v11.16b
    and v7.16b, v3.16b, v10.16b
    fadd v20.2d, v20.2d, v4.2d
    fadd v21.2d, v21.2d, v5.2d
    fadd v22.2d, v22.2d, v6.2d
    fadd v23.2d, v23.2d, v7.2d
    cbnz w6, Lemit_path_len_var
    fmul v0.2d, v0.2d, v25.2d
    fmul v1.2d, v1.2d, v25.2d
    fmul v2.2d, v2.2d, v25.2d
    fmul v3.2d, v3.2d, v25.2d
    b Lemit_path_len_mask
Lemit_path_len_var:
    add x16, x20, x1, lsl #3
    ldp q12, q13, [x16]
    fmul v0.2d, v0.2d, v12.2d
    fmul v1.2d, v1.2d, v13.2d
    ldp q12, q13, [x16, #32]
    fmul v2.2d, v2.2d, v12.2d
    fmul v3.2d, v3.2d, v13.2d
Lemit_path_len_mask:
    and v0.16b, v0.16b, v8.16b
    and v1.16b, v1.16b, v9.16b
    and v2.16b, v2.16b, v11.16b
    and v3.16b, v3.16b, v10.16b
    ext v5.16b, v0.16b, v1.16b, #8
    ext v4.16b, v1.16b, v0.16b, #8
    ext v7.16b, v2.16b, v3.16b, #8
    ext v6.16b, v3.16b, v2.16b, #8
    dup v8.2d, v1.d[1]
    ins v4.d[0], v14.d[0]
    ins v6.d[0], v8.d[0]
    fadd v0.2d, v0.2d, v4.2d
    fadd v1.2d, v1.2d, v5.2d
    fadd v2.2d, v2.2d, v6.2d
    fadd v3.2d, v3.2d, v7.2d
    fadd v3.2d, v3.2d, v2.2d
    fadd v2.2d, v2.2d, v1.2d
    fadd v1.2d, v1.2d, v0.2d
    fadd v2.2d, v2.2d, v0.2d
    fadd v3.2d, v3.2d, v1.2d
    fadd v0.2d, v0.2d, v18.2d
    fadd v1.2d, v1.2d, v18.2d
    fadd v2.2d, v2.2d, v18.2d
    fadd v3.2d, v3.2d, v18.2d
    dup v18.2d, v3.d[1]
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fcvtns v1.2d, v1.2d
    xtn2 v0.4s, v1.2d
    fcvtns v2.2d, v2.2d
    xtn v2.2s, v2.2d
    fcvtns v3.2d, v3.2d
    xtn2 v2.4s, v3.2d
    ext v4.16b, v17.16b, v0.16b, #12
    ext v5.16b, v0.16b, v2.16b, #12
    sub v4.4s, v0.4s, v4.4s
    sub v5.4s, v2.4s, v5.4s
    mov v17.16b, v2.16b
    add x16, x8, x1, lsl #2
    stp q4, q5, [x16]
    add w1, w1, #8
    cmp w1, w19
    b.lo Lemit_path_lengths
Lemit_path_len_done:
    frintn d18, d18
    ldr d12, [x28, #TC.filament]
    fadd d0, d18, d12
    str d0, [x28, #TC.filament]
    mov w20, w19
    mov x4, x10
    mov x23, x8
    ldr w0, [x4]
    ldr w2, [x11]
    invoke travel
    ldr w13, [x28, #TC.last_role]
    cmp w22, w13
    b.eq Lemit_path_same_role
    ldr w0, [x28, #TC.last_role]
    str w22, [x28, #TC.last_role]
    cmp w22, #15
    b.eq Lemit_path_full_height
    cmp w22, #13
    b.hs Lemit_path_half_height
Lemit_path_full_height:
    cmp w0, #15
    b.eq Lemit_path_role
    cmp w0, #13
    b.lt Lemit_path_role
    ldr w0, [x28, #TC.height]
    b Lemit_path_change_height
Lemit_path_half_height:
    ldr w0, [x28, #TC.height]
    lsr w0, w0, #1
Lemit_path_change_height:
    str x4, [sp, #-16]!
    sub x5, x5, #1
    add x16, x24, #text_height
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #9
    invoke put_fixed
    invoke put_nl
    ldr x4, [sp], #16
Lemit_path_role:
    add x8, x24, #role_text
    lsl w0, w22, #5
    add x16, x8, x0
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x16, x8, x0
    ldrb w0, [x16, #31]
    add x5, x5, x0
Lemit_path_same_role:
    ldr w12, [x28, #TC.save + 40]
    cbnz w12, Lemit_path_same_width
    add x16, x24, #thousand_s
    ldr s12, [x16]
    fmul s0, s24, s12
    fcvtns w0, s0
    ldr w13, [x28, #TC.last_width]
    cmp w0, w13
    b.eq Lemit_path_same_width
    str w0, [x28, #TC.last_width]
    str x0, [sp, #-16]!
    add x16, x24, #text_width
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #7
    ldr x0, [sp], #16
    str x4, [sp, #-16]!
    invoke put_fixed
    ldr x4, [sp], #16
    mov w13, #10
    strb w13, [x5]
    add x5, x5, #1
Lemit_path_same_width:
    movz w13, #0x3147, lsl #0
    movk w13, #0x4620, lsl #16
    str w13, [x5]
    add x5, x5, #4
    add x8, x25, #role_speed
    ldr d0, [x8, x22, lsl #3]
    ldr d12, [x28, #TC.speed_scale]
    fmul d0, d0, d12
    ldr d12, [x24, #slowest]
    fmaxnm d0, d0, d12
    ldr d12, [x8, x22, lsl #3]
    fminnm d0, d0, d12
    ldr w12, [x28, #TC.layer]
    cbnz w12, Lemit_path_fast
    ldr d12, [x25, #first_speed]
    fminnm d0, d0, d12
Lemit_path_fast:
    ldr d12, [x24, #sixty]
    fmul d0, d0, d12
    area x8, UMC
    ldr d2, [x8]
    ldr w12, [x28, #TC.save + 40]
    cbz w12, Lemit_path_limit
    mov w1, w20
Lemit_path_widest:
    sub w1, w1, #1
    ldr d12, [x8, x1, lsl #3]
    fmaxnm d2, d2, d12
    cbnz w1, Lemit_path_widest
Lemit_path_limit:
    ldr d4, [x25, #flow_limit]
    fdiv d4, d4, d2
    frintm d4, d4
    fminnm d0, d0, d4
    fcvtns w0, d0
    scvtf d0, w0
    fadd v2.2d, v22.2d, v20.2d
    fadd v3.2d, v23.2d, v21.2d
    mov v4.16b, v3.16b
    fadd v2.2d, v2.2d, v4.2d
    faddp v2.2d, v2.2d, v2.2d
    ldr d12, [x24, #sixty]
    fmul d2, d2, d12
    ldr d12, [x24, #thousand]
    fdiv d2, d2, d12
    fdiv d2, d2, d0
    ldr d12, [x28, #TC.seconds]
    fadd d2, d2, d12
    str d2, [x28, #TC.seconds]
    str x4, [sp, #-16]!
    invoke put_uint
    ldr x4, [sp], #16
    mov w13, #10
    strb w13, [x5], #1
    mov w8, #0
    str x27, [sp, #-16]!
    adrp x19, Ldec_tbl@PAGE
    add x19, x19, Ldec_tbl@PAGEOFF
    add x6, x19, #4096
    add x7, x19, #8192
    add x21, x19, #12288
    movz w22, #0xb589, lsl #0
    movk w22, #0x14f8, lsl #16
    movz w27, #0x86a0, lsl #0
    movk w27, #0x0001, lsl #16
    movz w14, #0x3147, lsl #0
    movk w14, #0x5820, lsl #16
    movz x15, #0x5920, lsl #32
    movz x17, #0x4520, lsl #32
    ldr w12, [x28, #TC.save + 40]
    cbnz w12, Lemit_path_line_var
    movz w1, #0x4dd3, lsl #0
    movk w1, #0x1062, lsl #16
    mov w3, #1000
    ldr w9, [x4], #4
    ldr w10, [x11], #4
Lemit_path_line_const:
    ldr w0, [x4, x8, lsl #2]
    ldr w2, [x11, x8, lsl #2]
    cmp w0, w9
    ccmp w2, w10, #0, eq
    b.eq Lemit_path_lc_next
    mov w9, w0
    mov w10, w2
    ldr w16, [x23, x8, lsl #2]
    umull x12, w0, w1
    umull x13, w2, w1
    lsr x12, x12, #38
    lsr x13, x13, #38
    msub w0, w12, w3, w0
    msub w2, w13, w3, w2
    ldr w12, [x19, x12, lsl #2]
    ldr w0, [x6, x0, lsl #2]
    orr x0, x0, x15
    orr x12, x14, x12, lsl #32
    str x12, [x5]
    add x5, x5, x12, lsr #56
    str x0, [x5, #4]
    ldr w13, [x19, x13, lsl #2]
    ldr w2, [x6, x2, lsl #2]
    orr x2, x2, x17
    str w13, [x5, #10]
    add x5, x5, x13, lsr #24
    str x2, [x5, #10]
    cmp w16, w27
    b.hs Lemit_path_lc_big_e
    umull x13, w16, w1
    lsr x13, x13, #38
    msub w0, w13, w3, w16
    ldr w13, [x21, x13, lsl #2]
    ldr w0, [x7, x0, lsl #2]
    orr x13, x13, x0, lsl #32
    str x13, [x5, #16]
    add x5, x5, #24
Lemit_path_lc_next:
    add w8, w8, #1
    cmp w8, w20
    b.lo Lemit_path_line_const
    ldr x27, [sp], #16
    ldr x20, [sp], #16
    ldr x19, [sp], #16
    ret
Lemit_path_lc_big_e:
    add x5, x5, #16
    umull x12, w16, w22
    lsr x12, x12, #45
    msub w0, w12, w27, w16
    ldr w12, [x19, x12, lsl #2]
    umull x13, w0, w1
    lsr x13, x13, #38
    msub w0, w13, w3, w0
    str w12, [x5]
    add x5, x5, x12, lsr #24
    ldr w13, [x21, x13, lsl #2]
    lsr w13, w13, #8
    ldr w0, [x7, x0, lsl #2]
    orr x13, x13, x0, lsl #24
    str x13, [x5]
    add x5, x5, #7
    b Lemit_path_lc_next
Lemit_path_line_var:
    add x16, x4, x8, lsl #2
    ldr w0, [x16, #4]
    add x16, x11, x8, lsl #2
    ldr w2, [x16, #4]
    ldr w13, [x4, x8, lsl #2]
    cmp w0, w13
    b.ne Lemit_path_tag_width
    ldr w13, [x11, x8, lsl #2]
    cmp w2, w13
    b.eq Lemit_path_line_next
    b Lemit_path_tag_width
Lemit_path_tagged:
    movz w1, #0x4dd3, lsl #0
    movk w1, #0x1062, lsl #16
    mov w3, #1000
    ldr w16, [x23, x8, lsl #2]
    umull x12, w0, w1
    umull x13, w2, w1
    lsr x12, x12, #38
    lsr x13, x13, #38
    msub w0, w12, w3, w0
    msub w2, w13, w3, w2
    ldr w12, [x19, x12, lsl #2]
    ldr w0, [x6, x0, lsl #2]
    orr x0, x0, x15
    orr x12, x14, x12, lsl #32
    str x12, [x5]
    add x5, x5, x12, lsr #56
    str x0, [x5, #4]
    ldr w13, [x19, x13, lsl #2]
    ldr w2, [x6, x2, lsl #2]
    orr x2, x2, x17
    str w13, [x5, #10]
    add x5, x5, x13, lsr #24
    str x2, [x5, #10]
    cmp w16, w27
    b.hs Lemit_path_lv_big_e
    umull x13, w16, w1
    lsr x13, x13, #38
    msub w0, w13, w3, w16
    ldr w13, [x21, x13, lsl #2]
    ldr w0, [x7, x0, lsl #2]
    orr x13, x13, x0, lsl #32
    str x13, [x5, #16]
    add x5, x5, #24
Lemit_path_line_next:
    add w8, w8, #1
    cmp w8, w20
    b.lo Lemit_path_line_var
    ldr x27, [sp], #16
    ldr x20, [sp], #16
    ldr x19, [sp], #16
    ret
Lemit_path_lv_big_e:
    add x5, x5, #16
    umull x12, w16, w22
    lsr x12, x12, #45
    msub w0, w12, w27, w16
    ldr w12, [x19, x12, lsl #2]
    umull x13, w0, w1
    lsr x13, x13, #38
    msub w0, w13, w3, w0
    str w12, [x5]
    add x5, x5, x12, lsr #24
    ldr w13, [x21, x13, lsl #2]
    lsr w13, w13, #8
    ldr w0, [x7, x0, lsl #2]
    orr x13, x13, x0, lsl #24
    str x13, [x5]
    add x5, x5, #7
    b Lemit_path_line_next
Lemit_path_tag_width:
    area x1, UMC
    ldr d0, [x1, x8, lsl #3]
    fdiv d0, d0, d26
    fadd d0, d0, d28
    ldr d12, [x24, #thousand]
    fmul d0, d0, d12
    fcvtns w1, d0
    mov w9, w1
    ldr w13, [x28, #TC.last_width]
    sub w9, w9, w13
    add w9, w9, #10
    cmp w9, #20
    b.ls Lemit_path_tagged
    str w1, [x28, #TC.last_width]
    str x0, [sp, #-16]!
    str x2, [sp, #-16]!
    str x4, [sp, #-16]!
    str x8, [sp, #-16]!
    str x1, [sp, #-16]!
    add x16, x24, #text_width
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #7
    ldr x0, [sp], #16
    invoke put_fixed
    mov w13, #10
    strb w13, [x5]
    add x5, x5, #1
    ldr x8, [sp], #16
    ldr x4, [sp], #16
    ldr x2, [sp], #16
    ldr x0, [sp], #16
    b Lemit_path_tagged

travel:
    str x4, [sp, #-16]!
    str x11, [sp, #-16]!
    str w0, [x28, #TC.save + 24]
    str w2, [x28, #TC.save + 28]
    ldr w12, [x28, #TC.save]
    cbz w12, Ltravel_again
    ldr x1, [x28, #TC.save + 24]
    str x1, [x28, #TC.first_xy]
    b Ltravel_move
Ltravel_again:
    mov w1, w0
    ldr w13, [x28, #TC.save + 32]
    sub w1, w1, w13
    sxtw x1, w1
    mul x1, x1, x1
    mov w8, w2
    ldr w13, [x28, #TC.save + 36]
    sub w8, w8, w13
    sxtw x8, w8
    mul x8, x8, x8
    adds x1, x1, x8
    b.eq Ltravel_stay
    scvtf d0, x1
    fsqrt d0, d0
    ldr d2, [x25, #cost_travel]
    ldr d29, [x28, #TC.seconds]
    fmadd d0, d2, d0, d29
    str d0, [x28, #TC.seconds]
    add x16, x24, #retract_least2
    ldr x13, [x16]
    cmp x1, x13
    b.lo Ltravel_move
    ldr d29, [x25, #cost_retract]
    fadd d0, d0, d29
    str d0, [x28, #TC.seconds]
    invoke do_retract
    ldr w12, [x25, #hop_um]
    cbz w12, Ltravel_no_hop
    ldr w0, [x28, #TC.layer_z]
    ldr w13, [x25, #hop_um]
    add w0, w0, w13
    invoke lift
Ltravel_no_hop:
    ldr w0, [x28, #TC.save + 24]
    ldr w2, [x28, #TC.save + 28]
    mov w13, #1
    str w13, [x28, #TC.save]
Ltravel_move:
    fmov s0, w0
    ins v0.s[1], w2
    invoke decimal
    fmov x0, d0
    umov x2, v0.d[1]
    movz w13, #0x3047, lsl #0
    movk w13, #0x5820, lsl #16
    str w13, [x5]
    add x5, x5, #4
    mov w1, #7
    uxtb w12, w0
    cmp w12, #48
    b.ne Lloc368_write
    lsr x0, x0, #8
    sub w1, w1, #1
    uxtb w12, w0
    cmp w12, #48
    b.ne Lloc368_write
    lsr x0, x0, #8
    sub w1, w1, #1
Lloc368_write:
    str x0, [x5]
    add x5, x5, x1
    mov w13, #22816
    strh w13, [x5]
    add x5, x5, #2
    mov w1, #7
    uxtb w12, w2
    cmp w12, #48
    b.ne Lloc369_write
    lsr x2, x2, #8
    sub w1, w1, #1
    uxtb w12, w2
    cmp w12, #48
    b.ne Lloc369_write
    lsr x2, x2, #8
    sub w1, w1, #1
Lloc369_write:
    str x2, [x5]
    add x5, x5, x1
    add x16, x24, #text_speed
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #2
    ldr w0, [x25, #travel_f]
    invoke put_uint
    invoke put_nl
    ldr w12, [x28, #TC.save]
    cbz w12, Ltravel_stay
    str wzr, [x28, #TC.save]
    ldr w12, [x25, #hop_um]
    cbz w12, Ltravel_prime
    ldr w0, [x28, #TC.layer_z]
    invoke lift
Ltravel_prime:
    invoke do_prime
Ltravel_stay:
    ldr x11, [sp], #16
    ldr x4, [sp], #16
    ldr w0, [x4, x20, lsl #2]
    str w0, [x28, #TC.save + 32]
    ldr w0, [x11, x20, lsl #2]
    str w0, [x28, #TC.save + 36]
    ret

write_header:
    str x30, [sp, #-16]!
    add x5, x25, #header
    add x4, x24, #text_head
    mov w1, #74
    bl copy_bytes
    ldr w0, [x25, #nlayers]
    ldr w13, [x25, #low_layer]
    add w0, w0, w13
    bl put_uint
    add x16, x24, #text_start
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #12
    ldr d29, [x25, #bed_temp]
    fcvtns w0, d29
    bl put_uint
    add x16, x24, #text_nozzle
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #7
    ldr d29, [x25, #hotend]
    fcvtns w0, d29
    bl put_uint
    add x16, x24, #text_home
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #11
    ldr d29, [x25, #bed_temp]
    fcvtns w0, d29
    bl put_uint
    add x16, x24, #text_wait
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #7
    ldr d29, [x25, #hotend]
    fcvtns w0, d29
    bl put_uint
    add x16, x24, #text_mode
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #20
    add x4, x25, #header
    mov x2, x5
    sub x2, x2, x4
    ldr x30, [sp], #16
    b write_out

write_footer:
    str x30, [sp, #-16]!
    address x5, x28, FOOTER
    add x16, x24, #text_stop
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #13
    bl do_retract
    ldr w0, [x25, #nlayers]
    sub w0, w0, #1
    ldr w13, [x25, #height_um]
    mul w0, w0, w13
    ldr w13, [x25, #first_um]
    add w0, w0, w13
    mov w13, #5000
    add w0, w0, w13
    ldr w2, [x25, #z_limit]
    cmp w0, w2
    csel w0, w2, w0, hi
    scvtf d12, w0
    ldr d29, [x24, #thousand]
    fdiv d12, d12, d29
    ldr d29, [x24, #twelve]
    fdiv d12, d12, d29
    ldr d0, [x25, #retract]
    ldr d29, [x25, #retract_speed]
    fdiv d0, d0, d29
    fadd d12, d12, d0
    bl lift
    add x16, x24, #text_end
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    ldp q0, q1, [x16, #32]
    stp q0, q1, [x5, #32]
    add x5, x5, #53
    movi v0.2d, #0
    movi v1.2d, #0
    movi v10.2d, #0
    movi v11.2d, #0
    ldr w1, [x25, #nlayers]
    ldr x4, [x25, #layer_filament]
    ldr x19, [x25, #layers]
Lwrite_footer_sum:
    ldr d29, [x4]
    fadd d0, d0, d29
    ldr x12, [x19, #LAYER.time]
    cbz x12, Lwrite_footer_next
    ldr d4, [x19, #LAYER.start]
    sub v4.4s, v4.4s, v10.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    fmul v4.2d, v4.2d, v4.2d
    faddp v4.2d, v4.2d, v4.2d
    fsqrt d4, d4
    ldr d29, [x25, #cost_travel]
    fmadd d12, d4, d29, d12
    ldr d29, [x19, #LAYER.time]
    fadd d12, d12, d29
    ldr d10, [x19, #LAYER.end]
Lwrite_footer_next:
    add x19, x19, #LAYER_size
    add x4, x4, #8
    subs w1, w1, #1
    b.ne Lwrite_footer_sum
    movi v2.2d, #0
    movi v3.2d, #0
    fcmp d0, d2
    b.gt Lwrite_footer_printed
    address x4, x25, loc388_message
    b die
Lwrite_footer_printed:
    ldr d29, [x24, #per_hundred]
    fmul d0, d0, d29
    ldr d29, [x24, #grams]
    fmul d10, d0, d29
    fcvtns x0, d0
    bl put_fixed
    add x16, x24, #text_grams
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #23
    fcvtns x0, d10
    bl put_fixed
    add x16, x24, #text_time
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #29
    fcvtns x0, d12
    bl put_uint
    add x16, x24, #text_seconds
    ldp q0, q1, [x16]
    stp q0, q1, [x5]
    add x5, x5, #1
    add x4, x24, #set_height
    mov w1, #18
    bl copy_bytes
    ldr d0, [x25, #arg_height]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    add x4, x24, #set_first
    mov w1, #32
    bl copy_bytes
    ldr d0, [x25, #arg_first]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    add x4, x24, #set_walls
    mov w1, #16
    bl copy_bytes
    ldr d0, [x25, #arg_walls]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    add x4, x24, #set_top
    mov w1, #22
    bl copy_bytes
    ldr d0, [x25, #arg_top]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    add x4, x24, #set_bottom
    mov w1, #25
    bl copy_bytes
    ldr d0, [x25, #arg_bottom]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    add x4, x24, #set_pattern
    mov w1, #27
    bl copy_bytes
    address x4, x24, pattern_names
    ldr w1, [x25, #pattern]
Lwrite_footer_pattern:
    cbz w1, Lwrite_footer_name
Lwrite_footer_skip:
    ldrb w0, [x4], #1
    uxtb w12, w0
    cbnz w12, Lwrite_footer_skip
    sub w1, w1, #1
    b Lwrite_footer_pattern
Lwrite_footer_name:
    ldrb w0, [x4], #1
    uxtb w12, w0
    cbz w12, Lwrite_footer_named
    strb w0, [x5], #1
    b Lwrite_footer_name
Lwrite_footer_named:
    add x4, x24, #set_infill
    mov w1, #27
    bl copy_bytes
    ldr d0, [x25, #arg_infill]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    add x4, x24, #set_area
    mov w1, #25
    bl copy_bytes
    ldr d0, [x25, #bed_x]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    movz w13, #0x3078, lsl #0
    movk w13, #0x2c, lsl #16
    str w13, [x5]
    add x5, x5, #3
    ldr d0, [x25, #bed_x]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    mov w13, #120
    strb w13, [x5]
    add x5, x5, #1
    ldr d0, [x25, #bed_y]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    movz w13, #0x302c, lsl #0
    movk w13, #0x78, lsl #16
    str w13, [x5]
    add x5, x5, #3
    ldr d0, [x25, #bed_y]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    add x4, x24, #set_z
    mov w1, #22
    bl copy_bytes
    ldr d0, [x25, #bed_z]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    add x4, x24, #set_rest
    mov w1, #74
    bl copy_bytes
    address x4, x24, set_hotend
    mov w1, #23
    bl copy_bytes
    ldr d0, [x25, #hotend]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    address x4, x24, set_bed
    mov w1, #21
    bl copy_bytes
    ldr d0, [x25, #bed_temp]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    address x4, x24, set_retract
    mov w1, #23
    bl copy_bytes
    ldr d0, [x25, #retract]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    address x4, x24, set_retract_speed
    mov w1, #22
    bl copy_bytes
    ldr d0, [x25, #retract_speed]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    address x4, x24, set_hop
    mov w1, #11
    bl copy_bytes
    ldr d0, [x25, #hop]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    address x4, x24, set_width
    mov w1, #16
    bl copy_bytes
    ldr d0, [x25, #width_inner]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    bl put_fixed
    address x4, x24, set_end
    mov w1, #56
    bl copy_bytes
    address x4, x28, FOOTER
    mov x2, x5
    sub x2, x2, x4
    ldr x30, [sp], #16
    b write_out
