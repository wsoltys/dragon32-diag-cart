#include "pia_test.h"
#include "hw.h"

/*
 * Test read/write capability of a 6821 PIA Data Direction Register (DDR).
 * Clears bit 2 of Control Register to access DDR, writes $55/$AA, then restores DDR & CR.
 */
static unsigned char test_pia_ddr(unsigned int data_addr, unsigned int ctrl_addr,
                                  unsigned char mask) {
    unsigned char *data_reg = (unsigned char *)data_addr;
    unsigned char *ctrl_reg = (unsigned char *)ctrl_addr;

    unsigned char orig_cr = *ctrl_reg;
    *ctrl_reg = orig_cr & 0xFB; /* Bit 2 = 0 -> select DDR */
    unsigned char orig_ddr = *data_reg;

    *data_reg = (0x55 & mask);
    unsigned char r1 = (*data_reg) & mask;

    *data_reg = (0xAA & mask);
    unsigned char r2 = (*data_reg) & mask;

    /* Restore original DDR and Control Register */
    *data_reg = orig_ddr;
    *ctrl_reg = orig_cr;

    return (r1 == (0x55 & mask) && r2 == (0xAA & mask)) ? 1 : 0;
}

/*
 * Count sync transitions on a PIA Control Register IRQ1 flag (Bit 7).
 * Reading the corresponding Data Register clears Bit 7.
 */
static unsigned int count_pia_sync(unsigned int data_addr, unsigned int ctrl_addr,
                                   unsigned char edge_mode, unsigned int timeout_loops) {
    unsigned char *data_reg = (unsigned char *)data_addr;
    unsigned char *ctrl_reg = (unsigned char *)ctrl_addr;

    unsigned char orig_cr = *ctrl_reg;
    /* Bit 2 = 1 (Data reg), Bit 0 = 0 (IRQ disabled), Bit 1 = edge select */
    *ctrl_reg = (orig_cr & 0xF8) | 0x04 | (edge_mode ? 0x02 : 0x00);

    /* Dummy read to clear pending IRQ1 flag */
    unsigned char dummy = *data_reg;
    (void)dummy;

    unsigned int pulses = 0;
    for (unsigned int i = 0; i < timeout_loops; i++) {
        if (*ctrl_reg & 0x80) {
            dummy = *data_reg;
            pulses++;
        }
    }

    *ctrl_reg = orig_cr;
    return pulses;
}

/*
 * Check if upper 32KB RAM ($8000-$FEFF) is populated via SAM Map Type 1 ($FFDF).
 * Copies a small 6809 routine into low RAM ($0300) first, because setting $FFDF
 * temporarily unmaps the cartridge ROM at $C000-$FEFF!
 */
static asm unsigned char detect_64k_ram(void) {
    asm {
        // Copy probe routine from ROM to $0300
        LEAX probe_start,PCR
        LDY #$0300
        LDB #48
copy_probe:
        LDA ,X+
        STA ,Y+
        DECB
        BNE copy_probe

        // Execute probe in low RAM ($0300), returns B = 1 if 64K, 0 if 32K
        JSR $0300
        TFR B,A
        CLRB
        TFR D,D
        RTS

probe_start:
        STA $FFDF           // Switch SAM to All-RAM mode (Map Type 1)
        LDX #$8000
        LDA ,X              // Save original byte at $8000
        PSHS A

        CLRB                // Default result = 0 (32KB)
        LDA #$55
        STA ,X
        CMPA ,X
        BNE probe_done
        LDA #$AA
        STA ,X
        CMPA ,X
        BNE probe_done
        LDB #$01            // Upper RAM verified -> 64KB!

probe_done:
        PULS A
        STA ,X              // Restore original byte
        STA $FFDE           // Switch SAM back to ROM/RAM mode (Map Type 0)
        RTS
probe_end:
    }
}

void run_pia_test(void) {
    clear_screen();
    print_at(4, 0, "DRAGON 32 PIA & SYNC TEST", 1);

    /* 1. Test PIA0 ($FF00-$FF03) & PIA1 ($FF20-$FF23) registers */
    unsigned char pia0_ok = test_pia_ddr(0xFF00, 0xFF01, 0xFF) &&
                            test_pia_ddr(0xFF02, 0xFF03, 0xFF);
    unsigned char pia1_ok = test_pia_ddr(0xFF20, 0xFF21, 0xFF) &&
                            test_pia_ddr(0xFF22, 0xFF23, 0xFF);

    /* Restore keyboard column lines to idle high */
    *((unsigned char *)0xFF02) = 0xFF;

    print_at(1, 2, "PIA0 ($FF00-03) : ", 0);
    print_at(19, 2, pia0_ok ? "OK  " : "FAIL", 1);

    print_at(1, 3, "PIA1 ($FF20-23) : ", 0);
    print_at(19, 3, pia1_ok ? "OK  " : "FAIL", 1);

    /* 2. Test HSYNC (15.625 kHz) on PIA0 CA1 ($FF01 Bit 7) */
    print_at(1, 5, "HSYNC (CA1)     : TESTING...", 0);
    unsigned int hsync_cnt = count_pia_sync(0xFF00, 0xFF01, 0, 8000);
    print_at(1, 5, "HSYNC (CA1)     : $          ", 0);
    print_hex16(20, 5, hsync_cnt);
    print_at(25, 5, (hsync_cnt > 100) ? "OK  " : "FAIL", 1);

    /* 3. Test VSYNC (50 Hz) on PIA0 CB1 ($FF03 Bit 7) */
    print_at(1, 6, "VSYNC (CB1)     : TESTING...", 0);
    unsigned int vsync_cnt = count_pia_sync(0xFF02, 0xFF03, 0, 30000);
    print_at(1, 6, "VSYNC (CB1)     : $          ", 0);
    print_hex16(20, 6, vsync_cnt);
    print_at(25, 6, (vsync_cnt >= 2 && vsync_cnt <= 250) ? "OK  " : "FAIL", 1);

    /* 4. Detect 32KB vs 64KB RAM via SAM Map Type 1 ($FFDF) */
    unsigned char is_64k = detect_64k_ram();
    print_at(1, 8, "DETECTED RAM    : ", 0);
    print_at(19, 8, is_64k ? "64KB (D64)" : "32KB (D32)", 1);

    /* Short failure hint box on screen */
    if (!pia0_ok || !pia1_ok) {
        print_at(1, 10, "HINT: CHECK 6821 PIA / SAM", 0);
    } else if (hsync_cnt <= 100 || vsync_cnt < 2) {
        print_at(1, 10, "HINT: CHECK 6847 VDG / CLK", 0);
    } else {
        print_at(1, 10, "ALL PIA & VDG SIGNALS GOOD", 0);
    }

    print_at(2, 14, "PRESS ANY KEY FOR MENU", 0);
    wait_any_key();
}
