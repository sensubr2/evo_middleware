#ifndef _PORT_STDLIB_H_
#define _PORT_STDLIB_H_

#define NUMERIC_VALUE_INVALID   0xFFFFFFFF

uint32_t j_strtonum(char *instr, uint8_t base, char **last_ptr);
bool_t   j_is_space(char c);
char    *j_strstr(char *instr, char *substr);
char    *j_strdup(const char *str);
char    *j_numtostr(char *outstr, uint8_t base, uint32_t min_digits,
    uint32_t max_digits, uint32_t num);

#endif

