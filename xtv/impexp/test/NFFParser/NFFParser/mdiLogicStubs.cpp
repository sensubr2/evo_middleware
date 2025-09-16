#include "stdafx.h"

#include "mdi_logic.h"


/*===========================================================================*/
/**   @brief Initialize the MDI Logic module
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAILURE If this request failed due to general error
  */
/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicInit() {
	return MDI_LOGIC_SUCCESS;
}

/*===========================================================================*/
/**   @brief Opens a progressive download session
  *
  *   ************************************************************************
  *	  * This function could not be called by several tasks simultaneously!!! *
  *   ************************************************************************
  *
  *   @param[out] pContextHandle a unique handle to the PDL context
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAILURE If this request failed due to general error
  *	  @return MDI_LOGIC_FAIL_NO_AVAIL_CONTEXT If this request failed due to
  *           lack of available context handle IDs
  */
/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicOpenPdlSession(MDI_LOGIC_CONTEXT    *pContextHandle) {
	*pContextHandle = 13;
	return MDI_LOGIC_SUCCESS;
}

/*===========================================================================*/
/**   @brief Close a progressive download session
  *
  *   ************************************************************************
  *	  * This function could not be called by several tasks simultaneously!!! *
  *   ************************************************************************
  *
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[out] pMdiFilesStatus The status of the Metadata files at the end
  *               of the post-processing, indicated by one of the following
  *               values:
  *               MDI_LOGIC_SUCCESS
  *					The Metadata files were successfully processed
  *               MDI_LOGIC_FAILURE
  *					The post-processing of the Metadata files failed due to
  *					general error
  *               MDI_LOGIC_MISSING_EVENT
  *					The post-processing of the Metadata files failed due to 
  *					the fact that expected events (like at least one PMT 
  *					etc.), were not found during the iteration over all the
  *					PDL events via the ImpExp’s calls to 
  *					MdiLogicCheckPdlEventData
  *               MDI_LOGIC_UNEXPECTED_EVENT
  *					The post-processing of the Metadata files failed due to 
  *					the fact that unexpected events were found during the 
  *                 iteration over all the PDL events via the ImpExp’s calls
  *                 to MdiLogicCheckPdlEventData
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAILURE If this request failed due to general error
  *	  @return MDI_LOGIC_FAIL_INVALID_CONTEXT This request failed due to 
  *           invalid context parameter
  *   @pre a progressive download session is opened for the given context
  *        handle
  */
/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicClosePdlSession(
	MDI_LOGIC_CONTEXT    contextHandle,
	MDI_LOGIC_STATUS     *pMdiFilesStatus) {
	
		*pMdiFilesStatus = MDI_LOGIC_SUCCESS;
		return MDI_LOGIC_SUCCESS;
}

/*===========================================================================*/
/**   @brief Checks a single progressive download event data
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] pPdlEvent the PDL event to be checked against the Metadata
  *              Logic requirements
  *              (for this type definition please refer to XT-T878 
  *              ImpExp – Metadata Indexer Interface)
  *	  @return MDI_LOGIC_SUCCESS If the PDL event data verification resulted
  *			  in success
  *	  @return MDI_LOGIC_FAILURE If the PDL event data verification failed due
  *			  to general error
  *	  @return MDI_LOGIC_FAIL_INVALID_CONTEXT If the PDL event data 
  *           verification failed due to invalid context parameter
  *	  @return MDI_LOGIC_OUT_OF_ORDER If the PDL event data verification failed
  *			  due to event with out of order packet number (or time)
  *	  @return MDI_LOGIC_MISSING_EVENT If the PDL event data verification 
  *			  failed due to a missing event (for example: a PECM event is 
  *           missing from a certain key period, etc.)
  *	  @return MDI_LOGIC_UNEXPECTED_EVENT If the PDL event data verification 
  *			  failed due to an unexpected event
  *	  @return MDI_LOGIC_INVALID_PARAM If the PDL event data verification 
  *           failed due to an invalid value of one of the fields of the PDL
  *           event parameter
  *	  @return MDI_LOGIC_WRONG_EVENT If the PDL event data verification failed 
  *			  due to a wrong event (for example: two consecutive polarity 
  *			  change events with the same polarity, different polarities for 
  *		      PECM and SP of the same key period)
  *	  @return MDI_LOGIC_WRONG_PACKET If the PDL event data verification failed
  *			  due to wrong packet number; This could happen if a PECM packet 
  *			  number is not smaller then the packet number of its matching
  *			  scrambling polarity change
  *	  @return MDI_LOGIC_WRONG_TIME If the PDL event data verification failed
  *			  due to wrong time; This could happen if a PECM time is not 
  *			  smaller then the time of its matching scrambling polarity change
  *   @pre a progressive download session is opened for the given context
  *        handle
  */
/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicCheckPdlEventData(MDI_LOGIC_CONTEXT    contextHandle,
										   META_PDL_EVENT       *pPdlEvent)
{
	return MDI_LOGIC_SUCCESS;
}

/*===========================================================================*/
/**   @brief Informs MDI Logic with a new ECM stream for the content
  *			 being downloaded
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] ecmPid the identifier of an ECM stream of the post-processed
  *				 CA-related data
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAILURE If this request failed due to general error
  *	  @return MDI_LOGIC_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  */
/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicAddCaComp(MDI_LOGIC_CONTEXT    contextHandle,
								  XUSHORT 				   ecmPid)
{
	return MDI_LOGIC_SUCCESS;
}

/*===========================================================================*/
/**   @brief Informs MDI Logic with a new scrambled elementary stream
  *			 of the content being downloaded and the specified ECM stream 
  *          that it is processed with
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] esPid the identifier of the elementary stream that is 
  *				 scrambled using the specified ecmPid
  *   @param[in] ecmPid The identifier of the ECM stream used for scrambling
  *				 the specified esPid
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAILURE If this request failed due to general error
  *	  @return MDI_LOGIC_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  */
/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicAddStreamComp(MDI_LOGIC_CONTEXT    contextHandle,
									  XUSHORT                  esPid,
									  XUSHORT 			       ecmPid)
{
	return MDI_LOGIC_SUCCESS;
}
