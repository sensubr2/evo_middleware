#!/usr/bin/env python
# -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
# vim: set sw=4 sts=4 sta et fdm=marker :
#
# Copyright(c) 2007-2009 ACCESS CO., LTD.
# All rights are reserved by ACCESS CO., LTD., whether the whole or
# part of the source code including any modifications.

import re
import sys
import os

objname = "jasmFFunction"
objname_ = objname + "_"

f_in = open(sys.argv[1])
f_out = open(os.path.dirname(sys.argv[1]) + "/jasm.c", "w")

for line in f_in:
    mline = re.sub("@obj", objname, line)
    if mline.find("@") == -1:
        f_out.write(mline)
    elif (mline.find("@c:") == 0) or (mline.find("@cf:") == 0):
        content = mline.split(":")[1].rstrip()
        f_out.write("/* " + content + " */\n")
    elif mline.find("@ct:") == 0:
        content = mline.split(":")[1].rstrip()
        f_out.write("    /* " + content + " */\n")
    elif mline.find("@lb:") == 0:
        content = mline.split(":")[1].rstrip()
        f_out.write("    load_byte(self, " + content + ");\n")
    elif mline.find("@lbt:") == 0:
        content = mline.split(":")[1].rstrip()
        f_out.write("\tload_byte(self, " + content + ");\n")
    elif mline.find("@li:") == 0:
        content = mline.split(":")[1].rstrip()
        f_out.write("    load_int(self, " + content + ");\n")
    elif mline.find("@lit:") == 0:
        content = mline.split(":")[1].rstrip()
        f_out.write("\tload_int(self, " + content + ");\n")
    elif mline.find("@f:") == 0:
        contents = mline.split(":")
        ret_type = contents[1].rstrip()
        method_name = contents[2].rstrip()
        f_out.write(ret_type + "\n")
        f_out.write(objname_ + method_name + "(")
        if len(contents) >= 4:
            args = contents[3].rstrip()
            if args.find("*") == 0:
                f_out.write(re.sub("^\* ", "", args))
                f_out.write(")\n{\n")
            else:
                f_out.write(objname + " *self")
                f_out.write(", " + args + ")\n{\n")
        else:
            f_out.write(objname + " *self)\n{\n")
    elif mline.find("@e") == 0:
        f_out.write("}\n")

f_in.close
f_out.close

