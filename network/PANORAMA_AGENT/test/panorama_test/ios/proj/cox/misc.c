#include <string.h>

void  PANMW_MISC_GetUID(char *buf, unsigned int size);

void  PANMW_MISC_GetUID(char *buf, unsigned int size)
{
	memcpy(buf, "MACOSX_TARGET", strlen("MACOSX_TARGET"));
}

