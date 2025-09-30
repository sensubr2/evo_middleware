/*  ================================================================================================
    Copyright © 2018-2019 by Synamedia. All rights reserved

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation is vested in NDS Limited and may not be
    used except in accordance with the terms of the license that you have entered into with NDS
    Limited. Use of this material without an express license from NDS Limited shall be an
    infringement of copyright and any other intellectual property rights that may be incorporated
    with this material. This software is intended for internal use only and is supplied "AS-IS" with
    no other warranty expressed or implied.
    ================================================================================================

    Product Name:       Videoguard DRM
    Component Name:     DRM SAC and Activation Monitor (DSAM)

    @brief              dsam_exception.h
                        Exception object API interface exported by DSAM

    ============================================================================================= */

#ifndef H_DSAMEXCEPTION
#define H_DSAMEXCEPTION

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>

typedef enum
{
    DSAM_EXCEPTION_STATUS_UNDEF = 0,
    DSAM_EXCEPTION_STATUS_FINAL,
    DSAM_EXCEPTION_STATUS_INTERMEDIATE
} DSAM_EXCEPTION_STATUS;

/******************************************************************************/
/*  Exception object
    Exception object will be used to allow multiple media connections to request for DSAM license recovery with no dependency between them.
    Exception handling is needed for license error recovery.
    Used to notify DSAM about License creation failure in order to:
    - Give DSAM an opportunity to recover from the failure (e.g. create SAC with the HE if the error is of the lack of SAC type)
    - Update the exception_blob with information of whether this is an final or intermediate error (e.g. can be possible fixed by SAC creation) for display to user.
*******************************************************************************/
int32_t DSAM_Exception_CreateObject(uint32_t *handle);
int32_t DSAM_Exception_DestroyObject(uint32_t handle);

/* Setting a notification function that should be called on any change of exception_blob of Exception object
    Notification will be called currently in 2 cases:
    - After initial DSAM_Exception_SetException to notify of exception_blob being ready to be read by DSAM_Exception_GetUpdatedException
    - When intermediate error is changed to final error

    Note: it will not be called in case when intermediate error will be changed to no error at all.
    In this case MW will get a successful license notification and is expected to close the Exception Object.
    */
typedef int32_t DSAM_Exception_Notify(uint32_t handle);
int32_t DSAM_Exception_SetNotify(uint32_t handle, DSAM_Exception_Notify *notify_func);

/*
    Setting License handle and expection_blob received from License operations failure

    handle [in]             - handle of the Exception object
    license [in]            - handle of the License object on which this error was received
    exception_blob [in]     - exception_blob buffer
    length [in]             - length of exception_blob

*/
int32_t DSAM_Exception_SetException(uint32_t handle, uint32_t license, const uint8_t *exception_blob, uint32_t length);

/*
    Getting updated License expection_blob

    handle [in]                 - handle of the Exception object
    exception_blob [in, out]    - exception_blob buffer
    length [in, out]            - length of buffer allocated [in] and returned [out] in exception_blob.

    On insufficient length given, an error will be returned (which error) with expected length in the field length.
*/
int32_t DSAM_Exception_GetUpdatedException(uint32_t handle, uint32_t *exception_status, uint8_t *exception_blob, uint32_t *length);

#ifdef __cplusplus
}
#endif

#endif
