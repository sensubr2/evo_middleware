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

#ifndef META_PDL_H_
#define META_PDL_H_

#include "xtvtypes.h"
#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_pdl_prj.h"

/**
 * @defgroup META_PDL_GROUP META PDL Interface
 *
 * @{
 */

#define META_GENERAL_PAYLOAD_MAX	META_CONTROL_PACKET_MAX
/* META_GENERAL_PAYLOAD_MAX is define to be META_CONTROL_PACKET_MAX
	since it is a lareg nuber and it not icrease the memmory requirments of
	the union META_PDL_EVENT_DATA */

#define META_PDL_DATA_MAX		(1000)

#define META_PDL_INVALID_PID	(0xFFFFU)

#define META_PDL_MAX_PID_NUM_PER_SESSION	(12)

/** @brief META_PDL_ENC_TYPE encoding type values (the relevant values for 
		   the MetaData Indexer)
*/
typedef enum META_PDL_ENC_TYPE_
{
    META_PDL_ENC_TYPE_UNDEF = 0,      /*!< @brief undefined encoding type */
    META_PDL_ENC_TYPE_VIDEO_MPEG2,    /*!< @brief H262 video encoding type */
	META_PDL_ENC_TYPE_VIDEO_AVC,	  /*!< @brief H264 video encoding type */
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

/** @brief META_PDL_POL_VAL scrambling polarity bitmask values (taken from
	table 24, section 6.2.3.2, GD-T138 NDS File Format Specification)
*/
typedef enum META_PDL_POL_VAL_
{
    META_PDL_POL_VAL_CLEAR = 0x00,    /*!< @brief Clear cryptoperiod */
    META_PDL_POL_VAL_ODD,			  /*!< @brief Odd cryptoperiod */
    META_PDL_POL_VAL_EVEN,			  /*!< @brief Even cryptoperiod */
	META_PDL_POL_VAL_LAST			  /*!< @brief Last value */
} META_PDL_POL_VAL;

/** @brief A PMT format */
typedef enum META_PDL_PMT_FORMAT_
{
	META_PDL_PMT_FORMAT_UNDEF = 0,	/*!< @brief uninitialized format type */
	META_PDL_PMT_FORMAT_DVB,		/*!< @brief DVB format */
	META_PDL_PMT_FORMAT_LAST		/*!< @brief Last value (don't use it)*/
} META_PDL_PMT_FORMAT;

/** @brief META_PDL_EVENT_TYPE defines possible PDL event types to be stored
	in the MetaData Indexer
*/
typedef enum META_PDL_EVENT_TYPE_
{
    META_PDL_EVENT_TYPE_TIME_BASED = 0,    /*!< @brief Time based index 
										   entry */
    META_PDL_EVENT_TYPE_VPMT,			   /*!< @brief Virtual PMT 
										   assignment */
    META_PDL_EVENT_TYPE_PECM,			   /*!< @brief PECM assignment */
    META_PDL_EVENT_TYPE_PCR,			   /*!< @brief PCR assignment */
    META_PDL_EVENT_TYPE_TIMECODE,		   /*!< @brief Timecode assignment */
    META_PDL_EVENT_TYPE_FRAME,			   /*!< @brief Frame assignment */
    META_PDL_EVENT_TYPE_SP,				   /*!< @brief Change of ES scrambling
										   polarity assignment */
    META_PDL_EVENT_TYPE_TRANS_TYPE,		   /*!< @brief Stream transport type */
	META_PDL_EVENT_TYPE_GENERAL, 	       /*!< @brief General variable type */
	META_PDL_EVENT_TYPE_ENCODING_TYPE,	   /*!< @brief Encoding Stream type */	
	META_PDL_EVENT_TYPE_LAST			   /*!< @brief Last value */
} META_PDL_EVENT_TYPE;

/** @brief A pid info */
typedef struct META_PDL_PID_INFO_
{
	XUSHORT		esPid;	/*!< @brief the elementary stream */
	XUSHORT		ecmPid;	/*!< @brief Whether it is encrypted or not, 
									META_PDL_INVALID_PID if it is not,
									otherwise the relevant ECM pid */
}META_PDL_PID_INFO;

/** @brief A prepare info */
typedef struct META_PDL_PREPARE_INFO_
{
	int						    pidInfoArrSize; /*!< @brief The size of pPidInfoArr */
	META_PDL_PID_INFO		   *pPidInfoArr;	/*!< @brief An array of pid info */
}META_PDL_PREPARE_INFO;

/** @brief META_PDL_PMT_DATA defines the PMT PDL event structure
*/
typedef struct META_PDL_PMT_DATA_
{
    XULONG    payloadLength;
    char      payload[META_PDL_DATA_MAX];
} META_PDL_PMT_DATA;

/** @brief META_PDL_PCR_DATA defines the PCR PDL event structure
*/
typedef struct META_PDL_PCR_DATA_
{
    XBOOL    discontinuity;
    XI64     value;
} META_PDL_PCR_DATA;

/** @brief META_PDL_FRAME_DATA defines the frame PDL event structure
*/
typedef struct META_PDL_FRAME_DATA_
{
    unsigned char	typeBitmask;
    XULONG			length;
} META_PDL_FRAME_DATA;

/** @brief META_PDL_SP_DATA defines the scrambling polarity change PDL event 
	structure
*/
typedef struct META_PDL_SP_DATA_
{
    META_PDL_POL_VAL    polarity;
} META_PDL_SP_DATA;

/** @brief META_PDL_SP_DATA defines the PECM PDL event structure
*/
typedef struct META_PDL_PECM_DATA_
{
    META_PDL_POL_VAL    polarity;
    XULONG				payloadLength;
    char				payload[META_CONTROL_PACKET_MAX];
    XULONG				tagLength;
    char				tag[META_TAG_MAX];
    XULONG				indexInfoLength;
    char				indexInfo[META_INDEX_INFO_MAX];
} META_PDL_PECM_DATA;

/** @brief META_PDL_TIMECODE_DATA defines the timecode PDL event structure
*/
typedef struct META_PDL_TIMECODE_DATA_
{
    XBOOL			 dropFrameFlag;
    unsigned char    hours;
    unsigned char	 minutes;
    unsigned char    seconds;
    unsigned char    pictures;
} META_PDL_TIMECODE_DATA;

/** @brief META_PDL_TTYPE_DATA defines the transport type PDL event structure
*/
typedef struct META_PDL_TTYPE_DATA_
{
    unsigned char    type; /* see GD-T138 NDS File Format 
						      Specification document */
} META_PDL_TTYPE_DATA;

/** @brief META_PDL_ENCTYPE_DATA defines the Encoding type PDL event structure
*/
typedef struct META_PDL_ENCTYPE_DATA_
{
	META_PDL_ENC_TYPE    encType; 
} META_PDL_ENCTYPE_DATA;

typedef struct META_PDL_GENERAL_DATA_
{
    XULONG				payloadLength;
    char				payload[META_GENERAL_PAYLOAD_MAX];
} META_PDL_GENERAL_DATA;


/** @brief META_PDL_EVENT_DATA_ defines a union of all possible PDL event 
	data structures
*/
typedef union META_PDL_EVENT_DATA_
{
	META_PDL_PMT_DATA 	      pmtData;
    META_PDL_PCR_DATA 	      pcrData;
    META_PDL_FRAME_DATA       frameData;
    META_PDL_SP_DATA          scramble_polarity_data;  
    META_PDL_PECM_DATA 	      pecmData;
    META_PDL_TIMECODE_DATA    timecodeData;
    META_PDL_TTYPE_DATA 	  tTypeData;
	META_PDL_ENCTYPE_DATA	  encTypeData;
    META_PDL_GENERAL_DATA 	  generalData;
}META_PDL_EVENT_DATA;

/** @brief META_PDL_EVENT defines the PDL event structure
*/
typedef struct META_PDL_EVENT_
{
    META_PDL_EVENT_TYPE       type;
    META_PACKET_NUM		      packet;
    META_TIME                 timeOffset;
    XUSHORT                   pid;
	META_PDL_EVENT_DATA		  data;
} META_PDL_EVENT;

/*===========================================================================*/
/**   @brief Opens a progressive download session
  *   @param[in] directoryHandle a platform-specific handle that identifies
  *				 the directory that will contain the metadata files after
  *				 post-processing
  *   @param[in] conId Connection identifier which is project specific.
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
							   META_CONTEXT	   *pContextHandle);

/*===========================================================================*/
/**   @brief Append an existing PDL recording
*
*	This API was added to MHA, to support PDL append.
*	PDL is used in MHA for converting "old MHA recording" to new MDI files format.
*	In MHA, the PDL append occurs when there are network cuts (connection is bad).
*
*   @param[in]	directoryHandle a platform-specific handle that identifies
*				 the directory that will contain the metadata files after
*				 post-processing
*   @param[in]	conId Connection identifier which is project specific.
*   @param[out] pContextHandle a handle identifying the PDL context;
*				This value will be used in any future reference to the PDL
*				session opened by this call
*	@return META_SUCCESS If this request was successfully processed
*	@return META_FAILURE If this request failed due to general error
*	@return META_FAIL_NO_AVAIL_CONTEXT If this request failed due to
*           lack of available context handle IDs
*/
/*===========================================================================*/
META_STATUS MetaPdlAppendSession(META_FILE_DIR    directoryHandle,
								 META_PDL_CON_ID  conId,
								 META_CONTEXT	   *pContextHandle);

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
META_STATUS MetaPdlCloseSession(META_CONTEXT    contextHandle);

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
META_STATUS MetaPdlDeleteFiles(META_FILE_DIR    directoryHandle);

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
META_STATUS MetaPdlPrepare(META_CONTEXT					contextHandle,
						   META_PDL_PMT_FORMAT			pmtFormat,
						   unsigned int					PMTDataLength,
						   const void				   *pPmtData,
						   META_PDL_PREPARE_INFO	   *pPrepareInfo);

/*===========================================================================*/
/**   @brief Stores initial indexing data
  *
  *	  This allows the MDI an oppertunity to store indexing data before
  *	  all other indexed data
  *
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] packet Packet number in the stream for which the
  *				 given data is relevant
  *   @param[in] timeMilli Time in the stream for which the given data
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
META_STATUS MetaPdlStoreInitialIndexingData(
								  META_CONTEXT				contextHandle,
								  META_PACKET_NUM			packet,
								  META_TIME					timeMilli,
								  META_PDL_PMT_FORMAT		pmtFormat,
								  unsigned int				PMTDataLength,
								  const void			   *pPmtData);

/*===========================================================================*/
/**   @brief Stores a single progressive download event data
  *
  *   @param[in] contextHandle a handle identifying the PDL context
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
  *   @pre [only for scrambled]: MetaPdlAddCaComp and MetaPdlAddStreamComp 
  *		   were already called by the ImpExp
  */
/*===========================================================================*/
META_STATUS MetaPdlStoreEventData(META_CONTEXT					contextHandle,
								  XBOOL							isFirst,
								  const META_PDL_EVENT * const	pPdlEvent);

/*===========================================================================*/
/**   @brief Stores a single progressive download event data
  *
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] varName The name of the variable to store the data, pls note
  *				 that for a specific data type either MetaPdlStoreEventData
  *				 or MetaPdlStoreEventDataByName should be called but not both.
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
  *   @pre [only for scrambled]: MetaPdlAddCaComp and MetaPdlAddStreamComp 
  *		   were already called by the ImpExp
  */
/*===========================================================================*/
META_STATUS MetaPdlStoreEventDataByName(META_CONTEXT				contextHandle,
									   const char *const			pVarName,
									   XBOOL						isFirstEventOfItsType,
									   const META_PDL_EVENT *const	pPdlEvent);

/*===========================================================================*/
/**   @brief Wrap up a PDL session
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
META_STATUS MetaPdlWrapUp(META_CONTEXT		contextHandle);


/*===========================================================================*/
/**   @brief Returns a string representation of META_PDL_EVENT_TYPE
  *   @param[in] eventType a META_PDL_EVENT_TYPE enum
  *	  @return a string representing the PDL event type
  */
/*===========================================================================*/
char *MetaPdlEventTypeToString(META_PDL_EVENT_TYPE    eventType);

/*===========================================================================*/
/**   @brief Returns a string representation of META_PDL_POL_VAL
  *   @param[in] polVal a META_PDL_POL_VAL enum
  *	  @return a string representing the polarity value
  */
/*===========================================================================*/
char *MetaPdlPolValToString(META_PDL_POL_VAL    polVal);



/** @} 
    * End of group belonging
    */

#endif /* META_PDL_H_ */
