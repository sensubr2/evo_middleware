/*
Copyright (c) NDS Limited Limited 2012-2013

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
 * Contains the declaration of additional functions that are used in iscdhcp.
 * These functions may or may not use dhcp wrapper structures.
 */

#ifndef _ISCDHCP_DHCP_H_
#define _ISCDHCP_DHCP_H_

#include <dhcp_common.h>
#include "dhcpd.h"
#include <xstd.h>

/****************************** externs ****************************************/
extern omapi_object_t *listener;
extern FILE *leaseFile;

extern isc_boolean_t no_pid_file;
extern u_int16_t local_port;
extern u_int16_t remote_port;
extern int no_daemon;
extern struct string_list *client_env;
extern int client_env_count;
extern int onetry;
extern int quiet;
extern int nowait;
extern int stateless;
extern int wanted_ia_na;      /* the absolute value is the real one. */
extern int wanted_ia_ta;
extern int wanted_ia_pd;
extern char *mockup_relay;

extern struct option *clientid_option;
extern struct option *elapsed_option;
extern struct option *ia_na_option;
extern struct option *ia_ta_option;
extern struct option *ia_pd_option;
extern struct option *iaaddr_option;
extern struct option *iaprefix_option;
extern struct option *oro_option;
extern struct option *irt_option;

extern u_int16_t local_port6;
extern u_int16_t remote_port6;
extern u_int16_t local_port4;
extern u_int16_t remote_port4;

extern struct in_addr inaddr_any;
extern struct sockaddr_in sockaddr_broadcast;

extern SYSTEMUTIL_THR_Mutex_t g_timeoutsListToken;
extern DHCP_NotifyCb g_dhcp_notify_cb;
extern void * g_dhcp_userData;

extern int DHCP_destroy_container(DHCP_params_container_t ** container);

extern void * DHCP_CTX_malloc (uint32_t size);

extern SYSTEM_STATUS DHCP_CTX_free (void * ptr);

extern int DHCP_destroy_if_config(DHCP_InterfaceConfig_t ** if_config_to_destroy);

extern SYSTEM_STATUS DHCP_Find_and_lock_cb_usrdata(
        const char         * ifName,
        int                  family,
        DHCP_cb_usrdata_t ** cbUsrDataRet);

extern SYSTEM_STATUS DHCP_Unlock_cb_usrdata(DHCP_cb_usrdata_t * cbUsrDataRet);

extern SYSTEM_STATUS DHCP_Remove_and_destroy_cb_usrdata(DHCP_cb_usrdata_t ** cb_usrdata_to_remove);

extern int DHCP_lookup_ofilter(const DHCP_option_filter_t * ofilter_to_look,
                               DHCP_option_filter_t ** ofilter_found);

extern int DHCP_create_ofilter(const char            * if_name,
                               int                  family,
                               DHCP_option_filter_t ** ofilter_ret);

extern int DHCP_destroy_ofilter(DHCP_option_filter_t ** ofilter_to_destroy);

extern int DHCP_create_option(DHCP_Option_t ** option);

extern int DHCP_destroy_option(DHCP_Option_t ** option);

extern int DHCP_fill_option(DHCP_Option_t * option,
                            uint8_t         option_code,
                            uint8_t         Index,
                            void          * option_content,
                            uint32_t        maxSize,
                            bool            bWantPrettyPrint,
                            SYSTEM_STATUS * errorStatus,
                            sem_t         * option_sem);

extern void add_ipv4_addr_to_interface(struct interface_info *iface,
                                       const struct in_addr *addr);

#ifdef DHCPv6
extern void add_ipv6_addr_to_interface(struct interface_info *iface,
                                       const struct in6_addr *addr);

extern void do_confirm6(void *input);

extern void do_select6(void *input);

extern void do_refresh6(void *input);

extern void do_release6(void *input);

extern isc_boolean_t active_prefix(const struct client_state *client);
#endif

/********************************** Structures **********************************/
/*
 * Structure used to return information about a specific interface.
 */
struct iface_info {
        char name[IFNAMSIZ];        /* name of the interface, e.g. "eth0" */
        struct sockaddr_storage addr;   /* address information */
        isc_uint64_t flags;     /* interface flags, e.g. IFF_LOOPBACK */
};

/********************************* Functions declarations ************************/
void iscdhcp_main_thread_routine(void);

void iscdhcp_update_interface_with_container(DHCP_params_container_t * container,
                                             struct interface_info * ip);

void iscdhcp_create_interface_from_container(DHCP_params_container_t * container);

void iscdhcp_config_set_default_global_vars(
#ifdef DHCPv6
int  * local_family_set,
#endif
int * exit_mode,
int * release_mode,
int * no_dhclient_pid,
int * no_dhclient_conf,
int * no_dhclient_db,
int * no_dhclient_script,
char ** server,
int * persist);

void iscdhcp_wakeup_dispatch(void);

void iscdhcp_read_dispatch_fd(fd_set * r,
                              isc_result_t * result);

void iscdhcp_add_read_dispatch_fd_to_set(fd_set * r,
                                         int * max);

#ifdef DHCPv6
int iscdhcp_if_readsocket6(omapi_object_t *h);

void iscdhcp_if_dummy_v6_add(int * setup_dummy_v6_flag,
                             int   state);

void iscdhcp_dhcpv6_client_unassignments(void);

void iscdhcp_start_release6_stateless(struct client_state *client);
#endif

int iscdhcp_scan_interfaces(int state,
                            int ir);

void iscdhcp_client_update(struct interface_info *ip,
                           int                    family,
                           struct client_config  *config_new,
                           struct client_state  **state_current);

void iscdhcp_get_hw_addr_from_if_conf(const char *name,
                                      struct hardware *hw);

void iscdhcp_destroy_lease(struct client_lease **lease_to_destroy);

void iscdhcp_cl_notify(struct client_state *cl_state,
                       int                  family,
                       DHCP_EventType_e      eventType,
                       SYSTEM_STATUS        errorStatus,
                       const char          *file,
                       int                  line);

void iscdhcp_cl_release(struct client_state *cl_state,
                        int                  family,
                        const char          *file,
                        int                  line);

int iscdhcp_ofilter_get(char                   * if_name,
                        int                     family,
                        DHCP_option_filter_t ** ofilter);

int iscdhcp_ofilter_process(DHCP_option_filter_t * ofilter,
                            struct option_cache  * opt_cache);

SYSTEM_STATUS iscdhcp_cl_set_default_config(void);

void iscdhcp_start_negociation_handler(void * container);

void iscdhcp_release_handler(void * container);

void iscdhcp_get_option_handler(void * container);

void iscdhcp_get_all_option_handler(void * container);

int iscdhcp_add_if_conf(const DHCP_InterfaceConfig_t * if_config);

int iscdhcp_remove_if_conf(const DHCP_InterfaceConfig_t * if_config_to_remove);

int iscdhcp_update_if_conf(const DHCP_InterfaceConfig_t * if_config_new,
                           const DHCP_InterfaceConfig_t * if_config_ref);

int iscdhcp_lookup_if_conf(const DHCP_InterfaceConfig_t * if_config,
                           DHCP_InterfaceConfig_t ** if_config_found);

int iscdhcp_copy_if_conf(const DHCP_InterfaceConfig_t * if_config,
                         DHCP_InterfaceConfig_t      ** if_config_new);

int iscdhcp_clean_iscdhcp_resources(void);

int iscdhcp_destroy_client_config(struct client_config  **config_to_destroy,
                                  bool                    destoy_options);

int iscdhcp_destroy_option_list(struct option  ***optionlist_to_destroy);
/**/

#endif /* _ISCDHCP_DHCP_H_ */

