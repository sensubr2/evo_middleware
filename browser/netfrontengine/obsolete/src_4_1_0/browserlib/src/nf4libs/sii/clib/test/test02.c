/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/clib.h>

SII_UT_TESTCASE(sii_nil) void
test_ac_isdigit(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isdigit;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isdigit(0x00));
    SII_UT_ASSERT(!sii_ac_isdigit(0x2f));
    SII_UT_ASSERT(sii_ac_isdigit(0x30)); /* '0' */
    SII_UT_ASSERT(sii_ac_isdigit(0x39)); /* '9' */
    SII_UT_ASSERT(!sii_ac_isdigit(0x3a));
    SII_UT_ASSERT(!sii_ac_isdigit(0xff));
    /*SII_UT_ASSERT(!sii_ac_isdigit(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isdigit(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x2f));
    SII_UT_ASSERT((*fp)(0x30)); /* '0' */
    SII_UT_ASSERT((*fp)(0x39)); /* '9' */
    SII_UT_ASSERT(!(*fp)(0x3a));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_isupper(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isupper;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isupper(0x00));
    SII_UT_ASSERT(!sii_ac_isupper(0x40));
    SII_UT_ASSERT(sii_ac_isupper(0x41)); /* 'A' */
    SII_UT_ASSERT(sii_ac_isupper(0x5a)); /* 'Z' */
    SII_UT_ASSERT(!sii_ac_isupper(0x5b));
    SII_UT_ASSERT(!sii_ac_isupper(0xff));
    /*SII_UT_ASSERT(!sii_ac_isupper(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isupper(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x40));
    SII_UT_ASSERT((*fp)(0x41)); /* 'A' */
    SII_UT_ASSERT((*fp)(0x5a)); /* 'Z' */
    SII_UT_ASSERT(!(*fp)(0x5b));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_islower(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_islower;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_islower(0x00));
    SII_UT_ASSERT(!sii_ac_islower(0x60));
    SII_UT_ASSERT(sii_ac_islower(0x61)); /* 'a' */
    SII_UT_ASSERT(sii_ac_islower(0x7a)); /* 'z' */
    SII_UT_ASSERT(!sii_ac_islower(0x7b));
    SII_UT_ASSERT(!sii_ac_islower(0xff));
    /*SII_UT_ASSERT(!sii_ac_islower(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_islower(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x60));
    SII_UT_ASSERT((*fp)(0x61)); /* 'a' */
    SII_UT_ASSERT((*fp)(0x7a)); /* 'z' */
    SII_UT_ASSERT(!(*fp)(0x7b));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_ispunct(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_ispunct;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_ispunct(0x00));
    SII_UT_ASSERT(!sii_ac_ispunct(0x20));
    SII_UT_ASSERT(sii_ac_ispunct(0x21)); /* '!' */
    SII_UT_ASSERT(sii_ac_ispunct(0x2f)); /* '/' */
    SII_UT_ASSERT(!sii_ac_ispunct(0x30));
    SII_UT_ASSERT(!sii_ac_ispunct(0x39));
    SII_UT_ASSERT(sii_ac_ispunct(0x3a)); /* ':' */
    SII_UT_ASSERT(sii_ac_ispunct(0x40)); /* '@' */
    SII_UT_ASSERT(!sii_ac_ispunct(0x41));
    SII_UT_ASSERT(!sii_ac_ispunct(0x5a));
    SII_UT_ASSERT(sii_ac_ispunct(0x5b)); /* '[' */
    SII_UT_ASSERT(sii_ac_ispunct(0x60)); /* '\'' */
    SII_UT_ASSERT(!sii_ac_ispunct(0x61));
    SII_UT_ASSERT(!sii_ac_ispunct(0x7a));
    SII_UT_ASSERT(sii_ac_ispunct(0x7b)); /* '{' */
    SII_UT_ASSERT(sii_ac_ispunct(0x7e)); /* '~' */
    SII_UT_ASSERT(!sii_ac_ispunct(0x7f));
    SII_UT_ASSERT(!sii_ac_ispunct(0xff));
    /*SII_UT_ASSERT(!sii_ac_ispunct(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_ispunct(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x20));
    SII_UT_ASSERT((*fp)(0x21)); /* '!' */
    SII_UT_ASSERT((*fp)(0x2f)); /* '/' */
    SII_UT_ASSERT(!(*fp)(0x30));
    SII_UT_ASSERT(!(*fp)(0x39));
    SII_UT_ASSERT((*fp)(0x3a)); /* ':' */
    SII_UT_ASSERT((*fp)(0x40)); /* '@' */
    SII_UT_ASSERT(!(*fp)(0x41));
    SII_UT_ASSERT(!(*fp)(0x5a));
    SII_UT_ASSERT((*fp)(0x5b)); /* '[' */
    SII_UT_ASSERT((*fp)(0x60)); /* '\'' */
    SII_UT_ASSERT(!(*fp)(0x61));
    SII_UT_ASSERT(!(*fp)(0x7a));
    SII_UT_ASSERT((*fp)(0x7b)); /* '{' */
    SII_UT_ASSERT((*fp)(0x7e)); /* '~' */
    SII_UT_ASSERT(!(*fp)(0x7f));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_isxdigit(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isxdigit;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isxdigit(0x00));
    SII_UT_ASSERT(!sii_ac_isxdigit(0x2f));
    SII_UT_ASSERT(sii_ac_isxdigit(0x30)); /* '0' */
    SII_UT_ASSERT(sii_ac_isxdigit(0x39)); /* '9' */
    SII_UT_ASSERT(!sii_ac_isxdigit(0x3a));
    SII_UT_ASSERT(!sii_ac_isxdigit(0x40));
    SII_UT_ASSERT(sii_ac_isxdigit(0x41)); /* 'A' */
    SII_UT_ASSERT(sii_ac_isxdigit(0x46)); /* 'F'' */
    SII_UT_ASSERT(!sii_ac_isxdigit(0x47));
    SII_UT_ASSERT(!sii_ac_isxdigit(0x60));
    SII_UT_ASSERT(sii_ac_isxdigit(0x61)); /* 'a' */
    SII_UT_ASSERT(sii_ac_isxdigit(0x66)); /* 'z' */
    SII_UT_ASSERT(!sii_ac_isxdigit(0x67));
    SII_UT_ASSERT(!sii_ac_isxdigit(0xff));
    /*SII_UT_ASSERT(!sii_ac_isxdigit(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isxdigit(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x2f));
    SII_UT_ASSERT((*fp)(0x30)); /* '0' */
    SII_UT_ASSERT((*fp)(0x39)); /* '9' */
    SII_UT_ASSERT(!(*fp)(0x3a));
    SII_UT_ASSERT(!(*fp)(0x40));
    SII_UT_ASSERT((*fp)(0x41)); /* 'A' */
    SII_UT_ASSERT((*fp)(0x46)); /* 'F'' */
    SII_UT_ASSERT(!(*fp)(0x47));
    SII_UT_ASSERT(!(*fp)(0x60));
    SII_UT_ASSERT((*fp)(0x61)); /* 'a' */
    SII_UT_ASSERT((*fp)(0x66)); /* 'z' */
    SII_UT_ASSERT(!(*fp)(0x67));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_isspace(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isspace;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isspace(0x00));
    SII_UT_ASSERT(!sii_ac_isspace(0x08));
    SII_UT_ASSERT(sii_ac_isspace(0x09)); /* HT */
    SII_UT_ASSERT(sii_ac_isspace(0x0d)); /* CR */
    SII_UT_ASSERT(!sii_ac_isspace(0x0e));
    SII_UT_ASSERT(!sii_ac_isspace(0x1f));
    SII_UT_ASSERT(sii_ac_isspace(0x20)); /* ' ' */
    SII_UT_ASSERT(!sii_ac_isspace(0x21));
    SII_UT_ASSERT(!sii_ac_isspace(0xff));
    /*SII_UT_ASSERT(!sii_ac_isspace(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isspace(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x08));
    SII_UT_ASSERT((*fp)(0x09)); /* HT */
    SII_UT_ASSERT((*fp)(0x0d)); /* CR */
    SII_UT_ASSERT(!(*fp)(0x0e));
    SII_UT_ASSERT(!(*fp)(0x1f));
    SII_UT_ASSERT((*fp)(0x20)); /* ' ' */
    SII_UT_ASSERT(!(*fp)(0x21));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_isalpha(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isalpha;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isalpha(0x00));
    SII_UT_ASSERT(!sii_ac_isalpha(0x40));
    SII_UT_ASSERT(sii_ac_isalpha(0x41)); /* 'A' */
    SII_UT_ASSERT(sii_ac_isalpha(0x5a)); /* 'Z' */
    SII_UT_ASSERT(!sii_ac_isalpha(0x5b));
    SII_UT_ASSERT(!sii_ac_isalpha(0x60));
    SII_UT_ASSERT(sii_ac_isalpha(0x61)); /* 'a' */
    SII_UT_ASSERT(sii_ac_isalpha(0x7a)); /* 'z' */
    SII_UT_ASSERT(!sii_ac_isalpha(0x7b));
    SII_UT_ASSERT(!sii_ac_isalpha(0xff));
    /*SII_UT_ASSERT(!sii_ac_isalpha(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isalpha(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x40));
    SII_UT_ASSERT((*fp)(0x41)); /* 'A' */
    SII_UT_ASSERT((*fp)(0x5a)); /* 'Z' */
    SII_UT_ASSERT(!(*fp)(0x5b));
    SII_UT_ASSERT(!(*fp)(0x60));
    SII_UT_ASSERT((*fp)(0x61)); /* 'a' */
    SII_UT_ASSERT((*fp)(0x7a)); /* 'z' */
    SII_UT_ASSERT(!(*fp)(0x7b));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_isalnum(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isalnum;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isalnum(0x00));
    SII_UT_ASSERT(!sii_ac_isalnum(0x2f));
    SII_UT_ASSERT(sii_ac_isalnum(0x30)); /* '0' */
    SII_UT_ASSERT(sii_ac_isalnum(0x39)); /* '9' */
    SII_UT_ASSERT(!sii_ac_isalnum(0x3a));
    SII_UT_ASSERT(!sii_ac_isalnum(0x40));
    SII_UT_ASSERT(sii_ac_isalnum(0x41)); /* 'A' */
    SII_UT_ASSERT(sii_ac_isalnum(0x5a)); /* 'Z' */
    SII_UT_ASSERT(!sii_ac_isalnum(0x5b));
    SII_UT_ASSERT(!sii_ac_isalnum(0x60));
    SII_UT_ASSERT(sii_ac_isalnum(0x61)); /* 'a' */
    SII_UT_ASSERT(sii_ac_isalnum(0x7a)); /* 'z' */
    SII_UT_ASSERT(!sii_ac_isalnum(0x7b));
    SII_UT_ASSERT(!sii_ac_isalnum(0xff));
    /*SII_UT_ASSERT(!sii_ac_isalnum(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isalnum(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x2f));
    SII_UT_ASSERT((*fp)(0x30)); /* '0' */
    SII_UT_ASSERT((*fp)(0x39)); /* '9' */
    SII_UT_ASSERT(!(*fp)(0x3a));
    SII_UT_ASSERT(!(*fp)(0x40));
    SII_UT_ASSERT((*fp)(0x41)); /* 'A' */
    SII_UT_ASSERT((*fp)(0x5a)); /* 'Z' */
    SII_UT_ASSERT(!(*fp)(0x5b));
    SII_UT_ASSERT(!(*fp)(0x60));
    SII_UT_ASSERT((*fp)(0x61)); /* 'a' */
    SII_UT_ASSERT((*fp)(0x7a)); /* 'z' */
    SII_UT_ASSERT(!(*fp)(0x7b));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_isgraph(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isgraph;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isgraph(0x00));
    SII_UT_ASSERT(!sii_ac_isgraph(0x20));
    SII_UT_ASSERT(sii_ac_isgraph(0x21)); /* '!' */
    SII_UT_ASSERT(sii_ac_isgraph(0x7e)); /* '~' */
    SII_UT_ASSERT(!sii_ac_isgraph(0x7f));
    SII_UT_ASSERT(!sii_ac_isgraph(0xff));
    /*SII_UT_ASSERT(!sii_ac_isgraph(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isgraph(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x20));
    SII_UT_ASSERT((*fp)(0x21)); /* '!' */
    SII_UT_ASSERT((*fp)(0x7e)); /* '~' */
    SII_UT_ASSERT(!(*fp)(0x7f));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_isprint(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isprint;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isprint(0x00));
    SII_UT_ASSERT(!sii_ac_isprint(0x1f));
    SII_UT_ASSERT(sii_ac_isprint(0x20)); /* ' ' */
    SII_UT_ASSERT(sii_ac_isprint(0x7e)); /* '~' */
    SII_UT_ASSERT(!sii_ac_isprint(0x7f));
    SII_UT_ASSERT(!sii_ac_isprint(0xff));
    /*SII_UT_ASSERT(!sii_ac_isprint(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isprint(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x1f));
    SII_UT_ASSERT((*fp)(0x20)); /* ' ' */
    SII_UT_ASSERT((*fp)(0x7e)); /* '~' */
    SII_UT_ASSERT(!(*fp)(0x7f));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_isblank(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_isblank;

    /* macro function */
    SII_UT_ASSERT(!sii_ac_isblank(0x00));
    SII_UT_ASSERT(!sii_ac_isblank(0x08));
    SII_UT_ASSERT(sii_ac_isblank(0x09)); /* TAB */
    SII_UT_ASSERT(!sii_ac_isblank(0x0a));
    SII_UT_ASSERT(!sii_ac_isblank(0x1f));
    SII_UT_ASSERT(sii_ac_isblank(0x20)); /* ' ' */
    SII_UT_ASSERT(!sii_ac_isblank(0x21));
    SII_UT_ASSERT(!sii_ac_isblank(0xff));
    /*SII_UT_ASSERT(!sii_ac_isblank(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_isblank(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT(!(*fp)(0x00));
    SII_UT_ASSERT(!(*fp)(0x08));
    SII_UT_ASSERT((*fp)(0x09)); /* TAB */
    SII_UT_ASSERT(!(*fp)(0x0a));
    SII_UT_ASSERT(!(*fp)(0x1f));
    SII_UT_ASSERT((*fp)(0x20)); /* ' ' */
    SII_UT_ASSERT(!(*fp)(0x21));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_iscntrl(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_iscntrl;

    /* macro function */
    SII_UT_ASSERT(sii_ac_iscntrl(0x00)); /* NUL */
    SII_UT_ASSERT(sii_ac_iscntrl(0x1f)); /* US */
    SII_UT_ASSERT(!sii_ac_iscntrl(0x20));
    SII_UT_ASSERT(!sii_ac_iscntrl(0x7e));
    SII_UT_ASSERT(sii_ac_iscntrl(0x7f)); /* DEL */
    SII_UT_ASSERT(sii_ac_iscntrl(0xff));
    /*SII_UT_ASSERT(!sii_ac_iscntrl(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_iscntrl(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT((*fp)(0x00)); /* NUL */
    SII_UT_ASSERT((*fp)(0x1f)); /* US */
    SII_UT_ASSERT(!(*fp)(0x20));
    SII_UT_ASSERT(!(*fp)(0x7e));
    SII_UT_ASSERT((*fp)(0x7f)); /* DEL */
    SII_UT_ASSERT((*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_iswhite(utFTestFixture *in_fixture)
{
    sii_ac_ctype_proc fp = sii_ac_iswhite;

    /* macro function */
    SII_UT_ASSERT(sii_ac_iswhite(0x00)); /* NUL */
    SII_UT_ASSERT(sii_ac_iswhite(0x20)); /* ' ' */
    SII_UT_ASSERT(!sii_ac_iswhite(0x21));
    SII_UT_ASSERT(!sii_ac_iswhite(0xff));
    /*SII_UT_ASSERT(!sii_ac_iswhite(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!sii_ac_iswhite(0x100));*/ /* NG:undefined */

    /* real function */
    SII_UT_ASSERT((*fp)(0x00)); /* NUL */
    SII_UT_ASSERT((*fp)(0x20)); /* ' ' */
    SII_UT_ASSERT(!(*fp)(0x21));
    SII_UT_ASSERT(!(*fp)(0xff));
    /*SII_UT_ASSERT(!(*fp)(-1));*/ /* NG:undefined */
    /*SII_UT_ASSERT(!(*fp)(0x100));*/ /* NG:undefined */
}


SII_UT_TESTCASE(sii_nil) void
test_ac_toupper(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(sii_ac_toupper(0x00) == 0x00);
    SII_UT_ASSERT(sii_ac_toupper(0x40) == 0x40);
    SII_UT_ASSERT(sii_ac_toupper(0x41) == 0x41); /* 'A' -> 'A' */
    SII_UT_ASSERT(sii_ac_toupper(0x5a) == 0x5a); /* 'Z' -> 'Z' */
    SII_UT_ASSERT(sii_ac_toupper(0x5b) == 0x5b);
    SII_UT_ASSERT(sii_ac_toupper(0x60) == 0x60);
    SII_UT_ASSERT(sii_ac_toupper(0x61) == 0x41); /* 'a' -> 'A' */
    SII_UT_ASSERT(sii_ac_toupper(0x7a) == 0x5a); /* 'z' -> 'Z' */
    SII_UT_ASSERT(sii_ac_toupper(0x7b) == 0x7b);
    SII_UT_ASSERT(sii_ac_toupper(0xff) == 0xff);
    /*SII_UT_ASSERT(sii_ac_toupper(-1) == -1);*/ /* NG:undefined */
    /*SII_UT_ASSERT(sii_ac_toupper(0x100) == 0x100);*/ /* NG:undefined */
}

SII_UT_TESTCASE(sii_nil) void
test_ac_tolower(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(sii_ac_tolower(0x00) == 0x00);
    SII_UT_ASSERT(sii_ac_tolower(0x40) == 0x40);
    SII_UT_ASSERT(sii_ac_tolower(0x41) == 0x61); /* 'A' -> 'a' */
    SII_UT_ASSERT(sii_ac_tolower(0x5a) == 0x7a); /* 'Z' -> 'z' */
    SII_UT_ASSERT(sii_ac_tolower(0x5b) == 0x5b);
    SII_UT_ASSERT(sii_ac_tolower(0x60) == 0x60);
    SII_UT_ASSERT(sii_ac_tolower(0x61) == 0x61); /* 'a' -> 'a' */
    SII_UT_ASSERT(sii_ac_tolower(0x7a) == 0x7a); /* 'z' -> 'z' */
    SII_UT_ASSERT(sii_ac_tolower(0x7b) == 0x7b);
    SII_UT_ASSERT(sii_ac_tolower(0xff) == 0xff);
    /*SII_UT_ASSERT(sii_ac_tolower(-1) == -1);*/ /* NG:undefined */
    /*SII_UT_ASSERT(sii_ac_tolower(0x100) == 0x100);*/ /* NG:undefined */
}
