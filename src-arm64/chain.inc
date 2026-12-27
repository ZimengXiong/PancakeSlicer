close_contour:
    add w2, w0, w1
    ldr x8, [x5]
    ldr w9, [x8, x0, lsl #2]
    str w9, [x8, x2, lsl #2]
    add x16, x8, x2, lsl #2
    ldr w9, [x16, #-4]
    add x16, x8, x0, lsl #2
    str w9, [x16, #-4]
    ldr x8, [x5, #SET.y]
    ldr w9, [x8, x0, lsl #2]
    str w9, [x8, x2, lsl #2]
    add x16, x8, x2, lsl #2
    ldr w9, [x16, #-4]
    add x16, x8, x0, lsl #2
    str w9, [x16, #-4]
    ldr w9, [x5, #SET.nc]
    ldr x8, [x5, #SET.cs]
    str w0, [x8, x9, lsl #2]
    ldr x8, [x5, #SET.cn]
    str w1, [x8, x9, lsl #2]
    add w9, w9, #1
    str w9, [x5, #SET.nc]
    add w0, w2, #17
    mov w13, #-16
    and w0, w0, w13
    str w0, [x5, #SET.ns]
    mov w13, #0x1ff00
    cmp w0, w13
    b.ls Lclose_contour_done
    add x13, x28, #TC.setA
    cmp x5, x13
    b.ne too_complex
    mov w13, #0x3ff00
    cmp w0, w13
    b.hi too_complex
Lclose_contour_done:
    ret

too_complex:
    address x4, x25, loc202_message
    b die

chain_layer:
    ldr w0, [x28, #TC.layer]
    ldr x8, [x25, #layer_first]
    ldr x4, [x8, x0, lsl #3]
    add x16, x8, x0, lsl #3
    ldr x1, [x16, #8]
    sub x1, x1, x4
    ldr x13, [x25, #layer_shift]
    ldr x13, [x13, x0, lsl #3]
    add x4, x13, x4, lsl #2
    str wzr, [x28, #TC.setA + SET.nc]
    mov w13, #16
    str w13, [x28, #TC.setA + SET.ns]
    cbnz w1, Lchain_layer_some
    ret
Lchain_layer_some:
    mov w13, #SEG_LIMIT
    cmp w1, w13
    b.hi too_complex
    mov w21, w1
    ldr w0, [x28, #TC.layer]
    area x5, SEGS
    invoke cut_layer
    area x4, SEGS
    lsl w0, w21, #2
    sub w0, w0, #1
    orr w0, w0, #63
    clz w0, w0
    add w23, w0, #32
    mov w1, #1
    neg w0, w0
    lsl w1, w1, w0
    area x8, LINK_TABLE
    area x10, SUCC
    area x15, UNLINKED
    movi v0.2d, #0
    mov x5, x8
Lchain_layer_clear:
    stp q0, q0, [x5], #32
    stp q0, q0, [x5], #32
    subs w1, w1, #16
    b.ne Lchain_layer_clear
    movz x19, #0x7c15
    movk x19, #0x7f4a, lsl #16
    movk x19, #0x79b9, lsl #32
    movk x19, #0x9e37, lsl #48
    sub x16, x4, #16
    sub x14, x10, #4
    add x17, x4, x21, lsl #4
    mov x5, x17
    mov w1, w21
Lchain_layer_insert:
    ldp x0, x13, [x5, #-16]!
    cmp x0, x13
    b.eq Lchain_layer_insert_next
    mul x0, x0, x19
    lsr x2, x0, x23
    ldr w12, [x8, x2, lsl #2]
    str w1, [x8, x2, lsl #2]
    str w12, [x14, x1, lsl #2]
Lchain_layer_insert_next:
    subs w1, w1, #1
    b.ne Lchain_layer_insert
    mov w20, #0
Lchain_layer_link:
    ldp x13, x11, [x5]
    mov w0, #-2
    cmp x11, x13
    b.eq Lchain_layer_link_store
    mul x12, x11, x19
    lsr x2, x12, x23
    add x2, x8, x2, lsl #2
Lchain_layer_link_try:
    ldr w0, [x2]
    cbz w0, Lchain_layer_link_absent
    add x13, x16, x0, lsl #4
    ldr w12, [x14, x0, lsl #2]
    ldr x13, [x13]
    cmp x13, x11
    b.ne Lchain_layer_link_other
    str w12, [x2]
Lchain_layer_link_store:
    lsl w0, w0, #4
    str w0, [x5, #8]
Lchain_layer_link_next:
    add x5, x5, #16
    cmp x5, x17
    b.lo Lchain_layer_link
    b Lchain_layer_linked
Lchain_layer_link_other:
    add x2, x14, x0, lsl #2
    b Lchain_layer_link_try
Lchain_layer_link_absent:
    sub x0, x5, x4
    lsr w0, w0, #4
    str w0, [x15, x20, lsl #2]
    add w20, w20, #1
    b Lchain_layer_link_next
Lchain_layer_linked:
    str wzr, [x28, #TC.nopen]
    str wzr, [x28, #TC.nopenpt]
    cbz w20, Lchain_layer_closed_fast
    add x16, x25, #repairs
    mov w12, #1
    stadd w12, [x16]
    add x5, x4, #8
    mov w1, #0
Lchain_layer_successors:
    ldr w0, [x5], #16
    asr w0, w0, #4
    str w0, [x10, x1, lsl #2]
    add w1, w1, #1
    cmp w1, w21
    b.lo Lchain_layer_successors
Lchain_layer_unlinked:
    subs w20, w20, #1
    ldr w0, [x15, x20, lsl #2]
    str wzr, [x10, x0, lsl #2]
    b.ne Lchain_layer_unlinked
    invoke collect_open
Lchain_layer_closed:
    mov w19, #0
    mov w14, #-2
    ldr x22, [x28, #TC.setA + SET.x]
    ldr x23, [x28, #TC.setA + SET.y]
    area x10, SUCC
Lchain_layer_loop:
    ldr w0, [x10, x19, lsl #2]
    cmp w0, #0
    b.le Lchain_layer_loop_next
    ldr w20, [x28, #TC.setA + SET.ns]
    add w1, w20, w21
    mov w13, #0x7ff00
    cmp w1, w13
    b.hi too_complex
    mov w1, w20
    mov w0, w19
Lchain_layer_point:
    ldr w2, [x10, x0, lsl #2]
    cmp w2, w14
    b.eq Lchain_layer_loop_end
    str w14, [x10, x0, lsl #2]
    add x16, x4, x0, lsl #4
    ldp w8, w9, [x16]
    str w8, [x22, x1, lsl #2]
    str w9, [x23, x1, lsl #2]
    add w1, w1, #1
    sub w0, w2, #1
    b Lchain_layer_point
Lchain_layer_loop_end:
    sub w1, w1, w20
    cmp w1, #3
    b.lo Lchain_layer_loop_next
    mov w0, w20
    add x5, x28, #TC.setA
    invoke close_contour
Lchain_layer_loop_next:
    add w19, w19, #1
    cmp w19, w21
    b.lo Lchain_layer_loop
    ldr w12, [x28, #TC.nopen]
    cbnz w12, join_open
    ret

Lchain_layer_closed_fast:
    mov x19, x4
    mov w14, #-32
    sub x10, x4, #16
    ldr x22, [x28, #TC.setA + SET.x]
    ldr x23, [x28, #TC.setA + SET.y]
Lchain_layer_fast_loop:
    ldr w2, [x19, #8]
    cmp w2, #0
    b.le Lchain_layer_fast_next
    ldr w20, [x28, #TC.setA + SET.ns]
    add w1, w20, w21
    mov w13, #0x7ff00
    cmp w1, w13
    b.hi too_complex
    mov w1, w20
    mov x3, x19
Lchain_layer_fast_point:
    ldp w8, w9, [x3]
    str w14, [x3, #8]
    add x3, x10, x2
    ldr w2, [x3, #8]
    str w8, [x22, x1, lsl #2]
    str w9, [x23, x1, lsl #2]
    add w1, w1, #1
    cmp w2, #0
    b.gt Lchain_layer_fast_point
    sub w1, w1, w20
    cmp w1, #3
    b.lo Lchain_layer_fast_next
    mov w0, w20
    add x5, x28, #TC.setA
    invoke close_contour
Lchain_layer_fast_next:
    add x19, x19, #16
    cmp x19, x17
    b.lo Lchain_layer_fast_loop
    ret

collect_open:
    area x9, PRED
    area x10, SUCC
    movi v0.2d, #0
    mov x5, x9
    add w1, w21, #63
    lsr w1, w1, #6
Lcollect_open_clear:
    stp q0, q0, [x5], #32
    stp q0, q0, [x5], #32
    subs w1, w1, #1
    b.ne Lcollect_open_clear
    mov x5, x10
    mov w1, w21
    mov w13, #1
Lcollect_open_pred:
    ldr w0, [x5], #4
    cmp w0, #0
    b.le Lcollect_open_pred_next
    add x12, x9, x0
    strb w13, [x12, #-1]
Lcollect_open_pred_next:
    subs w1, w1, #1
    b.ne Lcollect_open_pred
    mov w19, #0
    mov w5, #0
    mov w20, #0
Lcollect_open_head:
    ldrb w12, [x9, x19]
    cbnz w12, Lcollect_open_next
    ldr w12, [x10, x19, lsl #2]
    mov w13, #-2
    cmp w12, w13
    b.eq Lcollect_open_next
    area x0, OPEN_S
    str w20, [x0, x5, lsl #2]
    mov w0, w19
    mov w23, w20
Lcollect_open_point:
    ldr w2, [x10, x0, lsl #2]
    mov w13, #-2
    str w13, [x10, x0, lsl #2]
    lsl x0, x0, #4
    ldr x8, [x4, x0]
    add x16, x4, x0
    ldr x11, [x16, #8]
    area x1, OPEN_X
    str w8, [x1, x20, lsl #2]
    lsr x8, x8, #32
    area x1, OPEN_Y
    str w8, [x1, x20, lsl #2]
    add w20, w20, #1
    sub w0, w2, #1
    cmp w2, #0
    b.gt Lcollect_open_point
    area x1, OPEN_X
    str w11, [x1, x20, lsl #2]
    lsr x11, x11, #32
    area x1, OPEN_Y
    str w11, [x1, x20, lsl #2]
    add w20, w20, #1
    mov w0, w20
    sub w0, w0, w23
    area x1, OPEN_C
    str w0, [x1, x5, lsl #2]
    add w5, w5, #1
Lcollect_open_next:
    add w19, w19, #1
    cmp w19, w21
    b.lo Lcollect_open_head
    str w5, [x28, #TC.nopen]
    str w20, [x28, #TC.nopenpt]
    ret

chain_length:
    str x8, [sp, #-16]!
    str x9, [sp, #-16]!
    ldr x8, [x28, #TC.setA + SET.x]
    ldr x9, [x28, #TC.setA + SET.y]
    movi v10.2d, #0
    movi v11.2d, #0
    mov w0, w20
    ldr s12, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v12.s}[1], [x16]
    sxtl v12.2d, v12.2s
    scvtf v12.2d, v12.2d
Lchain_length_step:
    add w0, w0, #1
    cmp w0, w5
    b.hs Lchain_length_done
    ldr s14, [x8, x0, lsl #2]
    add x16, x9, x0, lsl #2
    ld1 {v14.s}[1], [x16]
    sxtl v14.2d, v14.2s
    scvtf v14.2d, v14.2d
    fsub v12.2d, v14.2d, v12.2d
    fmul v12.2d, v12.2d, v12.2d
    faddp v12.2d, v12.2d, v12.2d
    fsqrt d12, d12
    fadd d10, d10, d12
    mov v12.16b, v14.16b
    b Lchain_length_step
Lchain_length_done:
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    ret

join_open:
    area x8, OPEN_S
    area x9, OPEN_C
    area x10, OPEN_X
    area x11, OPEN_Y
    mov w19, #0
Ljoin_open_chain:
    ldr w12, [x9, x19, lsl #2]
    cbz w12, Ljoin_open_next
    ldr w20, [x28, #TC.setA + SET.ns]
    ldr w0, [x28, #TC.nopenpt]
    add w0, w0, w20
    mov w13, #0x7ff00
    cmp w0, w13
    b.hi too_complex
    mov w5, w20
    ldr w0, [x8, x19, lsl #2]
    ldr s2, [x10, x0, lsl #2]
    add x16, x11, x0, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    mov w1, w19
    mov w22, #0
Ljoin_open_append:
    ldr w4, [x8, x1, lsl #2]
    ldr w2, [x9, x1, lsl #2]
    str wzr, [x9, x1, lsl #2]
    mov w23, #1
    cbz w22, Ljoin_open_copy
    add w4, w4, w2
    sub w4, w4, #1
    negs w23, w23
Ljoin_open_copy:
    ldr w0, [x10, x4, lsl #2]
    ldr x21, [x28, #TC.setA + SET.x]
    str w0, [x21, x5, lsl #2]
    ldr w0, [x11, x4, lsl #2]
    ldr x21, [x28, #TC.setA + SET.y]
    str w0, [x21, x5, lsl #2]
    add w4, w4, w23
    add w5, w5, #1
    subs w2, w2, #1
    b.ne Ljoin_open_copy
    sub w4, w4, w23
    ldr s4, [x10, x4, lsl #2]
    add x16, x11, x4, lsl #2
    ld1 {v4.s}[1], [x16]
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    fsub v6.2d, v2.2d, v4.2d
    fmul v6.2d, v6.2d, v6.2d
    faddp v6.2d, v6.2d, v6.2d
    mov w1, #-1
    add w2, w19, #1
Ljoin_open_search:
    ldr w13, [x28, #TC.nopen]
    cmp w2, w13
    b.hs Ljoin_open_found
    ldr w12, [x9, x2, lsl #2]
    cbz w12, Ljoin_open_search_next
    ldr w0, [x8, x2, lsl #2]
    mov w23, #0
Ljoin_open_test_end:
    ldr s8, [x10, x0, lsl #2]
    add x16, x11, x0, lsl #2
    ld1 {v8.s}[1], [x16]
    sxtl v8.2d, v8.2s
    scvtf v8.2d, v8.2d
    fsub v8.2d, v8.2d, v4.2d
    fmul v8.2d, v8.2d, v8.2d
    faddp v8.2d, v8.2d, v8.2d
    fcmp d8, d6
    b.ge Ljoin_open_other_end
    mov v6.16b, v8.16b
    mov w1, w2
    mov w22, w23
Ljoin_open_other_end:
    cbnz w23, Ljoin_open_search_next
    add w23, w23, #1
    ldr w13, [x9, x2, lsl #2]
    add w0, w0, w13
    sub w0, w0, #1
    b Ljoin_open_test_end
Ljoin_open_search_next:
    add w2, w2, #1
    b Ljoin_open_search
Ljoin_open_found:
    ldr d29, [x24, #gap_limit2]
    fcmp d6, d29
    b.le Ljoin_open_near
    invoke chain_length
    fmul d10, d10, d10
    fcmp d6, d10
    b.gt Ljoin_open_lost
Ljoin_open_near:
    cmp w1, #0
    b.pl Ljoin_open_append
Ljoin_open_close:
    mov w1, w5
    sub w1, w1, w20
    cmp w1, #3
    b.lo Ljoin_open_lost
    mov w0, w20
    add x5, x28, #TC.setA
    str x8, [sp, #-16]!
    str x9, [sp, #-16]!
    invoke close_contour
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    b Ljoin_open_next
Ljoin_open_lost:
    add x16, x25, #lost_chains
    mov w12, #1
    stadd w12, [x16]
Ljoin_open_next:
    add w19, w19, #1
    ldr w13, [x28, #TC.nopen]
    cmp w19, w13
    b.lo Ljoin_open_chain
    ret
.p2align 6
