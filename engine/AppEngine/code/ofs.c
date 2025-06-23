/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used by the package
*                         EPGEngine in the microchai Java VM
*  File Name           :  OFSFFS.c
*  Author              :
*  Originated          :  14/05/13
*
*  Description         :  Object File System, infrastructure
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   arunprasadr  $$Date:   May 14 2013 12:14:20  $
*
******************************************************************************/

#include "type.h"

#ifdef ENABLE_OFS

#include "apitype.h"
#include "apiofs.h"
#include "applog.h"

#include "ofs.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static FileAcquiredStatusClbk f_notify_ofs_handler = NULL;

STATUS ENGAPIOfsObjectOpenSync(const UBYTE *object_name, UBYTE *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag)
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectOpenSync"));

    EPGE_DBG(("ENGAPIOfsObjectOpenSync : fileName [%s] mode [%s]", object_name, open_mode));
    status = APIOfsObjectOpenSync(object_name, open_mode, file_base, size, object_tag);
    EPGE_DBG(("ENGAPIOfsObjectOpenSync : APIOfsObjectOpenSync status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsObjectOpenSync"));
    return status;
}

STATUS ENGAPIOfsObjectOpen (const UBYTE *object_name, UBYTE *open_mode, ULONG size, OBJ_TAG *object_tag)
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectOpen"));

    EPGE_DBG(("ENGAPIOfsObjectOpen : object_name [%s] open_mode [%s] size [%lu]", object_name, open_mode, size));
    
#ifdef FEATURE_MULTI_PROC_SYSTEM
	status = FM_Open(object_name, open_mode, size, object_tag);
#else
    status = APIOfsObjectOpen(object_name, open_mode, size, object_tag);
#endif

    EPGE_DBG(("ENGAPIOfsObjectOpen : APIOfsObjectOpen status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsObjectOpen"));
    return status;
}

STATUS ENGAPIOfsObjectReadData(OBJ_TAG object_tag, UBYTE *buffer, ULONG bytes_to_read, BOOLEAN sync_flag, ULONG *bytes_read)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectReadData"));

    EPGE_DBG(("ENGAPIOfsObjectReadData : object_tag [%#x] buffer [%p] bytes_to_read [%lu] sync_flag [%d] bytes_read [%p]", object_tag, buffer, bytes_to_read, sync_flag,bytes_read));
#ifdef FEATURE_MULTI_PROC_SYSTEM
	if ( sync_flag == FALSE )
	{
		FM_Read(object_tag, buffer, bytes_to_read, bytes_read);
	}
	else
	{
		status = APIOfsObjectReadData(object_tag, buffer, bytes_to_read, sync_flag, bytes_read);
	}
#else
    status = APIOfsObjectReadData(object_tag, buffer, bytes_to_read, sync_flag, bytes_read);
#endif

    EPGE_DBG(("ENGAPIOfsObjectReadData : APIOfsObjectReadData status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsObjectReadData"));
    return status;
}

STATUS ENGAPIOfsObjectWriteData(OBJ_TAG object_tag, const UBYTE *buffer, ULONG bytes_to_write, BOOLEAN sync_flag, ULONG *bytes_written)
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectWriteData"));

    EPGE_DBG(("ENGAPIOfsObjectWriteData : object_tag [%#x] buffer [%p] bytes_to_write [%lu] sync_flag [%d] bytes_written [%p]", object_tag, buffer, bytes_to_write, sync_flag,bytes_written));
    status = APIOfsObjectWriteData(object_tag, buffer, bytes_to_write, sync_flag, bytes_written);
    EPGE_DBG(("ENGAPIOfsObjectWriteData : APIOfsObjectWriteData status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsObjectWriteData"));
    return status;
}

STATUS ENGAPIOfsObjectSeek(OBJ_TAG object_tag, OFS_SEEK_MODE whence, MW_LONG64 *poffset)
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectSeek"));

    EPGE_DBG(("ENGAPIOfsObjectSeek : object_tag [%#x] buffer [%#x] offset [%p]", object_tag, whence, poffset));
    status = APIOfsObjectSeek(object_tag, whence, poffset);
    EPGE_DBG(("ENGAPIOfsObjectSeek : APIOfsObjectSeek status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsObjectSeek"));
    return status;

}

STATUS ENGAPIOfsObjectClose (OBJ_TAG object_tag)
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectClose"));

    EPGE_DBG(("ENGAPIOfsObjectClose : object_tag [%#x]",object_tag));
#ifdef FEATURE_MULTI_PROC_SYSTEM
	FM_Close(object_tag);
#endif
    status = APIOfsObjectClose(object_tag);
    EPGE_DBG(("ENGAPIOfsObjectClose : APIOfsObjectClose status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsObjectClose"));
    return status;
}

STATUS ENGAPIOfsObjectRemove (const UBYTE *object_name)
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectRemove"));

    EPGE_DBG(("ENGAPIOfsObjectRemove : object_name [%s]",object_name));
    status = APIOfsObjectRemove(object_name);
    EPGE_DBG(("ENGAPIOfsObjectRemove : APIOfsObjectRemove status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsObjectRemove"));
    return status;
}

STATUS ENGAPIOfsGetObjectAttributes (UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr)
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIOfsGetObjectAttributes"));

    EPGE_DBG(("ENGAPIOfsGetObjectAttributes : object_name [%s] pobjectattr[%p]",pfilepath,pobjectattr));
    status = APIOfsGetObjectAttributes(pfilepath, pobjectattr);
    EPGE_DBG(("ENGAPIOfsGetObjectAttributes : APIOfsGetObjectAttributes status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsGetObjectAttributes"));
    return status;

}

STATUS ENGAPIOfsReadStartUrlTriggerPayload(TAG tag, UBYTE *ptr, UBYTE ptr_len)
{
    STATUS status;

    EPGE_ENTRY_DBG(("ENGAPIOfsReadStartUrlTriggerPayload"));

    EPGE_DBG(("ENGAPIOfsReadStartUrlTriggerPayload : tag [%#x] ptr [%p] ptr_len [%u]",tag, ptr, ptr_len));
    status = APIOfsReadStartUrlTriggerPayload(tag, ptr, ptr_len);
    EPGE_DBG(("ENGAPIOfsReadStartUrlTriggerPayload : APIOfsReadStartUrlTriggerPayload status [%#x]",status));

    EPGE_EXIT_DBG(("ENGAPIOfsReadStartUrlTriggerPayload"));
    return status;
}

STATUS ENGAPIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type,
                             UBYTE if_device_no,
                             COMM_LINK_STATE* comm_link_state)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOfsGetCommLinkState"));
    
    if (comm_link_state != NULL)
    {
        EPGE_DBG(("ENGAPIOfsGetCommLinkState : comm_link_type [%d] if_device_no : [%d]",
                 comm_link_type, if_device_no));
        
        status = APIOfsGetCommLinkState(comm_link_type, if_device_no, comm_link_state);
        
        EPGE_DBG(("ENGAPIOfsGetCommLinkState : APIOfsGetCommLinkState status : [%d]", status));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsGetCommLinkState"));
    return status;
}

void ENGAPIOfsRegisterClient (FileAcquiredStatusClbk clbk)
{
    f_notify_ofs_handler = clbk;
}

void OFS_NotifyToClient(OFS_FILE_ACQUIRED_STATUS file_status)
{
    if(f_notify_ofs_handler)
    {
        f_notify_ofs_handler(file_status);
    }
}

#endif /* ENABLE_OFS */
