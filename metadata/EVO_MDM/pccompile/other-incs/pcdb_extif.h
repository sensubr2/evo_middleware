/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : PCDB
*  Task/Module Name       :
*  File Name              : PCDB_EXTIF
*  Author                 : Josie K 
*  Originated             :
*
*  Description            : This file provides the required extended internal 
                            interfaces for accessing the PCDB component 
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _PCDB_EXTIF_H
#define _PCDB_EXTIF_H

#include "pcdbif.h"

/*! @addtogroup EVENT_TYPE_FLAGS filter*/
#define PCDB_SEARCH_PROP_FLAG_PUSH         ( 0x0400U) /*!< @brief Flag to filter XPUSH events. */
#define PCDB_SEARCH_PROP_FLAG_PDL          ( 0x0800U) /*!< @brief Flag to filter Progressive-Download assets */
#define PCDB_SEARCH_PROP_FLAG_MAN_RECORD   ( 0x1000U) /*!< @brief Flag to filter Manual recorded events */
#define PCDB_SEARCH_PROP_FLAG_EPG_RECORD   ( 0x2000U) /*!< @brief Flag to filter EPG recorded events */
#define PCDB_SEARCH_PROP_FLAG_SER_RECORD   ( 0x4000U) /*!< @brief Flag to filter Series recorded events */
#define PCDB_SEARCH_PROP_FLAG_REMINDER     ( 0x8000U) /*!< @brief Flag to filter reminder events */
/*! @} */

/*! @addtogroup EVENT_STATE_FLAG filter */
#define PCDB_SEARCH_PROP_STATE_BOOKED       ( 0x00010000U) /*!< @brief Flag to filter booked events */
#define PCDB_SEARCH_PROP_STATE_RECORDING    ( 0x00020000U) /*!< @brief Flag to filter user recording events */
#define PCDB_SEARCH_PROP_STATE_RECORDED     ( 0x00040000U) /*!< @brief Flag to filter user recorded events */
#define PCDB_SEARCH_PROP_STATE_TO_DOWNLOAD  ( 0x00080000U) /*!< @brief Flag to filter queued Download events */
#define PCDB_SEARCH_PROP_STATE_DOWNLOADING  ( 0x00100000U) /*!< @brief Flag to filter Downloading events */
#define PCDB_SEARCH_PROP_STATE_DOWNLOADED   ( 0x00200000U) /*!< @brief Flag to filter user Downloaded events */
#define PCDB_SEARCH_PROP_STATE_PARTIAL      ( 0x00400000U) /*!< @brief Flag to filter partial events */
#define PCDB_SEARCH_PROP_STATE_FAILED       ( 0x00800000U) /*!< @brief Flag to filter failed events */

#define PCDB_PARAM_TYPE_EVENT_TYPE   PCDB_PARAM_TYPE_LAST_VALUE + 1
#define PCDB_PARAM_TYPE_EVENT_STATE  PCDB_PARAM_TYPE_LAST_VALUE + 2

#endif /*PCDB_EXTIF*/

