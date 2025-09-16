CPPDEFINES += MS_DRM_VIDEOGUARD_SIM 

SRCS += $(SIMULATOR_SRC_INCLUDE_PATHS)/drm_vgc_sim/src/drm_sim_server.cpp \
	$(SIMULATOR_SRC_INCLUDE_PATHS)/drm_vgc_sim/src/drm_sim_client.cpp \
	$(SIMULATOR_SRC_INCLUDE_PATHS)/drm_vgc_sim/src/vgc_drm_content_proxy.cpp

CPPINCLUDES += $(SIMULATOR_INCLUDE_PATHS)/drm_vgc_sim/drm_inc \
	$(SIMULATOR_INCLUDE_PATHS)/drm_vgc_sim/inc


