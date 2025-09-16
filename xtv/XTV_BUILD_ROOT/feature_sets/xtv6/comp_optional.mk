

ifeq ($(TestTools), xapp_bridge)
		LOCAL_COMPONENTS += $(xapp_bridge_path) $(xapp_path)
endif

ifeq ($(XRPC), _xrpc)
		LOCAL_COMPONENTS += $(xremote_msg_path) $(xrpc_path)
endif

ifeq ($(TestTools), dsim)
		LOCAL_COMPONENTS += $(dsim_path)
endif

ifeq ($(TestTools), xapp)
	LOCAL_COMPONENTS += $(xapp_pc_path)
#if more componenets are needed for xapp (except to xrpc components) please add them here
endif

ifeq ($(TestTools), testpsc)
		LOCAL_COMPONENTS += $(testpsc_path)
endif

ifeq ($(TestTools), dbt)
		LOCAL_COMPONENTS += $(xremote_msg_path) $(dbtesttool_path)
endif

ifeq ($(TestTools), pdm_simulation)
	LOCAL_COMPONENTS += $(pdm_simulation_path)
endif

ifeq ($(TestTools), oth)
	LOCAL_COMPONENTS := 
	LOCAL_COMPONENTS += $(oth_path)
	LOCAL_COMPONENTS += $(mdi_path) 
	LOCAL_COMPONENTS += $(rhl_path) 
	LOCAL_COMPONENTS += $(xutils_path) 		
	LOCAL_COMPONENTS += $(xinit_path) 
	LOCAL_COMPONENTS += $(xtv_version_path)  
	LOCAL_COMPONENTS += $(deviceman_path) 
	LOCAL_COMPONENTS += $(coreporting_path)
	LOCAL_COMPONENTS += $(xdat_path)
endif

ifeq ($(NDS_PLATFORM),nwnp)
LOCAL_COMPONENTS := $(xtv_process_path)
endif #not nwnp