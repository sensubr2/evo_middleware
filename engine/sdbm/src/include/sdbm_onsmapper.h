/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Other Network Service Module                        *
*  File Name           :  SDBM_ONSMAPPER.h                                    *
*  Author              :  Saravanan KR                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Other Network service flash mapper related          *
*                      :  interfaces                                          *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _SDBM_ONSMAPPER_H_
#define _SDBM_ONSMAPPER_H_

/******************************************************************************/
/*                                  MAPPER 1                                  */
/******************************************************************************/
#define ONS_FFS_FILE_NAME_FFS_MAPPER1       ("FFSFTA.bin")

typedef struct
    _STORED_OTHER_NETWORK_SERVICE_MAPPER_1
    {
        UBYTE  						_inuse_and_checksum	;
        UBYTE						network_info_index ;
        EPG_DELIVERY_DESC			desc			;
        SERVICE_REF					serv_ref		;
        UBYTE						serv_type		;
        UBYTE						serv_name[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME];
        UBYTE						free_ca_mode;
        USHORT						next_slot;

    } STORED_OTHER_NETWORK_SERVICE_MAPPER_1;


/******************************************************************************/
/*                                  MAPPER 2                                  */
/******************************************************************************/
#define ONS_FFS_FILE_NAME_FFS_MAPPER2       ("FFSTC.bin")

/* Local Structures used for Mapper 2 (Telecolumbus Phase 1 -> 2) */
typedef struct
{
    UBYTE tag;
    union
    {
        SATELLITE_DELIVERY satellite;
        CABLE_DELIVERY cable;
        TERRESTRIAL_DELIVERY terrestrial;
        ANALOGUE_CABLE_DELIVERY analogue_cable;
    } network;
} STORED_DELIVERY_DESC;

#define BYTES_DVB_CHANNEL_NAME_LEN_M2   33

typedef struct dvd_channel_info_m2
{
    SERVICE_REF service_ref;
    UBYTE       eitsc_flag;
    UBYTE       eitpf_flag;
    UBYTE       free_ca_mode;
    UBYTE       running_status;
    UBYTE       service_type;
    UBYTE       short_name[BYTES_DVB_CHANNEL_NAME_LEN_M2];
} DVB_CHANNEL_INFO_M2;

typedef struct chanel_info_m2
{
    union
    {
        PSIP_CHANNEL_INFO   psip_info;
        DVB_CHANNEL_INFO_M2    dvb_info;
    } ch_info;
    UBYTE type_tag;
} CHANNEL_INFO_M2;


typedef struct
    _CABLE_SCAN_SERVICE_INFO_
    {
        CHANNEL_INFO_M2        service_info;
        SERVICE_CHANNEL_NUM    pseudo_ch;
        UBYTE                  serv_status;
        UBYTE                  cache_type; /* BAT or SCANNED */
    }CABLE_SCAN_SERVICE_INFO;


typedef struct
    _STORED_SCAN_NETWORK_SERVICE_HEADER
    {
        UBYTE       checksum;
        UBYTE       file_version;
        USHORT      total_num_ts;
        USHORT      total_num_services_stored;
        USHORT      number_of_bat_services;
    } STORED_SCAN_NETWORK_SERVICE_HEADER;

typedef struct _SCAN_TS_INFO_
{
    STORED_DELIVERY_DESC    dd;
    USHORT                  ts_id;
    USHORT                  nw_id;
}SCAN_TS_INFO;

typedef struct
    _SCAN_SERVICE_LIST_
    {
        CABLE_SCAN_SERVICE_INFO  entry;
        USHORT                   index_to_ts;
        BOOLEAN                  is_valid;
    }SCAN_SERVICE_LIST;


/******************************************************************************/
/*                                  MAPPER 3                                  */
/******************************************************************************/
#define ONS_FFS_FILE_NAME_FFS_MAPPER3       ("FFSFTA2.bin")

typedef struct
    _STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT
    {
        UBYTE                       checksum    ;
        UBYTE                       network_info_index ;
        UBYTE                       serv_type       ;
        UBYTE                       free_ca_mode;
        EPG_DELIVERY_DESC           desc            ;
        SERVICE_REF                 serv_ref        ;
        UBYTE                       serv_name[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME];
        USHORT                      prev_service;
        USHORT                      next_service;
    } STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT;

typedef struct
    _STORED_OTHER_NETWORK_SERVICE_MAPPER_3_CAB
    {
        UBYTE                       checksum;
        UBYTE                       network_info_index ;
        UBYTE                       serv_type;
        UBYTE                       free_ca_mode;
        EPG_DELIVERY_DESC_EX        desc;
        SERVICE_REF                 serv_ref;
        UBYTE                       serv_name[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME];
        UBYTE                       eit_sc_pf_flag;
        USHORT                      prev_service;
        USHORT                      next_service;
        SERVICE_CHANNEL_NUM         pseudo_ch_number;
    } STORED_OTHER_NETWORK_SERVICE_MAPPER_3_CAB;

typedef struct
    _ONS_LAST_STORED_TIME_MAPPER_3_CAB
    {
        UBYTE       checksum;
        ULONG       last_stored_time;

    } ONS_LAST_STORED_TIME_MAPPER_3_CAB;

typedef struct
    _STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3
    {
        UBYTE       checksum;
        UBYTE       file_version;
        USHORT      first_service;
        USHORT      last_used_slot;
        USHORT      last_free_slot;
        USHORT      total_num_services_stored;
    } STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3;



/*****************************************************************************
*
* Function Name :   ONSMAPPER_RunMapper
* Description   :   Check for Mapper requirements in case of first time
*                   loading and maps the service info to the new cache format
*
* Parameters    :   IN : ons - Other Network Info Cache
*
* Returns       :   STATUS - if not OK, mapper had failed to execute
*
*****************************************************************************/
STATUS SDBMONSMAPPER_RunMapper(STORED_SERVICE* ons);

/*****************************************************************************
*
* Function Name :   ONSMAPPER_RunVersionChangeMapper
* Description   :   Check for version change mapper
*
* Parameters    :   IN : ons - Other Network Info Cache
*
* Returns       :   STATUS - if not OK, mapper had failed to execute
*
*****************************************************************************/
STATUS SDBMONSMAPPER_RunVersionChangeMapper(STORED_SERVICE* ons);

/*****************************************************************************
*
* Function Name :   ONSMAPPER_GetSatelliteIDFromNVRAM
* Description   :   Get the satellite id from persistent store
* Parameters    :   IN  : nvram_index - index of the satellite id from Nvram or
                    OUT : satellite_id - satellite id
*
* Returns       :   void
*
*****************************************************************************/

void SDBMONSMAPPER_GetSatelliteIDFromNVRAM(UBYTE nvram_index, UBYTE* satellite_id);

/*****************************************************************************
*
* Function Name :   SDBMONSMAPPER_RunServiceNameLengthMapper
* Description   :   Check for service name length change mapper
* Parameters    :   IN : ons - Other Network Info Cache
*
*Returns       :   STATUS - if not OK, mapper had failed to execute
*****************************************************************************/
STATUS SDBMONSMAPPER_RunServiceNameLengthMapper(STORED_SERVICE* ons);

#endif /* _SDBM_ONSMAPPER_H_ */


