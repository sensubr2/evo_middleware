/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  AppEngine part of Du Module                         *
*  File Name           :  du.h                                                *
*  Author              :  Arunkumar C                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Targeting                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/


#ifndef _GIRGIT_H
#define _GIRGIT_H
typedef enum
{
    TUNING_MODE_BAT,
    TUNING_MODE_NIT,
    TUNING_MODE_SERVICE_REF,
    TUNING_MODE_URI_REF /* added for DU over HTTP */
} DU_TUNING_MODE;

#ifdef FEATURE_GIRGIT_1_0

#define INVALID_DU_VERSION (-1)

typedef enum
{
    GIRGIT_ACTION_LOAD_DU,
    GIRGIT_ACTION_REMOVE_DU,
    GIRGIT_ACTION_LOAD_THEMES,
    GIRGIT_ACTION_REMOVE_THEMES
} GIRGIT_ACTION;

#ifdef FEATURE_DU_TARGETING


typedef enum
{
    DU_LOADED = 0,
    DU_PERSISTED,
    DU_REMOVED,
    DU_LOAD_FAILED
} DU_STATUS;

/*************************************************************************/
/* Function:     ENGAPIGirgitGetDuControl                                */
/*                                                                       */
/* Description:  Method to get the current DU configuration from NVRAM.  */
/*                                                                       */
/* Returns:                                                              */
/*      OK       If DU configuration is read successfully from NVRAM     */
/*      ERROR    Otherwise.                                              */
/*                                                                       */
/* Parameters:   _out_ NVRAM_DU_CFG                                      */
/*************************************************************************/
STATUS ENGAPIGirgitGetDuControl(_out_ NVRAM_DU_CFG *nv_du_cfg);

/*************************************************************************/
/* Function:     ENGAPIDUUpdateCurrCfgVer                                */
/*                                                                       */
/* Description:  Method updates the current cfg version in the NVRAM.    */
/*               Application calls this method on successful load of     */
/*               dynamic update data.                                    */
/* Returns:                                                              */
/*      OK       if current cfg version is updated successfully in NVRAM */
/*                                                                       */
/* Parameters:                                                           */
/*************************************************************************/
STATUS ENGAPIGirgitUpdateCurrCfgVer(void);


/*************************************************************************/
/* Function:     ENGAPIGirgitResetCurrCfgVer                             */
/*                                                                       */
/* Description:  Method resets the DU configuration version and          */
/*               DU diagnostics in NVRAM.                                */
/*                                                                       */
/* Returns:                                                              */
/*      OK       if current cfg version & DU diagnostics are reset       */
/*               successfully in NVRAM.                                  */
/*      ERROR    Otherwise.                                              */
/* Parameters:                                                           */
/*************************************************************************/
STATUS ENGAPIGirgitResetCurrCfgVer(void);


/*************************************************************************/
/* Function:     ENGAPIGirgitSetGID                                      */
/*                                                                       */
/* Description:  Method sets the Girgit ID.                              */
/*                                                                       */
/* Returns:                                                              */
/*               None                                                    */
/*                                                                       */
/* Parameters:                                                           */
/*************************************************************************/
void ENGAPIGirgitSetGID(_in_ ULONG girgit_proj_id, _in_ ULONG girgit_proj_ver);

/*************************************************************************/
/* Function:     ENGAPIGirgitSetDuStatus                                 */
/*                                                                       */
/* Description:  Method to set the current DU status to Engine.          */
/*                                                                       */
/* Returns:                                                              */
/*      OK       If DU status is set to NVRAM, if required, successfully.*/
/*      ERROR    Otherwise.                                              */
/*                                                                       */
/* Parameters:   _in_ DU_STATUS : Current DU status.                     */
/*************************************************************************/
STATUS ENGAPIGirgitSetDuStatus(_in_ DU_STATUS du_status);

#endif /* FEATURE_DU_TARGETING */

/*************************************************************************/
/* Function:     ENGAPIDUIsTunerAvailable                                */
/*                                                                       */
/* Description:  Method checks if there is atleast one tuner available   */
/*               for a period of time deemed sufficient by the           */
/*               application to load DU data.                            */
/* Returns:                                                              */
/*      OK       if tuner status is obtained                             */
/*                                                                       */
/* Parameters:   _in_    seconds                                         */
/*               _out_   is_tuner_available                              */
/*************************************************************************/
STATUS ENGAPIGirgitIsTunerAvailable(_in_ LONG seconds,
    _out_ BOOLEAN *is_tuner_available);

/*************************************************************************/
/* Function:     ENGAPIDUGetNextAvailableTunerSlot                       */
/*                                                                       */
/* Description:  Method checks if there is atleast one tuner free for    */
/*               the estimated period of time and returns the least      */
/*               among the end times of the events blocking              */
/*               the tuners for recording in this time slot.             */
/* Returns:                                                              */
/*      OK       if tuner status is obtained                             */
/*                                                                       */
/* Parameters:   _in_    seconds                                         */
/*               _out_   ansi_time                                       */
/*************************************************************************/

STATUS ENGAPIGirgitGetNextAvailableTunerSlot(_in_ LONG seconds,
    _out_ ULONG *ansi_time);

#endif /* FEATURE_GIRGIT_1_0 */

/*************************************************************************/
/* Function:     ENGAPIGetDUServiceLocator                               */
/*                                                                       */
/* Description:  Method reads the tuning mode from the EMM stored in     */
/*               the NVRAM and gets the service locator based on the     */
/*               tuning mode.                                            */
/* Returns:                                                              */
/*      OK       if service locator is obtained successfully             */
/*                                                                       */
/* Parameters:   _out_   serv_ref                                        */
/*************************************************************************/
STATUS ENGAPIGirgitGetDUServiceLocator(_in_ ULONG tuning_mode,
        _in_ ULONG linkage_id, _out_ LOCATOR *serv_loc);

#endif /* _GIRGIT_H */

