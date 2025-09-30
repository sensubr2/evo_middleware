# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

###
### This script needs the following files.
###
### <For CP932, CP936, CP949 and CP950>
###  code table which Microsoft opened to the public (now deleted, but can get from web.archive.org)
###       http://www.microsoft.com/typography/unicode/932.txt
###       http://www.microsoft.com/typography/unicode/936.txt
###       http://www.microsoft.com/typography/unicode/949.txt
###       http://www.microsoft.com/typography/unicode/950.txt
###  code chart which Microsoft open to the public.
###       http://www.microsoft.com/globaldev/reference/dbcs/932.mspx and sub pages
###       http://www.microsoft.com/globaldev/reference/dbcs/936.mspx and sub pages
###       http://www.microsoft.com/globaldev/reference/dbcs/949.mspx and sub pages
###       http://www.microsoft.com/globaldev/reference/dbcs/950.mspx and sub pages
###
### <For CP874>
###  code chart which Microsoft open to the public.
###       http://www.microsoft.com/globaldev/reference/sbcs/874.mspx
###
### <For HKSCS>
###  mapping table which Hong Kong Government open to the public.
###       http://www.ogcio.gov.hk/ccli/eng/hkscs/download/big5-iso.txt
###       http://www.ogcio.gov.hk/ccli/eng/hkscs/download/hkscs-2004-big5-iso.txt
###
### <For VISCII>
###  mapping table which Vietnamese-Standard Working Group open to the public.
###       http://www.vnet.org/vietstd/document/unicode.html
###

import sys, re, os, time

ROOT_IN_DIR = './misc/'
OUT_DIR = './'

ucm_prologue_common0 = """# /*
# *
# * Copyright(c) 2007-%d ACCESS CO., LTD.
# * All rights are reserved by ACCESS CO., LTD., whether the whole or
# * part of the source code including any modifications.
# *
# */
#      %s : %s
#
#  This file was created by misc_ucm_gen.py automatically
"""
ucm_prologue_common1 = """#
#  Created date : %s
#
#  The format description (similar ICU's .ucm):
#
#    <Unicode_code_point> charset_byte_sequence |fallback_indicator
#
#   The fallback_indicator has either following values.
#
#    0: roundtrip mapping
#       (character of Unicode side and character of Charset side are one-on-one)
#
#    1: encode fallback
#       (character of Charset side which fits character of Unicode side most)
#
#    3: decode fallback
#       (character which is registered multiplex in Charset side)
#
"""


###
### <For CP932, CP936, CP949 and CP950>
###

CP932_PROPS = {
    'CODEPAGE_NAME' : 'cp932',
    'DESCRIPTION'   : 'Japanese Shift_JIS (windows-932)',
    'CODE_TABLE_URL': 'http://www.microsoft.com/typography/unicode/932.txt',
    'CODE_CHART_URL': 'http://www.microsoft.com/globaldev/reference/dbcs/932.mspx',
    'dummy':0
}
CP936_PROPS = {
    'CODEPAGE_NAME' : 'cp936',
    'DESCRIPTION'   : 'Simplified Chinese GBK (windows-936)',
    'CODE_TABLE_URL': 'http://www.microsoft.com/typography/unicode/936.txt',
    'CODE_CHART_URL': 'http://www.microsoft.com/globaldev/reference/dbcs/936.mspx',
    'REVISE'        : {0x0080:[None],0x20ac:[[0x0080,0]]},
    'dummy':0
}
CP949_PROPS = {
    'CODEPAGE_NAME' : 'cp949',
    'DESCRIPTION'   : 'Unified Hangul Code (windows-949)',
    'CODE_TABLE_URL': 'http://www.microsoft.com/typography/unicode/949.txt',
    'CODE_CHART_URL': 'http://www.microsoft.com/globaldev/reference/dbcs/949.mspx',
    'REVISE'        : {0x00ae:[None,[0xa2e7,0]]},
    'dummy':0
}
CP950_PROPS = {
    'CODEPAGE_NAME' : 'cp950',
    'DESCRIPTION'   : 'Traditional Chinese Big5 (windows-950)',
    'CODE_TABLE_URL': 'http://www.microsoft.com/typography/unicode/950.txt',
    'CODE_CHART_URL': 'http://www.microsoft.com/globaldev/reference/dbcs/950.mspx',
    'dummy':0
}

MBSC_CP_PROPS_LIST = [CP932_PROPS, CP936_PROPS, CP949_PROPS, CP950_PROPS]

def MakeUCM_MBSC_CPxxx(in_props):
    r0 = re.compile(r'^0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)')
    r1 = re.compile(r'^DBCSTABLE.*;LeadByte\s*=\s*0x([0-9a-fA-F]+)')
    r2 = re.compile(r'^WCTABLE')
    r3 = re.compile(r'^.*Lead Byte Range')
    r4 = re.compile(r'^[^<]*?([0-9a-fA-F]+)\s+=\s+U\+([0-9a-fA-F]+)')
    r5 = re.compile(r'^CPINFO.*0x[0-9a-fA-F]+.*0x([0-9a-fA-F]+)')
    found_txt = False
    dir = ROOT_IN_DIR + in_props['CODEPAGE_NAME'] + '/'
    for root, dirs, files in os.walk(dir):
        if root != dir:
            continue
        for file_name in files:
            if file_name.find('.txt') > 0:
                found_txt = True
                break
    if not found_txt:
        print '\tERROR! : not found code table file (*.txt).'; sys.exit(1)
    decode_mapping = {}; encode_mapping = {}
    #print '\tReading %s' % (file_name)
    fp = open(dir + file_name, 'r')
    # make decode_mapping from code table
    fp.seek(0)
    unicode_subst = -1
    lead_byte = 0x0000
    for line in fp.readlines():
        if r3.match(line):
            continue
        m = r5.match(line)
        if m:
            unicode_subst = int(m.group(1), 16)
            continue
        m = r2.match(line)
        if m:
            break
        m = r1.match(line)
        if m:
            lead_byte = int(m.group(1), 16)
            continue
        m = r0.match(line)
        if m:
            unicode = int(m.group(2), 16)
            multibyte = (lead_byte << 8) + int(m.group(1), 16)
            if unicode == unicode_subst and line.find(';') == -1:
                continue
            if not decode_mapping.has_key(unicode):
                decode_mapping[unicode] = []
            decode_mapping[unicode].append(multibyte)
    # make encode_mapping from code table
    fp.seek(0)
    found_wctable = False
    for line in fp.readlines():
        if r3.match(line):
            continue
        if not found_wctable:
            m = r2.match(line)
            if m:
                found_wctable = True
            continue
        else:
            m = r0.match(line)
            if m:
                unicode = int(m.group(1), 16)
                multibyte = int(m.group(2), 16)
                if encode_mapping.has_key(unicode):
                    print '\tWARNING! : found multiplex mapping. (U%04X \\x%04X)' % (unicode, multibyte)
                encode_mapping[unicode] = multibyte
    fp.close()
    # modify decode_mapping and encode_mapping by code chart files
    for root, dirs, files in os.walk(dir):
        if root != dir:
            continue
        for file_name in files:
            if file_name.find('.txt') > 0:
                continue
            fp = open(dir + file_name, 'r')
            #print '\tReading %s' % (file_name)
            for line in fp.readlines():
                m = r4.match(line)
                if m:
                    unicode = int(m.group(2), 16)
                    multibyte = int(m.group(1), 16)
                    if not encode_mapping.has_key(unicode):
                        #print "\tMSG! : append encode_mapping <U%04X> \\x%04X" % (unicode, multibyte)
                        encode_mapping[unicode] = multibyte
                    if not decode_mapping.has_key(unicode):
                        #print "\tMSG! : append decode_mapping \\x%04X <U%04X>" % (multibyte, unicode)
                        decode_mapping[unicode] = []
                        decode_mapping[unicode].append(multibyte)
                    else:
                        found_multibyte = False
                        for c in decode_mapping[unicode]:
                            if c == multibyte:
                                found_multibyte = True
                                break
                        if not found_multibyte:
                            #print "\tMSG! : append decode_mapping \\x%04X <U%04X>" % (multibyte, unicode)
                            decode_mapping[unicode].append(multibyte)
            fp.close()
    # make UCM by merging decode_mapping and encode_mapping
    ucm = {}
    key_list = encode_mapping.keys(); key_list.sort()
    for unicode in key_list:
        ucm[unicode] = []
        if not decode_mapping.has_key(unicode):
            ucm[unicode].append([encode_mapping[unicode], 1]) #encode fallback mapping
        else:
            for multibyte in decode_mapping[unicode]:
                if multibyte == encode_mapping[unicode]:
                    ucm[unicode].append([multibyte, 0]) #roundtrip mapping
                else:
                    ucm[unicode].append([multibyte, 3]) #decode fallback mapping
    if in_props.has_key('REVISE'):
        for unicode in in_props['REVISE']:
            for p in in_props['REVISE'][unicode]:
                if p == None and ucm.has_key(unicode):
                    del ucm[unicode]
                else:
                    if not ucm.has_key(unicode):
                        ucm[unicode] = []
                    ucm[unicode].append(p)
    return ucm

ucm_prologue_mbsc_cpxxx = """#  from the following files which Microsoft opens (or opened) to the public.
#       %s
#       %s and sub pages
"""
def WriteUCM_MBSC_CPxxx(in_props, in_ucm):
    s = ''
    key_list = in_ucm.keys(); key_list.sort()
    for unicode in key_list:
        in_ucm[unicode].sort(lambda x, y: x[1] - y[1])
        for mi in in_ucm[unicode]:
            if mi[0] < 0x100:
                s += '<U%04X>  \\x%02X |%d\n' % (unicode, mi[0], mi[1])
            else:
                s += '<U%04X>  \\x%02X\\x%02X |%d\n' % (unicode, mi[0] >> 8, mi[0] & 0xff, mi[1])
    file_name = 'misc_%s.ucm' % (in_props['CODEPAGE_NAME'])
    print 'Writing %s ...' % (file_name)
    fp = open(OUT_DIR + file_name, 'w')
    prologue = ucm_prologue_common0 % (time.localtime().tm_year, file_name, in_props['DESCRIPTION']) +\
               ucm_prologue_mbcs_cpxxx % (in_props['CODE_TABLE_URL'], in_props['CODE_CHART_URL']) + \
               ucm_prologue_common1 % (time.asctime())
    fp.write(prologue)
    fp.write(s)
    fp.close()


###
### <For CP874>
###

CP874_PROPS = {
    'CODEPAGE_NAME' : 'cp874',
    'DESCRIPTION'   : 'Thai (windows-874)',
    'CODE_CHART_URL': 'http://www.microsoft.com/globaldev/reference/sbcs/874.mspx',
    'dummy':0
}

SBSC_CP_PROPS_LIST = [CP874_PROPS]

def MakeUCM_SBSC_CPxxx(in_props):
    r0 = re.compile(r'^[^<]*?([0-9a-fA-F]+)\s+=\s+U\+([0-9a-fA-F]+)')
    dir = ROOT_IN_DIR + in_props['CODEPAGE_NAME'] + '/'
    #print '\tReading %s' % (file_name)
    # make ucm from code chart
    ucm = {}
    for root, dirs, files in os.walk(dir):
        if root != dir:
            continue
        if len(files) != 1:
            print '\tERROR! : no file or many files.'; sys.exit(1)
        fp = open(dir + files[0], 'r')
        #print '\tReading %s' % (file_name)
        for line in fp.readlines():
            m = r0.match(line)
            if m:
                unicode = int(m.group(2), 16)
                multibyte = int(m.group(1), 16)
                if not ucm.has_key(unicode):
                    ucm[unicode] = []
                    ucm[unicode].append([multibyte, 0])
                else:
                    ucm[unicode].append([multibyte, 3])
        fp.close()
    if in_props.has_key('REVISE'):
        for unicode in in_props['REVISE']:
            for p in in_props['REVISE'][unicode]:
                if p == None and ucm.has_key(unicode):
                    del ucm[unicode]
                else:
                    if not ucm.has_key(unicode):
                        ucm[unicode] = []
                    ucm[unicode].append(p)
    return ucm

ucm_prologue_sbcs_cpxxx = """#  from the following files which Microsoft opens to the public.
#       %s
"""
def WriteUCM_SBSC_CPxxx(in_props, in_ucm):
    s = ''
    key_list = in_ucm.keys(); key_list.sort()
    for unicode in key_list:
        in_ucm[unicode].sort(lambda x, y: x[1] - y[1])
        for mi in in_ucm[unicode]:
                s += '<U%04X>  \\x%02X |%d\n' % (unicode, mi[0], mi[1])
    file_name = 'misc_%s.ucm' % (in_props['CODEPAGE_NAME'])
    print 'Writing %s ...' % (file_name)
    fp = open(OUT_DIR + file_name, 'w')
    prologue = ucm_prologue_common0 % (time.localtime().tm_year, file_name, in_props['DESCRIPTION']) +\
               ucm_prologue_sbcs_cpxxx % (in_props['CODE_CHART_URL']) + \
               ucm_prologue_common1 % (time.asctime())
    fp.write(prologue)
    fp.write(s)
    fp.close()


###
### <For HKSCS>
###

HKSCS_2001_PROPS = {
    'CODEPAGE_NAME' : 'hkscs',
    'DESCRIPTION'   : 'HKSCS-2001 (Hong Kong Supplementary Character Set) in ISO/IEC 10646-1:2000',
    'IN_FILE_NAME'  : 'big5-iso.txt',
    'CODE_TABLE_URL': 'http://www.ogcio.gov.hk/ccli/eng/hkscs/download/big5-iso.txt',
    'dummy':0
}
HKSCS_2004_PROPS = {
    'CODEPAGE_NAME' : 'hkscs',
    'DESCRIPTION'   : 'HKSCS-2004 (Hong Kong Supplementary Character Set) in ISO/IEC 10646-1:2000',
    'IN_FILE_NAME'  : 'hkscs-2004-big5-iso.txt',
    'CODE_TABLE_URL': 'http://www.ogcio.gov.hk/ccli/eng/hkscs/download/hkscs-2004-big5-iso.txt',
    'dummy':0
}

def MakeUCM_HKSCS(in_props):
    r0 = re.compile(r'^([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)')
    ucm = {}
    dir = ROOT_IN_DIR + in_props['CODEPAGE_NAME'] + '/'
    fp = open(dir + in_props['IN_FILE_NAME'], 'r')
    for line in fp.readlines():
        m = r0.match(line)
        if m:
            unicode = int(m.group(3), 16)   # column of HKSCS in ISO/IEC 10646-1:2000
            multibyte = int(m.group(1), 16) # column of HKSCS in BIG-5
            if not ucm.has_key(unicode):
                ucm[unicode] = []
                ucm[unicode].append([multibyte, 0])
            else:
                ucm[unicode].append([multibyte, 3])
    fp.close()
    if in_props.has_key('REVISE'):
        for unicode in in_props['REVISE']:
            for p in in_props['REVISE'][unicode]:
                if p == None and ucm.has_key(unicode):
                    del ucm[unicode]
                else:
                    if not ucm.has_key(unicode):
                        ucm[unicode] = []
                    ucm[unicode].append(p)
    return ucm

ucm_prologue_hkscs = """#  from the following file which Hong Kong Government open to the public.
#       %s
"""
def WriteUCM_HKSCS(in_props, in_ucm):
    s = ''
    key_list = in_ucm.keys(); key_list.sort()
    for unicode in key_list:
        in_ucm[unicode].sort(lambda x, y: x[1] - y[1])
        for mi in in_ucm[unicode]:
            if mi[0] < 0x100:
                s += '<U%04X>  \\x%02X |%d\n' % (unicode, mi[0], mi[1])
            else:
                s += '<U%04X>  \\x%02X\\x%02X |%d\n' % (unicode, mi[0] >> 8, mi[0] & 0xff, mi[1])
    file_name = 'misc_%s.ucm' % (in_props['CODEPAGE_NAME'])
    print 'Writing %s ...' % (file_name)
    fp = open(OUT_DIR + file_name, 'w')
    prologue = ucm_prologue_common0 % (time.localtime().tm_year, file_name, in_props['DESCRIPTION']) +\
               ucm_prologue_hkscs % (in_props['CODE_TABLE_URL']) + \
               ucm_prologue_common1 % (time.asctime())
    fp.write(prologue)
    fp.write(s)
    fp.close()


###
### <For VISCII>
###

VISCII_PROPS = {
    'CODEPAGE_NAME' : 'viscii',
    'DESCRIPTION'   : 'VISCII (Vietnamese Standard Code for Information Interchange)',
    'IN_FILE_NAME'  : 'unicode.html',
    'CODE_TABLE_URL': 'http://www.vnet.org/vietstd/document/unicode.html',
    'dummy':0
}
def MakeUCM_VISCII(in_props):
    r0 = re.compile(r'^(\d+)\s+\S*\s+([0-9a-fA-F]+)')
    mapping = [i for i in xrange(0x100)]
    dir = ROOT_IN_DIR + in_props['CODEPAGE_NAME'] + '/'
    fp = open(dir + in_props['IN_FILE_NAME'], 'r')
    for line in fp.readlines():
        m = r0.match(line)
        if m:
            unicode = int(m.group(2), 16)
            c = int(m.group(1), 10)
            mapping[c] = unicode
    fp.close()
    ucm = {}
    for i in xrange(0x100):
        unicode = mapping[i]
        ucm[unicode] = i
    return ucm

ucm_prologue_viscii = """#  from the following file which Vietnamese-Standard Working Group open to the public.
#       %s
"""
def WriteUCM_VISCII(in_props, in_ucm):
    s = ''
    key_list = in_ucm.keys(); key_list.sort()
    for unicode in key_list:
        s += '<U%04X>  \\x%02X |0\n' % (unicode, in_ucm[unicode])
    file_name = 'misc_%s.ucm' % (in_props['CODEPAGE_NAME'])
    print 'Writing %s ...' % (file_name)
    fp = open(OUT_DIR + file_name, 'w')
    prologue = ucm_prologue_common0 % (time.localtime().tm_year, file_name, in_props['DESCRIPTION']) +\
               ucm_prologue_viscii % (in_props['CODE_TABLE_URL']) + \
               ucm_prologue_common1 % (time.asctime())
    fp.write(prologue)
    fp.write(s)
    fp.close()


###
### MAIN
###

# <CP932, CP936, CP949 and CP950>
for props in MBSC_CP_PROPS_LIST:
    ucm = MakeUCM_MBSC_CPxxx(props)
    WriteUCM_MBSC_CPxxx(props, ucm)

# <CP874>
for props in SBSC_CP_PROPS_LIST:
    ucm = MakeUCM_SBSC_CPxxx(props)
    WriteUCM_SBSC_CPxxx(props, ucm)

# <HKSCS>
HKSCS_USE_VERSION2004 = False
# True  : generates tables for HKSCS-2004 (Inompatible with CP950-HKSCS).
# False : generates tables for HKSCS-2001 (Compatible with CP950-HKSCS).
if HKSCS_USE_VERSION2004:
    ucm = MakeUCM_HKSCS(HKSCS_2004_PROPS)
    WriteUCM_HKSCS(HKSCS_2004_PROPS, ucm)
else:
    ucm = MakeUCM_HKSCS(HKSCS_2001_PROPS)
    WriteUCM_HKSCS(HKSCS_2001_PROPS, ucm)

# <VISCII>
ucm = MakeUCM_VISCII(VISCII_PROPS)
WriteUCM_VISCII(VISCII_PROPS, ucm)

print 'All Done.'