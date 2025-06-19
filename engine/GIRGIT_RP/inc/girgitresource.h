/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Resource Pool                                       *
*  Task/Module Name    :  Girgit                                              *
*  File Name           :  girgitresource.h                                    *
*  Author              :  Pranay J                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _GIRGIT_RESOURCE_H_
#define _GIRGIT_RESOURCE_H_

/*****************************************************************************
*                               Macros                                       *
******************************************************************************/

#define FONT_SIZE_ASCENT_DESCENT    (3)

/*****************************************************************************
*                                Enumerations                                *
******************************************************************************/

/************************************************************************
            Girgit Resources
*************************************************************************/
/* URL Resource elements */
typedef struct
_GIRGIT_URL_RESOURCE
{
    UBYTE           *url_byte;
    ULONG           url_type;
    ULONG           size;
}GIRGIT_URL_RESOURCE;

/*COLOR Resource elements */
typedef struct
_GIRGIT_COLOR_RESOURCE
{
    ULONG           rgbx;
}GIRGIT_COLOR_RESOURCE;

/* IMAGE Resource elements */
typedef struct
_GIRGIT_IMAGE_RESOURCE
{
    UBYTE      cache_priority;
    UBYTE      image_type;
    UBYTE      mirror_type;
    UBYTE      pallete_source;
    ULONG      size;
    UBYTE     *data;
}GIRGIT_IMAGE_RESOURCE;

/* FONT Resource elements */
typedef struct
_GIRGIT_FONT_RESOURCE
{
    UBYTE   *font_file_name;
    ULONG   font_file_name_size;
    UBYTE   font_size;
    UBYTE   ascent;
    UBYTE   descent;
}GIRGIT_FONT_RESOURCE;

/* STRING Resource elements */
typedef struct
_GIRGIT_STRING_RESOURCE
{
    UBYTE           *string_char;
    USHORT          size;
    ISO639       lang_code;
}GIRGIT_STRING_RESOURCE;

typedef struct
_GIRGIT_FONT_DATA_RESOURCE
{
    UBYTE   font_type;
    UBYTE   char_set;
    UBYTE   point_size;
    UBYTE   font_name[255];
    uint32_t   font_name_size;
    UBYTE   *font_data;
    uint32_t   font_data_size;
    uint32_t   language_id;
    void*     font_specific_data;
}GIRGIT_FONT_DATA_RESOURCE;

/* SCREEN Resource elements */
#define GIRGIT_SCREEN_RESOURCE CUSTOM_RESOURCE

/* ANIMATIONMAP Resource elements */
#define GIRGIT_ANIMATIONMAP_RESOURCE CUSTOM_RESOURCE

/* ANIMATIONSCHEME Resource elements */
#define GIRGIT_ANIMATIONSCHEME_RESOURCE CUSTOM_RESOURCE

/* STYLE Resource elements */
#define GIRGIT_STYLE_RESOURCE CUSTOM_RESOURCE

/* GROUP Resource elements */
#define GIRGIT_GROUP_RESOURCE CUSTOM_RESOURCE

/* GROUP Resource elements */
#define GIRGIT_CONTEXT_RESOURCE CUSTOM_RESOURCE
#endif //_GIRGIT_RESOURCE_H_


