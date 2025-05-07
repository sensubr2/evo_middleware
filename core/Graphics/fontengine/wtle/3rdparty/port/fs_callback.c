
/* Copyright (C) 2007 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_callback.c */


#include "fs_itype.h"


FS_ULONG
FS_callback_get_target(FILECHAR *callbackID,
                       void **address_p,
                       FILECHAR *file_buffer, FS_ULONG buffer_length,
                       FS_ULONG *offset_p,
                       FS_ULONG *length_p)
{
    /* avoid "unused" warnings */
    callbackID = callbackID;
    address_p = address_p;
    file_buffer = file_buffer;
    buffer_length = buffer_length;
    offset_p = offset_p;
    length_p = length_p;

    return SUCCESS;
}
