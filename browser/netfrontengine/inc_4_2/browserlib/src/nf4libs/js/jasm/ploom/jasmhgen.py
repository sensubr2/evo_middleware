#!/usr/bin/env python
# -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
# vim: set sw=4 sts=4 sta et fdm=marker :
#
# Copyright(c) 2007-2009 ACCESS CO., LTD.
# All rights are reserved by ACCESS CO., LTD., whether the whole or
# part of the source code including any modifications.

import sys
import re
import os

objname = "jasmFFunction"
objname_ = objname + "_"

f_tpl = open(sys.argv[1])
f_out = open(os.path.dirname(sys.argv[1]) + "/../include/sii/jasm.h", "w")

for line in f_tpl:
    f_out.write(line)
f_tpl.close()

f_in = open(os.path.dirname(sys.argv[1]) + "/jasm.txt")
num = 0
for line in f_in:
    mline = re.sub("@obj", objname, line)
    if mline.find("@c:") == 0:
        content = mline.split(":")[1].rstrip()
        f_out.write("/* " + content + " */\n")
    elif mline.find("@cf:") == 0:
        content = mline.split(":")[1].rstrip()
        comment = " /* " + content + " */"
    elif mline.find("@f:") == 0:
        contents = mline.split(":")
        ret_type = contents[1].rstrip()
        method_name = contents[2].rstrip()

        # for numbering functions
        numstr = u"%03d " % num
        f_out.write("#define " + objname_ + method_name + numstr + objname_ + method_name + "\n")
        num = num + 1

        if ret_type.find("*") == -1:
            f_out.write(ret_type + " ")
        else:
            f_out.write(ret_type)
        f_out.write(objname_ + method_name + "(")
        if len(contents) >= 4:
            args = contents[3].rstrip()
            if args.find("*") == 0:
                f_out.write(re.sub("^\* ", "", args))
                f_out.write(");")
            else:
                f_out.write(objname + " *self")
                f_out.write(", " + args + ");")
        else:
            f_out.write(objname + " *self);")
        f_out.write(comment + "\n")

f_out.write("#endif\n")

f_in.close
f_out.close

