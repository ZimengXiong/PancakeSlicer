align 32
div_10000: times 4 dq 0xD1B71759
mul_10000: times 8 dd 10000
div_100: times 16 dw 5243
mul_100: times 16 dw 100
div_10: times 16 dw 6554
mul_10: times 16 dw 10
zeros: times 32 db '0'
pairs:
%rep 2
    db 0, -1, 1, -1, 2, -1, 3, -1, 8, -1, 9, -1, 10, -1, 11, -1
%endrep
decimal_order:
    db 2, 3, 4, -1, 5, 6, 7, -1, 10, 11, 12, -1, 13, 14, 15, -1
    db 1, 2, -1, 3, 4, 5, 6, 7
    times 8 db -1
decimal_points:
    dd '.' << 24, 0, '.' << 24, 0, '.' << 16, 0, 0, 0
