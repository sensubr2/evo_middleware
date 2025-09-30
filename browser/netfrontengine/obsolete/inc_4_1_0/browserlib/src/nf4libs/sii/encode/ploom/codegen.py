#!/usr/bin/env python

#
# codegen.py for encode
#
# Copyright(c) 2009 ACCESS CO., LTD.
# All rights are reserved by ACCESS CO., LTD., whether the whole or
# part of the source code including any modifications.

import sys, os


if __name__ == "__main__":

    ######## if need to run, comment out follow two lines. ########
    print 'Currently need not run encode/ploom/codegen.py'
    sys.exit(0)
    ###############################################################

    updir = '../'
    ploom_top = ''
    while True:
        if (os.path.exists(ploom_top + 'nflibs')):
            break
        ploom_top += updir
    encode_src = ploom_top + 'nflibs/sii/encode/src'

    cur_path = os.getcwd()
    os.chdir(encode_src)

    py_files = []

    for root, dirs, files in os.walk('./'):
        for filename in files:
            if (filename.endswith('.py')):
                py_files.append(filename)

    for py_file in py_files:
        print '\nScript file: ' + py_file
        os.system('python ' + py_file)

    os.chdir(cur_path)

