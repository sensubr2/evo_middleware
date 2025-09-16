/******************************************************************************
 *
 * carng_util.c -- CA Range utilities source file
 *
 * Copyright (C) 2007 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/
#include "mcm_common.h"

#include "carng_util.h"
#include "carng_range.h"
#include "diag_log.h"

#include "systemconfig.h"
#include "systemconfig_common.h"

#define SYSTEM_COMMON_CONFIG_FILENAME						"systemcommon.cfg"
#define SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME	"MAX_MEDIA_CONNECTIONS"
#define MAX_LOCAL_RECORDINGS								"MAX_LOCAL_RECORDINGS"
#define MAX_LOCAL_PLAYBACKS									"MAX_LOCAL_PLAYBACKS"
#define MAX_SUBSTITUTED_PLAYBACKS							"MAX_SUBSTITUTED_PLAYBACKS"


#if 0
#undef DIAG_LOG_FN_ENTRY
#undef DIAG_LOG_INFO
#undef DIAG_LOG_WARN
#undef DIAG_LOG_ERROR
#undef DIAG_LOG_FATAL
#undef DIAG_LOG_PARAMS
#undef DIAG_LOG_RETURN
#undef DIAG_LOG_EVENT
#undef DIAG_LOG_FN_EXIT
#define DIAG_LOG_FN_ENTRY(x)         printf(" %s [CARNG] ENTRY \n",__func__);
#define DIAG_LOG_INFO(x,msg)         printf("[CARNG] %s INFO ", __func__); printf msg; printf("\n");
#define DIAG_LOG_WARN(x,msg)         printf("[CARNG] %s  WARN ", __func__); printf msg; printf("\n");
#define DIAG_LOG_ERROR(x,msg)        printf("[CARNG]  %s ERR ", __func__); printf msg; printf("\n");
#define DIAG_LOG_FATAL(x,msg)        printf("[CARNG] %s FATL ", __func__); printf msg; printf("\n");
#define DIAG_LOG_PARAMS(x,msg)       printf("[CARNG] %s  PARM ", __func__); printf msg; printf("\n");
#define DIAG_LOG_RETURN(x,msg)       printf("[CARNG] %s  RET ", __func__); printf msg; printf("\n");
#define DIAG_LOG_EVENT(x,msg)       printf("[CARNG]  %s EVENT ", __func__); printf msg; printf("\n");
#define DIAG_LOG_FN_EXIT(x,msg)      printf(" %s [CARNG] EXIT status[0x%x] \n",__func__,msg);
#endif



/*****************************Module lever variables*******************************/

static uint32_t					NumOfPlayback;
static uint32_t					NumOfRecording;
static uint32_t					NumOfSubstitutedPlayback;
static bool 					bParamsWereInit=false;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static bool fieldIsZero	(const uint8_t				   *pField,
						 unsigned int					fieldLength);

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
CARNG_STATUS CARNGUTL_initParams(void)
{
	DIAG_DECLARE_FUNCTION("CARNGUTL_initParams");

	CARNG_STATUS					carngStatus;
    SYSTEM_STATUS					sysStatus;
	SYSTEMCONFIG_HANDLE  			SystemCommonConfigFileHandle;

	SystemCommonConfigFileHandle 	= SYSTEMCONFIG_HANDLE_INVALID;
	carngStatus 					= CARNG_OK;

	if	(bParamsWereInit != false)
	{
		DIAG_LOG_ERROR(CarngGetDiagSegId(),("Parameters were already initialized" ));
		carngStatus = CARNG_ERROR;
	}
	if (carngStatus == CARNG_OK)
	{
		/* Open system config file */
		sysStatus = SYSTEMCONFIG_OpenFile(SYSTEM_COMMON_CONFIG_FILENAME, &SystemCommonConfigFileHandle);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			DIAG_LOG_ERROR(CarngGetDiagSegId(),("SYSTEMCONFIG_OpenFile Failed with status %s to open config file %s!",
												SYSTEMCONFIG_GetStatusString(sysStatus),
												SYSTEM_COMMON_CONFIG_FILENAME));
			carngStatus = CARNG_ERROR;
		}
	}
	if (carngStatus == CARNG_OK)
	{
		sysStatus =  SYSTEMCONFIG_GetIntegerValue(SystemCommonConfigFileHandle,
										      	SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
										      	MAX_LOCAL_RECORDINGS,
										      	&NumOfRecording);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			DIAG_LOG_ERROR(CarngGetDiagSegId(),("SYSTEMCONFIG_GetIntegerValue Failed with status %s section %s variable $s",
												SYSTEMCONFIG_GetStatusString(sysStatus),
												SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
												MAX_LOCAL_RECORDINGS));
			carngStatus = CARNG_ERROR;
		}
	}
	if (carngStatus == CARNG_OK)
	{
		sysStatus =  SYSTEMCONFIG_GetIntegerValue(SystemCommonConfigFileHandle,
										      	SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
										      	MAX_LOCAL_PLAYBACKS,
										      	&NumOfPlayback);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			DIAG_LOG_ERROR(CarngGetDiagSegId(),("SYSTEMCONFIG_GetIntegerValue failed with status %s section %s variable $s",
												SYSTEMCONFIG_GetStatusString(sysStatus),
												SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
												MAX_LOCAL_PLAYBACKS));
			carngStatus = CARNG_ERROR;
		}
	}
	if (carngStatus == CARNG_OK)
	{
		sysStatus =  SYSTEMCONFIG_GetIntegerValue(SystemCommonConfigFileHandle,
										      	SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
										      	MAX_SUBSTITUTED_PLAYBACKS,
										      	&NumOfSubstitutedPlayback);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			DIAG_LOG_ERROR(CarngGetDiagSegId(),("SYSTEMCONFIG_GetIntegerValue failed with status %s section %s variable $s",
												SYSTEMCONFIG_GetStatusString(sysStatus),
												SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
												MAX_SUBSTITUTED_PLAYBACKS));
			carngStatus = CARNG_ERROR;
		}
	}
	if (carngStatus == CARNG_OK)
	{
		sysStatus = SYSTEMCONFIG_CloseFile(SystemCommonConfigFileHandle);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			DIAG_LOG_ERROR(CarngGetDiagSegId(),("SYSTEMCONFIG_CloseFile Failed with status %s " ,
												SYSTEMCONFIG_GetStatusString(sysStatus)));
			carngStatus = CARNG_ERROR;
		}
	}
	if (carngStatus == CARNG_OK)
	{
		bParamsWereInit=true;
		DIAG_LOG_INFO(CarngGetDiagSegId(),
					  ("Num of playback=%lu, Num of recording=%lu",
					  NumOfPlayback,
					  NumOfRecording));
	}
	return carngStatus;
}

/*===========================================================================*/
CARNG_STATUS CARNGUTL_GetParameter(const CARANGE_PARAMS_TYPE	paramsType,
								 	uint32_t * value)
{
	DIAG_DECLARE_FUNCTION("CARNGUTL_GetParameter");


	CARNG_STATUS					carngStatus;

	carngStatus = CARNG_OK;

	if (!bParamsWereInit)
	{
		DIAG_LOG_ERROR(CarngGetDiagSegId(),("Parameters were not initialized yet, need to call CARNGUTL_initParams before calling CARNGUTL_GetParameter"));
		return CARNG_ERROR;
	}

	switch (paramsType)

	{
		case CARNG_PARAMS_TYPE_NUM_OF_PLAYBACK:
			*value = NumOfPlayback;
			break;

		case CARNG_PARAMS_TYPE_NUM_OF_RECORDING:
			*value = NumOfRecording;
			break;

		case CARNG_PARAMS_TYPE_NUM_OF_SUBSTITUTED_PLAYBACKS:
			*value = NumOfSubstitutedPlayback;
			break;

		default:
			DIAG_LOG_ERROR(CarngGetDiagSegId(),("paramsType %d, is not supported", paramsType));
			carngStatus = CARNG_ERROR;
			break;
	}

	return carngStatus;
}


/*===========================================================================*/
CARNG_STATUS CARNGUTL_ConvertMsbToInteger	(const uint8_t		   *pMsbBuffer,
											 uint32_t				msbLength,
											 void				   *pInt,
											 uint32_t				intLength)
{
	CARNG_STATUS	carngStatus;
	int32_t			intHigh;
	uint32_t		intValue;

	carngStatus = CARNG_OK;

	/*
	  If the MSB string is longer than the integer, it can be converted only if
	  the excess bytes are all 0.
	 */
	if (msbLength > intLength)
	{
		if (fieldIsZero((const uint8_t *)pMsbBuffer, (unsigned int)(msbLength - intLength))
			== false)
		{
			carngStatus = CARNG_ERROR;
		}
		else
		{
			pMsbBuffer	+= msbLength - intLength;
			msbLength	 = intLength;
		}
	}

	/*
	  For xint64_t, recursively call this function to convert the most
	  significant part, and then continue below to convert the least
	  significant.
	 */
	if (carngStatus == CARNG_OK)
	{
		if (msbLength > sizeof(intValue))
		{
			carngStatus = CARNGUTL_ConvertMsbToInteger(
									pMsbBuffer,
									(msbLength - sizeof(intValue)),
									&intHigh,
									sizeof(intHigh));

			if (carngStatus == CARNG_OK)
			{
				pMsbBuffer	+= msbLength - sizeof(intValue);
				msbLength	 = sizeof(intValue);
			}
		}
		else
		{
			intHigh = 0;
		}
	}

	/*
	  Copy the string to an integer, starting from the *most* signficant byte
	  and from the *start* of the string.
	 */
	if (carngStatus == CARNG_OK)
	{
		intValue = 0U;
		while (msbLength-- > 0U)
		{
			intValue = (intValue << 8) + (uint32_t) *(pMsbBuffer++);
		}

		/*
		  Now convert the integer to the specified length.
		 */
		switch (intLength)
		{
		case sizeof(uint8_t):
			*((uint8_t *) pInt)	= (uint8_t) intValue;
			break;
		case sizeof(uint16_t):
			*((uint16_t *) pInt)	= (uint16_t) intValue;
			break;
		case sizeof(uint32_t):
			*((uint32_t *) pInt)	= intValue;
			break;
		case sizeof(xint64_t):
			/* the variable intHigh was initialized */
			/*lint -save -e644 */
			(*((xint64_t *) pInt)) = i32_to_xint64_t(intHigh, intValue);
			/*lint +e644 */
			break;
		default:
			carngStatus = CARNG_ERROR;
		}
	}

	return(carngStatus);
}

/*===========================================================================*/
CARNG_STATUS CARNGUTL_ConvertIntegerToMsb	(const void		   *pInt,
											 uint8_t		   *pMsbBuffer,
											 uint32_t			length)
{
	CARNG_STATUS	carngStatus;
	int32_t			intHigh;
	uint32_t		intValue;

	carngStatus = CARNG_OK;

	/*
	  First convert the integer to a known fixed length.
	 */
	switch (length)
	{
	case sizeof(uint8_t):
		intValue = (uint32_t) *((uint8_t *) pInt);
		break;
	case sizeof(uint16_t):
		intValue = (uint32_t) *((uint16_t *) pInt);
		break;
	case sizeof(uint32_t):
		intValue = *((uint32_t *) pInt);
		break;
	case sizeof(xint64_t):
		/*
		  For xint64_t, recursively call this function to convert the most
		  significant part, and then continue below to convert the least
		  significant.
		 */
		intHigh		= xint64_t_high((xint64_t *) pInt);
		intValue	= xint64_t_low((xint64_t *) pInt);
		carngStatus = CARNGUTL_ConvertIntegerToMsb(&intHigh, pMsbBuffer, sizeof(intHigh));

		if (carngStatus == CARNG_OK)
		{
			pMsbBuffer	+= sizeof(intHigh);
			length		-= sizeof(intHigh);
		}
		break;
	default:
		carngStatus = CARNG_ERROR;
	}

	/*
	  Now copy the integer into the string, starting from the *least* signficant
	  byte and from the *end* of the string.
	 */
	if (carngStatus == CARNG_OK)
	{
		pMsbBuffer += length;
		while (length-- > 0U)
		{
			/* the variable intValue was initialized */
			/*lint -save -e644 */
			*(--pMsbBuffer)	= (uint8_t) (intValue & 0xFFU);
			/*lint +e644 */
			intValue	= intValue >> 8;
		}
	}

	return(carngStatus);
}

/****************************** LOCAL FUNCTION *******************************/

/******************************************************************************
 *
 * fieldIsZero -- check whether field contains all zeros
 *
 * This function is called to determine whether or not all the bytes in a field
 * are zero.
 *
 * INPUTS
 *		pField					-> field to check
 *		fieldLength				number of bytes in the field
 *
 * OUTPUTS
 *		returns				True if the bytes are all zero,
 *							False if not
 *
 ******************************************************************************/

static bool fieldIsZero	(const uint8_t				   *pField,
						 unsigned int					fieldLength)
{
	bool	isAllZero;

	isAllZero = true;

	while (   (fieldLength-- > 0U)
		   && (isAllZero == true))
	{
		if (*(pField++) != (uint8_t)('\0'))
		{
			isAllZero = false;
		}
	}

	return(isAllZero);
}

