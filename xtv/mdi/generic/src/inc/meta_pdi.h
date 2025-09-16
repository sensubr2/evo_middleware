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

#ifndef META_PDI_H_
#define META_PDI_H_

#include "meta_def.h"	 /* for MDI types definition */
#include "meta_pdl_prj.h"
#include "meta_pmt.h"
#include "meta_pdl.h"

/******************** TYPE DEFINITIONS ****************************************/

/* these defines are from ISO/IEC 138-1: 2000 (E), Table 2-29, Stream type assignment */

#define STREAM_TYPE_ITU_U_REC_H_262 (0x02)
#define STREAM_TYPE_ISO_IEC_11172_AUDIO (0x03)
#define STREAM_TYPE_ISO_IEC_13818_3_AUDIO (0x04)
#define STREAM_TYPE_ISO_IEC_13818_7_AUDIO_WITH_ADTS_TRANSPORT_SYNTAX (0x0F)
#define STREAM_TYPE_DVB_AVC_HD_REF_SVC (0x1B)
#define STREAM_TYPE_ITU_T_H_265_HEVC_VIDEO (0x24U)

#define IS_VIDEO_STREAM_TYPE(type) ( ((type)==STREAM_TYPE_ITU_U_REC_H_262) || \
									 ((type)==STREAM_TYPE_DVB_AVC_HD_REF_SVC)|| \
									 ((type)==STREAM_TYPE_ITU_T_H_265_HEVC_VIDEO) )


/** @brief META_PDL_ENC_TYPE encoding type values (the relevant values for 
		   the MetaData Indexer)
*/
typedef enum META_PDL_ENC_TYPE_
{
    META_PDL_ENC_TYPE_UNDEF = 0,      /*!< @brief undefined encoding type */
    META_PDL_ENC_TYPE_VIDEO_MPEG2,    /*!< @brief H262 video encoding type */
	META_PDL_ENC_TYPE_VIDEO_AVC,	  /*!< @brief H264 video encoding type */
	META_PDL_ENC_TYPE_VIDEO_HEVC,	  /*!< @brief H265 video encoding type */
	META_PDL_ENC_TYPE_AUDIO,	      /*!< @brief for the following audio 
									  encoding types:
									  1. MPEG1 ISO-11172-3 
									  2. MPEG2 ISO-13818-3 
									  3. MPEG2 ISO-13818-7 
									     Advanced Audio Coding (AAC) 
									  4. ATSC Standard Digital Audio 
									     Compression Rev. A (AC3) */
	META_PDL_ENC_TYPE_LAST			  /*!< @brief Last value */
} META_PDL_ENC_TYPE;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup META_PDI_GROUP META PDL Internal Interface
 *
 * @{
 */

/*===========================================================================*/
/**   @brief Initializes the meta_pdl module
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*===========================================================================*/
META_STATUS MetaPdlInit(void);


/** @} 
    * End of group belonging
    */

/*===========================================================================*/
/**   @brief Initializes the meta_pdl_prj module
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*===========================================================================*/
META_STATUS MetaPdlProjInit(void);


/** @} 
    * End of group belonging
    */

/*===========================================================================*/
/**   @brief Opens a progressive download project-specific session
  *
  *   @param[in]  contextHandle a handle identifying the main MDI PDL context;
  *   @param[in] conId Connection identifier which is project specific.
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_NO_AVAIL_CONTEXT If this request failed due to
  *           lack of available context handle IDs
  */
/*===========================================================================*/
META_STATUS MetaPdlProjOpenSession(META_CONTEXT      contextHandle,
								   META_PDL_CON_ID   conId);

/*===========================================================================*/
/**   @brief Close a progressive download session
  *   @param[in] contextHandle a handle identifying the the context within
  *               the PDL project-specific module
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  *   @pre a progressive download session is opened for the given context
  *        handle
  */
/*===========================================================================*/
META_STATUS MetaPdlProjCloseSession(META_CONTEXT    contextHandle);

/*===========================================================================*/
/**   @brief Stores PECM data
  *
  *   @param[in] contextHandle a handle identifying the PDL project context
  *   @param[in] isFirstEventOfItsType a flag indicating if this event is the
  *				 first event, of its type, to be stored
  *   @param[in] pPdlEvent the PDL event to be stored in the MetaData Indexer
  *              (for this type definition please refer to XT-T878 
  *              ImpExp – Metadata Indexer Interface)
  *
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
  *   @pre [only for scrambled]: MetaProcessPmt was already called by the ImpExp
  */
/*===========================================================================*/
META_STATUS MetaPdlProjStorePecm(META_CONTEXT      contextHandle,
								 XBOOL			   isFirst,
								 META_PDL_EVENT    *pPdlEvent);

/*===========================================================================*/
/**   @brief Stores scrambling polarity data
  *
  *   @param[in] contextHandle a handle identifying the PDL project context
  *   @param[in] pPdlEvent the PDL event to be stored in the MetaData Indexer
  *              (for this type definition please refer to XT-T878 
  *              ImpExp – Metadata Indexer Interface)
  *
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
  *   @pre [only for scrambled]: MetaProcessPmt was already called by the ImpExp
  */
/*===========================================================================*/
META_STATUS MetaPdlProjStoreScramblingPolarity(META_CONTEXT      contextHandle,
							                   META_PDL_EVENT    *pPdlEvent);

/*===========================================================================*/
/**   @brief Prepare for PDL session
  *
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] pmtFormat The PMT format
  *   @param[in] PMTDataLength The PMT data length
  *   @param[in] pPmtData The PMT data
  *				{SIZEPARAM(PMTDataLength) SIZECONST(UNDEFINED)}
  *
  *   @param[in,out] pPrepareInfo The info used for preparation of the caller for
  *					 the PDL session. pidInfoArrSize should be initialized to 
  *					 META_PDL_MAX_PID_NUM_PER_SESSION and then set to the real
  *					 length by the receiver. pPidInfoArr should be an allocated
  *					 array of size META_PDL_MAX_PID_NUM_PER_SESSION.
  *
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to invalid
  *			  context parameter
  *
  *   @pre a progressive download session is opened for the given context
  *        handle
  */
/*===========================================================================*/
META_STATUS MetaPdlProjPrepare   (META_CONTEXT					contextHandle,
								  META_PDL_PMT_FORMAT			pmtFormat,
								  int							PMTDataLength,
								  const void				   *pPmtData,
								  META_PDL_PREPARE_INFO	       *pPrepareInfo);

/*===========================================================================*/
/**   @brief Stores initial indexing data
  *
  *	  This is a project-specific function that allows the MDI an oppertunity to store 
  *   indexing data before all other indexed data
  *
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] packet Packet number in the stream for which the
  *				 given data is relevant
  *   @param[in] time Time in the stream for which the given data
  *				 is relevant
  *   @param[in] pmtFormat The PMT format
  *   @param[in] PMTDataLength The PMT data length
  *   @param[in] pPmtData The PMT data
  *				{SIZEPARAM(PMTDataLength) SIZECONST(UNDEFINED)}
  *
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to invalid
  *			  context parameter
  *
  *   @pre a progressive download session is opened for the given context
  *        handle
  */
/*===========================================================================*/
META_STATUS MetaPdlProjStoreInitialData(
								  META_CONTEXT				contextHandle,
								  META_PACKET_NUM			packet,
								  META_TIME					time,
								  META_PDL_PMT_FORMAT		pmtFormat,
								  int						PMTDataLength,
								  const void			   *pPmtData);

/*===========================================================================*/
/**   @brief Wrap up a PDL session
  *
  *	  This is a project-specific function that allows the MDI an oppertunity to store 
  *   indexing data before all other indexed data
  *
  *   @param[in] contextHandle a handle identifying the PDL context
  *
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to invalid
  *			  context parameter
  *
  *   @pre a progressive download session is opened for the given context
  *        handle
  */
/*===========================================================================*/
META_STATUS MetaPdlProjWrapUp(META_CONTEXT		contextHandle);

#endif /* META_PDI_H_ */
