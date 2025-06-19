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
*  Project Name         :  Resource Pool                                      *
*  Task/Module Name     :  Girgit                                       *
*  File Name            :  girgitresourcepack.c                                     *
*  Author               :  Pranay J                                           *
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
#include <string.h>

#include "resourcepool.h"
#include "resourcepoolutil.h"

#include "applog.h"

#include "gimtypes.h"
#include "girgitmanager.h"
#include "gimutil.h"
#include "girgitconfig.h"
#include "girgitcontrol.h"
#include "girgitparser.h"
#include "girgitresourcepack.h"
#include "girgitfontdata.h"

#if (defined _DEBUG  || defined WIN32)
    #define RP_DBG(params)  RP_GIRGITRESOURCEPACK_DBG(params)
#else
    #define RP_DBG(params)
#endif

/* Method to parseGirgit girgit header resource content */
static RP_STATUS parseGirgitHeaderContent(_in_ UBYTE *girgit_header_content, _in_ ULONG size, _out_ GIRGIT_HEADER *girgit_header, _out_ ULONG *header_size);

/* Method to parseGirgit girgit screen resource content */
static RP_STATUS parseGirgitScreenContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit image resource content */
static RP_STATUS parseGirgitImageContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit animation resource content */
static RP_STATUS parseGirgitAnimationContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit animation map resource content */
static RP_STATUS parseGirgitAnimationMapContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit style resource content */
static RP_STATUS parseGirgitStyleContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit font resource content */
static RP_STATUS parseGirgitFontContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit string resource content */
static RP_STATUS parseGirgitStringContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit url resource content */
static RP_STATUS parseGirgitURLContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit color resource content */
static RP_STATUS parseGirgitColorContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit the group resource information of the girgit content */
static RP_STATUS parseGirgitGroupContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit girgit context resource content */
static RP_STATUS parseGirgitContextContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit the color resource information of girgit content */
static RP_STATUS parseGirgitColorResourceContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parse Girgit font data resource information of the girgit content */
static RP_STATUS parseGirgitFontDataContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit the common resource information of girgit content with one iteration */
static RP_STATUS parseGirgitResourceContentWithOneIteration(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit the common resource information of girgit content with two iterations */
static RP_STATUS parseGirgitResourceContentWithTwoIterations(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit the common string / font resource information of the girgit content */
static RP_STATUS parseGirgitResourceWithMultipleResourceContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

/* Method to parseGirgit the common color / animation map resource information of the girgit content */
static RP_STATUS parseGirgitResourceContentWithNoIteration(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);

#ifdef DP_BACKWARD_COMPATIBILITY
static RP_STATUS parseGirgit_1_0_URLContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema);
#endif

RP_STATUS GIRGITRESOURCEPACK_ParseGirgitResourceContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS      status                  = RP_ERROR;

     ULONG          size_of_header          = 0;

     GIRGIT_HEADER  girgit_resource_header  = {0};

     RP_ENTRY_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent"));

     if ((girgit_resource_content != NULL) && (resourceschema !=NULL))
     {
         status = parseGirgitHeaderContent(girgit_resource_content, size, &girgit_resource_header, &size_of_header);

         if(status == RP_OK)
         {
            resourceschema->syntax_version = girgit_resource_header.syntax_version;
            switch(girgit_resource_header.type)
            {
                case GIRGIT_RESOURCE_CONTENT_URL:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_CONTENT_URL_RESOURCE"));
#ifdef DP_BACKWARD_COMPATIBILITY
                    if(girgit_resource_header.syntax_version == 0)
                    {
                        status = parseGirgit_1_0_URLContent(girgit_resource_content, size, resourceschema);
                    }
                    else
#endif
                    {
                        status = parseGirgitURLContent(girgit_resource_content, size, resourceschema);
                    }
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : parseGirgitURLContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_FONT:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_CONTENT_FONT_TABLE_RESOURCE"));
                    status = parseGirgitFontContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("parseGirgitFontContent : parseGirgitFontContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_COLOR:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_CONTENT_COLOR_RESOURCE"));
                    status = parseGirgitColorContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("parseGirgitColorContent : parseGirgitColorContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_STRING:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_CONTENT_STRINGS_RESOURCE"));
                    status = parseGirgitStringContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("parseGirgitStringContent : parseGirgitStringContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_IMAGE:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_CONTENT_IMAGE_RESOURCE"));
                    status = parseGirgitImageContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : parseGirgitImageContent :status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_SCREEN:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_CONTENT_SCREEN_RESOURCE"));
                    status = parseGirgitScreenContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : parseGirgitScreenContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_ANIMATIONSCHEME:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_CONTENT_ANIMATION_RESOURCE"));
                    status = parseGirgitAnimationContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : parseGirgitAnimationContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_ANIMATIONMAP:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_RESOURCE_CONTENT_ANIMATIONMAP"));
                    status = parseGirgitAnimationMapContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : parseGirgitAnimationMapContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_STYLE:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_RESOURCE_CONTENT_STYLE"));
                    status = parseGirgitStyleContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : parseGirgitStyleContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_GROUP:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_RESOURCE_CONTENT_GROUP"));
                    status = parseGirgitGroupContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : parseGirgitGroupContent : status = %u", status));
                    break;

                case GIRGIT_RESOURCE_CONTENT_CONTEXT:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_RESOURCE_CONTENT_CONTEXT"));
                    status = parseGirgitContextContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : parseGirgitContextContent : status = %u", status));
                    break;

			case GIRGIT_RESOURCE_CONTENT_FONT_DATA:
                    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : resource Type : GIRGIT_RESOURCE_CONTENT_FONT_DATA"));
                    status = parseGirgitFontDataContent(girgit_resource_content, size, resourceschema);
                    RP_DBG(("parseGirgitFontDataContent : parseGirgitFontDataContent : status = %u", status));
                    break;


                default:
                    status = RP_ERROR;
                    RP_ERROR_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : This resource type is not supported : %u", girgit_resource_header.type));
                    break;
            }
         }
         else
         {
            RP_ERROR_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : GIRGITRESOURCEPACK_parseGirgitHeader : return status != RP_OK"));
         }
    }
    else
    {
        status = RP_ERROR;
        RP_ERROR_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : girgit_resource_content = NULL"));
    }

    RP_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent : return status = %u", status));

    RP_EXIT_DBG(("GIRGITRESOURCEPACK_ParseGirgitResourceContent"));

    return status;
}


/* Method to parseGirgit the header information of the girgit content */
static RP_STATUS parseGirgitHeaderContent(_in_ UBYTE *girgit_header_content, _in_ ULONG size, _out_ GIRGIT_HEADER *girgit_header, _out_ ULONG *header_size)
{
     ULONG      offset = 0;

     RP_STATUS  status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitHeaderContent"));

     if(girgit_header_content != NULL && girgit_header != NULL)
     {
        RP_DBG(("parseGirgitHeaderContent : girgit_header_content_size[%d] offset[%d]",size,offset));

        girgit_header->type = *(girgit_header_content + offset);
        offset += sizeof(UBYTE);
        RP_DBG(("parseGirgitHeaderContent : girgit_content_type[%d] offset[%d]",girgit_header->type,offset));

        girgit_header->syntax_version = *(girgit_header_content + offset);
        offset += sizeof(UBYTE);
        RP_DBG(("parseGirgitHeaderContent : syntax_version[%d] offset[%d]",girgit_header->syntax_version,offset));

        ResourcePoolUtil_GetLongFromByteArray((girgit_header_content + offset), &(girgit_header->file_version));
        offset += sizeof(uint32_t);
        RP_DBG(("parseGirgitHeaderContent : file_version[%d] offset[%d]",girgit_header->file_version,offset));

        if(header_size != NULL && offset <= size)
        {
            *header_size = offset;
             status = RP_OK;
            RP_DBG(("parseGirgitHeaderContent : header_size[%d]",*header_size));
        }
        else
        {
            status = RP_ERROR;
            RP_ERROR_DBG(("parseGirgitHeaderContent : header_size = NULL or offset > size"));
        }
     }
     else
     {
        status = RP_ERROR;
        RP_ERROR_DBG(("parseGirgitHeaderContent : girgit_header_content = NULL or girgit_header = NULL"));
     }

    RP_DBG(("parseGirgitHeaderContent : return status = %u, Output : header_size = %d", status, *header_size));

    RP_EXIT_DBG(("parseGirgitHeaderContent()"));

     return status;
}


/* Method to parseGirgit the screen resource information of the girgit content */
static RP_STATUS parseGirgitScreenContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitScreenContent"));

     status = parseGirgitResourceContentWithOneIteration(girgit_resource_content, size, resourceschema);

     RP_DBG(("parseGirgitScreenContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitScreenContent"));

     return status;
}

/* Method to parseGirgit the screen resource information of the girgit content */
static RP_STATUS parseGirgitContextContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitContextContent"));

     status = parseGirgitResourceContentWithOneIteration(girgit_resource_content, size, resourceschema);

     RP_DBG(("parseGirgitContextContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitContextContent"));

     return status;
}

/* Method to parseGirgit the image resource information of the girgit content */
static RP_STATUS parseGirgitImageContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitImageContent"));
     /*HNP - Add Syntax Version 0 check here - add a macro for supported version which is defined in the same place where syntax version are defined*/
     status = parseGirgitResourceContentWithOneIteration(girgit_resource_content, size, resourceschema);

     RP_DBG(("parseGirgitImageContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitImageContent"));

     return status;
}

/* Method to parseGirgit the animation scheme resource information of the girgit content */
static RP_STATUS parseGirgitAnimationContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitAnimationContent"));

     status = parseGirgitResourceContentWithOneIteration(girgit_resource_content, size, resourceschema);

     RP_DBG(("parseGirgitAnimationContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitAnimationContent"));

     return status;
}

/* Method to parseGirgit the animation map resource information of the girgit content */
static RP_STATUS parseGirgitAnimationMapContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;
     ULONG          size_of_header = 0;
     GIRGIT_HEADER  girgit_resource_header = {0};

     RP_ENTRY_DBG(("parseGirgitAnimationMapContent"));

     /* getting size of header */
     parseGirgitHeaderContent(girgit_resource_content, size, &girgit_resource_header, &size_of_header);

     status = parseGirgitResourceContentWithNoIteration(girgit_resource_content+size_of_header,
              size - size_of_header, resourceschema);

     RP_DBG(("parseGirgitAnimationMapContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitAnimationMapContent"));

     return status;
}

/* Method to parseGirgit the style resource information of the girgit content */
static RP_STATUS parseGirgitStyleContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitStyleContent"));

     status = parseGirgitResourceContentWithOneIteration(girgit_resource_content, size, resourceschema);

     RP_DBG(("parseGirgitStyleContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitStyleContent"));

     return status;
}



/* Method to parseGirgit the font resource information of the girgit content */
static RP_STATUS parseGirgitFontContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
    RP_STATUS status = RP_ERROR;

    RP_ENTRY_DBG(("parseGirgitFontContent"));

    status = parseGirgitResourceContentWithTwoIterations(girgit_resource_content, size, resourceschema);

    RP_DBG(("parseGirgitFontContent : status = %u", status));

    RP_EXIT_DBG(("parseGirgitFontContent"));

    return status;
}

/* Method to parseGirgit the string resource information of the girgit content */
static RP_STATUS parseGirgitStringContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
    RP_STATUS status = RP_ERROR;

    RP_ENTRY_DBG(("parseGirgitStringContent"));

    status = parseGirgitResourceContentWithTwoIterations(girgit_resource_content, size, resourceschema);

    RP_DBG(("parseGirgitStringContent : status = %u", status));

    RP_EXIT_DBG(("parseGirgitStringContent"));

    return status;
}

/* Method to parseGirgit the URL resource information of the girgit content */
static RP_STATUS parseGirgitURLContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitURLContent"));

     status = parseGirgitResourceContentWithOneIteration(girgit_resource_content, size, resourceschema);

     RP_DBG(("parseGirgitURLContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitURLContent"));

     return status;
}

/* Method to parseGirgit the color resource information of the girgit content */
static RP_STATUS parseGirgitColorContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitColorContent"));

     status = parseGirgitColorResourceContent(girgit_resource_content, size, resourceschema);

     RP_DBG(("parseGirgitColorContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitColorContent"));

     return status;
}

/* Method to parseGirgit the group resource information of the girgit content */
static RP_STATUS parseGirgitGroupContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     RP_STATUS status = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitAnimationContent"));

     status = parseGirgitResourceContentWithOneIteration(girgit_resource_content, size, resourceschema);

     RP_DBG(("parseGirgitAnimationContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitAnimationContent"));

     return status;
}

/* Method to parseGirgit the group resource information of the girgit content */
static RP_STATUS parseGirgitFontDataContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
    RP_STATUS status = RP_ERROR;

    RP_ENTRY_DBG(("parseGirgitFontDataContent"));

    status = parseGirgitResourceContentWithOneIteration(girgit_resource_content, size, resourceschema);
    if(status == RP_OK)
    {
        status = GIRGITFONTDATA_RegisterFonts(resourceschema);
    }
    RP_DBG(("parseGirgitFontDataContent : status = %u", status));

    RP_EXIT_DBG(("parseGirgitFontDataContent"));

    return status;
}


/*Static Methods*/

/* Method to parseGirgit the color resource information of girgit content */
static RP_STATUS parseGirgitColorResourceContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     UBYTE      color_mode      = 0;

     ULONG      offset          = 0;

     ULONG      size_of_header = 0;

     GIRGIT_HEADER  girgit_resource_header = {0};

     RP_STATUS  status          = RP_ERROR;

     RP_ENTRY_DBG(("parseGirgitColorResourceContent"));

     if(girgit_resource_content != NULL )
     {
         /* getting size of header */
         parseGirgitHeaderContent(girgit_resource_content, size, &girgit_resource_header, &size_of_header);
         offset += size_of_header;

        color_mode = (*(girgit_resource_content + offset));

        resourceschema->extra_info = (void*)(ULONG)color_mode;

        offset += sizeof(UBYTE);

         status = parseGirgitResourceContentWithNoIteration(girgit_resource_content + offset, size - offset, resourceschema);
     }
     else
     {
        RP_DBG(("parseGirgitColorResourceContent : girgit_resource_content = NULL"));
     }

     RP_DBG(("parseGirgitColorResourceContent : status = %u", status));

     RP_EXIT_DBG(("parseGirgitColorResourceContent"));

     return status;
}

/* Method to parseGirgit the common resource information of girgit content with one iteration */
static RP_STATUS parseGirgitResourceContentWithOneIteration(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
    ULONG           offset              = 0;

      ULONG             resource_size       = 0;

      ULONG             resource_offset     = 0;

      ULONG             resource_id         = 0;

      ULONG             resource_count      = 0;

      USHORT            resource_loop       = 0;

    ULONG           size_of_header = 0;

    GIRGIT_HEADER   girgit_resource_header = {0};

      RP_STATUS         status              = RP_OK;

      RP_ENTRY_DBG(("parseGirgitResourceContentWithOneIteration"));

      if(girgit_resource_content != NULL )
      {
        /* getting size of header */
        parseGirgitHeaderContent(girgit_resource_content, size, &girgit_resource_header, &size_of_header);
        offset += size_of_header;

          ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + offset), &resource_count);
          offset += sizeof(uint32_t);

          for(resource_loop = 0; (resource_loop < resource_count) && (status == RP_OK); resource_loop++)
          {
            ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + offset), &resource_id);
            offset += sizeof(uint32_t);

            ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + offset), &resource_offset);
            offset += sizeof(uint32_t);

            ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + resource_offset), &resource_size);
            resource_offset += sizeof(uint32_t);

            if(resource_offset + resource_size <= size)
            {
                status |= RESOURCEPOOL_AddResourceToResourceSchema(resourceschema, resource_id, resource_size,
                                                        (girgit_resource_content + resource_offset), FALSE);
                resource_offset += (resource_size * sizeof(UBYTE));
            }
            else
            {
                status = GiM_FILE_SIZE_ERROR;
                RP_DBG(("parseGirgitResourceContentWithOneIteration : resource_offset + resource_size > size : status = %u", status));
            }
          }
      }
      else
      {
         RP_DBG(("parseGirgitResourceContentWithOneIteration : girgit_resource_content = NULL"));
      }
      RP_DBG(("parseGirgitResourceContentWithOneIteration : resource_count = %d, status = %u", resource_count, status));

      RP_EXIT_DBG(("parseGirgitResourceContentWithOneIteration"));

      return status;
}

/* Method to parseGirgit the common resource information of the girgit content with two iterations */
static RP_STATUS parseGirgitResourceContentWithTwoIterations(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
     ULONG      offset          = 0;

     ULONG      resource_offset = 0;

     ULONG      resource_count  = 0;

     USHORT     resource_loop   = 0;

     GiM_ISO639 system_language = {{0}};

     GiM_ISO639 lang_code       = {{0}};

     BOOLEAN    is_lang_same = FALSE;

     ULONG      size_of_header = 0;

     GIRGIT_HEADER  girgit_resource_header = {0};

     RP_STATUS  status          = RP_OK;

     RP_ENTRY_DBG(("parseGirgitResourceContentWithTwoIterations"));

     if(girgit_resource_content != NULL )
     {
        /* getting size of header */
        parseGirgitHeaderContent(girgit_resource_content, size, &girgit_resource_header, &size_of_header);
        offset += size_of_header;

        /*Query for box language type here*/
        GIRGITMANAGER_GetLanguage(&system_language);

        ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + offset), &resource_count);
        offset += sizeof(uint32_t);

        for(resource_loop = 0; (resource_loop < resource_count) && (status == RP_OK); resource_loop++)
        {
            memcpy(lang_code.lang, (girgit_resource_content + offset), ISO639_LANG_LEN);
            offset += ISO639_LANG_LEN;

            /* Reserved byte */
            offset += sizeof(UBYTE);

            ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + offset), &resource_offset);
            offset += sizeof(uint32_t);

            GiMUtil_CompareLanguage(system_language, lang_code, &is_lang_same);

            if(TRUE == is_lang_same)
            {
                RP_DBG(("parseGirgitResourceContentWithTwoIterations : status = %u", status));
                status = parseGirgitResourceWithMultipleResourceContent((girgit_resource_content + resource_offset),(size - offset), resourceschema);
                break;
            }
        }
     }
     else
     {
         RP_DBG(("parseGirgitResourceContentWithTwoIterations : girgit_resource_content = NULL"));
     }

     RP_DBG(("parseGirgitResourceContentWithTwoIterations : resource_count = %d : status = %u", resource_count, status));

     RP_EXIT_DBG(("parseGirgitResourceContentWithTwoIterations"));

     return status;
}

/* Method to parseGirgit the common string / font resource information of the girgit content */
static RP_STATUS parseGirgitResourceWithMultipleResourceContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
    ULONG       resource_offset = 0;
    ULONG       str_font_count  = 0;
    ULONG       str_font_loop   = 0;
    ULONG       resource_id     = 0;
    USHORT      resource_size   = 0;
    RP_STATUS   status          = RP_OK;

    RP_ENTRY_DBG(("parseGirgitResourceWithMultipleResourceContent"));

    if(girgit_resource_content != NULL )
    {
        ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + resource_offset), &str_font_count);
        resource_offset += sizeof(uint32_t);

        for(str_font_loop = 0; (str_font_loop < str_font_count) && (status == RP_OK); str_font_loop++)
        {

            ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + resource_offset), &resource_id);
            resource_offset += sizeof(uint32_t);

            ResourcePoolUtil_GetShortFromByteArray((girgit_resource_content + resource_offset), &resource_size);
            resource_offset += sizeof(USHORT);

            if(resource_offset + resource_size <= size)
            {
                status |= RESOURCEPOOL_AddResourceToResourceSchema(resourceschema, resource_id, resource_size,
                                                (girgit_resource_content + resource_offset), FALSE);
                resource_offset += (resource_size * sizeof(UBYTE));
            }
            else
            {
                status = GiM_FILE_SIZE_ERROR;
                RP_DBG(("parseGirgitResourceWithMultipleResourceContent : resource_offset + resource_size > size : status = %u", status));
            }
        }
    }
    else
    {
        RP_DBG(("parseGirgitResourceWithMultipleResourceContent : girgit_resource_content = NULL"));
    }

    RP_DBG(("parseGirgitResourceWithMultipleResourceContent :  status = %u", status));

    RP_EXIT_DBG(("parseGirgitResourceWithMultipleResourceContent"));
    return status;
}

/* Method to parseGirgit the common color / animation map resource information of the girgit content */
static RP_STATUS parseGirgitResourceContentWithNoIteration(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)

{
    ULONG       resource_offset = 0;
    ULONG       resource_count  = 0;
    ULONG       resource_loop   = 0;
    ULONG       resource_id     = 0;
    RP_STATUS   status          = RP_OK;

    RP_ENTRY_DBG(("parseGirgitResourceContentWithNoIteration"));

    if(girgit_resource_content != NULL )
    {
        ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + resource_offset), &resource_count);
        resource_offset += sizeof(uint32_t);

        for(resource_loop = 0; (resource_loop < resource_count) && (status == RP_OK); resource_loop++)
        {
            ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + resource_offset), &resource_id);
            resource_offset += sizeof(uint32_t);

            if(resource_offset + sizeof(uint32_t) <= size)
            {
                /*Here, R,G, B, X is the resource data for color & Scheme ID for Animation Map*/
                status |= RESOURCEPOOL_AddResourceToResourceSchema(resourceschema, resource_id, sizeof(uint32_t),
                                                        (girgit_resource_content + resource_offset), FALSE);
                resource_offset += sizeof(uint32_t);
            }
            else
            {
                 status = GiM_FILE_SIZE_ERROR;
                 RP_DBG(("parseGirgitResourceContentWithNoIteration : offset + sizeof(ULONG) > size : status = %u", status));
            }
        }
     }
     else
     {
        RP_DBG(("parseGirgitResourceContentWithNoIteration : girgit_resource_content = NULL"));
     }

     RP_DBG(("parseGirgitResourceContentWithNoIteration :  status = %u", status));

    RP_EXIT_DBG(("parseGirgitResourceContentWithNoIteration"));
     return status;
}

#ifdef DP_BACKWARD_COMPATIBILITY
static RP_STATUS parseGirgit_1_0_URLContent(_in_ UBYTE *girgit_resource_content, _in_ ULONG size, _in_ RESOURCE_SCHEMA* resourceschema)
{
    RP_STATUS status = RP_ERROR;
    USHORT serial_version = 0;
    ULONG offset = 8; /* Ser ver + file Ver */
    ULONG resource_size = 0;
    ULONG resource_count  = 0;
    ULONG resource_loop   = 0;
    ULONG resource_id     = 0;

    RP_ENTRY_DBG(("parseGirgit_1_0_URLContent"));

    if(girgit_resource_content != NULL)
    {
        if(*(girgit_resource_content + offset) == TRUE) /* link type is link file*/
        {
            offset += sizeof(UBYTE);

            ResourcePoolUtil_GetShortFromByteArray((girgit_resource_content + 2), &serial_version);

            if(serial_version >= 2)
            {
                ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + offset), &resource_count);
                offset += sizeof(uint32_t);
            }
            else
            {
                resource_count = *(girgit_resource_content + offset);
                offset += sizeof(UBYTE);
            }
			status = RP_OK;
            for(resource_loop = 0; (resource_loop < resource_count) && (status == RP_OK); resource_loop++)
            {
                if(serial_version >= 2)
                {
                    ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + offset), &resource_id);
                    offset += sizeof(uint32_t);
                }
                else
                {
                    resource_id = *(girgit_resource_content + offset);
                    offset += sizeof(UBYTE);
                }

                ResourcePoolUtil_GetLongFromByteArray((girgit_resource_content + offset), &resource_size);
                offset += sizeof(uint32_t);

                if(offset + resource_size <= size)
                {
                    status |= RESOURCEPOOL_AddResourceToResourceSchema(resourceschema, resource_id, resource_size,
                    (girgit_resource_content + offset), FALSE);
                    offset += (resource_size * sizeof(UBYTE));
                }
                else
                {
                    status = GiM_FILE_SIZE_ERROR;
                    RP_DBG(("parseGirgitResourceContentWithOneIteration : offset + resource_size > size : status = %u", status));
                }
            }
        }
        else
        {
            status = RP_OK;
        }
    }
    RP_DBG(("parseGirgit_1_0_URLContent : status = %u", status));

    RP_EXIT_DBG(("parseGirgit_1_0_URLContent"));

    return status;
}
#endif

