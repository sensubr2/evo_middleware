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
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :  URL Trigger Handler                                 *
*  File Name           :  URLTrigger.h                                        *
*  Author              :  Gokulakrishnan R                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#ifndef _URL_TRIGGER_H_
#define _URL_TRIGGER_H_

/*! \file urltrigger.h
 *  \brief To handle URL Triggers.
 */

/*! \ingroup URLTRIGGER_FUNCTIONS
 * @{
 */

/*****************************************************************************
 *
 *  Function Name : URLTRIGGER_Initialize
 *
 *****************************************************************************/
/*!
 * \brief           Initialise URL trigger module.
 *
 * \return          STATUS          GIM_OK - if initialise is success
 *                                  GIM_ERROR - if initialise is fail
 *
 * \pre             Trigger Handler should invoke URL Trigger module.
 *
 * \post            URL Trigger Module should be initialized
 *
 ******************************************************************************/
GiM_STATUS
    URLTRIGGER_Initialize(void);

GiM_STATUS
    URLTRIGGER_HandleTimeNotification(void);

GiM_STATUS
    URLTRIGGER_HandleResolutionChange(ULONG skin_id,E_GiM_RESOLUTION resolution);

/*****************************************************************************
 *
 *  Function Name : URLTRIGGER_GetNumberOfPendingUpdates
 *
 *****************************************************************************/
/*!
 * \brief           Gives the number of pending updates
 *
 * \return          UBYTE               Number of pending updates
 *
 ******************************************************************************/
/*UBYTE
    URLTRIGGER_GetNumberOfPendingUpdates(void);*/
UBYTE
    URLTRIGGER_GetNumberOfPendingUpdates(_in_ E_GiM_TRIGGER_ACTION trigger_action);

/*****************************************************************************
 *
 *  Function Name : URLTRIGGER_GetPendingTrigger
 *
 *****************************************************************************/
/*!
 * \brief           Gives the list of pending updates
 *
 * \param[in]       trigger_action      Trigger action
 * \param[out]      trigger_control     Pointer to Trigger Control
 *
 * \return          STATUS              GiM_OK - if trigger_action is not INVALID
 *                                                  and aquired pending triggers.
 *                                      GIM_ERROR - if trigger_action is INVALID
 *                                                  or faile to aquire pending triggers.
 *
 ******************************************************************************/
GiM_STATUS
    URLTRIGGER_GetPendingTrigger(_in_ E_GiM_TRIGGER_ACTION trigger_action,
        _out_ TRIGGER_CONTROL* trigger_control, _in_out_ UBYTE* list_size);


/*****************************************************************************
 *
 *  Function Name : URLTRIGGER_UnInitialize
 *
 *****************************************************************************/
/*!
 * \brief           Uninitialise URL trigger module.
 *
 * \return          STATUS              GiM_OK - if trigger_action is not INVALID
 *                                      GIM_ERROR - if trigger_action is INVALID
 *
 ******************************************************************************/
GiM_STATUS
    URLTRIGGER_UnInitialize(void);

/*****************************************************************************
 *
 *  Function Name : URLTRIGGER_UpdateConfigData
 *
 *****************************************************************************/
/*!
 * \brief           updates the configuration data.
 *
 * \return          STATUS              GiM_OK - if trigger_action is not INVALID
 *                                      GIM_ERROR - if trigger_action is INVALID
 *
 ******************************************************************************/
GiM_STATUS
    URLTRIGGER_UpdateConfigData(_in_ UBYTE urlHandle);


/*****************************************************************************
 *
 *  Function Name : URLTRIGGER_HandleGirgitURL
 *
 *****************************************************************************/
/*!
 * \brief           Handles the received Girgit URL.
 *
 * \param[in]       *data               Pointer of Girgit URL data
 *
 * \return          STATUS              GiM_OK - if success
 *                                      GIM_ERROR - if failure
 *
 * \post            On Valid URL, GiM should use this to acquire DSMCC data.
 *
 ******************************************************************************/
GiM_STATUS
    URLTRIGGER_HandleGirgitURL(_in_ void *data);
/*! @} */
/* End of URLTRIGGER_FUNCTIONS group */

#endif /* !_URL_TRIGGER_H_ */

