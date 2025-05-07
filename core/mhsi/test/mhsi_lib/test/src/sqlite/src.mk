#############################################################################
#  Copyright (c) 2005   NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name      src.mk
#  Version      
#  Type of file   makefile
#  Project      
#  Description    Script to define C source files for compiling mhsi
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_CC_DEFINES +=SQLITE_HOMEGROWN_RECURSIVE_MUTEX
COMPONENT_CC_DEFINES +=SQLITE_NO_SYNC
COMPONENT_CC_DEFINES +=SQLITE_OMIT_LOAD_EXTENSION=0
COMPONENT_CC_DEFINES +=SQLITE_OMIT_LOAD_EXTENSION=0
COMPONENT_CC_DEFINES +=SQLITE_OMIT_SHARED_CACHE=0
COMPONENT_CC_DEFINES +=SQLITE_OMIT_FLOATING_POINT=0
COMPONENT_CC_DEFINES +=SQLITE_OMIT_COMPILEOPTION_DIAGS
COMPONENT_CC_DEFINES +=SQLITE_32BIT_ROWID
COMPONENT_CC_DEFINES +=SQLITE_DISABLE_DIRSYNC
COMPONENT_CC_DEFINES +=SQLITE_DISABLE_LFS
COMPONENT_CC_DEFINES +=SQLITE_OMIT_AUTOVACUUM
COMPONENT_CC_DEFINES +=SQLITE_OMIT_BUILTIN_TEST
COMPONENT_CC_DEFINES +=SQLITE_OMIT_EXPLAIN
COMPONENT_CC_DEFINES +=SQLITE_OMIT_LOOKASIDE
COMPONENT_CC_DEFINES +=SQLITE_OMIT_TCL_VARIABLE
COMPONENT_CC_DEFINES +=SQLITE_OMIT_XFER_OPT
COMPONENT_CC_DEFINES +=SQLITE_OMIT_DATETIME_FUNCS
COMPONENT_CC_DEFINES +=SQLITE_OS_UNIX
COMPONENT_CC_DEFINES +=SQLITE_THREADSAFE=1

COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/analyze.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/alter.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/attach.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/auth.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/bitvec.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/btmutex.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/btree.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/build.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/callback.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/complete.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/ctime.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/date.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/delete.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/expr.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/fault.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/fkey.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/func.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/global.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/hash.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/insert.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/journal.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/memjournal.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/legacy.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/loadext.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/main.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/malloc.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/mem1.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/mutex.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/mutex_unix.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/os.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/pager.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/pcache.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/resolve.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/pragma.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/prepare.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/printf.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/random.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/select.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/status.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/table.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/tokenize.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/trigger.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/utf.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/update.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/util.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/vacuum.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/vdbe.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/vdbeapi.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/vdbeaux.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/vdbeblob.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/vdbemem.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/vtab.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/where.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/walker.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/pcache1.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/rtree.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/backup.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/notify.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/rowset.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/os_unix.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/wal.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/mutex_noop.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/sqlite/parse.c

COMPONENT_INCLUDE_PATHS+=$(COMMON_INCDIR)
###################
# End of Makefile #
###################
