XTV_PROJECT_DEFINES += XTVSER_FEATURE_IP_ABR_STREAMING
ifeq ($(findstring ABR_HTTP_CLIENT_SYNC_SUPPORT, $(PROJECT_DEFINES)), ABR_HTTP_CLIENT_SYNC_SUPPORT)
XTV_MAKE_ARGS += MS_ENABLE_ABR=true
else
ifeq ($(findstring ABR_HTTP_CLIENT_ASYNC_SUPPORT, $(PROJECT_DEFINES)), ABR_HTTP_CLIENT_ASYNC_SUPPORT)
ifeq ($(findstring ENABLE_MPEG_DASH, $(PROJECT_DEFINES)), ENABLE_MPEG_DASH)
$(error "Co-existence of HLS(MS/abrsrc_async) and DASH(AVCU) is NOT possible at the moment.")
else
XTV_MAKE_ARGS += MS_ENABLE_ABR=true
endif
else
#Neither sync nor async is enabled, no need to enable ABR
endif
endif
