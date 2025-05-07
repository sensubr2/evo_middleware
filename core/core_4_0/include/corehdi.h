/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           : corehdi.h
*  Author              : Alan Goodwin
*  Originated          :
*
*  Description         : Defines prototypes and types used to support the CORE HDI
*                        internal interface (not part of the HDI spec).
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   MARKARIK  $$Date:   Jan 09 2002 12:14:28  $
*
******************************************************************************/

#ifndef COREHDI_INCLUDED
#define COREHDI_INCLUDED

#define MIN_NUM_DATA_FILTERS				(2)

enum st_status {ST_DISABLED = 0x00, ST_ENABLED = 0xAB};

extern enum st_status GetSelfTestStatus(void);

/*******************************************************************************
 *
 *  Function Name : GetTicksSinceLastKeyPress
 *  Description   : for getting the time in ticks since last key press.
 *  Parameters    : ULONG *ticks
 *  Changes       : 
 *  Returns       : OK  
 *
 ******************************************************************************/
extern void GetTicksSinceLastKeyPress(ULONG *ticks);

/************************************************************************************
 *
 *  Function Name : SetTicksSinceLastUpnpEvent
 *  Description   : This function is used for setting the time in ticks since 
 *                  last upnp event reached to STB TIME.
 *  Parameters    : void
 *  Changes       : 
 *  Returns       : Nothing
 *
 ************************************************************************************/
extern void SetTicksSinceLastUpnpEvent(void);

#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
    void printSectionAcquisitionDebug(void);
#endif
#ifdef EITSC_FAST_LOAD_DEBUG
    void printSubTableCompleteDebug(void);
#endif

#endif



