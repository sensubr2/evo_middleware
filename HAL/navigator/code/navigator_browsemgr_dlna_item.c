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
 *  Project Name         :   DLNA
 *  Task/Module Name     :   Digitally Living N/W Alliance (DLNA)
 *  File Name            :   item.c
 *  Author               :   Raghavendra Vemappa / T. Keerthi Kumar
 *  Originated           :   02/12/2010
 *  Description          :   Item realted functions.
 *
 ******************************************************************************
 *
 *  Modification History
 *  ---------------------------------------------------------------------------
 *  Date             Version     Author                 Changes
 *  ---------------------------------------------------------------------------
 *                   1.00        Raghavendra Vemappa    Initial version
 *  Jan 05, 2011     2.00        T. Keerthi Kumar       Update in source file for
 *                                                      errors/memory handling.
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ucos.h"
#include "upnp.h"

#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "simclist.h"
#include "systemutil_xml.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_browse_mgr.h"
#include "navigator_item_mgr.h"
#include "navigator_utils.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/********************************** MACROS ************************************/

#define MAX_DIGITS              (10)

#define INVALID_ARGS            (255)

#define MAX_VIDEO_TYPE_SUPPORTED (3)

#define MAX_VIDEO_TYPE_STR_LEN  (25)

#define NAV_SET_UBYTE_BIT_1     (UBYTE)0x80
#define NAV_SET_UBYTE_BIT_2     (UBYTE)0x40


/* Reference: Wrapper to strncpy() along with null character fill and avoid copy overwrite */
/* ; left intentionally */
/* Reference: Wrapper to strncpy() along with null character fill and avoid copy overwrite */
/* ; left intentionally */
#define COPYLEN(x, y)           ( (strlen(x) < y) ? strlen(x) : y )
/* If source string is empty, then '\0' character should be copied to destination string */
#define STRNCPY(dst, src, len)  if(NULL != (const char *)src) { strncpy( (char *)dst, (const char *)src, COPYLEN( (const char *)src, (len) ) ) ; ((char *) (dst))[ COPYLEN( (const char *)src, (len) ) ] = '\0' ;} else { ((char *) (dst))[0] = '\0'; }

/* Free the memory if not freed earlier. Then, assign the pointer to NULL. If pointer
 * is NULL earlier, reassign the pointer to NULL. */
#define FREE(ptr)   if(NULL != ptr) free(ptr); ptr = NULL

#define CONVERT_SECS_TO_MILLISECS       1000


/*************************** GLOBAL Parameters ****************************/


/*************************** GLOBAL Functions ****************************/

void  ParseAndGetDate(NAV_BYTE *date_received, NAV_UBYTE *date_string);

void  ParseAndGetTime(NAV_BYTE *date_received, NAV_UBYTE *time_string);

/************************ Internal Function Prototypes ************************/

static NAV_ULONG ParseAndGetHeight(NAV_BYTE *resolution_string);

static NAV_ULONG ParseAndGetWidth(NAV_BYTE *resolution_string);

static NAV_ULONG ConvertDurationToInt(NAV_BYTE *duration_string);

/*static NAV_ULONG DlnaParse_res_interger_property(SYSTEMUTIL_XML_Document_t doc,const char *item,int len );*/

static NAV_UBYTE *DlnaParse_res_property(SYSTEMUTIL_XML_Document_t doc,const char *item,int len );

static DLNA_RESULT DlnaParseCommonItemMetadata(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object);

static MIME_TYPES_SUPPORTENESS_CHECK CheckAndAddSupportedMIMEType(SYSTEMUTIL_XML_Node_t doc_node,
        NAV_GENERIC_OBJECT *generic_object);

/************************ ITEM Function Definitions ************************/

/*******************************************************************************
 *
 *  Function Name : ParseAndGetHeight
 *
 *******************************************************************************/
/*!
 *  \brief    This function gets the height from resolution string
 *
 *  \param[in]  NAV_UBYTE *: Pointer to resolution string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static NAV_ULONG ParseAndGetHeight(NAV_BYTE *resolution_string)
{
    NAV_UBYTE  tempbuf[10];
    NAV_SHORT ch = 0;
    NAV_USHORT icount = 0;
    NAV_ULONG  retval = 0;
    NAV_BOOL loop_cond = NAV_FALSE;

    do
    {
        if( (NULL == strchr((char *)resolution_string,'x')) &&
                (NULL == strchr((char *)resolution_string,'X')) )
        {
            break;
        }
        while(((ch = *resolution_string++) != 'x') && (ch != 'X'))
        {
            tempbuf[icount] = ch;
            icount++;
            if(icount >= MAX_DIGITS)
            {
                ch = INVALID_ARGS;
                break;
            }
        }
        if(ch != INVALID_ARGS)
        {
            tempbuf[icount] = '\0';
            retval = (NAV_ULONG)atol((const char *)tempbuf);
        }
    }while(loop_cond);

    return retval;
}

/*******************************************************************************
 *
 *  Function Name : ParseAndGetWidth
 *
 *******************************************************************************/
/*!
 *  \brief    This function gets the width from resolution string
 *
 *  \param[in]   NAV_UBYTE *: Pointer to resolution string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static NAV_ULONG ParseAndGetWidth(NAV_BYTE *resolution_string)
{
    NAV_BYTE  *tempptr = NULL;
    NAV_BYTE  tempbuf[10];
    NAV_BYTE  ch = 0;
    NAV_USHORT icount = 0;
    NAV_ULONG  retval = 0;
    NAV_BOOL loop_cond = NAV_FALSE;

    do
    {
        tempptr = (NAV_BYTE *)strchr((char *)resolution_string,'x');
        if(tempptr == NULL)
        {
            tempptr = (NAV_BYTE *)strchr((char *)resolution_string,'X');
        }
        if(tempptr == NULL)
        {
            break;
        }
        tempptr++;
        while((ch = *tempptr++))
        {
            tempbuf[icount] = ch;
            icount++;
        }
        tempbuf[icount] = '\0';
        retval = (NAV_ULONG)atol((const char *)tempbuf);
    }while(loop_cond);
    return retval;
}

/*******************************************************************************
 *
 *  Function Name : ConvertDurationToInt
 *
 *******************************************************************************/
/*!
 *  \brief    This function converts the duration string to integer
 *
 *  \param[in]   NAV_UBYTE *: Pointer to duration string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static NAV_ULONG ConvertDurationToInt(NAV_BYTE *duration_string)
{
    NAV_BYTE  tempbuf[10];
    NAV_USHORT seconds=60 * 60;
    NAV_USHORT icount=0;
    NAV_ULONG  duration_long = 0;
    NAV_ULONG tempnum = 0;
    NAV_BYTE  ch = 0;
    NAV_BOOL loop_cond = NAV_FALSE;

    do
    {
        if(duration_string == NULL)
        {
            break;
        }
        while(*duration_string)
        {
            if((ch = *duration_string++)!= ':' && ch != '.')
            {
                tempbuf[icount] = ch;
                icount++;
            }
            else
            {
                tempbuf[icount] = '\0';

                icount = 0;
                tempnum = atol((const char *) tempbuf);
                if(tempnum > 0)
                {
                    duration_long = duration_long + tempnum * seconds;
                }
                seconds = seconds / 60;
            }
        }
        tempbuf[icount] = '\0';
        duration_long = duration_long * 1000;
        tempnum = atol((const char *) tempbuf);
        duration_long = tempnum + duration_long;

    }while(loop_cond);

    return duration_long;
}

/*******************************************************************************
 *
 *  Function Name : CheckAndAddSupportedMIMEType
 *
 *******************************************************************************/
/*!
 *  \brief    This function checks for the supported MIME types.
 *
 *  \param[in]   SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *               NAV_GENERIC_OBJECT * - Pointer to generic object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static  MIME_TYPES_SUPPORTENESS_CHECK CheckAndAddSupportedMIMEType(
        SYSTEMUTIL_XML_Node_t doc_node,
        NAV_GENERIC_OBJECT *generic_object)
{
    const char supported_video_types[MAX_VIDEO_TYPE_SUPPORTED][MAX_VIDEO_TYPE_STR_LEN] = {"audio/mp2t",
        "video/mp2t",
        "image/jpeg"};
    SYSTEMUTIL_XML_NodeList_t res_list = NULL;
    SYSTEMUTIL_XML_Node_t res_node = NULL;
    SYSTEMUTIL_XML_NamedNodeMap_t attribute = NULL;
    SYSTEMUTIL_XML_Node_t att_node = NULL;

    MIME_TYPES_SUPPORTENESS_CHECK result = NAV_UNSUPPORTED_MIME_TYPE;
    NAV_BOOL  valid_type_found = NAV_FALSE;
    NAV_UBYTE i = 0;
    NAV_UBYTE list_length, loop_index;
    NAV_UBYTE nmt, nm_len;
    NAV_BYTE *value;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("CheckAndAddSupportedMIMEType");

    do
    {
        /* Ref: Internally below API converts 'SYSTEMUTIL_XML_Document_t' to '(SYSTEMUTIL_XML_Node_t )' */
        res_list = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)doc_node, (const NAV_UBYTE *)NAV_RES_STR); /* CQ1256712 */
        if( NULL == res_list )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Resource List is EMPTY - No 'res' field"));
            break; /* Break DO-WHILE loop */
        }

        list_length =  SYSTEMUTIL_XML_NodeList_length( res_list );/* count - no free() */

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "MIME Type: Resource list is %d", list_length));

        for( loop_index = 0; loop_index < list_length; loop_index++ )
        {
            res_node = SYSTEMUTIL_XML_NodeList_item( res_list, loop_index ); /* reference - no free() */

            if(NULL == res_node)
                continue;

            attribute = SYSTEMUTIL_XML_Node_getAttributes(res_node); /* malloc - do free() */
            if(NULL != attribute)
            {
                nm_len = SYSTEMUTIL_XML_NamedNodeMap_getLength(attribute);/* count - no free() */

                for(nmt = 0; nmt < nm_len; nmt++)
                {
                    att_node = SYSTEMUTIL_XML_NamedNodeMap_item(attribute, nmt);/* reference - no free()*/

                    if(NULL != att_node)
                    {
                        const char* name = (char*)SYSTEMUTIL_XML_Node_getNodeName(att_node);/* reference - no free() */

                        if(strncmp(name, NAV_PROTOCOL_INFO_STR, NAV_STRLEN(NAV_PROTOCOL_INFO_STR)) == 0)
                        {
                            value = (NAV_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue(att_node); /* reference - no free() */

                            if(strstr((char *)value, NAV_HTTP_PROTOCOL_STR))
                            { /* Set the flag indicating 'http' string is present or not present */
                                generic_object->item.bitmask_flag |= NAV_SET_UBYTE_BIT_1;
                            }

                            for (i = 0; i < MAX_VIDEO_TYPE_SUPPORTED; i++)
                            {
                                if (strstr((char *)value, (char *)&supported_video_types[i]))
                                {
                                    valid_type_found = NAV_TRUE;
                                    result = NAV_SUPPORTED_MIME_TYPE;

                                    /* Set the flag indicating 'MIME Type' string is supported or not*/
                                    generic_object->item.bitmask_flag |= NAV_SET_UBYTE_BIT_2 ;

                                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                                "Supported MIME Type:%s", value));

                                    break; /* Break Internal FOR loop - Video Types */
                                }

                            }/* End of FOR loop */

                        }
                    }
                    /* We support only 1 valid type */
                    if (NAV_TRUE == valid_type_found)
                    {
                        break; /* Break FOR loop - nm_len */
                    }
                }
                /* Free the attribute param */
                SYSTEMUTIL_XML_NamedNodeMap_free( attribute );
            }
            /* We support only 1 valid type */
            if (NAV_TRUE == valid_type_found)
            {
                break; /* Break External FOR loop */
            }
        }

        /* Free the resource list */
        SYSTEMUTIL_XML_NodeList_free( res_list );

    } while (loop_cond);


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "MIME Supported status: %d", result));

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaParse_res_property
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the resource metadata
 *
 *  \param[in]   SYSTEMUTIL_XML_Document_t - Pointer to Item list
 *                    const char * - Pointer to Item string
 *                    int - length of Item string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static NAV_UBYTE *DlnaParse_res_property(SYSTEMUTIL_XML_Document_t doc,const char *item,int len )
{
    NAV_BOOL  valid_type_found = NAV_FALSE;
    NAV_USHORT nm_len, nmt;
    NAV_USHORT list_length = 0, loop_index = 0;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_BYTE * attribute_node_name = NULL, * attribute_node_value = NULL;
    NAV_UBYTE * resp_str = NULL;

    SYSTEMUTIL_XML_Node_t attribute_node = NULL;
    SYSTEMUTIL_XML_Node_t resource_node = NULL;
    SYSTEMUTIL_XML_NodeList_t resource_list = NULL;
    SYSTEMUTIL_XML_NamedNodeMap_t attribute = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaParse_res_property");

    do
    {
        resource_list = SYSTEMUTIL_XML_Element_getElementsByTagName( (SYSTEMUTIL_XML_Element_t)doc, (const NAV_UBYTE *)NAV_RES_STR); /* CQ1256712 */
        if(NULL == resource_list)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Resource list is empty"));
            break; /* Break DO-WHILE loop */
        }

        /* Access the length of Resource list */
        list_length = SYSTEMUTIL_XML_NodeList_length( resource_list ); /* count - no free() */

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Resource List length: %d", list_length));


        for(loop_index = 0; loop_index < list_length; loop_index++)
        {
            resource_node = SYSTEMUTIL_XML_NodeList_item( resource_list, loop_index ); /* reference - no free() */
            if(NULL == resource_node)
                continue;

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Found Resource Node pointer"));

            attribute = SYSTEMUTIL_XML_Node_getAttributes(resource_node); /* malloc - do free() */
            if(NULL != attribute)
            {
                nm_len = SYSTEMUTIL_XML_NamedNodeMap_getLength(attribute); /* count - no free() */

                for(nmt = 0; nmt < nm_len; nmt++)
                {
                    attribute_node = SYSTEMUTIL_XML_NamedNodeMap_item(attribute, nmt); /* reference - no free() */
                    if(NULL != attribute_node)
                    {
                        attribute_node_name = (NAV_BYTE *)SYSTEMUTIL_XML_Node_getNodeName(attribute_node); /* reference - no free() */

                        if(strncmp((const char *)attribute_node_name, item, len) == 0)
                        { /* Identified item */
                            valid_type_found = NAV_TRUE;

                            /* Copy to local host pointer */
                            attribute_node_value = (NAV_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue(attribute_node); /* reference - no free() */

                            resp_str = (NAV_UBYTE *) strdup((const char *) attribute_node_value);

                            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                        "Determined Attribute from Resource list: %s",
                                        resp_str));

                        }
                    }

                    /* We support only 1 valid type */
                    if (NAV_TRUE == valid_type_found)
                    {
                        break; /* Break Internal FOR loop */
                    }
                }

                /* Free the attribute param */
                SYSTEMUTIL_XML_NamedNodeMap_free( attribute );
            }

            if(NAV_TRUE == valid_type_found)
            {
                break; /* Break External FOR loop */
            }
        }

        /* Free the memory allocated by iXML parser for Resource List */
        SYSTEMUTIL_XML_NodeList_free( resource_list );

    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return status string: %s", resp_str));

    return resp_str;
}

/*******************************************************************************
 *
 *  Function Name : ParseAndGetDate
 *
 ******************************************************************************/
/*!
 *  \brief    This function parses and gets the date value from date string which
 *            contains both date and time.  example - "2004-05-08T10:00:00"
 *
 * Following are the possible date formats
 *  Object D that has “2005-02-10” .
 *  Object A that has “2004-05-08T10:00:00” .
 *  Object C that has “2004-05-11T12:00:00” .
 *  Object B that has “2003-02-12T18:30:00” .
 *
 *  \param[in]   date_received * - recived date from server
 *                    const char * - parsed date value
 *
 *  \return   none as this is an event handler function
 *
 *******************************************************************************/
void ParseAndGetDate(NAV_BYTE *date_received ,NAV_UBYTE *date_string )
{
    NAV_BYTE *temp_pointer = NULL;

    NAV_LOG_DECLARE_FUNCTION("ParseAndGetDate");

    temp_pointer= (NAV_BYTE *)strsep((char **)&date_received, "T");

    STRNCPY(date_string, temp_pointer, NAV_MAX_DATE_TIME_LEN);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return status string: %s", date_string));

    return ;
}

/*******************************************************************************
 *
 *  Function Name : ParseAndGetTime
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses and gets the time value from date string which
 *            contains both date and time.  example - "2004-05-08T10:00:00"
 *
 *  \param[in]   date_received * - recived date from server
 *                    const char * - parsed time value
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
void ParseAndGetTime(NAV_BYTE *date_received, NAV_UBYTE *time_string )
{
    NAV_BYTE *temp_ptr = NULL;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("ParseAndGetTime");

    do
    {
        temp_ptr = (NAV_BYTE *)strchr((const char *)date_received, 'T');
        if(NULL != temp_ptr)
        {
            temp_ptr++;
            NAV_STRCPY(time_string, temp_ptr);
        }
        else
        {
            *time_string = '\0';
        }
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return status string: %s", time_string));

    return ;
}

/*******************************************************************************
 *
 *  Function Name : DlnaParseCommonItemMetadata
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the common item metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

static DLNA_RESULT DlnaParseCommonItemMetadata(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    NAV_BYTE *id;
    NAV_BYTE *parent_id;
    SYSTEMUTIL_XML_Node_t att_node;
    SYSTEMUTIL_XML_NamedNodeMap_t att;
    NAV_SHORT nm_len;
    NAV_SHORT nmt;
    const char *name; /* Do not initialize here */

    att = SYSTEMUTIL_XML_Node_getAttributes(item_node);

    nm_len = SYSTEMUTIL_XML_NamedNodeMap_getLength(att); /* count */

    /* Initialize output string */
    generic_object->item.object.id[0] = '\0';
    generic_object->item.object.parent_id[0] = '\0';

    for(nmt=0;nmt<nm_len;nmt++)
    {
        att_node = SYSTEMUTIL_XML_NamedNodeMap_item(att, nmt); /* reference */
        if(att_node)
        {
            name = (char*)SYSTEMUTIL_XML_Node_getNodeName(att_node); /* reference */
            if(strncmp((const char *) name, NAV_ID_STR, NAV_STRLEN(NAV_ID_STR)) == 0)
            {
                id = (NAV_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue(att_node); /* reference */
                STRNCPY( (NAV_BYTE*) generic_object->item.object.id, id, NAV_MAX_COPY_STR_LEN );
            }
            else if(strncmp((const char *)name, NAV_PARENT_ID_STR, NAV_STRLEN(NAV_PARENT_ID_STR)) == 0)
            {
                parent_id = (NAV_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue(att_node); /* reference */
                STRNCPY( (NAV_BYTE*) generic_object->item.object.parent_id, parent_id, NAV_MAX_COPY_STR_LEN);
            }
            else if(strncmp((const char *)name, NAV_RESTRICTED_STR, NAV_STRLEN(NAV_RESTRICTED_STR)) == 0)
            {
                if(atoi((char*)SYSTEMUTIL_XML_Node_getNodeValue(att_node)))
                {
                    generic_object->item.object.restricted = NAV_TRUE;
                }
                else
                {
                    generic_object->item.object.restricted = NAV_FALSE;
                }
            }
        }
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
            (const NAV_UBYTE *)"dc:title"); /* malloc - do free() */

    STRNCPY( generic_object->item.object.title, tempstring, NAV_MAX_COPY_STR_LEN);
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
            (const NAV_UBYTE *)"dc:creator"); /* malloc - do free() */

    STRNCPY( generic_object->item.object.creator, tempstring, NAV_MAX_COPY_STR_LEN);
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
            (const NAV_UBYTE *)"upnp:class");/* malloc - do free() */

    STRNCPY( generic_object->item.object.class, tempstring, NAV_MAX_COPY_STR_LEN);
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
            (const NAV_UBYTE *)"upnp:writeStatus");/* malloc - do free() */
    STRNCPY( generic_object->item.object.write_status, tempstring, NAV_MAX_COPY_STR_LEN);
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
            (const NAV_UBYTE *)"upnp:icon"); /* malloc - do free() */
    STRNCPY(  generic_object->item.object.icon, tempstring, NAV_MAX_COPY_STR_LEN);
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
            (const NAV_UBYTE *)"upnp:rating");/* malloc - do free() */

    generic_object->item.object.rating = 0;

    if(NULL != tempstring)
    {
        /* CQ957836: [IN]: Parental rating Exceed PIN keep on coming even after
                 Lock removed from server. */

       if(NAV_TRUE == NAV_check_locked(tempstring))
       {
           generic_object->item.object.rating = 1;
       }
    }
    FREE(tempstring);

    if( NULL != att )
    {
        SYSTEMUTIL_XML_NamedNodeMap_free( att );
    }

    return DLNA_OK;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddItem
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddItem(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    SYSTEMUTIL_XML_NamedNodeMap_t attribute = NULL;
    SYSTEMUTIL_XML_Node_t attribute_node = NULL;
    NAV_SHORT nm_len, loop_index;
    NAV_BYTE *attribute_node_name = NULL, *res_url = NULL, *ref_id = NULL, *albumArtURI = NULL;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItem");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid function arguments"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        /* Process common meta-data items */
        result = DlnaParseCommonItemMetadata(item_node, generic_object);
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to parse Common Meta-Data [status:%d]", result));

            break; /* Break DO-WHILE loop */
        }

        /* Verify whether MIME Type is supported / unsupported */
        if( NAV_SUPPORTED_MIME_TYPE == CheckAndAddSupportedMIMEType(item_node, generic_object) )
        {
            res_url = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node, (const NAV_UBYTE *)"res"); /* malloc - do free() */
            if(NULL == res_url)
            {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "No attribute 'res' in given ITEMs"));
                break; /* Break DO-WHILE loop */
            }
            STRNCPY(generic_object->item.res, res_url, NAV_MAX_URI_LEN);
            FREE(res_url); /* Free the string duped memory */

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "res: url is :%s", generic_object->item.res));
        }/* If MIME Type is not supported then fill all other entries except 'res' string */

        /* Parse Album ART URI parameter */
        albumArtURI = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node, (const NAV_UBYTE *)"upnp:albumArtURI");
        STRNCPY( generic_object->item.albumArtURI, albumArtURI, NAV_MAX_COPY_STR_LEN);
        FREE(albumArtURI);

        /* Parses the attribute values of Items */
        attribute = SYSTEMUTIL_XML_Node_getAttributes(item_node); /* malloc - do free() */
        if(NULL == attribute)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Attributes of given ITEM node is NULL"));

            break; /* Break DO-WHILE loop */
        }

        nm_len = SYSTEMUTIL_XML_NamedNodeMap_getLength(attribute); /* count - no free() */

        /* Initialize Ref ID String */
        generic_object->item.ref_id[0] = '\0';

        for(loop_index = 0; loop_index < nm_len; loop_index++)
        {
            attribute_node = SYSTEMUTIL_XML_NamedNodeMap_item(attribute, loop_index); /* reference - no free() */
            if(NULL != attribute_node)
            {
                attribute_node_name = (NAV_BYTE *) SYSTEMUTIL_XML_Node_getNodeName(attribute_node);/* reference - no free() */
                if(strncmp((const char *) attribute_node_name, NAV_REF_ID_STR, NAV_STRLEN(NAV_REF_ID_STR)) == 0)
                {/* Identified the attribute */
                    ref_id = (NAV_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue(attribute_node); /* reference - no free() */

                    STRNCPY(generic_object->item.ref_id, ref_id, NAV_MAX_COPY_STR_LEN);

                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Attribute value is %s",
                                generic_object->item.ref_id));

                    break; /* Break FOR loop */
                }
            }
        }
        /* Free the dynamic memory allocated for attrib param */
        SYSTEMUTIL_XML_NamedNodeMap_free(attribute);

        result = DLNA_OK;

    } while (loop_cond);
    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddItemAudio
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the audio item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemAudio(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    NAV_ULONG  duration = 0;
    NAV_ULONG  long_value = 0;
    DLNA_RESULT result = DLNA_NOK;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemAudio");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - Audio"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItem(item_node,((NAV_GENERIC_OBJECT *)(&(generic_object->audio_item.item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Failed to parse DlnaAddItem() - Audio"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:genre");
        STRNCPY(  generic_object->audio_item.genre, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:description");
        STRNCPY(  generic_object->audio_item.description, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:longDescription");
        STRNCPY(  generic_object->audio_item.long_description, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:publisher");
        STRNCPY(  generic_object->audio_item.publisher, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:language");
        STRNCPY(  generic_object->audio_item.language, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:relation");
        STRNCPY(  generic_object->audio_item.relation, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:rights");
        STRNCPY(  generic_object->audio_item.rights, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *)DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node, NAV_DURATION_STR, NAV_STRLEN(NAV_DURATION_STR));
        if(tempstring != NULL)
        {
            duration = ConvertDurationToInt(tempstring);
            generic_object->audio_item.duration = duration;
        }
        FREE(tempstring);

        tempstring = (NAV_BYTE *)DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node, NAV_BITRATE_STR, NAV_STRLEN(NAV_BITRATE_STR));
        if(tempstring != NULL)
        {
            long_value = (NAV_ULONG)atol((const char *)tempstring);
            generic_object->audio_item.bitrate = long_value;
        }
        FREE(tempstring);

        result = DLNA_OK;

    } while (NAV_FALSE);

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddItemMusicTrack
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the MusicTrack item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemMusicTrack(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemMusicTrack");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - MusicTrack"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItemAudio(item_node,((NAV_GENERIC_OBJECT *)(&(generic_object->music_track.audio_item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Failed to parse DlnaAddItemAudio() - MusicTrack"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node, (const NAV_UBYTE *)"upnp:artist");
        STRNCPY(  generic_object->music_track.artist, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node, (const NAV_UBYTE *)"upnp:album");
        STRNCPY(  generic_object->music_track.album, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:originalTrackNumber");
        STRNCPY(  generic_object->music_track.original_track_number, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:playlist");
        STRNCPY(  generic_object->music_track.playlist, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:storageMedium");
        STRNCPY(  generic_object->music_track.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:contributor");
        STRNCPY(  generic_object->music_track.contributor, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:date");
        if(tempstring != NULL)
        {
            ParseAndGetTime(tempstring, generic_object->music_track.time);
            ParseAndGetDate(tempstring, generic_object->music_track.date);
        }
        FREE(tempstring);

        result = DLNA_OK;

    } while (NAV_FALSE);
    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddItemAudioBroadcast
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the audio broadcast item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddItemAudioBroadcast(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemAudioBroadcast");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - AudioBroadcast"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItemAudio(item_node,((NAV_GENERIC_OBJECT *)(&(generic_object->audio_broadcast.audio_item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Failed to parse DlnaAddItemAudio() - AudioBroadcast"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node, (const NAV_UBYTE *)"upnp:region"); /* malloc - do free() */
        STRNCPY(  generic_object->audio_broadcast.region, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:radioCallSign"); /* malloc - do free() */
        STRNCPY(  generic_object->audio_broadcast.radio_call_sign, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:radioStationID"); /* malloc - do free() */
        STRNCPY(  generic_object->audio_broadcast.radio_station_id, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:radioBand"); /* malloc - do free() */
        STRNCPY(  generic_object->audio_broadcast.radio_band, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:channelNr"); /* malloc - do free() */
        STRNCPY(  generic_object->audio_broadcast.channel_num, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);


        result = DLNA_OK;

    }while(NAV_FALSE);
    return result;
}
/*******************************************************************************
 *
 *  Function Name : DlnaAddItemAudioBook
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the audio book item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemAudioBook(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemAudioBook");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - AudioBook"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItemAudio(item_node,((NAV_GENERIC_OBJECT *)(&(generic_object->audio_book.audio_item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Failed to parse DlnaAddItemAudio() - AudioBook"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node, (const NAV_UBYTE *)"upnp:storageMedium"); /* malloc - do free() */
        STRNCPY(  generic_object->audio_book.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);


        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node, (const NAV_UBYTE *)"upnp:producer");/* malloc - do free() */
        STRNCPY(  generic_object->audio_book.producer, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:contributor"); /* malloc - do free() */
        STRNCPY(  generic_object->audio_book.contributor, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node, (const NAV_UBYTE *)"dc:date"); /* malloc - do free() */
        if(tempstring != NULL)
        {
            ParseAndGetTime(tempstring,  generic_object->audio_book.time);
            ParseAndGetDate(tempstring, generic_object->audio_book.date);
        }
        FREE(tempstring);

        result = DLNA_OK;

    }while (loop_cond);
    return result;
}
/*******************************************************************************
 *
 *  Function Name : DlnaAddItemVideo
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the video item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemVideo(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_UBYTE *tempstring = NULL;
    NAV_ULONG long_value = 0;
    NAV_ULONG duration = 0;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemVideo");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - Video"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItem(item_node, ((NAV_GENERIC_OBJECT *)(&(generic_object->video_item.item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Failed to parse DlnaAddItem() - Video"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:genre"); /* malloc - do free() */
        STRNCPY(  generic_object->video_item.genre, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring =  NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:description");/* malloc - do free() */
        STRNCPY(  generic_object->video_item.description, tempstring, NAV_MAX_COPY_STR_LEN);
        FREE(tempstring);

        tempstring =  NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:longDescription");/* malloc - do free() */
        STRNCPY(  generic_object->video_item.long_description, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring =  NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:producer"); /* malloc - do free() */
        STRNCPY(  generic_object->video_item.producer, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring =  NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:actor"); /* malloc - do free() */
        STRNCPY(  generic_object->video_item.actor, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring =  NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:director");/* malloc - do free() */
        STRNCPY(  generic_object->video_item.director, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring =  NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:publisher");/* malloc - do free() */
        STRNCPY(  generic_object->video_item.publisher, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring =  NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:language"); /* malloc - do free() */
        STRNCPY(  generic_object->video_item.language, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring =  NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"dc:relation"); /* malloc - do free() */
        STRNCPY(  generic_object->video_item.relation, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node,
                                       (const char *)NAV_RESOLUTION_STR, NAV_STRLEN(NAV_RESOLUTION_STR));
        if(tempstring != NULL)
        {
            long_value = ParseAndGetHeight((NAV_BYTE *)tempstring);
            generic_object->video_item.resolution.height = long_value;
            long_value = ParseAndGetWidth((NAV_BYTE *)tempstring);
            generic_object->video_item.resolution.width = long_value;
            FREE(tempstring);
        }

        /* CQ961240 : [IL] “Play from last viewed position” option is
                      displayed in the synopsis screen for the first time
                      playback from that STB */

        tempstring = DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node,
                                       (const char *)NAV_LAST_POSITION_STR, NAV_MAX_STR_LEN);
        if( NULL != tempstring )
        {
            long_value = (NAV_ULONG)atol((const char *)tempstring);
            generic_object->video_item.last_position_this_stb = (NAV_ULONG)long_value;
        }
        FREE(tempstring);

        tempstring = DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node,
                                       (const char *)NAV_LAST_POS_MOST_RECENT_STR, NAV_MAX_STR_LEN);
        if( NULL != tempstring )
        {
            long_value = (NAV_ULONG)atol((const char *)tempstring);
            generic_object->video_item.last_position_most_recent_stb = (NAV_ULONG)long_value;
        }
        FREE(tempstring);

        tempstring = DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node,
                                        (const char *)NAV_LAST_TIME_POS_STR, NAV_MAX_STR_LEN);
        if( NULL != tempstring )
        {
            long_value = (NAV_ULONG)atol((const char *)tempstring);
            generic_object->video_item.last_time_position_this_stb = (NAV_ULONG)(long_value * CONVERT_SECS_TO_MILLISECS);
        }
        FREE(tempstring);

        tempstring = DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node,
                                        (const char *)NAV_LAST_TIME_POS_MOST_RECENT_STR, NAV_MAX_STR_LEN);
        if( NULL != tempstring )
        {
            long_value = (NAV_ULONG)atol((const char *)tempstring);
            generic_object->video_item.last_time_position_most_recent_stb = (NAV_ULONG)(long_value * CONVERT_SECS_TO_MILLISECS);
        }
        FREE(tempstring);

        tempstring = DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node,
                                        (const char *)NAV_BITRATE_STR, NAV_STRLEN(NAV_BITRATE_STR));
        if(tempstring != NULL)
        {
            long_value = (NAV_ULONG)atol((const char *)tempstring);
            generic_object->video_item.bitrate = long_value;
        }
        FREE(tempstring);

        tempstring = DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node, NAV_DURATION_STR, NAV_STRLEN(NAV_DURATION_STR));
        if(tempstring != NULL)
        {/* change this to integer */
            duration = ConvertDurationToInt((NAV_BYTE *)tempstring);
            generic_object->video_item.duration = duration;
        }
        FREE(tempstring);

        result = DLNA_OK;

    } while(loop_cond);
    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddItemMovie
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the movie item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemMovie(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemMovie");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - Movie"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItemVideo(item_node,(NAV_GENERIC_OBJECT *)(&(generic_object->movie.video_item)));
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Failed to parse DlnaAddItemVideo() - Movie"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:storageMedium"); /* malloc - do free() */
        STRNCPY(  generic_object->movie.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:DVDRegionCode"); /* malloc - do free() */
        STRNCPY(  generic_object->movie.dvd_region_code, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:channelName"); /* malloc - do free() */
        STRNCPY(  generic_object->movie.channel_name, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:scheduledStartTime"); /* malloc - do free() */
        STRNCPY(  generic_object->movie.scheduled_start_time, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:scheduledEndTime"); /* malloc - do free() */
        STRNCPY(  generic_object->movie.scheduled_end_time, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);


        result = DLNA_OK;

    }while(loop_cond);
    return result;
}
/*******************************************************************************
 *
 *  Function Name : DlnaAddItemVideoBroadcast
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the video broadcast item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *  CQ958779: "last viewed position" option doesn't display in the synopsis
 *            screen for youtube contents
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemVideoBroadcast(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemVideoBroadcast");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Received Invalid Function arguments - VideoBroadcast"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItemVideo(item_node,(NAV_GENERIC_OBJECT *)(&(generic_object->video_broadcast.video_item)));
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Failed to parse DlnaAddItemVideo() - Movie"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:region"); /* malloc - do free() */
        STRNCPY(  generic_object->video_broadcast.region, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:channelNr"); /* malloc - do free() */
        STRNCPY(  generic_object->video_broadcast.channel_number, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        result = DLNA_OK;

    } while(loop_cond);

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddItemMusicVideoClip
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the musicvideoclip item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemMusicVideoClip(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemMusicVideoClip");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Received Invalid Function arguments - VideoClip"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItemVideo(item_node,((NAV_GENERIC_OBJECT *) (&(generic_object->movie.video_item))));
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to parse DlnaAddItemVideo() - VideoClip"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:artist"); /* malloc - do free() */
        STRNCPY(  generic_object->music_videoclip.artist, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:storageMedium"); /* malloc - do free() */
        STRNCPY(  generic_object->music_videoclip.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:album"); /* malloc - do free() */
        STRNCPY(  generic_object->music_videoclip.album, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:scheduledStartTime"); /* malloc - do free() */
        STRNCPY(  generic_object->music_videoclip.scheduled_start_time, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:scheduledStopTime"); /* malloc - do free() */
        STRNCPY(  generic_object->music_videoclip.scheduled_end_time, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:director"); /* malloc - do free() */
        STRNCPY(  generic_object->music_videoclip.director, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:contributor"); /* malloc - do free() */
        STRNCPY(  generic_object->music_videoclip.contributor, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:date"); /* malloc - do free() */

        if(tempstring != NULL)
        {
            ParseAndGetTime(tempstring, generic_object->music_videoclip.time);
            ParseAndGetDate(tempstring, generic_object->music_videoclip.date);
        }
        FREE(tempstring);

        result = DLNA_OK;

    } while (loop_cond);

    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddItemImage
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the image item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemImage(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    NAV_ULONG  long_value = 0;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemImage");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Received Invalid Function arguments - Image"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItem(item_node, ((NAV_GENERIC_OBJECT *)(&(generic_object->image_item.item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to parse DlnaAddItem() - Image"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:description"); /* malloc - do free() */
        STRNCPY(  generic_object->image_item.description, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:longDescription"); /* malloc - do free() */
        STRNCPY(  generic_object->image_item.long_description, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:storageMedium"); /* malloc - do free() */
        STRNCPY(  generic_object->image_item.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:publisher");/* malloc - do free() */
        STRNCPY(  generic_object->image_item.publisher, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:date"); /* malloc - do free() */
        if(tempstring != NULL)
        {
            ParseAndGetTime(tempstring, generic_object->image_item.time);
            ParseAndGetDate(tempstring, generic_object->image_item.date);
        }
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:rights");/* malloc - do free() */
        STRNCPY(  generic_object->image_item.rights, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        /* add size from didl lite */
        tempstring = (NAV_BYTE *)DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node, NAV_SIZE_STR, NAV_STRLEN(NAV_SIZE_STR));
        if(tempstring != NULL)
        {
            long_value = atoi((const char *)tempstring);
            generic_object->image_item.size = long_value;
        }
        FREE(tempstring);

        /* Process resolution string (heigth * width) of Image Item */
        tempstring = (NAV_BYTE *)DlnaParse_res_property((SYSTEMUTIL_XML_Document_t)item_node, NAV_RESOLUTION_STR, (int)NAV_STRLEN(NAV_RESOLUTION_STR));
        if(NULL != tempstring)
        {
            generic_object->image_item.resolution.height = (NAV_USHORT) ParseAndGetHeight(tempstring);
            generic_object->image_item.resolution.width = (NAV_USHORT) ParseAndGetWidth(tempstring);
        }
        FREE(tempstring);

        result = DLNA_OK;
    }while(loop_cond);

    return result;
}
/*******************************************************************************
 *
 *  Function Name : DlnaAddItemImagePhoto
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the photo item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemImagePhoto(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemImagePhoto");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - Image Photo"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItemImage(item_node, ((NAV_GENERIC_OBJECT *) (&(generic_object->photo.image_item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to parse DlnaAddItemImage() - Image"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:album"); /* malloc - do free() */
        STRNCPY(  generic_object->photo.album, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        result = DLNA_OK;

    } while (loop_cond);

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddItemPlaylist
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the playlist item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemPlaylist(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemPlaylist");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - Playlist"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItem(item_node, ((NAV_GENERIC_OBJECT *)(&(generic_object->playlist_item.item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to parse DlnaAddItem() - Image"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:artist"); /* malloc - do free() */
        STRNCPY(  generic_object->playlist_item.artist, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:genre"); /* malloc - do free() */
        STRNCPY(  generic_object->playlist_item.genre, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:longDescription"); /* malloc - do free() */
        STRNCPY(  generic_object->playlist_item.long_description, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:storageMedium"); /* malloc - do free() */
        STRNCPY(  generic_object->playlist_item.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:description"); /* malloc - do free() */
        STRNCPY(  generic_object->playlist_item.description, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:date"); /* malloc - do free() */
        if(tempstring != NULL)
        {
            ParseAndGetTime(tempstring, generic_object->playlist_item.time);
            ParseAndGetDate(tempstring, generic_object->playlist_item.date);
        }
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:language"); /* malloc - do free() */
        STRNCPY(  generic_object->playlist_item.language, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        result = DLNA_OK;
    } while (loop_cond);

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddItemText
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the text item specific metadata
 *
 *  \param[in]    SYSTEMUTIL_XML_Node_t - Pointer to Item node
 *  \param[out]  NAV_GENERIC_OBJECT * - Pointer to response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddItemText(SYSTEMUTIL_XML_Node_t item_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    DLNA_RESULT result = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddItemText");

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == item_node) || (NULL == generic_object) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Function arguments - Text"));
            result = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        result = DlnaAddItem(item_node, ((NAV_GENERIC_OBJECT *)(&(generic_object->text_item.item))) );
        if(DLNA_OK != result)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to parse DlnaAddItem() - Image"));
            break; /* Break DO-WHILE loop */
        }

        tempstring = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:author"); /* malloc - do free() */
        STRNCPY( (NAV_BYTE *) generic_object->text_item.author, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:protection"); /* malloc - do free() */
        STRNCPY( (NAV_BYTE*) generic_object->text_item.protection, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:longDescription"); /* malloc - do free() */
        STRNCPY( (NAV_BYTE*) generic_object->text_item.long_description, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"upnp:storageMedium");/* malloc - do free() */
        STRNCPY( (NAV_BYTE*) generic_object->text_item.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:description");/* malloc - do free() */
        STRNCPY( (NAV_BYTE*) generic_object->text_item.description, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:publisher"); /* malloc - do free() */
        STRNCPY( (NAV_BYTE*) generic_object->text_item.publisher, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE*)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:contributor"); /* malloc - do free() */
        STRNCPY( (NAV_BYTE*) generic_object->text_item.contributor, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE*)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:date"); /* malloc - do free() */
        if(tempstring != NULL)
        {
            ParseAndGetTime(tempstring, generic_object->text_item.time);
            ParseAndGetDate(tempstring, generic_object->text_item.date);
        }
        FREE(tempstring);

        tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:relation"); /* malloc - do free() */
        STRNCPY( (NAV_BYTE *) generic_object->text_item.relation, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE*)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:language"); /* malloc - do free() */
        STRNCPY( (NAV_BYTE *) generic_object->text_item.language, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        tempstring = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                (const NAV_UBYTE *)"dc:rights"); /* malloc - do free() */
        STRNCPY( (NAV_BYTE*) generic_object->text_item.rights, tempstring, NAV_MAX_COPY_STR_LEN );
        FREE(tempstring);

        result = DLNA_OK;

    } while(loop_cond);

    return result;
}

