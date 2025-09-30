#! /usr/bin/env python
# -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
# vim: set sw=4 et :
#
# Copyright(c) 2008-2010 ACCESS CO., LTD. All rights reserved.
#
# codegen.py for jparser-y
#

import sys, os, re

def main_codegen(parsery_path):
    y_files = []

    for root, dirs, files in os.walk(parsery_path):
        for filename in files:
            if (filename.endswith('.y')):
                y_file = os.path.abspath(root + '/' + filename)
                y_files.append(y_file)

    for y_file in y_files:
        c_file = re.sub('\.y$', '.c', y_file)
        command = 'bison -ld -o ' + c_file + ' ' + y_file
        os.system(command)


def jsscannergen(parsery_path):
    l_files = []

    for root, dirs, files in os.walk(parsery_path):
        for filename in files:
            if (filename.endswith('.l')):
                l_file = os.path.abspath(root + '/' + filename)
                l_files.append(l_file)

    for l_file in l_files:
        c_tmpl_file = re.sub('\.l$', '.c.tmpl', l_file)
        command = 'python ' + parsery_path + '/jsscannergen.py ' + l_file + ' ' + c_tmpl_file
        os.system(command)


def jsparsergen(parsery_path):
    c_file = os.path.abspath(parsery_path + '/sii_jsparser-y.c')
    c_tmpl_file = os.path.abspath(parsery_path + '/sii_jsparser-y.c.tmpl')
    command = 'python ' + parsery_path + '/jsparsergen.py ' + c_file + ' ' + c_tmpl_file + ' ' + c_file
    os.system(command)


if __name__ == "__main__":
    updir = '../'
    ploom_top = ''
    while True:
        if (os.path.exists(ploom_top + 'nflibs')):
            break
        ploom_top += updir
    parsery_path = ploom_top + 'nflibs/js/jsparser-y/src'

    main_codegen(parsery_path)
    jsparsergen(parsery_path)
    jsscannergen(parsery_path)
