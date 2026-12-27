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
.set cut_table, 192
Lcut_table:
    .byte 0, 1, 0, 1, 3, 4, 0, 1, 6, 7, 3, 4, 6, 7, 6, 7
    .fill 4, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 4, 1, 8
    .long 0
    .fill 28, 1, 0
    .byte 3, 4, 3, 4, 0, 1, 3, 4, 6, 7, 0, 1, 6, 7, 6, 7
    .fill 4, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 8
    .fill 2, 1, 2
    .fill 4, 1, 8
    .long 1
    .fill 28, 1, 0
    .byte 0, 1, 0, 1, 6, 7, 0, 1, 3, 4, 6, 7, 3, 4, 3, 4
    .fill 4, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 8
    .fill 4, 1, 5
    .long 1
    .fill 28, 1, 0
    .byte 0, 1, 0, 1, 3, 4, 0, 1, 6, 7, 3, 4, 6, 7, 6, 7
    .fill 4, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 4, 1, 8
    .long 0
    .fill 28, 1, 0
    .byte 0, 1, 0, 1, 3, 4, 0, 1, 6, 7, 3, 4, 6, 7, 6, 7
    .fill 4, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 4, 1, 8
    .long 0
    .fill 28, 1, 0
    .byte 3, 4, 3, 4, 6, 7, 3, 4, 0, 1, 6, 7, 0, 1, 0, 1
    .fill 4, 1, 5
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 4, 1, 2
    .long 0
    .fill 28, 1, 0
    .byte 6, 7, 6, 7, 0, 1, 6, 7, 3, 4, 0, 1, 3, 4, 3, 4
    .fill 4, 1, 8
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 4, 1, 5
    .long 0
    .fill 28, 1, 0
    .byte 6, 7, 6, 7, 3, 4, 6, 7, 0, 1, 3, 4, 0, 1, 0, 1
    .fill 4, 1, 8
    .fill 2, 1, 5
    .fill 2, 1, 8
    .fill 2, 1, 2
    .fill 2, 1, 5
    .fill 4, 1, 2
    .long 1
    .fill 28, 1, 0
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
.set minus_half, 1888
Lminus_half:
    .double -0.5
.set minus_one, 1896
Lminus_one:
    .double -1.0
.set zero, 1904
Lzero:
    .double 0.0
.set one, 1912
Lone:
    .double 1.0
.set two, 1920
Ltwo:
    .double 2.0
.set ten_d, 1928
Lten_d:
    .double 10.0
.set sixty, 1936
Lsixty:
    .double 60.0
.set hundred, 1944
Lhundred:
    .double 100.0
.set thousand, 1952
Lthousand:
    .double 1000.0
.set sample_inv, 1960
Lsample_inv:
    .double 0.0001
.set sample_pitch, 1968
Lsample_pitch:
    .double 10000.0
.set gyro_factor, 1976
Lgyro_factor:
    .double 122.0
.set pi, 1984
Lpi:
    .double 3.141592653589793
.set pi2, 1992
Lpi2:
    .double 1.5707963267948966
.set two_pi, 2000
Ltwo_pi:
    .double 6.283185307179586
.set inv_two_pi, 2008
Linv_two_pi:
    .double 0.15915494309189535
.set sin_coeff, 2016
Lsin_coeff:
    .double 1.0, -0.16666666666666666, 0.008333333333333333, -0.0001984126984126984, 2.7557319223985893e-6
    .double -2.505210838544172e-8, 1.6059043836821613e-10
.set asin_coeff, 2072
Lasin_coeff:
    .double 1.0, 0.16666666666666666, 0.075, 0.04464285714285714, 0.03038194444444444
    .double 0.02237215909090909, 0.01735276442307692, 0.01396484375, 0.0115518008961397
.set skirt_gap, 2144
Lskirt_gap:
    .double 3.0
.set clip_inv, 2152
Lclip_inv:
    .double 0.0001
.set cell_inv, 2160
Lcell_inv:
    .double 0.00005
.set cell_units, 2168
Lcell_units:
    .double 20000.0
.set five, 2176
Lfive:
    .double 5.0
.set root2, 2184
Lroot2:
    .double 1.4142135623730951
.set tolerance, 2192
Ltolerance:
    .double 0.000001
.set tiny, 2200
Ltiny:
    .double 0.000000000001
.set per_unit, 2208
Lper_unit:
    .double 0.00001
.set per_hundred, 2216
Lper_hundred:
    .double 0.01
.set plus_inf_d, 2224
Lplus_inf_d:
    .quad 0x7ff0000000000000
.set round_loss, 2232
Lround_loss:
    .double 0.21460183660255172
.set per_filament, 2240
Lper_filament:
    .double 41.57517012216413
.set radians, 2248
Lradians:
    .double 0.017453292519943295
.set twelve, 2256
Ltwelve:
    .double 12.0
.set grams, 2264
Lgrams:
    .double 0.00298254952550181
.set pwm, 2272
Lpwm:
    .double 2.55
.set rotate_idx, 2280
Lrotate_idx:
    .long 1, 0, 2, 4, 3, 5, 7, 6, 8, 9, 10, 11, 12, 13, 14, 15
.set rotate_flip, 2344
Lrotate_flip:
    .long 2147483648, 0, 0, 2147483648, 0, 0, 2147483648, 0, 0, 0, 0, 0, 0, 0, 0, 0
.set wall_overlap, 2408
Lwall_overlap:
    .double 0.25
.set gap_limit2, 2416
Lgap_limit2:
    .double 40000000000.0
.set gap_share2, 2424
Lgap_share2:
    .double 0.25
.set bevel_cos, 2432
Lbevel_cos:
    .double -0.02
.set spike_cos, 2440
Lspike_cos:
    .double -0.5
.set base_eps, 2448
Lbase_eps:
    .double 800.0
.set base_eps2, 2456
Lbase_eps2:
    .double 640000.0
.set base_area, 2464
Lbase_area:
    .double 400000000.0
.set base_grow, 2472
Lbase_grow:
    .double 4900.0
.set wall_eps, 2480
Lwall_eps:
    .double 300.0
.set wall_eps2, 2488
Lwall_eps2:
    .double 90000.0
.set wall_area, 2496
Lwall_area:
    .double 10000000.0
.set core_eps, 2504
Lcore_eps:
    .double 50.0
.set core_eps2, 2512
Lcore_eps2:
    .double 2500.0
.set core_area, 2520
Lcore_area:
    .double 10000.0
.set tie_reach, 2528
Ltie_reach:
    .double 1000.0
.set tie_near, 2536
Ltie_near:
    .double 2000.0
.set margin_wall, 2544
Lmargin_wall:
    .double 13000.0
.set margin_fill, 2552
Lmargin_fill:
    .double 20000.0
.set thin_least, 2560
Lthin_least:
    .double 15000.0
.set gap_least, 2568
Lgap_least:
    .double 15000.0
.set gap_width, 2576
Lgap_width:
    .double 0.2
.set thin_width, 2584
Lthin_width:
    .double 0.3
.set medial_step, 2592
Lmedial_step:
    .double 30000.0
.set medial_space, 2600
Lmedial_space:
    .double 15000.0
.set turn_limit, 2608
Lturn_limit:
    .double 1.3
.set corner_inset, 2616
Lcorner_inset:
    .double 200.0
.set band_slack, 2624
Lband_slack:
    .double 300.0
.set bias_d, 2632
Lbias_d:
    .double 40000000.0
.set flat_ratio, 2640
Lflat_ratio:
    .double 0.36
.set flat_limit, 2648
Lflat_limit:
    .double 120000.0
.set drop_margin, 2656
Ldrop_margin:
    .double 2500.0
.set short_limit2, 2664
Lshort_limit2:
    .double 400.0
.set medial_tiny2, 2672
Lmedial_tiny2:
    .double 40000.0
.set medial_jump2, 2680
Lmedial_jump2:
    .double 6400000000.0
.set medial_near, 2688
Lmedial_near:
    .double 0.6
.set medial_reach, 2696
Lmedial_reach:
    .double 20000.0
.set medial_join2, 2704
Lmedial_join2:
    .double 6400000000.0
.set medial_flat2, 2712
Lmedial_flat2:
    .double 10000.0
.set medial_least, 2720
Lmedial_least:
    .double 25000.0
.set dot_area, 2728
Ldot_area:
    .double 200000000.0
.set dot_size, 2736
Ldot_size:
    .double 100000.0
.set dot_width, 2744
Ldot_width:
    .double 30000.0
.set dot_length, 2752
Ldot_length:
    .double 20000.0
.set follow_limit, 2760
Lfollow_limit:
    .double 1200000.0
.set layer_seconds, 2768
Llayer_seconds:
    .double 6.0
.set slowest, 2776
Lslowest:
    .double 15.0
.set ten_q, 2784
Lten_q:
    .quad 10
.set ascii_zero, 2792
Lascii_zero:
    .ascii "0"
.set retract_least2, 2793
Lretract_least2:
    .quad 2250000
.set plus_inf, 2801
Lplus_inf:
    .long 2139095040
.set minus_inf, 2805
Lminus_inf:
    .long 0xff800000
.set far_away, 2809
Lfar_away:
    .float 1.0e30
.set inner_first, 2813
Linner_first:
    .float 120000.0
.set thousand_s, 2817
Lthousand_s:
    .float 1000.0
.set width_step, 2821
Lwidth_step:
    .float 0.015
.set one_s, 2825
Lone_s:
    .float 1.0
.set half_s, 2829
Lhalf_s:
    .float 0.5
.set minus_half_s, 2833
Lminus_half_s:
    .float -0.5
.set int_max, 2837
Lint_max:
    .long 2147483647
.set int_min, 2841
Lint_min:
    .long 2147483648
.set int_one, 2845
Lint_one:
    .long 1
.set int_three, 2849
Lint_three:
    .long 3
.set int_seven, 2853
Lint_seven:
    .long 7
.set int_sixteen, 2857
Lint_sixteen:
    .long 16
.set int_bias, 2861
Lint_bias:
    .long 40000000
.set jitter_table, 2865
Ljitter_table:
    .long 29, 26, 7, 3, 25, 18, 127, 63
.set jitter_mul, 2897
Ljitter_mul:
    .long 0x9e3779b1
.set leading_line, 2901
Lleading_line:
    .long 4218928
.set shell_least, 2905
Lshell_least:
    .long 70711
.set shell_anchor, 2909
Lshell_anchor:
    .long 113137
.set sparse_least, 2913
Lsparse_least:
    .long 212132
.set solid_least, 2917
Lsolid_least:
    .long 14142
.set solid_reach, 2921
Lsolid_reach:
    .long 141421
.set sparse_reach, 2925
Lsparse_reach:
    .long 1414214
.set role_text, 2929
Lrole_text:
.set loc439_start, 2929
Lloc439_start:
    .ascii ";TYPE:"
    .ascii "Outer wall"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc440_start, 2961
Lloc440_start:
    .ascii ";TYPE:"
    .ascii "Inner wall"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc441_start, 2993
Lloc441_start:
    .ascii ";TYPE:"
    .ascii "Gap infill"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc442_start, 3025
Lloc442_start:
    .ascii ";TYPE:"
    .ascii "Bottom surface"
    .byte 10
    .fill 10, 1, 0
    .byte 21
.set loc443_start, 3057
Lloc443_start:
    .ascii ";TYPE:"
    .ascii "Internal solid infill"
    .byte 10
    .fill 3, 1, 0
    .byte 28
.set loc444_start, 3089
Lloc444_start:
    .ascii ";TYPE:"
    .ascii "Top surface"
    .byte 10
    .fill 13, 1, 0
    .byte 18
.set loc445_start, 3121
Lloc445_start:
    .ascii ";TYPE:"
    .ascii "Sparse infill"
    .byte 10
    .fill 11, 1, 0
    .byte 20
.set loc446_start, 3153
Lloc446_start:
    .ascii ";TYPE:"
    .ascii "Bridge"
    .byte 10
    .fill 18, 1, 0
    .byte 13
.set loc447_start, 3185
Lloc447_start:
    .ascii ";TYPE:"
    .ascii "Overhang wall"
    .byte 10
    .fill 11, 1, 0
    .byte 20
.set loc448_start, 3217
Lloc448_start:
    .ascii ";TYPE:"
    .ascii "Support"
    .byte 10
    .fill 17, 1, 0
    .byte 14
.set loc449_start, 3249
Lloc449_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set loc450_start, 3281
Lloc450_start:
    .ascii ";TYPE:"
    .ascii "Skirt"
    .byte 10
    .fill 19, 1, 0
    .byte 12
.set loc451_start, 3313
Lloc451_start:
    .ascii ";TYPE:"
    .ascii "Brim"
    .byte 10
    .fill 20, 1, 0
    .byte 11
.set loc452_start, 3345
Lloc452_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set loc453_start, 3377
Lloc453_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set text_layer, 3409
Ltext_layer:
    .ascii ";LAYER_CHANGE"
    .byte 10
    .ascii ";Z:"
.set text_height, 3426
Ltext_height:
    .byte 10
    .ascii ";HEIGHT:"
.set text_retract, 3435
Ltext_retract:
    .ascii "G1 E-"
.set text_prime, 3440
Ltext_prime:
    .ascii "G1 E"
.set text_lift, 3444
Ltext_lift:
    .ascii "G0 Z"
.set text_lift_speed, 3448
Ltext_lift_speed:
    .ascii " F720"
    .byte 10
.set text_speed, 3454
Ltext_speed:
    .ascii " F"
.set text_fan, 3456
Ltext_fan:
    .ascii "M106 S"
.set text_width, 3462
Ltext_width:
    .ascii ";WIDTH:"
.set text_head, 3469
Ltext_head:
    .ascii "; generated by panasm"
    .byte 10
    .ascii "; filament_diameter: 1.75"
    .byte 10
    .ascii "; total layer number: "
.set text_start, 3539
Ltext_start:
    .byte 10
    .ascii "M107"
    .byte 10
    .ascii "M140 S"
.set text_nozzle, 3551
Ltext_nozzle:
    .byte 10
    .ascii "M104 S"
.set text_home, 3558
Ltext_home:
    .byte 10
    .ascii "G28"
    .byte 10
    .ascii "M190 S"
.set text_wait, 3569
Ltext_wait:
    .byte 10
    .ascii "M109 S"
.set text_mode, 3576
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
.set text_stop, 3596
Ltext_stop:
    .ascii ";TYPE:Custom"
    .byte 10
.set text_end, 3609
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
.set text_grams, 3662
Ltext_grams:
    .byte 10
    .ascii "; filament used [g] = "
.set text_time, 3685
Ltext_time:
    .byte 10
    .ascii "; estimated printing time = "
.set text_seconds, 3714
Ltext_seconds:
    .ascii "s"
.set set_height, 3715
Lset_height:
    .byte 10
    .ascii "; layer_height = "
.set set_first, 3733
Lset_first:
    .byte 10
    .ascii "; initial_layer_print_height = "
.set set_walls, 3765
Lset_walls:
    .byte 10
    .ascii "; wall_loops = "
.set set_top, 3781
Lset_top:
    .byte 10
    .ascii "; top_shell_layers = "
.set set_bottom, 3803
Lset_bottom:
    .byte 10
    .ascii "; bottom_shell_layers = "
.set set_pattern, 3828
Lset_pattern:
    .byte 10
    .ascii "; sparse_infill_pattern = "
.set set_infill, 3855
Lset_infill:
    .byte 10
    .ascii "; sparse_infill_density = "
.set set_area, 3882
Lset_area:
    .ascii "%"
    .byte 10
    .ascii "; printable_area = 0x0,"
.set set_rest, 3907
Lset_rest:
    .byte 10
    .ascii "; printable_height = 400"
    .byte 10
    .ascii "; nozzle_diameter = 0.4"
    .byte 10
    .ascii "; filament_diameter = 1.75"
    .byte 10
    .ascii "; filament_type = PLA"
    .byte 10
.set set_hotend, 4006
Lset_hotend:
    .ascii "; nozzle_temperature = "
.set set_bed, 4029
Lset_bed:
    .byte 10
    .ascii "; bed_temperature = "
.set set_retract, 4050
Lset_retract:
    .byte 10
    .ascii "; retraction_length = "
.set set_retract_speed, 4073
Lset_retract_speed:
    .byte 10
    .ascii "; retraction_speed = "
.set set_hop, 4095
Lset_hop:
    .byte 10
    .ascii "; z_hop = "
.set set_width, 4106
Lset_width:
    .byte 10
    .ascii "; line_width = "
.set set_end, 4122
Lset_end:
    .byte 10
    .ascii "; use_relative_e_distances = 1"
    .byte 10
    .ascii "; gcode_flavor = marlin"
    .byte 10
.set name_height, 4178
Lname_height:
    .ascii "--layer-height"
    .byte 0
.set name_walls, 4193
Lname_walls:
    .ascii "--walls"
    .byte 0
.set name_infill, 4201
Lname_infill:
    .ascii "--infill"
    .byte 0
.set name_top, 4210
Lname_top:
    .ascii "--top"
    .byte 0
.set name_bottom, 4216
Lname_bottom:
    .ascii "--bottom"
    .byte 0
.set name_scale, 4225
Lname_scale:
    .ascii "--scale"
    .byte 0
.set name_bed, 4233
Lname_bed:
    .ascii "--bed"
    .byte 0
.set name_threads, 4239
Lname_threads:
    .ascii "--threads"
    .byte 0
.set name0, 4249
Lname0:
    .ascii "--first-layer-height"
    .byte 0
.set name1, 4270
Lname1:
    .ascii "--line-width"
    .byte 0
.set name2, 4283
Lname2:
    .ascii "--bed-x"
    .byte 0
.set name3, 4291
Lname3:
    .ascii "--bed-y"
    .byte 0
.set name4, 4299
Lname4:
    .ascii "--top-layers"
    .byte 0
.set name5, 4312
Lname5:
    .ascii "--bottom-layers"
    .byte 0
.set name6, 4328
Lname6:
    .ascii "--rotate-z"
    .byte 0
.set name7, 4339
Lname7:
    .ascii "--nozzle-temp"
    .byte 0
.set name8, 4353
Lname8:
    .ascii "--bed-temp"
    .byte 0
.set name9, 4364
Lname9:
    .ascii "--speed"
    .byte 0
.set name10, 4372
Lname10:
    .ascii "--outer-wall-speed"
    .byte 0
.set name11, 4391
Lname11:
    .ascii "--first-layer-speed"
    .byte 0
.set name12, 4411
Lname12:
    .ascii "--travel-speed"
    .byte 0
.set name13, 4426
Lname13:
    .ascii "--retract"
    .byte 0
.set name14, 4436
Lname14:
    .ascii "--retract-speed"
    .byte 0
.set name15, 4452
Lname15:
    .ascii "--z-hop"
    .byte 0
.set name16, 4460
Lname16:
    .ascii "--fan-speed"
    .byte 0
.set name17, 4472
Lname17:
    .ascii "--brim-width"
    .byte 0
.set name18, 4485
Lname18:
    .ascii "--skirt-loops"
    .byte 0
.set name19, 4499
Lname19:
    .ascii "--supports"
    .byte 0
.set name20, 4510
Lname20:
    .ascii "--seam"
    .byte 0
.set name21, 4517
Lname21:
    .ascii "--infill-pattern"
    .byte 0
.set pattern_names, 4534
Lpattern_names:
    .ascii "rectilinear"
    .byte 0
    .ascii "grid"
    .byte 0
    .ascii "gyroid"
    .byte 0
.set seam_names, 4558
Lseam_names:
    .ascii "aligned"
    .byte 0
    .ascii "rear"
    .byte 0
    .ascii "nearest"
    .byte 0
.balign 8
.set option_table, 4584
Loption_table:
    .quad Lname_height
    .quad Larg_height
    .double 0.05, 0.32
    .quad Lname_walls
    .quad Larg_walls
    .double 1.0, 20.0
    .quad Lname_infill
    .quad Larg_infill
    .double 0.0, 100.0
    .quad Lname_top
    .quad Larg_top
    .double 0.0, 100.0
    .quad Lname_bottom
    .quad Larg_bottom
    .double 0.0, 100.0
    .quad Lname_scale
    .quad Larg_scale
    .double 0.001, 1000.0
    .quad Lname_bed
    .quad Larg_bed
    .double 10.0, 399.0
    .quad Lname_threads
    .quad Larg_threads
    .double 0.0, 24.0
    .quad Lname0
    .quad Larg_first
    .double 0.05, 0.32
    .quad Lname1
    .quad Larg_width
    .double 0.3, 0.9
    .quad Lname2
    .quad Lbed_x
    .double 10.0, 399.0
    .quad Lname3
    .quad Lbed_y
    .double 10.0, 399.0
    .quad Lname4
    .quad Larg_top
    .double 0.0, 100.0
    .quad Lname5
    .quad Larg_bottom
    .double 0.0, 100.0
    .quad Lname6
    .quad Langle
    .double -36000.0, 36000.0
    .quad Lname7
    .quad Lhotend
    .double 150.0, 320.0
    .quad Lname8
    .quad Lbed_temp
    .double 0.0, 130.0
    .quad Lname9
    .quad Lspeed
    .double 1.0, 600.0
    .quad Lname10
    .quad Louter_speed
    .double 1.0, 600.0
    .quad Lname11
    .quad Lfirst_speed
    .double 1.0, 300.0
    .quad Lname12
    .quad Ltravel_speed
    .double 1.0, 1000.0
    .quad Lname13
    .quad Lretract
    .double 0.0, 25.0
    .quad Lname14
    .quad Lretract_speed
    .double 1.0, 150.0
    .quad Lname15
    .quad Lhop
    .double 0.0, 10.0
    .quad Lname16
    .quad Lfan
    .double 0.0, 100.0
    .quad Lname17
    .quad Lbrim
    .double 0.0, 50.0
    .quad Lname18
    .quad Lskirts
    .double 0.0, 50.0
    .quad Lname19
    .quad Lsupports
    .double 0.0, 1.0
    .quad Lname20
    .quad Lseam
    .double 0.0, 2.0
    .quad Lname21
    .quad Lpattern
    .double 0.0, 2.0
    .quad 0
.balign 64
Lstate:
.set next_tri, 0
Lnext_tri:
    .long 0
.balign 64
.set count_chunk, 64
Lcount_chunk:
    .long 0
.balign 64
.set cut_chunk, 128
Lcut_chunk:
    .long 0
.balign 64
.set next_contour, 192
Lnext_contour:
    .long 0
.balign 64
.set next_path, 256
Lnext_path:
    .long 0
.balign 64
.set bar_cnt, 320
Lbar_cnt:
    .long 0
.balign 64
.set bar_gen, 384
Lbar_gen:
    .long 0
.balign 64
.set free_buffers, 448
Lfree_buffers:
    .quad -1
.set write_gen, 456
Lwrite_gen:
    .long 0
.set write_lock, 460
Lwrite_lock:
    .long 0
.set write_next, 464
Lwrite_next:
    .long 0
.set full_waiters, 468
Lfull_waiters:
    .long 0
.balign 64
.set arg_height, 512
Larg_height:
    .double 0.2
.set arg_walls, 520
Larg_walls:
    .double 2.0
.set arg_infill, 528
Larg_infill:
    .double 15.0
.set arg_top, 536
Larg_top:
    .double 4.0
.set arg_bottom, 544
Larg_bottom:
    .double 4.0
.set arg_scale, 552
Larg_scale:
    .double 1.0
.set arg_bed, 560
Larg_bed:
    .double 350.0
.set arg_threads, 568
Larg_threads:
    .double 0.0
.set width_outer, 576
Lwidth_outer:
    .double 0.42
.set width_inner, 584
Lwidth_inner:
    .double 0.45
.set role_speed, 592
Lrole_speed:
    .double 120.0, 200.0, 100.0, 100.0, 200.0, 100.0, 200.0, 30.0, 35.0, 90.0, 50.0, 50.0
    .double 50.0, 35.0, 25.0
.set arg_first, 712
Larg_first:
    .double 0.0
.set arg_width, 720
Larg_width:
    .double 0.0
.set bed_x, 728
Lbed_x:
    .double 350.0
.set bed_y, 736
Lbed_y:
    .double 350.0
.set angle, 744
Langle:
    .double 0.0
.set hotend, 752
Lhotend:
    .double 220.0
.set bed_temp, 760
Lbed_temp:
    .double 60.0
.set speed, 768
Lspeed:
    .double 200.0
.set outer_speed, 776
Louter_speed:
    .double 120.0
.set first_speed, 784
Lfirst_speed:
    .double 50.0
.set travel_speed, 792
Ltravel_speed:
    .double 350.0
.set retract, 800
Lretract:
    .double 0.8
.set retract_speed, 808
Lretract_speed:
    .double 30.0
.set hop, 816
Lhop:
    .double 0.0
.set fan, 824
Lfan:
    .double 100.0
.set brim, 832
Lbrim:
    .double 0.0
.set skirts, 840
Lskirts:
    .double 0.0
.set seam, 848
Lseam:
    .long 1
.set pattern, 852
Lpattern:
    .long 0
.set supports, 856
Lsupports:
    .long 0
.balign 64
.set first_um, 896
Lfirst_um:
    .space 4
.set hop_um, 900
Lhop_um:
    .space 4
.set retract_um, 904
Lretract_um:
    .space 4
.set fan_pwm, 908
Lfan_pwm:
    .space 4
.set retract_f, 912
Lretract_f:
    .space 4
.set travel_f, 916
Ltravel_f:
    .space 4
.set skirt_count, 920
Lskirt_count:
    .space 4
.set brim_count, 924
Lbrim_count:
    .space 4
.set shell_only, 928
Lshell_only:
    .space 4
.set support_margin, 932
Lsupport_margin:
    .space 4
.set cost_travel, 936
Lcost_travel:
    .space 8
.set cost_retract, 944
Lcost_retract:
    .space 8
.set first_plane, 952
Lfirst_plane:
    .space 8
.set first_flow, 960
Lfirst_flow:
    .space 8
.set first_loss, 968
Lfirst_loss:
    .space 8
.set rot_s, 976
Lrot_s:
    .space 4
.set rot_c, 980
Lrot_c:
    .space 4
.set model_size, 984
Lmodel_size:
    .space 16
.set bed_limit, 1000
Lbed_limit:
    .space 8
.set nthreads, 1008
Lnthreads:
.set nthreads_q, 1008
Lnthreads_q:
    .space 8
.set ncpus, 1016
Lncpus:
    .space 4
.set small_mesh, 1020
Lsmall_mesh:
    .space 4
.set late_start, 1024
Llate_start:
    .space 4
.set opt_walls, 1028
Lopt_walls:
    .space 4
.set opt_top, 1032
Lopt_top:
    .space 4
.set opt_bottom, 1036
Lopt_bottom:
    .space 4
.set opt_threads, 1040
Lopt_threads:
    .space 4
.set ntri, 1044
Lntri:
    .space 4
.set nlayers, 1048
Lnlayers:
    .space 4
.set flip, 1052
Lflip:
    .space 4
.set height_um, 1056
Lheight_um:
    .space 4
.set sparse_step, 1060
Lsparse_step:
    .space 4
.set axis_step, 1064
Laxis_step:
    .space 4
.set axis_step_d, 1068
Laxis_step_d:
    .space 8
.set axis_inverse, 1076
Laxis_inverse:
    .space 8
.set raster_x, 1084
Lraster_x:
    .space 4
.set raster_y, 1088
Lraster_y:
    .space 4
.set raster_stride, 1092
Lraster_stride:
    .space 4
.set raster_rows, 1096
Lraster_rows:
    .space 4
.set raster_size, 1100
Lraster_size:
    .space 8
.set model_grid, 1108
Lmodel_grid:
    .space 8
.set need_grid, 1116
Lneed_grid:
    .space 8
.set support_grid, 1124
Lsupport_grid:
    .space 8
.set low_grid, 1132
Llow_grid:
    .space 8
.set gap_steps, 1140
Lgap_steps:
    .space 4
.set next_need, 1144
Lnext_need:
    .space 4
.set next_column, 1148
Lnext_column:
    .space 4
.set line_step, 1152
Lline_step:
    .space 4
.set count_stride, 1156
Lcount_stride:
    .space 4
.set chunk_size, 1160
Lchunk_size:
    .space 4
.set nchunks, 1164
Lnchunks:
    .space 4
.set out_fd, 1168
Lout_fd:
    .space 4
.set low_layer, 1172
Llow_layer:
    .space 4
.set stat_retries, 1176
Lstat_retries:
    .space 4
.set stat_broken, 1180
Lstat_broken:
    .space 4
.set in_path, 1184
Lin_path:
    .space 8
.set out_path, 1192
Lout_path:
    .space 8
.set tris, 1200
Ltris:
    .space 8
.set arena, 1208
Larena:
    .space 8
.set counts, 1216
Lcounts:
    .space 8
.set layers, 1224
Llayers:
    .space 8
.set layer_first, 1232
Llayer_first:
    .space 8
.set layer_bytes, 1240
Llayer_bytes:
    .space 8
.set layer_buffer, 1248
Llayer_buffer:
    .space 8
.set layer_filament, 1256
Llayer_filament:
    .space 8
.set segments, 1264
Lsegments:
    .space 8
.set out_buffers, 1272
Lout_buffers:
    .space 8
.set shift_xy, 1280
Lshift_xy:
    .space 16
.set units_per, 1296
Lunits_per:
    .space 8
.set levels_per, 1304
Llevels_per:
    .space 8
.set level_shift, 1312
Llevel_shift:
    .space 8
.set space_outer, 1320
Lspace_outer:
    .space 8
.set space_inner, 1328
Lspace_inner:
    .space 8
.set space_fill, 1336
Lspace_fill:
    .space 8
.set cap_loss, 1344
Lcap_loss:
    .space 8
.set line_step_d, 1352
Lline_step_d:
    .space 8
.set line_inverse, 1360
Lline_inverse:
    .space 8
.set flow_per_width, 1368
Lflow_per_width:
    .space 8
.set step_first, 1376
Lstep_first:
    .space 8
.set step_second, 1384
Lstep_second:
    .space 8
.set step_fill, 1392
Lstep_fill:
    .space 8
.set role_width, 1400
Lrole_width:
    .space 120
.balign 16
.set handles, 1520
Lhandles:
    .space 192
.set stat_buf, 1712
Lstat_buf:
    .space 160
.set header, 1872
Lheader:
    .space 4096
.set loc155_message, 5968
Lloc155_message:
    .ascii "panasm: option value out of range"
    .byte 10, 0
.set loc158_message, 6003
Lloc158_message:
    .ascii "usage: panasm in.stl out.gcode [--layer-height mm] [--first-layer-height mm] [--line-width mm] [--walls n] [--top-layers n] [--bottom-layers n] [--infill 0..100] [--infill-pattern rectilinear|grid|gyroid] [--scale n] [--rotate-z degrees] [--bed-x mm] [--bed-y mm] [--threads 0..24] [--nozzle-temp C] [--bed-temp C] [--speed mm/s] [--outer-wall-speed mm/s] [--first-layer-speed mm/s] [--travel-speed mm/s] [--retract mm] [--retract-speed mm/s] [--z-hop mm] [--fan-speed 0..100] [--brim-width mm] [--skirt-loops n] [--supports] [--seam aligned|rear|nearest]"
    .byte 10, 0
.set loc161_message, 6560
Lloc161_message:
    .ascii "panasm: cannot read the input file"
    .byte 10, 0
.set loc164_message, 6596
Lloc164_message:
    .ascii "panasm: the input is not a binary STL"
    .byte 10, 0
.set loc167_message, 6635
Lloc167_message:
    .ascii "panasm: out of memory"
    .byte 10, 0
.set loc174_message, 6658
Lloc174_message:
    .ascii "panasm: the mesh has coordinates that are not numbers"
    .byte 10, 0
.set loc177_message, 6713
Lloc177_message:
    .ascii "panasm: the model is larger than the bed, use --scale or --bed"
    .byte 10, 0
.set loc180_message, 6777
Lloc180_message:
    .ascii "panasm: the model is thinner than half a layer"
    .byte 10, 0
.set loc183_message, 6825
Lloc183_message:
    .ascii "panasm: too many layers"
    .byte 10, 0
.set loc190_message, 6850
Lloc190_message:
    .ascii "panasm: the mesh has too many triangles for this layer height"
    .byte 10, 0
.set loc198_message, 6913
Lloc198_message:
    .ascii "panasm: a layer has too many corners"
    .byte 10, 0
.set loc371_message, 6951
Lloc371_message:
    .ascii "panasm: cannot write the output"
    .byte 10, 0
.set loc374_message, 6984
Lloc374_message:
    .ascii "panasm: cannot open the output file"
    .byte 10, 0
.set loc384_message, 7021
Lloc384_message:
    .ascii "panasm: nothing in this model is thick enough to print"
    .byte 10, 0
Lcpuname:
    .asciz "hw.ncpu"
