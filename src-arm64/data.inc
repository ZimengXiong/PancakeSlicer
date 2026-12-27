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
    .byte 3, 4, 3, 4, 0, 1, 3, 4, 6, 7, 0, 1, 6, 7, 6, 7
    .fill 4, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 8
    .fill 2, 1, 2
    .fill 4, 1, 8
    .long 1
    .byte 0, 1, 0, 1, 6, 7, 0, 1, 3, 4, 6, 7, 3, 4, 3, 4
    .fill 4, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 8
    .fill 4, 1, 5
    .long 1
    .byte 0, 1, 0, 1, 3, 4, 0, 1, 6, 7, 3, 4, 6, 7, 6, 7
    .fill 4, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 4, 1, 8
    .long 0
    .byte 0, 1, 0, 1, 3, 4, 0, 1, 6, 7, 3, 4, 6, 7, 6, 7
    .fill 4, 1, 2
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 4, 1, 8
    .long 0
    .byte 3, 4, 3, 4, 6, 7, 3, 4, 0, 1, 6, 7, 0, 1, 0, 1
    .fill 4, 1, 5
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 4, 1, 2
    .long 0
    .byte 6, 7, 6, 7, 0, 1, 6, 7, 3, 4, 0, 1, 3, 4, 3, 4
    .fill 4, 1, 8
    .fill 2, 1, 2
    .fill 2, 1, 8
    .fill 2, 1, 5
    .fill 2, 1, 2
    .fill 4, 1, 5
    .long 0
    .byte 6, 7, 6, 7, 3, 4, 6, 7, 0, 1, 3, 4, 0, 1, 0, 1
    .fill 4, 1, 8
    .fill 2, 1, 5
    .fill 2, 1, 8
    .fill 2, 1, 2
    .fill 2, 1, 5
    .fill 4, 1, 2
    .long 1
.set cut_order, 480
Lcut_order:
    .long 0, 1, 2, 3, 0, 1, 4, 5, 2, 3, 0, 1, 4, 5, 0, 1
.balign 32
.set invlen_table, 544
Linvlen_table:
    .long 379606723, 376710851, 373810851, 371046051, 368276103, 365625991, 362975851
    .long 360440427, 357904979, 355467859, 353033787, 350694971, 348358181, 346109477
    .long 343860751, 341702159, 339539453, 337454589, 335375851, 333364715, 331355609
    .long 329418201, 327480777, 325608905, 323737017, 321930681, 320121259, 318372267
    .long 316622237, 314930589, 313240977, 311598481, 309960069, 308366725, 306777465
    .long 305233273, 303693165, 302198125, 300705123, 299251043, 297799001, 296385881
    .long 294975823, 293603663, 292229445, 290898245, 289562941, 288264509, 286968117
    .long 285702453, 284439853, 283206957, 281976101, 280775973, 279574813, 278407453
    .long 277239063, 276096279, 274953487, 273843471, 272728329, 271642889, 270555395
    .long 269494531, 536848361, 532748265, 528648123, 524736443, 520820627, 517072787
    .long 513330029, 509737837, 506149705, 502704969, 499261223, 495955751, 492648199
    .long 489473799, 486295275, 483235563, 480176847, 477231823, 474285749, 471447221
    .long 468606621, 465866397, 463131271, 460481159, 457837169, 455277169, 452717147
    .long 450247259, 447774281, 445378121, 442986039, 440663607, 438345253, 436096549
    .long 433851925, 431668757, 429489669, 427372037, 425255413, 423203317, 421148135
    .long 419153383, 417156569, 415219161, 413278669, 411390413, 409505217, 407666113
    .long 405831093, 404041141, 402255273, 400514473, 398776735, 397076895, 395377043
    .long 393726355, 392068489, 390458761, 388848001, 387271041, 385695095, 384159095
    .long 382626159, 381122927
.balign 32
.balign 16
.set abs_mask, 1056
Labs_mask:
    .quad 0x7fffffffffffffff, 0x7fffffffffffffff
.set sign_both, 1072
Lsign_both:
    .quad 0x8000000000000000, 0x8000000000000000
.set abs_mask_s, 1088
Labs_mask_s:
    .long 2147483647, 2147483647, 2147483647, 2147483647
.set two_lo, 1104
Ltwo_lo:
    .double 2.0, 0.0
.set half, 1120
Lhalf:
    .double 0.5, 0.5
.set units, 1136
Lunits:
    .double 100000.0, 100000.0
.set minus_one, 1152
Lminus_one:
    .double -1.0
.set one, 1160
Lone:
    .double 1.0
.set two, 1168
Ltwo:
    .double 2.0
.set ten_d, 1176
Lten_d:
    .double 10.0
.set sixty, 1184
Lsixty:
    .double 60.0
.set hundred, 1192
Lhundred:
    .double 100.0
.set thousand, 1200
Lthousand:
    .double 1000.0
.set fraction_scale, 1208
Lfraction_scale:
    .double 1073741824.0
.set sample_inv, 1216
Lsample_inv:
    .double 0.0001
.set sample_pitch, 1224
Lsample_pitch:
    .double 10000.0
.set gyro_factor, 1232
Lgyro_factor:
    .double 122.0
.set pi, 1240
Lpi:
    .double 3.141592653589793
.set pi2, 1248
Lpi2:
    .double 1.5707963267948966
.set two_pi, 1256
Ltwo_pi:
    .double 6.283185307179586
.set inv_two_pi, 1264
Linv_two_pi:
    .double 0.15915494309189535
.set sin_coeff, 1272
Lsin_coeff:
    .double 1.0, -0.16666666666666666, 0.008333333333333333, -0.0001984126984126984, 2.7557319223985893e-6
    .double -2.505210838544172e-8, 1.6059043836821613e-10
.set asin_coeff, 1328
Lasin_coeff:
    .double 1.0, 0.16666666666666666, 0.075, 0.04464285714285714, 0.03038194444444444
    .double 0.02237215909090909, 0.01735276442307692, 0.01396484375, 0.0115518008961397
.set skirt_gap, 1400
Lskirt_gap:
    .double 3.0
.set clip_inv, sample_inv
.set cell_inv, 1408
Lcell_inv:
    .double 0.00005
.set cell_units, 1416
Lcell_units:
    .double 20000.0
.set five, 1424
Lfive:
    .double 5.0
.set root2, 1432
Lroot2:
    .double 1.4142135623730951
.set tolerance, 1440
Ltolerance:
    .double 0.000001
.set tiny, 1448
Ltiny:
    .double 0.000000000001
.set per_unit, 1456
Lper_unit:
    .double 0.00001
.set per_hundred, 1464
Lper_hundred:
    .double 0.01
.set plus_inf_d, 1472
Lplus_inf_d:
    .quad 0x7ff0000000000000
.set round_loss, 1480
Lround_loss:
    .double 0.21460183660255172
.set per_filament, 1488
Lper_filament:
    .double 41.57517012216413
.set radians, 1496
Lradians:
    .double 0.017453292519943295
.set twelve, 1504
Ltwelve:
    .double 12.0
.set grams, 1512
Lgrams:
    .double 0.00298254952550181
.set pwm, 1520
Lpwm:
    .double 2.55
.set rotate_idx, 1528
Lrotate_idx:
    .long 1, 0, 2, 4, 3, 5, 7, 6
.set rotate_flip, 1560
Lrotate_flip:
    .long 2147483648, 0, 0, 2147483648, 0, 0, 2147483648, 0
.set wall_overlap, 1592
Lwall_overlap:
    .double 0.25
.set gap_limit2, 1600
Lgap_limit2:
    .double 360000000000.0
.set bevel_cos, 1608
Lbevel_cos:
    .double -0.02
.set spike_cos, 1616
Lspike_cos:
    .double -0.5
.set base_eps, 1624
Lbase_eps:
    .double 800.0
.set base_eps2, 1632
Lbase_eps2:
    .double 640000.0
.set base_area, 1640
Lbase_area:
    .double 400000000.0
.set base_grow, 1648
Lbase_grow:
    .double 4900.0
.set wall_eps, 1656
Lwall_eps:
    .double 300.0
.set wall_eps2, 1664
Lwall_eps2:
    .double 90000.0
.set wall_area, 1672
Lwall_area:
    .double 10000000.0
.set core_eps, 1680
Lcore_eps:
    .double 50.0
.set core_eps2, 1688
Lcore_eps2:
    .double 2500.0
.set core_area, 1696
Lcore_area:
    .double 10000.0
.set tie_reach, 1704
Ltie_reach:
    .double 1000.0
.set tie_near, 1712
Ltie_near:
    .double 2000.0
.set margin_wall, 1720
Lmargin_wall:
    .double 13000.0
.set margin_fill, 1728
Lmargin_fill:
    .double 20000.0
.set thin_least, 1736
Lthin_least:
    .double 15000.0
.set gap_least, 1744
Lgap_least:
    .double 15000.0
.set gap_width, 1752
Lgap_width:
    .double 0.2
.set thin_width, 1760
Lthin_width:
    .double 0.3
.set medial_step, 1768
Lmedial_step:
    .double 30000.0
.set medial_space, 1776
Lmedial_space:
    .double 15000.0
.set turn_limit, 1784
Lturn_limit:
    .double 1.3
.set corner_inset, 1792
Lcorner_inset:
    .double 200.0
.set band_slack, 1800
Lband_slack:
    .double 300.0
.set bias_d, 1808
Lbias_d:
    .double 40000000.0
.set flat_ratio, 1816
Lflat_ratio:
    .double 0.36
.set flat_limit, 1824
Lflat_limit:
    .double 120000.0
.set drop_margin, 1832
Ldrop_margin:
    .double 2500.0
.set short_limit2, 1840
Lshort_limit2:
    .double 400.0
.set medial_tiny2, 1848
Lmedial_tiny2:
    .double 40000.0
.set medial_jump2, 1856
Lmedial_jump2:
    .double 6400000000.0
.set medial_near, 1864
Lmedial_near:
    .double 0.6
.set medial_reach, 1872
Lmedial_reach:
    .double 20000.0
.set medial_join2, 1880
Lmedial_join2:
    .double 6400000000.0
.set medial_flat2, 1888
Lmedial_flat2:
    .double 10000.0
.set medial_least, 1896
Lmedial_least:
    .double 25000.0
.set dot_area, 1904
Ldot_area:
    .double 200000000.0
.set dot_size, 1912
Ldot_size:
    .double 100000.0
.set dot_width, 1920
Ldot_width:
    .double 30000.0
.set dot_length, 1928
Ldot_length:
    .double 20000.0
.set follow_limit, 1936
Lfollow_limit:
    .double 1200000.0
.set layer_seconds, 1944
Llayer_seconds:
    .double 6.0
.set full_speed_time, 1952
Lfull_speed_time:
    .double 600000.0
.set slowest, 1960
Lslowest:
    .double 15.0
.set ten_q, 1968
Lten_q:
    .quad 10
.set ascii_zero, 1976
Lascii_zero:
    .ascii "0"
.set retract_least2, 1977
Lretract_least2:
    .quad 2250000
.set plus_inf, 1985
Lplus_inf:
    .long 2139095040
.set minus_inf, 1989
Lminus_inf:
    .long 0xff800000
.set far_away, 1993
Lfar_away:
    .float 1.0e30
.set inner_first, 1997
Linner_first:
    .float 120000.0
.set thousand_s, 2001
Lthousand_s:
    .float 1000.0
.set width_step, 2005
Lwidth_step:
    .float 0.015
.set one_s, 2009
Lone_s:
    .float 1.0
.set half_s, 2013
Lhalf_s:
    .float 0.5
.set minus_half_s, 2017
Lminus_half_s:
    .float -0.5
.set int_max, 2021
Lint_max:
    .long 2147483647
.set int_min, 2025
Lint_min:
    .long 2147483648
.set int_one, 2029
Lint_one:
    .long 1
.set int_sixteen, 2033
Lint_sixteen:
    .long 16
.set int_bias, 2037
Lint_bias:
    .long 40000000
.set jitter_table, 2041
Ljitter_table:
    .long 29, 26, 7, 3, 25, 18, 127, 63
.set jitter_mul, 2073
Ljitter_mul:
    .long 0x9e3779b1
.set leading_line, 2077
Lleading_line:
    .long 4218928
.set shell_least, 2081
Lshell_least:
    .long 12000
.set shell_anchor, 2085
Lshell_anchor:
    .long 113137
.set solid_least, 2089
Lsolid_least:
    .long 14142
.set solid_reach, 2093
Lsolid_reach:
    .long 141421
.set sparse_reach, 2097
Lsparse_reach:
    .long 1414214
.set float_msg, 2101
Lfloat_msg:
    .ascii "panasm: warning: unsupported island starts above the bed"
    .byte 10
.set repair_msg, 2158
Lrepair_msg:
    .ascii "panasm: warning: repaired open contours in the mesh"
    .byte 10
.set lost_msg, 2210
Llost_msg:
    .ascii "panasm: warning: incomplete contours discarded, check for missing layers"
    .byte 10
.set role_text, 2283
Lrole_text:
.set loc576_start, 2283
Lloc576_start:
    .ascii ";TYPE:"
    .ascii "Outer wall"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc577_start, 2315
Lloc577_start:
    .ascii ";TYPE:"
    .ascii "Inner wall"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc578_start, 2347
Lloc578_start:
    .ascii ";TYPE:"
    .ascii "Gap infill"
    .byte 10
    .fill 14, 1, 0
    .byte 17
.set loc579_start, 2379
Lloc579_start:
    .ascii ";TYPE:"
    .ascii "Bottom surface"
    .byte 10
    .fill 10, 1, 0
    .byte 21
.set loc580_start, 2411
Lloc580_start:
    .ascii ";TYPE:"
    .ascii "Internal solid infill"
    .byte 10
    .fill 3, 1, 0
    .byte 28
.set loc581_start, 2443
Lloc581_start:
    .ascii ";TYPE:"
    .ascii "Top surface"
    .byte 10
    .fill 13, 1, 0
    .byte 18
.set loc582_start, 2475
Lloc582_start:
    .ascii ";TYPE:"
    .ascii "Sparse infill"
    .byte 10
    .fill 11, 1, 0
    .byte 20
.set loc583_start, 2507
Lloc583_start:
    .ascii ";TYPE:"
    .ascii "Bridge"
    .byte 10
    .fill 18, 1, 0
    .byte 13
.set loc584_start, 2539
Lloc584_start:
    .ascii ";TYPE:"
    .ascii "Overhang wall"
    .byte 10
    .fill 11, 1, 0
    .byte 20
.set loc585_start, 2571
Lloc585_start:
    .ascii ";TYPE:"
    .ascii "Support"
    .byte 10
    .fill 17, 1, 0
    .byte 14
.set loc586_start, 2603
Lloc586_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set loc587_start, 2635
Lloc587_start:
    .ascii ";TYPE:"
    .ascii "Skirt"
    .byte 10
    .fill 19, 1, 0
    .byte 12
.set loc588_start, 2667
Lloc588_start:
    .ascii ";TYPE:"
    .ascii "Brim"
    .byte 10
    .fill 20, 1, 0
    .byte 11
.set loc589_start, 2699
Lloc589_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set loc590_start, 2731
Lloc590_start:
    .ascii ";TYPE:"
    .ascii "Support interface"
    .byte 10
    .fill 7, 1, 0
    .byte 24
.set loc591_start, 2763
Lloc591_start:
    .ascii ";TYPE:"
    .ascii "Internal Bridge"
    .byte 10
    .fill 9, 1, 0
    .byte 22
.set text_layer, 2795
Ltext_layer:
    .ascii ";LAYER_CHANGE"
    .byte 10
    .ascii ";Z:"
.set text_height, 2812
Ltext_height:
    .byte 10
    .ascii ";HEIGHT:"
.set text_retract, 2821
Ltext_retract:
    .ascii "G1 E-"
.set text_prime, 2826
Ltext_prime:
    .ascii "G1 E"
.set text_lift, 2830
Ltext_lift:
    .ascii "G0 Z"
.set text_lift_speed, 2834
Ltext_lift_speed:
    .ascii " F720"
    .byte 10
.set text_speed, 2840
Ltext_speed:
    .ascii " F"
.set text_fan, 2842
Ltext_fan:
    .ascii "M106 S"
.set text_width, 2848
Ltext_width:
    .ascii ";WIDTH:"
.set text_head, 2855
Ltext_head:
    .ascii "; generated by panasm 2.1"
    .byte 10
    .ascii "; filament_diameter: 1.75"
    .byte 10
    .ascii "; total layer number: "
.set text_start, 2929
Ltext_start:
    .byte 10
    .ascii "M107"
    .byte 10
    .ascii "M140 S"
.set text_nozzle, 2941
Ltext_nozzle:
    .byte 10
    .ascii "M104 S"
.set text_home, 2948
Ltext_home:
    .byte 10
    .ascii "G28"
    .byte 10
    .ascii "M190 S"
.set text_wait, 2959
Ltext_wait:
    .byte 10
    .ascii "M109 S"
.set text_mode, 2966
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
.set text_stop, 2986
Ltext_stop:
    .ascii ";TYPE:Custom"
    .byte 10
.set text_end, 2999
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
.set text_grams, 3052
Ltext_grams:
    .byte 10
    .ascii "; filament used [g] = "
.set text_time, 3075
Ltext_time:
    .byte 10
    .ascii "; estimated printing time = "
.set text_seconds, 3104
Ltext_seconds:
    .ascii "s"
.set set_height, 3105
Lset_height:
    .byte 10
    .ascii "; layer_height = "
.set set_first, 3123
Lset_first:
    .byte 10
    .ascii "; initial_layer_print_height = "
.set set_walls, 3155
Lset_walls:
    .byte 10
    .ascii "; wall_loops = "
.set set_top, 3171
Lset_top:
    .byte 10
    .ascii "; top_shell_layers = "
.set set_bottom, 3193
Lset_bottom:
    .byte 10
    .ascii "; bottom_shell_layers = "
.set set_pattern, 3218
Lset_pattern:
    .byte 10
    .ascii "; sparse_infill_pattern = "
.set set_infill, 3245
Lset_infill:
    .byte 10
    .ascii "; sparse_infill_density = "
.set set_area, 3272
Lset_area:
    .ascii "%"
    .byte 10
    .ascii "; printable_area = 0x0,"
.set set_z, 3297
Lset_z:
    .byte 10
    .ascii "; printable_height = "
.set set_rest, 3319
Lset_rest:
    .byte 10
    .ascii "; nozzle_diameter = 0.4"
    .byte 10
    .ascii "; filament_diameter = 1.75"
    .byte 10
    .ascii "; filament_type = PLA"
    .byte 10
.set set_hotend, 3393
Lset_hotend:
    .ascii "; nozzle_temperature = "
.set set_bed, 3416
Lset_bed:
    .byte 10
    .ascii "; bed_temperature = "
.set set_retract, 3437
Lset_retract:
    .byte 10
    .ascii "; retraction_length = "
.set set_retract_speed, 3460
Lset_retract_speed:
    .byte 10
    .ascii "; retraction_speed = "
.set set_hop, 3482
Lset_hop:
    .byte 10
    .ascii "; z_hop = "
.set set_width, 3493
Lset_width:
    .byte 10
    .ascii "; line_width = "
.set set_end, 3509
Lset_end:
    .byte 10
    .ascii "; use_relative_e_distances = 1"
    .byte 10
    .ascii "; gcode_flavor = marlin"
    .byte 10
.set name_height, 3565
Lname_height:
    .ascii "--layer-height"
    .byte 0
.set name_walls, 3580
Lname_walls:
    .ascii "--walls"
    .byte 0
.set name_infill, 3588
Lname_infill:
    .ascii "--infill"
    .byte 0
.set name_top, 3597
Lname_top:
    .ascii "--top"
    .byte 0
.set name_bottom, 3603
Lname_bottom:
    .ascii "--bottom"
    .byte 0
.set name_scale, 3612
Lname_scale:
    .ascii "--scale"
    .byte 0
.set name_bed, 3620
Lname_bed:
    .ascii "--bed"
    .byte 0
.set name_threads, 3626
Lname_threads:
    .ascii "--threads"
    .byte 0
.set name0, 3636
Lname0:
    .ascii "--first-layer-height"
    .byte 0
.set name1, 3657
Lname1:
    .ascii "--line-width"
    .byte 0
.set name2, 3670
Lname2:
    .ascii "--bed-x"
    .byte 0
.set name3, 3678
Lname3:
    .ascii "--bed-y"
    .byte 0
.set name4, 3686
Lname4:
    .ascii "--top-layers"
    .byte 0
.set name5, 3699
Lname5:
    .ascii "--bottom-layers"
    .byte 0
.set name6, 3715
Lname6:
    .ascii "--rotate-z"
    .byte 0
.set name7, 3726
Lname7:
    .ascii "--nozzle-temp"
    .byte 0
.set name8, 3740
Lname8:
    .ascii "--bed-temp"
    .byte 0
.set name9, 3751
Lname9:
    .ascii "--speed"
    .byte 0
.set name10, 3759
Lname10:
    .ascii "--outer-wall-speed"
    .byte 0
.set name11, 3778
Lname11:
    .ascii "--first-layer-speed"
    .byte 0
.set name12, 3798
Lname12:
    .ascii "--travel-speed"
    .byte 0
.set name13, 3813
Lname13:
    .ascii "--retract"
    .byte 0
.set name14, 3823
Lname14:
    .ascii "--retract-speed"
    .byte 0
.set name15, 3839
Lname15:
    .ascii "--z-hop"
    .byte 0
.set name16, 3847
Lname16:
    .ascii "--fan-speed"
    .byte 0
.set name17, 3859
Lname17:
    .ascii "--brim-width"
    .byte 0
.set name18, 3872
Lname18:
    .ascii "--skirt-loops"
    .byte 0
.set name19, 3886
Lname19:
    .ascii "--supports"
    .byte 0
.set name20, 3897
Lname20:
    .ascii "--seam"
    .byte 0
.set name_z, 3904
Lname_z:
    .ascii "--bed-z"
    .byte 0
.set name_flow, 3912
Lname_flow:
    .ascii "--max-volumetric-speed"
    .byte 0
.set name21, 3935
Lname21:
    .ascii "--infill-pattern"
    .byte 0
.set pattern_names, 3952
Lpattern_names:
    .ascii "rectilinear"
    .byte 0
    .ascii "grid"
    .byte 0
    .ascii "gyroid"
    .byte 0
.set seam_names, 3976
Lseam_names:
    .ascii "aligned"
    .byte 0
    .ascii "rear"
    .byte 0
    .ascii "nearest"
    .byte 0
.balign 8
.set option_table, 4000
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
.balign 64
Lstate:
.set free_buffers, 0
Lfree_buffers:
    .quad -1
.set write_gen, 8
Lwrite_gen:
    .long 0
.set write_lock, 12
Lwrite_lock:
    .long 0
.set write_next, 16
Lwrite_next:
    .long 0
.set full_waiters, 20
Lfull_waiters:
    .long 0
.balign 64
.set arg_height, 64
Larg_height:
    .double 0.2
.set arg_walls, 72
Larg_walls:
    .double 2.0
.set arg_infill, 80
Larg_infill:
    .double 15.0
.set arg_top, 88
Larg_top:
    .double 4.0
.set arg_bottom, 96
Larg_bottom:
    .double 4.0
.set arg_scale, 104
Larg_scale:
    .double 1.0
.set arg_bed, 112
Larg_bed:
    .double 350.0
.set arg_threads, 120
Larg_threads:
    .double 0.0
.set width_outer, 128
Lwidth_outer:
    .double 0.42
.set width_inner, 136
Lwidth_inner:
    .double 0.45
.set role_speed, 144
Lrole_speed:
    .double 120.0, 200.0, 100.0, 100.0, 200.0, 100.0, 200.0, 30.0, 35.0, 90.0, 50.0, 50.0
    .double 50.0, 35.0, 25.0, 30.0
.set arg_first, 272
Larg_first:
    .double 0.0
.set arg_width, 280
Larg_width:
    .double 0.0
.set bed_x, 288
Lbed_x:
    .double 350.0
.set bed_y, 296
Lbed_y:
    .double 350.0
.set bed_z, 304
Lbed_z:
    .double 0.0
.set max_flow, 312
Lmax_flow:
    .double 24.0
.set angle, 320
Langle:
    .double 0.0
.set hotend, 328
Lhotend:
    .double 220.0
.set bed_temp, 336
Lbed_temp:
    .double 60.0
.set speed, 344
Lspeed:
    .double 200.0
.set outer_speed, 352
Louter_speed:
    .double 120.0
.set first_speed, 360
Lfirst_speed:
    .double 50.0
.set travel_speed, 368
Ltravel_speed:
    .double 350.0
.set retract, 376
Lretract:
    .double 0.8
.set retract_speed, 384
Lretract_speed:
    .double 30.0
.set hop, 392
Lhop:
    .double 0.0
.set fan, 400
Lfan:
    .double 100.0
.set brim, 408
Lbrim:
    .double 0.0
.set skirts, 416
Lskirts:
    .double 0.0
.set seam, 424
Lseam:
    .long 1
.set pattern, 428
Lpattern:
    .long 0
.set supports, 432
Lsupports:
    .long 0
.balign 64
.set next_tri, 448
Lnext_tri:
    .space 4
.balign 64
.set count_chunk, 512
Lcount_chunk:
    .space 4
.balign 64
.set cut_chunk, 576
Lcut_chunk:
    .space 4
.balign 64
.set next_contour, 640
Lnext_contour:
    .space 4
.balign 64
.set next_path, 704
Lnext_path:
    .space 4
.balign 64
.set bar_cnt, 768
Lbar_cnt:
    .space 4
.balign 64
.set bar_gen, 832
Lbar_gen:
    .space 4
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
.set z_limit, 1008
Lz_limit:
    .space 4
.balign 8
.set flow_limit, 1016
Lflow_limit:
    .space 8
.set emit_next, 1024
Lemit_next:
    .space 4
.balign 8
.set last_xy, 1032
Llast_xy:
    .space 8
.set first_spacing, 1040
Lfirst_spacing:
    .space 8
.set floating, 1048
Lfloating:
    .space 4
.set nthreads, 1052
Lnthreads:
    .space 4
.set ncpus, 1056
Lncpus:
    .space 4
.set small_mesh, 1060
Lsmall_mesh:
    .space 4
.set late_start, 1064
Llate_start:
    .space 4
.set opt_walls, 1068
Lopt_walls:
    .space 4
.set opt_top, 1072
Lopt_top:
    .space 4
.set opt_bottom, 1076
Lopt_bottom:
    .space 4
.set opt_threads, 1080
Lopt_threads:
    .space 4
.set ntri, 1084
Lntri:
    .space 4
.set nlayers, 1088
Lnlayers:
    .space 4
.set flip, 1092
Lflip:
    .space 4
.set height_um, 1096
Lheight_um:
    .space 4
.set sparse_rate, 1100
Lsparse_rate:
    .space 4
.set axis_step, 1104
Laxis_step:
    .space 4
.balign 8
.set axis_step_d, 1112
Laxis_step_d:
    .space 8
.set axis_inverse, 1120
Laxis_inverse:
    .space 8
.set raster_x, 1128
Lraster_x:
    .space 4
.set raster_y, 1132
Lraster_y:
    .space 4
.set raster_stride, 1136
Lraster_stride:
    .space 4
.set raster_rows, 1140
Lraster_rows:
    .space 4
.set raster_size, 1144
Lraster_size:
    .space 8
.set model_grid, 1152
Lmodel_grid:
    .space 8
.set need_grid, 1160
Lneed_grid:
    .space 8
.set support_grid, 1168
Lsupport_grid:
    .space 8
.set low_grid, 1176
Llow_grid:
    .space 8
.set gap_steps, 1184
Lgap_steps:
    .space 4
.set next_need, 1188
Lnext_need:
    .space 4
.set next_column, 1192
Lnext_column:
    .space 4
.set next_rib, 1196
Lnext_rib:
    .space 4
.set rib_pitch, 1200
Lrib_pitch:
    .space 4
.set rib_clearance, 1204
Lrib_clearance:
    .space 4
.set rib_reach, 1208
Lrib_reach:
    .space 4
.set line_step, 1212
Lline_step:
    .space 4
.set count_stride, 1216
Lcount_stride:
    .space 4
.set chunk_size, 1220
Lchunk_size:
    .space 4
.set nchunks, 1224
Lnchunks:
    .space 4
.set out_fd, 1228
Lout_fd:
    .space 4
.set low_layer, 1232
Llow_layer:
    .space 4
.set stat_retries, 1236
Lstat_retries:
    .space 4
.set stat_broken, 1240
Lstat_broken:
    .space 4
.set repairs, 1244
Lrepairs:
    .space 4
.set lost_chains, 1248
Llost_chains:
    .space 4
.balign 8
.set in_path, 1256
Lin_path:
    .space 8
.set out_path, 1264
Lout_path:
    .space 8
.set tris, 1272
Ltris:
    .space 8
.set arena, 1280
Larena:
    .space 8
.set counts, 1288
Lcounts:
    .space 8
.set layers, 1296
Llayers:
    .space 8
.set layer_first, 1304
Llayer_first:
    .space 8
.set layer_bytes, 1312
Llayer_bytes:
    .space 8
.set layer_buffer, 1320
Llayer_buffer:
    .space 8
.set layer_filament, 1328
Llayer_filament:
    .space 8
.set segments, 1336
Lsegments:
    .space 8
.set out_buffers, 1344
Lout_buffers:
    .space 8
.set shift_xy, 1352
Lshift_xy:
    .space 16
.set units_per, 1368
Lunits_per:
    .space 8
.set levels_per, 1376
Llevels_per:
    .space 8
.set level_shift, 1384
Llevel_shift:
    .space 8
.set space_outer, 1392
Lspace_outer:
    .space 8
.set space_inner, 1400
Lspace_inner:
    .space 8
.set cap_loss, 1408
Lcap_loss:
    .space 8
.set line_step_d, 1416
Lline_step_d:
    .space 8
.set line_inverse, 1424
Lline_inverse:
    .space 8
.set flow_per_width, 1432
Lflow_per_width:
    .space 8
.set step_first, 1440
Lstep_first:
    .space 8
.set step_second, 1448
Lstep_second:
    .space 8
.set step_fill, 1456
Lstep_fill:
    .space 8
.set role_width, 1464
Lrole_width:
    .space 128
.balign 16
.set handles, 1600
Lhandles:
    .space 192
.set stat_buf, 1792
Lstat_buf:
    .space 160
.set header, 1952
Lheader:
    .space 4096
.set loc159_message, 6048
Lloc159_message:
    .ascii "panasm: option value out of range"
    .byte 10, 0
.set loc162_message, 6083
Lloc162_message:
    .ascii "usage: panasm in.stl out.gcode [--layer-height mm] [--first-layer-height mm] [--line-width mm] [--walls n] [--top-layers n] [--bottom-layers n] [--infill 0..100] [--infill-pattern rectilinear|grid|gyroid] [--scale n] [--rotate-z degrees] [--bed-x mm] [--bed-y mm] [--bed-z mm] [--max-volumetric-speed mm3/s] [--threads 0..24] [--nozzle-temp C] [--bed-temp C] [--speed mm/s] [--outer-wall-speed mm/s] [--first-layer-speed mm/s] [--travel-speed mm/s] [--retract mm] [--retract-speed mm/s] [--z-hop mm] [--fan-speed 0..100] [--brim-width mm] [--skirt-loops n] [--supports] [--seam aligned|rear|nearest]"
    .byte 10, 0
.set loc165_message, 6684
Lloc165_message:
    .ascii "panasm: cannot read the input file"
    .byte 10, 0
.set loc168_message, 6720
Lloc168_message:
    .ascii "panasm: the input is not a binary STL"
    .byte 10, 0
.set loc171_message, 6759
Lloc171_message:
    .ascii "panasm: out of memory"
    .byte 10, 0
.set loc178_message, 6782
Lloc178_message:
    .ascii "panasm: the mesh has coordinates that are not numbers"
    .byte 10, 0
.set loc181_message, 6837
Lloc181_message:
    .ascii "panasm: the model is larger than the bed, use --scale or --bed"
    .byte 10, 0
.set loc184_message, 6901
Lloc184_message:
    .ascii "panasm: the model is thinner than half a layer"
    .byte 10, 0
.set loc187_message, 6949
Lloc187_message:
    .ascii "panasm: too many layers"
    .byte 10, 0
.set loc194_message, 6974
Lloc194_message:
    .ascii "panasm: the mesh has too many triangles for this layer height"
    .byte 10, 0
.set loc202_message, 7037
Lloc202_message:
    .ascii "panasm: a layer has too many corners"
    .byte 10, 0
.set loc375_message, 7075
Lloc375_message:
    .ascii "panasm: cannot write the output"
    .byte 10, 0
.set loc378_message, 7108
Lloc378_message:
    .ascii "panasm: cannot open the output file"
    .byte 10, 0
.set loc388_message, 7145
Lloc388_message:
    .ascii "panasm: nothing in this model is thick enough to print"
    .byte 10, 0
Lcpuname:
    .asciz "hw.ncpu"
