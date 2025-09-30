# -*- indent-tabs-mode: nil; c-basic-offset: 4-*-
# vim: set sw=4 et :

import os, re, sys

#jsshell_cmd = r'..\..\jscli\out\jsshell.exe'
jsshell_cmd = os.path.join("..", "..", "..", "..", "applications", "jsshell", "out", "jsshell")
jsshell_opt = r'--js-dump-tree --js-parse-only'


def process(id, src, dump):
    r = re.compile(ur'^(?P<tab> *)type = \d+ \((?P<node>[A-Z_]+)\)( (?P<token>\w+)=\[(?P<value>[^\]]*)\])?', re.M)
    print 'SII_T(\"' + formatString(src.strip()) + '\")'
    print 'testFAstNode ast_' + id + '[] = {'
    for m in r.finditer(dump):
        tab = m.group('tab')
        node = m.group('node')
        token = m.group('token')
        value = m.group('value')

        depth = str(len(tab) / 2)

        value_str = None
        value_num = None

        if token == 'IDENT' or token == 'STRING':
            value_str = 'SII_T(\"' + formatString(value) + '\")'
        elif token == 'NUMBER':
            value_num = value

        if value_str:
            print '    {jsFSyntaxNode_TYPE_' + node + ', ' + depth + ', ' + value_str + ', 0},'
        elif value_num:
            print '    {jsFSyntaxNode_TYPE_' + node + ', ' + depth + ', sii_nil, ' + value_num + '},'
        else:
            print '    {jsFSyntaxNode_TYPE_' + node + ', ' + depth + ', sii_nil, 0},'
    print '};'

def formatString(str):
    str = re.compile(r'\\').sub(r'\\\\', str)
    str = re.compile('\r').sub(r'\\r', str)
    str = re.compile('\n').sub(r'\\n', str)
    str = re.compile('\t').sub(r'\\t', str)
    str = re.compile('\"').sub(r'\\"', str)
    return str

def main(argv):
    if (len(argv) != 2):
        print 'Usage: jsparser-y_testgen.py <js_file>'
        print 'ex. python jsparser-y_testgen.py 01.js'
        print '  HOWTO: Adding unit test case to jsparser-y'
        print '  1) Build jsshell'
        print '  2) Create js file of test case'
        print '  3) Run this script with the js file'
        print '  4) Copy printed code to test.c'
        quit()

    jsfile = sys.argv[1]

    f = open(jsfile)
    if not f:
        print 'Error: js file open failed.'
        quit()
    src = ''.join(f.readlines())
    f.close()

    testid = os.path.splitext(os.path.basename(jsfile))[0]

    cmd = jsshell_cmd + ' ' + jsshell_opt + ' ' + jsfile
    f = os.popen(cmd, 'r')
    if not f:
        print 'Error: jsshell pipe open failed.'
        quit()
    dump_lines = f.readlines()
    ret = f.close()
    if not ret:
        dump = ''.join(dump_lines)
        process(testid, src, dump)
    else:
        print dump_lines
        print 'Error: running jsshell failed.'
        quit()

main(sys.argv)
quit()
