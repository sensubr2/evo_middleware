/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CAPTRANS_OUTPUT_PRIVATE_H_
#define CAPTRANS_OUTPUT_PRIVATE_H_

typedef struct
{
    CAPTRANS_OUTPUT_ATTRIBUTE_Font attribute;
}CAPTRANS_OUTPUT_ATTRIBUTE_FontInternal;

typedef struct
{
    CAPTRANS_OUTPUT_ATTRIBUTE_Style attribute;
}CAPTRANS_OUTPUT_ATTRIBUTE_StyleInternal;

typedef struct
{
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue   attribute;
    CAPTRANS_OUTPUT_RegionHandle    region_handle;
    CAPTRANS_OUTPUT_Time            start_time;
    CAPTRANS_OUTPUT_Time            end_time;
}CAPTRANS_OUTPUT_ATTRIBUTE_CueInternal;

typedef struct
{
    CAPTRANS_OUTPUT_ATTRIBUTE_Region attribute;
    const uint8_t* utf8_image;
}CAPTRANS_OUTPUT_ATTRIBUTE_RegionInternal;

typedef union
{
    CAPTRANS_OUTPUT_ATTRIBUTE_FontInternal font;
    CAPTRANS_OUTPUT_ATTRIBUTE_StyleInternal style;
    CAPTRANS_OUTPUT_ATTRIBUTE_CueInternal cue;
    CAPTRANS_OUTPUT_ATTRIBUTE_RegionInternal region;
}CAPTRANS_OUTPUT_ATTRIBUTE;

typedef struct
{
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_DATA_TYPE type;
    CAPTRANS_OUTPUT_FontHandle handle;
    CAPTRANS_OUTPUT_ATTRIBUTE attributes;
    SYSTEMUTIL_DLIST_List_t element_list;
    uint32_t ref_count;
}CAPTRANS_OUTPUT_ObjectData;

typedef struct
{
    CAPTRANS_OUTPUT_Handle handle;
    CAPTRANS_DATA_TYPE type;
    CAPTRANS_OUTPUT_RegionHandle default_region;
    SYSTEMUTIL_DLIST_List_t font_list;
    SYSTEMUTIL_DLIST_List_t style_list;
    SYSTEMUTIL_DLIST_List_t cue_list;
    SYSTEMUTIL_DLIST_List_t region_list;
}CAPTRANS_OUTPUT_Data;

#endif

