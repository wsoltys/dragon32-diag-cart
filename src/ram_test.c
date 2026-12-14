#include "ram_test.h"
#include "hw.h"

/*
 * Fixed RAM scratch locations for fail diagnostics.
 * (Writable C globals are not available in this cartridge build, so fixed
 * addresses are used - same style as the rest of the code.)
 *
 * 0x0200/0x0201: high test fail value / expected value
 *                (not touched by the high test range $0600+, written after
 *                the low test has finished)
 * 0x33F0:        low test fail value - deliberately OUTSIDE the backup
 *                area $3000-$32FF and OUTSIDE the tested range $0000-$05FF,
 *                and inside known-good bank 0.
 */
#define FAIL_VAL     (*(unsigned char *)0x0200)
#define FAIL_EXP     (*(unsigned char *)0x0201)
#define LOW_FAIL_VAL (*(unsigned char *)0x33F0)

/* Print value as 8 binary digits (bit 7 left .. bit 0 right) */
static void print_bits(unsigned char x, unsigned char y, unsigned char val) {
    unsigned int offset = ((unsigned int)y << 5) + (unsigned int)x;
    unsigned char *screen = (unsigned char *)0x0400 + offset;
    unsigned char bit_mask = 0x80;
    for (unsigned char i = 0; i < 8; i++) {
        unsigned char ch = (val & bit_mask) ? '1' : '0';
        *screen++ = ch | 0x40;
        bit_mask >>= 1;
    }
}

static unsigned int march_test_high(void) {
    unsigned int addr;
    unsigned char *mem;

    for (addr = 0x0600; addr <= 0x7FFF; addr++) {
        *((unsigned char *)addr) = 0x00;
    }

    print_at(11, 5, "2/6 UP   00->FF", 0);
    for (addr = 0x0600; addr <= 0x7FFF; addr++) {
        mem = (unsigned char *)addr;
        if (*mem != 0x00) { FAIL_VAL = *mem; FAIL_EXP = 0x00; return addr; }
        *mem = 0xFF;
    }

    print_at(11, 5, "3/6 UP   FF->00", 0);
    for (addr = 0x0600; addr <= 0x7FFF; addr++) {
        mem = (unsigned char *)addr;
        if (*mem != 0xFF) { FAIL_VAL = *mem; FAIL_EXP = 0xFF; return addr; }
        *mem = 0x00;
    }

    print_at(11, 5, "4/6 DOWN 00->FF", 0);
    for (addr = 0x7FFF; ; addr--) {
        mem = (unsigned char *)addr;
        if (*mem != 0x00) { FAIL_VAL = *mem; FAIL_EXP = 0x00; return addr; }
        *mem = 0xFF;
        if (addr == 0x0600) break;
    }

    print_at(11, 5, "5/6 DOWN FF->00", 0);
    for (addr = 0x7FFF; ; addr--) {
        mem = (unsigned char *)addr;
        if (*mem != 0xFF) { FAIL_VAL = *mem; FAIL_EXP = 0xFF; return addr; }
        *mem = 0x00;
        if (addr == 0x0600) break;
    }

    print_at(11, 5, "6/6 DATA 55/AA ", 0);
    for (addr = 0x7FFF; ; addr--) {
        mem = (unsigned char *)addr;
        if (*mem != 0x00) { FAIL_VAL = *mem; FAIL_EXP = 0x00; return addr; }
        *mem = 0x55;
        if (*mem != 0x55) { FAIL_VAL = *mem; FAIL_EXP = 0x55; return addr; }
        *mem = 0xAA;
        if (*mem != 0xAA) { FAIL_VAL = *mem; FAIL_EXP = 0xAA; return addr; }
        *mem = 0x00;
        if (addr == 0x0600) break;
    }

    return 0xFFFF;
}

/*
 * Low RAM march test ($0000-$05FF).
 * NOTE: Workspace relocated from upper bank ($7xxx) to KNOWN-GOOD bank 0
 * ($3xxx) so this test still works while bank 1 ($4000-$7FFF) is faulty:
 *   - temp stack at $3FF0 (saved S at $3FFE)
 *   - backup of $0300-$05FF at $3000-$32FF
 *   - fail value stored at $33F0
 */
static asm unsigned int march_test_low_asm(void) {
    asm {
        STS $3FFE           // Save current stack pointer S to $3FFE (bank 0)
        LDS #$3FF0          // Temporarily relocate stack to upper bank 0

        // 1. Backup stack & video memory ($0300 - $05FF) to $3000
        LDX #$0300
        LDY #$3000
m_low_save:
        LDD ,X++
        STD ,Y++
        CMPX #$0600
        BNE m_low_save

        // 2. March-C Phase 1: Fill $0000 -> $05FF with $00
        LDX #$0000
        CLRA
m_low_p1:
        STA ,X+
        CMPX #$0600
        BNE m_low_p1

        // 3. March-C Phase 2: Ascending verify $00 -> write $FF
        LDX #$0000
m_low_p2:
        LDA ,X
        CMPA #$00
        LBNE m_low_fail
        LDA #$FF
        STA ,X+
        CMPX #$0600
        BNE m_low_p2

        // 4. March-C Phase 3: Ascending verify $FF -> write $00
        LDX #$0000
m_low_p3:
        LDA ,X
        CMPA #$FF
        LBNE m_low_fail
        CLRA
        STA ,X+
        CMPX #$0600
        BNE m_low_p3

        // 5. March-C Phase 4: Descending verify $00 -> write $FF
        LDX #$0600
m_low_p4:
        LDA ,-X
        CMPA #$00
        LBNE m_low_fail
        LDA #$FF
        STA ,X
        CMPX #$0000
        BNE m_low_p4

        // 6. March-C Phase 5: Descending verify $FF -> write $00
        LDX #$0600
m_low_p5:
        LDA ,-X
        CMPA #$FF
        LBNE m_low_fail
        CLRA
        STA ,X
        CMPX #$0000
        BNE m_low_p5

        // 7. March-C Phase 6: Descending verify $00, $55, $AA
        LDX #$0600
m_low_p6:
        LDA ,-X
        CMPA #$00
        LBNE m_low_fail
        LDA #$55
        STA ,X
        LDA ,X
        CMPA #$55
        LBNE m_low_fail
        LDA #$AA
        STA ,X
        LDA ,X
        CMPA #$AA
        LBNE m_low_fail
        CLRA
        STA ,X
        CMPX #$0000
        BNE m_low_p6

        LDY #$FFFF
        LBRA m_low_restore

m_low_fail:
        STA $33F0           // Save the value actually read (A) for display
        TFR X,Y

m_low_restore:
        // 8. Restore stack & video contents ($3000 - $32FF) back to $0300 - $05FF
        PSHS U
        LDX #$3000
        LDU #$0300
m_low_rest_loop:
        LDD ,X++
        STD ,U++
        CMPX #$3300
        BNE m_low_rest_loop
        PULS U

        LDS $3FFE           // Restore original stack pointer S
        TFR Y,D             // Return result ($FFFF or error address) in D
    }
}

void run_ram_test(void) {
    clear_screen();
    print_at(5, 1, "DRAGON 32 MARCH-C TEST", 1);

    /* ---- Pass 1: low RAM + video FIRST ----
     * $0000-$05FF holds the BASIC keyboard rollover table ($0152-$0159),
     * system variables and the text screen. Running it first means it
     * gets tested even while bank 1 is still faulty. */
    print_at(2, 3, "RANGE  : $0000 - $05FF", 0);
    print_at(2, 5, "PHASE  : LOW RAM + VIDEO", 0);
    print_at(2, 7, "STATUS : RUNNING...", 0);
    delay(10000);

    unsigned int err_low = march_test_low_asm();

    if (err_low != 0xFFFF) {
        print_at(2, 7, "STATUS : FAIL AT $", 1);
        print_hex16(20, 7, err_low);
        print_at(2, 9, "READ   : $", 0);
        print_hex8(12, 9, LOW_FAIL_VAL);
        print_bits(17, 9, LOW_FAIL_VAL);
        print_at(17, 10, "76543210", 0);
        print_at(2, 12, "PRESS ANY KEY FOR MENU", 0);
        wait_any_key();
        return;
    }
    print_at(2, 7, "STATUS : LOW RAM OK      ", 0);

    /* ---- Pass 2: main RAM $0600 - $7FFF ---- */
    print_at(2, 3, "RANGE  : $0600 - $7FFF", 0);
    print_at(2, 5, "PHASE  : 1/6 INIT   00  ", 0);

    unsigned int err_high = march_test_high();

    if (err_high != 0xFFFF) {
        print_at(2, 7, "STATUS : FAIL AT $", 1);
        print_hex16(20, 7, err_high);
        print_at(2, 9, "EXPECT : $", 0);
        print_hex8(12, 9, FAIL_EXP);
        print_at(2, 10, "READ   : $", 0);
        print_hex8(12, 10, FAIL_VAL);
        print_at(2, 11, "BADBITS: ", 1);
        print_bits(11, 11, FAIL_VAL ^ FAIL_EXP);
        print_at(11, 12, "76543210 = DD BIT", 0);
        print_at(2, 14, "PRESS ANY KEY FOR MENU", 0);
        wait_any_key();
        return;
    }

    print_at(2, 3, "RANGE  : $0000 - $7FFF", 0);
    print_at(2, 5, "PHASE  : COMPLETED      ", 0);
    print_at(2, 7, "STATUS : ALL 32KB OK!    ", 1);
    print_at(2, 12, "PRESS ANY KEY FOR MENU", 0);
    wait_any_key();
}
