/****************************************************************************
 *     Copyright (c) 2003-2012, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bcmastm.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4 $
 * $brcm_Date: 6/14/12 8:09p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/base/bcmastm.c $
 *
 * NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   6/14/12 8:09p ksk
 * CSP539160: ASTM release decoders handle in astm stop.
 *
 * NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   2/14/12 6:14p ksk
 * CSP480749: BCMAstm_DecoderControl_Force will have previous stcmater in
 * BCMASTM_Start().
 *
 * NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   12/8/11 8:41p ksk
 * CSP480749: ASTM enabled with 7358 phase3.0 take2
 *
 * NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/10/11 8:17p ksk
 * CSP462945: Muti video decoders is defined.
 *
 * NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:44p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 *
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/1   10/22/09 3:09p cnovak
 * CSP260632: Turn down debug msgs.
 *
 * M3_NDS_HDI4/2   9/30/09 12:25p agadre
 * CSP261099: Use the CATEST flag to disable ASTM.
 *
 * M3_NDS_HDI4/1   8/11/09 11:22a agadre
 * CSP246185: Add ASTM entry functions.
 *
 ***************************************************************************/

#include "bstd.h"           /* standard types */
#include "bkni.h"

#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"

#include "bkni_multi.h"
#include "nexus_astm.h"

#include "bcmastm.h"

BDBG_MODULE(bcmastm);

/****************************************************************************
    Macros, Defines and Enums
****************************************************************************/


/****************************************************************************
    STRUCTURE DEFINITIONS
****************************************************************************/


/****************************************************************************
    Object Context.
****************************************************************************/


typedef struct BCMAstm_Context
{
    bool        enabled;
    bool        started;
#ifndef NEXUS_BCM_HDI_TWEAK
    NEXUS_StcChannelHandle            stcChannel;
#else
    NEXUS_SimpleStcChannelHandle    stcChannel;
#endif //!NEXUS_BCM_HDI_TWEAK
    BCMAstm_DecoderControl    decoderControl;
    Mutex_t     *hAstmMutex;

} BCMAstm_Context;

/****************************************************************************
    Global Variables
****************************************************************************/
static BCMAstm_Context gAstm;


/****************************************************************************
    Static Function Prototypes
****************************************************************************/


/****************************************************************************
    Initialize the ASTM driver
****************************************************************************/

HDI_STATUS BCMASTM_Init()
{
    memset(&gAstm, 0x0, sizeof(gAstm));
    if(Mutex_Init(&gAstm.hAstmMutex, NULL) != BERR_SUCCESS)
    {
        return (NOT_OK);
    }
#ifdef CATEST
    BDBG_ERR(("ASTM disabled"));
    gAstm.enabled = false;
#else
    BDBG_MSG(("ASTM enabled"));
    gAstm.enabled = true;
#endif

    /* CSP542747: Disable ASTM as FGDL pingpong tests results in Hang */
    gAstm.enabled = false;

    /* Re Enabled ASTM for QCTool & CA test streams */
    gAstm.enabled = true;


    gAstm.decoderControl = BCMAstm_DecoderControl_None;
    return OK;
}

/****************************************************************************
      Open the ASTM interface
****************************************************************************/
HDI_STATUS BCMASTM_Open()
{

    if (gAstm.enabled)
    {
        /* Open ASTM */
        NEXUS_AstmSettings    astmSettings;

        BDBG_MSG(("ASTM Open"));

        NEXUS_Astm_GetDefaultSettings(&astmSettings);
        astmSettings.enableAutomaticLifecycleControl = false;
        astmSettings.stcMaster = NULL;
        g_BspCfgHandles.hAstm = NEXUS_Astm_Create(&astmSettings);
    }
    return OK;
}

/****************************************************************************
    Set ASTM STC Channel
****************************************************************************/

NEXUS_SimpleStcChannelHandle    stcChannel;

HDI_STATUS BCMASTM_SetStcChannel(NEXUS_SimpleStcChannelHandle stcChannel)
{
    if (gAstm.enabled)
    {
        gAstm.stcChannel    = stcChannel;
    }
    return OK;
}


/****************************************************************************
    Start ASTM
****************************************************************************/
HDI_STATUS BCMASTM_Start(BCMAstm_DecoderControl decoderControl)
{
    if (gAstm.enabled)
    {
        Mutex_Lock(gAstm.hAstmMutex);

        /* Only try to start ASTM if it is not already started */
        if (!gAstm.started)
        {
            NEXUS_AstmSettings    astmSettings;

            /* Set the ASTM master */
            NEXUS_Astm_GetSettings(g_BspCfgHandles.hAstm, &astmSettings);
            astmSettings.videoDecoder     = g_BspCfgHandles.hVideoDecoder[0];
            astmSettings.audioDecoder[0]= g_BspCfgHandles.hAudioDecoder[0];
            astmSettings.audioDecoder[1]= g_BspCfgHandles.hAudioDecoder[1];
            astmSettings.stcChannel = gAstm.stcChannel;

            if (decoderControl == BCMAstm_DecoderControl_Audio)
            {
                astmSettings.stcMaster = g_BspCfgHandles.hAudioDecoder[0];
            }
            else if(decoderControl == BCMAstm_DecoderControl_Video)
            {
                astmSettings.stcMaster = g_BspCfgHandles.hVideoDecoder[0];
            }
            else if(decoderControl == BCMAstm_DecoderControl_Force)
            {
                if(gAstm.decoderControl == BCMAstm_DecoderControl_Audio)
                {
                    astmSettings.stcMaster = g_BspCfgHandles.hAudioDecoder[0];
                }
                else if(gAstm.decoderControl == BCMAstm_DecoderControl_Video)
                {
                    astmSettings.stcMaster = g_BspCfgHandles.hVideoDecoder[0];
                }
                else
                {
                    astmSettings.stcMaster = g_BspCfgHandles.hVideoDecoder[0];
                }
            }
            NEXUS_Astm_SetSettings(g_BspCfgHandles.hAstm, &astmSettings);

            NEXUS_Astm_Start(g_BspCfgHandles.hAstm);
            gAstm.started = true;
            /*
            Only save which decoder is starting if this is not
            a forced start
            */
            if (decoderControl != BCMAstm_DecoderControl_Force)
            {
                gAstm.decoderControl = decoderControl;
            }
        }
        else
        {
            BDBG_WRN(("ASTM already started by decoderControl [%d]", gAstm.decoderControl));
        }
        Mutex_Unlock(gAstm.hAstmMutex);
    }
    else
    {
        BDBG_WRN(("ASTM Disabled"));
    }
    return OK;
}


/****************************************************************************
    Stop ASTM
****************************************************************************/
HDI_STATUS BCMASTM_Stop(BCMAstm_DecoderControl decoderControl)
{
    NEXUS_AstmSettings    astmSettings;

    if (gAstm.enabled)
    {
           Mutex_Lock(gAstm.hAstmMutex);
        /*
        Stop the decoder if it has already been started and the decoder
        that is stopping it is the same one as the one that started it or
        is being forced.
        */
        if ((gAstm.started) &&
            ((decoderControl == gAstm.decoderControl) ||
             (decoderControl == BCMAstm_DecoderControl_Force)))
        {
            printf("%d %s>>%s() - Stop ASTM [%d]\n", __LINE__, __FILE__, __FUNCTION__, decoderControl);

            NEXUS_Astm_Stop(g_BspCfgHandles.hAstm);

            NEXUS_Astm_GetSettings(g_BspCfgHandles.hAstm, &astmSettings);
            astmSettings.stcMaster = NULL;
            astmSettings.videoDecoder     = NULL;
            astmSettings.audioDecoder[0]= NULL;
            astmSettings.audioDecoder[1]= NULL;
            astmSettings.stcChannel = NULL;
            NEXUS_Astm_SetSettings(g_BspCfgHandles.hAstm, &astmSettings);

            gAstm.started = false;;
        }
        else
        {
            BDBG_WRN(("ASTM not started by decoderControl [%d]", decoderControl));
        }
        Mutex_Unlock(gAstm.hAstmMutex);
    }
    else
    {
        BDBG_WRN(("ASTM Disabled"));
    }

    return OK;
}
