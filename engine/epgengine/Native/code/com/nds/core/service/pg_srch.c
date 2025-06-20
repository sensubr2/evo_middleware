
/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  VM native methods
*  File Name           :  pg_srch.c
*  Author              :  Vinod Kumar Mishra
*  Originated          :
*
*  Description         :  vod over IP programGroupSearch, native support
*                      :
*
******************************************************************************/

#include <string.h>
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "type.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "api_cmm.h"
#include "apigui.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apisvm.h"
#include "apisienq.h"
#include "nat.h"
#include "apicagen.h"
#include "appmgr.h"
#include "hditype.h"
#include "group.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_PROGGRP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/************************************************************************
*                   Local constants                                     *
************************************************************************/


#define OP_ID_NAT_GET_PROGRAM_GROUP_LIST (1)

/* Least significant nibble of a number, this value is used to calculate genre and subGenre from integer value */
#define LEAST_SIGNIFICANT_NIBBLE    (0x0000000F)
#define BITS_IN_A_NIBBLE            (4)

/* WARNING: This value must be same as satic final defined in catalogue class */

#define ALL_SUB_GENRE               (-1)

/*
 * A macro  to  determine  if the given  character is a DVB string prefix
 * valid DVB prefixes are 0x01 - 0x1F, 0x9F is a NDS prefix to identify a
 * hebrew string that has been reversed.
 */
#define DVB_PREFIX(A) (UBYTE)( (((UBYTE)A>(UBYTE)0x1F) && ((UBYTE)A != (UBYTE)0x9F)) ?(UBYTE)0:(UBYTE)A)

/************************************************************************
*                  End Of Local constants                               *
************************************************************************/

/* Native definition of the layout of private fields within the Java com.nds.core.service.ProgramGroupSearch
   class that we need to access.  Any changes to the Java class will need to be
   reflected in this definition. */
#ifndef FEATURE_STANDARD_JNI
typedef struct _JNI_PROGRAM_GROUP_SEARCH
{
       jobjectArray programGroupList;
       jobjectArray returnProgramGroupList;
       jobject      refProgramGroup;

       jstring      searchString  ;
       jint         bouquetId;
       jint         sortType;

       jint         maxNoOfProgramGroupEntries;
       jint         programGroupId;

       jint         numberOfAvailableProgramGroups  ;
       jint         genre;
       jint         subGenre;

       jint         programGroupType;
       jint         contentFilter;
       jint         direction;
       jint         newSearch;

       jint         includeCurrent;
       jint         gotNull;

}JNI_PROGRAM_GROUP_SEARCH;
typedef JNI_PROGRAM_GROUP_SEARCH* JNI_PROGRAM_GROUP_SEARCH_REF;
#else
typedef jobject JNI_PROGRAM_GROUP_SEARCH_REF;
#endif


/************************************************************************
*                   Local Functions Declaration                         *
************************************************************************/

static UBYTE* GetSortString(NatEnv *env, JNI_PROGRAM_GROUP_SEARCH_REF programGroupSearch_obj);
static void   CopyProgramGroupInfoFromCStuctToJavaObj(NatEnv *env,
                                                    APPMGR_IP_CATALOG_SORT_TYPE sort_type,
                                                    JNI_PROGRAM_GROUP *java_program_group,
                                                    const APPMGR_PROGRAM_GROUP_RESPONSE *program_group_info);

static void   FillProgramGroupNameNSortStrIndex(NatEnv *env, UBYTE *in_data, USHORT in_len, JNI_PROGRAM_GROUP *program_group);

/************************************************************************
*                   Native Functions Implementation                     *
************************************************************************/

/******************************************************************************
 *
 * Function    :   Java_com_nds_core_service_ProgramGroupSearch_nativeMethod
 *
 * Description :   Get program group from Core.
 *                 - This function will access private variables of ProgramGroupSearch
 *                   class of java and gets the program Group list first  by API call,
 *                   then  copies program Group  data into private program Group array
 *                   of ProgramGroupSearch object of java.
 *
 * Parameters  :
 *         VOID*         :   IN  :   Java environment.
 *         JOBJECT       :   IN  :   This object reference
 *         JINT          :   IN  :   Operation Id of this native method
 *         JOBJECTARRAY  :   IN  :   Argument list
 *
 * Returns     :   OK - Success
 *
 ******************************************************************************/

NATEXPORT jint NATCALL Java_com_nds_core_service_ProgramGroupSearch_nativeMethod(NatEnv *env, jobject jthis, jint opId, jobjectArray argList)
{
    jint retVal = 0;
    STATUS status = FEATURE_NOT_SUPPORTED;

    EPGE_ENTRY_DBG(("service_ProgramGroupSearch_nativeMethod "));

    EPGE_DBG(("service_ProgramGroupSearch_nativeMethod -> opId = %d", opId ));

    switch(opId)
    {
        case OP_ID_NAT_GET_PROGRAM_GROUP_LIST:
        {
            UBYTE          title_match_len       = 0;
            UBYTE         *title_match_string    = NULL;

            UBYTE           max_events           = 0;
            UBYTE           filter_genre         = 0;
            BOOLEAN         filter_by_sub_genre  = FALSE;
            jint sub_genre = 0;

            JNI_PROGRAM_GROUP_SEARCH_REF cthis = NULLVAL;
			JNI_PROGRAM_GROUP jni_temp_program_group = {0};
            JNI_PROGRAM_GROUP_REF temp_program_group         = NULLVAL;
            JNI_PROGRAM_GROUP_REF ref_prog_gp                = NULLVAL;

            USHORT             i                                              = 0;
            UBYTE              out_obj_arr_size                               = 0;
            jobjectArray program_group_search = 0;
            APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST_DATA program_group_list = {{0},0,0};


            cthis = (JNI_PROGRAM_GROUP_SEARCH_REF)NAT_GET_OBJREF(env, jthis);

            if((NAT_GET_INT(env, cthis, maxNoOfProgramGroupEntries)) > 0)
            {
                title_match_string = GetSortString(env, cthis);

                /*remove lang code   */
                title_match_string = RemoveLanguageCode(title_match_string);
                title_match_len = (UBYTE)strlen((char*)title_match_string);

                /* Get max_events required */
                max_events = (UBYTE)NAT_GET_INT(env, cthis, maxNoOfProgramGroupEntries); // TODO: typecastin frm jint to UBYTE!!!

                /*
                 * Calculate filter_genre
                 * Take last nibble of subGenre and add it to last nibble of filter_genre;
                 * and taking last nibble of genre and add it to filter_genre after shifting
                 * it to second last nibble.
                 */
                sub_genre = NAT_GET_INT(env, cthis, subGenre);
                filter_genre = (UBYTE)(sub_genre & LEAST_SIGNIFICANT_NIBBLE);  // TODO: typecastin frm jint to UBYTE!!!
                filter_genre |= (UBYTE)(((NAT_GET_INT(env, cthis, genre)) & LEAST_SIGNIFICANT_NIBBLE) << BITS_IN_A_NIBBLE);  // TODO: typecastin frm jint to UBYTE!!!

                /*
                 * Modify filter_by_sub_genre flag when search should include all subGenre
                 * Default value filter_by_sub_genre is FALSE (initialized)
                 */
                if (sub_genre != ALL_SUB_GENRE)
                {
                    filter_by_sub_genre = TRUE;
                }


                program_group_list.program_group_response  = NULL;
                program_group_list.program_group_response  = (APPMGR_PROGRAM_GROUP_RESPONSE*) APIMalloc(max_events * sizeof(APPMGR_PROGRAM_GROUP_RESPONSE));
                program_group_list.max_entries             = max_events;


                if(program_group_list.program_group_response != NULL)
                {
#ifdef _WIN32
                    first_group_search  = ((NAT_GET_INT(env, cthis, newSearch))== 1 ? TRUE : FALSE);
		     all_group_data_sent = ((NAT_GET_INT(env, cthis, gotNull)) == 1 ? TRUE : FALSE);
#endif

                    program_group_list.program_group_request.direction                   = (APPMGR_SEARCH_DIRECTION)(NAT_GET_INT(env, cthis, direction));
                    program_group_list.program_group_request.filter_genre                = filter_genre;
                    program_group_list.program_group_request.filter_by_sub_genre         = filter_by_sub_genre;
                    program_group_list.program_group_request.sort_string                 = title_match_string;
                    program_group_list.program_group_request.sort_string_length          = title_match_len;

                    program_group_list.program_group_request.group_type                  = (APPMGR_PROGRAM_GROUP_TYPE)(NAT_GET_INT(env, cthis, programGroupType));
                    program_group_list.program_group_request.include_current             = (BOOLEAN)(NAT_GET_INT(env, cthis, includeCurrent));
                    program_group_list.program_group_request.content_filter              = (APPMGR_CONTENT_DELIVERY_FILTER)(NAT_GET_INT(env, cthis, contentFilter));
                    program_group_list.program_group_request.bouquet_id                  = (USHORT)(NAT_GET_INT(env, cthis, bouquetId));
                    ref_prog_gp  = (JNI_PROGRAM_GROUP_REF)NAT_GET_OBJREF(env, (NAT_GET_OBJECT(env, cthis, refProgramGroup, "Lcom/nds/core/service/ProgramGroup;"))); // TODO: confirm the signature
                    if(ref_prog_gp != NULLVAL)
                    {
                       program_group_list.program_group_request.group_id =(USHORT)(NAT_GET_INT(env, ref_prog_gp, programGroupId));
                    }
                    else
                    {
                      program_group_list.program_group_request.group_id = (USHORT)(NAT_GET_INT(env, cthis, programGroupId));
                    }




                    EPGE_DBG(("service_ProgramGroupSearch_nativeMethod -> dir = %ld, fil_gen = %ld, fil_by_sub_gen = %ld, sort_str = 0x%x,sort_str_len = %d",program_group_list.program_group_request.direction,
                                    program_group_list.program_group_request.filter_genre,
                                    program_group_list.program_group_request.filter_by_sub_genre,
                                    program_group_list.program_group_request.sort_string,
                                    program_group_list.program_group_request.sort_string_length));

                    EPGE_DBG(("service_ProgramGroupSearch_nativeMethod ->grp_type = %ld, i_current = %ld, con_fil = %ld, bouq_id = %ld, grp_id = %ld",
                                    program_group_list.program_group_request.group_type,
                                    program_group_list.program_group_request.include_current,
                                    program_group_list.program_group_request.content_filter,
                                    program_group_list.program_group_request.bouquet_id,
                                    program_group_list.program_group_request.group_id ));

                    status = APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST, (void *)&program_group_list);
                    if(status == OK  )
                    {
                       BYTE max_entries =  (BYTE)(program_group_list.max_entries) ;
                        if( max_entries >= 0)
                        {

                            NAT_SET_INT(env, cthis, numberOfAvailableProgramGroups, program_group_list.max_entries);

                            program_group_search = NAT_GET_OBJECT(env, cthis, programGroupList, "[Ljava/lang/Object;");

	     			out_obj_arr_size = (UBYTE)NAT_GET_ARRAY_LEN(env, program_group_search);

                            EPGE_DBG(("service_ProgramGroupSearch_nativeMethod -> status = %d, numberOfAvailableProgramGroups = %d, out_obj_arr_size = %d ",
                                status, /*cthis->numberOfAvailableProgramGroups*/NAT_GET_INT(env, cthis, numberOfAvailableProgramGroups), out_obj_arr_size ));

                            for(i=0;(i<out_obj_arr_size && i<program_group_list.max_entries);i++)
                            {
				    temp_program_group = (JNI_PROGRAM_GROUP_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, program_group_search, i));
                                if(temp_program_group != NULLVAL)
                                {
                                    CopyProgramGroupInfoFromCStuctToJavaObj(env,
                                                                    (APPMGR_IP_CATALOG_SORT_TYPE)(NAT_GET_INT(env, cthis, sortType)),
                                                                    &jni_temp_program_group,
                                                                   &(program_group_list.program_group_response[i]));
									cthis = (JNI_PROGRAM_GROUP_SEARCH_REF)NAT_GET_OBJREF(env, jthis);

									program_group_search = NAT_GET_OBJECT(env, cthis, programGroupList, "[Lcom/nds/core/service/ProgramGroup;");

									temp_program_group = (JNI_PROGRAM_GROUP_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, program_group_search, i));
									NAT_SET_INT(env, temp_program_group, programGroupId, jni_temp_program_group.programGroupId);
									NAT_SET_INT(env, temp_program_group, sortStringEndIndex, jni_temp_program_group.sortStringEndIndex);
									NAT_SET_OBJECT(env, temp_program_group, progGroupName, "Ljava/lang/String;", jni_temp_program_group.progGroupName);
                                }
                            }


                        }
                        else
                        {
                            EPGE_ERROR_DBG(("service_ProgramGroupSearch_nativeMethod -> APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST) failed"));
                            status = ERROR;
                        }
                    }
                    APIFree(program_group_list.program_group_response);
               }
               else
               {
                    EPGE_ERROR_DBG(("service_ProgramGroupSearch_nativeMethod -> program_group_list.program_group_response == NULL, returning APPMGR_VOD_MEMORY_REQUEST_ERROR"));
                    status = APPMGR_VOD_MEMORY_REQUEST_ERROR;
               }
            }
            else
            {
                EPGE_ERROR_DBG(("service_ProgramGroupSearch_nativeMethod -> maxNoOfProgramGroupEntries < 0, returning ILLEGAL_PARAMETER"));

                status = ILLEGAL_PARAMETER;
            }
            retVal =  convertStatusToJniErrorCodeForSeries(status);
        }
        break;
    }

    EPGE_DBG(("service_ProgramGroupSearch_nativeMethod -> retVal = %d ", retVal));

    EPGE_EXIT_DBG(("service_ProgramGroupSearch_nativeMethod "));

    return   retVal;
}

/*****************************************************************************/
static void CopyProgramGroupInfoFromCStuctToJavaObj(NatEnv *env, APPMGR_IP_CATALOG_SORT_TYPE sort_type,
                                                     JNI_PROGRAM_GROUP *java_program_group,
                                                     const APPMGR_PROGRAM_GROUP_RESPONSE *program_group_info)
{
    EPGE_ENTRY_DBG(("CopyProgramGroupInfoFromCStuctToJavaObj "));

    java_program_group->programGroupId = (jint)(program_group_info->group_id);
    FillProgramGroupNameNSortStrIndex(env, (UBYTE*)program_group_info->group_name, (USHORT)strlen((char*)program_group_info->group_name), java_program_group);

    EPGE_EXIT_DBG(("CopyProgramGroupInfoFromCStuctToJavaObj "));
}

/******************************************************************************/
static void FillProgramGroupNameNSortStrIndex(NatEnv *env, UBYTE *in_data, USHORT in_len, JNI_PROGRAM_GROUP *program_group)
{
    USHORT  in_index  = 0;
    USHORT  out_index = 0;
    UBYTE   dvb_pre   = 0;

    EPGE_ENTRY_DBG(("FillProgramGroupNameNSortStrIndex "));

    dvb_pre = DVB_PREFIX(in_data[0]);
    for (; (in_index < in_len) && (out_index < MAX_STRING_BUFFER_SIZE); in_index++)
    {


            program_group->sortStringEndIndex = out_index;
            /* For any other character simply copy to title string */
            tempStringBuffer[out_index++] = in_data[in_index];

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
    program_group->progGroupName = allocateJavaStringFromDVBString(env, (u8 *)tempStringBuffer);

    EPGE_EXIT_DBG(("FillProgramGroupNameNSortStrIndex "));

    return;
}

/******************************************************************************
 *
 * Function    :   GetSortString
 *
 * Description :   Extract sort_string, surrounded by emphasis codes, from title string.
 *
 * Parameters  :   JNI_PROGRAM_GROUP_SEARCH    :   IN  :   programGroupSearch object.
 *
 *
 * Returns     :   UBYTE*  :   sort string
 *
 ******************************************************************************/
static UBYTE* GetSortString(NatEnv *env, JNI_PROGRAM_GROUP_SEARCH_REF programGroupSearch_obj)
{
    UBYTE               *sort_string      = NULL;
    JNI_PROGRAM_GROUP_REF ref_programGroup = NULLVAL;
    USHORT              sort_string_len   = 0;
    USHORT              title_len         = 0;
    u16                 dvbCharset        = 0;
    jchar               *jtitle           = NULL;
    i16                 ret               = -1;

    EPGE_ENTRY_DBG(("GetSortString "));

    ref_programGroup = (JNI_PROGRAM_GROUP_REF )NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, programGroupSearch_obj, refProgramGroup, "Lcom/nds/core/service/ProgramGroup;"));

    EPGE_DBG(("GetSortString -> sortType = %d, newSearch = %d",
                    NAT_GET_INT(env, programGroupSearch_obj, sortType) , NAT_GET_INT(env, programGroupSearch_obj, newSearch)));

    if((NAT_GET_INT(env, programGroupSearch_obj, sortType))== APPMGR_SORT_A_Z && !(BOOLEAN)(NAT_GET_INT(env, programGroupSearch_obj, newSearch)) )
    {
        jstring local_progGroupName = NAT_GET_OBJECT(env, ref_programGroup, progGroupName, "Ljava/lang/String;");
        if(!NAT_IS_JSTRING_NULL_OR_EMPTY(env, local_progGroupName))
        {
            title_len = (USHORT)NAT_GET_STRING_LEN(env, local_progGroupName);
            jtitle    = NAT_GET_STRING_CHARS(env, local_progGroupName);

            if(jtitle != NULL)
            {
            dvbCharset =  determineDVBCharset((u16*)jtitle, title_len);

                sort_string_len = (USHORT)((NAT_GET_INT(env, ref_programGroup, sortStringEndIndex)) - (NAT_GET_INT(env, ref_programGroup, sortStringStartIndex)) + 1);
            ret = convertJavaUnicodeToDVB(sort_string_len, dvbCharset,
                                            &jtitle[(NAT_GET_INT(env, ref_programGroup, sortStringStartIndex))],
                                        (u8*)tempStringBuffer,
                                        MAX_STRING_BUFFER_SIZE);

            sort_string = (UBYTE*)tempStringBuffer;
            if(ret != OK)
            {
                    CollapseJavaStringToANSI(env, local_progGroupName);
                    sort_string= (UBYTE*)(&tempStringBuffer[(NAT_GET_INT(env, ref_programGroup, sortStringStartIndex))]);
            }

                NAT_RELEASE_STRING_CHARS(env, local_progGroupName, jtitle);
            }
            else
            {
                EPGE_DBG(("GetSortString -> NAT_GET_STRING_CHARS failed"));
            }
        }
        else
        {
            tempStringBuffer[0] = 0;
            sort_string = (UBYTE*)tempStringBuffer;
        }
    }
    else
    {
        jstring local_searchString = NAT_GET_OBJECT(env, programGroupSearch_obj, searchString, "Ljava/lang/String;");
        if(!NAT_IS_JSTRING_NULL_OR_EMPTY(env, local_searchString))
        {
            title_len = (USHORT)NAT_GET_STRING_LEN(env, local_searchString);
            jtitle    = NAT_GET_STRING_CHARS(env, local_searchString);
            if(jtitle != NULL)
            {
            dvbCharset = determineDVBCharset((u16 *)jtitle, title_len);

            /* Get DVB string */
            ret = convertJavaUnicodeToDVB(title_len,
                                        dvbCharset,
                                        jtitle,
                                        (u8 *)tempStringBuffer, MAX_STRING_BUFFER_SIZE);
            if(ret != OK)
            {
                    CollapseJavaStringToANSI(env, local_searchString);
            }
            sort_string = (UBYTE*)tempStringBuffer;
                NAT_RELEASE_STRING_CHARS(env, local_searchString, jtitle);
            }
            else
            {
                EPGE_DBG(("GetSortString -> NAT_GET_STRING_CHARS failed"));
            }
        }
        else
        {
            tempStringBuffer[0] = 0;
            sort_string = (UBYTE*)tempStringBuffer;
        }
    }

    EPGE_DBG(("GetSortString -> sort_string = 0x%x", sort_string));

    EPGE_EXIT_DBG(("GetSortString "));

    return sort_string;
}

/*end of file*/
