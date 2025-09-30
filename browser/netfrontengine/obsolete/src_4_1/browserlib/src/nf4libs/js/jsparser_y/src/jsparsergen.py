#! /usr/bin/env python
# -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
# vim: set sw=4 et :
#
# Copyright(c) 2008-2010 ACCESS CO., LTD. All rights reserved.
#

import sys, re

re_yyparse = re.compile(r'([^\n]+\n)+yyparse \(void((.*\n)*).*return.*yyresult.*;\n}', re.M)
re_yyparse_switch = re.compile(r'yyreduce:(.*\n)*(?P<switch>\s*switch(.*\n)*.*default:\s*break;\n\s*}\n)', re.M)
re_copyright = re.compile(r'^([\s\n]*/\*[^\*]+\*/){1,5}', re.M)

def strip_yyparse(src):
    m = re_yyparse.search(src)
    yyparse = src[m.start():m.end()]
    return [src[:m.start()], yyparse, src[m.end():]]

def strip_switch(yyparse):
    m = re_yyparse_switch.search(yyparse)
    switch = m.group('switch')
    return switch

def strip_copyright(src):
    m = re_copyright.search(src)
    return src[m.end():]

def main():
    if not len(sys.argv) == 4:
        print 'usage: ' + sys.argv[0] + ' in.c template.c out.c'
        return 1
    src_file = sys.argv[1]
    tmpl_file = sys.argv[2]
    out_file = sys.argv[3]

    # read bison generated file
    f = open(src_file, 'r')
    src = f.read()
    f.close()
    # read epy template file
    f = open(tmpl_file, 'r')
    tmpl = f.read()
    f.close()

    srcl = strip_yyparse(src)
    yyp_switch = strip_switch(srcl[1])

    bison_header = srcl[0]
    bison_header = strip_copyright(bison_header)
    bison_switch = yyp_switch
    bison_footer = srcl[2]
    result = tmpl
    result = result.replace('%bison_header%', bison_header)
    result = result.replace('%bison_switch%', bison_switch)
    result = result.replace('%bison_footer%', bison_footer)

    # write file
    f = open(out_file, 'w')
    src = f.write(result)
    f.close()

if __name__ == '__main__':
  main()
