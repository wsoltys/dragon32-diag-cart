#include "hw.h"
#include "ram_test.h"
#include "kbd_test.h"
#include "joy_test.h"
#include "rom_test.h"
#include "pia_test.h"
#include "cass_test.h"
#include "vid_test.h"

int main(void) {
    while (1) {
        clear_screen();
        print_at(5, 0, "DRAGON 32 DIAGNOSTICS", 1);
        print_at(3, 2, "1) MARCH-C RAM TEST (32K)", 0);
        print_at(3, 4, "2) KEYBOARD TEST", 0);
        print_at(3, 6, "3) JOYSTICK TEST", 0);
        print_at(3, 8, "4) BASIC ROM CHECKSUM", 0);
        print_at(3, 10, "5) PIA / SYNC / RAM SIZE", 0);
        print_at(3, 12, "6) CASSETTE RELAY & AUDIO", 0);
        print_at(3, 14, "7) VDG VIDEO & COLOR BARS", 0);
        print_at(3, 15, "SELECT OPTION (1-7):", 0);

        while (1) {
            if (read_key_matrix(1, 0)) {
                delay(10000);
                run_ram_test();
                break;
            }
            if (read_key_matrix(2, 0)) {
                delay(10000);
                run_keyboard_test();
                break;
            }
            if (read_key_matrix(3, 0)) {
                delay(10000);
                run_joystick_test();
                break;
            }
            if (read_key_matrix(4, 0)) {
                delay(10000);
                run_rom_test();
                break;
            }
            if (read_key_matrix(5, 0)) {
                delay(10000);
                run_pia_test();
                break;
            }
            if (read_key_matrix(6, 0)) {
                delay(10000);
                run_cassette_test();
                break;
            }
            if (read_key_matrix(7, 0)) {
                delay(10000);
                run_video_test();
                break;
            }
        }
    }
    return 0;
}
