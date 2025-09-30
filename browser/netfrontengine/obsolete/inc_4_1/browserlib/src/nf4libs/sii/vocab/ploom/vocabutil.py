#!/usr/bin/env python

#
# codegen.py for vocab
#
# Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
#

import sys, re, os, textwrap, cStringIO

class C:
    RE_WHITES = re.compile(r"\s+")
    RE_NAME =  re.compile(r"^([^(]+)(?:\((.*)\))?$")
    RE_HEX_ESCAPE = re.compile(r"^x\{([0-9a-fA-F]+)\}")
    FILL_WIDTH = 112

class G:
    CommandName = None
    CurrentFileName = None
    CurrentLineNo = 0

class FileReader(object):
    def __init__(self, filename):
        try:
            self.m_file = file(filename, "rU")
        except:
            print "%s: %s: No such file" % (G.CommandName, filename)
            sys.exit(1)
        self.m_state = 0
        self.m_waitfor = None
        self.m_lineno0 = 0
        self.m_lineno = 0
    def _readline_skipempty(self):
        """Returns the next line with trailing whitespaces stripped,
           skipping empty lines"""
        while True:
            line = self.m_file.readline()
            if not line:
                return line
            self.m_lineno0 += 1
            line = line.rstrip()
            #if line and not line.lstrip().startswith("#"):
            if line:
                return line
    def readline(self):
        while True:
            if self.m_state == 0:
                line = self._readline_skipempty()
                if not line:
                    return ""
                if line.lstrip().startswith("#"):
                    continue
                self.m_lineno = self.m_lineno0
                if line == "%{":
                    self.m_state = 2
                    self.m_waitfor = "%}"
                    return line
                if line == "%<":
                    self.m_state = 2
                    self.m_waitfor = "%>"
                    return line
                self.m_line_buffer = line
                self.m_state = 1
            elif self.m_state == 1:
                line = self._readline_skipempty()
                if not line:
                    self.m_state = 3
                    return self.m_line_buffer
                if line.lstrip().startswith("#"):
                    continue
                if line == "%{":
                    self.m_state = 4
                    return self.m_line_buffer
                if line == "%<":
                    self.m_state = 5
                    return self.m_line_buffer
                if not line[:1].isspace():
                    r = self.m_line_buffer
                    self.m_line_buffer = line
                    return r
                self.m_line_buffer = " ".join([self.m_line_buffer, line.lstrip()])
            elif self.m_state == 2:
                line = self._readline_skipempty()
                if not line:
                    error("Unexpected end of file.")
                if line == self.m_waitfor:
                    self.m_state = 0
                self.m_lineno = self.m_lineno0
                return line
            elif self.m_state == 3:
                return ""
            elif self.m_state == 4:
                self.m_state = 2
                self.m_waitfor = "%}"
                self.m_lineno = self.m_lineno0
                return "%{"
            elif self.m_state == 5:
                self.m_state = 2
                self.m_waitfor = "%>"
                self.m_lineno = self.m_lineno0
                return "%<"

class VocabEntry(object):
    def __init__(self, vocab_maker):
        self.m_vocab_maker = vocab_maker
        self.m_name_identifier = None
        self.m_name_value = []
        self.m_name_value_len = 0
        self.m_entry_value = None
        self.m_offset_in_name_array = -1
        self.m_hash_code = 0
        self.m_hash_next = -1
    def set_name(self, name):
        match = C.RE_NAME.match(name)
        if not match:
            error("%s: incorrect name" % name)
        names = match.groups()
        self.m_name_identifier = names[0]
        if names[1] != None:
            self._parse_name(names[1])
        else:
            self._parse_name(names[0])
        self._calc_hash_code()
    def set_value(self, value):
        self.m_entry_value = value
    def set_offset_in_name_array(self, offset):
        self.m_offset_in_name_array = offset
    def _parse_name(self, name):
        n = len(name)
        i = 0
        while i < n:
            c = name[i]
            if c == "\\" and (i + 1) < n:
                match = C.RE_HEX_ESCAPE.match(name[i + 1:])
                if match:
                    self.m_name_value.append(int(match.group(1), 16))
                    i += len(match.group(0)) + 1
                    continue
                cc = name[i + 1]
                if cc == "\\":
                    self.m_name_value.append(ord(cc))
                    i += 2
                    continue
            self.m_name_value.append(ord(c))
            i += 1
        self.m_name_value_len = len(self.m_name_value)
    def _calc_hash_code(self):
        # Case-insensitive is effective only within ASCII. For details, see sii_vocab.c
        h = 0x811c9dc5 # SII_FNV1A32HASH_OFFSET_BASIS
        for i in self.m_name_value:
            if not self.m_vocab_maker.m_case_sensitive and i < 128:
                i = ord(chr(i).lower())
            h = h ^ i;
            h = h * 0x01000193; # SII_FNV1A32HASH_PRIME
            h = h & 0x7fffffff; # limit in the range of positive 32bits integer.
        self.m_hash_code = h & 0x7fffffff

class VocabMaker(object):
    def __init__(self):
        self.m_voc_filename = None
        self.m_signature = ""
        self.m_c_filename = None
        self.m_h_filename = None
        self.m_c_usercode_list = []
        self.m_h_usercode_list = []
        self.m_omit_name_terminator = False
        self.m_wchar_type = False
        self.m_generate_offlen_table = True
        self.m_generate_vocab_dict = True
        self.m_case_sensitive = False
        self.m_entry_type = None
        self.m_entry_list = []
        self.m_hash_table_size_mag = 2.0
        self.m_optimize_matching_only = True
        self.m_hash_table = []
        self.m_header_path = "sii"
    def parse_file(self, filename):
        self.m_voc_filename = filename
        G.CurrentFileName = filename
        reader = FileReader(filename)
        state = 0
        off = 0
        while True:
            line = reader.readline()
            if not line:
                break
            G.CurrentLineNo = reader.m_lineno
            if state == 0 and line == "%{":
                state = 1
            elif state == 1 and line == "%}":
                state = 0
            elif state == 0 and line == "%<":
                state = 2
            elif state == 2 and line == "%>":
                state = 0
            elif state == 0 and line[0] == "%":
                self._parse_command(line)
            else:
                if state == 0:
                    lst = C.RE_WHITES.split(line, 1)
                    e = VocabEntry(self)
                    e.set_name(lst[0])
                    if len(lst) == 2:
                        e.set_value(lst[1])
                    e.set_offset_in_name_array(off)
                    off += e.m_name_value_len
                    if not self.m_omit_name_terminator:
                        off += 1
                    # Check duplicated name identifier and value.
                    for ee in self.m_entry_list:
                        if e.m_name_identifier == ee.m_name_identifier:
                            error("%s: Duplicate name identifier" % (e.m_name_identifier))
                        if e.m_name_value == ee.m_name_value:
                            error("%s: Duplicate name value" % (e.m_name_identifier))
                    self.m_entry_list.append(e)
                elif state == 1:
                    self.m_c_usercode_list.append(line)
                elif state == 2:
                    self.m_h_usercode_list.append(line)
        if self.m_generate_vocab_dict:
            self.m_generate_offlen_table = True
        self._postprocess()
    def _parse_command(self, line):
        command_list = C.RE_WHITES.split(line)
        command = command_list[0]
        if command == "%signature":
            self.m_signature = command_list[1]
        elif command == "%entry-type":
            self.m_entry_type = command_list[1]
        elif command == "%hash-case":
            if command_list[1] == "sensitive":
                self.m_case_sensitive = True
            elif command_list[1] == "insensitive":
                self.m_case_sensitive = False
            else:
                error("%%hash-case %s: wrong argument" % command_list[1])
        elif command == "%character-type":
            if command_list[1] == "wchar":
                self.m_wchar_type = True
            elif command_list[1] == "char":
                self.m_wchar_type = False
            else:
                error("%%string-type %s: wrong argument" % command_list[1])
        elif command == "%omit-name-terminator":
            self.m_omit_name_terminator = yesno(command_list[1])
        elif command == "%optimize-matching-only":
            self.m_optimize_matching_only = yesno(command_list[1])
        elif command == "%generate-offlen-table":
            self.m_generate_offlen_table = yesno(command_list[1])
        elif command == "%generate-vocab-dict":
            self.m_generate_vocab_dict = yesno(command_list[1])
        elif command == "%hash-table-size-mag":
            self.m_hash_table_size_mag = float(command_list[1])
        elif command == "%header-path":
            self.m_header_path = command_list[1]
    def _postprocess(self):
        self._make_hash_table()
        dir = os.path.dirname(self.m_voc_filename)
        if (len(dir) == 0):
            dir = "."
        self.m_c_filename = "%s/sii_vocab_%s.c" % (dir, self.m_signature.lower())
        self.m_h_filename = "%s/../include/%s/vocab_%s.h" % (dir, self.m_header_path, self.m_signature.lower())
    def dump_id_enum(self, out):
        if not self.m_generate_offlen_table:
            return
        first = True
        out.write("sii_enum(SII_EVCID_%s) {\n" % self.m_signature)
        text = cStringIO.StringIO()
        for e in self.m_entry_list:
            text.write("SII_VCID_" + self.m_signature + "_" + e.m_name_identifier)
            if first:
                text.write(" = 0")
                first = False
            text.write(", ")
        text.write("SII_VCID_" + self.m_signature + "_ENUMS")
        out.write(fill(text.getvalue()))
        out.write("\n};\n\n")
    def _dump_name_array(self, out):
        text = cStringIO.StringIO()
        for e in self.m_entry_list:
            for i in e.m_name_value:
                text.write("%d, " % i)
            if not self.m_omit_name_terminator:
                text.write("0, ")
        out.write("{\n")
        out.write(fill(text.getvalue()[:-2]))
        out.write("\n};\n")
    def dump_name_array_a(self, out):
        if self.m_wchar_type:
            out.write("SII_ROM sii_wchar cSii_VocabName_%s[SII_VCOFF_%s] = " % (self.m_signature, self.m_signature))
        else:
            out.write("SII_ROM sii_char cSii_VocabName_%s[SII_VCOFF_%s] = " % (self.m_signature, self.m_signature))
        self._dump_name_array(out)
        out.write("\n")
    def dump_name_accessor_by_define(self, out):
        if self.m_wchar_type:
            out.write("#define SII_VCNAM_%s0 sii_const_cast(sii_wchar *, cSii_VocabName_%s)\n" % (self.m_signature, self.m_signature))
        else:
            out.write("#define SII_VCNAM_%s0 sii_const_cast(sii_char *, cSii_VocabName_%s)\n" % (self.m_signature, self.m_signature))
        for e in self.m_entry_list:
            out.write("#define SII_VCNAM_%s_%s (SII_VCNAM_%s0 + %d)\n" % (self.m_signature, e.m_name_identifier, self.m_signature, e.m_offset_in_name_array))
            out.write("#define SII_VCLEN_%s_%s %d\n" % (self.m_signature, e.m_name_identifier, e.m_name_value_len))
        total_len = self.m_entry_list[-1].m_offset_in_name_array + self.m_entry_list[-1].m_name_value_len
        if not self.m_omit_name_terminator:
            total_len += 1
        out.write("#define SII_VCOFF_%s %d\n" % (self.m_signature, total_len))
        if self.m_wchar_type:
            out.write("extern SII_ROM sii_wchar cSii_VocabName_%s[SII_VCOFF_%s];\n" % (self.m_signature, self.m_signature))
        else:
            out.write("extern SII_ROM sii_char cSii_VocabName_%s[SII_VCOFF_%s];\n" % (self.m_signature, self.m_signature))
        out.write("\n")
    def dump_name_accessor_by_enumeration(self, out):
        if not self.m_generate_offlen_table:
            return
        out.write("extern SII_ROM FVocabOffLen cSii_VocabOffLen_%s[SII_VCID_%s_ENUMS];\n" % (self.m_signature, self.m_signature))
        out.write("#define %s_Name(id) (SII_VCNAM_%s0 + cSii_VocabOffLen_%s[(id)].off)\n" % (self.m_entry_type, self.m_signature, self.m_signature))
        out.write("#define %s_NameLen(id) cSii_VocabOffLen_%s[(id)].len\n" % (self.m_entry_type, self.m_signature))
        out.write("\n")
    def dump_name_accessor_by_dictionary(self, out):
        if not self.m_generate_vocab_dict:
            return
        out.write("extern SII_ROM FVocabulary cSii_Vocabulary_%s;\n" % (self.m_signature))
        if self.m_wchar_type:
            if self.m_case_sensitive:
                out.write("#define %s_FindSS(s, slen) sii_down_cast(%s *, FVocabularyW_CaseFindSS(&cSii_Vocabulary_%s, (s), (slen)))\n" % (self.m_entry_type, self.m_entry_type, self.m_signature))
            else:
                out.write("#define %s_FindSS(s, slen) sii_down_cast(%s *, FVocabularyW_FindSS(&cSii_Vocabulary_%s, (s), (slen)))\n" % (self.m_entry_type, self.m_entry_type, self.m_signature))
                out.write("#define %s_CaseFindSS(s, slen) sii_down_cast(%s *, FVocabularyW_FindSS_CaseX(&cSii_Vocabulary_%s, (s), (slen)))\n" % (self.m_entry_type, self.m_entry_type, self.m_signature))
        else:
            if self.m_case_sensitive:
                out.write("#define %s_FindSS(s, slen) sii_down_cast(%s *, FVocabulary_CaseFindSS(&cSii_Vocabulary_%s, (s), (slen)))\n" % (self.m_entry_type, self.m_entry_type, self.m_signature))
            else:
                out.write("#define %s_FindSS(s, slen) sii_down_cast(%s *, FVocabulary_FindSS(&cSii_Vocabulary_%s, (s), (slen)))\n" % (self.m_entry_type, self.m_entry_type, self.m_signature))
                out.write("#define %s_CaseFindSS(s, slen) sii_down_cast(%s *, FVocabulary_FindSS_CaseX(&cSii_Vocabulary_%s, (s), (slen)))\n" % (self.m_entry_type, self.m_entry_type, self.m_signature))
        out.write("extern SII_ROM %s cSii_VocabEntry_%s[SII_VCID_%s_ENUMS];\n" % (self.m_entry_type, self.m_signature, self.m_signature))
        out.write("#define %s_Info(id) sii_const_cast(%s *, &cSii_VocabEntry_%s[(id)])\n" % (self.m_entry_type, self.m_entry_type, self.m_signature))
        out.write("#define %s_ID(ve) ((ve) - cSii_VocabEntry_%s)\n" % (self.m_entry_type, self.m_signature))
        out.write("\n")
    def _make_hash_tableX(self, table_size):
        self.m_hash_table = [-1] * table_size
        slot_entries_list = [1] * table_size
        for i, e in enumerate(self.m_entry_list):
            slot = e.m_hash_code % table_size
            e.m_hash_next = self.m_hash_table[slot]
            if self.m_hash_table[slot] != -1:
                slot_entries_list[slot] += 1
            self.m_hash_table[slot] = i
        if self.m_optimize_matching_only:
            matching_slots = 0
            arithmetic_mean = 0.0
            for slot in xrange(0, table_size):
                if self.m_hash_table[slot] != -1:
                    matching_slots += 1
                    arithmetic_mean += slot_entries_list[slot]
            arithmetic_mean /= matching_slots
            population_variance = 0.0
            for slot in xrange(0, table_size):
                if self.m_hash_table[slot] != -1:
                    population_variance += pow(float(slot_entries_list[slot]) - arithmetic_mean, 2.0)
            population_variance /= matching_slots
        else:
            arithmetic_mean = float(sum(slot_entries_list)) / table_size
            population_variance = 0.0
            for x in slot_entries_list:
                population_variance += pow(float(x) - arithmetic_mean, 2.0)
            population_variance /= table_size
        return (arithmetic_mean, population_variance)
    def _make_hash_table(self):
        entries = len(self.m_entry_list)
        size_limit = int(entries * self.m_hash_table_size_mag) + 1
        best_size = 1
        best_arithmetic_mean = float(entries)
        best_population_variance = 0.0
        for size in xrange(2, size_limit):
            arithmetic_mean, population_variance = self._make_hash_tableX(size)
            #print size, arithmetic_mean, population_variance
            if (arithmetic_mean < best_arithmetic_mean) or (arithmetic_mean == best_arithmetic_mean and population_variance < best_population_variance):
                best_size = size
                best_arithmetic_mean = arithmetic_mean
                best_population_variance = population_variance
        #print "entries = %d, size = %d, arithmetic_mean = %f, population_variance = %f" % (entries, best_size, best_arithmetic_mean, best_population_variance)
        self._make_hash_tableX(best_size)
    def dump_offlen(self, out):
        if not self.m_generate_offlen_table:
            return
        out.write("SII_ROM FVocabOffLen cSii_VocabOffLen_%s[SII_VCID_%s_ENUMS] = {\n" % (self.m_signature, self.m_signature))
        text = cStringIO.StringIO()
        for e in self.m_entry_list:
            text.write("{%d, %d}, " % (e.m_offset_in_name_array, e.m_name_value_len))
        out.write(fill(text.getvalue()[:-2]))
        out.write("\n};\n\n")
    def dump_entry(self, out):
        if not self.m_generate_vocab_dict:
            return
        out.write("SII_ROM %s cSii_VocabEntry_%s[SII_VCID_%s_ENUMS] = {\n" % (self.m_entry_type, self.m_signature, self.m_signature))
        text = cStringIO.StringIO()
        for e in self.m_entry_list:
            if e.m_entry_value:
                text.write("    { { %d, %d }, %s },\n" % (e.m_hash_code, e.m_hash_next, e.m_entry_value))
            else:
                text.write("    { { %d, %d }, },\n" % (e.m_hash_code, e.m_hash_next))
        out.write(text.getvalue()[:-2])
        out.write("\n};\n\n")
    def dump_hash_table(self, out):
        if not self.m_generate_vocab_dict:
            return
        out.write("SII_PRIVATE SII_ROM sii_short cSii_VocabHashTable_%s[%d] = {\n" % (self.m_signature, len(self.m_hash_table)))
        text = cStringIO.StringIO()
        for n in self.m_hash_table:
            text.write("%d, " % n)
        out.write(fill(text.getvalue()[:-2]))
        out.write("\n};\n\n")
    def dump_h_prologue(self, out):
        out.write("""/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

""");
        out.write("#ifndef SII_VOCAB_%s_H\n" % self.m_signature)
        out.write("#define SII_VOCAB_%s_H\n\n" % self.m_signature)
        out.write("#ifndef SII_VOCAB_H\n")
        out.write("#include <sii/vocab.h>\n")
        out.write("#endif\n\n")
        out.write("SII_BEGIN_C_LINKAGE\n\n")
    def dump_h_epilogue(self, out):
        out.write("SII_END_C_LINKAGE\n\n")
        out.write("#endif\n")
    def dump_c_prologue(self, out):
        out.write("""/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et ro noma :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

""");
        out.write("#include <sii/vocab.h>\n")
        out.write("#include <%s/%s>\n" % (self.m_header_path, os.path.basename(self.m_h_filename)))
        out.write("\n")
    def dump_c_usercode(self, out):
        for line in self.m_c_usercode_list:
            out.write("%s\n" % line)
        out.write("\n")
    def dump_h_usercode(self, out):
        for line in self.m_h_usercode_list:
            out.write("%s\n" % line)
        out.write("\n")
    def dump_vocabulary(self, out):
        if not self.m_generate_vocab_dict:
            return
        out.write("SII_ROM FVocabulary cSii_Vocabulary_%s = {\n" % (self.m_signature))
        text = cStringIO.StringIO()
        text.write("%d, sii_sizeof(%s), cSii_VocabName_%s, cSii_VocabOffLen_%s, cSii_VocabEntry_%s, cSii_VocabHashTable_%s\n" % (len(self.m_hash_table), self.m_entry_type, self.m_signature, self.m_signature, self.m_signature, self.m_signature))
        out.write(fill(text.getvalue()))
        out.write("\n};\n\n")

def main(*argv):
    G.CommandName = os.path.basename(argv[0])
    if len(argv) != 2:
        usage()
    voc_filename = argv[1]
    maker = VocabMaker()
    maker.parse_file(voc_filename)
    h_file = file(maker.m_h_filename, "wt")
    c_file = file(maker.m_c_filename, "wt")
    maker.dump_h_prologue(h_file)
    maker.dump_name_accessor_by_define(h_file)
    maker.dump_id_enum(h_file)
    maker.dump_name_accessor_by_enumeration(h_file)
    maker.dump_h_usercode(h_file)
    maker.dump_name_accessor_by_dictionary(h_file)
    maker.dump_h_epilogue(h_file)
    maker.dump_c_prologue(c_file)
    maker.dump_c_usercode(c_file)
    maker.dump_name_array_a(c_file)
    maker.dump_offlen(c_file)
    maker.dump_entry(c_file)
    maker.dump_hash_table(c_file)
    maker.dump_vocabulary(c_file)

def usage():
    print "Usage: %s file" % G.CommandName
    sys.exit(2)

def error(msg):
    print "%s: %s (%d): %s" % (G.CommandName, os.path.basename(G.CurrentFileName), G.CurrentLineNo, msg)
    sys.exit(1)

def fill(text):
    return textwrap.fill(text, width = C.FILL_WIDTH, initial_indent = '    ', subsequent_indent = '    ', break_long_words = False)

def yesno(s):
    if s == "yes" or s == "1" or s.lower() == "true":
        return True
    elif s == "no" or s == "0" or s.lower() == "false":
        return False
    error("%s: wrong yes/no" % s)
