/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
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
*  File Name           :  com_nds.h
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
*  $Revision:   1.4  $$Author:   WilsonJ  $$Date:   May 31 2002 11:06:10  $
*
******************************************************************************/
#include"dc_utils/natdata.h"

extern TAG			    g_javaCurrentOSDArea;
extern UBYTE		    g_javaCurrentGraphicColour;
extern TAG              gMicrochaiFGArea;
extern TAG              gMicrochaiBGArea;
extern unsigned char    *gFDRUrl;
extern unsigned char    *gAppName;

#define CHARSET_INVALID             0xFFFF

/* UTF-8 to Unicode conversion */
#define ONE_OCTET_BASE          0x00    /* 0xxxxxxx */
#define ONE_OCTET_MASK          0x7F    /* x1111111 */
#define CONTINUING_OCTET_BASE   0x80    /* 10xxxxxx */
#define CONTINUING_OCTET_MASK   0x3F    /* 00111111 */
#define TWO_OCTET_BASE          0xC0    /* 110xxxxx */
#define TWO_OCTET_MASK          0x1F    /* 00011111 */
#define THREE_OCTET_BASE        0xE0    /* 1110xxxx */
#define THREE_OCTET_MASK        0x0F    /* 00001111 */

/*#ifndef FEATURE_STANDARD_JNI
#define NatEnv void
#endif*/

jstring allocateJavaStringFromDVBString(NatEnv *env, u8 *DVB_string);
jstring allocateJavaStringFromDVBStringEx(NatEnv *env, u8 *DVB_string,u16 len);

/* CQ00890490 -In convertJavaUnicodeToDVB() we make a call to the corresponding api based on the charset,
* in which the length is not considered for DVB string with DVB prefix byte(1 byte) & NULL termination(2 byte for unicode and 1 byte for others).
* So the caller should allocate 3 extra bytes for dvbString.and no need to add null termination byte for max_len.
*/
i16 convertJavaUnicodeToDVB(u16 len, u16 dvbCharset, jchar *javaUnicodeString, u8 *dvbString, u16 dvb_max_len);
i16 convertJavaArabicToCoreArabic(u16 len, jchar *javaArabicString, u16 *coreArabicString);
u16 determineDVBCharset(u16 *string, u16 len);
UBYTE determineUnicodePageEx(UBYTE *string);

/*****************************************************************************
*
* Function Name :   reverseString
* Description   :   Reverses the string
*
* Parameters    :   env		   : Environment pointer
*                   charset    : To identify Character set
*                   src        : The source string to be reversed
* Changes       :
* Returns       :   Reversed String
*
*****************************************************************************/
jstring reverseString(void *env, int charset, jstring src);

int RawJavaStringToCoreString(NatEnv *env, jstring jtext, jchar *chars, u16 len, UBYTE encoding, u32 fontEngineType, BOOLEAN considerAutoBiDi);
STATUS NDS_COM_convertUTF8StringArrayToJavaString(u8 *UTF8String,u32 UTF8StringLen ,u16 *javaString, u16 *javaStringLen);
jstring allocateJavaStringFromUTF8ByteArray(NatEnv *env, u8 *UTF8String);
STATUS ConvertJavaStringToUTF8ByteArray( u16 *javaString, u16 javaStringLen ,u32 *UTF8ByteArrayLen);
int CollapseJavaStringToANSI( NatEnv *env, jstring javaString );
