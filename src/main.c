#include "hw.h"
#include "ram_test.h"
#include "kbd_test.h"
#include "joy_test.h"
#include "rom_test.h"
#include "pia_test.h"
#include "cass_test.h"
#include "vid_test.h"
#include "snd_test.h"

int main(void) {
    while (1) {
        clear_screen();
        print_at(5, 0, "DRAGON 32 DIAGNOSTICS", 1);
        print_at(2, 2, "1) MARCH-C RAM TEST (32K)", 0);
        print_at(2, 3, "2) KEYBOARD TEST", 0);
        print_at(2, 4, "3) JOYSTICK TEST", 0);
        print_at(2, 5, "4) BASIC ROM CHECKSUM", 0);
        print_at(2, 6, "5) PIA / SYNC / RAM SIZE", 0);
        print_at(2, 7, "6) CASSETTE RELAY & AUDIO", 0);
        print_at(2, 8, "7) VDG VIDEO & COLOR BARS", 0);
        print_at(2, 9, "8) AUDIO DAC & 1-BIT SOUND", 0);
        print_at(2, 13, "SELECT OPTION (1-8):", 0);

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
            if (read_key_matrix(0, 1)) {
                delay(10000);
                run_sound_test();
                break;
            }
        }
    }
    return 0;
}
