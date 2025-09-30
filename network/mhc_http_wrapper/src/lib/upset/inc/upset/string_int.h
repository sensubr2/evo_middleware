#ifndef _UPSET_STRING_H
#define _UPSET_STRING_H

/*void *NDS_memchr (const void *s, unsigned char c, size_t n);*/ /* SHOULD BE !! */
void *NDS_memchr (const void *s, int c, size_t n);
int NDS_strcasecmp (const char *s1, const char *s2);
int NDS_strncasecmp (const char *s1, const char *s2, size_t n);
char *NDS_strdup (const char *s);
char *NDS_strrchr (const char *s, int c);
void *NDS_memmem(const void *haystack, size_t n, const void *needle, size_t m);
#endif
