bits 64
default rel

%define SYS_write 1
%define SYS_open 2
%define SYS_fstat 5
%define SYS_mmap 9
%define SYS_madvise 28
%define SYS_clone 56
%define SYS_writev 20
%define SYS_exit 60
%define SYS_futex 202
%define SYS_sched_getaffinity 204
%define SYS_exit_group 231

%define FUTEX_WAIT_PRIVATE 128
%define FUTEX_WAKE_PRIVATE 129
%define THREAD_FLAGS 0x50F00
%define MADV_NOHUGEPAGE 15

%define UNITS 100000
%define BIAS 40000000
%define MAX_THREADS 24
%define MAX_LAYERS 16384
%define TRI_CHUNK 2048
%define SLOTS (1 << 21)
%define BLOCKS (SLOTS / 16)
%define NODES (1 << 19)
%define PATHS (1 << 18)
%define POINTS (1 << 21)
%define LINES (1 << 16)
%define OUT_BUFFERS 64
%define OUT_BYTES (1 << 28)
%define SPIN 2000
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
.ribs resq 1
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
AREA LINE_COUNT, LINES * 4
AREA LINE_FIRST, LINES * 4
AREA LINE_SOLID, LINES * 4
AREA LINE_SPARSE, LINES * 4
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
AREA SRC_BLOCKS, BSTRIDE * 7
AREA A_X, SLOTS * 4
AREA A_Y, SLOTS * 4
AREA E_X, SLOTS * 4
AREA E_Y, SLOTS * 4
AREA N0_X, SLOTS * 4
AREA N0_Y, SLOTS * 4
AREA N1_X, SLOTS * 4
AREA N1_Y, SLOTS * 4
AREA RAW_X, SLOTS * 4
AREA RAW_Y, SLOTS * 4
AREA RAW_SRC, SLOTS * 4
AREA HEAD, SLOTS * 4
AREA FLAG, SLOTS
AREA DROP_LO, SLOTS * 4
AREA DROP_HI, SLOTS * 4
AREA UX, SLOTS * 8
AREA UY, SLOTS * 8
AREA LEN, SLOTS * 8
AREA FX, SLOTS * 4
AREA FY, SLOTS * 4
AREA FL, SLOTS * 4
AREA EV_T, NODES * 16
AREA EV_NEXT, NODES * 8
AREA EV_SIGN, NODES * 8
AREA NODE_X, NODES * 4
AREA NODE_Y, NODES * 4
AREA NODE_OUT, NODES * 4
AREA SEQ_EV, NODES * 8
AREA SEQ_EDGE, NODES * 8
AREA CH_START, NODES * 8
AREA CH_COUNT, NODES * 8
AREA CH_N0, NODES * 8
AREA CH_N1, NODES * 8
AREA CH_LO, NODES * 8
AREA CH_HI, NODES * 8
AREA TABLE, SLOTS * 8
AREA SUCC, SLOTS * 4
AREA PRED, SLOTS
AREA OPEN_X, SLOTS * 4
AREA OPEN_Y, SLOTS * 4
AREA OPEN_S, SLOTS * 4
AREA OPEN_C, SLOTS * 4
AREA LEVEL, SLOTS * 4
AREA CROSS_LINE, SLOTS * 4
AREA CROSS_KEY, SLOTS * 8
AREA CROSS_SORT, SLOTS * 8
AREA IV_A, LINES * 4
AREA IV_B, LINES * 4
AREA IW_A, LINES * 4
AREA IW_B, LINES * 4
AREA SO_A, SLOTS * 4
AREA SO_B, SLOTS * 4
AREA SO_J, SLOTS * 4
AREA SO_IA, SLOTS * 4
AREA SO_IB, SLOTS * 4
AREA SO_KIND, SLOTS * 4
AREA SP_A, SLOTS * 4
AREA SP_B, SLOTS * 4
AREA SP_J, SLOTS * 4
AREA SP_IA, SLOTS * 4
AREA SP_IB, SLOTS * 4
AREA SP_KIND, SLOTS * 4
AREA PV_X, POINTS * 4
AREA PV_Y, POINTS * 4
AREA PV_ROLE, POINTS
AREA PA_SPLIT, PATHS
AREA PV_W, POINTS * 4
AREA PA_S, PATHS * 4
AREA PA_C, PATHS * 4
AREA PA_R, PATHS * 4
AREA PA_W, PATHS * 4
AREA NN_X0, PATHS * 4
AREA NN_Y0, PATHS * 4
AREA NN_X1, PATHS * 4
AREA NN_Y1, PATHS * 4
AREA NN_ID, PATHS * 4
AREA MD_X, POINTS * 4
AREA MD_Y, POINTS * 4
AREA MD_W, POINTS * 4
AREA UMX, POINTS * 4
AREA UMY, POINTS * 4
AREA UME, POINTS * 4
AREA UMC, POINTS * 8

%assign PERSIST_OFF (tc_next + (1 << 21) - 1) & ~((1 << 21) - 1)
%define PERSIST_BYTES (1 << 32)
%define THREAD_BYTES (PERSIST_OFF + PERSIST_BYTES)

%define TC_BIAS 128
struc TC, -TC_BIAS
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
.counts resq 1
.buffer resd 1
.nseg resd 1
.seg resq 1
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
.sm_lo resq 1
.sm_step resq 1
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
.wave_hi resd 1
.wave_pitch resd 1
.wave_s resq 1
.wave_c resq 1
.turned resd 1
.rib_pitch resd 1
.rib_row resd 1
.rib_kind resd 1
.grounded resd 1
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

%macro LOADPT 4
    vmovd %1, [%2 + %4 * 4]
    vpinsrd %1, %1, [%3 + %4 * 4], 1
    vcvtdq2pd %1, %1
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
