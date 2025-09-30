#ifndef _SSM_INIT_H_
#define _SSM_INIT_H_

/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

typedef enum {
  SsmRunLevelRequestUndef=0, /*!< @brief Undefined value.*/
  SsmRunLevelRequestInitialise, /*!< @brief This is a request for the server side of the component to intialise IPC (if used) and begin listening on its IPC interfaces.*/
  SsmRunLevelRequestPrepare, /*!< @brief This is a request for the component to enter Initialised state.*/
  SsmRunLevelRequestActive, /*!< @brief This is a request for the component to enter Active state.*/
  SsmRunLevelRequestPVR,    /*!< @brief This is a request for the component to enter PVR state */
  SsmRunLevelRequestStandby, /*!< @brief This is a request for the component to enter Standby state.*/
  SsmRunLevelRequestShutdown, /*!< @brief This is a request for the component to enter Shutdown state.*/
  SsmRunLevelRequestLastValue /*!< @brief LastValue*/
} SsmRunLevelRequest;

typedef enum SsmRunLevelNotification_Tag
{
    SsmRunLevelNotificationUndef = 0,
    SsmRunLevelNotificationInitialised,    /*!< @brief This state indicates that the server side of the
                                                         component has its external interfaces and begun listening on these interfaces,
                                                         this includes launching any listener threads and preparing any data required.*/
    SsmRunLevelNotificationPrepared,       /*!< @brief This indicates that the component is ready to enter the running state,
                                                         all data and threads required to run should have been initialised,
                                                         all client interfaces should have been initialised with a call the COMP_IF_Init.
                                                         No client library functions other than the SYSINIT_API functions
                                                         and the COMP_IF_Init functions should be called in this state.*/
    SsmRunLevelNotificationActive,         /*!< @brief This state indicates that the component is operating
                                                         normally, the component may use external interfaces and client libraries fully
                                                         in this state.*/
    SsmRunLevelNotificationPVR,            /*!< @brief This state indicates that the disk partitions are ready and that
                                                         PVR activities can start. */
    SsmRunLevelNotificationStandby,        /*!< @brief This state indicates that the component should enter the standby state,
                                                         exactly what is required from a component in standby state is not covered by
                                                         this document at the current time. This is currently not implemented.
                                                         The component may use external interfaces and client libraries fully in this state.*/
    SsmRunLevelNotificationShutdown,       /*!< @brief This state indicates that the component is ready to be shut down, the
                                                         component should have terminated all of its threads, freed all of its dynamic memory,
                                                         and terminated all client library interfaces it has been using before entering this state.*/
    SsmRunLevelNotificationLastValue
}   SsmRunLevelNotification;

#endif


