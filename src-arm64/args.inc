thread_setup:
    area x0, SEGS
    str x0, [x28, #TC.spare]
    area x0, PERSIST_OFF
    str x0, [x28, #TC.persist]
    area x0, A_X
    str x0, [x28, #TC.setA + SET.x]
    area x0, A_Y
    str x0, [x28, #TC.setA + SET.y]
    address x0, x28, A_CS
    str x0, [x28, #TC.setA + SET.cs]
    address x0, x28, A_CN
    str x0, [x28, #TC.setA + SET.cn]
    area x0, E_X
    str x0, [x28, #TC.setE + SET.x]
    area x0, E_Y
    str x0, [x28, #TC.setE + SET.y]
    address x0, x28, E_CS
    str x0, [x28, #TC.setE + SET.cs]
    address x0, x28, E_CN
    str x0, [x28, #TC.setE + SET.cn]
    area x0, N0_X
    str x0, [x28, #TC.setN0 + SET.x]
    area x0, N0_Y
    str x0, [x28, #TC.setN0 + SET.y]
    address x0, x28, N0_CS
    str x0, [x28, #TC.setN0 + SET.cs]
    address x0, x28, N0_CN
    str x0, [x28, #TC.setN0 + SET.cn]
    area x0, N1_X
    str x0, [x28, #TC.setN1 + SET.x]
    area x0, N1_Y
    str x0, [x28, #TC.setN1 + SET.y]
    address x0, x28, N1_CS
    str x0, [x28, #TC.setN1 + SET.cs]
    address x0, x28, N1_CN
    str x0, [x28, #TC.setN1 + SET.cn]
    area x0, RAW_X
    str x0, [x28, #TC.setRaw + SET.x]
    area x0, RAW_Y
    str x0, [x28, #TC.setRaw + SET.y]
    address x0, x28, RAW_CS
    str x0, [x28, #TC.setRaw + SET.cs]
    address x0, x28, RAW_CN
    str x0, [x28, #TC.setRaw + SET.cn]
    ret

parse_args:
    ldr x0, [x20, #16]
    str x0, [x25, #in_path]
    ldr x0, [x20, #24]
    str x0, [x25, #out_path]
    add x19, x20, #32
Lparse_args_option:
    ldr x4, [x19]
    cbz x4, Lparse_args_check
    add x19, x19, #8
    address x8, x24, option_table
Lparse_args_match:
    ldr w2, [x8]
    cbz w2, Lparse_args_usage
    add x2, x24, x2
    mov x1, x4
Lparse_args_char:
    ldrb w0, [x1]
    ldrb w13, [x2]
    cmp w0, w13
    b.ne Lparse_args_next
    add x1, x1, #1
    add x2, x2, #1
    cbnz w0, Lparse_args_char
    ldr w2, [x8, #4]
    add x2, x25, x2
    add x0, x25, #supports
    cmp x2, x0
    b.ne Lparse_args_value
    mov w13, #1
    str w13, [x25, #supports]
    b Lparse_args_option
Lparse_args_value:
    ldr x5, [x19]
    cbz x5, Lparse_args_usage
    add x19, x19, #8
    address x10, x24, pattern_names
    add x0, x25, #pattern
    cmp x2, x0
    b.eq Lparse_args_enum
    address x10, x24, seam_names
    add x0, x25, #seam
    cmp x2, x0
    b.eq Lparse_args_enum
    invoke parse_number
    b.lo Lparse_args_usage
    ldr d29, [x8, #8]
    fcmp d0, d29
    b.lt Lparse_args_range
    ldr d29, [x8, #16]
    fcmp d0, d29
    b.gt Lparse_args_range
    ldr w2, [x8, #4]
    add x2, x25, x2
    str d0, [x2]
    add x0, x25, #arg_bed
    cmp x2, x0
    b.ne Lparse_args_option
    str d0, [x25, #bed_x]
    str d0, [x25, #bed_y]
    b Lparse_args_option
Lparse_args_enum:
    mov w1, #0
Lparse_args_try:
    mov x4, x5
Lparse_args_test:
    ldrb w0, [x10]
    ldrb w13, [x4]
    cmp w0, w13
    b.ne Lparse_args_skip
    add x4, x4, #1
    add x10, x10, #1
    cbnz w0, Lparse_args_test
    str w1, [x2]
    b Lparse_args_option
Lparse_args_skip:
    ldrb w12, [x10]
    cmp w12, #0
    add x10, x10, #1
    b.ne Lparse_args_skip
    add w1, w1, #1
    cmp w1, #3
    b.lo Lparse_args_try
    b Lparse_args_usage
Lparse_args_next:
    add x8, x8, #24
    b Lparse_args_match
Lparse_args_check:
    ldr d29, [x25, #arg_walls]
    fcvtns w0, d29
    scvtf d0, w0
    ldr d29, [x25, #arg_walls]
    fcmp d0, d29
    b.ne Lparse_args_range
    str w0, [x25, #opt_walls]
    ldr d29, [x25, #arg_top]
    fcvtns w0, d29
    scvtf d0, w0
    ldr d29, [x25, #arg_top]
    fcmp d0, d29
    b.ne Lparse_args_range
    str w0, [x25, #opt_top]
    add w0, w0, #1
    str w0, [x25, #reach_up]
    ldr d29, [x25, #arg_bottom]
    fcvtns w0, d29
    scvtf d0, w0
    ldr d29, [x25, #arg_bottom]
    fcmp d0, d29
    b.ne Lparse_args_range
    str w0, [x25, #opt_bottom]
    cmp w0, #1
    csinc w0, w0, wzr, hs
    str w0, [x25, #reach_down]
    ldr d29, [x25, #arg_threads]
    fcvtns w0, d29
    scvtf d0, w0
    ldr d29, [x25, #arg_threads]
    fcmp d0, d29
    b.ne Lparse_args_range
    str w0, [x25, #opt_threads]
    ldr d29, [x25, #skirts]
    fcvtns w0, d29
    scvtf d0, w0
    ldr d29, [x25, #skirts]
    fcmp d0, d29
    b.ne Lparse_args_range
    str w0, [x25, #skirt_count]
    ldr w0, [x25, #opt_top]
    ldr w13, [x25, #opt_bottom]
    orr w0, w0, w13
    cbnz w0, Lparse_args_width
    ldr x12, [x25, #arg_infill]
    cmp x12, #0
    cset w12, eq
    strb w12, [x25, #shell_only]
Lparse_args_width:
    ldr x12, [x25, #arg_width]
    cbz x12, Lparse_args_height
    ldr x0, [x25, #arg_width]
    str x0, [x25, #width_inner]
    str x0, [x25, #width_outer]
Lparse_args_height:
    ldr d0, [x25, #width_inner]
    ldr d29, [x24, #units]
    fmul d0, d0, d29
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    fcvtns w0, d0
    add w0, w0, #500
    str w0, [x25, #support_margin]
    ldr x12, [x25, #arg_first]
    cbnz x12, Lparse_args_ready
    ldr x0, [x25, #arg_height]
    str x0, [x25, #arg_first]
Lparse_args_ready:
    ldr d0, [x25, #arg_height]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #height_um]
    scvtf d0, w0
    ldr d29, [x24, #thousand]
    fdiv d0, d0, d29
    str d0, [x25, #arg_height]
    ldr d0, [x25, #arg_first]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #first_um]
    scvtf d0, w0
    ldr d29, [x24, #thousand]
    fdiv d0, d0, d29
    str d0, [x25, #arg_first]
    ldr d0, [x25, #hop]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #hop_um]
    scvtf d0, w0
    ldr d29, [x24, #thousand]
    fdiv d0, d0, d29
    str d0, [x25, #hop]
    ldr d0, [x25, #retract]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #retract_um]
    scvtf d0, w0
    ldr d29, [x24, #thousand]
    fdiv d0, d0, d29
    str d0, [x25, #retract]
    ldr d0, [x25, #retract_speed]
    ldr d29, [x24, #sixty]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #retract_f]
    scvtf d0, w0
    ldr d29, [x24, #sixty]
    fdiv d0, d0, d29
    str d0, [x25, #retract_speed]
    ldr d0, [x25, #travel_speed]
    ldr d29, [x24, #sixty]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #travel_f]
    scvtf d0, w0
    ldr d29, [x24, #sixty]
    fdiv d0, d0, d29
    str d0, [x25, #travel_speed]
    ldr d0, [x25, #fan]
    ldr d29, [x24, #pwm]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #fan_pwm]
    ldr d0, [x25, #bed_x]
    ldr d29, [x24, #units]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #bed_limit]
    ldr d0, [x25, #bed_y]
    ldr d29, [x24, #units]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #bed_limit + 4]
    ldr x12, [x25, #bed_z]
    cbnz x12, Lparse_args_limit
    mov w0, #400
    ldr w12, [x25, #bed_limit]
    movz w13, #0xec0, lsl #0
    movk w13, #0x216, lsl #16
    cmp w12, w13
    b.ne Lparse_args_generic
    ldr w12, [x25, #bed_limit + 4]
    movz w13, #0x4800, lsl #0
    movk w13, #0x1e8, lsl #16
    cmp w12, w13
    b.ne Lparse_args_generic
    mov w0, #325
Lparse_args_generic:
    scvtf d0, w0
    str d0, [x25, #bed_z]
Lparse_args_limit:
    ldr d0, [x25, #bed_z]
    ldr d29, [x24, #thousand]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x25, #z_limit]
    scvtf d0, w0
    ldr d29, [x24, #thousand]
    fdiv d0, d0, d29
    str d0, [x25, #bed_z]
    ldr d0, [x25, #max_flow]
    ldr d29, [x24, #per_filament]
    fmul d0, d0, d29
    ldr d29, [x24, #sixty]
    fmul d0, d0, d29
    str d0, [x25, #flow_limit]
    ldr d0, [x25, #arg_first]
    ldr d29, [x24, #round_loss]
    fmul d2, d0, d29
    str d2, [x25, #first_loss]
    ldr d29, [x24, #per_filament]
    fmul d0, d0, d29
    str d0, [x25, #first_flow]
    ldr d0, [x24, #per_hundred]
    ldr d29, [x24, #per_hundred]
    fmul d0, d0, d29
    ldr d29, [x24, #ten_d]
    fmul d0, d0, d29
    ldr d29, [x25, #travel_speed]
    fdiv d0, d0, d29
    str d0, [x25, #cost_travel]
    ldr d0, [x25, #retract]
    ldr d29, [x25, #retract_speed]
    fdiv d0, d0, d29
    ldr d2, [x25, #hop]
    ldr d29, [x24, #twelve]
    fdiv d2, d2, d29
    fadd d0, d0, d2
    fadd d0, d0, d0
    str d0, [x25, #cost_retract]
    ldr d0, [x25, #speed]
    ldr d2, [x25, #outer_speed]
    str d2, [x25, #role_speed]
    str d0, [x25, #role_speed + 1 * 8]
    str d0, [x25, #role_speed + 4 * 8]
    str d0, [x25, #role_speed + 6 * 8]
    mov w1, #15
    add x4, x25, #role_speed
Lparse_args_cap:
    ldr d29, [x4, x1, lsl #3]
    fminnm d2, d0, d29
    str d2, [x4, x1, lsl #3]
    subs w1, w1, #1
    b.ne Lparse_args_cap
    ldr d29, [x25, #outer_speed]
    fminnm d0, d0, d29
    ldr d29, [x25, #role_speed + 8 * 8]
    fminnm d0, d0, d29
    str d0, [x25, #role_speed + 8 * 8]
    ldr d0, [x25, angle]
    ldr d2, [x24, radians]
    fmul d0, d0, d2
    invoke sincos
    fcvt s0, d0
    fcvt s1, d1
    str s1, [x25, rot_c]
    str s0, [x25, rot_s]
    ret
Lparse_args_range:
    address x4, x25, loc159_message
    b die
Lparse_args_usage:
    address x4, x25, loc162_message
    b die

parse_number:
    mov w11, #0
    ldrb w12, [x5]
    cmp w12, #45
    cset w11, eq
    add x5, x5, x11
    movi v0.2d, #0
    movi v1.2d, #0
    ldr d2, [x24, #one]
    ldr d6, [x24, #ten_d]
    mov w1, #0
    mov w9, #0
Lparse_number_digit:
    ldrb w0, [x5]
    add x5, x5, #1
    cbz w0, Lparse_number_end
    cmp w0, #46
    b.eq Lparse_number_dot
    sub w0, w0, #48
    cmp w0, #9
    b.hi Lparse_number_bad
    add w9, w9, #1
    scvtf d4, w0
    fmadd d0, d6, d0, d4
    cbz w1, Lparse_number_digit
    fmul d2, d2, d6
    b Lparse_number_digit
Lparse_number_dot:
    cbnz w1, Lparse_number_bad
    add w1, w1, #1
    b Lparse_number_digit
Lparse_number_end:
    cbz w9, Lparse_number_bad
    fdiv d0, d0, d2
    cbz w11, Lparse_number_positive
    ldr q29, [x24, #sign_both]
    eor v0.16b, v0.16b, v29.16b
Lparse_number_positive:
    cmp wzr, wzr
    ret
Lparse_number_bad:
    mov w12, #0
    cmp w12, #1
    ret
