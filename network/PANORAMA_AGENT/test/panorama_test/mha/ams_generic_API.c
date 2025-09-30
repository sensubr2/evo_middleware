

#include "pan_common.h"
#include "pan_ams.h"
#include "ams_generic_API_.h"
#include <stdio.h>
#include <stdbool.h>

#define AMS_MAX_PAYLOAD_LEN 1024

#define AMS_MAX_PARAM_SIZE 255
#define AMS_MAX_PARAM_HEADER_SIZE 3

typedef struct _AMS_API_PARAM_BAG{
    unsigned char payload[AMS_MAX_PAYLOAD_LEN];
    uint32_t cursor;
	uint32_t self;
	AMS_API_REPORTING_COMP	reporting_comp;
	AMS_API_EVENT_TYPE event_type;
}AMS_API_PARAM_BAG;

static AMS_API_PARAM_BAG ams_pbags[AMS_API_PARAM_DATA_HANDLE_MAX];

static void PutLong(const unsigned long value, unsigned char *buf);
static void PutShort(const unsigned short value, unsigned char *buf);
static bool isValid(AMS_API_PARAM_BAG *pPbag, AMS_API_PARAM_DATA_HANDLE handle, uint32_t sizeRequired);

static void PutLong(const unsigned long value, unsigned char *buf)
{
	buf[3] = (unsigned char)((unsigned long) value & 0xffu);
	buf[2] = (unsigned char)(((unsigned long)value >> 8 )  & 0xffu);
	buf[1] = (unsigned char)(((unsigned long)value >> 16 ) & 0xffu);
	buf[0] = (unsigned char)(((unsigned long)value >> 24 ) & 0xffu);
	return;
}
static void PutShort(const unsigned short value, unsigned char *buf)
{
	buf[1] = (unsigned char)((unsigned short)value          & 0xFFu);
	buf[0] = (unsigned char)(((unsigned short)value >> 8 )  & 0xFFu);
	return;
}

static bool isValid(AMS_API_PARAM_BAG * pPbag, AMS_API_PARAM_DATA_HANDLE handle, uint32_t sizeRequired)
{
	//PANOS_DECLARE_FUNCTION("AMS_API_Event");
	if (handle>=AMS_API_PARAM_DATA_HANDLE_MAX)
	{
		//PANOS_LOG_ERROR("PBAG object %d out-of-range!", handle);
		return false;
	}
	if (pPbag->self != handle || pPbag->event_type == AMS_API_EVENT_UNDEF)
	{
		//PANOS_LOG_ERROR("PBAG object %d not initialized!", handle);
		return false;
	}
	if (pPbag->cursor+sizeRequired > AMS_MAX_PAYLOAD_LEN || sizeRequired>(AMS_MAX_PARAM_SIZE+AMS_MAX_PARAM_HEADER_SIZE))
	{
		//PANOS_LOG_ERROR("PBAG %d is full, cannot add parameter!", handle);
		return false;
	}
	return true;
}

/*===========================================================================*/
/**  @brief Create Generic parameters data.
*
*  @param[in]	eventType	The type of the Application event
*  @param[out]  pHandle		returned paramData handle
*
*  @retval #AMS_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AMS_API_ParamDataCreate(AMS_API_PARAM_DATA_HANDLE *pHandle,
									  AMS_API_REPORTING_COMP	reporting_comp,
									AMS_API_EVENT_TYPE		event_type)
{
	uint32_t i;
	//PANOS_DECLARE_FUNCTION("AMS_API_ParamDataCreate");

	if (event_type == AMS_API_EVENT_UNDEF)
	{
		//PANOS_LOG_ERROR("invalid event type");
		return AMS_API_STATUS_FAILURE;
	}
	for (i=0;i<AMS_API_PARAM_DATA_HANDLE_MAX;++i)
	{
		if (ams_pbags[i].event_type == AMS_API_EVENT_UNDEF)
		{
			ams_pbags[i].self=i;
			ams_pbags[i].reporting_comp=reporting_comp;
			ams_pbags[i].event_type=event_type;
			*pHandle=i;
			return AMS_API_STATUS_OK;
		}
	}
	//PANOS_LOG_ERROR("too many PBAG objects in use!");
	return AMS_API_STATUS_FAILURE;
}

/*===========================================================================*/
/**  @brief Set uint32_t Param in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] paramName	                The Parameters name
*  @param[in] paramData	                The Parameters data

*
*  @retval #AMS_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
AMS_API_STATUS AMS_API_SetU32Param(AMS_API_PARAM_DATA_HANDLE handle,
				   AMS_API_PARAM_NAME paramName,
				   unsigned long paramData)
{
	static uint32_t size=4U;
	AMS_API_PARAM_BAG *pPbag= &ams_pbags[handle];
	if (!isValid (pPbag,handle,AMS_MAX_PARAM_HEADER_SIZE+size))
	{
		return AMS_API_STATUS_FAILURE;
	}
	pPbag->payload[pPbag->cursor]=paramName;
	pPbag->cursor+=1;
	PutShort(size, &(pPbag->payload[pPbag->cursor]) );
	pPbag->cursor+=2;
	PutLong(paramData, &(pPbag->payload[pPbag->cursor]) );
	pPbag->cursor+=size;
	return AMS_API_STATUS_OK;
}


/*===========================================================================*/
/**  @brief Set uint16_t Param in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] paramName	                The Parameters name
*  @param[in] paramData	                The Parameters data

*
*  @retval #AMS_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
SYSTEM_STATUS AMS_API_SetU16Param(AMS_API_PARAM_DATA_HANDLE handle,
										 AMS_API_PARAM_NAME paramName,
										 uint16_t paramData)
{
	static uint32_t size=2U;
	AMS_API_PARAM_BAG *pPbag= &(ams_pbags[handle]);
	if (!isValid (pPbag,handle,AMS_MAX_PARAM_HEADER_SIZE+size))
	{
		return AMS_API_STATUS_FAILURE;
	}
	pPbag->payload[pPbag->cursor]=paramName;
	pPbag->cursor+=1;
	PutShort(size, &(pPbag->payload[pPbag->cursor]) );
	pPbag->cursor+=2;
	PutShort(paramData, &(pPbag->payload[pPbag->cursor]) );
	pPbag->cursor+=size;
	return AMS_API_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Set uint8_t Param in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] paramName	                The Parameters name
*  @param[in] paramData	                The Parameters data

*
*  @retval #AMS_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
SYSTEM_STATUS AMS_API_SetU8Param(AMS_API_PARAM_DATA_HANDLE handle,
										 AMS_API_PARAM_NAME paramName,
										 uint8_t paramData)
{
	static uint32_t size=1U;
	AMS_API_PARAM_BAG *pPbag=&ams_pbags[handle];
	if (!isValid (pPbag,handle,AMS_MAX_PARAM_HEADER_SIZE+size))
	{
		return AMS_API_STATUS_FAILURE;
	}
	pPbag->payload[pPbag->cursor]=paramName;
	pPbag->cursor+=1;
	PutShort(size, &(pPbag->payload[pPbag->cursor]) );
	pPbag->cursor+=2;
	pPbag->payload[pPbag->cursor]=paramData;
	pPbag->cursor+=size;
	return AMS_API_STATUS_OK;
}


/*===========================================================================*/
/**  @brief Set string Param in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] paramName	                The Parameters name
*  @param[in] stringLen                 Length of string (up to 255) 
*  @param[in] paramData	                The Parameters data
*
*  @retval #AMS_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
AMS_API_STATUS AMS_API_SetStringParam(AMS_API_PARAM_DATA_HANDLE handle,
					  AMS_API_PARAM_NAME paramName,
                                           unsigned short  stringLen,
					  const unsigned char *paramData)
{
	int i=0;
	AMS_API_PARAM_BAG *pPbag=&ams_pbags[handle];
	if (!isValid (pPbag,handle,AMS_MAX_PARAM_HEADER_SIZE+stringLen))
	{
		return AMS_API_STATUS_FAILURE;
	}
	pPbag->payload[pPbag->cursor]=paramName;
	pPbag->cursor+=1;
	PutShort(stringLen, &(pPbag->payload[pPbag->cursor]) );
	pPbag->cursor+=2;
	for (i=0;i<stringLen;++i)
	{
		pPbag->payload[pPbag->cursor++]=paramData[i];

	}
	return AMS_API_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Request to process AMS API events.
*
*  @param[in] handle The paramData handle containing the parameters for processing the event
*
*  @retval #AMS_API_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS AMS_API_ParamDataProcessEvent(AMS_API_PARAM_DATA_HANDLE handle)
{	
	AMS_API_PARAM_BAG *pPbag=&ams_pbags[handle];
	int i=0;
	//PANOS_DECLARE_FUNCTION("AMS_API_ParamDataCreate");

	if (!isValid (pPbag,handle,0U))
	{
		return AMS_API_STATUS_FAILURE;
	}
	printf("\n###Printing payload###\n");
	for (i=0;i< pPbag->cursor;++i)
	{
		printf("%02x ",pPbag->payload[i]);
	}
	printf("\n###Done Printing payload###\n");
	return AMS_API_Event(pPbag->reporting_comp, pPbag->event_type, pPbag->cursor, pPbag->payload);
}


/*===========================================================================*/
/**  @brief Destroy parameters data
*
*  @param[in] paramDataHandle			The paramData handle
*
*  @retval #AMS_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AMS_API_ParamData_Destroy(AMS_API_PARAM_DATA_HANDLE paramDataHandle)
{
	AMS_API_PARAM_BAG *pPbag=&ams_pbags[paramDataHandle];
	if (isValid (pPbag,paramDataHandle,0U))
	{
		pPbag->event_type = AMS_API_EVENT_UNDEF;
		pPbag->self = AMS_API_PARAM_DATA_HANDLE_MAX;
	}
	return AMS_API_STATUS_OK;
}

AMS_API_STATUS AMS_API_Init(unsigned long task_priority)
{
	return AMS_API_STATUS_OK;
}


AMS_API_STATUS AMS_API_Event(
							AMS_API_REPORTING_COMP	reporting_comp,
							AMS_API_EVENT_TYPE		event_type,
							unsigned short			payload_length,
							unsigned char			*event_payload )
{
	return AMS_API_STATUS_OK;
}

