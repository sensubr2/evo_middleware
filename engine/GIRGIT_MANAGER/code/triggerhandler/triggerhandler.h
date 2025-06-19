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
*  Task/Module Name    :  Trigger Handler                                     *
*  File Name           :  TriggerHandler.h                                    *
*  Author              :  Praveen P. S                                    *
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

#ifndef _TRIGGER_HANDLER_H_
#define _TRIGGER_HANDLER_H_

/*! \file TriggerHandler.h
 *  \brief To handle EMM and URL Triggers.
 *
 *  Provides interfaces to register for required triggers and process all type of received triggers.
 */

typedef enum
    _E_GiM_TRIGGER_SUB_SYSTEM
    {
        E_GiM_TRIGGER_SUB_SYSTEM_EMM,   /*!< EMM sub system  */
        E_GiM_TRIGGER_SUB_SYSTEM_URL,   /*!< URL sub system */
        E_GiM_TRIGGER_SUB_SYSTEM_LAST   /*!< Dummy undefined values */
    }E_GiM_TRIGGER_SUB_SYSTEM;

/*! \brief  Trigger type list in bit mask format, i.e., one bit corresponds to each type */
typedef enum
    _E_GiM_TRIGGER_TYPE
    {
        E_GiM_TRIGGER_TYPE_INVALID  = 0x00, /*!< Undefined invalid trigger type */
        E_GiM_TRIGGER_TYPE_EMM      = 0x01, /*!< EMM Trigger has been received */
        E_GiM_TRIGGER_TYPE_URL      = 0x02, /*!< URL Trigger has been received */
        E_GiM_TRIGGER_TYPE_ALL      = 0xFF  /*!< defined for all the trigger type */
    }E_GiM_TRIGGER_TYPE;

/*! \brief   Trigger Action list in bit mask format, i.e., one bit corresponds to each type */
typedef enum
    _E_GiM_TRIGGER_ACTION
    {
        E_GiM_TRIGGER_ACTION_INVALID= 0x00, /*!< Undefined invalid trigger action */
        E_GiM_TRIGGER_ACTION_DU     = 0x01, /*!< Trigger for DU has been identified */
        E_GiM_TRIGGER_ACTION_THEME  = 0x02, /*!< Trigger for Theme has been identified */
        E_GiM_TRIGGER_ACTION_THEME_CATALOG  = 0x04, /*!< Trigger for Theme Idx change has been identified */
        E_GiM_TRIGGER_ACTION_ODU    = 0x08, /*!< Trigger for ODU has been identified */
        E_GiM_TRIGGER_ACTION_LANGUAGE_PACK  = 0x10, /*!< Trigger for LP has been identified */
        E_GiM_TRIGGER_ACTION_EPG_UPDATE  = 0x20, /*!< Trigger for EPG_UPDATE has been identified */        
        E_GiM_TRIGGER_ACTION_ALL    = 0xFF  /*!< defined for all the trigger actions */
    }E_GiM_TRIGGER_ACTION;

/*! \brief   GiM Girgit Action status */
typedef enum
    _ACTION_STATUS
    {
        E_GiM_ACTION_INVALID        = 0x00,  /*!< Undefined invalid girgit action */
        E_GiM_ACTION_PENDING        = 0x01,  /*!< Girgit action is pending */
        E_GiM_ACTION_EXECUTED       = 0x02   /*!< Girgit action is complited */
    }ACTION_STATUS;


typedef struct
    _GIRGIT_EMM
    {
        UBYTE          action_type;    /*!< The Action_Type lists one of the various actions possible with EMM.  Action type 0x92 stands for Girgit action */
        SKIN_CONTROL   update_control; /*!< This information is sent to the STB to provide the validity, applicability and mode of application for the given update */
    }GIRGIT_EMM;


/*! \brief  ??? */
typedef struct {
    E_GiM_TRIGGER_TYPE type;            /*!< Type of the Received Trigger */
    union{
        GIRGIT_CONTROL  emm_trigger;    /*!<  ?? */
        GIRGIT_LOCATOR  url_trigger;    /*!<  ?? */
    }control;
}TRIGGER_CONTROL;

/*! \ingroup TRIGGERHANDLER_TYPEDEFS
 * @{
 */

/*! \brief  typedef for Trigger Handler Callback Function pointer*/
typedef GiM_STATUS (*fpTriggerHandlerCB)(_in_ E_GiM_TRIGGER_ACTION trigger_action, _in_ TRIGGER_CONTROL* trigger_control);

/*! \brief  typedef of Function pointer to initialise the sub system */
typedef GiM_STATUS (*fpTriggerHandlerInit)(void);

/*! \brief  typedef of Function pointer to uninitialise the sub system */
typedef GiM_STATUS (*fpTriggerHandlerUnInit)(void);

typedef GiM_STATUS (*fpTriggerHandlerHandleTimeNotification)(void);

typedef GiM_STATUS (*fpTriggerHandlerHandleResolutionChange)(ULONG skin_id,E_GiM_RESOLUTION resolution);

/*! \brief  typedef of Function pointer to get the number of pending trigger from its sub system */
typedef UBYTE (*fpTriggerHandlerGetNumberOfPendingUpdates)(_in_ E_GiM_TRIGGER_ACTION trigger_action);

/*! \brief  typedef of Function pointer to get the pending trigger from its sub system */
typedef GiM_STATUS (*fpTriggerHandlerGetPendingTrigger)(_in_ E_GiM_TRIGGER_ACTION trigger_action, _out_ TRIGGER_CONTROL* trigger_control, _in_out_ UBYTE* list_size);

/*! @} */

/*! \ingroup TRIGGERHANDLER_STRUCTS
 * @{
 */

/*! \brief Sub system operations */
typedef struct
    _TRIGGER_OPERATIONS
    {
        fpTriggerHandlerInit                        InitSubSystem;              /*!< Function pointer to initialise sub system */
        fpTriggerHandlerHandleTimeNotification      HandleTimeNotification;     /*!< Function pointer to HandleTimeNotification */
        fpTriggerHandlerHandleResolutionChange      HandleResolutionChange;     /*!< Function pointer to HandleResolutionChange */
        fpTriggerHandlerGetNumberOfPendingUpdates   GetNumberOfPendingUpdates;  /*!< Function pointer to get the number of pending triggers from sub system */
        fpTriggerHandlerGetPendingTrigger           GetPendingTrigger;          /*!< Function pointer to get pending triggers from sub system */
        fpTriggerHandlerUnInit                      UnInitSubSystem;            /*!< Function pointer to uninitialise sub system */
    }TRIGGER_OPERATIONS;
 /*! @} */

/*****************************************************************************

Functions

*****************************************************************************/

/*! \ingroup TRIGGERHANDLER_FUNCTIONS
 * @{
 */

/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_Init
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to initialise trigger handler
 *                  and its sub components.
 *
 * \return          STATUS          GIM_OK - if initialise is success
 *                                  GIM_ERROR - if initialise is fail
 *
 * \pre             Update Manager should invoke Trigger Handler init
 *
 * \post            Trigger Handler and all its sub-systems should be initialized
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_Init(void);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_UnInit
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to uninitialise trigger handler
 *                  and its sub components.
 *
 * \return
 *
 ******************************************************************************/
void
    TRIGGERHANDLER_UnInit(void);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_RegisterClient
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to register clients
 *
 * \param[out]      client_id           Unique Client Identification
 *
 * \return          STATUS              GiM_OK - if success
 *                                      GIM_ERROR - if failure
 *
 * \todo            Need to implement this part
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_RegisterClient(_out_ ULONG* client_id);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_UnRegisterClient
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to unregister clients
 *
 * \param[in]       client_id           Unique Client Identification
 *
 * \return          STATUS              GiM_OK - if success
 *                                      GIM_ERROR - if failure
 *
 * \todo            Need to implement this part
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_UnRegisterClient(_in_ ULONG client_id);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_RegisterTrigger
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to register for trigger actions.
 *
 * \param[in]       client_id           Client ID
 * \param[in]       triggerCallBack     Call back function pointer
 * \param[in]       trigger_action      Trigger action
 *
 * \return          STATUS              GiM_OK - if triggerCallBack is not NULL
 *                                                  and trigger_action is not INVALID
 *                                      GIM_ERROR - if triggerCallBack is NULL or
 *                                                  trigger_action is INVALID
 *
 * \pre             Trigger Handler should be initialised
 *
 * \post            On receiving register trigger action, Call back function should be called.
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_RegisterTrigger(_in_ ULONG client_id, _in_ fpTriggerHandlerCB triggerCallBack,
        _in_ E_GiM_TRIGGER_ACTION trigger_action);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_UnRegisterTrigger
 *
 *****************************************************************************/
 /*!
 * \brief           This is an interface API to unregister for trigger actions.
 *
 * \param[in]       trigger_action      Trigger action
 * \param[in]       client_id           Client ID
 *
 * \return          STATUS              GiM_OK - if trigger_action is not INVALID
 *                                      GIM_ERROR - if trigger_action is INVALID
 *
 * \sa              TRIGGERHANDLER_ENUMS
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_UnRegisterTrigger(_in_ E_GiM_TRIGGER_ACTION trigger_action,
        _in_ ULONG client_id);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_GetNumberOfPendingUpdates
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to get the number of pending updates
 *
 * \param[in]       client_id           Client ID
 *
 * \param[out]      pending_updates     Number of pending updates
 *
 * \return          STATUS              GiM_OK - if pending updates present
 *                                      GIM_ERROR - if faile
 *
 ******************************************************************************/
/*GiM_STATUS
    TRIGGERHANDLER_GetNumberOfPendingUpdates(_in_ ULONG client_id, _out_ UBYTE *pending_updates);*/
GiM_STATUS
TRIGGERHANDLER_GetNumberOfPendingUpdates(_in_ ULONG client_id, _in_ E_GiM_TRIGGER_ACTION trigger_action,
       _out_ UBYTE *pending_updates);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_GetPendingTrigger
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to give the list of pending updates
 *
 * \param[in]       client_id           Client ID
 * \param[in]       trigger_action      Trigger action
 * \param[out]      trigger_control     Pointer to Trigger Control
 * \param[in,out]   list_size           List size of trigger control
 *
 * \return          STATUS              GiM_OK - if trigger_action is not INVALID
 *                                                  and aquired pending triggers.
 *                                      GIM_ERROR - if trigger_action is INVALID
 *                                                  or faile to aquire pending triggers.
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_GetPendingTrigger(_in_ ULONG client_id, _in_ E_GiM_TRIGGER_ACTION trigger_action,
        _out_ TRIGGER_CONTROL* trigger_control, _in_out_ UBYTE* list_size);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_ResetPendingTrigger
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to reset the pending updates
 *
 * \param[in]       client_id           Client ID
 * \param[in]       trigger_action      Trigger action
 *
 * \return          STATUS              GiM_OK - if trigger_action is not INVALID
 *                                      GIM_ERROR - if trigger_action is INVALID
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_ResetPendingTrigger(_in_ ULONG client_id, _in_ E_GiM_TRIGGER_ACTION trigger_action);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_HandleGirgitEMM
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to handle the received Girgit EMM.
 *
 * \param[in]       *data               Pointer of Girgit EMM payload
 *
 * \return          STATUS              GiM_OK - if success
 *                                      GIM_ERROR - if failure
 *
 * \post            On Valid EMM, EPG should be notified, Ignore Otherwise.
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_HandleGirgitEMM(_in_ void *data);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_UpdateConfigData
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to handle the received Girgit EMM.
 *
 * \param[in]       *data               Pointer of Girgit EMM payload
 *
 * \return          STATUS              GiM_OK - if success
 *                                      GIM_ERROR - if failure
 *
 * \post            On Valid EMM, EPG should be notified, Ignore Otherwise.
 *
 ******************************************************************************/

GiM_STATUS
    TRIGGERHANDLER_UpdateConfigData(_in_ ULONG duEmmHandle, ULONG girgit_action, BOOLEAN is_success);

/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_ChangeUpdateMode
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
    TRIGGERHANDLER_ChangeUpdateMode(_in_ ULONG duEmmHandle,_in_ UBYTE update_mode);


/*****************************************************************************
 *
 *  Function Name : TRIGGERHANDLER_HandleGirgitURL
 *
 *****************************************************************************/
/*!
 * \brief           This is an interface API to handle the received Girgit URL.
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
    TRIGGERHANDLER_HandleGirgitURL(_in_ void *data);

/*! @} */
/* End of TRIGGERHANDLER_FUNCTIONS group */


/* Internal to Sub System */
GiM_STATUS
    TRIGGERHANDLER_NotifyTrigger(_in_ UBYTE girgit_action,
        _in_ E_GiM_TRIGGER_TYPE trigger_type, _in_ void* update_data);

GiM_STATUS
    TRIGGERHANDLER_GetTriggerControl(_in_ NVRAM_GIRGIT_INFO *girgitInfo,
        _out_ TRIGGER_CONTROL* trigger_control);

GiM_STATUS TRIGGERHANDLER_HandleTimeNotification(void);

GiM_STATUS TRIGGERHANDLER_HandleResolutionChange(ULONG skin_id,E_GiM_RESOLUTION resolution);
GiM_STATUS  TRIGGERHANDLER_SetEMMActionToRemove(E_GiM_EMM_CATEGORY emm_category);

#endif /* !_TRIGGER_HANDLER_H_ */

