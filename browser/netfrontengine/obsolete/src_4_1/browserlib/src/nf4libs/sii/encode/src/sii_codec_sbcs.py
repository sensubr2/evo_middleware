# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

IN_DIR = "./"
OUT_DIR = "./"
OUT_FNAME = OUT_DIR + "sii_codec_sbcs.tbl"

no_trans_ascii_ucm_list = []
#Please add your desired ucm to this list. (NO transparency for all ASCII code values)
# [<.ucm file name>, <part of c table's name>, <eliminate CNTRL-1 flag>]
# the order of this list depends on FCodec_CNTRL_SBCS_xxx (encode.h)
no_trans_ascii_ucm_list.append(['misc_viscii.ucm','VISCII', False])        # Vietnamese Standard Code for Information Interchange

trans_ascii_ucm_list = []
#Please add your desired ucm to this list. (transparency for all ASCII code values)
# [<.ucm file name>, <part of c table's name> <eliminate CNTRL-1 flag>]
# the order of this list depends on FCodec_CNTRL_SBCS_xxx (encode.h)
#trans_ascii_ucm_list.append(['pycodec_20127.ucm','ASCII', True])
#trans_ascii_ucm_list.append(['pycodec_28591.ucm','ISO8859_1', True])      # Western European 1ISO_8859-2) Latin1
trans_ascii_ucm_list.append(['pycodec_iso8859_2.ucm','ISO8859_2', True])   # Central European (ISO_8859-2) Latin2
trans_ascii_ucm_list.append(['pycodec_iso8859_3.ucm','ISO8859_3', True])   # South European (ISO_8859-3) Latin3
trans_ascii_ucm_list.append(['pycodec_iso8859_4.ucm','ISO8859_4', True])   # North European (ISO_8859-4) Latin4
trans_ascii_ucm_list.append(['pycodec_iso8859_5.ucm','ISO8859_5', True])   # Cyrillic (ISO_8859-5)
trans_ascii_ucm_list.append(['pycodec_iso8859_6.ucm','ISO8859_6', True])   # Arabic (ISO_8859-6)
trans_ascii_ucm_list.append(['pycodec_iso8859_7.ucm','ISO8859_7', True])   # Greek (ISO_8859-7)
trans_ascii_ucm_list.append(['pycodec_iso8859_8.ucm','ISO8859_8', True])   # Hebrew Visual (ISO_8859-8)
trans_ascii_ucm_list.append(['pycodec_iso8859_9.ucm','ISO8859_9', True])   # Turkish (ISO_8859-9) Latin5
trans_ascii_ucm_list.append(['pycodec_iso8859_10.ucm','ISO8859_10', True]) # Nordic (ISO_8859-10) Latin6
trans_ascii_ucm_list.append(['pycodec_iso8859_11.ucm','ISO8859_11', True]) # Thai (ISO_8859-11)
trans_ascii_ucm_list.append(['pycodec_iso8859_13.ucm','ISO8859_13', True]) # Baltic Rim (ISO_8859-13) Latin7
trans_ascii_ucm_list.append(['pycodec_iso8859_14.ucm','ISO8859_14', True]) # Celtic (ISO_8859-14) Latin8
trans_ascii_ucm_list.append(['pycodec_iso8859_15.ucm','ISO8859_15', True]) # Latin-9 (ISO_8859-15)
trans_ascii_ucm_list.append(['pycodec_iso8859_16.ucm','ISO8859_16', True]) # South-Eastern European (ISO_8859-116) Latin-10
trans_ascii_ucm_list.append(['misc_cp874.ucm','CP874', False])             # Thai (windows-874)
trans_ascii_ucm_list.append(['pycodec_cp1250.ucm','CP1250', False])        # Central European (windows-1250) Latin2
trans_ascii_ucm_list.append(['pycodec_cp1251.ucm','CP1251', False])        # Cyrillic (windows-1251)
trans_ascii_ucm_list.append(['pycodec_cp1252.ucm','CP1252', False])        # Western European (windows-1252) Latin1
trans_ascii_ucm_list.append(['pycodec_cp1253.ucm','CP1253', False])        # Greek (windows-1253)
trans_ascii_ucm_list.append(['pycodec_cp1254.ucm','CP1254', False])        # Turkish (windows-1254) Latin5
trans_ascii_ucm_list.append(['pycodec_cp1255.ucm','CP1255', False])        # Hebrew Visual (windows-1255)
trans_ascii_ucm_list.append(['pycodec_cp1256.ucm','CP1256', False])        # Arabic (windows-1256)
trans_ascii_ucm_list.append(['pycodec_cp1257.ucm','CP1257', False])        # North European (windows-1257) Latin4
trans_ascii_ucm_list.append(['pycodec_cp1258.ucm','CP1258', False])        # Vietnamese (windows-1258)
trans_ascii_ucm_list.append(['pycodec_koi8_r.ucm','KOI8_R', False])        # KOI8-R
trans_ascii_ucm_list.append(['pycodec_koi8_u.ucm','KOI8_U', False])        # KOI8-U

import sys, re, copy

class ChainingHashTable:
    # row[][][0]: key
    # row[][][1]: netx index (-1 = no next, -2 = empty)
    # row[][][2]: unique data
    def ComputeHash(self, in_c, in_mask):
        return in_c & in_mask
    def __init__(self, in_dict, in_trans_ascii):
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

class UCM:
    def __init__(self, in_fname, in_trans_ascii, in_eliminate_cntrl1):
        print "Reading %s" % (in_fname)
        self.roundtrip_mapping = {}
        self.encode_fallback_mapping = {}
        self.decode_fallback_mapping = {}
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
                c = int(r_x.sub("", m.group(2)), 16)
                if c >= 0x100:
                        print "Invalid code (%x) was found" % (c)
                        sys.exit(1)
                indicator = int(m.group(3), 10)
                if indicator == 0:
                    if self.roundtrip_mapping.has_key(unicode):
                        print "Multiplex mapping of unicode|0 (%x) was found" % (unicode)
                        sys.exit(1)
                    self.roundtrip_mapping[unicode] = c
                elif indicator == 1:
                    if self.encode_fallback_mapping.has_key(unicode):
                        print "Multiplex mapping of unicode|1 (%x) was found" % (unicode)
                        sys.exit(1)
                    self.encode_fallback_mapping[unicode] = c
                elif indicator == 2:
                    pass
                elif indicator == 3:
                    if self.decode_fallback_mapping.has_key(unicode):
                        print "Multiplex mapping of unicode|3 (%x) was found" % (unicode)
                        sys.exit(1)
                    self.decode_fallback_mapping[unicode] = c
                else:
                    print "Invalid indicator (%x) was found" % (unicode)
                    sys.exit(1)
        #print len(self.roundtrip_mapping), len(self.encode_fallback_mapping), len(self.decode_fallback_mapping)
        fp.close()
        if in_trans_ascii:
            # check ASCII(0x00~0x7f) mapping and remove from roundtrip_mapping
            for i in xrange(0, 0x80):
                if not self.roundtrip_mapping.has_key(i):
                    print "ASCII mapping (%x) couldn't be found" % (i)
                    sys.exit(1)
                if self.roundtrip_mapping[i] != i:
                    print "Invalid ASCII mapping (%x) wsa found" % (i)
                    sys.exit(1)
                del self.roundtrip_mapping[i]
        if in_eliminate_cntrl1:
            # remove CNTRL-1(0x80~0x9f) mapping from roundtrip_mapping
            for i in xrange(0x80, 0xa0):
                if self.roundtrip_mapping.has_key(i):
                    del self.roundtrip_mapping[i]
        # make decode mapping table
        if in_trans_ascii:
            self.decode_mapping_lookup_table = [0] * 128
            for unicode in self.roundtrip_mapping:
                c = self.roundtrip_mapping[unicode]
                if not (0x80 <= c <= 0xff):
                    print "Invalid non ASCII mapping of code (%x) was found" % (c)
                    sys.exit(1)
                if self.decode_mapping_lookup_table[c - 0x80] != 0:
                    print "Multiplex mapping of code (%x) was found" % (c)
                    sys.exit(1)
                self.decode_mapping_lookup_table[c - 0x80] = unicode
        else:
            self.decode_mapping_lookup_table = [0] * 256
            for unicode in self.roundtrip_mapping:
                c = self.roundtrip_mapping[unicode]
                if not (c <= 0xff):
                    print "Invalid non ASCII mapping of code (%x) was found" % (c)
                    sys.exit(1)
                if self.decode_mapping_lookup_table[c] != 0:
                    print "Multiplex mapping of code (%x) was found" % (c)
                    sys.exit(1)
                self.decode_mapping_lookup_table[c] = unicode
        # make encode mapping hash table
        hash_table = ChainingHashTable(self.roundtrip_mapping, in_trans_ascii)
        compress_hash_table = hash_table.Compress()
        self.encode_mapping_hash_table = compress_hash_table.MakeLinearTable()
        self.encode_mapping_hash_mask = compress_hash_table.mask

def MakeMappingTables(in_ucm_info_list, in_trans_ascii):
    mappping_tables =[]
    for info in in_ucm_info_list:
        ucm = UCM(info[0], in_trans_ascii, info[2])
        mappping_tables.append([info, ucm.encode_mapping_hash_table, ucm.decode_mapping_lookup_table,\
            ucm.encode_mapping_hash_mask])
    return mappping_tables

def WriteMappingTables(in_fp, in_mapping_tables, in_trans_ascii, in_perline):
    # in_mapping_tables [][0]:<part of C table's name>, [][1]:encode_mapping_hash_table,
    #                   [][2]:ucm.decode_mapping_lookup_table, [][3]:encode_mapping_hash_mask
    # encode_mapping_hash_table [][0]:key, [][1]:netx index(-1 = no next, -2 = empty), [][2]:data
    table_map = []
    for mapping_table in in_mapping_tables:
        encode_hash_table_name = "cFCodec_SBCS_EncodeHash%s" % (mapping_table[0][1])
        encode_data_table_name = "cFCodec_SBCS_EncodeData%s" % (mapping_table[0][1])
        decode_lookup_table_name = "cFCodec_SBCS_DecodeLookup%s" % (mapping_table[0][1])
        in_fp.write("\n/* from %s */\n" % (mapping_table[0][0]))
        # encode
        n = 0; s_h = ""; s_d = ""
        for cell in mapping_table[1]:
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
            if n != len(mapping_table[1]):
                s_h += "{0x%04x,%s0x%04x}," % (cell[0], sign, next)
                s_d += "0x%02x," % (data)
            else:
                s_h += "{0x%04x,%s0x%04x}" % (cell[0], sign, next)
                s_d += "0x%02x" % (data)
        in_fp.write("SII_PRIVATE SII_ROM FCodec_SBCS_HashCell %s[%d] = {" %\
        (encode_hash_table_name, n) + s_h + "};\n")
        in_fp.write("SII_PRIVATE SII_ROM sii_byte %s[%d] = {" %\
        (encode_data_table_name, n) + s_d + "};\n")
        # decode
        n = 0; s_d = ""
        for unicode in mapping_table[2]:
            if n % in_perline == 0:
                s_d += "\n    "
            n += 1
            if n != len(mapping_table[2]):
                s_d += "0x%04x," % (unicode)
            else:
                s_d += "0x%04x" % (unicode)
        in_fp.write("SII_PRIVATE SII_ROM sii_wchar %s[%d] = {" %\
        (decode_lookup_table_name, n) + s_d + "};\n")
        # append encode/decode tables to table map
        table_map.append([encode_hash_table_name, encode_data_table_name, decode_lookup_table_name, mapping_table[3]])
    # table map
    in_fp.write("\n/* the order of this table depends on FCodec_CNTRL_SBCS_xxx (encode.h) */\n")
    n = 0; s_t = ""
    for props in table_map:
        n += 1
        if n != len(table_map):
            s_t += "    {%s, %s, %s, 0x%02x},\n" % (props[0], props[1], props[2], props[3])
        else:
            s_t += "    {%s, %s, %s, 0x%02x}\n" % (props[0], props[1], props[2], props[3])
    if in_trans_ascii:
        name = "cFCodec_SBCS_TransASCII_TableMap"
    else:
        name = "cFCodec_SBCS_NoTransASCII_TableMap"
    in_fp.write("SII_PRIVATE SII_ROM FCodec_SBCS_TableMap %s[%d] = {\n" %\
    (name, n) + s_t + "};\n")


def WriteStruct(in_fp):
    in_fp.write("""
struct FCodec_SBCS_HashCell_ {
    sii_wchar fKey;
    sii_short fNext;
};
typedef struct FCodec_SBCS_HashCell_ FCodec_SBCS_HashCell;

struct FCodec_SBCS_TableMap_ {
    SII_ROM FCodec_SBCS_HashCell *fEncodeHash;
    SII_ROM sii_byte            *fEncodeData;
    SII_ROM sii_wchar           *fDecodeLookup;
    sii_int                      fEncodeHashMask;
};
typedef struct FCodec_SBCS_TableMap_ FCodec_SBCS_TableMap;
""")

def WriteHashSearchFunction(in_fp):
    in_fp.write("""

static sii_int
FCodec_SBCS_HashSearch(sii_int in_c, SII_ROM FCodec_SBCS_HashCell in_table[], sii_int in_mask)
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

# MAIN
fp = open(OUT_FNAME, 'w')
fp.write("/* DO NOT EDIT! This file is generated automatically by sii_codec_sbcs.py. */\n")
WriteStruct(fp)
WriteHashSearchFunction(fp)

mappping_tables = MakeMappingTables(trans_ascii_ucm_list, True)
WriteMappingTables(fp, mappping_tables, True, 256)
mappping_tables = MakeMappingTables(no_trans_ascii_ucm_list, False)
WriteMappingTables(fp, mappping_tables, False, 256)

fp.close()
print "All done."
