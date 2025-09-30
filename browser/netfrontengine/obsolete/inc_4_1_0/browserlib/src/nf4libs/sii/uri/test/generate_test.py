# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

import re

IN_FILE = "./uristring.txt"
OUT_FILE = "./test01.c"
FILE_CHARSET = "utf-8"

str_no = 0
s = """/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/uri.h>
#include <sii/memory.h>
#include <sii/encode.h>

static sii_bool
test_issuccess(sii_wchar in_s_base[], sii_wchar in_s_rel[], sii_int in_charset, sii_wchar in_s_abs[])
{
    FURIString *uri_base, *uri_abs;
    sii_int result;
    
    if (sii_uc_strlen(in_s_base) == 0) {
        return sii_false;
    }
    if (sii_uc_strlen(in_s_rel) == 0) {
        uri_abs = FURIString_NewSS(in_s_base, sii_uc_strlen(in_s_base), in_charset, &result);
        if (result != SII_E_OK) {
            return sii_false;
        }
    } else {
        uri_base = FURIString_NewSS(in_s_base, sii_uc_strlen(in_s_base), in_charset, &result);
        if (result != SII_E_OK) {
            return sii_false;
        }
        uri_abs = FURIString_MakeAbsSS(uri_base, in_s_rel, sii_uc_strlen(in_s_rel), in_charset, &result);
        FURIString_Delete(uri_base);
        if (result != SII_E_OK) {
            return sii_false;
        }
    }
    if (uri_abs->fLength != sii_uc_strlen(in_s_abs) || 0 != sii_uc_strncmp(uri_abs->fBuffer, in_s_abs, uri_abs->fLength)) {
        FURIString_Delete(uri_abs);
        return sii_false;
    } else {
        FURIString_Delete(uri_abs);
        return !sii_false;
    }
}

#define EXEC_RESOLVE(s_base, s_rel, charset, s_abs) SII_UT_ASSERT(test_issuccess((s_base), (s_rel), (charset), (s_abs)))

"""
fr = open(IN_FILE, 'r')
r0 = re.compile(r", ")
n_base = 0
n_rel = 0
lst_rel_per_base = []
for line in fr.readlines():
    print line
    if re.match("^test_.*", line):
        s += "SII_UT_TESTCASE(sii_nil) void\n"
        s += line
        s += """(utFTestFixture *in_fixture)
{
    sii_int ok;
"""
        continue
    print line
    if re.match("^#_.*", line):
        continue;
    lst = r0.split(line)
    if lst[0]:
        s_base = lst[0]
        s_rel = lst[2]
        s_abs = lst[4]
        lst_rel_per_base.append(n_rel)
        n_base = n_base + 1
        n_rel = 1
        n_abs = 1
        us_base = unicode(s_base, FILE_CHARSET)
        print us_base
        us_rel = unicode(s_rel, FILE_CHARSET)
        us_abs = unicode(s_abs, FILE_CHARSET)
        
        s_base_code_point = "{"
        for c in us_base:
            s_base_code_point += "0x%04x, " % ord(c)
        s_base_code_point += "0x0000}"
            
        s_rel_code_point = "{"
        for c in us_rel:
            s_rel_code_point += "0x%04x, " % ord(c)
        s_rel_code_point += "0x0000}"
        
        s_abs_code_point = "{"
        for c in us_abs:
            s_abs_code_point += "0x%04x, " % ord(c)
        s_abs_code_point += "0x0000}"
        
        s += """
    /* %s + %s -> %s */
    sii_wchar s_base%d[] = %s;
    sii_wchar s_rel%d_%d[] = %s;
    sii_wchar s_abs%d_%d[] = %s;
""" % (s_base, s_rel, s_abs , n_base, s_base_code_point, n_base, n_rel, s_rel_code_point, n_base, n_abs, s_abs_code_point)
    else:
        s_rel = lst[2]
        s_abs = lst[4]
        n_rel = n_rel + 1
        n_abs = n_abs + 1
        us_rel = unicode(s_rel, FILE_CHARSET)
        us_abs = unicode(s_abs, FILE_CHARSET)
        
        s_rel_code_point = "{"
        for c in us_rel:
            s_rel_code_point += "0x%04x, " % ord(c)
        s_rel_code_point += "0x0000}"
        
        s_abs_code_point = "{"
        for c in us_abs:
            s_abs_code_point += "0x%04x, " % ord(c)
        s_abs_code_point += "0x0000}"
        
        s += """
    /* %s + %s -> %s */
    sii_wchar s_rel%d_%d[] = %s;
    sii_wchar s_abs%d_%d[] = %s;
""" % (s_base, s_rel, s_abs, n_base, n_rel, s_rel_code_point, n_base, n_abs, s_abs_code_point)
s += """
    ok = sii_package_all_initialize();
    SII_ASSERT(ok);
"""
lst_rel_per_base.append(n_rel)
n_base = 1
del lst_rel_per_base[0]
#print lst_rel_per_base
for n_rel_max in lst_rel_per_base:
    s += """
    /* test using s_base%d */""" % n_base
    for n_rel in xrange(n_rel_max):
        n_abs = n_rel = n_rel + 1
        s += """
    EXEC_RESOLVE(s_base%d, s_rel%d_%d, FCodec_CHARSET_UTF8, s_abs%d_%d);""" % (n_base, n_base, n_rel, n_base, n_abs)
    n_base = n_base + 1
s += """

    sii_package_all_finalize();
}
"""
fr.close()
fw = open(OUT_FILE, 'w')
fw.write(s)
fw.close()
