#include "kbd_test.h"
#include "hw.h"

static const char *get_key_label(unsigned char col, unsigned char row) {
    unsigned char code = (row << 3) | col;
    char *single_buf = (char *)0x0380;

    if (code <= 7) {
        *single_buf = '0' + code;
        *(single_buf + 1) = 0;
        return single_buf;
    }
    if (code == 8) return "8";
    if (code == 9) return "9";
    if (code == 10) return ":";
    if (code == 11) return ";";
    if (code == 12) return ",";
    if (code == 13) return "-";
    if (code == 14) return ".";
    if (code == 15) return "/";

    if (code >= 16 && code <= 42) {
        *single_buf = '@' + (code - 16);
        *(single_buf + 1) = 0;
        return single_buf;
    }

    if (code == 43) return "UP";
    if (code == 44) return "DN";
    if (code == 45) return "LT";
    if (code == 46) return "RT";
    if (code == 47) return "SPACE";
    if (code == 48) return "ENTER";
    if (code == 49) return "CLEAR";
    if (code == 50) return "BREAK";
    if (code == 55) return "SHIFT";
    return "";
}

static void draw_key_in_grid(unsigned char col, unsigned char row, unsigned char pressed) {
    const char *lbl = get_key_label(col, row);
    if (*lbl == 0) return;

    if (row <= 4) {
        print_at(4 + (col * 3), 3 + row, lbl, pressed);
    } else if (row == 5) {
        if (col <= 6) {
            print_at(4 + (col * 3), 8, lbl, pressed);
        } else {
            print_at(11, 10, "[ SPACE ]", pressed);
        }
    } else if (row == 6) {
        if (col == 0) print_at(23, 10, "ENT", pressed);
        if (col == 1) print_at(27, 10, "CLR", pressed);
        if (col == 7) print_at(4, 10, "SHIFT", pressed);
    }
}

void run_keyboard_test(void) {
    clear_screen();
    print_at(4, 0, "DRAGON 32 KEYBOARD TEST", 1);
    print_at(4, 12, "PRESSED KEY:", 0);
    print_at(2, 14, "HOLD H + O TOGETHER FOR MENU", 0);

    for (unsigned char r = 0; r < 7; r++) {
        for (unsigned char c = 0; c < 8; c++) {
            draw_key_in_grid(c, r, 0);
        }
    }

    unsigned char last_code = 255;

    while (1) {
        /* Exit: hold H (col 0, row 3) AND O (col 7, row 3) together
         * (BREAK is on row PA6, which is currently not working solo) */
        if (read_key_matrix(0, 3) && read_key_matrix(7, 3)) {
            delay(15000);
            return;
        }

        unsigned char active_code = 255;

        for (unsigned char r = 0; r < 7; r++) {
            for (unsigned char c = 0; c < 8; c++) {
                const char *lbl = get_key_label(c, r);
                if (*lbl != 0) {
                    unsigned char pressed = read_key_matrix(c, r);
                    draw_key_in_grid(c, r, pressed);
                    if (pressed) {
                        active_code = (r << 3) | c;
                        if (active_code != last_code) {
                            print_at(17, 12, "        ", 0);
                            print_at(17, 12, lbl, 1);
                            last_code = active_code;
                        }
                    }
                }
            }
        }

        if (active_code == 255 && last_code != 255) {
            print_at(17, 12, "NONE    ", 0);
            last_code = 255;
        }
    }
}
