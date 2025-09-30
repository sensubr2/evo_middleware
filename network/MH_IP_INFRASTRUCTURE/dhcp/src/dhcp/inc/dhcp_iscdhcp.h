/*
Copyright (c) NDS Limited Limited 2005-2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited Limited.
Use of this material without an express licence from NDS Limited Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*
 * Contains internal dhcp functions that are implemented using iscdhcp structures and/or functions.
 */

#ifndef DHCP_ISCDHCP_H
#define DHCP_ISCDHCP_H

#include <dhcp_common.h>
#include <dhcpd.h>

/******************************** externs ************************************/
extern struct option dhcp_options[];
extern struct option dhcpv6_options[];

extern int option_code_hash_lookup(struct option ** option,
                                   option_code_hash_t * hash_table,
                                   const unsigned * optcode,
                                   unsigned len,
                                   const char *file,
                                   int line);

extern void iscdhcp_main_thread_routine(void);

extern void iscdhcp_start_negociation_handler(void * container);

extern void iscdhcp_release_handler(void * container);

extern void iscdhcp_get_option_handler(void * container);

extern void iscdhcp_get_all_option_handler(void * container);

extern int iscdhcp_copy_if_conf(const DHCP_InterfaceConfig_t *if_config,
                                DHCP_InterfaceConfig_t      **if_config_new);

extern int iscdhcp_clean_iscdhcp_resources(void);

extern int iscdhcp_destroy_client_config(struct client_config  **config_to_destroy,
                                         bool                    destoy_options);

/******************************* functions declarations **********************/
SYSTEM_STATUS DHCP_start_handshake(const DHCP_InterfaceConfig_t *if_config,
                                   uint32_t                     nRequestedParameters,
                                   const uint8_t              * parameterRequestList,
                                   uint32_t                     nbRequiredParameters,
                                   const uint8_t              * parameterRequiredList,
                                   uint32_t                     nbClientOptions,
                                   const DHCP_ClientOptions_t * client_options,
                                   int                          stateless,
                                   int                          family);

SYSTEM_STATUS DHCP_release_internal(const DHCP_InterfaceConfig_t *if_config,
                                    int                     family);

SYSTEM_STATUS DHCP_get_option_internal(const char       if_name[IF_NAMESIZE],
                                       uint8_t          option_code,
                                       uint8_t          option_index,
                                       uint8_t        * option_content,
                                       uint32_t         max_size,
                                       int              family,
                                       sem_t          * option_sem,
                                       SYSTEM_STATUS  * status);

SYSTEM_STATUS DHCP_get_option_all_value_internal(   const char      if_name[IF_NAMESIZE],
                                                    uint8_t         option_code,
                                                    uint32_t        nb_available_bytes,
                                                    uint8_t       * option_content_array,
                                                    uint32_t      * nb_requested_bytes,
                                                    int             family,
                                                    sem_t         * option_sem,
                                                    SYSTEM_STATUS * status);


int DHCP_create_container(DHCP_params_container_t ** container);

int DHCP_destroy_container(DHCP_params_container_t ** container);

int DHCP_fill_container(DHCP_params_container_t * container,
                        DHCP_InterfaceConfig_t  * if_config,
                        DHCP_Option_t           * option,
                        void                    * client_config,
                        char                    * if_name,
                        int                       family,
                        int                       stateless);

int DHCP_create_option(DHCP_Option_t ** option);

int DHCP_destroy_option(DHCP_Option_t ** option);

int DHCP_fill_option(DHCP_Option_t * option,
                     uint8_t         option_code,
                     uint8_t         option_index,
                     uint8_t       * option_content,
                     uint32_t        max_size,
                     uint32_t      * nb_existing_elem,
                     SYSTEM_STATUS * error_status,
                     sem_t         * option_sem);

int DHCP_clean_iscdhcp_resources(void);

#endif /* DHCP_ISCDHCP_H */
