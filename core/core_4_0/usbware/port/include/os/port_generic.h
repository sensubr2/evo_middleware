/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_GENERIC_H_
#define _PORT_GENERIC_H_

void os_printf(const char *fmt, ...) CONFIG_DEBUG_ATTRIB_FIRST;
void os_panic(const char *fmt, ...) CONFIG_DEBUG_ATTRIB_FIRST;
void os_dprintf(const char *fmt, ...) CONFIG_DEBUG_ATTRIB_FIRST;

int_t os_memcmp(const void *s1, const void *s2, uint32_t n);
uint32_t os_strlcpy(char *dst, const char *src, uint32_t n);
int32_t os_sprintf(char *buf, const char *fmt, ...) CONFIG_DEBUG_ATTRIB_SECOND;
int32_t os_snprintf(char *buf, uint32_t size, const char *fmt, ...) CONFIG_DEBUG_ATTRIB_THIRD;
int_t os_strcmp(const char *s1, const char *s2);
int_t os_strncmp(const char *s1, const char *s2, const uint32_t n);
void *os_memset(void *b, int_t c, uint32_t len);
void *os_memcpy(void *out, const void *in, uint32_t n);
char *os_strcpy (char *dst, const char *src);
char *os_strncpy(char *dst, const char *src, uint32_t n);
uint32_t os_strlen(const char *str);

result_t os_port_init(void);
void os_port_uninit(void);

#endif

