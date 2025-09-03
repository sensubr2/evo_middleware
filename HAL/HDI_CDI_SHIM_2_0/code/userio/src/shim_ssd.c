/*****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_ssd.c
 *  Author               :  
 *  Originated          :  16/10/2008
 *
 *  Description         :  Implementation of Seven Segmented Display device 
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Oct 16 2008 19:09:29  $
 *******************************************************************************/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81*/
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/* CQ=>ULive01294022 - Xdebug support of Open, Close and IOCTL for SHIM subcomponents - vCI_230 */
/*CQ=>ULive01487786 - A new API to adjust the luminosity level of the Seven Segment Display. vCI_301 */
/*CQ=>ULive01487786 - A new API to adjust the luminosity level of the Seven Segment Display. vCI_307 */
/*
CQ=>ULive01497154 - Added new API to control all the segments of LED digits. vCI_308 
Warning removal using CQ=>ULive01471113 -  CI_313
*/

 #include "shim_usrio_priv.h"

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
HDI_STATUS HDISHIM_ActivateSevenSegmentDigitsEx( DIGIT_NUMBER FirstUnitIndex , DIGIT_NUMBER LastUnitIndex,  DIGIT_DESCP *descriptor);
  
#ifdef SHIM_CONFIG_USR_IO_SSD_SUPPORT
SHIM_USERIO_SEGMENTED_DEVICE gSegmentDevice = { -1, FP_SEGMENTED_DISPLAY_LUMINOSITY_NORMAL }; /* Rest of the members are initilized as zero */
#define MAX_SEGMENT_SUPPORT 4

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
HDI_STATUS OpenSevenSegmentDevice(void);
HDI_STATUS CloseSevenSegmentDevice(void);
HDI_STATUS ResetSegmentedDisplay(void);


/******************************************************************************
 * Function:      OpenSevenSegmentDevice()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Open the seven segment display and configure it.
 ******************************************************************************/
HDI_STATUS OpenSevenSegmentDevice(void)
{
	HDI_STATUS result = OK;
	int rval;

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERNAL_ENTRY," ");

	/* Open the segmented Device. Currently we have support for only Seven Segmented Display */  
	gSegmentDevice.fd = USERIO_SSD_OPEN("/dev/nds/fpsegmenteddisplay0",O_RDWR);
	if (gSegmentDevice.fd == -1)
	{
		result = NOT_OK;
		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Open FP_SEGMENT_DEVICE failed, errno = %d ", errno);
	}
	else
	{
		/* Query the capabilities of the Segmented Display Device */
		rval = USERIO_SSD_IOCTL(gSegmentDevice.fd,FP_SEGMENTED_DISPLAY_GET_CAPS,&gSegmentDevice.SDCaps);
		if(rval == -1)
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"FP_SEGMENTED_DISPLAY_GET_CAPS failed errno = %d ",errno);
		}
		else
		{
                     result = ResetSegmentedDisplay();
		}
	}

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERNAL_EXIT,"Status : %d",result);
	return result;
}

/******************************************************************************
 * Function:      CloseSevenSegmentDevice()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Close the seven segment display.
 ******************************************************************************/
HDI_STATUS CloseSevenSegmentDevice(void)
{
    uint32_t segments[MAX_SEGMENT_SUPPORT] = {0};
	HDI_STATUS result = OK;
	int rval;

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERNAL_ENTRY," ");

	/* Check if the device was opened/already closed */
	if(gSegmentDevice.fd != -1)
	{
		/* Before we close the segmented display we have to reset the units */
		gSegmentDevice.SDControl.firstUnitIndex = 0; 
		gSegmentDevice.SDControl.lastUnitIndex = gSegmentDevice.SDCaps.numUnits-1;
        gSegmentDevice.SDControl.segments = (uint32_t*)&segments;
		/* Control the state of the specified display unit */
		rval = USERIO_SSD_IOCTL(gSegmentDevice.fd, FP_SEGMENTED_DISPLAY_CONTROL,&gSegmentDevice.SDControl);
		if(rval == -1)
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"FP_SEGMENTED_DISPLAY_CONTROL failed errno = %d ",errno);
		}
		else
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_HIGH,"Successfully set the state of the Segmented display");
		}

		/* Close the device */
		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_HIGH,"Closing the Segmented display");        
		rval = USERIO_SSD_CLOSE(gSegmentDevice.fd);
		if(rval == -1)
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"SSD Device Close Failed. errno = %d ", errno);
			result = NOT_OK;
		}
		else
		{
			/* Reset the fd to -1 */
			gSegmentDevice.fd = -1;
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_HIGH,"Successfully closed the SSD Device");
		}
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"SevenSegment Device not opened (or is closed already) ");
	}

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERNAL_EXIT,"Status : %d ",result);

	return result;
}

/******************************************************************************
 * Function:      ResetSegmentedDisplay()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS (OK / NOT_OK)
 * Description:  This API is called during the bootup to set the segments to unlit state.
 ******************************************************************************/
HDI_STATUS ResetSegmentedDisplay(void)
{
	int rval,segmentIndex=0;
    uint32_t segments[MAX_SEGMENT_SUPPORT] = {0};

	if (gSegmentDevice.SDCaps.unitType == FP_SEGMENTED_DISPLAY_TYPE_SEVEN_SEGMENT)
	{
		/* A unit is a collection of segments. In this case, 7 segments together constitute a unit */ 
		for(segmentIndex = 0; segmentIndex < gSegmentDevice.SDCaps.numUnits ; segmentIndex++)
		{
			gSegmentDevice.SDControl.firstUnitIndex = segmentIndex;
			gSegmentDevice.SDControl.lastUnitIndex = segmentIndex;
            gSegmentDevice.SDControl.segments = (uint32_t*)&segments;
			/* Set the state of the display units */
			rval = USERIO_SSD_IOCTL(gSegmentDevice.fd, FP_SEGMENTED_DISPLAY_CONTROL,&gSegmentDevice.SDControl);
			if(rval == -1)
			{
				USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"FP_SEGMENTED_DISPLAY_CONTROL failed errno = %d ",errno);
                            return NOT_OK;
			}
			else
			{
				USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_HIGH,"Successfully set the state of the Segmented display");
                            return OK;
			}
		}
	}
       return OK;
}
#endif

/******************************************************************************
 * Function:      HDISHIM_ActivateSevenSegmentDigitsEx()
 * Inputs:         The group of digit index which has to be activated and the state of its segments.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Control the all the given segments of LED digits.
 ******************************************************************************/
HDI_STATUS HDISHIM_ActivateSevenSegmentDigitsEx( DIGIT_NUMBER FirstUnitIndex , DIGIT_NUMBER LastUnitIndex,  DIGIT_DESCP *descriptor)
{
#ifndef SHIM_CONFIG_USR_IO_SSD_SUPPORT
	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_WARNING,"SSD Feature is not supported/enabled");
	return FEATURE_NOT_SUPPORTED;
#else 
	unsigned int 	afpSegments[ NUM_DIGITS ] = { 0 };
	int 			rvalue, LoopCnt;
       HDI_STATUS 	HDIStatus = OK;	
	
	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERFACE_ENTRY, "FirstUnitIndex[%u] LastUnitIndex[%u]",FirstUnitIndex ,LastUnitIndex); 

	do
	{
		/* Validate the input parameters */ 
		if( ( FirstUnitIndex < DIGIT_0 ) || ( LastUnitIndex > DIGIT_3 ) )
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"HW RESTRICTION");
			HDIStatus = HARDWARE_RESTRICTION;
			break;
		 }

		/* Validate the input parameters */ 
		if( FirstUnitIndex > LastUnitIndex )
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"FirstUnitIndex > LastUnitIndex"); 
			HDIStatus = PARAMETER_ERROR;
			break;
		}
		 
	       /* Check if the Seven Segmented device is opened or not. If it is not yet opened, we have to open it now. */
		if( gSegmentDevice.fd == -1 ) 
		{   
	             rvalue = OpenSevenSegmentDevice();
	             
	             if (OK != rvalue )
	             {
	                 USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Could not open the Seven Segmented Device");
	                 HDIStatus = NOT_OK;
	                 break;
	             }
		}

		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_MED,"SSD Luminosity Level: %d", gSegmentDevice.Lumnlevel);
	
				/* Set the luminosity for all the illuminated segments in the display */
		rvalue = USERIO_SSD_IOCTL(gSegmentDevice.fd,FP_SEGMENTED_DISPLAY_LUMINOSITY_CONTROL, gSegmentDevice.Lumnlevel);	

		if (rvalue == -1)
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Failed to set Segmented Display Luminosity. errno = %d ",errno);
		}

			/* Collecting the array of FP unit indexs */ 
		for(LoopCnt = 0; LoopCnt<=(LastUnitIndex -FirstUnitIndex); LoopCnt++)
		{
			if(descriptor[ LoopCnt ].SEGMENT_A)
			{
				afpSegments[ LoopCnt ] |=FP_SEGMENTED_DISPLAY_SEGMENT_A;
			}

			if(descriptor[ LoopCnt ].SEGMENT_B)
			{
				afpSegments[ LoopCnt ] |=FP_SEGMENTED_DISPLAY_SEGMENT_B;
			}

			if(descriptor[ LoopCnt ].SEGMENT_C)
			{
				afpSegments[ LoopCnt ] |=FP_SEGMENTED_DISPLAY_SEGMENT_C;
			}

			if(descriptor[ LoopCnt ].SEGMENT_D)
			{
				afpSegments[ LoopCnt ] |=FP_SEGMENTED_DISPLAY_SEGMENT_D;
			}

			if(descriptor[ LoopCnt ].SEGMENT_E)
			{
				afpSegments[ LoopCnt ] |=FP_SEGMENTED_DISPLAY_SEGMENT_E;
			}

			if(descriptor[ LoopCnt ].SEGMENT_F)
			{
				afpSegments[ LoopCnt ] |=FP_SEGMENTED_DISPLAY_SEGMENT_F;
			}

			if(descriptor[ LoopCnt ].SEGMENT_G)
			{		
				afpSegments[ LoopCnt ] |=FP_SEGMENTED_DISPLAY_SEGMENT_G;
			}		

			if(descriptor[ LoopCnt ].DECIMAL_POINT)
			{
				afpSegments[ LoopCnt ] |=FP_SEGMENTED_DISPLAY_SEGMENT_SEPARATOR;
			}

			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_HIGH,"afpSegments[%u]=[%0x]",LoopCnt,afpSegments[ LoopCnt ]);
		}
	

		gSegmentDevice.SDControl.firstUnitIndex	= FirstUnitIndex;
		gSegmentDevice.SDControl.lastUnitIndex   	= LastUnitIndex;
		gSegmentDevice.SDControl.segments 	   	= (uint32_t*)&afpSegments;		
		
		/* Based on the segments selected above, display the corresponding segments */ 
		rvalue = USERIO_SSD_IOCTL(gSegmentDevice.fd, FP_SEGMENTED_DISPLAY_CONTROL, &gSegmentDevice.SDControl);
		
		if( -1 == rvalue )
		{		
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Failed to set Segmented Display Control. errno = %d",errno);
	        	HDIStatus = NOT_OK;
		}
		else
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_HIGH,"Successfully set the segments in SSD");
		}

	}while( 0 );

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERFACE_EXIT,"Status: %d",HDIStatus);       
	
	return HDIStatus;
	
#endif 
}

/******************************************************************************
 * Function:      HDIActivateSevenSegmentDigit()
 * Inputs:         The digit which has to be activated and the state of its segments.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Control the individual segments of each LED digit.
 ******************************************************************************/
HDI_STATUS HDIActivateSevenSegmentDigit(DIGIT_NUMBER digit,
		DIGIT_DESCP descriptor)
{
#ifndef SHIM_CONFIG_USR_IO_SSD_SUPPORT
	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_WARNING,"SSD Feature is not supported/enabled");
	return FEATURE_NOT_SUPPORTED;
#else 
	int rval;
       HDI_STATUS result=OK;
	unsigned int fpSegments[1]={0};

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERFACE_ENTRY,"digit = %d",digit);

	/* Validate the input parameters */ 
	if ((digit < DIGIT_0) || (digit > DIGIT_3))
	{
		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Invalid digit number (%d) passed. Returning HARDWARE_RESTRICTION  ",digit);	
		return HARDWARE_RESTRICTION;
	}

	if (digit >= NUM_DIGITS)
	{
		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Invalid digit number (%d) passed. Returning HARDWARE_RESTRICTION  ",digit);	
		return HARDWARE_RESTRICTION;
	}

       /* Check if the Seven Segmented device is opened or not. If it is not yet opened, we have to open it now. */
	if(gSegmentDevice.fd == -1) 
	{   
             result = OpenSevenSegmentDevice();
             if (result !=OK)
             {
                 USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Could not open the Seven Segmented Device");
                 return result;
             }
	}

#if 0
	/* Set the luminosity for all the illuminated segments in the display */
	rval = USERIO_SSD_IOCTL(gSegmentDevice.fd,FP_SEGMENTED_DISPLAY_LUMINOSITY_CONTROL,
			FP_SEGMENTED_DISPLAY_LUMINOSITY_NORMAL);
#else

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_MED,"SSD Luminosity Level: %d", gSegmentDevice.Lumnlevel );
	
			/* Set the luminosity for all the illuminated segments in the display */
	rval = USERIO_SSD_IOCTL(gSegmentDevice.fd,FP_SEGMENTED_DISPLAY_LUMINOSITY_CONTROL, gSegmentDevice.Lumnlevel );	
#endif	

	if (rval == -1)
	{
		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Failed to set Segmented Display Luminosity. errno = %d ",errno);
	}

	if(descriptor.SEGMENT_A)
	{
		fpSegments[0] |=FP_SEGMENTED_DISPLAY_SEGMENT_A;
	}

	if(descriptor.SEGMENT_B)
	{
		fpSegments[0] |=FP_SEGMENTED_DISPLAY_SEGMENT_B;
	}

	if(descriptor.SEGMENT_C)
	{
		fpSegments[0] |=FP_SEGMENTED_DISPLAY_SEGMENT_C;
	}

	if(descriptor.SEGMENT_D)
	{
		fpSegments[0] |=FP_SEGMENTED_DISPLAY_SEGMENT_D;
	}

	if(descriptor.SEGMENT_E)
	{
		fpSegments[0] |=FP_SEGMENTED_DISPLAY_SEGMENT_E;
	}

	if(descriptor.SEGMENT_F)
	{
		fpSegments[0] |=FP_SEGMENTED_DISPLAY_SEGMENT_F;
	}

	if(descriptor.SEGMENT_G)
	{
		fpSegments[0] |=FP_SEGMENTED_DISPLAY_SEGMENT_G;
	}

	if(descriptor.DECIMAL_POINT)
	{
		fpSegments[0] |=FP_SEGMENTED_DISPLAY_SEGMENT_SEPARATOR;
	}

	gSegmentDevice.SDControl.firstUnitIndex = digit;
	gSegmentDevice.SDControl.lastUnitIndex = digit;
	gSegmentDevice.SDControl.segments = &fpSegments[0];

	/* Based on the segments selected above, display the corresponding segments */ 
	rval = USERIO_SSD_IOCTL(gSegmentDevice.fd, FP_SEGMENTED_DISPLAY_CONTROL, &gSegmentDevice.SDControl);
	if( rval == -1)
	{
		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Failed to set Segmented Display Control. errno = %d",errno);
        result = NOT_OK;
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_DEBUG_HIGH,"Successfully set the segments in SSD");
	}

    USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERFACE_EXIT,"Status: %d",result);

    return result;
#endif 
}


/******************************************************************************
 * Function:      HDISHIM_Set_SevenSegmentDisplay_Luminosity_Level()
 * Inputs:         The Luminosity levels enum.
 * Ouputs:        none
 * Returns:       HDI status code
 * Description:  This API is for setting the intensity level for 7 segment display.
 ******************************************************************************/
HDI_STATUS HDISHIM_SetSevenSegmentDisplayLuminosityLevel( SSDLuminosityLevel	Lumnlevel )
{
#ifndef SHIM_CONFIG_USR_IO_SSD_SUPPORT
	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_WARNING," Set SSD luminosity Feature is not supported/enabled");
	return FEATURE_NOT_SUPPORTED;
#else 

	HDI_STATUS 	HDIStatus = OK;
	int 			rvalue;	

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERNAL_ENTRY," ");
	
	do
	{
		if ( ( Lumnlevel  > LUMN_LEVEL_HIGH ) || ( Lumnlevel  < LUMN_LEVEL_OFF ) )	
		{	
			HDIStatus = PARAMETER_ERROR; 
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Luminosity level [%d] not supported ", Lumnlevel ); 
			break;
		}
	
		switch( Lumnlevel  )
		{ 
			case LUMN_LEVEL_OFF:
				gSegmentDevice.Lumnlevel  = FP_SEGMENTED_DISPLAY_LUMINOSITY_OFF;
			break;

			case LUMN_LEVEL_LOW:
				gSegmentDevice.Lumnlevel  = FP_SEGMENTED_DISPLAY_LUMINOSITY_LOW;
			break;		
			
			case LUMN_LEVEL_HIGH:
				gSegmentDevice.Lumnlevel  = FP_SEGMENTED_DISPLAY_LUMINOSITY_HIGH;
			break;	

			case LUMN_LEVEL_NORMAL:
			default:
				gSegmentDevice.Lumnlevel  = FP_SEGMENTED_DISPLAY_LUMINOSITY_NORMAL;
			break;	
		}

		if ( -1 != gSegmentDevice.fd )
		{
					/* Set the luminosity for all the illuminated segments in the display */
			rvalue = USERIO_SSD_IOCTL( gSegmentDevice.fd, FP_SEGMENTED_DISPLAY_LUMINOSITY_CONTROL, gSegmentDevice.Lumnlevel );

			if ( -1 == rvalue )
			{
				HDIStatus = NOT_OK;
				USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_ERROR,"Failed to set 7 Segmented Display Luminosity. errno = %d ",errno);
				break;
			}
		}
		else
		{
			USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_WARNING,"SSD device is not yet activated");
		}

	}while( 0 );

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERFACE_EXIT,"Status: %d",HDIStatus);       
	
	return HDIStatus;	
#endif 	
}

/******************************************************************************
 * Function:      HDISHIM_Get_SevenSegmentDisplay_Luminosity_Level()
 * Inputs:         The Luminosity levels enum.
 * Ouputs:        none
 * Returns:       HDI status code
 * Description:  This API is for getting the intensity level for 7 segment display.
 ******************************************************************************/
HDI_STATUS HDISHIM_GetSevenSegmentDisplayLuminosityLevel( SSDLuminosityLevel *pLumnlevel )
{
#ifndef SHIM_CONFIG_USR_IO_SSD_SUPPORT
	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_WARNING," Get SSD luminosity Feature is not supported/enabled");
	return FEATURE_NOT_SUPPORTED;
#else 

	HDI_STATUS 			HDIStatus= OK;
	SSDLuminosityLevel  	Lumnlevel;	

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERNAL_ENTRY," ");
	
	switch( gSegmentDevice.Lumnlevel  )
	{ 
		case FP_SEGMENTED_DISPLAY_LUMINOSITY_OFF:
			Lumnlevel  = LUMN_LEVEL_OFF;
		break;

		case FP_SEGMENTED_DISPLAY_LUMINOSITY_LOW:
			Lumnlevel  = LUMN_LEVEL_LOW;
		break;		
		
		case FP_SEGMENTED_DISPLAY_LUMINOSITY_HIGH:
			Lumnlevel  = LUMN_LEVEL_HIGH;
		break;	

		case FP_SEGMENTED_DISPLAY_LUMINOSITY_NORMAL:
		default:
			Lumnlevel  = LUMN_LEVEL_NORMAL;
		break;	
	}

	*pLumnlevel = Lumnlevel;

	USERIO_DBG(FEATURE_USERIO_SSD,SHIM_LOG_INTERFACE_EXIT,"Status: %d ",HDIStatus  );
	
	return HDIStatus;	
#endif 	
}


