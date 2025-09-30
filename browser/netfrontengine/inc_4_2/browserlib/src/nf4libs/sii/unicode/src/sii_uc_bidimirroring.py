# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

import sys, getopt, re, copy

class BidiMirroringProps(dict): # string base
    def __init__(self, in_props):
        dict.__init__(self)
        self["OriginalCode"] = in_props[0].lower()
        self["MirroringCode"] = in_props[1].lower()

class BidiMirroring(list):
    def __init__(self, in_fname):
        list.__init__(self)
        print "Reading %s" % (in_fname)
        r0 = re.compile(r"[\r\n]*")
        r1 = re.compile(r'\s*#\s*')
        r2 = re.compile(r'\s*;\s*')
        fp = open(in_fname, 'r')
        for line in fp.readlines():
            line = r0.sub("", line)
            if not line or line[0] == '#':
                continue
            readlist = r1.split(line)
            if r2.search(readlist[0]):
                self.append(BidiMirroringProps(r2.split(readlist[0])))
        self.sort(key = lambda bmp: int(bmp["OriginalCode"], 16))
        fp.close()

def ComputeHash(in_c, in_shift, in_mask):
    if in_shift == 0:
        return in_c & in_mask
    else:
        return ((in_c >> in_shift) ^ in_c) & in_mask

class ChainingHashTable:
    # row[][][0]: key
    # row[][][1]: netx index (-1 = no next, -2 = empty)
    # row[][][2]: unique data
    def __init__(self, in_list): # in_list[][0]: key, in_list[][1]: unique data
        keys = len(in_list)
        if keys > 1:
            shift = 0; rows = 0
            while rows <= keys:
                shift += 1; rows = (1 << shift)
            if shift != 0 and rows > 256:
                shift -= 1
            rows = (1 << shift)
            mask = rows - 1
        else:
            shift = 0; rows = 1; mask = 0
        row_data_list = []
        for shift in xrange(1, 17):
            row = []
            for i in xrange(rows):
                row.append([])
            for p in in_list:
                hash = ComputeHash(p[0], shift, mask)
                row[hash].append([p[0], -1, p[1]])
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
            average_cells_per_col = ((keys + rows - used_rows) * 1.0) / rows
            row_data_list.append([shift, average_cells_per_col, max_cells])
        #for i in xrange(16):
            #print "row_data_list[%d][0]=%d\trow_data_list[%d][1]=%f\trow_data_list[%d][2]=%d" %(i, row_data_list[i][0], i, row_data_list[i][1], i, row_data_list[i][2])
        #row_data_list[][0]: shift
        #row_data_list[][1]: average_cells_per_col
        #row_data_list[][2]: max_cells_per_col
        for i in xrange(len(row_data_list) - 1):
            if row_data_list[0][1] > row_data_list[1][1]:
                del row_data_list[0]
            elif row_data_list[0][1] < row_data_list[1][1]:
                del row_data_list[1]
            elif row_data_list[0][2] > row_data_list[1][2]:
                del row_data_list[0]
            elif row_data_list[0][2] < row_data_list[1][2]:
                del row_data_list[1]
            else:
                del row_data_list[1]
        row = []
        for i in xrange(rows):
            row.append([])
        for p in in_list:
            hash = ComputeHash(p[0], row_data_list[0][0], mask)
            row[hash].append([p[0], -1, p[1]])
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
        self.shift = row_data_list[0][0]
        self.used_rows = used_rows
        self.max_cells_per_col = max_cells
        self.cells = keys + rows - used_rows
        self.keys = keys
        if rows != 0:
            self.average_cells_per_col = ((keys + rows - used_rows) * 1.0) / rows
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
        #print "\toriginal  :%s" % (self.ToStrPerform())
        #print "\tcompressed:%s" % (other.ToStrPerform())
        return other
    def ToStrPerform(self):
        return "Keys=%d, Rows=%d, Cells=%d, Shift=%d, UsedRowRate=%2.2f%%, MaxCellsPerCol=%d, AverageCellsPerCol=%2.2f" %\
        (self.keys, self.rows, self.cells, self.shift, (self.used_rows * 100.0) / self.rows,\
        self.max_cells_per_col, self.average_cells_per_col)
    def MakeLinearList(self):
        list = []
        for i in xrange(len(self.row)):
            list.append(self.row[i][0])
        for col in self.row:
            for j in xrange(1, len(col)):
                list.append(col[j])
        return list

class WholeRangeProps(list): # integer base
    def __init__(self, in_props):
        list.__init__(self)
        self.append(in_props[0])
        self.append(in_props[1])
        n = in_props[1] - in_props[0] + 1; self.append(n)

def MakeLatin1Table(in_bm): # integer base
    table = [i for i in xrange(256)]
    for bmp in in_bm:
        if bmp["MirroringCode"]:
            c = int(bmp["OriginalCode"], 16)
            if c >= 256:
                break
            table[c] = int(bmp["MirroringCode"], 16)
    return table

def WriteLatin1Table(in_table, in_prefix, in_fp, in_perline):
    n = 0; s = "\nSII_ROM sii_char %sLatin1Table[256] = {" % (in_prefix)
    for cp in in_table:
        if cp >= 256:
            sys.exit("\tERROR_MSG : converted to non Latin1 [0x%04x,0x%04x]" % (n, cp))
        if n % in_perline == 0:
            s += "\n    "
        n += 1
        if n != len(in_table):
            s += "0x%02x," % (cp)
        else:
            s += "0x%02x\n};\n" % (cp)
    in_fp.write(s)
    return 256

def MakeSimpleData(in_bm):
    list0 = []; list1 = []
    for bmp in in_bm:
        c = int(bmp["OriginalCode"], 16)
        if c < 0x100:
            continue # skip Latin1
        d = int(bmp["MirroringCode"], 16)
        if c != d:
            if c < 0x10000:
                list0.append([c, d])
            else:
                list1.append([c, d])
    table0 = ChainingHashTable(list0)
    table0 = table0.Compress()
    return (table0, list0, list1) # table0: 0x0100...0xffff, list1: 0x10000...

def WriteSimpleData(in_table, in_list, in_fp, in_prefix0, in_prefix1, in_perline):
    # in_table row[][0]: code, row[][1]: netx index(-1 = no next, -2 = empty), row[][2]: data 
    bytes = 0
    print "\t%s" % (in_table.ToStrPerform())
    n = 0; s_h = ""; s_d = ""
    list = in_table.MakeLinearList()
    for cell in list:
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
        if n != len(list):
            s_h += "{0x%04x,%s0x%04x}," % (cell[0], sign, next)
            s_d += "0x%04x," % (data)
        else:
            s_h += "{0x%04x,%s0x%04x}" % (cell[0], sign, next)
            s_d += "0x%04x" % (data)
    print("%d bytes" % (n))
    in_fp.write("\n/* %s */\n" % (in_table.ToStrPerform()))
    in_fp.write("#define %s_SIMPLE_HASH_SHIFT %d\n" % (in_prefix1, in_table.shift))
    in_fp.write("#define %s_SIMPLE_HASH_MASK 0x%04x\n" % (in_prefix1, in_table.mask))
    in_fp.write("SII_PRIVATE SII_ROM sii_uc_bidimirroring_hash_cell %sSimpleHashTable[%d] = {" %\
    (in_prefix0, in_table.cells) + s_h + "\n};\n")
    in_fp.write("SII_PRIVATE SII_ROM sii_wchar %sSimpleDataTable[%d] = {" %\
    (in_prefix0, in_table.cells) + s_d + "\n};\n")
    bytes += n * 6
    s = "/*\n    # Below(s) is over 0xffff\n"
    for p in in_list:
        delta = p[1] - p[0]
        if delta < 0:
            delta = -delta; sign = '-'
        else:
            sign = ' '
        s += "    0x%06x --> 0x%06x (delta = %s0x%04x)\n" % (p[0], p[1], sign, delta)
    in_fp.write(s + "*/\n")
    print("%d bytes" % (bytes))
    return bytes

def MakeWholeRangeTable(in_bm):
    list = []
    for bmp in in_bm:
        c = int(bmp["OriginalCode"], 16)
        if c > 0xffff:
            continue
        list.append(c)
    for c in xrange(0x100): # Latin1
        list.append(c)
    list.sort()
    table = []; start = 0
    for c in list:
        if start < c:
            table.append(WholeRangeProps((start, c - 1)))
        start = c + 1
    if start < 0x10000:
        table.append(WholeRangeProps((start, 0xffff)))
    table.sort(key = lambda wrp: -wrp[2])
    return table # descending order of "Chars"

def WriteWholeRangeDefine(in_table, in_fp, in_max):
    in_fp.write("\n/* Simple CodeWholeRange BEST10 */\n")
    for i in xrange(len(in_table)):
        in_fp.write("#define SII_UC_BIDIMIRRORING_WHOLE_SIMPLE_LOW%d  0x%04x /* 0x%04x...0x%04x (%d chars) */\n" %\
        (i + 1, in_table[i][0], in_table[i][0], in_table[i][1], in_table[i][2]))
        in_fp.write("#define SII_UC_BIDIMIRRORING_WHOLE_SIMPLE_HIGH%d 0x%04x\n" % (i + 1, in_table[i][1]))
        if i + 1 >= in_max:
            break

def WriteWholeCheckDefine(in_fp):
    in_fp.write("""
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK0(mode, c) (sii_false)
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK1(mode, c)\\
    (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK2(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK3(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH3))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK4(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH4))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK5(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH5))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK6(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH6))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK7(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH6)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW7 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH7))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK8(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH6)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW7 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH7)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW8 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH8))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK9(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH6)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW7 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH7)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW8 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH8)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW9 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH9))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK10(mode, c)\\
    ((SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH6)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW7 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH7)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW8 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH8)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW9 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH9)\\
    || (SII_UC_BIDIMIRRORING_WHOLE_##mode##_LOW10 <= (c) && (c) <= SII_UC_BIDIMIRRORING_WHOLE_##mode##_HIGH10))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK(mode, n, c) (SII_UC_BIDIMIRRORING_WHOLE_CHECK##n(mode, (c)))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK_X(mode, n, c) (SII_UC_BIDIMIRRORING_WHOLE_CHECK(mode, n, (c)))
#define SII_UC_BIDIMIRRORING_WHOLE_CHECK_SIMPLE(c)\\
    (SII_UC_BIDIMIRRORING_WHOLE_CHECK_X(SIMPLE, SII_UC_BIDIMIRRORING_CHECK_WHOLES_SIMPLE, (c)))
""")

def WriteHashCellStruct(in_fp):
    in_fp.write("""
struct sii_uc_bidimirroring_hash_cell_ {
    sii_wchar fKey;
    sii_short fNext;
};
typedef struct sii_uc_bidimirroring_hash_cell_ sii_uc_bidimirroring_hash_cell;
""")

def WriteHashSearchFunction(in_fp):
    in_fp.write("""
/* function */
#define sii_uc_bidimirroring_compute_hash(c,s,m) ((((c)>>(s))^(c))&(m))
static sii_int
sii_uc_bidimirroring_hash_search(sii_int in_c, SII_ROM sii_uc_bidimirroring_hash_cell in_table[], sii_int in_shift, sii_int in_mask)
{
    sii_int i;
    i = sii_uc_bidimirroring_compute_hash(in_c, in_shift, in_mask);
    do {
        if (in_c == in_table[i].fKey)
            return i;
        i = in_table[i].fNext;
    } while (i >= 0);
    return i;
}
""")

'''
def CompareBidiMirroring(in_uni_bm, in_sii_bm):
    print "\tLatin1"
    uni_table = MakeLatin1Table(in_uni_bm)
	sii_table = MakeLatin1Table(in_sii_bm)
	if len(uni_table) != len(sii_table):
		print "\t\t\tERROR! : unmatch table size uni:%d, sii:%d" %\
		(len(uni_table), len(sii_table))
	for i in xrange(len(sii_table)):
		if uni_table[i] != sii_table[i]:
			print "\t\t\tERROR! : unmatch data (0x%04x uni:0x%04x, sii:0x%04x)" %\
			(i, uni_table[i], sii_table[i])
    print "\tnon Latin1"
    uni_table0, uni_list0, uni_list1 = MakeSimpleData(in_uni_bm)
	sii_table0, sii_list0, sii_list1 = MakeSimpleData(in_sii_bm)
	for uni_list, sii_list in ((uni_list0, sii_list0), (uni_list1, sii_list1)):
		if len(uni_list) != len(sii_list):
			print "\t\t\tERROR! : unmatch list size uni:%d, sii:%d" %\
			(len(uni_list), len(sii_list))
		for i in xrange(len(sii_list)):
			if uni_list[i] != sii_list[i]:
				print "\t\t\tERROR! : unmatch data (uni:0x%04x 0x%04x, sii:0x%04x 0x%04x)" %\
				(uni_list[i][0], uni_list[i][1], sii_list[i][0], sii_list[i][1])
'''

def Generate(in_bm_fname, out_fname):
    bm = BidiMirroring(in_bm_fname)
    fp = open(out_fname, 'w')
    fp.write("/* DO NOT EDIT! This file is generated automatically by sii_uc_bidimirroring.py. */\n")
    WriteHashCellStruct(fp)
    bytes = 0
    #
    # Latin1
    print "Writing BidiMirroringLatin1Table"
    table = MakeLatin1Table(bm)
    bytes += WriteLatin1Table(table, "cSiiUcBidiMirroring", fp, 128)
    print("%d bytes" % (bytes))
    #
    # non Latin1
    print "Writing BidiMirroringSimpleData"
    table0, list0, list1 = MakeSimpleData(bm)
    bytes += WriteSimpleData(table0, list1, fp, "cSiiUcBidiMirroring", "SII_UC_BIDIMIRRORING", 128)
    print("%d bytes" % (bytes))
    #
    print "total of table size is %.2f Kbytes" % ((bytes * 1.0) / 1024)
    fp.write("\n/* The total of table size is %.2f Kbytes */\n" % ((bytes * 1.0) / 1024))
    #
    # Whole
    print "Writing WholeRange Define BEST10"
    table0 = MakeWholeRangeTable(bm)
    WriteWholeRangeDefine(table0, fp, 10)
    WriteWholeCheckDefine(fp)
    #
    WriteHashSearchFunction(fp)
    fp.close()
    print "All Done!"

'''
def Check(in_uni_bm_fname, in_sii_bm_fname):
    uni_bm = BidiMirroring(in_uni_bm_fname)
    sii_bm = BidiMirroring(in_sii_bm_fname)
    #
    print "Comparing BidiMirroring"
    CompareBidiMirroring(uni_bm, sii_bm)
    #
    print "All Done!"
'''

# MAIN

IN_DIR = "./"
BIDIMIRRORING_IN_FNAME = IN_DIR + "BidiMirroring.txt"
SII_BIDIMIRRORING_IN_FNAME = IN_DIR + "Sii_BidiMirroring.txt"

OUT_DIR = "./"
OUT_FNAME = OUT_DIR + "sii_uc_bidimirroring.tbl"

optlist, args = getopt.getopt(sys.argv[1:], "cg", longopts=["check", "generate"])
if optlist:
    if optlist[0][0] in ("-g", "--generate"):
        Generate(BIDIMIRRORING_IN_FNAME, OUT_FNAME)
    elif optlist[0][0] in ("-c", "--check"):
        Check(BIDIMIRRORING_IN_FNAME, SII_BIDIMIRRORING_IN_FNAME)
else:
    print """Usage: sii_uc_bidimirroring.py [option]
    -g, --generate
    -c, --check"""
