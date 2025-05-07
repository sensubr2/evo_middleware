#ifndef AMS_SYSTEM_H
#define AMS_SYSTEM_H

#include <stddef.h>

void AMS_Memset(void *target, char c, int length);
void AMS_Memcpy(void *target, void *source, int length);
int AMS_Sprintf(char *buffer, const char *format, ...);
size_t AMS_Strlen(const char *str);

#endif
