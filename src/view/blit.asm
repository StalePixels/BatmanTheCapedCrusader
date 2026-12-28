; The loops that run for each pixel. All change AF, BC, DE and HL.

SECTION BANK_23

PUBLIC _b_src, _b_dst, _b_n, _tile_copy, _lut_row, _send_tile

_b_src: defw 0
_b_dst: defw 0
_b_n:   defb 0

; for (y = 8; y; --y, dst += 248) for (x = 8; x; --x) *dst++ = *src++;
_tile_copy:
    ld hl, (_b_src)
    ld de, (_b_dst)
    ld a, 8
copy_row:
    ld bc, 8
REPT 8
    ldi
ENDR
    add de, 248
    dec a
    jr nz, copy_row
    ret

; for (n = b_n; n; --n, ++dst) *dst = src[*dst]; the table starts at a multiple of 256
_lut_row:
    ld de, (_b_src)
    ld hl, (_b_dst)
    ld a, (_b_n)
    ld b, a
lut_dot:
    ld e, (hl)
    ld a, (de)
    ld (hl), a
    inc hl
    djnz lut_dot
    ret

; for (n = 256; n; --n) port 0x5B = *src++;
_send_tile:
    ld hl, (_b_src)
    ld a, 16
    ld bc, 0x005B
send_16:
REPT 16
    outinb
ENDR
    dec a
    jr nz, send_16
    ret
