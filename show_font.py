# -*- coding: utf-8 -*-
# Visualize Chinese character dot matrix from oledfont.h

# yi (one) index 7
hz_yi_upper = [0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00]
hz_yi_lower = [0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00]

# xing (star) index 5
hz_xing_upper = [0x00, 0x00, 0x00, 0xBE, 0x2A, 0x2A, 0x2A, 0xEA, 0x2A, 0x2A, 0x2A, 0x3E, 0x00, 0x00, 0x00, 0x00]
hz_xing_lower = [0x00, 0x44, 0x42, 0x49, 0x49, 0x49, 0x49, 0x7F, 0x49, 0x49, 0x49, 0x49, 0x41, 0x40, 0x00, 0x00]

# qi (period) index 6
hz_qi_upper = [0x00, 0x04, 0xFF, 0x24, 0x24, 0x24, 0xFF, 0x04, 0x00, 0xFE, 0x22, 0x22, 0x22, 0xFE, 0x00, 0x00]
hz_qi_lower = [0x88, 0x48, 0x2F, 0x09, 0x09, 0x19, 0xAF, 0x48, 0x30, 0x0F, 0x02, 0x42, 0x82, 0x7F, 0x00, 0x00]

# wu (fog) index 45
hz_fog_upper = [0x10, 0x0C, 0x05, 0x55, 0x55, 0xD5, 0x05, 0x7F, 0x05, 0x55, 0x55, 0x55, 0x05, 0x14, 0x0C, 0x00]
hz_fog_lower = [0x10, 0x10, 0x10, 0x8A, 0xA9, 0x6B, 0x35, 0x25, 0x25, 0xAB, 0xE9, 0x08, 0x10, 0x10, 0x10, 0x00]

def render_flipped(name, upper, lower):
    """180 degree rotated: bottom row first, right column first, lower half first"""
    print(f'\n=== {name} (rotated 180) ===')
    print('+' + '-' * 32 + '+')
    # Lower half reversed (rows within page reversed, page order reversed)
    for row in range(7, -1, -1):
        line = '|'
        for col in range(15, -1, -1):
            bit = (lower[col] >> row) & 1
            line += '**' if bit else '  '
        line += '|'
        print(line)
    # Upper half reversed
    for row in range(7, -1, -1):
        line = '|'
        for col in range(15, -1, -1):
            bit = (upper[col] >> row) & 1
            line += '**' if bit else '  '
        line += '|'
        print(line)
    print('+' + '-' * 32 + '+')

def render_normal(name, upper, lower):
    """Normal orientation: top row first, left column first, upper half first"""
    print(f'\n=== {name} (normal) ===')
    print('+' + '-' * 32 + '+')
    for row in range(8):
        line = '|'
        for col in range(16):
            bit = (upper[col] >> row) & 1
            line += '**' if bit else '  '
        line += '|'
        print(line)
    for row in range(8):
        line = '|'
        for col in range(16):
            bit = (lower[col] >> row) & 1
            line += '**' if bit else '  '
        line += '|'
        print(line)
    print('+' + '-' * 32 + '+')

print('=' * 60)
print('blank=lit, **=dark')
print('NORMAL = raw data as stored')
print('ROTATED 180 = what OLED hardware (0xa1+0xc8) shows')
print('=' * 60)

print('\n--- NORMAL version ---')
render_normal('yi (one)', hz_yi_upper, hz_yi_lower)
render_normal('xing (star)', hz_xing_upper, hz_xing_lower)
render_normal('qi (period)', hz_qi_upper, hz_qi_lower)
render_normal('wu (fog)', hz_fog_upper, hz_fog_lower)

print('\n--- ROTATED 180 version (what you see on OLED) ---')
render_flipped('yi (one)', hz_yi_upper, hz_yi_lower)
render_flipped('xing (star)', hz_xing_upper, hz_xing_lower)
render_flipped('qi (period)', hz_qi_upper, hz_qi_lower)
render_flipped('wu (fog)', hz_fog_upper, hz_fog_lower)