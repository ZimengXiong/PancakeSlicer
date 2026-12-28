section .rodata align=64

%macro PADDING 1
    times 512 db 0
    times 512 / 8 dq %1
%endmacro
%ifdef AVX2
reverse_dwords: dd 7, 6, 5, 4, 3, 2, 1, 0
%assign mask 0
pack8:
%rep 256
%assign lane 0
%assign used 0
%rep 8
%if mask & (1 << lane)
    db lane
%assign used used + 1
%endif
%assign lane lane + 1
%endrep
    times 8 - used db 0
%assign mask mask + 1
%endrep
align 32
%assign mask 0
pack4:
%rep 16
%assign lane 0
%assign used 0
%rep 4
%if mask & (1 << lane)
    dd lane
%assign used used + 1
%endif
%assign lane lane + 1
%endrep
    times 4 - used dd 0
%assign mask mask + 1
%endrep
    PADDING 0xFFFFFFFFFFFFFFFF
pad_dwords equ $ - 512
    PADDING 0x7FEFFFFFFFFFFFFF
pad_qwords equ $ - 512
%else
reverse_dwords: dd 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0
reverse_halves: dd 7, 6, 5, 4, 3, 2, 1, 0, 15, 14, 13, 12, 11, 10, 9, 8
reverse_qwords: dq 7, 6, 5, 4, 3, 2, 1, 0
    PADDING 0xFFFFFFFFFFFFFFFF
pad_dwords equ $ - 512
pad_qwords equ $ - 512
%endif

iota: dd 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
align 32
clear_lanes: dd -1.0, 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0
clear_zero: times 8 dd 0.0
align 16
odd_lanes: dd 0, -1, 0, -1
%ifdef AVX2
corner_slots: dd 0x1111, 0x2222, 0x4444
beside: dd 0xFFFE
    times 16 dd 0xFFFF
    dd 0x7FFF, 0xFFFF
align 32
low_two: times 4 dq 2
high_two: times 4 dq 2 << 32
%assign turn_count 0
spare_lanes:
%rep 17
%assign turn_slot 0
%rep 32
%assign turn_lane (turn_slot & 3) + (turn_slot & 4) * 2 + (turn_slot & 16) / 4
    db ((turn_count - 1 - turn_lane) >> 8) & 0xFF
%assign turn_slot turn_slot + 1
%endrep
%assign turn_count turn_count + 1
%endrep
%else
word_ones: dq 0x0001000100010001
word_signs: dq 0x8000800080008000
hop_low: dd 0x5555
hop_high: dd 0xAAAA
align 64
meet_low: dq 0, 8, 1, 9, 2, 10, 3, 11
meet_high: dq 4, 12, 5, 13, 6, 14, 7, 15
corner_low: dd 0, 8, 16, 1, 9, 17, 2, 10, 18, 3, 11, 19, 4, 12, 20, 5
corner_from: dd 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5
    dd 5, 5, 6, 6, 6, 7, 7, 7
corner_high: dd 13, 21, 6, 14, 22, 7, 15, 23
corner_slots: dd 0x249249, 0x492492, 0x924924
align 64
half_turn: dd 8, 9, 10, 11, 12, 13, 14, 15, 8, 9, 10, 11, 12, 13, 14, 0
%endif
align 64
%macro TURN_LANES 1
%assign turn_slot 0
%rep 128
%assign turn_lane turn_slot & 15
%assign turn_step turn_slot / 16 + 2
%assign turn_other (turn_lane + turn_step) & 15
%if turn_step == 8 && turn_lane == 15
%assign turn_other 0
%endif
%if turn_step == 9
%assign turn_other turn_lane
%endif
%if (turn_lane < turn_other) == %1
    db turn_lane
%else
    db turn_other
%endif
%assign turn_slot turn_slot + 1
%endrep
%endmacro
turn_first: TURN_LANES 1
turn_last: TURN_LANES 0
hops:
%assign hop_code 0
%rep 256
%assign hop_from 0
%rep 4
%assign hop_lane hop_from
%assign hop_seen 0
%assign hop_stuck 0
%rep 4
%if hop_lane < 4 && hop_stuck == 0
%assign hop_seen hop_seen | (1 << hop_lane)
%assign hop_size (hop_code >> (hop_lane * 2)) & 3
%if hop_size == 0
%assign hop_stuck 1
%else
%assign hop_lane hop_lane + hop_size
%endif
%endif
%endrep
%if hop_stuck
    db hop_seen | 0x80
%else
    db hop_seen | ((hop_lane - 4) << 4)
%endif
%assign hop_from hop_from + 1
%endrep
%assign hop_code hop_code + 1
%endrep
%assign turn_slot 0
turn_valid:
%rep 17 * 8
%assign turn_count turn_slot / 8
%assign turn_step (turn_slot & 7) + 2
%assign turn_ok 0
%assign turn_lane 0
%rep 16
%assign turn_other (turn_lane + turn_step) & 15
%if turn_step == 8 && turn_lane == 15
%assign turn_other 0
%elif turn_step == 9 || (turn_step == 8 && turn_lane > 7)
%assign turn_other 16
%endif
%if turn_lane < turn_count && turn_other < turn_count
%assign turn_ok turn_ok | (1 << turn_lane)
%endif
%assign turn_lane turn_lane + 1
%endrep
    dw turn_ok
%assign turn_slot turn_slot + 1
%endrep
no_changes: dq -1
fixed_scale: dq 524288.0
fixed_mask: dd 524287
align 8
edge_slack: dq 0.000001
split_lanes: db 4, 6, 7, 0, 1, 2, 3, 0
%ifdef AVX2
probe_steps: dd 0, 1, 2, 3, 0, 8, 16, 24
%else
probe_steps: dd 0, 1, 2, 3, 4, 5, 6, 7, 8, 16, 24, 32, 40, 48, 56, 64
%endif
int_31: dd 31
%ifdef AVX2
weave: dd 0, 4, 1, 5, 2, 6, 3, 7
edge_two: dd 0, 0, 1, 1, 2, 2, 3, 3
edge_low: dd 0, 0, 0, 0, 1, 1, 1, 1
edge_high: dd 2, 2, 2, 2, 3, 3, 3, 3
step_two: dd 0, 1, 0, 1, 0, 1, 0, 1
pair_low: dd 0, 0, 0, 0, 1, 1, 1, 1
pair_high: dd 2, 2, 2, 2, 3, 3, 3, 3
step_four: dd 0, 1, 2, 3, 0, 1, 2, 3
%else
weave: dd 0, 8, 1, 9, 2, 10, 3, 11, 4, 12, 5, 13, 6, 14, 7, 15
weave_edges: dd 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8
weave_four: dd 0, 8, 16, 24, 1, 9, 17, 25, 2, 10, 18, 26, 3, 11, 19, 27
split_bounds: dd 1, 5, 9, 13, 17, 21, 25, 29, 3, 7, 11, 15, 19, 23, 27, 31
odd_ranks: dd 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31
join_low: dd 0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23
edge_four: dd 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3
edge_eight: dd 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1
step_eight: dd 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7
%endif
%ifdef AVX2
lane_bits: dd 1, 2, 4, 8, 16, 32, 64, 128
pick_z: dd 1, 4, 7, 7, 0, 0, 0, 0
%else
bbox_ref: dd 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0
bbox_a: dd 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
bbox_b1: dd 4, 5, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
bbox_c1: dd 8, 6, 7, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
bbox_b2: dd 5, 3, 4, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
bbox_c2: dd 7, 8, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
pick_z: dd 2, 5, 8, 8, 2, 5, 8, 8, 2, 5, 8, 8, 2, 5, 8, 8
%endif
backwards: dd 7, 6, 5, 4, 3, 2, 1, 0

%ifdef AVX2
%include "src-avx2/invlen-table.inc"
%include "src-avx2/decimal.inc"
align 16
%else
align 64
c_div1e4: dq 450359962738
c_mul1e4: dq 0xFFFFFFFF - 9999
c_div100: dd 5243
c_mul100: dd 65536 - 100
c_div10: dd 6554 * 0x10001
c_mul10: dd 246 * 0x10001
c_ascii: dd 0x30303030
align 64
c_glyph:
    db "G1 X.YE0", 10
    times 64 - ($ - c_glyph) db 0
fmt_order0:
    db 64, 65, 66, 67, 5, 4, 3, 68, 2, 1, 0, 66, 69, 13, 12, 11, 68, 10, 9, 8, 66, 70, 22, 21, 68, 20, 19, 18, 17, 16, 72
    times 64 - ($ - fmt_order0) db 0
fmt_order1:
    db 64, 65, 66, 67, 37, 36, 35, 68, 34, 33, 32, 66, 69, 45, 44, 43, 68, 42, 41, 40, 66, 70, 54, 53, 68, 52, 51, 50, 49, 48, 72
    times 64 - ($ - fmt_order1) db 0
fmt_travel:
    db 64, 71, 66, 67, 5, 4, 3, 68, 2, 1, 0, 66, 69, 13, 12, 11, 68, 10, 9, 8
    times 64 - ($ - fmt_travel) db 0
fmt_thresh2:
    dd 100000, 10000, 100000, 10000, 1000000, 0, 0, 0
    dd 100000, 10000, 100000, 10000, 1000000, 0, 0, 0
fmt_shuf_pair:
    dd 0, 0, 1, 1, 2, 3, 3, 3, 4, 4, 5, 5, 6, 7, 7, 7
%endif
abs_mask: dq 0x7FFFFFFFFFFFFFFF, 0x7FFFFFFFFFFFFFFF
sign_both: dq 0x8000000000000000, 0x8000000000000000
abs_mask_s: dd 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF
two_lo: dq 2.0, 0.0
arc_slack: dq 0.00000000001, -0.00000000001
arc_reach: dq 0.9
wedge_slack: dq 0.000244140625
half: dq 0.5, 0.5
units: dq 100000.0, 100000.0
minus_one: dq -1.0
one: dq 1.0
two: dq 2.0
four: dq 4.0
ten_d: dq 10.0
sixty: dq 60.0
hundred: dq 100.0
thousand: dq 1000.0
fraction_scale: dq 1073741824.0
sample_inv: dq 0.0001
sample_pitch: dq 10000.0
gyro_factor: dq 122.0
count_slack: dq 0.000000001
pi: dq 3.141592653589793
pi2: dq 1.5707963267948966
two_pi: dq 6.283185307179586
inv_two_pi: dq 0.15915494309189535
sin_coeff: dq 1.0, -0.16666666666666666, 0.008333333333333333, -0.0001984126984126984, 2.7557319223985893e-6, -2.505210838544172e-8, 1.6059043836821613e-10
asin_coeff: dq 1.0, 0.16666666666666666, 0.075, 0.04464285714285714, 0.03038194444444444, 0.02237215909090909, 0.01735276442307692, 0.01396484375, 0.0115518008961397
skirt_gap: dq 3.0
clip_inv equ sample_inv
root2: dq 1.4142135623730951
tolerance: dq 0.000001
tiny: dq 0.000000000001
per_unit: dq 0.00001
per_hundred: dq 0.01
plus_inf_d: times 4 dq __?Infinity?__
minus_inf_d: times 4 dq -__?Infinity?__
round_loss: dq 0.21460183660255172
per_filament: dq 41.57517012216413
radians: dq 0.017453292519943295
twelve: dq 12.0
grams: dq 0.00298254952550181
pwm: dq 2.55
rotate_idx: dd 1,0,2,4,3,5,7,6
%ifndef AVX2
    dd 8,9,10,11,12,13,14,15
%endif
rotate_flip: dd 0x80000000,0,0,0x80000000,0,0,0x80000000,0
%ifndef AVX2
    times 8 dd 0
%endif
wall_overlap: dq 0.25
gap_limit2: dq 360000000000.0
bevel_cos: dq -0.02
spike_cos: dq -0.5
base_eps: dq 800.0
base_eps2: dq 640000.0
base_area: dq 400000000.0
base_grow: dq 2000.0
wall_eps: dq 300.0
wall_eps2: dq 90000.0
wall_area: dq 10000000.0
core_eps: dq 50.0
core_eps2: dq 2500.0
core_area: dq 10000.0
tie_reach: dq 1000.0
tie_near: dq 2000.0
margin_wall: dq 13000.0
margin_fill: dq 20000.0
thin_least: dq 15000.0
gap_least: dq 15000.0
gap_width: dq 0.2
thin_width: dq 0.3
medial_step: dq 30000.0
medial_space: dq 15000.0
turn_limit: dq 1.3
corner_inset: dq 200.0
band_slack: dq 300.0
bias_d: dq 40000000.0
flat_ratio: dq 0.36
flat_limit: dq 120000.0
drop_margin: dq 2500.0
sweep_grow: dq 1.001
reach_grow: dq 2.002
reach_slack: dq 4200.0
sweep_slack: dq 32.0
short_limit2: dq 400.0
medial_tiny2: dq 40000.0
medial_jump2: dq 6400000000.0
medial_near: dq 0.6
medial_reach: dq 20000.0
clear_slack: dq 8.0
clear_most: dq 130000.0
clear_steps: dq 36.0
medial_join2: dq 6400000000.0
medial_flat2: dq 10000.0
medial_least: dq 25000.0
dot_area: dq 200000000.0
dot_size: dq 100000.0
dot_width: dq 30000.0
dot_length: dq 10000.0
follow_limit: dq 1200000.0
layer_seconds: dq 6.0
full_speed_time: dq 600000.0
slowest: dq 15.0
ten_q: dq 10
ascii_zero: dq '0'
retract_least2: dq 2250000
plus_inf: dd __?Infinity?__
minus_inf: dd -__?Infinity?__
quiet_nan: dd 0x7FC00000
far_away: dd 1.0e30
far_back: dd -1.0e30
nn_cells: dd 255.0
nn_last: dd 255
spread_four: dd 0x0F0F
spread_two: dd 0x3333
spread_one: dd 0x5555
inner_first: dd 120000.0
thousand_s: dd 1000.0
width_step: dd 0.015
one_s: dd 1.0
half_s: dd 0.5
minus_half_s: dd -0.5
int_max: dd 0x7FFFFFFF
int_min: dd 0x80000000
int_one: dd 1
int_two: dd 2
int_three: dd 3
int_four: dd 4
int_seven: dd 7
int_eight: dd 8
lane_step: dd WIDE / 4
int_twelve: dd 12
int_sixteen: dd 16
int_bias: dd BIAS
jitter_table: dd 29, 26, 7, 3, 25, 18, 127, 63
jitter_mul: dd 0x9E3779B1
leading_line: dd 0x00406030
shell_least: dd 12000
shell_anchor: dd 113137
solid_least: dd 14142
solid_reach: dd 141421
sparse_reach: dd 1414214

%macro STRING 2+
%1: db %2
%1_len equ $ - %1
%endmacro
%macro ROLE 1
%%start: db ";TYPE:", %1, 10
%%len equ $ - %%start
    times 31 - %%len db 0
    db %%len
%endmacro
STRING float_msg, "panasm: warning: unsupported island starts above the bed", 10
STRING repair_msg, "panasm: warning: repaired open contours in the mesh", 10
STRING lost_msg, "panasm: warning: incomplete contours discarded, check for missing layers", 10
role_text:
    ROLE "Outer wall"
    ROLE "Inner wall"
    ROLE "Gap infill"
    ROLE "Bottom surface"
    ROLE "Internal solid infill"
    ROLE "Top surface"
    ROLE "Sparse infill"
    ROLE "Bridge"
    ROLE "Overhang wall"
    ROLE "Support"
    ROLE "Support interface"
    ROLE "Skirt"
    ROLE "Brim"
    ROLE "Support interface"
    ROLE "Support interface"
    ROLE "Internal Bridge"

STRING text_layer, ";LAYER_CHANGE", 10, ";Z:"
STRING text_height, 10, ";HEIGHT:"
STRING text_retract, "G1 E-"
STRING text_prime, "G1 E"
STRING text_lift, "G0 Z"
STRING text_lift_speed, " F720", 10
STRING text_speed, " F"
STRING text_fan, "M106 S"
STRING text_width, ";WIDTH:"
STRING text_head, "; generated by panasm 2.4", 10, "; filament_diameter: 1.75", 10, "; total layer number: "
STRING text_start, 10, "M107", 10, "M140 S"
STRING text_nozzle, 10, "M104 S"
STRING text_home, 10, "G28", 10, "M190 S"
STRING text_wait, 10, "M109 S"
STRING text_mode, 10, "G21", 10, "G90", 10, "M83", 10, "G92 E0", 10
STRING text_stop, ";TYPE:Custom", 10
STRING text_end, "G90", 10, "M104 S0", 10, "M140 S0", 10, "M107", 10, "M84", 10, 10, "; filament used [mm] = "
STRING text_grams, 10, "; filament used [g] = "
STRING text_time, 10, "; estimated printing time = "
STRING text_seconds, "s"
STRING set_height, 10, "; layer_height = "
STRING set_first, 10, "; initial_layer_print_height = "
STRING set_walls, 10, "; wall_loops = "
STRING set_top, 10, "; top_shell_layers = "
STRING set_bottom, 10, "; bottom_shell_layers = "
STRING set_pattern, 10, "; sparse_infill_pattern = "
STRING set_infill, 10, "; sparse_infill_density = "
STRING set_area, "%", 10, "; printable_area = 0x0,"
STRING set_z, 10, "; printable_height = "
STRING set_rest, 10, "; nozzle_diameter = 0.4", 10, "; filament_diameter = 1.75", 10, "; filament_type = PLA", 10
STRING set_hotend, "; nozzle_temperature = "
STRING set_bed, 10, "; bed_temperature = "
STRING set_retract, 10, "; retraction_length = "
STRING set_retract_speed, 10, "; retraction_speed = "
STRING set_hop, 10, "; z_hop = "
STRING set_width, 10, "; line_width = "
STRING set_end, 10, "; use_relative_e_distances = 1", 10, "; gcode_flavor = marlin", 10

%macro OPTION 4
    dd %1, %2
    dq %3, %4
%endmacro
name_height: db "--layer-height", 0
name_walls: db "--walls", 0
name_infill: db "--infill", 0
name_top: db "--top", 0
name_bottom: db "--bottom", 0
name_scale: db "--scale", 0
name_bed: db "--bed", 0
name_threads: db "--threads", 0
name0: db "--first-layer-height", 0
name1: db "--line-width", 0
name2: db "--bed-x", 0
name3: db "--bed-y", 0
name4: db "--top-layers", 0
name5: db "--bottom-layers", 0
name6: db "--rotate-z", 0
name7: db "--nozzle-temp", 0
name8: db "--bed-temp", 0
name9: db "--speed", 0
name10: db "--outer-wall-speed", 0
name11: db "--first-layer-speed", 0
name12: db "--travel-speed", 0
name13: db "--retract", 0
name14: db "--retract-speed", 0
name15: db "--z-hop", 0
name16: db "--fan-speed", 0
name17: db "--brim-width", 0
name18: db "--skirt-loops", 0
name19: db "--supports", 0
name20: db "--seam", 0
name_z: db "--bed-z", 0
name_flow: db "--max-volumetric-speed", 0
name21: db "--infill-pattern", 0
pattern_names: db 'rectilinear',0,'grid',0,'gyroid',0
seam_names: db 'aligned',0,'rear',0,'nearest',0
siblings_path: db "/sys/devices/system/cpu/cpu0/topology/thread_siblings_list", 0
align 8
option_table:
    OPTION name_height, arg_height, 0.05, 0.32
    OPTION name_walls, arg_walls, 1.0, 20.0
    OPTION name_infill, arg_infill, 0.0, 100.0
    OPTION name_top, arg_top, 0.0, 100.0
    OPTION name_bottom, arg_bottom, 0.0, 100.0
    OPTION name_scale, arg_scale, 0.001, 1000.0
    OPTION name_bed, arg_bed, 10.0, 399.0
    OPTION name_threads, arg_threads, 0.0, 24.0
    OPTION name0, arg_first, 0.05, 0.32
    OPTION name1, arg_width, 0.3, 0.9
    OPTION name2, bed_x, 10.0, 399.0
    OPTION name3, bed_y, 10.0, 399.0
    OPTION name4, arg_top, 0.0, 100.0
    OPTION name5, arg_bottom, 0.0, 100.0
    OPTION name6, angle, -36000.0, 36000.0
    OPTION name7, hotend, 150.0, 320.0
    OPTION name8, bed_temp, 0.0, 130.0
    OPTION name9, speed, 1.0, 600.0
    OPTION name10, outer_speed, 1.0, 600.0
    OPTION name11, first_speed, 1.0, 300.0
    OPTION name12, travel_speed, 1.0, 1000.0
    OPTION name13, retract, 0.0, 25.0
    OPTION name14, retract_speed, 1.0, 150.0
    OPTION name15, hop, 0.0, 10.0
    OPTION name16, fan, 0.0, 100.0
    OPTION name17, brim, 0.0, 50.0
    OPTION name18, skirts, 0.0, 50.0
    OPTION name19, supports, 0.0, 1.0
    OPTION name20, seam, 0.0, 2.0
    OPTION name_z, bed_z, 0.05, 400.0
    OPTION name_flow, max_flow, 0.1, 200.0
    OPTION name21, pattern, 0.0, 2.0
    dq 0

section .data align=64
next_tri: dd 0
align 64
count_chunk: dd 0
contour_lead: dd 0
contour_limit: dd MAX_LAYERS
align 64
cut_chunk: dd 0
align 64
next_contour: dd 0
align 64
next_path: dd 0
align 64
frontier: dd 0
frontier_waiters: dd 0
align 64
settled: dd 0
settled_waiters: dd 0
align 64
bar_cnt: dd 0
align 64
bar_gen: dd 0
align 64
next_release: dd 0
warm_pages: dd 0
align 64
next_warm: dd 0
warm_ready: dd 0
top_raster: dd 0
align 64
free_chunks: times OUT_CHUNKS / 64 dq -1
last_chunk: dd OUT_CHUNKS - 1
align 64
held_layers: dd 0
layer_pool: dd 0
top_chunk: dd 0
write_chunk: dd -1
write_gen: dd 0
write_lock: dd 0
write_next: dd 0
full_waiters: dd 0
align 64
arg_height: dq 0.2
arg_walls: dq 2.0
arg_infill: dq 15.0
arg_top: dq 4.0
arg_bottom: dq 4.0
arg_scale: dq 1.0
arg_bed: dq 350.0
arg_threads: dq 0.0
width_outer: dq 0.42
width_inner: dq 0.45
role_speed: dq 120.0, 200.0, 100.0, 100.0, 200.0, 100.0, 200.0, 30.0, 35.0, 90.0, 50.0, 50.0, 50.0, 35.0, 25.0, 30.0
arg_first: dq 0.0
arg_width: dq 0.0
bed_x: dq 350.0
bed_y: dq 350.0
bed_z: dq 0.0
max_flow: dq 24.0
angle: dq 0.0
hotend: dq 220.0
bed_temp: dq 60.0
speed: dq 200.0
outer_speed: dq 120.0
first_speed: dq 50.0
travel_speed: dq 350.0
retract: dq 0.8
retract_speed: dq 30.0
hop: dq 0.0
fan: dq 100.0
brim: dq 0.0
skirts: dq 0.0
seam: dd 1
pattern: dd 0
supports: dd 0
align 8
cell_inv: dq 0.00005
cell_units: dq 20000.0
cell_step: dd 20000
cell_half: dd 10000

section .bss align=64
first_um: resd 1
hop_um: resd 1
retract_um: resd 1
fan_pwm: resd 1
retract_f: resd 1
travel_f: resd 1
skirt_count: resd 1
brim_count: resd 1
shell_only: resd 1
support_margin: resd 1
cost_travel: resq 1
cost_retract: resq 1
first_plane: resq 1
first_flow: resq 1
first_loss: resq 1
rot_s: resd 1
rot_c: resd 1
model_size: resq 2
bed_limit: resd 2
z_limit: resd 1
flow_limit: resq 1
emit_next: resd 1
last_xy: resq 1
first_spacing: resq 1
floating: resd 1
nthreads: resd 1
ncpus: resd 1
small_mesh: resd 1
late_start: resd 1
opt_walls: resd 1
opt_top: resd 1
opt_bottom: resd 1
opt_threads: resd 1
ntri: resd 1
nlayers: resd 1
flip: resd 1
height_um: resd 1
sparse_rate: resd 1
axis_step: resd 1
axis_step_d: resq 1
axis_inverse: resq 1
raster_x: resd 1
raster_y: resd 1
raster_stride: resd 1
stray_x: resd 1
stray_y: resd 1
stray_w: resd 1
stray_h: resd 1
raster_rows: resd 1
raster_size: resq 1
model_grid: resq 1
need_grid: resq 1
support_grid: resq 1
low_grid: resq 1
gap_steps: resd 1
next_column: resd 1
next_rib: resd 1
bands: resd 1
band_chunks: resd 1
band_reach: resd 1
band_halo: resd 1
ring_slots: resd 1
rib_lines: resd 1
alignb 64
posts_turn: resd 1
posts_waiters: resd 1
posts_ready: resd 1
posts_lock: resd 1
alignb 64
ribs_settled: resd 1
ribs_waiters: resd 1
rib_lock: resd 1
alignb 64
ribs_traced: resb MAX_LAYERS
reach_up: resd 1
reach_down: resd 1
layer_ready: resb MAX_LAYERS
alignb 8
free_rasters: resq MAX_LAYERS / 64
free_blocks: resq KEEP_BLOCKS / 64
block_uses: resd KEEP_BLOCKS
layer_settled: resb MAX_LAYERS
clipped_need: resb MAX_LAYERS
shape_list: resq MAX_LAYERS + 8
need_list: resq MAX_LAYERS + 16
rings: resq 1
post_lists: resq 1
post_spans: resq 1
alignb 64
row_tail: resb 64
rib_columns: resb 512
body_columns: resb 512
rib_index: resw 4096
rib_pitch: resd 1
rib_clearance: resd 1
rib_reach: resd 1
line_step: resd 1
count_stride: resd 1
chunk_size: resd 1
nchunks: resd 1
out_fd: resd 1
low_layer: resd 1
header: resb 4096
stat_retries: resd 1
stat_broken: resd 1
repairs: resd 1
lost_chains: resd 1
in_path: resq 1
out_path: resq 1
tris: resq 1
arena: resq 1
counts: resq 1
layers: resq 1
layer_first: resq 1
layer_ended: resq 1
layer_buffer: resq 1
layer_filament: resq 1
plane_bias: resq 1
crossed: resq 1
chunk_spans: resq 512
keep: resq 1
out_buffers: resq 1
shift_xy: resq 2
units_per: resq 1
levels_per: resq 1
level_shift: resq 1
space_outer: resq 1
space_inner: resq 1
cap_loss: resq 1
line_step_d: resq 1
line_inverse: resq 1
flow_per_width: resq 1
step_first: resq 1
step_second: resq 1
step_fill: resq 1
role_width: resq ROLES
chunk_next: resd OUT_CHUNKS
chunk_bytes: resq OUT_CHUNKS
stat_buf: resb 144
cpu_mask: resb 1024
stat_text: resb 256
marks: resq 16
%ifdef STATS
trace_count: resd 4
trace: resb 1 << 22
%endif
