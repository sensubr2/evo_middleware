/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  quickset
*  File Name           :  qs.h
*  Author              :  sabthang
*
*  Description         :  Header file for Quickset IR remote component
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef __QS_IR_H__
#define __QS_IR_H__

#ifdef __cplusplus
extern "C"{
#endif

/*project defines or configurations*/

/* component defines */
#define CODESET_IDENDIFIER_OFFSET_IN_CODESET_NAME               (0) /* Device type offset in the codeset name, ex. if codeset is "T1480" then Device type referred from 'T' */
#define VOLUME_LOCK_NUM_OFFSET_IN_CODESET_NAME                  (1) /* Volume Lock number offset in the codeset name, ex. if codeset is "T1480" then volume lock number as 1480 */

/*Max Device type */
#define QS_CODESET_IDENDIFIER_TV_NORMAL_MODE                    'T'
#define QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_R            'R'
#define QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_A            'A'
#define QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_M            'M'
#define QS_CODESET_IDENDIFIER_TV_DISCRETE_MODE                  'E'
#define QS_CODESET_IDENDIFIER_AMP_DISCRETE_MODE                 'G'
#define QS_CODESET_IDENDIFIER_STB_DISCRETE_MODE                 'U'

/*Max length of volume lock buffer */
#define QS_TV_VOLUME_LOCK_BUFFER_LENGTH                         (18)
#define QS_AMP_VOLUME_LOCK_BUFFER_LENGTH                        (18)
#define QS_STB_VOLUME_LOCK_BUFFER_LENGTH                        (18)

/*TV volume lock offset */
#define QS_TV_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_MSB            (9)
#define QS_TV_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_LSB            (10)
#define QS_TV_VOLUME_LOCK_OFFSET_CODESET_MODE_MASK              (12)
#define QS_TV_VOLUME_LOCK_OFFSET_MODE_KEY_MASK                  (12)

/*Amplifier volume lock offset */
#define QS_AMP_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_MSB           (9)
#define QS_AMP_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_LSB           (10)
#define QS_AMP_VOLUME_LOCK_OFFSET_CODESET_MODE_MASK             (12)
#define QS_AMP_VOLUME_LOCK_OFFSET_MODE_KEY_MASK                 (12)

/*Max length of codeset name */
#define QS_CODESET_NAME_MAX_LENGTH                              (10)

/*Remote data offser */
#define QS_REMOTE_HEADER_LENGTH                                 (4)
#define QS_REMOTE_INFO_SIZE_PER_DEVICE                          (16)
#define QS_REMOTE_MODE_OFFSET                                   (4)
#define QS_REMOTE_CODESET_OFFSET                                (7)
#define QS_REMOTE_VOLUMELOCK_OFFSET                             (10)

/*typedefs*/
typedef struct _QS_PAYLOAD_IR_CB
{
    QS_INT8 codeset_name[QS_CODESET_NAME_MAX_LENGTH]; /* Name of the given codset image */
    QS_UINT8  *image;       /* Pointer to downlodable codset image */
    QS_UINT32 image_len;    /* length of the codset image */
}QS_PAYLOAD_IR_CB;

/*prototypes*/
/*****************************************************************************
* Function Name :   QSIR_RegisterModuleSetup
* Description   :   API to register IR callbacks with quickset.
* Parameters    :   NONE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS  QSIR_RegisterModuleSetup(void);

/*****************************************************************************
* Function Name :   QSIR_GetVolumeLockBuffers
* Description   :   API to get volume lock buufer for IR remote.
* Parameters    :   codeset_name - IR remote codeset name
*                   volumelock_buffer - pointer to volume lock buffer
*                   stb_volumelock_buffer - pointer to volume lock buffer for stb
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS  QSIR_GetVolumeLockBuffers(_in_ QS_INT8 *codeset_name, _in_ QS_VOLUME_LOCK_KEY_VALUE lock_key, _out_ QS_UINT8 *volumelock_buffer, _out_ QS_UINT8 *stb_volumelock_buffer);

/*****************************************************************************
* Function Name :   QSIR_GetKeyValueFromCodeset
* Description   :   API to get volume lock from the codeset given by the RF Remote.
* Parameters    :   codeset_name - IR remote codeset name
* Changes       :
* Returns       :   QS_VOLUME_LOCK_KEY_VALUE - volume lock value
*****************************************************************************/
QS_VOLUME_LOCK_KEY_VALUE QSIR_GetKeyValueFromCodeset(_in_ QS_INT8 *codeset_name);

/*****************************************************************************
* Function Name :   QSIR_GetVolumeKeyLockFromDeviceType
* Description   :   API to get volume lock based on the selected device type.
* Parameters    :   device_type - Device type
* Changes       :
* Returns       :   QS_VOLUME_LOCK_KEY_VALUE - volume lock value
*****************************************************************************/
QS_VOLUME_LOCK_KEY_VALUE QSIR_GetVolumeKeyLockFromDeviceType(QS_DEVICE_TYPE device_type);

#ifdef __cplusplus
}
#endif

#endif /* __QS_IR_H__ */

