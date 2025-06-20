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
*  File Name           :  owrfile.c                                           *
*  Author              :      Smitha B S                                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  FFS/BFS via OFS                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:             $$Date:   jul 22 2019 13:00:00  $ *
*                                                                             *
******************************************************************************/

/* Common Includes */
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "apitype.h"
#include "xtv1_037.h"

#include "owrfile.h"
/* For Logger */
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_ONEWAY_RECOMMENDATIONS_DBG(params)
#else
    #define EPGE_DBG(params) 
#endif

#ifdef RE_DEBUG_BUILD
#undef EPGE_DBG
#define EPGE_DBG(params)                printf params;printf("\n")
#undef EPGE_ERROR_DBG
#define EPGE_ERROR_DBG(params)          printf params;printf("\n")
#endif

/*------------------------ Function Definitions ----------------------*/

STATUS OWRFILE_OFSOpen(_in_ const UBYTE *file_path, _out_ OBJ_TAG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode)
{
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("OWRFILE_OFSOpen"));

    if ((file_path != NULL) && (objtag != NULL) && (file_size != NULL) && (file_open_mode!= NULL))
    {
        status = APIOfsObjectOpen(file_path, file_open_mode, *file_size, objtag);

        EPGE_DBG(("OWRFILE_OFSOpen : APIOfsObjectOpen : file_name[%s] status[%d] objtag[0x%x] open_mode[%s]",
                                    file_path, status, *objtag, file_open_mode));
        if (status == OK)
        {
            status = APIOfsGetObjectAttributes((UBYTE *)file_path, &attributes);
            if (status == OK)
            {
                *file_size = attributes.object_size.data[0];
            }
            else
            {
                EPGE_ERROR_DBG(("OWRFILE_OFSOpen : APIOfsGetObjectAttributes : size[0x%x] status[%d]",
                                    attributes.object_size.data[0], status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("OWRFILE_OFSOpen : File Open Failed"));
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        EPGE_ERROR_DBG(("OWRFILE_OFSOpen : Invalid Input Params "));
    }

    EPGE_DBG(("OWRFILE_OFSOpen : status[%d] file_size[0x%x]", status, *file_size));
    EPGE_EXIT_DBG(("OWRFILE_OFSOpen"));
    return status;
}

STATUS OWRFILE_OFSOpenSync(_in_ const UBYTE *file_path, _out_ OBJ_TAG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode, _in_out_ UBYTE **data)
{
    STATUS status = ERROR;

    if ((file_path != NULL) && (objtag != NULL) && (file_size != NULL) && (file_open_mode!= NULL))
    {
        status  = APIOfsObjectOpenSync(file_path, file_open_mode, data, file_size, objtag);
    }

    return status;
}

STATUS OWRFILE_OFSRead(_in_ OBJ_TAG objtag, _out_ UBYTE *file_data, _in_out_ ULONG *file_size)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("OWRFILE_OFSRead"));

    if((file_data != NULL) && (file_size != NULL))
    {
        status = APIOfsObjectReadData(objtag, file_data, *file_size, TRUE, file_size);
        if(status != OK)
        {
            EPGE_ERROR_DBG(("OWRFILE_OFSRead : APIOfsObjectReadData : objtag[0x%x] file_size[0x%x] status[%d]",
                objtag, *file_size, status));
        }
    }
    else
    {
        EPGE_ERROR_DBG((" OWRFILE_OFSRead : Invalid Input Params "));
    }

    EPGE_DBG(("OWRFILE_OFSRead : status = [%d]",status));
    EPGE_EXIT_DBG(("OWRFILE_OFSRead"));
    return status;
}

STATUS OWRFILE_OFSClose(_in_ OBJ_TAG objtag)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("OWRFILE_OFSClose"));

    status = APIOfsObjectClose(objtag);
    if (OK != status)    
    {
        EPGE_ERROR_DBG((" OWRFILE_OFSClose : APIOfsObjectClose Failed objtag[0x%x] status[%d]", objtag, status));
    }

    EPGE_DBG(("OWRFILE_OFSClose : objtag[0x%x] status[%d] status[%d]",objtag, status, status));
    EPGE_EXIT_DBG(("OWRFILE_OFSClose"));
    return status;
}
