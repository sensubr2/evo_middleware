/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    This module has decriptor utility implementation prototypes.

*************************************************************************/

#ifndef DESC_UTIL_H
#define DESC_UTIL_H

UBYTE RetrieveByteFromDescriptor(UBYTE *inbytes, USHORT *bits_processed);
USHORT RetrieveShortFromDescriptor(UBYTE *inbytes, USHORT *bits_processed);
ULONG RetrieveLongFromDescriptor(UBYTE *inbytes, USHORT *bits_processed);
void AddLongToDescriptor(UBYTE *desc, ULONG value, USHORT* bytes_added);
void AddShortToDescriptor(UBYTE *desc, USHORT value, USHORT* bytes_added);
void AddByteToDescriptor(UBYTE *desc, UBYTE value, USHORT* bytes_added);
void AddByteStreamToDescriptor(UBYTE *desc,UBYTE *byte_stream,UBYTE byte_stream_len,USHORT* bytes_added);

#endif /* DESC_UTIL_H */

