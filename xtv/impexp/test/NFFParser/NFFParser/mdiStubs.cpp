#include "stdafx.h"

#include "meta_pdl_prj.h"
#include "meta_pdl.h"


/*===========================================================================*/
/**   @brief Opens a progressive download session
  *   @param[in] directoryHandle a platform-specific handle that identifies
  *				 the directory that will contain the metadata files after
  *				 post-processing
  *   @param[out] pContextHandle a handle identifying the PDL context;
  *				  This value will be used in any future reference to the PDL
  *				  session opened by this call
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_NO_AVAIL_CONTEXT If this request failed due to
  *           lack of available context handle IDs
  */
/*===========================================================================*/
META_STATUS MetaPdlOpenSession(META_FILE_DIR    directoryHandle,
							   META_PDL_CON_ID  conId,
							   META_CONTEXT	    *pContextHandle)
{
	*pContextHandle = 567;
    return META_SUCCESS;
}


/*===========================================================================*/
/**   @brief Close a progressive download session
  *   @param[in] contextHandle a handle identifying the PDL context
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  *   @pre a progressive download session is opened for the given context
  *        handle
  */
/*===========================================================================*/
META_STATUS MetaPdlCloseSession(META_CONTEXT    contextHandle)
{
	return META_SUCCESS;
}

/*===========================================================================*/
/**   @brief Deletes the progressive downloaded files
  *   @param[in] directoryHandle a platform-specific handle that identifies
  *				 the directory that will contain the metadata files after
  *				 post-processing
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  *	  @return META_FAIL_FILE_SYSTEM If this request failed due to general 
  *			  file system error
  *   @pre the progressive download session is closed for the given directory
  *		   handle
  */
/*===========================================================================*/
META_STATUS MetaPdlDeleteFiles(META_FILE_DIR    directoryHandle)
{
	return META_SUCCESS;
}

/*===========================================================================*/
/**   @brief Stores a single progressive download event data
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] isFirstEventOfItsType a flag indicating if this event is the
  *				 first event, of its type, to be stored
  *   @param[in] pPdlEvent the PDL event to be stored in the MetaData Indexer
  *              (for this type definition please refer to XT-T878 
  *              ImpExp – Metadata Indexer Interface)
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to invalid
  *			  context parameter
  *	  @return META_FAIL_FILE_SYSTEM If this request failed due to general 
  *			  file system error
  *	  @return META_FAIL_RTOS If this request failed due to real time services
  *			  error
  *   @pre a progressive download session is opened for the given context
  *        handle
  *   @pre [only for scrambled]: MetaPdlAddCaComp and MetaPdlAddStreamComp 
  *		   were already called by the ImpExp
  */
/*===========================================================================*/
META_STATUS MetaPdlStoreEventData(META_CONTEXT	    contextHandle,
								  XBOOL             isFirstEventOfItsType,
								  META_PDL_EVENT    *pPdlEvent)
{
	return META_SUCCESS;
}

/*===========================================================================*/
/**   @brief Informs Metadata Indexer with a new ECM stream for the content
  *			 being downloaded
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] ecmPid the identifier of an ECM stream of the post-processed
  *				 CA-related data
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  */
/*===========================================================================*/
META_STATUS MetaPdlAddCaComp(META_CONTEXT    contextHandle,
							 XUSHORT  		 ecmPid)
{
	return META_SUCCESS;
}

/*===========================================================================*/
/**   @brief Informs Metadata Indexer with a new scrambled elementary stream
  *			 of the content being downloaded and the specified ECM stream 
  *          that it is processed with
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] esPid the identifier of the elementary stream that is 
  *				 scrambled using the specified ecmPid
  *   @param[in] ecmPid The identifier of the ECM stream used for scrambling
  *				 the specified esPid
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  */
/*===========================================================================*/
META_STATUS MetaPdlAddStreamComp(META_CONTEXT    contextHandle,
								 XUSHORT         esPid,
								 XUSHORT 	     ecmPid)
{
	return META_SUCCESS;
}

META_STATUS MetaPdlRemoveCaComp(META_CONTEXT    contextHandle,
								XUSHORT  		ecmPid)
{
	return META_SUCCESS;
}

META_STATUS MetaPdlRemoveStreamComp(META_CONTEXT    contextHandle,
									XUSHORT         esPid,
									XUSHORT 	    ecmPid)
{
	return META_SUCCESS;
}

META_STATUS MetaPdlStoreInitialIndexingData(
								  META_CONTEXT				contextHandle,
								  META_PACKET_NUM			packet,
								  META_TIME					time,
								  META_PDL_PMT_FORMAT		pmtFormat,
								  int						PMTDataLength,
								  const void			   *pPmtData)
{
	return META_SUCCESS;
}

META_STATUS MetaPdlPrepare(META_CONTEXT					contextHandle,
						   META_PDL_PMT_FORMAT			pmtFormat,
						   int							PMTDataLength,
						   const void				   *pPmtData,
						   META_PDL_PREPARE_INFO	   *pPrepareInfo)
{
	return META_SUCCESS;
}

META_STATUS MetaPdlProjWrapUp(META_CONTEXT		contextHandle)
{
	return META_SUCCESS;
}

char *MetaPdlEventTypeToString(META_PDL_EVENT_TYPE    eventType)
{
	return "META_PDL_EVENT_TYPE";
}
char *MetaPdlPolValToString(META_PDL_POL_VAL    polVal)
{
	return "META_PDL_POL_VAL";
}

