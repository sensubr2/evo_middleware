#ifndef __MSM_INDEXER_SIM_CONTROL_HPP__
#define __MSM_INDEXER_SIM_CONTROL_HPP__
/**********************************************************************************/
/** The file is a light weight header to the simulator, intended to be included 
    by the testing environment. The header is light weight to avoid unneeded
    includes in testing envrionment.
**/
/**********************************************************************************/

/**********************************************************************************/
/* Includes: */
/**********************************************************************************/
#include <stdint.h>

/**********************************************************************************/
#ifdef __cplusplus
extern "C" 
{
#endif /* __cplusplus */
    uint32_t MSM_INDEXER_SIM_CONTROL_GenFileHandle (void);
    bool MSM_INDEXER_SIM_CONTROL_RegisterNextFileHandle(uint32_t file_handle);
    bool MSM_INDEXER_SIM_CONTROL_UnregisterNextFileHandle(void);
#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* __MSM_INDEXER_SIM_CONTROL_HPP__ */
