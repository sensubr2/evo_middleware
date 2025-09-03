
# Add our module name to the list so it can be processed later
HDI_MODULES += SERVER

# Define the path so we don't have to repeat it
SERVER_PATH = $(RPC_PATH)/server

# The path(s) to our includes
SERVER_INCLUDES  = $(SERVER_PATH)

# The list of our source files
SERVER_SOURCES  = $(SERVER_PATH)/DFG_debugTask.c
SERVER_SOURCES += $(SERVER_PATH)/IRDcomGlue.c
#SERVER_SOURCES += $(SERVER_PATH)/XDFG_brpc_server.c
#SERVER_SOURCES += $(SERVER_PATH)/XDFG_cahdiver.c
SERVER_SOURCES += $(SERVER_PATH)/XDFG_Debug.c
#SERVER_SOURCES += $(SERVER_PATH)/XDFG_harm_tests.c
#SERVER_SOURCES += $(SERVER_PATH)/XDFG_nskhal.c
#SERVER_SOURCES += $(SERVER_PATH)/XDFG_nskldi.c
#SERVER_SOURCES += $(SERVER_PATH)/XDFG_qc_tests.c
#SERVER_SOURCES += $(SERVER_PATH)/XDFG_reset.c
#SERVER_SOURCES += $(SERVER_PATH)/XDFG_svpldi.c
SERVER_SOURCES += $(SERVER_PATH)/XOBJECT_basic.c
SERVER_SOURCES += $(SERVER_PATH)/XOBJECT_structs.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC_modules_main.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC_server_reset.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC_server_cahdiver.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC_server_harm_tests.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC_server_nskhal.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC_server_nskldi.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC_server_qc_tests.c
SERVER_SOURCES += $(SERVER_PATH)/XRPC_server_svpldi.c

# The list of our defines
SERVER_DEFINES  = BHSM_AEGIS_SUPPORT BICM_ICAM2
SERVER_DEFINES += BSP_SVP BSP_GVP BSP_NDS __LINUX__ SOCKET_GLUE_SERVER __ghs 
SERVER_DEFINES += __LittleEndian XRPC_MODULES_SERVER BSP_DEBUG_NSK_FLAGS
SERVER_DEFINES += BSP_RPC QC_svpldi QC_reset QC_qc_tests QC_nskldi QC_nskhal 
SERVER_DEFINES += QC_harm_tests QC_cahdiver

