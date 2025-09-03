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
CDI header file for the blender device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_BLENDER_H__
#define __NDS_CDI_BLENDER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Blender CapVersion definitions. */
#define BLENDER_CAP_V0    (0x00000001U)
#define BLENDER_CAP_V1    (0x00000002U)
#define BLENDER_CAP_V2    (0x00000004U)

/* BlenderSurfaceZlistPositions structure */

/* Obsolete:
   The following definition for BlenderSurfaceZlistPositions is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlenderSurfaceZlistPositions_cdi
{
    uint8_t   surfaceId;
    uint32_t  zlistPositions;
} BlenderSurfaceZlistPositions;

/* BlenderBackgroundColour structure */
typedef struct BlenderBackgroundColour_cdi
{
    uint32_t  format;
    uint32_t  colour;
} BlenderBackgroundColour;

/* BlenderCapsEx structure */
typedef struct BlenderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} BlenderCapsEx;

/* BlenderCaps structure */

/* Obsolete:
   The following definition for BlenderCaps is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlenderCaps_cdi
{
    Dimension  canvasDimensionsMax;
    uint8_t    zListDepth;
    uint8_t    backgroundColour;
    uint32_t   backgroundColourPixelFormats;
    uint8_t    numSurfaces;
} BlenderCaps;

typedef BlenderCaps BlenderCapsV0;

/* Blender Capability definitions. */
#define BLENDER_FEATURE_VSYNC_CONTROL        (0x00002000U)
#define BLENDER_FEATURE_MASTERING_CONTROL    (0x00004000U)

/* BlenderCapsV1 structure */

/* Obsolete:
   The following definition for BlenderCapsV1 is obsolete
   as of CDI [version 2] Issue 20.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlenderCapsV1_cdi
{
    Dimension  canvasDimensionsMax;
    uint8_t    zListDepth;
    uint8_t    backgroundColour;
    uint32_t   backgroundColourPixelFormats;
    uint8_t    numViewports;
} BlenderCapsV1;

/* BlenderCapsV2 structure */
typedef struct BlenderCapsV2_cdi
{
    uint32_t   features;
    Dimension  canvasDimensionsMax;
    uint8_t    zListDepth;
    uint8_t    backgroundColour;
    uint32_t   backgroundColourPixelFormats;
    uint8_t    numViewports;
} BlenderCapsV2;

/* BlenderViewportZlistPositions structure */
typedef struct BlenderViewportZlistPositions_cdi
{
    uint8_t   viewportId;
    uint32_t  zlistPositions;
} BlenderViewportZlistPositions;

/* Blender Z-list Null Entry definitions. */
#define BLENDER_ZLIST_ENTRY_NULL    (0xFFU)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == BLENDER_GET_CAPS,
             BlenderCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl BLENDER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLENDER_GET_CAPS                             (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+0U), BlenderCaps)

/* int ioctl(int fd,
             int request == BLENDER_GET_SURFACE_ZLIST_POSITIONS,
             BlenderSurfaceZlistPositions *arg);
*/

/* Obsolete:
   The following definition for ioctl BLENDER_GET_SURFACE_ZLIST_POSITIONS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLENDER_GET_SURFACE_ZLIST_POSITIONS          (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+1U), BlenderSurfaceZlistPositions)

/* int ioctl(int fd,
             int request == BLENDER_SET_CANVAS_DIMENSIONS,
             Dimension *blenderCanvasDimensions);
*/
#define BLENDER_SET_CANVAS_DIMENSIONS                (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+2U), Dimension)

/* int ioctl(int fd,
             int request == BLENDER_SET_BACKGROUND_COLOUR,
             BlenderBackgroundColour *arg);
*/
#define BLENDER_SET_BACKGROUND_COLOUR                (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+3U), BlenderBackgroundColour)

/* int ioctl(int fd,
             int request == BLENDER_SET_ZLIST,
             uint8_t *blenderZlist);
*/

/* Obsolete:
   The following definition for ioctl BLENDER_SET_ZLIST
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLENDER_SET_ZLIST                            (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+4U), uint8_t)

/* int ioctl(int fd,
             int request == BLENDER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define BLENDER_GET_CAPS_EX_VERSIONS                 (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+5U), uint32_t)

/* int ioctl(int fd,
             int request == BLENDER_GET_CAPS_EX,
             BlenderCapsEx *arg);
*/
#define BLENDER_GET_CAPS_EX                          (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+6U), BlenderCapsEx)

/* int ioctl(int fd,
             int request == BLENDER_GET_VIEWPORT_ZLIST_POSITIONS,
             BlenderViewportZlistPositions *arg);
*/
#define BLENDER_GET_VIEWPORT_ZLIST_POSITIONS         (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+7U), BlenderViewportZlistPositions)

/* int ioctl(int fd,
             int request == BLENDER_SET_ZLIST_EX,
             uint8_t *blenderZlist);
*/
#define BLENDER_SET_ZLIST_EX                         (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+8U), uint8_t)

/* int ioctl(int fd,
             int request == BLENDER_WAIT_FOR_VSYNC,
             int count);
*/
#define BLENDER_WAIT_FOR_VSYNC                       (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+9U))

/* int ioctl(int fd,
             int request == BLENDER_VSYNC_CONTROL,
             int control);
*/
#define BLENDER_VSYNC_CONTROL                        (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+10U))

/* int ioctl(int fd,
             int request == BLENDER_SET_MASTER_VIEWPORT,
             uint8_t viewportId);
*/
#define BLENDER_SET_MASTER_VIEWPORT                  (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLENDER_BASE+11U), uint8_t)

#endif
/* End of File. */
