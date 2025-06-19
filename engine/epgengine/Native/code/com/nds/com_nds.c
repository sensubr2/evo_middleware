/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  com_nds.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Util functions for use by com.nds.* native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   amitavam  $$Date:   Apr 17 2006 17:40:58  $
*
******************************************************************************/

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#include "nat.h"
#endif
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "apirtc.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "natdata.h"
#include "com_nds.h"

#include "nds_comm.h"
#include "api_cmm.h"

#include "memcfg.h"
#include "natutil.h"
#include "appbase.h"
#include "applog.h"

/*Required for adding client function*/
#include "apicagen.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "apimodem.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidbm.h"
#include "api_upnp.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "transportstream.h"
#include "networksearch.h"
#include "apidld.h"
#include "parental.h"
#include "remotebook.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "system.h"
#include "housekeeping.h"
#include "dlna.h"
#include "epgads.h"
#include "gimtypes.h"
#include "dvbsim.h"
#include "onsim.h"
#include "streamstate.h"
#include "clientdef.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_UTILITY_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/***
TODO - Remove the below defines. When It will be available through apitype.h & apigui.h in API 4.0
ULive00690870 - DVB Latin-4 support.
***/
/*
#ifndef DVB_8859_EXT_LATIN4_PRE
    #define DVB_8859_EXT_LATIN4_PRE      0x04    //ISO 8859-4
#endif
#ifndef CHARSET_LATIN4
    #define CHARSET_LATIN4 (NDS_DVB_EXTENDED_CHARSET_BASE + DVB_8859_EXT_LATIN4_PRE)
#endif
*/

#define MJD_01_01_1970  (0x9E8B)
#define CHAR_INVALID_REPLACEMENT (0xFFFD) /* a diamond with a question mark in it */


static i16 convertJavaArabicToDVB(u16 len, jchar *javaArabicString, u8 *dvbString);
static i16 convertJavaHebrewToDVB(u16 len, jchar *javaHebrewString, u8 *dvbString);
static i16 convertJavaCyrillicToDVB(u16 len, jchar *javaCyrillicString, u8 *dvbString);
static i16 convertJavaGreekToDVB(u16 len, jchar *javaGreekString, u8 *dvbString);
static i16 convertJavaLatin5ToDVB(u16 len, jchar *javaLatin5String, u8 *dvbString);
static i16 convertJavaLatin1ToDVB(u16 len, jchar *javaLatin1String, u8 *dvbString);
static i16 convertJavaLatin7ToDVB(u16 len, jchar *javaLatin7String, u8 *dvbString);
static i16 convertJavaLatin9ToDVB(u16 len, jchar *javaLatin9String, u8 *dvbString);
static i16 convertJavaUnicodeToDVBUnicode(u16 len, jchar *javaUnicodeString, u8 *dvbString);
static i16 convertJavaThaiToDVB(u16 len, jchar *javaThaiString, u8 *dvbString);
static i16 convertJava8859ToDVB(u16 len, jchar *javaThaiString, u8 *dvbString, u8 subset);
/*static i16 convertJavaLatin4ToDVB(u16 len, jchar *javaLatin4String, u8 *dvbString);*/
static jstring createJavaStringConstantFromANSI(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromHebrew(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromArabic(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromCyrillic(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromGreek(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromLatin2(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromLatin5(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromLatin7(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromLatin9(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromLatin4(NatEnv *gp, u16 len, u8 *data);
static jstring createJavaStringConstantFromUnicode(NatEnv *gp, u16 len, u8 *data);
static i16 convertJavaCyrillicToCoreDoubleByteCyrillic(u16 len, jchar *javaString, u16 *coreCyrillicString);
static i16 convertJavaHebrewToCoreDoubleByteHebrew(u16 len, jchar *javaString, u16 *coreHebrewString);
static jstring createJavaStringConstantFromThai(NatEnv *gp, u16 len, u8 *data);

#ifdef FEATURE_CHARSET_GB2312
static jstring createJavaStringConstantFromGB2312(NatEnv *gp, u8 *data);
#endif /*FEATURE_CHARSET_GB2312*/

#ifdef FEATURE_CHARSET_ISO6937_24
/* ULive01470280 Control characters support for Aster project.*/
/* Function to convert incoming Unicode to ISO6937 DVB string */
static i16 convertJavaStringToISO6937DVB(u16 *javaString, u8 *dvbString);
static u16 convertUniToISO6937DVB(u16 *javaString);
/* Function to convert incoming ISO6937 DVB string to Unicode */
static void createJavaStringConstantFromISO6937DVB(u8 *dvb_char, u16 *javaString);
static u16 convertDiacriticISO6937CharToJavaString(u8 *first_char, u8 *sec_char);
#endif

/* Unicode character handling */
#define UNICODE_CHARACTER( unichar )        (u8)(unichar&0x0FF)
#define UNICODE_CODEPAGE( unichar )         (u8)((unichar>>8)&0x0FF)
#define MAKE_UNICODE( page, character )     (u16)( (((u8)page)<<8) | ((u8)character) )

#define UNICODE_JUNK_CHARACTER  0x3F00  /*To display '?' character instead of junk characters . Change the both macro value if other character is required */
#define ANSI_JUNK_CHARACTER     0x3F

/* A macro to determine if the given character is a DVB string prefix */
/* valid DVB prefixes are 0x01 - 0x1F, 0x9F is a NDS prefix to identify a */
/* hebrew string that has been reversed.                                  */
#define DVB_PREFIX(A) (UBYTE)( (((UBYTE)A>(UBYTE)0x1F) && ((UBYTE)A != (UBYTE)0x9F)) ?(UBYTE)0:(UBYTE)A)

#define DVB_LUT_ARRAY_SIZE(array) (sizeof(array))/sizeof(array[0])

/* Macro which defines 8859-1 subset of ISO/IEC 8859 */
#define SUBSET_8859_1 0x01

/* Common codes which appear in Latin2, Latin5 & Latin 7 */
#ifdef FEATURE_BALTIC_SCANDINAVIAN_LANG_SUPPORT 
static const u16 dvb_common_lut[] = {
0x0141, 0x015A, 0x015E, 0x0179, 0x017B,
0x0105, 0x0142, 0x015B, 0x0161, 0x015F,
0x017A, 0x017E, 0x017C, 0x0106, 0x0143,
0x0107, 0x010D, 0x0119, 0x0144
};
#else
static const u16 dvb_common_lut[] = {
0x0104, 0x0141, 0x015A, 0x0160, 0x015E, 0x0179, 0x017D, 0x017B,
0x0105, 0x0142, 0x015B, 0x0161, 0x015F, 0x017A, 0x017E, 0x017C,
0x0106, 0x010C, 0x0118, 0x0143, 0x0107, 0x010D, 0x0119, 0x0144
};
#endif

/* Codes in Latin 9(8859-15) for overlapped positions in Latin 1(8859-1) and Latin 9(8859-15) */
static const u16 dvb9_lut[] = {
0x0152, 0x0153, 0x0160, 0x0161, 0x0178, 0x017D, 0x017E
};

/*  Codes in Latin 1(8859-1) for overlapped positions in Latin 1(8859-1) and Latin 9(8859-15) */
static const u16 dvb1_lut[] = {
0xA4, 0xA6, 0xA8, 0xB4, 0xB8, 0xBC, 0xBD, 0xBE
};

/* CQ#186102 - DVB Latin-7 support. */
static const u16 dvb7_lut[] = {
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
    0x00A0 ,0x201D ,0x00A2 ,0x00A3 ,0x00A4 ,0x201E ,0x00A6 ,0x00A7 ,
    0x00D8 ,0x00A9 ,0x0156 ,0x00AB ,0x00AC ,0x007F ,0x00AE ,0x00C6 , /* SHY -> no char mapped to 7F */
    0x00B0 ,0x00B1 ,0x00B2 ,0x00B3 ,0x201C ,0x00B5 ,0x00B6 ,0x00B7 ,
    0x00F8 ,0x00B9 ,0x0157 ,0x00BB ,0x00BC ,0x00BD ,0x00BE ,0x00E6 ,
    0x0104 ,0x012E ,0x0100 ,0x0106 ,0x00C4 ,0x00C5 ,0x0118 ,0x0112 ,
    0x010C ,0x00C9 ,0x0179 ,0x0116 ,0x0122 ,0x0136 ,0x012A ,0x013B ,
    0x0160 ,0x0143 ,0x0145 ,0x00D3 ,0x014C ,0x00D5 ,0x00D6 ,0x00D7 ,
    0x0172 ,0x0141 ,0x015A ,0x016A ,0x00DC ,0x017B ,0x017D ,0x00DF ,
    0x0105 ,0x012F ,0x0101 ,0x0107 ,0x00E4 ,0x00E5 ,0x0119 ,0x0113 ,
    0x010D ,0x00E9 ,0x017A ,0x0117 ,0x0123 ,0x0137 ,0x012B ,0x013C ,
    0x0161 ,0x0144 ,0x0146 ,0x00F3 ,0x014D ,0x00F5 ,0x00F6 ,0x00F7 ,
    0x0173 ,0x0142 ,0x015B ,0x016B ,0x00FC ,0x017C ,0x017E ,0x2019 };

static const u16 dvb2_lut[] = {
    0x0000,0x0001,0x0002,0x0003,0x0004,0x0005,0x0006,0x0007,
        0x0008,0x0009,0x000A,0x000B,0x000C,0x000D,0x000E,0x000F,
        0x0010,0x0011,0x0012,0x0013,0x0014,0x0015,0x0016,0x0017,
        0x0018,0x0019,0x001A,0x001B,0x001C,0x001D,0x001E,0x001F,
        0x0020,0x0021,0x0022,0x0023,0x0024,0x0025,0x0026,0x0027,
        0x0028,0x0029,0x002A,0x002B,0x002C,0x002D,0x002E,0x002F,
        0x0030,0x0031,0x0032,0x0033,0x0034,0x0035,0x0036,0x0037,
        0x0038,0x0039,0x003A,0x003B,0x003C,0x003D,0x003E,0x003F,
        0x0040,0x0041,0x0042,0x0043,0x0044,0x0045,0x0046,0x0047,
        0x0048,0x0049,0x004A,0x004B,0x004C,0x004D,0x004E,0x004F,
        0x0050,0x0051,0x0052,0x0053,0x0054,0x0055,0x0056,0x0057,
        0x0058,0x0059,0x005A,0x005B,0x005C,0x005D,0x005E,0x005F,
        0x0060,0x0061,0x0062,0x0063,0x0064,0x0065,0x0066,0x0067,
        0x0068,0x0069,0x006A,0x006B,0x006C,0x006D,0x006E,0x006F,
        0x0070,0x0071,0x0072,0x0073,0x0074,0x0075,0x0076,0x0077,
        0x0078,0x0079,0x007A,0x007B,0x007C,0x007D,0x007E,0x007F,
        0x0080,0x0081,0x0082,0x0083,0x0084,0x0085,0x0086,0x0087,
        0x0088,0x0089,0x008A,0x008B,0x008C,0x008D,0x008E,0x008F,
        0x0090,0x0091,0x0092,0x0093,0x0094,0x0095,0x0096,0x0097,
        0x0098,0x0099,0x009A,0x009B,0x009C,0x009D,0x009E,0x009F,
        0x00A0,0x0104,0x02D8,0x0141,0x00A4,0x013D,0x015A,0x00A7,
        0x00A8,0x0160,0x015E,0x0164,0x0179,0x00AD,0x017D,0x017B,
        0x00B0,0x0105,0x02DB,0x0142,0x00B4,0x013E,0x015B,0x02C7,
        0x00B8,0x0161,0x015F,0x0165,0x017A,0x02DD,0x017E,0x017C,
        0x0154,0x00C1,0x00C2,0x0102,0x00C4,0x0139,0x0106,0x00C7,
        0x010C,0x00C9,0x0118,0x00CB,0x011A,0x00CD,0x00CE,0x010E,
        0x0110,0x0143,0x0147,0x00D3,0x00D4,0x0150,0x00D6,0x00D7,
        0x0158,0x016E,0x00DA,0x0170,0x00DC,0x00DD,0x0162,0x00DF,
        0x0155,0x00E1,0x00E2,0x0103,0x00E4,0x013A,0x0107,0x00E7,
        0x010D,0x00E9,0x0119,0x00EB,0x011B,0x00ED,0x00EE,0x010F,
        0x0111,0x0144,0x0148,0x00F3,0x00F4,0x0151,0x00F6,0x00F7,
        0x0159,0x016F,0x00FA,0x0171,0x00FC,0x00FD,0x0163,0x02D9};


/*
ULive00690870 - DVB Latin-4 support.
See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-4.TXT for mapping of ISO - UNICODE
*/
static const u16 dvb4_lut[] = {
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
    0x00A0, 0x0104, 0x0138, 0x0156, 0x00A4, 0x0128, 0x013B, 0x00A7,
    0x00A8, 0x0160, 0x0112, 0x0122, 0x0166, 0x00AD, 0x017D, 0x00AF,
    0x00B0, 0x0105, 0x02DB, 0x0157, 0x00B4, 0x0129, 0x013C, 0x02C7,
    0x00B8, 0x0161, 0x0113, 0x0123, 0x0167, 0x014A, 0x017E, 0x014B,
    0x0100, 0x00C1, 0x00C2, 0x00C3, 0x00C4, 0x00C5, 0x00C6, 0x012E,
    0x010C, 0x00C9, 0x0118, 0x00CB, 0x0116, 0x00CD, 0x00CE, 0x012A,
    0x0110, 0x0145, 0x014C, 0x0136, 0x00D4, 0x00D5, 0x00D6, 0x00D7,
    0x00D8, 0x0172, 0x00DA, 0x00DB, 0x00DC, 0x0168, 0x016A, 0x00DF,
    0x0101, 0x00E1, 0x00E2, 0x00E3, 0x00E4, 0x00E5, 0x00E6, 0x012F,
    0x010D, 0x00E9, 0x0119, 0x00EB, 0x0117, 0x00ED, 0x00EE, 0x012B,
    0x0111, 0x0146, 0x014D, 0x0137, 0x00F4, 0x00F5, 0x00F6, 0x00F7,
    0x00F8, 0x0173, 0x00FA, 0x00FB, 0x00FC, 0x0169, 0x016B, 0x02D9};
    
#ifdef FEATURE_CHARSET_ISO6937_24
    /* ULive01470280 Control characters support for Aster project.*/
    u16 dvb_ISO6937table[256] =
    {
        0xA0, 0xA1, 0xA2, 0xA3,                                 // ISO 0xA0-0xA3
        0x3F,                                                           // This character is present in ISO 6937 table. So replacing it with '?'
        0xA5,                                                           // ISO 0xA5
        0x3F,                                                           // This character is present in ISO 6937 table. So replacing it with '?'
        0xA7,                                                                       // ISO 0xA0-0xA7
        0xA4, 0x2018, 0x201C, 0xAB, 0x2190, 0x2191, 0x2192, 0x2193, // ISO 0xA8-0xAF
        0xB0, 0xB1, 0xB2, 0xB3, 0xD7, 0xB5, 0xB6, 0xB7,                     // ISO 0xB0-0xB7
        0xF7, 0x2019,0x201D,0xBB, 0xBC, 0xBD, 0xBE, 0xBF,               // ISO 0xB8-0xBF
        0x3F, 0x300, 0x301, 0x302, 0x303, 0x304, 0x306, 0x307, 0x308,   // accents C0-C8
        0x3F,                                                                         // This character is present in ISO 6937 table. So replacing it with '?'
        0x30A, 0x327,                                                           // accents CA-CB
        0x3F,                                                                       //This character is present in ISO 6937 table. So replacing it with '?'
        0x30B, 0x328, 0x30C,                                                // accents CD-CF
        0x2015, 0xB9, 0xAE, 0xA9, 0x2122, 0x266A, 0xAC, 0xA6,   // ISO 0xD0-0xD7
        0x3F, 0x3F, 0x3F, 0x3F,                                            // This character is present in ISO 6937 table. So replacing it with '?'
        0x215B, 0x215C, 0x215D, 0x215E,                             // ISO 0xDC-0xDF
        0x2126, 0xC6, 0x110, 0xAA, 0x126,                           // ISO 0xE0-0xE4
        0x3F, // This character is present in ISO 6937 table. So replacing it with '?'
        0x132, 0x013F,                                                        // ISO 0xE6-0xE7
        0x141, 0xD8, 0x152, 0xBA, 0xDE,  0x166, 0x014A, 0x149,  // ISO 0xE8-0xEF
        0x138, 0xE6, 0x111, 0xF0, 0x127, 0x131, 0x133,  0x140,  // ISO 0xF0-0xF7
        0x142, 0xF8, 0x153, 0xDF, 0xFE,  0x167, 0x014B, 0xAD,   // ISO 0xF8-0xFF
    };
    
#endif

UBYTE tempStringBuffer[ MAX_STRING_BUFFER_SIZE + PREFIX_AND_TER_LEN ];

int         CollapseJavaStringToANSI( NatEnv *env, jstring javaString )
{
    int     rc      =   -1;
    int     len     = 0;
    jchar   *chars  = NULL;

    EPGE_ENTRY_DBG(("CollapseJavaStringToANSI"));

    memset(tempStringBuffer, 0, sizeof(tempStringBuffer));
    if (javaString != 0 )
    {
        len     = NAT_GET_STRING_LEN(env, javaString);
        chars  = NAT_GET_STRING_CHARS(env, javaString);

        if ( len <= MAX_STRING_BUFFER_SIZE )
        {
            rc = 0;
            if (chars != NULL)
            {
                while ( rc!=len )
                {
                    tempStringBuffer[rc] = (UBYTE) UNICODE_CHARACTER(chars[ rc ]);
                    rc++;
                }
				NAT_RELEASE_STRING_CHARS(env, javaString, chars);
            }
            tempStringBuffer[rc] = '\0';
        }
    }
    EPGE_EXIT_DBG(("CollapseJavaStringToANSIs"));
    return rc;
}


static BOOLEAN SearchinLut(const u16 UniCode, const u16 *dvb_lut, u16 size)
{
    int		i		 = 0;
	BOOLEAN retValue = FALSE;

    for(i = 0 ;i < size; i++)
    {
        if( dvb_lut[i] == UniCode )
            retValue = TRUE;
    }

	return retValue;
}

#ifdef FEATURE_CHARSET_ISO6937_24
 /* ULive01470280 Control characters support for Aster project.*/
 static u16 convertUniToISO6937DVB(u16 *javaString)
 {
     u16 dvb_char = 0;
#ifdef _DEBUG
     EPGE_DBG(("javaString val for ISO 6937%X\n", *javaString));
#endif
     switch (*javaString) {
         case 0x00A0:
             dvb_char = 0xA0; // 10/00 NO-BREAK SPACE
             break;
         case 0x00A1:
             dvb_char = 0xA1; // 10/01 INVERTED EXCLAMATION MARK
             break;
         case 0x00A2:
             dvb_char = 0xA2; // 10/02 CENT SIGN
             break;
         case 0x00A3:
             dvb_char = 0xA3; // 10/03 POUND SIGN
             break;
         case 0x00A4:
             dvb_char = 0xA8; // 10/08 CURRENCY SIGN
             break;
         case 0x00A5:
             dvb_char = 0xA5; // 10/05 YEN SIGN
             break;
         case 0x00A6:
             dvb_char = 0xD7; // 13/07 BROKEN BAR
             break;
         case 0x00A7:
             dvb_char = 0xA7; // 10/07 SECTION SIGN
             break;
         case 0x00A8:
             dvb_char = 0xC820; // DIAERESIS
             break;
         case 0x00A9:
             dvb_char = 0xD3; // 13/03 COPYRIGHT SIGN
             break;
         case 0x00AA:
             dvb_char = 0xE3; // 14/03 FEMININE ORDINAL INDICATOR
             break;
         case 0x00AB:
             dvb_char = 0xAB; // 10/11 LEFT-POINTING DOUBLE ANGLE QUOTATION MARK
             break;
         case 0x00AC:
             dvb_char = 0xD6; // 13/06 NOT SIGN
             break;
         case 0x00AD:
             dvb_char = 0xFF; // 15/15 SOFT HYPHEN
             break;
         case 0x00AE:
             dvb_char = 0xD4; // 13/04 TRADE MARK SIGN
             break;
         case 0x00B0:
             dvb_char = 0xB0; // 11/00 DEGREE SIGN
             break;
         case 0x00B1:
             dvb_char = 0xB1; // 11/01 PLUS-MINUS SIGN
             break;
         case 0x00B2:
             dvb_char = 0xB2; // 11/02 SUPERSCRIPT TWO
             break;
         case 0x00B3:
             dvb_char = 0xB3; // 11/03 SUPERSCRIPT THREE
             break;
         case 0x00B4:
             dvb_char = 0xC220; // ACUTE ACCENT
             break;
         case 0x00B5:
             dvb_char = 0xB5; // 11/05 MICRO SIGN
             break;
         case 0x00B6:
             dvb_char = 0xB6; // 11/06 PILCROW SIGN
             break;
         case 0x00B7:
             dvb_char = 0xB7; // 11/07 MIDDLE DOT
             break;
         case 0x00B8:
             dvb_char = 0xCB20; // CEDILLA
             break;
         case 0x00B9:
             dvb_char = 0xD1; // 13/01 SUPERSCRIPT ONE
             break;
         case 0x00BA:
             dvb_char = 0xEB; // 14/11 MASCULINE ORDINAL INDICATOR
             break;
         case 0x00BB:
             dvb_char = 0xBB; // 11/11 RIGHT-POINTING DOUBLE ANGLE QUOTATION MARK
             break;
         case 0x00BC:
             dvb_char = 0xBC; // 11/12 VULGAR FRACTION ONE QUARTER
             break;
         case 0x00BD:
             dvb_char = 0xBD; // 11/13 VULGAR FRACTION ONE HALF
             break;
         case 0x00BE:
             dvb_char = 0xBE; // 11/14 VULGAR FRACTION THREE QUARTERS
             break;
         case 0x00BF:
             dvb_char = 0xBF; // 11/15 INVERTED QUESTION MARK
             break;
         case 0x00C0:
             dvb_char = 0xC141; // LATIN CAPITAL LETTER A WITH GRAVE
             break;
         case 0x00C1:
             dvb_char = 0xC241; // LATIN CAPITAL LETTER A WITH ACUTE
             break;
         case 0x00C2:
             dvb_char = 0xC341; // LATIN CAPITAL LETTER A WITH CIRCUMFLEX
             break;
         case 0x00C3:
             dvb_char = 0xC441; // LATIN CAPITAL LETTER A WITH TILDE
             break;
         case 0x00C4:
             dvb_char = 0xC841; // LATIN CAPITAL LETTER A WITH DIAERESIS
             break;
         case 0x00C5:
             dvb_char = 0xCA41; // LATIN CAPITAL LETTER A WITH RING ABOVE
             break;
         case 0x00C6:
             dvb_char = 0xE1; // 14/01 LATIN CAPITAL LETTER AE
             break;
         case 0x00C7:
             dvb_char = 0xCB43; // LATIN CAPITAL LETTER C WITH CEDILLA
             break;
         case 0x00C8:
             dvb_char = 0xC145; // LATIN CAPITAL LETTER E WITH GRAVE
             break;
         case 0x00C9:
             dvb_char = 0xC245; // LATIN CAPITAL LETTER E WITH ACUTE
             break;
         case 0x00CA:
             dvb_char = 0xC345; // LATIN CAPITAL LETTER E WITH CIRCUMFLEX
             break;
         case 0x00CB:
             dvb_char = 0xC845; // LATIN CAPITAL LETTER E WITH DIAERESIS
             break;
         case 0x00CC:
             dvb_char = 0xC149; // LATIN CAPITAL LETTER I WITH GRAVE
             break;
         case 0x00CD:
             dvb_char = 0xC249; // LATIN CAPITAL LETTER I WITH ACUTE
             break;
         case 0x00CE:
             dvb_char = 0xC349; // LATIN CAPITAL LETTER I WITH CIRCUMFLEX
             break;
         case 0x00CF:
             dvb_char = 0xC849; // LATIN CAPITAL LETTER I WITH DIAERESIS
             break;
         case 0x00D1:
             dvb_char = 0xC44E; // LATIN CAPITAL LETTER N WITH TILDE
             break;
         case 0x00D2:
             dvb_char = 0xC14F; // LATIN CAPITAL LETTER O WITH GRAVE
             break;
         case 0x00D3:
             dvb_char = 0xC24F; // LATIN CAPITAL LETTER O WITH ACUTE
             break;
         case 0x00D4:
             dvb_char = 0xC34F; // LATIN CAPITAL LETTER O WITH CIRCUMFLEX
             break;
         case 0x00D5:
             dvb_char = 0xC44F; // LATIN CAPITAL LETTER O WITH TILDE
             break;
         case 0x00D6:
             dvb_char = 0xC84F; // LATIN CAPITAL LETTER O WITH DIAERESIS
             break;
         case 0x00D7:
             dvb_char = 0xB4; // 11/04 MULTIPLICATION SIGN
             break;
         case 0x00D8:
             dvb_char = 0xE9; // 14/09 LATIN CAPITAL LETTER O WITH STROKE
             break;
         case 0x00D9:
             dvb_char = 0xC155; // LATIN CAPITAL LETTER U WITH GRAVE
             break;
         case 0x00DA:
             dvb_char = 0xC255; // LATIN CAPITAL LETTER U WITH ACUTE
             break;
         case 0x00DB:
             dvb_char = 0xC355; // LATIN CAPITAL LETTER U WITH CIRCUMFLEX
             break;
         case 0x00DC:
             dvb_char = 0xC855; // LATIN CAPITAL LETTER U WITH DIAERESIS
             break;
         case 0x00DD:
             dvb_char = 0xC259; // LATIN CAPITAL LETTER Y WITH ACUTE
             break;
         case 0x00DE:
             dvb_char = 0xEC; // 14/12 LATIN CAPITAL LETTER THORN
             break;
         case 0x00DF:
             dvb_char = 0xFB; // 15/11 LATIN SMALL LETTER SHARP S
             break;
         case 0x00E0:
             dvb_char = 0xC161; // LATIN SMALL LETTER A WITH GRAVE
             break;
         case 0x00E1:
             dvb_char = 0xC261; // LATIN SMALL LETTER A WITH ACUTE
             break;
         case 0x00E2:
             dvb_char = 0xC361; // LATIN SMALL LETTER A WITH CIRCUMFLEX
             break;
         case 0x00E3:
             dvb_char = 0xC461; // LATIN SMALL LETTER A WITH TILDE
             break;
         case 0x00E4:
             dvb_char = 0xC861; // LATIN SMALL LETTER A WITH DIAERESIS
             break;
         case 0x00E5:
             dvb_char = 0xCA61; // LATIN SMALL LETTER A WITH RING ABOVE
             break;
         case 0x00E6:
             dvb_char = 0xF1; // 15/01 LATIN SMALL LETTER AE
             break;
         case 0x00E7:
             dvb_char = 0xCB63; // LATIN SMALL LETTER C WITH CEDILLA
             break;
         case 0x00E8:
             dvb_char = 0xC165; // LATIN SMALL LETTER E WITH GRAVE
             break;
         case 0x00E9:
             dvb_char = 0xC265; // LATIN SMALL LETTER E WITH ACUTE
             break;
         case 0x00EA:
             dvb_char = 0xC365; // LATIN SMALL LETTER E WITH CIRCUMFLEX
             break;
         case 0x00EB:
             dvb_char = 0xC865; // LATIN SMALL LETTER E WITH DIAERESIS
             break;
         case 0x00EC:
             dvb_char = 0xC169; // LATIN SMALL LETTER I WITH GRAVE
             break;
         case 0x00ED:
             dvb_char = 0xC269; // LATIN SMALL LETTER I WITH ACUTE
             break;
         case 0x00EE:
             dvb_char = 0xC369; // LATIN SMALL LETTER I WITH CIRCUMFLEX
             break;
         case 0x00EF:
             dvb_char = 0xC869; // LATIN SMALL LETTER I WITH DIAERESIS
             break;
         case 0x00F0:
             dvb_char = 0xF3; // 15/03 LATIN SMALL LETTER ETH
             break;
         case 0x00F1:
             dvb_char = 0xC46E; // LATIN SMALL LETTER N WITH TILDE
             break;
         case 0x00F2:
             dvb_char = 0xC16F; // LATIN SMALL LETTER O WITH GRAVE
             break;
         case 0x00F3:
             dvb_char = 0xC26F; // LATIN SMALL LETTER O WITH ACUTE
             break;
         case 0x00F4:
             dvb_char = 0xC36F; // LATIN SMALL LETTER O WITH CIRCUMFLEX
             break;
         case 0x00F5:
             dvb_char = 0xC46F; // LATIN SMALL LETTER O WITH TILDE
             break;
         case 0x00F6:
             dvb_char = 0xC86F; // LATIN SMALL LETTER O WITH DIAERESIS
             break;
         case 0x00F7:
             dvb_char = 0xB8; // 11/08 DIVISION SIGN
             break;
         case 0x00F8:
             dvb_char = 0xF9; // 15/09 LATIN SMALL LETTER O WITH STROKE
             break;
         case 0x00F9:
             dvb_char = 0xC175; // LATIN SMALL LETTER U WITH GRAVE
             break;
         case 0x00FA:
             dvb_char = 0xC275; // LATIN SMALL LETTER U WITH ACUTE
             break;
         case 0x00FB:
             dvb_char = 0xC375; // LATIN SMALL LETTER U WITH CIRCUMFLEX
             break;
         case 0x00FC:
             dvb_char = 0xC875; // LATIN SMALL LETTER U WITH DIAERESIS
             break;
         case 0x00FD:
             dvb_char = 0xC279; // LATIN SMALL LETTER Y WITH ACUTE
             break;
         case 0x00FE:
             dvb_char = 0xFC; // 15/12 LATIN SMALL LETTER THORN
             break;
         case 0x00FF:
             dvb_char = 0xC879; // LATIN SMALL LETTER Y WITH DIAERESIS
             break;
         case 0x0100:
             dvb_char = 0xC541; // LATIN CAPITAL LETTER A WITH MACRON
             break;
         case 0x0101:
             dvb_char = 0xC561; // LATIN SMALL LETTER A WITH MACRON
             break;
         case 0x0102:
             dvb_char = 0xC641; // LATIN CAPITAL LETTER A WITH BREVE
             break;
         case 0x0103:
             dvb_char = 0xC661; // LATIN SMALL LETTER A WITH BREVE
             break;
         case 0x0104:
             dvb_char = 0xCE41; // LATIN CAPITAL LETTER A WITH OGONEK
             break;
         case 0x0105:
             dvb_char = 0xCE61; // LATIN SMALL LETTER A WITH OGONEK
             break;
         case 0x0106:
             dvb_char = 0xC243; // LATIN CAPITAL LETTER C WITH ACUTE
             break;
         case 0x0107:
             dvb_char = 0xC263; // LATIN SMALL LETTER C WITH ACUTE
             break;
         case 0x0108:
             dvb_char = 0xC343; // LATIN CAPITAL LETTER C WITH CIRCUMFLEX
             break;
         case 0x0109:
             dvb_char = 0xC363; // LATIN SMALL LETTER C WITH CIRCUMFLEX
             break;
         case 0x010A:
             dvb_char = 0xC743; // LATIN CAPITAL LETTER C WITH DOT ABOVE
             break;
         case 0x010B:
             dvb_char = 0xC763; // LATIN SMALL LETTER C WITH DOT ABOVE
             break;
         case 0x010C:
             dvb_char = 0xCF43; // LATIN CAPITAL LETTER C WITH CARON
             break;
         case 0x010D:
             dvb_char = 0xCF63; // LATIN SMALL LETTER C WITH CARON
             break;
         case 0x010E:
             dvb_char = 0xCF44; // LATIN CAPITAL LETTER D WITH CARON
             break;
         case 0x010F:
             dvb_char = 0xCF64; // LATIN SMALL LETTER D WITH CARON
             break;
         case 0x0110:
             dvb_char = 0xE2; // 14/02 LATIN CAPITAL LETTER D WITH STROKE
             break;
         case 0x0111:
             dvb_char = 0xF2; // 15/02 LATIN SMALL LETTER D WITH STROKE
             break;
         case 0x0112:
             dvb_char = 0xC545; // LATIN CAPITAL LETTER E WITH MACRON
             break;
         case 0x0113:
             dvb_char = 0xC565; // LATIN SMALL LETTER E WITH MACRON
             break;
         case 0x0116:
             dvb_char = 0xC745; // LATIN CAPITAL LETTER E WITH DOT ABOVE
             break;
         case 0x0117:
             dvb_char = 0xC765; // LATIN SMALL LETTER E WITH DOT ABOVE
             break;
         case 0x0118:
             dvb_char = 0xCE45; // LATIN CAPITAL LETTER E WITH OGONEK
             break;
         case 0x0119:
             dvb_char = 0xCE65; // LATIN SMALL LETTER E WITH OGONEK
             break;
         case 0x011A:
             dvb_char = 0xCF45; // LATIN CAPITAL LETTER E WITH CARON
             break;
         case 0x011B:
             dvb_char = 0xCF65; // LATIN SMALL LETTER E WITH CARON
             break;
         case 0x011C:
             dvb_char = 0xC347; // LATIN CAPITAL LETTER G WITH CIRCUMFLEX
             break;
         case 0x011D:
             dvb_char = 0xC367; // LATIN SMALL LETTER G WITH CIRCUMFLEX
             break;
         case 0x011E:
             dvb_char = 0xC647; // LATIN CAPITAL LETTER G WITH BREVE
             break;
         case 0x011F:
             dvb_char = 0xC667; // LATIN SMALL LETTER G WITH BREVE
             break;
         case 0x0120:
             dvb_char = 0xC747; // LATIN CAPITAL LETTER G WITH DOT ABOVE
             break;
         case 0x0121:
             dvb_char = 0xC767; // LATIN SMALL LETTER G WITH DOT ABOVE
             break;
         case 0x0122:
             dvb_char = 0xCB47; // LATIN CAPITAL LETTER G WITH CEDILLA
             break;
         case 0x0124:
             dvb_char = 0xC348; // LATIN CAPITAL LETTER H WITH CIRCUMFLEX
             break;
         case 0x0125:
             dvb_char = 0xC368; // LATIN SMALL LETTER H WITH CIRCUMFLEX
             break;
         case 0x0126:
             dvb_char = 0xE4; // 14/04 LATIN CAPITAL LETTER H WITH STROKE
             break;
         case 0x0127:
             dvb_char = 0xF4; // 15/04 LATIN SMALL LETTER H WITH STROKE
             break;
         case 0x0128:
             dvb_char = 0xC449; // LATIN CAPITAL LETTER I WITH TILDE
             break;
         case 0x0129:
             dvb_char = 0xC469; // LATIN SMALL LETTER I WITH TILDE
             break;
         case 0x012A:
             dvb_char = 0xC549; // LATIN CAPITAL LETTER I WITH MACRON
             break;
         case 0x012B:
             dvb_char = 0xC569; // LATIN SMALL LETTER I WITH MACRON
             break;
         case 0x012E:
             dvb_char = 0xCE49; // LATIN CAPITAL LETTER I WITH OGONEK
             break;
         case 0x012F:
             dvb_char = 0xCE69; // LATIN SMALL LETTER I WITH OGONEK
             break;
         case 0x0130:
             dvb_char = 0xC749; // LATIN CAPITAL LETTER I WITH DOT ABOVE
             break;
         case 0x0131:
             dvb_char = 0xF5; // 15/05 LATIN SMALL LETTER DOTLESS I
             break;
         case 0x0132:
             dvb_char = 0xE6; // 14/06 LATIN CAPITAL LIGATURE IJ
             break;
         case 0x0133:
             dvb_char = 0xF6; // 15/06 LATIN SMALL LIGATURE IJ
             break;
         case 0x0134:
             dvb_char = 0xC34A; // LATIN CAPITAL LETTER J WITH CIRCUMFLEX
             break;
         case 0x0135:
             dvb_char = 0xC36A; // LATIN SMALL LETTER J WITH CIRCUMFLEX
             break;
         case 0x0136:
             dvb_char = 0xCB4B; // LATIN CAPITAL LETTER K WITH CEDILLA
             break;
         case 0x0137:
             dvb_char = 0xCB6B; // LATIN SMALL LETTER K WITH CEDILLA
             break;
         case 0x0138:
             dvb_char = 0xF0; // 15/00 LATIN SMALL LETTER KRA
             break;
         case 0x0139:
             dvb_char = 0xC24C; // LATIN CAPITAL LETTER L WITH ACUTE
             break;
         case 0x013A:
             dvb_char = 0xC26C; // LATIN SMALL LETTER L WITH ACUTE
             break;
         case 0x013B:
             dvb_char = 0xCB4C; // LATIN CAPITAL LETTER L WITH CEDILLA
             break;
         case 0x013C:
             dvb_char = 0xCB6C; // LATIN SMALL LETTER L WITH CEDILLA
             break;
         case 0x013D:
             dvb_char = 0xCF4C; // LATIN CAPITAL LETTER L WITH CARON
             break;
         case 0x013E:
             dvb_char = 0xCF6C; // LATIN SMALL LETTER L WITH CARON
             break;
         case 0x013F:
             dvb_char = 0xE7; // 14/07 LATIN CAPITAL LETTER L WITH MIDDLE DOT
             break;
         case 0x0140:
             dvb_char = 0xF7; // 15/07 LATIN SMALL LETTER L WITH MIDDLE DOT
             break;
         case 0x0141:
             dvb_char = 0xE8; // 14/08 LATIN CAPITAL LETTER L WITH STROKE
             break;
         case 0x0142:
             dvb_char = 0xF8; // 15/08 LATIN SMALL LETTER L WITH STROKE
             break;
         case 0x0143:
             dvb_char = 0xC24E; // LATIN CAPITAL LETTER N WITH ACUTE
             break;
         case 0x0144:
             dvb_char = 0xC26E; // LATIN SMALL LETTER N WITH ACUTE
             break;
         case 0x0145:
             dvb_char = 0xCB4E; // LATIN CAPITAL LETTER N WITH CEDILLA
             break;
         case 0x0146:
             dvb_char = 0xCB6E; // LATIN SMALL LETTER N WITH CEDILLA
             break;
         case 0x0147:
             dvb_char = 0xCF4E; // LATIN CAPITAL LETTER N WITH CARON
             break;
         case 0x0148:
             dvb_char = 0xCF6E; // LATIN SMALL LETTER N WITH CARON
             break;
         case 0x0149:
             dvb_char = 0xEF; // 14/15 LATIN SMALL LETTER N PRECEDED BY APOSTROPHE
             break;
         case 0x014A:
             dvb_char = 0xEE; // 14/14 LATIN CAPITAL LETTER ENG
             break;
         case 0x014B:
             dvb_char = 0xFE; // 15/14 LATIN SMALL LETTER ENG
             break;
         case 0x014C:
             dvb_char = 0xC54F; // LATIN CAPITAL LETTER O WITH MACRON
             break;
         case 0x014D:
             dvb_char = 0xC56F; // LATIN SMALL LETTER O WITH MACRON
             break;
         case 0x0150:
             dvb_char = 0xCD4F; // LATIN CAPITAL LETTER O WITH DOUBLE ACUTE
             break;
         case 0x0151:
             dvb_char = 0xCD6F; // LATIN SMALL LETTER O WITH DOUBLE ACUTE
             break;
         case 0x0152:
             dvb_char = 0xEA; // 14/10 LATIN CAPITAL LIGATURE OE
             break;
         case 0x0153:
             dvb_char = 0xFA; // 15/10 LATIN SMALL LIGATURE OE
             break;
         case 0x0154:
             dvb_char = 0xC252; // LATIN CAPITAL LETTER R WITH ACUTE
             break;
         case 0x0155:
             dvb_char = 0xC272; // LATIN SMALL LETTER R WITH ACUTE
             break;
         case 0x0156:
             dvb_char = 0xCB52; // LATIN CAPITAL LETTER R WITH CEDILLA
             break;
         case 0x0157:
             dvb_char = 0xCB72; // LATIN SMALL LETTER R WITH CEDILLA
             break;
         case 0x0158:
             dvb_char = 0xCF52; // LATIN CAPITAL LETTER R WITH CARON
             break;
         case 0x0159:
             dvb_char = 0xCF72; // LATIN SMALL LETTER R WITH CARON
             break;
         case 0x015A:
             dvb_char = 0xC253; // LATIN CAPITAL LETTER S WITH ACUTE
             break;
         case 0x015B:
             dvb_char = 0xC273; // LATIN SMALL LETTER S WITH ACUTE
             break;
         case 0x015C:
             dvb_char = 0xC353; // LATIN CAPITAL LETTER S WITH CIRCUMFLEX
             break;
         case 0x015D:
             dvb_char = 0xC373; // LATIN SMALL LETTER S WITH CIRCUMFLEX
             break;
         case 0x015E:
             dvb_char = 0xCB53; // LATIN CAPITAL LETTER S WITH CEDILLA
             break;
         case 0x015F:
             dvb_char = 0xCB73; // LATIN SMALL LETTER S WITH CEDILLA
             break;
         case 0x0160:
             dvb_char = 0xCF53; // LATIN CAPITAL LETTER S WITH CARON
             break;
         case 0x0161:
             dvb_char = 0xCF73; // LATIN SMALL LETTER S WITH CARON
             break;
         case 0x0162:
             dvb_char = 0xCB54; // LATIN CAPITAL LETTER T WITH CEDILLA
             break;
         case 0x0163:
             dvb_char = 0xCB74; // LATIN SMALL LETTER T WITH CEDILLA
             break;
         case 0x0164:
             dvb_char = 0xCF54; // LATIN CAPITAL LETTER T WITH CARON
             break;
         case 0x0165:
             dvb_char = 0xCF74; // LATIN SMALL LETTER T WITH CARON
             break;
         case 0x0166:
             dvb_char = 0xED; // 14/13 LATIN CAPITAL LETTER T WITH STROKE
             break;
         case 0x0167:
             dvb_char = 0xFD; // 15/13 LATIN SMALL LETTER T WITH STROKE
             break;
         case 0x0168:
             dvb_char = 0xC455; // LATIN CAPITAL LETTER U WITH TILDE
             break;
         case 0x0169:
             dvb_char = 0xC475; // LATIN SMALL LETTER U WITH TILDE
             break;
         case 0x016A:
             dvb_char = 0xC555; // LATIN CAPITAL LETTER U WITH MACRON
             break;
         case 0x016B:
             dvb_char = 0xC575; // LATIN SMALL LETTER U WITH MACRON
             break;
         case 0x016C:
             dvb_char = 0xC655; // LATIN CAPITAL LETTER U WITH BREVE
             break;
         case 0x016D:
             dvb_char = 0xC675; // LATIN SMALL LETTER U WITH BREVE
             break;
         case 0x016E:
             dvb_char = 0xCAAD; // LATIN CAPITAL LETTER U WITH RING ABOVE
             break;
         case 0x016F:
             dvb_char = 0xCA75; // LATIN SMALL LETTER U WITH RING ABOVE
             break;
         case 0x0170:
             dvb_char = 0xCD55; // LATIN CAPITAL LETTER U WITH DOUBLE ACUTE
             break;
         case 0x0171:
             dvb_char = 0xCD75; // LATIN SMALL LETTER U WITH DOUBLE ACUTE
             break;
         case 0x0172:
             dvb_char = 0xCE55; // LATIN CAPITAL LETTER U WITH OGONEK
             break;
         case 0x0173:
             dvb_char = 0xCE75; // LATIN SMALL LETTER U WITH OGONEK
             break;
         case 0x0174:
             dvb_char = 0xC357; // LATIN CAPITAL LETTER W WITH CIRCUMFLEX
             break;
         case 0x0175:
             dvb_char = 0xC377; // LATIN SMALL LETTER W WITH CIRCUMFLEX
             break;
         case 0x0176:
             dvb_char = 0xC359; // LATIN CAPITAL LETTER Y WITH CIRCUMFLEX
             break;
         case 0x0177:
             dvb_char = 0xC379; // LATIN SMALL LETTER Y WITH CIRCUMFLEX
             break;
         case 0x0178:
             dvb_char = 0xC859; // LATIN CAPITAL LETTER Y WITH DIAERESIS
             break;
         case 0x0179:
             dvb_char = 0xC25A; // LATIN CAPITAL LETTER Z WITH ACUTE
             break;
         case 0x017A:
             dvb_char = 0xC27A; // LATIN SMALL LETTER Z WITH ACUTE
             break;
         case 0x017B:
             dvb_char = 0xC75A; // LATIN CAPITAL LETTER Z WITH DOT ABOVE
             break;
         case 0x017C:
             dvb_char = 0xC77A; // LATIN SMALL LETTER Z WITH DOT ABOVE
             break;
         case 0x017D:
             dvb_char = 0xCF5A; // LATIN CAPITAL LETTER Z WITH CARON
             break;
         case 0x017E:
             dvb_char = 0xCF7A; // LATIN SMALL LETTER Z WITH CARON
             break;
         case 0x01F5:
             dvb_char = 0xC267; // LATIN SMALL LETTER G WITH CEDILLA(4)
             break;
         case 0x02C7:
             dvb_char = 0xCF20; // CARON
             break;
         case 0x02D8:
             dvb_char = 0xC620; // BREVE
             break;
         case 0x02DA:
             dvb_char = 0xCA20; // RING ABOVE
             break;
         case 0x02DB:
             dvb_char = 0xCE20; // ogonek
             break;
         case 0x2015:
             dvb_char = 0xD0; // 13/00 HORIZONTAL BAR
             break;
         case 0x2018:
             dvb_char = 0xA9; // 10/09 LEFT SINGLE QUOTATION MARK
             break;
         case 0x2019:
             dvb_char = 0xB9; // 11/09 RIGHT SINGLE QUOTATION MARK
             break;
         case 0x201C:
             dvb_char = 0xAA; // 10/10 LEFT DOUBLE QUOTATION MARK
             break;
         case 0x201D:
             dvb_char = 0xBA; // 11/10 RIGHT DOUBLE QUOTATION MARK
             break;
         case 0x2117:
             dvb_char = 0xD2; // 13/02 REGISTERED SIGN
             break;
         case 0x2126:
             dvb_char = 0xE0; // 14/00 OHM SIGN
             break;
         case 0x215B:
             dvb_char = 0xDC; // 13/12 VULGAR FRACTION ONE EIGHTH
             break;
         case 0x215E:
             dvb_char = 0xDF; // 13/15 VULGAR FRACTION SEVEN EIGHTHS
             break;
         case 0x2190:
             dvb_char = 0xAC; // 10/12 LEFTWARDS ARROW
             break;
         case 0x2191:
             dvb_char = 0xAD; // 10/13 UPWARDS ARROW
             break;
         case 0x2192:
             dvb_char = 0xAE; // 10/14 RIGHTWARDS ARROW
             break;
         case 0x2193:
             dvb_char = 0xAF; // 10/15 DOWNWARDS ARROW
             break;
         case 0x266A:
             dvb_char = 0xD5; // 13/05 EIGHTH NOTE
             break;
 
         default:
             dvb_char = 0x3F; // if no match, dvb_char = question mark
             break;
     }
     return dvb_char;
 }
 
 /* convertJavaStringToISO6937DVB
    Function to convert incoming Java string to ISO6937 DVB string  
    params : javaString : IN  : Java UNICODE string (16 bit)
    Ex:
    Input -> {0x00B4, 0x00B5, 0x00C3, 0x00C4, 0x0054, 0x00C0, 0x0160,0x00}
    Output-> { C220     B5      C441    C841    54     C141    CF53 }
 
 */
 static i16 convertJavaStringToISO6937DVB(u16 *javaString, u8 *dvbString)
 {
     u16 buffer = 0;
     i16 ret = -1;
     int len = 0, count = 0;
 
     if ((dvbString != NULL) && (javaString != NULL))
     {
         for (count = 0; (0x00 != javaString[count]); count++) 
         {
             if (javaString[count] < 0x80)
             {
                 dvbString[len] = (u8)javaString[count];
                 len++;
             }
             else 
             {
                 buffer = convertUniToISO6937DVB(&javaString[count]);
                 if ( (0xC1 <= (buffer>>8)) && ((buffer>>8) <= 0xCF) )       /* If the converted DVB string starts with C1-CF, it is a two byte representation for the Javastring input.
                                                                                                                Means a single javastring will be represented by using two DVB strings.*/
                 {
                     dvbString[len] = (buffer>>8);
                     dvbString[len+1] = (buffer&0xFF);
                     len = len+2;
                 }
                 else
                 {
                     dvbString[len] = (u8)buffer;
                     len++;
                 }
                 
             }
         }
         *dvbString++ = '\0';
         ret = 0;
#ifdef _DEBUG
         EPGE_DBG(("Java string -> DVB String ..."));
         for (count = 0; count < len; count++) 
         {
             EPGE_DBG(("%X", dvbString[count]));
         }
#endif
     }
     return ret;
 }
 
 static u16 convertDiacriticISO6937CharToJavaString(u8 *first_char, u8 *sec_char)
 {
     u16 dvb_char = 0;
     dvb_char = ( ((*first_char)<<8) | (*sec_char) );
#ifdef _DEBUG
     EPGE_DBG(("Double Byte %X", dvb_char));
#endif
     switch (dvb_char) {
         case 0xC141:
             dvb_char = 0x00C0; // LATIN CAPITAL LETTER A WITH GRAVE
             break;
         case 0xC145:
             dvb_char = 0x00C8; // LATIN CAPITAL LETTER E WITH GRAVE
             break;
         case 0xC149:
             dvb_char = 0x00CC; // LATIN CAPITAL LETTER I WITH GRAVE
             break;
         case 0xC14F:
             dvb_char = 0x00D2; // LATIN CAPITAL LETTER O WITH GRAVE
             break;
         case 0xC155:
             dvb_char = 0x00D9; // LATIN CAPITAL LETTER U WITH GRAVE
             break;
         case 0xC161:
             dvb_char = 0x00E0; // LATIN SMALL LETTER A WITH GRAVE
             break;
         case 0xC165:
             dvb_char = 0x00E8; // LATIN SMALL LETTER E WITH GRAVE
             break;
         case 0xC169:
             dvb_char = 0x00EC; // LATIN SMALL LETTER I WITH GRAVE
             break;
         case 0xC16F:
             dvb_char = 0x00F2; // LATIN SMALL LETTER O WITH GRAVE
             break;
         case 0xC175:
             dvb_char = 0x00F9; // LATIN SMALL LETTER U WITH GRAVE
             break;
 
         case 0xC220:
             dvb_char = 0x00B4; // ACUTE ACCENT
             break;
         case 0xC241:
             dvb_char = 0x00C1; // LATIN CAPITAL LETTER A WITH ACUTE
             break;
         case 0xC243:
             dvb_char = 0x0106; // LATIN CAPITAL LETTER C WITH ACUTE
             break;
         case 0xC245:
             dvb_char = 0x00C9; // LATIN CAPITAL LETTER E WITH ACUTE
             break;
         case 0xC249:
             dvb_char = 0x00CD; // LATIN CAPITAL LETTER I WITH ACUTE
             break;
         case 0xC24C:
             dvb_char = 0x0139; // LATIN CAPITAL LETTER L WITH ACUTE
             break;
         case 0xC24E:
             dvb_char = 0x0143; // LATIN CAPITAL LETTER N WITH ACUTE
             break;
         case 0xC24F:
             dvb_char = 0x00D3; // LATIN CAPITAL LETTER O WITH ACUTE
             break;
         case 0xC252:
             dvb_char = 0x0154; // LATIN CAPITAL LETTER R WITH ACUTE
             break;
         case 0xC253:
             dvb_char = 0x015A; // LATIN CAPITAL LETTER S WITH ACUTE
             break;
         case 0xC255:
             dvb_char = 0x00DA; // LATIN CAPITAL LETTER U WITH ACUTE
             break;
         case 0xC259:
             dvb_char = 0x00DD; // LATIN CAPITAL LETTER Y WITH ACUTE
             break;
         case 0xC25A:
             dvb_char = 0x0179; // LATIN CAPITAL LETTER Z WITH ACUTE
             break;
         case 0xC261:
             dvb_char = 0x00E1; // LATIN SMALL LETTER A WITH ACUTE
             break;
         case 0xC263:
             dvb_char = 0x0107; // LATIN SMALL LETTER C WITH ACUTE
             break;
         case 0xC265:
             dvb_char = 0x00E9; // LATIN SMALL LETTER E WITH ACUTE
             break;
         case 0xC267:
             dvb_char = 0x01F5; // LATIN SMALL LETTER G WITH CEDILLA(4)
             break;
         case 0xC269:
             dvb_char = 0x00ED; // LATIN SMALL LETTER I WITH ACUTE
             break;
         case 0xC26C:
             dvb_char = 0x013A; // LATIN SMALL LETTER L WITH ACUTE
             break;
         case 0xC26E:
             dvb_char = 0x0144; // LATIN SMALL LETTER N WITH ACUTE
             break;
         case 0xC26F:
             dvb_char = 0x00F3; // LATIN SMALL LETTER O WITH ACUTE
             break;
         case 0xC272:
             dvb_char = 0x0155; // LATIN SMALL LETTER R WITH ACUTE
             break;
         case 0xC273:
             dvb_char = 0x015B; // LATIN SMALL LETTER S WITH ACUTE
             break;
         case 0xC275:
             dvb_char = 0x00FA; // LATIN SMALL LETTER U WITH ACUTE
             break;
         case 0xC279:
             dvb_char = 0x00FD; // LATIN SMALL LETTER Y WITH ACUTE
             break;
         case 0xC27A:
             dvb_char = 0x017A; // LATIN SMALL LETTER Z WITH ACUTE
             break;
 
         case 0xC341:
             dvb_char = 0x00C2; // LATIN CAPITAL LETTER A WITH CIRCUMFLEX
             break;
         case 0xC343:
             dvb_char = 0x0108; // LATIN CAPITAL LETTER C WITH CIRCUMFLEX
             break;
         case 0xC345:
             dvb_char = 0x00CA; // LATIN CAPITAL LETTER E WITH CIRCUMFLEX
             break;
         case 0xC347:
             dvb_char = 0x011C; // LATIN CAPITAL LETTER G WITH CIRCUMFLEX
             break;
         case 0xC348:
             dvb_char = 0x0124; // LATIN CAPITAL LETTER H WITH CIRCUMFLEX
             break;
         case 0xC349:
             dvb_char = 0x00CE; // LATIN CAPITAL LETTER I WITH CIRCUMFLEX
             break;
         case 0xC34A:
             dvb_char = 0x0134; // LATIN CAPITAL LETTER J WITH CIRCUMFLEX
             break;
         case 0xC34F:
             dvb_char = 0x00D4; // LATIN CAPITAL LETTER O WITH CIRCUMFLEX
             break;
         case 0xC353:
             dvb_char = 0x015C; // LATIN CAPITAL LETTER S WITH CIRCUMFLEX
             break;
         case 0xC355:
             dvb_char = 0x00DB; // LATIN CAPITAL LETTER U WITH CIRCUMFLEX
             break;
         case 0xC357:
             dvb_char = 0x0174; // LATIN CAPITAL LETTER W WITH CIRCUMFLEX
             break;
         case 0xC359:
             dvb_char = 0x0176; // LATIN CAPITAL LETTER Y WITH CIRCUMFLEX
             break;
         case 0xC361:
             dvb_char = 0x00E2; // LATIN SMALL LETTER A WITH CIRCUMFLEX
             break;
         case 0xC363:
             dvb_char = 0x0109; // LATIN SMALL LETTER C WITH CIRCUMFLEX
             break;
         case 0xC365:
             dvb_char = 0x00EA; // LATIN SMALL LETTER E WITH CIRCUMFLEX
             break;
         case 0xC367:
             dvb_char = 0x011D; // LATIN SMALL LETTER G WITH CIRCUMFLEX
             break;
         case 0xC368:
             dvb_char = 0x0125; // LATIN SMALL LETTER H WITH CIRCUMFLEX
             break;
         case 0xC369:
             dvb_char = 0x00EE; // LATIN SMALL LETTER I WITH CIRCUMFLEX
             break;
         case 0xC36A:
             dvb_char = 0x0135; // LATIN SMALL LETTER J WITH CIRCUMFLEX
             break;
         case 0xC36F:
             dvb_char = 0x00F4; // LATIN SMALL LETTER O WITH CIRCUMFLEX
             break;
         case 0xC373:
             dvb_char = 0x015D; // LATIN SMALL LETTER S WITH CIRCUMFLEX
             break;
         case 0xC375:
             dvb_char = 0x00FB; // LATIN SMALL LETTER U WITH CIRCUMFLEX
             break;
         case 0xC377:
             dvb_char = 0x0175; // LATIN SMALL LETTER W WITH CIRCUMFLEX
             break;
         case 0xC379:
             dvb_char = 0x0177; // LATIN SMALL LETTER Y WITH CIRCUMFLEX
             break;
 
         case 0xC441:
             dvb_char = 0x00C3; // LATIN CAPITAL LETTER A WITH TILDE
             break;
         case 0xC449:
             dvb_char = 0x0128; // LATIN CAPITAL LETTER I WITH TILDE
             break;
         case 0xC44E:
             dvb_char = 0x00D1; // LATIN CAPITAL LETTER N WITH TILDE
             break;
         case 0xC44F:
             dvb_char = 0x00D5; // LATIN CAPITAL LETTER O WITH TILDE
             break;
         case 0xC455:
             dvb_char = 0x0168; // LATIN CAPITAL LETTER U WITH TILDE
             break;
         case 0xC461:
             dvb_char = 0x00E3; // LATIN SMALL LETTER A WITH TILDE
             break;
         case 0xC469:
             dvb_char = 0x0129; // LATIN SMALL LETTER I WITH TILDE
             break;
         case 0xC46E:
             dvb_char = 0x00F1; // LATIN SMALL LETTER N WITH TILDE
             break;
         case 0xC46F:
             dvb_char = 0x00F5; // LATIN SMALL LETTER O WITH TILDE
             break;
         case 0xC475:
             dvb_char = 0x0169; // LATIN SMALL LETTER U WITH TILDE
             break;
 
         case 0xC520:
             dvb_char = 0x00AF; // MACRON
             break;
         case 0xC541:
             dvb_char = 0x0100; // LATIN CAPITAL LETTER A WITH MACRON
             break;
         case 0xC545:
             dvb_char = 0x0112; // LATIN CAPITAL LETTER E WITH MACRON
             break;
         case 0xC549:
             dvb_char = 0x012A; // LATIN CAPITAL LETTER I WITH MACRON
             break;
         case 0xC54F:
             dvb_char = 0x014C; // LATIN CAPITAL LETTER O WITH MACRON
             break;
         case 0xC555:
             dvb_char = 0x016A; // LATIN CAPITAL LETTER U WITH MACRON
             break;
         case 0xC561:
             dvb_char = 0x0101; // LATIN SMALL LETTER A WITH MACRON
             break;
         case 0xC565:
             dvb_char = 0x0113; // LATIN SMALL LETTER E WITH MACRON
             break;
         case 0xC569:
             dvb_char = 0x012B; // LATIN SMALL LETTER I WITH MACRON
             break;
         case 0xC56F:
             dvb_char = 0x014D; // LATIN SMALL LETTER O WITH MACRON
             break;
         case 0xC575:
             dvb_char = 0x016B; // LATIN SMALL LETTER U WITH MACRON
             break;
 
         case 0xC620:
             dvb_char = 0x02D8; // BREVE
             break;
         case 0xC641:
             dvb_char = 0x0102; // LATIN CAPITAL LETTER A WITH BREVE
             break;
         case 0xC647:
             dvb_char = 0x011E; // LATIN CAPITAL LETTER G WITH BREVE
             break;
         case 0xC655:
             dvb_char = 0x016C; // LATIN CAPITAL LETTER U WITH BREVE
             break;
         case 0xC661:
             dvb_char = 0x0103; // LATIN SMALL LETTER A WITH BREVE
             break;
         case 0xC667:
             dvb_char = 0x011F; // LATIN SMALL LETTER G WITH BREVE
             break;
         case 0xC675:
             dvb_char = 0x016D; // LATIN SMALL LETTER U WITH BREVE
             break;
 
         case 0xC720:
             dvb_char = 0x02D9; // DOT ABOVE
             break;
         case 0xC743:
             dvb_char = 0x010A; // LATIN CAPITAL LETTER C WITH DOT ABOVE
             break;
         case 0xC745:
             dvb_char = 0x0116; // LATIN CAPITAL LETTER E WITH DOT ABOVE
             break;
         case 0xC747:
             dvb_char = 0x0120; // LATIN CAPITAL LETTER G WITH DOT ABOVE
             break;
         case 0xC749:
             dvb_char = 0x0130; // LATIN CAPITAL LETTER I WITH DOT ABOVE
             break;
         case 0xC75A:
             dvb_char = 0x017B; // LATIN CAPITAL LETTER Z WITH DOT ABOVE
             break;
         case 0xC763:
             dvb_char = 0x010B; // LATIN SMALL LETTER C WITH DOT ABOVE
             break;
         case 0xC765:
             dvb_char = 0x0117; // LATIN SMALL LETTER E WITH DOT ABOVE
             break;
         case 0xC767:
             dvb_char = 0x0121; // LATIN SMALL LETTER G WITH DOT ABOVE
             break;
         case 0xC77A:
             dvb_char = 0x017C; // LATIN SMALL LETTER Z WITH DOT ABOVE
             break;
 
         case 0xC820:
             dvb_char = 0x00A8; // DIAERESIS
             break;
         case 0xC841:
             dvb_char = 0x00C4; // LATIN CAPITAL LETTER A WITH DIAERESIS
             break;
         case 0xC845:
             dvb_char = 0x00CB; // LATIN CAPITAL LETTER E WITH DIAERESIS
             break;
         case 0xC849:
             dvb_char = 0x00CF; // LATIN CAPITAL LETTER I WITH DIAERESIS
             break;
         case 0xC84F:
             dvb_char = 0x00D6; // LATIN CAPITAL LETTER O WITH DIAERESIS
             break;
         case 0xC855:
             dvb_char = 0x00DC; // LATIN CAPITAL LETTER U WITH DIAERESIS
             break;
         case 0xC859:
             dvb_char = 0x0178; // LATIN CAPITAL LETTER Y WITH DIAERESIS
             break;
         case 0xC861:
             dvb_char = 0x00E4; // LATIN SMALL LETTER A WITH DIAERESIS
             break;
         case 0xC865:
             dvb_char = 0x00EB; // LATIN SMALL LETTER E WITH DIAERESIS
             break;
         case 0xC869:
             dvb_char = 0x00EF; // LATIN SMALL LETTER I WITH DIAERESIS
             break;
         case 0xC86F:
             dvb_char = 0x00F6; // LATIN SMALL LETTER O WITH DIAERESIS
             break;
         case 0xC875:
             dvb_char = 0x00FC; // LATIN SMALL LETTER U WITH DIAERESIS
             break;
         case 0xC879:
             dvb_char = 0x00FF; // LATIN SMALL LETTER Y WITH DIAERESIS
             break;
 
         case 0xCA20:
             dvb_char = 0x02DA; // RING ABOVE
             break;
         case 0xCA41:
             dvb_char = 0x00C5; // LATIN CAPITAL LETTER A WITH RING ABOVE
             break;
         case 0xCAAD:
             dvb_char = 0x016E; // LATIN CAPITAL LETTER U WITH RING ABOVE
             break;
         case 0xCA61:
             dvb_char = 0x00E5; // LATIN SMALL LETTER A WITH RING ABOVE
             break;
         case 0xCA75:
             dvb_char = 0x016F; // LATIN SMALL LETTER U WITH RING ABOVE
             break;
 
         case 0xCB20:
             dvb_char = 0x00B8; // CEDILLA
             break;
         case 0xCB43:
             dvb_char = 0x00C7; // LATIN CAPITAL LETTER C WITH CEDILLA
             break;
         case 0xCB47:
             dvb_char = 0x0122; // LATIN CAPITAL LETTER G WITH CEDILLA
             break;
         case 0xCB4B:
             dvb_char = 0x0136; // LATIN CAPITAL LETTER K WITH CEDILLA
             break;
         case 0xCB4C:
             dvb_char = 0x013B; // LATIN CAPITAL LETTER L WITH CEDILLA
             break;
         case 0xCB4E:
             dvb_char = 0x0145; // LATIN CAPITAL LETTER N WITH CEDILLA
             break;
         case 0xCB52:
             dvb_char = 0x0156; // LATIN CAPITAL LETTER R WITH CEDILLA
             break;
         case 0xCB53:
             dvb_char = 0x015E; // LATIN CAPITAL LETTER S WITH CEDILLA
             break;
         case 0xCB54:
             dvb_char = 0x0162; // LATIN CAPITAL LETTER T WITH CEDILLA
             break;
         case 0xCB63:
             dvb_char = 0x00E7; // LATIN SMALL LETTER C WITH CEDILLA
             break;
         case 0xCB6B:
             dvb_char = 0x0137; // LATIN SMALL LETTER K WITH CEDILLA
             break;
         case 0xCB6C:
             dvb_char = 0x013C; // LATIN SMALL LETTER L WITH CEDILLA
             break;
         case 0xCB6E:
             dvb_char = 0x0146; // LATIN SMALL LETTER N WITH CEDILLA
             break;
         case 0xCB72:
             dvb_char = 0x0157; // LATIN SMALL LETTER R WITH CEDILLA
             break;
         case 0xCB73:
             dvb_char = 0x015F; // LATIN SMALL LETTER S WITH CEDILLA
             break;
         case 0xCB74:
             dvb_char = 0x0163; // LATIN SMALL LETTER T WITH CEDILLA
             break;
 
         case 0xCD20:
             dvb_char = 0x02DD; // DOUBLE ACUTE
             break;
         case 0xCD4F:
             dvb_char = 0x0150; // LATIN CAPITAL LETTER O WITH DOUBLE ACUTE
             break;
         case 0xCD55:
             dvb_char = 0x0170; // LATIN CAPITAL LETTER U WITH DOUBLE ACUTE
             break;
         case 0xCD6F:
             dvb_char = 0x0151; // LATIN SMALL LETTER O WITH DOUBLE ACUTE
             break;
         case 0xCD75:
             dvb_char = 0x0171; // LATIN SMALL LETTER U WITH DOUBLE ACUTE
             break;
 
         case 0xCE20:
             dvb_char = 0x02DB; // OGONEK
             break;
         case 0xCE41:
             dvb_char = 0x0104; // LATIN CAPITAL LETTER A WITH OGONEK
             break;
         case 0xCE45:
             dvb_char = 0x0118; // LATIN CAPITAL LETTER E WITH OGONEK
             break;
         case 0xCE49:
             dvb_char = 0x012E; // LATIN CAPITAL LETTER I WITH OGONEK
             break;
         case 0xCE55:
             dvb_char = 0x0172; // LATIN CAPITAL LETTER U WITH OGONEK
             break;
         case 0xCE61:
             dvb_char = 0x0105; // LATIN SMALL LETTER A WITH OGONEK
             break;
         case 0xCE65:
             dvb_char = 0x0119; // LATIN SMALL LETTER E WITH OGONEK
             break;
         case 0xCE69:
             dvb_char = 0x012F; // LATIN SMALL LETTER I WITH OGONEK
             break;
         case 0xCE75:
             dvb_char = 0x0173; // LATIN SMALL LETTER U WITH OGONEK
             break;
 
         case 0xCF20:
             dvb_char = 0x02C7; // CARON
             break;
         case 0xCF43:
             dvb_char = 0x010C; // LATIN CAPITAL LETTER C WITH CARON
             break;
         case 0xCF44:
             dvb_char = 0x010E; // LATIN CAPITAL LETTER D WITH CARON
             break;
         case 0xCF45:
             dvb_char = 0x011A; // LATIN CAPITAL LETTER E WITH CARON
             break;
         case 0xCF4C:
             dvb_char = 0x013D; // LATIN CAPITAL LETTER L WITH CARON
             break;
         case 0xCF4E:
             dvb_char = 0x0147; // LATIN CAPITAL LETTER N WITH CARON
             break;
         case 0xCF52:
             dvb_char = 0x0158; // LATIN CAPITAL LETTER R WITH CARON
             break;
         case 0xCF53:
             dvb_char = 0x0160; // LATIN CAPITAL LETTER S WITH CARON
             break;
         case 0xCF54:
             dvb_char = 0x0164; // LATIN CAPITAL LETTER T WITH CARON
             break;
         case 0xCF5A:
             dvb_char = 0x017D; // LATIN CAPITAL LETTER Z WITH CARON
             break;
         case 0xCF63:
             dvb_char = 0x010D; // LATIN SMALL LETTER C WITH CARON
             break;
         case 0xCF64:
             dvb_char = 0x010F; // LATIN SMALL LETTER D WITH CARON
             break;
         case 0xCF65:
             dvb_char = 0x011B; // LATIN SMALL LETTER E WITH CARON
             break;
         case 0xCF6C:
             dvb_char = 0x013E; // LATIN SMALL LETTER L WITH CARON
             break;
         case 0xCF6E:
             dvb_char = 0x0148; // LATIN SMALL LETTER N WITH CARON
             break;
         case 0xCF72:
             dvb_char = 0x0159; // LATIN SMALL LETTER R WITH CARON
             break;
         case 0xCF73:
             dvb_char = 0x0161; // LATIN SMALL LETTER S WITH CARON
             break;
         case 0xCF74:
             dvb_char = 0x0165; // LATIN SMALL LETTER T WITH CARON
             break;
         case 0xCF7A:
             dvb_char = 0x017E; // LATIN SMALL LETTER Z WITH CARON
             break;
         default:
             dvb_char = 0x3F; // This character is present in ISO 6937 table. So replacing it with '?'
             break;
     }
     return dvb_char;
 }
 
 
 /* createJavaStringConstantFromISO6937DVB
    Function to convert incoming ISO6937 DVB string to Unicode 
    data : IN : 8 bit DVB string as per ISO 6937
    Ex:
    Input -> {0xB8, 0xB9, 0xBA, 0xBB, 0xD0, 0xD1, 0xC1, 0x41, 0xC2, 0x79, 0xC4, 0x75, 0xCF, 0x7A,00}
    Output -> {F7   2019  201D   BB   2015   B9       C0          FD          169         17E}
 
 */
 static void createJavaStringConstantFromISO6937DVB(u8 *dvb_char, u16 *javaString)
 {
     int index = 0;
#ifdef _DEBUG
     int count = 0;
#endif

     for (index = 0; (0x00 != *dvb_char); index++,dvb_char++)
     {
         if ((*dvb_char >= 0xC1) && (*dvb_char <= 0xCF))
         {
             /* If the DVB string starts with C1-CF, successive byte along with the first byte will be considered as a single java character */
             javaString[index] = convertDiacriticISO6937CharToJavaString(dvb_char, (dvb_char+1));
             dvb_char++;
         }
         else if (*dvb_char <= 0x9F)
         {
             javaString[index] = MAKE_UNICODE( 0x00, *dvb_char );
         }
         else
         {
             javaString[index] = dvb_ISO6937table[((*dvb_char)-0xA0)];
         }
     }
#ifdef _DEBUG
     EPGE_DBG(("DVB String -> Java string..."));
     for (count = 0; count < index; count++)
     {
         EPGE_DBG(("%X",javaString[count]));
     }
#endif
 }
 
#endif



 /* IMP - createJavaStringConstant  function need not be used anymore and has been removed.
               instead NAT_NEW_STRING_UNICODE is used. */



/* data : IN : 8 bit ANSI text
   len  : IN : number of characters in input
   gp   : IN : Java context
*/
static jstring createJavaStringConstantFromANSI(NatEnv *gp, u16 len, u8 *data)
{
    jchar *java_chars = NULL;
    jstring str_obj = 0;
    
#ifndef FEATURE_CHARSET_ISO6937_24
    jchar *java_chars_temp = NULL;
    u16 i;
#endif

    EPGE_ENTRY_DBG(("createJavaStringConstantFromANSI"));

    /*str_obj = createJavaStringConstant(gp, len, &java_chars);*/

    if(len == 0)
    {
     	str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }
    else
    {
        java_chars = (jchar*)APIMalloc(len*2);
        if(java_chars != NULL)
        {
#ifndef FEATURE_CHARSET_ISO6937_24
    		java_chars_temp = java_chars;
            for (i = 0; i < len; i++)
            {
    	        *java_chars_temp++ = MAKE_UNICODE( 0x00, *data++ );
            }
#else
            createJavaStringConstantFromISO6937DVB(data, java_chars); /* ULive01470280 Control characters support for Aster project.*/
#endif
    	    str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    	    if(0 == str_obj)
    	    {
    	        EPGE_DBG(("failed to create new string obj"));
    	    }
    	    APIFree(java_chars);
        }
        else
        {
            EPGE_DBG(("APIMalloc failed"));
        }
    }

    EPGE_EXIT_DBG(("createJavaStringConstantFromANSI"));
    return str_obj;
}

/* data : IN : 8 bit Hebrew as per ISO 8859-8 (DVB 300-468)
   len  : IN : number of characters in input
   gp   : IN : Java context
    For Hebrew strings, DVB encode the Unicode range 0x05D0 - 0x05EA (from ISO8859-8)
    as 0xE0 - 0xFA, i.e. the unicode code page is dropped and the chars shifted up by 0x10.
    Note : The Unicode standard defines more character codes than this for the Hebrew set,
            (cantillation marks and points&punctuation) e.g. 0x05B0 - 0x05C3 but these are not
            contained in the DVB-SI spec (EN 300-468).
    Mappings :
    ISO 8859-8      UNICODE
    0x00 - 0x7F     0x0000 - 0x007F
    0xA0            0x00A0
    0xA2 - 0xA9     0x00A2 - 0x00A9
    0xAA            0x00D7  (multiply symbol)
    0xAB - 0xAF     0x00AB - 0x00AF
    0xB0 - 0xB9     0x00B0 - 0x00B9
    0xBA            0x00F7  (divide symbol)
    0xBB - 0xBE     0x00BB - 0x00BE
    0xDF            0x2017  (double low line symbol)
    0xE0 - 0xFA     0x05D0 - 0x05EA
    0xFD            0x200E  (LEFT-TO-RIGHT MARK)
    0xFE            0x200F  (RIGHT-TO-LEFT MARK)
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-8.TXT for mapping of ISO - UNICODE
*/
static jstring createJavaStringConstantFromHebrew(NatEnv *gp, u16 len, u8 *data)
{
    jchar *java_chars = NULL;
    u16 i;
    jstring str_obj = 0;
    u8  dvb_char;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromHebrew"));

    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }
    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            dvb_char = *data++;
            /* xlate from ISO8859-8 char table to Unicode */
            /* Deal with the special cases first */
            if (dvb_char == 0xA1)
            {
                java_chars[i] = MAKE_UNICODE( 0x20, 0xAA );
            }
            else if (dvb_char == 0xAA)
            {
                java_chars[i] = MAKE_UNICODE( 0x00, 0x0D7 );
            }
            else if (dvb_char == 0xBA)
            {
                java_chars[i] = MAKE_UNICODE( 0x00, 0x0F7 );
            }
            else if (dvb_char == 0xDF)
            {
                java_chars[i] = MAKE_UNICODE( 0x020, 0x017 );
            }
            else if (dvb_char == 0xFD)
            {
                java_chars[i] = MAKE_UNICODE( 0x020, 0x00E );
            }
            else if (dvb_char == 0xFE)
            {
                java_chars[i] = MAKE_UNICODE( 0x020, 0x00F );
            }
            /* Now deal with the ISO Hebrew - UNICODE Hebrew mapping */
            else if ((dvb_char >= 0xE0) && (dvb_char <= 0xFA))
            {
                java_chars[i] = MAKE_UNICODE( 0x05, dvb_char - 0x010 );
            }
            else
            {
                java_chars[i] = MAKE_UNICODE( 0x00, dvb_char );
            }
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
	if(0 == str_obj)
	{
	    EPGE_DBG(("failed to create new string obj"));
	}
	APIFree(java_chars);
    }
    else
    {
    	EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromHebrew"));
    return str_obj;
}

/* data : IN : 8 bit Arabic as per ISO 8859-6 (DVB 300-468)
   len  : IN : number of characters in input
   gp   : IN : Java context
    Mappings :
    ISO 8859-6      UNICODE
    0x00 - 0x7F     0x0000 - 0x007F
    0xAC            0x060C  (arabic comma)
    0xBB            0x061B  (ARABIC SEMICOLON)
    0xBF            0x061F  (ARABIC QUESTION MARK)
    0xC1 - 0xDA     0x0621 - 0x063A (0xA0 shift)
    0xE0 - 0xF2     0x0640 - 0x0652 (0xA0 shift)
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-6.TXT for mapping of ISO - UNICODE
*/
static jstring createJavaStringConstantFromArabic(NatEnv *gp, u16 len, u8 *data)
{
    jchar *java_chars = NULL;
    u16 i;
    jstring str_obj = 0;
    u8  dvb_char;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromArabic"));

    if(len == 0)
    {
       str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            dvb_char = *data++;
            /* xlate from ISO8859-6 char table to Unicode */
            /* Deal with the special cases first */
            if (dvb_char == 0xAC)
            {
                java_chars[i] = MAKE_UNICODE( 0x006, 0x00C );
            }
            else if (dvb_char == 0xBB)
            {
                java_chars[i] = MAKE_UNICODE( 0x006, 0x01B );
            }
            else if (dvb_char == 0xBF)
            {
                java_chars[i] = MAKE_UNICODE( 0x006, 0x01F );
            }
            /* Now deal with the ISO Arabic - UNICODE Arabic mapping */
            else if ((dvb_char >= 0xC1) && (dvb_char <= 0xDA))
            {
                java_chars[i] = MAKE_UNICODE( 0x06, dvb_char-0x0A0 );
            }
            else if ((dvb_char >= 0xE0) && (dvb_char <= 0xF2))
            {
                java_chars[i] = MAKE_UNICODE( 0x06, dvb_char-0x0A0 );
            }
            else
            {
                /* code page 0 for this char */
                java_chars[i] = MAKE_UNICODE( 0x00, dvb_char );
            }
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
	if(0 == str_obj)
	{
	    EPGE_DBG(("failed to create new string obj"));
	}
	APIFree(java_chars);
    }
    else
    {
    	EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromArabics"));
    return str_obj;
}

/* data : IN : 8 bit Cyrillic as per ISO 8859-5 (DVB 300-468)
   len  : IN : number of characters in input
   gp   : IN : Java context
    Mappings :
    ISO 8859-5      UNICODE
    0x00 - 0xA0     0x0000 - 0x00A0
    0xA1 - 0xAC     0x0401 - 0x040C
    0xAD            0x00AD
    0xAE - 0xEF     0x040E - 0x044F
    0xF0            0x2116
    0xF1 - 0xFC     0x0451 - 0x45C
    0xFD            0x00A7
    0xFE - 0xFF     0x045E - 0x045F
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-5.TXT for mapping of ISO - UNICODE
*/
static jstring createJavaStringConstantFromCyrillic(NatEnv *gp, u16 len, u8 *data)
{
    u16 *java_chars = NULL;
    u16 i;
    jstring str_obj = 0;
    u8  dvb_char;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromCyrillic"));

    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            dvb_char = *data++;
            /* xlate from ISO8859-5 char table to Unicode */
            /* Deal with the special cases first */
            if (dvb_char == 0xF0)
            {
                java_chars[i] = MAKE_UNICODE( 0x021, 0x016 );
            }
            else if (dvb_char == 0xFD)
            {
                java_chars[i] = MAKE_UNICODE( 0x000, 0x0A7 );
            }
            /* Now deal with the ISO Cyrillic - UNICODE Cyrillic mapping */
            else if ((dvb_char >= 0xA1) && (dvb_char <= 0xAC))
            {
                java_chars[i] = MAKE_UNICODE( 0x04, dvb_char-0x0A0 );
            }
            else if ((dvb_char >= 0xAE) && (dvb_char <= 0xEF))
            {
                java_chars[i] = MAKE_UNICODE( 0x04, dvb_char-0x0A0 );
            }
            else if ((dvb_char >= 0xF1) && (dvb_char <= 0xFC))
            {
                java_chars[i] = MAKE_UNICODE( 0x04, dvb_char-0x0A0 );
            }
         /*   This is to remove compilation warning as this condition is always true
            (all the possibilities are taken care in above conditions )*/
            else if ((dvb_char == 0xFE) || (dvb_char == 0xFF))
            {
                java_chars[i] = MAKE_UNICODE( 0x04, dvb_char-0x0A0 );
            }
            else
            {
                /* code page 0 for this char */
                java_chars[i] = MAKE_UNICODE( 0x00, dvb_char );
            }
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
	if(0 == str_obj)
	{
	    EPGE_DBG(("failed to create new string obj"));
	}
	APIFree(java_chars);
    }
    else
    {
    	EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromCyrillic"));
    return str_obj;
}

/* data : IN : 8 bit Greek as per ISO 8859-7 (DVB 300-468)
   len  : IN : number of characters in input
   gp   : IN : Java context
    Mappings :
    ISO 8859-7      UNICODE
    0x00 - 0xA0     0x0000 - 0x00A0
    0xA1 - 0xA2     0x2018 - 0x2019
    0xA4..........0x20AC
    0xAF            0x2015
    0xB4 - 0xB6     0x0384 - 0x0386
    0xB8 - 0xBA     0x0388 - 0x038A
    0xBC            0x038C
    0xBE - 0xFE     0x038E - 0x03CE
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-7.TXT for mapping of ISO - UNICODE
*/
static jstring createJavaStringConstantFromGreek(NatEnv *gp, u16 len, u8 *data)
{
    u16 *java_chars = NULL;
    u16 i;
    jstring str_obj = 0;
    u8  dvb_char;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromGreek"));

    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            dvb_char = *data++;
            /* xlate from ISO8859-7 char table to Unicode */
            /* Deal with the special cases first */
            if (dvb_char == 0xA1)
            {
                java_chars[i] = MAKE_UNICODE( 0x020, 0x018 );
            }
            else if (dvb_char == 0xA2)
            {
                java_chars[i] = MAKE_UNICODE( 0x020, 0x019 );
            }
            else if (dvb_char == 0xA4)
            {
               java_chars[i] = MAKE_UNICODE( 0x020, 0x0AC );
            }
            else if (dvb_char == 0xAF)
            {
                java_chars[i] = MAKE_UNICODE( 0x020, 0x015 );
            }
            /* Now deal with the ISO Greek - UNICODE Greek mapping */
            else if ((dvb_char >= 0xB4) && (dvb_char <= 0xB6))
            {
                java_chars[i] = MAKE_UNICODE( 0x03, dvb_char-0x030 );
            }
            else if ((dvb_char >= 0xB8) && (dvb_char <= 0xBA))
            {
                java_chars[i] = MAKE_UNICODE( 0x03, dvb_char-0x030 );
            }
            else if (dvb_char == 0xBC)
            {
                java_chars[i] = MAKE_UNICODE( 0x003, 0x08C );
            }
            else if ((dvb_char >= 0xBE) && (dvb_char <= 0xFE))
            {
                java_chars[i] = MAKE_UNICODE( 0x03, dvb_char-0x030 );
            }
            else
            {
                /* code page 0 for this char */
                java_chars[i] = MAKE_UNICODE( 0x00, dvb_char );
            }
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
        if(0 == str_obj)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
        APIFree(java_chars);
    }
    else
    {
    	EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromGreek"));
    return str_obj;
}

/*
    data : IN : 8 bit Latin2 as per ISO 8859-2 (DVB 300-468)
    len  : IN : number of characters in input
    gp   : IN : Java context
    Mappings :
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-2.TXT for mapping of ISO - UNICODE
    Note: Latin 2 is called also referred to as EastEuropean
*/
static jstring createJavaStringConstantFromLatin2(NatEnv *gp, u16 len, u8 *data)
{
    u16 *java_chars = NULL;
    u16 i;
    jstring str_obj = 0;

    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            /* xlate from ISO8859 char table to Unicode - If the first byte is 0x10-*/
            /* Mapping with the look up table that contains the unicode values */
            java_chars[i] = dvb2_lut[data[i]];
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
        if(0 == str_obj)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
        APIFree(java_chars);
    }
    else
    {
    	EPGE_DBG(("APIMalloc failed"));
    }
    return str_obj;
}



/* data : IN : 8 bit Latin5 as per ISO 8859-9 (DVB 300-468)
   len  : IN : number of characters in input
   gp   : IN : Java context
    Mappings :
    ISO 8859-9      UNICODE
    0x00 - 0xCF     0x0000 - 0x00CF
    0xD0            0x011E
    0xDD            0x0130
    0xDE            0x015E
    0xF0            0x011F
    0xFD            0x0131
    0xFE            0x015F
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-9.TXT for mapping of ISO - UNICODE
*/
static jstring createJavaStringConstantFromLatin5(NatEnv *gp, u16 len, u8 *data)
{
    u16 *java_chars = NULL;
    u16 i;
    jstring str_obj = 0;
    u8  dvb_char;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromLatin5"));

    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            dvb_char = *data++;
            /* xlate from ISO8859-9 char table to Unicode */
            /* Deal with the special cases first */
            if (dvb_char == 0xD0)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x01E );
            }
            else if (dvb_char == 0xDD)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x030 );
            }
            else if (dvb_char == 0xDE)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x05E );
            }
            else if (dvb_char == 0xF0)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x01F );
            }
            else if (dvb_char == 0xFD)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x031 );
            }
            else if (dvb_char == 0xFE)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x05F );
            }
            /* Now deal with the ISO Latin5 - UNICODE Latin5 mapping */
            else
            {
                /* code page 0 for this char */
                java_chars[i] = MAKE_UNICODE( 0x00, dvb_char );
            }
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
        if(0 == str_obj)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
        APIFree(java_chars);
    }
    else
    {
        EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromLatin5"));
    return str_obj;
}

/* data : IN : 8 bit Latin7 as per ISO 8859-13 (DVB 09 Baltic Rim Latin Number 7)
   len  : IN : number of characters in input
   gp   : IN : Java context
    Mappings :
    56 characters mapped ...
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-13.TXT for mapping of ISO - UNICODE
    See http://www.dvb.org/technology/standards/a038r3.tm1217r14.dEN300468.V1.8.1.pdf

    CQ#186102 - DVB Latin-7 support.
*/
static jstring createJavaStringConstantFromLatin7(NatEnv *gp, u16 len, u8 *data)
{
    u16 *java_chars = NULL;
    u16 i;
    jstring str_obj = 0;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromLatin7"));

    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            /* xlate from ISO8859-13 char table to Unicode */
            /* Mapping with the look up table that contains the unicode values */
            java_chars[i] = dvb7_lut[data[i]];
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
        if(0 == str_obj)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
        APIFree(java_chars);
    }
     else
    {
        EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromLatin7"));
    return str_obj;
}

/* data : IN : 8 bit Latin9 as per ISO 8859-15 (DVB 15 Baltic Rim Latin Number 9)
   len  : IN : number of characters in input
   gp   : IN : Java context
    Mappings :
    8 characters mapped ...
    0xA4    0x20AC
    0xA6    0x0160
    0xA8    0x0161
    0xB4    0x017D
    0xB8    0x017E
    0xBC    0x0152
    0xBD    0x0153
    0xBE    0x0178
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-15.TXT for mapping of ISO - UNICODE
    See http://www.dvb.org/technology/standards/a038r3.tm1217r14.dEN300468.V1.8.1.pdf

    CQ#267965- DVB Latin-9 support.
*/
static jstring createJavaStringConstantFromLatin9(NatEnv *gp, u16 len, u8 *data)
{
   u16 *java_chars = NULL;
    u16 i;
    jstring str_obj = 0;
    u8  dvb_char;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromLatin9"));
    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            dvb_char = *data++;
            /* xlate from ISO8859-15 char table to Unicode */
            /* Deal with the special cases first */
            if (dvb_char == 0xA4)
            {
                java_chars[i] = MAKE_UNICODE( 0x020, 0x0AC );
            }
            else if (dvb_char == 0xA6)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x060 );
            }
            else if (dvb_char == 0xA8)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x061 );
            }
            else if (dvb_char == 0xB4)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x07D );
            }
            else if (dvb_char == 0xB8)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x07E );
            }
            else if (dvb_char == 0xBC)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x052 );
            }
             else if (dvb_char == 0xBD)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x053 );
            }
              else if (dvb_char == 0xBE)
            {
                java_chars[i] = MAKE_UNICODE( 0x001, 0x078 );
            }
            /* Now deal with the ISO Latin9 - UNICODE Latin9 mapping */
            else
            {
                /* code page 0 for this char */
                java_chars[i] = MAKE_UNICODE( 0x00, dvb_char );
            }
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
        if(0 == str_obj)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
        APIFree(java_chars);
    }
    else
    {
        EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromLatin9"));
    return str_obj;
}

/* data : IN : Unicode data in form
   len  : IN : number of characters in input
   gp   : IN : Java context
*/
static jstring createJavaStringConstantFromLatin4(NatEnv *gp, u16 len, u8 *data)
{
    u16 *java_chars = NULL;
    u16 i = 0;
    jstring str_obj = 0;

    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            java_chars[i] = dvb4_lut[data[i]];
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
        if(0 == str_obj)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
        APIFree(java_chars);
    }
    else
    {
        EPGE_DBG(("APIMalloc failed"));
    }
    return str_obj;
}

/*
    Function: createJavaStringConstantFromThai: Creates 2 byte unicode java string from 1 byte Thai DVB string.
    data : IN : 8 bit Thai as per ISO 8859-11
    len  : IN : number of characters in input
    gp   : IN : Java context
    Mappings :
    86 Thai characters mapped ...
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-11.TXT for mapping of ISO - UNICODE
    Also See http://czyborra.com/charsets/iso8859-11.txt.gz

    CQ:ULive00795593 - DVB Thai support.
*/
static jstring createJavaStringConstantFromThai(NatEnv *gp, u16 len, u8 *data)
{
    u16 *javaChars = NULL;
    u16 i = 0;
    jstring strObj = 0;
    u8 dvbChar = 0;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromThai"));

    if(len == 0)
    {
        strObj = NAT_NEW_STRING_UNICODE(gp, javaChars, len);
    }

    javaChars = (jchar*)APIMalloc(len*2);
    if(javaChars != NULL)
    {
        for (i = 0; i < len; i++)
        {
            dvbChar = *data++;
            if (dvbChar <= 0x7E)
            {
                 javaChars[i] = dvbChar;
            }
            else if (((dvbChar >= 0xA1) && (dvbChar <= 0xDA)) || ((dvbChar >=0xDF) && (dvbChar <= 0xFB)))
            {
                javaChars[i] = MAKE_UNICODE(0x0E, (dvbChar - 0xA0));
            }
            else /* Not a proper iso8859-11 character */
            {
                javaChars[i] = dvbChar;
            }
        }

        strObj = NAT_NEW_STRING_UNICODE(gp, javaChars, len);
        if(0 == strObj)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
        APIFree(javaChars);
    }
    else
    {
        EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromThai"));
    return strObj;
}

/* data : IN : Unicode data in form
   len  : IN : number of characters in input
   gp   : IN : Java context
*/
static jstring createJavaStringConstantFromUnicode(NatEnv *gp, u16 len, u8 *data)
{
    u16 *java_chars = NULL;
    u8  *in_ubp;
    u16 i;
    jstring str_obj = 0;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromUnicode"));
    if(len == 0)
    {
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
    }

    java_chars = (jchar*)APIMalloc(len*2);
    if(java_chars != NULL)
    {
        in_ubp = (u8 *)data;
        for (i = 0; i < len; i++)
        {
            java_chars[i] = MAKE_UNICODE( in_ubp[0], in_ubp[1] );
            in_ubp += 2;
        }
        str_obj = NAT_NEW_STRING_UNICODE(gp, java_chars, len);
        if(0 == str_obj)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
        APIFree(java_chars);
    }
    else
    {
        EPGE_DBG(("APIMalloc failed"));
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromUnicode"));
    return str_obj;
}

/* Create a new Java String object based on the DVB string supplied */
jstring allocateJavaStringFromDVBString(NatEnv *env, u8 *DVB_string)
{
    u16     str_len;
    jstring ret = 0;
    EPGE_ENTRY_DBG(("allocateJavaStringFromDVBString"));

    /* Strip off any DVB Prefix */
    /* Seprating the NULL and prefix logic, because OIG string doesn't contain the NULL char but it contains the prefix char (ULive00630923) */
    APIStrLen(DVB_string, &str_len);

    if (DVB_PREFIX(DVB_string[0]) == DVB_UNICODE_PRE)
    {
        str_len -= 2;    /*  two NULL */
    }
    else
    {
        str_len -= 1;    /* one NULL */
    }
    ret = allocateJavaStringFromDVBStringEx(env, DVB_string, str_len);

	EPGE_EXIT_DBG(("allocateJavaStringFromDVBString"));

	return ret;

}

/* Create a new Java String object based on the DVB string and length supplied */
jstring allocateJavaStringFromDVBStringEx(NatEnv *env, u8 *DVB_string, u16 str_len )
{

    jstring ret = 0;
    UBYTE alternate_dvb_prefix = 0;
    UBYTE bytes_to_skip = 0;
    EPGE_ENTRY_DBG(("allocateJavaStringFromDVBStringEx"));

    /* Strip off any DVB prefix */
   if (DVB_PREFIX(DVB_string[0]) == DVB_8859_EXT_PRE)
    {
        str_len -= 3;    /* 3 bytes of prefix */
    }
    else if (DVB_PREFIX(DVB_string[0]) != 0) /*It removes DVB prefix*/
    {
        str_len -= 1;    /* one byte of prefix */
    }

    /* Convert the DVB string to a Unicode string */
    switch (DVB_PREFIX(DVB_string[0]))
    {
		case DVB_RESERVED_PRE_E:
		{		
			if (OK == CLIENT_GetDVBAlternateCharacterConfig(DVB_RESERVED_PRE_E,&alternate_dvb_prefix,&bytes_to_skip))
			{
				switch (alternate_dvb_prefix)
				{
					case 0:
	                    ret = createJavaStringConstantFromANSI(env, str_len, (u8 *)&DVB_string[bytes_to_skip]);
						break;
					default:
						EPGE_DBG(("Not supported"));
						break;
				}
			}
		}
		break;

        case 0:
            /* ANSI string - no DVB prefix */
            ret = createJavaStringConstantFromANSI(env, str_len, (u8 *)DVB_string);
            break;
        case DVB_ARABIC_PRE:
            ret = createJavaStringConstantFromArabic(env, str_len, (u8 *)&DVB_string[1]);
            break;
        case DVB_HEBREW_PRE:
            ret = createJavaStringConstantFromHebrew(env, str_len, (u8 *)&DVB_string[1]);
            break;
        case DVB_CYRILLIC_PRE:
            ret = createJavaStringConstantFromCyrillic(env, str_len, (u8 *)&DVB_string[1]);
            break;
        case DVB_GREEK_PRE:
            ret = createJavaStringConstantFromGreek(env, str_len, (u8 *)&DVB_string[1]);
            break;
        case DVB_LATIN5_PRE:
            ret = createJavaStringConstantFromLatin5(env, str_len, (u8 *)&DVB_string[1]);
            break;

        case DVB_LATIN7_PRE:    /* CQ#186102 - DVB Latin-7 support. */
            ret = createJavaStringConstantFromLatin7(env, str_len, (u8 *)&DVB_string[1]);
            break;
        case DVB_LATIN9_PRE:
            ret = createJavaStringConstantFromLatin9(env, str_len, (u8 *)&DVB_string[1]);
            break;
        case DVB_THAI_PRE:
            ret = createJavaStringConstantFromThai(env, str_len, (u8 *)&DVB_string[1]);
            break;
        case DVB_UTF8_PRE:
             ret =  allocateJavaStringFromUTF8ByteArray(env, (u8 *)&DVB_string[1]);
             break;

        case DVB_8859_EXT_PRE:
            /* JamesW (27/5/02) Notes:
            8859 extended uses a 16 bit value after the DVB prefix to indicate the table
            from ISO-8859 as follows:
               ISO8859-{5,6,7,8,9} are covered by DVB prefix 0x1 to 0x5
               Extended 8859 is used to get at the following tables:
               10 (Latin 6)
               11 (Thai)
               13 (Latin 7)
               14 (Latin 8)
               15 (Latin 9)
            Currently there is no use for these charsets.
Ref : http://czyborra.com/charsets/iso8859.html */

            if(0x00 == DVB_PREFIX(DVB_string[1]))
            {
                switch (DVB_PREFIX(DVB_string[2]))
                {
                case 0x00:
                    break;
                case DVB_8859_EXT_LATIN1_PRE:	/*ISO/IEC 8859-1 [23] West European*/
                    /* ISO/IEC 8859-1 [23] Unicode Mapping with DVB String is exactly same except that Unicode has codepage 0x00 
                    for all 256 characters as a prefix. Hence it is as good as appending prefix 0x00 to the dvb string to convert it to Latin1 Unicode .
                    So Reusing the createJavaStringConstantFromANSI function itself instead of having Mapping Table & a new function for creating the String Constant*/
                    ret = createJavaStringConstantFromANSI(env, str_len, (u8 *)&DVB_string[3]);
                    break;
                case DVB_8859_EXT_LATIN2_PRE:	/*ISO/IEC 8859-2 [24] East European*/
                    ret = createJavaStringConstantFromLatin2(env, str_len, (u8 *)&DVB_string[3]);
                    break;
                case 0x03:	/*ISO/IEC 8859-3 [25] South European*/
                    break;
                case 0x04:	/*ISO/IEC 8859-4 [26] North and North-East*/
                    ret = createJavaStringConstantFromLatin4(env, str_len, (u8 *)&DVB_string[3]);
                    break;
                case 0x05:	/*ISO/IEC 8859-5 [27] Latin/Cyrillic*/
                    break;
                case 0x06:	/*ISO/IEC 8859-6 [28] Latin/Arabic*/
                    break;
                default:
                    EPGE_ERROR_DBG(("allocateJavaStringFromDVBStringEx => Not a valid Extended ISO 8859 standard prefix: 0x%x 0x%x 0x%x ",DVB_string[0],DVB_string[1],DVB_string[2]));
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("allocateJavaStringFromDVBStringEx => Not a valid Extended ISO 8859 standard prefix "));
            }
            break;

        case DVB_GB2312_PRE:
#ifdef FEATURE_CHARSET_GB2312
	    	ret = createJavaStringConstantFromGB2312(env, (u8 *)DVB_string);
#endif /*FEATURE_CHARSET_GB2312*/
            break;

        case DVB_UNICODE_PRE:
        	        /*str_len = ROUNDUP2(str_len);*/
        	       str_len = (((str_len) + 0x01) & ~0x01);
			str_len>>=1; /*Actual Number of Characters length*/
            ret = createJavaStringConstantFromUnicode(env, str_len, (u8 *)&DVB_string[1]);
            break;
        default:
            break;
    }
    EPGE_EXIT_DBG(("allocateJavaStringFromDVBStringEx"));
    return ret;
}

/*  params : javaArabicString : IN  : Java UNICODE Arabic string (16 bit)
             len              : IN  : number of CHARACTERS in the Java string
             dvbString        : OUT : DVB Arabic string (8 bit)
    return : nill
    Mappings :
    ISO 8859-6      UNICODE
    0x00 - 0x7F     0x0000 - 0x007F
    0xAC            0x060C  (arabic comma)
    0xBB            0x061B  (ARABIC SEMICOLON)
    0xBF            0x061F  (ARABIC QUESTION MARK)
    0xC1 - 0xDA     0x0621 - 0x063A (0xA0 shift)
    0xE0 - 0xF2     0x0640 - 0x0652 (0xA0 shift)
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-6.TXT for mapping of ISO - UNICODE
*/
static i16 convertJavaArabicToDVB(u16 len, jchar *javaArabicString, u8 *dvbString)
{
    u16 i;
    u8  char_byte;
    i16 ret = -1; /* Initialize to error */
    EPGE_ENTRY_DBG(("convertJavaArabicToDVB"));

    if ((dvbString != NULL) && (javaArabicString != NULL))
    {
        *dvbString++ = CHARSET_ARABIC;
        for (i = 0; i < len; i++)
        {
            char_byte = UNICODE_CHARACTER( javaArabicString[i] );
            /* xlate from Unicode to ISO8859-6 char table */
            if (UNICODE_CODEPAGE( javaArabicString[i]) == 0x06 )
            {
                /* Deal with the special cases first */
                /* Char in the UNICODE Arabic storage format code page (6) */
                if (char_byte == 0x0C)
                {
                    *dvbString++ = 0xAC;
                }
                else if (char_byte == 0x1B)
                {
                    *dvbString++ = 0xBB;
                }
                else if (char_byte == 0x1F)
                {
                    *dvbString++ = 0xBF;
                }
                /* Java Unicode 0x2106 - 0x3A06 && 0x4006 - 0x5206 */
                else if ((char_byte >= 0x21) && (char_byte <= 0x3A))
                {
                    *dvbString++ = char_byte + 0xA0;
                }
                else if ((char_byte >= 0x40) && (char_byte <= 0x52))
                {
                    *dvbString++ = char_byte + 0xA0;
                }
                else
                {
                    /* an unknown character in code page 6 */
                    *dvbString++ = char_byte;   /* TODO?? */
                }
            }
#ifdef FEATURE_HANDLING_UNKNOWN_CHAR_CONVERSION_TO_DVB
            else if(UNICODE_CODEPAGE( javaArabicString[i]) == 0x20 )
            {
                if(char_byte == 0x13)
                    *dvbString++ = 0x2D;
                else
                    *dvbString++ = 0x20;
            }
#endif
            else
            {
                /* Character is not in code page 6, treat as ASCII */
                *dvbString++ = char_byte;
            }
        }
        ret = 0; /* return Okay */
    }
    EPGE_EXIT_DBG(("convertJavaArabicToDVBs"));
    return ret;
}

/*  params : javaHebrewString : IN  : Java UNICODE Hebrew string (16 bit)
             len              : IN  : number of CHARACTERS in the Java string
             dvbString        : OUT : DVB Hebrew string (8 bit)
    return : nill
    Mappings :
    ISO 8859-8      UNICODE
    0x00 - 0x7F     0x0000 - 0x007F
    0xA0            0x00A0
    0xA2 - 0xA9     0x00A2 - 0x00A9
    0xAA            0x00D7  (multiply symbol)
    0xAB - 0xAF     0x00AB - 0x00AF
    0xB0 - 0xB9     0x00B0 - 0x00B9
    0xBA            0x00F7  (divide symbol)
    0xBB - 0xBE     0x00BB - 0x00BE
    0xDF            0x2017  (double low line symbol)
    0xE0 - 0xFA     0x05D0 - 0x05EA
    0xFD            0x200E  (LEFT-TO-RIGHT MARK)
    0xFE            0x200F  (RIGHT-TO-LEFT MARK)
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-8.TXT for mapping of ISO - UNICODE
*/
static i16 convertJavaHebrewToDVB(u16 len, jchar *javaHebrewString, u8 *dvbString)
{
    u16 i;
    u8  char_byte;
    i16 ret = -1; /* Initialize to error */
    EPGE_ENTRY_DBG(("convertJavaHebrewToDVB"));
    if ((dvbString != NULL) && (javaHebrewString != NULL))
    {
        *dvbString++ = CHARSET_HEBREW;
        for (i = 0; i < len; i++)
        {
            char_byte = UNICODE_CHARACTER( javaHebrewString[i] );
            /* xlate from Unicode to ISO8859-8 char table */

            /* Java Unicode 0xD005 - 0xEA05 */
            if (UNICODE_CODEPAGE( javaHebrewString[i] ) == 0x05)
            {
                if ((char_byte >= 0xD0) && (char_byte <= 0xEA))
                {
                    *dvbString++ = char_byte + 0x10;
                }
                else
                {
                    /* an unknown character in code page 5 */
                    *dvbString++ = char_byte;   /* TODO?? */
                }
            }
            /* Java Unicode 0x1720, 0x0E20, 0x0F20 */
            else if (UNICODE_CODEPAGE( javaHebrewString[i] ) == 0x20)
            {
                if (char_byte == 0x17)
                {
                    *dvbString++ = 0xDF;
                }
                else if (char_byte == 0x0E)
                {
                    *dvbString++ = 0xFD;
                }
                else if (char_byte == 0x0F)
                {
                    *dvbString++ = 0xFE;
                }
                else if (char_byte == 0xAA)
                {
                    /* character (0xA1) reserved in DVB hebrew table */
                    *dvbString++ = 0xA1;
                }
#ifdef FEATURE_HANDLING_UNKNOWN_CHAR_CONVERSION_TO_DVB
                else if(char_byte == 0x13)
                {
                    *dvbString++ = 0x2D;
                }
#endif
                else
                {
                    /* an unknown character in code page 0x20 */
#ifdef FEATURE_HANDLING_UNKNOWN_CHAR_CONVERSION_TO_DVB
                    *dvbString++ = 0x20;
#else
	                *dvbString++ = char_byte;   /* TODO?? */
#endif
                }
            }
            else if (UNICODE_CODEPAGE( javaHebrewString[i] ) == 0x00/* ASCII */)
            {
                *dvbString++ = char_byte;
            }
            else /* characaters other than Hebrew and ASCII shall be considered as junk */
            {
                *dvbString++ = ANSI_JUNK_CHARACTER; /* display ANSI_JUNK_CHARACTER char instead of junk chars */
            }
        }
        *dvbString++ = '\0';
        ret = 0; /* return Okay */
    }
    EPGE_EXIT_DBG(("convertJavaHebrewToDVB"));
    return ret;
}

/*  params : javaCyrillicString : IN  : Java UNICODE Cyrillic string (16 bit)
             len                : IN  : number of CHARACTERS in the Java string
             dvbString          : OUT : DVB Cyrillic string (8 bit)
    return : nill
    Mappings :
    ISO 8859-5      UNICODE
    0x00 - 0xA0     0x0000 - 0x00A0
    0xA1 - 0xAC     0x0401 - 0x040C
    0xAD            0x00AD
    0xAE - 0xEF     0x040E - 0x044F
    0xF0            0x2116
    0xF1 - 0xFC     0x0451 - 0x45C
    0xFD            0x00A7
    0xFE - 0xFF     0x045E - 0x045F
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-5.TXT for mapping of ISO - UNICODE
*/
static i16 convertJavaCyrillicToDVB(u16 len, jchar *javaCyrillicString, u8 *dvbString)
{
    u16 i;
    u8  char_byte;
    i16 ret = -1; /* Initialize to error */
    EPGE_ENTRY_DBG(("convertJavaCyrillicToDVB"));

    if ((dvbString != NULL) && (javaCyrillicString != NULL))
    {
        *dvbString++ = CHARSET_CYRILLIC;
        for (i = 0; i < len; i++)
        {
            char_byte = UNICODE_CHARACTER( javaCyrillicString[i] );
            if (UNICODE_CODEPAGE( javaCyrillicString[i] ) == 0x04)
            {
                /* Java Unicode 0x0104 - 0x0C04 */
                if ((char_byte >= 0x01) && (char_byte <= 0x0C))
                {
                    *dvbString++ = char_byte + 0xA0;
                }
                /* Java Unicode 0x0E04 - 0x4F04 */
                else if ((char_byte >= 0x0E) && (char_byte <= 0x4F))
                {
                    *dvbString++ = char_byte + 0xA0;
                }
                /* Java Unicode 0x5104 - 0x5C04 */
                else if ((char_byte >= 0x51) && (char_byte <= 0x5C))
                {
                    *dvbString++ = char_byte + 0xA0;
                }
                /* Java Unicode 0x5E04 - 0x5F04 */
                else if ((char_byte >= 0x5E) && (char_byte <= 0x5F))
                {
                    *dvbString++ = char_byte + 0xA0;
                }
                else
                {
                    /* an unknown character in code page 5 */
                    *dvbString++ = char_byte;   /* TODO?? */
                }
            }
            /* Java Unicode 0x1621 */
            else if ((UNICODE_CODEPAGE( javaCyrillicString[i] ) == 0x21) && (char_byte == 0x16))
            {
                *dvbString++ = 0xF0;
            }
            /* Java Unicode 0xA700 */
            else if ((UNICODE_CODEPAGE( javaCyrillicString[i] ) == 0x00) && (char_byte == 0xA7))
            {
                *dvbString++ = 0xFD;
            }
#ifdef FEATURE_HANDLING_UNKNOWN_CHAR_CONVERSION_TO_DVB
            else if(UNICODE_CODEPAGE( javaCyrillicString[i]) == 0x20 )
            {
                if(char_byte == 0x13)
                    *dvbString++ = 0x2D;
                else
                    *dvbString++ = 0x20;
            }
#endif
            else
            {
                /* Character is not in code page 4 or 0x21, treat as ASCII */
                *dvbString++ = char_byte;
            }
        }
        *dvbString++ = '\0';
        ret = 0; /* return Okay */
    }
    EPGE_EXIT_DBG(("convertJavaCyrillicToDVB"));
    return ret;
}

/*  params : javaGreekString    : IN  : Java UNICODE Greek string (16 bit)
             len                : IN  : number of CHARACTERS in the Java string
             dvbString          : OUT : DVB Greek string (8 bit)
    return : nill
    Mappings :
    ISO 8859-7      UNICODE
    0x00 - 0xA0     0x0000 - 0x00A0
    0xA1 - 0xA2     0x2018 - 0x2019
    0xA4............0x20AC
    0xAF            0x2015
    0xB4 - 0xB6     0x0384 - 0x0386
    0xB8 - 0xBA     0x0388 - 0x038A
    0xBC            0x038C
    0xBE - 0xFE     0x038E - 0x03CE
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-7.TXT for mapping of ISO - UNICODE
*/
static i16 convertJavaGreekToDVB(u16 len, jchar *javaGreekString, u8 *dvbString)
{
    u16 i;
    u8  char_byte;
    i16 ret = -1; /* Initialize to error */
    EPGE_ENTRY_DBG(("convertJavaGreekToDVB"));

    if ((dvbString != NULL) && (javaGreekString != NULL))
    {
        *dvbString++ = CHARSET_GREEK;
        for (i = 0; i < len; i++)
        {
            char_byte = UNICODE_CHARACTER( javaGreekString[i] );
            if (UNICODE_CODEPAGE( javaGreekString[i] ) == 0x03)
            {
                /* Java Unicode 0x8403 - 0x8603 */
                if ((char_byte >= 0x84) && (char_byte <= 0x86))
                {
                    *dvbString++ = char_byte + 0x30;
                }
                /* Java Unicode 0x8803 - 0x8A03 */
                else if ((char_byte >= 0x88) && (char_byte <= 0x8A))
                {
                    *dvbString++ = char_byte + 0x30;
                }
                /* Java Unicode 0x8C03 */
                else if (char_byte == 0x8C)
                {
                    *dvbString++ = 0xBC;
                }
                /* Java Unicode 0x8E03 - 0xCE03 */
                else if ((char_byte >= 0x8E) && (char_byte <= 0xCE))
                {
                    *dvbString++ = char_byte + 0x30;
                }
                else
                {
                    /* an unknown character in code page 3 */
                    *dvbString++ = char_byte;   /* TODO?? */
                }
            }
            /* Java Unicode 0x1520, 0x1820, 0x1920, 0xAC20*/
            else if (UNICODE_CODEPAGE( javaGreekString[i] ) == 0x20)
            {
                if (char_byte == 0x15)
                {
                    *dvbString++ = 0xAF;
                }
                else if (char_byte == 0x18)
                {
                    *dvbString++ = 0xA1;
                }
                else if (char_byte == 0x19)
                {
                    *dvbString++ = 0xA2;
                }
               else if (char_byte == 0xAC)
                {
                    *dvbString++ = 0xA4;
                }

                else
                {
                    /* unknown char in code page 0x20 treat as ASCII TODO??? */
                    *dvbString++ = char_byte;
                }
            }
            else
            {
                /* Character is not in code page 3 or 0x20, treat as ASCII */
                *dvbString++ = char_byte;
            }
        }
        *dvbString++ = '\0';
        ret = 0; /* return Okay */
    }
    EPGE_EXIT_DBG(("convertJavaGreekToDVB"));
    return ret;
}

/*  params : javaLatin5String   : IN  : Java UNICODE Latin5 string (16 bit)
             len                : IN  : number of CHARACTERS in the Java string
             dvbString          : OUT : DVB Latin5 string (8 bit)
    return : nill
    Mappings :
    ISO 8859-9      UNICODE
    0x00 - 0xCF     0x0000 - 0x00CF
    0xD0            0x011E
    0xDD            0x0130
    0xDE            0x015E
    0xF0            0x011F
    0xFD            0x0131
    0xFE            0x015F
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-9.TXT for mapping of ISO - UNICODE
*/
static i16 convertJavaLatin5ToDVB(u16 len, jchar *javaLatin5String, u8 *dvbString)
{
    u16 i;
    u8  char_byte;
    i16 ret = -1; /* Initialize to error */
    EPGE_ENTRY_DBG(("convertJavaLatin5ToDVB"));

    if ((dvbString != NULL) && (javaLatin5String != NULL))
    {
        *dvbString++ = CHARSET_LATIN5;
        for (i = 0; i < len; i++)
        {
            char_byte = UNICODE_CHARACTER( javaLatin5String[i] );
            if (UNICODE_CODEPAGE( javaLatin5String[i] ) == 0x01)
            {
                /* Java Unicode page 0x01 chars */
                switch (char_byte)
                {
                    case 0x1E:
                        *dvbString++ = 0xD0;
                        break;
                    case 0x30:
                        *dvbString++ = 0xDD;
                        break;
                    case 0x5E:
                        *dvbString++ = 0xDE;
                        break;
                    case 0x1F:
                        *dvbString++ = 0xF0;
                        break;
                    case 0x31:
                        *dvbString++ = 0xFD;
                        break;
                    case 0x5F:
                        *dvbString++ = 0xFE;
                        break;
                    default:
                        /* an unknown character in code page 1 */
                        *dvbString++ = char_byte;   /* TODO?? */
                        break;
                }
            }
            else
            {
                /* Character is not in code page 1, treat as ASCII */
                *dvbString++ = char_byte;
            }
        }
        *dvbString++ = '\0';
        ret = 0; /* return Okay */
    }
    EPGE_EXIT_DBG(("convertJavaLatin5ToDVB"));
    return ret;
}

/*  params : javaLatin1String   : IN  : Java UNICODE Latin1 string (16 bit)
             len                : IN  : number of CHARACTERS in the Java string
             dvbString          : OUT : DVB Latin1 string (8 bit)
   For Mappings See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-1.TXT of ISO - UNICODE
   The below function is untested
*/
static i16 convertJavaLatin1ToDVB(u16 len, jchar *javaLatin1String, u8 *dvbString)
{
    u16 i;
    i16 ret = -1; /* Initialize to error */
    EPGE_ENTRY_DBG(("convertJavaLatin1ToDVB"));

    if ((dvbString != NULL) && (javaLatin1String != NULL))
    {
        *dvbString++ = CHARSET_LATIN1;
        /* As the code page for all 256 characters in Latin1 is 0x00 itself, we are not checking for 
          code page while mapping */
        for (i = 0; i < len; i++)
        {
            *dvbString++ = UNICODE_CHARACTER(javaLatin1String[i]);
        }
        *dvbString++ = '\0';
        ret = 0; /*return Okay */
    } 
    EPGE_EXIT_DBG(("convertJavaLatin1ToDVB"));
    return ret;
}

/*  params : javaLatin7String   : IN  : Java UNICODE Latin7 string (16 bit)
             len                : IN  : number of CHARACTERS in the Java string
             dvbString          : OUT : DVB Latin7 string (8 bit)
    return : nill
    Mappings :
    56 characters mapped ...
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-13.TXT for mapping of ISO - UNICODE
    See http://www.dvb.org/technology/standards/a038r3.tm1217r14.dEN300468.V1.8.1.pdf

    CQ#186102 - DVB Latin-7 support.
*/
static i16 convertJavaLatin7ToDVB(u16 len, jchar *javaLatin7String, u8 *dvbString)
{
    u16 i;
    u8  unicodepage;
    i16 ret = -1; /* Initialize to error */
    EPGE_ENTRY_DBG(("convertJavaLatin7ToDVB"));

    if ((dvbString != NULL) && (javaLatin7String != NULL))
    {
        *dvbString++ = CHARSET_LATIN7;
        for (i = 0; i < len; i++)
        {
            unicodepage=UNICODE_CODEPAGE( javaLatin7String[i]);

            /* Java Unicode chars */
            if (unicodepage  == 0x00)
            {
                switch (javaLatin7String[i])
                {
                    case 0x00D8	:
                        *dvbString++ = 	0xA8;
                        break;
                    case 0x00C6	:
                        *dvbString++ = 	0xAF;
                        break;
                    case 0x00F8	:
                        *dvbString++ = 	0xB8;
                        break;
                    case 0x00E6	:
                        *dvbString++ = 	0xBF;
                        break;
                    default:
                        /* ASCII mapping, ignoring codepage */
                        *dvbString++ = UNICODE_CHARACTER( javaLatin7String[i] );
                        break;
                }
            }
            else if (unicodepage == 0x20)
            {
                switch (javaLatin7String[i])
                {
                    /* Handling special cases */
                    case 0x201D	:
                        *dvbString++ = 	0xA1;
                        break;
                    case 0x201E	:
                        *dvbString++ = 	0xA5;
                        break;
                    case 0x201C	:
                        *dvbString++ = 	0xB4;
                        break;
                    case 0x2019	:
                        *dvbString++ = 	0xFF;
                        break;
                }
            }
            else if (unicodepage == 0x01)
            {
                switch (javaLatin7String[i])
                {
                case 0x0156	:
                    *dvbString++ = 	0xAA;
                    break;
                case 0x0157	:
                    *dvbString++ = 	0xBA;
                    break;
                case 0x0104	:
                    *dvbString++ = 	0xC0;
                    break;
                case 0x012E	:
                    *dvbString++ = 	0xC1;
                    break;
                case 0x0100	:
                    *dvbString++ = 	0xC2;
                    break;
                case 0x0106	:
                    *dvbString++ = 	0xC3;
                    break;
                case 0x0118	:
                    *dvbString++ = 	0xC6;
                    break;
                case 0x0112	:
                    *dvbString++ = 	0xC7;
                    break;
                case 0x010C	:
                    *dvbString++ = 	0xC8;
                    break;
                case 0x0179	:
                    *dvbString++ = 	0xCA;
                    break;
                case 0x0116	:
                    *dvbString++ = 	0xCB;
                    break;
                case 0x0122	:
                    *dvbString++ = 	0xCC;
                    break;
                case 0x0136	:
                    *dvbString++ = 	0xCD;
                    break;
                case 0x012A	:
                    *dvbString++ = 	0xCE;
                    break;
                case 0x013B	:
                    *dvbString++ = 	0xCF;
                    break;
                case 0x0160	:
                    *dvbString++ = 	0xD0;
                    break;
                case 0x0143	:
                    *dvbString++ = 	0xD1;
                    break;
                case 0x0145	:
                    *dvbString++ = 	0xD2;
                    break;
                case 0x014C	:
                    *dvbString++ = 	0xD4;
                    break;
                case 0x0172	:
                    *dvbString++ = 	0xD8;
                    break;
                case 0x0141	:
                    *dvbString++ = 	0xD9;
                    break;
                case 0x015A	:
                    *dvbString++ = 	0xDA;
                    break;
                case 0x016A	:
                    *dvbString++ = 	0xDB;
                    break;
                case 0x017B	:
                    *dvbString++ = 	0xDD;
                    break;
                case 0x017D	:
                    *dvbString++ = 	0xDE;
                    break;
                case 0x0105	:
                    *dvbString++ = 	0xE0;
                    break;
                case 0x012F	:
                    *dvbString++ = 	0xE1;
                    break;
                case 0x0101	:
                    *dvbString++ = 	0xE2;
                    break;
                case 0x0107	:
                    *dvbString++ = 	0xE3;
                    break;
                case 0x0119	:
                    *dvbString++ = 	0xE6;
                    break;
                case 0x0113	:
                    *dvbString++ = 	0xE7;
                    break;
                case 0x010D	:
                    *dvbString++ = 	0xE8;
                    break;
                case 0x017A	:
                    *dvbString++ = 	0xEA;
                    break;
                case 0x0117	:
                    *dvbString++ = 	0xEB;
                    break;
                case 0x0123	:
                    *dvbString++ = 	0xEC;
                    break;
                case 0x0137	:
                    *dvbString++ = 	0xED;
                    break;
                case 0x012B	:
                    *dvbString++ = 	0xEE;
                    break;
                case 0x013C	:
                    *dvbString++ = 	0xEF;
                    break;
                case 0x0161	:
                    *dvbString++ = 	0xF0;
                    break;
                case 0x0144	:
                    *dvbString++ = 	0xF1;
                    break;
                case 0x0146	:
                    *dvbString++ = 	0xF2;
                    break;
                case 0x014D	:
                    *dvbString++ = 	0xF4;
                    break;
                case 0x0173	:
                    *dvbString++ = 	0xF8;
                    break;
                case 0x0142	:
                    *dvbString++ = 	0xF9;
                    break;
                case 0x015B	:
                    *dvbString++ = 	0xFA;
                    break;
                case 0x016B	:
                    *dvbString++ = 	0xFB;
                    break;
                case 0x017C	:
                    *dvbString++ = 	0xFD;
                    break;
                case 0x017E	:
                    *dvbString++ = 	0xFE;
                    break;
				}
			}
		}
		*dvbString++ = '\0';
        ret = 0; /* return Okay */
	}
    EPGE_EXIT_DBG(("convertJavaLatin7ToDVB"));
	return ret;
}

/*  params : javaLatin9String   : IN  : Java UNICODE Latin9 string (16 bit)
             len                : IN  : number of CHARACTERS in the Java string
             dvbString          : OUT : DVB Latin7 string (8 bit)
    return : nill
    Mappings :
    56 characters mapped ...
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-15.TXT for mapping of ISO - UNICODE
    See http://www.dvb.org/technology/standards/a038r3.tm1217r14.dEN300468.V1.8.1.pdf
    0xA4    0x20AC
    0xA6    0x0160
    0xA8    0x0161
    0xB4    0x017D
    0xB8    0x017E
    0xBC    0x0152
    0xBD    0x0153
    0xBE    0x0178

    CQ#267965 - DVB Latin-9 support.
*/
static i16 convertJavaLatin9ToDVB(u16 len, jchar *javaLatin9String, u8 *dvbString)
{
    u16 i;
    u8  unicodepage;
    i16 ret = -1; /* Initialize to error */
    EPGE_ENTRY_DBG(("convertJavaLatin9ToDVB"));

    if ((dvbString != NULL) && (javaLatin9String != NULL))
    {
        *dvbString++ = CHARSET_LATIN9;
        for (i = 0; i < len; i++)
        {
            unicodepage=UNICODE_CODEPAGE( javaLatin9String[i]);

            /* Java Unicode chars */
            if (unicodepage == 0x01)
            {
                switch (javaLatin9String[i])
                {
                    case 0x017D:
                        *dvbString++ = 0xB4;
                        break;
                    case 0x017E:
                        *dvbString++ = 0xB8;
                        break;
                    case 0x0152:
                        *dvbString++ = 0xBC;
                        break;
                    case 0x0153:
                        *dvbString++ = 0xBD;
                        break;
                    case 0x0178:
                        *dvbString++ = 0xBE;
                        break;
                    case 0x0160:
                        *dvbString++ = 0xA6;
                        break;
                    case 0x0161:
                        *dvbString++ = 0xA8;
                        break;
                }
            }
            else if (unicodepage == 0x20)
            {
                switch (javaLatin9String[i])
                {
                    case 0x20AC:
                        *dvbString++ = 0xA4;
                        break;
                }
            }
            else if (unicodepage == 0x00)
            {
                /* ASCII mapping, ignoring codepage */
                *dvbString++ = UNICODE_CHARACTER( javaLatin9String[i] );

			}
		}
		*dvbString++ = '\0';
        ret = 0; /* return Okay */
	}
    EPGE_EXIT_DBG(("convertJavaLatin9ToDVB"));
	return ret;
}

/*  params : javaThaiString   : IN   : Java UNICODE Thai string (16 bit)
                  len                   : IN  : number of CHARACTERS in the Java string
                  dvbString          : OUT : DVB Thai string (8 bit)
    return : nill
    Mappings :
    87 characters mapped ...
    Including ASCII 87+95 = 182
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-13.TXT for mapping of ISO - UNICODE
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-11.TXT

    CQ#01122630 - DVB Thai support.
*/
static i16 convertJavaThaiToDVB(u16 len, jchar *javaThaiString, u8 *dvbString)
{
    u16 i = (u16)0;
    u8 unicodePage = (u8)0;
    u8 charByte = (u8)0;
    i16 ret = -1; /* Initialize to error */

    EPGE_ENTRY_DBG(("convertJavaThaiToDVB"));

    if ((dvbString != NULL) && (javaThaiString != NULL))
    {
        *dvbString++ = CHARSET_THAI;
        for (i = 0; i < len; i++)
        {
            unicodePage = UNICODE_CODEPAGE(javaThaiString[i]);
            charByte = UNICODE_CHARACTER(javaThaiString[i]);
            if (unicodePage == 0x00)     /* ASCII codepage */
            {
                *dvbString++ = charByte;       /*TODO:Takecare of Display and control characters*/
            }
            else if (unicodePage == 0x0E)   /* THAI codepage */
            {
                /* THAI character */
                if ((charByte >= 0x01 && charByte <= 0x3A) || (charByte >= 0x3F && charByte <= 0x5B))
                {
                    *dvbString++ = charByte + 0xA0;
                }
                else       /* Invalid Character */
                {
                    *dvbString++ = ANSI_JUNK_CHARACTER;
                }

            }
            else     /* Invalid CodePage */
            {
                *dvbString++ = ANSI_JUNK_CHARACTER;
            }
        }

        *dvbString++ = '\0';
        ret = 0; /* return Okay */
    }

    EPGE_EXIT_DBG(("convertJavaThaiToDVB"));
    return ret;

}

#if 0
/* params : javaLatin4String   : IN  : Java UNICODE Latin4 string (16 bit)
    len : IN  : number of CHARACTERS in the Java string
    dvbString : OUT : DVB Latin4 string (8 bit)
    return : nill
    Mappings :
    56 characters mapped ...
    See http://www.unicode.org/Public/MAPPINGS/ISO8859/8859-4.TXT for mapping of ISO - UNICODE
    ULive00690870 - DVB Latin-4 support.

Note:- ULive00690870 Latin-4  supports will work only when the Unicode conversion is used. It may
not work in the case of non-Unicode conversion. If the project needs the non-unicode support also
than we need to check the functionality and the below function can be used for the referance.
*/

static i16 convertJavaLatin4ToDVB(u16 len, jchar *javaLatin4String, u8 *dvbString)
{
    u16 i;
    u8  unicodepage;
    i16 ret = -1; //Initialize to error

    EPGE_ENTRY_DBG(("convertJavaLatin4ToDVB"));

    if ((dvbString != NULL) && (javaLatin4String != NULL))
    {
        *dvbString++ = CHARSET_LATIN4;
        for (i = 0; i < len; i++)
        {
            unicodepage=UNICODE_CODEPAGE( javaLatin4String[i]);

            // Java Unicode chars
            if (unicodepage == 0x00)
            {
                // ASCII mapping, ignoring codepage
                *dvbString++ = UNICODE_CHARACTER( javaLatin4String[i] );
            }
            else if (unicodepage == 0x01)
            {
                /*TODO: (OPTIMIZE_ME) This is inefficient way of doing this. A look table of size 256
                elements of 1byte each should perform better.*/

                switch (javaLatin4String[i])
                {
                    case 0x0104	:
                    *dvbString++ = 0xA1;
                    break;
                    case 0x0138:
                    *dvbString++ = 0xA2;
                    break;
                    case 0x0156:
                    *dvbString++ = 0xA3;
                    break;
                    case 0x0128:
                    *dvbString++ = 0xA5;
                    break;
                    case 0x013B:
                    *dvbString++ = 0xA6;
                    break;
                    case 0x0160:
                    *dvbString++ = 0xA9;
                    break;
                    case 0x0112:
                    *dvbString++ = 0xAA;
                    break;
                    case 0x0122:
                    *dvbString++ = 0xAB;
                    break;
                    case 0x0166:
                    *dvbString++ = 0xAC;
                    break;
                    case 0x017D:
                    *dvbString++ = 0xAE;
                    break;
                    case 0x0105:
                    *dvbString++ = 0xB1;
                    break;
                    case 0x0157:
                    *dvbString++ = 0xB3;
                    break;
                    case 0x0129:
                    *dvbString++ = 0xB5;
                    break;
                    case 0x013C:
                    *dvbString++ = 0xB6;
                    break;
                    case 0x0161:
                    *dvbString++ = 0xB9;
                    break;
                    case 0x0113:
                    *dvbString++ = 0xBA;
                    break;
                    case 0x0123:
                    *dvbString++ = 0xBB;
                    break;
                    case 0x0167:
                    *dvbString++ = 0xBC;
                    break;
                    case 0x014A:
                    *dvbString++ = 0xBD;
                    break;
                    case 0x017E:
                    *dvbString++ = 0xBE;
                    break;
                    case 0x014B:
                    *dvbString++ = 0xBF;
                    break;
                    case 0x0100:
                    *dvbString++ = 0xC0;
                    break;
                    case 0x012E:
                    *dvbString++ = 0xC7;
                    break;
                    case 0x010C:
                    *dvbString++ = 0xC8;
                    break;
                    case 0x0118:
                    *dvbString++ = 0xCA;
                    break;
                    case 0x0116:
                    *dvbString++ = 0xCC;
                    break;
                    case 0x012A:
                    *dvbString++ = 0xCF;
                    break;
                    case 0x0110:
                    *dvbString++ = 0xD0;
                    break;
                    case 0x0145:
                    *dvbString++ = 0xD1;
                    break;
                    case 0x014C:
                    *dvbString++ = 0xD2;
                    break;
                    case 0x0136:
                    *dvbString++ = 0xD3;
                    break;
                    case 0x0172:
                    *dvbString++ = 0xD9;
                    break;
                    case 0x0168:
                    *dvbString++ = 0xDD;
                    break;
                    case 0x016A:
                    *dvbString++ = 0xDE;
                    break;
                    case 0x0101:
                    *dvbString++ = 0xE0;
                    break;
                    case 0x012F:
                    *dvbString++ = 0xE7;
                    break;
                    case 0x010D:
                    *dvbString++ = 0xE8;
                    break;
                    case 0x0119:
                    *dvbString++ = 0xEA;
                    break;
                    case 0x0117:
                    *dvbString++ = 0xEC;
                    break;
                    case 0x012B:
                    *dvbString++ = 0xEF;
                    break;
                    case 0x0111:
                    *dvbString++ = 0xF0;
                    break;
                    case 0x0146:
                    *dvbString++ = 0xF1;
                    break;
                    case 0x014D:
                    *dvbString++ = 0xF2;
                    break;
                    case 0x0137:
                    *dvbString++ = 0xF3;
                    break;
                    case 0x0173:
                    *dvbString++ = 0xF9;
                    break;
                    case 0x0169:
                    *dvbString++ = 0xFD;
                    break;
                    case 0x016B:
                    *dvbString++ = 0xFE;
                    break;
                }
            }
            else if (unicodepage == 0x20)
            {
                switch (javaLatin4String[i])
                {
                    case 0x02DB:
                    *dvbString++ = 0xB2;
                    break;
                    case 0x02C7:
                    *dvbString++ = 0xB7;
                    break;
                    case 0x02D9:
                    *dvbString++ = 0xFF;
                    break;
                }
            }
        }

        *dvbString++ = '\0';
        ret = 0; // return Okay
    }
    EPGE_EXIT_DBG(("convertJavaLatin4ToDVB"));
    return ret;
}
#endif

/*  params : javaUnicodeString  : IN  : Java UNICODE string (16 bit)
             len                : IN  : number of CHARACTERS in the Java string
             dvbString          : OUT : DVB Unicode string (8 bit)
    return : 0 on OK, -1 on error
*/
static i16 convertJavaUnicodeToDVBUnicode(u16 len, jchar *javaUnicodeString, u8 *dvbString)
{
    u16 i = 0;
    u8 char_byte;
    u8 code_page;
    i16 ret = -1;

    EPGE_ENTRY_DBG(("convertJavaUnicodeToDVBUnicode"));

    if ((dvbString != NULL) && (javaUnicodeString != NULL))
    {
        *dvbString++ = CHARSET_UNICODE;
        for (i = 0; i < len; i++)
        {
            code_page = UNICODE_CODEPAGE(javaUnicodeString[i]);
            char_byte = UNICODE_CHARACTER(javaUnicodeString[i]);

            *dvbString++ = code_page;
            *dvbString++ = char_byte;
        }
        *dvbString++ = '\0';
        *dvbString = '\0';

        ret = 0;
    }
    EPGE_EXIT_DBG(("convertJavaUnicodeToDVBUnicode"));
    return ret;
}

/*  params : javaUnicodeString  : IN  : Java UNICODE 8859 string (16 bit)
             len                : IN  : number of CHARACTERS in the Java string
             subset           : IN : the subset of 8859
             dvbString          : OUT : DVB Unicode string (8 bit)
    return : 0 on OK, -1 on error
*/
static i16 convertJava8859ToDVB(u16 len, jchar *javaUnicodeString, u8 *dvbString,
                                                            u8 subset)
{
    u16 i = 0;
    u8 char_byte;
    i16 ret = -1;

    EPGE_ENTRY_DBG(("convertJava8859ToDVB"));

    if ((dvbString != NULL) && (javaUnicodeString != NULL))
    {
        ret = 0;
        *dvbString++ = CHARSET_8859;
        *dvbString++ = 0x00;
        *dvbString++ = subset;

        switch(subset)
        {
            case SUBSET_8859_1: /* This conversion is only applicable for ISO/IEC 8859-1 */
            {
                for (i = 0; i < len; i++)
                {
                    char_byte = UNICODE_CHARACTER(javaUnicodeString[i]);

                    *dvbString++ = char_byte;
                }
                *dvbString = '\0';
                break;
            }
            
            default:
                ret = -1;
                break;
        }
    }
    EPGE_EXIT_DBG(("convertJava8859ToDVB"));
    return ret;
}

/*  params : javaUnicodeString : IN  : Java UNICODE Hebrew string (16 bit)
             dvbCharset       : IN  : DVB character set to map to.
             len              : IN  : number of CHARACTERS in the Java string
             dvbString        : OUT : DVB string (8 bit) with DVB prefix byte & NULL termination
             dvb_max_len      : IN : dvbstring size (OR DVB string (8 bit) excluding DVB prefix byte & NULL termination)
    return : 0 on OK, -1 on error
*/
i16 convertJavaUnicodeToDVB(u16 len, u16 dvbCharset, jchar *javaUnicodeString, u8 *dvbString, u16 dvb_max_len)
{
    i16 ret = 0;   
#ifdef FEATURE_CHARSET_ISO6937_24
    dvbCharset = DVB_PREFIX(dvbCharset);
#endif

    EPGE_ENTRY_DBG(("convertJavaUnicodeToDVB"));
    
    switch (dvbCharset)
    {
        case CHARSET_ANSI:
#ifdef FEATURE_CHARSET_ISO6937_24
            ret = convertJavaStringToISO6937DVB(javaUnicodeString, dvbString);
#else
            ret = convertJavaLatin5ToDVB(len, javaUnicodeString, dvbString);
#endif
            break;            
        case CHARSET_HEBREW:
            ret = convertJavaHebrewToDVB(len, javaUnicodeString, dvbString);
            break;
        case CHARSET_ARABIC:
            ret = convertJavaArabicToDVB(len, javaUnicodeString, dvbString);
            break;
        case CHARSET_CYRILLIC:
            ret = convertJavaCyrillicToDVB(len, javaUnicodeString, dvbString);
            break;
        case CHARSET_GREEK:
            ret = convertJavaGreekToDVB(len, javaUnicodeString, dvbString);
            break;
        case CHARSET_LATIN5:
            ret = convertJavaLatin5ToDVB(len, javaUnicodeString, dvbString);
            break;
        case CHARSET_LATIN7:  /* CQ#186102 - DVB Latin-7 support. */
            ret = convertJavaLatin7ToDVB(len, javaUnicodeString, dvbString);
            break;
        case CHARSET_LATIN9:
            ret = convertJavaLatin9ToDVB(len, javaUnicodeString, dvbString);
            break;
        /*
        case CHARSET_LATIN4:
            ret = convertJavaLatin4ToDVB(len, javaUnicodeString, dvbString);
            break;
        */
        case CHARSET_UNICODE:
            ret = convertJavaUnicodeToDVBUnicode(len, javaUnicodeString, dvbString);
            break;
        case CHARSET_THAI:
            ret = convertJavaThaiToDVB(len, javaUnicodeString, dvbString);
            break;
        case CHARSET_LATIN1:
            ret = convertJavaLatin1ToDVB(len, javaUnicodeString, dvbString);
            break;

#ifdef FEATURE_CHARSET_GB2312
        case CHARSET_GB2312:
            ret = ConvertJavaGB2312ToDVB(len, javaUnicodeString, dvbString, dvb_max_len);
            break;
#endif

        case CHARSET_8859:
            ret = convertJava8859ToDVB(len, javaUnicodeString, dvbString, SUBSET_8859_1);
            break;
            
        default:
            ret = -1;
            break;
    }
    EPGE_EXIT_DBG(("convertJavaUnicodeToDVB"));
    return ret;
}


/*  params : javaArabicString : IN  : Java UNICODE Arabic string (16 bit)
             len              : IN  : number of CHARACTERS in the Java string
             dvbString        : OUT : Core double byte Arabic string (16 bit)
    return : nill
    NOTE : The visual Arabic font used by the iPG is at code page 0xA3. The decision
           to use this code page was made at a time when Unicode had not defined a
           code page for visible Arabic characters and 0xA3 was unused. However, as
           of Unicode 2 there are two new code pages (0xFB50 & 0xFE70) for arabic
           visual forms. Unicode 3 defines code page 0xA3 as "Yi Syllables".
*/

i16 convertJavaArabicToCoreArabic(u16 len, jchar *javaArabicString, u16 *coreArabicString)
{
    USHORT i = 0;
    UBYTE *ptext = NULL;
    UBYTE *pBuffer = NULL;
    USHORT process_len = 0;
    i16 status = 0;

    APPMGR_MODIFY_TEXT_BUFFER_FN PostModifyTextBufferFn = NULL;
    APPMGR_MODIFY_TEXT_BUFFER_FN PreModifyTextBufferFn = NULL;
    EPGE_ENTRY_DBG(("convertJavaArabicToCoreArabic"));

    if ((coreArabicString != NULL) && (javaArabicString != NULL))
    {
        ptext = (UBYTE *)coreArabicString;

        for (i = 0; i < len; i++)
        {
            UBYTE page_byte = UNICODE_CODEPAGE(*javaArabicString );
            UBYTE char_byte = UNICODE_CHARACTER( *javaArabicString );
            /*
             * Convertion of Arabic unicode character sets to DVB character set
             * Preprocessiong functions need DVB coded strings.
             */
            if(page_byte == 0x06)
            {
                switch(char_byte)
                {
                case 0x0C:
                    *ptext++ = 0xAC;
                    break;
                case 0x1B:
                    *ptext++ = 0xBB;
                    break;
                case 0x1F:
                    *ptext++ = 0xBF;
                    break;
                default:
                    /* Java Unicode 0x2106 - 0x3A06 && 0x4006 - 0x5206 */
                    if ((char_byte >= 0x21) && (char_byte <= 0x3A))
                    {
                        *ptext++ = char_byte + 0xA0;
                    }
                    else if ((char_byte >= 0x40) && (char_byte <= 0x52))
                    {
                        *ptext++ = char_byte + 0xA0;
                    }
                    else
                    {
                        /* an unknown character in code page 6 */
                        *ptext++ = char_byte;   /* TODO?? */
                    }
                }
            }
            else if (page_byte == 0x00 /* ASCII */)
            {
                *ptext++ = char_byte;
            }
            else/* characaters other than Arabic and ASCII shall be considered as junk */
            {
                *ptext++ = ANSI_JUNK_CHARACTER;  /* Display '?' charecter */
            }
            javaArabicString++;
        }
        *ptext++ = 0;
    }
    ptext = (UBYTE *)coreArabicString;

    /* Get text modifier function pointers registered by EPG */
    APPMGRGetTextModifiers(CHARSET_ARABIC, &PreModifyTextBufferFn, &PostModifyTextBufferFn); /* For Arabic character set Value is 2 */

    APIStrLen(ptext, &process_len);     /* APIStrLen() returns lenghth including null terminator and DVB prefix */
	process_len = process_len * 2 + 1; /*Addition of 1: Problem with APIStrLen(). Does not include prefix incase of DVB_ARABIC_PRE */
    pBuffer = (UBYTE *) APIMalloc(process_len);

    if(pBuffer == NULL)
    {
        EPGE_ERROR_DBG(("convertJavaArabicToCoreArabic => Memory allocation failed :: raising FD_errNO_MEMORY exception"));
        /* If Memory creation fails, throw exception to Application */
        status = -1; /* Exception will be raised in native function */
    }
    else
    {
        if (PreModifyTextBufferFn)
        {
            /* Pre modification of Arabic string */
            PreModifyTextBufferFn(ptext, pBuffer, process_len, TRUE);
            ptext = pBuffer;
        }

        if (PostModifyTextBufferFn)
        {
            if (((ptext[0] == DVB_UNICODE_PRE) && (ptext[1] || ptext[2])) || ptext[0])
            {
                /* Post modification of Arabic string */
                PostModifyTextBufferFn(ptext, (UBYTE*)coreArabicString, process_len, TRUE); /* BOOLEAN Value for processing right to left*/
                ptext = (UBYTE*)coreArabicString;
            }
            else
            {
                ptext = (UBYTE*)coreArabicString;
                *ptext++ = DVB_UNICODE_PRE;
                *ptext++ = 0;
                *ptext = 0;
            }
        }
        APIFree(pBuffer);
    }
    EPGE_EXIT_DBG(("convertJavaArabicToCoreArabic"));
    return status;
}


/* Scan the supplied string and look for known UNICODE code page.
    return 0 if no (non-ANSI) known code page found.
    This implementation supports Latvian, Lithuanian, Estonian and all other Baltic 
    and Scandinavian Languages under the define FEATURE_BALTIC_SCANDINAVIAN_LANG_SUPPORT.
*/
#ifndef DONOT_USE_FONTENCODING

u16 determineDVBCharset(u16 *string, u16 len)
{
    u16     dvbCharset = CHARSET_ANSI;
    BOOLEAN latin_common_ch_found = FALSE;
    BOOLEAN charset_8859_1_set = FALSE;
    BOOLEAN character_8859_15_found = FALSE;    
    BOOLEAN character_8859_1_found = FALSE;    

    EPGE_ENTRY_DBG(("determineDVBCharset"));

    if (len == 0)
    {
        EPGE_DBG(("determineDVBCharset: length is ZERO"));
        return dvbCharset;
    }

    /* Scan the string to determine the correct DVB string prefix */
    do
    {
        if (UNICODE_CODEPAGE( *string ) != CHARSET_ANSI)
        {
            /* http://stackoverflow.com/questions/1366068/whats-the-complete-range-for-chinese-characters-in-unicode */
            if (((*string >= 0x4E00) && (*string <= 0x9FFF))
                    || ((*string >= 0x3400) && (*string <= 0x4DFF))
                    || ((*string >= 0xF900) && (*string <= 0xFAFF)))
            {
#ifdef FEATURE_CHARSET_GB2312            
                dvbCharset = CHARSET_GB2312;
#else
                dvbCharset = CHARSET_UNICODE; /* Chinese Unicode. http://unicode-table.com/en/ */
#endif              
            }
            else
            {
                /* Found code page that is not CHARSET_ANSI - determine what this string is */
                switch (UNICODE_CODEPAGE( *string ))
                {
                    case 0x06:  /* Arabic */
                        dvbCharset = CHARSET_ARABIC;
                        break;
                    case 0x05:  /* Hebrew */
                        dvbCharset = CHARSET_HEBREW;
                        break;
                    case 0x04:  /* Cyrillic */
                        dvbCharset = CHARSET_CYRILLIC;
                        break;
                    case 0x03:  /* Greek */
                        dvbCharset = CHARSET_GREEK;
                        break;
                    case 0x0E:  /* Thai */
                        dvbCharset = CHARSET_THAI;
                        break;
                    /* CQ#186102 - DVB Latin-7 support. */
                    case 0x20:  /* Latin 7 uses 0x0, 0x01, 0x20 !!! */
                        dvbCharset = CHARSET_LATIN7;
                        break;
                    case 0x01:  /* Latin extended A or B */
                        /*
                            Check if this unicode is a shared one,
                            if so, continue looking for other characters
                            if not, check if it belongs to latin 7 else its latin5
                        */
                        if ( SearchinLut(*string, dvb_common_lut, DVB_LUT_ARRAY_SIZE(dvb_common_lut)) == TRUE )
                        {
                            /* If the unicode is a shared one, check whether it belongs to latin 9 charset.
                                This check has been added to address an usecase wherein a string can 
                                contain both ISO/IEC 8859-1 and ISO/IEC 8859-15 characters. In that 
                                case CHARSET_LATIN9 should be the dvbCharset. */
                            if (SearchinLut(*string, dvb9_lut, DVB_LUT_ARRAY_SIZE(dvb9_lut)) == TRUE)
                            {
                                character_8859_15_found = TRUE;
                            }
                            else
                            {
                                latin_common_ch_found = TRUE;
                            }
                        }
                        else
                        {
#ifndef FEATURE_BALTIC_SCANDINAVIAN_LANG_SUPPORT                        
                            if( SearchinLut(*string, dvb2_lut, DVB_LUT_ARRAY_SIZE(dvb2_lut)) == TRUE )
                            {
                                dvbCharset = CHARSET_LATIN2;
                            }
                            else 
#endif /*FEATURE_BALTIC_SCANDINAVIAN_LANG_SUPPORT*/                            
                            if( SearchinLut(*string, dvb7_lut, DVB_LUT_ARRAY_SIZE(dvb7_lut)) == TRUE )
                            {
                                dvbCharset = CHARSET_LATIN7;
                            }
                            else if (SearchinLut(*string, dvb9_lut, DVB_LUT_ARRAY_SIZE(dvb9_lut)) == TRUE )
                            {
                                character_8859_15_found = TRUE;
                            }
#ifdef FEATURE_BALTIC_SCANDINAVIAN_LANG_SUPPORT 
                            else if( SearchinLut(*string, dvb2_lut, DVB_LUT_ARRAY_SIZE(dvb2_lut)) == TRUE )
                            {
                                dvbCharset = CHARSET_LATIN2;
                            }                             
#endif /*FEATURE_BALTIC_SCANDINAVIAN_LANG_SUPPORT*/
                            else
                            {
                                dvbCharset = CHARSET_LATIN5;
                            }
                        }
                        break;
                    case 0x09: /* Hindi: 0900-097F & Bengali: 0980 - 09FF */
                    case 0x0A: /* Gujarati: 0A80-OAFF */
                    case 0x0B: /* Oriya: 0B00 - 0B7F & Tamil: 0B80-0BFF */
                    case 0x0C: /* Telugu: 0C00 - 0C7F & Kannada: 0C80 - OCFF */
                    case 0x0D: /* Malayalam: 0D00-0D7F */
                        dvbCharset = CHARSET_UNICODE;
                        break;
                    default:
                        EPGE_DBG(("determineDVBCharset: This code is not handled"));
                        break;
                }
            }
        }
        else if (UNICODE_CHARACTER( *string ) > 0x7F) 
        {
            /* Characters from 0x7F to 0xFF are used to reperesent latin characters which come 
                under ISO/IEC 8859-1 and ISO/IEC 8859-15 which cover the western European languages. 
                Hence for these characters CHARSET_8859 charset should be the dvbCharset. */
            charset_8859_1_set = TRUE;
            if (SearchinLut(*string, dvb1_lut, DVB_LUT_ARRAY_SIZE(dvb1_lut)) == TRUE)
            {
                character_8859_1_found = TRUE;
            }            
        }

        string++;
        len--;
    } while ((len>0) && (dvbCharset == CHARSET_ANSI));

    if (((dvbCharset == CHARSET_ANSI) && (latin_common_ch_found == TRUE)) || 
         ((character_8859_15_found == TRUE) && (character_8859_1_found == TRUE)))
    {
        dvbCharset = CHARSET_INVALID; /* Could not determine Proper Char Set */
    }
    else if (dvbCharset == CHARSET_ANSI)
    {
        if ((character_8859_15_found == TRUE) && (charset_8859_1_set == TRUE))
        {
            /* Since ISO/IEC 8859-1 and ISO/IEC 8859-15 are similar(differing in 8 characters),
                if both the characters are present in the string then CHARSET_LATIN9 can be considered 
                as the dvbCharset. */
            dvbCharset = CHARSET_LATIN9;
        }
        else if (charset_8859_1_set == TRUE)
        {
            dvbCharset = CHARSET_8859;
        }
    }

    EPGE_EXIT_DBG(("determineDVBCharset"));
    return dvbCharset;
}

#else

u16 determineDVBCharset(u16 *string, u16 len)
{
    u16     dvbCharset = CHARSET_ANSI;
    EPGE_ENTRY_DBG(("determineDVBCharset"));

    if (len == 0)
    {
        EPGE_DBG(("determineDVBCharset: length is ZERO"));
        return dvbCharset;
    }

    /* Scan the string to determine the correct DVB string prefix */
    do
    {
        if (UNICODE_CODEPAGE( *string ) != CHARSET_ANSI)
        {
            /* http://stackoverflow.com/questions/1366068/whats-the-complete-range-for-chinese-characters-in-unicode */
            if (((*string >= 0x4E00) && (*string <= 0x9FFF))
                    || ((*string >= 0x3400) && (*string <= 0x4DFF))
                    || ((*string >= 0xF900) && (*string <= 0xFAFF)))
            {
#ifdef FEATURE_CHARSET_GB2312            
                dvbCharset = CHARSET_GB2312;
#else
                dvbCharset = CHARSET_UNICODE; /* Chinese Unicode.  http://unicode-table.com/en/ */
#endif                
            }
            else
            {
                /* Found code page that is not CHARSET_ANSI - determine what this string is */
                switch (UNICODE_CODEPAGE( *string ))
                {
                    case 0x06:  /* Arabic */
                        dvbCharset = CHARSET_ARABIC;
                        break;
                    case 0x05:  /* Hebrew */
                        dvbCharset = CHARSET_HEBREW;
                        break;
                    case 0x04:  /* Cyrillic */
                        dvbCharset = CHARSET_CYRILLIC;
                        break;
                    case 0x03:  /* Greek */
                        dvbCharset = CHARSET_GREEK;
                        break;
                    case 0x01:  /* Latin extended A or B */
                        dvbCharset = CHARSET_LATIN5;
                        break;
                    case 0x0E:  /* Thai */
                        dvbCharset = CHARSET_THAI;
                        break;
                 }
            }
        }
        string++;
        len--;
    } while ((len>0) && (dvbCharset == CHARSET_ANSI));

    EPGE_EXIT_DBG(("determineDVBCharset"));
    return dvbCharset;
}
#endif
/****************************************************************************
 *
 *  Function Name : NDS_COMM_ConvertNDSTimeToJavaTime
 *  Description   : Convert an NDS_TIME structure to a Java time value
 *                  (seconds since 1/1/1970).
 *
 *  Arguments     : p_ndsTime   Pointer to an NDS_TIME struct to convert.
 *
 *  Modifies      : Nothing.
 *  Returns       : Java time value.
 *
 ******************************************************************************/
ULONG NDS_COMM_ConvertNDSTimeToJavaTime(NDS_TIME *p_ndsTime)
{
    return (p_ndsTime->mutc + ((ULONG)p_ndsTime->mjd - MJD_01_01_1970) * SECONDS_PER_DAY);
}

/****************************************************************************
 *
 *  Function Name : NDS_COMM_ConvertJavaTimeToNDSTime
 *  Description   : Convert a Java time value to an NDS_TIME structure.
 *
 *  Arguments     : javatime    Java time value.
 *                  p_ndsTime   Pointer to an NDS_TIME struct for result.
 *
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void NDS_COMM_ConvertJavaTimeToNDSTime(ULONG javatime, NDS_TIME *p_ndsTime)
{
    EPGE_ENTRY_DBG(("NDS_COMM_ConvertJavaTimeToNDSTime"));
    p_ndsTime->mjd = (USHORT)(javatime / SECONDS_PER_DAY) + MJD_01_01_1970;
    p_ndsTime->mutc = javatime % SECONDS_PER_DAY;
    EPGE_EXIT_DBG(("NDS_COMM_ConvertJavaTimeToNDSTime"));
}

/*
    returns character type of the dvb_string.
*/
/****************************************************************************
 *
 *  Function Name : determineUnicodePageEx
 *  Description   : returns character type of the dvb_string.
 *
 *  Arguments     : takes DVbString
 *
 *
 *  Modifies      : Nothing.
 *  Returns       : it returns the character value of the string.
 *
 ******************************************************************************/
	UBYTE
   determineUnicodePageEx(UBYTE *string)
   {
		UBYTE dvbCharset = 0;
		UBYTE char_set = DVB_PREFIX(string[0]);
        EPGE_ENTRY_DBG(("determineUnicodePageEx"));

		switch (char_set)
		{
			case CHARSET_CYRILLIC:
			case CHARSET_ARABIC:
			case CHARSET_GREEK:
			case CHARSET_HEBREW:
			case CHARSET_LATIN5:
			case CHARSET_LATIN7:
			case CHARSET_LATIN9:
			case CHARSET_8859:
			case CHARSET_UNICODE:
			case CHARSET_GB2312 :
			case CHARSET_LATIN6:
			case CHARSET_THAI:
			case CHARSET_INDIAN:
			case CHARSET_KOREAN:
			case CHARSET_BIG5_TRADITIONAL_CHINESE:
			case CHARSET_UTF8:
				dvbCharset = char_set;
				break;

		}
        EPGE_EXIT_DBG(("determineUnicodePageEx"));
		return dvbCharset;
  }

/********************************************************************************************
  *
  *  Function Name : convertJavaCyrillicToCoreDoubleByteCyrillic
  *
  *  Description   : Converts the russian Unicode string to core custom unicode(double byte DVB - combination of code page value and DVB character value)
  *                  since bitmap font files are according to DVB.
  *
  *  Arguments     : u16 len IN: length of java String
  *                : jchar *javaString IN: java unicode string array.
  *                : u16 *coreCyrillicString OUT: Custom unicode string for rendering with unified double byte font.
  *  Returns       : OK
  *                : ERROR
  *  NOTE          : If the input string contains characters other than english,Russian it will be replaced by "?"
  ******************************************************************************************/
static i16 convertJavaCyrillicToCoreDoubleByteCyrillic(u16 len, jchar *javaString, u16 *coreCyrillicString)
{
    u16 i = 0;
    u8  charByte = 0, pageByte = 0;
    u8 *temp = (u8 *)coreCyrillicString;
    i16 ret = ERROR;
    EPGE_ENTRY_DBG(("convertJavaCyrillicToCoreDoubleByteCyrillic"));

    if ((coreCyrillicString != NULL) && (javaString != NULL))
    {
        *temp = CHARSET_UNICODE; /* Adding 1 byte DVB unicode prefix */
        ++temp;
        coreCyrillicString = (u16 *)temp;
        for (i = 0; i < len; i++)
        {
            charByte = UNICODE_CHARACTER(javaString[i]);
            pageByte = UNICODE_CODEPAGE(javaString[i]);
            if (pageByte == 0x04)
            {
                if (((charByte >= 0x01) && (charByte <= 0x0C)) || ((charByte >= 0x0E) && (charByte <= 0x4F))
                    || ((charByte >= 0x51) && (charByte <= 0x5C)) || ((charByte >= 0x5E) && (charByte <= 0x5F)))
                {
                    *coreCyrillicString++ = ((charByte + 0xA0) << 8) | 0x04;
                }
                else
                {
                    *coreCyrillicString++ = (charByte << 8) | 0x04;
                }
            }
            else if ((pageByte == 0x21) && (charByte == 0x16))
            {
                *coreCyrillicString++ = 0xF004;
            }
            else if ((pageByte == 0x00) && (charByte == 0xA7))
            {
                *coreCyrillicString++ = 0xFD04;
            }
            else if (pageByte == 0x00) /* ASCII characters */
            {
                *coreCyrillicString++ = (charByte << 8);
            }
            else /*character does not belong to russian and english  */
            {
                *coreCyrillicString++ = UNICODE_JUNK_CHARACTER; /* Non Russian or English characters will result in junk character display as the bitmap font is according to DVB encoding.
                                                                 So instead a  character like '?' are displayed. */
            }
        }
        *coreCyrillicString++ = '\0';
        ret = 0; /* return Okay */
    }
    EPGE_EXIT_DBG(("convertJavaCyrillicToCoreDoubleByteCyrillic"));
    return ret;
}

/********************************************************************************************
  *
  *  Function Name : convertJavaHebrewToCoreDoubleByteHebrew
  *
  *  Description   : Converts the Unicode string with Hebrew and english characters to core custom unicode(double byte DVB - combination of code page value and DVB character value)
  *                  since bitmap font files are according to DVB.
  *
  *  Arguments     : u16 len IN: length of java String
  *                : jchar *javaString IN: java unicode string array.
  *                : u16 *coreHebrewString OUT: Custom unicode string for rendering with unified double byte font.
  *  Returns       : OK
  *                : ERROR
  *  NOTE          : If the input string contains charecters other than English,Hebrew it will be replaced by "?"
  ******************************************************************************************/
static i16 convertJavaHebrewToCoreDoubleByteHebrew(u16 len, jchar *javaString, u16 *coreHebrewString)
{
    u16 i;
    u8  charByte = 0, pageByte = 0;
    u8 *temp = (u8 *)coreHebrewString;
    i16 ret = ERROR;
    EPGE_ENTRY_DBG(("convertJavaHebrewToCoreDoubleByteHebrew"));
    if ((coreHebrewString != NULL) && (javaString != NULL))
    {
        *temp = CHARSET_UNICODE; /* Adding 1 byte DVB unicode prefix */
        ++temp;
        coreHebrewString = (u16 *)temp;
        for (i = 0; i < len; i++)
        {
            charByte = UNICODE_CHARACTER(javaString[i]);
            pageByte =  UNICODE_CODEPAGE(javaString[i]);
            if (pageByte == 0x05)
            {
                if ((charByte >= 0xD0) && (charByte <= 0xEA))
                {
                    *coreHebrewString++ = ((charByte + 0x10) << 8) |0x05; /* adding codepage */
                }
                else
                {
                    *coreHebrewString++ = ((charByte) << 8) |0x05;
                }
            }
            else if (pageByte == 0x20)
            {
                if (charByte == 0x17)
                {
                    *coreHebrewString++ = 0xDF05;
                }
                else if (charByte == 0x0E)
                {
                    *coreHebrewString++ = 0xFD05;
                }
                else if (charByte == 0x0F)
                {
                    *coreHebrewString++ = 0xFE05;
                }
                else
                {
                    *coreHebrewString++ = (charByte << 8);
                }
            }
            else if (pageByte == 0x00)   /* ASCII characters */
            {
                *coreHebrewString++ = (charByte << 8);
            }
            else /*character does not belong to hebrew and english  */
            {
                *coreHebrewString++ = UNICODE_JUNK_CHARACTER; /* Non Hebrew or English characters will result in junk character display as the bitmap font is according to DVB encoding
                                                                 So instead a  character like '?' are displayed. */
            }
        }
        *coreHebrewString++ = '\0';
        ret = 0; /* return Okay */
    }
    EPGE_EXIT_DBG(("convertJavaHebrewToCoreDoubleByteHebrew"));
    return ret;
}

/********************************************************************************************
  *
  *  Function Name : convertJavaHebrewToUnicode
  *
  *  Description   : Converts the Unicode string with Hebrew and english characters to DVB-Unicode String, with unicode prefix.
  *
  *  Arguments     : u16 len IN: length of java String
  *                : jchar *javaString IN: java unicode string array.
  *                : u16 *coreHebrewString OUT: DVB-Unicode string for rendering with generic font engine, like, Panorama font.
  *  Returns       : OK
  *                : ERROR
  ******************************************************************************************/
static i16 convertJavaHebrewToUnicode(u16 len, jchar *javaString, u16 *coreHebrewString)
{
    u16 i;
    u8  charByte = 0, pageByte = 0;
    u8 *temp = (u8 *)coreHebrewString;
    i16 ret = ERROR;
    if ((coreHebrewString != NULL) && (javaString != NULL))
    {
        *temp = (u8)CHARSET_UNICODE; /* Adding 1 byte DVB unicode prefix */
        ++temp;
        coreHebrewString = (u16 *)temp;
        for (i = 0; i < len; i++)
        {
            charByte = UNICODE_CHARACTER(javaString[i]); /* TODO: See if this round about way can be avoided */
            pageByte =  UNICODE_CODEPAGE(javaString[i]);
            *coreHebrewString++ = ((u16)(charByte) << 8) |pageByte;
        }
        *coreHebrewString++ = '\0';
        ret = 0; 
    }
    EPGE_EXIT_DBG(("convertJavaHebrewToUnicode"));
    return ret;
}

/************************************************************************/

/* Convert the supplied Java string into a string that the CORE can render. Note
   that for Arabic & Hebrew, no processing of the string is performed. It is assumed
   that the string is already in the display form.
    params :
        chars : IN : The Java string
        len   : IN : Number of CHARACTERS in the Java string
        encoding : IN : The CORE encoding of the font that will be used in rendering
        considerAutoBiDi : IN : If TRUE  AutoBiDiProcessing flag is considered,use for Graphics text rendering .
                                   FALSE for unicode to DVB conversions.
    modifies :
        tempStringBuffer (global)
    return -1 on error, 0 on OK
*/

int RawJavaStringToCoreString(NatEnv *env, jstring jtext, jchar *chars, u16 len, UBYTE encoding, u32 fontEngineType, BOOLEAN considerAutoBiDi)
{
    i16     rc = -1;    /* default to error      return */
    u8      *dst_ubp;
    u8      *ubOutBufPtr = tempStringBuffer;
    u16     charset;
    EPGE_ENTRY_DBG(("RawJavaStringToCoreString"));

    if (chars==NULL)    /* null source strings (or empty java/lang/String objects) are converted to zero length strings */
    {
        tempStringBuffer[0] = CHARSET_LATIN5;
        tempStringBuffer[1] = '\0';
        rc = 0; /* set good return value */
    } else {
        if (len <= MAX_STRING_BUFFER_SIZE)
        {
            rc = 0; /* set good return value */
            charset = determineDVBCharset(chars, len);
            if (charset != CHARSET_INVALID)
            {
                switch (encoding)
                {
                    case CHARSET_ANSI:
                    case CHARSET_LATIN5:
                    case CHARSET_CYRILLIC:
                    case CHARSET_GREEK:
                    case CHARSET_LATIN7:
                    case CHARSET_LATIN9:
                    case CHARSET_LATIN2:
                    case CHARSET_GB2312: 
                    case CHARSET_LATIN1:
                        rc = convertJavaUnicodeToDVB (len, encoding, chars, ubOutBufPtr, MAX_STRING_BUFFER_SIZE);
                        break;

                    case CHARSET_HEBREW:
                        {
                            BOOLEAN autoReverse = FALSE;
                            /*
                            * Special case for Bidirectional Analysis
                            */
                            if (considerAutoBiDi == TRUE)         /* CQ ULive00683090 */
                            {

                                APPMGRGetAutoBiDiProceeeing(&autoReverse);
                                if(autoReverse && jtext )
                                {
                                    jtext = reverseString(env, encoding, jtext);
                                    chars = NAT_GET_STRING_CHARS(env, jtext);
                                }
                            }

                            if(chars != NULL)
                            {
                                rc = convertJavaUnicodeToDVB (len, encoding, chars, ubOutBufPtr, MAX_STRING_BUFFER_SIZE);

                                if(autoReverse && jtext )
                                {
                                    NAT_RELEASE_STRING_CHARS(env, jtext, chars);
                                }
                            }
                        }


                        break;

                    case CHARSET_UNICODE:
                       /*  The Arabic, Russian , Hebrew doublebyte fonts used in DBS are custom fonts and do not follow Unicode standard. The page byte is according to Unicode but character byte is according to DVB ISO8859 standard. */
                       if ( 
                            (charset == CHARSET_HEBREW) || 
                            (fontEngineType == TYPE_DOUBLE_BYTE_BM_FONT && (charset == CHARSET_ARABIC || charset == CHARSET_HEBREW || charset == CHARSET_CYRILLIC )) /* For BiDi processing here */
                          )
                       {
                           switch(charset)
                           {
                              case CHARSET_ARABIC:
                                rc = convertJavaArabicToCoreArabic(len, chars, (u16 *)ubOutBufPtr);
                                break;

                              case CHARSET_HEBREW:
                                {
                                    BOOLEAN autoReverse  = FALSE;
                                    APPMGRGetAutoBiDiProceeeing(&autoReverse);
                                    if(autoReverse && jtext )
                                    {
                                        jtext = reverseString(env, CHARSET_HEBREW, jtext);
                                        chars = NAT_GET_STRING_CHARS(env, jtext);
                                    }
                                    
                                    if(chars != NULL)
                                    {
                                        if (fontEngineType == TYPE_DOUBLE_BYTE_BM_FONT) /* iApps still use bitmap fonts */
                                        {
                                        rc = convertJavaHebrewToCoreDoubleByteHebrew(len,chars,(u16 *) ubOutBufPtr);
                                        }
                                        else
                                        {
                                            rc = convertJavaHebrewToUnicode(len,chars,(u16 *) ubOutBufPtr);
                                        }

                                        if(autoReverse && jtext )
                                        {
                                            NAT_RELEASE_STRING_CHARS(env, jtext, chars);
                                        }
                                    }
                                }
                                break;

                              case CHARSET_CYRILLIC:
                                rc = convertJavaCyrillicToCoreDoubleByteCyrillic(len,chars,(u16 *) ubOutBufPtr);
                                break;

                              default: /* To avoid  warning */
                                break;
                            }
                        }
                        else
                        {
                            /* ULive00785752 - NDS: STB crashes on entering asset information screen of an asset that has
                            3072 characters[without break] as extended synopsis.*/
                            /* Copy the coverted string till the max allowed string length and truncate the remaining
                            if present else it will result in a crash */
                            if (len > MAX_STRING_BUFFER_SIZE/2)
                            {
                                len = MAX_STRING_BUFFER_SIZE/2;
                            }
                            /* Rendering to a UNICODE font, so just byte swap */
                            dst_ubp = ubOutBufPtr;
                            *dst_ubp++ = CHARSET_UNICODE;

                            do
                            {
                                dst_ubp[1] = UNICODE_CHARACTER( *chars );
                                dst_ubp[0] = UNICODE_CODEPAGE( *chars++ );
                                len--;
                                dst_ubp += 2;
                            } while (len > 0);
                            *dst_ubp++ = 0; /* double null termination for UNICODE strings */
                            *dst_ubp = 0;
                        }
                        break;

                    case CHARSET_ARABIC:
                         /* special case Arbic - the CORE font is a Unicode font */
                        rc = convertJavaUnicodeToDVB (len, encoding, chars, ubOutBufPtr, MAX_STRING_BUFFER_SIZE);   /* CQ ULive00683090 */
                        break;
                }
            }
            else
            {
                 /* Failed to find a known code page, or got ANSI code page */
                if (encoding == CHARSET_UNICODE)
                {
                    /* ULive00785752 - NDS: STB crashes on entering asset information screen of an asset that has
                    3072 characters[without break] as extended synopsis.*/
                    /* Copy the coverted string till the max allowed string length and truncate the remaining
                    if present else it will result in a crash */
                    if (len > MAX_STRING_BUFFER_SIZE/2)
                    {
                        len = MAX_STRING_BUFFER_SIZE/2;
                    }
                    /* Rendering to a UNICODE font, so just byte swap */
                    dst_ubp = ubOutBufPtr;
                    *dst_ubp++ = CHARSET_UNICODE;

                    do
                    {
                        dst_ubp[1] = UNICODE_CHARACTER( *chars );
                        dst_ubp[0] = UNICODE_CODEPAGE( *chars++ );
                        len--;
                        dst_ubp += 2;
                    } while (len > 0);
                    *dst_ubp++ = 0; /* double null termination for UNICODE strings */
                    *dst_ubp = 0;
                }
                else if((encoding == CHARSET_LATIN2) || (encoding == CHARSET_LATIN7) || (encoding == CHARSET_ANSI) || (encoding == CHARSET_LATIN5) || (encoding == CHARSET_LATIN1))
                {
                    rc = convertJavaUnicodeToDVB (len, encoding, chars, ubOutBufPtr, MAX_STRING_BUFFER_SIZE);
                }
                else
                {
                    /* treat as an ANSI string - just collapse */
                    do
                    {
                        *ubOutBufPtr++ = UNICODE_CHARACTER( *chars++ );
                        len--;
                    } while ( len > 0 );
                    *ubOutBufPtr++ = 0;
                }
            }
        }
    }
    EPGE_EXIT_DBG(("RawJavaStringToCoreString"));
    return (int)rc;
}

#ifdef FEATURE_CHARSET_GB2312

/* data : IN : GB2312 data
   gp   : IN : Java context
*/
static jstring createJavaStringConstantFromGB2312(NatEnv *gp, u8 *data)
{
    STATUS status;
    jstring str_obj  = 0;
    u8 *tmpUnicodeBuff;
    USHORT dvb_gb2312_len;
    USHORT unicode_strlen;
    EPGE_ENTRY_DBG(("createJavaStringConstantFromGB2312"));

    status = NDS_COMM_GetStringLength((const UBYTE*)data, &dvb_gb2312_len);
    if(status == OK)
    {
        /* For safety, assume the Unicode buffer will be twice as large as the GB2312
        buffer. For GB2312 strings that only contain ASCII (8 bit characters) this
        is a good assumption. However, for double byte GB2312 this can be a waste.
        The alternative would be to scan the GB string (...s...l...o...w...)  */

        tmpUnicodeBuff = PDalloc((u32)((dvb_gb2312_len*2)+2));
        if (tmpUnicodeBuff != NULL)
        {
            memset(tmpUnicodeBuff, 0, (u32)((dvb_gb2312_len*2)+2));
            ConvertGB2312ToUnicode(data, dvb_gb2312_len, tmpUnicodeBuff);

            /* Length could be changed after Conversion from GB312 to Unicode Lengh is calculated again for Unicode */
            status = NDS_COMM_GetStringLength((const UBYTE*)tmpUnicodeBuff, &unicode_strlen);
            if(status == OK)
            {
                /* CQ:ULive01462788
                 * @ Chinese DVB format contains 1 byte for English(ASCII - 1 byte, Chinese English - 2 bytes)
                 *   and 2 bytes for CHI
                 * @ NDS_COMM_GetStringLength() returns unicode_strlen in bytes. To get the
                 *   character count, processing it like unicode_strlen >> 1 (divided by 2) which
                 *   excluds DVB UNICODE prefix not appended in Java unicode.
                 * @ GB2312 -> UNICODE tranlation creates a DVB prefixed unicode string, but
                 *   createJavaStringConstantFromUnicode expects a "raw" Unicode string, so work from offset 1
                 */
                str_obj = createJavaStringConstantFromUnicode(gp, (u16)(unicode_strlen>>1), &tmpUnicodeBuff[1]);
            }
            PDfree(tmpUnicodeBuff);
        }
    }
    EPGE_EXIT_DBG(("createJavaStringConstantFromGB2312"));
    return str_obj;
}

#endif /*FEATURE_CHARSET_GB2312*/

/********************************************************************************************
  *
  *  Function Name : NDS_COMM_GetStringLength
  *
  *  Description   : Get the length of DVB / Non DVB string.
  *
  *	 	 			 NOTE: This length includes the DVB prefix, but excludes Null Terminator.
  *
  *  Arguments	   : const UBYTE* string IN:  String for which length is required
  * 				 USHORT* length 	 OUT: length of the string.
  *
  *  Returns	   : OK
  * 				 ERROR;
  *
  ******************************************************************************************/

 STATUS NDS_COMM_GetStringLength(const UBYTE* string, USHORT* length)
 {
	 STATUS status = ERROR;
     EPGE_ENTRY_DBG(("NDS_COMM_GetStringLength"));

	 status = APIStrLen((const UBYTE*)string, length);

	 if (DVB_PREFIX(string[0]) == DVB_UNICODE_PRE)
	 {
		 (*length) -= 2;	/*two NULL's */
	 }
	 else
	 {
		 (*length) -= 1;	/* one NULL */
	 }
     EPGE_EXIT_DBG(("NDS_COMM_GetStringLength"));

	 return status;
 }
/********************************************************************************************
  *
  *  Function Name : allocateJavaStringFromUTF8ByteArray
  *
  *  Description   : Allocate a java string (Unicode) object from a UTF-8 byte array
  *
  *  Arguments     : u8* UTF8String IN:  UTF-8 Byte array.
  *  Returns       : Java string object.
  *
  ******************************************************************************************/

jstring allocateJavaStringFromUTF8ByteArray(NatEnv *env, u8 *UTF8String)
{
    u16  javaStringLen = 0;
    u16  UTF8StringLen = 0;
    jchar *javaChars =NULL;
    jstring ret = 0;
	i32 maxSize = 0;

	EPGE_ENTRY_DBG(("allocateJavaStringFromUTF8ByteArray"));
	if(UTF8String == NULL)
	{
		return ret;
	}
    APIStrLen(UTF8String ,&UTF8StringLen);

	maxSize = UTF8StringLen * sizeof(jchar);
	if(maxSize > MAX_STRING_BUFFER_SIZE)
    {
		javaChars =  (jchar*)APIMalloc(maxSize); /*This includes null terminator also.*/
    }
	else
	{
		javaChars = (jchar *)tempStringBuffer;
	}
    UTF8StringLen--; /* APIStrLen() includes null terminator */
    if (javaChars != NULL)
    {
		NDS_COM_convertUTF8StringArrayToJavaString(UTF8String, UTF8StringLen, (u16 *)javaChars, &javaStringLen);
        ret = NAT_NEW_STRING_UNICODE(env, javaChars, javaStringLen);
        if(0 == ret)
        {
            EPGE_DBG(("failed to create new string obj"));
        }
		if(maxSize > MAX_STRING_BUFFER_SIZE)
		{
            APIFree(javaChars);
        }
    }
    else
    {
        EPGE_DBG(("APIMalloc failed"));
    }

    return ret;
}

/********************************************************************************************
  *
  *  Function Name : NDS_COM_convertUTF8StringArrayToJavaString
  *
  *  Description   : Converts a UTF-8 string byte array into unicode string.
  *
  *  Arguments     : u8* UTF8String IN:  UTF-8 String array.
  *                : u32 UTF8StringLen IN: Length of the byte array.
  *                : u16 *javaString OUT: Unicode java string.
  *                : u16 *javaStringLen OUT: Length of the converted unicode string
  *  Returns       : OK
  *                  ERROR
  *
  ******************************************************************************************/

STATUS NDS_COM_convertUTF8StringArrayToJavaString(u8 *UTF8String,u32 UTF8StringLen ,u16 *javaString, u16 *javaStringLen)
{
    u16 character = 0;
    i16 rc = ERROR; /* return failed */
    if((UTF8String == NULL) || (UTF8StringLen == 0) || (javaStringLen == NULL))
    {
        return rc;
    }
    *javaStringLen = 0;
    rc = OK;
    while( UTF8StringLen != 0 )
    {
        character = 0;
        if ( ( UTF8String[0] & (~ONE_OCTET_MASK) ) == ONE_OCTET_BASE )
        {
            /* One byte */
            character = (USHORT)((*UTF8String++) & ONE_OCTET_MASK );
            UTF8StringLen--;
        } else {
            if ( ( UTF8String[0] & (~TWO_OCTET_MASK) ) == TWO_OCTET_BASE )
            {
                /* Two byte encoding  */
                if ( UTF8StringLen < 2 )
                {
                    rc = ERROR;
                    break;
                }
                if ( ( UTF8String[1] & (~CONTINUING_OCTET_MASK) ) != CONTINUING_OCTET_BASE )
                {
                    UTF8String += 2; /* Skip this invalid character */
                    UTF8StringLen -= 2;
                    (*javaStringLen)++;
                    *javaString++ = CHAR_INVALID_REPLACEMENT;
                    continue;
                }

                character = (USHORT)(((*UTF8String++) & TWO_OCTET_MASK ) << 6 );
                character|= (USHORT)(((*UTF8String++) & CONTINUING_OCTET_MASK ));
                UTF8StringLen-=2;

            } else {
                if ( ( UTF8String[0] & (~THREE_OCTET_MASK) ) == THREE_OCTET_BASE )
                {
                    /* Three byte encoding  */
                    if ( UTF8StringLen < 3 )
                    {
                        rc = ERROR;
                        break;
                    }
                    if (( ( UTF8String[2] & (~CONTINUING_OCTET_MASK) ) != CONTINUING_OCTET_BASE ) || ( ( UTF8String[1] & (~CONTINUING_OCTET_MASK) ) != CONTINUING_OCTET_BASE ))
                    {
                        UTF8StringLen -= 3; /* Skip invalid character */
                        UTF8String += 3;
                        (*javaStringLen)++;
                        *javaString++ = CHAR_INVALID_REPLACEMENT;
                        continue;
                    }

                    character = (USHORT)(((*UTF8String++) & THREE_OCTET_MASK ) << 12 );
                    character|= (USHORT)(((*UTF8String++) & CONTINUING_OCTET_MASK ) << 6 );
                    character|= (USHORT)(((*UTF8String++) & CONTINUING_OCTET_MASK ));
                    UTF8StringLen-=3;

                    if(character == 0xFEFF)
                    {
                        /* Found ByteOrderMark (BOM) for this UTF-8 String.
                           Skipping this to avoid any failure in finding character glyph.
                         */
                        continue;
                    }

                } else {
                    /* Illegal encoding */
                    rc = ERROR;
                    break;
                }
            }
        }
        /* Got a new character */
        (*javaStringLen)++;
        if(javaString != NULL)
        {
            *javaString++ = character;
        }
    }
    if(javaString != NULL)
    {
        *javaString++ = '\0';
    }
    return rc;
}

/********************************************************************************************
  *
  *  Function Name : ConvertJavaStringToUTF8ByteArray
  *
  *  Description   : Convetrs a UTF-8 string byte array into unicode string.
  *
  *  Arguments     : u16 * javaString IN:  Java string
  *                       : u16 UTF8String IN: Length of the java string.
  *                       : u32  *UTF8ByteArrayLen OUT:(Optional) Length of the converted UTF8 byte array including null termination in bytes..
  *                                                         Pass NULL if length not required.
  *  Modifies         : tempStringBuffer (Global variable): Caller should create a copy if required.
  *  Returns       : OK
  *                  ERROR
  *
  ******************************************************************************************/
STATUS ConvertJavaStringToUTF8ByteArray( u16 *javaString, u16 javaStringLen , u32 *UTF8ByteArrayLen)
{
    STATUS status = ERROR;
    u32 tempUTF8Len = 0;

     EPGE_ENTRY_DBG(("ConvertJavaStringToUTF8ByteArray"));
    if ((javaString == NULL) || (javaStringLen == 0))
    {
         EPGE_DBG(("ConvertJavaStringToUTF8ByteArray: Illegal input parameters."));
        return status;
    }

    while (javaStringLen != 0)
    {
        if (tempUTF8Len >= (MAX_STRING_BUFFER_SIZE - 3)) /* tempStringBuffer overflow */
        {
            break;
        }
        if (*javaString <= 0x007F)   /*Javastring characters in  range (U+0000 to U+007F) are encoded in one byte and compatible with ASCII */
        {
            tempStringBuffer[tempUTF8Len++] = (u8)(*javaString);
        }
        else if (*javaString <= 0x07FF)  /*Javastring characters in range (U+0080 to U+07FF)  are  encoded in  two bytes */
        {
            tempStringBuffer[tempUTF8Len++] = (u8)(((*javaString) >> 6) | TWO_OCTET_BASE);
            tempStringBuffer[tempUTF8Len++] = (u8)(((*javaString) & CONTINUING_OCTET_MASK) | CONTINUING_OCTET_BASE);
        }
        else    /*Javastring characters in range (U+0800 to U+FFFF)  are encoded in  three bytes */
        {
            tempStringBuffer[tempUTF8Len++] = (u8)(((*javaString) >> 12) | THREE_OCTET_BASE);
            tempStringBuffer[tempUTF8Len++] = (u8)((((*javaString) >> 6)& CONTINUING_OCTET_MASK) | CONTINUING_OCTET_BASE);
            tempStringBuffer[tempUTF8Len++] = (u8)(((*javaString) & CONTINUING_OCTET_MASK) | CONTINUING_OCTET_BASE);
        }
        ++javaString;
        --javaStringLen;
    }

    tempStringBuffer[tempUTF8Len++] = (u8)0x00; /* NULL termination */
    status = OK;

    if (UTF8ByteArrayLen != NULL)
    {
        *UTF8ByteArrayLen = tempUTF8Len;
    }

    EPGE_EXIT_DBG(("ConvertJavaStringToUTF8ByteArray"));
    return status;
}

/*****************************************************************************
*
* Function Name :   reverseString
* Description   :   Reverses the string
*
* Parameters    :   env        : Environment pointer
*                   charset    : To identify Character set
*                   src        : The source string to be reversed
* Changes       :
* Returns       :   Reversed String
*
*****************************************************************************/
jstring reverseString(void *env, int charset, jstring src)
{
    APPMGR_MODIFY_TEXT_BUFFER_FN pfPreModify = NULL;
    APPMGR_MODIFY_TEXT_BUFFER_FN pfPostModify = NULL;
    STATUS  status;
    u8      *srcDVBString;
    u8      *dstDVBString;
    jstring ret = 0;
    jchar   *java_chars = NULL;
    u16     java_len = 0;
    i16     error;

    status =  APPMGRGetTextModifiers((UBYTE)charset,
                                     &pfPreModify,
                                     &pfPostModify);
    if ((status == OK) && ((pfPreModify != NULL) || (pfPostModify != NULL)))
    {
        java_chars = NAT_GET_STRING_CHARS(env, src);
        if(java_chars != 0)
        {
            /* Convert Java string -> DVB string */
            java_len = NAT_GET_STRING_LEN(env, src) + 1;   /* Hebrew text reversal algo. requires O/P string
                                                       be 1 char larger than I/P!! */

            /* java_len is the number of characters in the Java string, i.e. byte count is
               java_len * 2 + 2 (for double null termination) */
            srcDVBString = PDalloc(((u32)java_len + 2));  /* DVB string is single byte (1 char = 1 byte).
                                                      Add 2 for DVB prefix (1 byte) & terminator (1 byte) */
            dstDVBString = PDalloc(((u32)java_len + 2));  /* dest is same length as src, +1 because reversal
                                                      code requires dest len to be > src len */
            if ((srcDVBString != NULL) && (dstDVBString != NULL))
            {
                /* Although the dest buffer has to be larger than the src buffer for the reversal code, the
                   length supplied to convertJavaUnicodeToDVB has to be correct, otherwise we get spurious
                   characters in the DVB string, so subtract 1 here. Yuck! */
                error = convertJavaUnicodeToDVB((u16)(java_len-1), (u16)charset, java_chars, srcDVBString, (java_len-1));
                if (error==0)
                {
                    /* Do the reversal */
                    pfPostModify ((UBYTE *)srcDVBString,     /* src */
                                  (UBYTE *)dstDVBString,     /* dest */
                                  (USHORT)(java_len+2),       /* size of dest buffer */
                                  TRUE              /* RTL */
                                 );
                    /* Convert reversed DVB string back to Java Unicode */
                    ret = allocateJavaStringFromDVBString(env, dstDVBString);
                }
                PDfree(srcDVBString);
                PDfree(dstDVBString);
            }
            else
            {
                /* If one of the two allocatoins fails, make sure that we free which-ever was allocated */
                if(srcDVBString)
                {
                    PDfree(srcDVBString);
                }
                else if(dstDVBString)
                {
                    PDfree(dstDVBString);
                }
            }
            NAT_RELEASE_STRING_CHARS(env, src, java_chars);
        }
    }
    return ret;
}
