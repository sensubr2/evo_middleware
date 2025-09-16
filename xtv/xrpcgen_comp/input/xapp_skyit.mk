COMPONENT_C_FILES := xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_rpc_utils.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_opentvx.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_deviceman.c

COMPONENT_C_FILES += ../evo_middleware/xtv/xapp/xrpc/$(PROJ_NAME)/src/rpc_utils.c

COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_utils.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_psched.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_rcm.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_client.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_ctlg.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_setup.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_deviceman.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_pvr.c
COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_xdevman.c

# to open when for generation of XTV 1.0.2
#COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_xpush_types.c
#COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_xtv1_037.c

#to close when there are errors in linking about xdeviceman
#COMPONENT_C_FILES += xrpcgen/input/xdeviceman_stubs.c
#to close when there are errors in linking about live\catalog
COMPONENT_C_FILES += xrpcgen/input/xpvr_stubs.c
#COMPONENT_C_FILES += xrpcgen/input/catalog_stubs.c


#COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_x37_gen.c
#COMPONENT_C_FILES += xrpcgen/XRPCGEN_xapp/server/src/XRPC_server_xsignup.c
