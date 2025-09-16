/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdiosd.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   jhlee  $$Date:   Sep 17 2007 17:03:10  $
*
******************************************************************************/

#ifndef _HDIOSD_H
#define _HDIOSD_H



/* start addresses of the background page */

#define BG_PAGE_X_ADDRESS 0x8000
#define BG_PAGE_Y_ADDRESS 0x8000

/* Error Status Codes for OSD Functions */
#define FADE_IN_PROGRESS 16

typedef enum osd_formats
{
    RGB_565      = 0x0001,
    ARGB_1555    = 0x0002,   /* 15...0 ARGB */
    ARGB_4444    = 0x0004,   /* 15...0 ARGB */
    PALETTE      = 0x0008,
    ARGB_8888    = 0x0010,   /* 31...0 ARGB */
    AYUV_8888    = 0x0020,
    ABGR_1555    = 0x0040,   /* 15...0 ABGR */
    ABGR_4444    = 0x0080,   /* 15...0 ABGR */
    ABGR_8888    = 0x0100,   /* 31...0 ABGR */
    RGBA_5551    = 0x0200,   /* 15...0 RGBA */
    RGBA_4444    = 0x0400,   /* 15...0 RGBA */
    RGBA_8888    = 0x0800    /* 31...0 RGBA */
} OSD_FORMATS;

typedef struct osdrgbacolour
{
    UBYTE r;
    UBYTE g;
    UBYTE b;
    UBYTE a;
} OSDRGBACOLOUR;

typedef struct osd_true_colour_pixel_data
{
    OSD_FORMATS formats;
    union
    {
        OSDRGBACOLOUR rgba;
        OSDYUVCOLOUR yuvt;
    } pixeldata;
} OSD_TRUE_COLOUR_PIXEL_DATA;

extern HDI_STATUS CORESetOSDCapability (BOOLEAN      OSD_625_line,
                                        COLOUR_DEPTH supported_colours);

extern HDI_STATUS CORESetOSDAreaCapability (USHORT  max_areas,
                                            BOOLEAN overlap_diff_format_areas);

extern HDI_STATUS CORESetOSDFormats (OSD_FORMATS formats_supported);

extern HDI_STATUS HDIOSDDisplay (BOOLEAN display_OSD);
extern HDI_STATUS HDISetOSDActivePage (OSD_PAGES OSD_page);

extern HDI_STATUS HDICreateOSDArea (USHORT x,
                                    USHORT y,
                                    USHORT width,
                                    USHORT height,
                                    COLOUR_DEPTH num_colours,
                                    OSDYUVCOLOUR *palette_p,
                                    TAG *area_tag_p);
extern HDI_STATUS HDIDeleteOSDArea (TAG area_tag);
extern HDI_STATUS HDIShowOSDArea (TAG area_tag);
extern HDI_STATUS HDIHideOSDArea (TAG area_tag);

extern HDI_STATUS HDISetOSDAreaPalette (TAG          area_tag,
                                        OSDYUVCOLOUR *palette_p);
extern HDI_STATUS HDISetOSDAreaPaletteColour (TAG          area_tag,
                                              OSDYUVCOLOUR *palette_p,
                                              UBYTE        element);
extern HDI_STATUS HDIClearOSDArea (TAG   area_tag,
                                   UBYTE background_colour);
extern HDI_STATUS HDIClearOSDAreaEx (TAG   area_tag,
                                   OSD_TRUE_COLOUR_PIXEL_DATA background_colour);

extern HDI_STATUS HDISlideOSDArea (TAG area_tag, BOOLEAN direction_down, USHORT slide_duration );

extern HDI_STATUS HDIMoveOSDArea (TAG    area_tag,
                                  USHORT new_x,
                                  USHORT new_y);
extern HDI_STATUS HDIDrawOSDRow (TAG    area_tag,
                                 USHORT area_x,
                                 USHORT area_y,
                                 UBYTE  *write_data_p,
                                 USHORT num_pixels);
extern HDI_STATUS HDIReadOSDRow (TAG    area_tag,
                                 USHORT area_x,
                                 USHORT area_y,
                                 UBYTE  *read_data_p,
                                 USHORT num_pixels);
extern HDI_STATUS HDICopyOSDBlock (TAG    src_area_tag,
                                   TAG    dest_area_tag,
                                   USHORT src_x,
                                   USHORT src_y,
                                   USHORT width,
                                   USHORT height,
                                   USHORT dest_x,
                                   USHORT dest_y);

extern HDI_STATUS HDIFadeOSDArea (TAG area_tag,
                                  BOOLEAN fade_out,
                                  USHORT fade_duration );

extern HDI_STATUS HDIOSDRetrieveScanlinePointer(TAG area,
                                                ULONG scanline,
                                                void **rPointer);

extern HDI_STATUS HDISetOSDFormatXt(TAG area_tag, OSD_FORMATS format_required);

/*
** OSD functions for High Definition boxes
*/
#define SCALING_1 (0x00000001)
#define SCALING_2 (0x00000002)
#define SCALING_3 (0x00000004)
#define SCALING_4 (0x00000008)
#define SCALING_5 (0x00000010)
#define SCALING_6 (0x00000020)
#define SCALING_7 (0x00000040)
#define SCALING_8 (0x00000080)
#define SCALING_9 (0x00000100)
#define SCALING_10 (0x00000200)
#define SCALING_11 (0x00000400)
#define SCALING_12 (0x00000800)
#define SCALING_13 (0x00001000)
#define SCALING_14 (0x00002000)
#define SCALING_15 (0x00004000)
#define SCALING_16 (0x00008000)

typedef enum hdi_surface_flags
{
    HDI_BACKBUFFER  = 1,
    HDI_PRIMARY     = 2,
    HDI_SECONDARY   = 3
} HDI_SURFACE_FLAGS;

typedef struct hdi_rect
{
    SHORT x;
    SHORT y;
    USHORT width;
    USHORT height;
    UBYTE surface_no;
} HDI_RECT;

typedef enum hdi_osd_flip_time
{
    HDI_OSD_FLIP_VSYNC  = 1,
    HDI_OSD_FLIP_VSYNC2 = 2,
    HDI_OSD_FLIP_VSYNC3 = 4
} HDI_OSD_FLIP_TIME;

typedef enum hdi_blit_mode
{
    HDI_BLIT_MODE_FILL               = 0x01,
    HDI_BLIT_MODE_COPY               = 0x02,
    HDI_BLIT_MODE_SKIP_COLOUR        = 0x04,
    HDI_BLIT_MODE_REPLACE_COLOUR     = 0x08,
    HDI_BLIT_MODE_BLEND_SRC_OVER     = 0x10,
    HDI_BLIT_MODE_BLEND_DST_OVER     = 0x20,
    HDI_BLIT_MODE_MASK               = 0x40
} HDI_BLIT_MODE;

typedef struct hdi_bitmap
{
    USHORT width;
    USHORT height;
    UBYTE *bitmap;
    ULONG reserved;
} HDI_BITMAP;

typedef struct hdi_surface
{
    UBYTE  surface_number;
}HDI_SURFACE;

typedef enum hdi_blitter_buffer_type
{
    HDI_BLITTER_BUFFER_TYPE_SURFACE = 1,
    HDI_BLITTER_BUFFER_TYPE_BITMAP  = 2
}HDI_BLITTER_BUFFER_TYPE;

typedef union hdi_blitter_buffer
{
    HDI_SURFACE surface;
    HDI_BITMAP bitmap;
}HDI_BLITTER_BUFFER;

typedef struct hdi_blitter_param
{
    SHORT x;
    SHORT y;
    USHORT width;
    USHORT height;
    UBYTE global_alpha;
    UBYTE reserved[3];
    HDI_BLITTER_BUFFER_TYPE blitter_buffer_type;
    HDI_BLITTER_BUFFER blitter_buffer;
}HDI_BLITTER_PARAM;

typedef enum hdi_blitter_scaling_type
{
    HDI_BLITTER_NO_SCALING  	   = 0x00,
    HDI_BLITTER_CONTINUOUS_SCALING = 0x01,
    HDI_BLITTER_DISCRETE_SCALING   = 0x02
} HDI_BLITTER_SCALING_TYPE;

typedef struct blitter_continuous_scaling_factor
{
    USHORT  max_upscale_hor;
    USHORT  max_upscale_ver;
    USHORT  max_downscale_hor;
    USHORT  max_downscale_ver;
} BLITTER_CONTINUOUS_SCALING_FACTOR;

typedef struct blitter_discrete_scaling_factor
{
    ULONG upscale_hor;
    ULONG upscale_ver;
    ULONG downscale_hor;
    ULONG downscale_ver;
} BLITTER_DISCRETE_SCALING_FACTOR;

typedef struct hdi_blitter_scaling_caps
{
    HDI_BLITTER_SCALING_TYPE type;
    union
    {
        BLITTER_CONTINUOUS_SCALING_FACTOR continuous_capability;
        BLITTER_DISCRETE_SCALING_FACTOR discrete_capability;
    } scaling_parameters;
} HDI_BLITTER_SCALING_CAPS;

typedef struct hdi_blitter_caps
{
    ULONG supported_operations;
    UBYTE cpu_cache_enabled;
    UBYTE global_alpha_support;
    UBYTE reserved[2];
    HDI_BLITTER_SCALING_CAPS scaler_capability;
} HDI_BLITTER_CAPS;


extern HDI_STATUS HDIOSDBlt(HDI_RECT *dest_p,
                     HDI_RECT *source_p,
                     void *colour_p);

extern HDI_STATUS HDIOSDSurfaceFlip(UBYTE old_surface,
                      UBYTE new_surface,
                      HDI_OSD_FLIP_TIME  flip_time);

extern HDI_STATUS HDIOSDGetVRAM(UBYTE surface_no,
                         OSD_FORMATS format,
                         USHORT width,
                         USHORT height,
                         HDI_SURFACE_FLAGS surface_f);


extern HDI_STATUS HDIOSDRetrieveSurfacelinePointerXt(
                            UBYTE surface_no,
                            ULONG line_no,
                            void **rpointer);


extern HDI_STATUS HDIOSDSetActiveSurfaceXt(DEVICE_NO device,
                      UBYTE surface_no,
                      BOOLEAN surface,
                      BOOLEAN follow_vw);

extern HDI_STATUS HDIOSDSetSurfaceBaseXt(DEVICE_NO device,
                      UBYTE surface_no);


extern HDI_STATUS HDIOSDSetSurfacePalette(UBYTE surface_no,
                                OSDYUVCOLOUR *palette_p);

extern HDI_STATUS HDIOSDSetSurfacePaletteColour(UBYTE surface_no,
                                         OSDYUVCOLOUR *palette_p,
                                         UBYTE element);


extern HDI_STATUS HDIOSDSetSurfaceZOrder(DEVICE_NO device, UBYTE number_s, UBYTE *surface_list_p);

extern HDI_STATUS HDIOSDFreeVRAM(UBYTE Surface_no);

extern HDI_STATUS HDIOSDSurfaceFlush(HDI_RECT *rect);

extern HDI_STATUS HDIOSDBltEx(HDI_BLITTER_PARAM *dest_p,
                              HDI_BLITTER_PARAM *source_p,
                              HDI_BLIT_MODE blit_mode,
                              void* colour1_p,
                              void* colour2_p);

extern HDI_STATUS HDIOSDGetBlitterCapability(OSD_FORMATS osd_format,
                                      HDI_BLITTER_CAPS *capability_p);

extern HDI_STATUS HDIOSDGetVRAMEx(ULONG size, void **memory_p);

extern HDI_STATUS HDIOSDFreeVRAMEx(void);

#endif /* #ifndef _HDIOSD.H */
