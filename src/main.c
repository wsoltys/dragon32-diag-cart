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

int main(void) {
    while (1) {
        clear_screen();
        print_at(5, 0, "DRAGON 32 DIAGNOSTICS", 1);
        print_at(2, 2, "H) MARCH-C RAM TEST (32K)", 0);
        print_at(2, 3, "I) KEYBOARD TEST", 0);
        print_at(2, 4, "J) JOYSTICK TEST", 0);
        print_at(2, 5, "K) BASIC ROM CHECKSUM", 0);
        print_at(2, 6, "L) PIA / SYNC / RAM SIZE", 0);
        print_at(2, 7, "M) CASSETTE RELAY & AUDIO", 0);
        print_at(2, 8, "N) VDG VIDEO & COLOR BARS", 0);
        print_at(2, 9, "O) PIA0 RAW MATRIX DEBUG", 0);
        print_at(2, 10, "P) AUDIO DAC & 1-BIT SOUND", 0);
        print_at(2, 13, "SELECT OPTION (H-P):", 0);

        while (1) {
            /* Row 3 (PA3): Col 0=H, 1=I, 2=J, 3=K, 4=L, 5=M, 6=N, 7=O */
            if (read_key_matrix(0, 3)) {
                delay(10000);
                run_ram_test();
                break;
            }
            if (read_key_matrix(1, 3)) {
                delay(10000);
                run_keyboard_test();
                break;
            }
            if (read_key_matrix(2, 3)) {
                delay(10000);
                run_joystick_test();
                break;
            }
            if (read_key_matrix(3, 3)) {
                delay(10000);
                run_rom_test();
                break;
            }
            if (read_key_matrix(4, 3)) {
                delay(10000);
                run_pia_test();
                break;
            }
            if (read_key_matrix(5, 3)) {
                delay(10000);
                run_cassette_test();
                break;
            }
            if (read_key_matrix(6, 3)) {
                delay(10000);
                run_video_test();
                break;
            }
            if (read_key_matrix(7, 3)) {
                delay(10000);
                run_matrix_test();
                break;
            }
            /* Row 4 (PA4): Col 0=P */
            if (read_key_matrix(0, 4)) {
                delay(10000);
                run_sound_test();
                break;
            }
            /* Optional: Key 'F' (Col 6, Row 2) as secondary trigger for RAM test */
            if (read_key_matrix(6, 2)) {
                delay(10000);
                run_ram_test();
                break;
            }
        }
    }
    return 0;
}
