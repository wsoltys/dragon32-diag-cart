#include "vid_test.h"
#include "hw.h"

/* Set VDG Color Set Select (CSS) via PIA1 Port B ($FF22) bit 3 */
static void set_vdg_colorset(unsigned char css_alt) {
    unsigned char *pia1_b = (unsigned char *)0xFF22;
    unsigned char val = *pia1_b;
    if (css_alt) {
        *pia1_b = val | 0x08;
    } else {
        *pia1_b = val & 0xF7;
    }
}

/* Draw the 8 VDG Semigraphics-4 color bars (4 chars wide each = 32 cols) */
static void draw_color_bars(unsigned char start_row, unsigned char height) {
    const unsigned char sg_colors[8] = {
        0x8F, 0x9F, 0xAF, 0xBF, 0xCF, 0xDF, 0xEF, 0xFF
    };

    for (unsigned char r = 0; r < height; r++) {
        unsigned char *line = (unsigned char *)0x0400 + (((unsigned int)(start_row + r)) << 5);
        for (unsigned char c = 0; c < 8; c++) {
            unsigned char code = sg_colors[c];
            *line++ = code;
            *line++ = code;
            *line++ = code;
            *line++ = code;
        }
    }
}

/* Draw full 64-character VDG ROM table (normal + inverted) */
static void draw_charset_table(unsigned char start_row) {
    unsigned char *screen = (unsigned char *)0x0400 + ((unsigned int)start_row << 5);
    /* Normal 64 chars ($40..$7F) */
    for (unsigned char i = 0; i < 64; i++) {
        *screen++ = 0x40 + i;
    }
    /* Inverted 64 chars ($00..$3F) */
    for (unsigned char i = 0; i < 64; i++) {
        *screen++ = i;
    }
}

/* Check if any key OTHER than SPACE (col 7, row 5) is pressed */
static unsigned char is_exit_key_pressed(void) {
    for (unsigned char c = 0; c < 8; c++) {
        for (unsigned char r = 0; r < 7; r++) {
            if (c == 7 && r == 5) {
                continue;
            }
            if (read_key_matrix(c, r)) {
                return 1;
            }
        }
    }
    return 0;
}

void run_video_test(void) {
    unsigned char css_alt = 0;
    unsigned char space_lock = 0;

    set_vdg_colorset(0);
    clear_screen();

    print_at(4, 0, "DRAGON 32 VDG VIDEO TEST", 1);
    print_at(0, 2, "GRN YEL BLU RED WHT CYN MAG ORG ", 0);
    draw_color_bars(3, 4);

    print_at(1, 8, "VDG CHARSET (NORM & INVERT):", 0);
    draw_charset_table(9);

    print_at(1, 14, "SPACE: COLOR SET 0 (GREEN)", 0);
    print_at(1, 15, "PRESS ANY OTHER KEY FOR MENU", 0);

    while (1) {
        /* Exit on any key except SPACE */
        if (is_exit_key_pressed()) {
            set_vdg_colorset(0);
            delay(15000);
            return;
        }

        /* Toggle VDG CSS bit with SPACE (col 7, row 5) */
        if (read_key_matrix(7, 5)) {
            if (space_lock == 0) {
                space_lock = 1;
                css_alt ^= 1;
                set_vdg_colorset(css_alt);
                if (css_alt) {
                    print_at(1, 14, "SPACE: COLOR SET 1 (BUFF) ", 1);
                } else {
                    print_at(1, 14, "SPACE: COLOR SET 0 (GREEN)", 0);
                }
            }
        } else {
            space_lock = 0;
        }
    }
}
