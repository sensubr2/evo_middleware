/*
Copyright ((c)) NDS Limited 2005-2022

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25 Amendment 6
*/

/*
CDI header file for the front panel indicator device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_FPINDICATOR_H__
#define __NDS_CDI_FPINDICATOR_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* FP_INDICATOR_EVENT_PATTERN_COMPLETED definitions. */
#define FP_INDICATOR_EVENT_PATTERN_COMPLETED    (0x00000001U)

/* FP_INDICATOR_COLOUR_SUPPORTED definitions. */
#define FP_INDICATOR_COLOUR_SUPPORTED       (0x00000001U)
#define FP_INDICATOR_COLOUR_NOTSUPPORTED    (0x00000002U)

/* FP_INDICATOR_FEATURE_SUPPORTED definitions. */
#define FP_INDICATOR_FEATURE_LUMINOSITY    (0x00000001U)
#define FP_INDICATOR_FEATURE_COLOUR        (0x00000002U)

#define FP_INDICATOR_CAP_V0 (0x00000000)

/* FPIndicatorControl structure */
typedef struct FPIndicatorControl_cdi
{
    uint32_t  indicatorIndex;
    uint32_t  state;
    uint32_t  luminosity;
} FPIndicatorControl;

/* FPIndicatorProperties structure */
typedef struct FPIndicatorProperties_cdi
{
    uint32_t  indicatorIndex;
    uint32_t  numStates;
    uint32_t  numLuminosities;
    uint32_t  colourSupport;
} FPIndicatorProperties;

/* FPIndicatorControlEx structure */
typedef struct FPIndicatorControlEx_cdi
{
    uint32_t  indicatorIndex;
    uint32_t  state;
    uint32_t  luminosity;
    uint32_t  colour;
} FPIndicatorControlEx;

/* FPIndicatorControls structure */
typedef struct FPIndicatorControls_cdi
{
    uint32_t            numIndicators;
    FPIndicatorControl  *indicators;
} FPIndicatorControls;

/* FPIndicatorControlsEx structure */
typedef struct FPIndicatorControlsEx_cdi
{
    uint32_t              numIndicators;
    FPIndicatorControlEx  *indicators;
} FPIndicatorControlsEx;

/* FPIndicatorCaps structure */
typedef struct FPIndicatorCaps_cdi
{
    uint32_t  indicatorIndex;
    uint32_t  numStates;
    uint32_t  numLuminosities;
} FPIndicatorCaps;

/* FPIndicatorPatternCaps structure */
typedef struct FPIndicatorPatternCaps_cdi
{
    uint8_t   numPatternsMax;
    uint8_t   numFixedPatterns;
    uint8_t   numStepsPerPatternMax;
    uint32_t  indicatorIndexStart;
    uint32_t  indicatorIndexEnd;
    uint32_t  intervalMin;
    uint32_t  intervalMax;
} FPIndicatorPatternCaps;

/* FPIndicatorFixedPatternCaps structure */
typedef struct FPIndicatorFixedPatternCaps_cdi
{
    uint8_t   patternIndex;
    uint8_t   numStepsInPattern;
    uint32_t  indicatorIndexStart;
    uint32_t  indicatorIndexEnd;
} FPIndicatorFixedPatternCaps;

/* FPIndicatorPatternSet structure */
typedef struct FPIndicatorPatternSet_cdi
{
    uint8_t              patternIndex;
    FPIndicatorControls  *patternEntries;
    uint8_t              numPatternEntries;
} FPIndicatorPatternSet;

/* FPIndicatorPatternStart structure */
typedef struct FPIndicatorPatternStart_cdi
{
    uint8_t   patternIndex;
    uint8_t   patternStepIndex;
    uint8_t   numIterations;
    uint32_t  interval;
} FPIndicatorPatternStart;

/* FPIndicatorCapsV0 structure */
typedef struct FPIndicatorCapsV0_cdi
{
    uint32_t  features;
    uint32_t  numIndicators;
} FPIndicatorCapsV0;

/* FPIndicatorCapsEx structure */
typedef struct FPIndicatorCapsEx_cdi
{
    uint32_t  version;
    void *    *capability;
    uint32_t  capabilitySize;
} FPIndicatorCapsEx;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == FP_INDICATOR_GET_COUNT,
             uint32_t *count);
*/
#define FP_INDICATOR_GET_COUNT                      (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == FP_INDICATOR_GET_CAPS,
             FPIndicatorCaps *arg);
*/
#define FP_INDICATOR_GET_CAPS                       (int)CDI_IORW_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+1U), FPIndicatorCaps)

/* int ioctl(int fd,
             int request == FP_INDICATOR_CONTROL,
             FPIndicatorControls *arg);
*/
#define FP_INDICATOR_CONTROL                        (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+2U), FPIndicatorControls)

/* int ioctl(int fd,
             int request == FP_INDICATOR_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define FP_INDICATOR_SUBSCRIBE_EVENTS               (int)CDI_IOW_I(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+3U))

/* int ioctl(int fd,
             int request == FP_INDICATOR_GET_EVENTS,
             int *events);
*/
#define FP_INDICATOR_GET_EVENTS                     (int)CDI_IOR_I(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+4U))

/* int ioctl(int fd,
             int request == FP_INDICATOR_GET_PATTERN_CAPS,
             FPIndicatorPatternCaps *arg);
*/
#define FP_INDICATOR_GET_PATTERN_CAPS               (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+5U), FPIndicatorPatternCaps)

/* int ioctl(int fd,
             int request == FP_INDICATOR_GET_FIXED_PATTERN_CAPS,
             FPIndicatorFixedPatternCaps *arg);
*/
#define FP_INDICATOR_GET_FIXED_PATTERN_CAPS         (int)CDI_IORW_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+6U), FPIndicatorFixedPatternCaps)

/* int ioctl(int fd,
             int request == FP_INDICATOR_SET_PATTERN,
             FPIndicatorPatternSet *pattern);
*/
#define FP_INDICATOR_SET_PATTERN                    (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+7U), FPIndicatorPatternSet)

/* int ioctl(int fd,
             int request == FP_INDICATOR_START_PATTERN,
             FPIndicatorPatternStart *arg);
*/
#define FP_INDICATOR_START_PATTERN                  (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+8U), FPIndicatorPatternStart)

/* int ioctl(int fd,
             int request == FP_INDICATOR_STOP_PATTERN,
             uint8_t *patternStepIndex);
*/
#define FP_INDICATOR_STOP_PATTERN                   (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+9U), uint8_t)

/* int ioctl(int fd,
             int request == FP_INDICATOR_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define FP_INDICATOR_GET_CAPS_EX_VERSIONS           (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+10U), uint32_t)

/* int ioctl(int fd,
             int request == FP_INDICATOR_GET_CAPS_EX,
             FPIndicatorCapsEx *arg);
*/
#define FP_INDICATOR_GET_CAPS_EX                    (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+11U), FPIndicatorCapsEx)

/* int ioctl(int fd,
             int request == FP_INDICATOR_GET_PROPERTIES,
             FPIndicatorProperties *arg);
*/
#define FP_INDICATOR_GET_PROPERTIES                 (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+12U), FPIndicatorProperties)

/* int ioctl(int fd,
             int request == FP_INDICATOR_CONTROL_EX,
             FPIndicatorControlsEx *arg);
*/
#define FP_INDICATOR_CONTROL_EX                     (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_FPIND_BASE+13U), FPIndicatorControlsEx)

#endif
/* End of File. */
