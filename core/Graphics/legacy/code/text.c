/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    iEngine
*  Task/Module Name    :    Legacygraphics
*  File Name           :    text.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    Legacy text drawing emulation
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.21  $$Author:   janakiramr  $$Date:   Jun 04 2007 17:15:08  $
*
******************************************************************************/

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "corefont.h"
#include "osdobj.h"
#include "davinciheap.h"
static LGDavinciFont *registered_fonts;
extern STATUS APIDavinci_GetFontStringWidth( DavinciFont *font, UBYTE *string, USHORT *stringWidth);
extern STATUS APIDavinci_FontStringWidth( DavinciFont *font, UBYTE *string, LONG *result );

STATUS drawTextFontSingleLineTrueColour(TAG area_tag, USHORT x, USHORT y, USHORT width,
                       USHORT height, const UBYTE *string,
                       const FONT_FORMAT_TRUECOLOUR *format);

/* Prototype */
extern STATUS drawMultiTextFontTrueColour(TAG area, USHORT x, USHORT y, USHORT height,
                        USHORT width, const FONT_FORMAT_TRUECOLOUR *f_format,
                        USHORT lm, USHORT rm, USHORT tm, USHORT bm,
                        const UBYTE *string);
STATUS charFontWidthTruecolour(const USHORT char16, const UBYTE prefix, const FONT_FORMAT_TRUECOLOUR* format,
                          USHORT *width, const UBYTE * c2f_lut);
const UBYTE *strip_prefix(const UBYTE *str, int *bpc);


/* Taken from Core 3.1 GUI/Textdraw.c */
/* these tables are used to convert from the DVB defined character sets to the font */
/* the font has 255 characters that combine the two supported character sets */

const UBYTE dvbdef_lut[256] = {
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,
    0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,0x2C,0x2D,0x2E,0x2F,
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3A,0x3B,0x3C,0x3D,0x3E,0x3F,
    0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4A,0x4B,0x4C,0x4D,0x4E,0x4F,
    0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5A,0x5B,0x5C,0x5D,0x5E,0x5F,
    0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6A,0x6B,0x6C,0x6D,0x6E,0x6F,
    0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7A,0x7B,0x7C,0x7D,0x7E,0x7F,
    0x80,0x81,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8A,0x8B,0x8C,0x8D,0x8E,0x8F,
    0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9A,0x9B,0x9C,0x9D,0x9E,0x7F,
    0xA0,0xA1,0xA2,0xA3,0x9F,0xA5,0x7F,0xA7,0xA4,0x27,0x22,0xAB,0x01,0x15,0x11,0x1F,
    0xB0,0xB1,0xB2,0xB3,0xB4,0xB0,0xB6,0xB7,0xB8,0x27,0x22,0xBB,0xBC,0xBD,0xBE,0xBF,
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F, /* no-space accents are ignored */
    0xAF,0xB9,0xAE,0xA9,0x03,0x05,0xAC,0xA6,0x7F,0x7F,0x7F,0x7F,0x09,0x19,0x0B,0x1B,
    0x00,0xC6,0x02,0xAA,0x04,0x7F,0x06,0x07,0x08,0xD8,0x0A,0xBA,0x0C,0x0D,0x0E,0x0F,
    0x10,0xE6,0x12,0x13,0x14,0xFD,0x16,0x17,0x18,0xF8,0x1A,0xDF,0x1C,0x1D,0x1E,0x7F }; /* SHY -> no char */

const UBYTE dvb5_lut[256] = {
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,
    0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,0x2C,0x2D,0x2E,0x2F,
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3A,0x3B,0x3C,0x3D,0x3E,0x3F,
    0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4A,0x4B,0x4C,0x4D,0x4E,0x4F,
    0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5A,0x5B,0x5C,0x5D,0x5E,0x5F,
    0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6A,0x6B,0x6C,0x6D,0x6E,0x6F,
    0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7A,0x7B,0x7C,0x7D,0x7E,0x7F,
    0x80,0x81,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8A,0x8B,0x8C,0x8D,0x8E,0x8F,
    0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9A,0x9B,0x9C,0x9D,0x9E,0x7F,
    0xA0,0xA1,0xA2,0xA3,0xA4,0xA5,0xA6,0xA7,0xA8,0xA9,0xAA,0xAB,0xAC,0x7F,0xAE,0xAF, /* SHY -> no char */
    0xB0,0xB1,0xB2,0xB3,0xB4,0xB0,0xB6,0xB7,0xB8,0xB9,0xBA,0xBB,0xBC,0xBD,0xBE,0xBF,
    0xC0,0xC1,0xC2,0xC3,0xC4,0xC5,0xC6,0xC7,0xC8,0xC9,0xCA,0xCB,0xCC,0xCD,0xCE,0xCF,
    0xD0,0xD1,0xD2,0xD3,0xD4,0xD5,0xD6,0xD7,0xD8,0xD9,0xDA,0xDB,0xDC,0xDD,0xDE,0xDF,
    0xE0,0xE1,0xE2,0xE3,0xE4,0xE5,0xE6,0xE7,0xE8,0xE9,0xEA,0xEB,0xEC,0xED,0xEE,0xEF,
    0xF0,0xF1,0xF2,0xF3,0xF4,0xF5,0xF6,0xF7,0xF8,0xF9,0xFA,0xFB,0xFC,0xFD,0xFE,0xFF };

const SHORT dvb9_lut[256] = {
    0x0000 ,0x0001 ,0x0002 ,0x0003 ,0x0004 ,0x0005 ,0x0006 ,0x0007 ,
    0x0008 ,0x0009 ,0x000A ,0x000B ,0x000C ,0x000D ,0x000E ,0x000F ,
    0x0010 ,0x0011 ,0x0012 ,0x0013 ,0x0014 ,0x0015 ,0x0016 ,0x0017 ,
    0x0018 ,0x0019 ,0x001A ,0x001B ,0x001C ,0x001D ,0x001E ,0x001F ,
    0x0020 ,0x0021 ,0x0022 ,0x0023 ,0x0024 ,0x0025 ,0x0026 ,0x0027 ,
    0x0028 ,0x0029 ,0x002A ,0x002B ,0x002C ,0x002D ,0x002E ,0x002F ,
    0x0030 ,0x0031 ,0x0032 ,0x0033 ,0x0034 ,0x0035 ,0x0036 ,0x0037 ,
    0x0038 ,0x0039 ,0x003A ,0x003B ,0x003C ,0x003D ,0x003E ,0x003F ,
    0x0040 ,0x0041 ,0x0042 ,0x0043 ,0x0044 ,0x0045 ,0x0046 ,0x0047 ,
    0x0048 ,0x0049 ,0x004A ,0x004B ,0x004C ,0x004D ,0x004E ,0x004F ,
    0x0050 ,0x0051 ,0x0052 ,0x0053 ,0x0054 ,0x0055 ,0x0056 ,0x0057 ,
    0x0058 ,0x0059 ,0x005A ,0x005B ,0x005C ,0x005D ,0x005E ,0x005F ,
    0x0060 ,0x0061 ,0x0062 ,0x0063 ,0x0064 ,0x0065 ,0x0066 ,0x0067 ,
    0x0068 ,0x0069 ,0x006A ,0x006B ,0x006C ,0x006D ,0x006E ,0x006F ,
    0x0070 ,0x0071 ,0x0072 ,0x0073 ,0x0074 ,0x0075 ,0x0076 ,0x0077 ,
    0x0078 ,0x0079 ,0x007A ,0x007B ,0x007C ,0x007D ,0x007E ,0x007F ,
    0x0080 ,0x0081 ,0x0082 ,0x0083 ,0x0084 ,0x0085 ,0x0086 ,0x0087 ,
    0x0088 ,0x0089 ,0x008A ,0x008B ,0x008C ,0x008D ,0x008E ,0x008F ,
    0x0090 ,0x0091 ,0x0092 ,0x0093 ,0x0094 ,0x0095 ,0x0096 ,0x0097 ,
    0x0098 ,0x0099 ,0x009A ,0x009B ,0x009C ,0x009D ,0x009E ,0x009F ,
    0x00A0 ,0x00A1 ,0x00A2 ,0x00A3 ,0x20AC ,0x00A5 ,0x0160 ,0x00A7 ,
    0x0161 ,0x00A9 ,0x00AA ,0x00AB ,0x00AC ,0x00AD ,0x00AE ,0x00AF ,
    0x00B0 ,0x00B1 ,0x00B2 ,0x00B3 ,0x017D ,0x00B5 ,0x00B6 ,0x00B7 ,
    0x017E ,0x00B9 ,0x00BA ,0x00BB ,0x0152 ,0x0153 ,0x0178 ,0x00BF ,
    0x00C0 ,0x00C1 ,0x00C2 ,0x00C3 ,0x00C4 ,0x00C5 ,0x00C6 ,0x00C7 ,
    0x00C8 ,0x00C9 ,0x00CA ,0x00CB ,0x00CC ,0x00CD ,0x00CE ,0x00CF ,
    0x00D0 ,0x00D1 ,0x00D2 ,0x00D3 ,0x00D4 ,0x00D5 ,0x00D6 ,0x00D7 ,
    0x00D8 ,0x00D9 ,0x00DA ,0x00DB ,0x00DC ,0x00DD ,0x00DE ,0x00DF ,
    0x00E0 ,0x00E1 ,0x00E2 ,0x00E3 ,0x00E4 ,0x00E5 ,0x00E6 ,0x00E7 ,
    0x00E8 ,0x00E9 ,0x00EA ,0x00EB ,0x00EC ,0x00ED ,0x00EE ,0x00EF ,
    0x00F0 ,0x00F1 ,0x00F2 ,0x00F3 ,0x00F4 ,0x00F5 ,0x00F6 ,0x00F7 ,
    0x00F8 ,0x00F9 ,0x00FA ,0x00FB ,0x00FC ,0x00FD ,0x00FE ,0x00FF };

#if 0
const USHORT latin5_unicode [] = {
0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007,
0x0008, 0x0009, 0x000A, 0x000B, 0x000C, 0x000D, 0x000E, 0x000F,
0x0010, 0x0011, 0x0012, 0x0013, 0x0014, 0x0015, 0x0016, 0x0017,
0x0018, 0x0019, 0x001A, 0x001B, 0x001C, 0x001D, 0x001E, 0x001F,
0x0020, 0x0021, 0x0022, 0x0023, 0x0024, 0x0025, 0x0026, 0x0027,
0x0028, 0x0029, 0x002A, 0x002B, 0x002C, 0x002D, 0x002E, 0x002F,
0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037,
0x0038, 0x0039, 0x003A, 0x003B, 0x003C, 0x003D, 0x003E, 0x003F,
0x0040, 0x0041, 0x0042, 0x0043, 0x0044, 0x0045, 0x0046, 0x0047,
0x0048, 0x0049, 0x004A, 0x004B, 0x004C, 0x004D, 0x004E, 0x004F,
0x0050, 0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057,
0x0058, 0x0059, 0x005A, 0x005B, 0x005C, 0x005D, 0x005E, 0x005F,
0x0060, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066, 0x0067,
0x0068, 0x0069, 0x006A, 0x006B, 0x006C, 0x006D, 0x006E, 0x006F,
0x0070, 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076, 0x0077,
0x0078, 0x0079, 0x007A, 0x007B, 0x007C, 0x007D, 0x007E, 0x007F,
0x0080, 0x0081, 0x0082, 0x0083, 0x0084, 0x0085, 0x0086, 0x0087,
0x0088, 0x0089, 0x008A, 0x008B, 0x008C, 0x008D, 0x008E, 0x008F,
0x0090, 0x0091, 0x0092, 0x0093, 0x0094, 0x0095, 0x0096, 0x0097,
0x0098, 0x0099, 0x009A, 0x009B, 0x009C, 0x009D, 0x009E, 0x009F,
0x00A0, 0x0401, 0x0402, 0x0403, 0x0404, 0x0405, 0x0406, 0x0407,
0x0408, 0x0409, 0x040A, 0x040B, 0x040C, 0x00AD, 0x040E, 0x040F,
0x0410, 0x0411, 0x0412, 0x0413, 0x0414, 0x0415, 0x0416, 0x0417,
0x0418, 0x0419, 0x041A, 0x041B, 0x041C, 0x041D, 0x041E, 0x041F,
0x0420, 0x0421, 0x0422, 0x0423, 0x0424, 0x0425, 0x0426, 0x0427,
0x0428, 0x0429, 0x042A, 0x042B, 0x042C, 0x042D, 0x042E, 0x042F,
0x0430, 0x0431, 0x0432, 0x0433, 0x0434, 0x0435, 0x0436, 0x0437,
0x0438, 0x0439, 0x043A, 0x043B, 0x043C, 0x043D, 0x043E, 0x043F,
0x0440, 0x0441, 0x0442, 0x0443, 0x0444, 0x0445, 0x0446, 0x0447,
0x0448, 0x0449, 0x044A, 0x044B, 0x044C, 0x044D, 0x044E, 0x044F,
0x2116, 0x0451, 0x0452, 0x0453, 0x0454, 0x0455, 0x0456, 0x0457,
0x0458, 0x0459, 0x045A, 0x045B, 0x045C, 0x00A7, 0x045E, 0x045F
} ;
#else
const USHORT latin5_unicode [] = {
0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007,
0x0008, 0x0009, 0x000A, 0x000B, 0x000C, 0x000D, 0x000E, 0x000F,
0x0010, 0x0011, 0x0012, 0x0013, 0x0014, 0x0015, 0x0016, 0x0017,
0x0018, 0x0019, 0x001A, 0x001B, 0x001C, 0x001D, 0x001E, 0x001F,
0x0020, 0x0021, 0x0022, 0x0023, 0x0024, 0x0025, 0x0026, 0x0027,
0x0028, 0x0029, 0x002A, 0x002B, 0x002C, 0x002D, 0x002E, 0x002F,
0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037,
0x0038, 0x0039, 0x003A, 0x003B, 0x003C, 0x003D, 0x003E, 0x003F,
0x0040, 0x0041, 0x0042, 0x0043, 0x0044, 0x0045, 0x0046, 0x0047,
0x0048, 0x0049, 0x004A, 0x004B, 0x004C, 0x004D, 0x004E, 0x004F,
0x0050, 0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057,
0x0058, 0x0059, 0x005A, 0x005B, 0x005C, 0x005D, 0x005E, 0x005F,
0x0060, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066, 0x0067,
0x0068, 0x0069, 0x006A, 0x006B, 0x006C, 0x006D, 0x006E, 0x006F,
0x0070, 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076, 0x0077,
0x0078, 0x0079, 0x007A, 0x007B, 0x007C, 0x007D, 0x007E, 0x007F,
0x0080, 0x0081, 0x0082, 0x0083, 0x0084, 0x0085, 0x0086, 0x0087,
0x0088, 0x0089, 0x008A, 0x008B, 0x008C, 0x008D, 0x008E, 0x008F,
0x0090, 0x0091, 0x0092, 0x0093, 0x0094, 0x0095, 0x0096, 0x0097,
0x0098, 0x0099, 0x009A, 0x009B, 0x009C, 0x009D, 0x009E, 0x009F,
0x00A0, 0x00A1, 0x00A2, 0x00A3, 0x00A4, 0x00A5, 0x00A6, 0x00A7,
0x00A8, 0x00A9, 0x00AA, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x00AF,
0x00B0, 0x00B1, 0x00B2, 0x00B3, 0x00B4, 0x00B5, 0x00B6, 0x00B7,
0x00B8, 0x00B9, 0x00BA, 0x00BB, 0x00BC, 0x00BD, 0x00BE, 0x00BF,
0x00C0, 0x00C1, 0x00C2, 0x00C3, 0x00C4, 0x00C5, 0x00C6, 0x00C7,
0x00C8, 0x00C9, 0x00CA, 0x00CB, 0x00CC, 0x00CD, 0x00CE, 0x00CF,
0x011E, 0x00D1, 0x00D2, 0x00D3, 0x00D4, 0x00D5, 0x00D6, 0x00D7,
0x00D8, 0x00D9, 0x00DA, 0x00DB, 0x00DC, 0x0130, 0x015E, 0x00DF,
0x00E0, 0x00E1, 0x00E2, 0x00E3, 0x00E4, 0x00E5, 0x00E6, 0x00E7,
0x00E8, 0x00E9, 0x00EA, 0x00EB, 0x00EC, 0x00ED, 0x00EE, 0x00EF,
0x011F, 0x00F1, 0x00F2, 0x00F3, 0x00F4, 0x00F5, 0x00F6, 0x00F7,
0x00F8, 0x00F9, 0x00FA, 0x00FB, 0x00FC, 0x0131, 0x015F, 0x00FF
};

#endif

/* CSCux11477:
 * LATIN5 to unicode mapping.
 * unused LATIN5 character value mapping to respective language in UNICODE.
 */
const USHORT latin5_ext_unicode [] = {
0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007,
0x0008, 0x0009, 0x000A, 0x000B, 0x000C, 0x000D, 0x000E, 0x000F,
0x0010, 0x0011, 0x0012, 0x0013, 0x0014, 0x0015, 0x0016, 0x0017,
0x0018, 0x0019, 0x001A, 0x001B, 0x001C, 0x001D, 0x001E, 0x001F,
0x0020, 0x0021, 0x0022, 0x0023, 0x0024, 0x0025, 0x0026, 0x0027,
0x0028, 0x0029, 0x002A, 0x002B, 0x002C, 0x002D, 0x002E, 0x002F,
0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037,
0x0038, 0x0039, 0x003A, 0x003B, 0x003C, 0x003D, 0x003E, 0x003F,
0x0040, 0x0041, 0x0042, 0x0043, 0x0044, 0x0045, 0x0046, 0x0047,
0x0048, 0x0049, 0x004A, 0x004B, 0x004C, 0x004D, 0x004E, 0x004F,
0x0050, 0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057,
0x0058, 0x0059, 0x005A, 0x005B, 0x005C, 0x005D, 0x005E, 0x005F,
0x0060, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066, 0x0067,
0x0068, 0x0069, 0x006A, 0x006B, 0x006C, 0x006D, 0x006E, 0x006F,
0x0070, 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076, 0x0077,
0x0078, 0x0079, 0x007A, 0x007B, 0x007C, 0x007D, 0x007E, 0x0101,
0x010D, 0x0113, 0x0123, 0x012B, 0x0137, 0x013C, 0x0146, 0x0161,
0x016B, 0x017E, 0x0100, 0x010C, 0x0112, 0x0122, 0x012A, 0x0136,
0x013B, 0x0145, 0x0160, 0x016A, 0x017D, 0x0104, 0x0118, 0x0116,
0x012E, 0x0172, 0x0105, 0x0119, 0x0117, 0x012F, 0x0173, 0x009F,
0x00A0, 0x00A1, 0x00A2, 0x00A3, 0x00A4, 0x00A5, 0x00A6, 0x00A7,
0x00A8, 0x00A9, 0x00AA, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x00AF,
0x00B0, 0x00B1, 0x00B2, 0x00B3, 0x00B4, 0x00B5, 0x00B6, 0x00B7,
0x00B8, 0x00B9, 0x00BA, 0x00BB, 0x00BC, 0x00BD, 0x00BE, 0x00BF,
0x00C0, 0x00C1, 0x00C2, 0x00C3, 0x00C4, 0x00C5, 0x00C6, 0x00C7,
0x00C8, 0x00C9, 0x00CA, 0x00CB, 0x00CC, 0x00CD, 0x00CE, 0x00CF,
0x0100, 0x00D1, 0x00D2, 0x00D3, 0x00D4, 0x00D5, 0x00D6, 0x00D7,
0x00D8, 0x00D9, 0x00DA, 0x00DB, 0x00DC, 0x0130, 0x015E, 0x00DF,
0x00E0, 0x00E1, 0x00E2, 0x00E3, 0x00E4, 0x00E5, 0x00E6, 0x00E7,
0x00E8, 0x00E9, 0x00EA, 0x00EB, 0x00EC, 0x00ED, 0x00EE, 0x00EF,
0x011F, 0x00F1, 0x00F2, 0x00F3, 0x00F4, 0x00F5, 0x00F6, 0x00F7,
0x00F8, 0x00F9, 0x00FA, 0x00FB, 0x00FC, 0x0131, 0x015F, 0x00FF
};

const UBYTE *strip_prefix(const UBYTE *str, int *bpc)
{
    switch(str[0])
    {
    case DVB_CYRILLIC_PRE:
        /* *bpc = 2; */ /* Balaguru: Commented & added the next line */
        *bpc = 1;       /* Balaguru: Single Byte to Unicode conversion of the input string is messed up in case of DVB_CYRILLIC_PRE */
        str++;
        break;
    case DVB_UNICODE_PRE: /* Balaguru: added for parsing unicode string */
        *bpc = 2;
        str++;
        break;
    case DVB_8859_EXT_PRE:
        *bpc = 1;
        str +=3;
        break;
    case DVB_ARABIC_PRE:
    case DVB_GREEK_PRE:
    case DVB_HEBREW_PRE:
    case DVB_LATIN5_PRE:
    case DVB_LATIN9_PRE:
/*    case DVB_UNICODE_PRE:*/ /* Balaguru: Commented as the Unicode string has to be parsed differently */
    case DVB_GB2312_PRE:
        str++;
    default:
        *bpc = 1;
        break;
    }
    return str;
}

uint16_t *LGExpandText(const UBYTE *s)
{
    uint16_t *us = NULL;
    int bpc,len=0;

    const UBYTE *c2f_lut = NULL;

    if( s == NULL)
        return NULL;

    switch(s[0])
    {
        case DVB_LATIN5_PRE:
            c2f_lut = dvb5_lut;
            break;
        case DVB_LATIN9_PRE:    
            c2f_lut = (UBYTE *)dvb9_lut;
            break;
        case DVB_UNICODE_PRE:
            c2f_lut = dvbdef_lut;
            break;
        case DVB_CYRILLIC_PRE:
        case DVB_ARABIC_PRE:
        case DVB_GREEK_PRE:
        case DVB_HEBREW_PRE:
        case NDS_REVERSED_HEBREW:
            c2f_lut = NULL;
            break;
        case DVB_8859_EXT_PRE: /* TO DO : Add a switch case for the CHARSET selection */ 
            c2f_lut = dvb5_lut;
            break;
        default: /* ANSI so use the DVB default table */
            c2f_lut = dvbdef_lut;
            break;
    }


    s = strip_prefix(s, &bpc);

    if(bpc == 1)
    {
        int i;
        len = strlen((char *)s);
        us = daVinciHEAP_allocate((len * sizeof(*us) + 2),DAVINCI_HEAP_USER_LEGACY);
        if(us != NULL)
        {
            for(i = 0; i <= len; i++)
            {
                if(c2f_lut == NULL)
                {
                    us[i] = s[i];
                }
                else
                {
                    us[i] = c2f_lut[s[i]];
                }
            }
            us[--i] = '\0';
        }
    }
    else
    {
       
        for(len = 0; s[len] || s[len+1]; len += 2); /*  Balaguru - changed && to || operator */
        us = daVinciHEAP_allocate((len + 2),DAVINCI_HEAP_USER_LEGACY);

        if(us != NULL)
         {
             uint32_t count =0,i;
             for(i=0;i< (uint32_t) len;i =i+2)
             {
                 us[count++] = ((s[i] << 8) | (s[i+1]));
             }
             us[count]=0;
         }
    }

    return us;
}

#ifndef UNIT_TESTING
static LGDavinciFont *find_font_data(void *data, int pointsize, UBYTE fonttype)
{
    LGDavinciFont *df = registered_fonts;

    while(df != NULL)
    {
        if(df->data == data)
        {  
            break;
        }
           
        df = df->next;
    }

    return df;
}


ULONG LGRegisterFont(UBYTE * name, CORE_FONT * cf, UBYTE c_pointsize, UBYTE bDynamic, ULONG fontStyle, UBYTE * fontFamily)
{

    corefont_data cfd = { COREFONT_MAGIC };
    LGDavinciFont *df = NULL;
    int size, isstatic;
    int pointsize = (int)c_pointsize;
    void *data = NULL;
    borazonefont_data borafontdata ={BORAZONE_MAGIC}; /* BORAZONE-Balaguru */
    sinotypefont_data sinofontdata ={SINOTYPE_MAGIC}; /* SINOTYPE*/
    panoramafont_data panofontdata = {PANORAMA_MAGIC}; /* PANORAMA */
    wtlefont_data wtlefontdata = {WTLE_MAGIC};/*MONOTYPE*/
    schimafont_data schimadata = {SCHIMA_MAGIC};
    DAVINCI_DECL;
    davinci_rc = ERR_DAVINCI_FAILED;

    switch(cf->font_type)
    {
    case TYPE_BM_FONT:
        cfd.font = cf->font_ptr.bm_font;
        cfd.pages = 1;
        goto bm_common;
    case TYPE_DOUBLE_BYTE_BM_FONT:
        cfd.font = (void *)cf->font_ptr.unicode_bm_font->bm_font_page;
        cfd.pages = MAX_FONT_CHARS;
    bm_common:
        cfd.pointsize = pointsize;
        cfd.charset = cf->char_set;
        data = &cfd;
        size = sizeof(cfd);
        isstatic = FALSE;
        break;
    case TYPE_FFS_FONT:
    case TYPE_FFS_EXT_FONT:
        data = (void *)cf->font_ptr.ffs_font->ffs;
        size = cf->font_ptr.ffs_font->length;
        isstatic = TRUE;
        break;
   case TYPE_BORAZONEFONT: /* BORAZONE-Balaguru : added for borazone registration */
        borafontdata.font  = (void *)cf->font_ptr.borazone_font;
        borafontdata.pointsize = pointsize;
        borafontdata.charset   = cf->char_set;
        borafontdata.fonttype  = cf->font_type;
        data = &borafontdata;
        size = sizeof(borafontdata);
        isstatic = FALSE;
        break;
   case TYPE_SINOTYPE_FONT: /* Sinotype: added for borazone registration */
        sinofontdata.font  = (void *)cf->font_ptr.sino_type_font;
        sinofontdata.pointsize = pointsize;
        sinofontdata.charset   = cf->char_set;
        sinofontdata.fonttype  = cf->font_type;
        data = &sinofontdata;
        size = sizeof(sinofontdata);
        isstatic = FALSE;
        break;
   case TYPE_PANORAMA_FONT: /* Panorama registration */
        panofontdata.font  = (void *)cf->font_ptr.pano_font;
        panofontdata.pointsize = pointsize;
        panofontdata.charset   = cf->char_set;
        panofontdata.fonttype  = cf->font_type;
        panofontdata.preData = NULL;
        data = &panofontdata;
        size = sizeof(panofontdata);
        isstatic = FALSE;
        break;
    case TYPE_PANORAMA_EXT_FONT:
        cf->font_type = TYPE_PANORAMA_FONT;
        panofontdata.font  = (void *)cf->font_ptr.pano_font;
        panofontdata.pointsize = pointsize;
        panofontdata.charset   = cf->char_set;
        panofontdata.fonttype  = cf->font_type;
        panofontdata.preData = (void*)cf->font_ptr.pano_font_ext->pre_data;
        data = &panofontdata;
        size = sizeof(panofontdata);
        isstatic = FALSE;
	 break;
	 case TYPE_MONOTYPE_FONT:
        cf->font_type = TYPE_MONOTYPE_FONT;
        wtlefontdata.font  = (void *)cf->font_ptr.monotype_font;
        wtlefontdata.pointsize = pointsize;
        wtlefontdata.charset   = cf->char_set;
        wtlefontdata.fonttype  = cf->font_type;
        wtlefontdata.preData = NULL;
        data = &wtlefontdata;
        size = sizeof(wtlefontdata);
        isstatic = FALSE;/*Scalable fonts*/
         break;
	case TYPE_SCHIMA_COMPLEX_FONT: /* schima registration */
		schimadata.font  = (void *)cf->font_ptr.schima_font;
		schimadata.pointsize = pointsize;
		schimadata.charset   = cf->char_set;
		schimadata.fonttype  = cf->font_type;
		data = &schimadata;
		size = sizeof(schimadata);
		isstatic = FALSE;
	break;
    case TYPE_SCHIMA_SIMPLE_FONT: /* schima registration */
		schimadata.font  = (void *)cf->font_ptr.schima_font;
		schimadata.pointsize = pointsize;
		schimadata.charset   = cf->char_set;
		schimadata.fonttype  = cf->font_type;
		data = &schimadata;
		size = sizeof(schimadata);
		isstatic = FALSE;
	break;
    }

    if(data != NULL)
    {
        df = daVinciHEAP_allocate((sizeof(*df)),DAVINCI_HEAP_USER_LEGACY);
	
        if(df != NULL)
        {
            memset(df, 0, sizeof(*df));	
            /* strlen API provides the length of the string excluding NULL character , hence allocate 1 character memory extra 
                to hold NULL */
            if (name != NULL)    
                df->name = daVinciHEAP_allocate(( 2 * (strlen((char *)name)+1)),DAVINCI_HEAP_USER_LEGACY);
            if(fontFamily != NULL)
                df->fontFamily = daVinciHEAP_allocate(( 2 * (strlen((char *)fontFamily)+1)),DAVINCI_HEAP_USER_LEGACY);
        }
    }
    
     if(df != NULL && df->name != NULL)
     {
         int j;
         int k;
         for(j = 0; name[j]; j++)
         {
             df->name[j] = tolower(name[j]);
         }
         df->name[j] = 0;
         
         if(fontFamily != NULL && df->fontFamily != NULL)
         {
             for(k = 0; fontFamily[k]; k++)
             {
               df->fontFamily[k] = tolower(name[k]);
             }
             df->fontFamily[k] = 0;
         } 
         else
         {
             df->fontFamily = NULL;
         }   
         davinci_rc = daVinci3_RegisterFont(LGClientID, df->name, df->fontFamily, data, size,
                                   isstatic, &df->ffile, cf->char_set, cf->font_type, fontStyle); 
    }
    else
    {
        return ERROR;
        /* TODO: Print an ERROR MESSAGE HERE  */
    }

    DBG((CVR_MJR, MOD_LGC, "adding font '%s' type %d", name,cf->font_type));
    df->data = cf->font_ptr.generic_font;
    df->next = registered_fonts;
    df->font = NULL;
    df->pointsize = pointsize;
    df->dynamic = bDynamic; /* flag representing whether font is dynamic or not   */
    registered_fonts = df;

    return CORE_STATUS;
}

/* API to Unregister all dynamic fonts
*Search the dynamic fonts from the font set and unregister them
*field dynamic indicates whther font is dynamic or not
*/

ULONG LGUnregisterAllDynamicFonts(void)
{
    LGDavinciFont *font_lists = registered_fonts;
    DAVINCI_DECL;
    while(font_lists!= NULL)
    {
        if(font_lists->dynamic)
        {
            davinci_rc = daVinci3_UnregisterFont( LGClientID, font_lists->ffile );        
        }
        font_lists = font_lists->next;      
    }
   
    return CORE_STATUS;
}

/*API to unregister static/dynamic font
*The data for unregistering the font will be 
*provided by the Client through CORE_FONT structure.*/
ULONG LGUnregisterFont( CORE_FONT * coreFont)
{
	LGDavinciFont *currDavinciFontList = registered_fonts;
    LGDavinciFont *prevDavinciFont = NULL;
	DAVINCI_DECL;
    davinci_rc = ERR_DAVINCI_FAILED;
	DBG((CVR_API, MOD_LGC, "LGUnregisterFont"));
    
	/*Traverse to the required Font to be unregister*/
	while( currDavinciFontList != NULL)
	{
		/*If Font data is matching then unregister it.*/
		if( (coreFont->font_ptr.generic_font == currDavinciFontList->data ) )
		{
			/*Update the List if found.*/
			if(registered_fonts == currDavinciFontList)
			{
				registered_fonts = currDavinciFontList->next;
			}
			else
			{
				prevDavinciFont->next = currDavinciFontList->next;
			}

			/*Unregistering the font*/						
			davinci_rc = daVinci3_UnregisterFont( LGClientID, currDavinciFontList->ffile );

			/*Freeing up the memory*/
			if ( currDavinciFontList->name != NULL )
			{
				daVinciHEAP_free(currDavinciFontList->name);
			}
			if ( currDavinciFontList->fontFamily != NULL )
			{
				daVinciHEAP_free(currDavinciFontList->fontFamily);
			}
			daVinciHEAP_free(currDavinciFontList);
			
			break;
		}
		else
		{
			/*Iterating to the next node*/
			prevDavinciFont = currDavinciFontList;
            currDavinciFontList = currDavinciFontList->next;
		}
	}
	
	DBG((CVR_API, MOD_LGC, "LGUnregisterFont - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}


LGDavinciFont *LGFindFont(CORE_FONT *cf, int pointsize)
{
    LGDavinciFont *df = find_font_data(cf->font_ptr.generic_font, pointsize, cf->font_type);

    if(df != NULL)
    {
        if(df->font == NULL)
        {
            daVinci3_CreateFont(LGClientID, df->name, pointsize, &df->font);
        }
        else if(df->pointsize != pointsize)
        {
            daVinci3_ModifyFontStyle(LGClientID, df->font, 0, 0, pointsize);
        }
        df->pointsize = pointsize;
    }

    return df;
}

STATUS LGLinkFont(CORE_FONT *font)
{
    LGDavinciFont *df = NULL;
    int32_t rc = ERR_DAVINCI_BADPARAM;
    
    DBG((CVR_API, MOD_LGC, "LGLinkFont"));

    df = find_font_data(font->font_ptr.generic_font, 0, font->font_type);

    if(df != NULL)
    {
        rc = daVinci3_LinkFont(LGClientID, df->ffile);
    }
    else
    {
        DBG((CVR_ERR, MOD_LGC, "LGLinkFont - CoreFont[%x] is not available", font));
        rc = ERR_DAVINCI_NOFONT;
    }
    
    DBG((CVR_API, MOD_LGC, "LGLinkFont - status:0x%0X", rc));
    return rc;
}

STATUS LGUnLinkFont(CORE_FONT *font)
{
    LGDavinciFont *df = NULL;
    int32_t rc = ERR_DAVINCI_BADPARAM;
    
    DBG((CVR_API, MOD_LGC, "LGUnLinkFont"));

    df = find_font_data(font->font_ptr.generic_font, 0, font->font_type);
    if(df != NULL)
    {
        rc = daVinci3_UnLinkFont(LGClientID, df->ffile);
    }
    else
    {
        DBG((CVR_ERR, MOD_LGC, "LGUnLinkFont - CoreFont[%x] is not available", font));
        rc = ERR_DAVINCI_NOFONT;
    }
    
    DBG((CVR_API, MOD_LGC, "LGUnLinkFont - status:0x%0X", rc));
    return rc;
}


STATUS APIRegisterFont(CORE_FONT *font)
{
    DBG((CVR_API, MOD_LGC, "APIRegisterFont"));
    DBG((CVR_API, MOD_LGC, "APIRegisterFont - status:0x%0X", OK));
    return OK;
}

STATUS APIUnregisterFont(CORE_FONT *font)
{
    DBG((CVR_API, MOD_LGC, "APIUnregisterFont"));
    DBG((CVR_API, MOD_LGC, "APIUnregisterFont - status:0x%0X", OK));
    return OK;
}

STATUS APIStringFontWidth(const UBYTE *string, const FONT_FORMAT *format,
                          USHORT *width)
{
    LGDavinciFont *df = LGFindFont(format->core_font, format->point_size);
    uint16_t *string16;
    int32_t w = 0;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIStringFontWidth"));
    string16 = LGExpandText(string);

    DAVINCI_CHECK(df != NULL);
    DAVINCI_CHECK(string16 != NULL);

    DAVINCI(daVinci3_FontStringWidth(LGClientID, df->font, string16, &w));
    if(width != NULL)
    {
        *width = (USHORT) w;
    }
    else{
        SET_STATUS(ERROR);
    }

    if ( string16 != NULL )
    {
        daVinciHEAP_free(string16);
    }
    
    DBG((CVR_API, MOD_LGC, "APIStringFontWidth - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}
#endif

STATUS APIStringFontWidthTruecolour(const UBYTE *string, const FONT_FORMAT_TRUECOLOUR*format,
                          USHORT *width)
{
    LGDavinciFont *df = LGFindFont(format->core_font, format->point_size);
    uint16_t *string16;
    int32_t w = 0;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIStringFontWidthTruecolour"));
    string16 = LGExpandText(string);


    DAVINCI_CHECK(df != NULL);
    DAVINCI_CHECK(string16 != NULL);

    DAVINCI(daVinci3_FontStringWidth(LGClientID, df->font, string16, &w));

    *width = (USHORT) w;

    if ( string16 != NULL )
    {
        daVinciHEAP_free( string16 );
    }

    DBG((CVR_API, MOD_LGC, "APIStringFontWidthTruecolour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS charFontWidthTruecolour(const USHORT char16, const UBYTE prefix, const FONT_FORMAT_TRUECOLOUR* format,
                          USHORT *width, const UBYTE * c2f_lut)
{
    static LGDavinciFont *df = NULL;
    static CORE_FONT *    prev_core_font = NULL;  /*Needed to cache font */
    static UBYTE          prev_point_size = 0;    /*Needed to cache font */
    USHORT char16_in  = char16;
    int32_t w = 0;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "charFontWidthTruecolour"));
    *width = 0;
    /* Don't LGFindFont again and again for a the same string */
    if(prev_core_font != format->core_font || prev_point_size != format->point_size)
    {
        df = LGFindFont(format->core_font, format->point_size);
        prev_core_font  = format->core_font;
        prev_point_size = format->point_size;
    }

    if ( prefix != DVB_UNICODE_PRE && c2f_lut != NULL)
    {
        if(char16 < 0x100) /* Bounds check for non-unicode characters */
            char16_in = c2f_lut[char16];
        else
            return ERROR;
    }

    DAVINCI_CHECK_POINTER(df);
    DAVINCI(daVinci3_FontCharWidth(LGClientID, df->font, char16_in, &w));
    DAVINCI_IF{
        *width = (USHORT) w;
    }
    DBG((CVR_API, MOD_LGC, "charFontWidthTruecolour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS drawTextFontSingleLineTrueColour(hDavinciCanvas hcanvas, USHORT x, USHORT y, USHORT width,
                       USHORT height, const UBYTE *string,
                       const FONT_FORMAT_TRUECOLOUR *format)
{
    LGDavinciFont *df;
    uint16_t *string16;
    uint32_t fg, bg;
    int32_t tx = x;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawTextFontTrueColour"));

    DAVINCI_CHECK_POINTER(string);
    DAVINCI_CHECK_POINTER(format);
    DAVINCI_RETURN_IF_FAILED;

    df = LGFindFont(format->core_font, format->point_size);
    if (df== NULL)
    {
        davinci_rc= ERR_DAVINCI_FAILED;
        return  CORE_STATUS;
    }
    string16 = LGExpandText(string);

    fg = format->fg_colour;
    bg = format->bg_colour;


    DAVINCI_CHECK(df != NULL);
    DAVINCI_CHECK(string16 != NULL);

    if(format->justification != JUSTIFY_LEFT)
    {
        int32_t tw = 0;
        DAVINCI(daVinci3_FontStringWidth(LGClientID, df->font, string16, &tw));
        DAVINCI_IF
        {
            if(format->justification == JUSTIFY_CENTRE)
            {
                tx = x + width / 2 - tw / 2;
            }
            else if(format->justification == JUSTIFY_RIGHT)
            {
                tx = x + width - tw;
            }
        }
    }

    DAVINCI(daVinci3_SetFont(LGClientID, hcanvas, df->font));
    DAVINCI(daVinci3_SetTextColorARGB(LGClientID, hcanvas, fg));

    if(format->bg_colour == noop_index)
    {
        DAVINCI(daVinci3_SetTextMode(LGClientID, hcanvas,
                                     TEXTMODE_TRANSPARENT));
    }
    else
    {
        DAVINCI(daVinci3_SetTextBackColorARGB(LGClientID, hcanvas, bg));
        DAVINCI(daVinci3_SetTextMode(LGClientID, hcanvas, TEXTMODE_OPAQUE));
    }

    DAVINCI(daVinci3_SetClip(LGClientID, hcanvas, x, y, width, height));
    DAVINCI(daVinci3_DrawText(LGClientID, hcanvas, string16, tx, y));
    /* reset clip even if drawing failed */
    daVinci3_ResetClipArea(LGClientID, hcanvas);
    
    if ( string16 != NULL )
    {
        daVinciHEAP_free( string16 );
    }
    
    DBG((CVR_API, MOD_LGC, "APIDrawTextFontTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIDrawTextFontTrueColour(TAG area_tag, USHORT x, USHORT y, USHORT width,
                       USHORT height, const UBYTE *string,
                       const FONT_FORMAT_TRUECOLOUR *format)
{
    STATUS  status = ERROR;
    USHORT  area_width, area_height;
    LGDavinciArea *da = NULL;
    hDavinciCanvas hcanvas = NULL;
    DAVINCI_DECL;
    DAVINCI_CHECK_AREA_TAG(area_tag);

    da = (LGDavinciArea *)(LGGetAreaPointer)(area_tag);
    hcanvas = (hDavinciCanvas)LGGetCanvas(area_tag);

    if (da == NULL || hcanvas == NULL)
        return ERROR;
    DAVINCI_IF{

        /* Validate parameters */
        if ((width > 0) && (height > 0) && (string))
        {
            /* Check text will fit in area */
            area_width = da->w;
            area_height = da->h;

            if(((x + width) <= area_width)&&
               ((y + height) <= area_height))
            {
                /* Text fits in area */
                /* Not tested with unicode fonts  */
                if(format->line_spacing)
                {
                    status = drawMultiTextFontTrueColour(hcanvas, x, y, height, width, format, (USHORT)0, (USHORT)0, (USHORT)0, (USHORT)0, string);
                }
                else
                {
                    status = drawTextFontSingleLineTrueColour(hcanvas, x, y, width, height, string, format);
                }
            }
            else
            {
                status = ERROR;
            }
        }
    }
    if(status != OK)
         SET_CORE_STATUS(status);
    return(CORE_STATUS);
}


STATUS convertFontFormat(const FONT_FORMAT *format, FONT_FORMAT_TRUECOLOUR *format_tc)
{
    DAVINCI_DECL;
    if( format == NULL || format_tc == NULL)
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        format_tc->core_font    =  format->core_font;
        format_tc->point_size   = format->point_size;
        format_tc->font_style   =  format->font_style;
        format_tc->line_spacing = format->line_spacing;
        format_tc ->bg_colour   =  argb_palette[format->bg_colour];
        format_tc ->fg_colour   =  argb_palette[format->fg_colour];
        format_tc ->emphasis_bg =  argb_palette[format->emphasis_bg];
        format_tc ->emphasis_fg =  argb_palette[format->emphasis_fg];
        format_tc->scaling_factor   = format->scaling_factor;
        format_tc->justification    = format->justification;
    }

    DBG((CVR_API, MOD_LGC, "convertFontFormat - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIDrawTextFont(TAG area_tag, USHORT x, USHORT y, USHORT width,
                       USHORT height, const UBYTE *string,
                       const FONT_FORMAT *format)
{
    FONT_FORMAT_TRUECOLOUR format_tc;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawTextFont"));
    DAVINCI(convertFontFormat( format, &format_tc));
    DAVINCI( APIDrawTextFontTrueColour(area_tag, x, y, width, height, string,
                      &format_tc));

    DBG((CVR_API, MOD_LGC, "APIDrawTextFont - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}
#ifdef OLD_FONT_DEF_USED
STATUS APIDrawText(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height,
        const UBYTE string[], const TEXTFORMAT *textformat)

{
    LGDavinciArea *da = area_tag;
    CORE_FONT corefont;
    FONT_FORMAT_TRUECOLOUR format;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawText"));
    corefont.char_set= CHARSET_ANSI;  /* rjr: ALARM:   (Render will fail silently for char_set mismatch) */
    corefont.font_type= TYPE_BM_FONT;
    corefont.font_ptr.bm_font = textformat->font;

    format.bg_colour        = argb_palette[textformat->colour_bg];
    format.fg_colour        = argb_palette[textformat->colour_fg];
    format.emphasis_bg      = argb_palette[textformat->emphasis_bg];
    format.emphasis_fg      = argb_palette[textformat->emphasis_fg];
    format.font_style       = FONTSTYLE_PLAIN; /* textformat-; */
    format.justification    = textformat->justification;
    format.line_spacing     = textformat->line_spacing;
    format.point_size       = textformat->text_size;
    format.scaling_factor   = SCALE_1_1;   /* rjr: ALARM */
    format.core_font = &corefont;

    DAVINCI(APIDrawTextFontTrueColour(area_tag, x, y, width, height, string, &format));
    DBG((CVR_API, MOD_LGC, "APIDrawText - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}




/* This is a deprecated API, and is not being used by SkyLife */
STATUS APISetTextFormat(TAG tag, const TEXTFORMAT *text_format)
{
    return(ERROR);
    /* ERR_DAVINCI_DEPRECATED */
}

/* This is a deprecated API, and is not being used by SkyLife */
STATUS APIGetTextFormat(TAG tag, TEXTFORMAT **text_format)
{
    return (ERROR);
    /* ERR_DAVINCI_DEPRECATED */
}

#endif /* OLD_FONT_DEF_USED */

STATUS APIGetStringWidth(FONT_FORMAT_TRUECOLOUR *fontFormat, uint8_t* string , uint16_t *width)
{
    int32_t rc = ERROR;
    LGDavinciFont *df = NULL;
    
    if((fontFormat == NULL) || (string == NULL) || (width == NULL))
    {
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
	{
	    *width = 0;
    
	    if(fontFormat->core_font != NULL)
	    {
	        df = LGFindFont(fontFormat->core_font, fontFormat->point_size);
	        if (df != NULL)
	        {
	            LONG result = 0;
                    FontFormatProperties currentfontFormatProperties = {0} , applyfontFormatProperties = {0};

                    daVinci3_GetFontFormatProperties( LGClientID, df->font, &currentfontFormatProperties );

                    if((fontFormat->edgeEffect.type == BORDER) && (fontFormat->font_style == FONT_STYLE_BORDERED))
                    {
                        daVinci3_ModifyFontStyle(LGClientID, df->font, fontFormat->font_style,
                                    FONTSTYLE_BOLD | FONTSTYLE_ITALIC | FONTSTYLE_UNDERLINE | FONTSTYLE_STRIKE | FONTSTYLE_BORDERED,
                                    fontFormat->point_size);

                        applyfontFormatProperties.style = (LONG)fontFormat->font_style;
                        applyfontFormatProperties.pointSize = fontFormat->point_size;
                        applyfontFormatProperties.edgeEffect = fontFormat->edgeEffect;
                        daVinci3_ApplyFontStyle(LGClientID, df->font, &applyfontFormatProperties);
                    }

	            rc = APIDavinci_FontStringWidth( df->font, string, &result);
	            if(rc == ERR_DAVINCI_OK)
	            {
	                *width = result;
	            }                    

                    if((fontFormat->edgeEffect.type == BORDER) && (fontFormat->font_style == FONT_STYLE_BORDERED))
                    {
                        daVinci3_ApplyFontStyle(LGClientID, df->font, &currentfontFormatProperties);
                    }
	        }
	    }
	}
   return rc;
}   

STATUS  APIGetFontHeight(CORE_FONT *cf, uint8_t point_size, uint16_t *height)
{
    DAVINCI_DECL;
    LGDavinciFont *df;
    DaVinciFontMetrics metrics = {0};
    df = LGFindFont(cf, point_size);
    if (df== NULL)
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }
    DAVINCI(daVinci3_FillFontMetrics( LGClientID,  df->font, &metrics));
    if(davinci_rc == ERR_DAVINCI_OK)
    {
        *height = metrics.ascent + metrics.descent;
    }
    return CORE_STATUS;
}


