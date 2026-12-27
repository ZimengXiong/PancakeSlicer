# PancakeASM

`panasm` is a planar FDM slicer written in assembly. It reads binary STL
and writes G-code for walls, thin gaps, solid layers, bridges, supports,
brim/skirt, aligned seams and rectilinear, grid or gyroid infill.

On Apple Silicon (macOS 13+), use the Xcode Command Line Tools to run
`./build.sh`, then `./panasm-arm64 input.stl output.gcode`.

On Linux x86-64, NASM and GNU ld build `panasm-avx2` (AVX2, FMA, POPCNT, BMI1/2)
and `panasm` (also needs AVX-512 F, DQ, BW, VL, IFMA, VBMI and VBMI2).

```sh
./build.sh && ./panasm input.stl output.gcode
```

The default PLA profile uses a 0.4 mm nozzle and 1.75 mm filament with 0.2 mm
layers, two walls, 15% rectilinear infill, four top and bottom layers and a
350 mm square bed. Run `./panasm` without arguments to see all CLI options.

Start and end G-code is generic. Check it against your printer before printing.
