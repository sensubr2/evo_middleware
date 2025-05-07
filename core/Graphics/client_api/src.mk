#ifeq ($(strip $(FEATURE_MULTIPROCESS_FRAMEWORK)), used)
include rpc_client/src.mk
#endif
