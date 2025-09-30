#ifndef _SETPORT_H_
#define _SETPORT_H_

#include <string.h>
#include "panos.h"

#define malloc_e(size)				 PANOS_Alloc((size))
#define zalloc_e(size)				 PANOS_CAlloc(1u, (size))

#define rg_error(SEVERITY, FMT, ARGS...) do { }while(0)

/*********************************** STRING FUNCS **************************/

char **setport_str_cpy(char **s, const char *str);

char *setport_u32toa(uint32_t num);

char *setport_itoa(int i);

void setport_bin_2_hex(char *hex, const uint8_t *bin, int binlen);

int setport_hex_2_bin(uint8_t *bin, int binlen, const char *hex);

int setport_hex2int(const char *str);

/* don't want rg_error redefined */
#define __MW_LOG_H__

#endif
