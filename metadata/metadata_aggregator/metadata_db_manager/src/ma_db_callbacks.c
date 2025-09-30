/*
   Copyright (c) NDS Limited Now part of Cisco: 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include "ctype.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

/* CMCF Includes */
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "memman.h"
#include "dbengine_api.h"

#include "ma_db_api.h"
#include "ma_db_internal.h"
#include "ma_db_write.h"
#include "ma_db_diag.h"
#include "ma_db.h"
#include "ma_db_cmcf_util.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

extern MA_DB_VIEW_INFO g_table_view_info[];

static char *GetCharLastOcc(char *str, char c);


/* Summary: called once for each result row. For a single query called as many times as there are rows */
int container_query_callback(void *callback_data, int argc, char **column_value,
                             char **column_name)
{
    /* get query results; cast argv into list and populate */
    MA_DB_ULONG indx = 0;
    MA_DB_ULONG child_count = 0;
    MA_DB_CALLBACK_INFO* p_callback_info = (MA_DB_CALLBACK_INFO *) callback_data;
    MA_DB_BROWSE_SESSION* p_result = p_callback_info->p_results;
    MA_DB_UPNP_CDS_CONTAINER* p_container = NULL;
    int ret = 0;
    char temp_buffer[MA_DB_MAX_STR_LEN] = {0};
    char *count_query = NULL;

    MA_DB_DECLARE_FN();

    /*
     * If results are available more than that of requested:
     * a) Only increment the total DB counter.
     * b) Ignore the results.
     */

    if ( p_result->count >= p_result->max_count)
    {
        MA_DB_LOG_INFO(("Got the number of results, skipping rest of rows \n"));
    }
    else
    {
        /* Mark the object type as Container */
        p_result->object_list[p_result->count]->type = MA_DB_CDS_CONTAINER;

        p_container = &(p_result->object_list[p_result->count]->data.cont);

        MA_DB_LOG_INFO(("INside callback. Argc = %d\n", argc));

        for(indx=0; indx<(MA_DB_ULONG)argc; indx++)
        {
            /* Validate the column name and take the results */
            if (strcmp(column_name[indx],
                       g_table_view_info[p_callback_info->column_type].column_name) == 0)
            {
                /* Copy the result */
                p_container->searchable = MA_DB_TRUE;
                strncpy(p_callback_info->additional_parameter,
                        column_value[indx], MA_DB_TEMP_STRING_SIZE-1);
                p_callback_info->additional_parameter[MA_DB_TEMP_STRING_SIZE-1] = '\0';
                snprintf((char*)temp_buffer, MA_DB_MAX_STR_LEN,
                         "%s%s", p_callback_info->parent_ID,
                         column_value[indx]);

                Ma_Db_Util_Create_Def_SysString((uint8_t *)temp_buffer,strlen(temp_buffer),
                                                &(p_container->id));

                Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[indx],
                                                strlen(column_value[indx]),
                                                &p_container->title);

                Ma_Db_Util_Create_Def_SysString((uint8_t *)p_callback_info->parent_ID,
                                                strlen(p_callback_info->parent_ID),
                                                &p_container->parent_id);

                Ma_Db_Util_Create_Def_SysString((uint8_t *)MA_DB_CONTAINER_CLASS,
                                                strlen(MA_DB_CONTAINER_CLASS),
                                                &p_container->upnp_class);

                /* Calculate child count for this container */
                count_query = Ma_Db_Get_Count_Query(p_callback_info->column_type,
                                      p_callback_info->additional_parameter);

                if(NULL != count_query)
                {
                    Ma_Db_Get_Count(count_query,(int *)&child_count);

                    MA_DB_FREE(count_query);
                    count_query = NULL;
                    p_container->child_count = (MA_DB_USHORT)child_count;
                }
            }
            else
            {
                MA_DB_LOG_INFO(("Unknown column_name: %s\n", column_name[indx]));
            }
            MA_DB_LOG_INFO(("Table:%s Column: Name: %s = Value: %s\n", g_table_view_info[p_callback_info->column_type].table_name,
                            column_name[indx], column_value[indx] ? column_value[indx] : "NULL"));
        }
        /* Increment the copied count */
        p_result->count++;
    }

    return ret;
}

void encode_object_id(MA_DB_SYSTEM_STRING *object_id, char *parent_id, char *id, char *title)
{
    uint8_t  *temp_id= NULL;
    MA_DB_ULONG obj_id_len = 0;

    MA_DB_DECLARE_FN();

      /*
    Context: A (item/container)id has the following requirements in decreasing order of importance
    1) It must be unique
    2) It should contain the path of its parent to identify what it is. Current design based on
    3) It should be as easy to debug as possible.
    To fulfill 1) and 2) we require to append the video id to the parent path. We can't just use title as it
    will not be unique. To fulfill 3) We can also append the title as long as it does not break 1) and 2)
    */
    obj_id_len = strlen(parent_id)+strlen(title)+strlen(id)+2;
    temp_id = (uint8_t *)MA_DB_MALLOC(obj_id_len);
    if(NULL != temp_id)
    {
        snprintf((char*)temp_id, obj_id_len, "%s/%s_%s", parent_id, title, id);
        Ma_Db_Util_Create_Def_SysString(temp_id, obj_id_len, object_id);
        MA_DB_FREE(temp_id);
    }
    else
    {
        MA_DB_LOG_ERROR(("Memory allocation failed for size = %lu ", obj_id_len));
    }
}

void decode_object_id(char *object_id, char *column_id, MA_DB_ULONG max_column_id_len,
                      char *parent_id, ULONG max_parent_id_len)
{
    char *tokens[MA_DB_MAX_LEN_STRING_DATA] = {NULL};
    char delims[] = "/";
    char id[MA_DB_MAX_LEN_STRING_DATA] = {0};
    MA_DB_UBYTE i = 0;
    char *temp = NULL;

    strncpy(id, object_id, MA_DB_MAX_LEN_STRING_DATA-1);
    id[MA_DB_MAX_LEN_STRING_DATA-1] = '\0';

    tokens[0] = strtok(id, delims);
    while (tokens[i] != NULL)
    {
        tokens[++i] = strtok(NULL, delims);
    }

    /* Assuming the format to be similar to "/hn/Audio/Title/Amazingtitle/Amazingtitle_1" */
    if(i == MA_DB_CONTAINER_LEVEL_DYNAMIC_SUB)
    {
        temp = GetCharLastOcc(tokens[i-1],'_');
        if(temp)
        {
            temp+=1; /* Skip '-' */
            strncpy(column_id, temp, max_column_id_len);
        }
        snprintf(parent_id, max_parent_id_len, "/%s/%s/%s/%s", tokens[0],
                 tokens[1], tokens[2], tokens[3]);
    }
}

/* Summary: called once for each result row. For a single query called as many times as there are rows */
int audio_query_callback(void *callback_data, int argc, char **column_value, char **column_name)
{
    /* get query results; cast argv into list and populate */
    MA_DB_ULONG i;
    MA_DB_CALLBACK_INFO* p_callback_info = (MA_DB_CALLBACK_INFO *)callback_data;
    MA_DB_BROWSE_SESSION* p_result = p_callback_info->p_results;
    MA_DB_UPNP_CDS_AUDIO_ITEM* p_audio_item = &(p_result->object_list[p_result->count]->data.audio_item);
    char audio_id[MA_DB_TEMP_STRING_SIZE] = {0};
    char *temp_title= NULL;

    MA_DB_DECLARE_FN();

    /*
     * If results are available more than that of requested:
     * a) Only increment the total DB counter.
     * b) Ignore the results.
     */

    if ( p_result->count >= p_result->max_count)
    {
        MA_DB_LOG_INFO(("Got the number of results, skipping rest of rows \n"));
        return 0;
    }

    /* Mark the object type as Audio */
    p_result->object_list[p_result->count]->type = MA_DB_CDS_AUDIO_ITEM;

    Ma_Db_Util_Create_Def_SysString((uint8_t *)MA_DB_AUDIO_ITEM_CLASS,strlen(MA_DB_AUDIO_ITEM_CLASS),
        &p_audio_item->upnp_class);

    Ma_Db_Util_Create_Def_SysString((uint8_t *)p_callback_info->parent_ID,strlen(p_callback_info->parent_ID),
        &p_audio_item->parent_id);

    MA_DB_LOG_INFO(("INside audio_query_callback Argc = %d\n", argc));

    /* Copy the properties of Audio Object */
    for(i=0; i<(MA_DB_ULONG)argc; i++)
    {
        if (strcmp(column_name[i], "rowid")  == 0)
        {
            strncpy((char*)audio_id, column_value[i], MA_DB_MAX_STR_LEN-1);
            audio_id[MA_DB_MAX_STR_LEN-1] = '\0';
        }
        else if (strcmp(column_name[i], "O_ID")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                                            &p_audio_item->src_obj_id);
        }
        else if (strcmp(column_name[i], "Title")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                                            &p_audio_item->title);
            temp_title = column_value[i];
        }
        else if (strcmp(column_name[i], "Rating")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_audio_item->rating);
        }
        else if (strcmp(column_name[i], "Res")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_audio_item->res);
        }
        else if (strcmp(column_name[i], "AlbumArt_URI")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_audio_item->album_art_uri);
        }
        else if (strcmp(column_name[i], "Res_dur")  == 0)
        {
            p_audio_item->duration = atoi(column_value[i]);
        }
        else if (strcmp(column_name[i], "Bitrate")  == 0)
        {
            p_audio_item->bitrate = atoi(column_value[i]);
        }
        else if (strcmp(column_name[i], "Genre")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_audio_item->genre);
        }
        else if (strcmp(column_name[i], "Desc")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                                            &p_audio_item->description);
        }
        else if (strcmp(column_name[i], "Long_desc")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_audio_item->long_description);
        }
        else if (strcmp(column_name[i], "UDN")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_audio_item->udn);
        }
        else if(strcmp(column_name[i], "Protocol_Info")==0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_audio_item->protocol_info);
        }
        else
        {
            MA_DB_LOG_INFO(("Unknown column_name: %s", column_name[i]));
            /*increment_error_stats */
        }
        MA_DB_LOG_INFO(("Name: %s = Value: %s\n", column_name[i], column_value[i] ? column_value[i] : "NULL"));
    }

    encode_object_id(&p_audio_item->id, p_callback_info->parent_ID, audio_id,temp_title);

    /* Increment the copied count */
    p_result->count++;

    return 0;
}



int video_query_callback(void *callback_data, int argc, char **column_value, char **column_name)
{
    /* get query results; cast argv into list and populate */
    MA_DB_ULONG i;
    MA_DB_CALLBACK_INFO* p_callback_info = (MA_DB_CALLBACK_INFO*) callback_data;
    MA_DB_BROWSE_SESSION* p_result = p_callback_info->p_results;
    MA_DB_UPNP_CDS_VIDEO_ITEM* p_video_item = &(p_result->object_list[p_result->count]->data.video_item);
    char video_id[MA_DB_TEMP_STRING_SIZE];
    char *temp_title = NULL;

    MA_DB_DECLARE_FN();


    /*
     * If results are available more than that of requested:
     * a) Only increment the total DB counter.
     * b) Ignore the results.
     */

    //p_result->total_db_count++;

    if ( p_result->count >= p_result->max_count)
    {
        MA_DB_LOG_INFO(("Got the number of results, skipping rest of rows "));
        return 0;
    }

    /* Mark the object type as Video */
    p_result->object_list[p_result->count]->type = MA_DB_CDS_VIDEO_ITEM;

    Ma_Db_Util_Create_Def_SysString((uint8_t *)MA_DB_VIDEO_ITEM_CLASS,strlen(MA_DB_VIDEO_ITEM_CLASS),
        &p_video_item->upnp_class);

    Ma_Db_Util_Create_Def_SysString((uint8_t *)p_callback_info->parent_ID,strlen(p_callback_info->parent_ID),
        &p_video_item->parent_id);

    MA_DB_LOG_INFO(("INside callback. Argc = %d\n", argc));

    /* Copy the properties of Video Object */
    for(i=0; i<(MA_DB_ULONG)argc; i++)
    {
        if (strcmp(column_name[i], "rowid")  == 0)
        {
            strncpy((char*)video_id, column_value[i], MA_DB_TEMP_STRING_SIZE-1);
            video_id[MA_DB_TEMP_STRING_SIZE-1] = '\0';
        }
        else if (strcmp(column_name[i], "O_ID")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                                            &p_video_item->src_obj_id);
        }
        else if (strcmp(column_name[i], "Title")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                                            &p_video_item->title);
            temp_title = column_value[i];
        }
        else if (strcmp(column_name[i], "Rating")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->rating);
        }
        else if (strcmp(column_name[i], "Res")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->res);
        }
        else if (strcmp(column_name[i], "AlbumArt_URI")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->album_art_uri);
        }
        else if (strcmp(column_name[i], "Res_dur")  == 0)
        {
            p_video_item->duration = atoi(column_value[i]);
        }
        else if (strcmp(column_name[i], "Bitrate")  == 0)
        {
            p_video_item->bitrate = atoi(column_value[i]);
        }
        else if (strcmp(column_name[i], "Genre")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->genre);
        }
        else if (strcmp(column_name[i], "Actor")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->actor);
        }
        else if (strcmp(column_name[i], "Director")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->director);
        }
        else if (strcmp(column_name[i], "Desc")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->description);
        }
        else if (strcmp(column_name[i], "Long_desc")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->long_description);
        }
        else if (strcmp(column_name[i], "UDN")  == 0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->udn);
        }
        else if(strcmp(column_name[i], "Protocol_Info")==0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->protocol_info);
        }
        else if(strcmp(column_name[i], "Rec_status")==0)
        {
            p_video_item->rec_status = (MA_DB_RECORD_STATUS)atoi(column_value[i]);
        }
        else if(strcmp(column_name[i], "Cont_status")==0)
        {
            p_video_item->content_status = (MA_DB_CONTENT_STATUS)atoi(column_value[i]);
        }
        else if(strcmp(column_name[i], "Book_type")==0)
        {
            p_video_item->booking_type = (MA_DB_BOOKING_TYPE)atoi(column_value[i]);
        }
        else if(strcmp(column_name[i], "Base_type")==0)
        {
            p_video_item->base_type = (MA_DB_BASE_BOOKING_TYPE)atoi(column_value[i]);
        }
        else if(strcmp(column_name[i], "Book_source")==0)
        {
            p_video_item->booking_source = (MA_DB_BOOKING_SOURCE)atoi(column_value[i]);
        }
        else if(strcmp(column_name[i], "SeriesID")==0)
        {
            p_video_item->seriesid = atoi(column_value[i]);
        }
        else if(strcmp(column_name[i], "Viewed_flag")==0)
        {
            if(atoi(column_value[i]) == 1)
            {
                p_video_item->viewed_flag = MA_DB_TRUE;
            }
            else
            {
                p_video_item->viewed_flag = MA_DB_FALSE;
            }
        }
        else if(strcmp(column_name[i], "Friendly_name")==0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->friendly_name);
        }
        else if(strcmp(column_name[i], "Event_Ref")==0)
        {
            Ma_Db_Util_Create_Def_SysString((uint8_t *)column_value[i],strlen(column_value[i]),
                &p_video_item->event_ref);
        }
        else
        {
            MA_DB_LOG_INFO(("Uknown column_name: %s", column_name[i]));
        }
        MA_DB_LOG_INFO(("Name: %s = Value: %s\n", column_name[i], column_value[i] ? column_value[i] : "NULL"));
    }


    encode_object_id(&p_video_item->id, p_callback_info->parent_ID, video_id,
                    temp_title);

    /* Increment the copied count */
    p_result->count++;

    return 0;
}

/* Returns a pointer to the last occurence of a char in a string */
static char *GetCharLastOcc(char *str, char c)
{
    char* ret = 0;
    do
    {
        if( *str == c )
            ret=str;
    } while(*str++);
    return ret;
}


