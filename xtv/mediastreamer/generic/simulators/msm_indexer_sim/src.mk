CPPDEFINES += MS_MSM_INDEXER_SIM 

SRCS += $(SIMULATOR_SRC_INCLUDE_PATHS)/msm_indexer_sim/src/msm_indexer_sim.cpp \
	$(SIMULATOR_SRC_INCLUDE_PATHS)/msm_indexer_sim/src/msm_indexer_sim_proxy.cpp \
	$(SIMULATOR_SRC_INCLUDE_PATHS)/msm_indexer_sim/src/msm_indexer_sim_control.cpp

CPPINCLUDES += $(SIMULATOR_INCLUDE_PATHS)/msm_indexer_sim/inc

