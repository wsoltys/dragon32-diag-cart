#include "hw.h"
#include "ram_test.h"
#include "kbd_test.h"

int main(void) {
    while (1) {
        clear_screen();
        print_at(5, 2, "DRAGON 32 DIAGNOSTICS", 1);
        print_at(4, 6, "1) MARCH-C RAM TEST (32K)", 0);
        print_at(4, 8, "2) KEYBOARD TEST", 0);
        print_at(4, 12, "SELECT OPTION (1-2):", 0);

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
        }
    }
    return 0;
}
