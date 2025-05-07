/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core Phase 3.0
*  Task/Module Name    :    UserIO
*  File Name           :    userio.c
*  Author              :    James Wilson
*  Originated          :
*
*  Description         :    Implementation of functions defined in APIUSRIO.H
*
*
******************************************************************************
*
*  $Revision:   1.0  $$Author:   WILSONJ  $$Date:   May 02 2002 14:50:38  $
*
******************************************************************************/

#include <string.h> /* for memset() */

#include "xtvtypes.h"

#include "type.h"
#include "hditype.h"
#include "hdiusrio.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_common.h"
#endif
#include "apitype.h"
#include "apievent.h"
#include "apiusrio.h"
#include "apisvm.h"

#include "svmerrs.h"
/*Intermodule Includes*/
#include "netutils.h"



/* Default Protocol */
static UBYTE num_protocols_supported = 1;

/*****************************************************************************
*
* Function Name :   APIActivateSevenSegmentDigit
* Description   :   Activate specified segments within specified front
*                   panel LED indicator.
*
*
* Parameters    :   digit_number (IN) : The seven segment digit to set, digit 0 is the
*                                       rightmost digit looking at the front of the STB.
*                   segments     (IN) : Bit field of segments to set, where each bit activates
*                                       an individual segment, as described below:
*                                        ---A----
*                                        |      |
*                                        F      B
*                                        |      |
*                                        ---G----
*                                        |      |
*                                        E      C
*                                        |      |
*                                        ---D---- .DP
* Changes       :   nothing
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APIActivateSevenSegmentDigit (UBYTE digit_number,
                                     UBYTE segments)
{
    HDI_STATUS   hdi_status;
    STATUS       ret_status;
    DIGIT_DESCP  hdi_digit_descriptor;
    DIGIT_NUMBER hdi_digit_number = DIGIT_0;
    BOOLEAN      digit_number_valid = TRUE;

    /* translate from API digit number to HDI digit number */
    switch (digit_number)
    {
        case 0:
            hdi_digit_number = DIGIT_0;
            break;
        case 1:
            hdi_digit_number = DIGIT_1;
            break;
        case 2:
            hdi_digit_number = DIGIT_2;
            break;
        case 3:
            hdi_digit_number = DIGIT_3;
            break;
        default:
            digit_number_valid = FALSE;
            break;
    }
    if (digit_number_valid)
    {
        /* Translate from API segments bit field to HDI segment descriptor. */
        /* Default all segments to OFF */
        memset (&hdi_digit_descriptor, 0, sizeof(hdi_digit_descriptor));
        if ((segments & LED_SEGMENT_A) == LED_SEGMENT_A)
        {
            hdi_digit_descriptor.SEGMENT_A = TRUE;
        }
        if ((segments & LED_SEGMENT_B) == LED_SEGMENT_B)
        {
            hdi_digit_descriptor.SEGMENT_B = TRUE;
        }
        if ((segments & LED_SEGMENT_C) == LED_SEGMENT_C)
        {
            hdi_digit_descriptor.SEGMENT_C = TRUE;
        }
        if ((segments & LED_SEGMENT_D) == LED_SEGMENT_D)
        {
            hdi_digit_descriptor.SEGMENT_D = TRUE;
        }
        if ((segments & LED_SEGMENT_E) == LED_SEGMENT_E)
        {
            hdi_digit_descriptor.SEGMENT_E = TRUE;
        }
        if ((segments & LED_SEGMENT_F) == LED_SEGMENT_F)
        {
            hdi_digit_descriptor.SEGMENT_F = TRUE;
        }
        if ((segments & LED_SEGMENT_G) == LED_SEGMENT_G)
        {
            hdi_digit_descriptor.SEGMENT_G = TRUE;
        }
        if ((segments & LED_DECIMAL_POINT) == LED_DECIMAL_POINT)
        {
            hdi_digit_descriptor.DECIMAL_POINT = TRUE;
        }
        hdi_status = HDIActivateSevenSegmentDigit (hdi_digit_number, hdi_digit_descriptor);
        if (hdi_status == OK)
        {
            ret_status = OK;
        }
        else
        {
            ret_status = ERROR;
        }
    }
    else
    {
        /* digit_number is out of range */
        ret_status = ILLEGAL_PARAMETER;
    }
    return ret_status;
}

/****************************************************************************
 *
 *  Function Name : CORESetSupportedIRUnits
 *
 *  Description   	: Called by drivers to initialise limits the number of supported protocols.
 *
 *  Arguments In  	: UBYTE num_supported_ir
 *
 *  Returns       	: OK
 *
 ******************************************************************************/

HDI_STATUS CORESetSupportedIRUnits (UBYTE num_supported_ir)
{
	num_protocols_supported = num_supported_ir;

	return OK;
}

/****************************************************************************
 *
 *  Function Name : APISetActiveIRUnit
 *
 *  Description   	: To set the active IR unit Protocol
 *
 *  Arguments In  	: UBYTE ir_unit
 *
 *  Returns      	 : OK - succesful
 *				   ILLEGAL_FEATURE - Feature not Supported
 *				   ILLEGAL_PARAMETER - Invalid Parameter
 *				   PROTOCOL_NOT_SUPPORTED - Invalid Protocol
 *
 ******************************************************************************/
STATUS APISetActiveIRUnit (UBYTE ir_unit)
{
	STATUS status = OK;

	if(ir_unit <= num_protocols_supported)
	{
		if(ir_unit == 0)
		{
			status = ILLEGAL_PARAMETER;
		}
		else
		{
			status = HDISetActiveIRUnit(ir_unit);   /* hdi function */
			if(status != OK)
			{
				status = ILLEGAL_FEATURE;
			}
		}
	}
	else
	{
		status = PROTOCOL_NOT_SUPPORTED;
	}

	return status;
}

/****************************************************************************
 *
 *  Function Name : APIGetActiveIRUnit
 *
 *  Description   	: To get the active IR unit Protocol
 *
 *  Arguments In  	: UBYTE ir_unit
 *
 *  Returns      	: OK - Successful
 *				  ILLEGAL_PARAMETER - Invalid Parameter
 *				  ERROR
 *
 ******************************************************************************/
STATUS APIGetActiveIRUnit (UBYTE *ir_unit_p)
{
    STATUS status = OK;

    if (ir_unit_p == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = HDIGetActiveIRUnit(ir_unit_p);   /* hdi function */
        if(status != OK)
        {
            status = ERROR;
        }
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : APISetKeyRepeatPeriod
 *
 *  Description     : To set the initial key hold time and the key repeat period
 *
 *  Arguments In    : UBYTE hold_time, UBYTE repeat_period
 *
 *  Returns         : OK - Successful
 *                ILLEGAL_PARAMETER - Invalid Parameter
 *                ILLEGAL_FEATURE - Feature not supported
 *                ERROR - On Failure
 *
 ******************************************************************************/
STATUS APISetKeyRepeatPeriod (UBYTE hold_time,
                                UBYTE repeat_period)
{
    HDI_STATUS  hdi_status;
    STATUS      ret_status;

    hdi_status  = HDISetKeyRepeatPeriod(hold_time, repeat_period);

    switch(hdi_status)
    {
        case OK:
            ret_status  = OK;
            break;

        case PARAMETER_ERROR:
            ret_status  = ILLEGAL_PARAMETER;
            break;

        case FEATURE_NOT_SUPPORTED:
        case FEATURE_NOT_IMPLEMENTED:
            ret_status  = ILLEGAL_FEATURE;
            break;

        default:
            ret_status  = ERROR;
            break;
    }

    return ret_status;
}

/****************************************************************************
 *
 *  Function Name : ConfigureAutoCommandIndicator
 *
 *  Description   	: HDI call to enable Auto command LED by default.
 *
 *  Arguments In  	: BOOLEAN enable_state
 *
 *  Returns       	: STATUS
 *
 ******************************************************************************/
STATUS ConfigureAutoCommandIndicator(BOOLEAN enable_state)
{
    STATUS status = NOT_OK;

    status = HDIActivateAutoCommandIndicator(enable_state);
    return status;
}
/*****************************************************************************
*
* Function Name :   APISetLuminosityLevel
* Description   :   Set the desired level of luminosity for the front panel display
*
*
* Parameters    :   luminosity (IN) : The luminosity for the display
* Changes       :   Luminosity
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APISetLuminosityLevel (LUMINOSITY_LEVEL luminosity)
{
	STATUS status = OK;
#ifdef CDI	
	SSDLuminosityLevel hdi_level =LUMN_LEVEL_OFF;
    switch (luminosity)	
	{
		case LUMINOSITY_LEVEL_OFF:
			hdi_level = LUMN_LEVEL_OFF;
			break;
		case LUMINOSITY_LEVEL_LOW:
			hdi_level = LUMN_LEVEL_LOW;
			break;
		case LUMINOSITY_LEVEL_NORMAL:
			hdi_level = LUMN_LEVEL_NORMAL;
			break;
		case LUMINOSITY_LEVEL_HIGH:
			hdi_level = LUMN_LEVEL_HIGH;
			break;
		default : 
			status = ILLEGAL_PARAMETER;
	}
	
	if (status == OK)
	{
		status = ConvertHDIAPIStatus(STAT_USRIO, HDISHIM_SetSevenSegmentDisplayLuminosityLevel(hdi_level));
	}
#endif
	return status;
}

/*****************************************************************************
*
* Function Name :   APIGetLuminosityLevel
* Description   :   Get the desired level of luminosity for the front panel display
*
*
* Parameters    :   luminosity (OUT) : The luminosity for the display
* Changes       :   Luminosity
* Returns       :   STATUS
*
*****************************************************************************/

STATUS APIGetLuminosityLevel (LUMINOSITY_LEVEL *luminosity)
{
	STATUS status = ILLEGAL_PARAMETER;
#ifdef CDI
	SSDLuminosityLevel hdi_level = LUMN_LEVEL_OFF;
	
	if (luminosity != NULL )
	{
		status = ConvertHDIAPIStatus(STAT_USRIO, HDISHIM_GetSevenSegmentDisplayLuminosityLevel(&hdi_level));
		
		if (status == OK)
		{
			switch (hdi_level)	
			{
				case LUMN_LEVEL_OFF:
					*luminosity = LUMINOSITY_LEVEL_OFF;
					break;
				case LUMN_LEVEL_LOW:
					*luminosity = LUMINOSITY_LEVEL_LOW;
					break;
				case LUMN_LEVEL_NORMAL:
					*luminosity = LUMINOSITY_LEVEL_NORMAL;
					break;
				case LUMN_LEVEL_HIGH:
					*luminosity = LUMINOSITY_LEVEL_HIGH;
					break;
				default : 
					status = ILLEGAL_PARAMETER;
			}
		}
		
	}
#endif	
	return status;
}
