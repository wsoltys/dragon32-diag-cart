#include "cass_test.h"
#include "hw.h"

/* Set cassette motor relay via PIA1 CRB ($FF21) bit 3 (CB2 output) */
static void set_cassette_relay(unsigned char on) {
    unsigned char *pia1_crb = (unsigned char *)0xFF21;
    unsigned char cr = *pia1_crb;
    /* Bits 5..3 = 111 (CB2 high / relay ON) or 110 (CB2 low / relay OFF) */
    cr = (cr & 0xC7) | 0x30 | (on ? 0x08 : 0x00);
    *pia1_crb = cr;
}

/* Draw live 16-char activity bar based on detected edge transitions */
static void draw_activity_bar(unsigned char x, unsigned char y, unsigned int edges) {
    char bar[19];
    unsigned char level = (unsigned char)(edges >> 2);
    if (level > 16) level = 16;

    bar[0] = '[';
    for (unsigned char i = 0; i < 16; i++) {
        bar[i + 1] = (i < level) ? '#' : '.';
    }
    bar[17] = ']';
    bar[18] = 0;

    print_at(x, y, bar, 0);
}

/* Check if any key OTHER than SPACE (7,5) or R (2,4) is pressed */
static unsigned char is_exit_key_pressed(void) {
    for (unsigned char c = 0; c < 8; c++) {
        for (unsigned char r = 0; r < 7; r++) {
            if ((c == 7 && r == 5) || (c == 2 && r == 4)) {
                continue;
            }
            if (read_key_matrix(c, r)) {
                return 1;
            }
        }
    }
    return 0;
}

void run_cassette_test(void) {
    clear_screen();
    print_at(4, 0, "DRAGON 32 CASSETTE TEST", 1);

    print_at(1, 2, "MOTOR RELAY : OFF", 0);
    print_at(1, 3, "RELAY MODE  : AUTO (1 SEC)", 0);

    print_at(1, 6, "AUDIO IN BIT: 0", 0);
    print_at(1, 7, "EDGE COUNT  : $0000", 0);
    print_at(1, 8, "SIGNAL LEVEL:", 0);
    print_at(1, 9, "[................]", 0);

    print_at(1, 12, "SPACE : TOGGLE AUTO/MANUAL", 0);
    print_at(1, 13, "R KEY : MANUAL RELAY ON/OFF", 0);
    print_at(1, 15, "PRESS ANY OTHER KEY FOR MENU", 0);

    unsigned char auto_mode = 1;
    unsigned char relay_on = 0;
    unsigned int timer = 0;
    unsigned int total_edges = 0;
    unsigned char space_lock = 0;
    unsigned char r_lock = 0;

    unsigned char *pia1_a = (unsigned char *)0xFF20;
    unsigned char last_bit = (*pia1_a) & 0x01;

    set_cassette_relay(0);

    while (1) {
        /* Exit on any key except SPACE and R */
        if (is_exit_key_pressed()) {
            set_cassette_relay(0);
            delay(15000);
            return;
        }

        /* Toggle AUTO / MANUAL mode with SPACE (col 7, row 5) */
        if (read_key_matrix(7, 5)) {
            if (space_lock == 0) {
                space_lock = 1;
                auto_mode ^= 1;
                timer = 0;
                print_at(15, 3, auto_mode ? "AUTO (1 SEC)" : "MANUAL      ", 0);
            }
        } else {
            space_lock = 0;
        }

        /* Manual relay toggle with 'R' key (col 2, row 4) */
        if (read_key_matrix(2, 4)) {
            if (r_lock == 0) {
                r_lock = 1;
                auto_mode = 0;
                relay_on ^= 1;
                set_cassette_relay(relay_on);
                print_at(15, 3, "MANUAL      ", 0);
                print_at(15, 2, relay_on ? "ON " : "OFF", relay_on);
            }
        } else {
            r_lock = 0;
        }

        /* Sample cassette input comparator ($FF20 bit 0) in burst */
        unsigned int burst_edges = 0;
        for (unsigned int s = 0; s < 400; s++) {
            unsigned char cur_bit = (*pia1_a) & 0x01;
            if (cur_bit != last_bit) {
                burst_edges++;
                total_edges++;
                last_bit = cur_bit;
            }
        }

        /* Update UI values */
        print_at(15, 6, last_bit ? "1" : "0", last_bit);
        print_hex16(16, 7, total_edges);
        draw_activity_bar(1, 9, burst_edges);

        /* Auto-toggle relay roughly once per second */
        if (auto_mode) {
            timer++;
            if (timer >= 45) {
                timer = 0;
                relay_on ^= 1;
                set_cassette_relay(relay_on);
                print_at(15, 2, relay_on ? "ON " : "OFF", relay_on);
            }
        }
    }
}
