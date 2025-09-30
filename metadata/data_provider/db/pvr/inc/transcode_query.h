/******************************************************************************
 *  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name   : EVO DB
 *       File Name	    : transcode_query.h
 *       Author		    : PRAVALLIKA T,
 *       Created	    : 13/11/2015
 *       Originated     :
 *       Description    : Transcode Prepared query execution
 *
 ******************************************************************************/
#ifndef __INC_TRANSCODE_QUERY_H__
#define __INC_TRANSCODE_QUERY_H__

/*****************************************************************************
*
* Function Name :   TRANSCODEQUERY_GetContentPropValue
* Description   :   Get Content Property info for the requested EMD_TRANSCODE_PROP
*                   from content filter
*
* Parameters    :   _in_ *update_content_element filter information
*                   _in_ property_id required
*                   _in_out_ void **data - returns address of the prop
*
* Returns       :   SYSTEM_STATUS
*
*****************************************************************************/
SYSTEM_STATUS TRANSCODEQUERY_GetContentPropValue(DBP_CONTENT_ELEMENT *update_content_element,
                                     EMD_TRANSCODE_PROP property_id, void **data);

#endif /* __INC_TRANSCODE_QUERY_H__ */


