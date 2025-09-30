#!/usr/bin/env python

#
# codegen.py for unicode
#
# Copyright(c) 2009 ACCESS CO., LTD.
# All rights are reserved by ACCESS CO., LTD., whether the whole or
# part of the source code including any modifications.

import sys, os


if __name__ == "__main__":
    updir = '../'
    ploom_top = ''
    while True:
        if (os.path.exists(ploom_top + 'nflibs')):
            break
        ploom_top += updir
    unicode_src = ploom_top + 'nflibs/sii/unicode/src'

    cur_path = os.getcwd()
    os.chdir(unicode_src)

    py_files = []

    for root, dirs, files in os.walk('./'):
        for filename in files:
            if (filename.endswith('.py')):
                py_files.append(filename)

    for py_file in py_files:
        print '\nScript file: ' + py_file
        os.system('python ' + py_file + ' -g')

    os.chdir(cur_path)

