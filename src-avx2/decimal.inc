align 64
lut_int:
%assign _n 0
%rep 1000
%if _n < 10
    db '0' + _n, 0, 0, 0
    dd 1
%elif _n < 100
    db '0' + (_n / 10), '0' + (_n % 10), 0, 0
    dd 2
%else
    db '0' + (_n / 100), '0' + ((_n / 10) % 10), '0' + (_n % 10), 0
    dd 3
%endif
%assign _n _n + 1
%endrep
align 64
lut_dot:
%assign _n 0
%rep 1000
    db '.', '0' + (_n / 100), '0' + ((_n / 10) % 10), '0' + (_n % 10)
%assign _n _n + 1
%endrep
align 64
lut_dot2:
%assign _n 0
%rep 100
    db '.', '0' + (_n / 10), '0' + (_n % 10), 0
%assign _n _n + 1
%endrep
