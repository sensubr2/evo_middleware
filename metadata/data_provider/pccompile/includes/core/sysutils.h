
/*****************************************************************************
*  Copyright (c) 2008 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core version 4.0
*  Task/Module Name    :    System
*  File Name           :    sysutils.h
*  Author              :    Dilip
*  Creation Date       :	18/12/2008
*
*  Description         :    This is a header file for sysutils.c
*
******************************************************************************/

#ifndef SYSUTILS_H
#define SYSUTILS_H

#define BYTES_IN_ULONG                  (4)
#define BYTE_OFFSET_VALUE               (256)
#define SHORT_OFFSET_VALUE              (65536)
#define LONG_OFFSET_VALUE               (16777216)

#define HEX_BASE						(16)
#define DEC_BASE						(10)
#define OCT_BASE						(8)

#define STRING_TO_LONG(s,p,base)         strtol(s,p,base)
#define STRING_TO_ULONG(s,p,base)        strtoul(s,p,base)

USHORT GetBitPositionInUshort(USHORT value);
ULONG GetULongFromBuffer(UBYTE *inbuff, UBYTE *pbytes_processed);
ULONG ConvertAsciiToUnsignedint(UBYTE *str);

#endif /* SYSUTILS_H */

