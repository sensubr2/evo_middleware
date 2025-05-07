#ifndef _PCDBIF_EXT_H_
#define _PCDBIF_EXT_H_


#include "xtvtypes.h"		/*path to be included in makefile - xtv/include */
#include "xtv1_037.h"		/*path to be included in makefile - xtv/xtvser/Inc */
#include "xsignup.h"	    /*path to be included in makefile - xtv/xtvser/Inc */
#include "pcdbif.h"			/*path to be included in makefile - xtv/xtvser/pcdb/export */

#define PCDB_MAX_ASSET_ID_LENGTH             (XCATALOG_XTV_S_ASSET_ID_LEN)
#define PCDB_MAX_FOLDER_NAME_LENGTH          (XFILE_NAME_MAX_LEN)
#define PCDB_EPG_PRIVATE_DATA_MAX_SIZE       (XCATALOG_EPG_PRIVATE_DATA_MAX_LEN)
#define PCDB_OPPV_CODE_DATA_MAX_SIZE         (XCATALOG_OPPV_CODE_DATA_MAX_LEN)
#define PCDB_MAX_SIGNUP_SHORT_NAME_SIZE      (SIGNUP_SHORT_NAME_SIZE)
#define PCDB_MAX_SIGNUP_CRID_SIZE            (257)  
#define PCDB_MAX_LOC_EVENT_LENGTH            (24)
#define PCDB_MAX_HEP_VIEWED_STAT_LENGTH      (16)
#define PCDB_PURCHASE_PACKETS_DATA_MAX_SIZE  (300)
/* These MAX String Lengths exclude the Null Character */
#define PCDB_MAX_DIR_PATH_LENGTH             (10)
#define PCDB_MAX_EVENT_NAME_LENGTH        	 (61)
#define PCDB_MAX_EVENT_SYNOPSIS_LENGTH    	 (256)
#define PCDB_MAX_OTHER_PROP_LENGTH        	 (100)
#define PCDB_MAX_SEARCH_STRING_LENGTH     	 (63)
#define PCDB_MAX_QUERY_STRING_LENGTH      	 (64)

#define PCDB_INTEGER_STRING_LEN     		 (12)
#define PCDB_MAX_NIBBLE_VAL                  (0x0F)

#define PCDB_MAX_CONTENT_SRC_URL_LENGTH      (XCATALOG_MAX_CONTENT_SRC_URL_LEN)
#define PCDB_EXT_INFO_STR_LEN                (XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN)

 
/*! @addtogroup EVENT_TYPE_FLAGS filter*/
#define PCDB_SEARCH_PROP_FLAG_PUSH          ( 0x0008U)   /*!< @brief Flag to filter XPUSH events. */
#define PCDB_SEARCH_PROP_FLAG_PDL           ( 0x0010U)   /*!< @brief Flag to filter Progressive-Download assets */
#define PCDB_SEARCH_PROP_FLAG_MAN_RECORD    ( 0x0020U)   /*!< @brief Flag to filter Manual recorded events */
#define PCDB_SEARCH_PROP_FLAG_EPG_RECORD    ( 0x0040U)   /*!< @brief Flag to filter EPG recorded events */
#define PCDB_SEARCH_PROP_FLAG_SER_RECORD    ( 0x0080U)   /*!< @brief Flag to filter Series recorded events */
#define PCDB_SEARCH_PROP_FLAG_REMINDER      ( 0x0100U)   /*!< @brief Flag to filter reminder events */
/*! @} */

/*! @addtogroup EVENT_STATE_FLAG filter */
#define PCDB_SEARCH_PROP_STATE_BOOKED       ( 0x00000200U) /*!< @brief Flag to filter booked events */
#define PCDB_SEARCH_PROP_STATE_RECORDING    ( 0x00000400U) /*!< @brief Flag to filter user recording events */
#define PCDB_SEARCH_PROP_STATE_RECORDED     ( 0x00000800U) /*!< @brief Flag to filter user recorded events */
#define PCDB_SEARCH_PROP_STATE_TO_DOWNLOAD  ( 0x00001000U) /*!< @brief Flag to filter queued Download events */
#define PCDB_SEARCH_PROP_STATE_DOWNLOADING  ( 0x00002000U) /*!< @brief Flag to filter Downloading events */
#define PCDB_SEARCH_PROP_STATE_DOWNLOADED   ( 0x00004000U) /*!< @brief Flag to filter user Downloaded events */
#define PCDB_SEARCH_PROP_STATE_PARTIAL      ( 0x00008000U) /*!< @brief Flag to filter partial events */
#define PCDB_SEARCH_PROP_STATE_FAILED       ( 0x00010000U) /*!< @brief Flag to filter failed events */

#define PCDB_PARAM_TYPE_EVENT_TYPE   PCDB_PARAM_TYPE_LAST_VALUE + 1
#define PCDB_PARAM_TYPE_EVENT_STATE  PCDB_PARAM_TYPE_LAST_VALUE + 2

/* PCDB Status Error Codes */
#define XSTATUS_PCDB_DB_OPEN_ERROR        ((XSTATUS)(168))
#define	XSTATUS_PCDB_DB_EXEC_ERROR		  ((XSTATUS)(169))  
#define XSTATUS_SCHEMA_CREATE_FAILED      ((XSTATUS)(170))  

#define XSTATUS_INTERNAL_ERROR            ((XSTATUS)(171))  

#define XSTATUS_PCDB_DB_ROW_FETCHED       ((XSTATUS)(172)) 
#define XSTATUS_PCDB_DB_DONE              ((XSTATUS)(173)) 
#define XSTATUS_BAD_HANDLE                ((XSTATUS)(174))  
#define XSTATUS_BAD_PARAMETER             ((XSTATUS)(175))  
#define XSTATUS_PCDB_OUT_OF_MEMORY		  ((XSTATUS)(176))  
#define XSTATUS_IO_ERROR                  ((XSTATUS)(177))  
#define XSTATUS_BUSY                      ((XSTATUS)(178))  
#define XSTATUS_INVALID_SEARCH_SESSION    ((XSTATUS)(179))  
#define XSTATUS_ERROR_INVALID_MEMORY      ((XSTATUS)(180)) 
#define XSTATUS_OS_ERROR                  ((XSTATUS)(181))  
#define XSTATUS_INVALID_CRITERIA		  ((XSTATUS)(182))  
#define XSTATUS_SYSTEM_STRING_ERROR	      ((XSTATUS)(183))  
#define XSTATUS_CLIENT_SESSIONS_FULL      ((XSTATUS)(184))    
#define XSTATUS_SEARCH_SESSION_IN_USE     ((XSTATUS)(185))  
#define XSTATUS_PLUGIN_ERROR              ((XSTATUS)(186))  
#define XSTATUS_NOT_IN_DB                 ((XSTATUS)(187))  
#define XSTATUS_PCDB_EVENT_NOT_FOUND	  ((XSTATUS)(188))


#endif /*_PCDBIF_EXT_H_*/



