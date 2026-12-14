#include "hw.h"

/* Cartridge header & complete hardware init for Dragon 32 autostart at 0xC000 */
asm void cartridge_header(void) {
    asm {
        EXTERN _main        // Declare _main as external symbol for linker
        ENDSECTION
        SECTION cart_hdr
        FCC "DK"            // Magic bytes for autostart
        ORCC #$50           // Disable IRQ and FIRQ
        LDS #$0400          // Set stack pointer below text screen
        CLRA
        TFR A,DP            // Set Direct Page register DP = $00 (required by CMOC)

        // Reset SAM Video Mode (V0..V2 = 0 -> Alphanumeric / SG4)
        STA $FFC0
        STA $FFC2
        STA $FFC4

        // Reset SAM Display Offset to $0400 (F0=0, F1=1, F2..F6=0)
        STA $FFC6           // F0 = 0
        STA $FFC9           // F1 = 1 ($0400)
        STA $FFCA           // F2 = 0
        STA $FFCC           // F3 = 0
        STA $FFCE           // F4 = 0
        STA $FFD0           // F5 = 0
        STA $FFD2           // F6 = 0

        // Ensure SAM Map Type 0 ($FFDE = ROM/RAM mode) & Standard CPU clock ($FFD8)
        STA $FFDE
        STA $FFD8

        // Initialize PIA0: Port A ($FF00) = Input, Port B ($FF02) = Output (Keyboard cols)
        CLR $FF01           // Select DDRA
        CLR $FF00           // Port A all inputs
        LDA #$34            // Select Data Reg A + CA2 output low (Mux A = 0)
        STA $FF01

        CLR $FF03           // Select DDRB
        LDA #$FF
        STA $FF02           // Port B all outputs
        LDA #$34            // Select Data Reg B + CB2 output low (Mux B = 0)
        STA $FF03
        LDA #$FF
        STA $FF02           // Set all keyboard columns high (idle)

        // Initialize PIA1: Port A ($FF20) = DAC out (bits 2-7) & Cass in (bit 0)
        CLR $FF21           // Select DDRA
        LDA #$FC
        STA $FF20           // Bits 2..7 output, bits 0..1 input
        LDA #$34            // Select Data Reg A + CB2 output low (Relay OFF)
        STA $FF21

        // Initialize PIA1: Port B ($FF22) = VDG mode (bits 3-7) & 1-bit sound (bit 1)
        CLR $FF23           // Select DDRB
        LDA #$FA
        STA $FF22           // Bits 1, 3..7 outputs
        LDA #$34            // Select Data Reg B + CB2 output low (DAC Sound OFF)
        STA $FF23
        CLR $FF22           // Set VDG to Alphanumeric mode, Color Set 0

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

void print_hex8(unsigned char x, unsigned char y, unsigned char val) {
    const char *hex = "0123456789ABCDEF";
    unsigned int offset = ((unsigned int)y << 5) + (unsigned int)x;
    unsigned char *screen = (unsigned char *)0x0400 + offset;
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
