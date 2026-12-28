winding:
    stp x19, x20, [sp, #-16]!
    stp x21, x27, [sp, #-16]!
    area x8, RAW_X
    area x9, RAW_Y
    asr w1, w22, #1
    asr w20, w23, #1
    mov w2, #0
    mov w12, #0x8000000
    add w13, w12, w20
    add w12, w12, w1
    lsr w13, w13, #12
    lsr w12, w12, #12
    dup v6.8h, w13
    dup v7.8h, w12
    dup v30.4s, w20
    sxtw x22, w22
    sxtw x23, w23
    address x14, x28, NESTS
    ldr w7, [x28, #TC.setRaw + SET.nc]
    ldr w10, [x28, #TC.contour]
    sub w10, w10, #1
    mov w6, #0
Lwinding_nests:
    ldp q0, q1, [x14]
    ldp q2, q3, [x14, #32]
    ldp q4, q5, [x14, #64]
    ldp q16, q17, [x14, #96]
    add x14, x14, #128
    cmhs v0.8h, v7.8h, v0.8h
    cmhs v1.8h, v7.8h, v1.8h
    cmhs v2.8h, v6.8h, v2.8h
    cmhs v3.8h, v6.8h, v3.8h
    cmhs v4.8h, v4.8h, v7.8h
    cmhs v5.8h, v5.8h, v7.8h
    cmhs v16.8h, v16.8h, v6.8h
    cmhs v17.8h, v17.8h, v6.8h
    and v0.16b, v0.16b, v2.16b
    and v1.16b, v1.16b, v3.16b
    and v4.16b, v4.16b, v16.16b
    and v5.16b, v5.16b, v17.16b
    and v0.16b, v0.16b, v4.16b
    and v1.16b, v1.16b, v5.16b
    uzp1 v0.16b, v0.16b, v1.16b
    shrn v0.8b, v0.8h, #4
    fmov x15, d0
    ands x15, x15, #0x1111111111111111
    b.ne Lwinding_nest
Lwinding_nests_next:
    add w6, w6, #16
    cmp w6, w7
    b.lo Lwinding_nests
    b Lwinding_done
Lwinding_nest:
    rbit x4, x15
    clz x4, x4
    sub x12, x15, #1
    and x15, x15, x12
    add w4, w6, w4, lsr #2
    address x16, x28, RAW_CS
    ldr w12, [x16, x4, lsl #2]
    address x16, x28, RAW_CN
    ldr w27, [x16, x4, lsl #2]
    address x16, x28, RAW_BLOCKS
    lsr w12, w12, #4
    add x17, x16, x12, lsl #5
    cmp w4, w10
    b.ne Lwinding_rows_start
    ldr w13, [x17, #28]
    tbz w13, #8, Lwinding_rows_start
    ubfx w13, w13, #24, #1
    add w2, w2, w13
    mov w0, #-1
    b Lwinding_nest_next
Lwinding_rows_start:
    add w27, w27, #15
    lsr w27, w27, #4
    address x16, x28, BLOCK_ROWS
    add x16, x16, x12, lsl #1
    mov x13, #ROW_BYTES
    add x13, x16, x13
Lwinding_rows:
    ldp q0, q1, [x16], #32
    ldp q2, q3, [x13], #32
    cmhs v0.8h, v6.8h, v0.8h
    cmhs v1.8h, v6.8h, v1.8h
    cmhs v2.8h, v2.8h, v6.8h
    cmhs v3.8h, v3.8h, v6.8h
    and v0.16b, v0.16b, v2.16b
    and v1.16b, v1.16b, v3.16b
    uzp1 v0.16b, v0.16b, v1.16b
    shrn v0.8b, v0.8h, #4
    fmov x3, d0
    and x3, x3, #0x1111111111111111
    cmp w27, #16
    b.hs Lwinding_rows_full
    lsl w12, w27, #2
    mov x4, #-1
    lsl x4, x4, x12
    bic x3, x3, x4
Lwinding_rows_full:
    cbz x3, Lwinding_rows_next
    stp x13, x16, [sp, #-16]!
Lwinding_block:
    rbit x4, x3
    clz x4, x4
    sub x12, x3, #1
    and x3, x3, x12
    lsr w4, w4, #2
    add x16, x17, x4, lsl #5
    ldp w19, w13, [x16]
    ldp w12, w5, [x16, #8]
    sub w12, w12, w1
    sub w13, w20, w13
    sub w5, w5, w20
    sub w5, w5, #1
    orr w12, w12, w13
    orr w12, w12, w5
    tbnz w12, #31, Lwinding_block_next
    add w19, w19, w19
    cmp w19, w22
    b.le Lwinding_straddle
    ldp w12, w13, [x16, #16]
    cmp w20, w13
    cinc w2, w2, lt
    cmp w20, w12
    cset w19, lt
    sub w2, w2, w19
    b Lwinding_block_next
Lwinding_straddle:
    ldr w11, [x16, #24]
    address x5, x28, RAW_BLOCKS
    sub x5, x16, x5
    lsr x5, x5, #1
    sub w19, w0, w5
    cmp w19, #16
    b.hs Lwinding_half
    mov w12, #1
    lsl w12, w12, w19
    bic w11, w11, w12
Lwinding_half:
    add x16, x9, x5, lsl #2
    ldp q0, q1, [x16]
    ldur q2, [x16, #4]
    ldur q3, [x16, #20]
    cmgt v0.4s, v0.4s, v30.4s
    cmgt v1.4s, v1.4s, v30.4s
    cmgt v2.4s, v2.4s, v30.4s
    cmgt v3.4s, v3.4s, v30.4s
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
    cbz w21, Lwinding_half_next
Lwinding_edge:
    rbit w19, w21
    clz w19, w19
    sub w12, w21, #1
    and w21, w21, w12
    add w19, w19, w5
    add x16, x8, x19, lsl #2
    ldpsw x12, x4, [x16]
    add x16, x9, x19, lsl #2
    ldpsw x13, x19, [x16]
    sub x4, x4, x12
    sub x16, x19, x13
    sub x12, x22, x12, lsl #1
    sub x13, x23, x13, lsl #1
    mul x4, x4, x13
    msub x4, x16, x12, x4
    cmp x4, #0
    b.gt Lwinding_up
    b.eq Lwinding_edge_next
    cmp w20, w19
    b.lt Lwinding_edge_next
    sub w2, w2, #1
    b Lwinding_edge_next
Lwinding_up:
    cmp w20, w19
    b.ge Lwinding_edge_next
    add w2, w2, #1
Lwinding_edge_next:
    cbnz w21, Lwinding_edge
Lwinding_half_next:
    add w5, w5, #8
    lsr w11, w11, #8
    cbnz w11, Lwinding_half
Lwinding_block_next:
    cbnz x3, Lwinding_block
    ldp x13, x16, [sp], #16
Lwinding_rows_next:
    add x17, x17, #512
    subs w27, w27, #16
    b.hi Lwinding_rows
Lwinding_nest_next:
    cbnz x15, Lwinding_nest
    b Lwinding_nests_next
Lwinding_done:
    ldp x21, x27, [sp], #16
    ldp x19, x20, [sp], #16
    tbnz w0, #31, Lwinding_right
    add x16, x9, x0, lsl #2
    ldp w13, w1, [x16]
    cmp w1, w13
    b.gt Lwinding_left
    b.lt Lwinding_right
    add x16, x8, x0, lsl #2
    ldp w13, w1, [x16]
    cmp w1, w13
    b.ge Lwinding_right
Lwinding_left:
    add w2, w2, #1
Lwinding_right:
    mov w0, w2
    ret

.macro edge_quad k, dx, dy, last=0
    ldr q0, [x14, #(\k * 16)]
    ldr q1, [x14, #(\k * 16 + 4)]
    ldr q2, [x15, #(\k * 16)]
    ldr q3, [x15, #(\k * 16 + 4)]
.if \last
    ldr q20, [x24, #(\k * 16)]
    cmhi v20.4s, v30.4s, v20.4s
    bif v0.16b, v12.16b, v20.16b
    bif v1.16b, v13.16b, v20.16b
    bif v2.16b, v14.16b, v20.16b
    bif v3.16b, v15.16b, v20.16b
.endif
    smin v20.4s, v0.4s, v1.4s
    smax v21.4s, v0.4s, v1.4s
    smin v22.4s, v2.4s, v3.4s
    smax v23.4s, v2.4s, v3.4s
    sub \dx\().4s, v1.4s, v0.4s
    sub \dy\().4s, v3.4s, v2.4s
    str q21, [x16, #(\k * 16 + 64)]
    str q22, [x16, #(\k * 16 + 128)]
    str q23, [x16, #(\k * 16 + 192)]
.if \k
    smin v26.4s, v26.4s, v20.4s
    smax v27.4s, v27.4s, v21.4s
    smin v28.4s, v28.4s, v22.4s
    smax v29.4s, v29.4s, v23.4s
.else
    mov v26.16b, v20.16b
    mov v27.16b, v21.16b
    mov v28.16b, v22.16b
    mov v29.16b, v23.16b
.endif
.if \last
    ldr q0, [x24, #(\k * 16)]
    cmhi v0.4s, v30.4s, v0.4s
    mvni v1.4s, #128, lsl #24
    bif v20.16b, v1.16b, v0.16b
.endif
    str q20, [x16, #(\k * 16)]
.endm

.macro keep_box count
    movi v9.4s, #8, lsl #24
    sminp v26.4s, v26.4s, v28.4s
    smaxp v27.4s, v27.4s, v29.4s
    sminp v26.4s, v26.4s, v26.4s
    smaxp v27.4s, v27.4s, v27.4s
    zip1 v26.2d, v26.2d, v27.2d
    str q26, [x17]
    fmov w0, s26
    umov w1, v26.s[2]
    cmp w0, w30
    csel w30, w0, w30, lt
    cmp w1, w29
    csel w29, w1, w29, gt
    sub w1, w1, w0
    cmp w1, w27
    csel w27, w1, w27, gt
    stp w6, w0, [x5], #8
    add v26.4s, v26.4s, v9.4s
    ushr v26.4s, v26.4s, #12
    address x1, x28, BLOCK_ROWS
    add x1, x1, x6, lsl #1
    st1 {v26.h}[2], [x1]
    mov x0, #ROW_BYTES
    add x1, x1, x0
    st1 {v26.h}[6], [x1]
    ldr w0, [x15]
    ldr w1, [x15, \count, lsl #2]
    stp w0, w1, [x17, #16]
.endm

.macro turn_quad dx, dy, nx, ny, valid
    ext v0.16b, \dx\().16b, \nx\().16b, #4
    ext v1.16b, \dy\().16b, \ny\().16b, #4
    smull v2.2d, \dx\().2s, v1.2s
    smull2 v3.2d, \dx\().4s, v1.4s
    smlsl v2.2d, \dy\().2s, v0.2s
    smlsl2 v3.2d, \dy\().4s, v0.4s
    cmgt v0.2d, v2.2d, #0
    cmgt v1.2d, v3.2d, #0
    cmlt v2.2d, v2.2d, #0
    cmlt v3.2d, v3.2d, #0
    uzp1 v0.4s, v0.4s, v1.4s
    uzp1 v2.4s, v2.4s, v3.4s
.ifnb \valid
    orn v0.16b, v0.16b, \valid\().16b
    orn v2.16b, v2.16b, \valid\().16b
.endif
    and v24.16b, v24.16b, v0.16b
    and v25.16b, v25.16b, v2.16b
.endm

.macro range_quads a, b, c, d, low, high
    smin v2.4s, \a\().4s, \b\().4s
    smin v3.4s, \c\().4s, \d\().4s
    smax v30.4s, \a\().4s, \b\().4s
    smax v31.4s, \c\().4s, \d\().4s
    smin \low\().4s, v2.4s, v3.4s
    smax \high\().4s, v30.4s, v31.4s
.endm

.macro direction_bits
    add v20.4s, v4.4s, v5.4s
    add v21.4s, v6.4s, v7.4s
    add v22.4s, v16.4s, v17.4s
    add v23.4s, v18.4s, v19.4s
    sub v26.4s, v4.4s, v5.4s
    sub v27.4s, v6.4s, v7.4s
    sub v28.4s, v16.4s, v17.4s
    sub v29.4s, v18.4s, v19.4s
    range_quads v4, v6, v16, v18, v8, v9
    range_quads v5, v7, v17, v19, v10, v11
    range_quads v20, v21, v22, v23, v12, v13
    range_quads v26, v27, v28, v29, v14, v15
    sminp v8.4s, v8.4s, v10.4s
    sminp v12.4s, v12.4s, v14.4s
    sminp v8.4s, v8.4s, v12.4s
    smaxp v9.4s, v9.4s, v11.4s
    smaxp v13.4s, v13.4s, v15.4s
    smaxp v9.4s, v9.4s, v13.4s
    cmgt v8.4s, v8.4s, #0
    cmlt v9.4s, v9.4s, #0
    uzp1 v8.8h, v8.8h, v9.8h
    xtn v8.8b, v8.8h
    fmov x13, d8
    and x13, x13, #0x0101010101010101
    mul x13, x13, x26
    orr w3, w3, w4
    add x3, x3, x13, lsr #56
.endm

.macro rising_bits
    cmge v0.4s, v5.4s, #0
    cmge v1.4s, v7.4s, #0
    cmge v2.4s, v17.4s, #0
    cmge v3.4s, v19.4s, #0
    uzp1 v0.8h, v0.8h, v1.8h
    uzp1 v2.8h, v2.8h, v3.8h
    uzp1 v0.16b, v0.16b, v2.16b
    shrn v0.8b, v0.8h, #4
    fmov x12, d0
.endm

.macro count_changes
    fmov d0, x13
    cnt v0.8b, v0.8b
    addv b0, v0.8b
    fmov w13, s0
    add w23, w23, w13, lsr #2
.endm

.macro place_block
    add x17, x19, x6, lsl #5
    ldr q0, [x17]
    ldr w21, [x17, #28]
    add v0.4s, v0.4s, v9.4s
    ushr v0.4s, v0.4s, #12
    and w3, w2, #7
    lsr w0, w2, #3
    add x16, x10, x0, lsl #7
    add x17, x16, x3, lsl #1
    st1 {v0.h}[0], [x17]
    add x22, x17, #16
    st1 {v0.h}[2], [x22]
    add x22, x17, #32
    st1 {v0.h}[4], [x22]
    add x22, x17, #48
    st1 {v0.h}[6], [x22]
    strh w6, [x17, #64]
    add x17, x16, x3, lsl #2
    str w21, [x17, #80]
.endm

scan_blocks:
    stp x27, x29, [sp, #-16]!
    stp x30, x19, [sp, #-16]!
    area x8, RAW_X
    area x9, RAW_Y
    address x10, x28, RAW_CS
    address x11, x28, RAW_CN
    address x19, x28, RAW_BLOCKS
    area x20, SEQ_EV
    address x5, x28, SORT_LIST
    mov w30, #0x7fffffff
    mov w29, #0x80000000
    mov w27, #0
    mov w4, #0
Lscan_contour:
    ldr w0, [x28, #TC.setRaw + SET.nc]
    lsr w1, w4, #11
    cmp w1, w0
    b.hs Lscan_sort
    ldr w21, [x10, x1, lsl #2]
    ldr w22, [x11, x1, lsl #2]
    add x14, x8, x21, lsl #2
    add x15, x9, x21, lsl #2
    lsr w6, w21, #4
    add x17, x19, x6, lsl #5
    add x16, x20, x6, lsl #8
    movi v24.2d, #0xffffffffffffffff
    movi v25.2d, #0xffffffffffffffff
    mov w23, #0
    ldp w0, w1, [x15]
    cmp w1, w0
    csetm x7, ge
    mov w3, #512
    subs w22, w22, #16
    b.ls Lscan_last
Lscan_block:
    edge_quad 0, v4, v5
    edge_quad 1, v6, v7
    edge_quad 2, v16, v17
    edge_quad 3, v18, v19
    ldr q0, [x14, #64]
    ldr q1, [x14, #68]
    ldr q2, [x15, #64]
    ldr q3, [x15, #68]
    sub v20.4s, v1.4s, v0.4s
    sub v21.4s, v3.4s, v2.4s
    mov x2, #16
    keep_box x2
    turn_quad v4, v5, v6, v7
    turn_quad v6, v7, v16, v17
    turn_quad v16, v17, v18, v19
    turn_quad v18, v19, v20, v21
    rising_bits
    extr x13, x12, x7, #60
    eor x13, x13, x12
    count_changes
    mov x7, x12
    direction_bits
    mov w2, #0xffff
    stp w2, w3, [x17, #24]
    mov w3, #0
    add w6, w6, #1
    add x17, x17, #32
    add x16, x16, #256
    add x14, x14, #64
    add x15, x15, #64
    subs w22, w22, #16
    b.hi Lscan_block
Lscan_last:
    add w22, w22, #16
    dup v30.4s, w22
    ld1r {v12.4s}, [x14]
    add x0, x14, #4
    ld1r {v13.4s}, [x0]
    ld1r {v14.4s}, [x15]
    add x0, x15, #4
    ld1r {v15.4s}, [x0]
    edge_quad 0, v4, v5, 1
    edge_quad 1, v6, v7, 1
    edge_quad 2, v16, v17, 1
    edge_quad 3, v18, v19, 1
    keep_box x22
    sub w0, w22, #1
    dup v29.4s, w0
    ldp q20, q21, [x24]
    ldp q22, q23, [x24, #32]
    cmhi v26.4s, v29.4s, v20.4s
    cmhi v27.4s, v29.4s, v21.4s
    cmhi v28.4s, v29.4s, v22.4s
    cmhi v29.4s, v29.4s, v23.4s
    turn_quad v4, v5, v6, v7, v26
    turn_quad v6, v7, v16, v17, v27
    turn_quad v16, v17, v18, v19, v28
    turn_quad v18, v19, v19, v19, v29
    rising_bits
    extr x13, x12, x7, #60
    eor x13, x13, x12
    lsl w0, w22, #2
    mov x1, #-1
    lsl x1, x1, x0
    cmp w22, #16
    csel x1, xzr, x1, eq
    bic x13, x13, x1
    count_changes
    direction_bits
    orr w3, w3, #1024
    mov w2, #-1
    lsl w2, w2, w22
    mov w0, #0xffff
    bic w2, w0, w2
    stp w2, w3, [x17, #24]
    add x14, x14, x22, lsl #2
    add x15, x15, x22, lsl #2
    ldp w0, w1, [x14, #-4]
    ldp w2, w3, [x15, #-4]
    sub w0, w1, w0
    sub w2, w3, w2
    add x14, x8, x21, lsl #2
    add x15, x9, x21, lsl #2
    ldp w1, w12, [x14]
    ldp w3, w13, [x15]
    sub w1, w12, w1
    sub w3, w13, w3
    cmp w2, #0
    cset w12, ge
    cmp w3, #0
    cset w13, ge
    eor w12, w12, w13
    add w23, w23, w12
    smull x0, w0, w3
    smsubl x0, w2, w1, x0
    uminv s24, v24.4s
    uminv s25, v25.4s
    fmov w1, s24
    fmov w2, s25
    cmp x0, #0
    csel w1, w1, wzr, gt
    csel w2, w2, wzr, lt
    orr w1, w1, w2
    cset w12, gt
    lsr w13, w4, #11
    lsr w0, w21, #4
    add x0, x19, x0, lsl #5
    ldr q0, [x0]
    mov v1.16b, v0.16b
Lscan_nest:
    ldr q2, [x0], #32
    smin v0.4s, v0.4s, v2.4s
    smax v1.4s, v1.4s, v2.4s
    cmp x0, x17
    b.ls Lscan_nest
    movi v9.4s, #8, lsl #24
    add v0.4s, v0.4s, v9.4s
    add v1.4s, v1.4s, v9.4s
    ushr v0.4s, v0.4s, #12
    ushr v1.4s, v1.4s, #12
    address x0, x28, NESTS
    lsr w2, w13, #4
    and w13, w13, #15
    add x0, x0, x2, lsl #7
    add x0, x0, x13, lsl #1
    st1 {v0.h}[0], [x0]
    add x2, x0, #32
    st1 {v0.h}[2], [x2]
    add x2, x0, #64
    st1 {v1.h}[4], [x2]
    add x2, x0, #96
    st1 {v1.h}[6], [x2]
    add w4, w4, #2048
    cmp w23, #2
    ccmn w1, #1, #0, eq
    b.ne Lscan_contour
    lsr w1, w21, #4
    add x1, x19, x1, lsl #5
Lscan_convex:
    ldr w0, [x1, #28]
    orr w0, w0, #256
    orr w0, w0, w12, lsl #24
    str w0, [x1, #28]
    add x1, x1, #32
    cmp x1, x17
    b.ls Lscan_convex
    b Lscan_contour
Lscan_sort:
    address x0, x28, NESTS
    lsr w1, w4, #11
    ands w6, w1, #15
    b.eq Lscan_nests_done
    lsr w3, w1, #4
    add x3, x0, x3, lsl #7
    ldp q0, q1, [x24]
    ldp q2, q3, [x24, #32]
    uzp1 v0.8h, v0.8h, v1.8h
    uzp1 v2.8h, v2.8h, v3.8h
    dup v4.8h, w6
    cmhs v0.8h, v0.8h, v4.8h
    cmhs v2.8h, v2.8h, v4.8h
    ldp q1, q3, [x3]
    orr v0.16b, v0.16b, v1.16b
    orr v2.16b, v2.16b, v3.16b
    stp q0, q2, [x3]
    cmp w1, #1
    b.ne Lscan_nests_done
    ldr w2, [x17, #28]
    tbz w2, #8, Lscan_nests_done
    str wzr, [x28, #TC.sb_n]
    b Lscan_done
Lscan_nests_done:
    address x4, x28, SORT_LIST
    sub x7, x5, x4
    lsr w7, w7, #3
    str w7, [x28, #TC.sb_n]
    str w30, [x28, #TC.sb_low]
    str w27, [x28, #TC.sb_width]
    cbz w7, Lscan_done
    address x10, x28, SRC_BLOCKS
    movi v9.4s, #8, lsl #24
    ldr w0, [x28, #TC.setRaw + SET.ns]
    lsr w0, w0, #4
    cmp w0, #48
    b.ls Lscan_linear
    sub w0, w29, w30
    orr w0, w0, #1
    clz w0, w0
    mov w1, #23
    subs w14, w1, w0
    csel w14, wzr, w14, lt
    str w14, [x28, #TC.sb_shift]
    address x15, x28, SORT_COUNT
    movi v0.2d, #0
    mov x1, x15
    mov w2, #32
Lscan_zero:
    stp q0, q0, [x1], #32
    stp q0, q0, [x1], #32
    subs w2, w2, #1
    b.ne Lscan_zero
    mov x1, x4
Lscan_count:
    ldr w0, [x1, #4]
    add x1, x1, #8
    sub w0, w0, w30
    lsr w0, w0, w14
    ldr w2, [x15, x0, lsl #2]
    add w2, w2, #1
    str w2, [x15, x0, lsl #2]
    cmp x1, x5
    b.lo Lscan_count
    mov x1, x15
    mov w2, #64
    movi v1.2d, #0
Lscan_prefix:
    ldp q2, q3, [x1]
    ext v4.16b, v0.16b, v2.16b, #12
    ext v5.16b, v0.16b, v3.16b, #12
    add v2.4s, v2.4s, v4.4s
    add v3.4s, v3.4s, v5.4s
    ext v4.16b, v0.16b, v2.16b, #8
    ext v5.16b, v0.16b, v3.16b, #8
    add v2.4s, v2.4s, v4.4s
    add v3.4s, v3.4s, v5.4s
    dup v4.4s, v2.s[3]
    add v3.4s, v3.4s, v4.4s
    add v2.4s, v2.4s, v1.4s
    add v3.4s, v3.4s, v1.4s
    ext v4.16b, v1.16b, v2.16b, #12
    ext v5.16b, v2.16b, v3.16b, #12
    dup v1.4s, v3.s[3]
    stp q4, q5, [x1], #32
    subs w2, w2, #1
    b.ne Lscan_prefix
    mov x1, x4
Lscan_place:
    ldp w6, w0, [x1], #8
    sub w0, w0, w30
    lsr w0, w0, w14
    ldr w2, [x15, x0, lsl #2]
    add w3, w2, #1
    str w3, [x15, x0, lsl #2]
    place_block
    cmp x1, x5
    b.lo Lscan_place
Lscan_pad:
    lsr w6, w7, #3
    and w3, w7, #7
    add x16, x10, x6, lsl #7
    ldp q0, q1, [x24]
    uzp1 v0.8h, v0.8h, v1.8h
    dup v1.8h, w3
    cmhs v0.8h, v0.8h, v1.8h
    ldr q1, [x16]
    orr v0.16b, v0.16b, v1.16b
    str q0, [x16]
    b Lscan_done
Lscan_linear:
    mov w14, #28
    str w14, [x28, #TC.sb_shift]
    mov w2, #0
Lscan_linear_place:
    ldr w6, [x4], #8
    place_block
    add w2, w2, #1
    cmp w2, w7
    b.lo Lscan_linear_place
    b Lscan_pad
Lscan_done:
    ldp x30, x19, [sp], #16
    ldp x27, x29, [sp], #16
    ret

order_events:
    area x5, EV_T
    mov w6, w20
    mov w3, w4
    mov w12, #31
Lorder_check:
    ldr w3, [x9, x3, lsl #2]
    cbz w3, Lorder_group
    subs w12, w12, #1
    b.ne Lorder_check
    add x12, x28, #SCRATCH
    add x12, x12, #1024
    movi v0.16b, #0
    mov w13, #1024
Lorder_clear:
    sub w13, w13, #16
    str q0, [x12, x13]
    cbnz w13, Lorder_clear
    mov w13, #256
    ucvtf d2, w13
    mov w19, #255
    ldr w3, [x10, x6, lsl #2]
Lorder_count:
    ldr d0, [x5, x3, lsl #3]
    fmul d0, d0, d2
    fcvtzu w13, d0
    cmp w13, w19
    csel w13, w13, w19, lo
    ldr w14, [x12, x13, lsl #2]
    add w14, w14, #1
    cmp w14, #32
    b.hi Lorder_group
    str w14, [x12, x13, lsl #2]
    ldr w3, [x9, x3, lsl #2]
    cbnz w3, Lorder_count
    mov w13, #0
    mov w14, w6
Lorder_prefix:
    ldr w15, [x12, x13, lsl #2]
    str w14, [x12, x13, lsl #2]
    add w14, w14, w15
    add w13, w13, #1
    cmp w13, #256
    b.lo Lorder_prefix
    ldr w3, [x10, x6, lsl #2]
    mov w20, w14
Lorder_scatter:
    ldr d0, [x5, x3, lsl #3]
    fmul d0, d0, d2
    fcvtzu w13, d0
    cmp w13, w19
    csel w13, w13, w19, lo
    ldr w14, [x12, x13, lsl #2]
    str w3, [x11, x14, lsl #2]
    add w14, w14, #1
    str w14, [x12, x13, lsl #2]
    ldr w3, [x9, x3, lsl #2]
    cbnz w3, Lorder_scatter
    mov w13, w6
Lorder_rank:
    ldr w3, [x11, x13, lsl #2]
    ldr d0, [x5, x3, lsl #3]
    str w2, [x11, x13, lsl #2]
    mov w14, w13
Lorder_shift:
    cmp w14, w6
    b.eq Lorder_place
    sub w15, w14, #1
    ldr w16, [x10, x15, lsl #2]
    ldr d1, [x5, x16, lsl #3]
    fcmp d0, d1
    b.gt Lorder_place
    str w16, [x10, x14, lsl #2]
    mov w14, w15
    b Lorder_shift
Lorder_place:
    str w3, [x10, x14, lsl #2]
    add w13, w13, #1
    cmp w13, w20
    b.lo Lorder_rank
    ret
Lorder_group:
    mov w7, w20
    add w20, w20, #1
Lorder_insert:
    mov w12, w20
    ldr d0, [x5, x4, lsl #3]
Lorder_walk:
    add x13, x10, x12, lsl #2
    ldr w14, [x13, #-4]
    ldr d1, [x5, x14, lsl #3]
    fcmp d0, d1
    b.gt Lorder_put
    str w14, [x13]
    sub w12, w12, #1
    cmp w12, w7
    b.hi Lorder_walk
Lorder_put:
    str w4, [x10, x12, lsl #2]
    ldr w4, [x9, x4, lsl #2]
    add w20, w20, #1
    cbz w4, Lorder_size
    sub w12, w20, w7
    cmp w12, #8
    b.lo Lorder_insert
    str w4, [x10, x20, lsl #2]
    ldr w4, [x9, x4, lsl #2]
    cbnz w4, Lorder_group
    add w20, w20, #1
Lorder_size:
    mov w7, #8
    sub w21, w20, w6
    cmp w21, #8
    b.ls Lorder_fill
    mov x12, x10
    mov x13, x11
Lorder_pass:
    mov w14, w6
Lorder_part:
    mov w15, w14
    add w16, w14, w7
    add w19, w16, w7
    cmp w19, w20
    csel w19, w19, w20, lo
    mov w17, w16
    cmp w16, w20
    b.hs Lorder_copy
Lorder_merge:
    ldr w3, [x12, x15, lsl #2]
    ldr w4, [x12, x16, lsl #2]
    ldr d0, [x5, x3, lsl #3]
    ldr d1, [x5, x4, lsl #3]
    fcmp d0, d1
    b.lt Lorder_left
    str w4, [x13, x14, lsl #2]
    add w14, w14, #1
    add w16, w16, #1
    cmp w16, w19
    b.lo Lorder_merge
    b Lorder_copy
Lorder_left:
    str w3, [x13, x14, lsl #2]
    add w14, w14, #1
    add w15, w15, #1
    cmp w15, w17
    b.lo Lorder_merge
    mov w15, w16
Lorder_copy:
    ldr w3, [x12, x15, lsl #2]
    str w3, [x13, x14, lsl #2]
    add w15, w15, #1
    add w14, w14, #1
    cmp w14, w19
    b.lo Lorder_copy
    cmp w14, w20
    b.lo Lorder_part
    mov x3, x12
    mov x12, x13
    mov x13, x3
    lsl w7, w7, #1
    cmp w7, w21
    b.lo Lorder_pass
    cmp x12, x10
    b.eq Lorder_fill
Lorder_move:
    ldr w3, [x12, x6, lsl #2]
    str w3, [x10, x6, lsl #2]
    str w2, [x11, x6, lsl #2]
    add w6, w6, #1
    cmp w6, w20
    b.lo Lorder_move
    ret
Lorder_fill:
    str w2, [x11, x6, lsl #2]
    add w6, w6, #1
    cmp w6, w20
    b.lo Lorder_fill
    ret

find_crossings:
    stp x27, x29, [sp, #-16]!
    sub sp, sp, #64
    str x30, [sp, #40]
    mov w13, #1
    str w13, [x28, #TC.nev]
    ldr w10, [x28, #TC.sb_n]
    cbz w10, Lfind_done
    area x8, RAW_X
    area x9, RAW_Y
    address x19, x28, RAW_BLOCKS
    area x20, SEQ_EV
    mov w27, #0
Lfind_block:
    address x29, x28, SRC_BLOCKS
    lsr w0, w27, #3
    and w1, w27, #7
    add x29, x29, x0, lsl #7
    add x2, x29, x1, lsl #1
    ldrh w6, [x2, #64]
    add x3, x29, x1, lsl #2
    ldr w4, [x3, #80]
    stp w6, w4, [sp, #16]
    tst w4, #0x1ff
    b.ne Lfind_others
    mov w7, w6
    bl cross_blocks
    and w1, w27, #7
Lfind_others:
    add x3, x19, x6, lsl #5
    ldr q0, [x3]
    str q0, [sp, #48]
    movi v1.4s, #8, lsl #24
    add v1.4s, v0.4s, v1.4s
    ushr v1.4s, v1.4s, #12
    dup v24.8h, v1.h[0]
    dup v25.8h, v1.h[2]
    dup v26.8h, v1.h[4]
    dup v27.8h, v1.h[6]
    umov w10, v0.s[2]
    ldr w12, [x28, #TC.sb_low]
    ldr w13, [x28, #TC.sb_shift]
    sub w10, w10, w12
    lsr w10, w10, w13
    add w10, w10, #1
    lsl w10, w10, w13
    add w10, w10, w12
    sub w10, w10, #1
    mov w12, #0x8000000
    add w10, w10, w12
    lsr w10, w10, #12
    mov w12, #0xfffe
    cmp w10, w12
    csel w10, w10, w12, lo
    dup v28.8h, w10
    str h24, [sp]
    str h25, [sp, #2]
    str h26, [sp, #4]
    str h27, [sp, #6]
    str h28, [sp, #8]
    cmp w1, #7
    b.eq Lfind_skip_first
    dup v5.8h, w1
    ldp q6, q7, [x24]
    uzp1 v6.8h, v6.8h, v7.8h
    cmhi v5.8h, v6.8h, v5.8h
    ldp q0, q1, [x29]
    ldp q2, q3, [x29, #32]
    cmhi v4.8h, v0.8h, v28.8h
    cmhs v0.8h, v26.8h, v0.8h
    cmhs v1.8h, v27.8h, v1.8h
    cmhs v2.8h, v2.8h, v24.8h
    cmhs v3.8h, v3.8h, v25.8h
    and v0.16b, v0.16b, v1.16b
    and v2.16b, v2.16b, v3.16b
    and v0.16b, v0.16b, v5.16b
    and v0.16b, v0.16b, v2.16b
    xtn v0.8b, v0.8h
    xtn v4.8b, v4.8h
    fmov x0, d0
    fmov x12, d4
    cbnz x0, Lfind_hits
    cbnz x12, Lfind_block_next
Lfind_skip_first:
    add x29, x29, #128
Lfind_group:
    ldp q0, q1, [x29]
    ldp q2, q3, [x29, #32]
    cmhi v4.8h, v0.8h, v28.8h
    cmhs v0.8h, v26.8h, v0.8h
    cmhs v1.8h, v27.8h, v1.8h
    cmhs v2.8h, v2.8h, v24.8h
    cmhs v3.8h, v3.8h, v25.8h
    and v0.16b, v0.16b, v1.16b
    and v2.16b, v2.16b, v3.16b
    and v0.16b, v0.16b, v2.16b
    xtn v0.8b, v0.8h
    xtn v4.8b, v4.8h
    fmov x0, d0
    fmov x12, d4
    orr x13, x0, x12
    add x29, x29, #128
    cbz x13, Lfind_group
    cbz x0, Lfind_block_next
    sub x29, x29, #128
    b Lfind_hits
Lfind_more:
    add x29, x29, #128
    cbz w12, Lfind_group
Lfind_block_next:
    add w27, w27, #1
    ldr w10, [x28, #TC.sb_n]
    cmp w27, w10
    b.lo Lfind_block
Lfind_done:
    ldr x30, [sp, #40]
    add sp, sp, #64
    ldp x27, x29, [sp], #16
    ret
Lfind_hits:
    cmp x12, #0
    cset w12, ne
    stp w12, wzr, [sp, #24]
    and x0, x0, #0x0101010101010101
    ldp w10, w11, [sp, #16]
Lfind_hit:
    rbit x1, x0
    clz x1, x1
    sub x2, x0, #1
    and x0, x0, x2
    lsr x1, x1, #3
    add x2, x29, x1, lsl #1
    ldrh w7, [x2, #64]
    add x2, x29, x1, lsl #2
    ldr w4, [x2, #80]
    eor w5, w11, w4
    lsr w5, w5, #11
    cbnz w5, Lfind_test
    tbnz w11, #8, Lfind_next_hit
    and w5, w11, w4
    tst w5, #255
    b.eq Lfind_test
    cmp w10, w7
    csel w1, w10, w7, lo
    csel w2, w7, w10, lo
    sub w5, w2, w1
    cmp w5, #1
    b.eq Lfind_next_hit
    csel w3, w11, w4, lo
    csel w4, w4, w11, lo
    tbz w3, #9, Lfind_test
    tbnz w4, #10, Lfind_next_hit
Lfind_test:
    add x2, x19, x7, lsl #5
    ldp w3, w4, [sp, #48]
    ldp w5, w12, [sp, #56]
    ldp w13, w14, [x2]
    ldp w15, w16, [x2, #8]
    sub w5, w5, w13
    sub w12, w12, w14
    sub w15, w15, w3
    sub w16, w16, w4
    orr w5, w5, w12
    orr w15, w15, w16
    orr w5, w5, w15
    tbnz w5, #31, Lfind_next_hit
    cmp w10, w7
    csel w6, w10, w7, lo
    csel w7, w7, w10, lo
    str x0, [sp, #32]
    mov w1, #1
    str w1, [sp, #28]
    bl cross_blocks
    ldr x0, [sp, #32]
    ldp w10, w11, [sp, #16]
Lfind_next_hit:
    cbnz x0, Lfind_hit
    ldp w12, w13, [sp, #24]
    cbz w13, Lfind_more
    ld1r {v24.8h}, [sp]
    add x1, sp, #2
    ld1r {v25.8h}, [x1]
    add x1, sp, #4
    ld1r {v26.8h}, [x1]
    add x1, sp, #6
    ld1r {v27.8h}, [x1]
    add x1, sp, #8
    ld1r {v28.8h}, [x1]
    b Lfind_more

.macro overlap_quads low_x, high_x, low_y, high_y, bx0, bx1, by0, by1, to
    cmge v28.4s, \bx1\().4s, \low_x\().4s
    cmge v29.4s, \high_x\().4s, \bx0\().4s
    cmge v30.4s, \by1\().4s, \low_y\().4s
    cmge v31.4s, \high_y\().4s, \by0\().4s
    and v28.16b, v28.16b, v29.16b
    and v30.16b, v30.16b, v31.16b
    and \to\().16b, v28.16b, v30.16b
.endm

cross_blocks:
    add x16, x19, x6, lsl #5
    add x14, x20, x6, lsl #8
    cmp w6, w7
    b.eq Lcross_self
    add x17, x19, x7, lsl #5
    add x15, x20, x7, lsl #8
    ld4r {v16.4s, v17.4s, v18.4s, v19.4s}, [x17]
    ldp q0, q1, [x14]
    ldp q2, q3, [x14, #32]
    ldp q4, q5, [x14, #64]
    ldp q6, q7, [x14, #96]
    ldp q8, q9, [x14, #128]
    ldp q10, q11, [x14, #160]
    ldp q12, q13, [x14, #192]
    ldp q14, q15, [x14, #224]
    overlap_quads v0, v4, v8, v12, v16, v18, v17, v19, v20
    overlap_quads v1, v5, v9, v13, v16, v18, v17, v19, v21
    overlap_quads v2, v6, v10, v14, v16, v18, v17, v19, v22
    overlap_quads v3, v7, v11, v15, v16, v18, v17, v19, v23
    uzp1 v20.8h, v20.8h, v21.8h
    uzp1 v22.8h, v22.8h, v23.8h
    uzp1 v20.16b, v20.16b, v22.16b
    shrn v20.8b, v20.8h, #4
    fmov x22, d20
    cbz x22, Lcross_blocks_done
    ld4r {v16.4s, v17.4s, v18.4s, v19.4s}, [x16]
    ldp q0, q1, [x15]
    ldp q2, q3, [x15, #32]
    ldp q4, q5, [x15, #64]
    ldp q6, q7, [x15, #96]
    ldp q8, q9, [x15, #128]
    ldp q10, q11, [x15, #160]
    ldp q12, q13, [x15, #192]
    ldp q14, q15, [x15, #224]
    overlap_quads v0, v4, v8, v12, v16, v18, v17, v19, v20
    overlap_quads v1, v5, v9, v13, v16, v18, v17, v19, v21
    overlap_quads v2, v6, v10, v14, v16, v18, v17, v19, v22
    overlap_quads v3, v7, v11, v15, v16, v18, v17, v19, v23
    orr v20.16b, v20.16b, v21.16b
    orr v22.16b, v22.16b, v23.16b
    orr v20.16b, v20.16b, v22.16b
    umaxp v20.4s, v20.4s, v20.4s
    fmov x12, d20
    cbz x12, Lcross_blocks_done
    and x22, x22, #0x1111111111111111
    lsl w4, w6, #4
    lsl w23, w7, #4
    b Lcross_blocks_edge
Lcross_self:
    ldrh w2, [x16, #24]
    lsr w2, w2, #2
    cbz w2, Lcross_blocks_done
    clz w12, w2
    mov w13, #32
    sub w12, w13, w12
    lsl w12, w12, #2
    mov x22, #0x1111111111111111
    mov x13, #-1
    lsl x13, x13, x12
    bic x22, x22, x13
    ldp q0, q1, [x14]
    ldp q2, q3, [x14, #32]
    ldp q4, q5, [x14, #64]
    ldp q6, q7, [x14, #96]
    ldp q8, q9, [x14, #128]
    ldp q10, q11, [x14, #160]
    ldp q12, q13, [x14, #192]
    ldp q14, q15, [x14, #224]
    lsl w4, w6, #4
    mov w23, w4
Lcross_blocks_edge:
    rbit x1, x22
    clz x1, x1
    sub x12, x22, #1
    and x22, x22, x12
    add x16, x14, x1
    add w0, w4, w1, lsr #2
    ld1r {v16.4s}, [x16]
    add x12, x16, #64
    ld1r {v18.4s}, [x12]
    add x12, x16, #128
    ld1r {v17.4s}, [x12]
    add x12, x16, #192
    ld1r {v19.4s}, [x12]
    overlap_quads v0, v4, v8, v12, v16, v18, v17, v19, v20
    overlap_quads v1, v5, v9, v13, v16, v18, v17, v19, v21
    overlap_quads v2, v6, v10, v14, v16, v18, v17, v19, v22
    overlap_quads v3, v7, v11, v15, v16, v18, v17, v19, v23
    add w12, w0, #1
    subs w12, w12, w23
    lsl w12, w12, #2
    mov x13, #-16
    lsl x13, x13, x12
    csinv x13, x13, xzr, pl
    and x13, x13, #0x1111111111111111
    uzp1 v20.8h, v20.8h, v21.8h
    uzp1 v22.8h, v22.8h, v23.8h
    uzp1 v20.16b, v20.16b, v22.16b
    shrn v20.8b, v20.8h, #4
    fmov x11, d20
    ands x11, x11, x13
    b.eq Lcross_blocks_next
    add x16, x8, x0, lsl #2
    ldr d16, [x16]
    add x16, x9, x0, lsl #2
    ldr d17, [x16]
    sxtl v16.2d, v16.2s
    scvtf v16.2d, v16.2d
    sxtl v17.2d, v17.2s
    scvtf v17.2d, v17.2d
    dup v18.2d, v16.d[1]
    dup v16.2d, v16.d[0]
    dup v19.2d, v17.d[1]
    dup v17.2d, v17.d[0]
    fsub v20.2d, v18.2d, v16.2d
    fsub v21.2d, v19.2d, v17.2d
    sub x12, x11, #1
    and x13, x11, x12
    cbz x13, Lcross_blocks_hit
Lcross_blocks_hit_2:
    rbit x3, x11
    clz x3, x3
    sub x12, x11, #1
    and x11, x11, x12
    add w3, w23, w3, lsr #2
    rbit x2, x11
    clz x2, x2
    sub x12, x11, #1
    and x11, x11, x12
    add w2, w23, w2, lsr #2
    add x16, x8, x3, lsl #2
    ldr d22, [x16]
    add x16, x8, x2, lsl #2
    ldr d24, [x16]
    zip1 v26.2s, v22.2s, v24.2s
    zip2 v24.2s, v22.2s, v24.2s
    add x16, x9, x3, lsl #2
    ldr d23, [x16]
    add x16, x9, x2, lsl #2
    ldr d25, [x16]
    zip1 v27.2s, v23.2s, v25.2s
    zip2 v25.2s, v23.2s, v25.2s
    sxtl v22.2d, v26.2s
    scvtf v22.2d, v22.2d
    sxtl v23.2d, v27.2s
    scvtf v23.2d, v23.2d
    sxtl v24.2d, v24.2s
    scvtf v24.2d, v24.2d
    sxtl v25.2d, v25.2s
    scvtf v25.2d, v25.2d
    fsub v26.2d, v22.2d, v16.2d
    fsub v27.2d, v23.2d, v17.2d
    fmul v28.2d, v27.2d, v20.2d
    fmls v28.2d, v26.2d, v21.2d
    fsub v30.2d, v24.2d, v16.2d
    fsub v31.2d, v25.2d, v17.2d
    fmul v29.2d, v31.2d, v20.2d
    fmls v29.2d, v30.2d, v21.2d
    fsub v24.2d, v24.2d, v22.2d
    fsub v25.2d, v25.2d, v23.2d
    fmul v30.2d, v25.2d, v26.2d
    fmls v30.2d, v24.2d, v27.2d
    fsub v26.2d, v18.2d, v22.2d
    fsub v27.2d, v19.2d, v23.2d
    fmul v31.2d, v27.2d, v24.2d
    fmls v31.2d, v26.2d, v25.2d
    fcmgt v22.2d, v28.2d, #0.0
    fcmgt v23.2d, v29.2d, #0.0
    fcmgt v24.2d, v30.2d, #0.0
    fcmgt v25.2d, v31.2d, #0.0
    eor v22.16b, v22.16b, v23.16b
    eor v24.16b, v24.16b, v25.16b
    and v22.16b, v22.16b, v24.16b
    orr v24.16b, v28.16b, v29.16b
    orr v25.16b, v30.16b, v31.16b
    orr v24.16b, v24.16b, v25.16b
    fcmeq v24.2d, v24.2d, #0.0
    orr v22.16b, v22.16b, v24.16b
    umaxp v23.4s, v22.4s, v22.4s
    fmov x12, d23
    cbnz x12, Lcross_hit2_found
    cbz x11, Lcross_blocks_next
    sub x12, x11, #1
    and x13, x11, x12
    cbnz x13, Lcross_blocks_hit_2
    b Lcross_blocks_hit
Lcross_hit2_found:
    fmov x12, d22
    cbz x12, Lcross_hit2_hi
    sub w12, w3, w23
    lsl w12, w12, #2
    mov x13, #1
    lsl x13, x13, x12
    orr x11, x11, x13
Lcross_hit2_hi:
    umov x12, v22.d[1]
    cbz x12, Lcross_blocks_hit
    sub w12, w2, w23
    lsl w12, w12, #2
    mov x13, #1
    lsl x13, x13, x12
    orr x11, x11, x13
Lcross_blocks_hit:
    rbit x3, x11
    clz x3, x3
    sub x12, x11, #1
    and x11, x11, x12
    add w3, w23, w3, lsr #2
    add x16, x8, x3, lsl #2
    ldr d22, [x16]
    add x16, x9, x3, lsl #2
    ldr d23, [x16]
    sxtl v22.2d, v22.2s
    scvtf v22.2d, v22.2d
    sxtl v23.2d, v23.2s
    scvtf v23.2d, v23.2d
    fsub v26.2d, v22.2d, v16.2d
    fsub v27.2d, v23.2d, v17.2d
    fmul v28.2d, v27.2d, v20.2d
    fmls v28.2d, v26.2d, v21.2d
    dup v24.2d, v22.d[0]
    dup v25.2d, v23.d[0]
    trn2 v22.2d, v22.2d, v18.2d
    trn2 v23.2d, v23.2d, v19.2d
    fsub v22.2d, v22.2d, v24.2d
    fsub v23.2d, v23.2d, v25.2d
    trn1 v24.2d, v26.2d, v22.2d
    trn1 v25.2d, v27.2d, v23.2d
    fmul v30.2d, v23.2d, v24.2d
    fmls v30.2d, v22.2d, v25.2d
    fcmgt v24.2d, v28.2d, #0.0
    fcmgt v25.2d, v30.2d, #0.0
    trn1 v26.2d, v24.2d, v25.2d
    trn2 v27.2d, v24.2d, v25.2d
    eor v26.16b, v26.16b, v27.16b
    uminv s26, v26.4s
    fmov w12, s26
    cbnz w12, Lcross_blocks_found
    orr v29.16b, v28.16b, v30.16b
    shl v29.2d, v29.2d, #1
    umaxv s29, v29.4s
    fmov w12, s29
    cbz w12, Lcross_blocks_found
    b Lcross_blocks_hit_next
Lcross_overlap:
    mov w12, #1
    str w12, [x28, #TC.errors]
Lcross_blocks_hit_next:
    cbnz x11, Lcross_blocks_hit
Lcross_blocks_next:
    cbnz x22, Lcross_blocks_edge
Lcross_blocks_done:
    ret
Lcross_blocks_found:
    add x16, x8, x0, lsl #2
    ldr w10, [x16]
    add x16, x8, x3, lsl #2
    ldr w1, [x16, #4]
    cmp w1, w10
    b.ne Lcross_really_found
    add x16, x9, x0, lsl #2
    ldr w15, [x16]
    add x16, x9, x3, lsl #2
    ldr w5, [x16, #4]
    cmp w5, w15
    b.eq Lcross_blocks_hit_next
Lcross_really_found:
    cbz w12, Lcross_overlap
    mov w21, w0
    ext v29.16b, v28.16b, v28.16b, #8
    ext v31.16b, v30.16b, v30.16b, #8
    fmov w13, s27
    umov w5, v27.s[2]
    and w13, w13, #2
    sub w13, w13, #1
    and w5, w5, #2
    sub w5, w5, #1
    fsub d22, d30, d31
    fdiv d22, d30, d22
    fsub d23, d28, d29
    fdiv d23, d28, d23
    fmadd d24, d22, d20, d16
    fmadd d25, d22, d21, d17
    fcvtns w12, d24
    fcvtns w1, d25
    ldr w0, [x28, #TC.nev]
    mov w10, #MAX_NODES
    sub w10, w10, #2
    cmp w0, w10
    b.hs too_complex
    add w10, w0, #1
    str w10, [x28, #TC.nev]
    add x16, x28, x0, lsl #2
    area_add x16, x16, NODE_X
    str w12, [x16]
    add x16, x28, x0, lsl #2
    area_add x16, x16, NODE_Y
    str w1, [x16]
    add x16, x28, x0, lsl #2
    area_add x16, x16, NODE_OUT
    str wzr, [x16]
    lsl w2, w0, #1
    add x16, x28, x2, lsl #2
    area_add x16, x16, EV_SIGN
    stp w5, w13, [x16]
    area x15, HEAD
    area x16, EV_T
    add x16, x16, x2, lsl #3
    stp d22, d23, [x16]
    area x16, EV_NEXT
    add x16, x16, x2, lsl #2
    ldr w12, [x15, x21, lsl #2]
    ldr w13, [x15, x3, lsl #2]
    stp w12, w13, [x16]
    str w2, [x15, x21, lsl #2]
    add w2, w2, #1
    str w2, [x15, x3, lsl #2]
    mov w0, w21
    b Lcross_blocks_hit_next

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
    str wzr, [x28, #TC.dropped]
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
    invoke trim_insets
Lresolve_cleared:
    invoke scan_blocks
    str wzr, [x28, #TC.errors]
    invoke find_crossings
    ldr x0, [x28, #TC.dst]
    str wzr, [x0, #SET.nc]
    mov w13, #16
    str w13, [x0, #SET.ns]
    ldr w12, [x28, #TC.normalizing]
    mov w13, #1
    cmp w12, #1
    b.ls Lresolve_forward
    str w13, [x28, #TC.normalizing]
Lresolve_forward:
    str w13, [x28, #TC.save + 36]
Lresolve_restart:
    mov w13, #1
    str w13, [x28, #TC.nchain]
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
    add x16, x8, x1, lsl #2
    ldp q2, q3, [x16]
    ldp q4, q5, [x16, #32]
    cmtst v2.4s, v2.4s, v2.4s
    cmtst v3.4s, v3.4s, v3.4s
    cmtst v4.4s, v4.4s, v4.4s
    cmtst v5.4s, v5.4s, v5.4s
    uzp1 v2.8h, v2.8h, v3.8h
    uzp1 v4.8h, v4.8h, v5.8h
    uzp1 v2.16b, v2.16b, v4.16b
    shrn v2.8b, v2.8h, #4
    fmov x0, d2
    ands x0, x0, #0x1111111111111111
    b.eq Lresolve_scan_next
Lresolve_scan_edge:
    rbit x2, x0
    clz x2, x2
    sub x12, x0, #1
    and x0, x0, x12
    add w2, w1, w2, lsr #2
    ldr w4, [x8, x2, lsl #2]
    str w4, [x10, x20, lsl #2]
    ldr w4, [x9, x4, lsl #2]
    cbnz w4, Lresolve_order
    str w2, [x11, x20, lsl #2]
    add w20, w20, #1
    cbnz x0, Lresolve_scan_edge
    b Lresolve_scan_next
Lresolve_order:
    invoke order_events
    cbnz x0, Lresolve_scan_edge
Lresolve_scan_next:
    add w1, w1, #16
    cmp w1, w23
    b.lo Lresolve_scan
    str w20, [x28, #TC.nseq]
    cbnz w20, Lresolve_cut
    ldr w12, [x28, #TC.save + 36]
    cbz w12, Lresolve_contour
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
    invoke Lresolve_reverse_contour
    b Lresolve_close
Lresolve_reverse_contour:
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
    ret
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
    ldr w12, [x28, #TC.save + 36]
    cmp w19, w12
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
    area x8, CH_N0
    str w4, [x8, x1, lsl #2]
    area x8, CH_N1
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
    cbnz w19, Lresolve_skipped
    ldr w12, [x28, #TC.normalizing]
    cmp w12, #1
    b.ne Lresolve_skipped
    ldr x12, [x28, #TC.offset]
    cbnz x12, Lresolve_skipped
    ldr w12, [x28, #TC.setRaw + SET.nc]
    cmp w12, #2
    b.lo Lresolve_skipped
    ldr w12, [x28, #TC.nseq]
    tbnz w12, #0, Lresolve_skipped
    mov w12, #2
    str w12, [x28, #TC.normalizing]
Lresolve_skipped:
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
    movz w13, #0x1, lsl #16
    movk w13, #0xff00, lsl #0
    cmp w5, w13
    b.hi too_complex
    area x8, CH_N0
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
    area x8, CH_N1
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
    b.ne Lresolve_finish
    ldr w12, [x28, #TC.track]
    cbz w12, Lresolve_finish
    ldr w12, [x28, #TC.med_role]
    cbnz w12, Lresolve_finish
    area x8, CH_HI
    ldr w12, [x8, x19, lsl #2]
    cmp w23, w12
    b.eq Lresolve_finish
    ldp x8, x9, [x5]
    add x8, x8, x0, lsl #2
    add x9, x9, x0, lsl #2
    ldr w10, [x8]
    ldr w11, [x9]
    ldp w12, w13, [x8, #4]
    ldp w14, w15, [x9, #4]
    sub w12, w12, w10
    sub w13, w13, w10
    sub w14, w14, w11
    sub w15, w15, w11
    smull x12, w12, w15
    smsubl x12, w13, w14, x12
    scvtf d0, x12
    fabs d0, d0
    ldr d1, [x24, #half]
    fmul d0, d0, d1
    ldr d1, [x24, #wall_area]
    fcmp d0, d1
    b.lt Lresolve_trace_next
Lresolve_finish:
    ldr w12, [x28, #TC.save + 36]
    cbnz w12, Lresolve_finalize
    add w1, w1, w0
    invoke Lresolve_reverse_contour
    sub w1, w1, w0
Lresolve_finalize:
    invoke close_contour
Lresolve_trace_next:
    add w19, w19, #1
    b Lresolve_trace_chain
Lresolve_done:
    ldr w12, [x28, #TC.normalizing]
    cmp w12, #2
    b.ne Lresolve_result
    mov w12, #3
    str w12, [x28, #TC.normalizing]
    str wzr, [x28, #TC.save + 36]
    ldr w1, [x28, #TC.nev]
    area x5, NODE_OUT
Lresolve_clear_out:
    str wzr, [x5], #4
    subs w1, w1, #1
    b.ne Lresolve_clear_out
    b Lresolve_restart
Lresolve_result:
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
    fmul d12, d10, d12
    fcmp d12, d8
    b.le Lstart_winding_gap_tail
    mov v8.16b, v12.16b
    fadd d14, d0, d2
    mov w4, w1
    mov w19, w0
Lstart_winding_gap_tail:
    add w1, w1, #1
    ldr w13, [x28, #TC.nseq]
    cmp w1, w13
    b.hs Lstart_winding_tail
    ldr w12, [x11, x1, lsl #2]
    cmp w0, w12
    b.eq Lstart_winding_gap_next
Lstart_winding_tail:
    fmov d0, #1.0
    fsub d12, d0, d2
    fmul d12, d12, d12
    fmul d10, d10, d12
    fcmp d10, d8
    b.le Lstart_winding_gap_next
    mov v8.16b, v10.16b
    fadd d14, d0, d2
    mov w4, w1
    mov w19, w0
Lstart_winding_gap_next:
    cmp w1, w13
    b.hs Lstart_winding_gap_done
    cmp w1, #64
    b.lo Lstart_winding_gap_event
Lstart_winding_gap_done:
    str x4, [sp, #-16]!
    str x22, [sp, #-16]!
    str x23, [sp, #-16]!
    mov w0, w19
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
    ldr w13, [x28, #TC.nseq]
    cmp w4, w13
    csel w1, w4, wzr, lo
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
.p2align 6
