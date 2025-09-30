#include <stdlib.h>
#include "set_port.h"
#include "str.h"

#define VAL2HEX(s) ((s) + ((s)>=10 ? 'a'-10 : '0'))

/*********************************** STRING FUNCS **************************/

char **setport_str_cpy(char **s, const char *str)
{
	char *tmp = *s;
	*s = strdup_null(str);
	PANOS_VFree(tmp);
	return s;
}

char *setport_u32toa(uint32_t num)
{
	static char num_str[16];

	snprintf(num_str, sizeof(num_str), "%u", num);
	return num_str;
}

char *setport_itoa(int num)
{
	static char ret[16];

	*ret = 0;
	snprintf(ret, sizeof(ret), "%d", num);
	return ret;
}

/* caller MUST make sure that the size of the hex is not smaller than
 * binlen*2+1.
 */
void setport_bin_2_hex(char *hex, const uint8_t *bin, int binlen)
{
	for (; binlen; bin++)
	{
	   *hex++ = VAL2HEX((uint8_t)(*bin>>4) & 0xfu);
	   *hex++ = VAL2HEX(*bin & 0xfu);
	   binlen--;
	}
	*hex = 0;
}

int setport_hex_2_bin(uint8_t *bin, int binlen, const char *hex)
{
	char tmp[3];
	int len = 0;

	tmp[2] = 0;
	while (*hex && *(hex+1) && binlen)
	{
	tmp[0] = *hex++;
	tmp[1] = *hex++;
	*bin++ = (uint8_t)strtol(tmp, NULL, 16);
	len++;
	binlen--;
	}
	return len;
}

int setport_hex2int(const char *str)
{
	return (int)strtol(str, NULL, 16);
}
