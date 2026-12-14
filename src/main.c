#include "hw.h"
#include "ram_test.h"
#include "kbd_test.h"
#include "joy_test.h"
#include "rom_test.h"
#include "pia_test.h"
#include "cass_test.h"
#include "vid_test.h"
#include "snd_test.h"
#include "matrix_test.h"

/*
 * Menu remapped to the keys currently working on this machine:
 * H, K, L, M, N, O (row PA3) and P (row PA4).
 * Keys I and J are NOT used anywhere anymore.
 * Joystick and cassette tests removed from the menu for now
 * (code still present, can be re-added later).
 */
int main(void) {
    while (1) {
        clear_screen();
        print_at(5, 0, "DRAGON 32 DIAGNOSTICS", 1);
        print_at(2, 2, "H) MARCH-C RAM TEST (32K)", 0);
        print_at(2, 3, "K) KEYBOARD TEST", 0);
        print_at(2, 4, "L) PIA0 RAW MATRIX DEBUG", 0);
        print_at(2, 5, "M) PIA / SYNC / RAM SIZE", 0);
        print_at(2, 6, "N) VDG VIDEO & COLOR BARS", 0);
        print_at(2, 7, "O) BASIC ROM CHECKSUM", 0);
        print_at(2, 8, "P) AUDIO DAC & 1-BIT SOUND", 0);
        print_at(2, 10, "(JOY+CASSETTE TESTS OFF)", 0);
        print_at(2, 13, "SELECT OPTION (H,K-P):", 0);

        while (1) {
            /* Row 3 (PA3): Col 0=H, 3=K, 4=L, 5=M, 6=N, 7=O */
            if (read_key_matrix(0, 3)) {        /* H */
                delay(10000);
                run_ram_test();
                break;
            }
            if (read_key_matrix(3, 3)) {        /* K */
                delay(10000);
                run_keyboard_test();
                break;
            }
            if (read_key_matrix(4, 3)) {        /* L */
                delay(10000);
                run_matrix_test();
                break;
            }
            if (read_key_matrix(5, 3)) {        /* M */
                delay(10000);
                run_pia_test();
                break;
            }
            if (read_key_matrix(6, 3)) {        /* N */
                delay(10000);
                run_video_test();
                break;
            }
            if (read_key_matrix(7, 3)) {        /* O */
                delay(10000);
                run_rom_test();
                break;
            }
            /* Row 4 (PA4): Col 0=P */
            if (read_key_matrix(0, 4)) {        /* P */
                delay(10000);
                run_sound_test();
                break;
            }
        }
    }
    return 0;
}
