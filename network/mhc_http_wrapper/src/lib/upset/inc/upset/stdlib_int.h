#ifndef _UPSET_STDLIB_H
#define _UPSET_STDLIB_H

/* Returned by `div'.  */
typedef struct
  {
    int quot;                   /* Quotient.  */
    int rem;                    /* Remainder.  */
  } NDS_div_t;

NDS_div_t NDS_div(int, int);

void qsort(void *aa, size_t n, size_t es, int (*cmp)(const void *, const void *));

#endif
