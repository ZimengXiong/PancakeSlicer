%define AVX2 1

%macro REDUCE_D 3
    vextracti128 x%2, y%1, 1
    %3 x%1, x%1, x%2
    vpshufd x%2, x%1, 0x4E
    %3 x%1, x%1, x%2
    vpshufd x%2, x%1, 0xB1
    %3 x%1, x%1, x%2
%endmacro

%include "src/panasm.asm"
