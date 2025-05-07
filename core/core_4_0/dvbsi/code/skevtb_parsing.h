/*****************************************************************************
*  Copyright (c) 2020  : Synamedia
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DVB-SI: SKEVT-B Table Parsing
*  File Name           :  skevtb_parsing.c
*  Author              :  Prashanth Rajashekar
*  Originated          :  06/01/2020
*
*  Description         :  SKEVT-B Table Parsing
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*****************************************************************************/
#ifndef _SKEVTB_PARSING_HEADER
#define _SKEVTB_PARSING_HEADER

/** \brief Invalid time value definition */
#define SAEVTB_TIME_NO_EXPIRY_32BIT             (0xFFFFFFFFu)
#define SAEVTB_TIME_NO_EXPIRY_16BIT             (0xFFFFu)

/** SKEVT section header */
typedef struct skevt_section_header
{
    uint16_t    table_id_extention;
    uint16_t    section_length;
    uint16_t    table_id_extention2;
    uint16_t    end_of_section; 
    uint8_t     table_id;
    uint8_t     version_number;
    uint8_t     section_number;
    uint8_t     last_section_number;
    uint8_t     current_next;
}SKEVT_SECTION_HEADER;

/** Event info of SKEVT table. */
typedef struct skevt_event_info
{
    uint16_t event_id;
    uint16_t descriptor_loop_length;
    uint8_t skevt_a_flags;
    uint8_t ca_related_flag;
}SKEVT_EVENT_INFO;

typedef struct skevt_bdl_descriptor
{
    uint32_t    file_size_msb;                            /**< msb of File size >*/
    uint32_t    file_size_lsb;                              /**< lsb of File size >*/
    uint32_t    asset_expiration_date_mjd;  /**< Last date the content should be deleted from persistent storage */
    uint16_t    last_tx_date_mjd;               /**< Last possible transmission date */
    uint8_t     asset_type;                         /**< Type of asset BDL_ASSET_TYPE_AUDIO_VIDEO or BDL_ASSET_TYPE_DATA */
}SKEVT_BDL_DESCRIPTOR;

#define SKEVT_IDENTIFIER_NUM_IDENTIFIERS      (35u)     /**< The maximum number of identifiers from an identifier descriptor */

typedef struct skevt_identifier_internal
{
    uint32_t    id;                             /**< Identifier ID */
    uint16_t    expiration_date_mjd;            /**< Expiration date */
    uint8_t     identifier;                     /**< The type of identifier */
}SKEVT_IDENTIFIER_INTERNAL;

typedef struct skevt_identifier_descriptor
{
    SKEVT_IDENTIFIER_INTERNAL identifier[SKEVT_IDENTIFIER_NUM_IDENTIFIERS]; /**< the identifiers> */
    uint32_t                num_identifiers;    /**< Number of identifier descriptors found */
}SKEVT_IDENTIFIER_DESCRIPTOR;

typedef struct sky_basic_event_descriptor
{
    uint32_t rating_value;
    uint16_t    start_time_2;
    uint16_t    duration;
    uint8_t xsi_genre_bits;
    uint8_t xsi_subgenre_bits;
    uint8_t  flags_a1_a8;
    uint8_t  flags_b1_b2;
}SKY_BASIC_EVENT_DESCRIPTOR;

typedef enum identifier_type
{
    UPID =0x00,
    SERIES=0x01,
    PUSH=0x02,
    PULL=0x03
}IDENTIFIER_TYPE;

STATUS DistillSectionSKEVTB (DB_ACCESS_CONTROL *access, UBYTE *section);
extern void SKEVT_SetBDLServiceReferences(SERVICE_REF *service_ref,
                                   uint16_t num_bdl_services);
#endif


