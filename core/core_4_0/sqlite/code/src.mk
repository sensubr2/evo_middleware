#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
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
COMPONENT_C_FILES:=alter.c
COMPONENT_C_FILES+=analyze.c
COMPONENT_C_FILES+=attach.c
COMPONENT_C_FILES+=auth.c
COMPONENT_C_FILES+=backup.c
COMPONENT_C_FILES+=bitvec.c
COMPONENT_C_FILES+=btmutex.c
COMPONENT_C_FILES+=btree.c
COMPONENT_C_FILES+=build.c
COMPONENT_C_FILES+=callback.c
COMPONENT_C_FILES+=complete.c
##COMPONENT_C_FILES+=ctime.c
COMPONENT_C_FILES+=date.c
COMPONENT_C_FILES+=delete.c
COMPONENT_C_FILES+=expr.c
COMPONENT_C_FILES+=fault.c
COMPONENT_C_FILES+=fkey.c
COMPONENT_C_FILES+=func.c
COMPONENT_C_FILES+=global.c
COMPONENT_C_FILES+=hash.c
COMPONENT_C_FILES+=insert.c
##COMPONENT_C_FILES+=journal.c
COMPONENT_C_FILES+=legacy.c
COMPONENT_C_FILES+=loadext.c
COMPONENT_C_FILES+=main.c
COMPONENT_C_FILES+=malloc.c
COMPONENT_C_FILES+=mem0.c
COMPONENT_C_FILES+=mem1.c
COMPONENT_C_FILES+=mem2.c
COMPONENT_C_FILES+=mem3.c
COMPONENT_C_FILES+=mem5.c
COMPONENT_C_FILES+=mem6.c
COMPONENT_C_FILES+=memjournal.c
COMPONENT_C_FILES+=mutex.c
COMPONENT_C_FILES+=mutex_noop.c
COMPONENT_C_FILES+=mutex_os2.c
COMPONENT_C_FILES+=mutex_stb.c
COMPONENT_C_FILES+=mutex_unix.c
COMPONENT_C_FILES+=mutex_w32.c
COMPONENT_C_FILES+=notify.c
COMPONENT_C_FILES+=opcodes.c
COMPONENT_C_FILES+=os.c
COMPONENT_C_FILES+=os_os2.c
COMPONENT_C_FILES+=os_stb.c
COMPONENT_C_FILES+=os_bfs.c
COMPONENT_C_FILES+=os_ofs.c
COMPONENT_C_FILES+=os_unix.c
COMPONENT_C_FILES+=os_win.c
COMPONENT_C_FILES+=pager.c
COMPONENT_C_FILES+=parse.c
COMPONENT_C_FILES+=pcache1.c
COMPONENT_C_FILES+=pcache.c
COMPONENT_C_FILES+=pragma.c
COMPONENT_C_FILES+=prepare.c
COMPONENT_C_FILES+=printf.c
COMPONENT_C_FILES+=random.c
COMPONENT_C_FILES+=resolve.c
COMPONENT_C_FILES+=rowset.c
COMPONENT_C_FILES+=rtree.c
COMPONENT_C_FILES+=select.c
COMPONENT_C_FILES+=sql_table.c
COMPONENT_C_FILES+=status.c
COMPONENT_C_FILES+=tokenize.c
COMPONENT_C_FILES+=trigger.c
COMPONENT_C_FILES+=update.c
COMPONENT_C_FILES+=utf.c
COMPONENT_C_FILES+=util.c
COMPONENT_C_FILES+=vacuum.c
COMPONENT_C_FILES+=vdbe.c
COMPONENT_C_FILES+=vdbeapi.c
COMPONENT_C_FILES+=vdbeaux.c
COMPONENT_C_FILES+=vdbeblob.c
COMPONENT_C_FILES+=vdbemem.c
COMPONENT_C_FILES+=vdbetrace.c
COMPONENT_C_FILES+=vtab.c
COMPONENT_C_FILES+=wal.c
COMPONENT_C_FILES+=walker.c
COMPONENT_C_FILES+=where.c
COMPONENT_C_FILES+=sqlitemem.c

###################
# End of Makefile #
###################
