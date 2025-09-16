/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MDI_LOGIC_H_
#define MDI_LOGIC_H_

#include "meta_pdl_prj.h"
#include "meta_pdl.h"    /* for struct definition of META_PDL_EVENT */
#include "xtvtypes.h"    /* for XTV types definition */
#include "meta_def.h"	 /* for META_TIME and META_PACKET_NUM types 
							definition*/

/**
 * @defgroup MDI_LOGIC_GROUP MDI Logic Interface
 *
 * @{
 */

/** @brief META_LOGIC_CONTEXT defines a MDI Logic context handle */
typedef	XULONG    MDI_LOGIC_CONTEXT;

/** @brief MDI_LOGIC_STATUS defines the possible return values 
                            to be returned by a MDI Logic interface function
*/
typedef enum MDI_LOGIC_STATUS_
{
    MDI_LOGIC_SUCCESS = 0,			   /*!< @brief This request was 
									   successfully processed */
    MDI_LOGIC_FAILURE,                 /*!< @brief This request failed due to 
									   general error */
    MDI_LOGIC_FAIL_INVALID_CONTEXT,    /*!< @brief This request failed due to 
									   invalid context parameter */
	MDI_LOGIC_FAIL_NO_AVAIL_CONTEXT,   /*!< @brief This request failed due to 
									   lack of available context handle IDs */
    MDI_LOGIC_OUT_OF_ORDER,			   /*!< @brief This request failed due to 
									   an out of order error */
    MDI_LOGIC_MISSING_EVENT,		   /*!< @brief This request failed due to
									   a missing event error */
    MDI_LOGIC_UNEXPECTED_EVENT,		   /*!< @brief This request failed due to
									   an unexpected event error */
    MDI_LOGIC_INVALID_PARAM,		   /*!< @brief This request failed due to
									   an invalid parameter */
    MDI_LOGIC_WRONG_EVENT,			   /*!< @brief This request failed due to
									   a wrong event error */
    MDI_LOGIC_WRONG_PACKET,			   /*!< @brief This request failed due to
									   a wrong packet error */
    MDI_LOGIC_WRONG_TIME,			   /*!< @brief This request failed due to
									   a wrong time error */
    MDI_LOGIC_STATUS_LAST			   /*!< @brief Last value */
} MDI_LOGIC_STATUS;


/*===========================================================================*/
/**   @brief Initialize the MDI Logic module
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAILURE If this request failed due to general error
  */
/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicInit(void);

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
MDI_LOGIC_STATUS MdiLogicOpenPdlSession(MDI_LOGIC_CONTEXT    *pContextHandle);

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
	MDI_LOGIC_STATUS     *pMdiFilesStatus);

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
                                           META_PDL_EVENT       *pPdlEvent);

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
								  XUSHORT 				ecmPid);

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
									  XUSHORT               esPid,
									  XUSHORT 			    ecmPid);

/** @} 
    * End of group belonging
    */

#endif /* MDI_LOGIC_H_ */
