# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

import sys, re, time

# variable

# file, table name, .... constant
# paths are relative to the 'src/' directory
IN_TXT_DIR = "./"
IN_TXT_FNAME = "ctype.txt"
OUT_C_DIR = "./"
OUT_C_FNAME = "sii_clib_ctype.c"
OUT_H_DIR = "../include/sii/"
OUT_H_FNAME = "ctype.h"

H_GUARD = "SII_CLIB_CTYPE_H"

IS_FLAG_PREFIX = "SII_AC_ISCTYPE_"
IS_FUNC_PREFIX = "sii_ac_is"
IS_TABLE_NAME = "cSiiAcIsCTypeTable"
IS_TABLE_SIZE = 256

TO_FUNC_PREFIX = "sii_ac_to"
TO_TABLE_NAME_FORM = "cSiiAcTo%sTable"
TO_TABLE_SIZE = 256

# 'is' table
g_is_table = [0] * IS_TABLE_SIZE

# 'is' single flag info
g_is_sflag = []
g_is_sflag_condlist = {}
g_is_sflag_bit = {}

# 'is' multiple flag info
g_is_mflag = []
g_is_mflag_condlist = {}

# 'is' function info
g_is_func = {}

# 'to' info
g_to_table_name = []
g_to_condlist = {}

# 'to' function info
g_to_func = {}


# function
def char_code (in_s, in_limit, in_flag_type, in_flag_name):
    c = -1
    p = re.compile(r"^'(\\'|.)'")
    m = p.match(in_s)
    if m:
        s = m.group()
        if s[1] != '\\':
            c = ord(s[1])
        else:
            c = ord(s[2])
    else:
        p = re.compile(r"^0x[0-9a-fA-F]+")
        m = p.match(in_s)
        if m:
            s = m.group()
            c = int(s, 16)
    if c >= 0 and c < in_limit:
        return c, p.sub("", in_s)
    print "Invalid condition. (%s%s:%s)" % (in_flag_type, in_flag_name, in_s)
    sys.exit()

# open files (leave error handling to system)
txt_fp = open(IN_TXT_DIR + IN_TXT_FNAME, 'r')
h_fp = open(OUT_H_DIR + OUT_H_FNAME, 'w')
c_fp = open(OUT_C_DIR + OUT_C_FNAME, 'w')

# read txt file
p = re.compile(r"^(!|%|&)(\S+)\s+(\S+)\s+(.*)$")
for line in txt_fp.readlines():
    m = p.match(line)
    if m:
        flag_type = m.group(1)
        flag_name = m.group(2)
        func_name = m.group(3)
        cond_list = m.group(4)
        if flag_type == "!":
            g_is_sflag.append(flag_name)
            g_is_func[flag_name] = func_name
            g_is_sflag_condlist[flag_name] = cond_list
        elif flag_type == "%":
            g_is_mflag.append(flag_name)
            g_is_func[flag_name] = func_name
            g_is_mflag_condlist[flag_name] = cond_list
        else: # flag_type == "&"
            g_to_table_name.append(flag_name)
            g_to_func[flag_name] = func_name
            g_to_condlist[flag_name] = cond_list

# determine 'is' table type
if (len(g_is_sflag) <= 8):
    is_table_type = "sii_byte"
elif (len(g_is_sflag) <= 16):
    is_table_type = "sii_half"
elif (len(g_is_sflag) <= 32):
    is_table_type = "sii_word"
else:
    print "Too many flags."
    sys.exit()

# create 'is' table
bit = 1;
p0 = re.compile(r"^\s*-\s*")
p1 = re.compile(r"^\s*,\s*")
for flag_name in g_is_sflag:
    g_is_sflag_bit[flag_name] = bit
    cond_list = g_is_sflag_condlist[flag_name]
    while 1:
        start, cond_list = char_code(cond_list, IS_TABLE_SIZE, "!", flag_name);
        if p0.match(cond_list):
            cond_list = p0.sub("", cond_list)
            end, cond_list = char_code(cond_list, IS_TABLE_SIZE, "!", flag_name)
        else:
            end = start
        for i in range(start, end + 1):
            g_is_table[i] += bit;
        if p1.match(cond_list):
            cond_list = p1.sub("", cond_list)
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

# related 'is'
s += "/* isxxx */\n\n"

# print 'is' single flag
if is_table_type == "sii_byte":
    d = 2
elif is_table_type == "sii_half":
    d = 4
else:
    d = 8
f = "#define %%s%%s 0x%%0%dx\n" % (d)
for flag_name in g_is_sflag:
    s += f % (IS_FLAG_PREFIX, flag_name, g_is_sflag_bit[flag_name])
s += "\n"

# print 'is' multiple flag
p = re.compile(r"\s*,\s*")
for flag_name in g_is_mflag:
    s += "#define %s%s (" % (IS_FLAG_PREFIX, flag_name)
    cond_list = g_is_mflag_condlist[flag_name]
    o = 0
    for cond in p.split(cond_list):
        if o:
            s += " | "
        s += "%s%s" % (IS_FLAG_PREFIX, cond)
        o = 1
    s += ")\n"
s += "\n"

# print 'is' table
s += "extern SII_ROM %s %s[%d];\n\n" % (is_table_type, IS_TABLE_NAME, IS_TABLE_SIZE)

# print 'is' functions
s += "#define sii_ac_isctype(c,type) (%s[(c)] & (type))\n" % (IS_TABLE_NAME)
#s += "sii_bool (sii_isctype)(sii_int in_c, sii_int in_type);\n"
s += "\n"
for flags in (g_is_sflag, g_is_mflag):
    for flag_name in flags:
        func_name = g_is_func[flag_name]
        if func_name != "-":
            s += "#define %s%s(c) (sii_ac_isctype((c),%s%s))\n" % (IS_FUNC_PREFIX, func_name, IS_FLAG_PREFIX, flag_name)
s += "\n"
s += "typedef sii_bool (*sii_ac_ctype_proc)(sii_int in_c);\n\n"
for flags in (g_is_sflag, g_is_mflag):
    for flag_name in flags:
        func_name = g_is_func[flag_name]
        if func_name != "-":
            s += "sii_bool (%s%s)(sii_int in_c);\n" % (IS_FUNC_PREFIX, func_name)
s += "\n"

# related 'to'
s += "/* toxxx */\n\n"

# print 'to' tables
for table_name in g_to_table_name:
    s += "extern SII_ROM sii_char "
    s += TO_TABLE_NAME_FORM % (table_name)
    s += "[%d];\n" % (TO_TABLE_SIZE)
s += "\n"

# print 'to' functions
for table_name in g_to_table_name:
    func_name = g_to_func[table_name]
    if func_name != "-":
        s += "#define %s%s(c) sii_reint_cast(sii_int, " % (TO_FUNC_PREFIX, func_name)
        s += TO_TABLE_NAME_FORM % (table_name)
        s += "[(c)])\n"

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

# related 'is'
s += "/* isxxx */\n\n"

# print 'is' table
s += "SII_ROM %s %s[%d] = {\n    " % (is_table_type, IS_TABLE_NAME, IS_TABLE_SIZE)
if is_table_type == "sii_byte":
    d = 2
elif is_table_type == "sii_half":
    d = 4
else:
    d = 8
f0 = "0x%%0%dx, " % (d)
f1 = "0x%%0%dx,\n    " % (d)
f2 = "0x%%0%dx" % (d)
i = 1
for c in g_is_table:
    if i == IS_TABLE_SIZE:
        s += f2 % (c)
    elif i % 8 == 0:
        s += f1 % (c)
    else:
        s += f0 % (c)
    i += 1
s += "\n};\n"

# print 'is' function

#s += """
#sii_bool
#(sii_ac_isctype)(sii_int in_c, sii_int in_type)
#{
#    SII_ASSERT(0 <= in_c && in_c <= %d);
#
#    return (%s[in_c] & in_type) != 0;
#}
#""" % (IS_TABLE_SIZE - 1, IS_TABLE_NAME)

s += "\n/* The definitions of 'real' functions (not macros) */\n"
for flag in (g_is_sflag, g_is_mflag):
    for flag_name in flag:
        func_name = g_is_func[flag_name]
        if func_name != "-":
            s += """
sii_bool
(%s%s)(sii_int in_c)
{
    return %sctype(in_c, %s%s);
}
""" % (IS_FUNC_PREFIX, func_name, IS_FUNC_PREFIX, IS_FLAG_PREFIX, flag_name)
s += "\n"

# related 'to'
s += "/* toxxx */\n\n"

# print 'to' tables
f0 = "0x%02x, "
f1 = "0x%02x,\n    "
f2 = "0x%02x"
p0 = re.compile(r"^\s*\[\s*")
p1 = re.compile(r"^\s*\]\s*")
p2 = re.compile(r"^\s*-\s*")
p3 = re.compile(r"^\s*,\s*")
p4 = re.compile(r"^\+")
src_table = [i for i in range(TO_TABLE_SIZE)]
for table_name in g_to_table_name:
    # create toxxx table
    dst_table = [i for i in range(TO_TABLE_SIZE)]
    cond_list = g_to_condlist[table_name]
    while 1:
        repeat = 0
        cond_list = p0.sub("", cond_list)
        dst_start, cond_list = char_code(cond_list, TO_TABLE_SIZE, "&", table_name)
        if p2.match(cond_list):
            cond_list = p2.sub("", cond_list)
            dst_end, cond_list = char_code(cond_list, TO_TABLE_SIZE, "&", table_name)
        else:
            dst_end = dst_start
        cond_list = p3.sub("", cond_list)
        src_start, cond_list = char_code(cond_list, TO_TABLE_SIZE, "&", table_name)
        if p2.match(cond_list):
            cond_list = p2.sub("", cond_list)
            src_end, cond_list = char_code(cond_list, TO_TABLE_SIZE, "&", table_name)
        else:
            src_end = src_start
            if p4.match(cond_list):
                repeat = 1
                cond_list = p4.sub("", cond_list)
        if repeat:
            for i in range(dst_start, dst_end + 1):
               dst_table[i] = src_start
        else:
            if dst_end - dst_start != src_end - src_start:
                print "Invalid condition. (%s%s:%s)" % ("&", table_name, g_to_condlist[table_name])
                sys.exit()
            for i in range(dst_end - dst_start + 1):
               dst_table[dst_start + i] = src_table[src_start + i]
        cond_list = p1.sub("", cond_list)
        if p3.match(cond_list):
            cond_list = p3.sub("", cond_list)
        else:
            break
    # print toxxx table
    s += "SII_ROM sii_char "
    s += TO_TABLE_NAME_FORM % (table_name)
    s += "[%d] = {\n    " % (TO_TABLE_SIZE)
    i = 1
    for c in dst_table:
        if i == TO_TABLE_SIZE:
            s += f2 % (c)
        elif i % 16 == 0:
            s += f1 % (c)
        else:
            s += f0 % (c)
        i += 1
    s += "\n};\n\n"

# flash to file
c_fp.write(s)

# close files
txt_fp.close()
h_fp.close()
c_fp.close()
