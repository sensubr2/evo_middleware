#! /usr/bin/env python
# -*- Indent-tabs-mode: nil; c-basic-offset: 4 -*-
# vim: set sw=4 et :
#
# Copyright(c) 2007-2009 ACCESS CO., LTD.
# All rights are reserved by ACCESS CO., LTD., whether the whole or
# part of the source code including any modifications.

import sys
import re


class CodeTemplate:
    block = None
    out = None

    re_var = re.compile("\$(?P<name>[^\$]+)\$")

    def __init__(self, in_out):
        self.out = in_out

    def replaceValues(self, line, data):
        pos = 0
        m = self.re_var.search(line)
        while m:
            valname = m.group('name')
            next_pos = m.end()
            self.out.write(line[pos:m.start()])
            self.out.write(str(data[valname]))
            pos = next_pos
            m = self.re_var.search(line, pos)
        self.out.write(line[pos:])

    def processBlock(self, block, data):
        for line in block[2:]:
            if isinstance(line, basestring):
                self.replaceValues(line, data)
            else:
                block = line
                block[0](block, data);

    def processFor(self, block, data):
        #print '___for'
        arg = block[1]
        if not data.has_key(arg):
            return
        if not isinstance(data[arg], list):
            print 'Illigal data type'
        for d in data[arg]:
            local = dict(data)
            local.update(d)
            self.processBlock(block, local)

    def processIf(self, block, data):
        #print '___if'
        arg = block[1]
        if data.has_key(arg):
            self.processBlock(block, data)

    def processCharTable(self, block, data):
        #print '___if'

        table = dict()

        re_exp = re.compile("\s*/\*\s*(?P<left>.+)\s*=\s*(?P<name>[0-9A-Za-z_]*)\s*\*/\s*\n")
        range_exp = re.compile("\[(?P<from>.)-(?P<to>.)\]")
        hexd_exp = re.compile("0x(?P<code>.{2})")
        expand_exp = re.compile("(?P<cmd>[A-Z][A-Z0-9_]+)")

        for line in block[2:]:
            m = re_exp.match(line)

            if m:
                left = m.group('left')
                name = m.group('name')
                left = left.rstrip()

                #print left + ' ' + name

                m_expand = expand_exp.match(left)
                m_range = range_exp.match(left)
                m_hexd = hexd_exp.match(left)

                if m_expand:
                    cmd = m_expand.group('cmd')
                    if cmd == 'DEFAULT':
                        for i in range(0, 128):
                            if not table.has_key(i):
                                table[i] = name
                    else:
                        if data.has_key(cmd):
                            for key in data[cmd].keys():
                                table[key] = name + str(data[cmd][key])
                        else:
                            throw()
                elif m_range:
                    r_from = m_range.group('from')
                    r_to = m_range.group('to')
                    for i in range(ord(r_from), ord(r_to)):
                        table[i] = name
                elif m_hexd:
                    code = m_hexd.group('code')
                    table[int(code, 16)] = name
                elif 1 == len(left):
                    table[ord(left)] = name
                else:
                    print 'error: Unknown left value: ' + left
        # Emit table
        keys = table.keys()
        keys.sort(lambda x, y: cmp(int(x), int(y)))
        for key in keys:
            self.out.write("\t" + table[key] + ",\n")

    def load(self, tmpl_file):
        f_tmpl = open(tmpl_file, 'r')
        ex = re.compile(ur"/\*\s*(?P<func>[A-Z_]+)\((?P<arg>[^\)]*)\)\s*\*/")
        block_stack = []
        current_block = [self.processBlock, '']

        for line in f_tmpl:
            m = ex.search(line)
            if m:
                l_func = m.group('func')
                l_arg = m.group('arg')
                if l_func == 'BEGIN_FOR':
                    new_block = [self.processFor, l_arg]
                    current_block.append(new_block)
                    block_stack.append(current_block)
                    current_block = new_block
                elif l_func == 'BEGIN_IF':
                    new_block = [self.processIf, l_arg]
                    current_block.append(new_block)
                    block_stack.append(current_block)
                    current_block = new_block
                elif l_func == 'BEGIN_CHAR_TABLE':
                    new_block = [self.processCharTable, l_arg]
                    current_block.append(new_block)
                    block_stack.append(current_block)
                    current_block = new_block
                elif l_func == 'END_FOR':
                    current_block = block_stack.pop()
                elif l_func == 'END_IF':
                    current_block = block_stack.pop()
                elif l_func == 'END_CHAR_TABLE':
                    current_block = block_stack.pop()
            else:
                current_block.append(line)
        self.block = current_block

    def apply(self, data):
        self.block[0](self.block, data);

def test() :
    filedata = []
    f_data = open('data.txt', 'r')
    for line in f_data:
        line = line.rstrip("\n")

        filedata.append(line)

    data = dict()
    data['a'] = []
    for d1 in filedata:
        data_a = dict()
        data_a['name'] = d1
        data_o = []
        for d2 in filedata:
            if d1 != d2:
                data_o.append(dict({'name': d2}))
        data_a['others'] = data_o
        if d1[0] == 'b':
            data_a['first_b'] = True
        data['a'].append(data_a)

    print data

    tmpl = CodeTemplate(sys.stdout)
    tmpl.load('template.c')
    #print tmpl_block
    tmpl.apply(data)

#test()
