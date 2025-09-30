/*
 * Copyright (c) NDS Limited 2005-2011
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#include <http_sac_multipart.h>
#include <http_dbg.h>
#include <http_mem.h>
#include <string.h>
#include <stddef.h>

extern void *NDS_HTTP_memmem(const void *haystack, size_t n, const void *needle, size_t m);

/********************** Manage Multipart *************************************/

#if 0
/*
 * Find the first occurrence of find in s, where the search is limited to the
 * first slen characters of s.
 */
char *NDS_HTTP_strnstr(char * s, char * find, size_t slen);

char *NDS_HTTP_strnstr(char * s, char * find, size_t slen)
{
    char c, sc;
    size_t len;

    (void)find;

    if ((c = *find++) != '\0') {
        len = strlen(find);
        do {
            do {
                if (slen-- < 1 || (sc = *s++) == '\0')
                    return (NULL);
            } while (sc != c);
            if (len > slen)
                return (NULL);
        } while (strncmp(s, find, len) != 0);
        s--;
    }
    return ((char *)s);
}
#endif

SYSTEM_STATUS HTTP_SAC_Internal_RetrieveTruncatedTags(char * cursor,
                                                      size_t cursor_size,
                                                      size_t size_to_check,
                                                      HTTP_SAC_Multipart_t * multipart_hdl,
                                                      SYSTEMUTIL_DLIST_ListNode_t l_active_node)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    char * l_key_cursor = NULL, *l_cursor = cursor;
    HTTP_SAC_Multipart_Data_t *l_data = NULL;
    int l_ret = 0;
    size_t l_min = 0U;
    char l_boundary[75] = "";

    DBG_DECLARE(("HTTP_SAC_Internal_RetrieveTruncatedTags"));

    (void)strncat(l_boundary,"\r\n", strlen("\r\n"));
    (void)strncat(l_boundary,multipart_hdl->boundary, strlen(multipart_hdl->boundary));
    (void)strncat(l_boundary,"\r\n", strlen("\r\n"));

    l_data = SYSTEMUTIL_DLIST_NodeGet(l_active_node);
    if(l_data == NULL)
    {
        DBG_PRINT_W(("empty data in node %#x", l_active_node));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto end;
    }

    do /* go threw all the string */
    {
        /* search for the first character of the boundary */

        l_key_cursor = NDS_HTTP_memchr(l_cursor, (int)l_boundary[0], size_to_check);
        if(l_key_cursor != NULL)
        {
            size_to_check -= (l_key_cursor - l_cursor);

            if(size_to_check >= cursor_size)
            {
                l_min = cursor_size;
            }
            else
            {
                l_min = size_to_check;
            }
            l_min--;

            /* compare the following character of the key, until end of buffer reached */
            l_ret = strncmp( ++l_cursor, l_boundary + 1, (size_t)l_min);
            if(l_ret == 0)
            {
                l_min++;
                multipart_hdl->truncated_tag = true;
                multipart_hdl->tag_offset = l_min;

                DBG_PRINT_I(("found a truncated tag"));

                break;
            }
            l_cursor = l_key_cursor + 1;
        }

    }while( l_key_cursor != NULL );

    end:
    return l_status;
}


char * HTTP_SAC_Internal_FindEndOfChunksTag(char * cursor,
                                            size_t length,
                                            char * boundary,
                                            size_t boundary_length)
{
    char * l_needle = NULL;
    /* following RFC 2046, max size = 70 */
    char l_end_of_chunk_tag[77]="";

    DBG_DECLARE(("HTTP_SAC_Internal_FindEndOfChunksTag"));

    (void)cursor;
    (void)boundary;

    (void)strncat(l_end_of_chunk_tag,"\r\n", strlen("\r\n"));
    (void)strncat(l_end_of_chunk_tag, boundary, boundary_length);
    (void)strncat(l_end_of_chunk_tag, "--\r\n", strlen("--\r\n"));

#ifdef DEBUG
    DBG_PRINT_I(("created end boundary = %s",l_end_of_chunk_tag ));
#endif
    l_needle = NDS_HTTP_memmem(cursor, length, l_end_of_chunk_tag, strlen(l_end_of_chunk_tag));
#ifdef DEBUG
    if(NULL != l_needle)
    {
        DBG_PRINT_I(("End boundary found at %p",l_needle));
    }
#endif

    return l_needle;
}

SYSTEM_STATUS HTTP_SAC_Internal_DestroyNodeFromData(HTTP_SAC_Multipart_Data_t * data,
                                                    SYSTEMUTIL_DLIST_List_t body_part_list)
{
    SYSTEM_STATUS l_status = HTTP_API_E_INTERNAL_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_SAC_Multipart_Data_t *l_data = NULL;

    DBG_DECLARE(("HTTP_SAC_Internal_DestroyNodeFromData"));

    (void)data;

    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == (l_nodeToDestroy = SYSTEMUTIL_DLIST_Find(body_part_list,
                                                                                       (void *)data,
                                                                                       HTTP_SAC_Internal_FindNodeFromDataCB)))
    {
        DBG_PRINT_E(("requested node not registered in the node list!"));
    }
    else if(SYSTEMUTIL_STATUS_OK != (l_status = SYSTEMUTIL_DLIST_Remove(body_part_list,
                                                                        l_nodeToDestroy)))
    {
        DBG_PRINT_E(("can't remove alarm node %#x",l_nodeToDestroy));
    }

    /* destroy the containing data */
    else if(NULL == (l_data = (HTTP_SAC_Multipart_Data_t *) SYSTEMUTIL_DLIST_NodeGet(l_nodeToDestroy)))
    {
        DBG_PRINT_E(("can't access data of node to destroy %#x",l_nodeToDestroy));
    }
    else
    {
        l_status = HTTP_API_E_OK;

        /* destroy buffers */
        while(l_data->nb_buffer_parts > 0U)
        {
            l_data->nb_buffer_parts--;
            if(NULL != l_data->buffer[data->nb_buffer_parts])
            {
                prvHTTP_MEMMAN_Free(l_data->buffer[data->nb_buffer_parts]);
                l_data->buffer[data->nb_buffer_parts] = NULL;
            }
        }
        if(l_data->data_array != NULL)
        {
            prvHTTP_MEMMAN_Free(l_data->data_array);
            l_data->data_array = NULL;
        }
        if(l_data->data_len_array != NULL)
        {
            prvHTTP_MEMMAN_Free(l_data->data_len_array);
            l_data->data_len_array = NULL;
        }

        /* destroy SList */
        if(NULL != l_data->HeaderList)
        {
            HTTP_API_SlistFreeAll(l_data->HeaderList);
            l_data->HeaderList = NULL;
        }

        if(NULL != l_data)
        {
            prvHTTP_MEMMAN_Free(l_data);
            l_data = NULL;
        }

        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_nodeToDestroy)
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_nodeToDestroy);
            l_nodeToDestroy = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }
    }

    return l_status;
}

int32_t HTTP_SAC_Internal_FindNodeFromDataCB(const void *list,
                                             const void *givenId)
{
    int32_t l_ret = -1;
    HTTP_SAC_Multipart_Data_t *l_data = (HTTP_SAC_Multipart_Data_t *) list;
    HTTP_SAC_Multipart_Data_t *l_data_to_retrieve = (HTTP_SAC_Multipart_Data_t *)givenId;

    DBG_DECLARE("HTTP_SAC_Internal_FindNodeFromDataCB");

    if ((list != NULL) && (givenId != NULL))
    {
        if(l_data == l_data_to_retrieve)
        {
            DBG_PRINT_I(("found the node that will be deleted!"));
            l_ret = 0;
        }
    }
    return l_ret;
}


SYSTEM_STATUS HTTP_SAC_Internal_CompleteCurrentNode(char * cursor,
                                                    size_t length,
                                                    SYSTEMUTIL_DLIST_ListNode_t l_active_node,
                                                    bool is_completed)

{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_SAC_Multipart_Data_t *l_data = NULL;
    size_t l_remaining_size = 0U;
    char * l_local_cursor = cursor;

    DBG_ENTER(("HTTP_SAC_Internal_CompleteCurrentNode"));

    l_data = SYSTEMUTIL_DLIST_NodeGet(l_active_node);
    if(l_data == NULL)
    {
        DBG_PRINT_W(("empty data in node %#x", l_active_node));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto end;
    }

    l_remaining_size = l_data->nb_buffer_parts * HTTP_SAC_BUFFER_SIZE;
    l_remaining_size -= l_data->buffer_offset;

    while(length > l_remaining_size)
    {
        (void)memcpy((char *)(l_data->buffer[l_data->nb_buffer_parts - 1U])+l_data->buffer_len[l_data->nb_buffer_parts - 1U], l_local_cursor, l_remaining_size);
        l_data->buffer_len[l_data->nb_buffer_parts - 1U] += l_remaining_size;

#if 0 /* For debugging purposes */
        int u = 0;
        unsigned char * ptr = (unsigned char *)l_local_cursor;
        printf("%d bytes copied in buffer %p\n", l_remaining_size,l_data->buffer[l_data->nb_buffer_parts - 1U]);
        printf("l_local_cursor (%p)(%u): \n",l_local_cursor,l_remaining_size);
        for(u = 0; u < l_remaining_size; u++)
        {
            printf("%02x ",*ptr);
            ptr += sizeof(char);
        }
        printf("\r\n");
#endif

        /* refresh the length-to-copy */
        length -= l_remaining_size;

        /* move on the local cursor*/
        l_local_cursor += l_remaining_size;

        /* update buffer offset */
        l_data->buffer_offset += l_remaining_size;

        /* append a new buffer part */
        l_status = HTTP_SAC_Internal_AddBufferPart(l_data);
        if(l_status != HTTP_API_E_OK)
        {
            DBG_PRINT_E(("adding a buffer part failed with %#x", l_status));
            goto end;
        }

        /* update the remaining size with latest allocated buffer */
        l_remaining_size = l_data->nb_buffer_parts * HTTP_SAC_BUFFER_SIZE;
        l_remaining_size -= l_data->buffer_offset;
    }

    (void)memcpy((char *)(l_data->buffer[l_data->nb_buffer_parts - 1U])+l_data->buffer_len[l_data->nb_buffer_parts - 1U],l_local_cursor, length);
    l_data->buffer_len[l_data->nb_buffer_parts - 1U] += length;

#if 0 /* For debugging purposes */
    int u = 0;
    unsigned char * ptr = l_local_cursor;
    printf("%d bytes copied in buffer %p\n", length,l_data->buffer[l_data->nb_buffer_parts - 1U]);
    printf("l_local_cursor (%p)(%u): \n",l_local_cursor,length);
    for(u = 0; u < length; u++)
    {
        printf("%02x ",*ptr);
        ptr += sizeof(char);
    }
    printf("\r\n");
#endif

    /* update the offset */
    l_data->buffer_offset += length;
    l_data->is_complete = is_completed;

    end:
    return l_status;
}

SYSTEM_STATUS HTTP_SAC_Internal_AddBufferPart(HTTP_SAC_Multipart_Data_t * data)
{
    SYSTEM_STATUS l_status = HTTP_API_E_INTERNAL_ERROR;

    DBG_ENTER(("HTTP_SAC_Internal_AddBufferPart"));
    DBG_PRINT_PARAMS(("nb_buffer_parts : %u",data->nb_buffer_parts));

    if(NULL == data->buffer)
    {
        DBG_PRINT_E(("can't allocate memory in %#x data node", data));
        goto end;
    }

    /* allocate a new buffer part */
    data->buffer[data->nb_buffer_parts] = prvHTTP_MEMMAN_Calloc(1U, HTTP_SAC_BUFFER_SIZE + 1U );
    data->buffer_len[data->nb_buffer_parts] = 0U;
    if(NULL == data->buffer[data->nb_buffer_parts])
    {
        DBG_PRINT_E(("can't allocate memory in %#x data node", data->buffer[data->nb_buffer_parts]));
        goto end;
    }

    /* update the number of buffer parts */
    data->nb_buffer_parts++;

    l_status = HTTP_API_E_OK;

    end:
    if(l_status != HTTP_API_E_OK)
    {
        /* ade: do we destroy ? see what's done elsewhere */
    }
    DBG_RETURN(("HTTP_SAC_Internal_AddBufferPart"), l_status);

}

SYSTEM_STATUS HTTP_SAC_Internal_RemoveLastBufferPart(HTTP_SAC_Multipart_Data_t * data)
{
    SYSTEM_STATUS l_status = HTTP_API_E_INTERNAL_ERROR;
    uint8_t * l_ret = NULL;
    uint32_t temp = 0U;

    DBG_ENTER(("HTTP_SAC_Internal_RemoveLastBufferPart"));
    DBG_PRINT_PARAMS(("nb_buffer_parts : %u",data->nb_buffer_parts));

    /* free the buffer pointed in the array */
    if(NULL != data->buffer[data->nb_buffer_parts - 1U])
    {
        prvHTTP_MEMMAN_Free(data->buffer[data->nb_buffer_parts - 1U]);
        data->buffer[data->nb_buffer_parts - 1U] = NULL;
        data->buffer_len[data->nb_buffer_parts - 1U] = 0U;
    }

    /* realloc the array that handle pointers to the buffers */
    temp = (uint32_t)(data->nb_buffer_parts - 1U);
    l_ret = prvHTTP_MEMMAN_Realloc(data->buffer,
                                   (temp * sizeof(char *)));
    if(NULL == l_ret)
    {
        DBG_PRINT_E(("can't allocate memory in %#x data node", data));
        goto end;
    }

    /* update the number of buffer parts */
    data->nb_buffer_parts--;

    l_status = HTTP_API_E_OK;

    end:
    if(l_status != HTTP_API_E_OK)
    {
        /* ade: do we destroy ? see what's done elsewhere */
    }
    DBG_RETURN(("HTTP_SAC_Internal_RemoveLastBufferPart"), l_status);

}

char * HTTP_SAC_Internal_FindNewBoundaryTag(char * cursor,
                                            size_t length,
                                            char * boundary,
                                            size_t boundary_length)
                                            {
    char * l_needle = NULL;
    /* following RFC 2046, max size = 70 */
    char l_new_boundary_tag[75]="";
    size_t l_new_boundary_size = 0U;

    DBG_DECLARE(("HTTP_SAC_Internal_FindNewBoundaryTag"));

    (void)cursor;
    (void)boundary;

    (void)strncat(l_new_boundary_tag,"\r\n", strlen("\r\n"));
    (void)strncat(l_new_boundary_tag,boundary, boundary_length);
    (void)strncat(l_new_boundary_tag,"\r\n", strlen("\r\n"));

    l_new_boundary_size = boundary_length;
    l_new_boundary_size += (size_t)(2U*strlen("\r\n"));

#if 0 /* For debugging purposes */
    int u = 0;
    unsigned char * ptr = cursor;
    printf("cursor (%#x) (%u): \n",cursor,length);
    for(u = 0; u < length; u++)
    {
        printf("%02x ",*ptr);
        ptr += sizeof(char);
    }
    printf("\r\n");
    ptr = l_new_boundary_tag;
    printf("l_new_boundary_tag (%#x) (%u): \n",l_new_boundary_tag,l_new_boundary_size);
    for(u = 0; u < l_new_boundary_size; u++)
    {
        printf("%02x ",*ptr);
        ptr += sizeof(char);
    }
    printf("\r\n");
#endif

#ifdef DEBUG
    DBG_PRINT_I(("start boundary : %s",l_new_boundary_tag));
#endif
    l_needle = NDS_HTTP_memmem(cursor, length, l_new_boundary_tag, l_new_boundary_size);
#ifdef DEBUG
    if(NULL != l_needle)
    {
        DBG_PRINT_I(("Start boundary found at %p",l_needle));
    }
#endif

    return l_needle;
                                            }

SYSTEM_STATUS HTTP_SAC_Internal_FindMultipartActivation(HTTP_SAC_Multipart_t * multipart_hdl,
                                                        HTTP_API_Slist_t * headers)
{
    /* following RFC 2046, it could be "multipart/alternative" or "multipart/mixed" */
    char l_multipart_tag[] = "multipart/";
    char l_boundary[] = "boundary=";
    char *l_tag = NULL, *l_end_of_tag = NULL, l_endtag[5]="";
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    HTTP_API_Slist_t * l_header_cursor = headers;
    char * ptr = NULL;
    ptrdiff_t diff = 0;

    DBG_DECLARE(("HTTP_SAC_Internal_FindMultipartActivation"));

    while((l_header_cursor != NULL) && (multipart_hdl->is_multipart != true) )
    {
        l_tag = strstr(l_header_cursor->data, l_multipart_tag);
        if(l_tag != NULL )
        {
            /* save the boundary */
            l_tag = strstr(l_header_cursor->data, l_boundary);
            if(l_tag == NULL)
            {
                DBG_PRINT_E(("found \" %s \" but not \" %s \"",l_multipart_tag, l_boundary));
                ret_status = HTTP_API_E_INTERNAL_ERROR;
                goto end;
            }

            /* update cursor */
            l_tag += strlen(l_boundary);

            /* see RFC 2046, there might be "" enclosing the boundary */
            if(l_tag[1] == '"')
            {
                (void)memcpy(l_endtag, "\"\r\n",strlen("\"\r\n"));
                l_tag++;
            }
            else
            {
                (void)memcpy(l_endtag, "\r\n", strlen("\r\n"));
            }

            /* find the end of the boundary */
            l_end_of_tag = strstr(l_tag, l_endtag);
            if(l_end_of_tag == NULL)
            {
                DBG_PRINT_E(("found \" %s \" but not \" %s \"",l_boundary, l_endtag));
                ret_status = HTTP_API_E_INTERNAL_ERROR;
                goto end;
            }

            /* Calloc the boundary and copy it in the handle */
            diff = l_end_of_tag - l_tag;
            multipart_hdl->boundary = (char *)prvHTTP_MEMMAN_Calloc(1U, (size_t)((diff + 3) * sizeof(char)));
            if(multipart_hdl->boundary  == NULL)
            {
                DBG_PRINT_E(("failed to alloc memory "));
                ret_status = HTTP_API_E_OUT_OF_MEMORY;
                goto end;
            }

            if(diff > strlen("--"))
            {
               (void)strncpy(multipart_hdl->boundary, "--", strlen("--"));
               multipart_hdl->boundary[strlen("--")] = 0;
               (void)strncat(multipart_hdl->boundary,
                             l_tag,
                             (size_t)(diff - strlen("--")));
            }


            /* header may have the following form : --jetty22078857gowvn0m3; charset=UTF-8 */
            /* Remove the part beyond ';' */
            if(NULL != (ptr = strchr(multipart_hdl->boundary,(int)';')))
            {
                *ptr = '\0';
            }

            DBG_PRINT_I(("built key: %s",multipart_hdl->boundary));

            multipart_hdl->is_multipart = true;

        }
        /* go to next node */
        l_header_cursor = l_header_cursor->next;

    }

    end:
    return ret_status;
}



SYSTEM_STATUS HTTP_SAC_Internal_ValidateTagAndAppend(char *buffer,
                                                     SYSTEMUTIL_DLIST_ListNode_t * current_node,
                                                     HTTP_SAC_Multipart_t * multipart_hdl,
                                                     int *buf_offset)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    HTTP_SAC_Multipart_Data_t *l_data = NULL;
    int l_ret_boundary = 0, l_ret_chunks = 0;
    int l_remaining_str_length = 0;
    char * l_cleaning_part = NULL;
    char l_new_boundary_tag[75]="", l_end_of_chunk_tag[77]="";
    uint32_t temp = 0U;
    SYSTEMUTIL_DLIST_ListNode_t l_new_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    DBG_DECLARE(("HTTP_SAC_Internal_ValidateTagAndAppend"));

    (void)buffer;

    /* one boundary but two keys to find : "--boundary\r\n" and "--boundary--\r\n" */
    (void)strncat(l_new_boundary_tag, "\r\n",strlen("\r\n"));
    (void)strncat(l_new_boundary_tag, multipart_hdl->boundary,strlen(multipart_hdl->boundary));
    (void)strncat(l_new_boundary_tag, "\r\n",strlen("\r\n"));

    (void)strncat(l_end_of_chunk_tag, "\r\n",strlen("\r\n"));
    (void)strncat(l_end_of_chunk_tag, multipart_hdl->boundary,strlen(multipart_hdl->boundary));
    (void)strncat(l_end_of_chunk_tag, "--\r\n",strlen("--\r\n"));

    l_data = SYSTEMUTIL_DLIST_NodeGet(*current_node);
    if(l_data == NULL)
    {
        DBG_PRINT_W(("empty data in node %#x", *current_node));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
        goto end;
    }

    l_remaining_str_length = (int)strlen(l_end_of_chunk_tag);
    l_remaining_str_length -= (int)multipart_hdl->tag_offset;

    /* search for truncated "end_of_chunks" tag in new buffer */
    temp = multipart_hdl->tag_offset;
    l_ret_chunks = strncmp(buffer,
                           l_end_of_chunk_tag + temp,
                           (size_t)l_remaining_str_length);

    if(l_ret_chunks != 0)
    {
        l_remaining_str_length = (int)strlen(l_new_boundary_tag);
        l_remaining_str_length -= (int)multipart_hdl->tag_offset;
    }

    /* search for truncated "new boundary" tag in new buffer */
    temp = multipart_hdl->tag_offset;

    l_ret_boundary = strncmp(buffer,
                             (const char *)(l_new_boundary_tag + temp),
                             (size_t)l_remaining_str_length);

    if( (l_ret_boundary == 0)
            || (l_ret_chunks == 0) )
    {
        int l_to_remove_offset = (int)multipart_hdl->tag_offset;

        /* 'tricky case': boundary is also cut in 2 pieces in the storage buffer */
        if( ( (l_data->nb_buffer_parts - 1U) * HTTP_SAC_BUFFER_SIZE)  >= ( (size_t)(l_data->buffer_offset - (size_t)l_to_remove_offset)) )
        {
            /* remove the last buffer */
            ret_status = HTTP_SAC_Internal_RemoveLastBufferPart(l_data);
            if(ret_status != HTTP_API_E_OK)
            {
                /* ade : see what we can do  */
            }

            l_to_remove_offset -= (int)l_data->buffer_offset;
            temp = (uint32_t)(l_data->nb_buffer_parts - 1U);
            temp *= HTTP_SAC_BUFFER_SIZE;
            l_to_remove_offset -= (int)temp;
        }

        /* retrieve the buffer of the current node and clean it from the 'truncated tag' */
        /* for example: current node ends with "--bounda" or current buffer begins with "ry" */
        temp = (uint32_t)(l_data->buffer_len[l_data->nb_buffer_parts - 1U] - (uint32_t)l_to_remove_offset);

        l_cleaning_part = (char *)(l_data->buffer[(l_data->nb_buffer_parts - 1U)] + temp);

        memset(l_cleaning_part, 0, (size_t)l_to_remove_offset);
        l_data->buffer_len[l_data->nb_buffer_parts - 1U] -= (size_t)l_to_remove_offset;

        /* refresh "body part" size */
        l_data->buffer_offset -= multipart_hdl->tag_offset;
        l_data->is_complete = true;

        /* new boundary found, append a new node */
        if(l_ret_boundary == 0)
        {
            /* there is another "body part" to parse */
            l_new_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

            /* append a new node in the DLIST */
            l_new_node = HTTP_SAC_Internal_InsertNode(multipart_hdl->body_part_list);
            if(l_new_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                DBG_PRINT_E(("cannot insert a new 'bodypart' node in %#x list", multipart_hdl->body_part_list));
                ret_status = HTTP_API_E_INTERNAL_ERROR;
            }

            *buf_offset = l_remaining_str_length;

            /* Update the current node */
            *current_node = l_new_node;
        }
        else
        {
            /* end-of-chunks found => end of data */
            *buf_offset = 0;
        }
    }

    /* all cases, reset the values that concerns 'truncated tags' */
    multipart_hdl->tag_offset = 0U;
    multipart_hdl->truncated_tag = false;

    end:
    return ret_status;
}

SYSTEMUTIL_DLIST_ListNode_t HTTP_SAC_Internal_InsertNode(SYSTEMUTIL_DLIST_List_t body_part_list)
{
    SYSTEMUTIL_DLIST_ListNode_t l_new_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_SAC_Multipart_Data_t *l_data = NULL;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    bool l_result = false;

    DBG_DECLARE(("HTTP_SAC_Internal_InsertNode"));

    /* check if DLIST is full */
    l_status = SYSTEMUTIL_DLIST_IsFull(body_part_list, &l_result);
    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        DBG_PRINT_W(("'bodypart' list is full, failed with %#x",l_status));
    }
    else if(l_result == true)
    {
        DBG_PRINT_W(("can't add another 'bodypart' node in the list, list is full!"));
    }
    else if(NULL == (l_data = (HTTP_SAC_Multipart_Data_t*)prvHTTP_MEMMAN_Calloc( 1U, sizeof(HTTP_SAC_Multipart_Data_t))))
    {
        DBG_PRINT_E(("can't allocate memory for a bodypart node"));
    }
    else if(HTTP_API_E_OK != (l_status = HTTP_SAC_Internal_AddBufferPart(l_data)))
    {
        DBG_PRINT_E(("can't add a buffer part in data %#x, failed with %#x", l_data, l_status));
    }
    else if(SYSTEMUTIL_STATUS_OK != (l_status = SYSTEMUTIL_DLIST_NodeCreate( &l_new_node, gHTTP_SUCtx, (void *)l_data)))
    {
        DBG_PRINT_E(("can't allocate memory for 'bodypart' node, returned %#x", l_status));
    }
    else if(SYSTEMUTIL_STATUS_OK != (l_status = SYSTEMUTIL_DLIST_Append( body_part_list, l_new_node)))
    {
        DBG_PRINT_E(("can't append a 'bodypart' node in the list, returned %#x", l_status));
    }
    else
    {
       l_status = SYSTEMUTIL_STATUS_OK; /* For quality */
    }

    if(l_status != SYSTEMUTIL_STATUS_OK)
    {
        (void)SYSTEMUTIL_DLIST_Contains( body_part_list,l_new_node,&l_result);
        if(l_result == true)
        {
            (void)SYSTEMUTIL_DLIST_Remove( body_part_list,l_new_node);
        }
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_new_node)
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_new_node);
            l_new_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }
        if(l_data != NULL)
        {
            prvHTTP_MEMMAN_Free(l_data);
            l_data = NULL;
        }
    }

    return l_new_node;
}

SYSTEM_STATUS HTTP_SAC_Internal_GetParts(char *buffer,
                                         size_t buffer_size,
                                         HTTP_SAC_Multipart_t * multipart_hdl)
{
    SYSTEMUTIL_DLIST_ListNode_t l_active_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    int l_curr_buff_offset = -1;
    SYSTEM_STATUS l_ret = HTTP_API_E_OK;
    int l_end_of_chunks = 0;
    size_t l_packetSize = buffer_size;
    uint8_t *l_end_of_tag_cursor = NULL;
    int l_length = 0;
    size_t l_untreated_buf_length = buffer_size;
    size_t l_size_to_check = 0U;
    uint32_t temp = 0U;
    uint8_t * l_cursor = (uint8_t *)buffer;
    bool isNotInitiated = false;

    DBG_ENTER(("HTTP_SAC_Internal_GetParts"));

    /* retrieve last valid node */
    l_active_node = SYSTEMUTIL_DLIST_Last(multipart_hdl->body_part_list);
    if(l_active_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        /* on this case, need to find if there is a truncated tag */
        if(multipart_hdl->truncated_tag == true)
        {
            /* truncated tag, check if end-of-tag is in the current buffer */
            /* and append a new node if necessary */
            l_ret = HTTP_SAC_Internal_ValidateTagAndAppend((char *)l_cursor,
                                                           &l_active_node,
                                                           multipart_hdl,
                                                           &l_curr_buff_offset);
            if(l_ret != HTTP_API_E_OK)
            {
                DBG_PRINT_E(("can't validate the truncated tag, failed with %#x ", l_ret));
            }

            if(l_curr_buff_offset == 0)
            {
                /* found the "end-of-chunk" tag in the beginning of current buffer */
                l_end_of_chunks = 1;
            }
            else if(-1 != l_curr_buff_offset)/* new boundary found ! */
            {
                /* update the cursor to point on the beginning of new chunk */
                /* ex: new buffer is "-boundary\r\n ..." => the cursor needs to be moved just after "\r\n" */
                l_cursor += l_curr_buff_offset;
                l_untreated_buf_length -= (size_t)l_curr_buff_offset;
            }
            else
            {
                /* Do nothing */
            }
        }
    }
    else /* no valid node yet, create one empty node */
    {
        l_active_node = HTTP_SAC_Internal_InsertNode(multipart_hdl->body_part_list);
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == l_active_node)
        {
            DBG_PRINT_E(("can't insert a new 'bodypart' node in %#x list ", multipart_hdl->body_part_list));
        }
        isNotInitiated = true;
    }

    /* loop until the end of buffer or end-of-chunks is reached */
    while( (l_cursor < ((uint8_t *)buffer + l_packetSize)) && (l_end_of_chunks == 0) )
    {
        if(NULL != (l_end_of_tag_cursor = (uint8_t *)HTTP_SAC_Internal_FindNewBoundaryTag((char *)l_cursor,
                                                                                          l_untreated_buf_length,
                                                                                          multipart_hdl->boundary,
                                                                                          strlen(multipart_hdl->boundary))))
        {
            DBG_PRINT_I(("New boundary found at %#x", l_end_of_tag_cursor));

            /* copy from "cursor" to "l_end_of_tag_cursor" in the current node */
            l_length = (l_end_of_tag_cursor - l_cursor);
            if(false == isNotInitiated)
            {
                /* fills in current node with proper data and complete the current node */
                l_ret = HTTP_SAC_Internal_CompleteCurrentNode((char *)l_cursor,
                                                              (size_t)l_length,
                                                              l_active_node,
                                                              true);
                if(l_ret != HTTP_API_E_OK)
                {
                    DBG_PRINT_E(("can't append string in the buffer of node %#x, failed with %#x ", l_active_node, l_ret));
                }

                /* append a new empty node */
                l_active_node = HTTP_SAC_Internal_InsertNode(multipart_hdl->body_part_list);
                if(l_active_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    DBG_PRINT_E(("can't insert node in %#x list", multipart_hdl->body_part_list));
                }

            }
            temp = (l_end_of_tag_cursor - l_cursor);
            l_untreated_buf_length -= (size_t)temp;

            /* update cursor */
            temp = (uint32_t)(2U*strlen("\r\n"));
            temp += (uint32_t)strlen((const char *)(multipart_hdl->boundary));
            l_cursor = l_end_of_tag_cursor + temp;

            temp = (l_cursor - l_end_of_tag_cursor);
            l_untreated_buf_length -= (size_t)temp;

        }
        /* found the end of chunks tag*/
        else if(NULL != (l_end_of_tag_cursor = (uint8_t *)HTTP_SAC_Internal_FindEndOfChunksTag((char *)l_cursor,
                                                                                               l_untreated_buf_length,
                                                                                               multipart_hdl->boundary,
                                                                                               strlen((const char *)(multipart_hdl->boundary)))))
        {
            DBG_PRINT_I(("found end-of-chunk tag at %#x", l_end_of_tag_cursor));

            /* copy from "cursor" to "l_end_of_tag_cursor" in the current node */
            l_length = (l_end_of_tag_cursor - l_cursor);
            if(false == isNotInitiated)
            {
                /* fills in current node with proper data and complete the current node */
                l_ret = HTTP_SAC_Internal_CompleteCurrentNode((char *)l_cursor,
                                                              (size_t)l_length,
                                                              l_active_node,
                                                              true);
                if(l_ret != HTTP_API_E_OK)
                {
                    DBG_PRINT_E(("can't append string in the buffer of node %#x, failed with %#x ", l_active_node, l_ret));
                }
            }
            /* update cursor */
            temp = (uint32_t)(2U*strlen("--\r\n"));
            temp += (uint32_t)strlen(multipart_hdl->boundary);
            l_cursor = l_end_of_tag_cursor + temp;
            l_end_of_chunks = 1;
        }
        else
        {
            DBG_PRINT_I(("Usual copy"));

            /* copy from "cursor" to end-of-buffer */
            l_length = (int)l_untreated_buf_length;

            /* copy the remaining bytes in the current buffer */
            l_ret = HTTP_SAC_Internal_CompleteCurrentNode((char *)l_cursor,
                                                          (size_t)l_length,
                                                          l_active_node,
                                                          false);
            if(l_ret != HTTP_API_E_OK)
            {
                DBG_PRINT_E(("can't append string in the buffer of node %#x, failed with %#x ", l_active_node, l_ret));
            }

            /* update cursor */
            l_cursor = (uint8_t *)buffer + l_packetSize;
        }
        isNotInitiated = false;
    }

    /* handle possible truncated tags */
    if(l_end_of_chunks == 0)
    {
        l_size_to_check = strlen("\r\n") + strlen(multipart_hdl->boundary) + strlen("--\r\n");

        /* put the cursor in the current cURL buffer at bufferLength - strlen(key) */
        if(l_packetSize >= l_size_to_check)
        {
            temp = (uint32_t)(l_packetSize - l_size_to_check);
        }
        else
        {
            temp = 0U;
        }
        l_cursor = (uint8_t *)buffer + temp;

        l_ret = HTTP_SAC_Internal_RetrieveTruncatedTags((char *)l_cursor,
                                                        l_packetSize,
                                                        l_size_to_check,
                                                        multipart_hdl,
                                                        l_active_node);
        if(l_ret != HTTP_API_E_OK)
        {
            DBG_PRINT_E(("can't retrieve truncated tags in node %#x, failed with %#x ", l_active_node, l_ret));
        }
    }

    DBG_RETURN(("HTTP_SAC_Internal_GetParts"), l_ret);
}

/*
 * We assume here that the first buffer in the multipart is large enough to contains all the part headers.
 * We also assume that there always be at least one part header.
 */
SYSTEM_STATUS HTTP_SAC_Internal_PreparePart(HTTP_SAC_Multipart_Data_t * multipart_data,
                                            char * boundary,
                                            char * status_header)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    char header[HTTP_SAC_MULTIPART_HEADER_SIZE]="";
    uint8_t * cursor = NULL;
    uint8_t * end_header = NULL;
    uint8_t * end_single_header = (uint8_t *)0xBEEF;
    size_t single_header_len = 0U;
    uint32_t count = 0U;
    uint8_t * temp = NULL;
    size_t len = 0U;
    int i = 0;

    DBG_ENTER(("HTTP_SAC_Internal_PreparePart"));
    DBG_PRINT_PARAMS(("status_header : %s",status_header));

    (void)boundary;
    (void)status_header;
    (void)i;

#if defined DEBUG || defined RELEASE_DBG
    DBG_PRINT_I(("nb_part : %d",multipart_data->nb_buffer_parts));
    for(i = 0; i < (int)(multipart_data->nb_buffer_parts); i++)
    {
        DBG_PRINT_I(("buffer[%d] : %#x",i,multipart_data->buffer[i]));
        DBG_PRINT_I(("buffer_len[%d] : %d",i,multipart_data->buffer_len[i]));
    }
#endif
#if 0 /* For debugging purposes */
    for(i = 0U; i < multipart_data->nb_buffer_parts; i++)
    {
        int u = 0;
        unsigned char * ptr = multipart_data->buffer[i];
        printf("buffer[%d] (%u): \n",i,multipart_data->buffer_len[i]);
        for(u = 0; u < multipart_data->buffer_len[i]; u++)
        {
            printf("%02x ",*ptr);
            ptr += sizeof(char);
        }
        printf("\r\n");
    }
#endif

    if(NULL == (end_header = (uint8_t *)NDS_HTTP_memmem((char *)(multipart_data->buffer[0]),HTTP_SAC_BUFFER_SIZE, "\r\n\r\n", strlen("\r\n\r\n"))))
    {
        DBG_PRINT_E(("No header end found"));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
        end_header = end_header + 4U;
        /* Build a Slist of part headers for decryption */
        cursor = multipart_data->buffer[0];

        /* Add the http status error code header to the list*/
        multipart_data->HeaderList = HTTP_API_SlistAppend(multipart_data->HeaderList,
                                                          status_header);
        if(NULL == multipart_data->HeaderList)
        {
            DBG_PRINT_E(("HTTP_API_SlistAppend failed"));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }

        while( (cursor < end_header) && (end_single_header != NULL))
        {
            /* Find the end of the single part header */
            if(NULL != (end_single_header = (uint8_t *)NDS_HTTP_memmem((char *)cursor,(end_header - cursor), "\r\n", strlen("\r\n"))))
            {
                end_single_header++;
                end_single_header++;  /* \r\n */

                single_header_len = (end_single_header - cursor);

                memset(header,0, sizeof(header));
                (void)strncat(header,(const char *)cursor,single_header_len);

                multipart_data->HeaderList = HTTP_API_SlistAppend(multipart_data->HeaderList,
                                                                  header);
                if(NULL == multipart_data->HeaderList)
                {
                    DBG_PRINT_E(("HTTP_API_SlistAppend failed"));
                    ret_status = HTTP_API_E_INTERNAL_ERROR;
                    break;
                }

                /* update the cursor */
                cursor += single_header_len;
            }
        }

        cursor = end_header;

        /* Calloc */
        multipart_data->data_len_array = prvHTTP_MEMMAN_Calloc(multipart_data->nb_buffer_parts,sizeof(uint32_t));
        if(NULL == multipart_data->data_len_array)
        {
            DBG_PRINT_E(("prvHTTP_MEMMAN_Calloc failed"));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
        else if(NULL == (multipart_data->data_array = prvHTTP_MEMMAN_Calloc(1U,multipart_data->nb_buffer_parts * sizeof(uint8_t *)) ))
        {
            DBG_PRINT_E(("prvHTTP_MEMMAN_Calloc failed"));
            ret_status = HTTP_API_E_INTERNAL_ERROR;
        }
        else
        {
            /* Save the beginning of data for decryption */
            /* First buffer processing */
            multipart_data->data_array[0] = cursor;
            if(1U == multipart_data->nb_buffer_parts)
            {
                temp = (uint8_t *)(multipart_data->buffer[0] + multipart_data->buffer_offset);
                len = (temp - cursor);
                multipart_data->data_len_array[0] = (uint32_t)len;
            }
            else
            {
                temp = (uint8_t *)(multipart_data->buffer[0] + HTTP_SAC_BUFFER_SIZE);
                len = (temp - cursor);
                multipart_data->data_len_array[0] = (uint32_t)len;
            }

            len = multipart_data->nb_buffer_parts;
            for(count = 1U; count < len ; count++)
            {
                multipart_data->data_array[count] = multipart_data->buffer[count];
                multipart_data->data_len_array[count] = multipart_data->buffer_len[count];
            }
        }
    }

    DBG_RETURN(("HTTP_SAC_Internal_PreparePart"), ret_status);
}

int32_t HTTP_SAC_SU_MatchIsDecrypting(const void *data,
                                      const void *key)
{
    int32_t l_ret = -1;
    HTTP_SAC_Multipart_Data_t * multipart_data_data = (HTTP_SAC_Multipart_Data_t *)data;
    HTTP_SAC_Multipart_Data_t * multipart_data_key = (HTTP_SAC_Multipart_Data_t *)key;

    /* Is decrypting ?*/
    if(multipart_data_data->is_decrypting == multipart_data_key->is_decrypting)
    {
        l_ret = 0;
    }

    return l_ret;
}

#ifdef DEBUG
void HTTP_SAC_Multipart_Display(HTTP_SAC_Multipart_t * multipart_hdl)
{
    uint32_t count = 0U;
    uint32_t l_index = 0U;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t l_next = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_SAC_Multipart_Data_t * multipart_data = NULL;
    HTTP_API_Slist_t * SlistNext = NULL;

    DBG_ENTER(("HTTP_SAC_Multipart_Display"));
    DBG_PRINT_PARAMS(("multipart_hdl (%p)",multipart_hdl));

    if(NULL != multipart_hdl)
    {
        /* multipart_hdl */
        DBG_PRINT_I(("multipart_hdl->is_multipart : %d",multipart_hdl->is_multipart));
        DBG_PRINT_I(("multipart_hdl->body_part_list (%p)",multipart_hdl->body_part_list));

        if(NULL != multipart_hdl->boundary)
        {
            DBG_PRINT_I(("multipart_hdl->boundary : %s",multipart_hdl->boundary));
        }

        DBG_PRINT_I(("multipart_hdl->truncated_tag : %d",multipart_hdl->truncated_tag));
        DBG_PRINT_I(("multipart_hdl->tag_offset : %u",multipart_hdl->tag_offset));

        /* body_part_list */
        if(NULL != multipart_hdl->body_part_list)
        {
            (void)SYSTEMUTIL_DLIST_Count(multipart_hdl->body_part_list,
                                         (SYSTEMUTIL_DLIST_Count_t *)&count);
            if(0U != count)
            {
                l_node = SYSTEMUTIL_DLIST_First(multipart_hdl->body_part_list);
                l_next = l_node;
                while(l_next != NULL)
                {
                    multipart_data = SYSTEMUTIL_DLIST_NodeGet(l_next);
                    DBG_PRINT_I(("##########################################"));
                    DBG_PRINT_I(("multipart_data (%p)",multipart_data));
                    if(NULL != multipart_data)
                    {
                        DBG_PRINT_I(("multipart_data->is_complete : %d",multipart_data->is_complete));
                        DBG_PRINT_I(("multipart_data->buffer_offset : %u",multipart_data->buffer_offset));
                        DBG_PRINT_I(("multipart_data->buffer (%p)",multipart_data->buffer));
                        DBG_PRINT_I(("multipart_data->nb_buffer_parts : %u",multipart_data->nb_buffer_parts));

                        if(NULL != multipart_data->buffer)
                        {
                            for(l_index = 0U; l_index < multipart_data->nb_buffer_parts; l_index ++)
                            {
                                DBG_PRINT_I(("multipart_data->buffer[%i] (%p)",l_index,multipart_data->buffer[l_index]));
                            }
                        }

                        DBG_PRINT_I(("multipart_data->HeaderList (%p)",multipart_data->HeaderList));

                        SlistNext = multipart_data->HeaderList;
                        while(SlistNext != NULL)
                        {
                            DBG_PRINT_I(("multipart_data->HeaderList entry : %s",SlistNext->data));
                            SlistNext = SlistNext->next;
                        }

                        DBG_PRINT_I(("multipart_data->data_array (%p)",multipart_data->data_array));

                        if(NULL != multipart_data->data_array)
                        {
                            for(l_index = 0U; l_index < multipart_data->nb_buffer_parts; l_index ++)
                            {
                                DBG_PRINT_I(("multipart_data->data_array[%i] (%p)",l_index,multipart_data->data_array[l_index]));
                            }
                        }

                        DBG_PRINT_I(("multipart_data->data_len_array (%p)",multipart_data->data_len_array));

                        if(NULL != multipart_data->data_len_array)
                        {
                            for(l_index = 0U; l_index < multipart_data->nb_buffer_parts; l_index ++)
                            {
                                DBG_PRINT_I(("multipart_data->data_len_array[%i] : %u",l_index,multipart_data->data_len_array[l_index]));
                            }
                        }
                    }

                    l_next = SYSTEMUTIL_DLIST_Next(multipart_hdl->body_part_list,
                                                   l_next);
                }
            }
        }
    }
}
#endif

/********************************************************************************/
