# Non NDS-make system makefile to invoke a style checker
#
# Usage: make -f style.mk

# See ../style_core.mk for options you can set

# Path of this file (relative to CC root). Specify this explicitly so
# we can derive the ROOT regardless of the view we are in.  The
# alternative is to try and get the info out of clearcase.
MY_HOME:=COMMON_MIDDLEWARE/UMS/src/interface

# The NDS build root for this component
MY_BLD:=../../build

# List of locations for headers to run checks on (recursive)
MY_HEADERS:=../../inc ../inc .

include ../style_core.mk
