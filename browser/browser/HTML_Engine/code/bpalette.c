/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Browser palette handler
*  File Name           :  bpalette.c
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.51.2.2  $$Author:   nishanthcv  $$Date:   Apr 20 2007 20:50:20  $
*
******************************************************************************/

#include <string.h>
#include <stdio.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apiofs.h"
#include "brow_lib.h"
#include "api_dvci.h"

#include "jsapi.h"

#include "frame.h"
#include "browser.h"

#include "api_ieng.h"

#include "contobj.h"
#include "bpalette.h"
#include "htmlpars.h"
#include "htmltag.h"
#include "css.h"
#include "javascr.h"
#define MAX_PALETTE_INDEX ((1 << BROWSER_BPP) - 1)

/*UBYTE g_WhiteColourIndex=0;
UBYTE g_BlackColourIndex=0;
UBYTE g_BlueColourIndex=0;
UBYTE g_GreyColourIndex=0;
*/


ULONG g_WhiteColourIndex=0;
ULONG g_BlackColourIndex=0;
ULONG g_BlueColourIndex=0;
ULONG g_GreyColourIndex=0;


static const OSDYUVCOLOUR *f_p_palette;
static OSDYUVCOLOUR f_palette[1 << BROWSER_BPP];
static OSDRGBCOLOUR f_rgb_palette[1 << BROWSER_BPP];
static UBYTE f_TransValues[NUM_TRANSLUCENT_COLOURS] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static UBYTE f_CurrentTranslucentIndex = ((1 << BROWSER_BPP) - 1) - NUM_TRANSLUCENT_COLOURS; /* Start from the end of the */
                                                                                             /* palette and work down.    */
static BOOLEAN f_bTranslucentColoursCreated=FALSE;
static BOOLEAN f_useAllColors = FALSE;

static UBYTE NearestColourName(UBYTE *colour_name);
static void SetPalette(void);
static UBYTE NearestColourRGB(UBYTE red, UBYTE green, UBYTE blue);

#ifdef TRANSLUCENT_COLOURS_SUPPORTED
static void ConvertRGBPaletteEntryToYUV(UBYTE palette_index, OSDYUVCOLOUR *NewElement);
#endif

extern STATUS APISet_HTMLPalette( const OSDRGBCOLOUR rgbpalette[],const OSDYUVCOLOUR yuvpalette[]);
#define SRC_IS_8BP_FILE(filename)  (strstr((char *)filename, ".8bp") || strstr((char *)filename, ".8BP"))
#define PALETTE_2_OVERRIDE_EPG ("\\def_epg_pal.8bp")

extern char SimStartupDir[1024];

STATUS SetupPalette(void)
{
    STATUS status=ERROR;
    USHORT i;
    USHORT r,g,b;

    if (tarea != NULL)
    {
        status = APIGetAreaPalette(tarea, (OSDYUVCOLOUR **)&f_p_palette);
        if (status==OK)
        {
            /* We leave the first 16 colours alone and set the colours after that to
            ** the web-safe palette */
#if (BROWSER_BPP==8)
            i=NUM_IPG_PALETTE_ENTRIES;

            for (b=0; b<256; b+=51)
            {
                for (g=0; g<256; g+=51)
                {
                    for (r=0; r<256; r+=51)
                    {
						if (i < (1 << BROWSER_BPP))
						{
							f_rgb_palette[i].r = (UBYTE)r;
							f_rgb_palette[i].g = (UBYTE)g;
							f_rgb_palette[i].b = (UBYTE)b;

							APIRgb2Yuv(&f_rgb_palette[i], &f_palette[i]);
							f_palette[i++].transp = 0xFF;
						}
                    }
                }
            }
#endif

            /* map the rest of the YUV palette to local RGB values (for ease of use) */
            for (i=0; i<NUM_IPG_PALETTE_ENTRIES; i++)
            {
                f_palette[i].y = f_p_palette[i].y;
                f_palette[i].u = f_p_palette[i].u;
                f_palette[i].v = f_p_palette[i].v;
                f_palette[i].transp = ((i == TRANSP_COLOUR_INDEX) ?  0x0 : 0xFF);
                APIYuv2Rgb(&f_p_palette[i], &f_rgb_palette[i]);
            }

#if (BROWSER_BPP==8)
            for (i=(NUM_WEBSAFE_PALETTE_ENTRIES+NUM_IPG_PALETTE_ENTRIES); i<256; i++)
            {
                f_palette[i].y = f_p_palette[i].y;
                f_palette[i].u = f_p_palette[i].u;
                f_palette[i].v = f_p_palette[i].v;
                f_palette[i].transp = ((i == TRANSP_COLOUR_INDEX) ?  0x0 : 0xFF);
                APIYuv2Rgb(&f_p_palette[i], &f_rgb_palette[i]);
            }
#endif
            APISet_HTMLPalette(f_rgb_palette, f_p_palette);
            /* Set the colour palette */
            SetPalette();
        }
    }

    return(status);
}

#if defined(WIN32)
STATUS SetDefaultPaletteExternally()
{
	FILE *f = NULL;
	UBYTE *FileData = NULL, *StartFileData = NULL;	
	USHORT flen = 0;
	int success = 0;
	char defEPGPalPath[1024];

    /* Preparing the path of palette file for overriding EPG palette */
	strcpy (defEPGPalPath, SimStartupDir);
    strcat (defEPGPalPath, PALETTE_2_OVERRIDE_EPG);

	/* open the file for reading */
	f = fopen(defEPGPalPath, "rb");
	if (f == 0)
		return -1 ; 

	/* seek to end, then query file position */
	success = fseek(f, 0, SEEK_END)==0 && (flen=(USHORT)ftell(f))!=-1;
	
	if(success)
	{
		FileData  = APIMalloc(flen);
		if(FileData  == NULL)
        {
			fclose(f);
            return -1;
        }
		
		StartFileData = FileData;
		
		rewind(f);
		success = fread(FileData, 1, flen, f);
		if(success != flen)
		{ 
            if (StartFileData) 
                APIFree(StartFileData);
            fclose(f);
            return -1;
        }
        fclose(f);
	}
	else
    {
		fclose(f);
        return -1 ;
    }

	/* check for the correct size and header of the palette file */
	if (flen == (6 + (256 * 4))) /* 6 = "NDS8BP" header, 256 4-byte entries */
	{
		if (!memcmp(FileData, "NDS8BP", 6))
		{
			USHORT i=0;
			/* increment the content object data pointer past the file header */
			FileData += 6;

			/* parse and set the new palette (but not the default iPG and translucent colours) */
			for (i=0; i<256; i++)
			{
				f_rgb_palette[i].r = (UBYTE)(*FileData++);
				f_rgb_palette[i].g = (UBYTE)(*FileData++);
				f_rgb_palette[i].b = (UBYTE)(*FileData++);

				APIRgb2Yuv(&f_rgb_palette[i], &f_palette[i]);
				f_palette[i].transp =(UBYTE)(*FileData);
				FileData++;
			}
			/* this has to be transparent */
			f_palette[TRANSP_COLOUR_INDEX].transp = 0;
		}
		/* Set the colour palette */
		SetPalette();
		
		if (StartFileData) 
			APIFree(StartFileData);
		
		return OK;
	}
	else
	{ 
        if (StartFileData) 
            APIFree(StartFileData);
        return -1; 
    }
}
#endif /* SetDefaultPaletteExternally() */

static void SetPalette(void)
{
	UBYTE ured = 0 ,ugreen = 0,ublue = 0;

    /* Find suitable colours for the standard browser colours */
    g_WhiteColourIndex = NearestColourRGB(240,240,240);
    PaletteIndexToRGB((UBYTE)g_WhiteColourIndex,&ured,&ugreen,&ublue);
   g_WhiteColourIndex = (((ULONG)ured<<16)|((ULONG)ugreen<<8)|((ULONG)ublue))|0xff000000;

    g_BlackColourIndex = NearestColourRGB(0,0,0);
    PaletteIndexToRGB((UBYTE)g_BlackColourIndex,&ured,&ugreen,&ublue);
    g_BlackColourIndex = ((ULONG)ured<<16)|((ULONG)ugreen<<8)|((ULONG)ublue)|0xff000000;

    g_BlueColourIndex = NearestColourRGB(0,0,204);
    PaletteIndexToRGB((UBYTE)g_BlueColourIndex,&ured,&ugreen,&ublue);
    g_BlueColourIndex = ((ULONG)ured<<16)|((ULONG)ugreen<<8)|((ULONG)ublue)|0xff000000;

    g_GreyColourIndex = NearestColourRGB(204,204,204);
    PaletteIndexToRGB((UBYTE)g_GreyColourIndex,&ured,&ugreen,&ublue);
    g_GreyColourIndex = ((ULONG)ured<<16)|((ULONG)ugreen<<8)|((ULONG)ublue)|0xff000000;

    if (tarea)
    {
        APISetAreaPalette(tarea, f_palette);
    }
    /* Set the palette for any off screen area */
    if (bg_area)
    {
        APISetAreaPalette(bg_area, f_palette);
    }
}


void SetDefaultTruecolours(void)
{
/*ss-fix*/
    /* Find suitable colours for the standard browser colours */
    g_WhiteColourIndex = 0xfff0f0f0;/* NearestColourRGB(240,240,240);*/
    g_BlackColourIndex = 0xff000000;/*NearestColourRGB(0,0,0);*/
    g_BlueColourIndex = 0xff0000cc;/*NearestColourRGB(0,0,204);*/
    g_GreyColourIndex = 0xffcccccc;/*NearestColourRGB(204,204,204);*/
}

#ifdef TRANSLUCENT_COLOURS_SUPPORTED
static void ConvertRGBPaletteEntryToYUV(UBYTE palette_index, OSDYUVCOLOUR *NewElement)
{
    if (palette_index == TRANSP_COLOUR_INDEX)
    {   /* Need to keep entry 0 (TRANSP_COLOUR_INDEX) to y,u,v=0,0,0 to ensure transparency */
        NewElement->y = 0;
        NewElement->u = 0;
        NewElement->v = 0;
    }
    else if ((f_rgb_palette[palette_index].r==0) && (f_rgb_palette[palette_index].g==0) && (f_rgb_palette[palette_index].b==0))
    {
        NewElement->y = 0;
        NewElement->u = 128;
        NewElement->v = 128;
    }
    else
    {
	    APIRgb2Yuv(&f_rgb_palette[palette_index], NewElement);
    }

    NewElement->transp = ((palette_index == TRANSP_COLOUR_INDEX) ? 0x00 : 0xFF);
}
#endif /* TRANSLUCENT_COLOURS_SUPPORTED */

/*****************************************************************************
Function:      NearestColourRgb
Description:   Returns the nearest colour in the palette to the
               RGB colour passed in
               Code 'borrowed' from Core 2.5 - GUI - DRAW.C

Parameters:    red, green and blue

Returns:       Nearest colour in palette
 *****************************************************************************/
static UBYTE NearestColourRGB(UBYTE red, UBYTE green, UBYTE blue)
{
    UBYTE closest = 0;  /* closest colour in palette */
    ULONG min_diff = 0xFFFFFFFF; /* minimum colour difference found */
    ULONG diff;    /*  colour diference found */
    USHORT loop;

    if (f_p_palette)
    {
        for (loop = 0; loop < (1<<BROWSER_BPP); loop++)
        {
            if (loop!=TRANSP_COLOUR_INDEX)
            {
                if ((red == f_rgb_palette[loop].r)
                    && (green == f_rgb_palette[loop].g)
                    && (blue == f_rgb_palette[loop].b))
                {
                    /* found exact match - no need to look further! */
                    closest = (UBYTE)loop;
                    break; /* out of the for loop */
                }
                diff  = (((ULONG)red -(ULONG) f_rgb_palette[loop].r) * ((ULONG)red - (ULONG)f_rgb_palette[loop].r));
                diff += (((ULONG)green -(ULONG) f_rgb_palette[loop].g) * ((ULONG)green -(ULONG) f_rgb_palette[loop].g));
                diff += (((ULONG)blue - (ULONG)f_rgb_palette[loop].b) * ((ULONG)blue - (ULONG)f_rgb_palette[loop].b));
                if (diff < min_diff)
                {
                    min_diff = diff;
                    closest = (UBYTE)loop;
                }
            }
        }
    }
    return (closest);
}

/*****************************************************************************
Function:      NearestColourRGBA
Description:   Returns the nearest colour in the palette to the
               RGB colour passed in
               Code 'borrowed' from Core 2.5 - GUI - DRAW.C

Parameters:    red, green, blue, alpha

Returns:       Nearest colour in palette
 *****************************************************************************/
UBYTE NearestColourRGBA(UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha)
{
    UBYTE closest = 0;  /* closest colour in palette */
    ULONG min_diff = 0xFFFFFFFF; /* minimum colour difference found */
    ULONG diff;    /*  colour diference found */
    USHORT loop;

    if (alpha!=0 && f_p_palette)
    {
        for (loop = 0; loop < (1<<BROWSER_BPP); loop++)
        {
            if (loop!=TRANSP_COLOUR_INDEX)
            {
                if ((red == f_rgb_palette[loop].r)
                    && (green == f_rgb_palette[loop].g)
                    && (blue == f_rgb_palette[loop].b)
                    && (alpha == f_palette[loop].transp))
                {
                    /* found exact match - no need to look further! */
                    closest = (UBYTE)loop;
                    break; /* out of the for loop */
                }
                diff  = (((ULONG)red -(ULONG) f_rgb_palette[loop].r) * ((ULONG)red -(ULONG) f_rgb_palette[loop].r));
                diff += (((ULONG)green - (ULONG)f_rgb_palette[loop].g) * ((ULONG)green - (ULONG)f_rgb_palette[loop].g));
                diff += (((ULONG)blue -(ULONG) f_rgb_palette[loop].b) * ((ULONG)blue - (ULONG)f_rgb_palette[loop].b));
                diff += (((ULONG)alpha -(ULONG) f_palette[loop].transp) * ((ULONG)alpha - (ULONG)f_palette[loop].transp));
                if (diff < min_diff)
                {
                    min_diff = diff;
                    closest = (UBYTE)loop;
                }
            }
        }
    }
    return (closest);
}

struct colour_name_to_rgb_t
{
	const char *colour_name;
	UBYTE red;
	UBYTE green;
	UBYTE blue;
};

static const struct colour_name_to_rgb_t colour_name_to_rgb[] = {
{ "aliceblue", 				0xF0,0xF8,0xFF },
{ "antiquewhite",			0xFA,0xEB,0xD7 },
{ "aqua",					0x00,0xFF,0xFF },
{ "aquamarine",				0x7F,0xFF,0xD4 },
{ "azure",					0xF0,0xFF,0xFF },
{ "beige",					0xF5,0xF5,0xDC },
{ "bisque",					0xFF,0xE4,0xC4 },
{ "black",					0x00,0x00,0x00 },
{ "blanchedalmond",			0xFF,0xEB,0xCD },
{ "blue",					0x00,0x00,0xFF },
{ "blueviolet",				0x8A,0x2B,0xE2 },
{ "brown",					0xA5,0x2A,0x2A },
{ "burlywood",				0xDE,0xB8,0x87 },
{ "cadetblue",				0x5F,0x9E,0xA0 },
{ "chartreuse", 			0x7F,0xFF,0x00 },
{ "chocolate",				0xD2,0x69,0x1E },
{ "coral",					0xFF,0x7F,0x50 },
{ "cornflowerblue",			0x64,0x95,0xED },
{ "cornsilk",				0xFF,0xF8,0xDC },
{ "crimson",				0xDC,0x14,0x3C },
{ "cyan",					0x00,0xFF,0xFF },
{ "darkblue",				0x00,0x00,0x8B },
{ "darkcyan",				0x00,0x8B,0x8B },
{ "darkgoldenrod",			0xB8,0x86,0x0B },
{ "darkgray",				0xA9,0xA9,0xA9 },
{ "darkgreen",				0x00,0x64,0x00 },
{ "darkkhaki",				0xBD,0xB7,0x6B },
{ "darkmagenta",			0x8B,0x00,0x8B },
{ "darkolivegreen",			0x55,0x6B,0x2F },
{ "darkorange",				0xFF,0x8C,0x00 },
{ "darkorchid",				0x99,0x32,0xCC },
{ "darkred",				0x8B,0x00,0x00 },
{ "darksalmon",				0xE9,0x96,0x7A },
{ "darkseagreen",			0x8F,0xBC,0x8F },
{ "darkslateblue",			0x48,0x3D,0x8B },
{ "darkslategray",			0x2F,0x4F,0x4F },
{ "darkturquoise",			0x00,0xCE,0xD1 },
{ "darkviolet",				0x94,0x00,0xD3 },
{ "deeppink",				0xFF,0x14,0x93 },
{ "deepskyblue",			0x00,0xBF,0xFF },
{ "dimgray",				0x69,0x69,0x69 },
{ "dodgerblue",				0x1E,0x90,0xFF },
{ "firebrick",				0xB2,0x22,0x22 },
{ "floralwhite",			0xFF,0xFA,0xF0 },
{ "forestgreen",			0x22,0x8B,0x22 },
{ "fuchsia",				0xFF,0x00,0xFF },
{ "gainsboro",				0xDC,0xDC,0xDC },
{ "ghostwhite",				0xF8,0xF8,0xFF },
{ "gold",					0xFF,0xD7,0x00 },
{ "goldenrod",				0xDA,0xA5,0x20 },
{ "gray",					0x80,0x80,0x80 },
{ "green",					0x00,0x80,0x00 },
{ "greenyellow",			0xAD,0xFF,0x2F },
{ "honeydew",				0xF0,0xFF,0xF0 },
{ "hotpink",				0xFF,0x69,0xB4 },
{ "indianred",				0xCD,0x5C,0x5C },
{ "indigo",					0x4B,0x00,0x82 },
{ "ivory",					0xFF,0xFF,0xF0 },
{ "khaki",					0xF0,0xE6,0x8C },
{ "lavender",				0xE6,0xE6,0xFA },
{ "lavenderblush",			0xFF,0xF0,0xF5 },
{ "lawngreen",				0x7C,0xFC,0x00 },
{ "lemonchiffon",			0xFF,0xFA,0xCD },
{ "lightblue",				0xAD,0xD8,0xE6 },
{ "lightcoral",				0xF0,0x80,0x80 },
{ "lightcyan",				0xE0,0xFF,0xFF },
{ "lightgoldenrodyellow",	0xFA,0xFA,0xD2 },
{ "lightgreen",				0x90,0xEE,0x90 },
{ "lightgrey",				0xD3,0xD3,0xD3 },
{ "lightpink",				0xFF,0xB6,0xC1 },
{ "lightsalmon",			0xFF,0xA0,0x7A },
{ "lightseagreen",			0x20,0xB2,0xAA },
{ "lightskyblue",			0x87,0xCE,0xFA },
{ "lightslategray",			0x77,0x88,0x99 },
{ "lightsteelblue",			0xB0,0xC4,0xDE },
{ "lightyellow",			0xFF,0xFF,0xE0 },
{ "lime",					0x00,0xFF,0x00 },
{ "limegreen",				0x32,0xCD,0x32 },
{ "linen",					0xFA,0xF0,0xE6 },
{ "magenta",				0xFF,0x00,0xFF },
{ "maroon",					0x80,0x00,0x00 },
{ "mediumaquamarine",		0x66,0xCD,0xAA },
{ "mediumblue",				0x00,0x00,0xCD },
{ "mediumorchid",			0xBA,0x55,0xD3 },
{ "mediumpurple",			0x93,0x70,0xDB },
{ "mediumseagreen",			0x3C,0xB3,0x71 },
{ "mediumslateblue",		0x7B,0x68,0xEE },
{ "mediumspringgreen",		0x00,0xFA,0x9A },
{ "mediumturquoise",		0x48,0xD1,0xCC },
{ "mediumvioletred",		0xC7,0x15,0x85 },
{ "midnightblue",			0x19,0x19,0x70 },
{ "mintcream",				0xF5,0xFF,0xFA },
{ "mistyrose",				0xFF,0xE4,0xE1 },
{ "moccasin",				0xFF,0xE4,0xB5 },
{ "navajowhite",			0xFF,0xDE,0xAD },
{ "navy",					0x00,0x00,0x80 },
{ "oldlace",				0xFD,0xF5,0xE6 },
{ "olive",					0x80,0x80,0x00 },
{ "olivedrab",				0x6B,0x8E,0x23 },
{ "orange",					0xFF,0xA5,0x00 },
{ "orangered",				0xFF,0x45,0x00 },
{ "orchid",					0xDA,0x70,0xD6 },
{ "palegoldenrod",			0xEE,0xE8,0xAA },
{ "palegreen",				0x98,0xFB,0x98 },
{ "paleturquoise",			0xAF,0xEE,0xEE },
{ "palevioletred",			0xDB,0x70,0x93 },
{ "papayawhip",				0xFF,0xEF,0xD5 },
{ "peachpuff",				0xFF,0xDA,0xB9 },
{ "peru",					0xCD,0x85,0x3F },
{ "pink",					0xFF,0xC0,0xCB },
{ "plum",					0xDD,0xA0,0xDD },
{ "powderblue",				0xB0,0xE0,0xE6 },
{ "purple",					0x80,0x00,0x80 },
{ "red",					0xFF,0x00,0x00 },
{ "rosybrown",				0xBC,0x8F,0x8F },
{ "royalblue",				0x41,0x69,0xE1 },
{ "saddlebrown",			0x8B,0x45,0x13 },
{ "salmon",					0xFA,0x80,0x72 },
{ "sandybrown",				0xF4,0xA4,0x60 },
{ "seagreen",				0x2E,0x8B,0x57 },
{ "seashell",				0xFF,0xF5,0xEE },
{ "sienna",					0xA0,0x52,0x2D },
{ "silver",					0xC0,0xC0,0xC0 },
{ "skyblue",				0x87,0xCE,0xEB },
{ "slateblue",				0x6A,0x5A,0xCD },
{ "slategray",				0x70,0x80,0x90 },
{ "snow",					0xFF,0xFA,0xFA },
{ "springgreen",			0x00,0xFF,0x7F },
{ "steelblue",				0x46,0x82,0xB4 },
{ "tan",					0xD2,0xB4,0x8C },
{ "teal",					0x00,0x80,0x80 },
{ "thistle",				0xD8,0xBF,0xD8 },
{ "tomato",					0xFF,0x63,0x47 },
{ "turquoise",				0x40,0xE0,0xD0 },
{ "violet",					0xEE,0x82,0xEE },
{ "wheat",					0xF5,0xDE,0xB3 },
{ "white",					0xFF,0xFF,0xFF },
{ "whitesmoke",				0xF5,0xF5,0xF5 },
{ "yellow",					0xFF,0xFF,0x00 },
{ "yellowgreen",			0x9A,0xCD,0x32 }
};

/* finds the nearest colour in the palette for the colour name given */
static UBYTE NearestColourName(UBYTE *colour_name)
{
	UBYTE i;
	UBYTE ret = (UBYTE)g_BlackColourIndex;

	if (StringsEqualNoCase(colour_name, (const UBYTE *)"transp")
        || StringsEqualNoCase(colour_name, (const UBYTE *)"transparent"))
	{
		ret = TRANSP_COLOUR_INDEX;
	}
	else
	{
		for(i=0; i < NUM_ELEMENTS(colour_name_to_rgb); i++)
		{
			if(StringsEqualNoCase((const UBYTE *)colour_name_to_rgb[i].colour_name, colour_name))
			{
				ret = NearestColourRGB(colour_name_to_rgb[i].red, colour_name_to_rgb[i].green, colour_name_to_rgb[i].blue);
				break;
			}
		}
	}

    return(ret);
}

static ULONG NearestTrueColour(UBYTE * colour_name)
{
	UBYTE i;
	ULONG ret = g_BlackColourIndex;

	if (StringsEqualNoCase(colour_name, (const UBYTE *)"transp")
        || StringsEqualNoCase(colour_name, (const UBYTE *)"transparent"))
	{
		ret = TRANSP_COLOUR_INDEX;
	}
	else
	{
		for(i=0; i < NUM_ELEMENTS(colour_name_to_rgb); i++)
		{
			if(StringsEqualNoCase((const UBYTE *)colour_name_to_rgb[i].colour_name, colour_name))
			{
				
				ret = ((ULONG)colour_name_to_rgb[i].red << 16) |((ULONG)colour_name_to_rgb[i].green << 8) |((ULONG)colour_name_to_rgb[i].blue);
				ret |= 0xff000000;
				break;
			}
		}
	}

    return(ret);
}

void PaletteIndexToRGB( UBYTE palette_index, UBYTE *red, UBYTE *green, UBYTE *blue )
{
#if (BROWSER_BPP < 8)
    if( palette_index >= NUM_ELEMENTS(f_rgb_palette) )
	{
		palette_index = 0;
	}
#endif

	*red = f_rgb_palette[palette_index].r;
	*green = f_rgb_palette[palette_index].g;
	*blue = f_rgb_palette[palette_index].b;
}

UBYTE ColourStringToPaletteIndex( UBYTE *colourStr )
{
	ULONG colour;
	UBYTE colourInd=0;

	if(colourStr[0] == '#') /* colour is identified by hex RGB format */
	{
		if(sscanf((char *)&colourStr[1], "%lx", &colour))  /* see if we can read a hex number */
		{
			UBYTE alpha = (UBYTE)(colour>>24);
			alpha = (UBYTE) ((strlen((const char*)colourStr) > 7) ? alpha : 255);
			colourInd = NearestColourRGBA((UBYTE)(colour>>16), (UBYTE)(colour>>8), (UBYTE)colour, alpha);
			/* colourInd = NearestColourRGB((UBYTE)(colour>>16), (UBYTE)(colour>>8), (UBYTE)colour); */
		}
	}
	else  /* the colour must be identified by name */
	{
		colourInd = NearestColourName(colourStr);
	}
	return( colourInd );
}

ULONG ColourStringToTrueColour( UBYTE *colourStr )
{
	ULONG colour = 0 ;

	if(colourStr[0] == '#') /* colour is identified by hex RGB format */
	{
		if(sscanf((char *)&colourStr[1], "%lx", &colour))  /* see if we can read a hex number */
		{
			return (colour |0xff000000);
		}
	}
	else  /* the colour must be identified by name */
	{
		colour = NearestTrueColour(colourStr);
	}

	return colour;
}


/*****************************************************************************
*
* Function Name : ColourStringToPaletteYUVEntry
* Description   : Converts a colour string to a YUV palette entry
*
* Arguments     : IN:  szColour - Colour string. This must never be NULL.
*                 OUT: yuv      - YUV palette entry. This must never be NULL.
*
* Modifies      :
* Returns       :
*
*****************************************************************************/
void ColourStringToPaletteYUVEntry(UBYTE *szColour, OSDYUVCOLOUR *yuv)
{
    UBYTE palette_index = ColourStringToPaletteIndex(szColour);

    *yuv = f_palette[palette_index];
}

/*****************************************************************************
*
* Function Name :   CreateTranslucentEntry
* Description   :   Creates a new entry in the palettes for a translucent colour.
*
* Parameters    :   Translucency - 0(transparent) - 255(opaque)
*                   OpaqueIndex  - palette index of the normal colour
* Changes       :
* Returns       :   index to the translucent colour entry. (or transparent index
*                   if we are not in 256 colour mode)
*****************************************************************************/
UBYTE CreateTranslucentEntry(UBYTE Translucency, UBYTE OpaqueIndex)
{
#if (BROWSER_BPP==8) && defined(TRANSLUCENT_COLOURS_SUPPORTED)
    /* Translucency is only supported in 256 colour mode */
    OSDYUVCOLOUR NewElement;
    UBYTE red, green, blue;
    STATUS status = OK;
    UBYTE i;

    static UBYTE MaxEntry = (1 << BROWSER_BPP) - 1;

    /* CQ5243 - Specifying transparency with a colour of transparent, should return transparent! */
	if (Translucency == 255 || OpaqueIndex==TRANSP_COLOUR_INDEX)
	{
		return TRANSP_COLOUR_INDEX;
	}

    PaletteIndexToRGB(OpaqueIndex, &red, &green, &blue);

    for (i=MaxEntry; i > (MaxEntry - NUM_TRANSLUCENT_COLOURS); --i)
    {
        if( (f_rgb_palette[i].r == red) &&
            (f_rgb_palette[i].g == green) &&
            (f_rgb_palette[i].b == blue) &&
            (f_TransValues[MaxEntry - i] == Translucency) )
        { /* we already have an identical entry */
            return i;
        }
    }

    if (f_CurrentTranslucentIndex == (MaxEntry - NUM_TRANSLUCENT_COLOURS))
    {
        /* need to wrap round and replace the oldest translucent entry */
        f_CurrentTranslucentIndex = MaxEntry;
    } else {
        --f_CurrentTranslucentIndex;
    }

    /* Now we are looking at the correct index for the new colour - add it to the palette */
    f_rgb_palette[f_CurrentTranslucentIndex].r = red;
    f_rgb_palette[f_CurrentTranslucentIndex].g = green;
    f_rgb_palette[f_CurrentTranslucentIndex].b = blue;
    f_TransValues[MaxEntry - f_CurrentTranslucentIndex] = Translucency;

    ConvertRGBPaletteEntryToYUV(f_CurrentTranslucentIndex, &NewElement);
    NewElement.transp = Translucency;

	f_palette[f_CurrentTranslucentIndex].transp = Translucency;

	/* CQ# 261989 : Add the newly created color to HTML RGB and YUV palette */
	
	APISet_HTMLPalette(f_rgb_palette,f_palette);


#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("CreateTranslucentEntry: Trans=%u, index=%u\n", Translucency, f_CurrentTranslucentIndex);
#endif

    /* Refresh the palettes */
    if (tarea)
    {
        status |= APISetAreaPaletteColour(tarea, f_CurrentTranslucentIndex, &NewElement);
    }
    if (bg_area)
    {
        status |= APISetAreaPaletteColour(bg_area, f_CurrentTranslucentIndex, &NewElement);
    }

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("CreateTranslucentEntry: Status=%u\n", status);
#endif


    if (status == OK)
	{
		f_bTranslucentColoursCreated = TRUE;
        return f_CurrentTranslucentIndex;
	}
    else
	{
        return OpaqueIndex;
	}

#else
    /* not using 256 colour palette - translucency not supported */
    return OpaqueIndex;
#endif
}



/*****************************************************************************
*
* Function Name :   ResetTranslucentColours
* Description   :   Sets the translucent values of the palette to be opaque.
*
* Parameters    :
*
* Changes       :
* Returns       :
*****************************************************************************/
void ResetTranslucentColours()
{
#if (BROWSER_BPP==8) && defined(TRANSLUCENT_COLOURS_SUPPORTED)
    UBYTE i;
    static UBYTE MaxEntry = (1 << BROWSER_BPP) - 1;

	if (f_bTranslucentColoursCreated)
	{
		for (i=MaxEntry; i > (MaxEntry - NUM_TRANSLUCENT_COLOURS); --i)
		{
			f_palette[i].transp = 0xFF;
			f_TransValues[MaxEntry - i] = 0xFF;
		}
		f_bTranslucentColoursCreated = FALSE;

        if (tarea)
        {
            APISetAreaPalette(tarea, f_palette);
        }
        /* Reset the palette for any off screen area */
        if (bg_area)
        {
            APISetAreaPalette(bg_area, f_palette);
        }
	}

    f_CurrentTranslucentIndex = MaxEntry - NUM_TRANSLUCENT_COLOURS;

#endif
}

/*****************************************************************************
*
* Function Name :   LoadPalette
* Description   :   Load an 8-bit palette from the OFS
*
* Parameters    :   Current frame and source URL
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS LoadPalette(FRAME *frame, UBYTE *src, BOOLEAN useAllColors)
{
    STATUS status=OK;

#if (BROWSER_BPP==8)
	UBYTE full_name[MAX_HREF+1];

    if (frame)
    {
		ResolveURL(frame, src, full_name);

		if (SRC_IS_8BP_FILE(src))
		{
			CONTENT_OBJ *content_obj;

			content_obj = RequestContentObject(full_name, CT_DOWNLOADEDPALETTE);
			if (content_obj!=NULL) /* have actually found reference */
			{
				content_obj->frame = frame;
				f_useAllColors = useAllColors;
				status = STATUS_DEFER_DEFAULT; /* continue decoding HTML later */
			}
		}
    }
#endif

    return (status);
}

/*****************************************************************************
*
* Function Name :   SetDownloadedPalette
* Description   :   Set a palette loaded from the OFS
*
* Parameters    :   Current frame and palette content object
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS SetDownloadedPalette(FRAME *frame, CONTENT_OBJ *palette_obj)
{
	STATUS status=ERROR;

	if (frame && palette_obj && palette_obj->szSrc && palette_obj->data_available)
	{
#if (BROWSER_BPP==8)
		if (SRC_IS_8BP_FILE(palette_obj->szSrc))
		{
			/* check for the correct size and header of the palette file */
			if (palette_obj->size == (6 + (256 * 4))) /* 6 = "NDS8BP" header, 256 4-byte entries */
			{
				if (!memcmp(palette_obj->data, "NDS8BP", 6))
				{
					USHORT i=0;
					UBYTE num_ipg_palette_entries = (UBYTE)NUM_IPG_PALETTE_ENTRIES;

					/* increment the content object data pointer past the file header */
					palette_obj->data_ptr += 6;

					if(f_useAllColors)
					{
						num_ipg_palette_entries = 0;
					}
					/* skip over the first NUM_IPG_PALETTE_ENTRIES colours in the palette */
					for (i=0; i<num_ipg_palette_entries; i++)
					{
						palette_obj->data_ptr+=4; /* skip over RGBA bytes */
					}
					/* parse and set the new palette (but not the default iPG and translucent colours) */
					for (i=num_ipg_palette_entries; i<(256-num_ipg_palette_entries); i++)
					{
                        f_rgb_palette[i].r = (UBYTE)(*palette_obj->data_ptr++);
                        f_rgb_palette[i].g = (UBYTE)(*palette_obj->data_ptr++);
                        f_rgb_palette[i].b = (UBYTE)(*palette_obj->data_ptr++);

                        APIRgb2Yuv(&f_rgb_palette[i], &f_palette[i]);
                        f_palette[i].transp =(UBYTE)(*palette_obj->data_ptr);
						palette_obj->data_ptr++;
                    }
                    /* this has to be transparent */
                    f_palette[TRANSP_COLOUR_INDEX].transp = 0;

					/* set the new palette */
					SetPalette();

                    /* If we are using the daVinci graphics library */
                    if (JSImage_IsDavinciInUse())
                    {
                        /* Setup a copy of our new palette in daVinci */
                        Browser_SetupDavinciPalette();
                    }
					/* reset the colour/style information as the indexes may have changed */
					ResetHtmlStyleStack();
				}
				else
				{
#ifdef REPORT_WARNINGS
					Browser_ReportWarning("%s - Invalid NDS 8BP palette file\n", palette_obj->szSrc);
#endif
				}
			}

			status = OK;
		}
#endif /* (BROWSER_BPP==8) */

		FreeContentObject(palette_obj);

        /* Notify JS that the palette has been set */
        JSNavigatorPaletteSet(frame);

        /* Continue decoding any remaining HTML in the frame. If the palette
           has been set from JS then the content object could be set to NULL. */
        if (frame->content_obj != NULL)
        {
            TriggerHTML(frame);
        }
	}

	return(status);
}


/*****************************************************************************
*
* Function Name : Browser_SetupDavinciPalette
* Description   : Sets the palette within Davinci to match our current palette
*
* Arguments     :
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS Browser_SetupDavinciPalette(void)
{
    STATUS rc = ERROR;

    /* Allocate memory for the palette data that will be passed to Davinci */
    ULONG *palette = BROWSER_malloc((1 << BROWSER_BPP) * sizeof(ULONG));

    if (palette != NULL)
    {
        USHORT i;

        /* Construct an RGBA palette from our RGB and YUVA palettes */
        for (i = 0; i <= MAX_PALETTE_INDEX; i++)
        {
            /* Take the alpha value from our YUVA palette */
            palette[i]  = (ULONG)(f_palette[i].transp) << 24;

            /* Take an entry from our RGB palette */
            palette[i] |= (ULONG)(f_rgb_palette[i].r) << 16;
            palette[i] |= (ULONG)(f_rgb_palette[i].g) << 8;
            palette[i] |= (ULONG)(f_rgb_palette[i].b);
        }
        /* Set the Davinci palette */
        rc = APIDavinci_SetPalette(palette + 1);

        BROWSER_free(palette);
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"SetupDavinciPalette: palette");
    }
    return rc;
}
