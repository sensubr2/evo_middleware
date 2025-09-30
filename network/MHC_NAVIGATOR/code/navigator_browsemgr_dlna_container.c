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
 *  File Name            :   container.c
 *  Author               :   Raghavendra Vemappa
 *  Originated           :   02/12/2010
 *
 *  Description          :   Container specific functions.
 *
 ******************************************************************************
 *
 *  Modification History
 *  ---------------------------------------------------------------------------
 *  Date             Version     Author                 Changes
 *  ---------------------------------------------------------------------------
 *                   1.00        Raghavendra Vemappa    Initial version
 *  06/01/2010       2.00        T. Keerthi Kumar       Updated error/memory leak
 *                                                      handling
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include <stdlib.h>
/*#include <malloc.h>*/
#include <string.h>

#include <stdio.h>
#include <string.h>

#include "ucos.h"
#include "upnp.h"

#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "simclist.h"
#include "systemutil_xml.h"

#include "navigator_utils.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_browse_mgr.h"
#include "navigator_container_mgr.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/


/******************************* MACROS ****************************************/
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

/***************************** Internal function Declarations ****************************/

/***************************** Extern function Declarations ****************************/

extern void  ParseAndGetDate(NAV_BYTE *date_received, NAV_UBYTE *date_string);

extern void  ParseAndGetTime(NAV_BYTE *date_received, NAV_UBYTE *time_string);


/***************************** FUNCTION Definitions ****************************/

/*******************************************************************************
 *
 *  Function Name : check_locked
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses rating metadata value and returns status
 *            whether it is parentally locked/not.
 *
 *  \param[in]  NAV_BYTE *tempstring - Pointer to the rating metadata value
 *
 *  \return     NAV_BOOL  - whether container is parentally locked/not.
 *
 *  CQ957836: [IN]: Parental rating Exceed PIN keep on coming even after
 *                  Lock removed from server.
 *******************************************************************************/
NAV_BOOL NAV_check_locked(NAV_BYTE *tempstring)
{
    NAV_BOOL status = NAV_FALSE;

    /* Below check is made in this function because UPnP doesn't specity any
       standard for parental lock property string, it can be variable, so in
       future if we need to compare with other string, we can change only this
       function */

    if(!(NAV_STRCMP(tempstring,NAV_EXPLICIT_STR)))
    {
        status = NAV_TRUE;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : DlnaParseCommonMetadata
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the common metadata for container
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaParseCommonMetadata(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    NAV_BYTE *tempstring = NULL;
    NAV_BYTE *id = NULL;
    NAV_BYTE *parent_id = NULL;
    SYSTEMUTIL_XML_Node_t att_node = NULL;
    SYSTEMUTIL_XML_NamedNodeMap_t att = NULL;
    NAV_USHORT nm_len;
    NAV_USHORT nmt;
    const char *name; /* Do not initialize here */

    NAV_LOG_DECLARE_FUNCTION("DlnaParseCommonMetadata");
    NAV_LOG_ENTRY();

    att = SYSTEMUTIL_XML_Node_getAttributes(container_node); /* malloc - do free() */
    if(NULL != att)
    {
        nm_len = (NAV_USHORT)SYSTEMUTIL_XML_NamedNodeMap_getLength(att); /* count - no free() */

        /* Initialize string values */
        generic_object->container.object.id[0] = '\0';
        generic_object->container.object.parent_id[0] = '\0';

        for(nmt = 0; nmt < nm_len; nmt++)
        {
            att_node = SYSTEMUTIL_XML_NamedNodeMap_item(att, nmt); /* reference - no free() */
            if(NULL != att_node)
            {
                name = (char*)SYSTEMUTIL_XML_Node_getNodeName(att_node); /* reference - no free() */
                if(strncmp(name, NAV_ID_STR, NAV_STRLEN(NAV_ID_STR)) == 0)
                {
                    id = (NAV_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue(att_node); /* reference - no free() */
                    STRNCPY(  generic_object->container.object.id, id, NAV_MAX_COPY_STR_LEN );
                }
                else if(strncmp(name, NAV_PARENT_ID_STR, NAV_STRLEN(NAV_PARENT_ID_STR)) == 0)
                {
                    parent_id = (NAV_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue(att_node); /* reference - no free() */
                    STRNCPY(  generic_object->container.object.parent_id, parent_id, NAV_MAX_COPY_STR_LEN );
                }
                else if(strncmp(name, NAV_RESTRICTED_STR, NAV_STRLEN(NAV_RESTRICTED_STR)) == 0)
                {
                    if(atoi((char*)SYSTEMUTIL_XML_Node_getNodeValue(att_node)))
                    {
                        generic_object->container.restricted = NAV_TRUE;
                    }
                    else
                    {
                        generic_object->container.restricted = NAV_FALSE;
                    }
                }
            }
        }
        /* Free the attrib param */
        SYSTEMUTIL_XML_NamedNodeMap_free( att );
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:title"); /* malloc - do free() */
    STRNCPY( generic_object->container.object.title, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);


    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:creator"); /* malloc - do free() */
    STRNCPY(  generic_object->container.object.creator, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:class"); /* malloc - do free() */

    STRNCPY( generic_object->container.object.class, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:writeStatus"); /* malloc - do free() */

    STRNCPY(  generic_object->container.object.write_status, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:icon"); /* malloc - do free() */

    STRNCPY(  generic_object->container.object.icon, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    /* CQ902292 - Parental rating support for Mediashare content in MediaSharePhase-II */
    /* TODO: In Future rating property will be exposed as string to upper layers. */

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
                                                      (const NAV_UBYTE *)"upnp:rating"); /* malloc - do free() */

    generic_object->container.object.rating = 0;

    if(NULL != tempstring)
    {
     /* CQ957836: [IN]: Parental rating Exceed PIN keep on coming even after
        Lock removed from server. */

        if(NAV_TRUE == NAV_check_locked(tempstring))
        {
            generic_object->container.object.rating = 1;
        }
    }
    FREE(tempstring);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "id : %s",
        generic_object->container.object.id));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "parent id : %s",
        generic_object->container.object.parent_id));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "restricted: %d",
        generic_object->container.restricted));

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "dc:title: %s",
        generic_object->container.object.title));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "dc:creator: %s",
        generic_object->container.object.creator));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "upnp:class: %s",
        generic_object->container.object.class));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "upnp:writeStatus: %s",
        generic_object->container.object.write_status));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "upnp:icon: %s",
        generic_object->container.object.icon));

    NAV_LOG_EXIT();

    return DLNA_OK; /* As response vals processing is optional, always send OK */
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddContainer
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddContainer(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    SYSTEMUTIL_XML_Node_t att_node = NULL;
    SYSTEMUTIL_XML_NamedNodeMap_t att = NULL;
    NAV_SHORT nm_len;
    NAV_UINT32 nmt;
    const char *name; /* Do not initialize here */

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainer");
    NAV_LOG_ENTRY();

    result = DlnaParseCommonMetadata(container_node,generic_object);
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaParseCommonMetadata() - Container"));
    }

    att = SYSTEMUTIL_XML_Node_getAttributes(container_node);
    if(NULL != att)
    {
        nm_len = SYSTEMUTIL_XML_NamedNodeMap_getLength(att); /* count - no free() */

        for(nmt = 0; nmt < nm_len; nmt++)
        {
            att_node = SYSTEMUTIL_XML_NamedNodeMap_item(att, nmt); /* reference - no free*() */
            if(NULL != att_node)
            {
                name = (char*)SYSTEMUTIL_XML_Node_getNodeName(att_node); /* reference - no free() */
                if(strncmp(name, NAV_CHILD_CNT_STR, NAV_STRLEN(NAV_CHILD_CNT_STR)) == 0)
                {
                    generic_object->container.child_count =(NAV_USHORT)
                        atoi((char*)SYSTEMUTIL_XML_Node_getNodeValue(att_node));
                }
                else if(strncmp(name, NAV_SEARCHABLE_STR, NAV_STRLEN(NAV_SEARCHABLE_STR)) == 0)
                {
                    if(atoi((char*)SYSTEMUTIL_XML_Node_getNodeValue(att_node)))
                    {
                        generic_object->container.searchable = NAV_TRUE;
                    }
                    else
                    {
                        generic_object->container.searchable= NAV_FALSE;
                    }
                }
            }
        }

        /* Free the attrib param */
        SYSTEMUTIL_XML_NamedNodeMap_free( att );
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:createClass"); /* malloc - do free */

    STRNCPY(  generic_object->container.create_class, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:searchClass"); /* malloc - do free */
    STRNCPY(  generic_object->container.search_class, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "upnp:createClass: %s",
        generic_object->container.create_class));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "upnp:searchClass: %s",
        generic_object->container.search_class));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Child Count:%d - Searchable: %d",
        generic_object->container.child_count, generic_object->container.searchable));

    NAV_LOG_EXIT();

    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerAlbum
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the Album container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddContainerAlbum(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerAlbum");
    NAV_LOG_ENTRY();

    result = DlnaAddContainer(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->album.container))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainer() - Album"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:language"); /* malloc - do free */
    STRNCPY(  generic_object->album.language, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageMedium");/* malloc - do free */
    STRNCPY(  generic_object->album.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:description"); /* malloc - do free */
    STRNCPY(  generic_object->album.description, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:longDescription"); /* malloc - do free */

    STRNCPY(  generic_object->album.long_description, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:publisher"); /* malloc - do free */
    STRNCPY(  generic_object->album.publisher, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);


    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:contributor"); /* malloc - do free */
    STRNCPY(  generic_object->album.contributor, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);


    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:date"); /* malloc - do free */
    if(tempstring != NULL)
    {
        ParseAndGetTime(tempstring,  generic_object->album.time);
        ParseAndGetDate(tempstring, generic_object->album.date);
    }
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:relation"); /* malloc - do free */
    STRNCPY(  generic_object->album.relation, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);


    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:rights"); /* malloc - do free */
    STRNCPY(  generic_object->album.rights, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    NAV_LOG_EXIT();

    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerAlbumPhotoAlbum
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the Photo Album container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddContainerAlbumPhotoAlbum(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerAlbumPhotoAlbum");
    NAV_LOG_ENTRY();

    result = DlnaAddContainerAlbum(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->photo_album.album))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainerAlbum() - Photo Album"));
    }

    NAV_LOG_EXIT();

    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerAlbumMusicAlbum
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the Music Album container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddContainerAlbumMusicAlbum(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerAlbumMusicAlbum");
    NAV_LOG_ENTRY();

    result = DlnaAddContainerAlbum(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->music_album.album))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainerAlbum() - Music Album"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:artist"); /* malloc - do free */
    STRNCPY(  generic_object->music_album.artist, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:genre"); /* malloc - do free */
    STRNCPY(  generic_object->music_album.genre, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:producer"); /* malloc - do free */
    STRNCPY(  generic_object->music_album.producer, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:albumArtURI");/* malloc - do free */
    STRNCPY(  generic_object->music_album.albumArt_url, tempstring, (NAV_MAX_URI_LEN-1) );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:toc"); /* malloc - do free */
    STRNCPY(  generic_object->music_album.toc, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    NAV_LOG_EXIT();

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerGenre
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the Genre container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddContainerGenre(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerGenre");
    NAV_LOG_ENTRY();

    result = DlnaAddContainer(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->genre.container))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainer() - Genre"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:description"); /* malloc - do free */

    STRNCPY(  generic_object->genre.description, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:longDescription");/* malloc - do free */

    STRNCPY(  generic_object->genre.long_description, tempstring, NAV_MAX_COPY_STR_LEN );
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Genre Type: [%s]", generic_object->genre.long_description));
    FREE(tempstring);

    NAV_LOG_EXIT();

    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerGenreMusicGenre
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the Music Genre container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddContainerGenreMusicGenre(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerGenreMusicGenre");
    NAV_LOG_ENTRY();

    result = DlnaAddContainerGenre(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->music_genre.genre))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainerGenre() - Genre Music"));
    }

    NAV_LOG_EXIT();

    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerGenreMovieGenre
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the Movie Genre container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddContainerGenreMovieGenre( SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object )
{
    DLNA_RESULT result = DLNA_NOK;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerGenreMovieGenre");
    NAV_LOG_ENTRY();

    result = DlnaAddContainerGenre(container_node,((NAV_GENERIC_OBJECT *)(&(generic_object->movie_genre.genre))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainerGenre() - Genre Movie"));
    }

    NAV_LOG_EXIT();

    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerPlaylistContainer
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the playlist container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddContainerPlaylistContainer(SYSTEMUTIL_XML_Node_t container_node,
        NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerPlaylistContainer");
    NAV_LOG_ENTRY();

    result = DlnaAddContainer(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->playlist_container.container))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainer(): - Playlist"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:artist"); /* malloc - do free */

    STRNCPY(  generic_object->playlist_container.artist, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:genre"); /* malloc - do free */
    STRNCPY(  generic_object->playlist_container.genre, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:producer");/* malloc - do free */

    STRNCPY(  generic_object->playlist_container.producer, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:description"); /* malloc - do free */

    STRNCPY(  generic_object->playlist_container.description, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:longDescription"); /* malloc - do free */

    STRNCPY(  generic_object->playlist_container.long_description, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageMedium"); /* malloc - do free */

    STRNCPY(  generic_object->playlist_container.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN);
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:contributor"); /* malloc - do free */

    STRNCPY(  generic_object->playlist_container.contributor, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:date"); /* malloc - do free */

    if(tempstring != NULL)
    {
        ParseAndGetTime(tempstring, generic_object->playlist_container.time);
        ParseAndGetDate(tempstring, generic_object->playlist_container.date);
    }
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:language"); /* malloc - do free */

    STRNCPY(  generic_object->playlist_container.language, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:rights"); /* malloc - do free */

    STRNCPY(  generic_object->playlist_container.rights, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    NAV_LOG_EXIT();

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerPerson
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the person container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddContainerPerson(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerPerson");
    NAV_LOG_ENTRY();

    result = DlnaAddContainer(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->person.container))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainer() - Persion"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"dc:language"); /* malloc - do free() */

    STRNCPY(  generic_object->person.language, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    NAV_LOG_EXIT();

    return result;
}


/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerPersonMusicArtist
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the person music artist container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddContainerPersonMusicArtist(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerPersonMusicArtist");
    NAV_LOG_ENTRY();

    result = DlnaAddContainerPerson(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->music_artist.person))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainerPerson() - Person Music Artist"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:genre"); /* malloc - do free() */

    STRNCPY(  generic_object->music_artist.genre, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:artistDiscographyURI"); /* malloc - do free() */

    STRNCPY(  generic_object->music_artist.artist_discography_uri, tempstring, (NAV_MAX_URI_LEN-1) );
    FREE(tempstring);

    NAV_LOG_EXIT();

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerStorageSystem
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the storage system container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddContainerStorageSystem(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerStorageSystem");
    NAV_LOG_ENTRY();

    result = DlnaAddContainer(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->storage_system.container))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process Person Storage system Containers"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageTotal"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_system.storage_total, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageUsed"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_system.storage_used, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageFree"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_system.storage_free, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageMaxPartition"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_system.storage_max_partition, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageMedium"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_system.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    NAV_LOG_EXIT();

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerStorageVolume
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the storage volume container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/

DLNA_RESULT DlnaAddContainerStorageVolume(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerStorageVolume");
    NAV_LOG_ENTRY();

    result = DlnaAddContainer(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->storage_volume.container))));
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainer() - Storage Volume"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageTotal"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_volume.storage_total, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageUsed"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_volume.storage_used, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageFree"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_volume.storage_free, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageMedium"); /* malloc - do free() */

    STRNCPY(  generic_object->storage_volume.storage_medium, tempstring, NAV_MAX_COPY_STR_LEN );
    FREE(tempstring);

    NAV_LOG_EXIT();

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlnaAddContainerStorageFolder
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the storage folder container specific metadata
 *
 *  \param[in]     SYSTEMUTIL_XML_Node_t - Pointer to Container node
 *  \param[out]    NAV_GENERIC_OBJECT * - Pointer response Object
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
DLNA_RESULT DlnaAddContainerStorageFolder(SYSTEMUTIL_XML_Node_t container_node, NAV_GENERIC_OBJECT *generic_object)
{
    DLNA_RESULT result = DLNA_NOK;
    NAV_BYTE *tempstring = NULL;

    NAV_LOG_DECLARE_FUNCTION("DlnaAddContainerStorageFolder");
    NAV_LOG_ENTRY();

    result = DlnaAddContainer(container_node,((NAV_GENERIC_OBJECT *) (&(generic_object->storage_folder.container))) );
    if(DLNA_OK != result) /* Parsing of these fields is optional. Ignore if failed */
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Failed to process DlnaAddContainer() - Storage Folder"));
    }

    tempstring = (NAV_BYTE *) NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
            (const NAV_UBYTE *)"upnp:storageUsed"); /* malloc - do free() */

    STRNCPY(generic_object->storage_folder.storage_used, tempstring, NAV_MAX_COPY_STR_LEN);
    FREE(tempstring);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "upnp:storageUsed: %s",
        generic_object->storage_folder.storage_used));

    NAV_LOG_EXIT();

    return result;
}

