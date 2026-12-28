bits 64
default rel

%define SYS_read 0
%define SYS_write 1
%define SYS_open 2
%define SYS_fstat 5
%define SYS_mmap 9
%define SYS_sched_yield 24
%define SYS_madvise 28
%define SYS_clone 56
%define SYS_writev 20
%define SYS_exit 60
%define SYS_getrlimit 97
%define SYS_futex 202
%define SYS_sched_getaffinity 204
%define SYS_exit_group 231

%define RLIMIT_AS 9
%define FUTEX_WAIT_PRIVATE 128
%define FUTEX_WAKE_PRIVATE 129
%define THREAD_FLAGS 0x50F00
%define MADV_DONTNEED 4
%define MADV_HUGEPAGE 14
%define MADV_NOHUGEPAGE 15

%define UNITS 100000
%define BIAS 40000000
%define MAX_THREADS 24
%define MAX_LAYERS 16384
%define SPAN_ROOM 2000000
%define BAND_LEAST 64
%define HOLD 512
%define CROWD_LEAST 16
%define CROWD_CELLS 1024
%define SORT_LEAST 48
%define WILD_SPREAD (1 << 27)
%define BAND_BITS 5
%define BUCKET_BYTES 128
%define BUCKET_X 0
%define BUCKET_Y 32
%define BUCKET_ID 64
%define BUCKET_NEXT 96
%define BUCKET_COUNT 100
%define RELEASE_SHIFT 21
%define SLOTS (1 << 21)
%define BLOCKS (SLOTS / 16)
%define NODES (1 << 19)
%define PATHS (1 << 18)
%define POINTS (1 << 21)
%define NN_LEAST 512
%define NN_ROW (PATHS / 4 + 192)
%define LINES (1 << 16)
%define OUT_LAYERS 16
%define OUT_CHUNKS 1024
%define OUT_CHUNK (1 << 18)
%define OUT_PIECES 8
%define CHUNK_IDS (SCRATCH + 256)
%define CHUNK_CURSOR (SCRATCH + 512)
%define OUT_BYTES (1 << 28)
%define SPIN 2000
%define BLOCK_BYTES (1 << 18)
%define KEEP_BLOCKS 8192
%define HELD_BLOCKS 14
%if KEEP_BLOCKS * BLOCK_BYTES < (1 << 25)
%define KEEP_DROP (KEEP_BLOCKS * BLOCK_BYTES)
%else
%define KEEP_DROP (1 << 25)
%endif
%define SMALL_MESH 24000

%define T r15

%define ROLE_OUTER 0
%define ROLE_INNER 1
%define ROLE_GAP 2
%define ROLE_BOTTOM 3
%define ROLE_SOLID 4
%define ROLE_TOP 5
%define ROLE_SPARSE 6
%define ROLE_BRIDGE 7
%define ROLE_OVERHANG 8
%define ROLE_SUPPORT 9
%define ROLE_INTERFACE 10
%define ROLE_SKIRT 11
%define ROLE_BRIM 12
%define ROLE_FOOT 13
%define ROLE_LOW 14
%define ROLE_ROOF 15
%define ROLES 16

%define EQ 0
%define LT 1
%define LE 2
%define NE 4
%define NE 4
%define GE 5
%define GT 6

struc SET
.x resq 1
.y resq 1
.cs resq 1
.cn resq 1
.nc resd 1
.ns resd 1
endstruc

struc LAYER
.x resq 1
.y resq 1
.cs resq 1
.cn resq 1
.nc resd 1
.ns resd 1
.h0 resq 1
.h1 resq 1
.h2 resq 1
.h3 resq 1
.wave2 resq 1
.wave3 resq 1
.grow resq 1
.time resq 1
.start resq 1
.end resq 1
.ox resq 1
.oy resq 1
.ocs resq 1
.ocn resq 1
.onc resd 1
.ons resd 1
.om_ptr resq 1
.onpath resd 1
.onpoint resd 1
.dir resd 1
.grounded resd 1
.raster resq 1
.score resd 1
.uses resd 1
.slot resd 1
.held resd 1
.blocks resw HELD_BLOCKS
.arrived resd 1
.ribs resq 1
.upper resq 1
.body resq 1
.limit resq 1
endstruc
%define LAYER_BYTES LAYER_size

%assign tc_next 0
%assign tc_index 0
%macro AREA 2
%assign tc_here tc_next + (tc_index * 5 % 64) * 64
%1 equ tc_here
%assign tc_next tc_next + (((%2) + 8191) & ~4095)
%assign tc_index tc_index + 1
%endmacro

%define BSTRIDE (BLOCKS * 4 + 320)
%define B_X0 0
%define B_Y0 BSTRIDE
%define B_X1 (BSTRIDE * 2)
%define B_Y1 (BSTRIDE * 3)
%define B_YS (BSTRIDE * 4)
%define B_YE (BSTRIDE * 5)
%define B_MASK (BSTRIDE * 6)

AREA HEAD_FIELDS, 4096
AREA STACK, 65536
STACK_TOP equ STACK + 65536
AREA SCRATCH, 8192
AREA WAVE_A, LINES * 4
AREA WAVE_B, LINES * 4
AREA LINE_COUNT, BLOCKS * 4 + 1024
AREA LINE_FIRST, BLOCKS * 4 + 1024
AREA LINE_SOLID, BLOCKS * 4 + 1024
AREA LINE_SPARSE, BLOCKS * 4 + 1024
AREA A_CS, BLOCKS * 4
AREA A_CN, BLOCKS * 4
AREA E_CS, BLOCKS * 4
AREA E_CN, BLOCKS * 4
AREA N0_CS, BLOCKS * 4
AREA N0_CN, BLOCKS * 4
AREA N1_CS, BLOCKS * 4
AREA N1_CN, BLOCKS * 4
AREA RAW_CS, BLOCKS * 4
AREA RAW_CN, BLOCKS * 4
AREA RAW_BLOCKS, BSTRIDE * 7
AREA A_X, SLOTS * 4
AREA A_Y, SLOTS * 4
PV_X equ A_X
PV_Y equ A_Y
IV_RANK equ A_CS
AREA E_X, SLOTS * 4
AREA E_Y, SLOTS * 4
AREA N0_X, SLOTS * 4
AREA N0_Y, SLOTS * 4
AREA N1_X, SLOTS * 4
AREA N1_Y, SLOTS * 4
AREA RAW_X, SLOTS * 4
AREA RAW_Y, SLOTS * 4
AREA RAW_SRC, SLOTS * 4
AREA FLAG, SLOTS
AREA DROP_LO, SLOTS * 4
AREA DROP_HI, SLOTS * 4
AREA UX, SLOTS * 8
AREA UY, SLOTS * 8
AREA LEN, SLOTS * 8 + 1024
WALL_TILES equ UX
SEGS equ UX
CROSS_SORT equ LEN
AREA FX, SLOTS * 4
AREA FY, SLOTS * 4
AREA FL, SLOTS * 4
EDGES equ FX
AREA IV_A, BLOCKS * 4 + 1024
AREA IW_A, BLOCKS * 4 + 1024
AREA PA_SPLIT, PATHS
AREA PV_ROLE, POINTS
AREA BRIM_MAP, 4096 * 4096 / 8 + 16384
AREA PV_W, POINTS * 4
AREA PA_S, PATHS * 4
AREA PA_C, PATHS * 4
AREA PA_R, PATHS * 4
AREA PA_W, PATHS * 4

%assign tc_shared tc_next
%assign SHARED_SLOT (SLOTS * 8 + 65536)
%macro SHARED 1
%assign tc_next tc_shared + (%1) * SHARED_SLOT
%endmacro
%macro SHARED_END 1
%if tc_next > tc_shared + (%1 + 1) * SHARED_SLOT
%error shared scratch slot overflows
%endif
%endmacro

SHARED 0
AREA TABLE, SLOTS * 8
SHARED_END 0
SHARED 1
AREA SUCC, SLOTS * 4
SHARED_END 1
SHARED 2
AREA PRED, SLOTS
SHARED_END 2
SHARED 3
AREA OPEN_X, SLOTS * 4
AREA OPEN_Y, SLOTS * 4
SHARED_END 3
SHARED 4
AREA OPEN_S, SLOTS * 4
AREA OPEN_C, SLOTS * 4
SHARED_END 4

SHARED 0
AREA CROSS_KEY, SLOTS * 8
SHARED_END 0
SHARED 1
AREA LEVEL, SLOTS * 4
SHARED_END 1
SHARED 2
AREA CROSS_LINE, SLOTS * 4
SHARED_END 2
SHARED 3
AREA CROSS_POS, SLOTS * 4
SHARED_END 3
SHARED 4
AREA CROSS_EDGE, SLOTS * 4
SHARED_END 4

SHARED 0
AREA KEPT_X, SLOTS * 4
SHARED_END 0
SHARED 1
AREA KEPT_Y, SLOTS * 4
SHARED_END 1

SHARED 0
AREA HEAD, SLOTS * 4
AREA SB_KEY, BLOCKS * 8
AREA SB_SWAP, BLOCKS * 8
AREA WILD_BOXES, BSTRIDE * 4
SHARED_END 0
SHARED 1
AREA SB_BLOCKS, BSTRIDE * 4
AREA SB_ORIG, BLOCKS * 4 + 128
AREA RAW_GROUPS, BSTRIDE * 4
AREA BAND_LIST, BSTRIDE * 7
AREA BAND_FIRST, 320
AREA CROWD_EV, NODES * 8
SHARED_END 1
SWEEP_ENDS equ SCRATCH + 1024
CROWD_TALLY equ SCRATCH + 1024
SHARED 2
AREA EV_T, NODES * 16
AREA EV_NEXT, NODES * 8
AREA EV_SIGN, NODES * 8
SHARED_END 2
SHARED 3
AREA NODE_X, NODES * 4
AREA NODE_Y, NODES * 4
AREA NODE_OUT, NODES * 4
AREA SEQ_EV, NODES * 8
AREA SEQ_EDGE, NODES * 8
SHARED_END 3
SHARED 4
AREA CH_START, NODES * 8
AREA CH_COUNT, NODES * 8
AREA CH_N0, NODES * 8
SHARED_END 4
SHARED 5
AREA CH_N1, NODES * 8
AREA CH_LO, NODES * 8
AREA CH_HI, NODES * 8
AREA MEET_A, NODES * 4 + 4096
AREA MEET_B, NODES * 4 + 4096
SHARED_END 5
PAIR_I equ IV_A
PAIR_J equ IW_A
EDGE_I equ LINE_COUNT
EDGE_J equ LINE_SOLID
MEET_I equ LINE_SPARSE
MEET_J equ LINE_FIRST
LOOPS equ CH_N0

SHARED 0
AREA SRC_BLOCKS, BSTRIDE * 7
SHARED_END 0
SHARED 1
AREA SRC_GROUPS, BSTRIDE * 4
SHARED_END 1
%define NEAR_MAX 65536
CORE_GROUPS equ RAW_GROUPS
NEAR_X equ RAW_CN
NEAR_Y equ A_CN
NEAR_FX equ RAW_CS
NEAR_FY equ SB_KEY
NEAR_FL equ OPEN_Y
NEAR_ID equ SO_B
REACH_X0 equ EV_NEXT
REACH_X1 equ EV_SIGN
REACH_Y0 equ SEQ_EDGE
REACH_Y1 equ CH_N0
REACH_ID equ LINE_FIRST
CORE_REACH_X0 equ IV_A
CORE_REACH_X1 equ IW_A
CORE_REACH_Y0 equ LINE_COUNT
CORE_REACH_Y1 equ LINE_SOLID
CORE_REACH_ID equ LINE_SPARSE
SHARED 2
AREA MD_X, POINTS * 4
SHARED_END 2
SHARED 3
AREA MD_Y, POINTS * 4
SHARED_END 3
SHARED 4
AREA MD_W, POINTS * 4
SHARED_END 4
SHARED 5
AREA MGRID_HEAD, 16384
AREA MGRID_BUCKETS, POINTS * 16 + 4100 * BUCKET_BYTES
%assign tc_buckets tc_next

SHARED 0
AREA SP_A, SLOTS * 4
AREA SO_A, SLOTS * 4
SHARED_END 0
SHARED 1
AREA SP_B, SLOTS * 4
AREA SO_B, SLOTS * 4
SHARED_END 1
SHARED 2
AREA SP_J, SLOTS * 4
AREA SO_J, SLOTS * 4
SHARED_END 2
SHARED 3
AREA SP_IA, SLOTS * 4
AREA SO_IA, SLOTS * 4
SHARED_END 3
SHARED 4
AREA SP_IB, SLOTS * 4
AREA SO_IB, SLOTS * 4
SHARED_END 4
SHARED 5
AREA SP_KIND, SLOTS * 4
AREA SO_KIND, SLOTS * 4
SHARED_END 5

SHARED 0
AREA UMC, POINTS * 8
SHARED_END 0
SHARED 1
AREA UMX, POINTS * 4
SHARED_END 1
SHARED 2
AREA UMY, POINTS * 4
SHARED_END 2
SHARED 3
AREA UME, POINTS * 4
SHARED_END 3
SHARED 5
AREA STEP_X, POINTS * 4
AREA STEP_Y, POINTS * 4
SHARED_END 5
SHARED 4
AREA NN_X0, PATHS * 4
AREA NN_TALLY, 2048
SHARED_END 4

NN_Y0 equ EV_NEXT
NN_X1 equ EV_SIGN
NN_Y1 equ SEQ_EDGE
NN_ID equ CH_N0
NN_BOX equ UX
NN_KEY equ UY
NN_AT equ LEN
NS_X0 equ FX
NS_Y0 equ FY
NS_X1 equ FL
NS_Y1 equ DROP_LO
NS_ID equ DROP_HI
NN_ORDER equ RAW_CS
NN_SWAP equ RAW_CN

SHARED 0
AREA NEED_LIST, LINES * 4
SHARED_END 0

%assign tc_next tc_buckets

%assign PERSIST_OFF (tc_next + (1 << 21) - 1) & ~((1 << 21) - 1)
%define PERSIST_BYTES (1 << 32)
%define THREAD_BYTES (PERSIST_OFF + PERSIST_BYTES)

struc TC
.save resq 24
.layer resd 1
.tid resd 1
.npoint resd 1
.npath resd 1
.dir resd 1
.pass resd 1
.nlines resd 1
.nsparse resd 1
.src resq 1
.dst resq 1
.core resq 1
.persist resq 1
.persist_end resq 1
.overflow resq 1
.buffer resd 1
.unused resd 1
.setA resb SET_size
.setE resb SET_size
.setN0 resb SET_size
.setN1 resb SET_size
.setRaw resb SET_size
.setB resb SET_size
.bbox_lo resd 4
.bbox_hi resd 4
.volume resq 1
.bad resd 1
.touch resd 1
.eps resq 1
.eps2 resq 1
.min_area resq 1
.offset resq 1
.seed resd 1
.tries resd 1
.jitter resd 4
.track resd 1
.lazy resd 1
.dropped resd 1
.nblocks resd 1
.nblocks_core resd 1
.nloops resd 1
.nreach resd 1
.ncore_reach resd 1
.reach_end resd 1
.reach_margin resd 1
.reach_box resd 4
.sweep_low resd 1
.sweep_shift resd 1
.wild resd 1
.nev resd 1
.nchain resd 1
.errors resd 1
.contour resd 1
.nseq resd 1
.lo resd 1
.hi resd 1
.nopen resd 1
.nopenpt resd 1
.jbase resd 1
.ncross resd 1
.nsolid resd 1
.nmed resd 1
.med_start resd 1
.med_role resd 1
.md_hit resd 1
.md_dup resd 1
.md_clear resd 1
.grow resq 1
.md_min resq 1
.md_max resq 1
.md_deduct resq 1
.md_rmax resq 1
.md_tie resq 1
.md_since resq 1
.band_lo resq 1
.band_hi resq 1
.md_lastx resq 1
.md_lasty resq 1
.px resq 1
.py resq 1
.nx resq 1
.ny resq 1
.cx resq 1
.cy resq 1
.r resq 1
.span resq 1
.contact resd 1
.sm_contact resd 1
.sm_count resd 1
.sm_k resd 1
.sm_left resd 1
.sm_state resd 1
.sm_steps resd 1
.sm_try resd 1
.sm_node resd 1
.probing resd 1
.probe_in resd 1
.probe_run resd 1
.sm_lo resq 1
.sm_step resq 1
.sm_span resq 1
.nnear resd 1
.near_full resd 1
.streak resd 1
.raw_groups resd 1
.banded resd 1
.band_low resd 1
.band_high resd 1
.band_shift resd 1
.src_groups resd 1
.core_groups resd 1
.swept resd 1
.sm_t resq 1
.sm_in resq 1
.sm_out resq 1
.sm_mid resq 1
.sm_from resq 4
.sm_slope resq 4
.sm_best resq 4
.sm_last resq 4
.posx resd 1
.posy resd 1
.last_role resd 1
.last_width resd 1
.nn_n resd 1
.nn_first resd 1
.nn_blocks resd 1
.nn_spot resd 1
.speed_scale resq 1
.filament resq 1
.seconds resq 1
.layer_z resd 1
.first_xy resq 1
.flow resq 1
.loss resq 1
.direction resd 1
.pitch resq 1
.brims resd 1
.full_z resd 1
.light resd 1
.height resd 1
.map resq 1
.wave_axis resd 1
.rows resd 1
.turned resd 1
.waves resd 1
.wave_first resd 1
.wave_shift resd 2
.wave_pitch resd 1
.wave_s resq 1
.wave_c resq 1
.wave_even resq 1
.wave_odd resq 1
.rib_pitch resd 1
.rib_row resd 1
.rib_kind resd 1
.grounded resd 1
.mgrid_on resd 1
.needs resd 1
.loose resd 1
.block resd 1
.plain resd 1
.kept resq 1
.out_limit resq 1
.ranked resd 1
.nbucket resd 1
.normalizing resd 1
.axes resd 1
.scoring resd 1
.owner resd 1
.anchor resd 1
.far_top resq 1
.near_top resq 1
.next_top resq 1
.small resd 1
.kind resd 1
.solid_dir resd 1
.parent resq 1
.allocation resq 1
.band resd 1
.band_from resd 1
.band_to resd 1
.lead resd 1
.live_from resd 1
.live_to resd 1
.zone_from resd 1
.zone_to resd 1
.column resd 1
.rib_line resd 1
.row_from resd 1
.row_to resd 1
.rib_flip resd 1
.rooms resq 1
.zone_low resq 1
.zone_high resq 1
.posts resq 1
.posts_one resq 1
.posts_two resq 1
.beside resq 1
.below resq 1
.rib_room resq 1
.rib_out resq 1
.idle_step resd 1
.idle_free resd 1
.idle_all resd 1
.idle_on resd 1
.idle resd 1
.strayed resd 1
endstruc
%if TC_size > 4096
%error thread header too large
%endif

%macro FAIL 1+
%ifdef AVX2
    section .rodata align=64
%%message: db %1, 10, 0
    section .text
    lea rsi, [%%message]
    jmp die
%else
    call die
    db %1, 10, 0
%endif
%endmacro

%ifdef AVX2
%define FP_TEMP xmm14
%define RADIUS xmm14
%define CONTACT_COS xmm15
%define FP_SRC xmm15
%define ZERO64 vpxor xmm0, xmm0, xmm0
%macro CLEAR64 1
    vmovdqa [%1], ymm0
    vmovdqa [%1 + 32], ymm0
%endmacro
%else
%define FP_TEMP xmm30
%define RADIUS xmm20
%define CONTACT_COS xmm22
%define FP_SRC xmm31
%define ZERO64 vpxord zmm0, zmm0, zmm0
%macro CLEAR64 1
    vmovdqa64 [%1], zmm0
%endmacro
%macro HMINSD 2
    vextracti64x4 y%2, z%1, 1
    vpminsd y%2, y%2, y%1
    vextracti128 x%1, y%2, 1
    vpminsd x%1, x%1, x%2
    vpshufd x%2, x%1, 0x4E
    vpminsd x%1, x%1, x%2
    vpshufd x%2, x%1, 0xB1
    vpminsd x%1, x%1, x%2
%endmacro
%macro HMAXSD 2
    vextracti64x4 y%2, z%1, 1
    vpmaxsd y%2, y%2, y%1
    vextracti128 x%1, y%2, 1
    vpmaxsd x%1, x%1, x%2
    vpshufd x%2, x%1, 0x4E
    vpmaxsd x%1, x%1, x%2
    vpshufd x%2, x%1, 0xB1
    vpmaxsd x%1, x%1, x%2
%endmacro
%endif

%assign lane_i 0
%rep 16
%ifdef AVX2
%define W%[lane_i] ymm%[lane_i]
%else
%define W%[lane_i] zmm%[lane_i]
%endif
%assign lane_i lane_i + 1
%endrep
%ifdef AVX2
%define WIDE 32
%define WMOVU vmovdqu
%define WMOVA vmovdqa
%define WOR vpor
%define WAND vpand
%define WXOR vpxor
%define WANDN vpandn
%macro WIDEN_BITS 3
    WMOVU W0, [%2]
    WMOVU W1, [%2 - 8]
    WMOVU W2, [%2 + 8]
    WMOVA %1, W0
%assign distance 1
%rep %3
    vpsllq W3, W0, distance
    vpsrlq W4, W1, 64 - distance
    vpor %1, %1, W3
    vpor %1, %1, W4
    vpsrlq W3, W0, distance
    vpsllq W4, W2, 64 - distance
    vpor %1, %1, W3
    vpor %1, %1, W4
%assign distance distance + 1
%endrep
%endmacro
%else
%define WIDE 64
%define WMOVU vmovdqu64
%define WMOVA vmovdqa64
%define WOR vporq
%define WAND vpandq
%define WXOR vpxorq
%define WANDN vpandnq
%macro WIDEN_BITS 3
    WMOVU W0, [%2]
    WMOVU W1, [%2 - 8]
    WMOVU W2, [%2 + 8]
    WMOVA %1, W0
%assign distance 1
%rep %3
    vpshldq W3, W0, W1, distance
    vpshrdq W4, W0, W2, distance
    vpternlogq %1, W3, W4, 0xFE
%assign distance distance + 1
%endrep
%endmacro
%endif

%macro SPLATD 2
    vmovd x%1, %2
    vpbroadcastd y%1, x%1
%endmacro

%ifdef AVX2
%define GROUP_LANES 8
%define GROUP_SHIFT 3
%macro BOX_LANES 4
    vmovdqu ymm0, [%1]
    vmovdqu ymm1, [%3]
    vmovdqa ymm2, [T + SCRATCH]
    vmovdqa ymm3, [T + SCRATCH + 32]
    vpcmpgtd ymm0, ymm0, [T + SCRATCH + 64]
    vpcmpgtd ymm1, ymm1, [T + SCRATCH + 96]
    vpcmpgtd ymm2, ymm2, [%2]
    vpcmpgtd ymm3, ymm3, [%4]
    vpor ymm0, ymm0, ymm1
    vpor ymm2, ymm2, ymm3
    vpor ymm0, ymm0, ymm2
    vmovmskps eax, ymm0
    xor eax, 255
%endmacro
%else
%define GROUP_LANES 16
%define GROUP_SHIFT 4
%macro BOX_LANES 4
    vmovdqu32 zmm0, [%1]
    vmovdqu32 zmm1, [%2]
    vmovdqu32 zmm2, [%3]
    vmovdqu32 zmm3, [%4]
    vpcmpd k1, zmm0, [T + SCRATCH + 164]{1to16}, LE
    vpcmpd k1{k1}, zmm1, [T + SCRATCH + 160]{1to16}, GE
    vpcmpd k1{k1}, zmm2, [T + SCRATCH + 172]{1to16}, LE
    vpcmpd k1{k1}, zmm3, [T + SCRATCH + 168]{1to16}, GE
    kmovw eax, k1
    test eax, eax
%endmacro
%endif

%macro GROUP_BOX 2
    BOX_LANES %1 + %2 * 4 + B_X0, %1 + %2 * 4 + B_X1, %1 + %2 * 4 + B_Y0, %1 + %2 * 4 + B_Y1
%endmacro

%macro PAD_POINTS 0
    mov eax, [T + TC.npoint]
    vpbroadcastd W0, [T + PV_X + rax * 4 - 4]
    vpbroadcastd W1, [T + PV_Y + rax * 4 - 4]
    WMOVU [T + PV_X + rax * 4], W0
    WMOVU [T + PV_Y + rax * 4], W1
%endmacro
%macro STRAYS 2
    vpbroadcastd W2, [stray_w]
    vpbroadcastd W3, [stray_h]
%ifdef AVX2
    vpmaxud ymm%1, ymm%1, ymm2
    vpmaxud ymm%2, ymm%2, ymm3
    vpcmpeqd ymm%1, ymm%1, ymm2
    vpcmpeqd ymm%2, ymm%2, ymm3
    vpand ymm%1, ymm%1, ymm%2
    vpmovmskb eax, ymm%1
    inc eax
%else
    vpcmpud k1, zmm%1, zmm2, GT
    vpcmpud k2, zmm%2, zmm3, GT
    kortestw k1, k2
%endif
%endmacro

%define REACH_EDGES 16

%macro GATHER_REACH 4
    xor edx, edx
    xor edi, edi
%%groups:
    GROUP_BOX T + %1, rdx
    jz %%next
    mov ecx, eax
%%group:
    tzcnt esi, ecx
    blsr ecx, ecx
    add esi, edx
    shl esi, GROUP_SHIFT
    GROUP_BOX rbx, rsi
%ifdef AVX2
    vpmovzxbd ymm4, [r8 + rax * 8]
    SPLATD mm5, esi
    vpaddd ymm5, ymm5, ymm4
    vpermd ymm0, ymm4, [rbx + rsi * 4 + B_X0]
    vpermd ymm1, ymm4, [rbx + rsi * 4 + B_X1]
    vpermd ymm2, ymm4, [rbx + rsi * 4 + B_Y0]
    vpermd ymm3, ymm4, [rbx + rsi * 4 + B_Y1]
%else
    vpbroadcastd zmm5, esi
    vpaddd zmm5, zmm5, zmm31
    vpcompressd zmm0{k1}{z}, zmm0
    vpcompressd zmm1{k1}{z}, zmm1
    vpcompressd zmm2{k1}{z}, zmm2
    vpcompressd zmm3{k1}{z}, zmm3
    vpcompressd zmm5{k1}{z}, zmm5
%endif
    WMOVU [T + %3_X0 + rdi * 4], W0
    WMOVU [T + %3_X1 + rdi * 4], W1
    WMOVU [T + %3_Y0 + rdi * 4], W2
    WMOVU [T + %3_Y1 + rdi * 4], W3
    WMOVU [T + %3_ID + rdi * 4], W5
    popcnt eax, eax
    add edi, eax
    test ecx, ecx
    jnz %%group
%%next:
    add edx, GROUP_LANES
    cmp edx, [T + TC.%2]
    jb %%groups
    mov [T + TC.%4], edi
    vpbroadcastd W0, [int_max]
    WMOVU [T + %3_X0 + rdi * 4], W0
%endmacro

%macro WALK_REACH 3
    push rbp
    xor ebp, ebp
%%blocks:
    BOX_LANES T + %1_X0 + rbp * 4, T + %1_X1 + rbp * 4, T + %1_Y0 + rbp * 4, T + %1_Y1 + rbp * 4
    jz %%next
    mov ecx, eax
%%block:
    tzcnt edx, ecx
    blsr ecx, ecx
    add edx, ebp
    mov edx, [T + %1_ID + rdx * 4]
    %3
    test ecx, ecx
    jnz %%block
%%next:
    add ebp, GROUP_LANES
    cmp ebp, [T + TC.%2]
    jb %%blocks
    pop rbp
%endmacro

%macro COPY_WORDS 0
%%copy:
%ifdef AVX2
    vmovdqu ymm0, [rsi]
    vmovdqu ymm1, [rsi + 32]
    vmovdqu [rdi], ymm0
    vmovdqu [rdi + 32], ymm1
%else
    vmovdqu32 zmm0, [rsi]
    vmovdqu32 [rdi], zmm0
%endif
    add rsi, 64
    add rdi, 64
    sub ecx, 16
    ja %%copy
%endmacro

%macro LOADPT 4
    vmovd %1, [%2 + %4 * 4]
    vpinsrd %1, %1, [%3 + %4 * 4], 1
    vcvtdq2pd %1, %1
%endmacro

%macro TRACE 1
%ifdef STATS
    push rax
    push rcx
    push rdx
    rdtsc
    shl rdx, 32
    or rdx, rax
    mov ecx, 1
    lock xadd [trace_count], ecx
    shl ecx, 4
    lea rax, [trace]
    mov [rax + rcx], rdx
    mov edx, [T + TC.tid]
    mov [rax + rcx + 8], dx
    mov word [rax + rcx + 10], %1
    mov edx, [T + TC.layer]
    mov [rax + rcx + 12], edx
    pop rdx
    pop rcx
    pop rax
%endif
%endmacro
%macro MARK_MAIN 1
%ifdef STATS
    cmp dword [T + TC.tid], 0
    jne %%skip
    MARK %1
%%skip:
%endif
%endmacro
%macro MARK 1
%ifdef STATS
    push rax
    push rdx
    rdtsc
    shl rdx, 32
    or rax, rdx
    mov [marks + %1 * 8], rax
    pop rdx
    pop rax
%endif
%endmacro
