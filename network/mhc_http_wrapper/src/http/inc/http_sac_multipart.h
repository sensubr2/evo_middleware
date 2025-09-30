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

#ifndef _HTTP_SAC_MULTIPART_H_
#define _HTTP_SAC_MULTIPART_H_

#include <string.h>
#include <stdbool.h>
#include <http_api.h>
#include <systemutil_dlist.h>
#include <system_common.h>

#define HTTP_SAC_MULTIPART_HEADER_SIZE        1024U
#define HTTP_SAC_BUFFER_SIZE                 51200U
#define HTTP_SAC_MAX_MULTIPART_BODY_PART        15U     /* max number of "body parts" to handle in a cycle */

extern SYSTEMUTIL_CTX_Context gHTTP_SUCtx;
extern void *NDS_HTTP_memchr (const void *s, int c, size_t n);

/* data structure for each 'body part' of a multipart session*/
typedef struct _HTTP_SAC_Multipart_Data_t
{
      bool is_complete;                            /* */
      bool is_decrypting;
      size_t buffer_offset;                        /* */
      uint8_t * buffer[HTTP_SAC_MAX_MULTIPART_BODY_PART];
      size_t buffer_len[HTTP_SAC_MAX_MULTIPART_BODY_PART];
      size_t nb_buffer_parts;
      HTTP_API_Slist_t * HeaderList;
      uint8_t ** data_array;
      uint32_t * data_len_array;

}HTTP_SAC_Multipart_Data_t;

/* structure to handle each 'body part' */
typedef struct _HTTP_SAC_Multipart_t
{
      bool is_multipart;                          /* 0 when it is not multipart, 1 when it is multipart */
      SYSTEMUTIL_DLIST_List_t body_part_list;
      char * boundary;                           /* boundary retrieved in the headers if multipart is activated */
      bool truncated_tag;                        /* */
      size_t tag_offset;                         /* */

}HTTP_SAC_Multipart_t;


SYSTEM_STATUS HTTP_SAC_Internal_RetrieveTruncatedTags(char *cursor,
                                                      size_t cursor_size,
                                                      size_t size_to_check,
                                                      HTTP_SAC_Multipart_t * multipart_hdl,
                                                      SYSTEMUTIL_DLIST_ListNode_t l_active_node);

char * HTTP_SAC_Internal_FindEndOfChunksTag(char * cursor,
                                            size_t length,
                                            char * boundary,
                                            size_t boundary_length);

SYSTEM_STATUS HTTP_SAC_Internal_CompleteCurrentNode(char * cursor,
                                                    size_t length,
                                                    SYSTEMUTIL_DLIST_ListNode_t l_active_node,
                                                    bool is_completed);

char * HTTP_SAC_Internal_FindNewBoundaryTag(char * cursor,
                                            size_t length,
                                            char * boundary,
                                            size_t boundary_length);

SYSTEM_STATUS HTTP_SAC_Internal_FindMultipartActivation(HTTP_SAC_Multipart_t * multipart_hdl,
                                                        HTTP_API_Slist_t * headers);

SYSTEM_STATUS HTTP_SAC_Internal_ValidateTagAndAppend(char *buffer,
                                                     SYSTEMUTIL_DLIST_ListNode_t * current_node,
                                                     HTTP_SAC_Multipart_t * multipart_hdl,
                                                     int *buf_offset);

SYSTEMUTIL_DLIST_ListNode_t HTTP_SAC_Internal_InsertNode(SYSTEMUTIL_DLIST_List_t body_part_list);

SYSTEM_STATUS HTTP_SAC_Internal_AddBufferPart(HTTP_SAC_Multipart_Data_t * data);

SYSTEM_STATUS HTTP_SAC_Internal_RemoveLastBufferPart(HTTP_SAC_Multipart_Data_t * data);

int32_t HTTP_SAC_Internal_FindNodeFromDataCB(const void *list,
                                             const void *givenId);

SYSTEM_STATUS HTTP_SAC_Internal_DestroyNodeFromData(HTTP_SAC_Multipart_Data_t * data,
                                                    SYSTEMUTIL_DLIST_List_t body_part_list);

SYSTEM_STATUS HTTP_SAC_Internal_GetParts(char *buffer, 
                                         size_t buffer_size,
                                         HTTP_SAC_Multipart_t * multipart_hdl);

SYSTEM_STATUS HTTP_SAC_Internal_PreparePart(HTTP_SAC_Multipart_Data_t * multipart_data,
                                            char * boundary,
                                            char * status_header);

int32_t HTTP_SAC_SU_MatchIsDecrypting(const void *data,
                                      const void *key);

#ifdef DEBUG
void HTTP_SAC_Multipart_Display(HTTP_SAC_Multipart_t * multipart_hdl);
#endif

#endif /* _HTTP_SAC_MULTIPART_H_*/
