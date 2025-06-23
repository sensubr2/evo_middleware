/*******************************************************************************
 *                         Copyright (c) 2012  : NDS                           *
 *                                                                             *
 *           P R O P R I E T A R Y        C O N F I D E N T I A L              *
 *                                                                             *
 *  The copyright of this document is vested in NDS Limited. without           *
 *  whose prior written permission its contents must not be published,adapted  *
 *  or reproduced in any form or disclosed or issued to any third party.       *
 ******************************************************************************/

/*! \file sdbm_init.h
 *  \brief Service Database Manager Initialisation module.
 *
 *  This module is resposible for initialising and managing sdbm's client,
 *  initialising sdbm module during task creation
 *
 *  \author RavichandranR
 */


#ifndef _SDBMINIT_H_
#define _SDBMINIT_H_


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define SDBM_MAX_NUM_CLIENT 11

/** Macro used for locking/unlocking SDBM **/
#define LOCK_SDBM   SDBMINIT_GetSdbmLock()
#define UNLOCK_SDBM SDBMINIT_ReleaseSdbmLock()

/** Macro used for locking/unlocking ShadowDb **/
#define LOCK_SHADOWDB SDBMINIT_GetShadowDbLock()
#define UNLOCK_SHADOWDB SDBMINIT_ReleaseShadowDbLock()

/*******************************************************************************
 *                  Public Function Prototypes (Intra module)                  *
 ******************************************************************************/

/*! \brief This funtion is used to initialise the module during the sdbm
 *  task creation
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMINIT_Initialise (void);

/*! \brief It is used to register the client entry in the list
 *  \param[in] client_params Pointer to Client specific parameters.
 *  \param[out] handle Pointer to store the handle.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMINIT_AddClient (SDBM_CLIENT_PARAMS *client_params, SDBM_CLIENT_HANDLE *handle);

/*! \brief It is used to deregister the client entry in the list
 *  \param[in] handle Handle to the client.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMINIT_RemoveClient (SDBM_CLIENT_HANDLE handle);

/*! \brief It is used to register the client entry in the list
 *  \param[in] event Info about the event.
 *  \param[in] Payload information for the particular event.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMINIT_NotifyClient(SDBM_CLIENT_HANDLE handle, ULONG event,
    void *payload);

/*! \brief Acquires SDBM lock.
 *  \retval void
 */
void SDBMINIT_GetSdbmLock (void);

/*! \brief Releases SDBM lock.
 *  \retval void
 */
void SDBMINIT_ReleaseSdbmLock (void);

/*! \brief Acquires Shadow lock.
 *  \retval void
 */
void SDBMINIT_GetShadowDbLock (void);

/*! \brief Releases Shadow lock.
 *  \retval void
 */
void SDBMINIT_ReleaseShadowDbLock (void);

/*! \brief Acquires client db lock.
 *  \retval void
 */
void SDBMINIT_GetClientDBLock (void);

/*! \brief Releases client db lock.
 *  \retval void
 */
void SDBMINIT_ReleaseClientDBLock (void);

#endif /* _SDBM_INIT_H_ */

