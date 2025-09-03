/*
Copyright ((c)) NDS Limited 2005-2020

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
CDI Issue 25
*/

/*
CDI header file for the front panel text display device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_FPTEXTDISPLAY_H__
#define __NDS_CDI_FPTEXTDISPLAY_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define FP_TEXT_DISPLAY_CAP_V0    (0x00000001U)

/* Front Panel Text Display Feature definitions. */
#define FP_TEXT_DISPLAY_FEATURE_BACKLIGHT     (0x00000001U)
#define FP_TEXT_DISPLAY_FEATURE_LUMINOSITY    (0x00000002U)

/* FPTextDisplayCapsEx structure */
typedef struct FPTextDisplayCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} FPTextDisplayCapsEx;

/* FPTextDisplayCapsV0 structure */
typedef struct FPTextDisplayCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numRowsOfUnits;
    uint8_t   numUnitsInRow;
    uint8_t   numCharacterMaps;
} FPTextDisplayCapsV0;

/* FPTextDisplayRow structure */
typedef struct FPTextDisplayRow_cdi
{
    uint8_t  rowIndex;
    uint8_t  *text;
} FPTextDisplayRow;

/* FPTextDisplayRows structure */
typedef struct FPTextDisplayRows_cdi
{
    uint8_t           numRows;
    FPTextDisplayRow  *rows;
} FPTextDisplayRows;

/* FPTextDisplay Luminosity Scale Type definitions. */
#define FP_TEXT_DISPLAY_LUMINOSITY_LOG       (0x00000001U)
#define FP_TEXT_DISPLAY_LUMINOSITY_LINEAR    (0x00000002U)

/* FPTextDisplayLuminosityCaps structure */
typedef struct FPTextDisplayLuminosityCaps_cdi
{
    uint8_t  luminosityScaleType;
    uint8_t  numLuminosities;
} FPTextDisplayLuminosityCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define FP_TEXT_DISPLAY_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_GET_CAPS_EX,
             FPTextDisplayCapsEx *arg);
*/
#define FP_TEXT_DISPLAY_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+1U), FPTextDisplayCapsEx)

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_CONFIGURE,
             uint8_t *characterMap);
*/
#define FP_TEXT_DISPLAY_CONFIGURE                    (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+2U), uint8_t)

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_SET_ROWS,
             FPTextDisplayRows *rows);
*/
#define FP_TEXT_DISPLAY_SET_ROWS                     (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+3U), FPTextDisplayRows)

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_CONTROL,
             int control);
*/
#define FP_TEXT_DISPLAY_CONTROL                      (int)CDI_IOW_I(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+4U))

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_CLEAR);
*/
#define FP_TEXT_DISPLAY_CLEAR                        (int)CDI_IO(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+5U))

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_BACKLIGHT_CONTROL,
             int control);
*/
#define FP_TEXT_DISPLAY_BACKLIGHT_CONTROL            (int)CDI_IOW_I(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+6U))

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_GET_LUMINOSITY_CAPS,
             FPTextDisplayLuminosityCaps *arg);
*/
#define FP_TEXT_DISPLAY_GET_LUMINOSITY_CAPS          (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+7U), FPTextDisplayLuminosityCaps)

/* int ioctl(int fd,
             int request == FP_TEXT_DISPLAY_LUMINOSITY_CONTROL,
             uint8_t *luminosity);
*/
#define FP_TEXT_DISPLAY_LUMINOSITY_CONTROL           (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_FPTEXT_BASE+8U), uint8_t)

#endif
/* End of File. */
