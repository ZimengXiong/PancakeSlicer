winding:
    str x19, [sp, #-16]!
    str x20, [sp, #-16]!
    str x21, [sp, #-16]!
    area x8, RAW_X
    area x9, RAW_Y
    address x10, x28, RAW_BLOCKS
    asr w1, w22, #1
    fmov s28, w1
    dup v28.4s, v28.s[0]
    mov v29.16b, v28.16b
    asr w20, w23, #1
    fmov s30, w20
    dup v30.4s, v30.s[0]
    mov v31.16b, v30.16b
    mov w2, #0
    mov w1, #0
Lwinding_scan:
    add x16, x10, x1, lsl #2
    address x16, x16, BSTRIDE*1
    ldp q0, q1, [x16]
    add x16, x10, x1, lsl #2
    address x16, x16, BSTRIDE*3
    ldp q2, q3, [x16]
    cmgt v0.4s, v0.4s, v30.4s
    cmgt v1.4s, v1.4s, v31.4s
    cmgt v2.4s, v2.4s, v30.4s
    cmgt v3.4s, v3.4s, v31.4s
    add x16, x10, x1, lsl #2
    address x16, x16, BSTRIDE*2
    ldp q22, q23, [x16]
    cmgt v4.4s, v28.4s, v22.4s
    cmgt v5.4s, v29.4s, v23.4s
    orr v0.16b, v0.16b, v4.16b
    orr v1.16b, v1.16b, v5.16b
    bic v0.16b, v2.16b, v0.16b
    bic v1.16b, v3.16b, v1.16b
    xtn v22.4h, v0.4s
    xtn2 v22.8h, v1.4s
    xtn v22.8b, v22.8h
    fmov x12, d22
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x4, x12, #56
    cbz w4, Lwinding_scan_next
Lwinding_block:
    rbit w5, w4
    clz w5, w5
    sub w12, w4, #1
    and w4, w4, w12
    add w5, w5, w1
    ldr w19, [x10, x5, lsl #2]
    add w19, w19, w19
    cmp w19, w22
    b.le Lwinding_straddle
    add x16, x10, x5, lsl #2
    address x16, x16, BSTRIDE*5
    ldr w13, [x16]
    cmp w20, w13
    cset w19, lt
    uxtb w19, w19
    add w2, w2, w19
    add x16, x10, x5, lsl #2
    address x16, x16, BSTRIDE*4
    ldr w13, [x16]
    cmp w20, w13
    cset w19, lt
    sub w2, w2, w19
    b Lwinding_block_next
Lwinding_straddle:
    add x16, x10, x5, lsl #2
    address x16, x16, BSTRIDE*6
    ldr w11, [x16]
    lsl w5, w5, #4
    mov w19, w0
    sub w19, w19, w5
    cmp w19, #16
    b.hs Lwinding_half
    mov w14, #1
    lsl w14, w14, w19
    bic w11, w11, w14
Lwinding_half:
    add x16, x9, x5, lsl #2
    ldp q0, q1, [x16]
    add x16, x9, x5, lsl #2
    add x16, x16, #4
    ldp q2, q3, [x16]
    cmgt v0.4s, v0.4s, v30.4s
    cmgt v1.4s, v1.4s, v31.4s
    cmgt v2.4s, v2.4s, v30.4s
    cmgt v3.4s, v3.4s, v31.4s
    eor v0.16b, v0.16b, v2.16b
    eor v1.16b, v1.16b, v3.16b
    xtn v22.4h, v0.4s
    xtn2 v22.8h, v1.4s
    xtn v22.8b, v22.8h
    fmov x12, d22
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x21, x12, #56
    and w21, w21, w11
    cbz w21, Lwinding_next
Lwinding_edge:
    rbit w19, w21
    clz w19, w19
    sub w12, w21, #1
    and w21, w21, w12
    add w19, w19, w5
    ldr s0, [x8, x19, lsl #2]
    add x16, x9, x19, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    add w19, w19, #1
    ldr s2, [x8, x19, lsl #2]
    add x16, x9, x19, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fsub v2.2d, v2.2d, v0.2d
    fmov s4, w22
    ins v4.s[1], w23
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    fadd v0.2d, v0.2d, v0.2d
    fsub v4.2d, v4.2d, v0.2d
    ext v4.16b, v4.16b, v4.16b, #8
    fmul v2.2d, v2.2d, v4.2d
    dup v22.2d, v2.d[1]
    fsub d2, d2, d22
    dup v2.2d, v2.d[0]
    movi v4.2d, #0
    movi v5.2d, #0
    fcmp d2, d4
    b.gt Lwinding_up
    b.eq Lwinding_edge_next
    ldr w13, [x9, x19, lsl #2]
    cmp w20, w13
    b.lt Lwinding_edge_next
    sub w2, w2, #1
    b Lwinding_edge_next
Lwinding_up:
    ldr w13, [x9, x19, lsl #2]
    cmp w20, w13
    b.ge Lwinding_edge_next
    add w2, w2, #1
Lwinding_edge_next:
    cbnz w21, Lwinding_edge
Lwinding_next:
    add w5, w5, #8
    lsr w11, w11, #8
    cbnz w11, Lwinding_half
Lwinding_block_next:
    cbnz w4, Lwinding_block
Lwinding_scan_next:
    add w1, w1, #8
    ldr w13, [x28, #TC.nblocks]
    cmp w1, w13
    b.lo Lwinding_scan
    ldr x21, [sp], #16
    ldr x20, [sp], #16
    ldr x19, [sp], #16
    add x16, x9, x0, lsl #2
    ldr w1, [x16, #4]
    ldr w13, [x9, x0, lsl #2]
    cmp w1, w13
    b.gt Lwinding_left
    b.lt Lwinding_right
    add x16, x8, x0, lsl #2
    ldr w1, [x16, #4]
    ldr w13, [x8, x0, lsl #2]
    cmp w1, w13
    b.ge Lwinding_right
Lwinding_left:
    add w2, w2, #1
Lwinding_right:
    mov w0, w2
    ret

add_event:
    area x5, EV_T
    area x8, EV_NEXT
    area x4, HEAD
    add x4, x4, x0, lsl #2
Ladd_event_walk:
    ldr w1, [x4]
    cbz w1, Ladd_event_insert
    ldr d29, [x5, x1, lsl #3]
    fcmp d28, d29
    b.lt Ladd_event_insert
    add x4, x8, x1, lsl #2
    b Ladd_event_walk
Ladd_event_insert:
    str w1, [x8, x2, lsl #2]
    str w2, [x4]
    str d28, [x5, x2, lsl #3]
    ret

find_crossings:
    area x8, RAW_X
    area x9, RAW_Y
    address x19, x28, RAW_BLOCKS
    ldr w10, [x28, #TC.nblocks]
    mov w13, #1
    str w13, [x28, #TC.nev]
    mov w20, #0
Lfind_crossings_outer:
    add x16, x19, x20, lsl #2
    address x16, x16, BSTRIDE*6
    ldr w12, [x16]
    cbz w12, Lfind_crossings_outer_next
    lsl w4, w20, #4
    mov w11, w20
    mov w13, #-8
    and w11, w11, w13
    mov w1, w20
    mov w13, #7
    and w1, w1, w13
    mov w2, #255
    lsl w2, w2, w1
Lfind_crossings_others:
    add x16, x19, x20, lsl #2
    ld1r {v24.4s}, [x16]
    mov v25.16b, v24.16b
    add x16, x19, x20, lsl #2
    address x16, x16, BSTRIDE*1
    ld1r {v26.4s}, [x16]
    mov v27.16b, v26.16b
    add x16, x19, x20, lsl #2
    address x16, x16, BSTRIDE*2
    ld1r {v28.4s}, [x16]
    mov v29.16b, v28.16b
    add x16, x19, x20, lsl #2
    address x16, x16, BSTRIDE*3
    ld1r {v30.4s}, [x16]
    mov v31.16b, v30.16b
    add x16, x19, x11, lsl #2
    ldp q0, q1, [x16]
    add x16, x19, x11, lsl #2
    address x16, x16, BSTRIDE*1
    ldp q2, q3, [x16]
    cmgt v0.4s, v0.4s, v28.4s
    cmgt v1.4s, v1.4s, v29.4s
    cmgt v2.4s, v2.4s, v30.4s
    cmgt v3.4s, v3.4s, v31.4s
    add x16, x19, x11, lsl #2
    address x16, x16, BSTRIDE*2
    ldp q12, q13, [x16]
    cmgt v4.4s, v24.4s, v12.4s
    cmgt v5.4s, v25.4s, v13.4s
    add x16, x19, x11, lsl #2
    address x16, x16, BSTRIDE*3
    ldp q12, q13, [x16]
    cmgt v6.4s, v26.4s, v12.4s
    cmgt v7.4s, v27.4s, v13.4s
    orr v0.16b, v0.16b, v2.16b
    orr v1.16b, v1.16b, v3.16b
    orr v4.16b, v4.16b, v6.16b
    orr v5.16b, v5.16b, v7.16b
    orr v0.16b, v0.16b, v4.16b
    orr v1.16b, v1.16b, v5.16b
    xtn v12.4h, v0.4s
    xtn2 v12.8h, v1.4s
    xtn v12.8b, v12.8h
    fmov x12, d12
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x21, x12, #56
    mov w13, #255
    eor w21, w21, w13
    and w21, w21, w2
    cbz w21, Lfind_crossings_others_next
Lfind_crossings_pair:
    rbit w5, w21
    clz w5, w5
    sub w12, w21, #1
    and w21, w21, w12
    add w5, w5, w11
    add x16, x19, x5, lsl #2
    ld1r {v16.4s}, [x16]
    mov v17.16b, v16.16b
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*1
    ld1r {v18.4s}, [x16]
    mov v19.16b, v18.16b
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*2
    ld1r {v20.4s}, [x16]
    mov v21.16b, v20.16b
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*3
    ld1r {v22.4s}, [x16]
    mov v23.16b, v22.16b
    add x16, x8, x4, lsl #2
    ldp q0, q1, [x16]
    add x16, x8, x4, lsl #2
    add x16, x16, #4
    ldp q2, q3, [x16]
    add x16, x9, x4, lsl #2
    ldp q4, q5, [x16]
    add x16, x9, x4, lsl #2
    add x16, x16, #4
    ldp q6, q7, [x16]
    smin v8.4s, v0.4s, v2.4s
    smin v9.4s, v1.4s, v3.4s
    smax v10.4s, v0.4s, v2.4s
    smax v11.4s, v1.4s, v3.4s
    smin v12.4s, v4.4s, v6.4s
    smin v13.4s, v5.4s, v7.4s
    smax v14.4s, v4.4s, v6.4s
    smax v15.4s, v5.4s, v7.4s
    cmgt v8.4s, v8.4s, v20.4s
    cmgt v9.4s, v9.4s, v21.4s
    cmgt v10.4s, v16.4s, v10.4s
    cmgt v11.4s, v17.4s, v11.4s
    cmgt v12.4s, v12.4s, v22.4s
    cmgt v13.4s, v13.4s, v23.4s
    cmgt v14.4s, v18.4s, v14.4s
    cmgt v15.4s, v19.4s, v15.4s
    orr v8.16b, v8.16b, v10.16b
    orr v9.16b, v9.16b, v11.16b
    orr v12.16b, v12.16b, v14.16b
    orr v13.16b, v13.16b, v15.16b
    orr v8.16b, v8.16b, v12.16b
    orr v9.16b, v9.16b, v13.16b
    xtn v0.4h, v8.4s
    xtn2 v0.8h, v9.4s
    xtn v0.8b, v0.8h
    fmov x12, d0
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x22, x12, #56
    mov w13, #255
    eor w22, w22, w13
    add x4, x4, #8
    add x16, x8, x4, lsl #2
    ldp q0, q1, [x16]
    add x16, x8, x4, lsl #2
    add x16, x16, #4
    ldp q2, q3, [x16]
    add x16, x9, x4, lsl #2
    ldp q4, q5, [x16]
    add x16, x9, x4, lsl #2
    add x16, x16, #4
    ldp q6, q7, [x16]
    smin v8.4s, v0.4s, v2.4s
    smin v9.4s, v1.4s, v3.4s
    smax v10.4s, v0.4s, v2.4s
    smax v11.4s, v1.4s, v3.4s
    smin v12.4s, v4.4s, v6.4s
    smin v13.4s, v5.4s, v7.4s
    smax v14.4s, v4.4s, v6.4s
    smax v15.4s, v5.4s, v7.4s
    cmgt v8.4s, v8.4s, v20.4s
    cmgt v9.4s, v9.4s, v21.4s
    cmgt v10.4s, v16.4s, v10.4s
    cmgt v11.4s, v17.4s, v11.4s
    cmgt v12.4s, v12.4s, v22.4s
    cmgt v13.4s, v13.4s, v23.4s
    cmgt v14.4s, v18.4s, v14.4s
    cmgt v15.4s, v19.4s, v15.4s
    orr v8.16b, v8.16b, v10.16b
    orr v9.16b, v9.16b, v11.16b
    orr v12.16b, v12.16b, v14.16b
    orr v13.16b, v13.16b, v15.16b
    orr v8.16b, v8.16b, v12.16b
    orr v9.16b, v9.16b, v13.16b
    xtn v0.4h, v8.4s
    xtn2 v0.8h, v9.4s
    xtn v0.8b, v0.8h
    fmov x12, d0
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x1, x12, #56
    mov w13, #255
    eor w1, w1, w13
    sub x4, x4, #8
    lsl w1, w1, #8
    orr w22, w22, w1
    add x16, x19, x20, lsl #2
    address x16, x16, BSTRIDE*6
    ldr w13, [x16]
    and w22, w22, w13
    cbz w22, Lfind_crossings_pair_next
    lsl w23, w5, #4
Lfind_crossings_edge:
    rbit w1, w22
    clz w1, w1
    sub w12, w22, #1
    and w22, w22, w12
    add w0, w4, w1
    add x16, x8, x0, lsl #2
    ld1r {v0.4s}, [x16]
    mov v1.16b, v0.16b
    add x16, x8, x0, lsl #2
    add x16, x16, #4
    ld1r {v2.4s}, [x16]
    mov v3.16b, v2.16b
    add x16, x9, x0, lsl #2
    ld1r {v4.4s}, [x16]
    mov v5.16b, v4.16b
    add x16, x9, x0, lsl #2
    add x16, x16, #4
    ld1r {v6.4s}, [x16]
    mov v7.16b, v6.16b
    smin v16.4s, v0.4s, v2.4s
    smin v17.4s, v1.4s, v3.4s
    smax v20.4s, v0.4s, v2.4s
    smax v21.4s, v1.4s, v3.4s
    smin v18.4s, v4.4s, v6.4s
    smin v19.4s, v5.4s, v7.4s
    smax v22.4s, v4.4s, v6.4s
    smax v23.4s, v5.4s, v7.4s
    add x16, x8, x23, lsl #2
    ldp q0, q1, [x16]
    add x16, x8, x23, lsl #2
    add x16, x16, #4
    ldp q2, q3, [x16]
    add x16, x9, x23, lsl #2
    ldp q4, q5, [x16]
    add x16, x9, x23, lsl #2
    add x16, x16, #4
    ldp q6, q7, [x16]
    smin v8.4s, v0.4s, v2.4s
    smin v9.4s, v1.4s, v3.4s
    smax v10.4s, v0.4s, v2.4s
    smax v11.4s, v1.4s, v3.4s
    smin v12.4s, v4.4s, v6.4s
    smin v13.4s, v5.4s, v7.4s
    smax v14.4s, v4.4s, v6.4s
    smax v15.4s, v5.4s, v7.4s
    cmgt v8.4s, v8.4s, v20.4s
    cmgt v9.4s, v9.4s, v21.4s
    cmgt v10.4s, v16.4s, v10.4s
    cmgt v11.4s, v17.4s, v11.4s
    cmgt v12.4s, v12.4s, v22.4s
    cmgt v13.4s, v13.4s, v23.4s
    cmgt v14.4s, v18.4s, v14.4s
    cmgt v15.4s, v19.4s, v15.4s
    orr v8.16b, v8.16b, v10.16b
    orr v9.16b, v9.16b, v11.16b
    orr v12.16b, v12.16b, v14.16b
    orr v13.16b, v13.16b, v15.16b
    orr v8.16b, v8.16b, v12.16b
    orr v9.16b, v9.16b, v13.16b
    xtn v0.4h, v8.4s
    xtn2 v0.8h, v9.4s
    xtn v0.8b, v0.8h
    fmov x12, d0
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x2, x12, #56
    mov w13, #255
    eor w2, w2, w13
    add x23, x23, #8
    add x16, x8, x23, lsl #2
    ldp q0, q1, [x16]
    add x16, x8, x23, lsl #2
    add x16, x16, #4
    ldp q2, q3, [x16]
    add x16, x9, x23, lsl #2
    ldp q4, q5, [x16]
    add x16, x9, x23, lsl #2
    add x16, x16, #4
    ldp q6, q7, [x16]
    smin v8.4s, v0.4s, v2.4s
    smin v9.4s, v1.4s, v3.4s
    smax v10.4s, v0.4s, v2.4s
    smax v11.4s, v1.4s, v3.4s
    smin v12.4s, v4.4s, v6.4s
    smin v13.4s, v5.4s, v7.4s
    smax v14.4s, v4.4s, v6.4s
    smax v15.4s, v5.4s, v7.4s
    cmgt v8.4s, v8.4s, v20.4s
    cmgt v9.4s, v9.4s, v21.4s
    cmgt v10.4s, v16.4s, v10.4s
    cmgt v11.4s, v17.4s, v11.4s
    cmgt v12.4s, v12.4s, v22.4s
    cmgt v13.4s, v13.4s, v23.4s
    cmgt v14.4s, v18.4s, v14.4s
    cmgt v15.4s, v19.4s, v15.4s
    orr v8.16b, v8.16b, v10.16b
    orr v9.16b, v9.16b, v11.16b
    orr v12.16b, v12.16b, v14.16b
    orr v13.16b, v13.16b, v15.16b
    orr v8.16b, v8.16b, v12.16b
    orr v9.16b, v9.16b, v13.16b
    xtn v0.4h, v8.4s
    xtn2 v0.8h, v9.4s
    xtn v0.8b, v0.8h
    fmov x12, d0
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x1, x12, #56
    mov w13, #255
    eor w1, w1, w13
    sub x23, x23, #8
    lsl w1, w1, #8
    orr w2, w2, w1
    add x16, x19, x5, lsl #2
    address x16, x16, BSTRIDE*6
    ldr w13, [x16]
    and w2, w2, w13
    add w1, w0, #1
    subs w1, w1, w23
    b.mi Lfind_crossings_tested
    str x5, [sp, #-16]!
    mov w5, #-2
    lsl w5, w5, w1
    and w2, w2, w5
    ldr x5, [sp], #16
Lfind_crossings_tested:
    cbz w2, Lfind_crossings_next
    invoke test_edges
Lfind_crossings_next:
    cbnz w22, Lfind_crossings_edge
Lfind_crossings_pair_next:
    cbnz w21, Lfind_crossings_pair
Lfind_crossings_others_next:
    add w11, w11, #8
    mov w2, #255
    cmp w11, w10
    b.lo Lfind_crossings_others
Lfind_crossings_outer_next:
    add w20, w20, #1
    cmp w20, w10
    b.lo Lfind_crossings_outer
    ret

test_edges:
    str x19, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x10, [sp, #-16]!
    str x11, [sp, #-16]!
    str x21, [sp, #-16]!
    str x22, [sp, #-16]!
    mov w21, w0
    mov w11, w2
    ldr s0, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    add w0, w0, #1
    ldr s2, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fsub v4.2d, v2.2d, v0.2d
    movi v30.2d, #0
    movi v31.2d, #0
Ltest_edges_hit:
    rbit w22, w11
    clz w22, w22
    sub w12, w11, #1
    and w11, w11, w12
    add w22, w22, w23
    add w0, w22, #1
    ldr s6, [x8, x22, lsl #2]
    add x16, x9, x22, lsl #2
    ld1 {v6.s}[1], [x16]
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    ldr s8, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v8.s}[1], [x16]
    sxtl v8.2d, v8.2s
    scvtf v8.2d, v8.2d
    fsub v10.2d, v8.2d, v6.2d
    fsub v12.2d, v6.2d, v0.2d
    fsub v14.2d, v8.2d, v0.2d
    fsub v16.2d, v2.2d, v6.2d
    ext v18.16b, v12.16b, v12.16b, #8
    fmul v18.2d, v18.2d, v4.2d
    dup v29.2d, v18.d[1]
    fsub d18, d18, d29
    dup v18.2d, v18.d[0]
    ext v20.16b, v14.16b, v14.16b, #8
    fmul v20.2d, v20.2d, v4.2d
    dup v29.2d, v20.d[1]
    fsub d20, d20, d29
    dup v20.2d, v20.d[0]
    ext v22.16b, v10.16b, v10.16b, #8
    fmul v22.2d, v22.2d, v12.2d
    dup v29.2d, v22.d[1]
    fsub d22, d22, d29
    dup v22.2d, v22.d[0]
    ext v24.16b, v16.16b, v16.16b, #8
    fmul v24.2d, v24.2d, v10.2d
    dup v29.2d, v24.d[1]
    fsub d24, d24, d29
    dup v24.2d, v24.d[0]
    fcmgt v6.2d, v18.2d, v30.2d
    fcmgt v8.2d, v20.2d, v30.2d
    fcmgt v10.2d, v22.2d, v30.2d
    fcmgt v12.2d, v24.2d, v30.2d
    eor v6.16b, v6.16b, v8.16b
    eor v10.16b, v10.16b, v12.16b
    and v29.16b, v6.16b, v10.16b
    umaxv b29, v29.16b
    umov w12, v29.b[0]
    cbz w12, Ltest_edges_next
    fcmeq v6.2d, v14.2d, v30.2d
    not v6.16b, v6.16b
    umaxv b29, v6.16b
    umov w12, v29.b[0]
    cbz w12, Ltest_edges_next
    fsub d14, d22, d24
    fdiv d14, d22, d14
    fsub d16, d18, d20
    fdiv d16, d18, d16
    dup v6.2d, v14.d[0]
    mov v29.16b, v0.16b
    fmla v29.2d, v6.2d, v4.2d
    mov v6.16b, v29.16b
    fcvtns v6.2d, v6.2d
    xtn v6.2s, v6.2d
    ldr w0, [x28, #TC.nev]
    movz w13, #0xfffe, lsl #0
    movk w13, #0x7, lsl #16
    cmp w0, w13
    b.hs too_complex
    ldr w12, [x28, #TC.nev]
    add w12, w12, #1
    str w12, [x28, #TC.nev]
    add x16, x28, x0, lsl #2
    movz x17, #0x2840, lsl #0
    movk x17, #0xd7c, lsl #16
    add x16, x16, x17
    str s6, [x16]
    umov w12, v6.s[1]
    add x16, x28, x0, lsl #2
    movz x17, #0x3980, lsl #0
    movk x17, #0xd9c, lsl #16
    add x16, x16, x17
    str w12, [x16]
    add x16, x28, x0, lsl #2
    movz x17, #0x4ac0, lsl #0
    movk x17, #0xdbc, lsl #16
    add x16, x16, x17
    str wzr, [x16]
    lsl w2, w0, #1
    fmov w1, s12
    mov w13, #2
    and w1, w1, w13
    sub w1, w1, #1
    add x16, x28, x2, lsl #2
    movz x17, #0x1700, lsl #0
    movk x17, #0xd3c, lsl #16
    add x16, x16, x17
    str w1, [x16]
    fmov w1, s8
    mov w13, #2
    and w1, w1, w13
    sub w1, w1, #1
    add x16, x28, x2, lsl #2
    movz x17, #0x1704, lsl #0
    movk x17, #0xd3c, lsl #16
    add x16, x16, x17
    str w1, [x16]
    mov w0, w21
    mov v28.16b, v14.16b
    invoke add_event
    add w2, w2, #1
    mov w0, w22
    mov v28.16b, v16.16b
    invoke add_event
    area x8, RAW_X
Ltest_edges_next:
    cbnz w11, Ltest_edges_hit
    ldr x22, [sp], #16
    ldr x21, [sp], #16
    ldr x11, [sp], #16
    ldr x10, [sp], #16
    ldr x5, [sp], #16
    ldr x4, [sp], #16
    ldr x19, [sp], #16
    ret

loop_turns:
    str x19, [sp, #-16]!
    str x20, [sp, #-16]!
    area x8, RAW_SRC
    area x10, UX
    area x11, UY
    mov w0, w2
    add w1, w9, #1
    ldr w19, [x8, x0, lsl #2]
    movi v0.2d, #0
    movi v1.2d, #0
    mov v2.16b, v0.16b
    mov v4.16b, v0.16b
    ldr q18, [x24, #abs_mask]
Lloop_turns_edge:
    ldr w20, [x8, x0, lsl #2]
    cmp w20, w19
    b.eq Lloop_turns_next
    ldr d6, [x10, x19, lsl #3]
    ldr d8, [x11, x19, lsl #3]
    ldr d10, [x10, x20, lsl #3]
    ldr d12, [x11, x20, lsl #3]
    fmul d14, d6, d12
    fmsub d14, d8, d10, d14
    fmul d16, d6, d10
    fmadd d16, d8, d12, d16
    and v6.16b, v14.16b, v18.16b
    and v8.16b, v16.16b, v18.16b
    fadd d6, d6, d8
    fdiv d8, d14, d6
    movi v10.2d, #0
    movi v11.2d, #0
    fcmp d16, d10
    b.ge Lloop_turns_turned
    bic v12.16b, v8.16b, v18.16b
    ldr q29, [x24, #two_lo]
    orr v12.16b, v12.16b, v29.16b
    fsub d8, d12, d8
Lloop_turns_turned:
    fadd d0, d0, d8
    fminnm d2, d2, d0
    fmaxnm d4, d4, d0
    mov w19, w20
Lloop_turns_next:
    add w0, w0, #1
    cmp w0, w23
    csel w0, w22, w0, eq
    subs w1, w1, #1
    b.ne Lloop_turns_edge
    fsub d4, d4, d2
    ldr d6, [x24, #turn_limit]
    fcmp d4, d6
    ldr x20, [sp], #16
    ldr x19, [sp], #16
    ret

mark_range:
    cbz w1, Lmark_range_done
    ldr w12, [x28, #TC.dropped]
    add w12, w12, #1
    str w12, [x28, #TC.dropped]
    ldr w12, [x28, #TC.track]
    cbz w12, Lmark_range_done
    str x19, [sp, #-16]!
    movi v10.2d, #0
    movi v11.2d, #0
    add x16, x24, #far_away
    ldr s8, [x16]
    area x8, RAW_SRC
    area x9, FLAG
    area x10, DROP_LO
    area x11, DROP_HI
    movi v4.2d, #0
    movi v5.2d, #0
    movi v6.2d, #0
    movi v7.2d, #0
    fcmp d0, d6
    b.eq Lmark_range_edge
    invoke Lmark_range_project
    mov v4.16b, v0.16b
Lmark_range_edge:
    ldr w2, [x8, x0, lsl #2]
    add w19, w0, #1
    cmp w19, w23
    csel w19, w22, w19, eq
    ldr w13, [x8, x19, lsl #2]
    cmp w2, w13
    b.eq Lmark_range_next
    mov v6.16b, v8.16b
    cmp w1, #1
    b.ne Lmark_range_spread
    ldr d29, [x24, #one]
    fcmp d2, d29
    b.ge Lmark_range_spread
    mov v0.16b, v2.16b
    invoke Lmark_range_project
    mov v6.16b, v0.16b
Lmark_range_spread:
    ldrb w12, [x9, x2]
    cbnz w12, Lmark_range_wider
    mov w13, #1
    strb w13, [x9, x2]
    str s4, [x10, x2, lsl #2]
    str s6, [x11, x2, lsl #2]
    b Lmark_range_next
Lmark_range_wider:
    ldr s29, [x10, x2, lsl #2]
    fminnm s4, s4, s29
    ldr s29, [x11, x2, lsl #2]
    fmaxnm s6, s6, s29
    str s4, [x10, x2, lsl #2]
    str s6, [x11, x2, lsl #2]
Lmark_range_next:
    mov v4.16b, v10.16b
    mov w0, w19
    subs w1, w1, #1
    b.ne Lmark_range_edge
    ldr x19, [sp], #16
Lmark_range_done:
    ret
Lmark_range_project:
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    area x4, RAW_X
    area x5, RAW_Y
    ldr s12, [x4, x0, lsl #2]
    add x16, x5, x0, lsl #2
    ld1 {v12.s}[1], [x16]
    sxtl v12.2d, v12.2s
    scvtf v12.2d, v12.2d
    add w2, w0, #1
    ldr s14, [x4, x2, lsl #2]
    add x16, x5, x2, lsl #2
    ld1 {v14.s}[1], [x16]
    sxtl v14.2d, v14.2s
    scvtf v14.2d, v14.2d
    fsub v14.2d, v14.2d, v12.2d
    dup v16.2d, v0.d[0]
    fmla v12.2d, v14.2d, v16.2d
    ldr w2, [x8, x0, lsl #2]
    ldr x4, [x28, #TC.src]
    ldr x5, [x4, #SET.y]
    ldr x4, [x4]
    ldr s14, [x4, x2, lsl #2]
    add x16, x5, x2, lsl #2
    ld1 {v14.s}[1], [x16]
    sxtl v14.2d, v14.2s
    scvtf v14.2d, v14.2d
    fsub v12.2d, v12.2d, v14.2d
    area x4, UX
    ldr d14, [x4, x2, lsl #3]
    area x4, UY
    add x16, x4, x2, lsl #3
    ld1 {v14.d}[1], [x16]
    fmul v12.2d, v12.2d, v14.2d
    faddp v12.2d, v12.2d, v12.2d
    fcvt s0, d12
    ldr x5, [sp], #16
    ldr x4, [sp], #16
    ret

copy_range:
    area x8, RAW_X
    area x9, RAW_Y
    ldr x2, [x28, #TC.dst]
    ldr x10, [x2]
    ldr x11, [x2, #SET.y]
    cbz w1, Lcopy_range_done
Lcopy_range_part:
    mov w2, w23
    sub w2, w2, w0
    cmp w2, w1
    csel w2, w1, w2, hi
    sub w1, w1, w2
Lcopy_range_chunk:
    add x16, x8, x0, lsl #2
    ldp q0, q1, [x16]
    add x16, x9, x0, lsl #2
    ldp q2, q3, [x16]
    add x16, x10, x5, lsl #2
    stp q0, q1, [x16]
    add x16, x11, x5, lsl #2
    stp q2, q3, [x16]
    mov w4, #8
    cmp w2, w4
    csel w4, w2, w4, lo
    add w0, w0, w4
    add w5, w5, w4
    subs w2, w2, w4
    b.ne Lcopy_range_chunk
    mov w0, w22
    cbnz w1, Lcopy_range_part
Lcopy_range_done:
    ret

resolve:
    address x19, x28, RAW_BLOCKS
    add x4, x28, #TC.setRaw
    invoke make_blocks
    ldr w1, [x28, #TC.setRaw + SET.ns]
    add w1, w1, #15
    lsr w1, w1, #4
    area x5, HEAD
    movi v0.2d, #0
    movi v1.2d, #0
Lresolve_clear:
    stp q0, q1, [x5]
    stp q0, q1, [x5, #32]
    add x5, x5, #64
    subs w1, w1, #1
    b.ne Lresolve_clear
    ldr w12, [x28, #TC.track]
    cbz w12, Lresolve_cleared
    ldr x0, [x28, #TC.src]
    ldr w1, [x0, #SET.ns]
    add w1, w1, #63
    lsr w1, w1, #6
    area x5, FLAG
Lresolve_clear_flags:
    stp q0, q1, [x5]
    stp q0, q1, [x5, #32]
    add x5, x5, #64
    subs w1, w1, #1
    b.ne Lresolve_clear_flags
Lresolve_cleared:
    invoke find_crossings
    ldr x0, [x28, #TC.dst]
    str wzr, [x0, #SET.nc]
    mov w13, #16
    str w13, [x0, #SET.ns]
    mov w13, #1
    str w13, [x28, #TC.nchain]
    str wzr, [x28, #TC.errors]
    str wzr, [x28, #TC.dropped]
    str wzr, [x28, #TC.contour]
Lresolve_contour:
    ldr w0, [x28, #TC.contour]
    ldr w13, [x28, #TC.setRaw + SET.nc]
    cmp w0, w13
    b.hs Lresolve_trace
    ldr w12, [x28, #TC.contour]
    add w12, w12, #1
    str w12, [x28, #TC.contour]
    address x8, x28, RAW_CS
    address x9, x28, RAW_CN
    ldr w22, [x8, x0, lsl #2]
    ldr w23, [x9, x0, lsl #2]
    add w23, w23, w22
    str w22, [x28, #TC.lo]
    str w23, [x28, #TC.hi]
    area x8, HEAD
    area x9, EV_NEXT
    area x10, SEQ_EV
    area x11, SEQ_EDGE
    mov w20, #0
    mov w1, w22
Lresolve_scan:
    movi v0.2d, #0
    movi v1.2d, #0
    add x16, x8, x1, lsl #2
    ldp q28, q29, [x16]
    cmeq v2.4s, v0.4s, v28.4s
    cmeq v3.4s, v1.4s, v29.4s
    add x16, x8, x1, lsl #2
    ldp q28, q29, [x16, #32]
    cmeq v4.4s, v0.4s, v28.4s
    cmeq v5.4s, v1.4s, v29.4s
    xtn v29.4h, v2.4s
    xtn2 v29.8h, v3.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    xtn v29.4h, v4.4s
    xtn2 v29.8h, v5.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x2, x12, #56
    lsl w2, w2, #8
    orr w0, w0, w2
    mov w13, #65535
    eor w0, w0, w13
    cbz w0, Lresolve_scan_next
Lresolve_scan_edge:
    rbit w2, w0
    clz w2, w2
    sub w12, w0, #1
    and w0, w0, w12
    add w2, w2, w1
    ldr w4, [x8, x2, lsl #2]
Lresolve_scan_event:
    str w4, [x10, x20, lsl #2]
    str w2, [x11, x20, lsl #2]
    add w20, w20, #1
    ldr w4, [x9, x4, lsl #2]
    cbnz w4, Lresolve_scan_event
    cbnz w0, Lresolve_scan_edge
Lresolve_scan_next:
    add w1, w1, #16
    cmp w1, w23
    b.lo Lresolve_scan
    str w20, [x28, #TC.nseq]
    cbnz w20, Lresolve_cut
    invoke tallest_edge
    invoke middle_winding
    mov w20, w0
    cmp w0, #1
    b.eq Lresolve_whole
    cbnz w0, Lresolve_whole_drop
    ldr w12, [x28, #TC.normalizing]
    cbz w12, Lresolve_whole_drop
    ldr w12, [x28, #TC.dropped]
    add w12, w12, #1
    str w12, [x28, #TC.dropped]
Lresolve_whole:
    ldr w12, [x28, #TC.track]
    cbz w12, Lresolve_copy
    mov w0, w23
    sub w0, w0, w22
    cmp w0, #8
    b.hi Lresolve_copy
    area x8, RAW_X
    area x9, RAW_Y
    add x16, x24, #int_max
    ld1r {v0.4s}, [x16]
    add x16, x24, #int_min
    ld1r {v2.4s}, [x16]
    mov w0, w22
Lresolve_bounds:
    ldr s4, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v4.s}[1], [x16]
    smin v0.4s, v0.4s, v4.4s
    smax v2.4s, v2.4s, v4.4s
    add w0, w0, #1
    cmp w0, w23
    b.lo Lresolve_bounds
    sub v2.4s, v2.4s, v0.4s
    fmov w0, s2
    umov w2, v2.s[1]
    cmp w0, #50
    b.lo Lresolve_whole_drop
    cmp w2, #50
    b.lo Lresolve_whole_drop
Lresolve_copy:
    str x20, [sp, #-16]!
    ldr x0, [x28, #TC.dst]
    ldr w5, [x0, #SET.ns]
    mov w0, w22
    mov w1, w23
    sub w1, w1, w22
    str x5, [sp, #-16]!
    invoke copy_range
    mov w1, w5
    ldr x0, [sp], #16
    ldr x20, [sp], #16
    ldr x5, [x28, #TC.dst]
    cbnz w20, Lresolve_close
    ldr x8, [x5]
    ldr x9, [x5, #SET.y]
    mov w2, w0
    sub w4, w1, #1
Lresolve_reverse:
    ldr w20, [x8, x2, lsl #2]
    ldr w10, [x8, x4, lsl #2]
    str w10, [x8, x2, lsl #2]
    str w20, [x8, x4, lsl #2]
    ldr w20, [x9, x2, lsl #2]
    ldr w10, [x9, x4, lsl #2]
    str w10, [x9, x2, lsl #2]
    str w20, [x9, x4, lsl #2]
    add w2, w2, #1
    sub w4, w4, #1
    cmp w2, w4
    b.lo Lresolve_reverse
Lresolve_close:
    sub w1, w1, w0
    invoke close_contour
    b Lresolve_contour
Lresolve_whole_drop:
    movi v0.2d, #0
    movi v1.2d, #0
    ldr d2, [x24, #one]
    mov w0, w22
    mov w1, w23
    sub w1, w1, w22
    invoke mark_range
    b Lresolve_contour
Lresolve_cut:
    invoke start_winding
    mov w19, w0
    mov w21, w1
    mov w20, #0
Lresolve_chain:
    area x10, SEQ_EV
    area x11, SEQ_EDGE
    ldr w4, [x10, x21, lsl #2]
    area x8, EV_SIGN
    ldr w13, [x8, x4, lsl #2]
    add w19, w19, w13
    ldr w2, [x11, x21, lsl #2]
    add w1, w21, #1
    mov w0, #0
    ldr w13, [x28, #TC.nseq]
    cmp w1, w13
    csel w1, w0, w1, eq
    ldr w5, [x10, x1, lsl #2]
    ldr w9, [x11, x1, lsl #2]
    sub w9, w9, w2
    cbnz w1, Lresolve_ordered
    add w9, w9, w23
    sub w9, w9, w22
Lresolve_ordered:
    mov w21, w1
    add w0, w2, #1
    cmp w0, w23
    csel w0, w22, w0, eq
    cmp w19, #1
    b.ne Lresolve_drop
    ldr w1, [x28, #TC.nchain]
    ldr w12, [x28, #TC.nchain]
    add w12, w12, #1
    str w12, [x28, #TC.nchain]
    area x8, CH_START
    str w0, [x8, x1, lsl #2]
    area x8, CH_COUNT
    str w9, [x8, x1, lsl #2]
    lsr w4, w4, #1
    lsr w5, w5, #1
    area x8, 249336064
    str w4, [x8, x1, lsl #2]
    area x8, 253534784
    str w5, [x8, x1, lsl #2]
    area x8, CH_LO
    str w22, [x8, x1, lsl #2]
    area x8, CH_HI
    str w23, [x8, x1, lsl #2]
    area x8, NODE_OUT
    ldr w12, [x8, x4, lsl #2]
    cbz w12, Lresolve_single
    ldr w12, [x28, #TC.errors]
    add w12, w12, #1
    str w12, [x28, #TC.errors]
Lresolve_single:
    str w1, [x8, x4, lsl #2]
    b Lresolve_chain_next
Lresolve_drop:
    ldr w12, [x28, #TC.track]
    cbz w12, Lresolve_drop_mark
    mov w0, w4
    eor w0, w0, w5
    cmp w0, #1
    b.hi Lresolve_drop_mark
    cmp w9, #24
    b.hi Lresolve_drop_mark
    invoke loop_turns
    b.lo Lresolve_chain_next
Lresolve_drop_mark:
    area x8, EV_T
    ldr d0, [x8, x4, lsl #3]
    ldr d2, [x8, x5, lsl #3]
    mov w0, w2
    add w1, w9, #1
    invoke mark_range
Lresolve_chain_next:
    add w20, w20, #1
    ldr w13, [x28, #TC.nseq]
    cmp w20, w13
    b.lo Lresolve_chain
    b Lresolve_contour
Lresolve_trace:
    mov w19, #1
Lresolve_trace_chain:
    ldr w13, [x28, #TC.nchain]
    cmp w19, w13
    b.hs Lresolve_done
    area x8, CH_LO
    ldr w12, [x8, x19, lsl #2]
    cbz w12, Lresolve_trace_next
    ldr x0, [x28, #TC.dst]
    ldr w5, [x0, #SET.ns]
    str w5, [x28, #TC.save + 32]
    mov w20, w19
Lresolve_follow:
    movz w13, #0x1f, lsl #16
    cmp w5, w13
    b.hi too_complex
    area x8, 249336064
    ldr w4, [x8, x20, lsl #2]
    ldr x2, [x28, #TC.dst]
    ldr x10, [x2]
    ldr x11, [x2, #SET.y]
    area x8, NODE_X
    ldr w0, [x8, x4, lsl #2]
    str w0, [x10, x5, lsl #2]
    area x8, NODE_Y
    ldr w0, [x8, x4, lsl #2]
    str w0, [x11, x5, lsl #2]
    add w5, w5, #1
    area x8, CH_LO
    ldr w22, [x8, x20, lsl #2]
    str wzr, [x8, x20, lsl #2]
    area x8, CH_HI
    ldr w23, [x8, x20, lsl #2]
    area x8, CH_START
    ldr w0, [x8, x20, lsl #2]
    area x8, CH_COUNT
    ldr w1, [x8, x20, lsl #2]
    invoke copy_range
    area x8, 253534784
    ldr w4, [x8, x20, lsl #2]
    area x8, NODE_OUT
    ldr w20, [x8, x4, lsl #2]
    cbz w20, Lresolve_broken
    cmp w20, w19
    b.eq Lresolve_closed
    area x8, CH_LO
    ldr w12, [x8, x20, lsl #2]
    cbnz w12, Lresolve_follow
Lresolve_broken:
    ldr w12, [x28, #TC.errors]
    add w12, w12, #1
    str w12, [x28, #TC.errors]
    b Lresolve_trace_next
Lresolve_closed:
    mov w1, w5
    ldr w0, [x28, #TC.save + 32]
    sub w1, w1, w0
    cmp w1, #3
    b.lo Lresolve_trace_next
    ldr x5, [x28, #TC.dst]
    invoke close_contour
Lresolve_trace_next:
    add w19, w19, #1
    b Lresolve_trace_chain
Lresolve_done:
    ldr w0, [x28, #TC.errors]
    ret

tallest_edge:
    area x9, RAW_Y
    mov w1, w22
    cmeq v0.4s, v0.4s, v0.4s
    cmeq v1.4s, v1.4s, v1.4s
    mov v2.16b, v0.16b
    mov v3.16b, v1.16b
    fmov s4, w1
    dup v4.4s, v4.s[0]
    mov v5.16b, v4.16b
    ldp q28, q29, [x24]
    add v4.4s, v4.4s, v28.4s
    add v5.4s, v5.4s, v29.4s
    add x16, x24, #iota + 32
    ldp q28, q29, [x16]
    add v6.4s, v4.4s, v28.4s
    add v7.4s, v5.4s, v29.4s
    ldp q28, q29, [x24]
    sub v6.4s, v6.4s, v28.4s
    sub v7.4s, v7.4s, v29.4s
    add x16, x24, #int_sixteen
    ld1r {v8.4s}, [x16]
    mov v9.16b, v8.16b
    fmov s10, w23
    dup v10.4s, v10.s[0]
    mov v11.16b, v10.16b
    mov w4, #8
Ltallest_edge_scan:
    add x16, x9, x1, lsl #2
    add x16, x16, #4
    ldp q12, q13, [x16]
    add x16, x9, x1, lsl #2
    ldp q28, q29, [x16]
    sub v12.4s, v12.4s, v28.4s
    sub v13.4s, v13.4s, v29.4s
    abs v12.4s, v12.4s
    abs v13.4s, v13.4s
    cmgt v14.4s, v12.4s, v0.4s
    cmgt v15.4s, v13.4s, v1.4s
    cmgt v16.4s, v10.4s, v4.4s
    cmgt v17.4s, v11.4s, v5.4s
    and v14.16b, v14.16b, v16.16b
    and v15.16b, v15.16b, v17.16b
    bit v0.16b, v12.16b, v14.16b
    bit v1.16b, v13.16b, v15.16b
    bit v18.16b, v4.16b, v14.16b
    bit v19.16b, v5.16b, v15.16b
    add v4.4s, v4.4s, v8.4s
    add v5.4s, v5.4s, v9.4s
    add x16, x9, x1, lsl #2
    add x16, x16, #36
    ldp q12, q13, [x16]
    add x16, x9, x1, lsl #2
    ldp q28, q29, [x16, #32]
    sub v12.4s, v12.4s, v28.4s
    sub v13.4s, v13.4s, v29.4s
    abs v12.4s, v12.4s
    abs v13.4s, v13.4s
    cmgt v14.4s, v12.4s, v2.4s
    cmgt v15.4s, v13.4s, v3.4s
    cmgt v16.4s, v10.4s, v6.4s
    cmgt v17.4s, v11.4s, v7.4s
    and v14.16b, v14.16b, v16.16b
    and v15.16b, v15.16b, v17.16b
    bit v2.16b, v12.16b, v14.16b
    bit v3.16b, v13.16b, v15.16b
    bit v20.16b, v6.16b, v14.16b
    bit v21.16b, v7.16b, v15.16b
    add v6.4s, v6.4s, v8.4s
    add v7.4s, v7.4s, v9.4s
    add w1, w1, #16
    subs w4, w4, #1
    b.eq Ltallest_edge_pick
    cmp w1, w23
    b.lo Ltallest_edge_scan
Ltallest_edge_pick:
    smax v10.4s, v0.4s, v2.4s
    smax v11.4s, v1.4s, v3.4s
    mov v12.16b, v11.16b
    smax v10.4s, v10.4s, v12.4s
    ext v12.16b, v10.16b, v10.16b, #8
    smax v10.4s, v10.4s, v12.4s
    rev64 v12.4s, v10.4s
    smax v10.4s, v10.4s, v12.4s
    dup v10.4s, v10.s[0]
    mov v11.16b, v10.16b
    cmeq v0.4s, v0.4s, v10.4s
    cmeq v1.4s, v1.4s, v11.4s
    xtn v29.4h, v0.4s
    xtn2 v29.8h, v1.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    cbnz w0, Ltallest_edge_index
    cmeq v2.4s, v2.4s, v10.4s
    cmeq v3.4s, v3.4s, v11.4s
    xtn v29.4h, v2.4s
    xtn2 v29.8h, v3.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    mov v18.16b, v20.16b
    mov v19.16b, v21.16b
Ltallest_edge_index:
    rbit w0, w0
    clz w0, w0
    fmov s0, w0
    fmov w12, s0
    lsl w12, w12, #2
    mov w13, #0x01010101
    mul w12, w12, w13
    mov w13, #0x100
    movk w13, #0x302, lsl #16
    add w12, w12, w13
    fmov s20, w12
    tbl v0.8b, {v18.16b, v19.16b}, v20.8b
    fmov w0, s0
    ret

middle_winding:
    str x22, [sp, #-16]!
    str x23, [sp, #-16]!
    area x8, RAW_X
    area x9, RAW_Y
    ldr w1, [x8, x0, lsl #2]
    add x16, x8, x0, lsl #2
    ldr w13, [x16, #4]
    add w1, w1, w13
    ldr w2, [x9, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ldr w13, [x16, #4]
    add w2, w2, w13
    mov w22, w1
    mov w23, w2
    invoke winding
    ldr x23, [sp], #16
    ldr x22, [sp], #16
    ret

start_winding:
    area x8, HEAD
    area x9, RAW_X
    area x10, RAW_Y
    mov w1, w22
    mov w20, #64
    mov w4, #0
    mov x5, #0
Lstart_winding_edge:
    ldr w12, [x8, x1, lsl #2]
    cbnz w12, Lstart_winding_next
    add x16, x10, x1, lsl #2
    ldr w0, [x16, #4]
    ldr w13, [x10, x1, lsl #2]
    sub w0, w0, w13
    sxtw x0, w0
    mul x0, x0, x0
    cmp x0, x5
    csel x5, x0, x5, hi
    csel w4, w1, w4, hi
    subs w20, w20, #1
    b.eq Lstart_winding_chosen
Lstart_winding_next:
    add w1, w1, #1
    cmp w1, w23
    b.lo Lstart_winding_edge
Lstart_winding_chosen:
    cbz w4, Lstart_winding_gap
    str x4, [sp, #-16]!
    mov w0, w4
    invoke middle_winding
    ldr x4, [sp], #16
    area x11, SEQ_EDGE
    mov w1, #0
Lstart_winding_after:
    ldr w12, [x11, x1, lsl #2]
    cmp w12, w4
    b.hi Lstart_winding_found
    add w1, w1, #1
    ldr w13, [x28, #TC.nseq]
    cmp w1, w13
    b.lo Lstart_winding_after
    mov w1, #0
Lstart_winding_found:
    ret
Lstart_winding_gap:
    area x10, SEQ_EV
    area x11, SEQ_EDGE
    area x8, EV_T
    movi v6.2d, #0
    movi v7.2d, #0
    ldr d8, [x24, #minus_one]
    mov w1, #0
    mov w4, #0
Lstart_winding_gap_event:
    ldr w0, [x11, x1, lsl #2]
    ldr w2, [x10, x1, lsl #2]
    ldr d2, [x8, x2, lsl #3]
    movi v0.2d, #0
    movi v1.2d, #0
    cbz w1, Lstart_winding_gap_first
    add x16, x11, x1, lsl #2
    ldr w13, [x16, #-4]
    cmp w0, w13
    b.ne Lstart_winding_gap_first
    add x16, x10, x1, lsl #2
    ldr w2, [x16, #-4]
    ldr d0, [x8, x2, lsl #3]
Lstart_winding_gap_first:
    area x9, RAW_X
    area x5, RAW_Y
    add x16, x9, x0, lsl #2
    ldr w2, [x16, #4]
    ldr w13, [x9, x0, lsl #2]
    sub w2, w2, w13
    scvtf d10, w2
    add x16, x5, x0, lsl #2
    ldr w2, [x16, #4]
    ldr w13, [x5, x0, lsl #2]
    sub w2, w2, w13
    scvtf d12, w2
    fmul d10, d10, d10
    fmadd d10, d12, d12, d10
    fsub d12, d2, d0
    fmul d12, d12, d12
    fmul d10, d10, d12
    fcmp d10, d8
    b.le Lstart_winding_gap_next
    mov v8.16b, v10.16b
    fadd d14, d0, d2
    mov w4, w1
Lstart_winding_gap_next:
    add w1, w1, #1
    ldr w13, [x28, #TC.nseq]
    cmp w1, w13
    b.hs Lstart_winding_gap_done
    cmp w1, #64
    b.lo Lstart_winding_gap_event
Lstart_winding_gap_done:
    str x4, [sp, #-16]!
    str x22, [sp, #-16]!
    str x23, [sp, #-16]!
    ldr w0, [x11, x4, lsl #2]
    area x9, RAW_X
    area x5, RAW_Y
    ldr w1, [x9, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ldr w2, [x16, #4]
    sub w2, w2, w1
    scvtf d10, w2
    fmul d10, d10, d14
    fcvtns w2, d10
    add w22, w2, w1, lsl #1
    ldr w1, [x5, x0, lsl #2]
    add x16, x5, x0, lsl #2
    ldr w2, [x16, #4]
    sub w2, w2, w1
    scvtf d10, w2
    fmul d10, d10, d14
    fcvtns w2, d10
    add w23, w2, w1, lsl #1
    invoke winding
    ldr x23, [sp], #16
    ldr x22, [sp], #16
    ldr x4, [sp], #16
    mov w1, w4
    ret

offset:
    str x4, [x28, #TC.src]
    str x5, [x28, #TC.dst]
    str d0, [x28, #TC.offset]
    str wzr, [x28, #TC.seed]
    str wzr, [x28, #TC.tries]
Loffset_try:
    ldr x4, [x28, #TC.src]
    invoke raw_offset
    invoke resolve
    cbz w0, Loffset_clean
    add x16, x25, #stat_retries
    mov w12, #1
    stadd w12, [x16]
    ldr w12, [x28, #TC.seed]
    mov w13, #7919
    add w12, w12, w13
    str w12, [x28, #TC.seed]
    ldr w12, [x28, #TC.tries]
    add w12, w12, #1
    str w12, [x28, #TC.tries]
    ldr w12, [x28, #TC.tries]
    cmp w12, #6
    b.lo Loffset_try
    add x16, x25, #stat_broken
    mov w12, #1
    stadd w12, [x16]
Loffset_clean:
    ldr w12, [x28, #TC.lazy]
    cbz w12, Loffset_tidy
    ldr x4, [x28, #TC.dst]
    invoke short_edges
    cbz w0, Loffset_kept
Loffset_tidy:
    ldr x4, [x28, #TC.dst]
    str x4, [sp, #-16]!
    invoke simplify
    ldr x4, [sp], #16
    str w0, [x4, #SET.nc]
    str w1, [x4, #SET.ns]
Loffset_kept:
    ret

short_edges:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w5, [x4, #SET.nc]
    ldr d29, [x24, #short_limit2]
    fcvt s10, d29
    dup v10.4s, v10.s[0]
    mov v11.16b, v10.16b
    mov w0, #0
    mov w19, #0
Lshort_edges_contour:
    cmp w19, w5
    b.hs Lshort_edges_done
    ldr w1, [x10, x19, lsl #2]
    ldr w2, [x11, x19, lsl #2]
    add w19, w19, #1
Lshort_edges_edges:
    add x16, x8, x1, lsl #2
    add x16, x16, #4
    ldp q0, q1, [x16]
    add x16, x9, x1, lsl #2
    add x16, x16, #4
    ldp q2, q3, [x16]
    add x16, x8, x1, lsl #2
    ldp q28, q29, [x16]
    sub v0.4s, v0.4s, v28.4s
    sub v1.4s, v1.4s, v29.4s
    add x16, x9, x1, lsl #2
    ldp q28, q29, [x16]
    sub v2.4s, v2.4s, v28.4s
    sub v3.4s, v3.4s, v29.4s
    scvtf v0.4s, v0.4s
    scvtf v1.4s, v1.4s
    scvtf v2.4s, v2.4s
    scvtf v3.4s, v3.4s
    fmul v0.4s, v0.4s, v0.4s
    fmul v1.4s, v1.4s, v1.4s
    fmla v0.4s, v2.4s, v2.4s
    fmla v1.4s, v3.4s, v3.4s
    fcmgt v2.4s, v10.4s, v0.4s
    fcmgt v3.4s, v11.4s, v1.4s
    xtn v29.4h, v2.4s
    xtn2 v29.8h, v3.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x4, x12, #56
    mov w21, #255
    mov w12, #-1
    lsl w12, w12, w2
    uxtb w13, w2
    cmp w13, #32
    csel w12, w12, wzr, lo
    bic w21, w21, w12
    tst w4, w21
    b.ne Lshort_edges_found
    add w1, w1, #8
    subs w2, w2, #8
    b.gt Lshort_edges_edges
    b Lshort_edges_contour
Lshort_edges_found:
    add w0, w0, #1
Lshort_edges_done:
    ret
