#include "hw.h"

/* Cartridge header for Dragon 32 autostart at 0xC000 */
asm void cartridge_header(void) {
    asm {
        EXTERN _main        // Declare _main as external symbol for linke
        ENDSECTION
        SECTION cart_hdr
        FCC "DK"            // Magic bytes for autostart
        ORCC #$50           // Disable IRQ and FIRQ (stops 50Hz BASIC IRQ & cursor)
        LDS #$0400          // Set stack pointer below text screen
        JMP _main           // Jump to main program
        ENDSECTION
        SECTION code
    }
}

void clear_screen(void) {
    unsigned char *screen = (unsigned char *)0x0400;
    for (unsigned int i = 0; i < 512; i++) {
        *screen++ = 0x60;
    }
}

void print_at(unsigned char x, unsigned char y, const char *str, unsigned char invert) {
    unsigned int offset = ((unsigned int)y << 5) + (unsigned int)x;
    unsigned char *screen = (unsigned char *)0x0400 + offset;
    while (*str) {
        unsigned char c = *str++;
        if (c >= 'a' && c <= 'z') {
            c -= 32;
        }
        if (c >= 0x20 && c <= 0x5F) {
            if (invert) {
                *screen++ = c & 0x3F;
            } else {
                *screen++ = c | 0x40;
            }
        }
    }
}

void print_hex16(unsigned char x, unsigned char y, unsigned int val) {
    const char *hex = "0123456789ABCDEF";
    unsigned int offset = ((unsigned int)y << 5) + (unsigned int)x;
    unsigned char *screen = (unsigned char *)0x0400 + offset;
    *screen++ = hex[(val >> 12) & 0x0F] | 0x40;
    *screen++ = hex[(val >> 8) & 0x0F] | 0x40;
    *screen++ = hex[(val >> 4) & 0x0F] | 0x40;
    *screen++ = hex[val & 0x0F] | 0x40;
}

unsigned char read_key_matrix(unsigned char col, unsigned char row) {
    unsigned char col_mask = 1;
    for (unsigned char c = 0; c < col; c++) {
        col_mask = col_mask << 1;
    }

    unsigned char row_mask = 1;
    for (unsigned char r = 0; r < row; r++) {
        row_mask = row_mask << 1;
    }

    unsigned char *pia_col = (unsigned char *)0xFF02;
    unsigned char *pia_row = (unsigned char *)0xFF00;
    
    *pia_col = ~col_mask;
    unsigned char rows = *pia_row;
    *pia_col = 0xFF;
    
    return ((rows & row_mask) == 0) ? 1 : 0;
}

void wait_any_key(void) {
    delay(15000);
    while (1) {
        for (unsigned char c = 0; c < 8; c++) {
            for (unsigned char r = 0; r < 7; r++) {
                if (read_key_matrix(c, r)) {
                    delay(10000);
                    return;
                }
            }
        }
    }
}

void delay(unsigned int count) {
    for (unsigned int i = 0; i < count; i++) {
        asm { NOP }
    }
}
