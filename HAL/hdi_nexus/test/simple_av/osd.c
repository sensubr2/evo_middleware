/***************************************************************************
 *  Copyright (c) 2005-2011, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: osd.c $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1 $
 *  $brcm_Date: 9/30/11 5:22p $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/test/simple_av/osd.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1   9/30/11 5:22p sureshkn
 * CSP460873: Enable Area API based OSD testing in SimpleAV
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   5/21/09 10:16a cnovak
 * CSP231784: Trying to get the OSD test at least partially running again.
 * 
 * cnovak_97454_NDS_HDI4/2   10/8/07 3:42p cnovak
 * CSP115844: Working on test support. Not working yet.
 * 
 * cnovak_97454_NDS_HDI4/1   9/17/07 6:18p cnovak
 * CSP114793:
 * 
 * HDI97401_Integration/songw_97401_NDS_HDI42/1   10/23/06 12:54p songw
 * Migrate to HDOSD interfaces
 * 
 * 1   2/24/05 1:09p cnovak
 * Helper file for gfx surfaces.
 * 
 ***************************************************************************/
 
#include <stdio.h>

#include "type.h"
#include "hditype.h"
#include "hdiosd.h"

#include "bstd.h"       /* standard types */

/****************************************************************************
    Defines & Macros
****************************************************************************/
#define TEST_SHOW(x)  if( (++is_show[(x)])%2 ) { HDIShowOSDArea(area[(x)]); } else {HDIHideOSDArea(area[(x)]);}

#define OSD_FULL_PAGE_WIDTH     720
#define OSD_FULL_PAGE_HEIGHT    576

#define OSD_PRI_SURFACE_NUM     1
#define OSD_BACK_SURFACE_NUM    2

#define OSD_DEVICE_NUM          0

#define X_START     4
#define Y_START     4
#define WIDTH       716
#define HEIGHT      80

/* !!! ------------------------ TYPE DEFINES ---------------------------------- */
 
/* !!! ------------------------ GLOBAL VARIABLES ------------------------------ */
unsigned long argbPalette[16] = 
{
    0x00000000, /* Black */
    0xFFFF0000, /* Red */
    0x8000FF00, /* Green */
    0x800000FF, /* Blue */
    0xFFFFFF00, /* Yellow */
    0xFFFF00FF, /* Purple */
    0xFF00FFFF, /* Cyan */
    0xFFFFFFFF, /* White */
    0xFF404040, 
    0xFF800000, /* Dk Red */
    0xFF008000, /* Dk Green */
    0xFF000080, /* Dk Blue */
    0xFF808000, /* Muddy Yellow */
    0xFF008080, 
    0xFF800080, 
    0xFF808080
};

OSDYUVCOLOUR    palette[256];
   
/* !!! ------------------------ PRIVATE FUNCTION PROPOTYPE -------------------- */
static HDI_STATUS OSD_P_InitYuvPalette(void);
static uint32_t argb_to_yuva(unsigned long argb);

/* !!! ------------------------ EXTERN FUNCTION PROPOTYPE --------------------- */



/* ----------------------------------------------------------------------------
 *  test_osd
 */

/****************************************************************************
****************************************************************************/
HDI_STATUS 
OSD_P_InitSurface(void)
{
    bool bPalettePrimary = true;

    /* Topmost primary surface */
    if (bPalettePrimary) {
        HDIOSDGetVRAM(OSD_PRI_SURFACE_NUM, PALETTE, OSD_FULL_PAGE_WIDTH, OSD_FULL_PAGE_HEIGHT, HDI_PRIMARY);
    //    HDIOSDGetVRAM(2, PALETTE, OSD_FULL_PAGE_WIDTH, OSD_FULL_PAGE_HEIGHT, HDI_BACKBUFFER);
        HDIOSDSetSurfacePalette(OSD_PRI_SURFACE_NUM, palette);
    //    HDIOSDSetSurfacePalette(2, palette);
    } else {
        HDIOSDGetVRAM(OSD_PRI_SURFACE_NUM, ARGB_8888, OSD_FULL_PAGE_WIDTH, OSD_FULL_PAGE_HEIGHT, HDI_PRIMARY);
    }

    HDIOSDSetSurfaceBaseXt(OSD_DEVICE_NUM, OSD_PRI_SURFACE_NUM);
//    HDIOSDSetSurfaceBaseXt(OSD_DEVICE_NUM, 2);

    /* We have only one primary surface */
//    HDIOSDSetSurfaceZOrder(OSD_DEVICE_NUM, 1, layer);
    {
        UBYTE black = 0, red = 1, green = 2, blue = 3;
        HDI_RECT fullR = {0, 0, OSD_FULL_PAGE_WIDTH, OSD_FULL_PAGE_HEIGHT, OSD_PRI_SURFACE_NUM};
        HDI_RECT rectR = {100, 100, 200, 20, OSD_PRI_SURFACE_NUM};
        HDI_RECT rectG = {100, 120, 200, 20, OSD_PRI_SURFACE_NUM};
        HDI_RECT rectB = {100, 140, 200, 20, OSD_PRI_SURFACE_NUM};

        if (bPalettePrimary) {
            /* Fill the three color bars */
            HDIOSDBlt(&fullR, NULL, &black);
            HDIOSDBlt(&rectR, NULL, &red);
            HDIOSDBlt(&rectG, NULL, &green);
            HDIOSDBlt(&rectB, NULL, &blue);
        } else {
            HDIOSDBlt(&fullR, NULL, &argbPalette[black]);
            HDIOSDBlt(&rectR, NULL, &argbPalette[red]);
            HDIOSDBlt(&rectG, NULL, &argbPalette[green]);
            HDIOSDBlt(&rectB, NULL, &argbPalette[blue]);
        }
    }

//    HDIOSDSetActiveSurfaceXt(0, 1, FALSE, FALSE);
    
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
OSD_P_InitArea(void)
{
    TAG     area[6];
    int     is_show[6];

    memset(is_show, 0, sizeof(int)*6);
    
    /* Create OSD area on page 0 */
    ////HDICreateOSDArea (40, 480 - 40, WIDTH - 80, 20, FOUR_COLOURS, 0, &(area[0]));
    HDICreateOSDArea (40, 480 - 40, WIDTH - 80, 20, TWO_FIVE_SIX_COLOURS, 0, &(area[0]));
    HDISetOSDAreaPalette(area[0], palette); 
    HDIClearOSDArea(area[0], 0x1);


    HDIOSDDisplay(1);
    
#if 1
    HDICreateOSDArea (40, 100, 720/2 - 40, 80, SIXTEEN_COLOURS, palette, &(area[1]) );
    HDIClearOSDArea(area[1], 2);

    HDICreateOSDArea (720/2, 200, 720/2 - 40, 80, SIXTEEN_COLOURS, palette, &(area[2]) );
    HDIClearOSDArea(area[2], 3);

    /* Post an OSD surface without asking */
    TEST_SHOW(0)
    TEST_SHOW(1)
    TEST_SHOW(2)
#endif
    
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
osd_init(void) 
{
    HDI_STATUS status;

    OSD_P_InitYuvPalette();
    
    /* Try to create a primary surface. If it works, continue with Surface API */
    status = HDIOSDGetVRAM(OSD_PRI_SURFACE_NUM, ARGB_8888, OSD_FULL_PAGE_WIDTH, OSD_FULL_PAGE_HEIGHT, HDI_PRIMARY);
//    status = HDIOSDGetVRAM(OSD_PRI_SURFACE_NUM, PALETTE, OSD_FULL_PAGE_WIDTH, OSD_FULL_PAGE_HEIGHT, HDI_PRIMARY);
    if (status == OK) {
        printf("Initialize Surface OSD\n");
        HDIOSDFreeVRAM(OSD_PRI_SURFACE_NUM);
        OSD_P_InitSurface();
    } else {
        printf("Initialize Area OSD\n");
        OSD_P_InitArea();
    }

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
osd_display(bool bShow) 
{
    if (0) {
        HDIOSDDisplay(bShow);
        return HDIOSDSetActiveSurfaceXt(OSD_DEVICE_NUM, OSD_PRI_SURFACE_NUM, bShow, FALSE);
    } else {
        return HDIOSDDisplay(bShow);
    }
}

/****************************************************************************
****************************************************************************/

/* ---------------------------------------------------------------------------- */
static HDI_STATUS
OSD_P_InitYuvPalette(void)
{
   USHORT          x, y;
   unsigned long   yuva;    
   UBYTE           colour_index;
   UBYTE           palette_value;
   ////OSDYUVCOLOUR    palette_colour;

   /* Setup colour palette */
   x = 0;
   for(colour_index =0; colour_index<16; colour_index++)
   {
        yuva = argb_to_yuva(argbPalette[colour_index]);
        palette[x].y = (yuva >> 24) & 0xFF;
        palette[x].u = (yuva >> 16) & 0xFF;
        palette[x].v = (yuva >> 8 ) & 0xFF;
        palette[x].transp = yuva & 0xFF;
        x++;
    }
    /* R->G */
    palette_value = 8;
    for( y=0; y<80; y++)
    {
        yuva = (0xFF<<24) | ((0xFF - palette_value) << 16) | (palette_value<<8) | 0;
        yuva = argb_to_yuva(yuva);
        palette[x].y = (yuva >> 24) & 0xFF;
        palette[x].u = (yuva >> 16) & 0xFF;
        palette[x].v = (yuva >> 8 ) & 0xFF;
        palette[x].transp = yuva & 0xFF;
        palette_value += 3;
        x++;
    }
    
    /* G->B */
    palette_value = 8;
    for( y=0; y<80; y++)
    {
        yuva = (0xFF<<24) | 0 | ((0xFF - palette_value) << 8) | (palette_value); 
        yuva = argb_to_yuva(yuva);
        palette[x].y = (yuva >> 24) & 0xFF;
        palette[x].u = (yuva >> 16) & 0xFF;
        palette[x].v = (yuva >> 8 ) & 0xFF;
        palette[x].transp = yuva & 0xFF;
        palette_value += 3;
        x++;
    }
    
    /* B->R */
    palette_value = 8;
    for( y=0; y<80; y++)
    {
        yuva = (0xFF<<24) | (palette_value<<16) | 0 | (0xFF - palette_value);         
        yuva = argb_to_yuva(yuva);
        palette[x].y = (yuva >> 24) & 0xFF;
        palette[x].u = (yuva >> 16) & 0xFF;
        palette[x].v = (yuva >> 8 ) & 0xFF;
        palette[x].transp = yuva & 0xFF;
        palette_value += 3;
        x++;
    }

    return OK;
}

/* ---------------------------------------------------------------------------- */

/* ---------------------------------------------------------------------------- */
static uint32_t
argb_to_yuva(unsigned long argb)
{
    long r, g, b;
    unsigned long y, u, v;
    unsigned long yuva;
    
    r = (argb >> 16) & 0xFF;
    g = (argb >> 8) & 0xFF;
    b = argb & 0xFF; 
    yuva = (argb >> 24) & 0xFF;
    
    y = ((( 66 * r + 129 * g +  25 * b) >> 8) +  16);
    u = (((-38 * r + -74 * g + 112 * b) >> 8) + 128);
    v = (((112 * r + -94 * g + -18 * b) >> 8) + 128);
    
    yuva = yuva | (y<<24) | (u<<16) | (v<<8);
    
    return yuva;
}


