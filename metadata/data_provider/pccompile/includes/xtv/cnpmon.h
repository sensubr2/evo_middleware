/*
    @mainpage cnpmon.h -- XTV Services (CNPMON) public include file
 
    This file contains all definitions required for access to the XTV Services
    (CNPMON) component's interface for record drive.
  
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CNPMON_H_
#define CNPMON_H_

#include <stdint.h>

#include "xtvtypes.h"
#include "meta_ext_rasp.h"
#include "cnpmon_core.h"

/******************** TYPE DEFINITIONS ****************************************/

#define CNPMON_NULL_HANDLE	(XULONG)-1					 /*!< @brief Invalid CNPMON handle */
/** @brief CNPMON_HANDLE */
typedef XULONG  CNPMON_HANDLE;

/** @brief CNPMON_INIT_STATUS different values */
typedef enum CNPMON_INIT_STATUS {
	E_CNPMON_INIT_STATUS_UNDEFINED = 0,
	E_CNPMON_INIT_STATUS_INITIALIZED,
	E_CNPMON_INIT_STATUS_NOT_INITIALIZED,
	E_CNPMON_INIT_STATUS_INITIALIZING,
		
	E_CNPMON_INIT_STATUS_LAST
} CNPMON_INIT_STATUS;

/*===========================================================================*/
/** @brief Start monitoring callback function{ASYNC}
 *
 *   This function is called whenever the initialization of cnp monitoring has
 *   completed.
 *   A pointer to this function is passed when MetaRegRecordStartNotify is
 *   called.
 *
 *  @param[in] cnpmonHandle        A handle of a cnpmon context
 *     
 */
/*===========================================================================*/
typedef void    (*CNPMON_START_MONITOR) (CNPMON_HANDLE cnpmonHandle,XCONNECTION xcon);

/*===========================================================================*/
/** @brief Stop monitoring callback function{ASYNC}
 *
 *   This function is called whenever the monitoring session is stopped and all 
 *   resources have been freed.      
 *
 *  @param[in] cnpmonHandle        A handle of a cnpmon context             
 *    
 */
/*===========================================================================*/
typedef void    (*CNPMON_STOP_MONITOR) (CNPMON_HANDLE cnpmonHandle,XCONNECTION xcon);

/*===========================================================================*/
/** @brief The CNP event callback function{ASYNC}
 *
 *   This function will be called whenever a CNP event comes from the RASP
 *   It will notify CNP packect number
 *
 *  @param[in] xcon The xcon that is releated to the RASP event
 *  @param[in] packet_number The packet number of the CNP
 *    
 */
/*===========================================================================*/
typedef void    (*CNP_MON_EVENT_LISTENER) (uint32_t xcon, XI64 packet_number);


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/
/*===========================================================================*/
/**	  @brief CNPMON Initialization function 
  *
  *   This function initialize CNPMOM moudule. This function must be called 
  *   before using any cnpmon functionality.
  *
  *   @param[in] 
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_Init(void);

/*===========================================================================*/
/**   @brief CNPMOM Termination function
  *
  *	  This function Terminate CNPMON moudule.
  *
  *   @param[in] 
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurre
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_Term(void);

/*===========================================================================*/
/**   @brief Register CNP notification function
  *
  *	  This function is called at initialization time, to save a pointer to the
  *	  CNP event notification function. Note that the same function is
  *   used for all monitoring contexts.
  *   Used only in CDI systems.
  *
  *   @param[in] cnpEventListenerCbFn - CNP notification function
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_RegCnpEventNotify(CNP_MON_EVENT_LISTENER cnpEventListenerCbFn);

/*===========================================================================*/
/**   @brief  Register start monitoring notification function
  *	
  *	  This function is called at initialization time, to save a pointer to the
  *	  start monitoring notification function. 
  *	  Note that the same function is used for all monitoring contexts.
  *   Used only in CDI systems.
  *
  *   @param[in] cnpStartNotifyCbFn -  start monitoring notification function
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_RegCnpStartMonitoringNotify(CNPMON_START_MONITOR cnpStartNotifyCbFn);

/*===========================================================================*/
/**   @brief  Register stop monitoring notification function
  *	
  *	  This function is called at initialization time, to save a pointer to the
  *	  stop monitoring notification function. 
  *	  Note that the same function is used for all monitoring contexts.
  *   Used only in CDI systems.
  *
  *   @param[in] cnpStopNotifyCbFn -  stop monitoring notification function
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_RegCnpStopMonitoringNotify(CNPMON_STOP_MONITOR cnpStopNotifyCbFn);

/*===========================================================================*/
/**   @brief Start Monitoring the CNP event
  *
  *	  This function enable client to receive CNP event notifications from RASP,
  *   by openning a BDL session versus the meta data,and register to recieve CNP
  *   notification from meta_ext_rasp.
  *	  All CNP notification are sent to the client CB function.
  *   Note: CNPMON_StartConnection must called before.
  *   Used only in CDI systems.
  *
  *   @param[in] xcon - XTV Connection handle, identifying the source and
  *                      destination of the recording
  *
  *    @param[out] handle - if CNPMON_STATUS_OK, set to new CNP Handle, otherwise, 
  *						   CNPMON_NULL_HANDLE.
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_StartMonitoring(XCONNECTION xcon, CNPMON_HANDLE * handle);

/*===========================================================================*/
/**   @brief stop Monitoring the CNP event
  *
  *	  This function disable client from receiving CNP event notifications,
  *	  and close the BDL session.
  *   Used only in CDI systems.
  *
  *   @param[in] handle - the CNP Handle for the required recording.
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_StopMonitoring(CNPMON_HANDLE handle);

#endif											 /* CNPMON_H_ */
