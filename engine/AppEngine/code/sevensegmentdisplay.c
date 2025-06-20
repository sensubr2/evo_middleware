/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  sevensegmentdisplay.c                               *
*  Author              :  Ruchid	                                      			  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module that enables STB to use 7-segment display    *
*                         functionality                                       *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*																			  *
*                                                                             *
******************************************************************************/

#include <time.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apiusrio.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "sevensegmentdisplay.h"
#include "dvbsim.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "system.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#define MAX_NUMERIC_INDEX				(10)
#define MAX_ALPHANUMERIC_ARRAY_SIZE 	(38)
#define MAX_ARRAY_DECIMAL_INDEX			(36)
#define MAX_ARRAY_NOT_SUPPORTED_INDEX	(37)


#define UPPER_CASE_A_DCV				(65)
#define UPPER_CASE_Z_DCV				(90)

#define LOWER_CASE_A_DCV				(97)
#define LOWER_CASE_Z_DCV				(122)

#define APP_DIGIT_0 		(0)
#define APP_DIGIT_1 		(1)
#define APP_DIGIT_2 		(2)
#define APP_DIGIT_3 		(3)


#if (defined _DEBUG  || defined WIN32)
		 #define EPGE_DBG(params)  EPGE_SEVENSEGMENTDISPLAY_DBG(params)
#else
	#define EPGE_DBG(params)

#endif

/* A mapping table from numerics to LED segments to represent that number */
static UBYTE LEDNumericMap[MAX_ALPHANUMERIC_ARRAY_SIZE] =
{
    /* 0 */ LED_SEGMENT_A | LED_SEGMENT_B | LED_SEGMENT_C | LED_SEGMENT_D | LED_SEGMENT_E | LED_SEGMENT_F,
    /* 1 */ LED_SEGMENT_B | LED_SEGMENT_C,
    /* 2 */ LED_SEGMENT_A | LED_SEGMENT_B | LED_SEGMENT_G | LED_SEGMENT_E | LED_SEGMENT_D,
    /* 3 */ LED_SEGMENT_A | LED_SEGMENT_B | LED_SEGMENT_C | LED_SEGMENT_D | LED_SEGMENT_G,
    /* 4 */ LED_SEGMENT_F | LED_SEGMENT_G | LED_SEGMENT_B | LED_SEGMENT_C,
    /* 5 */ LED_SEGMENT_A | LED_SEGMENT_F | LED_SEGMENT_G | LED_SEGMENT_C | LED_SEGMENT_D,
    /* 6 */ LED_SEGMENT_A | LED_SEGMENT_F | LED_SEGMENT_G | LED_SEGMENT_E | LED_SEGMENT_C | LED_SEGMENT_D,
    /* 7 */ LED_SEGMENT_A | LED_SEGMENT_B | LED_SEGMENT_C,
    /* 8 */ LED_SEGMENT_A | LED_SEGMENT_B | LED_SEGMENT_C | LED_SEGMENT_D | LED_SEGMENT_E | LED_SEGMENT_F | LED_SEGMENT_G,
    /* 9 */ LED_SEGMENT_A | LED_SEGMENT_F | LED_SEGMENT_G | LED_SEGMENT_B | LED_SEGMENT_C,
    /* A */ LED_SEGMENT_A | LED_SEGMENT_B | LED_SEGMENT_C | LED_SEGMENT_G | LED_SEGMENT_F | LED_SEGMENT_E,
    /* B */ LED_SEGMENT_C | LED_SEGMENT_D | LED_SEGMENT_E | LED_SEGMENT_F | LED_SEGMENT_G,
    /* C */ LED_SEGMENT_A | LED_SEGMENT_F | LED_SEGMENT_E | LED_SEGMENT_D,
    /* D */ LED_SEGMENT_B | LED_SEGMENT_G | LED_SEGMENT_E | LED_SEGMENT_C | LED_SEGMENT_D, /*Small case*/
    /* E */ LED_SEGMENT_A | LED_SEGMENT_F | LED_SEGMENT_G | LED_SEGMENT_E | LED_SEGMENT_D,
    /* F */ LED_SEGMENT_A | LED_SEGMENT_F | LED_SEGMENT_G | LED_SEGMENT_E,
    /* G */ LED_SEGMENT_A | LED_SEGMENT_F | LED_SEGMENT_E | LED_SEGMENT_D | LED_SEGMENT_C | LED_SEGMENT_G,
    /* H */ LED_SEGMENT_F | LED_SEGMENT_E | LED_SEGMENT_G | LED_SEGMENT_B | LED_SEGMENT_C,
    /* I */ LED_SEGMENT_E | LED_SEGMENT_F,
    /* J */ LED_SEGMENT_B | LED_SEGMENT_C | LED_SEGMENT_D | LED_SEGMENT_E,
    /* K */ LED_SEGMENT_F | LED_SEGMENT_E | LED_SEGMENT_G,
    /* L */ LED_SEGMENT_F | LED_SEGMENT_E | LED_SEGMENT_D,
    /* M */ LED_SEGMENT_A | LED_SEGMENT_C | LED_SEGMENT_E | LED_SEGMENT_G,
    /* N */ LED_SEGMENT_E | LED_SEGMENT_G | LED_SEGMENT_C,
    /* O */ LED_SEGMENT_G | LED_SEGMENT_C | LED_SEGMENT_D | LED_SEGMENT_E,
    /* P */ LED_SEGMENT_A | LED_SEGMENT_B | LED_SEGMENT_G | LED_SEGMENT_F | LED_SEGMENT_E,
    /* Q */ LED_SEGMENT_A | LED_SEGMENT_B | LED_SEGMENT_C | LED_SEGMENT_F | LED_SEGMENT_G,
    /* R */ LED_SEGMENT_E | LED_SEGMENT_G,
    /* S */ LED_SEGMENT_F | LED_SEGMENT_G | LED_SEGMENT_C,
    /* T */ LED_SEGMENT_F | LED_SEGMENT_E | LED_SEGMENT_D | LED_SEGMENT_G, /*Small case*/
    /* U */ LED_SEGMENT_F | LED_SEGMENT_E | LED_SEGMENT_D | LED_SEGMENT_C | LED_SEGMENT_B,
    /* V */ LED_SEGMENT_E | LED_SEGMENT_D | LED_SEGMENT_C,
    /* W */ LED_SEGMENT_C | LED_SEGMENT_G | LED_SEGMENT_F | LED_SEGMENT_D,
    /* X */ LED_SEGMENT_A | LED_SEGMENT_G | LED_SEGMENT_D,
    /* Y */ LED_SEGMENT_B | LED_SEGMENT_C | LED_SEGMENT_D | LED_SEGMENT_F| LED_SEGMENT_G,
    /* Z */ LED_SEGMENT_B | LED_SEGMENT_E | LED_SEGMENT_G,
    /* . */ LED_DECIMAL_POINT,
    /* Not Supported*/ LED_SEGMENT_A
};

static BOOLEAN          f_display_alignment       = FALSE;

static void MapToSegmentString(_in_ UBYTE *display_char,_out_ UBYTE *display_string);
static void ReverseDisplayChar(_in_ _out_ UBYTE *display_char);

/****************Functions Internal To AppEngine ******************************/

/* Initialise the display and set the current timeout for channel num display */
void
    SevenSegmentDisplay_Init(_in_ BOOLEAN alignment)
    {
        SevenSegmentDisplay_ClearDisplay();
        f_display_alignment = alignment;
    }

/* Turn OFF all segments of all 4 displays */
void
    SevenSegmentDisplay_ClearDisplay(void)
    {
        STATUS status = ERROR;

        status =APIActivateSevenSegmentDigit(APP_DIGIT_0,0);
        EPGE_DBG(("SevenSegmentDisplay_ClearDisplay[APIActivateSevenSegmentDigit status = %d] ",status));

        status =APIActivateSevenSegmentDigit(APP_DIGIT_1,0);
        EPGE_DBG(("SevenSegmentDisplay_ClearDisplay[APIActivateSevenSegmentDigit status = %d]",status));

        status =APIActivateSevenSegmentDigit(APP_DIGIT_2,0);
        EPGE_DBG(("SevenSegmentDisplay_ClearDisplay[APIActivateSevenSegmentDigit status = %d]",status));

        status =APIActivateSevenSegmentDigit(APP_DIGIT_3,0);
        EPGE_DBG(("SevenSegmentDisplay_ClearDisplay[APIActivateSevenSegmentDigit status = %d]",status));
    }


/* Write to the display based on the display alignment */
void
    SevenSegmentDisplay_WriteToDisplay(_in_ UBYTE *display_char)
	{
        STATUS status = ERROR;
		UBYTE display_string[SEVEN_SEGMENT_NUM_DIGITS] = {0};
		UBYTE segment_index = 0;

		EPGE_DBG(("SevenSegmentDisplay_WriteToDisplay[f_display_alignment = %d ]",f_display_alignment));
		if(f_display_alignment == TRUE)
		{
			ReverseDisplayChar(display_char);
		}
		MapToSegmentString(display_char,display_string);
		for(segment_index = 0; segment_index < SEVEN_SEGMENT_NUM_DIGITS ; segment_index++)
		{
			status = APIActivateSevenSegmentDigit(segment_index, display_string[segment_index]);
            EPGE_DBG(("SevenSegmentDisplay_WriteToDisplay[ APIActivateSevenSegmentDigit status = %d ]",status));
		}
	}

/********************* Static methods   ***********************/

static void
    MapToSegmentString(_in_ UBYTE *display_char,_out_ UBYTE *display_string)
    {
        STATUS status = ERROR;
        BYTE display_char_index = 0;
        BYTE display_str_index_mapper = 0;
        BYTE decimal_index = 0;
        BYTE res_index = 0;
        SHORT seven_segment_index = 0;
        SHORT char_index_mapper = 0;
        USHORT display_char_length = 0;

        SHORT decimal_map[DECIMAL_MAP_SIZE] = {0};

        if(CLIENT_GetDecimalBufferMap(decimal_map) == ERROR)
        {
            for(res_index = 0 ; res_index < (DECIMAL_MAP_SIZE); res_index++)
            {
                decimal_map[res_index] = -1;
            }
        }
        else
        {
            EPGE_DBG(("MapToSegmentString[CLIENT_GetDecimalBufferMap !=ERROR] "));
        }

        status = APIStrLen(display_char,&display_char_length);
        EPGE_DBG(("MapToSegmentString[APIStrLen status = %d display_char_length =%d] ",status,display_char_length));

        /* APIStrLen returns length of the string including null character */
        display_char_length = display_char_length - 1;

        if(display_char_length <  SEVEN_SEGMENT_NUM_DIGITS)
        {
            if(f_display_alignment == FALSE)
            {
                seven_segment_index = SEVEN_SEGMENT_NUM_DIGITS - display_char_length;
            }
        }
        else
        {
            EPGE_DBG(("MapToSegmentString[display_char_length > SEVEN_SEGMENT_NUM_DIGITS]"));
        }
        while(seven_segment_index < SEVEN_SEGMENT_NUM_DIGITS)
        {
            if(display_char[display_char_index] < UPPER_CASE_A_DCV)
            {
                if (display_char[display_char_index] == '.')
                {
                    /*To support decimal point*/
                    decimal_index = (display_char_index - 1) * 2;

                    if (0 <= (decimal_index + 1))
                    {
                        if(decimal_map[decimal_index + 1] != -1)
                        {
                            display_string[decimal_map[decimal_index + 1]] |= LED_DECIMAL_POINT;
                        }
                        else if(0 <= decimal_index)
                        {
                            if (decimal_map[decimal_index] != -1)
                            {
                                display_string[decimal_map[decimal_index]] |= LED_DECIMAL_POINT;
                            }
                        }
                    }
                }
                else if (display_char[display_char_index] == ':')
                {
                    /*To support colon*/
                    decimal_index = (display_char_index - 1) * 2;

                    if(0 <= decimal_index)
                    {
                        if (decimal_map[decimal_index] != -1)
                        {
                            display_string[decimal_map[decimal_index]] |= LED_DECIMAL_POINT;
                        }
                    }
                    if(0 <= (decimal_index+1))
                    {
                        if(decimal_map[decimal_index + 1] != -1)
                        {
                            display_string[decimal_map[decimal_index + 1]] |= LED_DECIMAL_POINT;
                        }
                    }
                }
                else if(display_char[display_char_index] == '-')
                {
                    display_string[seven_segment_index]  |= LED_SEGMENT_G;
                    seven_segment_index++;
                }
                else
                {
                    display_str_index_mapper = (display_char[display_char_index] - '0');
                    if(display_str_index_mapper >= 0)
                    {
                        /*To support numeric value*/
                        display_string[seven_segment_index] |= LEDNumericMap[display_str_index_mapper];
                    }
                    seven_segment_index++;
                }
            }
            else if(display_char[display_char_index] == '_')
            {
                display_string[seven_segment_index] |= LED_SEGMENT_D;
                seven_segment_index++;
            }
            else
            {

                /*To support alphabets - both upper & lower case*/
                if(display_char[display_char_index] >= UPPER_CASE_A_DCV && display_char[display_char_index] <= UPPER_CASE_Z_DCV)
                {
                    char_index_mapper = (display_char[display_char_index] - 'A');
                }
                else if(display_char[display_char_index] >= LOWER_CASE_A_DCV && display_char[display_char_index] <= LOWER_CASE_Z_DCV)
                {
                    char_index_mapper = (display_char[display_char_index] - 'a');
                }
                char_index_mapper = char_index_mapper + MAX_NUMERIC_INDEX;

                if((0 <= char_index_mapper) && (char_index_mapper < MAX_ALPHANUMERIC_ARRAY_SIZE))
                {
                    display_string[seven_segment_index] |= LEDNumericMap[char_index_mapper];
                }

                seven_segment_index++;
                char_index_mapper = 0;
            }
            display_char_index++;
        }
    }

static void
	ReverseDisplayChar(_in_ _out_ UBYTE *display_char)
	{
		  UBYTE *temp_display_char, *temp_dispaly_char_for_reverse;
		  USHORT display_char_length = 0;
          STATUS status = ERROR;

		  status = APIStrLen(display_char, &display_char_length);
          EPGE_DBG((" ReverseDisplayChar[APIStrLen status = %d]",status));

		  display_char_length = display_char_length - 1;

	      for (temp_display_char = display_char, temp_dispaly_char_for_reverse = display_char + (display_char_length - 1); temp_dispaly_char_for_reverse > temp_display_char; ++temp_display_char, --temp_dispaly_char_for_reverse)
	      {
	            *temp_display_char ^= *temp_dispaly_char_for_reverse;
	            *temp_dispaly_char_for_reverse ^= *temp_display_char;
	            *temp_display_char ^= *temp_dispaly_char_for_reverse;
	      }
	}
