/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  VM native methods
*  File Name           :  catalogue.c
*  Author              :  Sushovan Sarkar
*  Originated          :
*
*  Description         :  vod over IP catalogue, native support
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   vinodm  $$Date:   Jul 18 2006 09:40:56  $
*
******************************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "natdata.h"

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "hditype.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apierror.h"
#include "apiprov.h"
#include "apioig.h"
#include "apiofs.h"
#include "appip.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Interactive headers */
#include "appmgr.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "stream.h"
#include "purchase.h"
#include "xtvsim.h"
#include "transportstream.h"
#include "storage.h"
#include "xtveim.h"
#ifndef FEATURE_STANDARD_JNI
/* VMEngine specific headers */
#include "vm_defs.h"
#include "mchai.h"
#endif
#include "com_nds.h"
#include "nat.h"
#include "nds_comm.h"
#include "vod.h"

/************************************************************************
*                   Local constants                                     *
************************************************************************/
#define MAX_EVENT_SYNOPSIS_SIZE     (255)
#define MAX_EVENT_ASSET_ID_SIZE     (80)

/* Content rating's (UBYTE) bit number which stores is_ppv_flag (whether it is ppv only or not) */
#define CONTENT_BIT_IS_PPV_FLAG     (0x80)

/* Least significant nibble of a number, this value is used to calculate genre and subGenre from integer value */
#define LEAST_SIGNIFICANT_NIBBLE    (0x0000000F)
#define BITS_IN_A_NIBBLE            (4)

/* WARNING: This value must be same as satic final defined in catalogue class */
#define NEW_CATALOGUE               (2)
#define ALL_SUB_GENRE               (-1)


#define DEFAULT_SERVICE_ID          (9999)
#define DEFAULT_TR_STREAM_ID        (0)
#define DEFAULT_ORIGINAL_NETWORK_ID (171)

/* A macro to determine if the given character is a DVB string prefix */
/* valid DVB prefixes are 0x01 - 0x1F, 0x9F is a NDS prefix to identify a */
/* hebrew string that has been reversed.                                  */
#define DVB_PREFIX(A) (UBYTE)( (((UBYTE)A>(UBYTE)0x1F) && ((UBYTE)A != (UBYTE)0x9F)) ?(UBYTE)0:(UBYTE)A)

#define ASSET_OPID_NAT_GET_ASSET_DATA  (1)
/************************************************************************
*           C structures equivalent to some java classes                *
************************************************************************/

/* Native definition of the layout of private fields within the Java com.nds.core.vod.Catalogue
   class that we need to access.  Any changes to the Java class will need to be
   reflected in this definition. */
typedef struct _JNI_CATALOGUE
{
    jobjectArray assetList;
    jobject     refLocation;
    jstring     titleStringMatch;
    jobject     nextCatalogue;
    jobject     prevCatalogue;
    jint        searchCriteria_maxEntries;
    jint        searchCriteria_srmId;
    jint        searchCriteria_direction;
    jint        searchCriteria_sort_type;
    jint        searchCriteria_bouquet;
    jint        searchCriteria_filterFlags;
    jint        searchCriteria_genre;
    jint        searchCriteria_subGenre;
    jint        numEntriesAvailable;
} JNI_CATALOGUE;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_CATALOGUE* JNI_CATALOGUE_REF;
#else
typedef jobject JNI_CATALOGUE_REF;
#endif


/************************************************************************
*                   Local Functions Declaration                         *
************************************************************************/
static void CopyEventInfoFromCStuctToJavaObj(NatEnv* env, APPMGR_IP_CATALOG_SORT_TYPE sort_type,
                                             jobject jAssetObj, const APPMGR_VOD_PROGRAM* vod_program);
static void ConvertJavaAssetToEventRef(NatEnv *env, VOD_EVENT_REF* location, const  jobject jAssetObj);
static void GetAssetID(NatEnv* env, jobject jAssetObj);
static void GetSynopsis(NatEnv* env, jobject jAssetObj);
static UBYTE* GetSortString(NatEnv *env, JNI_CATALOGUE_REF catalogue_obj, jint createReason);
static void FillTitleStringNSortStrIndex(NatEnv *env, UBYTE *in_data, USHORT in_len, jobject jAssetObj);
static void ParseUriToEventRef(APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO_DATA *data, UBYTE* uri);
static UBYTE* RemoveLanguageCode(UBYTE *title_match_string);
/************************************************************************
*                   Native Functions Implementation                     *
************************************************************************/

/******************************************************************************
Function    :   Java_com_nds_core_vod_Catalogue_natGetCatalogue

Description :   Get catalogue from Core.
                This function will access private variables of Catalogue class of java and
                gets the catalogue first by API call, then copies catalogue data into
                private AssetList array of Catalogue object of java.

Parameters  :
        VOID*   :   IN  :
        JOBJECT :   IN  :   this object reference

  Returns       :
    OK                                  :   On Success
    VOD_EXCEPTION_UNKNOWN               :   One of the parameters is invalid.
    VOD_EXCEPTION_FEATURE_NOT_SUPPORTED :   The requested feature is not supported
    VOD_EXCEPTION_UNKNOWN               :   Memory could not be allocated.
    VOD_EXCEPTION_NO_OIG_CONN           :   On Demand Server not set
    VOD_EXCEPTION_NO_OIG_CONN           :   On Demand server is not available
    VOD_EXCEPTION_UNKNOWN               :   TFTP related error
******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_vod_Catalogue_natGetCatalogue(NatEnv *env , jobject jthis, jint createReason)
{
    jint            retval              = VOD_EXCEPTION_UNKNOWN;
    STATUS          status              = FEATURE_NOT_SUPPORTED;

    VOD_EVENT_REF   location            = {0};
    UBYTE           max_events          = 0;
    UBYTE           filter_genre        = 0;
    UBYTE           title_match_len     = 0;
    UBYTE           *title_match_string = NULL;
    APPMGR_VOD_PROGRAM *vod_program     = NULL;
    APPMGR_VOD_PROGRAM *allocated_memory = NULL;
    BOOLEAN         filter_by_sub_genre = FALSE;
    jobjectArray pAsset = 0;
    UBYTE           out_obj_arr_size    = 0;

    JNI_CATALOGUE_REF cthis = NULLVAL;
    USHORT          i                   = 0;
    jobject tempRefLocation = 0;
    jobject asset_obj = 0;

    /* Get C pointer of Catalogue object */
    cthis = (JNI_CATALOGUE_REF)NAT_GET_OBJREF(env, jthis);

    if(cthis != NULLVAL)
    {
    /* If max entries required is zero (0), then we sh'ld return ERROR, otherwise get the catalogue */
    max_events = (UBYTE)NAT_GET_INT(env, cthis, searchCriteria_maxEntries);

    if(max_events > 0 )
    {
		tempRefLocation = NAT_GET_OBJECT(env, cthis, refLocation, "Lcom/nds/core/vod/Asset;");

        /* Create event reference from refAsset */
        ConvertJavaAssetToEventRef(env, &location, tempRefLocation);

        /* Get sort string */
        title_match_string = GetSortString(env, cthis, createReason);
		/*remove lang code   */
		title_match_string = RemoveLanguageCode(title_match_string);
        title_match_len = strlen((char*)title_match_string);


        /* Calculate filter_genre */
        /* For this I am taking last nibble of subGenre and
           adding it to last nibble from right of filter_genre;
           and taking last nibble of genre and
           adding it to filter_genre after shifting it to second last nibble from right */

	filter_genre = (UBYTE)((NAT_GET_INT(env, cthis, searchCriteria_subGenre)) & LEAST_SIGNIFICANT_NIBBLE);
	filter_genre |= (UBYTE)((NAT_GET_INT(env, cthis, searchCriteria_genre) & LEAST_SIGNIFICANT_NIBBLE) << BITS_IN_A_NIBBLE);
        /* Modify filter_by_sub_genre flag when subGenre != ALL_SUB_GENRE.
           Default value filter_by_sub_genre is FALSE (initialized) */
	 if((NAT_GET_INT(env, cthis, searchCriteria_subGenre)) != ALL_SUB_GENRE)
        {
            filter_by_sub_genre = TRUE;
        }

        /* CQ76898: If not new catalogue then increment maxEventRequired by 1, because child catalogue will have
           reference event also which is already present parent catalogue and we will not return that event.
           so, we will ask 1 extra to maintain catalogue size fixed */
        if (createReason != NEW_CATALOGUE)
        {
            max_events++;
        }

        /* Allocating memory for event data */
        vod_program = (APPMGR_VOD_PROGRAM *)APIMalloc(max_events * sizeof(APPMGR_VOD_PROGRAM));

        /* CQ78726: When creating child catalogue 'vod_program' pointer was getting updated and
           APIFree() was called with modified 'vod_program' pointer which is wrong.
           Now keeping backup to call APIFree() with correct value */
        /* Keep backup of memory pointer, because we will be changin value of vod_program variable */
        allocated_memory = vod_program;

        /* if memory allocated successfully */
        if (vod_program != NULL)
        {
            APPMGR_CB_IPPLAYER_GET_CATALOGUE_DATA data = {0};

            /* Here using "tempStringBuffer"(ANSI) instead of "title_string_match"(jchar) */
            /* Create argument list data */
            data.event_id = location.event_id;
            data.service_id = (USHORT)(NAT_GET_INT(env, cthis, searchCriteria_srmId)); /* CQ83244: As srmId maps to DVB-serviceId, Refer STA-17203(2J) */
            data.transport_stream_id = location.transport_stream_id;
            data.original_network_id = location.original_network_id;
            data.start_date_time = location.start_date_time;
            data.max_events = &max_events;
            data.direction = (BOOLEAN)(NAT_GET_INT(env, cthis, searchCriteria_direction));
            data.sort_type = (APPMGR_IP_CATALOG_SORT_TYPE)(NAT_GET_INT(env, cthis, searchCriteria_sort_type));
            data.ippv_flag = (BOOLEAN)(NAT_GET_INT(env, cthis, searchCriteria_filterFlags));
            data.filter_genre = filter_genre;
            data.filter_by_sub_genre = filter_by_sub_genre;
            data.bouquet_id = (USHORT)(NAT_GET_INT(env, cthis, searchCriteria_bouquet));
            data.title_match_string = title_match_string;
            data.title_match_len = title_match_len;
            data.vod_program = vod_program;

            status = APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_CATALOGUE, (void*)&data);

            /* If API is successfull */
            if (status == OK)
            {
                /* CQ76898: If not new catalogue then decrement maxEntriesAvailable by 1, because child catalogue will have
                   reference event also which is already present parent catalogue and we will not return that event.
                   And we will delete first elemnt of vod_program[] */
                if ((createReason != NEW_CATALOGUE) && (max_events > 0))
                {
                    max_events--;
                    vod_program++;
                }

                /* If atleast one event is available to return */
                if (max_events > 0)
                {
                    /* Setting number of events actualy got */
                    NAT_SET_INT(env, cthis, searchCriteria_maxEntries, (jint)max_events);

					/* Getting pointer of output object array */
					pAsset = NAT_GET_OBJECT(env, cthis, assetList, "[Lcom/nds/core/vod/Asset;");
                    /* Getting output object array size */
                    out_obj_arr_size = (UBYTE)NAT_GET_ARRAY_LEN(env, pAsset);


                    /* Copy all event data in output object array */
                    /* If assetList is NULL, then out_obj_arr_size has value 0, so for-loop will not run for single iteration even */
                    for (i = 0; (i < out_obj_arr_size) && (i < max_events); i++)
                    {
                        asset_obj = NAT_GET_OBJECTARRAY_ELEMENT(env, pAsset, i);
                        CopyEventInfoFromCStuctToJavaObj(env, (APPMGR_IP_CATALOG_SORT_TYPE)(NAT_GET_INT(env, cthis, searchCriteria_sort_type)),
                                                        asset_obj ,
                                                        &vod_program[i]);

                        /* Here we are not checking return values for error,
                        because if it returns error that means it hasn't updated
                        assetID & synopsis which are initialized by null.
                        We will do null checking in Java layer. */
                        GetAssetID(env, asset_obj );
                        GetSynopsis(env, asset_obj );
                    } /* End: for (...) */


                } /* End: if(max_events > 0) */
                else
                {
                    /* No event is available to return */
                    status = ERROR;
                }

            } /* End: if (status == OK) */

            /* CQ78726: When creating child catalogue 'vod_program' pointer was getting updated and
               APIFree() was called with modified 'vod_program' pointer which is wrong.
               Now calling APIFree() with 'allocated_memory' pointer which is return value of
               APIMalloc() and we didn't change that value after that */
            /* Free allocated memory */
            APIFree(allocated_memory);

        } /* End: if (vod_program != NULL) */
        else
        {
            /* If APIMalloc(...) fails */
            status = APPMGR_VOD_MEMORY_REQUEST_ERROR;
        }

    } /* End: if (cthis->maxEntriesRequired > 0) */
    else
    {
        /* If max entries required is zero */
        status = ILLEGAL_PARAMETER;
    }

    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    /* Convert status to retval */
    retval = convertStatusToJniErrorCode(status);

    return retval;
}

/*****************************************************************************
*
* Function Name	: Java_com_nds_core_vod_Catalogue_natSetCatalogueID().
* Description	: Method can be used to set the VOD catalouge ID information with CORE needed for SNMP Client.
*
* Parameters	: IN	: env - JAVA run time environment
*               : IN	: jCatalogueID - catalogue id
* Changes       :
* Returns       : status: ERROR / OK
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_vod_Catalogue_natSetCatalogueID(NatEnv *env, jclass thisClass, jint jCatalogueID)
{
	jint	ret_val = ERROR	;
	STATUS	status	= ERROR	;
	APPMGR_CB_SET_SNMP_INFO	data = {0};

	if (env != NULL)
	{
		data.diag_info_type = VOD_STB_CATALOGUE_ID ;
		data.info			= (TAG)(&jCatalogueID);

		status = APPMGRInvokeOperation(APPMGR_CB_SET_VOD_SNMP_INFO,(void*)&data);
	}
	if(status == OK)
	{
		ret_val = OK;
	}
	return ret_val;
}

/************************************************************************
*                   Local Functions Definitions                         *
************************************************************************/

/******************************************************************************
Function    :   RemoveLanguageCode

Description :   This function is used to remove language code for Bidi languages.
                Core needs Title String with out language code
Parameters  :
                UBYTE * :   IN  :Title match String.

Returns :       UBYTE *
******************************************************************************/
static UBYTE* RemoveLanguageCode(UBYTE *title_match_string)
{
    UBYTE* retval = NULL;

   switch(*title_match_string)
   {

         case DVB_ARABIC_PRE   :
         case DVB_HEBREW_PRE   :
         case NDS_REVERSED_HEBREW :
               retval = (title_match_string + 1);/*to remove lang code +1 is placed */
               break;

         default :
              retval = title_match_string;
              break;
   }
   return (retval);
}

/******************************************************************************
Function    :   GetAssetID

Description :   Get the Synopsis of VOD event from Core.
                This function will access private variables of Asset class of java and then
                gets the asset_id first by API call, then copies string data into
                private java String of Asset object of java.

Parameters  :
        VOID*       :   IN  :
        JNI_ASSET*  :   IN  :   this object reference

Returns :   VOID
******************************************************************************/
static void GetAssetID(NatEnv *env, jobject jAssetObj)
{
    STATUS          status;
    VOD_EVENT_REF   location;
    USHORT          assetid_len = 0;
    APPMGR_CB_IPPLAYER_GET_ASSETID_DATA data = {0};
    JNI_ASSET_REF native_asset_obj = NULLVAL;
    jstring asset_id = 0;

    /* Create event reference from refAsset */
    ConvertJavaAssetToEventRef(env, &location, jAssetObj);

    /* We will use tempStringBuffer as output buffer, putting its size as required size */
    assetid_len = MAX_STRING_BUFFER_SIZE;

    /* Create argument list data */
    data.event_id = location.event_id;
    data.service_id = location.service_id;
    data.transport_stream_id = location.transport_stream_id;
    data.original_network_id = location.original_network_id;
    data.assetID = tempStringBuffer;
    data.assetID_len = &assetid_len;

    /* Call API to get asset_id */
    status = APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_ASSETID, (void*)&data);

    if (status == OK)
    {
        /* If API is successful then create java string object with asset_id */
        /*ref_asset->assetID = create_string_constant((Globals *)env, (i32)assetid_len, (u8*)tempStringBuffer);*/
        asset_id = NAT_NEW_STRING(env, tempStringBuffer, assetid_len);

        native_asset_obj = (JNI_ASSET_REF)NAT_GET_OBJREF(env, jAssetObj);
        if(native_asset_obj != NULLVAL)
        {
            NAT_SET_OBJECT(env, native_asset_obj, assetID, "Ljava/lang/String;", asset_id);
        }
    }

    return;
}



/******************************************************************************
Function    :   GetSynopsis

Description :   Get Asset ID of VOD event from Core.
                This function will access private variables of Asset class of java and then
                gets the synopsis first by API call, then copies string data into
                private java String of Asset object of java.

Parameters  :
        VOID*       :   IN  :
        JNI_ASSET*  :   IN  :   this object reference

Returns :   VOID
******************************************************************************/
static void GetSynopsis(NatEnv *env, jobject jAssetObj)
{
    STATUS          status;
    VOD_EVENT_REF   location;
    USHORT          synopsis_len    = 0;
    APPMGR_CB_IPPLAYER_GET_SYNOPSIS_DATA data = {0};
    JNI_ASSET_REF native_asset_obj = NULLVAL;
    jstring synopsis_string  =0;

    /* Create event reference from refAsset */
    ConvertJavaAssetToEventRef(env, &location, jAssetObj);

    /* We will use tempStringBuffer as output buffer, putting its size as required size */
    synopsis_len = MAX_STRING_BUFFER_SIZE;

    /* Create argument list data */
    data.event_id = location.event_id;
    data.service_id = location.service_id;
    data.transport_stream_id = location.transport_stream_id;
    data.original_network_id = location.original_network_id;
    data.synopsis = tempStringBuffer;
    data.synopsis_len = &synopsis_len;

    /* Call API to get synopsis */
    status = APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_SYNOPSIS, (void*)&data);

    if (status == OK)
    {
        /* If API is successful then create java string object with synopsis */
        synopsis_string = allocateJavaStringFromDVBString(env, (u8 *)tempStringBuffer);

        native_asset_obj = (JNI_ASSET_REF)NAT_GET_OBJREF(env, jAssetObj);
        if(native_asset_obj != NULL)
        {
            NAT_SET_OBJECT(env, native_asset_obj, synopsis, "Ljava/lang/String;", synopsis_string);
        }
    }

    return;
}


/******************************************************************************
Function    :   CopyEventInfoFromCStuctToJavaObj

Description :   Copy one VOD event's all information from C structure
                to a Java Asset class's private data.

Parameters  :
        VOID*       :   IN  :
        JNI_ASSET*  :   IN  :   this object reference
        APPMGR_VOD_PROGRAM*:   OUT :

Returns :   VOID
******************************************************************************/
static void CopyEventInfoFromCStuctToJavaObj(NatEnv* env, APPMGR_IP_CATALOG_SORT_TYPE sort_type,
                                             jobject jAssetObj, const APPMGR_VOD_PROGRAM* vod_program)
{
    JNI_ASSET_REF native_asset_obj = NULLVAL;
    native_asset_obj = (JNI_ASSET_REF)NAT_GET_OBJREF(env, jAssetObj);
    if(native_asset_obj != NULLVAL)
    {
        NAT_SET_OBJECT(env, native_asset_obj, uri, "Ljava/lang/String;", 0);
        NAT_SET_OBJECT(env, native_asset_obj, urlString, "Ljava/lang/String;", 0);
        NAT_SET_INT(env, native_asset_obj, episodeNumber, 0);
        NAT_SET_INT(env, native_asset_obj, urlType, 0);

        NAT_SET_INT(env, native_asset_obj, duration, (jint)(vod_program->event_duration));
        NAT_SET_INT(env, native_asset_obj, genre, (jint)((jint)vod_program->event_genre >> BITS_IN_A_NIBBLE)); /* Higher nibble */
        NAT_SET_INT(env, native_asset_obj, subGenre, (jint)((jint)vod_program->event_genre & LEAST_SIGNIFICANT_NIBBLE));
        NAT_SET_INT(env, native_asset_obj, userNibbles, (jint)(vod_program->event_content));
        NAT_SET_INT(env, native_asset_obj, parentalRating, (jint)(vod_program->event_rating));
        NAT_SET_INT(env, native_asset_obj, eventID, (jint)(vod_program->event_id));
        NAT_SET_INT(env, native_asset_obj, serviceID, (jint)(vod_program->service_id));
        NAT_SET_INT(env, native_asset_obj, transportStreamID, (jint)(vod_program->transport_stream_id));
        NAT_SET_INT(env, native_asset_obj, originalNetworkID, (jint)(vod_program->original_network_id));
        NAT_SET_INT(env, native_asset_obj, ndsTime, (jint)(vod_program->start_date_time.mutc));
        NAT_SET_INT(env, native_asset_obj, ndsDate, (jint)(vod_program->start_date_time.mjd));
        NAT_SET_BOOLEAN(env, native_asset_obj, ppv, (jboolean)((vod_program->event_content & CONTENT_BIT_IS_PPV_FLAG)? NAT_TRUE: NAT_FALSE));

        /* Create string object for title after removing emphasis code
           and calculate sort_string start/end indexes to fill in java Asset object */
        FillTitleStringNSortStrIndex(env, (UBYTE*)vod_program->event_name, (USHORT)strlen((char*)(vod_program->event_name)), jAssetObj);
   }
}

/******************************************************************************
Function    :   GetSortString

Description :   Extract sort_string, surrounded by emphasis codes, from title string.

Parameters  :
    JNI_CATALOGUE    :   IN  :   catalogue object

Returns :
    UBYTE*  :   sort string
******************************************************************************/
static UBYTE* GetSortString(NatEnv *env, JNI_CATALOGUE_REF catalogue_obj, jint createReason)
{
    UBYTE     *sort_string = NULL;
    JNI_ASSET *ref_asset   = NULL;
    USHORT     sort_string_len = 0;
    USHORT     title_len   = 0;
    u16        dvbCharset  = 0;
    jchar     *jtitle      = NULL;
    i16        ret         = -1;
    jstring local_title = 0;
    jint sortStringStartIndex = 0;
    jint sortStringEndIndex = 0;
    jstring titleStringMatch = 0;

    /* Converting reference asset object to native format */
    ref_asset = (JNI_ASSET_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, catalogue_obj, refLocation, "Lcom/nds/core/vod/Asset;"));

    /* Sort string is available only in SORT_A_Z mode and if it is child catalogue */
        if ((NAT_GET_INT(env, catalogue_obj, searchCriteria_sort_type)== APPMGR_SORT_A_Z) && (createReason != NEW_CATALOGUE))
    {
            local_title = NAT_GET_OBJECT(env, ref_asset, title, "Ljava/lang/String;");
        /* Check whether jtitle_match_string is NULL or empty */
            if ( !NAT_IS_JSTRING_NULL_OR_EMPTY( env, local_title))
        {
            /* Here we will use ref_asset title as source of sort_string */
            /* Get title_length, jchar data & dvbCharset of the ref_asset title */
                title_len = (USHORT)NAT_GET_STRING_LEN(env, local_title);
                jtitle = NAT_GET_STRING_CHARS(env, local_title);
                if(jtitle != NULL)
                {
            dvbCharset = determineDVBCharset((u16 *)jtitle, title_len);
            if (dvbCharset == CHARSET_INVALID)
                dvbCharset = ENGAPIXTVEIMGetDefaultVODAssetEncodingType();

                    sortStringStartIndex = NAT_GET_INT(env, ref_asset, sortStringStartIndex);
                    sortStringEndIndex = NAT_GET_INT(env, ref_asset, sortStringEndIndex);
        	     /* Add null character after sort_string */
                    if (sortStringEndIndex < title_len)
                    {
                        jtitle[sortStringEndIndex] = 0;
                    }

            /* Calculate sort_string_length */
                    sort_string_len = (USHORT)(sortStringEndIndex - sortStringStartIndex);

            /* Get DVB string */
            ret = convertJavaUnicodeToDVB(sort_string_len, dvbCharset,
                                                  &jtitle[sortStringStartIndex],
                                          (u8 *)tempStringBuffer,
                                          MAX_STRING_BUFFER_SIZE);

            /* Get the pointer of sort_string */
            sort_string = (UBYTE*)tempStringBuffer;

            if (ret != OK)
            {
                /* If string is ansi then sbove function will fail, so collapse the java string */
                        CollapseJavaStringToANSI(env, local_title);

                /* Add null character after sort_string */
                        tempStringBuffer[sortStringEndIndex] = 0;

                /* Get the pointer of sort_string */
                        sort_string = (UBYTE *)(&tempStringBuffer[sortStringStartIndex]);
            }
                    NAT_RELEASE_STRING_CHARS(env, local_title, jtitle);
            }
        }
        else
        {
            /* If string_match is empty */
            tempStringBuffer[0] = 0;
            sort_string = (UBYTE*)tempStringBuffer;
        }
    } /* END: if ((catalogue_obj->sort_type == APPMGR_SORT_A_Z) && (createReason != NEW_CATALOGUE)) */
    else
    {
    	titleStringMatch = NAT_GET_OBJECT(env, catalogue_obj, titleStringMatch, "Ljava/lang/String;");
        /* Check whether jtitle_match_string is NULL or empty */
            if ( !NAT_IS_JSTRING_NULL_OR_EMPTY( env, titleStringMatch))
        {
            /* Otherwise sort_string is full event_title.
               This situation comes when creating new catalogue or sort_type = bouquet_order,
               In these case we should use title_search_string received from iApp
               (accessible through catalogue object) or whole title_string respectivly */
                title_len = (USHORT)NAT_GET_STRING_LEN(env, titleStringMatch);
                jtitle = NAT_GET_STRING_CHARS(env, titleStringMatch);
                if(jtitle != NULL)
                {
            dvbCharset = determineDVBCharset((u16 *)jtitle, title_len);
            if (dvbCharset == CHARSET_INVALID)
                dvbCharset = ENGAPIXTVEIMGetDefaultVODAssetEncodingType();

            /* Get DVB string */
            ret = convertJavaUnicodeToDVB(title_len, dvbCharset,
                                          jtitle, (u8 *)tempStringBuffer, MAX_STRING_BUFFER_SIZE);

            if (ret != OK)
            {
                /* If string is ansi then sbove function will fail, so collapse the java string */
                        CollapseJavaStringToANSI(env, titleStringMatch);
            }

            /* Get the pointer of sort_string */
            sort_string = (UBYTE*)tempStringBuffer;
                    NAT_RELEASE_STRING_CHARS(env, local_title, jtitle);
        }
            }
        else
        {
            /* If string_match is empty */
            tempStringBuffer[0] = 0;
            sort_string = (UBYTE*)tempStringBuffer;
        }
    } /* END: else of if ((catalogue_obj->sort_type == SORT_A_Z) && (createReason != NEW_CATALOGUE)) */
    return sort_string;
}

/******************************************************************************
Function    :   FillTitleStringNSortStrIndex

Description :   Removes emphasis code from title string
                and create java string to put in java Asset object
                and calculates sort_string start/end index

Parameters  :
    UBYTE*  :   IN  :   input data string
    UBYTE*  :   OUT :   output data string after removing emphasis code
    JNI_ASSET*: IN/OUT : java asset object

Returns :
    VOID  :
******************************************************************************/
static void FillTitleStringNSortStrIndex(NatEnv *env, UBYTE *in_data, USHORT in_len, jobject jAssetObj)
{
    USHORT in_index = 0;
    USHORT out_index = 0;
    UBYTE  dvb_pre = 0;
    jstring title_string  =0;
    JNI_ASSET_REF native_asset_obj = NULLVAL;
    native_asset_obj = (JNI_ASSET_REF)NAT_GET_OBJREF(env, jAssetObj);
    if(native_asset_obj != NULLVAL)
    {
        dvb_pre = DVB_PREFIX(in_data[0]);
        for (; (in_index < in_len) && (out_index < MAX_STRING_BUFFER_SIZE); in_index++)
        {
            /* Find DVB_EMPHASIS_ON_SB in the title string */
            if (in_data[in_index] == DVB_EMPHASIS_ON_SB)
            {
                if (dvb_pre == DVB_UNICODE_PRE)
                {
                    /* If it is unicode then we need to check for DVB_EMPHASIS_ON_DB (2 bytes),
                       intead of DVB_EMPHASIS_ON_SB. And DVB_EMPHASIS_ON_DB = 0xE000|DVB_EMPHASIS_ON_SB.
                       For making code simpler we are checking for DVB_EMPHASIS_ON_SB always,
                       and if we find it then remove previous byte (0xE0) also from output data */
                    out_index--;
                }

                /* If found, then sort_string starts from current index of out_index */
                NAT_SET_INT(env, native_asset_obj, sortStringStartIndex, out_index);

                /* non-ANSI string */
                if (dvb_pre != 0)
                {
                    /* First byte is used for DVB prefix which is not available in java string */
                    NAT_SET_INT(env, native_asset_obj, sortStringStartIndex, out_index-1);

                }
            }
            else if (in_data[in_index] == DVB_EMPHASIS_OFF_SB)
            {
                if (dvb_pre == DVB_UNICODE_PRE)
                {
                    /* If it is unicode then we need to check for DVB_EMPHASIS_OFF_DB (2 bytes),
                       intead of DVB_EMPHASIS_OFF_SB. And DVB_EMPHASIS_OFF_DB = 0xE000|DVB_EMPHASIS_OFF_SB.
                       For making code simpler we are checking for DVB_EMPHASIS_OFF_SB always,
                       and if we find it then remove previous byte (0xE0) also from output data */
                    out_index--;
                }

                /* If DVB_EMPHASIS_OFF_SB found, then sort_string ends at current index of out_index */
                NAT_SET_INT(env, native_asset_obj, sortStringEndIndex, out_index);

                /* non-ANSI string */
                if (dvb_pre != 0)
                {
                    /* First byte is used for DVB prefix which is not available in java string */
                    NAT_SET_INT(env, native_asset_obj, sortStringEndIndex, out_index-1);
                }
            }
            else
            {
                /* For any other character simply copy to title string */
                tempStringBuffer[out_index++] = in_data[in_index];
            }
        }


        /* Put null character at the end */
        if (out_index < MAX_STRING_BUFFER_SIZE)
        {
            tempStringBuffer[out_index++] = 0;
        }
        if ((dvb_pre == DVB_UNICODE_PRE) && (out_index < MAX_STRING_BUFFER_SIZE))
        {
            tempStringBuffer[out_index] = 0;
        }

        /* Create string object for title */
        /*java_asset->title = create_string_constant((Globals *)env, out_index, (u8*)tempStringBuffer);*/
        title_string = allocateJavaStringFromDVBString(env, (u8 *)tempStringBuffer);

        native_asset_obj = (JNI_ASSET_REF)NAT_GET_OBJREF(env, jAssetObj);
        if(native_asset_obj != NULL)
        {
            NAT_SET_OBJECT(env, native_asset_obj, title, "Ljava/lang/String;", title_string);
        }
    }

    return;
}


/******************************************************************************
Function    :   ConvertJavaAssetToEventRef

Description :   Converts java asset object to native vod reference structure variable.
                This function is to use in this file only. So, we assume location (VOD_EVENT_REF)
                parameter should not be NULL.

Parameters  :
        APPMGR_VOD_EVENT_REF*  :   OUT :   native vod reference
        JNI_ASSET*      :   IN  :   this object reference

  Returns       : VOID
******************************************************************************/
static void ConvertJavaAssetToEventRef(NatEnv *env, VOD_EVENT_REF* location, const jobject jAssetObj)
{
    JNI_ASSET_REF native_asset_obj = NULLVAL;
    native_asset_obj = (JNI_ASSET_REF)NAT_GET_OBJREF(env, jAssetObj);
    if(native_asset_obj != NULLVAL)
    {
        location->start_date_time.mjd  = (USHORT)NAT_GET_INT(env, native_asset_obj, ndsDate);
        location->start_date_time.mutc = (ULONG)NAT_GET_INT(env, native_asset_obj, ndsTime);
        location->event_id             = (USHORT)NAT_GET_INT(env, native_asset_obj, eventID);
        location->original_network_id  = (USHORT)NAT_GET_INT(env, native_asset_obj, originalNetworkID);
        location->service_id           = (USHORT)NAT_GET_INT(env, native_asset_obj, serviceID);
        location->transport_stream_id  = (USHORT)NAT_GET_INT(env, native_asset_obj, transportStreamID);
    }
    else
    {
#ifdef WIN32
        memset(location, 0, sizeof(VOD_EVENT_REF));
#else
        location->event_id = 0;
        location->service_id = DEFAULT_SERVICE_ID;
        location->transport_stream_id = DEFAULT_TR_STREAM_ID;
        location->original_network_id = DEFAULT_ORIGINAL_NETWORK_ID;
        APIGetUtcNdsCurrentTime(&(location->start_date_time));
        location->start_date_time.mjd += 365; /* Start date one year later */
        location->start_date_time.mutc = 0;
#endif /* WIN32 */
    }

    return;
}


/******************************************************************************
Function    :   convertStatusToJniErrorCode

Description :   Converts status returned by various APIs to Java error code.

Parameters  :
    STATUS  :   IN :   native vod reference

Returns :
    Jint    :   Java error code
******************************************************************************/
jint convertStatusToJniErrorCode(STATUS status)
{
    jint retval;

    switch (status)
    {
    case OK:
        retval = OK;
        break;

    case FEATURE_NOT_SUPPORTED:
        retval = VOD_EXCEPTION_FEATURE_NOT_SUPPORTED;
        break;

    case APPMGR_VOD_IP_NOT_SUPPORTED:
        retval = VOD_EXCEPTION_NO_ETHERNET_CONN;
        break;

    case APPMGR_VOD_IP_CONNECTIVITY_LOST:
        retval = VOD_EXCEPTION_NO_IP_NETWORK_CONN;
        break;

    case APPMGR_VOD_IP_CARRIER_NOT_PRESENT:
        retval = VOD_EXCEPTION_IP_CARRIER_NOT_PRESENT;
        break;

    case APPMGR_VOD_ON_DEMAND_SERVER_NOT_SET:
    case APPMGR_VOD_ON_DEMAND_SERVERS_NOT_AVAILABLE:
        retval = VOD_EXCEPTION_NO_OIG_CONN;
        break;

    case ILLEGAL_PARAMETER:
    case APPMGR_VOD_DEMAND_SI_ERROR:
    case APPMGR_VOD_INVALID_FILENAME:
    case APPMGR_VOD_RETURN_BUFFER_NOT_VALID:
    case APPMGR_VOD_MEMORY_REQUEST_ERROR:
    case APPMGR_VOD_TFTP_REQUEST_ERROR:
    case APPMGR_VOD_TFTP_BAD_REQUEST:
    case ERROR:
    default:
        retval = VOD_EXCEPTION_UNKNOWN;
        break;
    }
    return retval;
}


/******************************************************************************
Function    :   natGetAssetData

Description :   Generic Native Function for Asset Class

Parameters  :
             String uri    :  URI format is "oig:/<originalNetworkID>/<transportStreamID>/<serviceID>/<eventID>
             int  opId     :  Operation Id, it is  1 for CR165
             jobjectArray  :  argList  Generic parameter for all argument

Returns     : jint status

******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_vod_Asset_nativeMethod(NatEnv *env , jobject jthis, jint opId, jobjectArray argList)
{

    STATUS  status = FEATURE_NOT_SUPPORTED;               /* status variable */

    switch(opId)
    {
    case ASSET_OPID_NAT_GET_ASSET_DATA:
        {
            /* pass URI to core function and get asset information*/

            APPMGR_VOD_PROGRAM vod_program;
            APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO_DATA data = {0};
            UBYTE argListSize = 0;

            argListSize = (UBYTE)NAT_GET_ARRAY_LEN(env, argList);
            if (argListSize == 1)
            {
                if(argList != 0)
                {
			      /* convert jstring into ANSI string*/
    		     CollapseJavaStringToANSI(env, (jstring)NAT_GET_OBJECTARRAY_ELEMENT(env, argList, 0));

                /* parsing uri to get event reference */
                ParseUriToEventRef(&data, (UBYTE*)tempStringBuffer);

                /* assign the address of APPMGR_VOD_PROGRAM structure to
                APPMGR_CB_IPPLAYER_GET_EXTENDED_EVET_INFO_DATA reference variable */

                data.vod_program = &vod_program;

                /* Call APIIPGetExtendedEventInformation(GENERIC_EVENT_REF content, VOD_PROGRAM * extended_event_info)
                to get event data */
                status = APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO, (void*)&data);

                /* It will give the address of java object */


                    /* It will copy the native asset  content into java object */
                    CopyEventInfoFromCStuctToJavaObj(env, APPMGR_SORT_A_Z, jthis, &vod_program);
                    GetAssetID(env, jthis);
                    GetSynopsis(env, jthis);
                }
            }
        }
        break;

    default :
         break;
    }

    /* convert STUTUS variable into jint & return to java */
    return convertStatusToJniErrorCode(status);
}

/******************************************************************************
Function    :   ParseUriToEventRef

Description :   Parse the given uri to get event reference of the same event

Parameters  :
    UBYTE*              :   IN  :   uri .... Caller will never pass NULL, as it is for local use.
    GENERIC_EVENT_REF*  :   OUT :   Event reference .... Caller will never pass NULL, as it is for local use.

Returns : VOID
******************************************************************************/
static void ParseUriToEventRef(APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO_DATA *data, UBYTE* uri)
{
    char    *temp_uri = (char*)uri;
    char    *temp;
    int     i;

    /* Expected uri format is "oig:/<originalNetworkID>/<transportStreamID>/<serviceID>/<eventID>" */

    /* Try to point to originalNetworkID by searching first slash character */
    temp = strchr(temp_uri, '/');
    temp_uri = temp + sizeof(char);

    /* Parse first three(3) IDs and create GENERIC_EVENT_REF for getting FECM data */
    for (i = 0; (i < 3) && temp; i++)
    {
		 temp = strchr(temp_uri, '/');
        *temp = '\0';
        switch(i)
        {
            case 0:
                data->original_network_id = atoi(temp_uri);
                break;
            case 1:
                data->transport_stream_id = atoi(temp_uri);
                break;
            case 2:
                data->service_id = atoi(temp_uri);
                break;
            default:
                break;
        }
        temp_uri = temp + sizeof(char);

    }

    /* If for loop ran for all three iteration successfully */
    if (temp != NULL)
    {
        /* Now temp_uri is pointing to eventID portion of the uri string */
        /* For last id(event id) we will not get any slash character */
        data->event_id = atoi(temp_uri);
    }
}

/* End of file */


