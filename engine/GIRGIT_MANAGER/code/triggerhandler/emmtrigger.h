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
*  Task/Module Name    :  EMM Trigger Handler                                 *
*  File Name           :  EMMTrigger.h                                        *
*  Author              :  Praveen P. S.                                    *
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

#ifndef _EMM_TRIGGER_H_
#define _EMM_TRIGGER_H_

/*! \ingroup EMMTRIGGER_FUNCTIONS
 * @{
 */

/*****************************************************************************
 *
 *  Function Name : EMMTRIGGER_Initialize
 *
 *****************************************************************************/
/*!
 * \brief           Initialise EMM trigger module.
 *
 * \return          STATUS          GIM_OK - if initialise is success
 *                                  GIM_ERROR - if initialise is fail
 *
 * \pre             Trigger Handler should invoke EMM Trigger module.
 *
 * \post            EMM Trigger Module should be initialized
 *
 ******************************************************************************/
GiM_STATUS
    EMMTRIGGER_Initialize(void);

GiM_STATUS
    EMMTRIGGER_HandleTimeNotification(void);

GiM_STATUS
    EMMTRIGGER_HandleResolutionChange(ULONG skin_id, E_GiM_RESOLUTION resolution);

/*****************************************************************************
 *
 *  Function Name : EMMTRIGGER_GetNumberOfPendingUpdates
 *
 *****************************************************************************/
/*!
 * \brief           Gives the number of pending updates
 *
 * \return          UBYTE               Number of pending updates
 *
 ******************************************************************************/
/*UBYTE
    EMMTRIGGER_GetNumberOfPendingUpdates(void);*/
UBYTE
    EMMTRIGGER_GetNumberOfPendingUpdates(_in_ E_GiM_TRIGGER_ACTION trigger_action);


/*****************************************************************************
 *
 *  Function Name : EMMTRIGGER_GetPendingTrigger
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
/*GiM_STATUS
    EMMTRIGGER_GetPendingTrigger(_in_ E_GiM_TRIGGER_ACTION trigger_action,
        _out_ TRIGGER_CONTROL* trigger_control);*/

GiM_STATUS
    EMMTRIGGER_GetPendingTrigger(_in_ E_GiM_TRIGGER_ACTION trigger_action,
        _out_ TRIGGER_CONTROL* trigger_control, _in_out_ UBYTE* list_size);


/*****************************************************************************
 *
 *  Function Name : EMMTRIGGER_UnInitialize
 *
 *****************************************************************************/
/*!
 * \brief           Uninitialise EMM trigger module.
 *
 * \return          STATUS              GiM_OK - if trigger_action is not INVALID
 *                                      GIM_ERROR - if trigger_action is INVALID
 *
 ******************************************************************************/
GiM_STATUS
    EMMTRIGGER_UnInitialize(void);

/*****************************************************************************
 *
 *  Function Name : EMMTRIGGER_HandleGirgitEMM
 *
 *****************************************************************************/
/*!
 * \brief           Handles the received Girgit EMM.
 *
 * \param[in]       *data               Pointer of Girgit EMM payload
 *
 * \return          STATUS              GiM_OK - if success
 *                                      GIM_ERROR - if failure
 *
 * \post            On Valid EMM, Trigger Handler should be notified, Ignore Otherwise.
 *
 ******************************************************************************/
GiM_STATUS
    EMMTRIGGER_HandleGirgitEMM(_in_ void *data);


/*****************************************************************************
 *
 *  Function Name : EMMTRIGGER_UpdateConfigData
 *
 *****************************************************************************/
/*!
 * \brief           Updates the configuration data.
 *
 * \param[in]       duEmmHandle               handle for valid Girgit EMM payload
 *
 * \return          STATUS              GiM_OK - if success
 *                                      GIM_ERROR - if failure
 *
 * \post            On Valid handle, the configuration data is updated.
 *                     i.e appliedfileversion = pendingfileversion.
 *
 ******************************************************************************/

GiM_STATUS
    EMMTRIGGER_UpdateConfigData(ULONG duEmmHandle,ULONG girgit_action, BOOLEAN is_success);

/*****************************************************************************
 *
 *  Function Name : EMMTRIGGER_ChangeUpdateMode
 *
 *****************************************************************************/
/*!
 * \brief
 *
 * \param[in]
 *
 * \return          STATUS              GiM_OK - if success
 *                                      GIM_ERROR - if failure
 *
 * \post
 *
 ******************************************************************************/
GiM_STATUS
    EMMTRIGGER_ChangeUpdateMode(ULONG duEmmHandle,UBYTE update_mode);

GiM_STATUS
   EMMTRIGGER_SetEMMActionToRemove(E_GiM_EMM_CATEGORY emm_category);    


/*! @} */
/* End of EMMTRIGGER_FUNCTIONS group */

#endif /* !_EMM_TRIGGER_H_ */

