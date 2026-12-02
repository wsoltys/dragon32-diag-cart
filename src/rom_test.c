#include "rom_test.h"
#include "hw.h"

/* Compute CRC-16 (CCITT polynomial 0x1021) over a memory range */
static unsigned int calc_crc16(unsigned int start_addr, unsigned int length) {
    unsigned int crc = 0xFFFF;
    unsigned char *ptr = (unsigned char *)start_addr;

    for (unsigned int i = 0; i < length; i++) {
        crc ^= ((unsigned int)(*ptr++) << 8);
        for (unsigned char b = 0; b < 8; b++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

/* Check if ROM block looks like dead/floating bus (all same byte or address echo) */
static unsigned char is_bus_dead(unsigned int start_addr, unsigned int length) {
    unsigned char *ptr = (unsigned char *)start_addr;
    unsigned char first = ptr[0];
    unsigned char all_same = 1;
    unsigned char addr_echo = 1;

    for (unsigned int i = 0; i < length; i++) {
        unsigned char val = ptr[i];
        if (val != first) all_same = 0;
        if (val != (unsigned char)((start_addr + i) >> 8)) addr_echo = 0;
        if (!all_same && !addr_echo) return 0;
    }
    return 1;
}

/* Search for ASCII substring in ROM banner area ($B400-$B5FF) */
static unsigned char rom_contains(const char *needle) {
    const char *haystack = (const char *)0xB400;
    for (unsigned int i = 0; i < 0x0200; i++) {
        unsigned char j = 0;
        while (needle[j] != 0 && haystack[i + j] == needle[j]) {
            j++;
        }
        if (needle[j] == 0) return 1;
    }
    return 0;
}

/* Identify ROM variant based on CRC-16 fingerprints and internal ROM signatures */
static const char *identify_rom(unsigned int crc_ic17, unsigned int crc_ic18,
                                unsigned char dead17, unsigned char dead18) {
    if (dead17 && dead18) return "NO ROM / BUS DEAD";
    if (dead17) return "IC17 ($8000) DEAD";
    if (dead18) return "IC18 ($A000) DEAD";

    /* 1. Official Dragon 32 UK/EU BASIC 1.0 (d32.rom) */
    if (crc_ic17 == 0x67E0 && crc_ic18 == 0xE227) {
        return "DRAGON 32 (BASIC 1.0)";
    }

    /* 2. Variants sharing the official IC18 ($E227) upper 8KB ROM */
    if (crc_ic18 == 0xE227) {
        if (rom_contains("64")) return "DRAGON 64 (32K MODE)";
        if (rom_contains("TANO")) return "TANO DRAGON (NTSC)";
        if (rom_contains("200")) return "DRAGON 200-E (ES)";
        return "D32/D64 COMPAT (IC18 OK)";
    }

    /* 3. Custom / Enhanced / Patched BASIC ROMs */
    if (rom_contains("ENHANCED")) return "DRAGON ENHANCED BASIC";
    if (rom_contains("DRAGON")) {
        if (rom_contains("64")) return "DRAGON 64 VARIANT";
        return "DRAGON 32 VARIANT";
    }
    if (rom_contains("MICROSOFT")) {
        return "COMPATIBLE BASIC ROM";
    }

    return "UNKNOWN / CORRUPT!";
}

void run_rom_test(void) {
    clear_screen();
    print_at(4, 0, "DRAGON 32 BASIC ROM TEST", 1);

    /* Ensure SAM Map Type = 0 ($FFDE) so BASIC ROMs are mapped at $8000-$BFFF */
    *((unsigned char *)0xFFDE) = 0;

    print_at(1, 2, "IC17 ($8000-$9FFF): TESTING...", 0);
    print_at(1, 4, "IC18 ($A000-$BFFF): WAITING...", 0);

    unsigned char dead17 = is_bus_dead(0x8000, 0x2000);
    unsigned int crc17 = calc_crc16(0x8000, 0x2000);

    print_at(1, 2, "IC17 ($8000-$9FFF): $          ", 0);
    print_hex16(22, 2, crc17);
    if (dead17) {
        print_at(27, 2, "BAD", 1);
    } else {
        print_at(27, 2, "OK", 1);
    }

    print_at(1, 4, "IC18 ($A000-$BFFF): TESTING...", 0);
    unsigned char dead18 = is_bus_dead(0xA000, 0x2000);
    unsigned int crc18 = calc_crc16(0xA000, 0x2000);

    print_at(1, 4, "IC18 ($A000-$BFFF): $          ", 0);
    print_hex16(22, 4, crc18);
    if (dead18) {
        print_at(27, 4, "BAD", 1);
    } else {
        print_at(27, 4, "OK", 1);
    }

    /* Combined 16KB CRC-16 ($8000-$BFFF) */
    unsigned int crc_all = calc_crc16(0x8000, 0x4000);
    print_at(1, 6, "FULL 16K CRC-16   : $", 0);
    print_hex16(22, 6, crc_all);

    /* Banner & Model Identification */
    const char *rom_id = identify_rom(crc17, crc18, dead17, dead18);
    print_at(1, 9, "DETECTED ROM:", 0);
    print_at(1, 10, rom_id, 1);

    /* Show IRQ and Reset vectors at $BFF8 and $BFFE */
    unsigned int irq_vec = *((unsigned int *)0xBFF8);
    unsigned int rst_vec = *((unsigned int *)0xBFFE);
    print_at(1, 12, "IRQ VEC: $", 0);
    print_hex16(11, 12, irq_vec);
    print_at(17, 12, "RST: $", 0);
    print_hex16(23, 12, rst_vec);

    print_at(2, 15, "PRESS ANY KEY FOR MENU", 0);
    wait_any_key();
}
