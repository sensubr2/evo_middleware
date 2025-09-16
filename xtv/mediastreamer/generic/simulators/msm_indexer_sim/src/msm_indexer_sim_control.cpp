#include "msm_indexer_sim_control.hpp"
#include "msm_indexer_sim_proxy.hpp"


extern "C"
{
    uint32_t MSM_INDEXER_SIM_CONTROL_GenFileHandle (void)
    {
	return MSM_INDEXER_SIM_MGR::GenFileHandle();
    }

    bool MSM_INDEXER_SIM_CONTROL_RegisterNextFileHandle(uint32_t file_handle)
    {
	return MSM_INDEXER_SIM_MGR::RegisterNextFileHandle(file_handle);
    }

    bool MSM_INDEXER_SIM_CONTROL_UnregisterNextFileHandle(void)
    {
	return MSM_INDEXER_SIM_MGR::UnregisterNextFileHandle();
    }
}
