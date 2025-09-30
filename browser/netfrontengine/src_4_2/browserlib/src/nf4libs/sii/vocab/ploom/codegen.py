#!/usr/bin/env python

#
# codegen.py for vocab
#
# Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
#

import sys, re, os, textwrap, cStringIO
sys.path.append("..")
from vocabutil import *

if __name__ == "__main__":
    updir = '../'
    ploom_top = ''
    while True:
        if (os.path.exists(ploom_top + 'nflibs')):
            break
        ploom_top += updir
    nflibs_top = ploom_top + 'nflibs'

    voc_files = []

    for root, dirs, files in os.walk(nflibs_top):
        for filename in files:
            if (filename.endswith('.voc')):
                voc_file = os.path.abspath(root + '/' + filename)
                voc_files.append(voc_file)

    for voc_file in voc_files:
        print voc_file
        sys.argv.append( voc_file )
        main(*sys.argv)
        sys.argv.pop()

