/*****************************************************************************
*  Copyright (c) 2008  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       :   MH CORE
*  Task/Module Name   :   Navigator
*  File Name          :   navigator_utils.h
*  Author             :   Chandrashekar D Kadlajji
*  Originated         :   06/01/2009
*
*  Description        :   Consists of various structures & function prototypes of navigator utility
*                              functions
*
******************************************************************************
**
******************************************************************************/

#ifndef __DLNA_UTILS_H__
#define __DLNA_UTILS_H__

#define NAV_UTIL_BASE_HEX (16)
#define NAV_UTIL_BASE_DEC (10)
#define NAV_UTIL_BASE_OCT (8)

/* base should be any of NAV_UTIL_BASE_HEX, NAV_UTIL_BASE_DEC or NAV_UTIL_BASE_OCT */
#define NAV_UTIL_STRING_TO_ULONG(s,p,base) strtoul(s,p,base)

 typedef struct _dev_subscribe_param
 {
     NAV_UBYTE * p_location;
     NAV_UBYTE * p_service_name;
     NAV_UBYTE * p_service_id;
     NAV_UBYTE * p_control_url;     /*malloc*/
     NAV_UBYTE * p_event_sub_url;   /*malloc*/
     SYSTEMUTIL_XML_Document_t xml_doc;
 }NAV_DEV_SUBSCRIBE_PARAM_HDLR;

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetElementValue
 *
 ******************************************************************************/
 /*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
char *NAV_DlnaUtil_GetElementValue(SYSTEMUTIL_XML_Element_t element );

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetFirstServiceList
 *
 ******************************************************************************/
 /*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
SYSTEMUTIL_XML_NodeList_t NAV_DlnaUtil_GetFirstServiceList(SYSTEMUTIL_XML_Document_t doc );

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetFirstDocumentItem
 *
 ******************************************************************************/
 /*!
 *     \brief This function parses the XML document and searches for intended string.
 *
 *
 *      \return  Returns the pointer of the string found in the XML document.
 *
 ******************************************************************************/
NAV_UBYTE *NAV_DlnaUtil_GetFirstDocumentItem(SYSTEMUTIL_XML_Document_t doc,const NAV_UBYTE *item);

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetFirstElementItem
 *
 ******************************************************************************/
 /*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
NAV_UBYTE *NAV_DlnaUtil_GetFirstElementItem( SYSTEMUTIL_XML_Element_t element,
                                             const NAV_UBYTE *item );

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_FindAndParseService
 *
 ******************************************************************************/
 /*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
NAV_BOOL NAV_DlnaUtil_FindAndParseService(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_service_params);


#endif /* __DLNA_UTILS_H__ */
