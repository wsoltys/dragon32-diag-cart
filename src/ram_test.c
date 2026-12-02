#include "ram_test.h"
#include "hw.h"

static unsigned int march_test_high(void) {
    unsigned int addr;
    unsigned char *mem;

    for (addr = 0x0600; addr <= 0x7FFF; addr++) {
        *((unsigned char *)addr) = 0x00;
    }

    print_at(11, 5, "2/6 UP   00->FF", 0);
    for (addr = 0x0600; addr <= 0x7FFF; addr++) {
        mem = (unsigned char *)addr;
        if (*mem != 0x00) return addr;
        *mem = 0xFF;
    }

    print_at(11, 5, "3/6 UP   FF->00", 0);
    for (addr = 0x0600; addr <= 0x7FFF; addr++) {
        mem = (unsigned char *)addr;
        if (*mem != 0xFF) return addr;
        *mem = 0x00;
    }

    print_at(11, 5, "4/6 DOWN 00->FF", 0);
    for (addr = 0x7FFF; ; addr--) {
        mem = (unsigned char *)addr;
        if (*mem != 0x00) return addr;
        *mem = 0xFF;
        if (addr == 0x0600) break;
    }

    print_at(11, 5, "5/6 DOWN FF->00", 0);
    for (addr = 0x7FFF; ; addr--) {
        mem = (unsigned char *)addr;
        if (*mem != 0xFF) return addr;
        *mem = 0x00;
        if (addr == 0x0600) break;
    }

    print_at(11, 5, "6/6 DATA 55/AA ", 0);
    for (addr = 0x7FFF; ; addr--) {
        mem = (unsigned char *)addr;
        if (*mem != 0x00) return addr;
        *mem = 0x55;
        if (*mem != 0x55) return addr;
        *mem = 0xAA;
        if (*mem != 0xAA) return addr;
        *mem = 0x00;
        if (addr == 0x0600) break;
    }

    return 0xFFFF;
}

static asm unsigned int march_test_low_asm(void) {
    asm {
        STS $7FFE           // Save current stack pointer S to $7FFE
        LDS #$7FF0          // Temporarily relocate stack to upper RAM

        // 1. Backup stack & video memory ($0300 - $05FF) to $7000
        LDX #$0300
        LDY #$7000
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
        TFR X,Y

m_low_restore:
        // 8. Restore stack & video contents ($7000 - $72FF) back to $0300 - $05FF
        PSHS U
        LDX #$7000
        LDU #$0300
m_low_rest_loop:
        LDD ,X++
        STD ,U++
        CMPX #$7300
        BNE m_low_rest_loop
        PULS U

        LDS $7FFE           // Restore original stack pointer S
        TFR Y,D             // Return result ($FFFF or error address) in D
    }
}

void run_ram_test(void) {
    clear_screen();
    print_at(5, 1, "DRAGON 32 MARCH-C TEST", 1);
    print_at(2, 3, "RANGE  : $0600 - $7FFF", 0);
    print_at(2, 5, "PHASE  : 1/6 INIT   00", 0);
    print_at(2, 7, "STATUS : RUNNING...", 0);

    unsigned int err_high = march_test_high();
    if (err_high != 0xFFFF) {
        print_at(2, 7, "STATUS : FAIL AT $", 1);
        print_hex16(20, 7, err_high);
        print_at(2, 12, "PRESS ANY KEY FOR MENU", 0);
        wait_any_key();
        return;
    }

    print_at(2, 3, "RANGE  : $0000 - $05FF", 0);
    print_at(2, 5, "PHASE  : LOW RAM + VIDEO", 0);
    delay(10000);

    unsigned int err_low = march_test_low_asm();

    print_at(2, 3, "RANGE  : $0000 - $7FFF", 0);
    print_at(2, 5, "PHASE  : COMPLETED      ", 0);

    if (err_low == 0xFFFF) {
        print_at(2, 7, "STATUS : ALL 32KB OK!   ", 1);
    } else {
        print_at(2, 7, "STATUS : FAIL AT $", 1);
        print_hex16(20, 7, err_low);
    }

    print_at(2, 12, "PRESS ANY KEY FOR MENU", 0);
    wait_any_key();
}
