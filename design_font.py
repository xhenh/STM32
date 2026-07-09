# -*- coding: utf-8 -*-
# Design "shen" and "zhen" characters for OLED

def pixel(upper, lower, row, col):
    if row < 8:
        upper[col] &= ~(1 << row)
    else:
        lower[col] &= ~(1 << (row - 8))

def render_grid(name, upper, lower):
    """stable format: #=lit(bright) .=dark, fixed 1 char per pixel"""
    print(f'\n=== {name} ===')
    print('   ' + '-' * 16)
    for row in range(8):
        line = f'{row:2d} |'
        for col in range(16):
            bit = (upper[col] >> row) & 1
            line += '.' if bit == 0 else '#'
        line += '|'
        print(line)
    for row in range(8):
        line = f'{row+8:2d} |'
        for col in range(16):
            bit = (lower[col] >> row) & 1
            line += '.' if bit == 0 else '#'
        line += '|'
        print(line)
    print('   ' + '-' * 16)

def to_hex(upper, lower, name):
    print(f'\n--- {name} hex data ---')
    print('{', ', '.join(f'0x{b:02X}' for b in upper), ',')
    print(' ', ', '.join(f'0x{b:02X}' for b in lower), '}')

# ===== "shen" =====
su = [0xFF] * 16
sl = [0xFF] * 16

# water radical (3 dots)
pixel(su, sl, 1, 1)
pixel(su, sl, 4, 1)
pixel(su, sl, 7, 0)
pixel(su, sl, 7, 1)

# net radical (top right)
for col in range(4, 14):
    pixel(su, sl, 1, col)
    pixel(su, sl, 4, col)
for row in range(1, 5):
    pixel(su, sl, row, 4)
    pixel(su, sl, row, 9)
    pixel(su, sl, row, 13)

# tree radical (bottom right)
for row in range(5, 15):
    pixel(su, sl, row, 9)
for col in range(5, 14):
    pixel(su, sl, 9, col)
pixel(su, sl, 10, 7)
pixel(su, sl, 11, 6)
pixel(su, sl, 12, 5)
pixel(su, sl, 10, 11)
pixel(su, sl, 11, 12)
pixel(su, sl, 12, 13)

# ===== "zhen" =====
zu = [0xFF] * 16
zl = [0xFF] * 16

# earth radical
for col in range(1, 5):
    pixel(zu, zl, 2, col)
for row in range(2, 7):
    pixel(zu, zl, row, 2)
for col in range(0, 6):
    pixel(zu, zl, 6, col)

# river radical (3 vertical strokes)
for row in range(2, 13):
    pixel(zu, zl, row, 7)
for row in range(4, 11):
    pixel(zu, zl, row, 9)
for row in range(1, 14):
    pixel(zu, zl, row, 11)

print('=' * 60)
print('# = lit (bright pixel)')
print('. = dark (unlit pixel)')
print('=' * 60)

render_grid('shen', su, sl)
to_hex(su, sl, 'shen')

render_grid('zhen', zu, zl)
to_hex(zu, zl, 'zhen')

# Reference: existing wu (fog) 
print('\n=== Reference: existing wu ===')
wu_u = [0x10, 0x0C, 0x05, 0x55, 0x55, 0xD5, 0x05, 0x7F, 0x05, 0x55, 0x55, 0x55, 0x05, 0x14, 0x0C, 0x00]
wu_l = [0x10, 0x10, 0x10, 0x8A, 0xA9, 0x6B, 0x35, 0x25, 0x25, 0xAB, 0xE9, 0x08, 0x10, 0x10, 0x10, 0x00]
render_grid('wu', wu_u, wu_l)