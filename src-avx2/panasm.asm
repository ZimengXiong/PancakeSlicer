%define AVX2 1

%macro SPLATD 2
    vmovd x%1, %2
    vpbroadcastd y%1, x%1
%endmacro

%macro REDUCE_D 3
    vextracti128 x%2, y%1, 1
    %3 x%1, x%1, x%2
    vpshufd x%2, x%1, 0x4E
    %3 x%1, x%1, x%2
    vpshufd x%2, x%1, 0xB1
    %3 x%1, x%1, x%2
%endmacro

%macro OVERLAP 7
    vmovdqu ymm0, [%2 + B_X0]
    vmovdqu ymm1, [%2 + B_Y0]
    vpcmpgtd ymm0, ymm0, %5
    vpcmpgtd ymm1, ymm1, %6
    vpcmpgtd ymm2, %3, [%2 + B_X1]
    vpcmpgtd ymm3, %4, [%2 + B_Y1]
    vpor ymm0, ymm0, ymm1
    vpor ymm2, ymm2, ymm3
    vpor ymm0, ymm0, ymm2
    vmovmskps %1, ymm0
    xor %1, 255
    and %1, %7
%endmacro

%include "src/panasm.asm"
