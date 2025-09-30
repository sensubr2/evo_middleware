# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

IN_DIR = "./"
IN_FNAME_UHC = "misc_cp949.ucm"
OUT_DIR = "./"
OUT_FNAME ="sii_codec_kr.tbl"

import sys, re, copy

class UCM:
    def __init__(self, in_fname):
        print "Reading %s" % (in_fname)
        self.roundtrip = {}
        self.encode_fallback = {}
        self.decode_fallback = {}
        r_crlf = re.compile(r"[\r\n]*")
        r_x = re.compile(r"\\x")
        r1 = re.compile(r"^<U([0-9A-Fa-f]+)>\s+(\S+)\s+[|]\s*(\d)")
        fp = open(in_fname, 'r')
        for line in fp.readlines():
            line = r_crlf.sub("", line)
            m = r1.match(line)
            if m:
                unicode = int(m.group(1), 16)
                if unicode >= 0x10000:
                    print "Invalid unicode (%x) was found" % (unicode)
                    sys.exit(1)
                multibyte = int(r_x.sub("", m.group(2)), 16)
                indicator = int(m.group(3), 10)
                if indicator == 0:
                    if self.roundtrip.has_key(unicode):
                        print "Multiplex mapping of unicode|0 (%x) was found" % (unicode)
                        sys.exit(1)
                    self.roundtrip[unicode] = multibyte
                elif indicator == 1:
                    if self.encode_fallback.has_key(unicode):
                        print "Multiplex mapping of unicode|1 (%x) was found" % (unicode)
                        sys.exit(1)
                    self.encode_fallback[unicode] = multibyte
                elif indicator == 2:
                    pass
                elif indicator == 3:
                    if not self.decode_fallback.has_key(unicode):
                        self.decode_fallback[unicode] = []
                    self.decode_fallback[unicode].append(multibyte)
                else:
                    print "Invalid indicator (%x) was found" % (unicode)
                    sys.exit(1)
        fp.close()
        print "\troundtrip=%d encode_fallback=%d, decode_fallback=%d" %\
            (len(self.roundtrip), len(self.encode_fallback), len(self.decode_fallback))
        # check ASCII(0x00~0x7f) mapping and remove from roundtrip
        for i in xrange(0, 0x80):
            if self.roundtrip.has_key(i):
                if self.roundtrip[i] != i:
                    print "Invalid ASCII mapping (%x) wsa found" % (i)
                    sys.exit(1)
                del self.roundtrip[i]

def ComputeDecodePUAMapping(in_c0, in_c1):
    if (0xc9 == in_c0) and (0xa1 <= in_c1 <= 0xfe):
        return in_c1 - 0xa1 + 0xe000
    elif (0xfe == in_c0) and (0xa1 <= in_c1 <= 0xfe):
        return in_c1 - 0xa1 + 0xe05e
    else:
        return -1

def ComputeEncodePUAMapping(in_u):
    if (0xe000 <= in_u <= 0xe05d):
        return (in_u - 0xe000 + 0xc9a1)
    elif (0xe05e <= in_u <= 0xe0bb):
        return (in_u - 0xe05e + 0xfea1)
    else:
        return -1

###
### <For UHC>
###

def MakeUHCLookupMappingTable(in_ucm):
    # make decode mapping table
    decode_lookup = [[0 for i in xrange(0x100)] for j in xrange(0x100)]
    for unicode in in_ucm.roundtrip:
        multibyte = in_ucm.roundtrip[unicode]
        multibyte_high = multibyte >> 8
        multibyte_low = multibyte & 0xff
        if decode_lookup[multibyte_high][multibyte_low] != 0:
            print "Multiplex mapping of multibyte|0 (%x) was found" % (multibyte)
        decode_lookup[multibyte_high][multibyte_low] = unicode
    for unicode in in_ucm.decode_fallback:
        for multibyte in in_ucm.decode_fallback[unicode]:
            multibyte_high = multibyte >> 8
            multibyte_low = multibyte & 0xff
            if decode_lookup[multibyte_high][multibyte_low] != 0:
                print "Multiplex mapping of multibyte|3 (%x) was found" % (multibyte)
            decode_lookup[multibyte_high][multibyte_low] = unicode
    decode_map = [[0, 0, [], 0] for i in xrange(0x100)]
    # [i][0]:low min, [i][1]:low max, [i][2]:mapping of low min ~ low max, [i][3]:useds
    # i=0x00~0xff:high=x00~xff
    for i in xrange(0x100):
        low_min = 0x100; low_max = 0; useds = 0
        for j in xrange(0x100):
            if decode_lookup[i][j] != 0:
                # Is it computable mapping between PUA ?
                unicode = ComputeDecodePUAMapping(i, j)
                if decode_lookup[i][j] == unicode:
                    continue
                useds += 1
                low_min = min(low_min, j)
                low_max = max(low_max, j)
        if useds != 0:
            decode_map[i][0] = low_min
            decode_map[i][1] = low_max
            for j in xrange(low_min, low_max + 1):
                decode_map[i][2].append(decode_lookup[i][j])
            decode_map[i][3] = useds
    # make encode mapping table
    encode_lookup = [[0 for i in xrange(0x100)] for j in xrange(0x100)]
    for unicode in in_ucm.roundtrip:
        unicode_high = unicode >> 8
        unicode_low = unicode & 0xff
        encode_lookup[unicode_high][unicode_low] = in_ucm.roundtrip[unicode]
    encode_map = [[0, 0, [], 0] for i in xrange(0x100)]
    # [i][0]:low min, [i][1]:low max, [i][2]:mapping of low min ~ low max, [i][2]:useds
    # i=0x00~0xff:high=u00~uff
    for i in xrange(0x100):
        low_min = 0x100; low_max = 0; useds = 0
        for j in xrange(0x100):
            if encode_lookup[i][j] != 0:
                # Is it computable mapping between PUA ?
                multibyte = ComputeEncodePUAMapping((i << 8) + j)
                if encode_lookup[i][j] == multibyte:
                    continue
                useds += 1
                low_min = min(low_min, j)
                low_max = max(low_max, j)
        if useds != 0:
            encode_map[i][0] = low_min
            encode_map[i][1] = low_max
            for j in xrange(low_min, low_max + 1):
                encode_map[i][2].append(encode_lookup[i][j])
            encode_map[i][3] = useds
    return (decode_map, encode_map)

def WriteUHCLookupMappingTables(in_fp, in_decode_map, in_encode_map, in_perline):
    table_map = [[j for j in xrange(8)] for i in xrange(0x100)]
    # decode
    for i in xrange(0x100):
        lookup_table_name = "sii_nil"
        low_range_min = 0; low_range_max = 0; useds = 0
        if len(in_decode_map[i][2]) != 0:
            n = 0; s_d = ""
            low_range_min = in_decode_map[i][0]
            low_range_max = in_decode_map[i][1]
            useds = in_decode_map[i][3]
            lookup_table_name = "cFCodec_UHC_DecodeLookup_%02XXX" % (i)
            for unicode in in_decode_map[i][2]:
                if n % in_perline == 0:
                    s_d += "\n    "
                n += 1
                if n != len(in_decode_map[i][2]):
                    s_d += "0x%04x," % (unicode)
                else:
                    s_d += "0x%04x" % (unicode)
            in_fp.write("SII_PRIVATE SII_ROM sii_wchar %s[%d] = { /* XX = 0x%02x ~ 0x%02x */" %\
            (lookup_table_name, n, low_range_min, low_range_max) + s_d + "};\n")
        table_map[i][0] = lookup_table_name
        table_map[i][2] = low_range_min
        table_map[i][3] = low_range_max
        table_map[i][6] = useds
    # encode
    for i in xrange(0x100):
        lookup_table_name = "sii_nil"
        low_range_min = 0; low_range_max = 0; useds = 0
        if len(in_encode_map[i][2]) != 0:
            n = 0; s_d = ""
            low_range_min = in_encode_map[i][0]
            low_range_max = in_encode_map[i][1]
            useds = in_encode_map[i][3]
            lookup_table_name = "cFCodec_UHC_EncodeLookup_%02XXX" % (i)
            for multibyte in in_encode_map[i][2]:
                if n % in_perline == 0:
                    s_d += "\n    "
                n += 1
                if n != len(in_encode_map[i][2]):
                    s_d += "0x%04x," % (multibyte)
                else:
                    s_d += "0x%04x" % (multibyte)
            in_fp.write("SII_PRIVATE SII_ROM sii_half %s[%d] = { /* XX = 0x%02x ~ 0x%02x */" %\
            (lookup_table_name, n, low_range_min, low_range_max) + s_d + "};\n")
        table_map[i][1] = lookup_table_name
        table_map[i][4] = low_range_min
        table_map[i][5] = low_range_max
        table_map[i][7] = useds
    # table map
    n = 0; s_t = ""
    decode_totale_cells = 0; decode_totale_useds = 0
    encode_totale_cells = 0; encode_totale_useds = 0
    for props in table_map:
        n += 1
        s_t += "    {%s, %s, 0x%02x,0x%02x, 0x%02x,0x%02x}" %\
        (props[0], props[1], props[2], props[3], props[4], props[5])
        if n != len(table_map):
            s_t += ","
        decode_useds = props[6]; decode_cells = 0
        if decode_useds != 0:
            decode_cells = props[3] - props[2] + 1
        encode_useds = props[7]; encode_cells = 0
        if encode_useds != 0:
            encode_cells = props[5] - props[4] + 1
        decode_totale_cells += decode_cells
        encode_totale_cells += encode_cells
        decode_totale_useds += decode_useds
        encode_totale_useds += encode_useds
        s_t += " /* decode(%d/%d), encode(%d/%d) */\n" % (decode_useds, decode_cells, encode_useds, encode_cells)
    in_fp.write("\nSII_PRIVATE SII_ROM FCodec_KR_TableMap cFCodec_UHC_TableMap[%d] = {\n" %\
        (n) + s_t + "};\n")
    in_fp.write("/* decode total (%d/%d), encode total (%d/%d) */\n\n" %\
        (decode_totale_useds, decode_totale_cells, encode_totale_useds, encode_totale_cells))


###
### <misc.>
###

def WriteLookupTableMapStruct(in_fp):
    in_fp.write("""struct FCodec_KR_TableMap_ {
    SII_ROM sii_wchar *fDecodeLookup;
    SII_ROM sii_half  *fEncodeLookup;
    sii_byte           fDecodeLowRangeMin;
    sii_byte           fDecodeLowRangeMax;
    sii_byte           fEncodeLowRangeMin;
    sii_byte           fEncodeLowRangeMax;
};
typedef struct FCodec_KR_TableMap_ FCodec_KR_TableMap;

""")

###
### <MAIN>
###

fp = open(OUT_DIR + OUT_FNAME, 'w')
fp.write("/* DO NOT EDIT! This file is generated automatically by sii_codec_tw.py. */\n")
fp.write("/* from %s */\n\n" % (IN_FNAME_UHC))
WriteLookupTableMapStruct(fp)

### <UHC>

ucm_uhc = UCM(IN_DIR + IN_FNAME_UHC)
decode_map, encode_map = MakeUHCLookupMappingTable(ucm_uhc)
WriteUHCLookupMappingTables(fp, decode_map, encode_map, 256)

fp.close()
print "all done."
