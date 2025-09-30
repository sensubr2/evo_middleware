COMPONENT_C_FILES:= ncm_ipc.c \
                    ncm_sysinit.c   \
                    ncm_config.c \
                    ncm_config_file.c \
                    ncm_server_util.c \
                    ncm_server_main.c \
                    ncm_server_interface.c \
                    ncm_server_route.c \
                    ncm_server_address.c \
                    ncm_server_dhcp.c \
                    ncm_server_ppp.c \
                    ncm_server_event.c \
                    ncm_server_thread.c \
                    ncm_server_apply.c \
                    ncm_server_session.c \
                    ncm_server_scheduler.c \
                    ncm_server_ip.c \
                    ncm_server_cablelink.c \
                    ncm_server_wanip.c \
                    ncm_server_wifi.c \
                    ncm_server_conf_wifi.c \
                    ncm_server_dhcp_alg.c \
                    ncm_server_conf_dhcp_alg.c \
                    ncm_server_dhcp_server.c \
                    ncm_server_conf_portmapping.c \
                    ncm_server_portmapping_mng.c \
                    ncm_server_portmapping.c \
                    ncm_server_conf_time.c \
                    ncm_server_ntp.c \
                    ncm_server_time_mng.c \
                    ncm_server_conf_ip.c \
                    ncm_server_dns.c \
                    ncm_server_memory.c \
                    xnet/ncm_server_xnet_main.c \
                    xnet/ncm_server_xnet_ip.c \
                    xnet/ncm_server_xnet_route.c \
                    xnet/ncm_server_xnet_dns.c \
                    xnet/ncm_server_xnet_interface.c \
#                    ../ncm_version.c


ifeq (WIFI_SUPPORTED,$(filter WIFI_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
COMPONENT_C_FILES+= xnet/ncm_server_xwifi.c
endif

ifeq (MOCA_SUPPORTED,$(filter MOCA_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
COMPONENT_C_FILES+= ncm_server_moca.c \
                    ncm_server_conf_moca.c \
                    xnet/ncm_server_xmoca.c
endif

ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(filter FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
COMPONENT_C_FILES+= ncm_xml.c \
                    igd/ncm_server_igd_client.c \
                    igd/ncm_server_igd_client_interface.c \
                    igd/ncm_server_igd_client_wanip.c 
endif

ifeq (NETWORK_GATEWAY_INTERFACE,$(filter NETWORK_GATEWAY_INTERFACE,$(FUSION_PROFILE_DEFINES)))
COMPONENT_C_FILES+= ngi/ncm_server_ngi_main.c \
                    ngi/ncm_server_ngi_cablelink.c \
                    ngi/ncm_server_ngi_wanip.c \
                    ngi/ncm_server_ngi_common.c \
                    ngi/ncm_server_ngi_event.c \
                    ngi/ncm_server_ngi_wifi.c \
                    ngi/ncm_server_ngi_lanhost.c
endif

