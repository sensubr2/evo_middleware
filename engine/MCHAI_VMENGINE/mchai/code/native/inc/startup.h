/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Microchai VM
*  Task/Module Name    :  Startup code
*  File Name           :  startup.h
*  Author              :  James Wilson
*  Originated          :
*
*  Description         : Main entry routine for Microchai VM.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   WILSONJ  $$Date:   Apr 08 2002 10:22:44  $
*
******************************************************************************/

#ifndef __startup_h__
#define __startup_h__

STATUS MicroChai_show(unsigned char *szURL,        /* Start URL */
                      TAG     area_tag,            /* Screen area tag */
                      TAG     offscreen_area_tag);  /* Offscreen area tag */

void MicroChai_abort(BOOLEAN is_itv_to_itv_transition);
extern void PDSetTimeAndTick(void);

typedef enum _MCHAI_STATE
{
    MCHAI_STATE_SHUTDOWN,
    MCHAI_STATE_EPG,
    MCHAI_STATE_EPG_UNFREEZE_MODE,
    MCHAI_STATE_ITV
} MCHAI_STATE;

extern MCHAI_STATE MicroChai_GetCurrentState(void);

#ifdef FEATURE_APPLICATION_SIGNING

STATUS MicroChai_ProcessHashfileStatus(UBYTE *szURL);
STATUS MicroChai_ValidateFileData(UBYTE *szURL, UBYTE *data_buffer, ULONG data_size);

#endif /*FEATURE_APPLICATION_SIGNING*/

/* Checks the FDR for Endianness */
void MicroChai_ProcessFDRFormat(UBYTE* app_fdrbuffer,BOOLEAN *bAttemptLaunch);

/* Gets the application Engine tag of MCHAI  */
USHORT MicroChai_GetApplicationEngineTag(void); 

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
/* After a data carousel mount, new url to be updated. Used only for Fusion */
STATUS MicroChai_ChangeURL(UBYTE *szURL);
STATUS HideApplication(ULONG event, void *payload);
STATUS ShowApplication(ULONG event, void *payload);
STATUS PauseApplication(ULONG event, void *payload);
STATUS ResumeApplication(ULONG event, void *payload);
void ReplaceApplication_Failed_Handler(ULONG event, void *payload);
#endif


#endif
