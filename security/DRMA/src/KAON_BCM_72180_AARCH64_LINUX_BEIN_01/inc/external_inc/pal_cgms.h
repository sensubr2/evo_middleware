/*  ================================================================================================
    Copyright © 2018-2019 by Synamedia. All rights reserved
    ================================================================================================
    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              Platform Abstraction Layer [PAL] header file for CGMS
    ============================================================================================= */

#ifndef PAL_CGMS_H
#define PAL_CGMS_H

#include <stdint.h>
#include "pal_common.h" /* for PAL_STATUS */

#ifdef __cplusplus
extern "C"
{
#endif

#define PAL_CGMS_COPY_FREELY    0x00    /* Unlimited copies may be made */
#define PAL_CGMS_COPY_NO_MORE   0x01    /* No more copies may be made */
#define PAL_CGMS_COPY_ONCE      0x02    /* One copy may be made */
#define PAL_CGMS_COPY_NEVER     0x03    /* No copy is allowed */


/*
1.  If the device does not have analog outputs, DRMA would still call PAL_CGMS_Set, but the implementation can ignore.
2.  If the device has analog outputs but does not support CGMS, DRMA would still call PAL_CGMS_Set:
    a.  In case cgms_enforcement is PAL_CGMS_ENFORCEMENT_REQUIRED:
        If “cgms_value” has any other value than PAL_CGMS_COPY_FREELY, drivers should prevent playback.
    b.  In case cgms_enforcement is PAL_CGMS_ENFORCEMENT_BEST_EFFORT:
        The implementation can ignore - meaning that driver will not prevent play
3.  If the device always engages CGMS 'copy never', DRMA would still call PAL_CGMS_Set, but the implementation can ignore.
4.  When PAL_CGMS_Set is called and CGMS is not already engaged, the implementation should engage CGMS with the CGMS value.
    If device is unable to engage:
    a.  In case cgms_enforcement is PAL_CGMS_ENFORCEMENT_REQUIRED:
        If “cgms_value” has any other value than PAL_CGMS_COPY_FREELY, drivers should prevent playback.
    b.  In case cgms_enforcement is PAL_CGMS_ENFORCEMENT_BEST_EFFORT:
        The implementation can ignore - meaning that failure to engage will not prevent play.
*/
#define PAL_CGMS_ENFORCEMENT_BEST_EFFORT    0x00
#define PAL_CGMS_ENFORCEMENT_REQUIRED       0x01


#define PAL_ANALOG_NO_OUTPUT                0x00000000  //  The STB does not have analog output
#define PAL_ANALOG_SUPPORTS_OUTPUT          0x00000001  //  The STB does have analog output
#define PAL_ANALOG_CAN_DISABLE_OUTPUT       0x00000002  //  The STB does have analog output that can be disabled
#define PAL_ANALOG_SUPPORTS_CGMS_A          0x00000004  //  The STB supports 2-bit CGMS_A

/*===========================================================================*/
/**  @brief PAL_CGMS_Set
This routine is called by the DRM Agent to set CGMS copy protection restriction.
This value should be set to drivers to enforce the restriction.

@param[in]     cgms_value           The CGMS value to set to drivers.
                                    See PAL_CGMS_XXX definitions for valid values.
@param[in]     cgms_enforcement     CGMS enforcement policy
                                    See PAL_CGMS_ENFORCEMENT_XXX definitions for valid values.

@retval #PAL_STATUS_OK   - the request succeeded
@retval #PAL_STATUS_FAIL - the request failed
*/
int32_t PAL_CGMS_Set(uint32_t cgms_value, uint32_t cgms_enforcement);


/*===========================================================================*/
/**  @brief PAL_ANALOG_GetCapabilities
This routine is called by the DRM Agent to retrieve the analog output capabilities supported by the STB

@param[in]     None
@param[out]    None

@retval a bitwise OR of teh following flags
            PAL_ANALOG_NO_OUTPUT            0x00000000  The STB does not have analog output
            PAL_ANALOG_SUPPORTS_OUTPUT      0x00000001  The STB does have analog output
            PAL_ANALOG_CAN_DISABLE_OUTPUT   0x00000002  The STB does have analog output that can be disabled
            PAL_ANALOG_SUPPORTS_CGMS_A      0x00000004  The STB supports 2-bit CGMS_A

*/
uint32_t PAL_ANALOG_GetCapabilities(void);
int32_t PAL_ANALOG_DisableAnalogOutput(void);

#ifdef __cplusplus
}
#endif

#endif /* PAL_CGMS_H */
