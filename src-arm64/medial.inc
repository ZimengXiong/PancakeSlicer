medial:
    ldr w12, [x28, #TC.dropped]
    cmp w12, #0
    b.ne Lmedial_work
    ret
Lmedial_work:
    add x16, x28, #TC.src
    ldr x4, [x16]
    address x19, x28, SRC_BLOCKS
    invoke make_blocks
    str wzr, [x28, #TC.nmed]
    str wzr, [x28, #TC.med_start]
    mov w13, #-1
    str w13, [x28, #TC.md_hit]
    add x16, x28, #TC.md_max
    ldr d0, [x16]
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    ldr d29, [x24, #tie_reach]
    fsub d2, d0, d29
    ldr d29, [x24, #tie_reach]
    fadd d0, d0, d29
    add x16, x28, #TC.md_rmax
    str d0, [x16]
    add x16, x28, #TC.md_tie
    str d2, [x16]
    str wzr, [x28, #TC.nblocks_core]
    str wzr, [x28, #TC.contour]
Lmedial_contour:
    ldr w0, [x28, #TC.contour]
    add x16, x28, #TC.src
    ldr x4, [x16]
    ldr w13, [x4, #SET.nc]
    cmp w0, w13
    b.hs Lmedial_done
    ldr w12, [x28, #TC.contour]
    add w12, w12, #1
    str w12, [x28, #TC.contour]
    ldr x8, [x4, #SET.cs]
    ldr x9, [x4, #SET.cn]
    ldr w22, [x8, x0, lsl #2]
    ldr w23, [x9, x0, lsl #2]
    add w23, w23, w22
    str w22, [x28, #TC.lo]
    str w23, [x28, #TC.hi]
    ldr w0, [x28, #TC.npath]
    str w0, [x28, #TC.save + 40]
    ldr x0, [x24, #plus_inf_d]
    add x16, x28, #TC.md_since
    str x0, [x16]
    mov w21, w22
Lmedial_edge:
    area x8, FLAG
    ldrb w12, [x8, x21]
    mov w13, #1
    tst w12, w13
    b.ne Lmedial_flagged
    invoke flush_medial
    ldr x0, [x24, #plus_inf_d]
    add x16, x28, #TC.md_since
    str x0, [x16]
    area x8, FLAG
    add x16, x8, x21
    ldp q0, q1, [x16]
    cmtst v0.16b, v0.16b, v0.16b
    cmtst v1.16b, v1.16b, v1.16b
    shrn v0.8b, v0.8h, #4
    shrn v1.8b, v1.8h, #4
    fmov x0, d0
    fmov x2, d1
    rbit x0, x0
    rbit x2, x2
    clz x2, x2
    cmp x0, #0
    clz x0, x0
    add x2, x2, #64
    csel x2, x2, x0, eq
    lsr w2, w2, #2
    add w21, w21, w2
    cmp w21, w23
    b.lo Lmedial_edge
    b Lmedial_contour_end
Lmedial_flagged:
    invoke sample_edge
    add w21, w21, #1
    cmp w21, w23
    b.lo Lmedial_edge
Lmedial_contour_end:
    invoke flush_medial
    ldr w0, [x28, #TC.npath]
    ldr w13, [x28, #TC.save + 40]
    cmp w0, w13
    b.ne Lmedial_contour
    ldr w12, [x28, #TC.med_role]
    cmp w12, #0
    b.ne Lmedial_contour
    invoke emit_dot
    b Lmedial_contour
Lmedial_done:
    ret

emit_dot:
    add x16, x28, #TC.src
    ldr x4, [x16]
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    mov w1, w22
    add x16, x24, #int_max
    ld1r {v0.4s}, [x16]
    add x16, x24, #int_min
    ld1r {v2.4s}, [x16]
    movi v10.2d, #0
    movi v11.2d, #0
    ldr s8, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ld1 {v8.s}[1], [x16]
    sxtl v8.2d, v8.2s
    scvtf v8.2d, v8.2d
Lemit_dot_point:
    ldr s4, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ld1 {v4.s}[1], [x16]
    smin v0.4s, v0.4s, v4.4s
    smax v2.4s, v2.4s, v4.4s
    ldr s12, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ld1 {v12.s}[1], [x16]
    sxtl v12.2d, v12.2s
    scvtf v12.2d, v12.2d
    add w1, w1, #1
    ldr s14, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ld1 {v14.s}[1], [x16]
    sxtl v14.2d, v14.2s
    scvtf v14.2d, v14.2d
    fsub v12.2d, v12.2d, v8.2d
    fsub v14.2d, v14.2d, v8.2d
    ext v14.16b, v14.16b, v14.16b, #8
    fmul v12.2d, v12.2d, v14.2d
    dup v29.2d, v12.d[1]
    fsub d12, d12, d29
    dup v12.2d, v12.d[0]
    fadd d10, d10, d12
    cmp w1, w23
    b.lo Lemit_dot_point
    ldr d29, [x24, #half]
    fmul d10, d10, d29
    ldr d29, [x24, #dot_area]
    fcmp d10, d29
    b.lt Lemit_dot_done
    sub v4.4s, v2.4s, v0.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    zip2 v6.2d, v4.2d, v4.2d
    fmaxnm d12, d4, d6
    fminnm d14, d4, d6
    ldr d29, [x24, #dot_size]
    fcmp d12, d29
    b.gt Lemit_dot_done
    ldr d29, [x24, #dot_width]
    fmaxnm d14, d14, d29
    fdiv d16, d10, d14
    ldr d29, [x24, #dot_length]
    fmaxnm d16, d16, d29
    ldr d29, [x24, #half]
    fmul d16, d16, d29
    fcvtns w2, d16
    mov w10, #0
    fcmp d4, d6
    cset w10, ge
    negs w10, w10
    mov w11, w10
    mvn w11, w11
    and w10, w10, w2
    and w11, w11, w2
    add v0.4s, v0.4s, v2.4s
    sshr v0.4s, v0.4s, #1
    fmov w0, s0
    umov w1, v0.s[1]
    ldr d29, [x24, #per_unit]
    fmul d14, d14, d29
    fcvt s14, d14
    ldr w4, [x28, #TC.npoint]
    area x5, PV_X
    mov x8, x0
    sub w0, w0, w10
    str w0, [x5, x4, lsl #2]
    add w0, w8, w10
    add x16, x5, x4, lsl #2
    str w0, [x16, #4]
    area x5, PV_Y
    mov w0, w1
    sub w0, w0, w11
    str w0, [x5, x4, lsl #2]
    add w0, w1, w11
    add x16, x5, x4, lsl #2
    str w0, [x16, #4]
    area x5, PV_W
    str s14, [x5, x4, lsl #2]
    add x16, x5, x4, lsl #2
    str s14, [x16, #4]
    mov w2, #2
    mov w1, #0
    movi v0.2d, #0
    movi v1.2d, #0
    invoke add_path
Lemit_dot_done:
    ret

add_path:
    ldr w0, [x28, #TC.npath]
    area x5, PA_S
    str w4, [x5, x0, lsl #2]
    area x5, PA_C
    str w2, [x5, x0, lsl #2]
    area x5, PA_R
    str w1, [x5, x0, lsl #2]
    area x5, PA_W
    str s0, [x5, x0, lsl #2]
    add w0, w0, #1
    str w0, [x28, #TC.npath]
    add w4, w4, w2
    str w4, [x28, #TC.npoint]
    movz w13, #0xffc0, lsl #0
    movk w13, #0x3, lsl #16
    cmp w0, w13
    b.hi too_complex
    movz w13, #0x1c, lsl #16
    cmp w4, w13
    b.hi too_complex
    ret

sample_edge:
    area x0, LEN
    ldr d0, [x0, x21, lsl #3]
    ldr d29, [x24, #medial_step]
    fcmp d0, d29
    b.gt Lsample_edge_many
    add x16, x28, #TC.md_since
    ldr d29, [x16]
    fadd d2, d0, d29
    add x16, x28, #TC.md_since
    str d2, [x16]
    ldr d29, [x24, #medial_space]
    fcmp d2, d29
    b.lt Lsample_edge_skip
    add x16, x28, #TC.md_since
    str xzr, [x16]
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    invoke ball
    cmp w0, #0
    b.eq Lsample_edge_reject
    b push_medial
Lsample_edge_reject:
    b flush_medial
Lsample_edge_skip:
    ret
Lsample_edge_many:
    ldr x1, [x24, #plus_inf_d]
    add x16, x28, #TC.md_since
    str x1, [x16]
    area x0, DROP_LO
    area x1, DROP_HI
    ldr s29, [x0, x21, lsl #2]
    fcvt d2, s29
    ldr s29, [x1, x21, lsl #2]
    fcvt d4, s29
    ldr d29, [x24, #drop_margin]
    fsub d2, d2, d29
    ldr d29, [x24, #drop_margin]
    fadd d4, d4, d29
    ldr d8, [x24, #corner_inset]
    fsub d0, d0, d8
    fmaxnm d2, d2, d8
    fminnm d4, d4, d0
    fsub d4, d4, d2
    fcmp d4, d8
    b.le Lsample_edge_skip
    add x16, x28, #TC.sm_lo
    str d2, [x16]
    ldr d29, [x24, #medial_step]
    fdiv d2, d4, d29
    frintp d2, d2
    fcvtzs w20, d2
    fdiv d4, d4, d2
    add x16, x28, #TC.sm_step
    str d4, [x16]
    str w20, [x28, #TC.sm_count]
    str wzr, [x28, #TC.sm_k]
    mov w13, #8
    str w13, [x28, #TC.sm_try]
    mov w0, #0
    invoke Lsample_edge_at
    str w0, [x28, #TC.sm_state]
    cmp w0, #0
    b.ne Lsample_edge_first_in
    invoke flush_medial
    b Lsample_edge_chunk
Lsample_edge_first_in:
    invoke push_medial
    add x16, x28, #TC.cx
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_last
    stp q0, q1, [x16]
Lsample_edge_chunk:
    ldr w0, [x28, #TC.sm_count]
    ldr w13, [x28, #TC.sm_k]
    subs w0, w0, w13
    b.le Lsample_edge_skip
    ldr w1, [x28, #TC.sm_try]
    cmp w0, w1
    csel w0, w1, w0, hi
    str w0, [x28, #TC.sm_left]
    cmp w0, #1
    b.eq Lsample_edge_fine
    ldr w12, [x28, #TC.sm_state]
    cmp w12, #0
    b.eq Lsample_edge_fine
    ldr w12, [x28, #TC.contact]
    cmp w12, #0
    b.lt Lsample_edge_fine
    ldr w1, [x28, #TC.contact]
    str w1, [x28, #TC.sm_contact]
    add x16, x28, #TC.sm_last
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_from
    stp q0, q1, [x16]
    ldr w13, [x28, #TC.sm_k]
    add w0, w0, w13
    invoke Lsample_edge_at
    add x16, x28, #TC.sm_from
    ldp q0, q1, [x16]
    cmp w0, #0
    b.eq Lsample_edge_uneven
    ldr w1, [x28, #TC.contact]
    ldr w13, [x28, #TC.sm_contact]
    cmp w1, w13
    b.ne Lsample_edge_uneven
    ldr w12, [x28, #TC.md_dup]
    cmp w12, #0
    b.eq Lsample_edge_stretch
    add x16, x28, #TC.cx
    ldr d29, [x16]
    fcvtns w0, d29
    add x16, x28, #TC.cy
    ldr d29, [x16]
    fcvtns w1, d29
    invoke near_scan
    b.hs Lsample_edge_reload
    invoke nearest_hit
    str w2, [x28, #TC.md_hit]
    ldr w0, [x28, #TC.sm_left]
    ldr w12, [x28, #TC.sm_k]
    add w12, w12, w0
    str w12, [x28, #TC.sm_k]
    b Lsample_edge_stretched
Lsample_edge_reload:
    add x16, x28, #TC.sm_from
    ldp q0, q1, [x16]
Lsample_edge_stretch:
    add x16, x28, #TC.cx
    ldp q2, q3, [x16]
    fsub v2.2d, v2.2d, v0.2d
    fsub v3.2d, v3.2d, v1.2d
    ldr w12, [x28, #TC.sm_left]
    scvtf d4, w12
    dup v4.2d, v4.d[0]
    mov v5.16b, v4.16b
    fdiv v2.2d, v2.2d, v4.2d
    fdiv v3.2d, v3.2d, v5.2d
    add x16, x28, #TC.sm_slope
    stp q2, q3, [x16]
Lsample_edge_even:
    add x16, x28, #TC.sm_from
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_slope
    ldp q28, q29, [x16]
    fadd v0.2d, v0.2d, v28.2d
    fadd v1.2d, v1.2d, v29.2d
    add x16, x28, #TC.sm_from
    stp q0, q1, [x16]
    add x16, x28, #TC.cx
    stp q0, q1, [x16]
    invoke push_medial
    ldr w12, [x28, #TC.sm_k]
    add w12, w12, #1
    str w12, [x28, #TC.sm_k]
    ldr w12, [x28, #TC.sm_left]
    subs w12, w12, #1
    str w12, [x28, #TC.sm_left]
    b.ne Lsample_edge_even
Lsample_edge_stretched:
    ldr w1, [x28, #TC.sm_contact]
    str w1, [x28, #TC.contact]
    add x16, x28, #TC.cx
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_last
    stp q0, q1, [x16]
    ldr w0, [x28, #TC.sm_try]
    add w0, w0, w0
    mov w1, #8
    cmp w0, w1
    csel w0, w1, w0, hi
    str w0, [x28, #TC.sm_try]
    b Lsample_edge_chunk
Lsample_edge_uneven:
    add x16, x28, #TC.sm_last
    stp q0, q1, [x16]
    ldr w1, [x28, #TC.sm_contact]
    str w1, [x28, #TC.contact]
    ldr w12, [x28, #TC.sm_left]
    lsr w12, w12, #1
    str w12, [x28, #TC.sm_left]
    ldr w0, [x28, #TC.sm_left]
    str w0, [x28, #TC.sm_try]
    cmp w0, #1
    b.hi Lsample_edge_chunk
Lsample_edge_fine:
    ldr w0, [x28, #TC.sm_k]
    add w0, w0, #1
    str w0, [x28, #TC.sm_k]
    invoke Lsample_edge_at
    ldr w1, [x28, #TC.sm_state]
    str w0, [x28, #TC.sm_state]
    cmp w0, #0
    b.eq Lsample_edge_rejected
    cmp w1, #0
    b.ne Lsample_edge_take
    add x16, x28, #TC.cx
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_best
    stp q0, q1, [x16]
    add x16, x28, #TC.sm_from
    stp q0, q1, [x16]
    ldr w0, [x28, #TC.contact]
    str w0, [x28, #TC.sm_contact]
    mov w0, #1
    invoke bisect
    invoke push_medial
    add x16, x28, #TC.sm_from
    ldp q0, q1, [x16]
    add x16, x28, #TC.cx
    stp q0, q1, [x16]
    ldr w0, [x28, #TC.sm_contact]
    str w0, [x28, #TC.contact]
Lsample_edge_take:
    invoke push_medial
    add x16, x28, #TC.cx
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_last
    stp q0, q1, [x16]
    b Lsample_edge_fine_next
Lsample_edge_rejected:
    cmp w1, #0
    b.eq Lsample_edge_drop
    add x16, x28, #TC.sm_last
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_best
    stp q0, q1, [x16]
    mov w0, #0
    invoke bisect
    invoke push_medial
Lsample_edge_drop:
    invoke flush_medial
    mov w13, #-1
    str w13, [x28, #TC.contact]
Lsample_edge_fine_next:
    ldr w12, [x28, #TC.sm_left]
    subs w12, w12, #1
    str w12, [x28, #TC.sm_left]
    b.ne Lsample_edge_fine
    mov w13, #2
    str w13, [x28, #TC.sm_try]
    ldr w12, [x28, #TC.sm_state]
    cmp w12, #0
    b.ne Lsample_edge_chunk
    mov w13, #8
    str w13, [x28, #TC.sm_try]
    b Lsample_edge_chunk
Lsample_edge_at:
    scvtf d0, w0
    add x16, x28, #TC.sm_step
    ldr d29, [x16]
    fmul d0, d0, d29
    add x16, x28, #TC.sm_lo
    ldr d29, [x16]
    fadd d0, d0, d29
    add x16, x28, #TC.sm_t
    str d0, [x16]
    b ball

bisect:
    add x16, x28, #TC.sm_t
    ldr d2, [x16]
    add x16, x28, #TC.sm_step
    ldr d29, [x16]
    fsub d4, d2, d29
    cmp w0, #0
    b.eq Lbisect_set
    mov v6.16b, v2.16b
    mov v2.16b, v4.16b
    mov v4.16b, v6.16b
Lbisect_set:
    add x16, x28, #TC.sm_in
    str d4, [x16]
    add x16, x28, #TC.sm_out
    str d2, [x16]
    mov w13, #3
    str w13, [x28, #TC.sm_steps]
Lbisect_step:
    add x16, x28, #TC.sm_in
    ldr d0, [x16]
    add x16, x28, #TC.sm_out
    ldr d29, [x16]
    fadd d0, d0, d29
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    add x16, x28, #TC.sm_mid
    str d0, [x16]
    invoke ball
    add x16, x28, #TC.sm_mid
    ldr d0, [x16]
    cmp w0, #0
    b.eq Lbisect_outside
    add x16, x28, #TC.sm_in
    str d0, [x16]
    add x16, x28, #TC.cx
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_best
    stp q0, q1, [x16]
    b Lbisect_next
Lbisect_outside:
    add x16, x28, #TC.sm_out
    str d0, [x16]
Lbisect_next:
    ldr w12, [x28, #TC.sm_steps]
    subs w12, w12, #1
    str w12, [x28, #TC.sm_steps]
    b.ne Lbisect_step
    add x16, x28, #TC.sm_best
    ldp q0, q1, [x16]
    add x16, x28, #TC.cx
    stp q0, q1, [x16]
    ret

ball:
    add x16, x28, #TC.src
    ldr x4, [x16]
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    area x10, UX
    area x11, UY
    ldr d2, [x10, x21, lsl #3]
    ldr d4, [x11, x21, lsl #3]
    ldr w12, [x8, x21, lsl #2]
    scvtf d6, w12
    ldr w12, [x9, x21, lsl #2]
    scvtf d8, w12
    fmadd d6, d0, d2, d6
    fmadd d8, d0, d4, d8
    ldr q12, [x24, #sign_both]
    eor v10.16b, v4.16b, v12.16b
    add x16, x28, #TC.px
    str d6, [x16]
    add x16, x28, #TC.py
    str d8, [x16]
    add x16, x28, #TC.nx
    str d10, [x16]
    add x16, x28, #TC.ny
    str d2, [x16]
    fcvtns w0, d6
    fcvtns w1, d8
    address x16, x28, SCRATCH+128
    str w0, [x16]
    address x16, x28, SCRATCH+132
    str w1, [x16]
    fcvt s24, d10
    fcvt s26, d2
    dup v24.4s, v24.s[0]
    mov v25.16b, v24.16b
    dup v26.4s, v26.s[0]
    mov v27.16b, v26.16b
    add x16, x28, #TC.md_rmax
    ldr d12, [x16]
    fcvt s28, d12
    dup v28.4s, v28.s[0]
    mov v29.16b, v28.16b
    add x16, x24, #one_s
    ldr s30, [x16]
    fmadd d6, d12, d10, d6
    fmadd d8, d12, d2, d8
    fcvtns w0, d6
    fcvtns w1, d8
    fcvtns w2, d12
    add w5, w0, w2
    sub w0, w0, w2
    fmov s16, w0
    dup v16.4s, v16.s[0]
    mov v17.16b, v16.16b
    fmov s20, w5
    dup v20.4s, v20.s[0]
    mov v21.16b, v20.16b
    add w5, w1, w2
    sub w1, w1, w2
    fmov s18, w1
    dup v18.4s, v18.s[0]
    mov v19.16b, v18.16b
    fmov s22, w5
    dup v22.4s, v22.s[0]
    mov v23.16b, v22.16b
    address x16, x28, SCRATCH
    stp q16, q17, [x16]
    address x16, x28, SCRATCH+32
    stp q18, q19, [x16]
    address x16, x28, SCRATCH+64
    stp q20, q21, [x16]
    address x16, x28, SCRATCH+96
    stp q22, q23, [x16]
    address x19, x28, SRC_BLOCKS
    area x10, FX
    area x11, FY
    area x5, FL
    mov w1, #0
Lball_scan:
    address x16, x28, SCRATCH
    ldp q16, q17, [x16]
    address x16, x28, SCRATCH+32
    ldp q18, q19, [x16]
    address x16, x28, SCRATCH+64
    ldp q20, q21, [x16]
    address x16, x28, SCRATCH+96
    ldp q22, q23, [x16]
    add x16, x19, x1, lsl #2
    ldp q0, q1, [x16]
    add x16, x19, x1, lsl #2
    address x16, x16, BSTRIDE*1
    ldp q2, q3, [x16]
    cmgt v0.4s, v0.4s, v20.4s
    cmgt v1.4s, v1.4s, v21.4s
    cmgt v2.4s, v2.4s, v22.4s
    cmgt v3.4s, v3.4s, v23.4s
    add x16, x19, x1, lsl #2
    address x16, x16, BSTRIDE*2
    ldp q12, q13, [x16]
    cmgt v4.4s, v16.4s, v12.4s
    cmgt v5.4s, v17.4s, v13.4s
    add x16, x19, x1, lsl #2
    address x16, x16, BSTRIDE*3
    ldp q12, q13, [x16]
    cmgt v6.4s, v18.4s, v12.4s
    cmgt v7.4s, v19.4s, v13.4s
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
    lsr x0, x12, #56
    mov w13, #255
    eor w0, w0, w13
    mov w13, #255
    and w0, w0, w13
    cmp w0, #0
    b.eq Lball_scan_next
Lball_block:
    rbit w2, w0
    clz w2, w2
    sub w12, w0, #1
    and w0, w0, w12
    add w2, w2, w1
    add x16, x19, x2, lsl #2
    address x16, x16, BSTRIDE*6
    ldr w4, [x16]
    lsl w2, w2, #4
Lball_half:
    address x16, x28, SCRATCH+128
    ld1r {v0.4s}, [x16]
    mov v1.16b, v0.16b
    address x16, x28, SCRATCH+132
    ld1r {v2.4s}, [x16]
    mov v3.16b, v2.16b
    add x16, x8, x2, lsl #2
    ldp q16, q17, [x16]
    sub v0.4s, v0.4s, v16.4s
    sub v1.4s, v1.4s, v17.4s
    add x16, x9, x2, lsl #2
    ldp q16, q17, [x16]
    sub v2.4s, v2.4s, v16.4s
    sub v3.4s, v3.4s, v17.4s
    scvtf v0.4s, v0.4s
    scvtf v1.4s, v1.4s
    scvtf v2.4s, v2.4s
    scvtf v3.4s, v3.4s
    add x16, x10, x2, lsl #2
    ldp q4, q5, [x16]
    add x16, x11, x2, lsl #2
    ldp q6, q7, [x16]
    fmul v8.4s, v4.4s, v2.4s
    fmul v9.4s, v5.4s, v3.4s
    fmls v8.4s, v6.4s, v0.4s
    fmls v9.4s, v7.4s, v1.4s
    fmul v10.4s, v26.4s, v4.4s
    fmul v11.4s, v27.4s, v5.4s
    fmls v10.4s, v24.4s, v6.4s
    fmls v11.4s, v25.4s, v7.4s
    add x16, x24, #one_s
    ld1r {v22.4s}, [x16]
    mov v23.16b, v22.16b
    fsub v12.4s, v22.4s, v10.4s
    fsub v13.4s, v23.4s, v11.4s
    fdiv v12.4s, v8.4s, v12.4s
    fdiv v13.4s, v9.4s, v13.4s
    mov v14.16b, v0.16b
    mov v15.16b, v1.16b
    fmla v14.4s, v12.4s, v24.4s
    fmla v15.4s, v13.4s, v25.4s
    mov v16.16b, v2.16b
    mov v17.16b, v3.16b
    fmla v16.4s, v12.4s, v26.4s
    fmla v17.4s, v13.4s, v27.4s
    fmul v14.4s, v14.4s, v4.4s
    fmul v15.4s, v15.4s, v5.4s
    fmla v14.4s, v16.4s, v6.4s
    fmla v15.4s, v17.4s, v7.4s
    fcmgt v8.4s, v8.4s, v22.4s
    fcmgt v9.4s, v9.4s, v23.4s
    add x16, x24, #half_s
    ld1r {v4.4s}, [x16]
    mov v5.16b, v4.16b
    fcmgt v4.4s, v4.4s, v10.4s
    fcmgt v5.4s, v5.4s, v11.4s
    and v8.16b, v8.16b, v4.16b
    and v9.16b, v9.16b, v5.16b
    movi v6.2d, #0
    movi v7.2d, #0
    fcmge v4.4s, v14.4s, v6.4s
    fcmge v5.4s, v15.4s, v7.4s
    and v8.16b, v8.16b, v4.16b
    and v9.16b, v9.16b, v5.16b
    add x16, x5, x2, lsl #2
    ldp q16, q17, [x16]
    fcmge v4.4s, v16.4s, v14.4s
    fcmge v5.4s, v17.4s, v15.4s
    and v8.16b, v8.16b, v4.16b
    and v9.16b, v9.16b, v5.16b
    fmul v18.4s, v0.4s, v24.4s
    fmul v19.4s, v1.4s, v25.4s
    fmla v18.4s, v2.4s, v26.4s
    fmla v19.4s, v3.4s, v27.4s
    fsub v18.4s, v6.4s, v18.4s
    fsub v19.4s, v7.4s, v19.4s
    fmul v20.4s, v0.4s, v0.4s
    fmul v21.4s, v1.4s, v1.4s
    fmla v20.4s, v2.4s, v2.4s
    fmla v21.4s, v3.4s, v3.4s
    fadd v14.4s, v18.4s, v18.4s
    fadd v15.4s, v19.4s, v19.4s
    fmul v16.4s, v14.4s, v14.4s
    fmul v17.4s, v15.4s, v15.4s
    fcmgt v4.4s, v18.4s, v22.4s
    fcmgt v5.4s, v19.4s, v23.4s
    fcmgt v16.4s, v16.4s, v20.4s
    fcmgt v17.4s, v17.4s, v21.4s
    and v4.16b, v4.16b, v16.16b
    and v5.16b, v5.16b, v17.16b
    fdiv v20.4s, v20.4s, v14.4s
    fdiv v21.4s, v21.4s, v15.4s
    add x16, x24, #plus_inf
    ld1r {v6.4s}, [x16]
    mov v7.16b, v6.16b
    bif v12.16b, v6.16b, v8.16b
    bif v13.16b, v7.16b, v9.16b
    fcmgt v8.4s, v12.4s, v20.4s
    fcmgt v9.4s, v13.4s, v21.4s
    and v4.16b, v4.16b, v8.16b
    and v5.16b, v5.16b, v9.16b
    bit v12.16b, v20.16b, v4.16b
    bit v13.16b, v21.16b, v5.16b
    fmov s0, w4
    dup v0.4s, v0.s[0]
    mov v1.16b, v0.16b
    add x16, x24, #lane_bits
    ldp q16, q17, [x16]
    and v0.16b, v0.16b, v16.16b
    and v1.16b, v1.16b, v17.16b
    movi v2.2d, #0
    movi v3.2d, #0
    cmgt v0.4s, v0.4s, v2.4s
    cmgt v1.4s, v1.4s, v3.4s
    fcmgt v8.4s, v28.4s, v12.4s
    fcmgt v9.4s, v29.4s, v13.4s
    and v14.16b, v8.16b, v0.16b
    and v15.16b, v9.16b, v1.16b
    orr v14.16b, v14.16b, v15.16b
    umaxv b14, v14.16b
    umov w12, v14.b[0]
    cmp w12, #0
    b.eq Lball_next
    bif v12.16b, v6.16b, v0.16b
    bif v13.16b, v7.16b, v1.16b
    mov v14.16b, v13.16b
    fminnm v14.4s, v14.4s, v12.4s
    ext v16.16b, v14.16b, v14.16b, #8
    fminnm v14.4s, v14.4s, v16.4s
    rev64 v16.4s, v14.4s
    fminnm s14, s14, s16
    dup v28.4s, v14.s[0]
    mov v29.16b, v28.16b
    fcmeq v8.4s, v12.4s, v28.4s
    fcmeq v9.4s, v13.4s, v29.4s
    xtn v20.4h, v8.4s
    xtn2 v20.8h, v9.4s
    xtn v20.8b, v20.8h
    fmov x12, d20
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x8, x12, #56
    rbit w8, w8
    clz w8, w8
    fmov s0, w8
    fmov w12, s0
    lsl w12, w12, #2
    mov w13, #0x01010101
    mul w12, w12, w13
    mov w13, #0x100
    movk w13, #0x302, lsl #16
    add w12, w12, w13
    fmov s20, w12
    tbl v30.8b, {v10.16b, v11.16b}, v20.8b
    fmov w12, s0
    lsl w12, w12, #2
    mov w13, #0x01010101
    mul w12, w12, w13
    mov w13, #0x100
    movk w13, #0x302, lsl #16
    add w12, w12, w13
    fmov s20, w12
    tbl v4.8b, {v4.16b, v5.16b}, v20.8b
    fmov w9, s4
    cmp w9, #0
    b.eq Lball_edge
    fmov w12, s0
    lsl w12, w12, #2
    mov w13, #0x01010101
    mul w12, w12, w13
    mov w13, #0x100
    movk w13, #0x302, lsl #16
    add w12, w12, w13
    fmov s20, w12
    tbl v18.8b, {v18.16b, v19.16b}, v20.8b
    fdiv s18, s18, s28
    fsub s30, s22, s18
    mov w8, #-1
    b Lball_contact
Lball_edge:
    add w8, w8, w2
Lball_contact:
    str w8, [x28, #TC.contact]
    add x16, x28, #TC.src
    ldr x8, [x16]
    ldr x9, [x8, #SET.y]
    ldr x8, [x8]
Lball_next:
    add w2, w2, #8
    lsr w4, w4, #8
    cmp w4, #0
    b.ne Lball_half
    cmp w0, #0
    b.ne Lball_block
Lball_scan_next:
    add w1, w1, #8
    ldr w13, [x28, #TC.nblocks]
    cmp w1, w13
    b.lo Lball_scan
    mov w0, #0
    fcvt d28, s28
    add x16, x28, #TC.md_rmax
    ldr d6, [x16]
    ldr d20, [x24, #one]
    fsub d6, d6, d20
    fcmp d28, d6
    b.ge Lball_no
    add x16, x24, #minus_half_s
    ldr s20, [x16]
    fcmp s30, s20
    b.gt Lball_no
    fadd d6, d28, d28
    add x16, x28, #TC.md_deduct
    ldr d20, [x16]
    fsub d0, d6, d20
    add x16, x28, #TC.md_min
    ldr d20, [x16]
    fcmp d0, d20
    b.lt Lball_no
    add x16, x28, #TC.r
    str d0, [x16]
    add x16, x28, #TC.span
    str d6, [x16]
    add x16, x28, #TC.px
    ldr d2, [x16]
    add x16, x28, #TC.py
    ldr d4, [x16]
    add x16, x28, #TC.nx
    ldr d20, [x16]
    fmadd d2, d28, d20, d2
    add x16, x28, #TC.ny
    ldr d20, [x16]
    fmadd d4, d28, d20, d4
    add x16, x28, #TC.cx
    str d2, [x16]
    add x16, x28, #TC.cy
    str d4, [x16]
    add w0, w0, #1
    add x16, x28, #TC.md_tie
    ldr d20, [x16]
    fcmp d28, d20
    b.gt near_core
Lball_no:
    ret

near_core:
    address x19, x28, RAW_BLOCKS
    ldr w12, [x28, #TC.nblocks_core]
    cmp w12, #0
    b.ne Lnear_core_ready
    str x21, [sp, #-16]!
    str x22, [sp, #-16]!
    str x20, [sp, #-16]!
    ldr w0, [x28, #TC.nblocks]
    str x0, [sp, #-16]!
    add x4, x28, #TC.setE
    invoke make_blocks
    ldr x0, [sp], #16
    ldr w1, [x28, #TC.nblocks]
    str w1, [x28, #TC.nblocks_core]
    str w0, [x28, #TC.nblocks]
    ldr x20, [sp], #16
    ldr x22, [sp], #16
    ldr x21, [sp], #16
Lnear_core_ready:
    area x8, E_X
    area x9, E_Y
    add x16, x28, #TC.cx
    ld1r {v24.2d}, [x16]
    mov v25.16b, v24.16b
    add x16, x28, #TC.cy
    ld1r {v26.2d}, [x16]
    mov v27.16b, v26.16b
    add x16, x28, #TC.cx
    ldr d12, [x16]
    fcvtns w0, d12
    add x16, x28, #TC.cy
    ldr d12, [x16]
    fcvtns w1, d12
    ldr d12, [x24, #tie_near]
    fcvtns w2, d12
    add w5, w0, w2
    sub w0, w0, w2
    fmov s16, w0
    dup v16.4s, v16.s[0]
    mov v17.16b, v16.16b
    fmov s20, w5
    dup v20.4s, v20.s[0]
    mov v21.16b, v20.16b
    add w5, w1, w2
    sub w1, w1, w2
    fmov s18, w1
    dup v18.4s, v18.s[0]
    mov v19.16b, v18.16b
    fmov s22, w5
    dup v22.4s, v22.s[0]
    mov v23.16b, v22.16b
    add x16, x24, #tie_near
    ld1r {v28.2d}, [x16]
    mov v29.16b, v28.16b
    fmul v28.2d, v28.2d, v28.2d
    fmul v29.2d, v29.2d, v29.2d
    add x16, x24, #one
    ld1r {v30.2d}, [x16]
    mov v31.16b, v30.16b
    movi v14.2d, #0
    movi v15.2d, #0
    mov w1, #0
Lnear_core_scan:
    add x16, x19, x1, lsl #2
    ldp q0, q1, [x16]
    add x16, x19, x1, lsl #2
    address x16, x16, BSTRIDE*1
    ldp q2, q3, [x16]
    cmgt v0.4s, v0.4s, v20.4s
    cmgt v1.4s, v1.4s, v21.4s
    cmgt v2.4s, v2.4s, v22.4s
    cmgt v3.4s, v3.4s, v23.4s
    add x16, x19, x1, lsl #2
    address x16, x16, BSTRIDE*2
    ldp q12, q13, [x16]
    cmgt v4.4s, v16.4s, v12.4s
    cmgt v5.4s, v17.4s, v13.4s
    add x16, x19, x1, lsl #2
    address x16, x16, BSTRIDE*3
    ldp q12, q13, [x16]
    cmgt v6.4s, v18.4s, v12.4s
    cmgt v7.4s, v19.4s, v13.4s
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
    lsr x0, x12, #56
    mov w13, #255
    eor w0, w0, w13
    mov w13, #255
    and w0, w0, w13
    cmp w0, #0
    b.eq Lnear_core_scan_next
Lnear_core_block:
    rbit w2, w0
    clz w2, w2
    sub w12, w0, #1
    and w0, w0, w12
    add w2, w2, w1
    add x16, x19, x2, lsl #2
    address x16, x16, BSTRIDE*6
    ldr w5, [x16]
    lsl w2, w2, #4
Lnear_core_half:
    add x16, x8, x2, lsl #2
    ldr q0, [x16]
    sxtl2 v1.2d, v0.4s
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    add x16, x9, x2, lsl #2
    ldr q2, [x16]
    sxtl2 v3.2d, v2.4s
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    add x16, x8, x2, lsl #2
    ldr q4, [x16, #4]
    sxtl2 v5.2d, v4.4s
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    add x16, x9, x2, lsl #2
    ldr q6, [x16, #4]
    sxtl2 v7.2d, v6.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    scvtf v7.2d, v7.2d
    fsub v4.2d, v4.2d, v0.2d
    fsub v5.2d, v5.2d, v1.2d
    fsub v6.2d, v6.2d, v2.2d
    fsub v7.2d, v7.2d, v3.2d
    fsub v0.2d, v24.2d, v0.2d
    fsub v1.2d, v25.2d, v1.2d
    fsub v2.2d, v26.2d, v2.2d
    fsub v3.2d, v27.2d, v3.2d
    fmul v8.2d, v0.2d, v4.2d
    fmul v9.2d, v1.2d, v5.2d
    fmla v8.2d, v2.2d, v6.2d
    fmla v9.2d, v3.2d, v7.2d
    fmul v10.2d, v4.2d, v4.2d
    fmul v11.2d, v5.2d, v5.2d
    fmla v10.2d, v6.2d, v6.2d
    fmla v11.2d, v7.2d, v7.2d
    fdiv v8.2d, v8.2d, v10.2d
    fdiv v9.2d, v9.2d, v11.2d
    fmaxnm v8.2d, v8.2d, v14.2d
    fmaxnm v9.2d, v9.2d, v15.2d
    fminnm v8.2d, v8.2d, v30.2d
    fminnm v9.2d, v9.2d, v31.2d
    fmls v0.2d, v8.2d, v4.2d
    fmls v1.2d, v9.2d, v5.2d
    fmls v2.2d, v8.2d, v6.2d
    fmls v3.2d, v9.2d, v7.2d
    fmul v0.2d, v0.2d, v0.2d
    fmul v1.2d, v1.2d, v1.2d
    fmla v0.2d, v2.2d, v2.2d
    fmla v1.2d, v3.2d, v3.2d
    fcmgt v0.2d, v28.2d, v0.2d
    fcmgt v1.2d, v29.2d, v1.2d
    uzp1 v12.4s, v0.4s, v1.4s
    xtn v12.4h, v12.4s
    xtn v12.8b, v12.8h
    fmov x12, d12
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x4, x12, #56
    tst w4, w5
    b.ne Lnear_core_touching
    add w2, w2, #4
    lsr w5, w5, #4
    cmp w5, #0
    b.ne Lnear_core_half
    cmp w0, #0
    b.ne Lnear_core_block
Lnear_core_scan_next:
    add w1, w1, #8
    ldr w13, [x28, #TC.nblocks_core]
    cmp w1, w13
    b.lo Lnear_core_scan
    mov w0, #1
    ret
Lnear_core_touching:
    mov w0, #0
    ret

near_scan:
    add x16, x28, #TC.span
    ldr d0, [x16]
    ldr d29, [x24, #medial_near]
    fmul d0, d0, d29
    ldr d29, [x24, #medial_reach]
    fmaxnm d0, d0, d29
    fmul d0, d0, d0
    fcvt s0, d0
    dup v0.4s, v0.s[0]
    mov v1.16b, v0.16b
    fmov s2, w0
    dup v2.4s, v2.s[0]
    mov v3.16b, v2.16b
    fmov s4, w1
    dup v4.4s, v4.s[0]
    mov v5.16b, v4.16b
    area x4, MD_X
    area x5, MD_Y
    mov w2, #0
    ldr w8, [x28, #TC.nmed]
    sub w9, w8, #5
    ldr w10, [x28, #TC.med_start]
    cmp w9, w10
    csel w9, w10, w9, lt
Lnear_scan_near:
    mov w10, w9
    subs w10, w10, w2
    b.le Lnear_scan_clear
    add x16, x4, x2, lsl #2
    ldp q20, q21, [x16]
    sub v6.4s, v2.4s, v20.4s
    sub v7.4s, v3.4s, v21.4s
    add x16, x5, x2, lsl #2
    ldp q20, q21, [x16]
    sub v14.4s, v4.4s, v20.4s
    sub v15.4s, v5.4s, v21.4s
    scvtf v6.4s, v6.4s
    scvtf v7.4s, v7.4s
    scvtf v14.4s, v14.4s
    scvtf v15.4s, v15.4s
    fmul v6.4s, v6.4s, v6.4s
    fmul v7.4s, v7.4s, v7.4s
    fmla v6.4s, v14.4s, v14.4s
    fmla v7.4s, v15.4s, v15.4s
    fcmgt v10.4s, v0.4s, v6.4s
    fcmgt v11.4s, v1.4s, v7.4s
    add x16, x4, x2, lsl #2
    add x16, x16, #32
    ldp q20, q21, [x16]
    sub v8.4s, v2.4s, v20.4s
    sub v9.4s, v3.4s, v21.4s
    add x16, x5, x2, lsl #2
    add x16, x16, #32
    ldp q20, q21, [x16]
    sub v14.4s, v4.4s, v20.4s
    sub v15.4s, v5.4s, v21.4s
    scvtf v8.4s, v8.4s
    scvtf v9.4s, v9.4s
    scvtf v14.4s, v14.4s
    scvtf v15.4s, v15.4s
    fmul v8.4s, v8.4s, v8.4s
    fmul v9.4s, v9.4s, v9.4s
    fmla v8.4s, v14.4s, v14.4s
    fmla v9.4s, v15.4s, v15.4s
    fcmgt v12.4s, v0.4s, v8.4s
    fcmgt v13.4s, v1.4s, v9.4s
    fmov s14, w10
    dup v14.4s, v14.s[0]
    mov v15.16b, v14.16b
    ldp q20, q21, [x24]
    cmgt v16.4s, v14.4s, v20.4s
    cmgt v17.4s, v15.4s, v21.4s
    add x16, x24, #iota + 32
    ldp q20, q21, [x16]
    cmgt v14.4s, v14.4s, v20.4s
    cmgt v15.4s, v15.4s, v21.4s
    and v10.16b, v10.16b, v16.16b
    and v11.16b, v11.16b, v17.16b
    and v12.16b, v12.16b, v14.16b
    and v13.16b, v13.16b, v15.16b
    orr v14.16b, v10.16b, v12.16b
    orr v15.16b, v11.16b, v13.16b
    orr v20.16b, v14.16b, v15.16b
    umaxv b20, v20.16b
    umov w12, v20.b[0]
    cmp w12, #0
    b.ne Lnear_scan_hit
    add w2, w2, #16
    b Lnear_scan_near
Lnear_scan_clear:
    cmp wzr, wzr
    ret
Lnear_scan_hit:
    mov w12, #0
    cmp w12, #1
    ret

push_medial:
    str wzr, [x28, #TC.md_dup]
    add x16, x28, #TC.cx
    ldr d29, [x16]
    fcvtns w0, d29
    add x16, x28, #TC.cy
    ldr d29, [x16]
    fcvtns w1, d29
    ldr w2, [x28, #TC.nmed]
    ldr w13, [x28, #TC.med_start]
    cmp w2, w13
    b.eq Lpush_medial_fresh
    add x16, x28, #TC.cx
    ldr d2, [x16]
    add x16, x28, #TC.cy
    ldr d4, [x16]
    add x16, x28, #TC.md_lastx
    ldr d29, [x16]
    fsub d2, d2, d29
    add x16, x28, #TC.md_lasty
    ldr d29, [x16]
    fsub d4, d4, d29
    fmul d2, d2, d2
    fmadd d2, d4, d4, d2
    ldr d29, [x24, #medial_tiny2]
    fcmp d2, d29
    b.lt Lpush_medial_skip
    ldr d29, [x24, #medial_jump2]
    fcmp d2, d29
    b.lt Lpush_medial_fresh
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    invoke flush_medial
    ldr x1, [sp], #16
    ldr x0, [sp], #16
Lpush_medial_fresh:
    invoke near_scan
    b.lt Lpush_medial_duplicate
Lpush_medial_alone:
    ldr w2, [x28, #TC.nmed]
    ldr w13, [x28, #TC.med_start]
    cmp w2, w13
    b.ne Lpush_medial_append
    ldr w2, [x28, #TC.md_hit]
    mov w13, #-1
    str w13, [x28, #TC.md_hit]
    cmp w2, #0
    b.mi Lpush_medial_append
    fmov s6, w0
    ins v6.s[1], w1
    ldr s8, [x4, x2, lsl #2]
    add x16, x5, x2, lsl #2
    ld1 {v8.s}[1], [x16]
    sub v6.4s, v6.4s, v8.4s
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    fmul v6.2d, v6.2d, v6.2d
    faddp v6.2d, v6.2d, v6.2d
    ldr d29, [x24, #medial_join2]
    fcmp d6, d29
    b.gt Lpush_medial_append
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    invoke copy_sample
    ldr x1, [sp], #16
    ldr x0, [sp], #16
    area x4, MD_X
    area x5, MD_Y
Lpush_medial_append:
    ldr w2, [x28, #TC.nmed]
    str w0, [x4, x2, lsl #2]
    str w1, [x5, x2, lsl #2]
    add x16, x28, #TC.r
    ldr d6, [x16]
    ldr d29, [x24, #per_unit]
    fmul d6, d6, d29
    ldr w12, [x28, #TC.med_role]
    cmp w12, #0
    b.eq Lpush_medial_thin
    ldr d29, [x25, #cap_loss]
    fadd d6, d6, d29
    ldr d29, [x24, #gap_width]
    fmaxnm d6, d6, d29
    b Lpush_medial_width
Lpush_medial_thin:
    ldr d29, [x24, #thin_width]
    fmaxnm d6, d6, d29
Lpush_medial_width:
    fcvt s6, d6
    area x4, MD_W
    str s6, [x4, x2, lsl #2]
    add w2, w2, #1
    str w2, [x28, #TC.nmed]
    movz w13, #0xffc0, lsl #0
    movk w13, #0x1f, lsl #16
    cmp w2, w13
    b.hi too_complex
    add x16, x28, #TC.cx
    ldr d2, [x16]
    add x16, x28, #TC.md_lastx
    str d2, [x16]
    add x16, x28, #TC.cy
    ldr d2, [x16]
    add x16, x28, #TC.md_lasty
    str d2, [x16]
Lpush_medial_skip:
    ret
Lpush_medial_duplicate:
    invoke nearest_hit
    str x2, [sp, #-16]!
    ldr w1, [x28, #TC.nmed]
    ldr w13, [x28, #TC.med_start]
    cmp w1, w13
    b.eq Lpush_medial_joined
    invoke copy_sample
Lpush_medial_joined:
    invoke flush_medial
    ldr x2, [sp], #16
    str w2, [x28, #TC.md_hit]
    mov w13, #1
    str w13, [x28, #TC.md_dup]
    ret

nearest_hit:
    add x16, x24, #plus_inf
    ld1r {v0.4s}, [x16]
    mov v1.16b, v0.16b
    bif v6.16b, v0.16b, v10.16b
    bif v7.16b, v1.16b, v11.16b
    bif v8.16b, v0.16b, v12.16b
    bif v9.16b, v1.16b, v13.16b
    fminnm v10.4s, v6.4s, v8.4s
    fminnm v11.4s, v7.4s, v9.4s
    mov v12.16b, v11.16b
    fminnm v10.4s, v10.4s, v12.4s
    ext v12.16b, v10.16b, v10.16b, #8
    fminnm v10.4s, v10.4s, v12.4s
    rev64 v12.4s, v10.4s
    fminnm s10, s10, s12
    dup v10.4s, v10.s[0]
    mov v11.16b, v10.16b
    fcmeq v6.4s, v6.4s, v10.4s
    fcmeq v7.4s, v7.4s, v11.4s
    fcmeq v8.4s, v8.4s, v10.4s
    fcmeq v9.4s, v9.4s, v11.4s
    xtn v29.4h, v6.4s
    xtn2 v29.8h, v7.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    xtn v29.4h, v8.4s
    xtn2 v29.8h, v9.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x1, x12, #56
    lsl w1, w1, #8
    orr w0, w0, w1
    rbit w0, w0
    clz w0, w0
    add w2, w2, w0
    ret

copy_sample:
    ldr w1, [x28, #TC.nmed]
    area x4, MD_X
    area x5, MD_Y
    ldr w0, [x4, x2, lsl #2]
    str w0, [x4, x1, lsl #2]
    ldr w0, [x5, x2, lsl #2]
    str w0, [x5, x1, lsl #2]
    area x4, MD_W
    ldr w0, [x4, x2, lsl #2]
    str w0, [x4, x1, lsl #2]
    add w1, w1, #1
    str w1, [x28, #TC.nmed]
    ret

flush_medial:
    mov w13, #-1
    str w13, [x28, #TC.md_hit]
    ldr w0, [x28, #TC.med_start]
    ldr w1, [x28, #TC.nmed]
    str w1, [x28, #TC.med_start]
    sub w1, w1, w0
    cmp w1, #2
    b.ge Lflush_medial_long
    ret
Lflush_medial_long:
    add w1, w1, w0
    area x4, MD_X
    area x5, MD_Y
    area x8, MD_W
    ldr w2, [x28, #TC.npoint]
    area x9, PV_X
    area x10, PV_Y
    area x11, PV_W
    movi v18.2d, #0
    movi v19.2d, #0
    ldr w19, [x4, x0, lsl #2]
    str w19, [x9, x2, lsl #2]
    ldr w19, [x5, x0, lsl #2]
    str w19, [x10, x2, lsl #2]
    ldr w19, [x8, x0, lsl #2]
    str w19, [x11, x2, lsl #2]
    add w2, w2, #1
    ldr s0, [x4, x0, lsl #2]
    add x16, x5, x0, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    ldr s2, [x8, x0, lsl #2]
Lflush_medial_point:
    add w0, w0, #1
    add w19, w0, #1
    cmp w19, w1
    b.hs Lflush_medial_last
    ldr s4, [x4, x0, lsl #2]
    add x16, x5, x0, lsl #2
    ld1 {v4.s}[1], [x16]
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    ldr s6, [x4, x19, lsl #2]
    add x16, x5, x19, lsl #2
    ld1 {v6.s}[1], [x16]
    sxtl v6.2d, v6.2s
    scvtf v6.2d, v6.2d
    fsub v4.2d, v4.2d, v0.2d
    fsub v6.2d, v6.2d, v0.2d
    ext v8.16b, v6.16b, v6.16b, #8
    fmul v8.2d, v8.2d, v4.2d
    dup v29.2d, v8.d[1]
    fsub d8, d8, d29
    dup v8.2d, v8.d[0]
    fmul d8, d8, d8
    fmul v10.2d, v6.2d, v6.2d
    faddp v10.2d, v10.2d, v10.2d
    ldr d29, [x24, #medial_flat2]
    fmul d10, d10, d29
    fcmp d8, d10
    b.gt Lflush_medial_keep
    ldr s12, [x8, x0, lsl #2]
    fsub s12, s12, s2
    ldr q29, [x24, #abs_mask_s]
    and v12.16b, v12.16b, v29.16b
    add x16, x24, #width_step
    ldr s29, [x16]
    fcmp s12, s29
    b.gt Lflush_medial_keep
    ldr s12, [x8, x19, lsl #2]
    fsub s12, s12, s2
    ldr q29, [x24, #abs_mask_s]
    and v12.16b, v12.16b, v29.16b
    add x16, x24, #width_step
    ldr s29, [x16]
    fcmp s12, s29
    b.le Lflush_medial_point
Lflush_medial_keep:
    ldr w19, [x4, x0, lsl #2]
    str w19, [x9, x2, lsl #2]
    ldr w19, [x5, x0, lsl #2]
    str w19, [x10, x2, lsl #2]
    ldr w19, [x8, x0, lsl #2]
    str w19, [x11, x2, lsl #2]
    add w2, w2, #1
    ldr s14, [x4, x0, lsl #2]
    add x16, x5, x0, lsl #2
    ld1 {v14.s}[1], [x16]
    sxtl v14.2d, v14.2s
    scvtf v14.2d, v14.2d
    fsub v16.2d, v14.2d, v0.2d
    fmul v16.2d, v16.2d, v16.2d
    faddp v16.2d, v16.2d, v16.2d
    fsqrt d16, d16
    fadd d18, d18, d16
    mov v0.16b, v14.16b
    ldr s2, [x8, x0, lsl #2]
    b Lflush_medial_point
Lflush_medial_last:
    ldr w19, [x4, x0, lsl #2]
    str w19, [x9, x2, lsl #2]
    ldr w19, [x5, x0, lsl #2]
    str w19, [x10, x2, lsl #2]
    ldr w19, [x8, x0, lsl #2]
    str w19, [x11, x2, lsl #2]
    add w2, w2, #1
    ldr s14, [x4, x0, lsl #2]
    add x16, x5, x0, lsl #2
    ld1 {v14.s}[1], [x16]
    sxtl v14.2d, v14.2s
    scvtf v14.2d, v14.2d
    fsub v16.2d, v14.2d, v0.2d
    fmul v16.2d, v16.2d, v16.2d
    faddp v16.2d, v16.2d, v16.2d
    fsqrt d16, d16
    fadd d18, d18, d16
    ldr d29, [x24, #medial_least]
    fcmp d18, d29
    b.lt Lflush_medial_drop
    ldr w4, [x28, #TC.npoint]
    sub w2, w2, w4
    ldr w1, [x28, #TC.med_role]
    movi v0.2d, #0
    movi v1.2d, #0
    b add_path
Lflush_medial_drop:
    ret
