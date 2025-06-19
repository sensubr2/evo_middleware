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
*  Project Name         :  GirgitManager                                      *
*  Task/Module Name     :  girgitparser                                       *
*  File Name            :  girgitparser.h                                     *
*  Author               :  Tushar P                                           *
*  Originated           :                                                     *
*                                                                             *
*  Description          :                                                     *
*                                                                             *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _GIRGITPARSER_H_
#define _GIRGITPARSER_H_

/*****************************************************************************
*                               Constants                                    *
******************************************************************************/
/* None */

/*****************************************************************************
*                               Macros                                       *
******************************************************************************/
/* None */

/*****************************************************************************
*                                Enumerations                                *
******************************************************************************/
/*   */
typedef enum
    _E_GiM_GIRGIT_CONTENT
    {
        GIRGIT_CONTENT_UPDATE_CTRL,             /*  EMM Payload                         */
        GIRGIT_CONTENT_THEME_CATALOG,               /*  Theme catalog file                        */
        GIRGIT_CONTENT_DU_CFG,                  /*  Dynamic Update Configuration file           */
        GIRGIT_CONTENT_THEME_CFG,               /*  Theme Configuration file                    */
        GIRGIT_RESOURCE_CONTENT_URL,            /*  File containing the URIs used in the project    */
        GIRGIT_RESOURCE_CONTENT_FONT,           /*  File containing font information            */
        GIRGIT_RESOURCE_CONTENT_IMAGE,          /*  File containing the image resources       */
        GIRGIT_RESOURCE_CONTENT_STRING,         /*  File containing the strings used in a project   */
        GIRGIT_RESOURCE_CONTENT_COLOR,          /*  File containing Color resources          */
        GIRGIT_RESOURCE_CONTENT_SCREEN,         /*  File containing screen resources            */
        GIRGIT_RESOURCE_CONTENT_ANIMATIONMAP,   /*  File containing the supported animation maps    */
        GIRGIT_RESOURCE_CONTENT_ANIMATIONSCHEME,/*  File containing the supported animation schemes */
        GIRGIT_RESOURCE_CONTENT_STYLE,          /*  File containing the style                     */
        GIRGIT_RESOURCE_CONTENT_GROUP,           /*  File containing group information       */
        GIRGIT_RESOURCE_CONTENT_CONTEXT,
        GIRGIT_RESOURCE_CONTENT_FONT_DATA=17,           /*  File containing Font Definfinition       */
        GIRGIT_CONTENT_LANGUAGEPACK_CATALOG,

        /* Any new resource need to be added before CUSTOM*/
        GIRGIT_RESOURCE_CONTENT_CUSTOM, /* Any custom file. Need not have header info */

	GIRGIT_RESOURCE_CONTENT_MAX
    }E_GiM_GIRGIT_CONTENT;

/*****************************************************************************
*                              Structures / Unions                           *
******************************************************************************/
typedef struct
    _GIRGIT_HEADER
    {
        UBYTE type; /* E_GiM_GIRGIT_CONTENT, storing as UBYTE for adherence to binary format */
        UBYTE syntax_version;
        uint32_t file_version;
    }GIRGIT_HEADER;

/*****************************************************************************
*                             Function Prototypes                            *
******************************************************************************/
#ifdef  __cplusplus
extern "C" {
#endif

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
/* Method to parse the control information of the girgit content */
GiM_STATUS GIRGITPARSER_ParseControlContent(_in_ UBYTE *girgit_control_content,
                                            _in_ ULONG size,
                                            _out_ GIRGIT_CONTROL *girgit_control);

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
/* Method to parse the config information of the girgit content */
GiM_STATUS GIRGITPARSER_ParseConfigContent(_in_ UBYTE *girgit_config_content,
                                           _in_ ULONG size,
                                           _out_ GIRGIT_CONFIG *girgit_config);

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
/* Method to parse the header information of the girgit content */
GiM_STATUS GIRGITPARSER_ParseHeaderContent(_in_ UBYTE *girgit_header_content,
                                           _in_ ULONG size,
                                           _out_ GIRGIT_HEADER *girgit_header,
                                           _out_ ULONG *header_size);

#ifdef  __cplusplus
}
#endif

#endif /*_GIRGITPARSER_H_*/

