trim_insets:
    ldr x21, [x28, #TC.src]
    ldp x8, x9, [x21]
    ldp x10, x11, [x21, #SET.cs]
    area x3, LEN
    area x6, UX
    area x7, UY
    ldr d14, [x28, #TC.md_max]
    ldr d15, [x24, #core_eps]
    fadd d14, d14, d15
    fneg d15, d15
    mov w19, #0
    mov w20, #0
Ltrim_insets_loop:
    ldr w22, [x10, x19, lsl #2]
    ldr w1, [x11, x19, lsl #2]
    add w23, w22, w1
    mov w0, w22
    cmp w1, #8
    b.hi Ltrim_insets_edge
    ldr d0, [x3, x22, lsl #3]
    add w1, w22, #1
Ltrim_insets_longest:
    ldr d1, [x3, x1, lsl #3]
    fcmp d0, d1
    csel w0, w1, w0, lo
    fmax d0, d0, d1
    add w1, w1, #1
    cmp w1, w23
    b.lo Ltrim_insets_longest
Ltrim_insets_edge:
    ldr w14, [x8, x0, lsl #2]
    ldr w15, [x9, x0, lsl #2]
    ldr d0, [x6, x0, lsl #3]
    ldr d1, [x7, x0, lsl #3]
    add w1, w22, w23
    lsr w1, w1, #1
    mov w2, w22
Ltrim_insets_project:
    ldr w12, [x8, x1, lsl #2]
    ldr w13, [x9, x1, lsl #2]
    sub w12, w12, w14
    sub w13, w13, w15
    scvtf d2, w12
    scvtf d3, w13
    fnmul d2, d2, d1
    fmadd d2, d3, d0, d2
    fcmp d2, d14
    b.gt Ltrim_insets_keep
    fcmp d2, d15
    b.lt Ltrim_insets_keep
    mov w1, w2
    add w2, w2, #1
    cmp w1, w23
    b.lo Ltrim_insets_project
    address x16, x28, RAW_CS
    address x17, x28, RAW_CN
    ldr w22, [x16, x19, lsl #2]
    ldr w1, [x17, x19, lsl #2]
    add w23, w22, w1
    mov w0, w22
    fmov d0, xzr
    fmov d2, #1.0
    invoke mark_range
    ldp x8, x9, [x21]
    ldp x10, x11, [x21, #SET.cs]
    b Ltrim_insets_next
Ltrim_insets_keep:
    cmp w20, w19
    b.eq Ltrim_insets_kept
    address x16, x28, RAW_CS
    address x17, x28, RAW_CN
    ldr w0, [x16, x19, lsl #2]
    ldr w1, [x17, x19, lsl #2]
    str w0, [x16, x20, lsl #2]
    str w1, [x17, x20, lsl #2]
Ltrim_insets_kept:
    add w20, w20, #1
Ltrim_insets_next:
    add w19, w19, #1
    ldr w0, [x21, #SET.nc]
    cmp w19, w0
    b.lo Ltrim_insets_loop
    str w20, [x28, #TC.setRaw + SET.nc]
    ret

medial:
    ldr w12, [x28, #TC.dropped]
    cbnz w12, Lmedial_work
    ret
Lmedial_work:
    ldr x4, [x28, #TC.src]
    address x19, x28, SRC_BLOCKS
    invoke make_half_blocks
    stp x19, x20, [sp, #-16]!
    stp x21, x22, [sp, #-16]!
    str x23, [sp, #-16]!
    address x19, x28, SRC_BLOCKS
    ldr w20, [x28, #TC.nblocks]
    area x22, SRC_STRIPS
    mov w23, #1
    invoke build_strips
    ldr x23, [sp], #16
    ldp x21, x22, [sp], #16
    ldp x19, x20, [sp], #16
    str w10, [x28, #TC.mg_bx]
    str w11, [x28, #TC.mg_by]
    str wzr, [x28, #TC.med_grid_ready]
    str wzr, [x28, #TC.nmed]
    str wzr, [x28, #TC.med_start]
    mov w13, #-1
    str w13, [x28, #TC.md_hit]
    ldr d0, [x28, #TC.md_max]
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    ldr d29, [x24, #tie_reach]
    fsub d2, d0, d29
    ldr d29, [x24, #tie_reach]
    fadd d0, d0, d29
    str d0, [x28, #TC.md_rmax]
    ldr w12, [x28, #TC.med_role]
    cmp w12, #2
    b.ne Lmedial_tie
    ldr d2, [x28, #TC.save + 128]
Lmedial_tie:
    str d2, [x28, #TC.md_tie]
    str wzr, [x28, #TC.nblocks_core]
    str wzr, [x28, #TC.contour]
Lmedial_contour:
    ldr w0, [x28, #TC.contour]
    ldr x4, [x28, #TC.src]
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
    ldr w12, [x28, #TC.med_role]
    cbnz w12, Lmedial_sample
    mov w1, w22
    area x8, FLAG
Lmedial_check_dot:
    ldrb w12, [x8, x1]
    cbz w12, Lmedial_sample
    add w1, w1, #1
    cmp w1, w23
    b.lo Lmedial_check_dot
    invoke emit_dot
    cbnz w0, Lmedial_contour
Lmedial_sample:
    ldr x0, [x24, #plus_inf_d]
    str x0, [x28, #TC.md_since]
    mov w21, w22
Lmedial_edge:
    area x8, FLAG
    ldrb w12, [x8, x21]
    mov w13, #1
    tst w12, w13
    b.ne Lmedial_flagged
    invoke flush_medial
    ldr x0, [x24, #plus_inf_d]
    str x0, [x28, #TC.md_since]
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
    b Lmedial_contour
Lmedial_done:
    ret

emit_dot:
    ldr x4, [x28, #TC.src]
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
    ldr d16, [x25, #cap_loss]
    ldr w12, [x28, #TC.layer]
    cbnz w12, Lemit_dot_density
    ldr d16, [x25, #first_loss]
Lemit_dot_density:
    ldr d29, [x24, #units]
    fmul d16, d16, d29
    fsub d16, d14, d16
    fdiv d16, d10, d16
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
    mov w0, #1
    ret
Lemit_dot_done:
    mov w0, #0
    ret

add_path:
    ldr w0, [x28, #TC.npath]
    add x16, x28, x0
    area_add x16, x16, PA_SPLIT
    strb wzr, [x16]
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
    movz w13, #0x7fc0, lsl #0
    cmp w0, w13
    b.hi too_complex
    movz w13, #0x7, lsl #16
    cmp w4, w13
    b.hi too_complex
    ret

sample_edge:
    area x0, LEN
    ldr d0, [x0, x21, lsl #3]
    ldr d29, [x24, #medial_step]
    fcmp d0, d29
    b.gt Lsample_edge_many
    ldr d29, [x28, #TC.md_since]
    fadd d2, d0, d29
    str d2, [x28, #TC.md_since]
    ldr d29, [x24, #medial_space]
    fcmp d2, d29
    b.lt Lsample_edge_skip
    str xzr, [x28, #TC.md_since]
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    invoke ball
    cbz w0, Lsample_edge_reject
    b push_medial
Lsample_edge_clear:
    mov w13, #-1
    str w13, [x28, #TC.contact]
Lsample_edge_reject:
    b flush_medial
Lsample_edge_skip:
    ret
Lsample_edge_many:
    ldr x1, [x24, #plus_inf_d]
    str x1, [x28, #TC.md_since]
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
    str d2, [x28, #TC.sm_lo]
    str d4, [x28, #TC.sm_span]
    invoke sweep
    ldr w0, [x28, #TC.nnear]
    cbz w0, Lsample_edge_clear
    ldr d4, [x28, #TC.sm_span]
    ldr d29, [x24, #medial_step]
    fdiv d2, d4, d29
    frintp d2, d2
    fcvtzs w20, d2
    fdiv d4, d4, d2
    str d4, [x28, #TC.sm_step]
    str w20, [x28, #TC.sm_count]
    str wzr, [x28, #TC.sm_k]
    mov w13, #8
    str w13, [x28, #TC.sm_try]
    mov w0, #0
    invoke Lsample_edge_at
    str w0, [x28, #TC.sm_state]
    cbnz w0, Lsample_edge_first_in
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
    cbz w12, Lsample_edge_fine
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
    cbz w0, Lsample_edge_uneven
    ldr w1, [x28, #TC.contact]
    ldr w13, [x28, #TC.sm_contact]
    cmp w1, w13
    b.ne Lsample_edge_uneven
    ldr w12, [x28, #TC.md_dup]
    cbz w12, Lsample_edge_stretch
    ldr d29, [x28, #TC.cx]
    fcvtns w0, d29
    ldr d29, [x28, #TC.cy]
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
    cbz w0, Lsample_edge_rejected
    cbnz w1, Lsample_edge_take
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
    cbz w1, Lsample_edge_drop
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
    cbnz w12, Lsample_edge_chunk
    mov w13, #8
    str w13, [x28, #TC.sm_try]
    b Lsample_edge_chunk
Lsample_edge_at:
    scvtf d0, w0
    ldr d29, [x28, #TC.sm_step]
    fmul d0, d0, d29
    ldr d29, [x28, #TC.sm_lo]
    fadd d0, d0, d29
    str d0, [x28, #TC.sm_t]
    b ball_near

bisect:
    ldr d2, [x28, #TC.sm_t]
    ldr d29, [x28, #TC.sm_step]
    fsub d4, d2, d29
    cbz w0, Lbisect_set
    mov v6.16b, v2.16b
    mov v2.16b, v4.16b
    mov v4.16b, v6.16b
Lbisect_set:
    str d4, [x28, #TC.sm_in]
    str d2, [x28, #TC.sm_out]
    mov w13, #3
    str w13, [x28, #TC.sm_steps]
Lbisect_step:
    ldr d0, [x28, #TC.sm_in]
    ldr d29, [x28, #TC.sm_out]
    fadd d0, d0, d29
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    str d0, [x28, #TC.sm_mid]
    invoke ball_near
    ldr d0, [x28, #TC.sm_mid]
    cbz w0, Lbisect_outside
    str d0, [x28, #TC.sm_in]
    add x16, x28, #TC.cx
    ldp q0, q1, [x16]
    add x16, x28, #TC.sm_best
    stp q0, q1, [x16]
    b Lbisect_next
Lbisect_outside:
    str d0, [x28, #TC.sm_out]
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

make_half_blocks:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    ldr w21, [x4, #SET.nc]
    ldr w1, [x4, #SET.ns]
    lsr w1, w1, #3
    str w1, [x28, #TC.nblocks]
    cbz w1, Lmhb_done
    mov w0, #0x7fffffff
    mov w2, #0x80000000
    fmov s28, w0
    ins v28.s[1], w0
    ins v28.s[2], w2
    ins v28.s[3], w2
    movi v26.2d, #0
    mov x5, x19
Lmhb_fill:
    stp q28, q26, [x5], #32
    subs w1, w1, #1
    b.ne Lmhb_fill
    ldp q20, q21, [x24]
    mov w20, #0
Lmhb_contour:
    cmp w20, w21
    b.hs Lmhb_done
    ldr w2, [x10, x20, lsl #2]
    ldr w22, [x11, x20, lsl #2]
    add w22, w22, w2
    add w20, w20, #1
Lmhb_blk:
    sub w1, w22, w2
    mov w0, #8
    cmp w1, w0
    csel w1, w0, w1, hi
    mov w0, #255
    mov w12, #-1
    lsl w12, w12, w1
    bic w0, w0, w12
    lsr w5, w2, #3
    add x5, x19, x5, lsl #5
    str w0, [x5, #24]
    add w0, w2, w1
    dup v12.4s, w1
    cmgt v14.4s, v12.4s, v20.4s
    cmgt v15.4s, v12.4s, v21.4s
    add x16, x8, x0, lsl #2
    ld1r {v0.4s}, [x16]
    add x16, x8, x2, lsl #2
    ldp q4, q5, [x16]
    mov v2.16b, v0.16b
    mov v3.16b, v0.16b
    bit v2.16b, v4.16b, v14.16b
    bit v3.16b, v5.16b, v15.16b
    smin v6.4s, v2.4s, v3.4s
    smin v6.4s, v6.4s, v0.4s
    sminv s6, v6.4s
    smax v8.4s, v2.4s, v3.4s
    smax v8.4s, v8.4s, v0.4s
    smaxv s8, v8.4s
    str s6, [x5]
    str s8, [x5, #8]
    add x16, x9, x0, lsl #2
    ld1r {v0.4s}, [x16]
    add x16, x9, x2, lsl #2
    ldp q4, q5, [x16]
    mov v2.16b, v0.16b
    mov v3.16b, v0.16b
    bit v2.16b, v4.16b, v14.16b
    bit v3.16b, v5.16b, v15.16b
    smin v6.4s, v2.4s, v3.4s
    smin v6.4s, v6.4s, v0.4s
    sminv s6, v6.4s
    smax v8.4s, v2.4s, v3.4s
    smax v8.4s, v8.4s, v0.4s
    smaxv s8, v8.4s
    str s6, [x5, #4]
    str s8, [x5, #12]
    add w2, w2, #8
    cmp w2, w22
    b.lo Lmhb_blk
    b Lmhb_contour
Lmhb_done:
    ret

build_strips:
    mvni v0.4s, #128, lsl #24
    movi v1.4s, #128, lsl #24
    mov x0, x19
    mov w1, w20
    cbz w1, Lstrips_bounded
Lstrips_bounds:
    ldr q2, [x0], #32
    smin v0.4s, v0.4s, v2.4s
    smax v1.4s, v1.4s, v2.4s
    subs w1, w1, #1
    b.ne Lstrips_bounds
Lstrips_bounded:
    fmov w10, s0
    umov w11, v0.s[1]
    umov w12, v1.s[2]
    subs w13, w12, w10
    csinc w13, w13, wzr, gt
    clz w13, w13
    mov w14, #23
    subs w13, w14, w13
    csel w13, wzr, w13, lt
    umov w12, v1.s[3]
    subs w12, w12, w11
    csinc w12, w12, wzr, gt
    clz w12, w12
    subs w12, w14, w12
    csel w12, wzr, w12, lt
    movi v2.2d, #0
    mov x0, x22
    mov w1, #66
Lstrips_zero:
    stp q2, q2, [x0], #32
    stp q2, q2, [x0], #32
    subs w1, w1, #1
    b.ne Lstrips_zero
    stp w10, w13, [x22]
    stp w11, w12, [x22, #16]
    area x14, STRIP_KEYS
    lsr w9, w20, w23
    mov x15, x14
    mov x0, x19
    mov w1, w9
    mov w16, #(STRIP_REACH & 65535)
    movk w16, #(STRIP_REACH >> 16), lsl #16
    mov w17, #1024
    add x7, x22, #68
    mov w20, #0
    mov w21, #0
    cbz w1, Lstrips_built
Lstrips_key:
    ldr q0, [x0], #32
    cbz w23, Lstrips_whole
    ldr q1, [x0], #32
    smin v2.4s, v0.4s, v1.4s
    smax v3.4s, v0.4s, v1.4s
    mov v0.16b, v2.16b
    ins v0.d[1], v3.d[1]
Lstrips_whole:
    fmov w2, s0
    umov w3, v0.s[2]
    cmp w3, w2
    b.lt Lstrips_dead
    sub w4, w2, w10
    lsr w4, w4, w13
    umov w5, v0.s[1]
    umov w6, v0.s[3]
    sub w8, w5, w11
    lsr w8, w8, w12
    add w8, w8, #512
    sub w2, w3, w2
    sub w5, w6, w5
    cmp w2, w16
    b.hi Lstrips_wide_x
    cmp w2, w20
    csel w20, w2, w20, hi
    b Lstrips_store_key
Lstrips_wide_x:
    cmp w5, w16
    b.hi Lstrips_both_wide
    cmp w5, w21
    csel w21, w5, w21, hi
    mov w4, w8
    b Lstrips_store_key
Lstrips_both_wide:
    mov w4, #1024
    b Lstrips_store_key
Lstrips_dead:
    mov w4, #1025
Lstrips_store_key:
    strh w4, [x15], #2
    ldr w5, [x7, x4, lsl #2]
    add w5, w5, #1
    str w5, [x7, x4, lsl #2]
    subs w1, w1, #1
    b.ne Lstrips_key
    mov w0, #0
    mov x1, x7
    mov w2, #513
Lstrips_prefix:
    ldp w3, w4, [x1]
    add w3, w3, w0
    stp w0, w3, [x1], #8
    add w0, w3, w4
    subs w2, w2, #1
    b.ne Lstrips_prefix
    movi v4.4s, #8, lsl #24
    mov x0, x19
    mov w1, #0
    add x8, x22, #8, lsl #12
    mov w12, #80
Lstrips_place:
    ldr q0, [x0], #32
    cbz w23, Lstrips_single
    ldr q1, [x0], #32
    smin v2.4s, v0.4s, v1.4s
    smax v3.4s, v0.4s, v1.4s
    mov v0.16b, v2.16b
    ins v0.d[1], v3.d[1]
Lstrips_single:
    ldrh w4, [x14], #2
    cmp w4, #1025
    b.eq Lstrips_place_next
    add v0.4s, v0.4s, v4.4s
    ushr v0.4s, v0.4s, #12
    ldr w5, [x7, x4, lsl #2]
    add w6, w5, #1
    str w6, [x7, x4, lsl #2]
    lsr w6, w5, #3
    and w5, w5, #7
    umaddl x6, w6, w12, x8
    add x6, x6, x5, lsl #1
    add x5, x6, #16
    add x15, x6, #32
    add x16, x6, #48
    st1 {v0.h}[0], [x6]
    st1 {v0.h}[4], [x5]
    st1 {v0.h}[2], [x15]
    st1 {v0.h}[6], [x16]
    strh w1, [x6, #64]
Lstrips_place_next:
    add w1, w1, #1
    cmp w1, w9
    b.lo Lstrips_place
Lstrips_built:
    ldr w0, [x7, #2044]
    ldr w1, [x7, #4092]
    ldr w2, [x7, #4096]
    stp w1, w2, [x22, #8]
    stp w20, w21, [x22, #24]
    sub w0, w2, w0
    str w0, [x22, #32]
    add x8, x22, #8, lsl #12
    mov w12, #80
    mov w4, #-1
Lstrips_pad:
    tst w2, #7
    b.eq Lstrips_done
    lsr w6, w2, #3
    and w5, w2, #7
    umaddl x6, w6, w12, x8
    strh w4, [x6, x5, lsl #1]
    add w2, w2, #1
    b Lstrips_pad
Lstrips_done:
    ret

.macro strip_range base, head, reach, low, high, first
    ldp w12, w13, [\base, #\head]
    ldr w16, [\base, #\reach]
    sub w1, \low, w12
    sub w1, w1, w16
    cmp w1, #0
    csel w1, wzr, w1, lt
    lsr w1, w1, w13
    subs w2, \high, w12
    csel w2, wzr, w2, lt
    csinc w1, w1, wzr, ge
    lsr w2, w2, w13
    mov w4, #511
    cmp w2, w4
    csel w2, w2, w4, lo
    cmp w1, w2
    csel w1, w1, w2, ls
    add x4, \base, #(64 + \first * 4)
    ldr w15, [x4, x1, lsl #2]
    add x4, x4, x2, lsl #2
    ldr w4, [x4, #4]
    cmp w15, w4
    lsr w1, w15, #3
    add w2, w4, #7
    lsr w2, w2, #3
    csel w2, w2, w1, lo
    umaddl x1, w1, w3, x17
    umaddl x2, w2, w3, x17
.endm

.macro strip_walk base, body
    area x0, \base
    add x17, x0, #8, lsl #12
    mov w16, #0x8000000
    add w1, w20, w16
    add w2, w22, w16
    lsr w1, w1, #12
    lsr w2, w2, #12
    dup v0.8h, w1
    dup v1.8h, w2
    add w1, w21, w16
    add w2, w23, w16
    lsr w1, w1, #12
    lsr w2, w2, #12
    dup v2.8h, w1
    dup v3.8h, w2
    sub sp, sp, #128
    stp q0, q1, [sp]
    stp q2, q3, [sp, #32]
    mov w3, #80
    strip_range x0, 0, 24, w20, w22, 0
    ldr w12, [x0, #32]
    cbnz w12, 7f
    mov x6, x1
    mov x7, x2
    cmp x6, x7
    b.hs 9f
    str xzr, [sp, #120]
    b 1f
7:
    stp x1, x2, [sp, #96]
    strip_range x0, 16, 28, w21, w23, 512
    stp x1, x2, [sp, #80]
    ldp w14, w15, [x0, #8]
    lsr w1, w14, #3
    add w2, w15, #7
    lsr w2, w2, #3
    cmp w14, w15
    csel w1, w1, w2, lo
    umaddl x1, w1, w3, x17
    umaddl x2, w2, w3, x17
    stp x1, x2, [sp, #64]
    mov w12, #32
    str x12, [sp, #120]
    ldp x6, x7, [sp, #96]
    cmp x6, x7
    b.hs 8f
1:
    ldp q4, q5, [x6]
    ldp q6, q7, [x6, #32]
    cmhs v4.8h, v1.8h, v4.8h
    cmhs v5.8h, v5.8h, v0.8h
    cmhs v6.8h, v3.8h, v6.8h
    cmhs v7.8h, v7.8h, v2.8h
    and v4.16b, v4.16b, v5.16b
    and v6.16b, v6.16b, v7.16b
    and v4.16b, v4.16b, v6.16b
    xtn v4.8b, v4.8h
    fmov x3, d4
    cbz x3, 3f
    and x3, x3, #0x0101010101010101
2:
    rbit x1, x3
    clz x1, x1
    sub x2, x3, #1
    and x3, x3, x2
    lsr x1, x1, #2
    add x1, x6, x1
    ldrh w2, [x1, #64]
    \body
    cbnz x3, 2b
    ldp q0, q1, [sp]
    ldp q2, q3, [sp, #32]
3:
    add x6, x6, #80
    cmp x6, x7
    b.lo 1b
8:
    ldr x12, [sp, #120]
    subs x12, x12, #16
    b.lt 9f
    str x12, [sp, #120]
    add x6, sp, #64
    add x6, x6, x12
    ldp x6, x7, [x6]
    cmp x6, x7
    b.lo 1b
    b 8b
9:
    add sp, sp, #128
.endm

.macro box_apart rec, a, b, c, d, away
    ldp \a, \b, [\rec]
    ldp \c, \d, [\rec, #8]
    sub \a, w22, \a
    sub \b, w23, \b
    sub \c, \c, w20
    sub \d, \d, w21
    orr \a, \a, \b
    orr \c, \c, \d
    orr \a, \a, \c
    tbnz \a, #31, \away
.endm

.macro sweep_body
    lsl w2, w2, #1
    add x16, x19, x2, lsl #5
    box_apart x16, w12, w13, w14, w15, 5f
    ldr w4, [x16, #24]
    str x2, [sp, #112]
    bl sweep_half
    ldr x2, [sp, #112]
5:
    add w2, w2, #1
    add x16, x19, x2, lsl #5
    box_apart x16, w12, w13, w14, w15, 6f
    ldr w4, [x16, #24]
    bl sweep_half
6:
.endm

.macro ball_body
    lsl w17, w2, #1
    add x16, x19, x17, lsl #5
    box_apart x16, w12, w13, w14, w15, 5f
    ldr w4, [x16, #24]
    lsl w2, w17, #3
    str x17, [sp, #112]
    bl Lball_half
    ldr x17, [sp, #112]
5:
    add w17, w17, #1
    add x16, x19, x17, lsl #5
    box_apart x16, w12, w13, w14, w15, 6f
    ldr w4, [x16, #24]
    lsl w2, w17, #3
    bl Lball_half
6:
.endm

.macro core_body
    add x16, x19, x2, lsl #5
    box_apart x16, w12, w13, w14, w15, 5f
    ldr w5, [x16, #24]
    lsl w2, w2, #4
    bl Lnc_half
    cbnz w4, Lnc_touch_pop
5:
.endm

.macro sweep_box off, along, up, cosine, sine, mask
    ldr q8, [x12, #\off]
    ldr q9, [x13, #\off]
    ldr q10, [x14, #\off]
    ldr q11, [x15, #\off]
    ldr q12, [x16, #\off]
    sub v8.4s, v8.4s, v16.4s
    sub v9.4s, v9.4s, v17.4s
    scvtf v8.4s, v8.4s
    scvtf v9.4s, v9.4s
    fmul \along\().4s, v8.4s, v24.4s
    fmul \up\().4s, v9.4s, v24.4s
    fmul \cosine\().4s, v10.4s, v24.4s
    fmul \sine\().4s, v11.4s, v24.4s
    fmla \along\().4s, v9.4s, v26.4s
    fmls \up\().4s, v8.4s, v26.4s
    fmla \cosine\().4s, v11.4s, v26.4s
    fmls \sine\().4s, v10.4s, v26.4s
    mov v13.16b, \along\().16b
    mov v14.16b, \up\().16b
    fmla v13.4s, \cosine\().4s, v12.4s
    fmla v14.4s, \sine\().4s, v12.4s
    fmaxnm \mask\().4s, \up\().4s, v14.4s
    fminnm v14.4s, \up\().4s, v14.4s
    fmaxnm v15.4s, \along\().4s, v13.4s
    fminnm v13.4s, \along\().4s, v13.4s
    fcmgt \mask\().4s, \mask\().4s, v29.4s
    fcmgt v14.4s, v28.4s, v14.4s
    fcmgt v15.4s, v15.4s, v30.4s
    fcmgt v13.4s, v31.4s, v13.4s
    and \mask\().16b, \mask\().16b, v14.16b
    and v15.16b, v15.16b, v13.16b
    and \mask\().16b, \mask\().16b, v15.16b
.endm

.macro sweep_exact along, up, cosine, sine, mask
    fsub v8.4s, \along\().4s, v18.4s
    fmul v8.4s, v8.4s, \sine\().4s
    fmls v8.4s, \cosine\().4s, \up\().4s
    fsub v9.4s, v19.4s, v18.4s
    mov v10.16b, v8.16b
    fmls v10.4s, \sine\().4s, v9.4s
    fmaxnm v11.4s, v8.4s, v10.4s
    fminnm v8.4s, v8.4s, v10.4s
    fsub v12.4s, v22.4s, \cosine\().4s
    fmul v12.4s, v12.4s, v20.4s
    fsub v13.4s, v29.4s, v23.4s
    fadd v13.4s, v13.4s, v13.4s
    fcmgt v11.4s, v11.4s, v13.4s
    fcmgt v12.4s, v12.4s, v8.4s
    fcmgt v14.4s, v23.4s, \cosine\().4s
    and v11.16b, v11.16b, v12.16b
    and v11.16b, v11.16b, v14.16b
    fsub v8.4s, v18.4s, \along\().4s
    fsub v10.4s, \along\().4s, v19.4s
    movi v13.2d, #0
    fmaxnm v8.4s, v8.4s, v10.4s
    fmaxnm v8.4s, v8.4s, v13.4s
    fmul v8.4s, v8.4s, v8.4s
    fmla v8.4s, \up\().4s, \up\().4s
    fmul v10.4s, \up\().4s, v28.4s
    fcmgt v10.4s, v10.4s, v8.4s
    fcmgt v12.4s, \up\().4s, v29.4s
    and v10.16b, v10.16b, v12.16b
    orr v11.16b, v11.16b, v10.16b
    and \mask\().16b, \mask\().16b, v11.16b
.endm

sweep:
    stp x19, x20, [sp, #-16]!
    stp x21, x22, [sp, #-16]!
    stp x23, x30, [sp, #-16]!
    str wzr, [x28, #TC.nnear]
    str wzr, [x28, #TC.near_full]
    ldr x4, [x28, #TC.src]
    ldp x8, x9, [x4]
    area x10, UX
    area x11, UY
    ldr d1, [x10, x21, lsl #3]
    ldr d2, [x11, x21, lsl #3]
    ldr d3, [x28, #TC.sm_lo]
    ldr d4, [x28, #TC.sm_span]
    fadd d4, d3, d4
    ldr d5, [x28, #TC.md_rmax]
    add x16, x24, #sweep_reach
    ldp d6, d7, [x16]
    fmadd d7, d5, d6, d7
    ldr w0, [x8, x21, lsl #2]
    ldr w1, [x9, x21, lsl #2]
    scvtf d8, w0
    scvtf d9, w1
    dup v16.4s, w0
    dup v17.4s, w1
    fmsub d8, d5, d2, d8
    fmadd d9, d5, d1, d9
    fmadd d10, d3, d1, d8
    fmadd d8, d4, d1, d8
    fmadd d11, d3, d2, d9
    fmadd d9, d4, d2, d9
    fminnm d12, d10, d8
    fmaxnm d10, d10, d8
    fminnm d13, d11, d9
    fmaxnm d11, d11, d9
    fsub d12, d12, d7
    fadd d10, d10, d7
    fsub d13, d13, d7
    fadd d11, d11, d7
    fcvtns w20, d12
    fcvtns w22, d10
    fcvtns w21, d13
    fcvtns w23, d11
    add x16, x24, #sweep_noise
    ldp d6, d12, [x16]
    fmsub d6, d4, d12, d6
    fcvt s29, d6
    fcvt s24, d1
    fcvt s26, d2
    fcvt s18, d3
    fcvt s19, d4
    fcvt s20, d7
    dup v29.4s, v29.s[0]
    dup v24.4s, v24.s[0]
    dup v26.4s, v26.s[0]
    dup v18.4s, v18.s[0]
    dup v19.4s, v19.s[0]
    dup v20.4s, v20.s[0]
    fmov v22.4s, #1.0
    fmov v23.4s, #0.5
    fsub v30.4s, v18.4s, v20.4s
    fadd v31.4s, v19.4s, v20.4s
    fadd v28.4s, v20.4s, v20.4s
    address x19, x28, SRC_BLOCKS
    area x10, FX
    area x11, FY
    area x5, FL
    strip_walk SRC_STRIPS, sweep_body
Lsweep_done:
    ldr w0, [x28, #TC.nnear]
    ands w1, w0, #3
    b.eq Lsweep_packed
    lsr w2, w0, #2
    add w2, w2, w2, lsl #1
    area x3, NEAR
    ldr s0, [x3]
    ldr s1, [x3, #16]
    ldr s2, [x3, #32]
    ldr s3, [x3, #48]
    ldr s4, [x3, #64]
    ldr s5, [x3, #80]
    add x3, x3, x2, lsl #5
    add x3, x3, x1, lsl #2
Lsweep_pad:
    str s0, [x3]
    str s1, [x3, #16]
    str s2, [x3, #32]
    str s3, [x3, #48]
    str s4, [x3, #64]
    str s5, [x3, #80]
    add x3, x3, #4
    add w1, w1, #1
    cmp w1, #4
    b.lo Lsweep_pad
Lsweep_packed:
    ldp x23, x30, [sp], #16
    ldp x21, x22, [sp], #16
    ldp x19, x20, [sp], #16
    ret

sweep_half:
    add x12, x8, x2, lsl #5
    add x13, x9, x2, lsl #5
    add x14, x10, x2, lsl #5
    add x15, x11, x2, lsl #5
    add x16, x5, x2, lsl #5
    sweep_box 0, v0, v1, v2, v3, v21
    sweep_box 16, v4, v5, v6, v7, v25
    orr v8.16b, v21.16b, v25.16b
    umaxp v8.4s, v8.4s, v8.4s
    fmov x17, d8
    cbz x17, Lsweep_half_done
    sweep_exact v0, v1, v2, v3, v21
    sweep_exact v4, v5, v6, v7, v25
    xtn v8.4h, v21.4s
    xtn2 v8.8h, v25.4s
    xtn v8.8b, v8.8h
    fmov x17, d8
    and x17, x17, #0x0101010101010101
    mul x17, x17, x26
    lsr x17, x17, #56
    ands w4, w4, w17
    b.eq Lsweep_half_done
    stp x0, x3, [sp, #-16]!
    stp x6, x7, [sp, #-16]!
    area x3, NEAR
    ldr w0, [x28, #TC.nnear]
    lsl w2, w2, #3
    lsr w6, w0, #2
    add w6, w6, w6, lsl #1
    and w7, w0, #3
    add x17, x3, x6, lsl #5
    add x17, x17, x7, lsl #2
Lsweep_half_keep:
    rbit w1, w4
    clz w1, w1
    sub w6, w4, #1
    and w4, w4, w6
    ldr w6, [x12, x1, lsl #2]
    ldr w7, [x13, x1, lsl #2]
    str w6, [x17]
    str w7, [x17, #16]
    ldr w6, [x14, x1, lsl #2]
    ldr w7, [x15, x1, lsl #2]
    str w6, [x17, #32]
    str w7, [x17, #48]
    ldr w6, [x16, x1, lsl #2]
    add w7, w2, w1
    str w6, [x17, #64]
    str w7, [x17, #80]
    add w0, w0, #1
    tst w0, #3
    mov x6, #84
    mov x7, #4
    csel x6, x6, x7, eq
    add x17, x17, x6
    cbnz w4, Lsweep_half_keep
    cmp w0, #(NEAR_MAX - 16)
    b.ls Lsweep_half_fits
    str w0, [x28, #TC.near_full]
    mov w0, #1
Lsweep_half_fits:
    str w0, [x28, #TC.nnear]
    ldp x6, x7, [sp], #16
    ldp x0, x3, [sp], #16
Lsweep_half_done:
    ret

ball_near:
    ldr w12, [x28, #TC.near_full]
    cbnz w12, ball
    ldr x4, [x28, #TC.src]
    ldp x8, x9, [x4]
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
    fneg d10, d4
    add x16, x28, #TC.px
    stp d6, d8, [x16]
    stp d10, d2, [x16, #16]
    fcvtns w0, d6
    fcvtns w1, d8
    dup v16.4s, w0
    dup v17.4s, w1
    fcvt s24, d10
    fcvt s26, d2
    dup v24.4s, v24.s[0]
    dup v26.4s, v26.s[0]
    ldr d12, [x28, #TC.md_rmax]
    fcvt s28, d12
    dup v21.4s, v28.s[0]
    fmov v22.4s, #1.0
    fmov v23.4s, #0.5
    fmov s30, #1.0
    add x16, x24, #plus_inf
    ld1r {v29.4s}, [x16]
    ldr q20, [x24]
    movi v19.4s, #4
    movi v31.4s, #0
    movi v25.2d, #0
    movi v27.2d, #0
    movi v11.2d, #0
    area x4, NEAR
    ldr w7, [x28, #TC.nnear]
    mov x5, x4
Lball_near_group:
    ldp q0, q1, [x5]
    ldp q4, q6, [x5, #32]
    ldr q14, [x5, #64]
    add x5, x5, #96
    sub v0.4s, v16.4s, v0.4s
    sub v2.4s, v17.4s, v1.4s
    scvtf v0.4s, v0.4s
    scvtf v2.4s, v2.4s
    fmul v8.4s, v4.4s, v2.4s
    fmls v8.4s, v6.4s, v0.4s
    fmul v10.4s, v26.4s, v4.4s
    fmls v10.4s, v24.4s, v6.4s
    fsub v12.4s, v22.4s, v10.4s
    fdiv v12.4s, v8.4s, v12.4s
    mov v3.16b, v0.16b
    mov v5.16b, v2.16b
    fmla v3.4s, v12.4s, v24.4s
    fmla v5.4s, v12.4s, v26.4s
    fmul v3.4s, v3.4s, v4.4s
    fmla v3.4s, v5.4s, v6.4s
    fcmgt v8.4s, v8.4s, v22.4s
    fcmgt v9.4s, v23.4s, v10.4s
    fcmge v5.4s, v3.4s, v31.4s
    fcmge v3.4s, v14.4s, v3.4s
    and v8.16b, v8.16b, v9.16b
    and v3.16b, v3.16b, v5.16b
    and v8.16b, v8.16b, v3.16b
    bif v12.16b, v29.16b, v8.16b
    fmul v18.4s, v0.4s, v24.4s
    fmla v18.4s, v2.4s, v26.4s
    fneg v18.4s, v18.4s
    fmul v6.4s, v0.4s, v0.4s
    fmla v6.4s, v2.4s, v2.4s
    fadd v14.4s, v18.4s, v18.4s
    fmul v0.4s, v14.4s, v14.4s
    fcmgt v4.4s, v18.4s, v22.4s
    fcmgt v0.4s, v0.4s, v6.4s
    fdiv v6.4s, v6.4s, v14.4s
    and v4.16b, v4.16b, v0.16b
    fcmgt v8.4s, v12.4s, v6.4s
    and v4.16b, v4.16b, v8.16b
    bit v12.16b, v6.16b, v4.16b
    bit v10.16b, v18.16b, v4.16b
    fcmgt v8.4s, v21.4s, v12.4s
    bit v21.16b, v12.16b, v8.16b
    bit v25.16b, v10.16b, v8.16b
    bit v27.16b, v4.16b, v8.16b
    bit v11.16b, v20.16b, v8.16b
    add v20.4s, v20.4s, v19.4s
    subs w7, w7, #4
    b.gt Lball_near_group
    fminnmv s14, v21.4s
    fcmp s14, s28
    b.ge Lball_near_miss
    dup v0.4s, v14.s[0]
    fcmeq v0.4s, v21.4s, v0.4s
    orn v0.16b, v11.16b, v0.16b
    uminv s0, v0.4s
    fmov w1, s0
    and w2, w1, #3
    address x16, x28, SCRATCH
    stp q25, q27, [x16]
    add x16, x16, x2, lsl #2
    ldr s30, [x16]
    ldr w12, [x16, #16]
    fmov s28, s14
    mov w14, #-1
    fdiv s18, s30, s28
    fmov s20, #1.0
    fsub s18, s20, s18
    cmp w12, #0
    fcsel s30, s18, s30, ne
    lsr w3, w1, #2
    add w3, w3, w3, lsl #1
    add x4, x4, x3, lsl #5
    add x4, x4, x2, lsl #2
    ldr w3, [x4, #80]
    csel w14, w14, w3, ne
    str w14, [x28, #TC.contact]
    b Lball_finish_nopop
Lball_near_miss:
    mov w0, #0
    ret

ball:
    stp x19, x20, [sp, #-16]!
    stp x21, x22, [sp, #-16]!
    stp x23, x30, [sp, #-16]!
    ldr x4, [x28, #TC.src]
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
    fneg d10, d4
    str d6, [x28, #TC.px]
    str d8, [x28, #TC.py]
    str d10, [x28, #TC.nx]
    str d2, [x28, #TC.ny]
    fcvtns w0, d6
    fcvtns w1, d8
    dup v16.4s, w0
    dup v17.4s, w1
    fcvt s24, d10
    fcvt s26, d2
    dup v24.4s, v24.s[0]
    dup v26.4s, v26.s[0]
    ldr d12, [x28, #TC.md_rmax]
    fcvt s28, d12
    dup v28.4s, v28.s[0]
    add x16, x24, #one_s
    ld1r {v22.4s}, [x16]
    fmov s30, s22
    add x16, x24, #half_s
    ld1r {v23.4s}, [x16]
    add x16, x24, #plus_inf
    ld1r {v29.4s}, [x16]
    movi v31.4s, #0
    add x16, x24, #lane_bits
    ldp q25, q27, [x16]
    fmadd d6, d12, d10, d6
    fmadd d8, d12, d2, d8
    fcvtns w0, d6
    fcvtns w1, d8
    fcvtns w2, d12
    sub w20, w0, w2
    add w22, w0, w2
    sub w21, w1, w2
    add w23, w1, w2
    address x19, x28, SRC_BLOCKS
    area x10, FX
    area x11, FY
    area x5, FL
    strip_walk SRC_STRIPS, ball_body
    b Lball_finish
Lball_half:
    add x16, x8, x2, lsl #2
    ldp q14, q15, [x16]
    sub v0.4s, v16.4s, v14.4s
    sub v1.4s, v16.4s, v15.4s
    add x16, x9, x2, lsl #2
    ldp q14, q15, [x16]
    sub v2.4s, v17.4s, v14.4s
    sub v3.4s, v17.4s, v15.4s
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
    fmul v11.4s, v26.4s, v5.4s
    fmls v10.4s, v24.4s, v6.4s
    fmls v11.4s, v24.4s, v7.4s
    fsub v12.4s, v22.4s, v10.4s
    fsub v13.4s, v22.4s, v11.4s
    movi v15.4s, #4
    add v15.4s, v28.4s, v15.4s
    dup v14.4s, w4
    and v21.16b, v14.16b, v27.16b
    and v20.16b, v14.16b, v25.16b
    cmgt v20.4s, v20.4s, v31.4s
    cmgt v21.4s, v21.4s, v31.4s
    fmul v18.4s, v15.4s, v12.4s
    fmul v19.4s, v15.4s, v13.4s
    fcmgt v18.4s, v18.4s, v8.4s
    fcmgt v19.4s, v19.4s, v9.4s
    and v18.16b, v18.16b, v20.16b
    and v19.16b, v19.16b, v21.16b
    fcmgt v14.4s, v8.4s, v22.4s
    and v18.16b, v18.16b, v14.16b
    fcmgt v14.4s, v9.4s, v22.4s
    and v19.16b, v19.16b, v14.16b
    fcmgt v14.4s, v23.4s, v10.4s
    and v18.16b, v18.16b, v14.16b
    fcmgt v14.4s, v23.4s, v11.4s
    and v19.16b, v19.16b, v14.16b
    orr v14.16b, v18.16b, v19.16b
    umaxp v14.4s, v14.4s, v14.4s
    fmov x12, d14
    cbnz x12, Lball_half_slow
    fmul v18.4s, v0.4s, v24.4s
    fmul v19.4s, v1.4s, v24.4s
    fmla v18.4s, v2.4s, v26.4s
    fmla v19.4s, v3.4s, v26.4s
    fneg v18.4s, v18.4s
    fneg v19.4s, v19.4s
    fcmgt v4.4s, v18.4s, v22.4s
    fcmgt v5.4s, v19.4s, v22.4s
    and v4.16b, v4.16b, v20.16b
    and v5.16b, v5.16b, v21.16b
    orr v14.16b, v4.16b, v5.16b
    umaxp v14.4s, v14.4s, v14.4s
    fmov x12, d14
    cbz x12, Lball_next
    fmul v0.4s, v0.4s, v0.4s
    fmul v1.4s, v1.4s, v1.4s
    fmla v0.4s, v2.4s, v2.4s
    fmla v1.4s, v3.4s, v3.4s
    fadd v12.4s, v18.4s, v18.4s
    fadd v13.4s, v19.4s, v19.4s
    fmul v6.4s, v12.4s, v12.4s
    fmul v7.4s, v13.4s, v13.4s
    fcmgt v6.4s, v6.4s, v0.4s
    fcmgt v7.4s, v7.4s, v1.4s
    and v4.16b, v4.16b, v6.16b
    and v5.16b, v5.16b, v7.16b
    fmul v6.4s, v15.4s, v12.4s
    fmul v7.4s, v15.4s, v13.4s
    fcmgt v6.4s, v6.4s, v0.4s
    fcmgt v7.4s, v7.4s, v1.4s
    and v4.16b, v4.16b, v6.16b
    and v5.16b, v5.16b, v7.16b
    orr v14.16b, v4.16b, v5.16b
    umaxp v14.4s, v14.4s, v14.4s
    fmov x12, d14
    cbz x12, Lball_next
    fdiv v12.4s, v0.4s, v12.4s
    fdiv v13.4s, v1.4s, v13.4s
    bif v12.16b, v29.16b, v4.16b
    bif v13.16b, v29.16b, v5.16b
    fminnm v14.4s, v12.4s, v13.4s
    fminnmv s14, v14.4s
    fcmp s28, s14
    b.le Lball_next
    dup v28.4s, v14.s[0]
    fcmeq v8.4s, v12.4s, v28.4s
    fcmeq v9.4s, v13.4s, v28.4s
    xtn v20.4h, v8.4s
    xtn2 v20.8h, v9.4s
    xtn v20.8b, v20.8h
    fmov x12, d20
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x14, x12, #56
    rbit w14, w14
    clz w14, w14
    lsl w12, w14, #2
    mov w13, #0x01010101
    mul w12, w12, w13
    mov w13, #0x100
    movk w13, #0x302, lsl #16
    add w12, w12, w13
    fmov s20, w12
    tbl v18.8b, {v18.16b, v19.16b}, v20.8b
    fdiv s18, s18, s28
    fsub s30, s22, s18
    mov w14, #-1
    b Lball_contact
Lball_half_slow:
    fdiv v12.4s, v8.4s, v12.4s
    fdiv v13.4s, v9.4s, v13.4s
    mov v14.16b, v0.16b
    mov v15.16b, v1.16b
    fmla v14.4s, v12.4s, v24.4s
    fmla v15.4s, v13.4s, v24.4s
    mov v8.16b, v2.16b
    mov v9.16b, v3.16b
    fmla v8.4s, v12.4s, v26.4s
    fmla v9.4s, v13.4s, v26.4s
    fmul v14.4s, v14.4s, v4.4s
    fmul v15.4s, v15.4s, v5.4s
    fmla v14.4s, v8.4s, v6.4s
    fmla v15.4s, v9.4s, v7.4s
    fcmge v4.4s, v14.4s, v31.4s
    fcmge v5.4s, v15.4s, v31.4s
    and v8.16b, v18.16b, v4.16b
    and v9.16b, v19.16b, v5.16b
    add x16, x5, x2, lsl #2
    ldp q18, q19, [x16]
    fcmge v4.4s, v18.4s, v14.4s
    fcmge v5.4s, v19.4s, v15.4s
    and v8.16b, v8.16b, v4.16b
    and v9.16b, v9.16b, v5.16b
    bif v12.16b, v29.16b, v8.16b
    bif v13.16b, v29.16b, v9.16b
    fmul v18.4s, v0.4s, v24.4s
    fmul v19.4s, v1.4s, v24.4s
    fmla v18.4s, v2.4s, v26.4s
    fmla v19.4s, v3.4s, v26.4s
    fneg v18.4s, v18.4s
    fneg v19.4s, v19.4s
    fcmgt v4.4s, v18.4s, v22.4s
    fcmgt v5.4s, v19.4s, v22.4s
    and v4.16b, v4.16b, v20.16b
    and v5.16b, v5.16b, v21.16b
    orr v14.16b, v4.16b, v5.16b
    umaxp v14.4s, v14.4s, v14.4s
    fmov x12, d14
    cbz x12, Lball_slow_edge_only
    fmul v6.4s, v0.4s, v0.4s
    fmul v7.4s, v1.4s, v1.4s
    fmla v6.4s, v2.4s, v2.4s
    fmla v7.4s, v3.4s, v3.4s
    fadd v14.4s, v18.4s, v18.4s
    fadd v15.4s, v19.4s, v19.4s
    fmul v0.4s, v14.4s, v14.4s
    fmul v1.4s, v15.4s, v15.4s
    fcmgt v0.4s, v0.4s, v6.4s
    fcmgt v1.4s, v1.4s, v7.4s
    and v4.16b, v4.16b, v0.16b
    and v5.16b, v5.16b, v1.16b
    movi v0.4s, #4
    add v0.4s, v28.4s, v0.4s
    fmul v1.4s, v0.4s, v14.4s
    fmul v2.4s, v0.4s, v15.4s
    fcmgt v1.4s, v1.4s, v6.4s
    fcmgt v2.4s, v2.4s, v7.4s
    and v4.16b, v4.16b, v1.16b
    and v5.16b, v5.16b, v2.16b
    orr v0.16b, v4.16b, v5.16b
    umaxp v0.4s, v0.4s, v0.4s
    fmov x12, d0
    cbz x12, Lball_slow_edge_only
    fdiv v6.4s, v6.4s, v14.4s
    fdiv v7.4s, v7.4s, v15.4s
    fcmgt v8.4s, v12.4s, v6.4s
    fcmgt v9.4s, v13.4s, v7.4s
    and v4.16b, v4.16b, v8.16b
    and v5.16b, v5.16b, v9.16b
    bit v12.16b, v6.16b, v4.16b
    bit v13.16b, v7.16b, v5.16b
    b Lball_slow_min
Lball_slow_edge_only:
    movi v4.4s, #0
    movi v5.4s, #0
Lball_slow_min:
    fminnm v14.4s, v12.4s, v13.4s
    fminnmv s14, v14.4s
    fcmp s28, s14
    b.le Lball_next
    dup v28.4s, v14.s[0]
    fcmeq v8.4s, v12.4s, v28.4s
    fcmeq v9.4s, v13.4s, v28.4s
    xtn v20.4h, v8.4s
    xtn2 v20.8h, v9.4s
    xtn v20.8b, v20.8h
    fmov x12, d20
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x14, x12, #56
    rbit w14, w14
    clz w14, w14
    lsl w12, w14, #2
    mov w13, #0x01010101
    mul w12, w12, w13
    mov w13, #0x100
    movk w13, #0x302, lsl #16
    add w12, w12, w13
    fmov s20, w12
    tbl v30.8b, {v10.16b, v11.16b}, v20.8b
    tbl v21.8b, {v4.16b, v5.16b}, v20.8b
    fmov w12, s21
    cbz w12, Lball_edge
    tbl v18.8b, {v18.16b, v19.16b}, v20.8b
    fdiv s18, s18, s28
    fsub s30, s22, s18
    mov w14, #-1
    b Lball_contact
Lball_edge:
    add w14, w14, w2
Lball_contact:
    str w14, [x28, #TC.contact]
Lball_next:
    ret
Lball_finish:
    ldp x23, x30, [sp], #16
    ldp x21, x22, [sp], #16
    ldp x19, x20, [sp], #16
Lball_finish_nopop:
    mov w0, #0
    fcvt d28, s28
    ldr d6, [x28, #TC.md_rmax]
    ldr d20, [x24, #one]
    fsub d7, d6, d20
    add x16, x24, #minus_half_s
    ldr s20, [x16]
    fadd d6, d28, d28
    ldr d21, [x28, #TC.md_deduct]
    fsub d0, d6, d21
    ldr d22, [x28, #TC.md_min]
    fcmp d28, d7
    fccmp s30, s20, #2, lt
    fccmp d0, d22, #1, ls
    b.lt Lball_no
    add x16, x28, #TC.px
    stp d0, d6, [x16, #48]
    ldp d2, d4, [x16]
    ldp d20, d21, [x16, #16]
    fmadd d2, d28, d20, d2
    fmadd d4, d28, d21, d4
    stp d2, d4, [x16, #32]
    add w0, w0, #1
    ldr d20, [x28, #TC.md_tie]
    fcmp d28, d20
    b.gt near_core
Lball_no:
    ret

near_core:
    ldr w12, [x28, #TC.setE + SET.nc]
    cbz w12, Lball_no
    stp x19, x20, [sp, #-16]!
    stp x21, x22, [sp, #-16]!
    stp x23, x30, [sp, #-16]!
    address x19, x28, RAW_BLOCKS
    ldr w12, [x28, #TC.nblocks_core]
    cbnz w12, Lnear_core_ready
    ldr w0, [x28, #TC.nblocks]
    str x0, [sp, #-16]!
    add x4, x28, #TC.setE
    bl make_blocks
    ldr x0, [sp], #16
    ldr w20, [x28, #TC.nblocks]
    str w20, [x28, #TC.nblocks_core]
    str w0, [x28, #TC.nblocks]
    address x19, x28, RAW_BLOCKS
    area x22, CORE_STRIPS
    mov w23, #0
    bl build_strips
    address x19, x28, RAW_BLOCKS
Lnear_core_ready:
    area x8, E_X
    area x9, E_Y
    add x16, x28, #TC.cx
    ld1r {v24.2d}, [x16]
    add x16, x28, #TC.cy
    ld1r {v26.2d}, [x16]
    ldr d12, [x28, #TC.cx]
    fcvtns w0, d12
    ldr d12, [x28, #TC.cy]
    fcvtns w1, d12
    ldr d12, [x24, #tie_near]
    ldr w12, [x28, #TC.med_role]
    cmp w12, #2
    b.ne Lnear_core_reach
    ldr d12, [x28, #TC.span]
    ldr d29, [x24, #half]
    fmul d12, d12, d29
    ldr d29, [x28, #TC.save + 136]
    fadd d12, d12, d29
Lnear_core_reach:
    fcvtns w2, d12
    sub w20, w0, w2
    add w22, w0, w2
    sub w21, w1, w2
    add w23, w1, w2
    sub w0, w20, #1
    add w1, w22, #1
    dup v16.4s, w0
    dup v17.4s, w1
    sub w0, w21, #1
    add w1, w23, #1
    dup v18.4s, w0
    dup v19.4s, w1
    dup v28.2d, v12.d[0]
    fmul v28.2d, v28.2d, v28.2d
    add x16, x24, #one
    ld1r {v30.2d}, [x16]
    movi v14.2d, #0
    strip_walk CORE_STRIPS, core_body
    b Lnc_clear
Lnc_half:
    add x16, x8, x2, lsl #2
    ldr q0, [x16]
    ldr q4, [x16, #4]
    add x16, x9, x2, lsl #2
    ldr q2, [x16]
    ldr q6, [x16, #4]
    smin v8.4s, v0.4s, v4.4s
    smax v9.4s, v0.4s, v4.4s
    smin v10.4s, v2.4s, v6.4s
    smax v11.4s, v2.4s, v6.4s
    cmge v8.4s, v17.4s, v8.4s
    cmge v9.4s, v9.4s, v16.4s
    cmge v10.4s, v19.4s, v10.4s
    cmge v11.4s, v11.4s, v18.4s
    and v8.16b, v8.16b, v9.16b
    and v10.16b, v10.16b, v11.16b
    and v8.16b, v8.16b, v10.16b
    umaxp v8.4s, v8.4s, v8.4s
    fmov x12, d8
    cbz x12, Lnc_half_skip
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
    fsub v4.2d, v4.2d, v0.2d
    fsub v5.2d, v5.2d, v1.2d
    fsub v6.2d, v6.2d, v2.2d
    fsub v7.2d, v7.2d, v3.2d
    fsub v0.2d, v24.2d, v0.2d
    fsub v1.2d, v24.2d, v1.2d
    fsub v2.2d, v26.2d, v2.2d
    fsub v3.2d, v26.2d, v3.2d
    fmul v10.2d, v0.2d, v4.2d
    fmul v11.2d, v1.2d, v5.2d
    fmla v10.2d, v2.2d, v6.2d
    fmla v11.2d, v3.2d, v7.2d
    fmul v12.2d, v4.2d, v4.2d
    fmul v13.2d, v5.2d, v5.2d
    fmla v12.2d, v6.2d, v6.2d
    fmla v13.2d, v7.2d, v7.2d
    fdiv v10.2d, v10.2d, v12.2d
    fdiv v11.2d, v11.2d, v13.2d
    fmaxnm v10.2d, v10.2d, v14.2d
    fmaxnm v11.2d, v11.2d, v14.2d
    fminnm v10.2d, v10.2d, v30.2d
    fminnm v11.2d, v11.2d, v30.2d
    fmls v0.2d, v10.2d, v4.2d
    fmls v1.2d, v11.2d, v5.2d
    fmls v2.2d, v10.2d, v6.2d
    fmls v3.2d, v11.2d, v7.2d
    fmul v0.2d, v0.2d, v0.2d
    fmul v1.2d, v1.2d, v1.2d
    fmla v0.2d, v2.2d, v2.2d
    fmla v1.2d, v3.2d, v3.2d
    fcmgt v0.2d, v28.2d, v0.2d
    fcmgt v1.2d, v28.2d, v1.2d
    uzp1 v12.4s, v0.4s, v1.4s
    xtn v12.4h, v12.4s
    xtn v12.8b, v12.8h
    fmov x12, d12
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x4, x12, #56
    and w4, w4, w5
    cbnz w4, Lnc_try_ret
Lnc_half_skip:
    mov w4, #0
    add w2, w2, #4
    lsr w5, w5, #4
    cbnz w5, Lnc_half
Lnc_try_ret:
    ret
Lnc_touch_pop:
    add sp, sp, #128
Lnc_touch:
    ldp x23, x30, [sp], #16
    ldp x21, x22, [sp], #16
    ldp x19, x20, [sp], #16
    mov w0, #0
    ret
Lnc_clear:
    ldp x23, x30, [sp], #16
    ldp x21, x22, [sp], #16
    ldp x19, x20, [sp], #16
    mov w0, #1
    ret

.macro medial_bucket x, y, id
    ldr w12, [x28, #TC.mg_bx]
    ldr w13, [x28, #TC.mg_by]
    sub w12, \x, w12
    sub w13, \y, w13
    ubfx w12, w12, #18, #6
    ubfx w13, w13, #18, #6
    add w12, w12, w13, lsl #6
    add x12, x6, x12, lsl #2
    ldr w13, [x12]
    area x7, MED_CELLS
    tbnz w13, #31, 1f
    add x14, x7, x13, lsl #7
    ldr w10, [x14, #100]
    cmp w10, #8
    b.lo 2f
1:
    ldr w10, [x28, #TC.med_cells]
    str w10, [x12]
    add x14, x7, x10, lsl #7
    add w10, w10, #1
    str w10, [x28, #TC.med_cells]
    mvni v0.4s, #128, lsl #24
    stp q0, q0, [x14, #64]
    str w13, [x14, #96]
    mov w10, #0
2:
    add x12, x14, x10, lsl #2
    str \x, [x12]
    str \y, [x12, #32]
    str \id, [x12, #64]
    add w10, w10, #1
    str w10, [x14, #100]
.endm

med_grid_add:
    ldr w12, [x28, #TC.med_grid_ready]
    cbnz w12, Lmga_insert
    cmp w2, #47
    b.lo Lmga_done
    mov w12, #1
    str w12, [x28, #TC.med_grid_ready]
    area x6, MED_HEAD
    mov w12, #-1
    dup v0.4s, w12
    mov x7, x6
    mov w13, #256
Lmga_init:
    stp q0, q0, [x7], #32
    stp q0, q0, [x7], #32
    subs w13, w13, #1
    b.ne Lmga_init
    str wzr, [x28, #TC.med_cells]
    area x16, MD_X
    area x17, MD_Y
    mov w15, #0
Lmga_bulk:
    ldr w8, [x16, x15, lsl #2]
    ldr w9, [x17, x15, lsl #2]
    medial_bucket w8, w9, w15
    add w15, w15, #1
    cmp w15, #48
    b.lo Lmga_bulk
Lmga_done:
    ret
Lmga_insert:
    area x6, MED_HEAD
    medial_bucket w0, w1, w2
    ret

near_scan:
    ldr d0, [x28, #TC.span]
    ldr d29, [x24, #medial_near]
    fmul d0, d0, d29
    ldr d29, [x24, #medial_reach]
    fmaxnm d0, d0, d29
    fcvtzs w3, d0
    fmul d1, d0, d0
    fcvt s0, d1
    area x4, MD_X
    area x5, MD_Y
    ldr w8, [x28, #TC.nmed]
    sub w9, w8, #5
    ldr w10, [x28, #TC.med_start]
    cmp w9, w10
    csel w9, w10, w9, lt
    cmp w9, #0
    b.le Lnear_scan_clear
    ldr w12, [x28, #TC.med_grid_ready]
    cbnz w12, Lnear_scan_grid
    dup v0.4s, v0.s[0]
    dup v2.4s, w0
    dup v4.4s, w1
    mov w2, #0
Lnear_scan_near:
    mov w10, w9
    subs w10, w10, w2
    b.le Lnear_scan_clear
    add x16, x4, x2, lsl #2
    ldp q20, q21, [x16]
    sub v6.4s, v2.4s, v20.4s
    sub v7.4s, v2.4s, v21.4s
    add x16, x5, x2, lsl #2
    ldp q20, q21, [x16]
    sub v14.4s, v4.4s, v20.4s
    sub v15.4s, v4.4s, v21.4s
    scvtf v6.4s, v6.4s
    scvtf v7.4s, v7.4s
    scvtf v14.4s, v14.4s
    scvtf v15.4s, v15.4s
    fmul v6.4s, v6.4s, v6.4s
    fmul v7.4s, v7.4s, v7.4s
    fmla v6.4s, v14.4s, v14.4s
    fmla v7.4s, v15.4s, v15.4s
    fcmgt v10.4s, v0.4s, v6.4s
    fcmgt v11.4s, v0.4s, v7.4s
    add x16, x4, x2, lsl #2
    ldp q20, q21, [x16, #32]
    sub v8.4s, v2.4s, v20.4s
    sub v9.4s, v2.4s, v21.4s
    add x16, x5, x2, lsl #2
    ldp q20, q21, [x16, #32]
    sub v14.4s, v4.4s, v20.4s
    sub v15.4s, v4.4s, v21.4s
    scvtf v8.4s, v8.4s
    scvtf v9.4s, v9.4s
    scvtf v14.4s, v14.4s
    scvtf v15.4s, v15.4s
    fmul v8.4s, v8.4s, v8.4s
    fmul v9.4s, v9.4s, v9.4s
    fmla v8.4s, v14.4s, v14.4s
    fmla v9.4s, v15.4s, v15.4s
    fcmgt v12.4s, v0.4s, v8.4s
    fcmgt v13.4s, v0.4s, v9.4s
    dup v14.4s, w10
    ldp q20, q21, [x24]
    cmgt v16.4s, v14.4s, v20.4s
    cmgt v17.4s, v14.4s, v21.4s
    add x16, x24, #iota + 32
    ldp q20, q21, [x16]
    cmgt v15.4s, v14.4s, v21.4s
    cmgt v14.4s, v14.4s, v20.4s
    and v10.16b, v10.16b, v16.16b
    and v11.16b, v11.16b, v17.16b
    and v12.16b, v12.16b, v14.16b
    and v13.16b, v13.16b, v15.16b
    orr v14.16b, v10.16b, v12.16b
    orr v15.16b, v11.16b, v13.16b
    orr v20.16b, v14.16b, v15.16b
    umaxp v20.4s, v20.4s, v20.4s
    fmov x12, d20
    cbnz x12, Lnear_scan_lin_hit
    add w2, w2, #16
    b Lnear_scan_near
Lnear_scan_lin_hit:
    add x16, x24, #plus_inf
    ld1r {v20.4s}, [x16]
    bif v6.16b, v20.16b, v10.16b
    bif v7.16b, v20.16b, v11.16b
    bif v8.16b, v20.16b, v12.16b
    bif v9.16b, v20.16b, v13.16b
    fminnm v10.4s, v6.4s, v8.4s
    fminnm v11.4s, v7.4s, v9.4s
    fminnm v10.4s, v10.4s, v11.4s
    fminnmv s10, v10.4s
    dup v10.4s, v10.s[0]
    fcmeq v6.4s, v6.4s, v10.4s
    fcmeq v7.4s, v7.4s, v10.4s
    fcmeq v8.4s, v8.4s, v10.4s
    fcmeq v9.4s, v9.4s, v10.4s
    xtn v29.4h, v6.4s
    xtn2 v29.8h, v7.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x10, x12, #56
    xtn v29.4h, v8.4s
    xtn2 v29.8h, v9.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x11, x12, #56
    orr w10, w10, w11, lsl #8
    rbit w10, w10
    clz w10, w10
    add w2, w2, w10
    str w2, [x28, #TC.near_best]
    b Lnear_scan_hit
Lnear_scan_grid:
    add w3, w3, #2
    ldr w12, [x28, #TC.mg_bx]
    ldr w13, [x28, #TC.mg_by]
    sub w12, w0, w12
    sub w13, w1, w13
    sub w6, w12, w3
    asr w6, w6, #18
    add w7, w12, w3
    asr w7, w7, #18
    sub w14, w13, w3
    asr w14, w14, #18
    add w15, w13, w3
    asr w15, w15, #18
    area x10, MED_HEAD
    cmp w6, w7
    ccmp w14, w15, #0, eq
    b.eq Lns_one_cell
    stp x19, x20, [sp, #-16]!
    stp x21, x22, [sp, #-16]!
    mov w19, w6
    mov w20, w7
    mov w21, w14
    mov w22, w15
    area x11, MED_CELLS
    mov w14, #0x7fffffff
    mov w15, #-1
    fmov s1, wzr
    dup v16.4s, w0
    dup v17.4s, w1
    dup v18.4s, v0.s[0]
    dup v19.4s, w9
    address x3, x28, SCRATCH
Lns_row:
    and w13, w21, #63
    add x2, x10, x13, lsl #8
    mov w8, w19
Lns_cell:
    and w12, w8, #63
    ldr w6, [x2, x12, lsl #2]
    tbnz w6, #31, Lns_cell_next
Lns_bucket:
    add x7, x11, x6, lsl #7
    ldp q2, q3, [x7]
    ldp q4, q5, [x7, #32]
    ldp q6, q7, [x7, #64]
    ldr w6, [x7, #96]
    sub v2.4s, v16.4s, v2.4s
    sub v3.4s, v16.4s, v3.4s
    sub v4.4s, v17.4s, v4.4s
    sub v5.4s, v17.4s, v5.4s
    scvtf v2.4s, v2.4s
    scvtf v3.4s, v3.4s
    scvtf v4.4s, v4.4s
    scvtf v5.4s, v5.4s
    fmul v2.4s, v2.4s, v2.4s
    fmul v3.4s, v3.4s, v3.4s
    fmla v2.4s, v4.4s, v4.4s
    fmla v3.4s, v5.4s, v5.4s
    fcmgt v4.4s, v18.4s, v2.4s
    fcmgt v5.4s, v18.4s, v3.4s
    cmgt v6.4s, v19.4s, v6.4s
    cmgt v7.4s, v19.4s, v7.4s
    and v4.16b, v4.16b, v6.16b
    and v5.16b, v5.16b, v7.16b
    uzp1 v4.8h, v4.8h, v5.8h
    xtn v4.8b, v4.8h
    fmov x16, d4
    cbnz x16, Lns_hits
Lns_bucket_next:
    tbz w6, #31, Lns_bucket
Lns_cell_next:
    add w8, w8, #1
    cmp w8, w20
    b.le Lns_cell
    add w21, w21, #1
    cmp w21, w22
    b.le Lns_row
    ldp x21, x22, [sp], #16
    ldp x19, x20, [sp], #16
    tbnz w15, #31, Lnear_scan_clear
    str w15, [x28, #TC.near_best]
    b Lnear_scan_hit
Lns_hits:
    stp q2, q3, [x3]
    and x16, x16, #0x0101010101010101
Lns_hit:
    rbit x17, x16
    clz x17, x17
    sub x12, x16, #1
    and x16, x16, x12
    lsr x17, x17, #3
    ldr s6, [x3, x17, lsl #2]
    add x12, x7, x17, lsl #2
    ldr w17, [x12, #64]
    lsr w13, w17, #4
    cmp w13, w14
    b.hi Lns_hit_next
    b.lo Lns_take
    fcmp s6, s1
    b.lt Lns_take
    b.gt Lns_hit_next
    cmp w17, w15
    b.hs Lns_hit_next
Lns_take:
    mov w14, w13
    fmov s1, s6
    mov w15, w17
    add w12, w14, #1
    lsl w12, w12, #4
    cmp w12, w9
    csel w12, w12, w9, lo
    dup v19.4s, w12
Lns_hit_next:
    cbnz x16, Lns_hit
    b Lns_bucket_next
Lns_one_cell:
    and w12, w6, #63
    bfi w12, w14, #6, #6
    ldr w6, [x10, x12, lsl #2]
    tbnz w6, #31, Lnear_scan_clear
    area x11, MED_CELLS
    mov w14, #0x7fffffff
    mov w15, #-1
    fmov s1, wzr
    dup v16.4s, w0
    dup v17.4s, w1
    dup v18.4s, v0.s[0]
    dup v19.4s, w9
    address x3, x28, SCRATCH
Lns1_bucket:
    add x7, x11, x6, lsl #7
    ldp q2, q3, [x7]
    ldp q4, q5, [x7, #32]
    ldp q6, q7, [x7, #64]
    ldr w6, [x7, #96]
    sub v2.4s, v16.4s, v2.4s
    sub v3.4s, v16.4s, v3.4s
    sub v4.4s, v17.4s, v4.4s
    sub v5.4s, v17.4s, v5.4s
    scvtf v2.4s, v2.4s
    scvtf v3.4s, v3.4s
    scvtf v4.4s, v4.4s
    scvtf v5.4s, v5.4s
    fmul v2.4s, v2.4s, v2.4s
    fmul v3.4s, v3.4s, v3.4s
    fmla v2.4s, v4.4s, v4.4s
    fmla v3.4s, v5.4s, v5.4s
    fcmgt v4.4s, v18.4s, v2.4s
    fcmgt v5.4s, v18.4s, v3.4s
    cmgt v6.4s, v19.4s, v6.4s
    cmgt v7.4s, v19.4s, v7.4s
    and v4.16b, v4.16b, v6.16b
    and v5.16b, v5.16b, v7.16b
    uzp1 v4.8h, v4.8h, v5.8h
    xtn v4.8b, v4.8h
    fmov x16, d4
    cbnz x16, Lns1_hits
Lns1_bucket_next:
    tbz w6, #31, Lns1_bucket
    tbnz w15, #31, Lnear_scan_clear
    str w15, [x28, #TC.near_best]
    b Lnear_scan_hit
Lns1_hits:
    stp q2, q3, [x3]
    and x16, x16, #0x0101010101010101
Lns1_hit:
    rbit x17, x16
    clz x17, x17
    sub x12, x16, #1
    and x16, x16, x12
    lsr x17, x17, #3
    ldr s6, [x3, x17, lsl #2]
    add x12, x7, x17, lsl #2
    ldr w17, [x12, #64]
    lsr w13, w17, #4
    cmp w13, w14
    b.hi Lns1_hit_next
    b.lo Lns1_take
    fcmp s6, s1
    b.lt Lns1_take
    b.gt Lns1_hit_next
    cmp w17, w15
    b.hs Lns1_hit_next
Lns1_take:
    mov w14, w13
    fmov s1, s6
    mov w15, w17
    add w12, w14, #1
    lsl w12, w12, #4
    cmp w12, w9
    csel w12, w12, w9, lo
    dup v19.4s, w12
Lns1_hit_next:
    cbnz x16, Lns1_hit
    b Lns1_bucket_next
Lnear_scan_hit:
    mov w12, #0
    cmp w12, #1
    ret
Lnear_scan_clear:
    cmp wzr, wzr
    ret

push_medial:
    str wzr, [x28, #TC.md_dup]
    ldr d29, [x28, #TC.cx]
    fcvtns w0, d29
    ldr d29, [x28, #TC.cy]
    fcvtns w1, d29
    ldr w2, [x28, #TC.nmed]
    ldr w13, [x28, #TC.med_start]
    cmp w2, w13
    b.eq Lpush_medial_fresh
    ldr d2, [x28, #TC.cx]
    ldr d4, [x28, #TC.cy]
    ldr d29, [x28, #TC.md_lastx]
    fsub d2, d2, d29
    ldr d29, [x28, #TC.md_lasty]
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
    invoke med_grid_add
    ldr d6, [x28, #TC.r]
    ldr d29, [x24, #per_unit]
    fmul d6, d6, d29
    ldr w12, [x28, #TC.med_role]
    cbz w12, Lpush_medial_thin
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
    movk w13, #0x1, lsl #16
    cmp w2, w13
    b.hi too_complex
    ldr d2, [x28, #TC.cx]
    str d2, [x28, #TC.md_lastx]
    ldr d2, [x28, #TC.cy]
    str d2, [x28, #TC.md_lasty]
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
    ldr w2, [x28, #TC.near_best]
    ret

copy_sample:
    ldr w1, [x28, #TC.nmed]
    area x4, MD_X
    area x5, MD_Y
    ldr w0, [x4, x2, lsl #2]
    str w0, [x4, x1, lsl #2]
    ldr w3, [x5, x2, lsl #2]
    str w3, [x5, x1, lsl #2]
    area x4, MD_W
    ldr w12, [x4, x2, lsl #2]
    str w12, [x4, x1, lsl #2]
    add w12, w1, #1
    str w12, [x28, #TC.nmed]
    mov w2, w1
    mov w1, w3
    b med_grid_add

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
    ldr w12, [x28, #TC.med_role]
    cbnz w12, Lflush_medial_angle
    fsub v8.2d, v6.2d, v4.2d
    fmul v10.2d, v8.2d, v4.2d
    faddp d10, v10.2d
    fcmp d10, #0.0
    b.ge Lflush_medial_angle
    fmul v8.2d, v8.2d, v8.2d
    faddp d8, v8.2d
    ldr d12, [x24, #medial_space]
    fmul d12, d12, d12
    fcmp d8, d12
    b.lt Lflush_medial_point
Lflush_medial_angle:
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
    ldr w12, [x28, #TC.med_role]
    cmp w12, #2
    b.ne Lflush_medial_thin
    ldr d29, [x24, #corner_inset]
    fsub d18, d18, d29
    ldr d29, [x24, #units]
    fcmp d18, d29
    b.lt Lflush_medial_drop
Lflush_medial_thin:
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
