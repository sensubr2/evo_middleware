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
*  File Name           : hdiusrio.h
*  Author              : A.R.Isaac
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   hoonlee  $$Date:   Jul 08 2008 14:29:42  $
*
******************************************************************************/

#ifndef _HDIUSRIO_H
#define _HDIUSRIO_H

#ifndef DEVICE_H
#include "device.h"
#endif

/* digit descp */
typedef struct digit_descp
{
    BOOLEAN SEGMENT_A;
    BOOLEAN SEGMENT_B;
    BOOLEAN SEGMENT_C;
    BOOLEAN SEGMENT_D;
    BOOLEAN SEGMENT_E;
    BOOLEAN SEGMENT_F;
    BOOLEAN SEGMENT_G;
    BOOLEAN DECIMAL_POINT;
} DIGIT_DESCP;


/* led type */
typedef enum led_type
{
    COMMAND_LED    = 0,
    STANDBY_LED    = 1,
    MAIL_LED       = 2,
    ALARM_LED      = 3,
    RECORD_LED     = 4,
    PLAY_LED       = 5,
    ONLINE_LED     = 6,
    FASTFORWARD_LED = 7,
    REWIND_LED     = 8,
    PRIVATE_LED_0  = 9,
    PRIVATE_LED_1  = 10,
    PRIVATE_LED_2  = 11,
    PRIVATE_LED_3  = 12,
    PRIVATE_LED_4  = 13,
    PRIVATE_LED_5  = 14,
    PRIVATE_LED_6  = 15,
    PRIVATE_LED_7  = 16,
    PRIVATE_LED_8  = 17,
    PRIVATE_LED_9  = 18,
    PRIVATE_LED_10 = 19,
    PRIVATE_LED_11 = 20
} LED_TYPE;


/* digit number */
typedef enum digit_number
{
    DIGIT_0  = 0,
    DIGIT_1  = 1,
    DIGIT_2  = 2,
    DIGIT_3  = 3
} DIGIT_NUMBER;

typedef enum hdi_led_pattern
{
    HDI_LED_POWERING_UP = 1,
    HDI_LED_POWER_ON = 2,
    HDI_LED_POWERING_DOWN = 3,
    HDI_LED_POWER_OFF = 4,
    HDI_LED_PLAY = 5,
    HDI_LED_STOP = 6,
    HDI_LED_PAUSE = 7,
    HDI_LED_SLOW_FWD = 8,
    HDI_LED_SLOW_RWD = 9,
    HDI_LED_RECORD = 10,
    HDI_LED_FAST_FWD1 = 11,
    HDI_LED_FAST_FWD2 = 12,
    HDI_LED_FAST_FWD3 = 13,
    HDI_LED_FAST_FWD4 = 14,
    HDI_LED_REWIND1 = 15,
    HDI_LED_REWIND2 = 16,
    HDI_LED_REWIND3 = 17,
    HDI_LED_REWIND4 = 18,
    HDI_LED_THERMAL_SHUT = 19
}HDI_LED_PATTERN;

typedef enum remote_command
{
    STOP        = 0,
    ON          = 1,
    OFF         = 2,
    RECORD      = 3
} REMOTE_COMMAND;

typedef enum hdi_charset
{
    CHARSET_ISO_8859_1  = 0x00000001,   /* Latin-1, West European */
    CHARSET_ISO_8859_2  = 0x00000002,   /* Latin-2, East European */
    CHARSET_ISO_8859_3  = 0x00000004,   /* Latin-3, South European */
    CHARSET_ISO_8859_4  = 0x00000008,   /* Latin-4, Baltic */
    CHARSET_ISO_8859_5  = 0x00000010,   /* Cyrillic */
    CHARSET_ISO_8859_6  = 0x00000020,   /* Arabic */
    CHARSET_ISO_8859_7  = 0x00000040,   /* Greek */
    CHARSET_ISO_8859_8  = 0x00000080,   /* Hebrew */
    CHARSET_ISO_8859_9  = 0x00000100,   /* Latin-5, Turkish */
    CHARSET_ISO_8859_10 = 0x00000200,   /* Latin-6, Nordic */
    CHARSET_ISO_8859_11 = 0x00000400,   /* Thai */
    CHARSET_ISO_8859_12 = 0x00000800,
    CHARSET_ISO_8859_13 = 0x00001000,   /* Latin-7, Baltic */
    CHARSET_ISO_8859_14 = 0x00002000,   /* Latin-8, Celtic */
    CHARSET_ISO_8859_15 = 0x00004000,   /* Latin-9, West European, Euro */
    CHARSET_USER_DEFINE = 0x80000000    /* User defined character set*/
} HDI_CHARSET;


typedef struct fp_text
{
   HDI_CHARSET charset;
   UBYTE charset_index;  /*only valid when charset is CHARSET_USER_DEFINE */
   UBYTE row;
   UBYTE offset;
   UBYTE length;         /* length of the text */
   UBYTE *text_p;        /* This need not be a null terminated string. */
}FP_TEXT;

extern HDI_STATUS CORESetSupportedIRUnits (UBYTE num_supported_ir);
extern HDI_STATUS HDISetLEDRingBehaviour(HDI_LED_PATTERN led_pattern,
                                         UBYTE intensity_level);
extern HDI_STATUS HDISetKeyRepeatPeriod (UBYTE hold_time,
                                         UBYTE repeat_period);
extern HDI_STATUS HDIActivateFrontPanelLED (LED_TYPE led,
                                            BOOLEAN  state);
extern HDI_STATUS HDIActivateFrontPanelLEDEx (LED_TYPE led,
                                        BOOLEAN  state,
                                        unsigned int color);
extern HDI_STATUS HDIActivateAutoCommandIndicator (BOOLEAN command_state);
extern HDI_STATUS HDIActivateSevenSegmentDigit (DIGIT_NUMBER digit,
                                                DIGIT_DESCP  descriptor);
extern HDI_STATUS HDIGenerateTone (UBYTE duration);
extern HDI_STATUS HDIActivateAutoTone (BOOLEAN tone_state);
extern HDI_STATUS HDIGenerateIRTransmitterCommand (REMOTE_COMMAND command);
extern HDI_STATUS HDIGenerateIRMouseCommand (IR_DEVICE_TYPE     device_code,
                                             USHORT             manufacturer_code,
                                             IR_COMMAND         command);

extern HDI_STATUS HDISetActiveIRUnit (UBYTE ir_unit);
extern HDI_STATUS HDIGetActiveIRUnit (UBYTE *ir_unit_p);
extern HDI_STATUS HDIDisplayFrontPanelText (DEVICE_NO device_no, FP_TEXT *fp_text_p);
extern HDI_STATUS HDIClearFrontPanelText (DEVICE_NO device_no);

#endif /* #ifndef _HDIUSRIO_H */
