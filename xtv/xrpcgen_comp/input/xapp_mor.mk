
COMPONENT_C_FILES := xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_apisvm.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_apisienq.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_apirtc.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_apidbm.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_xt_t448.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_xt_t048.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_rpc_utils.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_enqutils.c

ifeq ($(NDS_HOST), win32)
COMPONENT_C_FILES += ../evo_middleware/xtv/xapp/xrpc/$(PROJ_NAME)/src/rpc_utils.c
else
	COMPONENT_C_FILES += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xapp/xrpc/$(PROJ_NAME)/src/rpc_utils.c
endif

#to close when there are errors in linking about middleware
COMPONENT_C_FILES += xrpcgen/input/pdl_stubs.c

#to close when there are errors in linking about xdeviceman
#COMPONENT_C_FILES += xrpcgen/input/xdeviceman_stubs.c
#to close when there are errors in linking about live\catalog
COMPONENT_C_FILES += xrpcgen/input/xpvr_stubs.c
#COMPONENT_C_FILES += xrpcgen/input/catalog_stubs.c


COMPONENT_C_FILES += xrpcgen/input/appmanager_stubs_DBS.c

#COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_gen.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_utils.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_psched.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_rcm.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_client.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_ctlg.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_setup.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_deviceman.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_pvr.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_xsignup.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_xdevman.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_init.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_utils_high.c
