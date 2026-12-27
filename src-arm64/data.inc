.data
.p2align 6
Lconstants:
.set iota, 0
Liota:
    .long 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
.set lane_bits, 64
Llane_bits:
    .long 1, 2, 4, 8, 16, 32, 64, 128
.set pick_z, 96
Lpick_z:
    .long 1, 4, 7, 7, 0, 0, 0, 0
.set backwards, 128
Lbackwards:
    .long 7, 6, 5, 4, 3, 2, 1, 0
.balign 64
    .space 32
.set sweep_reach, 224
Lsweep_reach:
    .double 1.001, 32.0
.set sweep_noise, 240
Lsweep_noise:
    .double 0.5, 0.00000012
.set lane_pack, 256
Llane_pack:
    .byte 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 0, 1, 2, 3, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 4, 5, 6, 7, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 0, 1, 2, 3, 4, 5, 6, 7, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 8, 9, 10, 11, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 0, 1, 2, 3, 8, 9, 10, 11, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 4, 5, 6, 7, 8, 9, 10, 11, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 255, 255, 255, 255
    .byte 12, 13, 14, 15, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 0, 1, 2, 3, 12, 13, 14, 15, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 4, 5, 6, 7, 12, 13, 14, 15, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 0, 1, 2, 3, 4, 5, 6, 7, 12, 13, 14, 15, 255, 255, 255, 255
    .byte 8, 9, 10, 11, 12, 13, 14, 15, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 0, 1, 2, 3, 8, 9, 10, 11, 12, 13, 14, 15, 255, 255, 255, 255
    .byte 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 255, 255, 255, 255
    .byte 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
.set lane_total, 512
Llane_total:
    .byte 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4
.set cut_table, 528
Lcut_table:
    .long 0x0c001800, 0x180c000c, 0x0c001800, 0x0c001800, 0x0c001800, 0x180c000c, 0x00180c18, 0x00180c18
    .long 0x180c1800, 0x180c1800, 0x0c000c18, 0x180c1800, 0x180c1800, 0x0018000c, 0x0c000c18, 0x0018000c
    .long 0x18000c00, 0x000c180c, 0x18000c00, 0x18000c00, 0x18000c00, 0x000c180c, 0x0c180018, 0x0c180018
    .long 0x1800180c, 0x1800180c, 0x0c180c00, 0x1800180c, 0x1800180c, 0x000c0018, 0x0c180c00, 0x000c0018
    .space 48
.set cut_order, 704
Lcut_order:
    .long 0, 1, 2, 3, 0, 1, 4, 5, 2, 3, 0, 1, 4, 5, 0, 1
.balign 32
.set invlen_table, 768
Linvlen_table:
    .long 47450752, 707, 47088768, 707, 46726272, 675, 46380672, 675, 46034432, 647, 45703168
    .long 647, 45371904, 619, 45054976, 619, 44738048, 595, 44433408, 595, 44129152, 571
    .long 43836800, 571, 43544704, 549, 43263616, 549, 42982528, 527, 42712704, 527, 42442368
    .long 509, 42181760, 509, 41921920, 491, 41670528, 491, 41419392, 473, 41177216, 473
    .long 40935040, 457, 40701056, 457, 40467072, 441, 40241280, 441, 40015104, 427, 39796480
    .long 427, 39577728, 413, 39366272, 413, 39155072, 401, 38949760, 401, 38744960, 389
    .long 38545792, 389, 38347136, 377, 38154112, 377, 37961600, 365, 37774720, 365, 37588096
    .long 355, 37406336, 355, 37224832, 345, 37048192, 345, 36871936, 335, 36700416, 335
    .long 36528640, 325, 36362240, 325, 36195328, 317, 36033024, 317, 35870976, 309, 35712768
    .long 309, 35554944, 301, 35400832, 301, 35246976, 293, 35096960, 293, 34946816, 285
    .long 34800896, 285, 34654848, 279, 34512000, 279, 34369152, 271, 34230400, 271, 34091008
    .long 265, 33955328, 265, 33819392, 259, 33686784, 259, 67105920, 1001, 66593408, 1001
    .long 66080896, 955, 65591936, 955, 65102464, 915, 64633984, 915, 64166144, 877, 63717120
    .long 877, 63268608, 841, 62838016, 841, 62407552, 807, 61994368, 807, 61580928, 775
    .long 61184128, 775, 60786816, 747, 60404352, 747, 60022016, 719, 59653888, 719, 59285632
    .long 693, 58930816, 693, 58575744, 669, 58233216, 669, 57891328, 647, 57560064, 647
    .long 57229568, 625, 56909568, 625, 56589568, 603, 56280832, 603, 55971712, 585, 55672192
    .long 585, 55373184, 567, 55082880, 567, 54793088, 549, 54512000, 549, 54231424, 533
    .long 53958528, 533, 53686144, 517, 53421440, 517, 53156864, 501, 52900352, 501, 52643456
    .long 487, 52394112, 487, 52144512, 473, 51902336, 473, 51659776, 461, 51423744, 461
    .long 51188096, 449, 50958208, 449, 50728832, 437, 50505088, 437, 50281856, 425, 50064256
    .long 425, 49847040, 415, 49634560, 415, 49422080, 403, 49215744, 403, 49008512, 393
    .long 48807296, 393, 48605952, 385, 48408832, 385, 48211840, 375, 48019840, 375, 47828224
    .long 367, 47640320, 367
.balign 32
.balign 16
.set abs_mask, 1792
Labs_mask:
    .quad 0x7fffffffffffffff, 0x7fffffffffffffff
.set sign_both, 1808
Lsign_both:
    .quad 0x8000000000000000, 0x8000000000000000
.set abs_mask_s, 1824
Labs_mask_s:
    .long 2147483647, 2147483647, 2147483647, 2147483647
.set two_lo, 1840
Ltwo_lo:
    .double 2.0, 0.0
.set half, 1856
Lhalf:
    .double 0.5, 0.5
.set units, 1872
Lunits:
    .double 100000.0, 100000.0
.set minus_one, 1888
Lminus_one:
    .double -1.0
.set one, 1896
Lone:
    .double 1.0
.set two, 1904
Ltwo:
    .double 2.0
.set ten_d, 1912
Lten_d:
    .double 10.0
.set sixty, 1920
Lsixty:
    .double 60.0
.set hundred, 1928
Lhundred:
    .double 100.0
.set thousand, 1936
Lthousand:
    .double 1000.0
.set fraction_scale, 1944
Lfraction_scale:
    .double 1073741824.0
.set sample_inv, 1952
Lsample_inv:
    .double 0.0001
.set sample_pitch, 1960
Lsample_pitch:
    .double 10000.0
.set gyro_factor, 1968
Lgyro_factor:
    .double 122.0
.set pi, 1976
Lpi:
    .double 3.141592653589793
.set pi2, 1984
Lpi2:
    .double 1.5707963267948966
.set two_pi, 1992
Ltwo_pi:
    .double 6.283185307179586
.set inv_two_pi, 2000
Linv_two_pi:
    .double 0.15915494309189535
.set sin_coeff, 2008
Lsin_coeff:
    .double 1.0, -0.16666666666666666, 0.008333333333333333, -0.0001984126984126984, 2.7557319223985893e-6
    .double -2.505210838544172e-8, 1.6059043836821613e-10
.set asin_coeff, 2064
Lasin_coeff:
    .double 1.0, 0.16666666666666666, 0.075, 0.04464285714285714, 0.03038194444444444
    .double 0.02237215909090909, 0.01735276442307692, 0.01396484375, 0.0115518008961397
.set skirt_gap, 2136
Lskirt_gap:
    .double 3.0
.set clip_inv, sample_inv
.set cell_inv, 2144
Lcell_inv:
    .double 0.00005
.set cell_units, 2152
Lcell_units:
    .double 20000.0
.set cell_step, 2160
Lcell_step:
    .long 20000
.set cell_half, 2164
Lcell_half:
    .long 10000
.set root2, 2168
Lroot2:
    .double 1.4142135623730951
.set tolerance, 2176
Ltolerance:
    .double 0.000001
.set tiny, 2184
Ltiny:
    .double 0.000000000001
.set per_unit, 2192
Lper_unit:
    .double 0.00001
.set per_hundred, 2200
Lper_hundred:
    .double 0.01
.set plus_inf_d, 2208
Lplus_inf_d:
    .quad 0x7ff0000000000000
.set round_loss, 2216
Lround_loss:
    .double 0.21460183660255172
.set per_filament, 2224
Lper_filament:
    .double 41.57517012216413
.set radians, 2232
Lradians:
    .double 0.017453292519943295
.set twelve, 2240
Ltwelve:
    .double 12.0
.set grams, 2248
Lgrams:
    .double 0.00298254952550181
.set pwm, 2256
Lpwm:
    .double 2.55
.set rotate_idx, 2264
Lrotate_idx:
    .long 1, 0, 2, 4, 3, 5, 7, 6
.set rotate_flip, 2296
Lrotate_flip:
    .long 2147483648, 0, 0, 2147483648, 0, 0, 2147483648, 0
.set wall_overlap, 2328
Lwall_overlap:
    .double 0.25
.set gap_limit2, 2336
Lgap_limit2:
    .double 360000000000.0
.set bevel_cos, 2344
Lbevel_cos:
    .double -0.02
.set spike_cos, 2352
Lspike_cos:
    .double -0.5
.set base_eps, 2360
Lbase_eps:
    .double 800.0
.set base_eps2, 2368
Lbase_eps2:
    .double 640000.0
.set base_area, 2376
Lbase_area:
    .double 400000000.0
.set base_grow, 2384
Lbase_grow:
    .double 2000.0
.set wall_eps, 2392
Lwall_eps:
    .double 300.0
.set wall_eps2, 2400
Lwall_eps2:
    .double 90000.0
.set wall_area, 2408
Lwall_area:
    .double 10000000.0
.set core_eps, 2416
Lcore_eps:
    .double 50.0
.set core_eps2, 2424
Lcore_eps2:
    .double 2500.0
.set core_area, 2432
Lcore_area:
    .double 10000.0
.set tie_reach, 2440
Ltie_reach:
    .double 1000.0
.set tie_near, 2448
Ltie_near:
    .double 2000.0
.set margin_wall, 2456
Lmargin_wall:
    .double 13000.0
.set margin_fill, 2464
Lmargin_fill:
    .double 20000.0
.set thin_least, 2472
Lthin_least:
    .double 15000.0
.set gap_least, 2480
Lgap_least:
    .double 15000.0
.set gap_width, 2488
Lgap_width:
    .double 0.2
.set thin_width, 2496
Lthin_width:
    .double 0.3
.set medial_step, 2504
Lmedial_step:
    .double 30000.0
.set medial_space, 2512
Lmedial_space:
    .double 15000.0
.set turn_limit, 2520
Lturn_limit:
    .double 1.3
.set corner_inset, 2528
Lcorner_inset:
    .double 200.0
.set band_slack, 2536
Lband_slack:
    .double 300.0
.set bias_d, 2544
Lbias_d:
    .double 40000000.0
.set flat_ratio, 2552
Lflat_ratio:
    .double 0.36
.set flat_limit, 2560
Lflat_limit:
    .double 120000.0
.set drop_margin, 2568
Ldrop_margin:
    .double 2500.0
.set short_limit2, 2576
Lshort_limit2:
    .double 400.0
.set medial_tiny2, 2584
Lmedial_tiny2:
    .double 40000.0
.set medial_jump2, 2592
Lmedial_jump2:
    .double 6400000000.0
.set medial_near, 2600
Lmedial_near:
    .double 0.6
.set medial_reach, 2608
Lmedial_reach:
    .double 20000.0
.set medial_join2, 2616
Lmedial_join2:
    .double 6400000000.0
.set medial_flat2, 2624
Lmedial_flat2:
    .double 10000.0
.set medial_least, 2632
Lmedial_least:
    .double 25000.0
.set dot_area, 2640
Ldot_area:
    .double 200000000.0
.set dot_size, 2648
Ldot_size:
    .double 100000.0
.set dot_width, 2656
Ldot_width:
    .double 30000.0
.set dot_length, 2664
Ldot_length:
    .double 10000.0
.set follow_limit, 2672
Lfollow_limit:
    .double 1200000.0
.set layer_seconds, 2680
Llayer_seconds:
    .double 6.0
.set full_speed_time, 2688
Lfull_speed_time:
    .double 600000.0
.set slowest, 2696
Lslowest:
    .double 15.0
.set ten_q, 2704
Lten_q:
    .quad 10
.set ascii_zero, 2712
Lascii_zero:
    .ascii "0"
.set retract_least2, 2713
Lretract_least2:
    .quad 2250000
.set plus_inf, 2721
Lplus_inf:
    .long 2139095040
.set minus_inf, 2725
Lminus_inf:
    .long 0xff800000
.set far_away, 2729
Lfar_away:
    .float 1.0e30
.set inner_first, 2733
Linner_first:
    .float 120000.0
.set thousand_s, 2737
Lthousand_s:
    .float 1000.0
.set width_step, 2741
Lwidth_step:
    .float 0.015
.set one_s, 2745
Lone_s:
    .float 1.0
.set half_s, 2749
Lhalf_s:
    .float 0.5
.set minus_half_s, 2753
Lminus_half_s:
    .float -0.5
.set int_max, 2757
Lint_max:
    .long 2147483647
.set int_min, 2761
Lint_min:
    .long 2147483648
.set int_one, 2765
Lint_one:
    .long 1
.set int_sixteen, 2769
Lint_sixteen:
    .long 16
.set int_bias, 2773
Lint_bias:
    .long 40000000
.set jitter_table, 2777
Ljitter_table:
    .long 29, 26, 7, 3, 25, 18, 127, 63
.set jitter_mul, 2809
Ljitter_mul:
    .long 0x9e3779b1
.set leading_line, 2813
Lleading_line:
    .long 4218928
.set shell_least, 2817
Lshell_least:
    .long 12000
.set shell_anchor, 2821
Lshell_anchor:
    .long 113137
.set solid_least, 2825
Lsolid_least:
    .long 14142
.set solid_reach, 2829
Lsolid_reach:
    .long 141421
.set sparse_reach, 2833
Lsparse_reach:
    .long 1414214
.set float_msg, 2837
Lfloat_msg:
    .ascii "panasm: warning: unsupported island starts above the bed"
    .byte 10
.set repair_msg, 2894
Lrepair_msg:
    .ascii "panasm: warning: repaired open contours in the mesh"
    .byte 10
.set lost_msg, 2946
Llost_msg:
    .ascii "panasm: warning: incomplete contours discarded, check for missing layers"
    .byte 10
.set role_text, 3019
Lrole_text:
.set loc576_start, 3019
Lloc576_start:
    .ascii ";TYPE:"
    .ascii "Outer wall"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc577_start, 3051
Lloc577_start:
    .ascii ";TYPE:"
    .ascii "Inner wall"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc578_start, 3083
Lloc578_start:
    .ascii ";TYPE:"
    .ascii "Gap infill"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc579_start, 3115
Lloc579_start:
    .ascii ";TYPE:"
    .ascii "Bottom surface"
    .byte 10
    .fill 10, 1, 0
    .byte 21
.set loc580_start, 3147
Lloc580_start:
    .ascii ";TYPE:"
    .ascii "Internal solid infill"
    .byte 10
    .fill 3, 1, 0
    .byte 28
.set loc581_start, 3179
Lloc581_start:
    .ascii ";TYPE:"
    .ascii "Top surface"
    .byte 10
    .fill 13, 1, 0
    .byte 18
.set loc582_start, 3211
Lloc582_start:
    .ascii ";TYPE:"
    .ascii "Sparse infill"
    .byte 10
    .fill 11, 1, 0
    .byte 20
.set loc583_start, 3243
Lloc583_start:
    .ascii ";TYPE:"
    .ascii "Bridge"
    .byte 10
    .fill 18, 1, 0
    .byte 13
.set loc584_start, 3275
Lloc584_start:
    .ascii ";TYPE:"
    .ascii "Overhang wall"
    .byte 10
    .fill 11, 1, 0
    .byte 20
.set loc585_start, 3307
Lloc585_start:
    .ascii ";TYPE:"
    .ascii "Support"
    .byte 10
    .fill 17, 1, 0
    .byte 14
.set loc586_start, 3339
Lloc586_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set loc587_start, 3371
Lloc587_start:
    .ascii ";TYPE:"
    .ascii "Skirt"
    .byte 10
    .fill 19, 1, 0
    .byte 12
.set loc588_start, 3403
Lloc588_start:
    .ascii ";TYPE:"
    .ascii "Brim"
    .byte 10
    .fill 20, 1, 0
    .byte 11
.set loc589_start, 3435
Lloc589_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set loc590_start, 3467
Lloc590_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set loc591_start, 3499
Lloc591_start:
    .ascii ";TYPE:"
    .ascii "Internal Bridge"
    .byte 10
    .fill 9, 1, 0
    .byte 22
.set text_layer, 3531
Ltext_layer:
    .ascii ";LAYER_CHANGE"
    .byte 10
    .ascii ";Z:"
.set text_height, 3548
Ltext_height:
    .byte 10
    .ascii ";HEIGHT:"
.set text_retract, 3557
Ltext_retract:
    .ascii "G1 E-"
.set text_prime, 3562
Ltext_prime:
    .ascii "G1 E"
.set text_lift, 3566
Ltext_lift:
    .ascii "G0 Z"
.set text_lift_speed, 3570
Ltext_lift_speed:
    .ascii " F720"
    .byte 10
.set text_speed, 3576
Ltext_speed:
    .ascii " F"
.set text_fan, 3578
Ltext_fan:
    .ascii "M106 S"
.set text_width, 3584
Ltext_width:
    .ascii ";WIDTH:"
.set text_head, 3591
Ltext_head:
    .ascii "; generated by panasm 2.3"
    .byte 10
    .ascii "; filament_diameter: 1.75"
    .byte 10
    .ascii "; total layer number: "
.set text_start, 3665
Ltext_start:
    .byte 10
    .ascii "M107"
    .byte 10
    .ascii "M140 S"
.set text_nozzle, 3677
Ltext_nozzle:
    .byte 10
    .ascii "M104 S"
.set text_home, 3684
Ltext_home:
    .byte 10
    .ascii "G28"
    .byte 10
    .ascii "M190 S"
.set text_wait, 3695
Ltext_wait:
    .byte 10
    .ascii "M109 S"
.set text_mode, 3702
Ltext_mode:
    .byte 10
    .ascii "G21"
    .byte 10
    .ascii "G90"
    .byte 10
    .ascii "M83"
    .byte 10
    .ascii "G92 E0"
    .byte 10
.set text_stop, 3722
Ltext_stop:
    .ascii ";TYPE:Custom"
    .byte 10
.set text_end, 3735
Ltext_end:
    .ascii "G90"
    .byte 10
    .ascii "M104 S0"
    .byte 10
    .ascii "M140 S0"
    .byte 10
    .ascii "M107"
    .byte 10
    .ascii "M84"
    .byte 10, 10
    .ascii "; filament used [mm] = "
.set text_grams, 3788
Ltext_grams:
    .byte 10
    .ascii "; filament used [g] = "
.set text_time, 3811
Ltext_time:
    .byte 10
    .ascii "; estimated printing time = "
.set text_seconds, 3840
Ltext_seconds:
    .ascii "s"
.set set_height, 3841
Lset_height:
    .byte 10
    .ascii "; layer_height = "
.set set_first, 3859
Lset_first:
    .byte 10
    .ascii "; initial_layer_print_height = "
.set set_walls, 3891
Lset_walls:
    .byte 10
    .ascii "; wall_loops = "
.set set_top, 3907
Lset_top:
    .byte 10
    .ascii "; top_shell_layers = "
.set set_bottom, 3929
Lset_bottom:
    .byte 10
    .ascii "; bottom_shell_layers = "
.set set_pattern, 3954
Lset_pattern:
    .byte 10
    .ascii "; sparse_infill_pattern = "
.set set_infill, 3981
Lset_infill:
    .byte 10
    .ascii "; sparse_infill_density = "
.set set_area, 4008
Lset_area:
    .ascii "%"
    .byte 10
    .ascii "; printable_area = 0x0,"
.set set_z, 4033
Lset_z:
    .byte 10
    .ascii "; printable_height = "
.set set_rest, 4055
Lset_rest:
    .byte 10
    .ascii "; nozzle_diameter = 0.4"
    .byte 10
    .ascii "; filament_diameter = 1.75"
    .byte 10
    .ascii "; filament_type = PLA"
    .byte 10
.set set_hotend, 4129
Lset_hotend:
    .ascii "; nozzle_temperature = "
.set set_bed, 4152
Lset_bed:
    .byte 10
    .ascii "; bed_temperature = "
.set set_retract, 4173
Lset_retract:
    .byte 10
    .ascii "; retraction_length = "
.set set_retract_speed, 4196
Lset_retract_speed:
    .byte 10
    .ascii "; retraction_speed = "
.set set_hop, 4218
Lset_hop:
    .byte 10
    .ascii "; z_hop = "
.set set_width, 4229
Lset_width:
    .byte 10
    .ascii "; line_width = "
.set set_end, 4245
Lset_end:
    .byte 10
    .ascii "; use_relative_e_distances = 1"
    .byte 10
    .ascii "; gcode_flavor = marlin"
    .byte 10
.set name_height, 4301
Lname_height:
    .ascii "--layer-height"
    .byte 0
.set name_walls, 4316
Lname_walls:
    .ascii "--walls"
    .byte 0
.set name_infill, 4324
Lname_infill:
    .ascii "--infill"
    .byte 0
.set name_top, 4333
Lname_top:
    .ascii "--top"
    .byte 0
.set name_bottom, 4339
Lname_bottom:
    .ascii "--bottom"
    .byte 0
.set name_scale, 4348
Lname_scale:
    .ascii "--scale"
    .byte 0
.set name_bed, 4356
Lname_bed:
    .ascii "--bed"
    .byte 0
.set name_threads, 4362
Lname_threads:
    .ascii "--threads"
    .byte 0
.set name0, 4372
Lname0:
    .ascii "--first-layer-height"
    .byte 0
.set name1, 4393
Lname1:
    .ascii "--line-width"
    .byte 0
.set name2, 4406
Lname2:
    .ascii "--bed-x"
    .byte 0
.set name3, 4414
Lname3:
    .ascii "--bed-y"
    .byte 0
.set name4, 4422
Lname4:
    .ascii "--top-layers"
    .byte 0
.set name5, 4435
Lname5:
    .ascii "--bottom-layers"
    .byte 0
.set name6, 4451
Lname6:
    .ascii "--rotate-z"
    .byte 0
.set name7, 4462
Lname7:
    .ascii "--nozzle-temp"
    .byte 0
.set name8, 4476
Lname8:
    .ascii "--bed-temp"
    .byte 0
.set name9, 4487
Lname9:
    .ascii "--speed"
    .byte 0
.set name10, 4495
Lname10:
    .ascii "--outer-wall-speed"
    .byte 0
.set name11, 4514
Lname11:
    .ascii "--first-layer-speed"
    .byte 0
.set name12, 4534
Lname12:
    .ascii "--travel-speed"
    .byte 0
.set name13, 4549
Lname13:
    .ascii "--retract"
    .byte 0
.set name14, 4559
Lname14:
    .ascii "--retract-speed"
    .byte 0
.set name15, 4575
Lname15:
    .ascii "--z-hop"
    .byte 0
.set name16, 4583
Lname16:
    .ascii "--fan-speed"
    .byte 0
.set name17, 4595
Lname17:
    .ascii "--brim-width"
    .byte 0
.set name18, 4608
Lname18:
    .ascii "--skirt-loops"
    .byte 0
.set name19, 4622
Lname19:
    .ascii "--supports"
    .byte 0
.set name20, 4633
Lname20:
    .ascii "--seam"
    .byte 0
.set name_z, 4640
Lname_z:
    .ascii "--bed-z"
    .byte 0
.set name_flow, 4648
Lname_flow:
    .ascii "--max-volumetric-speed"
    .byte 0
.set name21, 4671
Lname21:
    .ascii "--infill-pattern"
    .byte 0
.set pattern_names, 4688
Lpattern_names:
    .ascii "rectilinear"
    .byte 0
    .ascii "grid"
    .byte 0
    .ascii "gyroid"
    .byte 0
.set seam_names, 4712
Lseam_names:
    .ascii "aligned"
    .byte 0
    .ascii "rear"
    .byte 0
    .ascii "nearest"
    .byte 0
.balign 8
.set option_table, 4736
Loption_table:
    .long Lname_height - Lconstants, Larg_height - Lstate
    .double 0.05, 0.32
    .long Lname_walls - Lconstants, Larg_walls - Lstate
    .double 1.0, 20.0
    .long Lname_infill - Lconstants, Larg_infill - Lstate
    .double 0.0, 100.0
    .long Lname_top - Lconstants, Larg_top - Lstate
    .double 0.0, 100.0
    .long Lname_bottom - Lconstants, Larg_bottom - Lstate
    .double 0.0, 100.0
    .long Lname_scale - Lconstants, Larg_scale - Lstate
    .double 0.001, 1000.0
    .long Lname_bed - Lconstants, Larg_bed - Lstate
    .double 10.0, 399.0
    .long Lname_threads - Lconstants, Larg_threads - Lstate
    .double 0.0, 24.0
    .long Lname0 - Lconstants, Larg_first - Lstate
    .double 0.05, 0.32
    .long Lname1 - Lconstants, Larg_width - Lstate
    .double 0.3, 0.9
    .long Lname2 - Lconstants, Lbed_x - Lstate
    .double 10.0, 399.0
    .long Lname3 - Lconstants, Lbed_y - Lstate
    .double 10.0, 399.0
    .long Lname4 - Lconstants, Larg_top - Lstate
    .double 0.0, 100.0
    .long Lname5 - Lconstants, Larg_bottom - Lstate
    .double 0.0, 100.0
    .long Lname6 - Lconstants, Langle - Lstate
    .double -36000.0, 36000.0
    .long Lname7 - Lconstants, Lhotend - Lstate
    .double 150.0, 320.0
    .long Lname8 - Lconstants, Lbed_temp - Lstate
    .double 0.0, 130.0
    .long Lname9 - Lconstants, Lspeed - Lstate
    .double 1.0, 600.0
    .long Lname10 - Lconstants, Louter_speed - Lstate
    .double 1.0, 600.0
    .long Lname11 - Lconstants, Lfirst_speed - Lstate
    .double 1.0, 300.0
    .long Lname12 - Lconstants, Ltravel_speed - Lstate
    .double 1.0, 1000.0
    .long Lname13 - Lconstants, Lretract - Lstate
    .double 0.0, 25.0
    .long Lname14 - Lconstants, Lretract_speed - Lstate
    .double 1.0, 150.0
    .long Lname15 - Lconstants, Lhop - Lstate
    .double 0.0, 10.0
    .long Lname16 - Lconstants, Lfan - Lstate
    .double 0.0, 100.0
    .long Lname17 - Lconstants, Lbrim - Lstate
    .double 0.0, 50.0
    .long Lname18 - Lconstants, Lskirts - Lstate
    .double 0.0, 50.0
    .long Lname19 - Lconstants, Lsupports - Lstate
    .double 0.0, 1.0
    .long Lname20 - Lconstants, Lseam - Lstate
    .double 0.0, 2.0
    .long Lname_z - Lconstants, Lbed_z - Lstate
    .double 0.05, 400.0
    .long Lname_flow - Lconstants, Lmax_flow - Lstate
    .double 0.1, 200.0
    .long Lname21 - Lconstants, Lpattern - Lstate
    .double 0.0, 2.0
    .quad 0
.balign 128
Lstate:
.set next_tri, 0
Lnext_tri:
    .long 0
    .space 124
.set count_chunk, 128
Lcount_chunk:
    .long 0
    .space 124
.set cut_chunk, 256
Lcut_chunk:
    .long 0
    .space 124
.set next_contour, 384
Lnext_contour:
    .long 0
    .space 124
.set next_path, 512
Lnext_path:
    .long 0
    .space 124
.set bar_cnt, 640
Lbar_cnt:
    .long 0
    .space 124
.set bar_gen, 768
Lbar_gen:
    .long 0
    .space 124
.set free_buffers, 896
Lfree_buffers:
    .quad -1
    .space 120
.set write_gen, 1024
Lwrite_gen:
    .long 0
.set write_lock, 1028
Lwrite_lock:
    .long 0
.set write_next, 1032
Lwrite_next:
    .long 0
.set full_waiters, 1036
Lfull_waiters:
    .long 0
    .space 112
.set frontier, 1152
Lfrontier:
    .long 0
    .space 124
.set settled, 1280
Lsettled:
    .long 0
    .space 124
.set progress, 1408
Lprogress:
    .long 0
    .space 124
.set free_slabs, 1536
Lfree_slabs:
    .quad 0, 0
.set next_release, 1552
Lnext_release:
    .long 0
.set stage, 1556
Lstage:
    .long 0
.set work_done, 1560
Lwork_done:
    .long 0
.set shifted_plane, 1564
Lshifted_plane:
    .long 0
.set layer_shift, 1568
Llayer_shift:
    .quad 0
.set crossed_bytes, 1576
Lcrossed_bytes:
    .quad 0
.set slab_bytes, 1584
Lslab_bytes:
    .quad 0
    .space 72
.set arg_height, 1664
Larg_height:
    .double 0.2
.set arg_walls, 1672
Larg_walls:
    .double 2.0
.set arg_infill, 1680
Larg_infill:
    .double 15.0
.set arg_top, 1688
Larg_top:
    .double 4.0
.set arg_bottom, 1696
Larg_bottom:
    .double 4.0
.set arg_scale, 1704
Larg_scale:
    .double 1.0
.set arg_bed, 1712
Larg_bed:
    .double 350.0
.set arg_threads, 1720
Larg_threads:
    .double 0.0
.set width_outer, 1728
Lwidth_outer:
    .double 0.42
.set width_inner, 1736
Lwidth_inner:
    .double 0.45
.set role_speed, 1744
Lrole_speed:
    .double 120.0, 200.0, 100.0, 100.0, 200.0, 100.0, 200.0, 30.0, 35.0, 90.0, 50.0, 50.0
    .double 50.0, 35.0, 25.0, 30.0
.set arg_first, 1872
Larg_first:
    .double 0.0
.set arg_width, 1880
Larg_width:
    .double 0.0
.set bed_x, 1888
Lbed_x:
    .double 350.0
.set bed_y, 1896
Lbed_y:
    .double 350.0
.set bed_z, 1904
Lbed_z:
    .double 0.0
.set max_flow, 1912
Lmax_flow:
    .double 24.0
.set angle, 1920
Langle:
    .double 0.0
.set hotend, 1928
Lhotend:
    .double 220.0
.set bed_temp, 1936
Lbed_temp:
    .double 60.0
.set speed, 1944
Lspeed:
    .double 200.0
.set outer_speed, 1952
Louter_speed:
    .double 120.0
.set first_speed, 1960
Lfirst_speed:
    .double 50.0
.set travel_speed, 1968
Ltravel_speed:
    .double 350.0
.set retract, 1976
Lretract:
    .double 0.8
.set retract_speed, 1984
Lretract_speed:
    .double 30.0
.set hop, 1992
Lhop:
    .double 0.0
.set fan, 2000
Lfan:
    .double 100.0
.set brim, 2008
Lbrim:
    .double 0.0
.set skirts, 2016
Lskirts:
    .double 0.0
.set seam, 2024
Lseam:
    .long 1
.set pattern, 2028
Lpattern:
    .long 0
.set supports, 2032
Lsupports:
    .long 0
.set pipelined, 2036
Lpipelined:
    .long 0
.set reach_up, 2040
Lreach_up:
    .long 0
.set reach_down, 2044
Lreach_down:
    .long 0
.set pipe_workers, 2048
Lpipe_workers:
    .long 0
    .space 4
.set span_at, 2056
Lspan_at:
    .quad 0
.set spans, 2064
Lspans:
    .quad 0
.balign 64
.set first_um, 2112
Lfirst_um:
    .space 4
.set hop_um, 2116
Lhop_um:
    .space 4
.set retract_um, 2120
Lretract_um:
    .space 4
.set fan_pwm, 2124
Lfan_pwm:
    .space 4
.set retract_f, 2128
Lretract_f:
    .space 4
.set travel_f, 2132
Ltravel_f:
    .space 4
.set skirt_count, 2136
Lskirt_count:
    .space 4
.set brim_count, 2140
Lbrim_count:
    .space 4
.set shell_only, 2144
Lshell_only:
    .space 4
.set support_margin, 2148
Lsupport_margin:
    .space 4
.set cost_travel, 2152
Lcost_travel:
    .space 8
.set cost_retract, 2160
Lcost_retract:
    .space 8
.set first_plane, 2168
Lfirst_plane:
    .space 8
.set first_flow, 2176
Lfirst_flow:
    .space 8
.set first_loss, 2184
Lfirst_loss:
    .space 8
.set rot_s, 2192
Lrot_s:
    .space 4
.set rot_c, 2196
Lrot_c:
    .space 4
.set model_size, 2200
Lmodel_size:
    .space 16
.set bed_limit, 2216
Lbed_limit:
    .space 8
.set z_limit, 2224
Lz_limit:
    .space 4
.balign 8
.set flow_limit, 2232
Lflow_limit:
    .space 8
.set emit_next, 2240
Lemit_next:
    .space 4
.balign 8
.set last_xy, 2248
Llast_xy:
    .space 8
.set first_spacing, 2256
Lfirst_spacing:
    .space 8
.set floating, 2264
Lfloating:
    .space 4
.set nthreads, 2268
Lnthreads:
    .space 4
.set ncpus, 2272
Lncpus:
    .space 4
.set small_mesh, 2276
Lsmall_mesh:
    .space 4
.set late_start, 2280
Llate_start:
    .space 4
.set opt_walls, 2284
Lopt_walls:
    .space 4
.set opt_top, 2288
Lopt_top:
    .space 4
.set opt_bottom, 2292
Lopt_bottom:
    .space 4
.set opt_threads, 2296
Lopt_threads:
    .space 4
.set ntri, 2300
Lntri:
    .space 4
.set nlayers, 2304
Lnlayers:
    .space 4
.set flip, 2308
Lflip:
    .space 4
.set height_um, 2312
Lheight_um:
    .space 4
.set sparse_rate, 2316
Lsparse_rate:
    .space 4
.set axis_step, 2320
Laxis_step:
    .space 4
.balign 8
.set axis_step_d, 2328
Laxis_step_d:
    .space 8
.set axis_inverse, 2336
Laxis_inverse:
    .space 8
.set raster_x, 2344
Lraster_x:
    .space 4
.set raster_y, 2348
Lraster_y:
    .space 4
.set raster_stride, 2352
Lraster_stride:
    .space 4
.set raster_rows, 2356
Lraster_rows:
    .space 4
.set raster_size, 2360
Lraster_size:
    .space 8
.set model_grid, 2368
Lmodel_grid:
    .space 8
.set need_grid, 2376
Lneed_grid:
    .space 8
.set support_grid, 2384
Lsupport_grid:
    .space 8
.set low_grid, 2392
Llow_grid:
    .space 8
.set gap_steps, 2400
Lgap_steps:
    .space 4
.set next_need, 2404
Lnext_need:
    .space 4
.set next_column, 2408
Lnext_column:
    .space 4
.set next_rib, 2412
Lnext_rib:
    .space 4
.set rib_pitch, 2416
Lrib_pitch:
    .space 4
.set rib_clearance, 2420
Lrib_clearance:
    .space 4
.set rib_reach, 2424
Lrib_reach:
    .space 4
.set line_step, 2428
Lline_step:
    .space 4
.set count_stride, 2432
Lcount_stride:
    .space 4
.set chunk_size, 2436
Lchunk_size:
    .space 4
.set nchunks, 2440
Lnchunks:
    .space 4
.set out_fd, 2444
Lout_fd:
    .space 4
.set low_layer, 2448
Llow_layer:
    .space 4
.set stat_retries, 2452
Lstat_retries:
    .space 4
.set stat_broken, 2456
Lstat_broken:
    .space 4
.set repairs, 2460
Lrepairs:
    .space 4
.set lost_chains, 2464
Llost_chains:
    .space 4
.balign 8
.set in_path, 2472
Lin_path:
    .space 8
.set out_path, 2480
Lout_path:
    .space 8
.set tris, 2488
Ltris:
    .space 8
.set arena, 2496
Larena:
    .space 8
.set counts, 2504
Lcounts:
    .space 8
.set layers, 2512
Llayers:
    .space 8
.set layer_first, 2520
Llayer_first:
    .space 8
.set layer_bytes, 2528
Llayer_bytes:
    .space 8
.set layer_buffer, 2536
Llayer_buffer:
    .space 8
.set layer_filament, 2544
Llayer_filament:
    .space 8
.set crossed, 2552
Lcrossed:
    .space 8
.set slots, 2560
Lslots:
    .space 8
.set shift_xy, 2568
Lshift_xy:
    .space 16
.set units_per, 2584
Lunits_per:
    .space 8
.set levels_per, 2592
Llevels_per:
    .space 8
.set level_shift, 2600
Llevel_shift:
    .space 8
.set space_outer, 2608
Lspace_outer:
    .space 8
.set space_inner, 2616
Lspace_inner:
    .space 8
.set cap_loss, 2624
Lcap_loss:
    .space 8
.set line_step_d, 2632
Lline_step_d:
    .space 8
.set line_inverse, 2640
Lline_inverse:
    .space 8
.set flow_per_width, 2648
Lflow_per_width:
    .space 8
.set step_first, 2656
Lstep_first:
    .space 8
.set step_second, 2664
Lstep_second:
    .space 8
.set step_fill, 2672
Lstep_fill:
    .space 8
.set role_width, 2680
Lrole_width:
    .space 128
.balign 16
.set handles, 2816
Lhandles:
    .space 192
.set stat_buf, 3008
Lstat_buf:
    .space 160
.set header, 3168
Lheader:
    .space 4096
.set loc159_message, 7264
Lloc159_message:
    .ascii "panasm: option value out of range"
    .byte 10, 0
.set loc162_message, 7299
Lloc162_message:
    .ascii "usage: panasm in.stl out.gcode [--layer-height mm] [--first-layer-height mm] [--line-width mm] [--walls n] [--top-layers n] [--bottom-layers n] [--infill 0..100] [--infill-pattern rectilinear|grid|gyroid] [--scale n] [--rotate-z degrees] [--bed-x mm] [--bed-y mm] [--bed-z mm] [--max-volumetric-speed mm3/s] [--threads 0..24] [--nozzle-temp C] [--bed-temp C] [--speed mm/s] [--outer-wall-speed mm/s] [--first-layer-speed mm/s] [--travel-speed mm/s] [--retract mm] [--retract-speed mm/s] [--z-hop mm] [--fan-speed 0..100] [--brim-width mm] [--skirt-loops n] [--supports] [--seam aligned|rear|nearest]"
    .byte 10, 0
.set loc165_message, 7900
Lloc165_message:
    .ascii "panasm: cannot read the input file"
    .byte 10, 0
.set loc168_message, 7936
Lloc168_message:
    .ascii "panasm: the input is not a binary STL"
    .byte 10, 0
.set loc171_message, 7975
Lloc171_message:
    .ascii "panasm: out of memory"
    .byte 10, 0
.set loc178_message, 7998
Lloc178_message:
    .ascii "panasm: the mesh has coordinates that are not numbers"
    .byte 10, 0
.set loc181_message, 8053
Lloc181_message:
    .ascii "panasm: the model is larger than the bed, use --scale or --bed"
    .byte 10, 0
.set loc184_message, 8117
Lloc184_message:
    .ascii "panasm: the model is thinner than half a layer"
    .byte 10, 0
.set loc187_message, 8165
Lloc187_message:
    .ascii "panasm: too many layers"
    .byte 10, 0
.set loc194_message, 8190
Lloc194_message:
    .ascii "panasm: the mesh has too many triangles for this layer height"
    .byte 10, 0
.set loc202_message, 8253
Lloc202_message:
    .ascii "panasm: a layer has too many corners"
    .byte 10, 0
.set loc375_message, 8291
Lloc375_message:
    .ascii "panasm: cannot write the output"
    .byte 10, 0
.set loc378_message, 8324
Lloc378_message:
    .ascii "panasm: cannot open the output file"
    .byte 10, 0
.set loc388_message, 8361
Lloc388_message:
    .ascii "panasm: nothing in this model is thick enough to print"
    .byte 10, 0
Lopposites_error:
    .asciz "panasm: opposite duplicate faces cancel all material\n"
Lpcpuname:
    .asciz "hw.perflevel0.physicalcpu"
Lcpuname:
    .asciz "hw.ncpu"
.p2align 4
Lbbox_perm_v2:
    .byte 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 12, 13, 14, 15
Lbbox_perm_yzx:
    .byte 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3, 12, 13, 14, 15
Lbbox_perm_zxy:
    .byte 8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 12, 13, 14, 15
.lcomm Ldec_tbl, 12800, 4
