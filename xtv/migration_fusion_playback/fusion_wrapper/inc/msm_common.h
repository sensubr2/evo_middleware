/*
    Copyright (c) NDS Limited 2009
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MSM_COMMON_H_
#define MSM_COMMON_H_



/** @addtogroup MSM_COMMON
  * The following component interface belongs to group MSM_COMMON as described
  * in the system architecture document
  *  @{
  */

/* ICD Rule - MSM_common.h file always includes system_common.h */
#include "system_common.h" 

#define MSM_COMMON_ID					(1)
#define MSM_DEVICEMAN_IF_ID				(2)
#define MSM_INDEXER_IF_ID				(3)
#define MSM_MFS_IF_ID					(4)
#define MSM_SP_IF_ID					(5)
#define MS_DEVICEMAN_IF_ID				(6)
#define MSM_RASP_IF_ID					(7)
#define MSM_RANGE_IF_ID					(8)
#define MSM_QUERY_IF_ID					(9)
#define MSM_IMPORT_IF_ID				(10)
#define MSM_REC_PMT_OFFLINE_IF_ID		(11)
#define MSM_REC_CA_OFFLINE_IF_ID		(12)
#define MSM_SERVICES_IF_ID				(13)
#define MSM_ACQ_IF_ID					(14)
#define MSM_ACQ_DEVICEMAN_IF_ID			(15)
#define MSM_SPLICER_IF_ID		    	(16) 
#define MSM_NETWORK_IF_ID           	(17)
#define MSM_DLI_IF_ID  					(18)
#define MSM_IMPORT_CAT_INDEX_OBJ_IF_ID	(19)
#define MSM_TRANSCODING_IF_ID			(20)
#define MSM_ABR_STORAGE_IF_ID			(21)


/**  @brief The general MSM return type
**/
typedef uint32_t MSM_STATUS;


/* ICD RULE - return status per component interface */
#define MSM_STATUS_OK           \
    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_COMMON_ID, SEVERITY_NONE, 0)) 
    /*!< Success status for MSM */

#define MSM_STATUS_NOT_OK      \
    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_COMMON_ID, SEVERITY_SEVERE, 1)) 
    /*!< Failure status for MSM */

#define MSM_STATUS_NOT_SUPPORTED      \
    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_COMMON_ID, SEVERITY_WARNING, 2)) 
    /*!< Not supported status for MSM */

#define MSM_STATUS_NOT_IMPLEMENTED      \
    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_COMMON_ID, SEVERITY_SEVERE, 3)) 
    /*!< Not implemented status for MSM */

#define MSM_STATUS_NOT_READY      \
    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_COMMON_ID, SEVERITY_SEVERE, 4)) 
    /*!< Not ready status for MSM */

#define MSM_STATUS_INVALID_PARAMS      \
    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_COMMON_ID, SEVERITY_SEVERE, 5))
    /*!< Not ready status for MSM */

#define MSM_STATUS_FIFO_FULL      \
    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_COMMON_ID,SEVERITY_SEVERE, 6))
    /*!< FIFO full */

#define MSM_STATUS_FIFO_EMPTY      \
    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_COMMON_ID, SEVERITY_NONE,7))
    /*!< FIFO empty indication */


/** @} 
    * End of group belonging
    */

#endif /* MSM_COMMON_H_ */

/* ICD RULE - must have final whitespace at end of header and source files */


