/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems              *
*                                                                              *
*            P R O P R I E T A R Y       C O N F I D E N T I A L               *
****************************************************************************** *
* The copyright of this document is vested in News Digital Systems Ltd.        *
* without whose prior written permission its contents must not be published,   *
* adapted or reproduced in any form or disclosed or issued to any third party. *
*******************************************************************************/
/*! \file nvram.c
*   \brief  IInterface to deal with Generic NVRAM Mapper
*
*   \module name STORAGE_UTIL
*   \author Kunal Kishor
*
*******************************************************************************/

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

#ifndef _NV_MAP_H_
#define _NV_MAP_H_

#define COPY_HEADER(dest, src, offset, hsize)  \
    NvUtil_HeaderToBuffer(dest, &src);         \
    NvUtil_WriteChecksumInBuffer(dest, hsize); \
    offset += hsize;

#define IS_HEADER_MAPPER_NEEDS_TO_RUN(mapper_to_run)           (mapper_to_run & RUN_TLV_HEADER_MAPPER) ? TRUE : FALSE
#define IS_DATA_MAPPER_NEEDS_TO_RUN(mapper_to_run)             (mapper_to_run & RUN_TLV_DATA_MAPPER)   ? TRUE : FALSE

/* Mapper version defines */
typedef enum _GENERIC_MAPPE_VALUES
{
    GENERIC_MAPPER_VALUE_INITIAL = 6000,
    GENERIC_MAPPER_VALUE_1,     /* Mapper for re-writing NVRAM ONS checksum */
    GENERIC_MAPPER_VALUE_2,     /* Mapper for setting aspect ratio in display_type */
    GENERIC_MAPPER_VALUE_3,     /* Mapper for setting front_end_type */
    GENERIC_MAPPER_VALUE_4,     /* Mapper for setting startup_entry_point_index */
    GENERIC_MAPPER_VALUE_5,     /* Mapper for system settings from core nvram */
    GENERIC_MAPPER_VALUE_6,     /* Mapper for copying PPV history from PVR nvram area to DVRLITE nvram area */
    GENERIC_MAPPER_VALUE_7,     /* Mapper for converting the GROUP source mask, if set in GlobalSearch history to the new
                                   member. */
    GENERIC_MAPPER_VALUE_8,     /* Mapper for regon info setting according to bouquet id */
    GENERIC_MAPPER_VALUE_9,     /* Mapper for setting lnb_22khz_tone based on the reserved byte */
    GENERIC_MAPPER_VALUE_10,    /* Mapper for enabling wifi by default*/
    GENERIC_MAPPER_VALUE_11,    /* Mapper for enabling stored wifi as active one*/
    GENERIC_MAPPER_VALUE_12,    /* Mapper to Support Dual SATCR requirement.*/
    GENERIC_MAPPER_VALUE_MAX    /* Add all enums above MAX value */
} GENERIC_MAPPE_VALUES;

/* Add new value above and change the current value to the new macro defined */
#define GENERIC_MAPPER_VALUE_CURRENT (GENERIC_MAPPER_VALUE_MAX - 1)

/* Mask to extract 15 least significant bits of the ffs index, based on which generic mapper will be executed */
#define GENERIC_MAPPER_MASK 	   (0x7FFF)

/* Mask to extract MSB of ffs index, based on which copy of reminders from xcatalog to nvram will happen */
#define PVR_TO_DVRLITE_MAPPER_MASK (0x8000)

#define INVALID_PROGRAM_ID 0xFFFFFFFF

typedef enum _NV_MAP_EVENT
{
    MAP_EVENT_NONE                     = (0x00000000),
    MAP_EVENT_ITEM_CHANGED             = (0x00000001),
    MAP_EVENT_NEW_MEMBER_ADDITION      = (0x00000002),
    MAP_EVENT_DELETE_STRUCTURE         = (0x00000004),
    MAP_EVENT_MAX                      = (0x00000008)
} NV_MAP_EVENT;


/* structure for current nvram mapper information */
typedef struct _GENERIC_MAPPER_INFO
{
    UBYTE *old_nvram_area;
    UBYTE *new_nvram_area;
    USHORT old_offset;
    USHORT new_offset;
    USHORT old_nvram_size;
    USHORT new_nvram_size;
} GENERIC_MAPPER_INFO;

typedef enum _TLV_HEADER_VERSION
{
    BOOKED_PROGRAM_VESRION = 1,
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    TLV_SIGNATURE_VERSION,
#endif
 /* !!!ALL NEW NVRAM HEADER VERSION SHOULD BE ADDED BEFORE EPGE_TLV_VERSION!!!*/
    EPGE_TLV_VERSION
} TLV_HEADER_VERSION;

typedef struct _ITEM_SPECIFIC_MAPPER_DATA_
{
    E_NVRAM_ITEM_ID item_id;
    USHORT nv_fixed_size;
    USHORT code_fixed_size;
    USHORT fixed_size_to_copy;
    USHORT nv_var_count;
    USHORT var_item_to_copy;
    USHORT no_of_rec_to_reset;
    UBYTE *data;
    UBYTE *item_data; /*out data */
    USHORT count; /* out data*/
    USHORT cd_offset; /* out data */
    USHORT no_of_rec_to_copy;
    USHORT nv_skip_count; /* out data */
    USHORT cd_skip_count; /* out data */
    NV_ITEM_DESC nvram_desc;
    TABLE_HEADER_T nv_hdr;
    TABLE_HEADER_T cd_hdr;
}ITEM_SPECIFIC_MAPPER_DATA;

/* Enum used to expresse change in existing NVRAM item record count */
typedef enum
{
    ITEM_RECORDS_COUNT_NO_CHANGE = 0, /* Number of items remain sanme */
    ITEM_RECORDS_COUNT_INC,/* Number of items increased */
    ITEM_RECORDS_COUNT_DEC /* Number of items decreased */
}ITEM_RECORDS_COUNT_CHANGE;

typedef enum
{
    /**comment rename to change_in_)*/
    CHANGE_TYPE_UNKNOWN_RECORD = 0,
    CHANGE_TYPE_REMINDER_RECORDS,
    CHANGE_TYPE_PPV_HISTORY_RECORDS
}BOOKED_PROGRAM_ITEM_CHANGE_TYPE;


/***********************************************************************
Function    :   NVMAP_Start

Description : this fuction starts the running genric mapper

Parameters  : ULONG mapper_to_run - It contains the bit values for the type of mapper to run(i.e,Header or data Mapper)
* Returns   :   STATUS -
                    OK :- Mapping is done correctly
                    Error : Nvram will cleared
************************************************************************/
STATUS NVMAP_Start(_in_ ULONG mapper_to_run);

/*****************************************************************************
* Function Name :   NvMap_RunInternalMapper
* Description   :   Runs the generic NVRAM mapper which will be common across
*       multiple projects.Engine will use this mapper to correct /change any
*       TLV data related information.
*
* Parameters    :   NVRAM_RESET_SETTINGS - reset_items
*                   Will check for the reset item list & if already a field in the
*                   item is reset, then we should not reset it again
*
* Returns       :   STATUS - if not OK, Error in running mapper
*****************************************************************************/
STATUS NvMap_RunInternalMapper(_in_ NVRAM_RESET_SETTINGS *reset_items);

/*****************************************************************************
* Function Name :   NvMap_TLVHeaderMapper
* Description   :   Runs the NVRAM header mapperwhich will be common across
*       multiple projects.Engine will use this mapper to correct /change any
*       TLV header related information.
*
* Parameters    :   void
*
* Returns       :   STATUS - if not OK, Error in running mapper
*****************************************************************************/
STATUS NvMap_TLVHeaderMapper(void);

/*****************************************************************************
* Function Name :   NvMap_TLVDataMapper
* Description   :   Runs the NVRAM data mapperwhich will be common across
*       multiple projects.Engine will use this mapper to correct /change any
*       TLV data related information.
*
* Parameters    :   BOOLEAN is_hdr_mapper_executed - input param which tells whether
                           TLVHeaderMapper ran or not
*
* Returns       :   STATUS - if not OK, Error in running mapper
*****************************************************************************/
STATUS NvMap_TLVDataMapper(_in_ BOOLEAN is_hdr_mapper_executed);

/********************************************************************************
* Function Name :   NvMap_UpdateInternalMapperIndex
* Description   :   Internal Mapper Index (FFS list start index)
*                   is updated to GENERIC_MAPPER_VALUE_CURRENT
* Parameters    :   STATUS  - OK: If mapper index is updated correctly, else
                              ERROR
*****************************************************************************/
STATUS NvMap_UpdateInternalMapperIndex(void);

#endif /*_NV_MAP_H_*/

#endif  /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/
