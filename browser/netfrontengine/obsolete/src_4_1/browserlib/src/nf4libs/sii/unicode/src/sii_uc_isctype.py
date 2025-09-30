# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

import sys, re, time

IN_TXT_DIR = "./"
IN_TXT_FNAME = "sii_uc_isctype.txt"
OUT_C_DIR = "./"
OUT_C_FNAME = "sii_uc_isctype.c"
OUT_H_DIR = "../include/sii/"
OUT_H_FNAME = "uc_isctype.h"

H_GUARD = "SII_CTYPE_H"

FLAG_PREFIX = "SII_UC_IS"
FUNC_PREFIX = "sii_uc_is"
TABLE_NAME = "cSiiUcIsCtypeLatin1Table"
TABLE_SIZE = 256

# table
g_table = [0] * TABLE_SIZE

# single flag info
g_sflag = []
g_sflag_condlist = {}
g_sflag_bit = {}

# multiple flag info
g_mflag = []
g_mflag_condlist = {}

# function info
g_func = {}


# function
def char_code (in_s, in_flag_type, in_flag_name):
    c = -1
    r = re.compile(r"^'(\\'|.)'")
    m = r.match(in_s)
    if m:
        s = m.group()
        if s[1] != '\\':
            c = ord(s[1])
        else:
            c = ord(s[2])
    else:
        r = re.compile(r"^0x[0-9a-fA-F]+")
        m = r.match(in_s)
        if m:
            s = m.group()
            c = int(s, 16)
        else:
            print "Invalid condition. (%s%s:%s)" % (in_flag_type, in_flag_name, in_s)
            sys.exit()
    return c, r.sub("", in_s)

# open files
txt_fp = open(IN_TXT_DIR + IN_TXT_FNAME, 'r')
h_fp = open(OUT_H_DIR + OUT_H_FNAME, 'w')
c_fp = open(OUT_C_DIR + OUT_C_FNAME, 'w')

# read txt file
r0 = re.compile(r"^(!|%)(\S+)\s+(\S+)\s+(.*)$")
r1 = re.compile(r"\S*#.*$")
for line in txt_fp.readlines():
    m = r0.match(line)
    if m:
        flag_type = m.group(1)
        flag_name = m.group(2)
        func_name = m.group(3)
        cond_list = m.group(4)
        m = r1.match(cond_list)
        if m:
            cond_list = r1.sub(cond_list)
        if flag_type == "!":
            g_sflag.append(flag_name)
            g_func[flag_name] = func_name
            g_sflag_condlist[flag_name] = cond_list
        else: # flag_type == "%"
            g_mflag.append(flag_name)
            g_func[flag_name] = func_name
            g_mflag_condlist[flag_name] = cond_list

# determine table type
if (len(g_sflag) <= 8):
    table_type = "sii_byte"
elif (len(g_sflag) <= 16):
    table_type = "sii_half"
elif (len(g_sflag) <= 32):
    table_type = "sii_word"
else:
    print "Too many singel flags."
    sys.exit()

# create table
bit = 1;
r0 = re.compile(r"^\s*-\s*")
r1 = re.compile(r"^\s*,\s*")
for flag_name in g_sflag:
    g_sflag_bit[flag_name] = bit
    cond_list = g_sflag_condlist[flag_name]
    while 1:
        start, cond_list = char_code(cond_list, "!", flag_name);
        if r0.match(cond_list):
            cond_list = r0.sub("", cond_list)
            end, cond_list = char_code(cond_list, "!", flag_name)
        else:
            end = start
        for i in xrange(start, end + 1):
            g_table[i] += bit;
        if r1.match(cond_list):
            cond_list = r1.sub("", cond_list)
        else:
            if cond_list:
                print "Invalid condition. (%s%s:%s)" % ("!", flag_name, cond_list)
                sys.exit()
            else:
                break
    bit = bit << 1

# print out header file

# print prologue
s = """/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-%s ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef %s
#define %s

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

""" % (time.localtime().tm_year, H_GUARD, H_GUARD)

# print single flag
if table_type == "sii_byte":
    d = 2
elif table_type == "sii_half":
    d = 4
else:
    d = 8
f = "#define %%s%%s 0x%%0%dx\n" % (d)
for flag_name in g_sflag:
    s += f % (FLAG_PREFIX, flag_name, g_sflag_bit[flag_name])
s += "\n"

# print multiple flag
r = re.compile(r"\s*,\s*")
for flag_name in g_mflag:
    s += "#define %s%s (" % (FLAG_PREFIX, flag_name)
    cond_list = g_mflag_condlist[flag_name]
    o = 0
    for cond in r.split(cond_list):
        if o:
            s += " | "
        s += "%s%s" % (FLAG_PREFIX, cond)
        o = 1
    s += ")\n"
s += "\n"

# print table
s += "extern SII_ROM %s %s[%d];\n\n" % (table_type, TABLE_NAME, TABLE_SIZE)

# print functions
s += "#define sii_uc_isctype_latin1(c,type) (%s[(c)] & (type))\n\n" % (TABLE_NAME)
for flags in (g_sflag, g_mflag):
    for flag_name in flags:
        func_name = g_func[flag_name]
        if func_name != "-":
            s += "#define %s%s_latin1(c) (sii_uc_isctype_latin1((c),%s%s))\n" %\
            (FUNC_PREFIX, func_name, FLAG_PREFIX, flag_name)
s += "\n"

s += "sii_bool sii_uc_isctype(sii_int in_c, sii_int in_ctype);\n\n"
for flags in (g_sflag, g_mflag):
    for flag_name in flags:
        func_name = g_func[flag_name]
        if func_name != "-":
            s += "#define %s%s(c) (sii_uc_isctype((c),%s%s))\n" %\
            (FUNC_PREFIX, func_name, FLAG_PREFIX, flag_name)
s += "\n"

# print epilogue
s += """
SII_END_C_LINKAGE

#endif
"""

# flash to file
h_fp.write(s)

# print out c file

# print prologue
s = """/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-%s ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#include <sii/%s>

""" % (time.localtime().tm_year, OUT_H_FNAME)

# print table
s += "SII_ROM %s %s[%d] = {\n\t" % (table_type, TABLE_NAME, TABLE_SIZE)
if table_type == "sii_byte":
    d = 2
elif table_type == "sii_half":
    d = 4
else:
    d = 8
f0 = "0x%%0%dx, " % (d)
f1 = "0x%%0%dx,\n\t" % (d)
f2 = "0x%%0%dx" % (d)
i = 1
for c in g_table:
    if i == TABLE_SIZE:
        s += f2 % (c)
    elif i % 8 == 0:
        s += f1 % (c)
    else:
        s += f0 % (c)
    i += 1
s += "\n};\n"

# print function

s += """
sii_bool
sii_uc_isctype(sii_int in_c, sii_int in_ctype)
{
    if (!(in_c & ~(0xff)))
        return sii_uc_isctype_latin1(in_c, in_ctype);
    else
        return sii_false; /* Ugh!: all false other than Latin1 */
}
"""

# flash to file
c_fp.write(s)

# close files
txt_fp.close()
h_fp.close()
c_fp.close()
