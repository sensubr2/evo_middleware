# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

IN_DIR = "./"
IN_FNAME_BIG5 = "misc_cp950.ucm"
IN_FNAME_HKSCS = "misc_hkscs.ucm"
OUT_DIR = "./"
OUT_FNAME ="sii_codec_tw.tbl"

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

class ChainingHashTable:
    # row[][][0]: key
    # row[][][1]: netx index (-1 = no next, -2 = empty)
    # row[][][2]: unique data
    def ComputeHash(self, in_c, in_mask):
        return in_c & in_mask
    def __init__(self, in_dict):
        keys = len(in_dict)
        rows = 1
        while rows <= keys:
            rows *= 2
        rows /= 2 # save table size, but search may be slow
        rows = max(rows, 1)
        mask = rows - 1
        row = [[] for i in xrange(rows)]
        key_list = in_dict.keys(); key_list.sort()
        for key in key_list:
            hash = self.ComputeHash(key, mask)
            row[hash].append([key, -1, in_dict[key]])
        n = rows; used_rows = 0; max_cells = 1
        for col in row:
            if len(col):
                used_rows += 1
                max_cells = max(max_cells, len(col))
                for i in xrange(len(col) - 1):
                    col[i][1] = n
                    n += 1
            else:
                col.append([0, -2, 0])
        self.row = row
        self.rows = rows
        self.mask = mask
        self.used_rows = used_rows
        self.max_cells_per_col = max_cells
        self.cells = keys + rows - used_rows
        self.keys = keys
        if used_rows != 0:
            self.average_cells_per_col = (keys * 1.0) / used_rows
        else:
            self.average_cells_per_col = 0.0
    def Compress(self):
        other = copy.deepcopy(self)
        empty_row_index_list = []
        for i in xrange(other.rows):
            if other.row[i][0][1] == -2:
                empty_row_index_list.append(i)
        while 1:
            target_col_index = -1
            for i in xrange(other.rows):
                target_col_len = len(other.row[i])
                if target_col_len > 1 and other.row[i][target_col_len - 1][1] == -1:
                    target_col_index = i
                    break
            if target_col_index == -1 or len(empty_row_index_list) == 0:
                break
            other.row[target_col_index][target_col_len - 2][1] = empty_row_index_list[0]
            other.row[empty_row_index_list[0]][0] = other.row[target_col_index][target_col_len - 1]
            del other.row[target_col_index][target_col_len - 1]
            del empty_row_index_list[0]
            for i in xrange(target_col_index + 1, other.rows):
                for j in xrange(len(other.row[i])):
                    if other.row[i][j][1] > other.rows:
                        other.row[i][j][1] -= 1
        other.used_rows = 0; other.cells = 0
        for col in other.row:
            if col[0][1] != -2:
                other.used_rows += 1
            other.cells += len(col)
        print "\toriginal  :%s" % (self.ToStrPerform())
        print "\tcompressed:%s" % (other.ToStrPerform())
        return other
    def ToStrPerform(self):
        return "Keys=%d, Rows=%d, Cells=%d, UsedRowRate=%2.2f%%, MaxCellsPerCol=%d, AverageCellsPerCol=%2.2f" %\
            (self.keys, self.rows, self.cells, (self.used_rows * 100.0) / self.rows,\
            self.max_cells_per_col, self.average_cells_per_col)
    def MakeLinearTable(self):
        table = []
        for i in xrange(len(self.row)):
            table.append(self.row[i][0])
        for col in self.row:
            for j in xrange(1, len(col)):
                table.append(col[j])
        return table

def ComputeDecodePUAMapping(in_c0, in_c1):
    if (0xfa <= in_c0 <= 0xfe) and (0x40 <= in_c1 <= 0x7e or 0xa1 <= in_c1 <= 0xfe):
        c0_off = 0xfa; u_off = 0xe000
    elif (0x8e <= in_c0 <= 0xa0) and (0x40 <= in_c1 <= 0x7e or 0xa1 <= in_c1 <= 0xfe):
        c0_off = 0x8e; u_off = 0xe311
    elif (0x81 <= in_c0 <= 0x8d) and (0x40 <= in_c1 <= 0x7e or 0xa1 <= in_c1 <= 0xfe):
        c0_off = 0x81; u_off = 0xeeb8
    elif (0xc6 == in_c0) and (0xa1 <= in_c1 <= 0xfe):
        return in_c1 - 0xa1 + 0xf6b1
    elif (0xc7 <= in_c0 <= 0xc8) and (0x40 <= in_c1 <= 0x7e or 0xa1 <= in_c1 <= 0xfe):
        c0_off = 0xc7; u_off = 0xf70f
    else:
        return -1
    if in_c1 > 0x7e:
        in_c1 -= 0x22
    return (in_c0 - c0_off) * 157 + (in_c1 - 0x40) + u_off

def ComputeEncodePUAMapping(in_u):
    if (0xe000 <= in_u <= 0xe310):
        c0_off = 0xfa; u_off = 0xe000
    elif (0xe311 <= in_u <= 0xeeb7):
        c0_off = 0x8e; u_off = 0xe311
    elif (0xeeb8 <= in_u <= 0xf6b0):
        c0_off = 0x81; u_off = 0xeeb8
    elif (0xf6b1 <= in_u <= 0xf70e):
        return (in_u + 0xa1 - 0xf6b1 + 0xc600)
    elif (0xf70f <= in_u <= 0xf848):
        c0_off = 0xc7; u_off = 0xf70f
    else:
        return -1
    in_u -= u_off
    c0 = in_u / 157 + c0_off
    c1 = in_u % 157 + 0x40
    if c1 > 0x7e:
        c1 += 0x22
    return (c0 << 8) + c1

###
### <For BIG5>
###

def MakeBIG5LookupMappingTable(in_ucm):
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

def WriteBIG5LookupMappingTables(in_fp, in_decode_map, in_encode_map, in_perline):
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
            lookup_table_name = "cFCodec_BIG5_DecodeLookup_%02XXX" % (i)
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
            lookup_table_name = "cFCodec_BIG5_EncodeLookup_%02XXX" % (i)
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
    in_fp.write("\nSII_PRIVATE SII_ROM FCodec_TW_TableMap cFCodec_BIG5_TableMap[%d] = {\n" %\
        (n) + s_t + "};\n")
    in_fp.write("/* decode total (%d/%d), encode total (%d/%d) */\n\n" %\
        (decode_totale_useds, decode_totale_cells, encode_totale_useds, encode_totale_cells))

###
### <For BIG5HKSCS>
###

def MakeDiffWithHKSCSTabels(in_ucm_big5, in_ucm_hkscs):
    hkscs_reverse = {}
    for unicode in in_ucm_hkscs.roundtrip:
        hkscs_reverse[in_ucm_hkscs.roundtrip[unicode]] = unicode
    big5_reverse = {}
    for unicode in in_ucm_big5.roundtrip:
        big5_reverse[in_ucm_big5.roundtrip[unicode]] = unicode
    decode_diff = {}; encode_diff = {}
    for multibyte in hkscs_reverse:
        unicode = hkscs_reverse[multibyte]
        if not big5_reverse.has_key(multibyte) or big5_reverse[multibyte] != unicode:
            decode_diff[multibyte] = unicode
            encode_diff[unicode] = multibyte
    decode_hash = ChainingHashTable(decode_diff)
    decode_compress_hash = decode_hash.Compress()
    decode_linear_hash = decode_compress_hash.MakeLinearTable()
    encode_hash = ChainingHashTable(encode_diff)
    encode_compress_hash = encode_hash.Compress()
    encode_linear_hash = encode_compress_hash.MakeLinearTable()
    return (decode_diff, decode_linear_hash, decode_hash.mask,\
        encode_diff, encode_linear_hash, encode_hash.mask)

def WriteDiffWithHKSCSHashTabel(in_fp, in_decode_hash, in_decode_mask,\
    in_encode_hash, in_encode_mask, in_perline):
    tables = [[
            in_decode_hash,
            "#define FCodec_HKSCS_DECODE_DIFF_HASH_MASK 0x%04x" % (in_decode_mask),
            "cFCodec_HKSCS_DecodeDiffHash",
            "cFCodec_HKSCS_DecodeDiffData",
            "FCodec_TW_DecodeHashCell",
            "sii_wchar"
        ],[
            in_encode_hash,
            "#define FCodec_HKSCS_ENCODE_DIFF_HASH_MASK 0x%04x" % (in_encode_mask),
            "cFCodec_HKSCS_EncodeDiffHash",
            "cFCodec_HKSCS_EncodeDiffData",
            "FCodec_TW_EncodeHashCell",
            "sii_half"
        ]]
    for table in tables:
        n = 0; s_h = ""; s_d = ""
        for cell in table[0]:
            if n % in_perline == 0:
                s_h += "\n    "; s_d += "\n    "
            n += 1
            if cell[1] != -2:
                next = cell[1]
                if next < 0:
                    next = -next; sign = '-'
                else:
                    sign = ' '
                data = cell[2]
            else:
                next = 2; sign = '-'; data = 0
            if n != len(table[0]):
                s_h += "{0x%04x,%s0x%04x}," % (cell[0], sign, next)
                s_d += "0x%04x," % (data)
            else:
                s_h += "{0x%04x,%s0x%04x}" % (cell[0], sign, next)
                s_d += "0x%04x" % (data)
        in_fp.write("%s\n" % (table[1]))
        in_fp.write("SII_PRIVATE SII_ROM %s %s[%d] = {" % (table[4], table[2], n) + s_h + "};\n")
        in_fp.write("SII_PRIVATE SII_ROM %s %s[%d] = {" % (table[5], table[3], n) + s_d + "};\n\n")

def WriteDiffWithHKSCSBinaryTabel(in_fp, in_decode_binary, in_encode_binary, in_perline):
    tables = [[
            in_decode_binary,
            "cFCodec_HKSCS_DecodeDiffKey",
            "sii_half",
            "cFCodec_HKSCS_DecodeDiffData",
            "sii_wchar"
        ],[
            in_encode_binary,
            "cFCodec_HKSCS_EncodeDiffKey",
            "sii_wchar",
            "cFCodec_HKSCS_EncodeDiffData",
            "sii_half"
        ]]
    for table in tables:
        n = 0; s_key = ""; s_data = ""
        key_list = table[0].keys(); key_list.sort()
        for key in key_list:
            if n % in_perline == 0:
                s_key += "\n    "; s_data += "\n    "
            n += 1
            if n != len(table[0]):
                s_key += "0x%04x," % (key)
                s_data += "0x%04x," % (table[0][key])
            else:
                s_key += "0x%04x" % (key)
                s_data += "0x%04x" % (table[0][key])
        in_fp.write("SII_PRIVATE SII_ROM %s %s[%d] = {" % (table[2], table[1], n) + s_key + "};\n")
        in_fp.write("SII_PRIVATE SII_ROM %s %s[%d] = {" % (table[4], table[3], n) + s_data + "};\n\n")


###
### <misc.>
###

def WriteLookupTableMapStruct(in_fp):
    in_fp.write("""struct FCodec_TW_TableMap_ {
    SII_ROM sii_wchar *fDecodeLookup;
    SII_ROM sii_half  *fEncodeLookup;
    sii_byte           fDecodeLowRangeMin;
    sii_byte           fDecodeLowRangeMax;
    sii_byte           fEncodeLowRangeMin;
    sii_byte           fEncodeLowRangeMax;
};
typedef struct FCodec_TW_TableMap_ FCodec_TW_TableMap;

""")

def WriteHashCellStruct(in_fp):
    in_fp.write("""struct FCodec_TW_DecodeHashCell_ {
    sii_half  fKey;
    sii_short fNext;
};
typedef struct FCodec_TW_DecodeHashCell_ FCodec_TW_DecodeHashCell;

struct FCodec_TW_EncodeHashCell_ {
    sii_wchar fKey;
    sii_short fNext;
};
typedef struct FCodec_TW_EncodeHashCell_ FCodec_TW_EncodeHashCell;

""")

def WriteHashSearchFunction(in_fp):
    in_fp.write("""static sii_int
FCodec_TW_DecodeHashSearch(sii_int in_c, SII_ROM FCodec_TW_DecodeHashCell in_table[], sii_int in_mask)
{
    sii_int i;
    i = in_c & in_mask;
    do {
        if (in_c == in_table[i].fKey)
            return i;
        i = in_table[i].fNext;
    } while (i >= 0);
    return i;
}
static sii_int
FCodec_TW_EncodeHashSearch(sii_int in_c, SII_ROM FCodec_TW_EncodeHashCell in_table[], sii_int in_mask)
{
    sii_int i;
    i = in_c & in_mask;
    do {
        if (in_c == in_table[i].fKey)
            return i;
        i = in_table[i].fNext;
    } while (i >= 0);
    return i;
}

""")

def WriteBinarySearchFunction(in_fp):
    in_fp.write("""static sii_int
FCodec_TW_DecodeBinarySearch(sii_int in_c, SII_ROM sii_half *in_table, sii_int in_len)
{
    sii_int top, middle, bottom;
    top = 0; bottom = in_len - 1;
    while (top <= bottom) {
        middle = (top + bottom) / 2;
        if (in_c < in_table[middle])
            bottom = middle - 1;
        else if (in_c > in_table[middle])
            top = middle + 1;
        else
            return middle;
    }
    return -1;
}
static sii_int
FCodec_TW_EncodeBinarySearch(sii_int in_c, SII_ROM sii_wchar *in_table, sii_int in_len)
{
    sii_int top, middle, bottom;
    top = 0; bottom = in_len - 1;
    while (top <= bottom) {
        middle = (top + bottom) / 2;
        if (in_c < in_table[middle])
            bottom = middle - 1;
        else if (in_c > in_table[middle])
            top = middle + 1;
        else
            return middle;
    }
    return -1;
}

""")

###
### <MAIN>
###

fp = open(OUT_DIR + OUT_FNAME, 'w')
fp.write("/* DO NOT EDIT! This file is generated automatically by sii_codec_tw.py. */\n")
fp.write("/* from %s and %s */\n\n" % (IN_FNAME_BIG5, IN_FNAME_HKSCS))
WriteLookupTableMapStruct(fp)
fp.write("#ifdef FCodec_BIG5HKSCS_USE_HASH_SEARCH\n")
WriteHashCellStruct(fp)
WriteHashSearchFunction(fp)
fp.write("#else\n")
WriteBinarySearchFunction(fp)
fp.write("#endif\n")

### <BIG5>

ucm_big5 = UCM(IN_DIR + IN_FNAME_BIG5)
decode_map, encode_map = MakeBIG5LookupMappingTable(ucm_big5)
WriteBIG5LookupMappingTables(fp, decode_map, encode_map, 256)

### <BIG5-HKSCS>

ucm_hkscs = UCM(IN_DIR + IN_FNAME_HKSCS)
decode_diff, decode_hash, decode_hash_mask, encode_diff, encode_hash, encode_hash_mask =\
    MakeDiffWithHKSCSTabels(ucm_big5, ucm_hkscs)
fp.write("#ifdef FCodec_BIG5HKSCS_USE_HASH_SEARCH\n")
WriteDiffWithHKSCSHashTabel(fp, decode_hash, decode_hash_mask, encode_hash, encode_hash_mask, 128)
fp.write("#else\n")
WriteDiffWithHKSCSBinaryTabel(fp, decode_diff, encode_diff, 256)
fp.write("#endif\n")

fp.close()
print "all done."
