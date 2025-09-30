# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

IN_DIR = "./"
IN_FNAME_GBK     = "misc_cp936.ucm"
IN_FNAME_GB18030 = "pycodec_gb18030.ucm"
IN_FNAME_EUCCN  = "pycodec_euc_cn.ucm"
OUT_DIR = "./"
OUT_FNAME = "sii_codec_cn.tbl"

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
                elif indicator == 3:
                    if not self.decode_fallback.has_key(unicode):
                        self.decode_fallback[unicode] = []
                    self.decode_fallback[unicode].append(multibyte)
                elif indicator == 2:
                    pass
                else:
                    print "Invalid indicator (%x) was found" % (unicode)
                    sys.exit(1)
        fp.close()
        print "\troundtrip=%d encode_fallback=%d, decode_fallback=%d" %\
            (len(self.roundtrip), len(self.encode_fallback), len(self.decode_fallback))
        # check ASCII(0x00~0x7f) mapping and remove from roundtrip
        for i in xrange(0, 0x80):
            if not self.roundtrip.has_key(i):
                print "ASCII mapping (%x) couldn't be found" % (i)
                sys.exit(1)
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

def MakeRangeDeltaTable(in_dict):
    table = []; start = -1; end = -1; prev_delta = 0
    key_list = in_dict.keys(); key_list.sort()
    for key in key_list:
        c = in_dict[key]
        now_delta = key - c
        if start < 0:
            start = key; end = key; prev_delta = now_delta
            continue
        else:
            if key == end + 1 and now_delta == prev_delta:
                end += 1
                continue
            table.append((start, end, prev_delta))
            start = key; end = key; prev_delta = now_delta
    if start != -1:
        table.append((start, end, prev_delta))
    return table

###
### <For GBK>
###

def MakeGBKLookupMappingTable(in_ucm):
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
                # Is it computable mapping between PUA?
                if ((0xaa <= i <= 0xaf or 0xf8 <= i <= 0xfe) and (0xa1 <= j <= 0xfe)) or\
                ((0xa1 <= i <= 0xa7) and (0x40 <= j <= 0xa0 and j != 0x7f)):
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
                # Is it computable mapping between PUA?
                unicode = (i << 8) + j
                if (0xe000 <= unicode <= 0xe765):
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

def WriteGBKLookupMappingTables(in_fp, in_decode_map, in_encode_map, in_perline):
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
            lookup_table_name = "cFCodec_GBK_DecodeLookup_%02XXX" % (i)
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
            lookup_table_name = "cFCodec_GBK_EncodeLookup_%02XXX" % (i)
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
        s_t += " /* decode(%d/%d), encode(%d/%d) */\n" %\
            (decode_useds, decode_cells, encode_useds, encode_cells)
    in_fp.write("\nSII_PRIVATE SII_ROM FCodec_CN_TableMap cFCodec_GBK_TableMap[%d] = {\n" %\
    (n) + s_t + "};\n")
    in_fp.write("/* decode total (%d/%d), encode total (%d/%d) */\n\n" %\
    (decode_totale_useds, decode_totale_cells, encode_totale_useds, encode_totale_cells))

###
### <For GB18030>
###

def MakeDiffWithGB18030In2byteHashTabel(in_gbk_roundtrip, in_gb18030_roundtrip):
    gbk_reverse_roundtrip = {}; gb18030_reverse_roundtrip = {}
    #encode
    diff = {}
    for unicode in in_gb18030_roundtrip:
        multibyte = in_gb18030_roundtrip[unicode]
        gb18030_reverse_roundtrip[multibyte] = unicode
        if (not in_gbk_roundtrip.has_key(unicode)) or (in_gbk_roundtrip[unicode] != multibyte):
            if multibyte < 0x10000:
                diff[unicode] = multibyte #changed or added
    for unicode in in_gbk_roundtrip:
        multibyte = in_gbk_roundtrip[unicode]
        gbk_reverse_roundtrip[multibyte] = unicode
        if not in_gb18030_roundtrip.has_key(unicode):
            diff[unicode] = 0 # deleted
    encode_hash = ChainingHashTable(diff)
    encode_compress_hash = encode_hash.Compress()
    encode_linear_hash = encode_compress_hash.MakeLinearTable()
    #decode
    diff = {}
    for multibyte in gb18030_reverse_roundtrip:
        unicode = gb18030_reverse_roundtrip[multibyte]
        if (not gbk_reverse_roundtrip.has_key(multibyte)) or (gbk_reverse_roundtrip[multibyte] != unicode):
            if multibyte < 0x10000:
                diff[multibyte] = unicode #changed or added
    for multibyte in gbk_reverse_roundtrip:
        if not gb18030_reverse_roundtrip.has_key(multibyte):
            diff[multibyte] = 0 #deleted
    decode_hash = ChainingHashTable(diff)
    decode_compress_hash = decode_hash.Compress()
    decode_linear_hash = decode_compress_hash.MakeLinearTable()
    return (decode_linear_hash, decode_hash.mask, encode_linear_hash, encode_hash.mask)

def WriteDiffWithGB18030In2byteHashTabel(in_fp, in_decode_hash, in_decode_mask,\
    in_encode_hash, in_encode_mask, in_perline):
    tables = [[
            in_decode_hash,
            "#define FCodec_GB18030_DECODE_DIFF2_HASH_MASK 0x%02x" % (in_decode_mask),
            "cFCodec_GB18030_DecodeDiff2Hash",
            "cFCodec_GB18030_DecodeDiff2Data",
            "FCodec_CN_DecodeHashCell",
            "sii_wchar"
        ],[
            in_encode_hash,
            "#define FCodec_GB18030_ENCODE_DIFF2_HASH_MASK 0x%02x" % (in_encode_mask),
            "cFCodec_GB18030_EncodeDiff2Hash",
            "cFCodec_GB18030_EncodeDiff2Data",
            "FCodec_CN_EncodeHashCell",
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

def MakeDiffWithGB18030In4byteRangeDeltaTabel(in_gbk_roundtrip, in_gb18030_roundtrip):
    decode_diff = {}; encode_diff = {}
    for unicode in in_gb18030_roundtrip:
        multibyte = in_gb18030_roundtrip[unicode]
        if (not in_gbk_roundtrip.has_key(unicode)) or (in_gbk_roundtrip[unicode] != multibyte):
            if multibyte > 0xffff:
                #linearize 4byte code
                c0 = ((multibyte & 0xff000000) >> 24) - 0x81
                c1 = ((multibyte & 0x00ff0000) >> 16) - 0x30
                c2 = ((multibyte & 0x0000ff00) >>  8) - 0x81
                c3 = ((multibyte & 0x000000ff) >>  0) - 0x30
                cc = ((c0 * 10) + c1) * 1260 + (c2 * 10) + c3
                decode_diff[cc] = unicode
                encode_diff[unicode] = cc
    #decode
    decode_range_delta = MakeRangeDeltaTable(decode_diff)
    #encode
    encode_range_delta = MakeRangeDeltaTable(encode_diff)
    # separate range and delta
    if len(decode_range_delta) != len(encode_range_delta):
        print "Unknow Error (MakeDiffWithGB18030In4byteRangeDeltaTabel)"
    decode_range = []; encode_range = []; delta = []
    for i in xrange(len(decode_range_delta)):
        decode_width = decode_range_delta[i][1] - decode_range_delta[i][0]
        encode_width = encode_range_delta[i][1] - encode_range_delta[i][0]
        decode_delta = decode_range_delta[i][2]
        encode_delta = encode_range_delta[i][2]
        if (decode_width != encode_width) or ((decode_delta * -1) != encode_delta):
            print "Unknow Error (MakeDiffWithGB18030In4byteRangeDeltaTabel)"
        decode_range.append([decode_range_delta[i][0], decode_range_delta[i][1]])
        encode_range.append([encode_range_delta[i][0], encode_range_delta[i][1]])
        delta.append(encode_range_delta[i][2])
    return (decode_range, encode_range, delta)

def WriteDiffWithGB18030In4byteRangeDeltaTabel(in_fp, in_decode_range, in_encode_range, in_delta, in_perline):
    tables = [[
            in_decode_range,
            "cFCodec_GB18030_DecodeDiff4Range",
            "sii_half"
        ],[
            in_encode_range,
            "cFCodec_GB18030_EncodeDiff4Range",
            "sii_wchar"
        ]]
    for table in tables:
        n = 0; s = ""
        for r in table[0]:
            if n % in_perline == 0:
                s += "\n    "
            n += 1
            if n != len(table[0]):
                s += "{0x%04x,0x%04x}," % (r[0], r[1])
            else:
                s += "{0x%04x,0x%04x}" % (r[0], r[1])
        in_fp.write("SII_PRIVATE SII_ROM %s %s[%d][2] = {" % (table[2], table[1], n) + s + "};\n")
    n = 0; s = ""
    for d in in_delta:
        if n % in_perline == 0:
            s += "\n    "
        n += 1
        if n != len(in_delta):
            s += "0x%04x," % (d)
        else:
            s += "0x%04x" % (d)
    in_fp.write("SII_PRIVATE SII_ROM sii_half cFCodec_GB18030_Diff4Delta[%d] = {" % (n) + s + "};\n\n")

###
### <For EUC-CN(GB2312)>
###

def MakeDiffWithEUCCNHashTabel(in_gbk_roundtrip, in_euccn_roundtrip):
    gbk_reverse_roundtrip = {}; euccn_reverse_roundtrip = {}
    #encode
    diff = {}
    for unicode in in_euccn_roundtrip:
        multibyte = in_euccn_roundtrip[unicode]
        euccn_reverse_roundtrip[multibyte] = unicode
        if (not in_gbk_roundtrip.has_key(unicode)) or (in_gbk_roundtrip[unicode] != multibyte):
            diff[unicode] = multibyte #changed or added
    for unicode in in_gbk_roundtrip:
        multibyte = in_gbk_roundtrip[unicode]
        gbk_reverse_roundtrip[multibyte] = unicode
        # Is it range of PUA ?
        if 0xe000 <= unicode <= 0xf8ff:
            continue
        c0 = multibyte >> 8; c1 = multibyte & 0xff
        # Is it range of EUC-CN ?
        if (0xa1 <= c0 <= 0xa9 or 0xb0 <= c0 <= 0xf7) and (0xa1 <= c1 <= 0xfe):
            if not in_euccn_roundtrip.has_key(unicode):
                diff[unicode] = 0 #deleted
    encode_hash = ChainingHashTable(diff)
    encode_compress_hash = encode_hash.Compress()
    encode_linear_hash = encode_compress_hash.MakeLinearTable()
    #decode
    diff = {}
    for multibyte in euccn_reverse_roundtrip:
        unicode = euccn_reverse_roundtrip[multibyte]
        if (not gbk_reverse_roundtrip.has_key(multibyte)) or (gbk_reverse_roundtrip[multibyte] != unicode):
            diff[multibyte] = unicode #changed or added
    for multibyte in gbk_reverse_roundtrip:
        unicode = gbk_reverse_roundtrip[multibyte]
        # Is it range of PUA ?
        if 0xe000 <= unicode <= 0xf8ff:
            continue
        c0 = multibyte >> 8; c1 = multibyte & 0xff
        # Is it range of EUC-CN ?
        if (0xa1 <= c0 <= 0xa9 or 0xb0 <= c0 <= 0xf7) and (0xa1 <= c1 <= 0xfe):
            if not euccn_reverse_roundtrip.has_key(multibyte):
                diff[multibyte] = 0 #deleted
    decode_hash = ChainingHashTable(diff)
    decode_compress_hash = decode_hash.Compress()
    decode_linear_hash = decode_compress_hash.MakeLinearTable()
    return (decode_linear_hash, decode_hash.mask, encode_linear_hash, encode_hash.mask)

def WriteDiffWithEUCCNHashTabel(in_fp, in_decode_hash, in_decode_mask,\
    in_encode_hash, in_encode_mask, in_perline):
    tables = [[
            in_decode_hash,
            "#define FCodec_EUCCN_DECODE_DIFF_HASH_MASK 0x%02x" % (in_decode_mask),
            "cFCodec_EUCCN_DecodeDiffHash",
            "cFCodec_EUCCN_DecodeDiffData",
            "FCodec_CN_DecodeHashCell",
            "sii_wchar"
        ],[
            in_encode_hash,
            "#define FCodec_EUCCN_ENCODE_DIFF_HASH_MASK 0x%02x" % (in_encode_mask),
            "cFCodec_EUCCN_EncodeDiffHash",
            "cFCodec_EUCCN_EncodeDiffData",
            "FCodec_CN_EncodeHashCell",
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
        in_fp.write("SII_PRIVATE SII_ROM %s %s[%d] = {" % (table[5], table[3], n) + s_d + "};\n")

###
### <misc.>
###

def WriteLookupTableMapStruct(in_fp):
    in_fp.write("""struct FCodec_CN_TableMap_ {
    SII_ROM sii_wchar *fDecodeLookup;
    SII_ROM sii_half  *fEncodeLookup;
    sii_byte           fDecodeLowRangeMin;
    sii_byte           fDecodeLowRangeMax;
    sii_byte           fEncodeLowRangeMin;
    sii_byte           fEncodeLowRangeMax;
};
typedef struct FCodec_CN_TableMap_ FCodec_CN_TableMap;

""")

def WriteHashCellStruct(in_fp):
    in_fp.write("""struct FCodec_CN_DecodeHashCell_ {
    sii_half  fKey;
    sii_short fNext;
};
typedef struct FCodec_CN_DecodeHashCell_ FCodec_CN_DecodeHashCell;

struct FCodec_CN_EncodeHashCell_ {
    sii_wchar fKey;
    sii_short fNext;
};
typedef struct FCodec_CN_EncodeHashCell_ FCodec_CN_EncodeHashCell;

""")

def WriteHashSearchFunction(in_fp):
    in_fp.write("""static sii_int
FCodec_CN_DecodeHashSearch(sii_int in_c, SII_ROM FCodec_CN_DecodeHashCell in_table[], sii_int in_mask)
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
FCodec_CN_EncodeHashSearch(sii_int in_c, SII_ROM FCodec_CN_EncodeHashCell in_table[], sii_int in_mask)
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
    in_fp.write("""
static sii_int
FCodec_CN_DecodeBinarySearch(sii_int in_c, SII_ROM sii_half in_table[][2], sii_int in_len)
{
    sii_int top, middle, bottom;
    top = 0; bottom = in_len - 1;
    while (top <= bottom) {
        middle = (top + bottom) / 2;
        if (in_c < in_table[middle][0])
            bottom = middle - 1;
        else if (in_c > in_table[middle][1])
            top = middle + 1;
        else
            return middle;
    }
    return -1;
}
static sii_int
FCodec_CN_EncodeBinarySearch(sii_int in_c, SII_ROM sii_wchar in_table[][2], sii_int in_len)
{
    sii_int top, middle, bottom;
    top = 0; bottom = in_len - 1;
    while (top <= bottom) {
        middle = (top + bottom) / 2;
        if (in_c < in_table[middle][0])
            bottom = middle - 1;
        else if (in_c > in_table[middle][1])
            top = middle + 1;
        else
            return middle;
    }
    return -1;
}

""")

###
### MAIN
###

fp = open(OUT_DIR + OUT_FNAME, 'w')
fp.write("/* DO NOT EDIT! This file is generated automatically by sii_codec_cn.py. */\n")
fp.write("/* from %s, %s and %s */\n\n" % (IN_FNAME_GBK, IN_FNAME_GB18030, IN_FNAME_EUCCN))

WriteLookupTableMapStruct(fp)
WriteHashCellStruct(fp)
WriteHashSearchFunction(fp)
WriteBinarySearchFunction(fp)

### <GBK>
ucm_gbk = UCM(IN_DIR + IN_FNAME_GBK)
decode_map, encode_map = MakeGBKLookupMappingTable(ucm_gbk)
WriteGBKLookupMappingTables(fp, decode_map, encode_map, 256)

### <GB18030>
ucm_gb18030 = UCM(IN_DIR + IN_FNAME_GB18030)
if len(ucm_gb18030.decode_fallback) > 0 or len(ucm_gbk.decode_fallback) > 0:
    print '\tERROR! : not supported gb18030 or gbk decode fallback mapping'
    sys.exit(1)
decode_hash, decode_hash_mask, encode_hash, encode_hash_mask =\
    MakeDiffWithGB18030In2byteHashTabel(ucm_gbk.roundtrip, ucm_gb18030.roundtrip)
WriteDiffWithGB18030In2byteHashTabel(fp, decode_hash, decode_hash_mask,\
    encode_hash, encode_hash_mask, 256)
decode_range, encode_range, delta =\
    MakeDiffWithGB18030In4byteRangeDeltaTabel(ucm_gbk.roundtrip, ucm_gb18030.roundtrip)
WriteDiffWithGB18030In4byteRangeDeltaTabel(fp, decode_range, encode_range, delta, 256)

### <EUC-CN(GB2312)>
ucm_euccn = UCM(IN_DIR + IN_FNAME_EUCCN)
if len(ucm_euccn.decode_fallback) > 0 or len(ucm_gbk.decode_fallback) > 0:
    print '\tERROR! : not supported euc_cn or gbk decode fallback mapping'
    sys.exit(1)
decode_hash, decode_hash_mask, encode_hash, encode_hash_mask =\
    MakeDiffWithEUCCNHashTabel(ucm_gbk.roundtrip, ucm_euccn.roundtrip)
WriteDiffWithEUCCNHashTabel(fp, decode_hash, decode_hash_mask,\
    encode_hash, encode_hash_mask, 256)

print "All done."
