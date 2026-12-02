#include "diag.h"

unsigned int march_test_high(void) {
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

asm unsigned int march_test_low_asm(void) {
    asm {
        STS $7FFE           // Aktuellen Stack-Pointer S in $7FFE sichern
        LDS #$7FF0          // Stack temporär ins obere RAM legen

        // 1. Kompletten Stack- & Bildschirmspeicher ($0300 - $05FF) nach $7000 retten
        LDX #$0300
        LDY #$7000
m_low_save:
        LDD ,X++
        STD ,Y++
        CMPX #$0600
        BNE m_low_save

        // 2. March-C Phase 1: $0000 -> $05FF mit $00 füllen
        LDX #$0000
        CLRA
m_low_p1:
        STA ,X+
        CMPX #$0600
        BNE m_low_p1

        // 3. March-C Phase 2: Aufsteigend $00 prüfen -> $FF schreiben
        LDX #$0000
m_low_p2:
        LDA ,X
        CMPA #$00
        LBNE m_low_fail
        LDA #$FF
        STA ,X+
        CMPX #$0600
        BNE m_low_p2

        // 4. March-C Phase 3: Aufsteigend $FF prüfen -> $00 schreiben
        LDX #$0000
m_low_p3:
        LDA ,X
        CMPA #$FF
        LBNE m_low_fail
        CLRA
        STA ,X+
        CMPX #$0600
        BNE m_low_p3

        // 5. March-C Phase 4: Absteigend $00 prüfen -> $FF schreiben
        LDX #$0600
m_low_p4:
        LDA ,-X
        CMPA #$00
        LBNE m_low_fail
        LDA #$FF
        STA ,X
        CMPX #$0000
        BNE m_low_p4

        // 6. March-C Phase 5: Absteigend $FF prüfen -> $00 schreiben
        LDX #$0600
m_low_p5:
        LDA ,-X
        CMPA #$FF
        LBNE m_low_fail
        CLRA
        STA ,X
        CMPX #$0000
        BNE m_low_p5

        // 7. March-C Phase 6: Absteigend $00, $55, $AA prüfen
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
        // 8. Stack- & Bildschirminhalt ($7000 - $72FF) nach $0300 - $05FF zurückschreiben
        PSHS U
        LDX #$7000
        LDU #$0300
m_low_rest_loop:
        LDD ,X++
        STD ,U++
        CMPX #$7300
        BNE m_low_rest_loop
        PULS U

        LDS $7FFE           // Alten Stack-Pointer S wiederherstellen
        TFR Y,D             // Ergebnis ($FFFF oder Fehleradresse) nach D
    }
}

void wait_any_key(void) {
    delay(15000);
    while (1) {
        for (unsigned char c = 0; c < 8; c++) {
            for (unsigned char r = 0; r < 7; r++) {
                if (read_key_matrix(c, r)) {
                    delay(10000);
                    return;
                }
            }
        }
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

const char *get_key_label(unsigned char col, unsigned char row) {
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

void draw_key_in_grid(unsigned char col, unsigned char row, unsigned char pressed) {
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
    print_at(3, 14, "PRESS BREAK (ESC) FOR MENU", 0);

    for (unsigned char r = 0; r < 7; r++) {
        for (unsigned char c = 0; c < 8; c++) {
            draw_key_in_grid(c, r, 0);
        }
    }

    unsigned char last_code = 255;

    while (1) {
        if (read_key_matrix(2, 6)) {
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

