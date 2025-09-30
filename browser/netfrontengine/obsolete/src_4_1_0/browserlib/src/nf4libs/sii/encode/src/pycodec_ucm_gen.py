# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

import sys, time, re, getopt, encodings

OUT_DIR = './'
charset_list = []
#Please add your desired code page to this list.
# [<python codec name>, <max_bytes_per_char>, <description>]

# Single Byte Character Set (transparency for all ASCII code values)
#charset_list.append(['latin_1',    1, 'Western European (ISO_8859-1) Latin1'])
charset_list.append(['iso8859_2',  1, 'Central European (ISO_8859-2) Latin2'])
charset_list.append(['iso8859_3',  1, 'South European (ISO_8859-3) Latin3'])
charset_list.append(['iso8859_4',  1, 'North European (ISO_8859-4) Latin4'])
charset_list.append(['iso8859_5',  1, 'Cyrillic (ISO_8859-5)'])
charset_list.append(['iso8859_6',  1, 'Arabic (ISO_8859-6)'])
charset_list.append(['iso8859_7',  1, 'Greek (ISO_8859-7)'])
charset_list.append(['iso8859_8',  1, 'Hebrew Visual (ISO_8859-8)'])
charset_list.append(['iso8859_9',  1, 'Turkish (ISO_8859-9) Latin5'])
charset_list.append(['iso8859_10', 1, 'Nordic (ISO_8859-10) Latin6'])
charset_list.append(['iso8859_11', 1, 'Thai (ISO_8859-11)'])
charset_list.append(['iso8859_13', 1, 'Baltic Rim (ISO_8859-13) Latin7'])
charset_list.append(['iso8859_14', 1, 'Celtic (ISO_8859-14) Latin8'])
charset_list.append(['iso8859_15', 1, 'Latin-9 (ISO_8859-15)'])
charset_list.append(['iso8859_16', 1, 'South-Eastern European (ISO_8859-116) Latin-10'])
charset_list.append(['cp1250', 1, 'Central European (windows-1250) Latin2'])
charset_list.append(['cp1251', 1, 'Cyrillic (windows-1251)'])
charset_list.append(['cp1252', 1, 'Western European (windows-1252) Latin1'])
charset_list.append(['cp1253', 1, 'Greek (windows-1253)'])
charset_list.append(['cp1254', 1, 'Turkish (windows-1254) Latin5'])
charset_list.append(['cp1255', 1, 'Hebrew Visual (windows-1255)'])
charset_list.append(['cp1256', 1, 'Arabic (windows-1256)'])
charset_list.append(['cp1257', 1, 'North European (windows-1257) Latin4'])
charset_list.append(['cp1258', 1, 'Vietnamese (windows-1258)'])
charset_list.append(['koi8_r', 1, 'KOI8-R'])
charset_list.append(['koi8_u', 1, 'KOI8-U'])

# Single Byte Character Set (NO transparency for all ASCII code values)

# Multi Bytes Character Set
# Python's CJK Codecs are low compatibility to windows codepage.
# Therefore, SJIS(cp932),GBK(cp936),UHC(cp949),BIG5(cp950) and HKSCS generate with miscellany_ucm_gen.py.
charset_list.append(['gb18030', 4, 'GB18030 Simplified Chinese (windows-54936)'])
charset_list.append(['euc_cn', 2, 'Simplified Chinese EUC-CN (windows-20936)'])
"""
charset_list.append(['euc_kr', 2, 'Korean KS_C_5601'])
"""

# Python ver.2.5.1 did not built-in automatically. Why ?
if not encodings.aliases.aliases.has_key('koi8_u'):
    encodings.aliases.aliases['koi8_u'] = 'koi8_u'

def MakePythonCodecDict():
    codec_dict = {}
    for alias in encodings.aliases.aliases:
        codec = encodings.aliases.aliases[alias]
        if not codec_dict.has_key(codec):
            codec_dict[codec] = []
        codec_dict[codec].append(alias)
    return codec_dict

def EncodeOneChar(in_charset, in_unicode):
    try:
        str = unichr(in_unicode).encode(in_charset, 'strict')
        ret = 0
    except:
        str = unichr(in_unicode).encode(in_charset, 'replace')
        ret = 1
    multibyte = 0
    for i in str:
        multibyte = (multibyte << 8) + ord(i)
    #print "ret=%d u%04X -> x%04X" % (ret, in_unicode, multibyte)
    return (ret, multibyte)

def DecodeOneChar(in_charset, in_multibyte):
    multibyte = in_multibyte
    revers = []
    while 1:
        revers.append(multibyte % 256)
        multibyte /= 256
        if multibyte == 0:
            break
    str = ""
    for c in revers:
        str = chr(c) + str
    try:
        str = str.decode(in_charset, 'strict')
        if len(str) == 1:
            ret = 0
        else:
            ret = 1
    except:
        str = str.decode(in_charset, 'replace')
        ret = 1
    unicode = 0
    for i in str:
        unicode = (unicode << 8) + ord(i)
    #print "ret=%d x%04X -> u%04X" % (ret, in_multibyte, unicode)
    return (ret, unicode)

def MakeUCMTable(in_charset, in_max_bytes_per_char):
    table = {}; subchar = -1
    for i in xrange(0x10000):
        ret, multibyte = EncodeOneChar(in_charset, i)
        if ret == 0: # S_OK
            ret, unicode = DecodeOneChar(in_charset, multibyte)
            indicator = 0
            if ret != 0:
                print "Unknow error occured. (MakeUCMTable 1)"
                sys.exit(1)
            elif unicode != i:
                print "\tencode fallback \\u%04X \\x%04X \\u%04X" % (i, multibyte, unicode)
                indicator = 1
            table[i] = []; table[i].append([multibyte, indicator])
        elif ret == 1: # S_FALSE (subchar)
            if subchar != -1 and subchar != multibyte:
                print "Ugh!: Are there plural subchars? does not assume it."
            subchar = multibyte
        else: # S_FAIL
            print "Unknow error occured. (MakeUCMTable 2)"
            sys.exit(1)
    if in_max_bytes_per_char <= 2:
        multibyte_high = 1
        multibyte_low = pow(0x100, in_max_bytes_per_char)
    elif in_max_bytes_per_char <= 4:
        # Currently it's only GB18030. Probably it takes full one day. Therefore it's to 2 bytes.
        multibyte_high = 1  # = pow(0x100, in_max_bytes_per_char - 2)
        multibyte_low = 0x10000
    else:
        print "\tmax_bytes_per_char is greater than 4. skip mapping of decode-fallback."
        return (table, subchar)
    for i in xrange(multibyte_high):
        for j in xrange(multibyte_low):
            multibyte = (i << 16) + j
            ret, unicode = DecodeOneChar(in_charset, multibyte)
            if ret == 0: # S_OK
                if unicode == 0:
                    continue
                if table.has_key(unicode):
                    if table[unicode][0][0] != multibyte:
                        print "\tdecode fallback \\x%04x \\u%04x \\x%04x" %\
                            (multibyte, unicode, table[unicode][0][0])
                        table[unicode].append([multibyte, 3])
                else:
                    if unicode < 0x10000:
                        table[unicode] = []; table[unicode].append([multibyte, 3])
            elif ret == 1: # S_FALSE
                pass
            else: # S_FAIL
                print "Unknow error occured. (MakeUCMTable 3)"
                sys.exit(1)
    return (table, subchar)

def MakeByteSequenceStr(in_multibyte):
    revers = []
    while 1:
        revers.append(in_multibyte % 256)
        in_multibyte /= 256
        if in_multibyte == 0:
            break
    s = ""
    for c in revers:
        s = "\\x%02X" % (c) + s
    return s

def WriteUCMData(in_fp, in_table):
    str = ""
    key_list = in_table.keys(); key_list.sort()
    for unicode in key_list:
        for mi in in_table[unicode]:
            str += "<U%04X>  %s |%d\n" % (unicode,MakeByteSequenceStr(mi[0]), mi[1])
    in_fp.write(str)

# MAIN

prologue = """# /*
# *
# * Copyright(c) 2007-%d ACCESS CO., LTD.
# * All rights are reserved by ACCESS CO., LTD., whether the whole or
# * part of the source code including any modifications.
# *
# */
#      pycodec_%s.ucm : %s
#
#  This file was created by pycodec_ucm_gen.py automatically
#  from Python %s.
#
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
def generate(in_charset_list):
    for charset_info in in_charset_list:
        charset_name = charset_info[0]
        file_name = OUT_DIR + 'pycodec_%s.ucm' % (charset_name)
        print "writing %s" % (file_name)
        fp = open(file_name, 'w')
        charset_max_bytes_per_char = charset_info[1]
        charset_description = charset_info[2]
        codec_dict = MakePythonCodecDict()
        try:
            charset_alias_list = codec_dict[charset_name]
        except:
            charset_alias_list = codec_dict[encodings.aliases.aliases[charset_name]]
        python_version = re.sub(r'\n', '\n#  ', sys.version)
        fp.write(prologue % (time.localtime().tm_year, charset_name, charset_description,\
            python_version, time.asctime()))
        fp.write("<max_bytes_per_char> %d\n" % (charset_max_bytes_per_char))
        for alias in charset_alias_list:
            fp.write("<alias> %s\n" % (alias))
        table, subchar = MakeUCMTable(charset_name, charset_max_bytes_per_char)
        fp.write("<subchar> \\x%02X\n" % (subchar))
        fp.write("\n#Unicode %s\n#------  ------\n" % (charset_name))
        WriteUCMData(fp, table)
        fp.close()
    print "all done."

optlist, args = getopt.getopt(sys.argv[1:], "c", longopts=['codecs'])
if optlist:
    if optlist[0][0] in ("-c", "--codecs"):
        codec_dict = MakePythonCodecDict()
        codec_list = codec_dict.keys(); codec_list.sort()
        for codec in codec_list:
            print codec, codec_dict[codec]
else:
    generate(charset_list)
