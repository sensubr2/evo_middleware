/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Palette Management
*  File Name           :    ccpalett.c
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Thu 07 April 2005
*
*  Description         :    Closed Captioning Palette Management
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.15  $$Author:   ParryR  $$Date:   Oct 11 2007 15:58:10  $
*
******************************************************************************/

#include <limits.h>
#include "type.h"
#include "apitype.h"
#include "ccpalett.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "cctypes.h"
#include "gfxwrap.h"
#include "ccstate.h"
#include "guiheap.h"

#include "ccif.h"

#ifdef _DEBUG
#include <crtdbg.h>
#include "cctypes.h"
#include "ccdebug.h"
#endif

/******************************************
 *
 * Macros
 *
 ******************************************/

#define CC_OPACITY_OPAQUE       0xFF
#define CC_OPACITY_TRANSLUCENT  0xAA
#define CC_OPACITY_TRANSPARENT  0x00


/* Scales a 2 bit number to 8 bit, designed for EIA-708 R, G or B components.
 * The scaling is designed safe for RGB->YUV and therefore doesn't
 * use the full 8-bit range (maximum is 230). */
/* I have heard it is safe to use the full range here, as Davinci / Core GFX
 * takes care of the scaling, but I'll leave for now.  */
#define _2to8Y(b)         ( ((b)==1) ? 77 : ( ((b)==2) ? 160 : ( ((b)==3) ? 230 : 0)))

/* RGB Version - no constraints on value range */
#define _2to8(b)         ( ((b)==1) ? 85 : ( ((b)==2) ? 170 : ( ((b)==3) ? 255 : 0)))



/* Convert RGB and opacity to OSDYUVCOLOUR */
#ifdef _WIN32_CC_SIMULATOR
/* Windows uses RGBO - no translation */
#define RGBO_TO_YUVO(r,g,b,o) {(b),(g),(r),(o)}   
#define RGB_TO_YUV(r,g,b,y,u,v) { y = (b); u = (g); v = (r); }
#else /* _WIN32_CC_SIMULATOR */
/* Target uses YUVO */
#define RGBO_TO_YUVO(r,g,b,o) {(UBYTE)((r)*0.299 + (g)*.587 + (b)*.114), \
                               (UBYTE)(-(r)*.169 - (g)*.332 + (b)*.500 + 128), \
                               (UBYTE)((r)* .500 - (g)*.419 - (b)*.0813 + 128), \
                               (o)}
/* added new macro to replace the old one above and make this code compatible with */
/* the ARM (connexant) compiler. Andy Bolt */
#define RGB_TO_YUV(r,g,b,y,u,v) y = (UBYTE)((r)* 0.299 + (g)*0.587 + (b)*0.114); \
                                u = (UBYTE)((r)*-0.169 - (g)*0.332 + (b)*0.500  + 128); \
                                v = (UBYTE)((r)* 0.500 - (g)*0.419 - (b)*0.0813 + 128);
#endif /* _WIN32_CC_SIMULATOR */

#define RGBO_TO_ARGB(r,g,b,o) (( ((CCIF_ULONG)(o)) << 24 ) | \
                               ( ((CCIF_ULONG)(r)) << 16 ) | \
                               ( ((CCIF_ULONG)(g)) <<  8 ) | \
                               ( ((CCIF_ULONG)(b)) <<  0 ) )
                               
/******************************************
 *
 * Local Static Variables
 *
 ******************************************/

/* Defines the 17 colour YUVO palette */
static const OSDYUVCOLOUR _ccPalette_YUVO_17[17] =
{
    /* Solid colors */    
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE),  /* 0 Black */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE),  /* 1 White */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE),  /* 2 Red */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE),  /* 3 Green */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE),  /* 4 Blue */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE),  /* 5 Yellow */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE),  /* 6 Magenta */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE),  /* 7 Cyan */
    
    /* Translucent colors */    
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT),  /* 8 Black */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT),  /* 9 White */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT),  /* 10 Red */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT),  /* 11 Green */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT),  /* 12 Blue */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT),  /* 13 Yellow */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT),  /* 14 Magenta */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT),  /* 15 Cyan */

    /* Transparent */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSPARENT), /* 16 TRANSPARENT */
};

/* Defines the 17 colour ARGB palette */
static const CCIF_ARGB _ccPalette_ARGB_17[17] =
{
    /* Solid colors */    
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE),  /* 0 Black */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_OPAQUE),  /* 1 White */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE),  /* 2 Red */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_OPAQUE),  /* 3 Green */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_OPAQUE),  /* 4 Blue */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_OPAQUE),  /* 5 Yellow */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_OPAQUE),  /* 6 Magenta */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_OPAQUE),  /* 7 Cyan */
    
    /* Translucent colors */    
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT),  /* 8 Black */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT),  /* 9 White */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT),  /* 10 Red */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT),  /* 11 Green */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT),  /* 12 Blue */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT),  /* 13 Yellow */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT),  /* 14 Magenta */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT),  /* 15 Cyan */

    /* Transparent */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSPARENT), /* 16 TRANSPARENT */
};


/* Defines the 45 colour YUVO palette */
static const OSDYUVCOLOUR _ccPalette_YUVO_45[45] =
{
    /* Solid Colours */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Black */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), /* Gray */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), /* White */
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), /* Bright White */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Dark Red */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Red */
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Bright Red */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Dark Green */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Green */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Bright Green */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), /* Dark Blue */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), /* Blue */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), /* Bright Blue */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Dark Yellow */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Yellow */
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Bright Yellow */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), /* Dark Magenta */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), /* Magenta */
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), /* Bright Magenta */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), /* Dark Cyan */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), /* Cyan */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), /* Bright Cyan */

    /* Translucent Colours */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Black */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), /* Gray */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), /* White */
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright White */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Dark Red */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Red */
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Bright Red */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Dark Green */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Green */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Bright Green */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), /* Dark Blue */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), /* Blue */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright Blue */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Dark Yellow */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Yellow */
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Bright Yellow */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), /* Dark Magenta */
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), /* Magenta */
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright Magenta */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), /* Dark Cyan */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), /* Cyan */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright Cyan */

    /* Transparent */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSPARENT), /* Transparent */
};

/* Defines the 45 colour ARGB palette */
static const CCIF_ARGB _ccPalette_ARGB_45[45] =
{
    /* Solid Colours */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Black */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_OPAQUE), /* Gray */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_OPAQUE), /* White */
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_OPAQUE), /* Bright White */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Dark Red */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Red */
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Bright Red */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Dark Green */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Green */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Bright Green */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_OPAQUE), /* Dark Blue */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_OPAQUE), /* Blue */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_OPAQUE), /* Bright Blue */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Dark Yellow */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Yellow */
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Bright Yellow */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_OPAQUE), /* Dark Magenta */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_OPAQUE), /* Magenta */
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_OPAQUE), /* Bright Magenta */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_OPAQUE), /* Dark Cyan */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_OPAQUE), /* Cyan */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_OPAQUE), /* Bright Cyan */

    /* Translucent Colours */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Black */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), /* Gray */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), /* White */
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright White */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Dark Red */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Red */
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Bright Red */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Dark Green */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Green */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Bright Green */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), /* Dark Blue */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), /* Blue */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright Blue */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Dark Yellow */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Yellow */
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Bright Yellow */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), /* Dark Magenta */
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), /* Magenta */
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright Magenta */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), /* Dark Cyan */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), /* Cyan */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright Cyan */

    /* Transparent */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSPARENT), /* Transparent */
};


/* Defines the 129 colour YUVO palette */
static const OSDYUVCOLOUR _ccPalette_YUVO_129[129] =
{
    /* Solid Colours */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), /* Black */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 2 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 2 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 3 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 3 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 1 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 1 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 3 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 3 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 1 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 1 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 2 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 2 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_OPAQUE), /* Bright White */

    /* Translucent Colours */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), /* Black */
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 1 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 2 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 1 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 2 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 2 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 3 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 3 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 1 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 1 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 2 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 3 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 3 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 0 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 1 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 1 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 1 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 1 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 2 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 2 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 2 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 2 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 1 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 2 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_YUVO(_2to8Y( 3 ),_2to8Y( 3 ),_2to8Y( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright White */

    /* Transparent */
    RGBO_TO_YUVO(_2to8Y( 0 ),_2to8Y( 0 ),_2to8Y( 0 ),CC_OPACITY_TRANSPARENT), /* Transparent */
};

/* Defines the 129 colour ARGB palette */
static const CCIF_ARGB _ccPalette_ARGB_129[129] =
{
    /* Solid Colours */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE), /* Black */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 2 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 2 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 3 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 3 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 1 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 1 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 1 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 3 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 3 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 2 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 1 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 1 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 2 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 2 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_OPAQUE), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_OPAQUE), /* Bright White */

    /* Translucent Colours */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), /* Black */
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 1 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 2 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 0 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 1 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 2 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 2 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 3 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 3 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 1 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 1 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 1 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 2 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 3 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 3 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 2 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 0 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 1 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 1 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 1 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 1 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 2 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 2 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 2 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 2 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 1 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 2 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), 
    RGBO_TO_ARGB(_2to8( 3 ),_2to8( 3 ),_2to8( 3 ),CC_OPACITY_TRANSLUCENT), /* Bright White */

    /* Transparent */
    RGBO_TO_ARGB(_2to8( 0 ),_2to8( 0 ),_2to8( 0 ),CC_OPACITY_TRANSPARENT), /* Transparent */
};


/****************************************************************************
 *
 *  Function Name : ccRealisePalette
 *  Description   : The CC client calls this function to map the full
 *                  palette held by the window manager to CC colours.
 *                  This function should be called after a call to 
 *                  ccSetAllowablePaletteEntries() AND after all other 
 *                  applications that share the OSD plane palette have set their
 *                  entries.
 *
 *                  If any part of the palette is _not_ to be shared,  
 *                  (ie. it updates colours dynamically), then those entries 
 *                  should be excluded from the specified range.
 *
 *
 *  Arguments In  : idxFirstEntry   The first palette index that can be shared.
 *                  nEntries        The number of palette entries that can be
 *                                  shared.
 *                  defaultPalette  If we can't get the palette back, this is 
 *                                  what was sent [daVinci]
 *                   
 *  Modifies      : CC internal palette map table.
 *  Returns       : OK      Palette was mapped.
 *                  ERROR   Palette was not mapped.
 *    
 ******************************************************************************/
static void ccRealisePalette(USHORT idxFirstEntry, USHORT nEntries, const OSDYUVCOLOUR *defaultPalette);

/******************************************
 *
 * Global Variables
 *
 ******************************************/

/* Table which maps 256 possible colour and opacity values to actual palette
 * indices.  This table is updated by a call to ccRealisePalette().
 * To retrieve an OSD palette index, use the CC_COLOR as the index.
 */
UBYTE g_ccPaletteMappingTable[OSD_PALETTE_ENTRIES];


/****************************************************************************
 *
 *  Function Name : ccSetAllowablePaletteEntries
 *  Description   : The CC client calls this function to set the range of
 *                  palette entries CC may dedicate for itself.
 *                  CC can operate on 17, 45 or 129 colours and will use one
 *                  of these colour palettes (largest that fits).
 *                  This function will set the palette in the window manager.
 *
 *  Arguments In  : idxFirstEntry   The first palette index for CC.
 *                  nEntries        The number of palette entries for CC.
 *                   
 *  Modifies      : CC internal palette map table.
 *  Returns       : OK      Palette was set.
 *                  ERROR   The number of allowable entries was too low (<17).
 *    
 ******************************************************************************/
STATUS ccSetAllowablePaletteEntries(USHORT idxFirstEntry, USHORT nEntries)
{
    STATUS ret = OK;

    if (nEntries < 17)
    {
        /* Not enough palette entries */
        ret = ERROR;
    }
    else
    {
        LONG result;
        const OSDYUVCOLOUR *yuvPalette = NULL;
        
        /* Use the largest palette allowable */
        if (nEntries >= 129)
        {
            result = GetCCIfBridge(CCIF_SET_PALETTE_RANGE)->SetPaletteRange(
                                                GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(),
											    (LONG)idxFirstEntry, 
											    (LONG)idxFirstEntry + 129 - 1, 
											    (ULONG*)(void*)&_ccPalette_YUVO_129[0], (ULONG*)&_ccPalette_ARGB_129[0]);
            yuvPalette = &_ccPalette_YUVO_129[0];
        }
        else if (nEntries >= 45)
        {
            result = GetCCIfBridge(CCIF_SET_PALETTE_RANGE)->SetPaletteRange(
                                                GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(),
											    (LONG)idxFirstEntry, 
											    (LONG)idxFirstEntry + 45 - 1, 
											    (ULONG*)(void*)&_ccPalette_YUVO_45[0], (ULONG*)&_ccPalette_ARGB_45[0]);
            yuvPalette = &_ccPalette_YUVO_45[0];
        }
        else if (nEntries >= 17)
        {
            result = GetCCIfBridge(CCIF_SET_PALETTE_RANGE)->SetPaletteRange(
                                                GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(),
											    (LONG)idxFirstEntry, 
											    (LONG)idxFirstEntry + 17 - 1, 
											    (ULONG*)(void*)&_ccPalette_YUVO_17[0], (ULONG*)&_ccPalette_ARGB_17[0]);
            yuvPalette = &_ccPalette_YUVO_17[0];
        }
        else
        {
            result = ERR_CCIF_FAILED;    /* Not enough palette entries */
        }

        /* Was there a set palette error? */
        if (result == ERR_CCIF_OK)
        {
            /* Map CC colours to the OSD palette, ready for use. */
            ccRealisePalette(idxFirstEntry, nEntries, yuvPalette);

            /* TEST CODE ONLY
             * Check that all mapped palette entries are unique */
#if 0
            {
                int i;
                for (i = 0; i < 192; i++)
                {
                    int j;
                    for (j = i + 1; j < 64; j++)
                    {
                        if (g_ccPaletteMappingTable[i] == g_ccPaletteMappingTable[j])
                        {
                            _ASSERT(0);
                        }
                    }
                    if (i < 128)
                        i = 128;
                    for (j = i + 1; j < 192; j++)
                    {
                        if (g_ccPaletteMappingTable[i] == g_ccPaletteMappingTable[j])
                        {
                            _ASSERT(0);
                        }
                    }
                }
            }
#endif
        }
        else
        {
            ret = ERROR;
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ccRealisePalette
 *  Description   : The CC client calls this function to map the full
 *                  palette held by the window manager to CC colours.
 *                  This function should be called after a call to 
 *                  ccSetAllowablePaletteEntries() AND after all other 
 *                  applications that share the OSD plane palette have set their
 *                  entries.
 *
 *                  If any part of the palette is _not_ to be shared,  
 *                  (ie. it updates colours dynamically), then those entries 
 *                  should be excluded from the specified range.
 *
 *                  Calls to ccRealisePalette() are non-optional.  If no call is 
 *                  made then CC can't refer to g_ccPaletteMappingTable as it 
 *                  hasn't been initialised...
 *
 *  Arguments In  : idxFirstEntry   The first palette index that can be shared.
 *                  nEntries        The number of palette entries that can be
 *                                  shared.
 *                  defaultPalette  If we can't get the palette back, this is 
 *                                  what was sent [daVinci]
 *                   
 *  Modifies      : CC internal palette map table.
 *  Returns       : OK      Palette was mapped.
 *                  ERROR   Palette was not mapped.
 *    
 ******************************************************************************/
void ccRealisePalette(USHORT idxFirstEntry, USHORT nEntries, const OSDYUVCOLOUR *defaultPalette)
{
    int cc_color;
    LONG result;
    OSDYUVCOLOUR *osd_palette;    
    UBYTE transparent_palette_index = 0;    /* Default if none found */
    UBYTE r;
    UBYTE g;
    UBYTE b;
    UBYTE o;
    UBYTE o2;
    USHORT idxLastEntry = idxFirstEntry + nEntries - 1;
    int diff0;
    int diff1;
    int diff2;
    int diff3;
    int this_diff;
    int best_index;
    int best_diff;
    int i;

    osd_palette = (OSDYUVCOLOUR*)GUIMalloc(sizeof(OSDYUVCOLOUR) * OSD_PALETTE_ENTRIES);
    if (osd_palette)
    {
        /* Get a pointer to the OSD plane palette */
        result = GetCCIfBridge(CCIF_GET_PALETTE_RANGE)->GetPaletteRange(
                                            GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(),
										    0, 
										    OSD_PALETTE_ENTRIES - 1, 
										    (ULONG*)(void*)&osd_palette[0]);
        if (result != ERR_CCIF_OK)
        {
            /* Failed to get the palette, so use default */
            if (defaultPalette != NULL)
            {
                memset(osd_palette, 0, sizeof(OSDYUVCOLOUR) * OSD_PALETTE_ENTRIES);
                memcpy(osd_palette, defaultPalette, sizeof(OSDYUVCOLOUR) * nEntries);
                idxFirstEntry = 0;
                idxLastEntry = idxFirstEntry + nEntries - 1;
                result = ERR_CCIF_OK;
            }
        }
        if (result == ERR_CCIF_OK)
        {
            /* Locate the transparent index in the palette.
             * There must always be one of these!!! */
            for (i = idxFirstEntry; i <= idxLastEntry; i++)
            {
                if (osd_palette[i].transp == CC_OPACITY_TRANSPARENT)
                {
                    transparent_palette_index = (UBYTE)i;
                    break;
                }
            }

            /* Loop all possible CC colours (including opacity bits) */
            for (cc_color = 0; cc_color < 256; cc_color++)
            {
                /* Split the colour into its RGBO components */
                r = CC_GET_R(cc_color);
                g = CC_GET_G(cc_color);
                b = CC_GET_B(cc_color);
                o = CC_GET_O(cc_color);

                /* Is this a transparent colour? (there are 64 of these!) */
                if (o == oTransparent)
                {
                    g_ccPaletteMappingTable[cc_color] = transparent_palette_index;
                }
                else
                {
                    /* Special care for the 2-bit opacity component as it has 
                     * special values. 
                     */
                    switch (o)
                    {
                    case oTranslucent:
                        o2 = CC_OPACITY_TRANSLUCENT;
                        break;

                    /* Never happens as it is handled above
                    case oTransparent:
                        o2 = 0x00;
                        break; 
                     */

                    default:
                        /* Includes solid and flash */
                        o2 = CC_OPACITY_OPAQUE;
                        break;
                    }

                    {
                        /* Convert to YUVO colourspace */
                        BOOLEAN found = FALSE;
                        OSDYUVCOLOUR yuvo; 
                        UBYTE y, u, v;

                        RGB_TO_YUV(_2to8Y( r ),_2to8Y( g ),_2to8Y( b ),y,u,v);
                        yuvo.y = y;
                        yuvo.u = u;
                        yuvo.v = v;
                        yuvo.transp = o2;

                        best_index = -1;    /* Reset value */


                        /****************************************************************************/
                        /* Loop 1: Find an exact match - should always work with 129 entry palettes */
                        for (i = idxFirstEntry; i <= idxLastEntry; i++)
                        {
                            if (*(ULONG*)(void*)&osd_palette[i] == *(ULONG*)(void*)&yuvo)
                            {
                                g_ccPaletteMappingTable[cc_color] = (UBYTE)i;
                                found = TRUE;
                                break;
                            }
                        }


                        if (found == FALSE)
                        {
                            /* Modify the RGB values for 45 entry palettes */
                            UBYTE r2, g2, b2;

                            r2 = r;
                            g2 = g;
                            b2 = b;

                            /* Are all values not equal? */
                            if (!((r2 == g2) && (g2 == b2)))
                            {
                                /* Check if all elements are non-zero. */
                                if ((r2 != 0) && (g2 != 0) && (b2 != 0))
                                {
                                    /* Check if all elements are different */
                                    if ((r2 != g2) && (r2 != b2) && (g2 != b2))
                                    {
                                        /* Follow the 22 color conversion rules from EIA-708-B section 9.20 */
                                        static const UBYTE f_45_entry_conversion_lut[4] = { 0, 0, 2, 2 };
                            
                                        r2 = f_45_entry_conversion_lut[r2];
                                        g2 = f_45_entry_conversion_lut[g2];
                                        b2 = f_45_entry_conversion_lut[b2];
                                    }
                                    else
                                    {
                                        UBYTE *common1;
                                        UBYTE *common2;
                                        UBYTE *uncommon;
                                    
                                        /* Locate the common and uncommon elements */
                                        if (r2 == g2)
                                        {
                                            common1 = &r2;
                                            common2 = &g2;
                                            uncommon = &b2;
                                        }
                                        else if (r2 == b2)
                                        {
                                            common1 = &r2;
                                            uncommon = &g2;
                                            common2 = &b2;
                                        }
                                        else
                                        {
                                            uncommon = &r2;
                                            common1 = &g2;
                                            common2 = &b2;
                                        }
                                    
                                        /* Follow the conversion rules from EIA-708-B section 9.20 */
                                        if ((*common1 == 3) && (*uncommon == 1))
                                        {
                                            *uncommon = 0;
                                        }
                                        else if ((*common1 == 1) && (*uncommon == 3))
                                        {
                                            *common1 = 0;
                                            *common2 = 0;
                                            *uncommon = 2;
                                        }
                                        else
                                        {
                                            *uncommon = *common1;
                                        }
                                    }
                                }
                                else    /* One or more of the elements is 0 */
                                {
                                    /* There are no rules or algorithms documented for 
                                     * this conversion. 
                                     */
                            
                                    /* Check if all elements are different */
                                    if ((r2 != g2) && (r2 != b2) && (g2 != b2))
                                    {
                                        UBYTE *middle;
                                        UBYTE *high;
                                        UBYTE high_threshold;

                                        /* Examples of conversion
                                        0 1 2 -> 0 1 1
                                        0 1 3 -> 0 0 2
                                        0 2 3 -> 0 2 2
                                        */

                                        /* Find the middle valued element */
                                        if (r2 == 1)
                                        {
                                            middle = &r2;
                                        }
                                        else if (g2 == 1)
                                        {
                                            middle = &g2;
                                        }
                                        else if (b2 == 1)
                                        {
                                            middle = &b2;
                                        }
                                        else if (r2 == 2)
                                        {
                                            middle = &r2;
                                        }
                                        else if (g2 == 2)
                                        {
                                            middle = &g2;
                                        }
                                        else
                                        {
                                            middle = &b2;
                                        }

                                        /* Find the high valued element */
                                        high_threshold = (*middle) + 1;
                                        if (r2 >= high_threshold)
                                        {
                                            high = &r2;
                                        }
                                        else if (g2 >= high_threshold)
                                        {
                                            high = &g2;
                                        }
                                        else
                                        {
                                            high = &b2;
                                        }

                                        if (*middle == 1)
                                        {
                                            if (*high == 2)
                                            {
                                                *high = 1;
                                            }
                                            else
                                            {
                                                *middle = 0;
                                                *high = 2;
                                            }
                                        }
                                        else
                                        {
                                            *high = 2;
                                        }
                                    }
                                }
                            }


                            {
                                RGB_TO_YUV(_2to8Y( r ),_2to8Y( g ),_2to8Y( b ),y,u,v);
                                yuvo.y = y;
                                yuvo.u = u;
                                yuvo.v = v;
                                yuvo.transp = o2;
    
                                /***************************************************************************/
                                /* Loop 2: Find an exact match - should always work with 45 entry palettes */
                                for (i = idxFirstEntry; i <= idxLastEntry; i++)
                                {
                                    if (*(ULONG*)(void*)&osd_palette[i] == *(ULONG*)(void*)&yuvo)
                                    {
                                        g_ccPaletteMappingTable[cc_color] = (UBYTE)i;
                                        found = TRUE;
                                        break;
                                    }
                                }
                            }
                        
                            /* Still not found? */
                            if (found == FALSE)
                            {
                                /* Follow the 8 color conversion rules from EIA-708-B section 9.20 */
                                static const UBYTE f_45_entry_conversion_lut[4] = { 0, 0, 2, 2 };
                            
                                r2 = f_45_entry_conversion_lut[r];
                                g2 = f_45_entry_conversion_lut[g];
                                b2 = f_45_entry_conversion_lut[b];

                                {
                                    RGB_TO_YUV(_2to8Y( r ),_2to8Y( g ),_2to8Y( b ),y,u,v);
                                    yuvo.y = y;
                                    yuvo.u = u;
                                    yuvo.v = v;
                                    yuvo.transp = o2;

                                    /***************************************************************************/
                                    /* Loop 3: Find an exact match - should always work with 17 entry palettes */
                                    for (i = idxFirstEntry; i <= idxLastEntry; i++)
                                    {
                                        if (*(ULONG*)(void*)&osd_palette[i] == *(ULONG*)(void*)&yuvo)
                                        {
                                            g_ccPaletteMappingTable[cc_color] = (UBYTE)i;
                                            found = TRUE;
                                            break;
                                        }
                                    }
                                }
                            
                                /* Still not found? */
                                if (found == FALSE)
                                {
                                    best_diff = INT_MAX;

                                    /* Loop through the OSD palette and find the closest match */
                                    for (i = idxFirstEntry; i <= idxLastEntry; i++)
                                    {
                                        /* We weight the Y (luminosity) component slightly heavier 
                                         * than the U and V components because the eye is more 
                                         * sensitive to luminosity differences than the hue of the 
                                         * colour. 
                                         */
                                        diff0 = 3 * ((int)yuvo.y - (int)osd_palette[i].y);
                                        diff1 = 2 * ((int)yuvo.u - (int)osd_palette[i].u);
                                        diff2 = 2 * ((int)yuvo.v - (int)osd_palette[i].v);
                                        diff3 = 100 * ((int)yuvo.transp - (int)osd_palette[i].transp);

                                        this_diff = diff0*diff0 + diff1*diff1 + diff2*diff2 + diff3*diff3;

                                        if ((best_index == -1) || (this_diff < best_diff))
                                        {
                                            best_index = i;
                                            best_diff = this_diff;
                                            if (best_diff == 0)
                                            {
                                                break;
                                            }
                                        }
                                    }

                                    /* Assign the closest matching color's palette index */
                                    g_ccPaletteMappingTable[cc_color] = (UBYTE)best_index;
                                }

                            }
                        }
                    
                    }
                }
            }
        }

        GUIFree(osd_palette);
    }
}

