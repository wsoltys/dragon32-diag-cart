#include "snd_test.h"
#include "hw.h"

/* Enable or disable analog audio routing from 6-bit DAC to TV/Monitor speaker */
static void enable_dac_audio(unsigned char enable) {
    unsigned char *pia0_cra = (unsigned char *)0xFF01;
    unsigned char *pia0_crb = (unsigned char *)0xFF03;
    unsigned char *pia1_crb = (unsigned char *)0xFF23;

    /* Select Mux Channel 0 (DAC audio) via CA2=0 ($FF01) & CB2=0 ($FF03) */
    *pia0_cra = ((*pia0_cra) & 0xC7) | 0x30;
    *pia0_crb = ((*pia0_crb) & 0xC7) | 0x30;

    /* Sound Enable via PIA1 CB2 ($FF23 bit 3) */
    if (enable) {
        *pia1_crb = ((*pia1_crb) & 0xC7) | 0x38;
    } else {
        *pia1_crb = ((*pia1_crb) & 0xC7) | 0x30;
    }
}

/* Play a sawtooth wave on the 6-bit DAC ($FF20 bits 2..7) */
static void play_dac_tone(unsigned char step_delay, unsigned int cycles) {
    unsigned char *dac = (unsigned char *)0xFF20;

    for (unsigned int c = 0; c < cycles; c++) {
        for (unsigned char sample = 0; sample < 64; sample += 2) {
            *dac = (sample << 2);
            for (unsigned char d = 0; d < step_delay; d++) {
                asm { NOP }
            }
        }
    }
    *dac = 0x80; /* Return DAC to mid-level silence */
}

/* Play a square wave on the 1-bit sound pin ($FF22 bit 1) */
static void play_1bit_tone(unsigned int half_period, unsigned int cycles) {
    unsigned char *pia1_b = (unsigned char *)0xFF22;
    unsigned char *pia1_crb = (unsigned char *)0xFF23;

    unsigned char orig_crb = *pia1_crb;
    *pia1_crb = orig_crb & 0xFB; /* Select DDRB */
    *pia1_b |= 0xFA;             /* Set bit 1 as output */
    *pia1_crb = orig_crb | 0x04; /* Select Port B Data Register */

    unsigned char base = (*pia1_b) & 0xFD;

    for (unsigned int c = 0; c < cycles; c++) {
        *pia1_b = base | 0x02;
        for (unsigned int d = 0; d < half_period; d++) {
            asm { NOP }
        }
        *pia1_b = base;
        for (unsigned int d = 0; d < half_period; d++) {
            asm { NOP }
        }
    }
}

/* Play 8-note C-Major scale using the 6-bit DAC */
static void run_dac_scale(void) {
    const unsigned char delays[8] = { 24, 21, 19, 18, 16, 14, 12, 11 };
    const unsigned int lengths[8] = { 35, 40, 44, 47, 53, 60, 68, 72 };

    print_at(1, 10, "STATUS: PLAYING 6-BIT DAC ", 1);
    enable_dac_audio(1);

    for (unsigned char n = 0; n < 8; n++) {
        play_dac_tone(delays[n], lengths[n]);
    }

    enable_dac_audio(0);
    print_at(1, 10, "STATUS: IDLE              ", 0);
}

/* Play dual-tone beep using the 1-bit sound output */
static void run_1bit_beep(void) {
    print_at(1, 10, "STATUS: PLAYING 1-BIT TONE", 1);

    play_1bit_tone(180, 120);
    play_1bit_tone(120, 180);

    print_at(1, 10, "STATUS: IDLE              ", 0);
}

/* Check if any key OTHER than H (0,3), K (3,3), or L (4,3) is pressed */
static unsigned char is_exit_key_pressed(void) {
    for (unsigned char c = 0; c < 8; c++) {
        for (unsigned char r = 0; r < 7; r++) {
            if (r == 3 && (c == 0 || c == 3 || c == 4)) {
                continue;
            }
            if (read_key_matrix(c, r)) {
                return 1;
            }
        }
    }
    return 0;
}

void run_sound_test(void) {
    clear_screen();
    print_at(4, 0, "DRAGON 32 AUDIO / DAC TEST", 1);

    print_at(1, 3, "H) 6-BIT DAC SCALE ($FF20)", 0);
    print_at(1, 5, "K) 1-BIT SOUND BEEP ($FF22)", 0);
    print_at(1, 7, "L) PLAY BOTH SEQUENTIALLY", 0);

    print_at(1, 10, "STATUS: IDLE", 0);
    print_at(1, 15, "PRESS ANY OTHER KEY FOR MENU", 0);

    while (1) {
        /* Exit on any key except H, K, L */
        if (is_exit_key_pressed()) {
            enable_dac_audio(0);
            delay(15000);
            return;
        }

        /* Option H (col 0, row 3): 6-bit DAC scale */
        if (read_key_matrix(0, 3)) {
            run_dac_scale();
        }

        /* Option K (col 3, row 3): 1-bit sound beep */
        if (read_key_matrix(3, 3)) {
            run_1bit_beep();
        }

        /* Option L (col 4, row 3): Both tests */
        if (read_key_matrix(4, 3)) {
            run_dac_scale();
            delay(8000);
            run_1bit_beep();
        }
    }
}
