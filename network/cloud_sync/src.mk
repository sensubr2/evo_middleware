ifeq ($(FEATURE_CLOUD_SYNC), used)
    COMPONENT_C_FILES+=src/cloud_sync.c
    COMPONENT_C_FILES+=src/service/src/sek_update.c
ifeq ($(FEATURE_VOD_DLD_SUPPORT), used)
    COMPONENT_C_FILES+=src/vod_dld/src/vod_dld_sync.c
endif
endif

ifeq ($(FEATURE_SYNC_LOCAL_PLANNER_TO_CLOUD), withshadow)
    COMPONENT_C_FILES+=src/bookings/src/linear_booking_sync.c
    COMPONENT_C_FILES+=src/bookings/src/linear_booking_lps.c
endif

ifeq ($(FEATURE_SYNC_LOCAL_PLANNER_TO_CLOUD), withoutshadow)
    COMPONENT_C_FILES+=src/bookings/src/linear_booking_sync.c
endif


