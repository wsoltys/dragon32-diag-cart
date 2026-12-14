#ifndef HW_H
#define HW_H

void cartridge_header(void);
void clear_screen(void);
void print_at(unsigned char x, unsigned char y, const char *str, unsigned char invert);
void print_hex16(unsigned char x, unsigned char y, unsigned int val);
void print_hex8(unsigned char x, unsigned char y, unsigned char val);
unsigned char read_key_matrix(unsigned char col, unsigned char row);
void wait_any_key(void);
void delay(unsigned int count);

#endif /* HW_H */
