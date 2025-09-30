#ifndef _NCM_CONFIG_FILE_H
#define _NCM_CONFIG_FILE_H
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

#include <ncm_network_config.h>
#include <ncm_server_conf_time.h>

#define NCM_SERVER_CONF_BUFFER          (2048UL)

SYSTEM_STATUS ncm_config_file_write_conf_in_file(
        ncm_server_network_conf *conf,
        char *file);

SYSTEM_STATUS ncm_config_file_read_conf_from_file(
        SYSTEMUTIL_CTX_Context ctx,
        ncm_server_network_conf **conf,
        const char *file);

SYSTEM_STATUS ncm_config_file_update_for_default_conf(
        SYSTEMUTIL_CTX_Context ctx,
        ncm_server_network_conf *conf);

SYSTEM_STATUS ncm_config_file_read_list_from_file(
        int fd, SYSTEMUTIL_DLIST_List_t *list,
        SYSTEMUTIL_CTX_Context ctx,
        uint32_t element_nb,
        SYSTEM_STATUS(*read_element_from_file)(int fd, void **buffer, SYSTEMUTIL_CTX_Context ctx));

SYSTEM_STATUS ncm_config_file_read_element_from_file(
        int fd, void **buffer, size_t buffer_size, MEMMAN_API_Allocator *allocator);

SYSTEM_STATUS ncm_config_file_read_time_config(ncm_server_conf_time_t ** timeConf);

/*! @brief  Get the attributes in the config file for the given interface. */
SYSTEM_STATUS ncm_config_file_get_interface_attributes(
        const char            * fileName,
        NCM_IF_Name_t           ifName,
        uint32_t              * attributes);

/*! @brief  Read all the interfaces from the list, return the default interface,
 * and happen all the interfaces and their attributes to the interfaces list.
 */
SYSTEM_STATUS ncm_config_file_read_interfaces(
        const char                            * fileName,
        ncm_server_interface_status_list_t    * interfaceList,
        NCM_IF_Name_t                           configFileDefaultLANInterface,
        SYSTEMUTIL_CTX_Context                  ctx);

#endif /* _NCM_CONFIG_FILE_H */
