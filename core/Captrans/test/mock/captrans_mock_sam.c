#include "stdio.h"
#include "stdint.h"
#include "xtvtypes.h"
#include "sam.h"

PUBFUNC SAM_STATUS SAM_Open(_in_ XLONG client_id,_in_   XCHAR * samname,_in_  XLONG flags,_out_ XI64 * pfileSize, _out_ XLONG * sam_handle)
{
    return SAM_OK;
}

PUBFUNC SAM_STATUS SAM_Rename(_in_ XLONG client_id, _in_  XCHAR * old_samname, _in_  XCHAR * new_samname)
{
    return SAM_OK;
}

PUBFUNC SAM_STATUS SAM_Write(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * writebuffer,_in_  XLONG length_bytes,_out_ XLONG * bytes_written)
{
    return SAM_OK;
}


PUBFUNC SAM_STATUS SAM_Close(_in_ XLONG client_id,_in_  XLONG  sam_handle)
{
    return SAM_OK;
}

PUBFUNC SAM_STATUS SAM_GetSize(_in_ XLONG client_id,_in_ XLONG sam_handle,_out_  XI64 * sam_size)
{
   return SAM_OK;
}

PUBFUNC SAM_STATUS SAM_Read(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * readbuffer, _in_ XLONG length_bytes,_out_ XLONG * bytes_read)
{
    return SAM_OK;
}

PUBFUNC SAM_STATUS SAM_Delete(_in_ XLONG client_id, _in_  XCHAR * samname)
{
    return SAM_OK;
}


