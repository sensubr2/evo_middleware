/*
    @mainpage cnpmon_core.h -- XTV Services (CNPMON) public include file
 
    This file contains all definitions required for access to the XTV Services
    (CNPMON) component.
	This file is using as an interface between core and CNPMON.
  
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

#ifndef CNPMON_CORE_H_
#define CNPMON_CORE_H_


/******************** TYPE DEFINITIONS ****************************************/

/** @brief CNPMON_STATUS different values */
typedef enum _CNPMON_STATUS {
	CNPMON_STATUS_UNDEFINED = 0, 
	CNPMON_STATUS_OK,     /* ok */
	CNPMON_STATUS_ERROR, /* error */
	CNPMON_STATUS_IN_USE, /* no free contexts to open new connection */
	CNPMON_STATUS_LAST

} CNPMON_STATUS;

/*===========================================================================*/
/** @brief Skip record callback function {SYNC}
 *
 *   This callback is called during BDL record,in case that the recording 
 *   buffer is out of alignment. (packet lost).
 *   As a result of this call, the drivers will perform a record "skip" 
 *	 operation - write any content buffered for the current recording to disk 
 *	 and continue writing to disk using a new file system allocation unit.
 *   Used only in HDI systems.
 *	  
 *	@param[in] xcon - XTV Connection handle, identifying the source and
 *                    destination of the recording		
 *  @param[out] last_written_offset - the offset in packets of the last packet
 *				                      written to disk by the record driver 				
 *  @param[out] last_buffered_offset - the offset in packets of the last packet buffered
 *									   before this call is made	
 *	@return XSTATUS_OK if successful
 *
 *	@return XSTATUS_ERROR if an error occurred
 */
/*===========================================================================*/
typedef XSTATUS (*SKIP_RECORD_REQUEST)	(XCONNECTION xcon,
									     XULONG *last_written_offset_packets,
									     XULONG *last_buffered_offset_packets);


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/


/*===========================================================================*/
/**   @brief start new connection vs cnpmon. 
  *
  *   @param[in] xcon - XTV Connection handle, identifying the source and
  *                      destination of the recording
  *
  *	  @param[in] type - recoeding type
  *
  *	  @param[in] file_name - recoeding file name
  *
  *	  @return CNPMON_STATUS_OK if successful
  *		
  *	  @return CNPMON_STATUS_IN_USE if no availble context to use.(too many open connections)
  *
  *	  @return CNPMON_STATUS_ERROR if other error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_StartConnection(XCONNECTION xcon, XCON_TYPE type, XUCHAR *file_name);

/*===========================================================================*/
/**   @brief stop the connection vs cnpmon.
  *
  *   @param[in] xcon -  XTV Connection handle, identifying the source and
  *                      destination of the recording
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_StopConnection(XCONNECTION xcon);

/*===========================================================================*/
/**   @brief return the type of the required recording
  *	  
  *   @param[in] xcon - XTV Connection handle, identifying the source and
  *                      destination of the recording
  *
  *	  @param[out] type - recording type
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_GetConnectionType(XCONNECTION xcon, XCON_TYPE *type);

/*===========================================================================*/
/**   @brief return the cnp PID for the required recording
  *
  *   @param[in]  xcon - XTV Connection handle, identifying the source and
  *                      destination of the recording
  *
  *   @param[out] cnp_pid - CNP PID for the recording.
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_GetCnpPid(XCONNECTION xcon, XUSHORT *cnp_pid);

/*===========================================================================*/
/**   @brief Register skip record request CB function 
  *	
  *	  This function is called at initialization time, to save a pointer to the
  *	  skip record request function. 
  *   Used only in HDI systems.
  *
  *   @param[in] skipRecordCbFn -  skip record callback function
  *
  *	  @return CNPMON_STATUS_OK if successful
  *
  *	  @return CNPMON_STATUS_ERROR if an error occurred
  */
/*===========================================================================*/
CNPMON_STATUS         CNPMON_RegSkipRecordRequest(SKIP_RECORD_REQUEST skipRecordCbFn);

#endif											 /* CNPMON_H_ */
