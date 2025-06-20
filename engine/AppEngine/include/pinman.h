/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  PinManager
*  File Name           :  pinman.h
*  Author              :  saravananr
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _PINMAN_H_
#define _PINMAN_H_

/* Pin State Change Update Event
   NOTE: Directly corresponds to JAVA values in interface PinStateChangeEvent.
   Any changes should in below values should be reflected in the corresponding
   java files also.
 */
typedef enum _PIN_STATE_UPDATE
{
    PIN_STATE_UPDATE_NONE = 0,
    PIN_STATE_UPDATE_INTERVAL_EXPIRED = 1,
    PIN_STATE_UPDATE_UNLOCKED = 2

} PIN_STATE_UPDATE;

/* Generic Pin Type Value
   NOTE: Directly corresponds to JAVA values in interface PinType.
   Any changes in below values should be reflected in the corresponding
   java files also.
 */
typedef enum _GENERIC_PIN_TYPE
{
    GENERIC_PIN_TYPE_INVALID,           /* 0 */
    GENERIC_PIN_TYPE_CARD,              /* 1 */
    GENERIC_PIN_TYPE_AUTO,              /* 2 */
    GENERIC_PIN_TYPE_NV_1,              /* 3 */
    GENERIC_PIN_TYPE_NV_2,              /* 4 */
    GENERIC_PIN_TYPE_MAX                /* 5 - Should be last always */

} GENERIC_PIN_TYPE;


/* Auto Generated Pin Algorithm Id
   Used for Client Definitions
*/
typedef enum _AUTO_GEN_PIN_TYPE
{
    AUTO_GEN_PIN_ALGO_NONE,           	/* 0 */
    AUTO_GEN_PIN_ALGO_KBW,              /* 1 */
    AUTO_GEN_PIN_ALGO_VIDEOCON,         /* 2 */
    AUTO_GEN_PIN_ALGO_MAX               /* 3 - Should be last always */

} AUTO_GEN_PIN_TYPE;

/* Enumerations matching with PinManager.java such as VOD_PIN, SECONDARY_PIN
*/
typedef enum _PIN_USE_CASE_TYPE
{
    PIN_USE_CASE_TYPE_INVALID = -1,
    PIN_USE_CASE_TYPE_VOD = 0,
    PIN_USE_CASE_TYPE_SECONDARY = 1,
    PIN_USE_CASE_TYPE_MAX = 2
} PIN_USE_CASE_TYPE;

/* Pin Manager's return status
   NOTE: Directly corresponds to JAVA values in class PinManagerImpl.
   Any changes should in below values should be reflected in the corresponding
   java files also.
 */
#define PINMAN_STATUS_WRONG_PIN                 (0x1000)
#define PINMAN_STATUS_PIN_LOCKED                (0x1001)
#define PINMAN_STATUS_INVALID_PIN_TYPE          (0x1002)
#define PINMAN_STATUS_LOCK_NOT_SUPPORTED        (0x1003)

/* Callback Declaration */
typedef void (*PINMAN_CALLBACK)(GENERIC_PIN_TYPE pin_type, PIN_STATE_UPDATE state);
typedef void (*PINMAN_LEGACY_CALLBACK)(_in_ USHORT remaining_time);

/*****************************************************************************
* Function Name :   ENGAPIPinManVerify
* Description   :   Method to verify the passoword
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   IN : pin - Pin to be verified
*                   IN : pin_len - Pin Length
*                   IN : can_lock - Is lock enabled in case wrong password
*
* Returns       :   STATUS
*                       OK - Password is correct
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_PIN_LOCKED - Pin is locked
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*****************************************************************************/
STATUS ENGAPIPinManVerify(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len, _in_ BOOLEAN can_lock);

/*****************************************************************************
* Function Name :   ENGAPIPinManIsLocked
* Description   :   Method to check if the give pin is locked or not
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   OUT: is_locked - Is locked or not
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*                       PINMAN_STATUS_LOCK_NOT_SUPPORTED - Lock feature is not
*                           supported for this pin
*****************************************************************************/
STATUS ENGAPIPinManIsLocked(_in_ GENERIC_PIN_TYPE pin_type, _out_ BOOLEAN *is_locked);

/*****************************************************************************
* Function Name :   ENGAPIPinManGetTriesLeft
* Description   :   Method to get the number of tries left
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   OUT: tries - Number of tries left
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*                       PINMAN_STATUS_LOCK_NOT_SUPPORTED - Locke feature is not
*                           supported for this pin
*****************************************************************************/
STATUS ENGAPIPinManGetTriesLeft(_in_ GENERIC_PIN_TYPE pin_type, _out_ UBYTE *tries);

/*****************************************************************************
* Function Name :   ENGAPIPinManGetTimeLeft
* Description   :   Method to get the time left
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   OUT: time_in_mins - Time left in mins
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*                       PINMAN_STATUS_LOCK_NOT_SUPPORTED - Locke feature is not
*                           supported for this pin
*****************************************************************************/
STATUS ENGAPIPinManGetTimeLeft(_in_ GENERIC_PIN_TYPE pin_type, _out_ UBYTE *time_in_mins);

/*****************************************************************************
* Function Name :   ENGAPIPinManSetPinEnable
* Description   :   Method to set the state of the pin
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   IN : state - New State (enable/disable)
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*                       PINMAN_STATUS_LOCK_NOT_SUPPORTED - Locke feature is not
*                           supported for this pin
*****************************************************************************/
STATUS ENGAPIPinManSetPinEnable(_in_ GENERIC_PIN_TYPE pin_type, _in_ BOOLEAN state);

/*****************************************************************************
* Function Name :   ENGAPIPinManIsPinEnabled
* Description   :   Method to check whether the pin is enabled or disabled
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   OUT: state - Current State (enable/disable)
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*                       PINMAN_STATUS_LOCK_NOT_SUPPORTED - Locke feature is not
*                           supported for this pin
*****************************************************************************/
STATUS ENGAPIPinManIsPinEnabled(_in_ GENERIC_PIN_TYPE pin_type, _out_ BOOLEAN *state);

/*****************************************************************************
* Function Name :   ENGAPIPinManSetPinState
* Description   :   Method to set the state of use case
*
* Parameters    :   IN : use_case_type - Type use case for which state need to be set
*                   OUT: state - Current State (enable/disable)
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_INVALID_USE_CASE_TYPE - Invalid use case type
*****************************************************************************/
STATUS ENGAPIPinManSetPinState(_in_ ULONG use_case_type, _in_ BOOLEAN state);

/*****************************************************************************
* Function Name :   ENGAPIPinManSetPinUseCaseTypeConfig
* Description   :   Method to set the state of use case
*
* Parameters    :   IN : max_num_use_case_types - aximum number of PIN use case types defined by Engine
*                   IN: use_case_types - Array of Use case values for the use case typeA
*
* Returns       :   STATUS
*                       OK - Success
*                       ERROR - Failure
*****************************************************************************/

STATUS ENGAPIPinManSetPinUseCaseTypeConfig(_in_ UBYTE max_num_use_case_types, _in_ BYTE *use_case_types);

/*****************************************************************************
* Function Name :   ENGAPIPinManIsPinPoupEnabled
* Description   :   Method to check whether the pin pop up is enabled or disabled for this use case
*
* Parameters    :   IN : use_case_type - Type of use case whose state need to be returnned
*                   OUT: state - Current State (enable/disable)
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_INVALID_USE_CASE_TYPE - Invalid use case type
*****************************************************************************/
STATUS ENGAPIPinManIsPinPoupEnabled(_in_ ULONG use_case_type, _out_ BOOLEAN *state);

/*****************************************************************************
* Function Name :   ENGAPIPinManRegisterCallback
* Description   :   Method to register the callback (only for native)
*
* Parameters    :   IN : clbk - Callback
*
* Returns       :   STATUS
*                       OK - Success
 *****************************************************************************/
STATUS ENGAPIPinManRegisterCallback(_in_ PINMAN_CALLBACK clbk);

/*****************************************************************************
* Function Name :   ENGAPIPinManIsDefaultPasswordChanged
* Description   :   Method to check if the give pin has default password or it
*                   has been changed. Applicable only for secondary pin.
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   OUT: is_default - Is Default pin or not
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*                       PINMAN_STATUS_LOCK_NOT_SUPPORTED - Locke feature is not
*                           supported for this pin
*****************************************************************************/
STATUS ENGAPIPinManIsDefaultPasswordChanged(_in_ GENERIC_PIN_TYPE pin_type,
    _out_ BOOLEAN *is_default);

/*****************************************************************************
* Function Name :   ENGAPIPinManChangePin
* Description   :   Method to change the pin
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   IN : pin - New Pin
*                   IN : pin_len - Length of the pin
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*                       PINMAN_STATUS_LOCK_NOT_SUPPORTED - Locke feature is not
*                           supported for this pin
*****************************************************************************/
STATUS ENGAPIPinManChangePin(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len);

/*****************************************************************************
* Function Name :   ENGAPIPinManChangePinWithMasterPin
* Description   :   Method to change the pin using master pin to be used only when old pin is not known and
*                   local smart card pin has to be updated with pin set in cloud
*                   USE CASE: When cloud and card pin are different, and user enters cloud pin,
*                   DCTAP validates cloud pin and on success calls for updation of card pin using this API.
*                   So the same pin can be used in case of box not connected to network.
*
* Parameters    :   IN : pin_type - Type of the pin to be verified
*                   IN : pin - New Pin
*                   IN : pin_len - Length of the pin
*
* Returns       :   STATUS
*                       OK - Success
*                       PINMAN_STATUS_WRONG_PIN - Wrong pin
*                       PINMAN_STATUS_INVALID_PIN_TYPE - Pin Type is not suppored
*                       PINMAN_STATUS_LOCK_NOT_SUPPORTED - Locke feature is not
*                           supported for this pin
*****************************************************************************/
STATUS ENGAPIPinManChangePinWithMasterPin(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
                                                        _in_ USHORT pin_len);

/*****************************************************************************
* Function Name :   ENGAPIPinManStartCardPinLegacyTimer
* Description   :   Method to start the pin timer for legacy interfaces
*
* Parameters    :   None
*
* Returns       :   STATUS
*                       OK - Success
*****************************************************************************/
STATUS ENGAPIPinManStartCardPinLegacyTimer(void);

/*****************************************************************************
* Function Name :   ENGAPIPinManRegisterLegacyCallback
* Description   :   Method to set the callback for legacy interfaces
*
* Parameters    :   IN : clbk - Callback to register
*
* Returns       :   STATUS
*                       OK - Success
*****************************************************************************/
STATUS ENGAPIPinManRegisterLegacyCallback(_in_ PINMAN_LEGACY_CALLBACK clbk);


/*****************************************************************************
* Function Name :   PINMAN_Init
* Description   :   Method to initialize the pin manager module
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
void PINMAN_Init(void);

/*****************************************************************************
* Function Name :   PINMAN_SetSecondaryPassword
* Description   :   Method to set secondary password to Nvram
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
STATUS PINMAN_SetSecondaryPassword(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len);

/*****************************************************************************
* Function Name :   PINMAN_VerifySecondaryPin
* Description   :   Method to Verify secondary pin
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
STATUS PINMAN_VerifySecondaryPin(UBYTE *pin, USHORT pin_length, GENERIC_PIN_TYPE pin_type);

/*****************************************************************************
* Function Name :   PINMAN_HandleResetPinInNvram
* Description   :   Method to handle PIN (stored in NVRAM) reset EMM
*
* Parameters    :   None
*
* Returns       :   STATUS
*****************************************************************************/
STATUS PINMAN_HandleResetPinInNvram(UBYTE* payload);

/*****************************************************************************
* Function Name :   PINMAN_GetVODPinEnabledStatus
* Description   :   Method to get the VOD PIN enabled status
*
* Parameters    :   None
*
* Returns       :   VOD PIN enabled or disabled
*****************************************************************************/
BOOLEAN PINMAN_GetVODPinEnabledStatus(void);
#endif /* _PINMAN_H_ */

