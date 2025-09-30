#if defined (_HAVE_LONG_LONG)
#include <nds/xstd_native64bit.h>
#else
#include <nds/xstd_noNative64bit.h>
#endif

#include <nds/xstore.h>
#if defined (_STORAGE_WIN32)
#include <nds/private_xstd.h> /* a supprimer tres vite */
#endif

#include <unistd.h>
#include <fcntl.h>
#if defined (_STORAGE_LINUX)
#include <linux/unistd.h>
#endif
#include <stdio.h>
#include <errno.h>

#ifdef	_HAVE_LONG_LONG
#if defined (_STORAGE_WIN32)
#define STORAGE_PRINTF_INT64(a) printf(" %d\n", a); 
#define STORAGE_PRINTF_UINT64(a) printf(" %u\n", a); 
#else
#define STORAGE_PRINTF_INT64(a) printf(" %lld\n", a); 
#define STORAGE_PRINTF_UINT64(a) printf(" %llu\n", a); 
#endif
#else
#define STORAGE_PRINTF_INT64(a) printf(" .high = %d, .low = %u\n", a.high, a.low);
#define STORAGE_PRINTF_UINT64(a) printf(" .high = %u, .low = %u\n", a.high, a.low);
#endif

int tst_xseek(void)
{
    int fd;
    xint64_t ret64;
    int i32ret;
    unsigned int u32ret;
    xint64_t a;
    xint64_t b;
    xint64_t c;
    xint64_t i64result;
    int32_t i32result;
    uint32_t u32result;
    xoff_t offset;
    xoff_t result;

#ifdef	_HAVE_LONG_LONG
    a = 0xffffffffffff;
    b = 0x2;
#else
    a.high = 0xffff;
    a.low = 0xffffffff;
    b.high = 0x0;
    b.low = 0x2;
#endif	
    printf("a =");
    STORAGE_PRINTF_INT64(a);
    printf("b =");
    STORAGE_PRINTF_INT64(b);

    fd = open("/tmp/toto.txt", O_CREAT|O_RDWR);
    if (fd > 0)
    {
#if defined(_HAVE_LONG_LONG)
        offset = 10;
#else
        offset = (xoff_t)i32_to_xint64_t(0, 10);
#endif
        i32ret = xseek(fd, offset, &result, SEEK_SET);
        if (i32ret == 0)
        {
            printf("xseek ok!!!\n");
            printf("xseek result =");
            STORAGE_PRINTF_INT64(result);
        }
        else
        {
            printf("xseek ko!!!\n");
        }
    }
    printf("/n");

    ret64 = xint64_t_add(&a, &b);
    printf("addition =");
    STORAGE_PRINTF_INT64(ret64);

    ret64 = xint64_t_sub(&a, &b);
    printf("soustraction =");
    STORAGE_PRINTF_INT64(ret64);

    ret64 = xint64_t_mult(&a, &b);
    printf("multiplication =");
    STORAGE_PRINTF_INT64(ret64);
    printf("multiplication =");
    STORAGE_PRINTF_UINT64(ret64);

    ret64 = xint64_t_div(&a, &b);
    printf("division =");
    STORAGE_PRINTF_INT64(ret64);

    i32ret = xint64_t_cmp(&a, &b);
    printf("compare = %d\n", i32ret);

    i32ret = xint64_t_high(&a);
    printf("xint64_t_high => i32ret = %d (0x%x)\n", i32ret, i32ret);

    u32ret = xint64_t_low(&a);
    printf("xint64_t_low => u32ret = %u (0x%x)\n", u32ret, u32ret);

    i32result = 0x2;
    u32result = 0xFFFFFFFF;
    ret64 = i32_to_xint64_t(i32result, u32result);
    printf("i32_to_xint64_t =");
    STORAGE_PRINTF_INT64(ret64);

    printf("\nConst and define\n");
    a = i64zero;
    printf("i64zero: a =");
    STORAGE_PRINTF_INT64(a);
    b = i64one;
    printf("i64one: b =");
    STORAGE_PRINTF_INT64(b);
    c = i64minus_one;
    printf("i64minus_one: c =");
    STORAGE_PRINTF_INT64(c);
    printf("\n");

    /* add one to minus_one */
    printf("IS_ZERO a = %d\n", IS_ZERO(&a));
    printf("IS_ONE a = %d\n", IS_ONE(&a));
    printf("IS_MINUS_ONE a = %d\n", IS_MINUS_ONE(&a));
    printf("\n");

    printf("IS_ZERO b = %d\n", IS_ZERO(&b));
    printf("IS_ONE b = %d\n", IS_ONE(&b));
    printf("IS_MINUS_ONE b = %d\n", IS_MINUS_ONE(&b));
    printf("\n");

    printf("IS_ZERO c = %d\n", IS_ZERO(&c));
    printf("IS_ONE c = %d\n", IS_ONE(&c));
    printf("IS_MINUS_ONE c = %d\n", IS_MINUS_ONE(&c));
    printf("\n");

    /* addition */
    i64result = xint64_t_add(&a, &b);
    printf("xint64_t_add(&a, &b) =");
    STORAGE_PRINTF_INT64(i64result);

    i64result = xint64_t_add(&a, &c);
    printf("xint64_t_add(&a, &c) =");
    STORAGE_PRINTF_INT64(i64result);

    i64result = xint64_t_add(&b, &c);
    printf("xint64_t_add(&b, &c) =");
    STORAGE_PRINTF_INT64(i64result);
    printf("\n");

    /* soustraction */
    i64result = xint64_t_sub(&a, &b);
    printf("xint64_t_sub(&a, &b) =");
    STORAGE_PRINTF_INT64(i64result);

    i64result = xint64_t_sub(&a, &c);
    printf("xint64_t_sub(&a, &c) =");
    STORAGE_PRINTF_INT64(i64result);

    i64result = xint64_t_sub(&b, &c);
    printf("xint64_t_sub(&b, &c) =");
    STORAGE_PRINTF_INT64(i64result);
    printf("\n");

    /* multiplication */
    i64result = xint64_t_mult(&a, &b);
    printf("xint64_t_mult(&a, &b) =");
    STORAGE_PRINTF_INT64(i64result);

    i64result = xint64_t_mult(&a, &c);
    printf("xint64_t_mult(&a, &c) =");
    STORAGE_PRINTF_INT64(i64result);

    i64result = xint64_t_mult(&b, &c);
    printf("xint64_t_mult(&b, &c) =");
    STORAGE_PRINTF_INT64(i64result);
    printf("\n");

    /* division */
    i64result = xint64_t_div(&a, &b);
    printf("xint64_t_div(&a, &b) =");
    STORAGE_PRINTF_INT64(i64result);

    i64result = xint64_t_div(&a, &c);
    printf("xint64_t_div(&a, &c) =");
    STORAGE_PRINTF_INT64(i64result);

    i64result = xint64_t_div(&b, &c);
    printf("xint64_t_div(&b, &c) =");
    STORAGE_PRINTF_INT64(i64result);
    printf("\n");

    printf("\n");
    return(0);
}
