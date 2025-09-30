/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */
/*           $OpenBSD: strlcpy.c,v 1.11 2006/05/05 15:27:38 millert Exp $     */

/*
 * Copyright (c) 1998 Todd C. Miller <Todd.Miller@courtesan.com>
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

/*           $OpenBSD: strlcat.c,v 1.13 2005/08/08 08:05:37 espie Exp $        */

/*
* Copyright (c) 1998 Todd C. Miller <Todd.Miller@courtesan.com>
*
* Permission to use, copy, modify, and distribute this software for any
* purpose with or without fee is hereby granted, provided that the above
* copyright notice and this permission notice appear in all copies.
*
* THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
* WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
* MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
* ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
* WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
* ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
* OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
*/


/**************************/
/*        Include         */
/**************************/

#include <sys/socket.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include <ncm.h>
#include <ncm_server_util.h>
#include <ncm_server_memory.h>
#include "systemutil_tbx_net.h"


/***************************************************************************
 *          Structures
 ***************************************************************************/

typedef struct
{
    SYSTEM_STATUS                       status;
    void                              * user_ctx;
    ncm_server_util_list_process_func_t user_func;
} ncm_server_util_list_process_ctx_t;


/*! @brief  Context for the list comparing process. */
typedef struct
{
    SYSTEM_STATUS                       status;
    SYSTEMUTIL_DLIST_List_t             processed_list;
    SYSTEMUTIL_DLIST_List_t             watched_list;
    void                              * user_ctx;
    ncm_server_util_list_compare_process_func_t user_func;
} ncm_util_list_compare_ctx_t;


/***************************************************************************
 *          Static functions
 ***************************************************************************/




static SYSTEM_STATUS ncm_server_util_remove_node(
        SYSTEMUTIL_DLIST_List_t     * list,
        SYSTEMUTIL_DLIST_ListNode_t * node,
        bool destroy_empty_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    bool          l_list_is_empty = false;

    DIAG_DECLARE_FUNCTION("ncm_server_util_remove_node");

    l_status = SYSTEMUTIL_DLIST_Remove(
                    (*list),
                    (*node));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove the node from the list: %#x",l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = SYSTEMUTIL_DLIST_NodeDestroy((*node));
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("The node has been deleted successfully: %#x",l_status));
        *node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        l_status = NCM_STATUS_OK;
    }
    else
    {
        NCM_LOG_ERROR(("Failed to delete the node %#x: %#x", (*node), l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }


    if (destroy_empty_list)
    {
        /* Destroy the list if it is empty. */
        l_status = SYSTEMUTIL_DLIST_IsEmpty(
                    (*list),
                    &l_list_is_empty);
        if (l_status == SYSTEMUTIL_STATUS_OK)
        {
            l_status = NCM_STATUS_OK;
            if (l_list_is_empty == true)
            {
                NCM_LOG_INFO(("The list \"%#x\" is now empty so destroy it.", *list));
                l_status = SYSTEMUTIL_DLIST_Destroy(*list);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to destroy the list %#x: %#x.",
                                (*list), l_status));
                    l_status = NCM_STATUS_FAILURE;
                }
                else
                {
                    l_status = NCM_STATUS_OK;
                }
                *list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
        }
        else if (l_status != SYSTEMUTIL_STATUS_NULL_POINTER)
        {
            NCM_LOG_ERROR(("Failed to check if the list is empty: l_status: %#x.",
                    l_status));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            /* Impossible case */
            NCM_COMMON_ASSERT( false );
        }
    }

Error:
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

/*! @brief  Convert a SYSTEMUTIL status into a NCM status. */
SYSTEM_STATUS ncm_server_util_convert_systemutil_status(
        SYSTEM_STATUS systemutil_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    if (SYSTEMUTIL_STATUS_NO_MEMORY == systemutil_status)
    {
        l_status = NCM_STATUS_NO_MEMORY;
    }
    else if (!SYSTEM_STATUS_IS_OK(systemutil_status))
    {
        l_status = NCM_STATUS_FAILURE;
    }
    else {
        /* MISRA */
    }

    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/


void * ncm_server_util_thread_alloc(uint32_t size)
{
  return MEMMAN_API_AllocStaticP(NCM_SERVER_THREAD_MemoryPool, size);
}

/*  @brief POSIX-compatible deallocation function type used by all SYSTEMUTIL libraries
    @param[in] ptr pointer to the block to deallocate
 */
SYSTEM_STATUS ncm_server_util_thread_free(void *ptr)
{
  (void)MEMMAN_API_FreeStaticP(NCM_SERVER_THREAD_MemoryPool, ptr);
  return NCM_STATUS_OK;
}

void * ncm_server_util_systemutil_alloc(uint32_t size)
{
  void * l_node;
  ncm_server_alloc_systemutil(&l_node,size,"NODE LIST");
  return l_node;

}

/*  @brief POSIX-compatible deallocation function type used by all SYSTEMUTIL libraries
    @param[in] ptr pointer to the block to deallocate
 */
SYSTEM_STATUS ncm_server_util_systemutil_free(void *ptr)
{
  ncm_server_free_systemutil(&ptr,"NODE LIST");
  return NCM_STATUS_OK;
}

/*  @brief printf-compatible Message log function type used by all SYSTEMUTIL libraries
           but only takes a string argument, not a format string
    @param[in] msg address of the message buffer to print
 */
int ncm_server_util_systemutil_print_info(const char *msg)
{
  NCM_LOG_FN_ENTRY("ncm_server_util_systemutil_print_info");
  NCM_LOG_INFO(("%s", msg));
  NCM_LOG_FN_EXIT(NCM_STATUS_OK);

  return 0;
}

/*  @brief printf-compatible Error log function type used by all SYSTEMUTIL libraries
           but only takes a string argument, not a format string
    @param[in] msg address of the message buffer to print
 */
int ncm_server_util_systemutil_print_error(const char *msg)
{
  NCM_LOG_FN_ENTRY("ncm_server_util_systemutil_print_error");
  NCM_LOG_ERROR(("%s", msg));
  NCM_LOG_FN_EXIT(NCM_STATUS_OK);

  return 0;
}


bool ncm_server_util_is_inaddr_any(
        const struct sockaddr_storage *addr)
{
    bool l_is_any = false;

    switch (addr->ss_family)
    {
        case AF_INET:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            const struct sockaddr_in *l_sin = (const struct sockaddr_in *)addr;
            /*lint -restore */

            l_is_any = (l_sin->sin_addr.s_addr == INADDR_ANY);
            break;
        }
#ifdef NCM_IPv6
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            const struct sockaddr_in6 *l_sin6 = (const struct sockaddr_in6 *)addr;
            /*lint -restore */

            l_is_any = IN6_IS_ADDR_UNSPECIFIED(&(l_sin6->sin6_addr));
            break;
        }
#endif /* NCM_IPv6 */
        case 0:
        {
            /* If address has been memset to zero, do not treat this case as an error,
             * But as an unspecified address.
             */
            l_is_any = true;
            break;
        }
        default:
        {
            break;
        }
    }
    return l_is_any;
}


SYSTEM_STATUS ncm_server_util_check_sockaddr_storage(
        const struct sockaddr_storage *addr,
        bool is_inaddr_any_multicast_allowed)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    char l_addr_str[INET6_ADDRSTRLEN];
    DIAG_DECLARE_FUNCTION("ncm_server_util_check_sockaddr_storage");

    if (addr == NULL)
    {
        l_ret = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memset(l_addr_str, 0, sizeof(l_addr_str));
        switch (addr->ss_family)
        {
            case AF_INET:
            {
                const char *l_str = NULL;
                struct sockaddr_in *sin =
                    (struct sockaddr_in *)(void *)addr;

                l_str = inet_ntop((int)addr->ss_family,
                            (const void *)&(sin->sin_addr),
                            l_addr_str,
                            (socklen_t)sizeof(l_addr_str));
                if (l_str == NULL)
                {
#ifndef DIAG_RELEASE
                    char *l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
                    if (l_err_msg == NULL)
                    {
                        NCM_LOG_INFO(("ERROR: Failed to translate the address into a string char: %#lx.", errno));
                        NCM_LOG_INFO(("ERROR: Failed to allocate the error message string."));
                    }
                    else
                    {
                        memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                        (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                        NCM_LOG_INFO(("ERROR: Failed to translate the address into a string char : %s (%#lx).", l_err_msg, errno));
                        NCM_SERVER_FREE(l_err_msg);
                    }
#endif /* DIAG_RELEASE */
                    l_ret = NCM_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    if ((!is_inaddr_any_multicast_allowed) &&
                        (!ncm_common_check_sockaddr_storage(addr, (NCM_COMMON_ADDRESS_REJECT_ANY|NCM_COMMON_ADDRESS_REJECT_MULTICAST))))
                    {
                        NCM_LOG_INFO(("ERROR: The address (\"%s\") is NOT valid.", l_addr_str));
                        l_ret = NCM_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
                        NCM_LOG_INFO(("The address \"%s\" is valid.", l_addr_str));
                    }
                }
                break;
            }
#ifdef NCM_IPv6
            case AF_INET6:
            {
                const char *l_str = NULL;
                struct sockaddr_in6 *sin6 =
                    (struct sockaddr_in6 *)(void *)addr;

                l_str = inet_ntop((int)addr->ss_family,
                            (const void *)&(sin6->sin6_addr),
                            l_addr_str,
                            (socklen_t)sizeof(l_addr_str));
                if (l_str == NULL)
                {
#ifndef DIAG_RELEASE
                    char *l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
                    if (l_err_msg == NULL)
                    {
                        NCM_LOG_INFO(("ERROR: Failed to translate the address into a string char : %#lx.", errno));
                        NCM_LOG_INFO(("ERROR: Failed to allocate the error message string."));
                    }
                    else
                    {
                        memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                        (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                        NCM_LOG_INFO(("ERROR: Failed to translate the address into a string char : %s (%#lx).", l_err_msg, errno));
                        NCM_SERVER_FREE(l_err_msg);
                    }
#endif /* DIAG_RELEASE */
                    l_ret = NCM_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    if ((!is_inaddr_any_multicast_allowed) &&
                        (!ncm_common_check_sockaddr_storage(addr, (NCM_COMMON_ADDRESS_REJECT_ANY|NCM_COMMON_ADDRESS_REJECT_MULTICAST))))
                    {
                        NCM_LOG_INFO(("ERROR: The address (\"%s\") is NOT valid.", l_addr_str));
                        l_ret = NCM_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
                        NCM_LOG_INFO(("The address \"%s\" is valid.", l_addr_str));
                    }
                }
                break;
            }
#endif /* NCM_IPv6 */
            default:
            {
                NCM_LOG_INFO(("ERROR: Unsupported family: %#x.", addr->ss_family));
                l_ret = NCM_STATUS_INVALID_PARAMETER;
            }
        }
    }
    return l_ret;
}


SYSTEM_STATUS ncm_server_util_get_if_address_from_string(
        const char *string,
        NCM_IF_Address_t *address)
{
    char                *l_p_str = NULL;
    size_t               l_addr_str_size = INET6_ADDRSTRLEN + strlen("99") + 1;
    char                 l_addr[INET6_ADDRSTRLEN + 3U /* strlen("99\n") */] = "";
    int                  l_ret = -1;
    /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
    struct sockaddr_in  *l_sin = (struct sockaddr_in *)&address->address;
    struct sockaddr_in6 *l_sin6 = (struct sockaddr_in6 *)&address->address;
    /*lint -restore */
    SYSTEM_STATUS        l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_util_get_if_address_from_string");

    NCM_COMMON_ASSERT(NULL != string);
    NCM_COMMON_ASSERT(NULL != address);

    strncpy(l_addr, string, l_addr_str_size);
    memset(address, 0, sizeof(*address));

    if('\0' == *l_addr)
    {
        NCM_LOG_INFO(("String is empty"));
    }
    else
    {
        l_p_str = strstr(l_addr, "/");
        if (NULL != l_p_str)
        {
            *l_p_str = '\0';
            address->prefixLength = atoi(++l_p_str);
        }
        l_ret = inet_pton(AF_INET, l_addr, &(l_sin->sin_addr));
        if(l_ret > 0)
        {
            l_sin->sin_family = (sa_family_t)AF_INET;
        }
        else if (l_ret == 0)
        {
            memset(&(address->address), 0, sizeof(address->address));
            l_ret = inet_pton(AF_INET6, l_addr, &(l_sin6->sin6_addr));
            if(l_ret > 0)
            {
                l_sin->sin_family = (sa_family_t)AF_INET6;
            }
            else if (l_ret == 0)
            {
                NCM_LOG_ERROR(("Unknown family protocol of the interface address \"%s\".", l_addr));
                l_status = NCM_STATUS_INVALID_PARAMETER;
            }
            else
            {
                NCM_COMMON_PRINT_ERRNO();
                NCM_LOG_ERROR(("Fail to translate the IPv6 interface address \"%s\".",
                            l_addr));
                l_status = NCM_STATUS_INVALID_PARAMETER;
            }
        }
        else
        {
            NCM_COMMON_PRINT_ERRNO();
            NCM_LOG_ERROR(("Failed to translate the IPv4 interface address \"%s\".",
                            l_addr));
            l_status = NCM_STATUS_INVALID_PARAMETER;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Functions - String tools
 ***************************************************************************/

size_t ncm_strlcpy(char *dst, const char *src, size_t siz)
{
    char *d = dst;
    const char *s = src;
    size_t n = siz;

    /* Copy as many bytes as will fit */
    if (n != 0) {
        while (--n != 0) {
            if ((*d++ = *s++) == '\0')
                break;
        }
    }

    /* Not enough room in dst, add NUL and traverse rest of src */
    if (n == 0) {
        if (siz != 0)
            *d = '\0';      /* NUL-terminate dst */
        while (*s++)
            ;
    }

    return(s - src - 1);    /* count does not include NUL */
}


size_t ncm_strlcat(char *dst, const char *src, size_t siz)
{
    char *d = dst;
    const char *s = src;
    size_t n = siz;
    size_t dlen;

    /* Find the end of dst and adjust bytes left but don't go past end */
    while (n-- != 0 && *d != '\0')
        d++;
    dlen = d - dst;
    n = siz - dlen;

    if (n == 0)
        return(dlen + strlen(s));
    while (*s != '\0') {
        if (n != 1) {
            *d++ = *s;
            n--;
        }
        s++;
    }
    *d = '\0';

    return(dlen + (s - src));   /* count does not include NUL */
}


/*! @brief  This function convert 2 hexa char into the correspondig byte. */
static uint8_t ncm_atoh(const char* hexa_str)
{
    uint32_t l_hex_val = 0U;

    (void)sscanf(hexa_str, "%02x", &l_hex_val);
    return (uint8_t)l_hex_val;
}

static SYSTEM_STATUS _ncm_hexa_str_to_bin_token(uint8_t * buf, uint32_t * buf_size, const char * hexa_str, const char * token)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_i = 0U, l_buf_size = *buf_size;

    *buf_size = 0U;

    while (l_i < l_buf_size)
    {
        if (token != NULL) {
            if (*hexa_str == *token) {
                hexa_str++;
            }
        }
        if ((*hexa_str == '\0') || (*hexa_str == '\n')) {
            break;
        }
        /* Check whether it's a correct HEXA code. */
        if(!IS_HEXA_CHAR(*hexa_str) || !IS_HEXA_CHAR(*(hexa_str+1))) {
            l_status = NCM_STATUS_INVALID_PARAMETER;
            break;
        }
        buf[l_i] = ncm_atoh(hexa_str);
        (*buf_size)++;

        /* Next byte... */
        hexa_str += 2;
        l_i++;
    }
    return l_status;
}

SYSTEM_STATUS ncm_hexa_str_to_bin(uint8_t * buf, uint32_t * buf_size, const char * hexa_str)
{
    return _ncm_hexa_str_to_bin_token(buf, buf_size, hexa_str, NULL);
}

SYSTEM_STATUS ncm_hexa_str_to_bin_token(uint8_t * buf, uint32_t * buf_size, const char * hexa_str, char token)
{
    return _ncm_hexa_str_to_bin_token(buf, buf_size, hexa_str, &token);
}

SYSTEM_STATUS ncm_bin_to_hexa_str(char * hexa_str, uint32_t str_size, const uint8_t * buf, uint32_t buf_size )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_i = 0U;

    for (l_i = 0U; l_i < buf_size; l_i++)
    {
        snprintf(&hexa_str[l_i*2U], str_size, "%02X", buf[l_i]);
        str_size -= 2U;
    }

    return l_status;
}


const char * ncm_mac_to_string(const uint8_t * mac)
{
    static char s_mac_str[12 + 6];   /* 12 bytes for the MAC, plus 6 bytes for the token and the \0. */

    snprintf(s_mac_str, sizeof(s_mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
            mac[0U], mac[1U], mac[2U], mac[3U], mac[4U], mac[5U]);
    return s_mac_str;
}


/***************************************************************************
 *          Functions - Lists
 ***************************************************************************/

SYSTEM_STATUS ncm_server_util_create_and_append_to_list(
        SYSTEMUTIL_CTX_Context  ctx,
        SYSTEMUTIL_DLIST_List_t *list,
        void *data)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    NCM_LOG_FN_ENTRY("ncm_server_util_create_and_append_to_list");

    if (list == NULL)
    {
        NCM_LOG_ERROR(("list pointer is NULL."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        if (*list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            l_status = SYSTEMUTIL_DLIST_Create(
                    list,
                    ctx,
                    SYSTEMUTIL_DLIST_COUNT_T_MAX);
        }
        else
        {
            /* Nothing to do */
        }
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create the list: %#lx.",
                        l_status));
        }
        else
        {
            /* Create the node associated to the interface */
            l_status = SYSTEMUTIL_DLIST_NodeCreate(&l_node,
                    ctx,
                    data);
        }
        if (l_status == SYSTEMUTIL_STATUS_OK)
        {
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Allocated DList node (sizeof(struct SYSTEMUTIL_DLIST_ListNodeTag)=%u) at address %#x.",
                    sizeof(struct SYSTEMUTIL_DLIST_ListNodeTag),
                    l_node));
#endif
            /*
             * Add at the end of the list
             * the node associated to the interface
             */
            l_status = SYSTEMUTIL_DLIST_Append(
                    *list,
                    l_node);
        }
        if (l_status != SYSTEMUTIL_STATUS_OK)
        {
            SYSTEM_STATUS l_ret;
            NCM_LOG_ERROR(("Can't create or append to the list."));
            NCM_LOG_ERROR(("The returned value is %#x.",
                        l_status));
            NCM_LOG_ERROR(("Destroy the node."));
            l_ret = SYSTEMUTIL_DLIST_NodeDestroy(l_node);
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_ERROR(("Fail to destroy the node %#x: %#x.", l_node, l_ret));
            }
            l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            l_status = ncm_server_util_convert_systemutil_status(l_status);
        }
        else
        {
            l_status = NCM_STATUS_OK;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_util_destroy_empty_list (SYSTEMUTIL_DLIST_List_t *list)
{
    SYSTEM_STATUS l_result = NCM_STATUS_OK;
    bool          l_is_empty = false;

    NCM_LOG_FN_ENTRY("ncm_server_util_destroy_empty_list");

    l_result = SYSTEMUTIL_DLIST_IsEmpty(
                *list, &l_is_empty);

    if (l_result == SYSTEMUTIL_STATUS_NULL_POINTER)
    {
        NCM_LOG_WARN(("The list has been destroyed."));
        l_result = NCM_STATUS_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_result))
    {
        NCM_LOG_ERROR(("Failed to retrieve the existence "
                        "of at less one element in the "
                        "list: %#lx.", l_result));
        l_result = NCM_STATUS_FAILURE;
    }
    else
    {
        if (l_is_empty)
        {
            l_result = SYSTEMUTIL_DLIST_Destroy(*list);

            if (!SYSTEM_STATUS_IS_OK(l_result))
            {
                NCM_LOG_ERROR(("Failed to destroy the list: %#lx.",
                            l_result));
                l_result = NCM_STATUS_FAILURE;
            }
            else
            {
                *list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                l_result = NCM_STATUS_OK;
            }
        }
        else
        {
            l_result = NCM_STATUS_OK;
        }
    }
    NCM_LOG_FN_EXIT(l_result);
    return l_result;
}

/*!
 * @brief
 *  Free all data contained in each nodes of the given list.
 *  Then destroy each nodes and at last destroy the list.
 *
 * @param[in] list List to destroy
 * @param[in] processFunction Function to free all data of each nodes.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE
 */
SYSTEM_STATUS ncm_server_util_free_and_destroy_list(
        SYSTEMUTIL_DLIST_List_t * list,
        MEMMAN_API_Allocator    * allocator,
        SYSTEMUTIL_DLIST_ProcessFunc_t processFunction)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_util_free_and_destroy_list");

    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != *list)
    {
        l_ret = SYSTEMUTIL_DLIST_Process(*list, allocator, processFunction);
        if (l_ret == SYSTEMUTIL_STATUS_OK)
        {
            l_ret = SYSTEMUTIL_DLIST_DestroyNodes(*list);
        }
        else
        {
            NCM_LOG_ERROR(("Can't free the data contained "
                     "in all nodes of the list: %#x is returned.",
                    l_ret));
        }
        if (l_ret == SYSTEMUTIL_STATUS_OK)
        {
            l_ret = SYSTEMUTIL_DLIST_Destroy(*list);
        }
        else
        {
            NCM_LOG_ERROR(("Can't destroy all nodes of the list: "
                     "%#x is returned.",
                    l_ret));
        }
        if (l_ret == SYSTEMUTIL_STATUS_OK)
        {
            l_ret = NCM_STATUS_OK;
            *list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        }
        else
        {
            NCM_LOG_ERROR(("Can't destroy the list: "
                     "%#x is returned.",
                    l_ret));
            l_ret = NCM_STATUS_FAILURE;
        }
    }
    else
    {
        NCM_LOG_INFO(("No list to free and to destroy."));
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

SYSTEM_STATUS ncm_server_util_free_some_nodes(
        SYSTEMUTIL_DLIST_List_t * list,
        void * user_data,
        uint32_t filter,
        ncm_server_util_match_filter_t free_if_match,
        bool destroy_empty_list)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_util_free_some_nodes");

    NCM_COMMON_ASSERT( NULL != list );

    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != (*list))
    {
        SYSTEMUTIL_DLIST_ListNode_t l_current = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        SYSTEMUTIL_DLIST_ListNode_t l_next = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

        for (l_current = SYSTEMUTIL_DLIST_First((*list)); l_current != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE; l_current = l_next)
        {
            l_next = SYSTEMUTIL_DLIST_Next((*list), l_current);

            if (free_if_match(l_current, user_data, filter ))
            {
                l_ret = ncm_server_util_remove_node(list, &l_current, destroy_empty_list);
                if (!SYSTEM_STATUS_IS_OK(l_ret))
                {
                    NCM_LOG_ERROR(("Failed to remove the node: %#x", l_ret));
                }
                else
                {
                    NCM_LOG_INFO(("One node removed."));
                    l_current = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                }
            }
            else
            {
                NCM_LOG_INFO(("The node doesn't match. Keep it."));
            }
        }
    }
    else
    {
        NCM_LOG_INFO(("The list has not been created. Nothing to remove from it."));
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

/*!
 * @brief
 *  Copy each element of @p src_list source list.
 *
 * @param[in] src_list List of nodes in which the data have to been freed.
 * @param[in] src_node Node to copy.
 * @param[in] context Structure which contains the destination list and the size of the data.
 *
 */
static void ncm_server_util_systemutil_copy_data_of_all_nodes(
        SYSTEMUTIL_DLIST_List_t src_list,
        SYSTEMUTIL_DLIST_ListNode_t src_node,
        void *context)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_util_systemutil_copy_data_of_all_nodes");

    if ((src_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) &&
        (src_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) &&
        (context != NULL))
    {
        struct ncm_server_util_list_copy_context *l_ctx =
            (struct ncm_server_util_list_copy_context *)context;
        /* Get the stored pointer of the node */
        void *l_dst_data = NULL;
        void *l_src_data = SYSTEMUTIL_DLIST_NodeGet(src_node);

        if ((SYSTEM_STATUS_IS_OK(l_ctx->status)) &&
            (l_src_data != NULL))
        {
            if (l_ctx->allocator == NULL)
            {
                l_dst_data = NCM_SERVER_ALLOC((uint32_t)l_ctx->data_size);
#ifdef NCM_DEBUG_MEMORY
                NCM_LOG_INFO(("Data=%p.", l_dst_data));
#endif
            }
            else
            {
                l_dst_data = NCM_SERVER_ELEMENT_ALLOC(l_ctx->allocator);
#ifdef NCM_DEBUG_MEMORY
                NCM_LOG_INFO(("Allocator=%p. Data=%p.", l_ctx->allocator, l_dst_data));
#endif
            }
            if (l_dst_data != NULL)
            {
                /* copy the data of the node */
                memcpy(l_dst_data, l_src_data, l_ctx->data_size);
                /* Create and append the node to the destiantion list */
                l_ret = ncm_server_util_create_and_append_to_list(
                                l_ctx->ctx,
                                &(l_ctx->dst_list),
                                l_dst_data);
                if (!SYSTEM_STATUS_IS_OK(l_ret))
                {
                    NCM_LOG_ERROR(("Failed to create and append the element: %#lx",
                                l_ret));
                    l_ctx->status = l_ret;
                    /* Free the data pointed by the stored pointer of the node */
                    if (l_ctx->allocator != NULL)
                    {
#ifdef NCM_DEBUG_MEMORY
                        NCM_LOG_INFO(("Allocator=%p. Data=%p.", l_ctx->allocator, l_dst_data));
#endif
                        NCM_SERVER_ELEMENT_FREE(l_ctx->allocator, l_dst_data);
                    }
                    else
                    {
#ifdef NCM_DEBUG_MEMORY
                        NCM_LOG_INFO(("Data=%p.", l_dst_data));
#endif
                        NCM_SERVER_FREE(l_dst_data);
                    }
                    l_dst_data = NULL;
                }
            }
            else
            {
                NCM_LOG_ERROR(("Failed to allocate the destination element."));
                l_ctx->status = NCM_STATUS_NO_MEMORY;
            }
        }
#ifndef DIAG_RELEASE
        else
        {
            if (!SYSTEM_STATUS_IS_OK(l_ctx->status))
            {
                NCM_LOG_INFO(("The context status is not good (%#lx). So ignore that element.",
                            l_ctx->status));
            }
            else
            {
                /* l_src_data is NULL */
                NCM_LOG_WARN(("Nothing to copy. The SYSTEMUTIL node is empty."));
            }
        }
#endif
    }
    else
    {
#ifndef DIAG_RELEASE
        if (context == NULL)
        {
            NCM_LOG_ERROR(("context == NULL"));
        }
        if (src_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            NCM_LOG_ERROR(("src_list == NULL"));
        }
        if (src_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            NCM_LOG_ERROR(("src_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE"));
        }
#endif
        l_ret = NCM_STATUS_INVALID_PARAMETER;
    }
    /* MISRA */
    NCM_COMMON_UNUSED_PARAM(src_list);

    NCM_LOG_FN_EXIT(l_ret);
    return;
}


/***************************************************************************
 *          Public functions - Lists compare
 ***************************************************************************/

/*!
 * @brief
 *  Free all data contained in each nodes of the given list.
 *
 * @param[in] list      List of nodes in which the data have to been freed.
 * @param[in] node      Current processed node.
 * @param[in] context   Must contain the allocator address.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE
 */
void ncm_server_util_systemutil_free_data(
        SYSTEMUTIL_DLIST_List_t     list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void                      * context)
{
    void *l_data = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_util_systemutil_free_data");

    /* Get the stored pointer of the node */
    l_data = SYSTEMUTIL_DLIST_NodeGet(node);
    if (l_data != NULL)
    {
        MEMMAN_API_Allocator *l_allocator = (MEMMAN_API_Allocator *)context;
        /* Free the data pointed by the stored pointer of the node */
        if (l_allocator != NULL)
        {
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Allocator=%p. Data=%p.", l_allocator, l_data));
#endif
            NCM_SERVER_ELEMENT_FREE(l_allocator, l_data);
        }
        else
        {
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Data=%p.", l_data));
#endif
            NCM_SERVER_FREE(l_data);
        }
        l_data = NULL;
    }
    /* Erase the stored pointer from the node */
    (void)SYSTEMUTIL_DLIST_NodePut(node, NULL);

    /* To apply MISRA's rules */
    list = list;

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


SYSTEM_STATUS ncm_server_util_copy_lists(
        SYSTEMUTIL_CTX_Context          ctx,
        const SYSTEMUTIL_DLIST_List_t   source_list,
        SYSTEMUTIL_DLIST_List_t       * destination_list,
        size_t                          element_size,
        MEMMAN_API_Allocator          * allocator)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool          l_bool = false;

    NCM_LOG_FN_ENTRY("ncm_server_util_copy_lists");

    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == source_list)
    {
        NCM_LOG_INFO(("The list is not initialized."));
        *destination_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        goto Error;
    }

    l_status = SYSTEMUTIL_DLIST_IsEmpty(source_list, &l_bool);
    if ((l_bool != true) &&
        SYSTEM_STATUS_IS_OK(l_status))
    {
        struct ncm_server_util_list_copy_context l_cxt;

        /* Clean the list copy context */
        memset(&l_cxt, 0, sizeof(l_cxt));
        l_cxt.data_size = element_size;
        l_cxt.ctx = ctx; /* Give the SYSTEMUTIL_CTX_Context */
        l_cxt.allocator = allocator; /* Give the MEMMAN_API_Allocator */
        l_cxt.dst_list = *destination_list;
        l_cxt.status = NCM_STATUS_OK;
        l_status = SYSTEMUTIL_DLIST_Process(source_list,
                    &l_cxt,
                    ncm_server_util_systemutil_copy_data_of_all_nodes);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to process the copy of the list elements: %#lx.",
                        l_status));
            l_status = ncm_server_util_convert_systemutil_status(l_status);
            *destination_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        }
        else
        {
            *destination_list = l_cxt.dst_list;
            if (SYSTEM_STATUS_IS_OK(l_cxt.status))
            {
                NCM_LOG_INFO(("The element of the list has been successfully copied."));
                l_status = NCM_STATUS_OK;
            }
            else
            {
                NCM_LOG_ERROR(("Failed to copy the element of the list: %#lx.",
                            l_cxt.status));
                l_status = l_cxt.status;
            }
        }
    }
    else
    {
        if (l_status == SYSTEMUTIL_STATUS_NULL_POINTER)
        {
            NCM_LOG_INFO(("The source list is empty so no list to copy."));
            l_status = NCM_STATUS_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to count the number of the elements in the list: %#lx.",
                        l_status));
            l_status = ncm_server_util_convert_systemutil_status(l_status);
        }
        else
        {
            NCM_LOG_INFO(("The source list is empty so no list to copy."));
            l_status = NCM_STATUS_OK;
        }
        *destination_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_util_list_count(
        SYSTEMUTIL_DLIST_List_t list,
        uint32_t              * result)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_util_list_count");

    /* Do not treat uninitilized list as an error. */
    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == list)
    {
        NCM_LOG_INFO(("The list is not initialized."));
        *result = 0U;
        goto Error;
    }

    l_status = SYSTEMUTIL_DLIST_Count(list, result);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to count the number of the elements in the list: %#x.",
                    l_status));
        l_status = ncm_server_util_convert_systemutil_status(l_status);
        goto Error;
    }

    NCM_LOG_INFO(("The number of the elements in the list is: %lu.",
                *result));
    l_status = NCM_STATUS_OK;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Look for the node given the comparison function and key.
 * The returned value is the data of the node.
 */
void * ncm_server_util_list_find(
        SYSTEMUTIL_DLIST_List_t                 list,
        const void                            * key,
        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t matchFunc)
{
    void * l_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_node;

    NCM_LOG_FN_ENTRY("ncm_server_util_list_find");

    if (list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        l_node = SYSTEMUTIL_DLIST_Find(
                list,
                key,
                matchFunc);

        if (l_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            /*NCM_LOG_INFO(("A node has been found."));*/
            l_data = SYSTEMUTIL_DLIST_NodeGet(l_node);
        }
    }

    NCM_LOG_FN_EXIT(l_data);
    return l_data;
}


/*!
 * @brief
 *  Identical to ncm_server_util_find_and_remove_from_list, but the freeing function is provided.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE, NCM_STATUS_NO_EXIST
 */
SYSTEM_STATUS ncm_server_util_find_and_remove_from_list_ex(
        SYSTEMUTIL_DLIST_List_t   * list,
        MEMMAN_API_Allocator      * allocator,
        const void                * key,
        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t matchFunction,
        SYSTEMUTIL_DLIST_ProcessFunc_t          freeFunction,
        bool                        destroy_empty_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_st = NCM_STATUS_FAILURE;
    bool          list_is_empty = false;
    /*void        * l_data = NULL;*/
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_util_find_and_remove_from_list_ex");

    if (*list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        NCM_LOG_INFO(("List is not initialized."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    l_node = SYSTEMUTIL_DLIST_Find(
                    (*list),
                    key,
                    matchFunction);
    if (l_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_LOG_INFO(("Node doesn't exist."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    l_status = SYSTEMUTIL_DLIST_Remove(
                    (*list),
                    l_node);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove the node %#x from the list %#x: %#x.", l_node, (*list), l_status));
        l_status = ncm_server_util_convert_systemutil_status(l_status);
        goto Error;
    }

    /*l_data = SYSTEMUTIL_DLIST_NodeGet(l_node);
    if (l_data == NULL)
    {
        NCM_LOG_ERROR(("Failed to get the data from its node."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }*/

    /* Free the data. */
    freeFunction(*list, l_node, allocator);

    l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_node);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to delete the node %#x: %#x.", l_node, l_status));
        l_status = ncm_server_util_convert_systemutil_status(l_status);
        goto Error;
    }

        NCM_LOG_INFO(("The node has been deleted successfully."));
        l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        l_status = NCM_STATUS_OK;


    if (destroy_empty_list)
    {
        /* Destroy the list if it is empty. */
        l_st = SYSTEMUTIL_DLIST_IsEmpty(
                    (*list),
                    &list_is_empty);
        if (l_st == SYSTEMUTIL_STATUS_OK)
        {
            if (list_is_empty == true)
            {
                l_st = SYSTEMUTIL_DLIST_Destroy(*list);
                if (!SYSTEM_STATUS_IS_OK(l_st))
                {
                    NCM_LOG_ERROR(("Failed to destroy the list: %#lx.",
                                l_st));
                }
                *list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
        }
        else if (l_st != SYSTEMUTIL_STATUS_NULL_POINTER)
        {
            NCM_LOG_ERROR(("Failed to check if the list is empty: %#lx.",
                    l_st));
        }
        else
        {
            /* Impossible case */
            NCM_COMMON_ASSERT( false );
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*!
 * @brief
 *  Remove a node from the list after searching it. Can destroy the list if it's empty.
 *
 * @param[in] list      List of nodes in which a node has to be freed.
 * @param[in] allocator Allocator used for freeing the node.
 * @param[in] key       Key used to identify the node to free.
 * @param[in] match     Processing function to find the node to free.
 * @param[in] destroy_empty_list    Indicate if the list must be destroyed if empty.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE, NCM_STATUS_NO_EXIST
 */
SYSTEM_STATUS ncm_server_util_find_and_remove_from_list(
        SYSTEMUTIL_DLIST_List_t   * list,
        MEMMAN_API_Allocator      * allocator,
        const void                * key,
        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t matchFunction,
        bool                        destroy_empty_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_util_free_and_remove_from_list");

    l_status = ncm_server_util_find_and_remove_from_list_ex(
            list,
            allocator,
            key,
            matchFunction,
            ncm_server_util_systemutil_free_data,
            destroy_empty_list);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Internal list processing function, checking the return status. */
static void ncm_server_util_list_process_func(
        SYSTEMUTIL_DLIST_List_t     list,
        SYSTEMUTIL_DLIST_ListNode_t pm_node,
        void                      * context)
{
    ncm_server_util_list_process_ctx_t * l_process_ctx = (ncm_server_util_list_process_ctx_t *)context;
    void * l_list_entry = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_util_list_process_func");


    if (!SYSTEM_STATUS_IS_OK(l_process_ctx->status)) {
        goto Error;
    }

    l_list_entry = (void *)SYSTEMUTIL_DLIST_NodeGet(pm_node);
    if (NULL == l_list_entry)
    {
        NCM_LOG_ERROR(("No data in node!"));
        l_process_ctx->status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("Processing the node %#x with the func %#x.", pm_node, l_process_ctx->user_func));
    l_process_ctx->status = l_process_ctx->user_func(list, l_list_entry, l_process_ctx->user_ctx);

Error:
    NCM_LOG_FN_EXIT(l_process_ctx->status);
}


SYSTEM_STATUS ncm_server_util_list_process(
        SYSTEMUTIL_DLIST_List_t             list,
        ncm_server_util_list_process_func_t func,
        void                              * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_util_list_process_ctx_t l_process_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_util_list_process");


    l_process_ctx.status = NCM_STATUS_OK;
    l_process_ctx.user_func = func;
    l_process_ctx.user_ctx = user_ctx;


    /* Exit with success if list is empty. */
    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == list)
    {
        NCM_LOG_INFO(("List is not initialized."));
        goto Error;
    }

    /* Process the list. */
    l_status = SYSTEMUTIL_DLIST_Process(
                list,
                (void*)&l_process_ctx,
                ncm_server_util_list_process_func);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the list: %#lx.", l_status));
        l_status = ncm_server_util_convert_systemutil_status(l_status);
        goto Error;
    }

    /* Return the status of the processing */
    l_status = l_process_ctx.status;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_util_list_foreach(
        SYSTEMUTIL_DLIST_List_t           * list,
        ncm_server_util_list_foreach_func_t func,
        void                              * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_current = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t l_next = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    void * l_data = NULL;
    bool l_break_now = false;

    NCM_LOG_FN_ENTRY("ncm_server_util_list_foreach");
    NCM_COMMON_ASSERT( NULL != list );

    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == (*list))
    {
        goto Error;
    }

    for (l_current = SYSTEMUTIL_DLIST_First((*list));
        l_current != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        l_current = l_next)
    {
        l_next = SYSTEMUTIL_DLIST_Next((*list), l_current);

        l_data = SYSTEMUTIL_DLIST_NodeGet(l_current);

        l_status = func(list, l_data, user_ctx, &l_break_now);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            goto Error;
        }

        if (l_break_now)
        {
            break;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_util_alloc_and_copy_string (
        char **dst,
        const char *src)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    size_t l_length = 0U;

    l_length = strlen(src);

    *dst = (char *)NCM_SERVER_ALLOC((uint32_t)((l_length + 1U) * sizeof(char)));

    if (*dst == NULL)
    {
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        strncpy(*dst, src, ((l_length + 1U) * sizeof(char)));
    }

    return l_status;
}


void ncm_server_util_if_addr_to_sockaddr_storage (
        struct sockaddr_storage * dst,
        const NCM_IF_Address_t * src)
{
    memcpy(dst, &src->address, sizeof(struct sockaddr_storage));
}


/*SYSTEM_STATUS ncm_server_util_if_addr_string_to_sockaddr_storage (
        struct sockaddr_storage * address,
        uint32_t                * prefixLength,
        const char              * string)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_Address_t l_if_addr;

    l_status = ncm_server_util_get_if_address_from_string(
            string, &l_if_addr);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    ncm_server_util_if_addr_to_sockaddr_storage(
            address, &l_if_addr);

    *prefixLength = l_if_addr.prefixLength;

Error:
    return l_status;
}*/


/***************************************************************************
 *          Public functions - Lists compare
 ***************************************************************************/
/*! @brief  Init the list compare context. */
static void ncm_server_util_list_compare_ctx_init(
        ncm_util_list_compare_ctx_t   * compare_ctx,
        SYSTEMUTIL_DLIST_List_t         processed_list,
        SYSTEMUTIL_DLIST_List_t         watched_list,
        void                          * user_ctx,
        ncm_server_util_list_compare_process_func_t user_func)
{
    memset(compare_ctx, 0, sizeof(*compare_ctx));
    compare_ctx->status = NCM_STATUS_OK;
    compare_ctx->processed_list = processed_list;
    compare_ctx->watched_list = watched_list;
    compare_ctx->user_ctx = user_ctx;
    compare_ctx->user_func = user_func;
}


static void ncm_server_util_lists_compare_func(
        SYSTEMUTIL_DLIST_List_t     list,
        SYSTEMUTIL_DLIST_ListNode_t lnode,
        void                      * context)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_util_list_compare_ctx_t * l_compare_ctx = (ncm_util_list_compare_ctx_t *)context;
    void * data = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_util_lists_compare_func");

    /* In case of failure, do not continue the processing of the list. */
    l_status = l_compare_ctx->status;
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        goto Error;
    }

    data = SYSTEMUTIL_DLIST_NodeGet(lnode);
    if (NULL == data)
    {
        NCM_LOG_ERROR(("No data in node."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = l_compare_ctx->user_func(
            list,
            l_compare_ctx->watched_list,
            data,
            l_compare_ctx->user_ctx);

Error:
    /* Save the status. */
    l_compare_ctx->status = l_status;

    (void)data; /* MISRA */

    NCM_LOG_FN_EXIT(l_status);
}


SYSTEM_STATUS ncm_server_util_compare_lists(
        SYSTEMUTIL_DLIST_List_t     processed_list,
        SYSTEMUTIL_DLIST_List_t     watched_list,
        ncm_server_util_list_compare_process_func_t compare_func,
        void                      * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool          l_bool = false;
    ncm_util_list_compare_ctx_t l_compare_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_util_compare_lists");


    /* If the processed list is empty or not initialised, exit with success. */
    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == processed_list)
    {
        NCM_LOG_INFO(("The processed list is not initialized."));
        goto Error;
    }

    l_status = SYSTEMUTIL_DLIST_IsEmpty(processed_list, &l_bool);
    if ((l_bool == true) &&
        SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("The processed list is empty."));
        goto Error;
    }

    /* Fill the apply context. */
    ncm_server_util_list_compare_ctx_init(
            &l_compare_ctx,
            processed_list,
            watched_list,
            user_ctx,
            compare_func);

    /* Process the list. */
    l_status = SYSTEMUTIL_DLIST_Process(
                processed_list,
                (void*)&l_compare_ctx,
                ncm_server_util_lists_compare_func);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to compare the lists: %#lx.",
                    l_status));
        l_status = ncm_server_util_convert_systemutil_status(l_status);
        goto Error;
    }

    /* Return the status of the processing */
    l_status = l_compare_ctx.status;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
SYSTEM_STATUS ncm_server_util_ip_address_string_to_sockaddr_storage(
                                        char * addressStr,
                                        struct sockaddr_storage *address)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    uint32_t l_nbAddrReturned = 0U;

    DIAG_DECLARE_FUNCTION("ncm_server_util_ip_address_string_to_sockaddr_storage");

    NCM_COMMON_ASSERT(NULL != address);
    NCM_COMMON_ASSERT(NULL != addressStr);

    l_status = SYSTEMUTIL_TBX_NET_GetAddrInfo(
            (uint8_t *)addressStr,
            AF_UNSPEC,
            address,
            1U, 
            &l_nbAddrReturned);
    if ( (!SYSTEM_STATUS_IS_OK(l_status)) ||(l_nbAddrReturned == 0U) )
    {
        NCM_LOG_ERROR(("Failed to resolve name \"%s\": %#lx.",
                addressStr,
                l_status));

        l_status = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


