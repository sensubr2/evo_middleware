//why this file??
//lots of string related functions are not available in visual studio
//hence borrowed from web.

#include <string.h>
#include <stdio.h>

#ifndef snprintf
#define snprintf _snprintf
#endif
char * strsep(char **sp, char *sep)
{
    char *p, *s;
    if (sp == NULL || *sp == NULL || **sp == '\0') return(NULL);
    s = *sp;
    p = s + strcspn(s, sep);
    if (*p != '\0') *p++ = '\0';
    *sp = p;
    return(s);
}
//borrowed from ixml
int strncasecmp (const char *s1, const char *s2, size_t n)
{
  int c1, c2;
  while (n > 0)
    {
      /* Use "unsigned char" to make the implementation 8-bit clean */
      c1 = *((unsigned char *)(s1++));
      if (c1 >= 'A' && c1 <= 'Z')
        c1 = c1 + ('a' - 'A');
      c2 = *((unsigned char *)(s2++));
      if (c2 >= 'A' && c2 <= 'Z')
        c2 = c2 + ('a' - 'A');
      if (c1 != c2)
        {
          return (c1 - c2);
        }
      if (c1 == '\0')
        {
          return 0;
        }
      --n;
    }
  return 0;
}
char *strcasestr(char *a, char *b)
    {
        size_t l;
        char f[3];

        snprintf(f, sizeof(f), "%c%c", tolower(*b), toupper(*b));
        for (l = strcspn(a, f); l != strlen(a); l += strcspn(a + l + 1, f) + 1)
            if (strncasecmp(a + l, b, strlen(b)) == 0)
                return(a + l);
        return(NULL);
    }