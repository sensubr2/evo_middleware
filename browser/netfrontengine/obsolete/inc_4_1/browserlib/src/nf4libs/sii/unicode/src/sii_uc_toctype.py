# -*- mode: python; indent-tabs-mode: nil -*-
# vim: set ft=python sw=4 et :

import sys, getopt, re, copy

class UnicodeDataProps(dict): # string base
    def __init__(self, in_props):
        dict.__init__(self)
        self["Code"] = in_props[0].lower()
        self["Name"] = in_props[1]
        self["GeneralCategory"] = in_props[2]
        self["CanonicalCombiningClass"] = in_props[3]
        self["BidiClass"] = in_props[4]
        self["Decomposition"] = in_props[5]
        self["Decimal"] = in_props[6]
        self["Digit"] = in_props[7]
        self["Numeric"] = in_props[8]
        self["BidiMirrored"] = in_props[9]
        self["Unicode1Name"] = in_props[10]
        self["ISOComment"] = in_props[11]
        self["Uppercase"] = in_props[12].lower()
        self["Lowercase"] = in_props[13].lower()
        self["Titlecase"] = in_props[14].lower()

class UnicodeData(list):
    def __init__(self, in_fname):
        list.__init__(self)
        print "Reading %s" % (in_fname)
        r0 = re.compile(r"[\r\n]*")
        r1 = re.compile(r'\s*;\s*')
        fp = open(in_fname, 'r')
        for line in fp.readlines():
            line = r0.sub("", line)
            if not line or line[0] == '#':
                continue
            self.append(UnicodeDataProps(r1.split(line)))
        self.sort(key = lambda udp: int(udp["Code"], 16))
        fp.close()

class SpecialCasingProps(dict): # string base
    def __init__(self, in_props):
        dict.__init__(self)
        self["Code"] = in_props[0].lower()
        self["Lowercase"] = in_props[1].lower()
        self["Titlecase"] = in_props[2].lower()
        self["Uppercase"] = in_props[3].lower()
        if in_props[4][0] == '#':
            self["Condition"] = ""
            self["Comment"] = in_props[4]
        else:
            self["Condition"] = in_props[4]
            self["Comment"] = in_props[5]

class SpecialCasing(list):
    def __init__(self, in_fname):
        list.__init__(self)
        print "Reading %s" % (in_fname)
        fp = open(in_fname, 'r')
        r0 = re.compile(r"[\r\n]*")
        r1 = re.compile(r'\s*;\s*')
        for line in fp.readlines():
            line = r0.sub("", line)
            if not line or line[0] == '#':
                continue
            self.append(SpecialCasingProps(r1.split(line)))
        self.sort(key = lambda cfp: int(cfp['Code'], 16))
        fp.close()

class CaseFoldingProps(dict): # string base
    def __init__(self, in_props):
        dict.__init__(self)
        self["Code"] = in_props[0].lower()
        self["Status"] = in_props[1]
        self["Mapping"] = in_props[2].lower()
        self["Comment"] = in_props[3]

class CaseFolding(list):
    def __init__(self, in_fname):
        list.__init__(self)
        print "Reading %s" % (in_fname)
        fp = open(in_fname, 'r')
        r0 = re.compile(r"[\r\n]*")
        r1 = re.compile(r'\s*;\s*')
        for line in fp.readlines():
            line = r0.sub("", line)
            if not line or line[0] == '#':
                continue
            self.append(CaseFoldingProps(r1.split(line)))
        self.sort(key = lambda cfp: int(cfp['Code'], 16))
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

def MakeLatin1Table(in_ud, in_key): # integer base
    table = [i for i in xrange(256)]
    for udp in in_ud:
        if udp[in_key]:
            c = int(udp["Code"], 16)
            if c >= 256:
                break
            table[c] = int(udp[in_key], 16)
    return table

def MakeFoldCaseLatin1Table(in_cf): # integer base
    table = [i for i in xrange(256)]
    for cfp in in_cf:
        if cfp["Status"] == 'C' or cfp["Status"] == 'S':
            c = int(cfp["Code"], 16)
            if c >= 256:
                break
            table[c] = int(cfp["Mapping"], 16)
    return table

def WriteLatin1Table(in_table, in_prefix, in_fp, in_perline):
    n = 0; s = "\nSII_ROM sii_wchar %sLatin1Table[256] = {" % (in_prefix)
    for cp in in_table:
        if cp >= 256:
            print "\tMSG : converted to non Latin1 [0x%04x,0x%04x]" % (n, cp)
        if n % in_perline == 0:
            s += "\n    "
        n += 1
        if n != len(in_table):
            s += "0x%04x," % (cp)
        else:
            s += "0x%04x\n};\n" % (cp)
    in_fp.write(s)
    return 256 * 2

def MakeSimpleData(in_ud, in_key):
    list0 = []; list1 = []
    for udp in in_ud:
        c = int(udp["Code"], 16)
        if c < 0x100:
            continue # skip Latin1
        if udp[in_key]:
            d = int(udp[in_key], 16)
            # in UnicodeData.txt, there is the bug that does not omit no conversion
            if c != d:
                if c < 0x10000:
                    list0.append([c, d])
                else:
                    list1.append([c, d])
    table0 = ChainingHashTable(list0)
    table0 = table0.Compress()
    return (table0, list0, list1) # table0: 0x0100...0xffff, list1: 0x10000...

def MakeFoldCaseSimpleData(in_cf):
    list0 = []; list1 = []
    for cfp in in_cf:
        c = int(cfp["Code"], 16)
        if c < 0x100:
            continue # skip Latin1
        if cfp["Status"] != 'C' and cfp["Status"] != 'S':
            continue
        if cfp["Mapping"]:
            d = int(cfp["Mapping"], 16)
            if c != d:
                if c < 0x10000:
                    list0.append([c, d])
                else:
                    list1.append([c, d])
    table0 = ChainingHashTable(list0)
    table0 = table0.Compress()
    return (table0, list0, list1) # table: 0x0100...0xffff, list1: 0x10000...

def WriteShimpleData(in_table, in_list, in_fp, in_prefix0, in_prefix1, in_perline):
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
    in_fp.write("\n/* %s */\n" % (in_table.ToStrPerform()))
    in_fp.write("#define %s_SIMPLE_HASH_SHIFT %d\n" % (in_prefix1, in_table.shift))
    in_fp.write("#define %s_SIMPLE_HASH_MASK 0x%04x\n" % (in_prefix1, in_table.mask))
    in_fp.write("SII_PRIVATE SII_ROM sii_uc_toctype_hash_cell %sSimpleHashTable[%d] = {" %\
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
    return bytes

def MakeSpecialCasingData(in_sc, in_key):
    list0 = []; list1 = []; list2 = []; list3 = []
    for scp in in_sc:
        if scp["Condition"] != "":
            list1.append((scp["Code"], scp[in_key], scp["Condition"], scp["Comment"]))
            continue
        if scp["Code"] == scp[in_key]:
            continue
        m = scp[in_key].split(' ')
        c = int(scp["Code"], 16)
        if c < 0x100:
            list2.append((scp["Code"], scp[in_key], scp["Comment"]))
        elif c < 0x10000:
            if len(m) == 2:
                list0.append([c, [int(m[0], 16), int(m[1], 16), 0]])
            elif len(m) == 3:
                list0.append([c, [int(m[0], 16), int(m[1], 16), int(m[2], 16)]])
        else:
            list3.append((scp["Code"], scp[in_key], scp["Comment"]))
    table0 = ChainingHashTable(list0)
    table0 = table0.Compress()
    return (table0, list0, list1, list2, list3)
    # table0:2or3chars, list1:with condition, list2:...0x00ff, list3:0x10000...

def MakeFoldCaseSpecialData(in_cf):
    list0 = []; list1 = []; list2 = []; list3 = []
    for cfp in in_cf:
        if cfp["Status"] == 'T':
            list1.append((cfp["Code"], cfp["Status"], cfp["Mapping"], cfp["Comment"]))
            continue
        if cfp["Status"] != 'F':
            continue
        m = cfp["Mapping"].split(' ')
        c = int(cfp["Code"], 16)
        if c < 0x100:
            list2.append((cfp["Code"], cfp["Mapping"], cfp["Comment"]))
        elif c < 0x10000:
            if len(m) == 2:
                list0.append([c, [int(m[0], 16), int(m[1], 16), 0]])
            elif len(m) == 3:
                list0.append([c, [int(m[0], 16), int(m[1], 16), int(m[2], 16)]])
        else:
            list3.append((cfp["Code"], cfp["Mapping"], cfp["Comment"]))
    table0 = ChainingHashTable(list0)
    table0 = table0.Compress()
    return (table0, list0, list1, list2, list3)
    # table0:2or3chars, list1:with condition, list2:...0x00ff, list3:0x10000...

def WriteSpecialData(in_table0, in_list1, in_list2, in_list3, in_fp, in_prefix0, in_prefix1, in_perline):
    bytes = 0
    print "\t%s" % (in_table0.ToStrPerform())
    list = in_table0.MakeLinearList()
    n = 0;  s_h = ""; s_d = ""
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
            data0 = cell[2][0]; data1 = cell[2][1]; data2 = cell[2][2]
        else:
            next = 2; sign = '-'; data0 = 0; data1 = 0; data2 = 0 
        if n != len(list):
            s_h += "{0x%04x,%s0x%04x}," % (cell[0], sign, next)
            s_d += "{0x%04x,0x%04x,0x%04x}," % (data0, data1, data2)
        else:
            s_h += "{0x%04x,%s0x%04x}" % (cell[0], sign, next)
            s_d += "{0x%04x,0x%04x,0x%04x}" % (data0, data1, data2)
    bytes += n * 10
    in_fp.write("\n/* %s */\n" % (in_table0.ToStrPerform()))
    in_fp.write("#define %s_SPECIAL_HASH_SHIFT %d\n" % (in_prefix1, in_table0.shift))
    in_fp.write("#define %s_SPECIAL_HASH_MASK 0x%04x\n" % (in_prefix1, in_table0.mask))
    in_fp.write("SII_PRIVATE SII_ROM sii_uc_toctype_hash_cell %sSpecialHashTable[%d] = {" %\
    (in_prefix0, in_table0.cells) + s_h + "\n};\n")
    in_fp.write("SII_PRIVATE SII_ROM sii_wchar %sSpecialDataTable[%d][3] = {" %\
    (in_prefix0, in_table0.cells) + s_d + "\n};\n")
    s = "/*\n    # Below(s) is under 0x0100\n"
    for sdp in in_list2:
        s += "    %s; %s; %s\n" % (sdp[0], sdp[1], sdp[2])
    s += "\n    # Below(s) is over 0xffff\n"
    for sdp in in_list3:
        s += "    %s; %s; %s\n" % (sdp[0], sdp[1], sdp[2])
    s += "\n    # Below(s) is with condition\n"
    for sdp in in_list1:
        s += "    %s; %s; %s; %s\n" % (sdp[0], sdp[1], sdp[2], sdp[3])
    in_fp.write(s + "*/\n")
    return bytes

def MakeWholeRangeTable(in_ud, in_sc, in_cf, in_full):
    list = []
    for udp in in_ud:
        if not (udp["Uppercase"] or udp["Lowercase"] or udp["Titlecase"]):
            continue
        c = int(udp["Code"], 16)
        if c > 0xffff:
            continue
        list.append(c)
    if in_full:
        for scp in in_sc:
            c = int(scp["Code"], 16)
            if c > 0xffff:
                continue
            list.append(c)
    for cfp in in_cf:
        c = int(cfp["Code"], 16)
        if c > 0xffff:
            continue
        if cfp["Status"] == 'C' or cfp["Status"] == 'S' or in_full:
            list.append(c)
    for c in xrange(0x100): # Latin1
        list.append(c)
    if in_full:
        for c in xrange(0xd800, 0xe000): # Surrogates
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

def WriteWholeRangeDefine(in_table, in_fp, in_prefix0, in_prefix1, in_max):
    in_fp.write("\n/* %s CodeWholeRange BEST10 */\n" % (in_prefix0))
    for i in xrange(len(in_table)):
        in_fp.write("#define %sLOW%d  0x%04x /* 0x%04x...0x%04x (%d chars) */\n" %\
        (in_prefix1, i + 1, in_table[i][0], in_table[i][0], in_table[i][1], in_table[i][2]))
        in_fp.write("#define %sHIGH%d 0x%04x\n" % (in_prefix1, i + 1, in_table[i][1]))
        if i + 1 >= in_max:
            break

def WriteWholeCheckDefine(in_fp):
    in_fp.write("""
#define SII_UC_TOCTYPE_WHOLE_CHECK0(mode, c) (sii_false)
#define SII_UC_TOCTYPE_WHOLE_CHECK1(mode, c)\\
    (SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)
#define SII_UC_TOCTYPE_WHOLE_CHECK2(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2))
#define SII_UC_TOCTYPE_WHOLE_CHECK3(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH3))
#define SII_UC_TOCTYPE_WHOLE_CHECK4(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH4))
#define SII_UC_TOCTYPE_WHOLE_CHECK5(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH5))
#define SII_UC_TOCTYPE_WHOLE_CHECK6(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH6))
#define SII_UC_TOCTYPE_WHOLE_CHECK7(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH6)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW7 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH7))
#define SII_UC_TOCTYPE_WHOLE_CHECK8(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH6)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW7 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH7)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW8 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH8))
#define SII_UC_TOCTYPE_WHOLE_CHECK9(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH6)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW7 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH7)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW8 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH8)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW9 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH9))
#define SII_UC_TOCTYPE_WHOLE_CHECK10(mode, c)\\
    ((SII_UC_TOCTYPE_WHOLE_##mode##_LOW1 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH1)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW2 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH2)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW3 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH3)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW4 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH4)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW5 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH5)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW6 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH6)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW7 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH7)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW8 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH8)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW9 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH9)\\
    || (SII_UC_TOCTYPE_WHOLE_##mode##_LOW10 <= (c) && (c) <= SII_UC_TOCTYPE_WHOLE_##mode##_HIGH10))
#define SII_UC_TOCTYPE_WHOLE_CHECK(mode, n, c) (SII_UC_TOCTYPE_WHOLE_CHECK##n(mode, (c)))
#define SII_UC_TOCTYPE_WHOLE_CHECK_X(mode, n, c) (SII_UC_TOCTYPE_WHOLE_CHECK(mode, n, (c)))
#define SII_UC_TOCTYPE_WHOLE_CHECK_SIMPLE(c)\\
    (SII_UC_TOCTYPE_WHOLE_CHECK_X(SIMPLE, SII_UC_TOCTYPE_CHECK_WHOLES_SIMPLE, (c)))
#define SII_UC_TOCTYPE_WHOLE_CHECK_FULL(c)\\
    (SII_UC_TOCTYPE_WHOLE_CHECK_X(FULL, SII_UC_TOCTYPE_CHECK_WHOLES_FULL, (c)))
""")

def WriteHashCellStruct(in_fp):
    in_fp.write("""
struct sii_uc_toctype_hash_cell_ {
    sii_wchar fKey;
    sii_short fNext;
};
typedef struct sii_uc_toctype_hash_cell_ sii_uc_toctype_hash_cell;
""")

def WriteHashSearchFunction(in_fp):
    in_fp.write("""
/* function */
#define sii_uc_toctype_compute_hash(c,s,m) ((((c)>>(s))^(c))&(m))
static sii_int
sii_uc_toctype_hash_search(sii_int in_c, SII_ROM sii_uc_toctype_hash_cell in_table[], sii_int in_shift, sii_int in_mask)
{
    sii_int i;
    i = sii_uc_toctype_compute_hash(in_c, in_shift, in_mask);
    do {
        if (in_c == in_table[i].fKey)
            return i;
        i = in_table[i].fNext;
    } while (i >= 0);
    return i;
}
""")

def CompareUnicodeData(in_uni_ud, in_sii_ud):
    print "\tLatin1"
    for key in ("Uppercase", "Lowercase", "Titlecase"):
        print "\t\t%s" % (key)
        uni_table = MakeLatin1Table(in_uni_ud, key)
        sii_table = MakeLatin1Table(in_sii_ud, key)
        if len(uni_table) != len(sii_table):
            print "\t\t\tERROR! : unmatch table size uni:%d, sii:%d" %\
            (len(uni_table), len(sii_table))
        for i in xrange(len(sii_table)):
            if uni_table[i] != sii_table[i]:
                print "\t\t\tERROR! : unmatch data (0x%04x uni:0x%04x, sii:0x%04x)" %\
                (i, uni_table[i], sii_table[i])
    print "\tnon Latin1"
    for key in ("Uppercase", "Lowercase", "Titlecase"):
        print "\t\t%s" % (key)
        uni_table0, uni_list0, uni_list1 = MakeSimpleData(in_uni_ud, key)
        sii_table0, sii_list0, sii_list1 = MakeSimpleData(in_sii_ud, key)
        for uni_list, sii_list in ((uni_list0, sii_list0), (uni_list1, sii_list1)):
            if len(uni_list) != len(sii_list):
                print "\t\t\tERROR! : unmatch list size uni:%d, sii:%d" %\
                (len(uni_list), len(sii_list))
            for i in xrange(len(sii_list)):
                if uni_list[i] != sii_list[i]:
                    print "\t\t\tERROR! : unmatch data (uni:0x%04x 0x%04x, sii:0x%04x 0x%04x)" %\
                    (uni_list[i][0], uni_list[i][1], sii_list[i][0], sii_list[i][1])

def CompareSpecialCasing(in_uni_sc, in_sii_sc):
    for key in ("Uppercase", "Lowercase", "Titlecase"):
        print "\t%s" % (key)
        uni_table0, uni_list0, uni_list1, uni_list2, uni_list3 =\
        MakeSpecialCasingData(in_uni_sc, key)
        sii_table0, sii_list0, sii_list1, sii_list2, sii_list3 =\
        MakeSpecialCasingData(in_sii_sc, key)
        print "\t\t2or3chars"
        if len(uni_list0) != len(sii_list0):
            print "\t\t\tERROR! : unmatch list size uni:%d, sii:%d" %\
            (len(uni_list0), len(sii_list0))
        for i in xrange(len(sii_list0)):
            if uni_list0[i] != sii_list0[i]:
                print "\t\t\tERROR! : unmatch data (uni:0x%04x[0x%04x,0x%04x,0x%04x] sii:0x%04x[0x%04x,0x%04x,0x%04x])" %\
                (uni_list0[i][0], uni_list0[i][1][0], uni_list0[i][1][1], uni_list0[i][1][2],\
                sii_list0[i][0], sii_list0[i][1][0], sii_list0[i][1][1], sii_list0[i][1][2])
        print "\t\tetc. (except conditional mapping)"
        for uni_list, sii_list in ((uni_list2, sii_list2), (uni_list3, sii_list3)):
            if len(uni_list) != len(sii_list):
                print "\t\t\tERROR! : unmatch list size uni:%d, sii:%d" %\
                (len(uni_list), len(sii_list))
            for i in xrange(len(sii_list)):
                if uni_list[i][0] != sii_list[i][0] or uni_list[i][1] != sii_list[i][1]:  
                    print "\t\t\tERROR! : unmatch data (uni:%s,%s sii:%s,%s)" %\
                    (uni_list[i][0], uni_list[i][1], sii_list[i][0], sii_list[i][1])

def CompareCaseFolding(in_uni_cf, in_sii_cf):
    print "\tLatin1"
    uni_table = MakeFoldCaseLatin1Table(in_uni_cf)
    sii_table = MakeFoldCaseLatin1Table(in_sii_cf)
    if len(uni_table) != len(sii_table):
        print "\t\t\tERROR! : unmatch table size uni:%d, sii:%d" %\
        (len(uni_table), len(sii_table))
    for i in xrange(len(sii_table)):
        if uni_table[i] != sii_table[i]:
            print "\t\t\tERROR! : unmatch data (0x%04x uni:0x%04x, sii:0x%04x)" %\
            (i, uni_table[i], sii_table[i])
    print "\tnon Latin1"
    uni_table0, uni_list0, uni_list1 = MakeFoldCaseSimpleData(in_uni_cf)
    sii_table0, sii_list0, sii_list1 = MakeFoldCaseSimpleData(in_sii_cf)
    for uni_list, sii_list in ((uni_list0, sii_list0), (uni_list1, sii_list1)):
        if len(uni_list) != len(sii_list):
            print "\t\t\tERROR! : unmatch list size uni:%d, sii:%d" %\
            (len(uni_list), len(sii_list))
        for i in xrange(len(sii_list)):
            if uni_list[i] != sii_list[i]:
                print "\t\t\tERROR! : unmatch data (uni:0x%04x 0x%04x, sii:0x%04x 0x%04x)" %\
                (uni_list[i][0], uni_list[i][1], sii_list[i][0], sii_list[i][1])
    print "\tSpecial case"
    uni_table0, uni_list0, uni_list1, uni_list2, uni_list3 =\
    MakeFoldCaseSpecialData(in_uni_cf)
    sii_table0, sii_list0, sii_list1, sii_list2, sii_list3 =\
    MakeFoldCaseSpecialData(in_sii_cf)
    print "\t\t2or3chars"
    if len(uni_list0) != len(sii_list0):
        print "\t\t\tERROR! : unmatch list size uni:%d, sii:%d" %\
        (len(uni_list0), len(sii_list0))
    for i in xrange(len(sii_list0)):
        if uni_list0[i] != sii_list0[i]:
            print "\t\t\tERROR! : unmatch data (uni:0x%04x[0x%04x,0x%04x,0x%04x] sii:0x%04x[0x%04x,0x%04x,0x%04x])" %\
            (uni_list0[i][0], uni_list0[i][1][0], uni_list0[i][1][1], uni_list0[i][1][2],\
            sii_list0[i][0], sii_list0[i][1][0], sii_list0[i][1][1], sii_list0[i][1][2])
    print "\t\tetc. (except conditional mapping)"
    for uni_list, sii_list in ((uni_list2, sii_list2), (uni_list3, sii_list3)):
        if len(uni_list) != len(sii_list):
            print "\t\t\tERROR! : unmatch list size uni:%d, sii:%d" %\
            (len(uni_list), len(sii_list))
        for i in xrange(len(sii_list)):
            if uni_list[i][0] != sii_list[i][0] or uni_list[i][1] != sii_list[i][1]:
                print "\t\t\tERROR! : unmatch data (uni:%s,%s sii:%s,%s)" %\
                (uni_list[i][0], uni_list[i][1], sii_list[i][0], sii_list[i][1])

def Generate(in_ud_fname, in_sc_fname, in_cf_fname, out_fname):
    ud = UnicodeData(in_ud_fname)
    sc = SpecialCasing(in_sc_fname)
    cf = CaseFolding(in_cf_fname)
    fp = open(out_fname, 'w')
    fp.write("/* DO NOT EDIT! This file is generated automatically by sii_uc_toctype.py. */\n")
    WriteHashCellStruct(fp)
    bytes = 0
    #
    # Latin1
    for key in ("Upper", "Lower", "Title"):
        print "Writing To%sLatin1Table" % (key)
        table = MakeLatin1Table(ud, key + "case")
        bytes += WriteLatin1Table(table, "cSiiUcTo" + key, fp, 128)
    #
    print "Writing ToFoldcaseLatin1Table"
    table = MakeFoldCaseLatin1Table(cf)
    bytes += WriteLatin1Table(table, "cSiiUcToFoldcase", fp, 128)
    #
    # non Latin1
    for key in ("Upper", "Lower", "Title"):
        print "Writing To%sSimpleData" % (key)
        table0, list0, list1 = MakeSimpleData(ud, key + "case")
        bytes += WriteShimpleData(table0, list1, fp, "cSiiUcTo" + key,\
        "SII_UC_TO" + key.upper(), 128)
        #
        print "Writing To%sSpecialCasingData" % (key)
        table0, list0, list1, list2, list3 = MakeSpecialCasingData(sc, key + "case")
        bytes += WriteSpecialData(table0, list1, list2, list3, fp, "cSiiUcTo" + key,\
        "SII_UC_TO" + key.upper(), 128)
    #
    print "Writing ToFoldcaseSimpleData"
    table0, list0, list1 = MakeFoldCaseSimpleData(cf)
    bytes += WriteShimpleData(table0, list1, fp, "cSiiUcToFoldcase", "SII_UC_TOFOLDCASE", 128)
    print "Writing ToFoldcaseSpecialData"
    table0, list0, list1, list2, list3 = MakeFoldCaseSpecialData(cf)
    bytes += WriteSpecialData(table0, list1, list2, list3, fp,\
    "cSiiUcToFoldcase", "SII_UC_TOFOLDCASE", 128)
    #
    print "total of table size is %.2f Kbytes" % ((bytes * 1.0) / 1024)
    fp.write("\n/* The total of table size is %.2f Kbytes */\n" % ((bytes * 1.0) / 1024))
    #
    # Whole
    print "Writing WholeRange Define BEST10"
    table0 = MakeWholeRangeTable(ud, sc, cf, 0)
    WriteWholeRangeDefine(table0, fp, "Simple", "SII_UC_TOCTYPE_WHOLE_SIMPLE_", 10)
    table0 = MakeWholeRangeTable(ud, sc, cf, 1)
    WriteWholeRangeDefine(table0, fp, "Full", "SII_UC_TOCTYPE_WHOLE_FULL_", 10)
    WriteWholeCheckDefine(fp)
    #
    WriteHashSearchFunction(fp)
    fp.close()
    print "All Done!"

def Check(in_uni_ud_fname, in_sii_ud_fname, in_uni_sc_fname, in_sii_sc_fname,\
in_uni_cf_fname, in_sii_cf_fname):
    uni_ud = UnicodeData(in_uni_ud_fname)
    uni_sc = SpecialCasing(in_uni_sc_fname)
    uni_cf = CaseFolding(in_uni_cf_fname)
    sii_ud = UnicodeData(in_sii_ud_fname)
    sii_sc = SpecialCasing(in_sii_sc_fname)
    sii_cf = CaseFolding(in_sii_cf_fname)
    #
    print "Comparing UnicodeData"
    CompareUnicodeData(uni_ud, sii_ud)
    print "Comparing SpecialCasing"
    CompareSpecialCasing(uni_sc, sii_sc)
    print "Comparing CaseFolding"
    CompareCaseFolding(uni_cf, sii_cf)
    #
    print "All Done!"

# MAIN

IN_DIR = "./"
UNICODEDATA_IN_FNAME = IN_DIR + "UnicodeData.txt"
SPECIALCASING_IN_FNAME = IN_DIR + "SpecialCasing.txt"
CASEFOLDING_IN_FNAME = IN_DIR + "CaseFolding.txt"
SII_UNICODEDATA_IN_FNAME = IN_DIR + "Sii_UnicodeData.txt"
SII_SPECIALCASING_IN_FNAME = IN_DIR + "Sii_SpecialCasing.txt"
SII_CASEFOLDING_IN_FNAME = IN_DIR + "Sii_CaseFolding.txt"

OUT_DIR = "./"
OUT_FNAME = OUT_DIR + "sii_uc_toctype.tbl"

optlist, args = getopt.getopt(sys.argv[1:], "cg", longopts=["check", "generate"])
if optlist:
    if optlist[0][0] in ("-g", "--generate"):
        Generate(UNICODEDATA_IN_FNAME, SPECIALCASING_IN_FNAME, CASEFOLDING_IN_FNAME, OUT_FNAME)
    elif optlist[0][0] in ("-c", "--check"):
        Check(UNICODEDATA_IN_FNAME, SII_UNICODEDATA_IN_FNAME,\
        SPECIALCASING_IN_FNAME, SII_SPECIALCASING_IN_FNAME,\
        CASEFOLDING_IN_FNAME, SII_CASEFOLDING_IN_FNAME)
else:
    print """Usage: sii_uc_toctype.py [option]
    -g, --generate
    -c, --check"""

