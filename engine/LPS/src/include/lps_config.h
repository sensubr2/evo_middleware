/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_config.h
 *  \brief LPS configuration.
 *
 *  Internal functions exposed to lps modules for accessing appengine state info
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_CONFIG_H_
#define _LPS_CONFIG_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
LPS_CARD_ERR_STATE LPSCONFIG_GetCardErrorStatus(void);
STATUS LPSCONFIG_GetCurrentDecoderLocator(CONTEXT_ID context_id, LOCATOR *decoder_locator);
STATUS LPSCONFIG_GetCurrentDecoderServiceLocator(_in_ CONTEXT_ID context_id,
    _out_ LOCATOR *current_service_locator);
LPS_STREAM_TYPE LPSCONFIG_GetCurrentDecoderStreamType(CONTEXT_ID context_id);
XCONNECTION LPSCONFIG_GetRBXconnection(void);
CONTEXT_ID LPSCONFIG_GetPrimaryContextId(void);
STATUS LPSCONFIG_GetContextIdList(CONTEXT_ID **list_ptr, USHORT *list_size);
BOOLEAN LPSCONFIG_GetTOTAvailabilityStatus(void);
BOOLEAN LPSCONFIG_GetTDTAvailabilityStatus(void);
BOOLEAN LPSCONFIG_IsXTVSupported(void);
/* Function to know whether time is available or not for requested
time_type.(When the time_type is GMT_TIME then it checks for TDT
table acquisition, when time_type is LOCAL_TIME then it checks
for TOT table acquisition and when time_type value is set to both
times (GMT_TIME | LOCAL_TIME)then it checks for both TDT & TOD
table acquisition status) */
BOOLEAN LPSCONFIG_IsTimeAvailable(_in_ USHORT time_type);
ULONG LPSCONFIG_GetCardStatus(void);

#endif /*_LPS_CONFIG_H_*/

