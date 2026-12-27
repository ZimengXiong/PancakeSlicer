# PancakeASM

`panasm` is a planar FDM slicer written in x86-64 assembly. It reads binary STL
and writes G-code for walls, thin gaps, solid layers and rectilinear infill.

Build with NASM and GNU ld on Linux x86-64. The CPU needs AVX-512 F, DQ, BW,
VL, IFMA, VBMI and VBMI2, plus AVX2 and BMI1/2.

```sh
./build.sh && ./panasm input.stl output.gcode
```

The single PLA profile uses a 0.4 mm nozzle and 1.75 mm filament. Defaults are
0.2 mm layers, two walls, 15% infill, four top and bottom layers and a 350 mm
square bed. Run `./panasm` without arguments to see the options.

There are no supports or bridge detection. The start and end G-code is generic.
Check it against your printer before printing.
