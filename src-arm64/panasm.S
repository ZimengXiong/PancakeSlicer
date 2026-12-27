.include "src-arm64/defs.inc"
.include "src-arm64/data.inc"

.macro invoke target
    str x30, [sp, #-16]!
    bl \target
    ldr x30, [sp], #16
.endm

.macro load_bases
    movz x26, #0x4080
    movk x26, #0x1020, lsl #16
    movk x26, #0x0408, lsl #32
    movk x26, #0x0102, lsl #48
    adrp x24, Lconstants@PAGE
    add x24, x24, Lconstants@PAGEOFF
    adrp x25, Lstate@PAGE
    add x25, x25, Lstate@PAGEOFF
.endm

.macro address dst, base, offset
    add \dst, \base, #((\offset) >> 12), lsl #12
    add \dst, \dst, #((\offset) & 4095)
.endm

.macro area dst, offset
    movz \dst, #((\offset) & 65535)
    movk \dst, #((\offset) >> 16), lsl #16
    add \dst, x28, \dst
.endm

.macro area_add dst, base, offset
    movz x17, #((\offset) & 65535)
    movk x17, #((\offset) >> 16), lsl #16
    add \dst, \base, x17
.endm

.macro cswap a, b, t
    cmp \a, \b
    csel \t, \a, \b, ls
    csel \b, \b, \a, ls
    mov \a, \t
.endm

.text
.globl _main
.include "src-arm64/main.inc"
.include "src-arm64/args.inc"
.include "src-arm64/mesh.inc"
.include "src-arm64/chain.inc"
.include "src-arm64/geom.inc"
.include "src-arm64/resolve.inc"
.include "src-arm64/medial.inc"
.include "src-arm64/hatch.inc"
.include "src-arm64/fill.inc"
.include "src-arm64/layers.inc"
.include "src-arm64/gyroid.inc"
.include "src-arm64/bridge.inc"
.include "src-arm64/support.inc"
.include "src-arm64/adhesion.inc"
.include "src-arm64/seam.inc"
.include "src-arm64/emit.inc"
.include "src-arm64/output.inc"
