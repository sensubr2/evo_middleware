/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/*#define MEASURING_TIME*/

#include <sii/unittest.h>
#include <sii/regexp.h>

static void
test_01(void)
{
    FRegExp *re;
    sii_int rc, start, end, i;
    sii_bool b;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    /* Test for empty pattern */

    sii_wchar p[] = {'\0'};
    sii_wchar s[] = {'a', 'b'};

    re = FPCRE_New(&bag, p, 0, FRegExp_FLAG_NONE, sii_nil, sii_nil);

    rc = FPCRE_Exec(re, s, SII_ARRAYSIZE(s), 0, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 1);
    b = FPCRE_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 0 && end - start == 0);
    b = FPCRE_MatchedOffset(re, 1, &start, &end);
    SII_UT_ASSERT(!b);

    rc = FPCRE_Exec(re, s, SII_ARRAYSIZE(s), 1, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 1);
    b = FPCRE_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 1 && end - start == 0);

    rc = FPCRE_Exec(re, s, SII_ARRAYSIZE(s), 2, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 1);
    b = FPCRE_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 2 && end - start == 0);

    rc = FPCRE_Exec(re, s, SII_ARRAYSIZE(s), 3, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 0);
    b = FPCRE_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(!b);

    FPCRE_Delete(re);

    re = FRegExp_New(&bag, p, 0, FRegExp_FLAG_NONE, sii_nil, sii_nil);

    rc = FRegExp_Exec(re, s, SII_ARRAYSIZE(s), 0, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 1);
    b = FRegExp_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 0 && end - start == 0);
    b = FRegExp_MatchedOffset(re, 1, &start, &end);
    SII_UT_ASSERT(!b);

    rc = FRegExp_Exec(re, s, SII_ARRAYSIZE(s), 1, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 1);
    b = FRegExp_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 1 && end - start == 0);

    rc = FRegExp_Exec(re, s, SII_ARRAYSIZE(s), 2, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 1);
    b = FRegExp_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 2 && end - start == 0);

    rc = FRegExp_Exec(re, s, SII_ARRAYSIZE(s), 3, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 0);
    b = FRegExp_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(!b);

    FRegExp_Delete(re);
}
{
    /* Test for jambalaya pattern */

    sii_char p0[] =
        "^\\0\\cA\\f\\n\\r\\t\\x02.\\d\\D\\s\\S\\w\\W[012][^012][a-c][^a-c][\\b]"\
        "\\s?\\s*\\s+[c]{3}[d]{2,3}[e]{2,}\\b,A\\B(A+)(?:b+)x(?=y)yx(?!y)z\\1"\
        "a (.*?) c";
    sii_char s0[] =
        "\x00\x01\x0c\x0a\x0d\x09\x02Z1A AA-03ad\x08"\
        " cccddee,AAbxyxzA"\
        "a b c a b c";
    sii_wchar p1[SII_ARRAYSIZE(p0) - 1];
    sii_wchar s1[SII_ARRAYSIZE(s0) - 1];

    for (i = 0; i < SII_ARRAYSIZE(p1); i++) {
        p1[i] = p0[i];
    }
    for (i = 0; i < SII_ARRAYSIZE(s1); i++) {
        s1[i] = s0[i];
    }


    re = FPCRE_New(&bag, p1, SII_ARRAYSIZE(p1), FRegExp_FLAG_NONE, sii_nil, sii_nil);
    rc = FPCRE_Exec(re, s1, SII_ARRAYSIZE(s1), 0, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 3);
    b = FPCRE_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 0 && end - start == 41);
    b = FPCRE_MatchedOffset(re, 1, &start, &end);
    SII_UT_ASSERT(b && start == 29 && end - start == 1);
    b = FPCRE_MatchedOffset(re, 2, &start, &end);
    SII_UT_ASSERT(b && start == 38 && end - start == 1);
    FPCRE_Delete(re);


    re = FRegExp_New(&bag, p1, SII_ARRAYSIZE(p1), FRegExp_FLAG_NONE, sii_nil, sii_nil);
    rc = FRegExp_Exec(re, s1, SII_ARRAYSIZE(s1), 0, FRegExp_FLAG_NONE);
    SII_UT_ASSERT(rc == 3);
    b = FRegExp_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 0 && end - start == 41);
    b = FRegExp_MatchedOffset(re, 1, &start, &end);
    SII_UT_ASSERT(b && start == 29 && end - start == 1);
    b = FRegExp_MatchedOffset(re, 2, &start, &end);
    SII_UT_ASSERT(b && start == 38 && end - start == 1);
    FRegExp_Delete(re);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

struct exec_result_ {
    sii_int rc;       /* -1:syntax error, 0:no match, 1>=:match(s) */
    sii_int v[10][2]; /* [][0]:start offset, [][1]:length */
};
typedef struct exec_result_ exec_result;

static sii_bool
exec_pcre(FBag *in_bag, sii_wchar *in_p, sii_int in_p_chars, sii_wchar *in_s, sii_int in_s_chars,
        sii_int in_flag, sii_int in_off, exec_result *in_res)
{
    FRegExp *re;
    sii_int rc, s, e, i;
    sii_int errorcode, erroroffset;

    re = FPCRE_New(in_bag, in_p, in_p_chars, in_flag, &errorcode, &erroroffset);
    if (re) {
        rc = FPCRE_Exec(re, in_s, in_s_chars, in_off, FRegExp_FLAG_NONE);
        if (rc > 0) {
            rc = FPCRE_MaxOffsets(re);
            if (in_res->rc != rc) {
                goto ERROR_EXIT;
            }
            for (i = 0; i < rc; i++) {
                if (FPCRE_MatchedOffset(re, i, &s, &e)) {
                    if (in_res->v[i][0] != s || in_res->v[i][1] != e - s) {
                        goto ERROR_EXIT;
                    }
                } else {
                    if (in_res->v[i][0] != -1 || in_res->v[i][1] != -1) {
                        goto ERROR_EXIT;
                    }
                }
            }
        } else if (rc == 0) {
            if (in_res->rc != 0) {
                goto ERROR_EXIT;
            }
        } else {
            goto ERROR_EXIT;
        }
        FPCRE_Delete(re);
    } else {
        if (in_res->rc != -1) {
            goto ERROR_EXIT;
        }
    }
    return sii_true;

ERROR_EXIT:
    if (re) {
        FPCRE_Delete(re);
    }
    return sii_false;
}

static sii_bool
exec_regexp(FBag *in_bag, sii_wchar *in_p, sii_int in_p_chars, sii_wchar *in_s, sii_int in_s_chars,
        sii_int in_flag, sii_int in_off, exec_result *in_res)
{
    FRegExp *re;
    sii_int rc, s, e, i;
    sii_int errorcode, erroroffset;

    re = FRegExp_New(in_bag, in_p, in_p_chars, in_flag, &errorcode, &erroroffset);
    if (re) {
        rc = FRegExp_Exec(re, in_s, in_s_chars, in_off, FRegExp_FLAG_NONE);
        if (rc > 0) {
            rc = FRegExp_MaxOffsets(re);
            if (in_res->rc != rc) {
                goto ERROR_EXIT;
            }
            for (i = 0; i < rc; i++) {
                if (FRegExp_MatchedOffset(re, i, &s, &e)) {
                    if (in_res->v[i][0] != s || in_res->v[i][1] != e - s) {
                        goto ERROR_EXIT;
                    }
                } else {
                    if (in_res->v[i][0] != -1 || in_res->v[i][1] != -1) {
                        goto ERROR_EXIT;
                    }
                }
            }
        } else if (rc == 0) {
            if (in_res->rc != 0) {
                goto ERROR_EXIT;
            }
        } else {
            goto ERROR_EXIT;
        }
        FRegExp_Delete(re);
    } else {
        if (in_res->rc != -1) {
            goto ERROR_EXIT;
        }
    }
    return sii_true;

ERROR_EXIT:
    if (re) {
        FRegExp_Delete(re);
    }
    return sii_false;
}

#define SET_RESULT_ERR(res) \
    ((res).rc = -1)
#define SET_RESULT_0(res) \
    ((res).rc = 0)
#define SET_RESULT_1(res,s0,n0) \
    ((res).rc = 1,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0))
#define SET_RESULT_2(res,s0,n0,s1,n1) \
    ((res).rc = 2,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0),\
    (res).v[1][0] = (s1), (res).v[1][1] = (n1))
#define SET_RESULT_3(res,s0,n0,s1,n1,s2,n2) \
    ((res).rc = 3,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0),\
    (res).v[1][0] = (s1), (res).v[1][1] = (n1),\
    (res).v[2][0] = (s2), (res).v[2][1] = (n2))
#define SET_RESULT_4(res,s0,n0,s1,n1,s2,n2,s3,n3) \
    ((res).rc = 4,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0),\
    (res).v[1][0] = (s1), (res).v[1][1] = (n1),\
    (res).v[2][0] = (s2), (res).v[2][1] = (n2),\
    (res).v[3][0] = (s3), (res).v[3][1] = (n3))
#define SET_RESULT_5(res,s0,n0,s1,n1,s2,n2,s3,n3,s4,n4) \
    ((res).rc = 5,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0),\
    (res).v[1][0] = (s1), (res).v[1][1] = (n1),\
    (res).v[2][0] = (s2), (res).v[2][1] = (n2),\
    (res).v[3][0] = (s3), (res).v[3][1] = (n3),\
    (res).v[4][0] = (s4), (res).v[4][1] = (n4))
#define SET_RESULT_6(res,s0,n0,s1,n1,s2,n2,s3,n3,s4,n4,s5,n5) \
    ((res).rc = 6,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0),\
    (res).v[1][0] = (s1), (res).v[1][1] = (n1),\
    (res).v[2][0] = (s2), (res).v[2][1] = (n2),\
    (res).v[3][0] = (s3), (res).v[3][1] = (n3),\
    (res).v[4][0] = (s4), (res).v[4][1] = (n4),\
    (res).v[5][0] = (s5), (res).v[5][1] = (n5))
#define SET_RESULT_7(res,s0,n0,s1,n1,s2,n2,s3,n3,s4,n4,s5,n5,s6,n6) \
    ((res).rc = 7,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0),\
    (res).v[1][0] = (s1), (res).v[1][1] = (n1),\
    (res).v[2][0] = (s2), (res).v[2][1] = (n2),\
    (res).v[3][0] = (s3), (res).v[3][1] = (n3),\
    (res).v[4][0] = (s4), (res).v[4][1] = (n4),\
    (res).v[5][0] = (s5), (res).v[5][1] = (n5),\
    (res).v[6][0] = (s6), (res).v[6][1] = (n6))
#define SET_RESULT_8(res,s0,n0,s1,n1,s2,n2,s3,n3,s4,n4,s5,n5,s6,n6,s7,n7) \
    ((res).rc = 8,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0),\
    (res).v[1][0] = (s1), (res).v[1][1] = (n1),\
    (res).v[2][0] = (s2), (res).v[2][1] = (n2),\
    (res).v[3][0] = (s3), (res).v[3][1] = (n3),\
    (res).v[4][0] = (s4), (res).v[4][1] = (n4),\
    (res).v[5][0] = (s5), (res).v[5][1] = (n5),\
    (res).v[6][0] = (s6), (res).v[6][1] = (n6),\
    (res).v[7][0] = (s7), (res).v[7][1] = (n7))
#define SET_RESULT_9(res,s0,n0,s1,n1,s2,n2,s3,n3,s4,n4,s5,n5,s6,n6,s7,n7,s8,n8) \
    ((res).rc = 9,\
    (res).v[0][0] = (s0), (res).v[0][1] = (n0),\
    (res).v[1][0] = (s1), (res).v[1][1] = (n1),\
    (res).v[2][0] = (s2), (res).v[2][1] = (n2),\
    (res).v[3][0] = (s3), (res).v[3][1] = (n3),\
    (res).v[4][0] = (s4), (res).v[4][1] = (n4),\
    (res).v[5][0] = (s5), (res).v[5][1] = (n5),\
    (res).v[6][0] = (s6), (res).v[6][1] = (n6),\
    (res).v[7][0] = (s7), (res).v[7][1] = (n7),\
    (res).v[8][0] = (s8), (res).v[8][1] = (n8))

#define EXEC_REGEXP(bag,p,s,flag,off,res) \
    SII_UT_ASSERT(exec_pcre((bag),(p),SII_ARRAYSIZE(p),(s),SII_ARRAYSIZE(s),(flag),(off),&(res)));\
    SII_UT_ASSERT(exec_regexp((bag),(p),SII_ARRAYSIZE(p),(s),SII_ARRAYSIZE(s),(flag),(off),&(res)))

static void
test_02(void)
{
    /* Test for functions */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p[] = {0x014c};
    sii_wchar s[] = {0x014d};

    /* Unicode caseless '\u014d'.match(/\u014c/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p, s, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p[] = {'\\', 'p', '{', 'L', '}'};
    sii_wchar s[] = {'a'};

    /* Unicode prop. 'a'.match(/\p{L}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p[] = {'(', 'a', '|', '(', 'z', ')', ')', '(', 'b', 'c', ')'};
    sii_wchar s[] = {'a', 'b', 'c'};

    /* captured empty substring 'abc'.match(/(a|(z))(bc)/) */
    SET_RESULT_4(r, 0,3, 0,1, -1,-1, 1,2);
    EXEC_REGEXP(&bag, p, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p[] = {'a', '(', '?', '#', ')', 'b'};
    sii_wchar s[] = {'a', 'b'};

    /* comment 'ab'.match(/a(?#)b/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p[] = {'\\', 'v'};
    sii_wchar s0[] = {'\v'};
    sii_wchar s1[] = {'\x0a'};

    /* '\\x0b'.match(/\\v/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p, s0, FRegExp_FLAG_NONE, 0, r);

    /* '\\x0a'.match(/\\v/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'\\', 'x', '1', 'a'};
    sii_wchar p1[] = {'\\', 'x', '1', 'z'};
    sii_wchar s0[] = {0x1a};
    sii_wchar s1[] = {'x', '1', 'z'};

    /* HexDigit escape '\x1a'.match(/\x1a/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* illegal HexDigit escape '\x1z'.match(/\x1z/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'\\', 'u', '0', '3', '1', 'a'};
    sii_wchar p1[] = {'\\', 'u', '3', '1', 'a', 'z'};
    sii_wchar s0[] = {0x031a};
    sii_wchar s1[] = {'u', '3', '1', 'a', 'z'};

    /* Unicode escape '\u031a'.match(/\u031a/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* illegal Unicode escape '\u31az'.match(/\u31az/) */
    SET_RESULT_1(r, 0,5);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'\\', 's', '+'};
    sii_wchar p1[] = {'\\', 'S'};
    sii_wchar p2[] = {'[', '\\', 's', ']', '+'};
    sii_wchar p3[] = {'[', '\\', 'S', ']'};
    sii_wchar p4[] = {'[', '^', '\\', 's', ']'};
    sii_wchar p5[] = {'[', '^', '\\', 'S', ']', '+'};
    sii_wchar s[] =
        {0x0009, 0x000a, 0x000b, 0x000c, 0x000d, 0x0020, 0x00a0, 0x1680,
         0x180e, 0x2000, 0x2001, 0x2002, 0x2003, 0x2004, 0x2005, 0x2006,
         0x2007, 0x2008, 0x2009, 0x200a, 0x200b, 0x2028, 0x2029, 0x202f,
         0x205f, 0x3000, 0xfeff, 0xfffe};

    /* '(ECMA-262 Whitespaces and Newlines)'.match(/\s+/) */
    SET_RESULT_1(r, 0,28);
    EXEC_REGEXP(&bag, p0, s, FRegExp_FLAG_NONE, 0, r);

    /* '(ECMA-262 Whitespaces and Newlines)'.match(/\S/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s, FRegExp_FLAG_NONE, 0, r);

    /* '(ECMA-262 Whitespaces and Newlines)'.match(/[\s]+/) */
    SET_RESULT_1(r, 0,28);
    EXEC_REGEXP(&bag, p2, s, FRegExp_FLAG_NONE, 0, r);

    /* '(ECMA-262 Whitespaces and Newlines)'.match(/[\S]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s, FRegExp_FLAG_NONE, 0, r);

    /* '(ECMA-262 Whitespaces and Newlines)'.match(/[^\s]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4, s, FRegExp_FLAG_NONE, 0, r);

    /* '(ECMA-262 Whitespaces and Newlines)'.match(/[^\S]+/) */
    SET_RESULT_1(r, 0,28);
    EXEC_REGEXP(&bag, p5, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p[] = {'a', '?'};
    sii_wchar s[] = {'b'};

    /* Empty match 'b'.match(/a?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] =
    {'a', ' ', 'b', ' ', '\\', '#', '#', 'c', '\r', '\n', ' ', '[', 'd', ' ', 'e', '#', ']', ' ', '+'};
    sii_wchar s0[] = {'a', ' ', 'b', ' ', '#', '#', 'c', '\r', '\n', ' ', '#', ' ', ' ', 'd'};
    sii_wchar s1[] = {'a', 'b', '#', 'd', 'e', ' ', '#'};

    /* EXTENDED 'a b ##c\r\n #  d'.match(/a b \##c\r\n [d e#] +/) */
    SET_RESULT_1(r, 0,13);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* EXTENDED 'a b ##c\r\n   *'.match(/a b \##c\r\n [d e#] +/x) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_EXTENDED, 0, r);

    /* EXTENDED 'ab#de #'.match(/a b \##c\r\n [d e#] +/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* EXTENDED 'ab#de #'.match(/a b \##c\r\n [d e#] +/x) */
    SET_RESULT_1(r, 0,7);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_EXTENDED, 0, r);
}
{
    sii_wchar p0[] = {'^', 'a'};
    sii_wchar p1[] = {'b', '.', '+', '^', 'a'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar s1[] = {'b', '\n', 'a'};
    sii_wchar s2[] = {'b', '\r', '\n', 'a'};

    /* CIRCUMFLEX SingleLine (MATCH) 'ab'.match(/^a/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* CIRCUMFLEX MultiLine (MATCH) 'ab'.match(/^a/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_MULTILINE, 0, r);

    /* CIRCUMFLEX SingleLine (NOMATCH) 'b\\na'.match(/^a/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* CIRCUMFLEX MultiLine (MATCH) 'b\\na'.match(/^a/) */
    SET_RESULT_1(r, 2,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_MULTILINE, 0, r);

    /* CIRCUMFLEX SingleLine (NOMATCH) 'b\\r\\na'.match(/^a/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_NONE, 0, r);

    /* CIRCUMFLEX MultiLine (MATCH) 'b\\r\\na'.match(/^a/) */
    SET_RESULT_1(r, 3,1);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_MULTILINE, 0, r);

    /* CIRCUMFLEX DOTALL SingleLine (NOMATCH) 'b\\na'.match(/b.+^a/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* CIRCUMFLEX DOTALL MultiLine (MATCH) 'b\\na'.match(/b.+^a/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_MULTILINE|FRegExp_FLAG_DOTALL, 0, r);

    /* CIRCUMFLEX DOTALL SingleLine (NOMATCH) 'b\\r\\na'.match(/b.+^a/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_DOTALL, 0, r);

    /* CIRCUMFLEX DOTALL MultiLine (MATCH) 'b\\r\\na'.match(/b.+^a/) */
    SET_RESULT_1(r, 0,4);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_MULTILINE|FRegExp_FLAG_DOTALL, 0, r);
}
{
    sii_wchar p0[] = {'a', '$'};
    sii_wchar p1[] = {'a', '$', '.', '+', 'b'};
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'a', '\n'};
    sii_wchar s2[] = {'a', '\r', '\n'};
    sii_wchar s3[] = {'a', '\n', 'b'};
    sii_wchar s4[] = {'a', '\r', '\n', 'b'};

    /* DOLLAR SingleLine (MATCH) 'a'.match(/a$/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* DOLLAR MultiLine (MATCH) 'a'.match(/a$/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_MULTILINE, 0, r);

    /* DOLLAR SingleLine (NOMATCH) 'a\n'.match(/a$/) */ /* Note that unlike Perl */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* DOLLAR MultiLine (MATCH) 'a\n'.match(/a$/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_MULTILINE, 0, r);

    /* DOLLAR SingleLine (NOMATCH) 'a\r\n'.match(/a$/) */ /* Note that unlike Perl */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_NONE, 0, r);

    /* DOLLAR MultiLine (MATCH) 'a\r\n'.match(/a$/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_MULTILINE, 0, r);

    /* DOLLAR SingleLine (NOMATCH) 'a\nb'.match(/a$/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s3, FRegExp_FLAG_NONE, 0, r);

    /* DOLLAR MultiLine (MATCH) 'a\nb'.match(/a$/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s3, FRegExp_FLAG_MULTILINE, 0, r);

    /* DOLLAR SingleLine (NOMATCH) 'a\r\nb'.match(/a$/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s4, FRegExp_FLAG_NONE, 0, r);

    /* DOLLAR MultiLine (MATCH) 'a\r\nb'.match(/a$/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s3, FRegExp_FLAG_MULTILINE, 0, r);

    /* DOLLAR DOTALL SingleLine (NOMATCH) 'a\nb'.match(/a$.+b/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_DOTALL, 0, r);

    /* DOLLAR DOTALL MultiLine (MATCH) 'a\nb'.match(/a$.+b/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_MULTILINE|FRegExp_FLAG_DOTALL, 0, r);

    /* DOLLAR DOTALL SingleLine (NOMATCH) 'a\r\nb'.match(/a$.+b/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s4, FRegExp_FLAG_DOTALL, 0, r);

    /* DOLLAR DOTALL MultiLine (MATCH) 'a\r\nb'.match(/a$.+b/) */
    SET_RESULT_1(r, 0,4);
    EXEC_REGEXP(&bag, p1, s4, FRegExp_FLAG_MULTILINE|FRegExp_FLAG_DOTALL, 0, r);
}
{
    sii_wchar p[] = {'\\', 'b', 'a', '\\', 'b'};
    sii_wchar s0[] = {0x0100, 'a', ' '};
    sii_wchar s1[] = {' ', 'a', 0x0100};
    sii_wchar s2[] = {'b', 'a', ' '};
    sii_wchar s3[] = {' ', 'a', 'b'};
    sii_wchar s4[] = {' ', 'a'};
    sii_wchar s5[] = {'a', ' '};

    /* \b (MATCH) '\\u0100a '.match(/\ba\b/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p, s0, FRegExp_FLAG_NONE, 0, r);

    /* \b (MATCH) ' a\u0100'.match(/\ba\b/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p, s1, FRegExp_FLAG_NONE, 0, r);

    /* \b (NOMATCH) 'ba '.match(/\\ba\\b/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s2, FRegExp_FLAG_NONE, 0, r);

    /* \b (NOMATCH) ' ab'.match(/\ba\b/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s3, FRegExp_FLAG_NONE, 0, r);

    /* \b (MATCH) ' a'.match(/\\ba\\b/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p, s4, FRegExp_FLAG_NONE, 0, r);

    /* \b (MATCH) 'a '.match(/\\ba\\b/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p, s5, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p[] = {'\\', 'B', 'a', '\\', 'B'};
    sii_wchar s0[] = {'b', 'a', 'c'};
    sii_wchar s1[] = {' ', 'a', 'c'};
    sii_wchar s2[] = {'b', 'a', ' '};
    sii_wchar s3[] = {0x0100, 'a', 'c'};
    sii_wchar s4[] = {'b', 'a', 0x0100};
    sii_wchar s5[] = {'a', 'c'};
    sii_wchar s6[] = {'b', 'a'};

    /* \B (MATCH) 'bac'.match(/\Ba\B/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p, s0, FRegExp_FLAG_NONE, 0, r);

    /* \B (NOMATCH) ' ac'.match(/\Ba\B/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s1, FRegExp_FLAG_NONE, 0, r);

    /* \B (NOMATCH) 'ba '.match(/\Ba\B/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s2, FRegExp_FLAG_NONE, 0, r);

    /* \B (NOMATCH) '\u0100ac'.match(/\Ba\B/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s3, FRegExp_FLAG_NONE, 0, r);

    /* \B (NOMATCH) 'ba\\u0100'.match(/\\Ba\\B/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s4, FRegExp_FLAG_NONE, 0, r);

    /* \B (NOMATCH) 'ac'.match(/\\Ba\\B/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s5, FRegExp_FLAG_NONE, 0, r);

    /* \B (NOMATCH) 'ba'.match(/\\Ba\\B/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s6, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p[] = {'.'};
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'\n'};
    sii_wchar s2[] = {'\r', '\n'};
    sii_wchar s3[] = {0x0100};
    sii_wchar s4[] = {0xd800, 0xdc00};

    /* DOT (MATCH) 'a'.match(/./) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p, s0, FRegExp_FLAG_NONE, 0, r);

    /* DOT (NOMATCH) '\n'.match(/./) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s1, FRegExp_FLAG_NONE, 0, r);

    /* DOT (NOMATCH) '\r\n'.match(/./) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s2, FRegExp_FLAG_NONE, 0, r);

    /* DOT DOTALL (MATCH) '\n'.match(/./) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* DOT DOTALL (MATCH) '\\r\\n'.match(/./) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p, s2, FRegExp_FLAG_DOTALL, 0, r);

    /* DOT (MATCH) '\\u0100'.match(/./) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p, s3, FRegExp_FLAG_DOTALL, 0, r);

    /* DOT (MATCH) '\\ud800\\udc00'.match(/./) */
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
    SET_RESULT_1(r, 0,2);
#else
    SET_RESULT_1(r, 0,1);
#endif
    EXEC_REGEXP(&bag, p, s4, FRegExp_FLAG_DOTALL, 0, r);
}
{
    sii_wchar p0[] = {'\\', 'd'};
    sii_wchar p1[] = {'\\', 'D'};
    sii_wchar s0[] = {'1'};
    sii_wchar s1[] = {'a'};

    /* \d (MATCH) '1'.match(/\d/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* \d (NOMATCH) 'a'.match(/\d/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* \D (NOMATCH) '1'.match(/\D/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* \D (MATCH) 'a'.match(/\D/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'\\', 'w'};
    sii_wchar p1[] = {'\\', 'W'};
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'-'};

    /* \w (MATCH) 'a'.match(/\w/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* \w (NOMATCH) '-'.match(/\w/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* \W (NOMATCH) 'a'.match(/\W/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* \W (MATCH) '-'.match(/\\W/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'\\', 's'};
    sii_wchar p1[] = {'\\', 'S'};
    sii_wchar s0[] = {' '};
    sii_wchar s1[] = {'a'};

    /* \s (MATCH) ' '.match(/\s/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* \s (NOMATCH) 'a'.match(/\\s/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* \S (NOMATCH) ' '.match(/\S/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* \S (MATCH) 'a'.match(/\\S/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', 'a', ')', '\\', '1'};
    sii_wchar p1[] = {'(', 0x014c, ')', '\\', '1'};
    sii_wchar s0[] = {'a', 'a'};
    sii_wchar s1[] = {'a', 'A'};
    sii_wchar s2[] = {0x014c, 0x014c};
    sii_wchar s3[] = {0x014c, 0x014d};

    /* BACK Ref (MATCH) 'aa'.match(/(a)\1/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* BACK Ref (NOMATCH) 'aA'.match(/(a)\1/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* BACK Ref CASSLESS (MATCH) 'aA'.match(/(a)\1/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* BACK Ref (MATCH) '\u014c\u014c'.match(/(\u014c)\1/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* BACK Ref (NOMATCH) '\u014c\u014d'.match(/(\u014c)\1/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_NONE, 0, r);

    /* BACK Ref CASELESS (MATCH) '\u014c\u014d'.match(/(\u014c)\1/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0[] = {'(', 'a', ')', '\\', '1', '?'};
    sii_wchar p1[] = {'(', 'a', ')', '\\', '1', '+'};
    sii_wchar p2[] = {'(', 'a', ')', '\\', '1', '*'};
    sii_wchar p3[] = {'(', 'a', ')', '\\', '1', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'(', 'a', ')', '\\', '1', '?', '?'};
    sii_wchar p5[] = {'(', 'a', ')', '\\', '1', '+', '?'};
    sii_wchar p6[] = {'(', 'a', ')', '\\', '1', '*', '?'};
    sii_wchar p7[] = {'(', 'a', ')', '\\', '1', '{', '2', ',', '4', '}', '?'};
    sii_wchar p8[] = {'(', 0x014c, ')', '\\', '1', '?'};
    sii_wchar p9[] = {'(', 0x014c, ')', '\\', '1', '+'};
    sii_wchar p10[] = {'(', 0x014c, ')', '\\', '1', '*'};
    sii_wchar p11[] = {'(', 0x014c, ')', '\\', '1', '{', '2', ',', '4', '}'};
    sii_wchar p12[] = {'(', 0x014c, ')', '\\', '1', '?', '?'};
    sii_wchar p13[] = {'(', 0x014c, ')', '\\', '1', '+', '?'};
    sii_wchar p14[] = {'(', 0x014c, ')', '\\', '1', '*', '?'};
    sii_wchar p15[] = {'(', 0x014c, ')', '\\', '1', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'a', 'a', 'a', 'a'};
    sii_wchar s1[] = {'a', 'A', 'A', 'A'};
    sii_wchar s2[] = {0x014c, 0x014c, 0x014c, 0x014c};
    sii_wchar s3[] = {0x014c, 0x014d, 0x014d, 0x014d};

    /* repeated BACK Ref (MATCH) 'aaaa'.match(/(a)\1?/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) 'aaaa'.match(/(a)\1+/) */
    SET_RESULT_2(r, 0,4, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) 'aaaa'.match(/(a)\1* /) */
    SET_RESULT_2(r, 0,4, 0,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) 'aaaa'.match(/(a)\1{2,4}/) */
    SET_RESULT_2(r, 0,4, 0,1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) 'aaaa'.match(/(a)\1??/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) 'aaaa'.match(/(a)\\1+?/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) 'aaaa'.match(/(a)\1*?/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) 'aaaa'.match(/(a)\\1{2,4}?/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (NOMATCH) 'AAAA'.match(/(a)\\1{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref CASELESS (MATCH) 'AAAA'.match(/(a)\1{2,4}/) */;
    SET_RESULT_2(r, 0,4, 0,1);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* BACK Ref (MATCH) '\u014c\u014c\u014c\u014c'.match(/(\u014c)\1?/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p8, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) '\u014c\u014c\u014c\u014c'.match(/(\u014c)\1+/) */
    SET_RESULT_2(r, 0,4, 0,1);
    EXEC_REGEXP(&bag, p9, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) '\u014c\u014c\u014c\u014c'.match(/(\u014c)\1* /) */
    SET_RESULT_2(r, 0,4, 0,1);
    EXEC_REGEXP(&bag, p10, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) '\u014c\u014c\u014c\u014c'.match(/(\u014c)\1{2,4}/) */
    SET_RESULT_2(r, 0,4, 0,1);
    EXEC_REGEXP(&bag, p11, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) '\u014c\u014c\u014c\u014c'.match(/(\u014c)\1??/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p12, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) '\u014c\u014c\u014c\u014c'.match(/(\u014c)\1+?/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p13, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) '\u014c\u014c\u014c\u014c'.match(/(\u014c)\1*?/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p14, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (MATCH) '\u014c\u014c\u014c\u014c'.match(/(\u014c)\1{2,4}?/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p15, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref (NOMATCH) '\u014d\u014d\u014d\u014d'.match(/(\u014c)\1{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p11, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated BACK Ref CASELESS (MATCH) '\u014d\u014d\u014d\u014d'.match(/(\u014c)\1{2,4}/) */
    SET_RESULT_2(r, 0,4, 0,1);
    EXEC_REGEXP(&bag, p11, s3, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0[] = {'[', 'a', 'b', 'c', ']'};
    sii_wchar p1[] = {'[', '0', '-', '9', ']'};
    sii_wchar p2[] = {'[', '\\', 'w', ']'};
    sii_wchar p3[] = {'[', '\\', 'W', ']'};
    sii_wchar p4[] = {'[', '^', '0', '-', '9', ']'};
    sii_wchar s0[] = {'b'};
    sii_wchar s1[] = {'B'};
    sii_wchar s2[] = {'5'};
    sii_wchar s3[] = {0x0100};

    /* CLASS (MATCH) 'b'.match(/[abc]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* CLASS (NOMATCH) 'B'.match(/[abc]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* CLASS CASELESS (MATCH) 'B'.match(/[abc]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* CLASS (MATCH) '5'.match(/[0-9]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* CLASS (NOMATCH) 'b'.match(/[0-9]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* CLASS CASELESS (MATCH) '5'.match(/[0-9]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_CASELESS, 0, r);

    /* CLASS (NOMATCH) '\\u0100'.match(/[0-9]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_NONE, 0, r);

    /* CLASS (MATCH) '\\u0100'.match(/[^0-9]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s3, FRegExp_FLAG_NONE, 0, r);

    /* CLASS (MATCH) 'b'.match(/[\w]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* CLASS (NOMATCH) 'b'.match(/[\W]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* CLASS (NOMATCH) '\u0100'.match(/[\w]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p2, s3, FRegExp_FLAG_NONE, 0, r);

    /* CLASS (MATCH) '\u0100'.match(/[\W]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s3, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', '\\', 'w', ']', '?'};
    sii_wchar p1[] = {'[', '\\', 'w', ']', '+'};
    sii_wchar p2[] = {'[', '\\', 'w', ']', '*'};
    sii_wchar p3[] = {'[', '\\', 'w', ']', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'[', '\\', 'w', ']', '?', '?'};
    sii_wchar p5[] = {'[', '\\', 'w', ']', '+', '?'};
    sii_wchar p6[] = {'[', '\\', 'w', ']', '*', '?'};
    sii_wchar p7[] = {'[', '\\', 'w', ']', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'a', 'b', 'c'};

    /* repeated CLASS (MATCH) 'abc'.match(/[\w]?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CLASS (MATCH) 'abc'.match(/[\w]+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CLASS (MATCH) 'abc'.match(/[\w]* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CLASS (MATCH) 'abc'.match(/[\w]{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CLASS (MATCH) 'abc'.match(/[\w]??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CLASS (MATCH) 'abc'.match(/[\w]+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CLASS (MATCH) 'abc'.match(/[\w]*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CLASS (MATCH) 'abc'.match(/[\w]{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', 0x014c, ']'};
    sii_wchar p1[] = {'[', '\\', 's', ']'};
    sii_wchar p2[] = {'[', '\\', 'S', ']'};
    sii_wchar p3[] = {'[', '^', '\\', 'S', ']'};
    sii_wchar s0[] = {0x014c};
    sii_wchar s1[] = {0x014d};
    sii_wchar s2[] = {0x3000};

    /* XCLASS (MATCH) '\u014c'.match(/[\u014c]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* XCLASS (NOMATCH) '\u014d'.match(/[\u014c]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* XCLASS CASELESS (MATCH) '\u014d'.match(/[\u014c]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* XCLASS (MATCH) '\u3000'.match(/[\s]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* XCLASS (NOMATCH) '\u3000'.match(/[\S]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    /* XCLASS (MATCH) '\u3000'.match(/[^\S]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', '\\', 's', ']', '?'};
    sii_wchar p1[] = {'[', '\\', 's', ']', '+'};
    sii_wchar p2[] = {'[', '\\', 's', ']', '*'};
    sii_wchar p3[] = {'[', '\\', 's', ']', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'[', '\\', 's', ']', '?', '?'};
    sii_wchar p5[] = {'[', '\\', 's', ']', '+', '?'};
    sii_wchar p6[] = {'[', '\\', 's', ']', '*', '?'};
    sii_wchar p7[] = {'[', '\\', 's', ']', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {0x3000, 0x3000, 0x3000};

    /* repeated XCLASS (MATCH) '\u3000\u3000\u3000'.match(/[\s]?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated XCLASS (MATCH) '\u3000\u3000\u3000'.match(/[\s]+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated XCLASS (MATCH) '\u3000\u3000\u3000'.match(/[\s]* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated XCLASS (MATCH) '\u3000\u3000\u3000'.match(/[\s]{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated XCLASS (MATCH) '\u3000\u3000\u3000'.match(/[\s]??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated XCLASS (MATCH) '\u3000\u3000\u3000'.match(/[\s]+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated XCLASS (MATCH) '\u3000\u3000\u3000'.match(/[\s]*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated XCLASS (MATCH) '\u3000\u3000\u3000'.match(/[\s]{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'a'};
    sii_wchar p1[] = {0x014c};
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'A'};
    sii_wchar s2[] = {0x014c};
    sii_wchar s3[] = {0x014d};

    /* CHAR (MATCH) 'a'.match(/a/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* CHAR (NOMATCH) 'A'.match(/a/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* CHAR CASELESS (MATCH) 'A'.match(/a/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* CHAR (MATCH) '\u014c'.match(/\u014c/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* CHAR (NOMATCH) '\u014d'.match(/\u014c/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_NONE, 0, r);

    /* CHAR CASELESS (MATCH) '\u014d'.match(/\u014c/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0[] = {'a', '?'};
    sii_wchar p1[] = {'a', '+'};
    sii_wchar p2[] = {'a', '*'};
    sii_wchar p3[] = {'a', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'a', '?', '?'};
    sii_wchar p5[] = {'a', '+', '?'};
    sii_wchar p6[] = {'a', '*', '?'};
    sii_wchar p7[] = {'a', '{', '2', ',', '4', '}', '?'};
    sii_wchar p8[] = {0x014c, '?'};
    sii_wchar p9[] = {0x014c, '+', };
    sii_wchar p10[] = {0x014c, '*'};
    sii_wchar p11[] = {0x014c, '{', '2', ',', '4', '}'};
    sii_wchar p12[] = {0x014c, '?', '?'};
    sii_wchar p13[] = {0x014c, '+', '?'};
    sii_wchar p14[] = {0x014c, '*', '?'};
    sii_wchar p15[] = {0x014c, '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'a', 'a', 'a'};
    sii_wchar s1[] = {'a', 'A', 'a'};
    sii_wchar s2[] = {0x014c, 0x014c, 0x014c};
    sii_wchar s3[] = {0x014c, 0x014d, 0x014c};

    /* repeated CHAR (MATCH) 'aaa'.match(/a?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) 'aaa'.match(/a+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) 'aaa'.match(/a* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) 'aaa'.match(/a{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) 'aaa'.match(/a??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) 'aaa'.match(/a+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) 'aaa'.match(/a*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) 'aaa'.match(/a{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (NOMATCH) 'aAa'.match(/a{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR CASELESS (MATCH) 'aAa'.match(/a{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* repeated CHAR (MATCH) '\u014c\u014c\u014c'.match(/\u014c?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p8, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) '\u014c\u014c\u014c'.match(/\u014c+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p9, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) '\u014c\u014c\u014c'.match(/\u014c* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p10, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) '\u014c\u014c\u014c'.match(/\u014c{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p11, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) '\u014c\u014c\u014c'.match(/\u014c??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p12, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) '\u014c\u014c\u014c'.match(/\u014c+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p13, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) '\u014c\u014c\u014c'.match(/\u014c*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p14, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (MATCH) '\u014c\u014c\u014c'.match(/\u014c{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p15, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR (NOMATCH) '\u014c\u014d\u014c'.match(/\u014c{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p11, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated CHAR CASELESS (MATCH) '\u014c\u014d\u014c'.match(/\u014c{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p11, s3, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0[] = {'[', 'a', ']'};
    sii_wchar p1[] = {'[', '^', 'a', ']'};
    sii_wchar p2[] = {'[', 0x014c, ']'};
    sii_wchar p3[] = {'[', '^', 0x014c, ']'};
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'A'};
    sii_wchar s2[] = {0x014c};
    sii_wchar s3[] = {0x014d};

    /* 1char CLASS (MATCH) 'a'.match(/[a]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS (NOMATCH) 'A'.match(/[a]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS CASELESS (MATCH) 'A'.match(/[a]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* 1char CLASS (NOMATCH) '\u014c'.match(/[a]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS (NOMATCH) 'a'.match(/[^a]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS (MATCH) 'A'.match(/[^a]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS CASELESS (NOMATCH) 'A'.match(/[^a]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* 1char CLASS (MATCH) '\u014c'.match(/[^a]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS (MATCH) '\u014c'.match(/[\u014c]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS (NOMATCH) '\u014d'.match(/[\u014c]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p2, s3, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS CASELESS (MATCH) '\u014d'.match(/[\u014c]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s3, FRegExp_FLAG_CASELESS, 0, r);

    /* 1char CLASS (NOMATCH) '\u014c'.match(/[^\u014c]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS (MATCH) '\u014d'.match(/[^\u014c]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s3, FRegExp_FLAG_NONE, 0, r);

    /* 1char CLASS CASELESS (NOMATCH) '\u014d'.match(/[^\u014c]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s3, FRegExp_FLAG_CASELESS, 0, r);

    /* 1char CLASS (MATCH) 'a'.match(/[^\u014c]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', '^', 'a', ']', '?'};
    sii_wchar p1[] = {'[', '^', 'a', ']', '+'};
    sii_wchar p2[] = {'[', '^', 'a', ']', '*'};
    sii_wchar p3[] = {'[', '^', 'a', ']', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'[', '^', 'a', ']', '?', '?'};
    sii_wchar p5[] = {'[', '^', 'a', ']', '+', '?'};
    sii_wchar p6[] = {'[', '^', 'a', ']', '*', '?'};
    sii_wchar p7[] = {'[', '^', 'a', ']', '{', '2', ',', '4', '}', '?'};
    sii_wchar p8[] = {'[', '^', 0x014c, ']', '?'};
    sii_wchar p9[] = {'[', '^', 0x014c, ']', '+'};
    sii_wchar p10[] = {'[', '^', 0x014c, ']', '*'};
    sii_wchar p11[] = {'[', '^', 0x014c, ']', '{', '2', ',', '4', '}'};
    sii_wchar p12[] = {'[', '^', 0x014c, ']', '?', '?'};
    sii_wchar p13[] = {'[', '^', 0x014c, ']', '+', '?'};
    sii_wchar p14[] = {'[', '^', 0x014c, ']', '*', '?'};
    sii_wchar p15[] = {'[', '^', 0x014c, ']', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'a', 'a', 'a'};
    sii_wchar s1[] = {'A', 'A', 'A'};
    sii_wchar s2[] = {0x014c, 0x014c, 0x014c};
    sii_wchar s3[] = {0x014d, 0x014d, 0x014d};

    /* repeated 1char negated CLASS (MATCH) 'aaa'.match(/[^a]?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (NOMATCH) 'aaa'.match(/[^a]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'aaa'.match(/[^a]* /) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (NOMATCH) 'aaa'.match(/[^a]{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'AAA'.match(/[^a]?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'AAA'.match(/[^a]+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'AAA'.match(/[^a]* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'AAA'.match(/[^a]{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS CASELESS (NOMATCH) 'AAA'.match(/[^a]{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014c\u014c\u014c'.match(/[^a]{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'aaa'.match(/[^a]??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (NOMATCH) 'aaa'.match(/[^a]+?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'aaa'.match(/[^a]*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (NOMATCH) 'aaa'.match(/[^a]{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'AAA'.match(/[^a]??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'AAA'.match(/[^a]+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'AAA'.match(/[^a]*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'AAA'.match(/[^a]{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS CASELESS (NOMATCH) 'AAA'.match(/[^a]{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014c\u014c\u014c'.match(/[^a]{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014c\u014c\u014c'.match(/[^\u014c]?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p8, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (NOMATCH) '\u014c\u014c\u014c'.match(/[^\u014c]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p9, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014c\u014c\u014c'.match(/[^\u014c]* /) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p10, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (NOMATCH) '\u014c\u014c\u014c'.match(/[^\u014c]{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p11, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014d\u014d\u014d'.match(/[^\u014c]?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p8, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014d\u014d\u014d'.match(/[^\u014c]+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p9, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014d\u014d\u014d'.match(/[^\u014c]* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p10, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014d\u014d\u014d'.match(/[^\u014c]{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p11, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS CASELESS (NOMATCH) '\u014d\u014d\u014d'.match(/[^\u014c]{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p11, s3, FRegExp_FLAG_CASELESS, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'aaa'.match(/[^\u014c]{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014c\u014c\u014c'.match(/[^\u014c]??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p12, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (NOMATCH) '\u014c\u014c\u014c'.match(/[^\u014c]+?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p13, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014c\u014c\u014c'.match(/[^\u014c]*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p14, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (NOMATCH) '\u014c\u014c\u014c'.match(/[^\u014c]{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p15, s2, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014d\u014d\u014d'.match(/[^\u014c]??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p12, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014d\u014d\u014d'.match(/[^\u014c]+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p13, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014d\u014d\u014d'.match(/[^\u014c]*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p14, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS (MATCH) '\u014d\u014d\u014d'.match(/[^\u014c]{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p15, s3, FRegExp_FLAG_NONE, 0, r);

    /* repeated 1char negated CLASS CASELESS (NOMATCH) '\u014d\u014d\u014d'.match(/[^\u014c]{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p15, s3, FRegExp_FLAG_CASELESS, 0, r);

    /* repeated 1char negated CLASS (MATCH) 'aaa'.match(/[^\u014c]{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p15, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'.', '?'};
    sii_wchar p1[] = {'.', '+'};
    sii_wchar p2[] = {'.', '*'};
    sii_wchar p3[] = {'.', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'.', '?', '?'};
    sii_wchar p5[] = {'.', '+', '?'};
    sii_wchar p6[] = {'.', '*', '?'};
    sii_wchar p7[] = {'.', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'a', 'a', 'a'};
    sii_wchar s1[] = {'\n', 'a', '\r', '\n', 'a', 0x014c, 0xd800, 0xdc00};

    /* repeated DOT (MATCH) 'aaa'.match(/.?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) 'aaa'.match(/.+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) 'aaa'.match(/.* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) 'aaa'.match(/.{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) 'aaa'.match(/.??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) 'aaa'.match(/.+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) 'aaa'.match(/.*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) 'aaa'.match(/.{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.+/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.* /) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.{2,4}/) */
    SET_RESULT_1(r, 4,4);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.+?/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.{2,4}?/) */
    SET_RESULT_1(r, 4,2);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated DOT DOTALL (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* repeated DOT DOTALL (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.+/) */
    SET_RESULT_1(r, 0,8);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* repeated DOT DOTALL (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.* /) */
    SET_RESULT_1(r, 0,8);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* repeated DOT DOTALL (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.{2,4}/) */
    SET_RESULT_1(r, 0,4);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* repeated DOT DOTALL (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* repeated DOT DOTALL (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* repeated DOT DOTALL (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s1, FRegExp_FLAG_DOTALL, 0, r);

    /* repeated DOT DOTALL (MATCH) '\na\r\na\u014c\ud800\udc00'.match(/.{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_DOTALL, 0, r);
}
{
    sii_wchar p0[] = {'\\', 'd', '?'};
    sii_wchar p1[] = {'\\', 'd', '+'};
    sii_wchar p2[] = {'\\', 'd', '*'};
    sii_wchar p3[] = {'\\', 'd', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'\\', 'd', '?', '?'};
    sii_wchar p5[] = {'\\', 'd', '+', '?'};
    sii_wchar p6[] = {'\\', 'd', '*', '?'};
    sii_wchar p7[] = {'\\', 'd', '{', '2', ',', '4', '}', '?'};
    sii_wchar p8[] = {'\\', 'D', '?'};
    sii_wchar p9[] = {'\\', 'D', '+'};
    sii_wchar p10[] = {'\\', 'D', '*'};
    sii_wchar p11[] = {'\\', 'D', '{', '2', ',', '4', '}'};
    sii_wchar p12[] = {'\\', 'D', '?', '?'};
    sii_wchar p13[] = {'\\', 'D', '+', '?'};
    sii_wchar p14[] = {'\\', 'D', '*', '?'};
    sii_wchar p15[] = {'\\', 'D', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'1', '2', '3'};
    sii_wchar s1[] = {'a', 0x014c, 'b'};

    /* repeated \d (MATCH) '123'.match(/\d?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (MATCH) '123'.match(/\d+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (MATCH) '123'.match(/\d* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (MATCH) '123'.match(/\d{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (MATCH) '123'.match(/\d??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (MATCH) '123'.match(/\d+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (MATCH) '123'.match(/\d*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (MATCH) '123'.match(/\d{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (NOMATCH) 'a\u014cb'.match(/\d{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \d (NOMATCH) 'a\u014cb'.match(/\d{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (MATCH) 'a\u014cb'.match(/\D?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p8, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (MATCH) 'a\u014cb'.match(/\D+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p9, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (MATCH) 'a\u014cb'.match(/\D* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p10, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (MATCH) 'a\u014cb'.match(/\D{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p11, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (MATCH) 'a\u014cb'.match(/\D??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p12, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (MATCH) 'a\u014cb'.match(/\D+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p13, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (MATCH) 'a\u014cb'.match(/\D*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p14, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (MATCH) 'a\u014cb'.match(/\D{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p15, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (NOMATCH) '123'.match(/\D{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \D (NOMATCH) '123'.match(/\D{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p15, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'\\', 'w', '?'};
    sii_wchar p1[] = {'\\', 'w', '+'};
    sii_wchar p2[] = {'\\', 'w', '*'};
    sii_wchar p3[] = {'\\', 'w', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'\\', 'w', '?', '?'};
    sii_wchar p5[] = {'\\', 'w', '+', '?'};
    sii_wchar p6[] = {'\\', 'w', '*', '?'};
    sii_wchar p7[] = {'\\', 'w', '{', '2', ',', '4', '}', '?'};
    sii_wchar p8[] = {'\\', 'W', '?'};
    sii_wchar p9[] = {'\\', 'W', '+'};
    sii_wchar p10[] = {'\\', 'W', '*'};
    sii_wchar p11[] = {'\\', 'W', '{', '2', ',', '4', '}'};
    sii_wchar p12[] = {'\\', 'W', '?', '?'};
    sii_wchar p13[] = {'\\', 'W', '+', '?'};
    sii_wchar p14[] = {'\\', 'W', '*', '?'};
    sii_wchar p15[] = {'\\', 'W', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'a', 'b', 'c'};
    sii_wchar s1[] = {',', 0x014c, '-'};

    /* repeated \w (MATCH) 'abc'.match(/\w?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (MATCH) 'abc'.match(/\w+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (MATCH) 'abc'.match(/\w* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (MATCH) 'abc'.match(/\w{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (MATCH) 'abc'.match(/\w??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (MATCH) 'abc'.match(/\w+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (MATCH) 'abc'.match(/\w*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (MATCH) 'abc'.match(/\w{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (NOMATCH) ',\u014c-'.match(/\w{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \w (NOMATCH) ',\u014c-'.match(/\w{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (MATCH) ',\u014c-'.match(/\W?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p8, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (MATCH) ',\u014c-'.match(/\W+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p9, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (MATCH) ',\u014c-'.match(/\W* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p10, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (MATCH) ',\u014c-'.match(/\W{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p11, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (MATCH) ',\u014c-'.match(/\W?\?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p12, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (MATCH) ',\u014c-'.match(/\W+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p13, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (MATCH) ',\u014c-'.match(/\W*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p14, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (MATCH) ',\u014c-'.match(/\W{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p15, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (NOMATCH) 'abc'.match(/\W{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \W (NOMATCH) 'abc'.match(/\W{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p15, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'\\', 's', '?'};
    sii_wchar p1[] = {'\\', 's', '+'};
    sii_wchar p2[] = {'\\', 's', '*'};
    sii_wchar p3[] = {'\\', 's', '{', '2', ',', '4', '}'};
    sii_wchar p4[] = {'\\', 's', '?', '?'};
    sii_wchar p5[] = {'\\', 's', '+', '?'};
    sii_wchar p6[] = {'\\', 's', '*', '?'};
    sii_wchar p7[] = {'\\', 's', '{', '2', ',', '4', '}', '?'};
    sii_wchar p8[] = {'\\', 'S', '?'};
    sii_wchar p9[] = {'\\', 'S', '+'};
    sii_wchar p10[] = {'\\', 'S', '*'};
    sii_wchar p11[] = {'\\', 'S', '{', '2', ',', '4', '}'};
    sii_wchar p12[] = {'\\', 'S', '?', '?'};
    sii_wchar p13[] = {'\\', 'S', '+', '?'};
    sii_wchar p14[] = {'\\', 'S', '*', '?'};
    sii_wchar p15[] = {'\\', 'S', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {' ', '\n', 0x3000};
    sii_wchar s1[] = {'a', 0x014c, 'b'};

    /* repeated \s (MATCH) ' \n\u3000'.match(/\s?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (MATCH) ' \n\u3000'.match(/\s+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (MATCH) ' \n\u3000'.match(/\s* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (MATCH) ' \n\u3000'.match(/\s{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (MATCH) ' \n\u3000'.match(/\s?\?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (MATCH) ' \n\u3000'.match(/\s+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (MATCH) ' \n\u3000'.match(/\s*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (MATCH) ' \n\u3000'.match(/\s{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (NOMATCH) 'a\u014cb'.match(/\s{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \s (NOMATCH) 'a\u014cb'.match(/\s{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (MATCH) 'a\u014cb'.match(/\S?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p8, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (MATCH) 'a\u014cb'.match(/\S+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p9, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (MATCH) 'a\u014cb'.match(/\S* /) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p10, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (MATCH) 'a\u014cb'.match(/\S{2,4}/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p11, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (MATCH) 'a\u014cb'.match(/\S??/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p12, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (MATCH) 'a\u014cb'.match(/\S+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p13, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (MATCH) 'a\u014cb'.match(/\S*?/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p14, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (MATCH) 'a\u014cb'.match(/\S{2,4}?/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p15, s1, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (NOMATCH) ' \n\u3000'.match(/\S{2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* repeated \S (NOMATCH) ' \n\u3000'.match(/\S{2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p15, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'\\', 'd', '?', 'b'};
    sii_wchar s0[] = {'1', '2', 'b'};
    sii_wchar s1[] = {'1', 'b'};

    /* maximizing repeated TYPE (MATCH) '12b'.match(/\d?b/) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* maximizing repeated TYPE (MATCH) '1b'.match(/\d?b/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', 'a', ')', '\\', '1', '?', 'b'};
    sii_wchar s0[] = {'a', 'a', 'a', 'b'};
    sii_wchar s1[] = {'a', 'a', 'b'};

    /* maximizing repeated BACK Ref (MATCH) 'aaab'.match(/(a)\1?b/) */
    SET_RESULT_2(r, 1,3, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* maximizing repeated BACK Ref (MATCH) 'aab'.match(/(a)\1?b/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', 'a', 'b', ']', '?', 'c'};
    sii_wchar s0[] = {'a', 'b', 'c'};
    sii_wchar s1[] = {'a', 'c'};

    /* maximizing repeated CLASS (MATCH) 'abc'.match(/[ab]?c/) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* maximizing repeated CLASS (MATCH) 'ac'.match(/[ab]?c/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', '\\', 's', ']', '?', 'a'};
    sii_wchar s0[] = {' ', ' ', 'a'};
    sii_wchar s1[] = {' ', 'a'};

    /* maximizing repeated XCLASS (MATCH) '  a'.match(/[\s]?a/) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* maximizing repeated XCLASS (MATCH) ' a'.match(/[\s]?a/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'a', '?', 'b'};
    sii_wchar s0[] = {'a', 'a', 'b'};
    sii_wchar s1[] = {'a', 'b'};

    /* maximizing repeated CHAR (MATCH) 'aab'.match(/a?b/) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* maximizing repeated CHAR (MATCH) 'ab'.match(/a?b/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', '^', 'a', ']', '?', 'c'};
    sii_wchar s0[] = {'b', 'b', 'c'};
    sii_wchar s1[] = {'b', 'c'};

    /* maximizing repeated NOT CHAR (MATCH) 'bbc'.match(/[^a]?c/) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* maximizing repeated NOT CHAR (MATCH) 'bc'.match(/[^a]?c/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'a', '(', '?', '!', '0', '|', '1', ')', '\\', 'd'};
    sii_wchar s0[] = {'a', '0'};
    sii_wchar s1[] = {'a', '1'};
    sii_wchar s2[] = {'a', '2'};

    /* OP_ASSERT_NOT 'a0'.match(/a(?!0|1)\d/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* OP_ASSERT_NOT 'a1'.match(/a(?!0|1)\d/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* OP_ASSERT_NOT 'a2'.match(/a(?!0|1)\d/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', 'a', '-', 0x00ff, ']'};
    sii_wchar s0[] = {'A'};
    sii_wchar s1[] = {0x00ff};
    sii_wchar s2[] = {0x0177};
    sii_wchar s3[] = {0x0178};

    /* CLASS RANGE  'A'.match(/[a-\u00ff]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* CLASS RANGE CASELESS 'A'.match(/[a-\u00ff]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* CLASS RANGE CASELESS '\u00ff'.match(/[a-\u00ff]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* CLASS RANGE CASELESS '\u0177'.match(/[a-\u00ff]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_CASELESS, 0, r);

    /* CLASS RANGE CASELESS '\u0178'.match(/[a-\u00ff]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s3, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0[] = {'(', '\\', 'w', ')', '{', '0', '}'};
    sii_wchar p1[] = {'(', '\\', 'w', ')', '{', '1', '}'};
    sii_wchar p2[] = {'(', '\\', 'w', ')', '{', '2', '}'};
    sii_wchar p3[] = {'(', '\\', 'w', ')', '{', '0', ',', '}'};
    sii_wchar p4[] = {'(', '\\', 'w', ')', '{', '1', ',', '}'};
    sii_wchar p5[] = {'(', '\\', 'w', ')', '{', '2', ',', '}'};
    sii_wchar p6[] = {'(', '\\', 'w', ')', '{', '0', ',', '1', '}'};
    sii_wchar p7[] = {'(', '\\', 'w', ')', '{', '1', ',', '2', '}'};
    sii_wchar p8[] = {'(', '\\', 'w', ')', '{', '2', ',', '3', '}'};
    sii_wchar p9[] = {'(', '\\', 'w', ')', '{', '0', ',', '2', '}'};
    sii_wchar p10[] = {'(', '\\', 'w', ')', '{', '0', '}', '?'};
    sii_wchar p11[] = {'(', '\\', 'w', ')', '{', '1', '}', '?'};
    sii_wchar p12[] = {'(', '\\', 'w', ')', '{', '2', '}', '?'};
    sii_wchar p13[] = {'(', '\\', 'w', ')', '{', '0', ',', '}', '?'};
    sii_wchar p14[] = {'(', '\\', 'w', ')', '{', '1', ',', '}', '?'};
    sii_wchar p15[] = {'(', '\\', 'w', ')', '{', '2', ',', '}', '?'};
    sii_wchar p16[] = {'(', '\\', 'w', ')', '{', '0', ',', '1', '}', '?'};
    sii_wchar p17[] = {'(', '\\', 'w', ')', '{', '1', ',', '2', '}', '?'};
    sii_wchar p18[] = {'(', '\\', 'w', ')', '{', '2', ',', '3', '}', '?'};
    sii_wchar p19[] = {'(', '\\', 'w', ')', '{', '0', ',', '2', '}', '?'};
    sii_wchar s0[] = {'a', 'b', 'c'};

    /* repearted BRACKET  'abc'.match(/(\w){0}/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){1}/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){2}/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){0,}/) */
    SET_RESULT_2(r, 0,3, 2,1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){1,}/) */
    SET_RESULT_2(r, 0,3, 2,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){2,}/) */
    SET_RESULT_2(r, 0,3, 2,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){0,1}/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){1,2}/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){2,3}/) */
    SET_RESULT_2(r, 0,3, 2,1);
    EXEC_REGEXP(&bag, p8, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){0,2}/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p9, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){0}?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p10, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){1}?/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){2}?/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p12, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){0,}?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p13, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){1,}?/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p14, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){2,}?/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p15, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){0,1}?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p16, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){1,2}?/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p17, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){2,3}?/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p18, s0, FRegExp_FLAG_NONE, 0, r);

    /* repearted BRACKET  'abc'.match(/(\w){0,2}?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p19, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', 'a', ')', '(', '\\', 'w', ')', '{', '0', '}', '(', 'b', ')'};
    sii_wchar p1[] = {'(', 'a', ')', '(', '\\', 'w', ')', '{', '0', ',', '}', '?', '(', 'b', ')'};
    sii_wchar p2[] = {'(', 'a', ')', '(', '\\', 'w', ')', '{', '0', ',', '1', '}', '?', '(', 'b', ')'};
    sii_wchar p3[] = {'(', 'a', ')', '(', '\\', 'w', ')', '{', '0', ',', '2', '}', '?', '(', 'b', ')'};
    sii_wchar p4[] = {'(', 'a', ')', '(', '\\', 'w', ')', '?', '?', '(', 'b', ')'};
    sii_wchar p5[] = {'(', 'a', ')', '(', '\\', 'w', ')', '*', '?', '(', 'b', ')'};
    sii_wchar s0[] = {'a', 'b', 'c'};

    /* 0 repearted BRACKET  'abc'.match(/(a)(\w){0}(b)/) */
    SET_RESULT_4(r, 0,2, 0,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 0 repearted BRACKET  'abc'.match(/(a)(\w){0,}?(b)/) */
    SET_RESULT_4(r, 0,2, 0,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 0 repearted BRACKET  'abc'.match(/(a)(\w){0,1}?(b)/) */
    SET_RESULT_4(r, 0,2, 0,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 0 repearted BRACKET  'abc'.match(/(a)(\w){0,2}?(b)/) */
    SET_RESULT_4(r, 0,2, 0,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 0 repearted BRACKET  'abc'.match(/(a)(\w)??(b)/) */
    SET_RESULT_4(r, 0,2, 0,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 0 repearted BRACKET  'abc'.match(/(a)(\w)*?(b)/) */
    SET_RESULT_4(r, 0,2, 0,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', 'a', '-', 'z', ']', '+'};
    sii_wchar p1[] = {'[', 'A', '-', 'Z', ']', '+'};
    sii_wchar s0[] = {'A', 'a'};

    /* caseless range CLASS 'Aa'.match(/[a-z]+/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* caseless range CLASS 'Aa'.match(/[a-z]+/i) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* caseless range CLASS 'Aa'.match(/[A-Z]+/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* caseless range CLASS 'Aa'.match(/[A-Z]+/i) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0[] = {'[', 0x00c0, '-', 0x00d6, ']', '+'}; /* Uppercase */
    sii_wchar p1[] = {'[', 0x00e0, '-', 0x00f6, ']', '+'}; /* Lowercase */
    sii_wchar p2[] = {'[', 0x0101, '-', 0x0103, ']', '+'}; /* Lowercase0,Uppercase1,Lowercase1 */
    sii_wchar p3[] = {'[', 0x0100, '-', 0x0102, ']', '+'}; /* Uppercase0,Lowercase0,Uppercase1 */
    sii_wchar s0[] = {0x00bf, 0x00c0, 0x00d6, 0x00d7};
    sii_wchar s1[] = {0x00df, 0x00e0, 0x00f6, 0x00f7};
    sii_wchar s2[] = {0x00ff, 0x0100, 0x0101, 0x0102, 0x0103, 0x0104};

    /* caseless range CLASS '\u00bf\u00c0\u00d6\u00d7'.match(/[\u00c0-\u00d6]+/) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* caseless range CLASS '\u00bf\u00c0\u00d6\u00d7'.match(/[\u00c0-\u00d6]+/i) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* caseless range CLASS '\u00df\u00e0\u00f6\u00f7'.match(/[\u00c0-\u00d6]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* caseless range CLASS '\u00df\u00e0\u00f6\u00f7'.match(/[\u00c0-\u00d6]+/i) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* caseless range CLASS '\u00bf\u00c0\u00d6\u00d7'.match(/[\u00e0-\u00f6]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* caseless range CLASS '\u00bf\u00c0\u00d6\u00d7'.match(/[\u00e0-\u00f6]+/i) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* caseless range CLASS '\u00df\u00e0\u00f6\u00f7'.match(/[\u00e0-\u00f6]+/) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* caseless range CLASS '\u00df\u00e0\u00f6\u00f7'.match(/[\u00e0-\u00f6]+/i) */
    SET_RESULT_1(r, 1,2);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* caseless range CLASS '\u00ff\u0100\u0101\u0102\u0103\u0104'.match(/[\u0101-\u0103]+/) */
    SET_RESULT_1(r, 2,3);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    /* caseless range CLASS '\u00ff\u0100\u0101\u0102\u0103\u0104'.match(/[\u0101-\u0103]+/i) */
    SET_RESULT_1(r, 1,4);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_CASELESS, 0, r);

    /* caseless range CLASS '\u00ff\u0100\u0101\u0102\u0103\u0104'.match(/[\u0100-\u0102]+/) */
    SET_RESULT_1(r, 1,3);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);

    /* caseless range CLASS '\u00ff\u0100\u0101\u0102\u0103\u0104'.match(/[\u0100-\u0102]+/i) */
    SET_RESULT_1(r, 1,4);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0[] = {'I', '+', 'S', '+'};
    sii_wchar p1[] = {'[', 'I', 'S', ']', '+'};
    sii_wchar p2[] = {'[', '^', 'I', 'S', ']', '+'};
    sii_wchar p3[] = {'[', '\\', 'w', ']', '+'};
    sii_wchar p4[] = {'[', '^', '\\', 'w', ']', '+'};
    sii_wchar p5[] = {'[', '\\', 'W', ']', '+'};
    sii_wchar p6[] = {'[', '^', '\\', 'W', ']', '+'};
    sii_wchar s0[] = {0x0131, 0x017f};

    /* Unicode case conversion '\u0131\u017f'.match(/I+S+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/(I+S+/i) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[IS]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[IS]+/i) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[^IS]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[^IS]+/i) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[\w]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[\w]+/i) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[^\w]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[^\w]+/i) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[\W]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[\W]+/i) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[^\W]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* Unicode case conversion '\u0131\u017f'.match(/[^\W]+/i) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0a[] = {0x0130, '+'};
    sii_wchar p0b[] = {'[', 0x0130, ']', '+'};
    sii_wchar p0c[] = {'[', '^', 0x0130, ']', '+'};
    sii_wchar s0[] = {0x0069, 0x0049};
    sii_wchar p1a[] = {0x03f4, '+'};
    sii_wchar p1b[] = {'[', 0x03f4, ']', '+'};
    sii_wchar p1c[] = {'[', '^', 0x03f4, ']', '+'};
    sii_wchar s1[] = {0x03b8, 0x0398};
    sii_wchar p2a[] = {0x1e9e};
    sii_wchar p2b[] = {'[', 0x1e9e, ']'};
    sii_wchar p2c[] = {'[', '^', 0x1e9e, ']'};
    sii_wchar s2[] = {0x00df};
    sii_wchar p3a[] = {0x2126, '+'};
    sii_wchar p3b[] = {'[', 0x2126, ']', '+'};
    sii_wchar p3c[] = {'[', '^', 0x2126, ']', '+'};
    sii_wchar s3[] = {0x03c9, 0x03a9};
    sii_wchar p4a[] = {0x212a, '+'};
    sii_wchar p4b[] = {'[', 0x212a, ']', '+'};
    sii_wchar p4c[] = {'[', '^', 0x212a, ']', '+'};
    sii_wchar s4[] = {0x006b, 0x004b};
    sii_wchar p5a[] = {0x212b, '+'};
    sii_wchar p5b[] = {'[', 0x212b, ']', '+'};
    sii_wchar p5c[] = {'[', '^', 0x212b, ']', '+'};
    sii_wchar s5[] = {0x00e5, 0x00c5};
    sii_wchar p6a[] = {0x00b5, '+'};
    sii_wchar p6b[] = {'[', 0x00b5, ']', '+'};
    sii_wchar p6c[] = {'[', '^', 0x00b5, ']', '+'};
    sii_wchar s6[] = {0x039c, 0x03bc};
    sii_wchar p7a[] = {0x0131, '+'};
    sii_wchar p7b[] = {'[', 0x0131, ']', '+'};
    sii_wchar p7c[] = {'[', '^', 0x0131, ']', '+'};
    sii_wchar s7[] = {0x0049, 0x0069};
    sii_wchar p8a[] = {0x017f, '+'};
    sii_wchar p8b[] = {'[', 0x017f, ']', '+'};
    sii_wchar p8c[] = {'[', '^', 0x017f, ']', '+'};
    sii_wchar s8[] = {0x0053, 0x0073};
    sii_wchar p9a[] = {0x03c2, '+'};
    sii_wchar p9b[] = {'[', 0x03c2, ']', '+'};
    sii_wchar p9c[] = {'[', '^', 0x03c2, ']', '+'};
    sii_wchar s9[] = {0x03a3, 0x03c3};
    sii_wchar p10a[] = {0x03d0, '+'};
    sii_wchar p10b[] = {'[', 0x03d0, ']', '+'};
    sii_wchar p10c[] = {'[', '^', 0x03d0, ']', '+'};
    sii_wchar s10[] = {0x0392, 0x03b2};
    sii_wchar p11a[] = {0x03d1, '+'};
    sii_wchar p11b[] = {'[', 0x03d1, ']', '+'};
    sii_wchar p11c[] = {'[', '^', 0x03d1, ']', '+'};
    sii_wchar s11[] = {0x0398, 0x03b8};
    sii_wchar p12a[] = {0x03d5, '+'};
    sii_wchar p12b[] = {'[', 0x03d5, ']', '+'};
    sii_wchar p12c[] = {'[', '^', 0x03d5, ']', '+'};
    sii_wchar s12[] = {0x03a6, 0x03c6};
    sii_wchar p13a[] = {0x03d6, '+'};
    sii_wchar p13b[] = {'[', 0x03d6, ']', '+'};
    sii_wchar p13c[] = {'[', '^', 0x03d6, ']', '+'};
    sii_wchar s13[] = {0x03a0, 0x03c0};
    sii_wchar p14a[] = {0x03f0, '+'};
    sii_wchar p14b[] = {'[', 0x03f0, ']', '+'};
    sii_wchar p14c[] = {'[', '^', 0x03f0, ']', '+'};
    sii_wchar s14[] = {0x039a, 0x03ba};
    sii_wchar p15a[] = {0x03f1, '+'};
    sii_wchar p15b[] = {'[', 0x03f1, ']', '+'};
    sii_wchar p15c[] = {'[', '^', 0x03f1, ']', '+'};
    sii_wchar s15[] = {0x03a1, 0x03c1};
    sii_wchar p16a[] = {0x03f5, '+'};
    sii_wchar p16b[] = {'[', 0x03f5, ']', '+'};
    sii_wchar p16c[] = {'[', '^', 0x03f5, ']', '+'};
    sii_wchar s16[] = {0x0395, 0x03b5};
    sii_wchar p17a[] = {0x1e9b, '+'};
    sii_wchar p17b[] = {'[', 0x1e9b, ']', '+'};
    sii_wchar p17c[] = {'[', '^', 0x1e9b, ']', '+'};
    sii_wchar s17[] = {0x1e60, 0x1e61};
    sii_wchar p18a[] = {0x1fbe, '+'};
    sii_wchar p18b[] = {'[', 0x1fbe, ']', '+'};
    sii_wchar p18c[] = {'[', '^', 0x1fbe, ']', '+'};
    sii_wchar s18[] = {0x0399, 0x03b9};

    /* non-ASCII caseless '\u0069\u0049'.match(/\u0130+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0a, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0069\u0049'.match(/[\u0130]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0b, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0069\u0049'.match(/[^\u0130]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0c, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03b8\u0398'.match(/\u03f4+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1a, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03b8\u0398'.match(/[\u03f4]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1b, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03b8\u0398'.match(/[^\u03f4]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p1c, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\00df'.match(/\u1e9e/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p2a, s2, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\00df'.match(/[\u1e9e]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p2b, s2, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\00df'.match(/[^\u1e9e]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2c, s2, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03c9\u03a9'.match(/\u2126+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3a, s3, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03c9\u03a9'.match(/[\u2126]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3b, s3, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03c9\u03a9'.match(/[^\u2126]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p3c, s3, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u006b\u004b'.match(/\u212a+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4a, s4, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u006b\u004b'.match(/[\u212a]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4b, s4, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u006b\u004b'.match(/[^\u212a]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p4c, s4, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u00e5\u00c5'.match(/\u212b+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5a, s5, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u00e5\u00c5'.match(/[\u212b]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5b, s5, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u00e5\u00c5'.match(/[^\u212b]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p5c, s5, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u039c\u03bc'.match(/\u00b5+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p6a, s6, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u039c\u03bc'.match(/[\u00b5]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p6b, s6, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u039c\u03bc'.match(/[^\u00b5]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6c, s6, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0049\u0069'.match(/\u0131+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7a, s7, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0049\u0069'.match(/\u0131+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7b, s7, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0049\u0069'.match(/\u0131+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p7c, s7, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0053\u0073'.match(/\u017f+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p8a, s8, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0053\u0073'.match(/[\u017f]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p8b, s8, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0053\u0073'.match(/[^\u017f]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p8c, s8, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a3\u03c3'.match(/\u03c2+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p9a, s9, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a3\u03c3'.match(/[\u03c2]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p9b, s9, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a3\u03c3'.match(/[^\u03c2]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p9c, s9, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0392\u03b2'.match(/\u03d0+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p10a, s10, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0392\u03b2'.match(/[\u03d0]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p10b, s10, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0392\u03b2'.match(/[^\u03d0]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p10c, s10, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0398\u03b8'.match(/\u03d1+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p11a, s11, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0398\u03b8'.match(/[\u03d1]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p11b, s11, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0398\u03b8'.match(/[\u03d1]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p11c, s11, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a6\u03c6'.match(/\u03d5+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p12a, s12, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a6\u03c6'.match(/[\u03d5]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p12b, s12, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a6\u03c6'.match(/[^\u03d5]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p12c, s12, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a0\u03c0'.match(/\u03d6+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p13a, s13, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a0\u03c0'.match(/[\u03d6]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p13b, s13, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a0\u03c0'.match(/[^\u03d6]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p13c, s13, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u039a\u03ba'.match(/\u03f0+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p14a, s14, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u039a\u03ba'.match(/[\u03f0]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p14b, s14, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u039a\u03ba'.match(/[^\u03f0]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p14c, s14, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a1\u03c1'.match(/\u03f1+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p15a, s15, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a1\u03c1'.match(/[\u03f1]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p15b, s15, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u03a1\u03c1'.match(/[^\u03f1]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p15c, s15, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0395\u03b5'.match(/\u03f5+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p16a, s16, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0395\u03b5'.match(/[\u03f5]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p16b, s16, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0395\u03b5'.match(/[^\u03f5]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p16c, s16, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u1e60\u1e61'.match(/\u1e9b+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p17a, s17, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u1e60\u1e61'.match(/[\u1e9b]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p17b, s17, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u1e60\u1e61'.match(/[^\u1e9b]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p17c, s17, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0399\u03b9'.match(/\u1fbe+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p18a, s18, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0399\u03b9'.match(/[\u1fbe]+/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p18b, s18, FRegExp_FLAG_CASELESS, 0, r);

    /* non-ASCII caseless '\u0399\u03b9'.match(/[^\u1fbe]+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p18c, s18, FRegExp_FLAG_CASELESS, 0, r);
}
{
    sii_wchar p0[] = {'a'};
    sii_wchar p1[] = {'\\', 'D'};
    sii_wchar s0[] = {'1', 'a'};

    /* ANCHORED '1a'.match(/a/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* ANCHORED '1a'.match(/a/y) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_ANCHORED, 0, r);

    /* ANCHORED '1a'.match(/\D/) */
    SET_RESULT_1(r, 1,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* ANCHORED '1a'.match(/\D/y) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_ANCHORED, 0, r);
}
{
    sii_wchar p0[] = {'a', '(', '?', ':', 'b', ')'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar s1[] = {'a', 'c'};

    /* Non-capturing bracket 'ab'.match(/a(?:b)/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* Non-capturing bracket 'ac'.match(/a(?:b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'a', '(', '?', '=', 'b', ')'};
    sii_wchar p1[] = {'(', '?', '=', 'b', ')'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar s1[] = {'a', 'c'};
    sii_wchar s2[] = {'c', 'b'};

    /* Positive lookahead 'ab'.match(/a(?=b)/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* Positive lookahead 'ac'.match(/a(?=b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* Positive lookahead 'cb'.match(/a(?=b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_NONE, 0, r);

    /* Positive lookahead 'ab'.match(/(?=b)/) */
    SET_RESULT_1(r, 1,0);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* Positive lookahead 'ac'.match(/(?=b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'a', '(', '?', '!', 'b', ')'};
    sii_wchar p1[] = {'(', '?', '!', 'b', ')'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar s1[] = {'a', 'c'};
    sii_wchar s2[] = {'c', 'b'};

    /* Negative lookahead 'ab'.match(/a(!=b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* Negative lookahead 'ac'.match(/a(!=b)/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* Negative lookahead 'cb'.match(/a(!=b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_NONE, 0, r);

    /* Negative lookahead 'ab'.match(/(!=b)/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', 'a', '-', 'A', ']'};
    sii_wchar p1[] = {'[', 0x0100, '-', 'a', ']'};
    sii_wchar p2[] = {'[', 'a', '-', '\0', ']'};
    sii_wchar p3[] = {'[', 0x0200, '-', 0x0100, ']'};
    sii_wchar p4[] = {'[', '^', 'a', '-', 'A', ']'};
    sii_wchar p5[] = {'[', '^', 0x0100, '-', 'a', ']'};
    sii_wchar p6[] = {'[', '^', 'a', '-', '\0', ']'};
    sii_wchar p7[] = {'[', '^', 0x0200, '-', 0x0100, ']'};
    sii_wchar s0[] = {'a'};

    /* invalid NonemptyClassRanges 'a'.match(/[a-A]/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* invalid NonemptyClassRanges 'a'.match(/[\u0100-a])/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* invalid NonemptyClassRanges 'a'.match(/[a-\0]/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* invalid NonemptyClassRanges 'a'.match(/[\u0200-\u0100]/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* invalid NonemptyClassRanges 'a'.match(/[^a-A]/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* invalid NonemptyClassRanges 'a'.match(/[^\u0100-a])/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* invalid RangeClass 'a'.match(/[^a-\0]/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* invalid RangeClass 'a'.match(/[^\u0200-\u0100]/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_03(void)
{
    /* Test from Acid3 */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'T', 'A', '[', ']', ')', ']'};
    sii_wchar p1[] = {'T', 'A', '[', ']', '(', ']'};
    sii_wchar s[] = {'T', 'A', ']'};

    /* Orphan bracket 'TA]'.match(/TA[])]/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p0, s, FRegExp_FLAG_NONE, 0, r);

    /* Orphan bracket 'TA]'.match(/TA[](]/) */
    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p1, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'[', ']'};
    sii_wchar p1[] = {'[', '^', ']'};
    sii_wchar s[] = {')'};

    /* empty classe ')'.match(/[]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s, FRegExp_FLAG_NONE, 0, r);

    /* negated empty classe ')'.match(/[^]/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p[] = {'(', '1', ')', '\\', '0', '(',  '2', ')'};
    sii_wchar s0[] = {'1', '2'};
    sii_wchar s1[] = {'1', 0, '2'};

    /* '12'.match(/(1)\\0(2)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p, s0, FRegExp_FLAG_NONE, 0, r);

    /* '1\\02'.match(/(1)\\0(2)/) */
    SET_RESULT_3(r, 0,3, 0,1, 2,1);
    EXEC_REGEXP(&bag, p, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p[] = {'(', '\\', '3', ')', '(', '\\', '1', ')', '(',  'a', ')'};
    sii_wchar s[] = {'c', 'a', 't'};

    /* unset back ref 'cat'.match(/(\3)(\1)(a)/) */
    SET_RESULT_4(r, 1,1, 1,0, 1,0, 1,1);
    EXEC_REGEXP(&bag, p, s, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_04(void)
{
    /* Test for arguments of exec-time */

    sii_wchar p0[] = {'a'};
    sii_wchar s0[] = {'1', 'a'};

    FRegExp *re;
    sii_int rc, start, end;
    sii_bool b;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

    re = FRegExp_New(&bag, p0, SII_ARRAYSIZE(p0), FRegExp_FLAG_NONE, sii_nil, sii_nil);

    rc = FRegExp_Exec(re, s0, SII_ARRAYSIZE(s0), 0, FRegExp_FLAG_ANCHORED);
    SII_UT_ASSERT(rc == 0);

    rc = FRegExp_Exec(re, s0, SII_ARRAYSIZE(s0), 1, FRegExp_FLAG_ANCHORED);
    SII_UT_ASSERT(rc == 1);
    b = FRegExp_MatchedOffset(re, 0, &start, &end);
    SII_UT_ASSERT(b && start == 1 && end - start == 1);

    FRegExp_Delete(re);

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_05(void)
{
    /* Test for checking of a fixed bug */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    /* [Pcre-svn] [366] code/trunk: Lazy qualifiers were not always working in UTF-8 mode (8. 0/15). */

    sii_wchar p[] = {'^', '[', '^', 'd', ']', '*', '?', '$'};
    sii_wchar s[] = {'a', 'b', 'c'};

    /* 'abc'.match(/^[^d]*?$/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p, s, FRegExp_FLAG_NONE, 0, r);

    /* 'abc'.match(/^[^d]*?$/i) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p, s, FRegExp_FLAG_CASELESS, 0, r);
}
{
    /* PIERIS ID:0043203, ID:0043348 */

    sii_wchar p0[] = {'(', '?', ':', 'a', ')', '\\', '1'};
    sii_wchar s0[] = {'a', 0x01};
    sii_wchar p1[] = {'(', '(', '(', '(', '(', '(', '(', '(', 'a', ')', ')', ')', ')', ')', ')', ')', ')', '\\', '8', '1'};
    sii_wchar s1[] = {'a', '8', '1'};
    sii_wchar p2[] = {'\\', '8', '1', '(', '(', '(', '(', '(', '(', '(', '(', 'a', ')', ')', ')', ')', ')', ')', ')', ')'};
    sii_wchar s2[] = {'8', '1', 'a'};

    /* 'a\x01'.match(/(?:a)\1/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);
        /* Perl : (compile error) */
        /* IE7,FF3,Safari3,Opera9 : 0x61,0x01 */

    /* 'a81'.match(/((((((((a))))))))\81/) */
    SET_RESULT_9(r, 0,3, 0,1, 0,1, 0,1, 0,1, 0,1, 0,1, 0,1, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);
        /* Perl : 0x61,0x00,0x38,0x31 */
        /* IE7 : 0x61,0x61,0x31 */
        /* Safari3 : 0x61,0x38,0x31 */
        /* FF3 : 0x61,0x5c,0x38,0x31 */
        /* Opera9 : 0x61,0x51 */

    /* '81a'.match(/\81((((((((a))))))))/) */
    SET_RESULT_9(r, 0,3, 2,1, 2,1, 2,1, 2,1, 2,1, 2,1, 2,1, 2,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
        /* Perl : 0x00,0x38,0x31,0x61 */
        /* IE7,Safari3 : 0x38,0x31,0x61 */
        /* FF3 : 0x5c,0x38,0x31,0x61 */
        /* Opera9 : 0x51,0x61 */
}
{
    /* PIERIS ID:0043344, ID:0043346 */

    sii_wchar p0[] = {'A'};
    sii_wchar s0[] = {'A'};
    sii_wchar s1[] = {'a'};
    sii_wchar p1[] = {'.', 'A'};
    sii_wchar s2[] = {'0', 'A'};
    sii_wchar s3[] = {'0', 'a'};

    /* First byte optimizing */

    /* 'A'.match(/A/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'A'.match(/A/i) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_CASELESS, 0, r);

    /* 'a'.match(/A/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/A/i) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    /* Request byte optimizing */

    /* '0A'.match(/.A/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* '0A'.match(/.A/i) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_CASELESS, 0, r);

    /* '0a'.match(/.A/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_NONE, 0, r);

    /* '0a'.match(/.A/i) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p1, s3, FRegExp_FLAG_CASELESS, 0, r);
}
{
    /* match a empty character pattern to the end of subject*/

    sii_wchar p0[] = {'z', '?'};
    sii_wchar s0[] = {'a'};

    /* 'a'.match(/z?/) start offset 0 */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/z?/) start offset 1 */
    SET_RESULT_1(r, 1,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 1, r);

    /* 'a'.match(/z?/) start offset 2 */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 2, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_06(void)
{
    /* Test for examples which is described in ECMA-262 3rd */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    /* 15.10.2.3 Disjunction */

    sii_wchar p0[] = {'a', '|', 'a', 'b'};
    sii_wchar s0[] = {'a', 'b', 'c'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', '(', 'a', 'b', ')', ')', '(', '(', 'c', ')', '|', '(', 'b', 'c', ')', ')'};
    sii_wchar s1[] = {'a', 'b', 'c'};

    /* 'abc'.match(/a|ab/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'abc'.match(/((a)|(ab))((c)|(bc))/) */
    SET_RESULT_7(r, 0,3, 0,1, 0,1, -1,-1, 1,2, -1,-1, 1,2);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);
}
{
    /* 15.10.2.5 Term */

    sii_wchar p0[] = {'a', '[', 'a', '-', 'z', ']', '{', '2', ',', '4', '}'};
    sii_wchar s0[] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i'};
    sii_wchar p1[] = {'a', '[', 'a', '-', 'z', ']', '{', '2', ',', '4', '}', '?'};
    sii_wchar s1[] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i'};
    sii_wchar p2[] = {'(', 'a', 'a', '|', 'a', 'a', 'b', 'a', 'a', 'c', '|', 'b', 'a', '|', 'b', '|', 'c', ')', '*'};
    sii_wchar s2[] = {'a', 'a', 'b', 'a', 'a', 'c'};
    sii_wchar p3[] = {'^', '(', 'a', '+', ')', '\\', '1', '*', ',', '\\', '1', '+', '$'};
    sii_wchar s3[] = {'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', ',', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a'};
    sii_wchar p4[] = {'(', 'z', ')', '(', '(', 'a', '+', ')', '?', '(', 'b', '+', ')', '?', '(', 'c', ')', ')', '*'};
    sii_wchar s4[] = {'z', 'a', 'a', 'c', 'b', 'b', 'b', 'c', 'a', 'c'};
    sii_wchar p5[] = {'(', 'a', '*', ')', '*'};
    sii_wchar s5[] = {'b'};
    sii_wchar p6[] = {'(', 'a', '*', ')', 'b', '\\', '1', '+'};
    sii_wchar s6[] = {'b', 'a', 'a', 'a', 'a', 'c'};

    /* 'abcdefghi'.match(/a[a-z]{2,4}/) */
    SET_RESULT_1(r, 0,5);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'abcdefghi'.match(/a[a-z]{2,4}?/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'aabaac'.match(/(aa|aabaac|ba|b|c)* /) */
    SET_RESULT_2(r, 0,4, 2,2);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'aaaaaaaaaa,aaaaaaaaaaaaaa'.match(/^(a+)\1*,\1+$/) */
    SET_RESULT_2(r, 0,26, 0,5);
    EXEC_REGEXP(&bag, p3, s3, FRegExp_FLAG_NONE, 0, r);

    /* 'zaacbbbcac'.match(/((z)((a+)?(b+)?(c))* /) */
    SET_RESULT_6(r, 0,10, 0,1, 8,2, 8,1, -1,-1, 9,1);
    EXEC_REGEXP(&bag, p4, s4, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p5, s5, FRegExp_FLAG_NONE, 0, r);

    /* 'baaaac'.match(/(a*)b\1+/) */
    SET_RESULT_2(r, 0,1, 0,0);
    EXEC_REGEXP(&bag, p6, s6, FRegExp_FLAG_NONE, 0, r);
}
{
    /* 15.10.2.8 Atom */

    sii_wchar p0[] = {'(', '?', '=', '(', 'a', '+', ')', ')'};
    sii_wchar s0[] = {'b', 'a', 'a', 'a', 'b', 'a'};
    sii_wchar p1[] = {'(', '?', '=', '(', 'a', '+', ')', ')', 'a', '*', 'b', '\\', '1'};
    sii_wchar s1[] = {'b', 'a', 'a', 'a', 'b', 'a', 'c'};
    sii_wchar p2[] = {'(', '.', '*', '?', ')', 'a', '(', '?', '!', '(', 'a', '+', ')', 'b', '\\', '2', 'c', ')', '\\', '2', '(', '.', '*', ')'};
    sii_wchar s2[] = {'b', 'a', 'a', 'a', 'b', 'a', 'a', 'c'};

    /* 'baaaba'.match(/(?=(a+))/) */
    SET_RESULT_2(r, 1,0, 1,3);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'baaabac'.match(/(?=(a+))a*b\1/) */
    SET_RESULT_2(r, 3,3, 3,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'baaabaac'.match(/(.*?)a(?!(a+)b\2c)\2(.*)/) */
    SET_RESULT_4(r, 0,8, 0,2, -1,-1, 3,5);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_07(void)
{
    /* Test for repeated Atom::( Disjunction ) */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '*'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '*'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '*'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b))* /) */
    SET_RESULT_4(r, 0,2, 1,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b)* /) */
    SET_RESULT_3(r, 0,2, 1,1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b))* /) */
    SET_RESULT_3(r, 0,2, 1,1, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b))?/) */
    SET_RESULT_4(r, 0,1, 0,1, 0,1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b)?/) */
    SET_RESULT_3(r, 0,1, 0,1, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b))?/) */
    SET_RESULT_3(r, 0,1, 0,1, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '+'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '+'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '+'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b))+/) */
    SET_RESULT_4(r, 0,2, 1,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b)+/) */
    SET_RESULT_3(r, 0,2, 1,1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b))+/) */
    SET_RESULT_3(r, 0,2, 1,1, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '0', ',', '3', '}'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '{', '0', ',', '3', '}'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '{', '0', ',', '3', '}'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b)){0,3}/) */
    SET_RESULT_4(r, 0,2, 1,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b){0,3}/) */
    SET_RESULT_3(r, 0,2, 1,1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b)){0,3}/) */
    SET_RESULT_3(r, 0,2, 1,1, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}'};
    sii_wchar s0[] = {'a', 'b', 'a'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '{', '2', ',', '4', '}'};
    sii_wchar s1[] = {'a', 'b', 'a'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}'};
    sii_wchar s2[] = {'a', 'b', 'a'};

    /* 'aba'.match(/((a)|(b)){2,4}/) */
    SET_RESULT_4(r, 0,3, 2,1, 2,1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aba'.match(/((a)|b){2,4}/) */
    SET_RESULT_3(r, 0,3, 2,1, 2,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'aba'.match(/(a|(b)){2,4}/) */
    SET_RESULT_3(r, 0,3, 2,1, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '}'};
    sii_wchar s0[] = {'a', 'b', 'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '{', '2', ',', '}'};
    sii_wchar s1[] = {'a', 'b', 'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '{', '2', ',', '}'};
    sii_wchar s2[] = {'a', 'b', 'a', 'b'};

    /* 'abab'.match(/((a)|(b)){2,}/) */
    SET_RESULT_4(r, 0,4, 3,1, -1,-1, 3,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'abab'.match(/((a)|b){2,}/) */
    SET_RESULT_3(r, 0,4, 3,1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'abab'.match(/(a|(b)){2,}/) */
    SET_RESULT_3(r, 0,4, 3,1, 3,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', '}'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '{', '2', '}'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '{', '2', '}'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b)){2}/) */
    SET_RESULT_4(r, 0,2, 1,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b){2}/) */
    SET_RESULT_3(r, 0,2, 1,1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b)){2}/) */
    SET_RESULT_3(r, 0,2, 1,1, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '*', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '*', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '*', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b))*?/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b)*?/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b))*?/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '?', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '?', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '?', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b))??/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b)??/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b))??/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '+', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '+', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '+', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b))+?/) */
    SET_RESULT_4(r, 0,1, 0,1, 0,1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b)+?/) */
    SET_RESULT_3(r, 0,1, 0,1, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b))+?/) */
    SET_RESULT_3(r, 0,1, 0,1, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '0', ',', '3', '}', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '{', '0', ',', '3', '}', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '{', '0', ',', '3', '}', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b)){0,3}?/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b){0,3}?/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b)){0,3}?/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'a', 'b', 'a'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '{', '2', ',', '4', '}', '?'};
    sii_wchar s1[] = {'a', 'b', 'a'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}', '?'};
    sii_wchar s2[] = {'a', 'b', 'a'};

    /* 'aba'.match(/((a)|(b)){2,4}?/) */
    SET_RESULT_4(r, 0,2, 1,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aba'.match(/((a)|b){2,4}?/) */
    SET_RESULT_3(r, 0,2, 1,1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'aba'.match(/(a|(b)){2,4}?/) */
    SET_RESULT_3(r, 0,2, 1,1, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '}', '?'};
    sii_wchar s0[] = {'a', 'b', 'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '{', '2', ',', '}', '?'};
    sii_wchar s1[] = {'a', 'b', 'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '{', '2', ',', '}', '?'};
    sii_wchar s2[] = {'a', 'b', 'a', 'b'};

    /* 'abab'.match(/((a)|(b)){2,}?/) */
    SET_RESULT_4(r, 0,2, 1,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'abab'.match(/((a)|b){2,}?/) */
    SET_RESULT_3(r, 0,2, 1,1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'abab'.match(/(a|(b)){2,}?/) */
    SET_RESULT_3(r, 0,2, 1,1, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', '}', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '(', 'a', ')', '|', 'b', ')', '{', '2', '}', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', 'a', '|', '(', 'b', ')', ')', '{', '2', '}', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/((a)|(b)){2}?/) */
    SET_RESULT_4(r, 0,2, 1,1, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/((a)|b){2}?/) */
    SET_RESULT_3(r, 0,2, 1,1, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(a|(b)){2}?/) */
    SET_RESULT_3(r, 0,2, 1,1, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_08(void)
{
   /* Test for repeated Atom::(?: Disjunction ) */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '*'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '*'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '*'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b))* /) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b)* /) */
    SET_RESULT_2(r, 0,2, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b))* /) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b))?/) */
    SET_RESULT_3(r, 0,1, 0,1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b)?/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b))?/) */
    SET_RESULT_2(r, 0,1, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '+'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '+'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '+'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b))+/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b)+/) */
    SET_RESULT_2(r, 0,2, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b))+/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '0', ',', '3', '}'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '{', '0', ',', '3', '}'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '{', '0', ',', '3', '}'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b)){0,3}/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b){0,3}/) */
    SET_RESULT_2(r, 0,2, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b)){0,3}/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}'};
    sii_wchar s0[] = {'a', 'b', 'a'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '{', '2', ',', '4', '}'};
    sii_wchar s1[] = {'a', 'b', 'a'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}'};
    sii_wchar s2[] = {'a', 'b', 'a'};

    /* 'aba'.match(/(?:(a)|(b)){2,4}/) */
    SET_RESULT_3(r, 0,3, 2,1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aba'.match(/(?:(a)|b){2,4}/) */
    SET_RESULT_2(r, 0,3, 2,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'aba'.match(/(?:a|(b)){2,4}/) */
    SET_RESULT_2(r, 0,3, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '}'};
    sii_wchar s0[] = {'a', 'b', 'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '{', '2', ',', '}'};
    sii_wchar s1[] = {'a', 'b', 'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '{', '2', ',', '}'};
    sii_wchar s2[] = {'a', 'b', 'a', 'b'};

    /* 'abab'.match(/(?:(a)|(b)){2,}/) */
    SET_RESULT_3(r, 0,4, -1,-1, 3,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'abab'.match(/(?:(a)|b){2,}/) */
    SET_RESULT_2(r, 0,4, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'abab'.match(/(?:a|(b)){2,}/) */
    SET_RESULT_2(r, 0,4, 3,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', '}'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '{', '2', '}'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '{', '2', '}'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b)){2}/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b){2}/) */
    SET_RESULT_2(r, 0,2, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b)){2}/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '*', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '*', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '*', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b))*?/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b)*?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b))*?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '?', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '?', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '?', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b))??/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b)??/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b))??/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '+', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '+', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '+', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b))+?/) */
    SET_RESULT_3(r, 0,1, 0,1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b)+?/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b))+?/) */
    SET_RESULT_2(r, 0,1, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '0', ',', '3', '}', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '{', '0', ',', '3', '}', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '{', '0', ',', '3', '}', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b)){0,3}?/) */
    SET_RESULT_3(r, 0,0, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b){0,3}?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b)){0,3}?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}', '?'};
    sii_wchar s0[] = {'a', 'b', 'a'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '{', '2', ',', '4', '}', '?'};
    sii_wchar s1[] = {'a', 'b', 'a'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}', '?'};
    sii_wchar s2[] = {'a', 'b', 'a'};

    /* 'aba'.match(/(?:(a)|(b)){2,4}?/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aba'.match(/(?:(a)|b){2,4}?/) */
    SET_RESULT_2(r, 0,2, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'aba'.match(/(?:a|(b)){2,4}?/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '}', '?'};
    sii_wchar s0[] = {'a', 'b', 'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '{', '2', ',', '}', '?'};
    sii_wchar s1[] = {'a', 'b', 'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '{', '2', ',', '}', '?'};
    sii_wchar s2[] = {'a', 'b', 'a', 'b'};

    /* 'abab'.match(/(?:(a)|(b)){2,}?/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'abab'.match(/(?:(a)|b){2,}?/) */
    SET_RESULT_2(r, 0,2, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'abab'.match(/(?:a|(b)){2,}?/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '?', ':', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', '}', '?'};
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar p1[] = {'(', '?', ':', '(', 'a', ')', '|', 'b', ')', '{', '2', '}', '?'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar p2[] = {'(', '?', ':', 'a', '|', '(', 'b', ')', ')', '{', '2', '}', '?'};
    sii_wchar s2[] = {'a', 'b'};

    /* 'ab'.match(/(?:(a)|(b)){2}?/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:(a)|b){2}?/) */
    SET_RESULT_2(r, 0,2, -1,-1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/(?:a|(b)){2}?/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_09(void)
{
    /* Test for ECMA-262 3rd 15.10.2.5 Term, RepeatMatcher step2-1 */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar s[] = {'b'};

    sii_wchar p0[] = {'(', 'a', ')', '*'};
    sii_wchar p1[] = {'(', 'a', '*', ')', '*'};
    sii_wchar p2[] = {'(', 'a', ')', '?'};
    sii_wchar p3[] = {'(', 'a', '*', ')', '?'};
    sii_wchar p4[] = {'(', 'a', ')', '+'};
    sii_wchar p5[] = {'(', 'a', '*', ')', '+'};
    sii_wchar p6[] = {'(', 'a', ')', '{', '0', ',', '2', '}'};
    sii_wchar p7[] = {'(', 'a', '*', ')', '{', '0', ',', '2', '}'};
    sii_wchar p8[] = {'(', 'a', ')', '{', '2', ',', '}'};
    sii_wchar p9[] = {'(', 'a', '*', ')', '{', '2', ',', '}'};
    sii_wchar p10[] = {'(', 'a', ')', '{', '2', '}'};
    sii_wchar p11[] = {'(', 'a', '*', ')', '{', '2', '}'};
    sii_wchar p12[] = {'(', 'a', ')', '{', '2', ',', '4', '}'};
    sii_wchar p13[] = {'(', 'a', '*', ')', '{', '2', ',', '4', '}'};

    /* 'b'.match(/(a)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p0, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a)?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*)?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p3, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a)+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*)+/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p5, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a){0,2}/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p6, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*){0,2}/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p7, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a){2,}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p8, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*){2,}/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p9, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a){2}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p10, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*){2}/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p11, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a){2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p12, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*){2,4}/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p13, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar s[] = {'b'};

    sii_wchar p0[] = {'(', 'a', ')', '*', '?'};
    sii_wchar p1[] = {'(', 'a', '*', ')', '*', '?'};
    sii_wchar p2[] = {'(', 'a', ')', '?', '?'};
    sii_wchar p3[] = {'(', 'a', '*', ')', '?', '?'};
    sii_wchar p4[] = {'(', 'a', ')', '+', '?'};
    sii_wchar p5[] = {'(', 'a', '*', ')', '+', '?'};
    sii_wchar p6[] = {'(', 'a', ')', '{', '0', ',', '2', '}', '?'};
    sii_wchar p7[] = {'(', 'a', '*', ')', '{', '0', ',', '2', '}', '?'};
    sii_wchar p8[] = {'(', 'a', ')', '{', '2', ',', '}', '?'};
    sii_wchar p9[] = {'(', 'a', '*', ')', '{', '2', ',', '}', '?'};
    sii_wchar p10[] = {'(', 'a', ')', '{', '2', '}', '?'};
    sii_wchar p11[] = {'(', 'a', '*', ')', '{', '2', '}', '?'};
    sii_wchar p12[] = {'(', 'a', ')', '{', '2', ',', '4', '}', '?'};
    sii_wchar p13[] = {'(', 'a', '*', ')', '{', '2', ',', '4', '}', '?'};

    /* 'b'.match(/(a)*?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p0, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*)*?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a)??/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*)??/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p3, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a)+?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*)+?/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p5, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a){0,2}?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p6, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*){0,2}?/) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p7, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a){2,}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p8, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*){2,}?/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p9, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a){2}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p10, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*){2}?/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p11, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a){2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p12, s, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*){2,4}?/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p13, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar s[] = {'c'};

    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '*'};
    sii_wchar p1[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '*'};
    sii_wchar p2[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '?'};
    sii_wchar p3[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '?'};
    sii_wchar p4[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '+'};
    sii_wchar p5[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '+'};
    sii_wchar p6[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '0', ',', '2', '}'};
    sii_wchar p7[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '{', '0', ',', '2', '}'};
    sii_wchar p8[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '}'};
    sii_wchar p9[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '{', '2', ',', '}'};
    sii_wchar p10[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', '}'};
    sii_wchar p11[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '{', '2', '}'};
    sii_wchar p12[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}'};
    sii_wchar p13[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '{', '2', ',', '4', '}'};

    /* 'c'.match(/((a)|(b))* /) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p0, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*))* /) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p1, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b))?/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p2, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*))?/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p3, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b))+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*))+/) */
    /*SET_RESULT_4(r, 0,0, 0,0, 0,0, 0,0);*/ /* Ugh!: This is Firefox's result. Maybe it's a bug... */
    SET_RESULT_4(r, 0,0, 0,0, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p5, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b)){0,2}/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p6, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*)){0,2}/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p7, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b)){2,}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p8, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*)){2,}/) */
    /*SET_RESULT_4(r, 0,0, 0,0, 0,0, 0,0);*/ /* Ugh!: This is Firefox's result. Maybe it's a bug... */
    SET_RESULT_4(r, 0,0, 0,0, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p9, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b)){2}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p10, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*)){2}/) */
    SET_RESULT_4(r, 0,0, 0,0, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p11, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b)){2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p12, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*)){2,4}/) */
    /*SET_RESULT_4(r, 0,0, 0,0, 0,0, 0,0);*/ /* Ugh!: This is Firefox's result. Maybe it's a bug... */
    SET_RESULT_4(r, 0,0, 0,0, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p13, s, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar s[] = {'c'};

    sii_wchar p0[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '*', '?'};
    sii_wchar p1[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '*', '?'};
    sii_wchar p2[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '?', '?'};
    sii_wchar p3[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '?', '?'};
    sii_wchar p4[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '+', '?'};
    sii_wchar p5[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '+', '?'};
    sii_wchar p6[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '0', ',', '2', '}', '?'};
    sii_wchar p7[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '{', '0', ',', '2', '}', '?'};
    sii_wchar p8[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '}', '?'};
    sii_wchar p9[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '{', '2', ',', '}', '?'};
    sii_wchar p10[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', '}', '?'};
    sii_wchar p11[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '{', '2', '}', '?'};
    sii_wchar p12[] = {'(', '(', 'a', ')', '|', '(', 'b', ')', ')', '{', '2', ',', '4', '}', '?'};
    sii_wchar p13[] = {'(', '(', 'a', '*', ')', '|', '(', 'b', '*', ')', ')', '{', '2', ',', '4', '}', '?'};

    /* 'c'.match(/((a)|(b))*?/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p0, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*))*?/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p1, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b))??/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p2, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*))??/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p3, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b))+?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*))+?/) */
    SET_RESULT_4(r, 0,0, 0,0, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p5, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b)){0,2}?/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p6, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*)){0,2}?/) */
    SET_RESULT_4(r, 0,0, -1,-1, -1,-1, -1,-1);
    EXEC_REGEXP(&bag, p7, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b)){2,}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p8, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*)){2,}?/) */
    SET_RESULT_4(r, 0,0, 0,0, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p9, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b)){2}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p10, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*)){2}?/) */
    SET_RESULT_4(r, 0,0, 0,0, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p11, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a)|(b)){2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p12, s, FRegExp_FLAG_NONE, 0, r);

    /* 'c'.match(/((a*)|(b*)){2,4}?/) */
    SET_RESULT_4(r, 0,0, 0,0, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p13, s, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_10(void)
{
    /* Test for ECMA-262 3rd 15.10.2.8 Atom, Repeated (?=Disjunction) and (?!Disjunction) */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar s2[] = {'a', 'c'};

    sii_wchar p0[] = {'a', '(', '?', '=', 'b', ')'};
    sii_wchar p1[] = {'a', '(', '?', '=', 'b', ')', '*'};
    sii_wchar p2[] = {'a', '(', '?', '=', 'b', ')', '?'};
    sii_wchar p3[] = {'a', '(', '?', '=', 'b', ')', '+'};
    sii_wchar p4[] = {'a', '(', '?', '=', 'b', ')', '{', '0', ',', '2', '}'};
    sii_wchar p5[] = {'a', '(', '?', '=', 'b', ')', '{', '2', '}'};
    sii_wchar p6[] = {'a', '(', '?', '=', 'b', ')', '{', '2', ',', '}'};
    sii_wchar p7[] = {'a', '(', '?', '=', 'b', ')', '{', '2', ',', '4', '}'};

    /* 'a'.match(/a(?=b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b)/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b)* /) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b)* /) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)* /) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b)?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b)?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b)+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b)+/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b){0,2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b){0,2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b){0,2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b){2}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b){2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b){2}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b){2,}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b){2,}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p6, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b){2,}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b){2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b){2,4}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b){2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar s2[] = {'a', 'c'};

    sii_wchar p1[] = {'a', '(', '?', '=', 'b', ')', '*', '?'};
    sii_wchar p2[] = {'a', '(', '?', '=', 'b', ')', '?', '?'};
    sii_wchar p3[] = {'a', '(', '?', '=', 'b', ')', '+', '?'};
    sii_wchar p4[] = {'a', '(', '?', '=', 'b', ')', '{', '0', ',', '2', '}', '?'};
    sii_wchar p5[] = {'a', '(', '?', '=', 'b', ')', '{', '2', '}', '?'};
    sii_wchar p6[] = {'a', '(', '?', '=', 'b', ')', '{', '2', ',', '}', '?'};
    sii_wchar p7[] = {'a', '(', '?', '=', 'b', ')', '{', '2', ',', '4', '}', '?'};

    /* 'a'.match(/a(?=b)*?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b)*?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)*?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b)??/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b)??/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)??/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b)+?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b)+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)+?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b){0,2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b){0,2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b){0,2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b){2}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b){2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b){2}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b){2,}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b){2,}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p6, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b){2,}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?=b){2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b){2,4}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b){2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar s2[] = {'a', 'c'};

    sii_wchar p0[] = {'a', '(', '?', '!', 'b', ')'};
    sii_wchar p1[] = {'a', '(', '?', '!', 'b', ')', '*'};
    sii_wchar p2[] = {'a', '(', '?', '!', 'b', ')', '?'};
    sii_wchar p3[] = {'a', '(', '?', '!', 'b', ')', '+'};
    sii_wchar p4[] = {'a', '(', '?', '!', 'b', ')', '{', '0', ',', '2', '}'};
    sii_wchar p5[] = {'a', '(', '?', '!', 'b', ')', '{', '2', '}'};
    sii_wchar p6[] = {'a', '(', '?', '!', 'b', ')', '{', '2', ',', '}'};
    sii_wchar p7[] = {'a', '(', '?', '!', 'b', ')', '{', '2', ',', '4', '}'};

    /* 'a'.match(/a(?!b)/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b)* /) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)* /) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)* /) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b)?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b)+/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)+/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)+/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b){0,2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b){0,2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b){0,2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b){2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b){2}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b){2}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b){2,}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b){2,}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b){2,}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p6, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b){2,4}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b){2,4}/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b){2,4}/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p7, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'a', 'b'};
    sii_wchar s2[] = {'a', 'c'};

    sii_wchar p1[] = {'a', '(', '?', '!', 'b', ')', '*', '?'};
    sii_wchar p2[] = {'a', '(', '?', '!', 'b', ')', '?', '?'};
    sii_wchar p3[] = {'a', '(', '?', '!', 'b', ')', '+', '?'};
    sii_wchar p4[] = {'a', '(', '?', '!', 'b', ')', '{', '0', ',', '2', '}', '?'};
    sii_wchar p5[] = {'a', '(', '?', '!', 'b', ')', '{', '2', '}', '?'};
    sii_wchar p6[] = {'a', '(', '?', '!', 'b', ')', '{', '2', ',', '}', '?'};
    sii_wchar p7[] = {'a', '(', '?', '!', 'b', ')', '{', '2', ',', '4', '}', '?'};

    /* 'a'.match(/a(?!b)*?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)*?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)*?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b)??/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)??/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)??/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b)+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)+?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)+?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b){0,2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b){0,2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b){0,2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p4, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b){2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b){2}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b){2}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p5, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b){2,}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b){2,}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b){2,}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p6, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a(?!b){2,4}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b){2,4}?/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b){2,4}?/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p7, s2, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar s0[] = {'a', 'b'};
    sii_wchar s1[] = {'a', 'c'};

    sii_wchar p0[] = {'a', '(', '?', '=', 'b', ')', '*', '(', '.', '*', ')'};
    sii_wchar p1[] = {'a', '(', '?', '=', 'b', ')', '+', '(', '.', '*', ')'};
    sii_wchar p2[] = {'a', '(', '?', '!', 'b', ')', '*', '(', '.', '*', ')'};
    sii_wchar p3[] = {'a', '(', '?', '!', 'b', ')', '+', '(', '.', '*', ')'};

    sii_wchar p4[] = {'a', '(', '?', '=', '(', 'b', ')', ')', '*', '(', '.', '*', ')'};
    sii_wchar p5[] = {'a', '(', '?', '=', '(', 'b', ')', ')', '+', '(', '.', '*', ')'};
    sii_wchar p6[] = {'a', '(', '?', '!', '(', 'b', ')', ')', '*', '(', '.', '*', ')'};
    sii_wchar p7[] = {'a', '(', '?', '!', '(', 'b', ')', ')', '+', '(', '.', '*', ')'};

    /* 'ab'.match(/a(?=b)*(.*)/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)*(.*)/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=b)+(.*)/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=b)+(.*)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)*(.*)/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)*(.*)/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!b)+(.*)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!b)+(.*)/) */
    SET_RESULT_2(r, 0,2, 1,1);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=(b))*(.*)/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=(b))*(.*)/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?=(b))+(.*)/) */
    SET_RESULT_3(r, 0,2, 1,1, 1,1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?=(b))+(.*)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!(b))*(.*)/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!(b))*(.*)/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p6, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/a(?!(b))+(.*)/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/a(?!(b))+(.*)/) */
    SET_RESULT_3(r, 0,2, -1,-1, 1,1);
    EXEC_REGEXP(&bag, p7, s1, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_11(void)
{
    /* Test for ill-natured patterns */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    /* '|' operator */

    sii_wchar p0[] = {'|'};
    sii_wchar p1[] = {'a', '|'};
    sii_wchar p2[] = {'|', 'a'};
    sii_wchar p3[] = {'(', '|', ')'};
    sii_wchar p4[] = {'(', 'a', '|', ')'};
    sii_wchar p5[] = {'(', '|', 'a', ')'};
    sii_wchar p6[] = {'(', '|', ')', 'c'};
    sii_wchar p7[] = {'(', 'a', '|', ')', 'c'};
    sii_wchar p8[] = {'(', '|', 'a', ')', 'c'};

    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'b'};
    sii_wchar s2[] = {'a', 'c'};
    sii_wchar s3[] = {'b', 'c'};

    /* 'a'.match(/|/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a|/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/a|/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/|a/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/|a/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/(|)/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/(a|)/) */
    SET_RESULT_2(r, 0,1, 0,1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a|)/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p4, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/(|a)/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(|a)/) */
    SET_RESULT_2(r, 0,0, 0,0);
    EXEC_REGEXP(&bag, p5, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/(|)c/) */
    SET_RESULT_2(r, 1,1, 1,0);
    EXEC_REGEXP(&bag, p6, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/(a|)c/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p7, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'bc'.match(/(a|)c/) */
    SET_RESULT_2(r, 1,1, 1,0);
    EXEC_REGEXP(&bag, p7, s3, FRegExp_FLAG_NONE, 0, r);

    /* 'ac'.match(/(|a)c/) */
    SET_RESULT_2(r, 0,2, 0,1);
    EXEC_REGEXP(&bag, p8, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'bc'.match(/(|a)c/) */
    SET_RESULT_2(r, 1,1, 1,0);
    EXEC_REGEXP(&bag, p8, s3, FRegExp_FLAG_NONE, 0, r);
}
{
    /* Quantifier Postfix */

    sii_wchar p0[] = {'a', '?', 'a', 'b'};
    sii_wchar p1[] = {'a', '+', 'a', 'b'};
    sii_wchar p2[] = {'a', '*', 'a', 'b'};
    sii_wchar p3[] = {'a', '?', '?', 'a', 'b'};
    sii_wchar p4[] = {'a', '+', '?', 'a', 'b'};
    sii_wchar p5[] = {'a', '*', '?', 'a', 'b'};
    sii_wchar p6[] = {'(', 'a', '?', ')', 'a', 'b'};
    sii_wchar p7[] = {'(', 'a', '+', ')', 'a', 'b'};
    sii_wchar p8[] = {'(', 'a', '*', ')', 'a', 'b'};
    sii_wchar p9[] = {'(', 'a', '?', '?', ')', 'a', 'b'};
    sii_wchar p10[] = {'(', 'a', '+', '?', ')', 'a', 'b'};
    sii_wchar p11[] = {'(', 'a', '*', '?', ')', 'a', 'b'};
    sii_wchar p12[] = {'(', 'a', ')', '?', 'a', 'b'};
    sii_wchar p13[] = {'(', 'a', ')', '+', 'a', 'b'};
    sii_wchar p14[] = {'(', 'a', ')', '*', 'a', 'b'};
    sii_wchar p15[] = {'(', 'a', ')', '?', '?', 'a', 'b'};
    sii_wchar p16[] = {'(', 'a', ')', '+', '?', 'a', 'b'};
    sii_wchar p17[] = {'(', 'a', ')', '*', '?', 'a', 'b'};

    sii_wchar s0[] = {'a', 'a', 'b'};

    /* 'aab'.match(/a?ab/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/a+ab/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/a*ab/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/a??ab/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/a+?ab/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/a*?ab/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a?)ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a+)ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a*)ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p8, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a??)ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p9, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a+?)ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p10, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a*?)ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a)?ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p12, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a)+ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p13, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a)*ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p14, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a)??ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p15, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a)+?ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p16, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'aab'.match(/(a)*?ab/) */
    SET_RESULT_2(r, 0,3, 0,1);
    EXEC_REGEXP(&bag, p17, s0, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_12(void)
{
    /* Test for relatively complex sereveral patterns (i.e., etc.) */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'a', 'b', '?', '[', 'c', 'd', 'e', ']', '*', 'f'};
    sii_wchar p1[] = {'a', '?', 'a', '?', 'a', 'a'};
    sii_wchar p2[] = {'a', '[', 'b', 'c', 'd', ']', '*', 'd', 'c', 'd', 'c', 'd', 'e'};
    sii_wchar p3[] = {'a', '[', 'a', 'b', 'c', ']', '*', 'c'};
    sii_wchar p4[] = {'b', '[', 'a', 'c', ']', '+'};
    sii_wchar p5[] = {'[', 'b', 'c', ']', '[', 'a', 'b', 'c', ']', '*'};
    sii_wchar p6[] = {'[', 'b', 'c', ']', '[', 'a', 'b', 'c', ']', '*', 'd'};
    sii_wchar p7[] = {'c', 'a', '[', 'a', 'b', 'c', ']', '*', 'b', 'a'};

    sii_wchar s0[] = {'0', '1', '2', 'a', 'f', '5', '6'};
    sii_wchar s1[] = {'0', '1',  'a', 'c', 'd', 'f', '7', '8'};
    sii_wchar s2[] = {'a', 'a',  'a', 'a', 'a', 'a'};
    sii_wchar s3[] = {'a', 'd',  'c', 'd', 'c', 'd', 'e'};
    sii_wchar s4[] = {'a', 'b',  'c', 'a', 'b', 'c', 'a', 'b', 'c', 'a', 'b'};

    /* '012af56'.match(/ab?[cde]*f/) */
    SET_RESULT_1(r, 3,2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* '01acdf78'.match(/ab?[cde]*f/) */
    SET_RESULT_1(r, 2,4);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'aaaaaa'.match(/a?a?aa/) */
    SET_RESULT_1(r, 0,4);
    EXEC_REGEXP(&bag, p1, s2, FRegExp_FLAG_NONE, 0, r);

    /*  'adcdcde'.match(/a[bcd]*dcdcde/) */
    SET_RESULT_1(r, 0,7);
    EXEC_REGEXP(&bag, p2, s3, FRegExp_FLAG_NONE, 0, r);

    /* 'abcabcabcab'.match(/a[abc]*c/) */
    SET_RESULT_1(r, 0,9);
    EXEC_REGEXP(&bag, p3, s4, FRegExp_FLAG_NONE, 0, r);

    /* 'abcabcabcab'.match(/b[ac]+/) */
    SET_RESULT_1(r, 1,3);
    EXEC_REGEXP(&bag, p4, s4, FRegExp_FLAG_NONE, 0, r);

    /* 'abcabcabcab'.match(/[bc][abc]* /) */
    SET_RESULT_1(r, 1,10);
    EXEC_REGEXP(&bag, p5, s4, FRegExp_FLAG_NONE, 0, r);

    /* 'abcabcabcab'.match(/[bc][abc]*d /) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p6, s4, FRegExp_FLAG_NONE, 0, r);

    /* 'abcabcabcab'.match(/ca[abc]*ba /) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p7, s4, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_13(void)
{
    /* Test for 'empty' patterns, or boundary cases. */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'|'};
    sii_wchar p1[] = {'a', '|'};
    sii_wchar p2[] = {'|', 'a'};
    sii_wchar p4[] = {'[', ']'};

    sii_wchar s0[] = {'a'};
    sii_wchar s1[] = {'b'};
    sii_wchar s2[] = {'a', 'c'};

    /* 'a'.match(/|/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/a|/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/a|/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/|a/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/|a/) */
    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(/[]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(/[]/) */
    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p4, s2, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_14(void)
{
    /* Test for ECMA(perl)-like alternative */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'a', '|', 'a', 'b'};
    sii_wchar p1[] = {'a', 'b', '|', 'a'};
    sii_wchar p2[] = {'a', '|', 'a', 'b', '|', 'a', 'b', 'c'};
    sii_wchar p3[] = {'a', 'b', '|', 'a', 'b', 'c', '|', 'a'};
    sii_wchar p4[] = {'[', 'a', 'b', ']', 'd', '|', '[', 'a', 'c', ']', 'd', 'e'};
    sii_wchar p5[] = {'[', 'a', 'c', ']', 'd', 'e', '|', '[', 'a', 'b', ']', 'd'};
    sii_wchar p6[] = {'a', '[', 'a', 'd', ']', '+', '|', 'a', 'd', 'e'};
    sii_wchar p7[] = { 'a', 'd', 'e', '|', 'a', '[', 'a', 'd', ']', '+'};
    sii_wchar p8[] = { 'a', 'd', 'e', 'x', 'y', '|', 'a'};

    sii_wchar s0[] = {'a', 'b'};
    sii_wchar s1[] = {'a'};
    sii_wchar s2[] = {'a', 'd', 'e'};
    sii_wchar s3[] = {'a', 'b', 'c'};

    /* 'ab'.match(a|ab/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(ab|a/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(a|ab|abc/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'ab'.match(ab|abc|a/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'abc'.match(a|ab|abc/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s3, FRegExp_FLAG_NONE, 0, r);

    /* 'abc'.match(ab|abc|a/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p3, s3, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(a|ab/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'a'.match(ab|a/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    /* 'ade'.match([ab]d|[ac]de/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p4, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'ade'.match([ab]de|[ac]d/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p5, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'ade'.match(a[ad]+|ade/) */
    SET_RESULT_1(r, 0,2);
    EXEC_REGEXP(&bag, p6, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'ade'.match(ade|a[ad]+/) */
    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p7, s2, FRegExp_FLAG_NONE, 0, r);

    /* 'ade'.match(adexy|a/) */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p8, s2, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_15(void)
{
    /* Test for start and last offsets of the empty match */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'z', '*'};
    sii_wchar s0[] = {'a', 'b', 'c'};

    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 1,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 1, r);

    SET_RESULT_1(r, 2,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 2, r);

    SET_RESULT_1(r, 3,0);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 3, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, -1, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 4, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_16(void)
{
    /* Test for 'could be empty group' */
    /* Note; This test's main purpose is 'compile', not 'exec'. */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'(', 'a', '*', ')', '*'};
    sii_wchar p1[] = {'(', 'a', '?', ')', '*'};
    sii_wchar p2[] = {'(', 'a', '+', ')', '*'};
    sii_wchar p3[] = {'(', 'a', '{', '2', ',', '3', '}', ')', '*'};
    sii_wchar p4[] = {'(', 'a', '{', '2', ',', '}', ')', '*'};
    sii_wchar p5[] = {'(', 'a', '{', '3', '}', ')', '*'};
    sii_wchar p6[] = {'(', 'a', '{', '0', ',', '3', '}', ')', '*'};
    sii_wchar p7[] = {'(', 'a', '*', '?', ')', '*'};
    sii_wchar p8[] = {'(', 'a', '?', '?', ')', '*'};
    sii_wchar p9[] = {'(', 'a', '+', '?', ')', '*'};
    sii_wchar p10[] = {'(', 'a', '{', '2', ',', '3', '}', '?', ')', '*'};
    sii_wchar p11[] = {'(', 'a', '{', '2', ',', '}', '?', ')', '*'};
    sii_wchar p12[] = {'(', 'a', '{', '3', '}', '?', ')', '*'};
    sii_wchar p13[] = {'(', 'a', '{', '0', ',', '3', '}', '?', ')', '*'};

    sii_wchar s0[] = {'b'};

    /* 'b'.match(/(a*)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a+)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a{2,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a{2,})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a{3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a{0,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a*?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a??)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p8, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a+?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p9, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a{2,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p10, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a{2,}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a{3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p12, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(a{0,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p13, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '\\', 'd', '*', ')', '*'};
    sii_wchar p1[] = {'(', '\\', 'd', '?', ')', '*'};
    sii_wchar p2[] = {'(', '\\', 'd', '+', ')', '*'};
    sii_wchar p3[] = {'(', '\\', 'd', '{', '2', ',', '3', '}', ')', '*'};
    sii_wchar p4[] = {'(', '\\', 'd', '{', '2', ',', '}', ')', '*'};
    sii_wchar p5[] = {'(', '\\', 'd', '{', '3', '}', ')', '*'};
    sii_wchar p6[] = {'(', '\\', 'd', '{', '0', ',', '3', '}', ')', '*'};
    sii_wchar p7[] = {'(', '\\', 'd', '*', '?', ')', '*'};
    sii_wchar p8[] = {'(', '\\', 'd', '?', '?', ')', '*'};
    sii_wchar p9[] = {'(', '\\', 'd', '+', '?', ')', '*'};
    sii_wchar p10[] = {'(', '\\', 'd', '{', '2', ',', '3', '}', '?', ')', '*'};
    sii_wchar p11[] = {'(', '\\', 'd', '{', '2', ',', '}', '?', ')', '*'};
    sii_wchar p12[] = {'(', '\\', 'd', '{', '3', '}', '?', ')', '*'};
    sii_wchar p13[] = {'(', '\\', 'd', '{', '0', ',', '3', '}', '?', ')', '*'};

    sii_wchar s0[] = {'b'};

    /* 'b'.match(/(\d*)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d+)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d{2,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d{2,})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d{3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d{0,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d*?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d??)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p8, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d+?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p9, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d{2,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p10, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d{2,}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d{3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p12, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/(\d{0,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p13, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '[', '0', '-', '9', ']', '*', ')', '*'};
    sii_wchar p1[] = {'(', '[', '0', '-', '9', ']', '?', ')', '*'};
    sii_wchar p2[] = {'(', '[', '0', '-', '9', ']', '+', ')', '*'};
    sii_wchar p3[] = {'(', '[', '0', '-', '9', ']', '{', '2', ',', '3', '}', ')', '*'};
    sii_wchar p4[] = {'(', '[', '0', '-', '9', ']', '{', '2', ',', '}', ')', '*'};
    sii_wchar p5[] = {'(', '[', '0', '-', '9', ']', '{', '3', '}', ')', '*'};
    sii_wchar p6[] = {'(', '[', '0', '-', '9', ']', '{', '0', ',', '3', '}', ')', '*'};
    sii_wchar p7[] = {'(', '[', '0', '-', '9', ']', '*', '?', ')', '*'};
    sii_wchar p8[] = {'(', '[', '0', '-', '9', ']', '?', '?', ')', '*'};
    sii_wchar p9[] = {'(', '[', '0', '-', '9', ']', '+', '?', ')', '*'};
    sii_wchar p10[] = {'(', '[', '0', '-', '9', ']', '{', '2', ',', '3', '}', '?', ')', '*'};
    sii_wchar p11[] = {'(', '[', '0', '-', '9', ']', '{', '2', ',', '}', '?', ')', '*'};
    sii_wchar p12[] = {'(', '[', '0', '-', '9', ']', '{', '3', '}', '?', ')', '*'};
    sii_wchar p13[] = {'(', '[', '0', '-', '9', ']', '{', '0', ',', '3', '}', '?', ')', '*'};

    sii_wchar s0[] = {'b'};

    /* 'b'.match(/([0-9]*)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]+)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]{2,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]{2,})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]{3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]{0,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]*?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]??)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p8, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]+?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p9, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]{2,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p10, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]{2,}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]{3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p12, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9]{0,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p13, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '[', '0', '-', '9', 0x1000, ']', '*', ')', '*'};
    sii_wchar p1[] = {'(', '[', '0', '-', '9', 0x1000, ']', '?', ')', '*'};
    sii_wchar p2[] = {'(', '[', '0', '-', '9', 0x1000, ']', '+', ')', '*'};
    sii_wchar p3[] = {'(', '[', '0', '-', '9', 0x1000, ']', '{', '2', ',', '3', '}', ')', '*'};
    sii_wchar p4[] = {'(', '[', '0', '-', '9', 0x1000, ']', '{', '2', ',', '}', ')', '*'};
    sii_wchar p5[] = {'(', '[', '0', '-', '9', 0x1000, ']', '{', '3', '}', ')', '*'};
    sii_wchar p6[] = {'(', '[', '0', '-', '9', 0x1000, ']', '{', '0', ',', '3', '}', ')', '*'};
    sii_wchar p7[] = {'(', '[', '0', '-', '9', 0x1000, ']', '*', '?', ')', '*'};
    sii_wchar p8[] = {'(', '[', '0', '-', '9', 0x1000, ']', '?', '?', ')', '*'};
    sii_wchar p9[] = {'(', '[', '0', '-', '9', 0x1000, ']', '+', '?', ')', '*'};
    sii_wchar p10[] = {'(', '[', '0', '-', '9', 0x1000, ']', '{', '2', ',', '3', '}', '?', ')', '*'};
    sii_wchar p11[] = {'(', '[', '0', '-', '9', 0x1000, ']', '{', '2', ',', '}', '?', ')', '*'};
    sii_wchar p12[] = {'(', '[', '0', '-', '9', 0x1000, ']', '{', '3', '}', '?', ')', '*'};
    sii_wchar p13[] = {'(', '[', '0', '-', '9', 0x1000, ']', '{', '0', ',', '3', '}', '?', ')', '*'};

    sii_wchar s0[] = {'b'};

    /* 'b'.match(/([0-9\u1000]*)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]+)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]{2,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]{2,})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]{3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]{0,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]*?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]??)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p8, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]+?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p9, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]{2,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p10, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]{2,}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]{3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p12, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([0-9\u1000]{0,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p13, s0, FRegExp_FLAG_NONE, 0, r);
}
{
    sii_wchar p0[] = {'(', '[', '^', 'b', ']', '*', ')', '*'};
    sii_wchar p1[] = {'(', '[', '^', 'b', ']', '?', ')', '*'};
    sii_wchar p2[] = {'(', '[', '^', 'b', ']', '+', ')', '*'};
    sii_wchar p3[] = {'(', '[', '^', 'b', ']', '{', '2', ',', '3', '}', ')', '*'};
    sii_wchar p4[] = {'(', '[', '^', 'b', ']', '{', '2', ',', '}', ')', '*'};
    sii_wchar p5[] = {'(', '[', '^', 'b', ']', '{', '3', '}', ')', '*'};
    sii_wchar p6[] = {'(', '[', '^', 'b', ']', '{', '0', ',', '3', '}', ')', '*'};
    sii_wchar p7[] = {'(', '[', '^', 'b', ']', '*', '?', ')', '*'};
    sii_wchar p8[] = {'(', '[', '^', 'b', ']', '?', '?', ')', '*'};
    sii_wchar p9[] = {'(', '[', '^', 'b', ']', '+', '?', ')', '*'};
    sii_wchar p10[] = {'(', '[', '^', 'b', ']', '{', '2', ',', '3', '}', '?', ')', '*'};
    sii_wchar p11[] = {'(', '[', '^', 'b', ']', '{', '2', ',', '}', '?', ')', '*'};
    sii_wchar p12[] = {'(', '[', '^', 'b', ']', '{', '3', '}', '?', ')', '*'};
    sii_wchar p13[] = {'(', '[', '^', 'b', ']', '{', '0', ',', '3', '}', '?', ')', '*'};

    sii_wchar s0[] = {'b'};

    /* 'b'.match(/([^b]*)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]+)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]{2,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]{2,})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p4, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]{3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p5, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]{0,3})* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p6, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]*?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p7, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]??)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p8, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]+?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p9, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]{2,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p10, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]{2,}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p11, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]{3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p12, s0, FRegExp_FLAG_NONE, 0, r);

    /* 'b'.match(/([^b]{0,3}?)* /) */
    SET_RESULT_2(r, 0,0, -1,-1);
    EXEC_REGEXP(&bag, p13, s0, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_17(void)
{
    /* Test for assertions */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'^', 'a'};
    sii_wchar p1[] = {'^', 'b'};
    sii_wchar p2[] = {'^', 'a', 'b', '*', 'c'};
    sii_wchar p3[] = {'^'};
    sii_wchar s0[] = {'a', 'b', 'c', 'c'};
    sii_wchar s1[] = {'A', 'B', 'C', 'C'};

    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0,3);
    EXEC_REGEXP(&bag, p2, s1, FRegExp_FLAG_CASELESS, 0, r);

    SET_RESULT_1(r, 0,0);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_NONE, 1, r);

}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_18(void)
{
    /* Test for 'one-letter special' */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'a'};
    sii_wchar p1[] = {'A'};
    sii_wchar p2[] = {'\\', '['};
    sii_wchar s0[] = {'a', 'b', 'c', 'a', 'b', 'c', 'a'};
    sii_wchar s1[] = {'A', 'b', 'C', 'a', 'B', 'C', 'A'};
    sii_wchar s2[] = {'[', 'b', 'C', '[', 'B', 'c', '['};

    /* NONE option */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 3,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 1, r);

    SET_RESULT_1(r, 3,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 3, r);

    SET_RESULT_1(r, 6,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 4, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 7, r);

    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 3,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 1, r);

    SET_RESULT_1(r, 3,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 3, r);

    SET_RESULT_1(r, 6,1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 4, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 7, r);

    /* CASELESS option */
    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 0, r);

    SET_RESULT_1(r, 3,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_CASELESS, 1, r);

    SET_RESULT_1(r, 3,1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_CASELESS, 3, r);

    SET_RESULT_1(r, 6,1);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 4, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_CASELESS, 7, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_CASELESS, 7, r);

}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_19(void)
{
    /* Test for difficult ANCHORED flag */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p0[] = {'a'};
    sii_wchar p1[] = {'a', '*'};
    sii_wchar p2[] = {'a', 'b', '*'};
    sii_wchar p3[] =  {'b', '*'};
    sii_wchar s0[] = {'a', 'b', 'b', 'b'};

    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_ANCHORED, 0, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_ANCHORED, 1, r);

    SET_RESULT_1(r, 0,1);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_ANCHORED, 0, r);

    SET_RESULT_1(r, 3,0);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_ANCHORED, 3, r);

    SET_RESULT_1(r, 4,0);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_ANCHORED, 4, r);

    SET_RESULT_1(r, 0,4);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_ANCHORED, 0, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p2, s0, FRegExp_FLAG_ANCHORED, 1, r);

    SET_RESULT_1(r, 2,2);
    EXEC_REGEXP(&bag, p3, s0, FRegExp_FLAG_ANCHORED, 2, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_20(void)
{
 /* test for complex pattern with the many same letters */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    sii_wchar p1[] = {'b', '*', 'b', '+'};
    sii_wchar p2[] = {'a', '?', 'a', '?', 'a', '?', 'a', '?', 'a', '?'};
    sii_wchar p3[] = {'a', '?', 'a', '?', 'a', '?', 'a', '?', 'a', '?', 'a', 'a', 'a', 'a', 'a'};
    sii_wchar p4[] = {'\\', '?',  '?','\\', '?',  '?','\\', '?',  '?','\\', '?',  '?','\\', '?',  '?'};

    sii_wchar s0[] = {'a', 'b', 'b', 'b', 'b', 'b','b', 'b', 'b'};
    sii_wchar s1[] = {'a', 'b', 'b', 'b', 'b', 'b','b', 'b', 'c'};
    sii_wchar s2[] = {'a', 'a', 'a', 'a', 'a'};
    sii_wchar s3[] = {'a', 'a', 'a', 'a', 'a', 'a', 'a'};
    sii_wchar s4[] = {'?', '?', '?', '?', '?'};

    SET_RESULT_1(r, 1, 8);
    EXEC_REGEXP(&bag, p1, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 1, 7);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 5);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 5);
    EXEC_REGEXP(&bag, p2, s3, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 5);
    EXEC_REGEXP(&bag, p3, s2, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 7);
    EXEC_REGEXP(&bag, p3, s3, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 5);
    EXEC_REGEXP(&bag, p4, s4, FRegExp_FLAG_NONE, 0, r);
}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_21(void)
{
    /* test for the following letter of \c is illegal, ECMA-262 3rd says nothing */

    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{

    sii_wchar p0[] = {'\\', 'c'};
    sii_wchar p1[] = {'\\', 'c', 'A'};
    sii_wchar p2[] = {'\\', 'c', 'Z'};
    sii_wchar p3[] = {'\\', 'c', 'a'};
    sii_wchar p4[] = {'\\', 'c', 'z'};
    sii_wchar p5[] = {'\\', 'c', '@'};
    sii_wchar p6[] = {'\\', 'c', '['};
    sii_wchar p7[] = {'\\', 'c', '[', 'a'};
    sii_wchar p8[] = {'\\', 'c', '[', 'a', ']'};

    sii_wchar s0[] = {'c'};
    sii_wchar s1[] = {0x01};
    sii_wchar s2[] = {0x1a};
    sii_wchar s5[] = {'c', '@'};
    sii_wchar s6[] = {'c', '['};
    sii_wchar s7[] = {'c', '[', 'a'};
    sii_wchar s8[] = {'c', 'a'};

    SET_RESULT_1(r, 0, 1);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 1);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 1);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 1);
    EXEC_REGEXP(&bag, p3, s1, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 1);
    EXEC_REGEXP(&bag, p4, s2, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 2);
    EXEC_REGEXP(&bag, p5, s5, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p6, s6, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_ERR(r);
    EXEC_REGEXP(&bag, p7, s7, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 2);
    EXEC_REGEXP(&bag, p8, s8, FRegExp_FLAG_NONE, 0, r);

}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

static void
test_22(void)
{
    exec_result r;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

{
    /* test for - and \ in a class */

    sii_wchar p0[] = {'[', '\\', '7', '-', '\\', 'b', ']', '+'};
    sii_wchar p1[] = {'[', 'A', '-', '\\', 'B', ']', '+'};
    sii_wchar p2[] = {'[', 'a', '-', '\\', 'd', ']', '+'};

    sii_wchar s0[] = {0x07, '\b', 0x09};
    sii_wchar s1[] = {'A', 'B', 'C'};
    sii_wchar s2[] = {'a', '-', '0', 'b'};

    SET_RESULT_1(r, 0, 2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 2);
    EXEC_REGEXP(&bag, p1, s1, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 0, 3);
    EXEC_REGEXP(&bag, p2, s2, FRegExp_FLAG_NONE, 0, r);

}
{
    /* test for step-stone */

    sii_wchar p0[] = {'a', '{', '1', '}', 'b', '+', '|', 'c', '+', 'd', '{', '1', '}'};

    sii_wchar s0[] = {'a', 'b', 'c', 'd'};
    sii_wchar s1[] = {'a', 'c', 'b', 'd'};

    SET_RESULT_1(r, 0, 2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_1(r, 2, 2);
    EXEC_REGEXP(&bag, p0, s0, FRegExp_FLAG_NONE, 2, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 0, r);

    SET_RESULT_0(r);
    EXEC_REGEXP(&bag, p0, s1, FRegExp_FLAG_NONE, 2, r);

}

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}
/*=========================================================================*/

#ifdef MEASURING_TIME

#define DEEP_COMPILE_LOOP 100000 /* 100000 */
#define DEEP_EXEC_LOOP 20000     /*  20000 */
#define PACKER_LOOP 10000        /*  10000 */

#include <stdio.h>
#include <time.h>

static sii_int
get_msec(void)
{
    return (clock()/(CLOCKS_PER_SEC/1000));
}

/*=========================================================================*/

static void
test_97(void)
{
    /* Measuring time for deep recursive compile */

    sii_char p0[] ={\
"((0(1(2(3(4(5(\\B(\\W(\\D(\\S(\\b(\\w(\\d(\\s(a(b((c)|(d)([e]{2,10}(\\b|\\s(f|[^\\u0010-\\u0100]+)(g?(h|i)*(j(?!k))))))[\\s]([\\S]))"\
"a(b((c)|(d)([e]{2,10}(\\b|\\s(f|[^\\u0010-\\u0100]+)(g?(h|i)*(j(?!k))))))[\\s]([\\S])))))))))))))))))"\
"(0(1(2(3(4(5(\\B(\\W(\\D(\\S(\\b(\\w(\\d(\\s(a(b((c)|(d)([e]{2,10}(\\b|\\s(f|[^\\u0010-\\u0100]+)(g?(h|i)*(j(?!k))))))[\\s]([\\S]))"\
"a(b((c)|(d)([e]{2,10}(\\b|\\s(f|[^\\u0010-\\u0100]+)(g?(h|i)*(j(?!k))))))[\\s]([\\S])))))))))))))))))"\
"(0(1(2(3(4(5(\\B(\\W(\\D(\\S(\\b(\\w(\\d(\\s(a(b((c)|(d)([e]{2,10}(\\b|\\s(f|[^\\u0010-\\u0100]+)(g?(h|i)*(j(?!k))))))[\\s]([\\S]))"\
"a(b((c)|(d)([e]{2,10}(\\b|\\s(f|[^\\u0010-\\u0100]+)(g?(h|i)*(j(?!k))))))[\\s]([\\S])))))))))))))))))"\
"(0(1(2(3(4(5(\\B(\\W(\\D(\\S(\\b(\\w(\\d(\\s(a(b((c)|(d)([e]{2,10}(\\b|\\s(f|[^\\u0010-\\u0100]+)(g?(h|i)*(j(?!k))))))[\\s]([\\S]))"\
"a(b((c)|(d)([e]{2,10}(\\b|\\s(f|[^\\u0010-\\u0100]+)(g?(h|i)*(j(?!k))))))[\\s]([\\S]))))))))))))))))))"\
    };
    sii_wchar p1[SII_ARRAYSIZE(p0) - 1];

    FRegExp *re;
    sii_int i, msec;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

    for (i = 0; i < SII_ARRAYSIZE(p1); i++) {
        p1[i] = p0[i];
    }
    msec = get_msec();
    for (i = 0; i < DEEP_COMPILE_LOOP; i++) {
        re = FRegExp_New(&bag, p1, SII_ARRAYSIZE(p1), FRegExp_FLAG_NONE, sii_nil, sii_nil);
        FRegExp_Delete(re);
    }
    msec = get_msec() - msec; printf("Deep recursive compile %d msec.\n", msec);

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

/*=========================================================================*/

static void
test_98(void)
{
    /* Measuring time for deep recursive exec */

    sii_char p0[] = {"^([a-zA-Z0-9-_.]+)\\s*\\(\\d+(\\.\\d+)*\\s*(,\\s*\\d+(\\.\\d+)*)*\\)\\s*$"};
    sii_char s0[] ={\
    "backlog (0.31.1, 0.31.0, 0.30.0, 0.29.0, 0.28.0, 0.26.0, 0.25.0, 0.24.0,"\
    "0.23.1, 0.23.0, 0.22.1, 0.22.0, 0.21.3, 0.21.2, 0.21.1, 0.21.0, 0.20.1, 0.20.0,"\
    "0.19.0, 0.18.0, 0.17.6, 0.17.5, 0.17.4, 0.17.3, 0.17.2, 0.17.1, 0.17.0, 0.16.0,"\
    "0.15.1, 0.15.0, 0.14.4, 0.14.3, 0.14.2, 0.14.1, 0.14.0, 0.13.1, 0.13.0, 0.12.4,"\
    "0.12.3, 0.12.2, 0.12.1, 0.12.0, 0.11.0, 0.10.8, 0.10.7, 0.10.6, 0.10.5, 0.10.4,"\
    "0.10.3, 0.10.2, 0.10.1, 0.10.0, 0.9.1, 0.9.0, 0.8.1, 0.8.0, 0.7.12, 0.7.11,"\
    "0.7.10, 0.7.9, 0.7.8, 0.7.7, 0.7.6, 0.7.5, 0.7.4, 0.7.3, 0.7.2, 0.7.1, 0.7.0,"\
    "0.6.6, 0.6.5, 0.6.4, 0.6.3, 0.6.2, 0.6.1, 0.6.0, 0.5.10, 0.5.9, 0.5.8, 0.5.7,"\
    "0.5.6, 0.5.5, 0.5.4, 0.5.3, 0.5.2, 0.5.1, 0.5.0, 0.4.0, 0.3.9, 0.3.8, 0.3.7,"\
    "0.3.6, 0.3.5, 0.3.4, 0.3.3, 0.3.2, 0.3.1, 0.3.0, 0.2.1, 0.2.0, 0.1.2, 0.1.1,"\
    "0.1.0, 0.0.5, 0.0.4, 0.0.3, 0.0.2, 0.0.1, 0.0.0)"};
    sii_wchar p1[SII_ARRAYSIZE(p0) - 1];
    sii_wchar s1[SII_ARRAYSIZE(s0) - 1];

    FRegExp *re;
    sii_int rc, i, msec;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

    for (i = 0; i < SII_ARRAYSIZE(p1); i++) {
        p1[i] = p0[i];
    }
    for (i = 0; i < SII_ARRAYSIZE(s1); i++) {
        s1[i] = s0[i];
    }
    re = FRegExp_New(&bag, p1, SII_ARRAYSIZE(p1), FRegExp_FLAG_NONE, sii_nil, sii_nil);
    msec = get_msec();
    for (i = 0; i < DEEP_EXEC_LOOP; i++) {
        rc = FRegExp_Exec(re, s1, SII_ARRAYSIZE(s1), 0, FRegExp_FLAG_NONE);
    }
    FRegExp_Delete(re);
    msec = get_msec() - msec; printf("Deep recursive exec %d msec.\n", msec);

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

/*=========================================================================*/

static void
test_99(void)
{
    /* Measuring time for Javascript PACKER */

    sii_char *pp0[] = {
"\\b0\\b", "\\b1\\b", "\\b2\\b", "\\b3\\b", "\\b4\\b", "\\b5\\b", "\\b6\\b", "\\b7\\b", "\\b8\\b", "\\b9\\b",
"\\ba\\b", "\\bb\\b", "\\bc\\b", "\\bd\\b", "\\be\\b", "\\bf\\b", "\\bg\\b", "\\bh\\b", "\\bi\\b", "\\bj\\b",
"\\bk\\b", "\\bl\\b", "\\bm\\b", "\\bn\\b", "\\bo\\b", "\\bp\\b", "\\bq\\b", "\\br\\b", "\\bs\\b", "\\bt\\b",
"\\bu\\b", "\\bv\\b", "\\bw\\b", "\\bx\\b", "\\by\\b", "\\bz\\b",
"\\bA\\b", "\\bB\\b", "\\bC\\b", "\\bD\\b", "\\bE\\b", "\\bF\\b", "\\bG\\b", "\\bH\\b"
};
    sii_char s0[] =
"7 m(){0.1('t').2=0.1('3').r;0.1('n').2=0.1('3').q;0.1('w').2=0.1('3').s;0.1('z').2=0.1('3').G;0.1('F').2=0.1('3').E;0.1('C').2=0.1('3').y;0.1('B').2=0.1('3').A;0.1('o').2=0.1('3').D}"\
"7 8(){0.1('3').4.k=6(0.1('9').2);0.1('3').4.i=6(0.1('e').2);0.1('3').4.h=6(0.1('f').2);0.1('3').4.j=6(0.1('g').2);m()}"\
"7 x(){0.1('9').2=\"l\";0.1('e').2=\"l\";0.1('f').2=\"5\";0.1('g').2=\"5\";8()}"\
"7 p(a){c b=6(0.1('9').2)+a;0.1('3').4.k=b;0.1('9').2=b.d();8()}"\
"7 u(a){c b=6(0.1('e').2)+a;0.1('3').4.i=b;0.1('e').2=b.d();8()}"\
"7 v(a){c b=6(0.1('f').2)+a;0.1('3').4.h=b;0.1('f').2=b.d();8()}"\
"7 H(a){c b=6(0.1('g').2)+a;0.1('3').4.j=b;0.1('g').2=b.d();8()}";

    sii_wchar *pp1[SII_ARRAYSIZE(pp0)];
    sii_wchar p1[SII_ARRAYSIZE(pp0) * 5];
    sii_wchar s1[SII_ARRAYSIZE(s0) - 1];

    FRegExp *re;
    sii_int msec, rc, i, j, last_offset, dummy;
    sii_int match_count;
    FVarBag varbag;
    FBag bag;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBag_Initialize(&bag, &varbag));

    for (i = 0; i < SII_ARRAYSIZE(pp1); i++) {
        pp1[i] = p1 + i * 5;
        for (j = 0; j < 5; j++) {
            p1[i * 5 + j] = *(pp0[i] + j);
        }
    }
    for (i = 0; i < SII_ARRAYSIZE(s1); i++) {
        s1[i] = s0[i];
    }

    msec = get_msec(); match_count = 0;
    for (i = 0; i < PACKER_LOOP; i++) {
        for (j = 0; j < SII_ARRAYSIZE(pp1); j++) {
            re = FRegExp_New(&bag, pp1[j], 5, FRegExp_FLAG_NONE, sii_nil, sii_nil);
            last_offset = 0;
            for (;;) {
                rc = FRegExp_Exec(re, s1, SII_ARRAYSIZE(s1), last_offset, FRegExp_FLAG_NONE);
                if (rc < 1) {
                    break;
                }
                FRegExp_MatchedOffset(re, 0, &dummy, &last_offset);
                match_count++;
            }
            FRegExp_Delete(re);
        }
    }
    msec = get_msec() - msec; printf("PACKER %d msec.(%d)\n", msec, match_count);

    FBag_Finalize(&bag);
    FVarBag_Finalize(&varbag);
}

#endif /* MEASURING_TIME */

/*=========================================================================*/

SII_UT_TESTCASE(sii_nil) void
test_0001(utFTestFixture *in_fixture)
{
    test_01();
    test_02();
    test_03();
    test_04();
    test_05();
    test_06();
    test_07();
    test_08();
    test_09();
    test_10();
    test_11();
    test_12();
    test_13();
    test_14();
    test_15();
    test_16();
    test_17();
    test_18();
    test_19();
    test_20();
    test_21();
    test_22();

#ifdef MEASURING_TIME
    printf("---- Start measuring time --------\n");
    test_97();
    printf("------------\n");
    test_98();
    printf("------------\n");
    test_99();
    printf("----- Done! ----------------------\n");
#endif
}

