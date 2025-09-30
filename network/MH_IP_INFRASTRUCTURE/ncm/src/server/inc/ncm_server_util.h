#ifndef _NCM_SERVER_UTIL_H_
#define _NCM_SERVER_UTIL_H_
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

#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <strings.h>
#include <stdlib.h>
#include "systemutil_xml.h"

#include <systemutil_dlist.h>

#include <ncm_server_memory.h>
#include <ncm_common.h>
#include <ncm_server_ppp.h>


/* MACROS */


/** Declares a DOMString literal.
 */
#define NCM_CONST_DOMSTRING(x)            ((const DOMString)(x ""))

/** Compares characters in two DOMStrings.
 *
 * @param[in] s1 first DOMString for comparison.
 *
 * @param[in] s2 second DOMString for comparison.
 *
 * @return #0 indicates both DOMStrings are equal.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */
#define ncm_dstrcmp(s1,s2) \
               (strcmp((const char *)(s1), (const char *)(s2)))

/** Case insensitive DOMString comparison.
 *
 * @param[in] s1 first DOMString for comparison.
 *
 * @param[in] s2 second DOMString for comparison.
 *
 * @return #0 indicates both DOMStrings are equal.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */
#define ncm_dstrcasecmp(s1,s2) \
               (strcasecmp((const char *)(s1), (const char *)(s2)))

#define ncm_dstrncasecmp(s1,s2,size) \
               (strncasecmp((const char *)(s1), (const char *)(s2), size))

/** Locating first occurence of one DOMString in another.
 *
 * @param[in] s1 DOMString in which to locate.
 *
 * @param[in] s2 DOMString to be located.
 *
 * @return non-NULL pointer, Pointer to first occurence of s2 in s1.
 *
 * @return NULL,  s2 not present in s1.
 */
#define ncm_dstrstr(s1,s2) \
               (strstr((const char *)(s1), (const char *)(s2)))



/*! @brief  Copy src to string dst of size siz.  At most siz-1 characters
 * will be copied.  Always NUL terminates (unless siz == 0).
 * Returns strlen(src); if retval >= siz, truncation occurred.
 *
 * Rem: is duplicated from xstrlcpy() in xstring.h.
 */
size_t ncm_strlcpy(char *dst, const char *src, size_t siz);


/*
 * Appends src to string dst of size siz (unlike strncat, siz is the
 * full size of dst, not space left).  At most siz-1 characters
 * will be copied.  Always NUL terminates (unless siz <= strlen(dst)).
 * Returns strlen(src) + MIN(siz, strlen(initial dst)).
 * If retval >= siz, truncation occurred.
 *
 * Rem: is duplicated from xstrlcat() in xstring.h.
 */
size_t ncm_strlcat(char *dst, const char *src, size_t siz);


#define NCM_IS_INTERFACE_NAME_VALID(interface_name)     (0U != strlen(interface_name))

/*! @brief  Macro checking the validity of an interface name. */
#define NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name)         \
    do {                                                            \
        if (!NCM_IS_INTERFACE_NAME_VALID(interface_name))           \
        {                                                           \
            NCM_LOG_ERROR(("The interface name (%s) is wrong.",     \
                        interface_name));                           \
            l_status = NCM_STATUS_INVALID_PARAMETER;                \
            goto Error;                                             \
        }                                                           \
    } while (0)


/*! @brief  Retrieve the interface config from its name. */
#define NCM_GET_INTERFACE_CONFIG_GOTO_ERROR_LOG(interface_config, interface_config_list, interface_name, error_or_info )  \
    do {                                                            \
        interface_config = NCM_Find_interface_by_name(              \
                        interface_config_list,                      \
                        interface_name);                            \
        if (interface_config == NULL)                               \
        {                                                           \
            NCM_LOG_##error_or_info(("Failed to find the interface \"%s\".",  \
                        interface_name));                           \
            l_status = NCM_STATUS_NO_INTERFACE;                     \
            goto Error;                                             \
        }                                                           \
    } while (0)


/*! @brief  Retrieve the interface config from its name. */
#define NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(interface_config, interface_config_list, interface_name)  \
    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR_LOG(interface_config, interface_config_list, interface_name, ERROR )


/*! @brief  Retrieve the interface status from its name. */
#define NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName)       \
    do {                                                                        \
        l_interface = ncm_server_interface_status_list_search_by_name(interfaces_list, ifName); \
        if (NULL == l_interface)                                                \
        {                                                                       \
            NCM_LOG_ERROR(("No such interface named \"%s\".", ifName));         \
            l_status = NCM_STATUS_NO_INTERFACE;                                 \
            goto Error;                                                         \
        }                                                                       \
    } while (0)


/*#define NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface, func_ptr)      \
    do {                                                                        \
        if (NULL == l_interface##->##func_ptr)                                  \
        {                                                                       \
            NCM_LOG_ERROR(("No API \"%s\" available for the interface \"%s\".", l_interface->Name, #func_ptr));   \
            l_status = NCM_STATUS_NOT_SUPPORTED;                                \
            goto Error;                                                         \
        }                                                                       \
    } while (0)*/

/*! @brief  Check a function pointer is not NULL. */
#define NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(func_ptr, ifName)           \
    do {                                                                        \
        if (NULL == func_ptr)                                                   \
        {                                                                       \
            NCM_LOG_ERROR(("No API \"%s\" available for the interface \"%s\".", #func_ptr, ifName));   \
            l_status = NCM_STATUS_NOT_SUPPORTED;                                \
            goto Error;                                                         \
        }                                                                       \
    } while (0)


/* PUBLIC STRUCTURES */
struct ncm_server_util_list_copy_context {
    size_t                    data_size;
    SYSTEMUTIL_DLIST_List_t   dst_list;
    SYSTEMUTIL_CTX_Context    ctx;
    MEMMAN_API_Allocator    * allocator;
    SYSTEM_STATUS             status;
};

typedef bool(* ncm_server_util_match_filter_t)(
                SYSTEMUTIL_DLIST_ListNode_t node_to_check,
                void *user_data,
                uint32_t filter);

/* PUBLIC FUNCTIONS */
void * ncm_server_util_thread_alloc(uint32_t size);
SYSTEM_STATUS ncm_server_util_thread_free(void *ptr);
void * ncm_server_util_systemutil_alloc(uint32_t size);
SYSTEM_STATUS ncm_server_util_systemutil_free(void *ptr);
int ncm_server_util_systemutil_print_info(const char *msg);
int ncm_server_util_systemutil_print_error(const char *msg);

SYSTEM_STATUS ncm_server_util_convert_systemutil_status(
        SYSTEM_STATUS systemutil_status);

bool ncm_server_util_is_inaddr_any(
        const struct sockaddr_storage *addr);

SYSTEM_STATUS ncm_server_util_check_sockaddr_storage(
        const struct sockaddr_storage *addr,
        bool is_inaddr_any_multicast_allowed);

SYSTEM_STATUS ncm_server_util_create_and_append_to_list(
        SYSTEMUTIL_CTX_Context   ctx,
        SYSTEMUTIL_DLIST_List_t *list,
        void                    *data);

SYSTEM_STATUS ncm_server_util_destroy_empty_list (
        SYSTEMUTIL_DLIST_List_t *event_list);

SYSTEM_STATUS ncm_server_util_free_and_destroy_list(
        SYSTEMUTIL_DLIST_List_t * list,
        MEMMAN_API_Allocator    * allocator,
        SYSTEMUTIL_DLIST_ProcessFunc_t processFunction);

SYSTEM_STATUS ncm_server_util_free_some_nodes(
        SYSTEMUTIL_DLIST_List_t * list,
        void * user_data,
        uint32_t filter,
        ncm_server_util_match_filter_t free_if_match,
        bool destroy_empty_list);

/*! @brief  Generic function for data node freeing. */
void ncm_server_util_systemutil_free_data(
        SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void *context);

SYSTEM_STATUS ncm_server_util_copy_lists(
        SYSTEMUTIL_CTX_Context          ctx,
        const SYSTEMUTIL_DLIST_List_t   source_list,
        SYSTEMUTIL_DLIST_List_t       * destination_list,
        size_t                          element_size,
        MEMMAN_API_Allocator          * allocator);

SYSTEM_STATUS ncm_server_util_list_count(
        SYSTEMUTIL_DLIST_List_t list,
        uint32_t              * result);


void * ncm_server_util_list_find(
        SYSTEMUTIL_DLIST_List_t                 list,
        const void                            * key,
        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t matchFunc);


SYSTEM_STATUS ncm_server_util_find_and_remove_from_list(
        SYSTEMUTIL_DLIST_List_t   * list,
        MEMMAN_API_Allocator      * allocator,
        const void                * key,
        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t matchFunction,
        bool                        destroy_empty_list);


SYSTEM_STATUS ncm_server_util_find_and_remove_from_list_ex(
        SYSTEMUTIL_DLIST_List_t   * list,
        MEMMAN_API_Allocator      * allocator,
        const void                * key,
        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t matchFunction,
        SYSTEMUTIL_DLIST_ProcessFunc_t          freeFunction,
        bool                        destroy_empty_list);


typedef SYSTEM_STATUS (*ncm_server_util_list_process_func_t) (
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx);

SYSTEM_STATUS ncm_server_util_list_process(
        SYSTEMUTIL_DLIST_List_t             list,
        ncm_server_util_list_process_func_t func,
        void                              * user_ctx);


typedef SYSTEM_STATUS (*ncm_server_util_list_foreach_func_t) (
        SYSTEMUTIL_DLIST_List_t * list,
        void                  * data,
        void                  * user_ctx,
        bool                  * break_now);

SYSTEM_STATUS ncm_server_util_list_foreach(
        SYSTEMUTIL_DLIST_List_t           * list,
        ncm_server_util_list_foreach_func_t func,
        void                              * user_ctx);


void ncm_server_util_if_addr_to_sockaddr_storage (
        struct sockaddr_storage * dst,
        const NCM_IF_Address_t * src);

SYSTEM_STATUS ncm_server_util_get_if_address_from_string(
        const char *string,
        NCM_IF_Address_t *address);

/*SYSTEM_STATUS ncm_server_util_if_addr_string_to_sockaddr_storage (
        struct sockaddr_storage * address,
        uint32_t                * prefixLength,
        const char              * string);*/


/***************************************************************************
 *          Functions - String tools
 ***************************************************************************/

#define IS_HEXA_CHAR(c) ((((c >= '0') && (c <= '9'))            \
                       || ((c >= 'a') && (c <= 'f'))            \
                        || ((c >= 'A') && (c <= 'F'))) ? true : false)


/*! @brief  This function convert an hexa-ascii string to binary. */
SYSTEM_STATUS ncm_hexa_str_to_bin(uint8_t * buf, uint32_t * buf_size, const char * hexa_str);

/*! @brief  This function convert an hexa-ascii string to binary.
 * The given token is looked into the string as a delimiter.
 */
SYSTEM_STATUS ncm_hexa_str_to_bin_token(uint8_t * buf, uint32_t * buf_size, const char * hexa_str, char token);

/*! @brief  This function convert a binary buffer into an hexa-ascii string.
 * The string buffer has to be at least twice the size plus one (for '\0') of the binary buffer.
 */
SYSTEM_STATUS ncm_bin_to_hexa_str(char * hexa_str, uint32_t str_size, const uint8_t * buf, uint32_t buf_size );

/*! @brief  Returns a pointer to a static buffer to the converted MAC address. */
const char * ncm_mac_to_string(const uint8_t * mac);


#define ncm_util_bool_to_str( bool ) ( (bool) ? "true" : "false" )

#define ncm_util_enabled_to_str( enabled ) ( (enabled) ? "enabled" : "disabled" )


SYSTEM_STATUS ncm_server_util_alloc_and_copy_string (
        char **dst,
        const char *src);


/***************************************************************************
 *          Functions - Lists compare
 ***************************************************************************/

/*! @brief  Function type for the list comparing process. */
typedef SYSTEM_STATUS (*ncm_server_util_list_compare_process_func_t) (
        SYSTEMUTIL_DLIST_List_t     processed_list,
        SYSTEMUTIL_DLIST_List_t     watched_list,
        void                      * processed_data,
        void                      * context);


/*! @brief  Process a list to compare with the watched list, in order
 * to find the deleted and modified entries.
 */
SYSTEM_STATUS ncm_server_util_compare_lists(
        SYSTEMUTIL_DLIST_List_t     processed_list,
        SYSTEMUTIL_DLIST_List_t     watched_list,
        ncm_server_util_list_compare_process_func_t compare_func,
        void                      * user_ctx);

/*! @brief  Converts an "IP address string" to "struct sockaddr_storage".
 */
SYSTEM_STATUS ncm_server_util_ip_address_string_to_sockaddr_storage(
                                        char * addressStr,
                                        struct sockaddr_storage *address);

#endif /* !_NCM_SERVER_UTIL_H_ */
