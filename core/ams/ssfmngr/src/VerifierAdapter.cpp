#include <ssfmngr/inc/VerifierAdapter.h>
#include <amsportinglayer/inc/System.h>
#include <framework/inc/utils.h>
#include "amsDebug.h"

extern "C"{
#include "n3t009.h"
}	

#define BASE_CA_EVENT      0x00008000

AMS_DEBUG_DEFINE_FILE_INFO("VerifierAdapter.cpp");
/************************************************************************/
/* Get Instance                                                         */
/************************************************************************/
VerifierAdapter* VerifierAdapter::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("VerifierAdapter::GetInstance");

	static VerifierAdapter VerAdapter;
	return &VerAdapter;
}

/************************************************************************/
/* Get Card ID from verifier API (n3t009.h)                             */
/************************************************************************/
long VerifierAdapter::GetCardId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("VerifierAdapter::GetCardId");

	int stat;
	unsigned char dataBuffer[256];
	int dataLength;
	int dataOffset = 0;
	int descriptorOffset;
	unsigned char cardId[4];
	long lngCardId = 0;

	AMS_Memset(cardId, 0, 4);
  	stat = CaApi_GetCaEventPayload(BASE_CA_EVENT + CA_EV_CA_MODULE_CONFIG,	/*event_id*/
									0xffffffff,								/*payload_handle*/ 
									256,									/*allocated_length*/ 
									&dataLength,							/*filled_data_length*/ 
									dataBuffer);

	if (stat != 0 || dataLength > 256) {
		AMS_DEBUG_ERROR(("failed getting payload. stat=%d  dataLen=%d\n", stat, dataLength) );
		return -1;
	}

	while (dataOffset < dataLength) {        
		descriptorOffset = dataOffset;
		if ((unsigned short)dataBuffer[descriptorOffset] == VIEWING_CARD_CONFIG_DESCRIPTOR_TAG) {
			descriptorOffset++;										/* skip tag byte */
			descriptorOffset++;										/* skip length byte*/
			AMS_Memcpy(cardId, dataBuffer + descriptorOffset, 4);
		}
		dataOffset += (int) dataBuffer[dataOffset + 1] + 2;			/*   skip descriptor, 
																	add 2 for the tag and length bytes */
	}

	lngCardId = SetLong((char*)cardId);

	AMS_DEBUG_TRACE(("Row card Id: %02x%02x%02x%02x lngCardId: 0x%08X, cast cardid: 0x%08X\n", cardId[0], cardId[1], cardId[2], cardId[3], lngCardId, *((long*)cardId) ) );

	return lngCardId;
}
