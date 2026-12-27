nearest_vertex:
    cmp w22, #1
    b.ls Lnearest_vertex_wall
    cmp w22, #8
    b.ne Lnearest_vertex_done
Lnearest_vertex_wall:
    movi v0.2d, #0
    movi v1.2d, #0
    fcmp s24, s0
    b.eq Lnearest_vertex_done
    mov w1, w21
    sub w1, w1, #1
    ldr w0, [x8]
    ldr w13, [x8, x1, lsl #2]
    cmp w0, w13
    b.ne Lnearest_vertex_done
    ldr w0, [x9]
    ldr w13, [x9, x1, lsl #2]
    cmp w0, w13
    b.ne Lnearest_vertex_done
    mov x19, #-1
    mov w20, #0
Lnearest_vertex_scan:
    sub w1, w1, #1
    ldr w0, [x8, x1, lsl #2]
    ldr w13, [x28, #TC.posx]
    sub w0, w0, w13
    sxtw x0, w0
    mul x0, x0, x0
    ldr w2, [x9, x1, lsl #2]
    ldr w13, [x28, #TC.posy]
    sub w2, w2, w13
    sxtw x2, w2
    mul x2, x2, x2
    add x0, x0, x2
    cmp x0, x19
    csel x19, x0, x19, lo
    csel w20, w1, w20, lo
    cbnz w1, Lnearest_vertex_scan
    mov w2, #0
    cbz w20, Lnearest_vertex_done
    sub w19, w21, #1
Lnearest_vertex_copy:
    add w0, w4, w20
    add x16, x28, x0
    movz x17, #0xaa40, lsl #0
    movk x17, #0x1d8e, lsl #16
    add x16, x16, x17
    ldrb w0, [x16]
    add x16, x28, x1
    movz x17, #0x8bc0, lsl #0
    movk x17, #0x1fc3, lsl #16
    add x16, x16, x17
    strb w0, [x16]
    ldr w0, [x8, x20, lsl #2]
    add x16, x28, x1, lsl #2
    movz x17, #0x6940, lsl #0
    movk x17, #0x1ec3, lsl #16
    add x16, x16, x17
    str w0, [x16]
    ldr w0, [x9, x20, lsl #2]
    add x16, x28, x1, lsl #2
    movz x17, #0x7a80, lsl #0
    movk x17, #0x1f43, lsl #16
    add x16, x16, x17
    str w0, [x16]
    add w20, w20, #1
    cmp w20, w19
    csel w20, w2, w20, eq
    add w1, w1, #1
    cmp w1, w21
    b.lo Lnearest_vertex_copy
    area x8, MD_X
    area x9, MD_Y
Lnearest_vertex_done:
    ret
