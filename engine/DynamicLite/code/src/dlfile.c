/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  OFS Client                                          *
*  Task/Module Name    :  File Interface                                      *
*  File Name           :  dlfile.c                                            *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  FFS/BFS via OFS                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

/* Common Includes */
#include <string.h>

/* Dynamic Lite Includes */
#include "dltypes.h"
#include "dlutil.h"
#include "dlfile.h"
#include "dllog.h"

#if (defined _DEBUG || defined WIN32)
    #define DL_DBG(params)  DL_DLFILE_DBG(params)
#else
    #define DL_DBG(params)
#endif

/*------------------------ Function Definitions ----------------------*/

DL_STATUS DLFILE_OFSOpen(_in_ const UBYTE *file_path, _out_ OBJ_TAG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode)
{
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};
    DL_STATUS status = DL_ERROR;
    STATUS ofs_status = ERROR;
    DL_ENTRY_DBG(("DLFILE_OFSOpen"));

    if ((file_path != NULL) && (objtag != NULL) && (file_size != NULL) && (file_open_mode!= NULL))
    {
        ofs_status = APIOfsObjectOpen(file_path, file_open_mode, *file_size, objtag);

        DL_DBG(("DLFILE_OFSOpen : APIOfsObjectOpen : file_name[%s] ofs_status[%d] objtag[0x%x] open_mode[%s]",
                                    file_path, ofs_status, *objtag, file_open_mode));
        if (ofs_status == OK)
        {
            ofs_status = APIOfsGetObjectAttributes((UBYTE *)file_path, &attributes);
            if (ofs_status == OK)
            {
                *file_size = attributes.object_size.data[0];
                status = DL_OK;
            }
            else
            {
                DL_ERROR_DBG(("DLFILE_OFSOpen : APIOfsGetObjectAttributes : size[0x%x] ofs_status[%d]",
                                    attributes.object_size.data[0], ofs_status));
            }
        }
        else
        {
            DL_ERROR_DBG(("DLFILE_OFSOpen : File Open Failed"));
        }
    }
    else
    {
        status = DL_ILLEGAL_PARAMETER;
        DL_ERROR_DBG(("DLFILE_OFSOpen : Invalid Input Params "));
    }

    DL_DBG(("DLFILE_OFSOpen : status[%d] file_size[0x%x]", status, *file_size));
    DL_EXIT_DBG(("DLFILE_OFSOpen"));
    return status;
}

DL_STATUS DLFILE_OFSOpenSync(_in_ const UBYTE *file_path, _out_ OBJ_TAG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode, _in_out_ UBYTE **data)
{
    DL_STATUS status = DL_ERROR;
    STATUS ofs_status = ERROR;

    if ((file_path != NULL) && (objtag != NULL) && (file_size != NULL) && (file_open_mode!= NULL))
    {
        ofs_status = APIOfsObjectOpenSync(file_path, file_open_mode, data, file_size, objtag);
    }
    if (ofs_status == OK)
    {
        status = DL_OK;
    }   

    return status;
}

DL_STATUS DLFILE_OFSRead(_in_ OBJ_TAG objtag, _out_ UBYTE *file_data, _in_out_ ULONG *file_size)
{
    DL_STATUS status = DL_ERROR;
    STATUS ofs_status = ERROR;
    DL_ENTRY_DBG(("DLFILE_OFSRead"));

    if((file_data != NULL) && (file_size != NULL))
    {
        ofs_status = APIOfsObjectReadData(objtag, file_data, *file_size, TRUE, file_size);
        if(ofs_status == OK)
        {
            status = DL_OK;
        }
        else
        {
            DL_ERROR_DBG(("DLFILE_OFSRead : APIOfsObjectReadData : objtag[0x%x] file_size[0x%x] ofs_status[%d]",
                objtag, *file_size, ofs_status));
        }
    }
    else
    {
        DL_ERROR_DBG((" DLFILE_OFSRead : Invalid Input Params "));
    }

    DL_DBG(("DLFILE_OFSRead : status = [%d]",status));
    DL_EXIT_DBG(("DLFILE_OFSRead"));
    return status;
}

DL_STATUS DLFILE_OFSWrite(_in_ OBJ_TAG objtag, _in_ const UBYTE *file_data, _in_ ULONG file_size)
{
    DL_STATUS status = DL_ERROR;
    STATUS ofs_status = ERROR;
    ULONG bytes_written = 0;
    DL_ENTRY_DBG(("DLFILE_OFSWrites"));

    if ((file_size > 0) && (file_data != NULL))
    {
        ofs_status = APIOfsObjectWriteData(objtag, file_data, file_size, TRUE, &bytes_written);
        DL_DBG(("DLFILE_OFSWrite : APIOfsObjectWriteData : objtag[0x%x] file_size[0x%x] bytes_written[0x%x] ofs_status[%d]",
                objtag, file_size, bytes_written, ofs_status));

        if(ofs_status == OK)
        {
            status = DL_OK;
        }
        else
        {
            DL_ERROR_DBG((" DLFILE_OFSWrite : APIOfsObjectWrite failed ofs_status[%d]",ofs_status));
        }
    }
    else
    {
        DL_ERROR_DBG((" DLFILE_OFSWrite : Invalid Input Params "));
    }

    DL_DBG(("DLFILE_OFSWrite : status = [%d]",status));
    DL_EXIT_DBG(("DLFILE_OFSWrite"));
    return status;
}

DL_STATUS DLFILE_OFSClose(_in_ OBJ_TAG objtag)
{
    DL_STATUS status = DL_ERROR;
    STATUS ofs_status = ERROR;
    DL_ENTRY_DBG(("DLFILE_OFSClose"));

    ofs_status = APIOfsObjectClose(objtag);
    if (OK == ofs_status)
    {
        status = DL_OK;
    }
    else
    {
        DL_ERROR_DBG((" DLFILE_OFSClose : APIOfsObjectClose Failed objtag[0x%x] ofs_status[%d]", objtag, ofs_status));
    }

    DL_DBG(("DLFILE_OFSClose : objtag[0x%x] ofs_status[%d] status[%d]",objtag, ofs_status, status));
    DL_EXIT_DBG(("DLFILE_OFSClose"));
    return status;
}

DL_STATUS DLFILE_OFSDelete(_in_ const UBYTE *file_name)
{
    DL_STATUS status = DL_ERROR;
    STATUS ofs_status = ERROR;
    DL_ENTRY_DBG(("DLFILE_OFSDelete"));

    if (file_name != NULL)
    {
        ofs_status = APIOfsObjectRemove(file_name);
        if (ofs_status == OK)
        {
            status = DL_OK;
        }
        else
        {
            DL_ERROR_DBG((" DLFILE_OFSDelete : APIOfsObjectRemove failed ofs_status[%d]",ofs_status));
        }
    }
    else
    {
        DL_ERROR_DBG((" DLFILE_OFSDelete : Invalid File Name"));
    }

    DL_DBG(("DLFILE_OFSDelete : status = [%d]",status));
    DL_EXIT_DBG(("DLFILE_OFSDelete"));
    return status;
}

DL_STATUS DLFILE_OFSOpenEx(_in_ UBYTE *file_name, _out_ OBJ_TAG *object_tag, OFSFNCLBK OFSSendClientEvent)
{
    DL_STATUS status = DL_ERROR;
    STATUS ofs_status = ERROR;
    OFS_OBJ_PROPERTY objproperty = {OFS_HTTP_RESPONSE_HEADER_REQUIRED, {{0}}};

    if((file_name != NULL) && (object_tag != NULL))
    {
        ofs_status = APIOfsCreateObjectTag(object_tag, OFSSendClientEvent);
        DL_DBG(("APIOfsCreateObjectTag object_tag [0x%x] ofs_status[0x%x]",*object_tag,ofs_status));

        if (ofs_status == OK)
        {
            ofs_status = APIOfsSetObjectProperty(*object_tag, &objproperty);
            DL_DBG(("APIOfsSetObjectProperty object_tag [0x%x] ofs_status[0x%x]",*object_tag,ofs_status));

            ofs_status = APIOfsObjectOpenEx(file_name, (UBYTE *)"r", 0, *object_tag, OFSSendClientEvent);
            DL_DBG(("APIOfsObjectOpenEx file_name[%s] object_tag [0x%x] ofs_status[0x%x]",file_name,*object_tag,ofs_status));
          }

        if(ofs_status == OK)
        {
            status = DL_OK;
        }
    }
    return status;
}

DL_STATUS DLFILE_OFSDirectoryAction(OFS_DIRECTORY_ACTION action, OFS_DIRECTORY_PARAMS dir_params)
{
    DL_STATUS status = DL_ERROR;
    STATUS ofs_status = ERROR;
    DL_ENTRY_DBG(("DLFILE_OFSDirectoryAction"));

    switch(action)
    {
        case CREATE_DIRECTORY:
            DL_DBG(("DLFILE_OFSDirectoryAction: CREATE_DIRECTORY::[%s]",dir_params.create_dir.pdir_create_path));
            break;
        case REMOVE_DIRECTORY:
            DL_DBG(("DLFILE_OFSDirectoryAction: REMOVE_DIRECTORY::[%s]",dir_params.remove_dir.pdir_delete_path));
            break;
        case RENAME_DIRECTORY:
            DL_DBG(("DLFILE_OFSDirectoryAction: RENAME_DIRECTORY::src[%s],dest[%s]",dir_params.rename_dir.pdir_src_path,\
                                dir_params.rename_dir.pdir_dest_path));
            break;
        case CHANGE_DIRECTORY_MODE:
            DL_DBG(("DLFILE_OFSDirectoryAction: CHANGE_DIRECTORY_MODE::[%s],mode[%d]",dir_params.chmod_dir.pdirpath,\
            dir_params.chmod_dir.dir_mode_action));
            break;
        default:
            break;
    }

    ofs_status = APIOfsDirectoryAction(action, dir_params);
    if (ofs_status == OK)
    {
        status = DL_OK;
    }
    else
    {
        DL_ERROR_DBG(("DLFILE_OFSDirectoryAction: error = %d", ofs_status));
    }

    DL_DBG(("DLFILE_OFSDirectoryAction : status = [%d]",status));
    DL_EXIT_DBG(("DLFILE_OFSDirectoryAction"));
    return status;
}


