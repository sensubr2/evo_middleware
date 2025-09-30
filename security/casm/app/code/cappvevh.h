/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaPpvEvH.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Jupiter PPV event handler header
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.2  $$Author:   aravindan  $$Date:   Jul 05 2006 20:35:10  $
*
******************************************************************************/
#ifndef CA_PPVEVH_H
#define CA_PPVEVH_H


/**************
* Prototypes  *  
**************/

static void ExtractSystemConfigParams(UBYTE *payload_ptr, 
                                      unsigned int bytes_processed, 
                                      JUPITER_EVENT_STATUS *event_status_desc);

static void ExtractMasterSlaveStatus(UBYTE *payload_ptr,
                                         unsigned int bytes_processed,
                                         JUPITER_EVENT_STATUS *event_status_desc);


static void ExtractDataSourceParams(UBYTE *payload_ptr, 
                                    unsigned int bytes_processed, 
                                    void **x_connection);

static void ExtractReasonForCWParams( UBYTE *payload_ptr, 
                                      unsigned int bytes_processed, 
                                      JUPITER_REASON_CW *reason_cw_desc);

static void ExtractViewingProblemParams( UBYTE *payload_ptr, 
                                         unsigned int bytes_processed,
                                         JUPITER_EVENT_PROBLEM *problem_desc);

static void ExtractPpvConfigParams( UBYTE *payload_ptr, 
                                    unsigned int bytes_processed, 
                                    JUPITER_PPV_CONFIG *config_desc);
                                    
static void ExtractNumberOfPurchaseOptionsParam(UBYTE *payload_ptr, 
                                                unsigned int bytes_processed, 
                                                JUPITER_OPTION_NUMBER *option_number_desc);
                                                
static void ExtractServiceIdentifierParams( UBYTE *payload_ptr,
                                            unsigned int bytes_processed, 
                                            UBYTE *service_id_buffer);

static void ExtractStreamReferenceParams( UBYTE *payload_ptr,
                                          unsigned int bytes_processed,
                                          JUPITER_STREAM_ID *steam_id_desc);

static void ExtractPurchaseOptionNumberParam( UBYTE *payload_ptr, 
                                         unsigned int bytes_processed, 
                                         UBYTE *option_number);

static void ExtractPurchaseOptionDataParams( UBYTE *payload_ptr, 
                                             unsigned int bytes_processed, 
                                             JUPITER_OPTION_DATA *option_data_desc);

static void ExtractPurchaseProblemsParams(UBYTE *payload_ptr, 
                                          unsigned int bytes_processed, 
                                          JUPITER_OPTION_PROBLEM *problem_desc);
                                                                                                                               
static void ExtractCostParams(UBYTE *payload_ptr, 
                              unsigned int bytes_processed, 
                              JUPITER_COST *cost_desc);
                                        
static void ExtractRentOptionDataParams(UBYTE *payload_ptr, 
                                        unsigned int bytes_processed, 
                                        ULONG *rent_duration);

static void ExtractTimeBlackoutParams(UBYTE *payload_ptr, 
                                      unsigned int bytes_processed, 
                                      UBYTE *end_of_blackout);


static void ExtractCostLimitParams( UBYTE *payload_ptr, 
                                    unsigned int bytes_processed, 
                                    JUPITER_COST_LIMIT *cost_limit_desc);

static void ExtractRecordHandleParams( UBYTE *payload_ptr, 
                                       unsigned int bytes_processed, 
                                       JUPITER_RECORD_HANDLE *record_handle_desc);

static void ExtractCardSlotUpdateParams(UBYTE *payload_ptr, 
                                        unsigned int bytes_processed, 
                                        JUPITER_CARD_SLOT_UPDATE *card_slot_update);

static void ExtractNotificationParams(UBYTE *payload_ptr,
			                            unsigned int bytes_processed,
										NOTIFICATION_DESCRIPTOR *notification_desc);

static void ExtractEntitlementSpecificParams(UBYTE *payload_ptr,
                                      unsigned int bytes_processed,
                               ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *entitlement_specfic_info);

static void ExtractFEDOptionDataParams( const UBYTE *payload_ptr,
                                        UBYTE payload_len,
                                        unsigned int bytes_processed,
                                        FED_INFO *fed_info);

#endif /*CA_PPVEVH_H*/

