/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file dvrwrapper.c
 *  \brief Wrapper for DVRLite Box
 *
 *  This Module defines the DVRLite wrapper generic interface exposed to appengine
 *
 *  \see dvrwrapper.h
 *
 *  $$Author: pranayJ $
*  $Revision:   1.30.1.15  $$Date:   Aug 13 2009 14:26:02  $ *
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apievent.h"
#include "apirtc.h"
#include "apicaprv.h"
#include "apidld.h"
#include "memcfg.h"

/*PSC Lite specific headers*/
#include "p37_ctlg.h"
#include "p37_client.h"

/*LPS headers*/
#include "dvrwrapper.h"
#include "dvr_ctlg.h"


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
typedef enum
    _DVRWRAP_TRANSITION
    {
        DVRWRAP_TRANSITION_NONE_TO_LIVE = 0,
        DVRWRAP_TRANSITION_LIVE_TO_PVR,
        DVRWRAP_TRANSITION_PVR_TO_LIVE,
        DVRWRAP_TRANSITION_NONE
    }DVRWRAP_TRANSITION;

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
static DVRWRAP_MODE f_dvr_mode = DVRWRAP_MODE_NONE;

static DVRWRAP_TRANSITION f_transition = DVRWRAP_TRANSITION_NONE;


/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/


/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/

DVRWRAP_MODE DVRWRAP_GetCurrentMode(void)
{
    return f_dvr_mode;
}


void DVRWRAP_SetCurrentMode(DVRWRAP_MODE mode)
{
    if(f_dvr_mode != mode)
    {
        if((f_dvr_mode == DVRWRAP_MODE_NONE)&&(mode == DVRWRAP_MODE_LIVE))
        {
            f_transition = DVRWRAP_TRANSITION_NONE_TO_LIVE;
        }
        else if((f_dvr_mode == DVRWRAP_MODE_LIVE)&&(mode == DVRWRAP_MODE_PVR))
        {
            f_transition = DVRWRAP_TRANSITION_LIVE_TO_PVR;
        }
        else if((f_dvr_mode == DVRWRAP_MODE_PVR)&&(mode == DVRWRAP_MODE_LIVE))
        {
            f_transition = DVRWRAP_TRANSITION_PVR_TO_LIVE;
        }
#ifdef FEATURE_DAI_ZAPPER
        else
        {
            f_transition = DVRWRAP_TRANSITION_LIVE_TO_PVR;
        }
#endif

        f_dvr_mode = mode;
    }
}


XSTATUS DVRWRAP_CommitMode(BOOLEAN commit)
{
    XSTATUS xstatus = XSTATUS_OK;
#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
    BOOLEAN mapper_bit = FALSE;
    STATUS status = ERROR;
#endif

    if(f_transition != DVRWRAP_TRANSITION_NONE)
    {
        if(commit == TRUE)
        {
            if(f_transition == DVRWRAP_TRANSITION_LIVE_TO_PVR)
            {
#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
                status = STORAGE_API_GetPVRToDVRLITEMapperBit(&mapper_bit);
                if((status == OK)&& (mapper_bit == FALSE))
                {
                    xstatus =  DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog();
                    if(xstatus == XSTATUS_OK)
                    {
                        STORAGE_API_SetPVRToDVRLITEMapperBit();
                    }
                }
#endif
                    xstatus = DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog();
            }
            else if(f_transition == DVRWRAP_TRANSITION_PVR_TO_LIVE)
            {
                xstatus = DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog();
            }
        }
        else
        {
            f_dvr_mode = DVRWRAP_MODE_NONE;
        }

        f_transition = DVRWRAP_TRANSITION_NONE;
    }

    return xstatus;
}


