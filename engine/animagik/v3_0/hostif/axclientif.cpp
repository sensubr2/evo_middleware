/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  animagik
 *  Task/Module Name    :  animagik
 *  Description         :  Implementation for host interaction
 *  File Name           :  axhostinterface.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "aximage.hpp"
#include "axanimatorstate.hpp"
#include "axclient.hpp"
#include "axhostinterface.h"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "axlogger.hpp"

/*Client */
AX_ERROR_CODE AXHost_CreateAnimationClient(_out_ AX_CLIENT_HANDLE *handle)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    AXSys::pfExclusiveLock();
    if(handle != NULL)
    {
        *handle = AXSys::createClient();

        if(*handle != NULL)
        {
            DBG((CVR_MJR, MOD_IF, " Client Handle[0x%X]\n", *handle));
            errorCode = AX_OK;
        }
        else
        {
            DBG((CVR_ERR, MOD_IF, " Client Creation Failed\n"));
        }
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Param Error \n"));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXHost_DestroyAnimationClient(_in_ AX_CLIENT_HANDLE handle)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    AXSys::pfExclusiveLock();
    
    if(handle != NULL)
    {
        AXSys::destroyClient(handle);
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Param Error \n"));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    AXSys::pfExclusiveUnLock();
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

