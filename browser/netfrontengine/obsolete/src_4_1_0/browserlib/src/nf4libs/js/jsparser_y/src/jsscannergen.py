#! /usr/bin/env python
# -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
# vim: set sw=4 et :
#
# Copyright(c) 2007-2009 ACCESS CO., LTD.
# All rights are reserved by ACCESS CO., LTD., whether the whole or
# part of the source code including any modifications.

import sys
import re
import codetemplate


# keywords must be sorted.
class TableBuilder:
    parse_tree = dict()
    state_list = None

    def load(self, fname):
        is_operator = False
        f = open(fname, 'r')

        for line in f:
            kw = line.rstrip('\n')

            if '' == kw:
                continue

            block_re = re.compile(r"\[(?P<block_name>[^\]]+)\]");
            block_m = block_re.match(line)
            if block_m:
                if block_m.group('block_name') == 'operators':
                    is_operator = True;
                else:
                    is_operator = False;

            exp_re = re.compile(r"((?P<expression>[^\"]\S+[^\"])|\"(?P<token>\S+)\")\s+(?P<action>.+)")
            m = exp_re.match(line)
            if m:
                exp = m.group('expression')
                token = m.group('token')
                action = m.group('action')
                if token:
                    self.append_token_to_tree(token, action, is_operator)
        #print self.parse_tree

        state_list = self.tree_to_state_list(self.parse_tree)
        #for s in state_list:
        #    print s
        self.state_list = state_list

    def append_token_to_tree(self, token, action, is_operator):
        tree = self.parse_tree
        for i in range(0, len(token) + 1):
            if i < len(token):
                ch = token[i]

                if not tree.has_key(ch):
                    tree[ch] = dict({'is_operator':is_operator,
                                     'matching':[]})

                tree[ch]['matching'].append(dict({'name':token, 'index':i}))
            else:
                ch = '\0'

                if not tree.has_key(ch):
                    tree[ch] = action

            tree = tree[ch]

    def tree_to_state_list(self, tree):
        state_list = []
        self.tree_to_state_list_recurse(tree, state_list, [0])
        state_list.sort(lambda x, y: cmp(int(x['id']), int(y['id'])))
        return state_list

    def tree_to_state_list_recurse(self, tree, list, state_id):
        id = state_id[0]
        state = dict({'id':id})
        state_id[0] = state_id[0] + 1
        
        tree['id'] = state_id[0]
        next_chars = []
        has_next = False
        for next_ch in tree.keys():
            if len(next_ch) != 1:
                continue

            has_next = True

            if '\0' == next_ch:
                continue

            next = dict()
            child_id = self.tree_to_state_list_recurse(tree[next_ch], list, state_id)
            next['next_ch'] = next_ch
            next['next_state'] = child_id
            next_chars.append(next)

        if len(next_chars) > 0:
            state['next_chars'] = next_chars

        if tree.has_key('\0'):
            state['action'] = tree['\0']
        else:
            state['no_action'] = True

        if tree.has_key('is_operator') and tree['is_operator']:
            state['is_operator'] = True
        else:
            state['is_not_operator'] = True

        if tree.has_key('matching'):
            state['matching'] = tree['matching']

        list.append(state)
        return id

def main():
    if len(sys.argv) < 3:
        sys.stderr.write('usage: jsscannergen <in.l> <in.tmpl>...')
        return 1

    lexfile = sys.argv[1]

    table_builder = TableBuilder()
    table_builder.load(lexfile)

    data = dict()

    data['state0'] = [table_builder.state_list[0]]
    data['states'] = table_builder.state_list[1:]
    data['quatation'] = [dict({'name':'Double', 'quat':"\""}),
                         dict({'name':'Single', 'quat':'\''})]

    data['singleescape'] = [dict({'escape':'b', 'hexcode':'08'}),
                            dict({'escape':'t', 'hexcode':'09'}),
                            dict({'escape':'n', 'hexcode':'0A'}),
                            dict({'escape':'v', 'hexcode':'0B'}),
                            dict({'escape':'f', 'hexcode':'0C'}),
                            dict({'escape':'r', 'hexcode':'0D'})]

    data['unicodeescape'] = [dict({'current':2, 'next':3}),
                             dict({'current':3, 'next':4}),
                             dict({'current':4, 'next':''})]

    for tmplfile in sys.argv[2:]:
        outfile = tmplfile[0:len(tmplfile) - 5]
        out = open(outfile, 'w')
        ct = codetemplate.CodeTemplate(out)
        ct.load(tmplfile)
        ct.apply(data)
        out.close()

    return 0

main()
exit()

