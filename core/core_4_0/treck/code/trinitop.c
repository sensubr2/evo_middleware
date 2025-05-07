/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: BSD Sockets Interface (tfInitTreckOptions)
 *
 * Filename: trinitop.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:54  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"



/*
 * Set initial Treck options (before a successfull call to tfStartTreck)
 */
int tfInitTreckOptions(int optionName, ttUser32Bit optionValue)
{

    int     errorCode;

    errorCode = TM_ENOERROR;
#ifdef TM_MULTIPLE_CONTEXT
    if (tvCurrentContext == (ttContextPtr)0)
    {
/* User forgot to create and set the current context */
        errorCode = TM_EFAULT;
    }
    else
#endif /* TM_MULTIPLE_CONTEXT */
    {
/*
 * If globals variables haven't been initialized to default values, do
 * it now.
 */
    if (tm_context(tvGlobalsSet) != TM_GLOBAL_MAGIC_NUMBER)
    {
        tfGlobalVarsInit();
    }
    if (optionName == TM_OPTION_SOCKETS_MAX)
    {
        if (    (optionValue == 0)
             || (optionValue >= (tt32Bit)TM_SOC_NO_INDEX) )
        {
            errorCode = TM_EINVAL;
        }
        else
        {
            tm_context(tvMaxNumberSockets) = optionValue;
        }
    }
    else
    {
        if (optionName == TM_OPTION_TICK_LENGTH)
        {
            if (optionValue != 0)
            {
                tvTimerTickLength = (unsigned int)optionValue;
            }
            else
            {
                errorCode = TM_EINVAL;
            }
        }
        else
        {

            if (optionName == TM_OPTION_DHCP_MAX_ENTRIES)
            {
                if ((int)optionValue < 0)
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    tm_context(tvMaxUserDhcpEntries) = (int)optionValue;
                }
            }
            else
            {
                errorCode = tfSetTreckOptions(optionName, optionValue);
            }
        }
    }
    } /* else */
    return errorCode;
}

