#include "matrix_test.h"
#include "hw.h"

/* Print an 8-bit value as '1'/'0' (Bit 7 left .. Bit 0 right) without variable shifts */
static void print_bin8(unsigned char x, unsigned char y, unsigned char val, unsigned char highlight_mask) {
    unsigned int offset = ((unsigned int)y << 5) + (unsigned int)x;
    unsigned char *screen = (unsigned char *)0x0400 + offset;

    unsigned char bit_mask = 0x80;
    for (unsigned char i = 0; i < 8; i++) {
        unsigned char ch = (val & bit_mask) ? '1' : '0';
        if (highlight_mask & bit_mask) {
            *screen++ = ch & 0x3F;
        } else {
            *screen++ = ch | 0x40;
        }
        bit_mask >>= 1;
    }
}

/*
 * Test whether PIA0 Port A (PA0..PA6) can be electrically driven by temporarily
 * switching DDRA to outputs and driving $00 and $7F.
 * Detects hard shorts to +5V or GND on the mainboard.
 * NOTE: settle time increased to several ms so the filter caps on the
 * joystick fire button lines (PA0/PA1) have time to charge via the weak
 * port A high-side driver - otherwise they show up as false "stuck low".
 */
static unsigned char test_pa_pin_drive(unsigned char *stuck_high, unsigned char *stuck_low) {
    unsigned char *pia0_a   = (unsigned char *)0xFF00;
    unsigned char *pia0_cra = (unsigned char *)0xFF01;
    unsigned char *pia0_b   = (unsigned char *)0xFF02;

    *pia0_b = 0xFF; /* Set all columns high (inactive) */

    unsigned char orig_cra = *pia0_cra;
    *pia0_cra = orig_cra & 0xFB; /* Bit 2 = 0 -> select DDRA */
    *pia0_a = 0x7F;              /* PA0..PA6 as outputs, PA7 (comparator) as input */
    *pia0_cra = orig_cra | 0x04; /* Bit 2 = 1 -> select Data Register A */

    /* 1. Drive all lines LOW (0) */
    *pia0_a = 0x00;
    delay(800);
    unsigned char read_low = (*pia0_a) & 0x7F;

    /* 2. Drive all lines HIGH (1) */
    *pia0_a = 0x7F;
    delay(800);
    unsigned char read_high = (*pia0_a) & 0x7F;

    /* Restore Port A to inputs (default) */
    *pia0_cra = orig_cra & 0xFB;
    *pia0_a = 0x00;
    *pia0_cra = orig_cra | 0x04;

    *stuck_high = read_low;              /* Bit=1 despite output 0 -> shorted to +5V */
    *stuck_low  = (~read_high) & 0x7F;   /* Bit=0 despite output 1 -> shorted to GND */

    return (*stuck_high == 0 && *stuck_low == 0) ? 1 : 0;
}

void run_matrix_test(void) {
    clear_screen();
    print_at(3, 0, "PIA0 RAW MATRIX & PIN DEBUG", 1);

    unsigned char stuck_hi = 0, stuck_lo = 0;
    unsigned char drive_ok = test_pa_pin_drive(&stuck_hi, &stuck_lo);

    print_at(1, 2, "PA DRIVE:", 0);
    if (drive_ok) {
        print_at(11, 2, "OK (NO HARD SHORT)", 0);
    } else {
        print_at(11, 2, "SHORT! H:   L:", 1);
        const char *hex = "0123456789ABCDEF";
        char buf[3];
        buf[2] = 0;
        buf[0] = hex[(stuck_hi >> 4) & 0x0F];
        buf[1] = hex[stuck_hi & 0x0F];
        print_at(20, 2, buf, 1);
        buf[0] = hex[(stuck_lo >> 4) & 0x0F];
        buf[1] = hex[stuck_lo & 0x0F];
        print_at(25, 2, buf, 1);
    }

    print_at(1, 4, "PB=$FF (IDLE): PA7..0=", 0);
    print_at(1, 5, "PB=$00 (ALL ): PA7..0=", 0);

    print_at(1, 7, "WALKING ZERO (PB0..PB7):", 0);
    print_at(1, 8, "PB0:         PB4:", 0);
    print_at(1, 9, "PB1:         PB5:", 0);
    print_at(1, 10, "PB2:         PB6:", 0);
    print_at(1, 11, "PB3:         PB7:", 0);

    print_at(1, 13, "0=LOW(ACTIVE)  1=HIGH(IDLE)", 0);
    print_at(1, 15, "HOLD 'H' (PA3+PB0) FOR MENU", 0);

    unsigned char *pia0_a = (unsigned char *)0xFF00;
    unsigned char *pia0_b = (unsigned char *)0xFF02;

    while (1) {
        /* 1. Idle test: PB = $FF (all columns high -> PA0..6 must read 1) */
        *pia0_b = 0xFF;
        asm { NOP NOP }
        unsigned char pa_idle = *pia0_a;
        print_bin8(23, 4, pa_idle, (unsigned char)(~pa_idle) & 0x7F);

        /* 2. All-Low test: PB = $00 (all columns low -> any pressed key pulls PA to 0) */
        *pia0_b = 0x00;
        asm { NOP NOP }
        unsigned char pa_all = *pia0_a;
        print_bin8(23, 5, pa_all, (unsigned char)(~pa_all) & 0x7F);

        /* 3. Walking Zero across all 8 columns PB0..PB7 using constant shift */
        unsigned char col_bit = 0x01;
        for (unsigned char col = 0; col < 8; col++) {
            *pia0_b = (unsigned char)(~col_bit);
            asm { NOP NOP }
            unsigned char pa_col = *pia0_a;

            unsigned char x = (col < 4) ? 5 : 18;
            unsigned char y = 8 + (col & 0x03);
            print_bin8(x, y, pa_col, (unsigned char)(~pa_col) & 0x7F);

            /* Check exit: Key 'H' is Col 0 (PB0), Row 3 (PA3 -> bit 3 = 0) */
            if (col == 0 && ((pa_col & 0x08) == 0)) {
                *pia0_b = 0xFF;
                delay(15000);
                return;
            }
            col_bit <<= 1;
        }

        *pia0_b = 0xFF;
        delay(2000);
    }
}
