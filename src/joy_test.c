#include "joy_test.h"
#include "hw.h"

/* Print 2-digit decimal number (00-99) without hardware/runtime division */
static void print_dec2(unsigned char x, unsigned char y, unsigned char val) {
    unsigned int offset = ((unsigned int)y << 5) + (unsigned int)x;
    unsigned char *screen = (unsigned char *)0x0400 + offset;
    unsigned char tens = 0;

    while (val >= 10) {
        val -= 10;
        tens++;
    }

    *screen++ = ('0' + tens) | 0x40;
    *screen++ = ('0' + val) | 0x40;
}

/*
 * Read Dragon 32 analog joystick axis (0..63) via 6-bit DAC & comparator:
 * channel 0 = Right X, 1 = Right Y, 2 = Left X, 3 = Left Y
 */
static unsigned char read_joy_axis(unsigned char channel) {
    unsigned char *pia0_a = (unsigned char *)0xFF00;
    unsigned char *pia0_cra = (unsigned char *)0xFF01;
    unsigned char *pia0_crb = (unsigned char *)0xFF03;
    unsigned char *pia1_a = (unsigned char *)0xFF20;

    unsigned char cra = (*pia0_cra & 0xF7) | ((channel & 0x01) ? 0x08 : 0x00);
    unsigned char crb = (*pia0_crb & 0xF7) | ((channel & 0x02) ? 0x08 : 0x00);
    *pia0_cra = cra;
    *pia0_crb = crb;

    unsigned char val = 0;
    unsigned char step = 32;

    while (step > 0) {
        unsigned char trial = val | step;
        *pia1_a = (trial << 2);
        asm {
            NOP
            NOP
            NOP
            NOP
        }
        if (*pia0_a & 0x80) {
            val = trial;
        }
        step >>= 1;
    }

    return val;
}

/*
 * Read fire buttons (active low on $FF00):
 * Bit 0 = Right Fire, Bit 1 = Left Fire
 */
static unsigned char read_joy_buttons(void) {
    unsigned char *pia0_col = (unsigned char *)0xFF02;
    unsigned char *pia0_row = (unsigned char *)0xFF00;

    *pia0_col = 0xFF;
    return (~(*pia0_row)) & 0x03;
}

/* Check if any key on the keyboard matrix is pressed */
static unsigned char is_any_key_pressed(void) {
    for (unsigned char c = 0; c < 8; c++) {
        for (unsigned char r = 0; r < 7; r++) {
            if (read_key_matrix(c, r)) {
                return 1;
            }
        }
    }
    return 0;
}

/* Draw static 7x5 box frame for a joystick */
static void draw_joy_box(unsigned char bx, unsigned char by, const char *title) {
    print_at(bx + 1, by, title, 1);
    print_at(bx, by + 1, "+-------+", 0);
    for (unsigned char r = 0; r < 5; r++) {
        print_at(bx, by + 2 + r, "|       |", 0);
    }
    print_at(bx, by + 7, "+-------+", 0);
    print_at(bx, by + 9, "X:-- Y:--", 0);
}

/* Update crosshair position (0..63 -> 7x5 grid, center at 3,2) and fire button state */
static void update_joy_display(unsigned char bx, unsigned char by,
                               unsigned char raw_x, unsigned char raw_y,
                               unsigned char pressed,
                               unsigned char *prev_gx, unsigned char *prev_gy) {
    unsigned char gx;
    if (raw_x < 9) gx = 0;
    else if (raw_x < 18) gx = 1;
    else if (raw_x < 28) gx = 2;
    else if (raw_x <= 36) gx = 3;
    else if (raw_x <= 45) gx = 4;
    else if (raw_x <= 54) gx = 5;
    else gx = 6;

    unsigned char gy;
    if (raw_y < 12) gy = 0;
    else if (raw_y < 26) gy = 1;
    else if (raw_y <= 38) gy = 2;
    else if (raw_y <= 51) gy = 3;
    else gy = 4;

    if (*prev_gx != 255 && (*prev_gx != gx || *prev_gy != gy)) {
        print_at(bx + 1 + *prev_gx, by + 2 + *prev_gy, " ", 0);
    }

    print_at(bx + 1 + gx, by + 2 + gy, "+", 1);
    *prev_gx = gx;
    *prev_gy = gy;

    print_dec2(bx + 2, by + 9, raw_x);
    print_dec2(bx + 7, by + 9, raw_y);
    print_at(bx + 1, by + 11, "[ FIRE ]", pressed);
}

void run_joystick_test(void) {
    clear_screen();
    print_at(4, 0, "DRAGON 32 JOYSTICK TEST", 1);

    draw_joy_box(3, 2, "LEFT JOY ");
    draw_joy_box(19, 2, "RIGHT JOY");

    print_at(5, 15, "PRESS ANY KEY FOR MENU", 0);

    unsigned char prev_lx = 255, prev_ly = 255;
    unsigned char prev_rx = 255, prev_ry = 255;

    while (1) {
        if (is_any_key_pressed()) {
            delay(15000);
            return;
        }

        unsigned char rx = read_joy_axis(0);
        unsigned char ry = read_joy_axis(1);
        unsigned char lx = read_joy_axis(2);
        unsigned char ly = read_joy_axis(3);
        unsigned char btns = read_joy_buttons();

        update_joy_display(3, 2, lx, ly, (btns & 0x02) ? 1 : 0, &prev_lx, &prev_ly);
        update_joy_display(19, 2, rx, ry, (btns & 0x01) ? 1 : 0, &prev_rx, &prev_ry);

        delay(1500);
    }
}
