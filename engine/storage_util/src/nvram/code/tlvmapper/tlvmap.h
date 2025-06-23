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
*  Task/Module Name    :  TLV Mapper                                          *
*  File Name           :  TlvMap.h                                            *
*  Author              :  Kunal Kishor                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for  Tlv mapper                           *
*                      :                                                      *
*                                                                             *
******************************************************************************/
#ifdef EPGE_TLV_NVRAM_MAPPER

#ifndef _TLV_MAPPPER_
#define _TLV_MAPPPER_


/* Max cosntant  Defines . Eg In case of multiple nvram version
 event name can also changes (20 , 30 , 40) In this  NON_TLV_MAX_EVENT_NAME_SIZE
should be defined max size out of all nvram version.. Mapper will get the actual size
through the descriptor for the doing the actual mapping*/

#define NON_TLV_MAX_SW_VERSION_SIZE             (12)

/*Structures for TLV mapper */

typedef struct _NON_TLV_ITEM_DESC
{
    NVRAM_ITEM_ID item_id;
    USHORT          size;
    USHORT          no_of_rec;
    UBYTE           var_len;
    USHORT          var_ele_size[MAX_VARAIBLE_LENGTH];
} NON_TLV_ITEM_DESC;

typedef struct _NON_TLV_MAPPER
{
    UBYTE nv_format_version;
    UBYTE nv_update_version;
    NVRAM_RESET_SETTINGS reset_items[NV_MAX_ITEM];
    NON_TLV_ITEM_DESC nv_desc[NV_LAST_ITEM_ID];
} NON_TLV_MAPPER;

/* structure for current nvram mapper information */
typedef struct _NVRAM_MAPPER_INFO
{
    UBYTE *old_nvram_area;
    UBYTE *new_nvram_area;
    USHORT old_offset;
    USHORT new_offset;
    USHORT old_nvram_size;
    USHORT new_nvram_size;
    USHORT no_of_mapper;
    NON_TLV_MAPPER *mapper_info;
    NVRAM_RESET_SETTINGS *reset_items;
} NVRAM_MAPPER_INFO;


typedef struct _NON_TLV_BOOKED_PROGRAM
{
    UBYTE         _inuse_and_checksum;
    USHORT        booking_status;
    DVB_EVENT_REF event_ref;
    UBYTE         *extra_data;
    USHORT        pseudo_ch;
    UBYTE         *event_name;
    UBYTE         content;
    UBYTE         rating;
    USHORT        booking_flags;
    USHORT        start_date;
    ULONG         start_time;
    USHORT        duration;
    UBYTE         ppv_slot;
    UBYTE         currency_format_num;
    ULONG         price_value;
    USHORT        prog_handle;
    UBYTE         commited;
} NON_TLV_BOOKED_PROGRAM;

typedef struct NON_TLV_VERSION
{
    UBYTE _inuse_and_checksum;
    UBYTE format_version;
    UBYTE update_version;
    UBYTE setup_done;
} NON_TLV_VERSION;

typedef struct _NON_TLV_NETWORK_CONFIG
{
    UBYTE         _inuse_and_checksum;
    DELIVERY_DESC tuning_data;
    USHORT        network_id;
} NON_TLV_NETWORK_CONFIG;

typedef struct _NON_TLV_LNB_CONFIG
{
    UBYTE       _inuse_and_checksum ;
    LNB_CONFIG  lnb ;
} NON_TLV_LNB_CONFIG;

typedef struct _NON_TLV_OTHER_NETWORK_SERVICE_INFO
{
    UBYTE             _inuse_and_checksum;
    UBYTE             network_info_index ;
    EPG_DELIVERY_DESC desc;
    SERVICE_REF       serv_ref;
    UBYTE             serv_type;
    UBYTE             *serv_name;
    UBYTE             free_ca_mode;
} NON_TLV_OTHER_NETWORK_SERVICE_INFO;

typedef struct _NON_TLV_BOX_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE sw_version[NON_TLV_MAX_SW_VERSION_SIZE];
    UBYTE previous_sw_version[NON_TLV_MAX_SW_VERSION_SIZE];
    UBYTE previous_format_version;
    UBYTE previous_update_version;
    ULONG diagnostic;
} NON_TLV_BOX_INFO;

typedef struct _NON_TLV_NETWORK_INFO
{
    UBYTE _inuse_and_checksum;
    USHORT index;
    USHORT network_id;
    ULONG diseqc_mode;
} NON_TLV_NETWORK_INFO;

typedef struct _NON_TLV_BOOKED_PROGRAM_HISTORY
{
    UBYTE  _inuse_and_checksum;
    UBYTE  *event_name;
    ULONG  price_value;
    UBYTE  currency_format_num;
    UBYTE  content_type;
    ULONG  program_id;
    USHORT catalog_id;
    UBYTE  *ex_purchase_data;
} NON_TLV_BOOKED_PROGRAM_HISTORY;


typedef struct _NON_TLV_HD_SETTINGS
{
    UBYTE   _inuse_and_checksum ;
    USHORT  screen_horizontal_offset;
    USHORT  screen_vertical_offset;
    UBYTE   *pref_res;
    UBYTE   display_format;
    UBYTE   aspect_ratio;
    UBYTE   port_type;
    UBYTE   active_video_mode;
} NON_TLV_HD_SETTINGS;

typedef struct _NON_TLV_ENTRY_POINT
{
    UBYTE         _inuse_and_checksum ;
    UBYTE         *satellite_name;
    DELIVERY_DESC tuning_data ;
} NON_TLV_ENTRY_POINT;

/**********************************************************************
Function    :   TLVMap_Start

Description : This fuction convert the Non Tlv data to Tlv data

Return :
        OK :- Mapping is done correctly
        Error : Nvram will cleared
************************************************************************/
STATUS TLVMap_Start(_in_out_ NVRAM_RESET_SETTINGS *nvreset_items);


#endif /*_TLV_MAPPPER_*/

#endif /*EPGE_TLV_NVRAM_MAPPER*/

