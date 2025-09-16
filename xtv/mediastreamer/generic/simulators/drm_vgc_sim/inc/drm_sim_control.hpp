#ifndef __DRM_SIM_CONTROL_HPP__
#define __DRM_SIM_CONTROL_HPP__

/* project include files - for XBOOL*/
#include "xtvtypes.h"
#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#include <stdint.h>

#ifdef __cplusplus
}
#endif /* __cplusplus */


#define DRM_SIM_CONTROL_UNDEFINED_MODE                 0x0
#define DRM_SIM_CONTROL_PLAYBACK_MODE                  0x1
#define DRM_SIM_CONTROL_RECORD_MODE                    0x2
#define DRM_SIM_CONTROL_RECORD_MULTIPLE_INDICES_MODE   0x3

#define DRM_SIM_CONTROL_VERSION_0     0x0
#define DRM_SIM_CONTROL_VERSION_1     0x1
#define DRM_SIM_CONTROL_VERSION_2     0x2
#define DRM_SIM_CONTROL_INPLACE       0x0
#define DRM_SIM_CONTROL_NO_INPLACE    0x1


#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

    void SetNextDRMMode(int mode);
    

    void SetNextDRMParams(
	uint32_t alignment,
	uint32_t chunk_min_size,
	uint32_t chunk_max_size,
	uint32_t granuality,
	int num_op,
	int inplace,
        XBOOL useIV);
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __DRM_SIM_CONTROL_HPP__ */
