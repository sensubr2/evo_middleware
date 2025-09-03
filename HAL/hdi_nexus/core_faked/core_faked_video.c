#include <stdio.h>
//#include <common.h>
#include <ucos.h>

#include "bstd.h"
#include "bkni.h"

/* header files at settop */
#include "bstd.h"
#include "bkni.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"

HDI_STATUS COREVideoFrameTick (void)
{
	return FEATURE_NOT_IMPLEMENTED;
}


HDI_STATUS                                                             
CORERequestVideoUserDataTransferXt(DEVICE_NO decoder,
								   VIDEO_USER_DATA data_field,
								   USHORT pict_length,
								   USHORT ud_length,
								   VIDEO_USER_DATA_BUFFER *buffer_params_p)
{
	static int first = 1;
	static VIDEO_USER_DATA_BUFFER bufferParams;

	if(first)
	{
		bufferParams.pict_coding_ext.write_p = BKNI_Malloc(4096);
		bufferParams.pict_coding_ext.buffer_start_p = bufferParams.pict_coding_ext.write_p;
		bufferParams.user_data.write_p = BKNI_Malloc(4096);
		bufferParams.user_data.buffer_start_p = bufferParams.user_data.write_p;
		first = 0;
	}
	*buffer_params_p = bufferParams;
	return OK;
}

HDI_STATUS
COREVideoUserDataTransferredXt(DEVICE_NO decoder, VIDEO_USER_DATA user_data_field)
{
	return OK;
}

HDI_STATUS
CORERequestEEDIDBufferXt (USHORT length, void **buffer)
{
	printf("Allocating EEDID buffer\n");
	*buffer = BKNI_Malloc(length);
	if (*buffer == NULL) {
		return NOT_OK;
	}
	return OK;
}

HDI_STATUS
COREReceivedEEDID (USHORT length, void * buffer)
{
	int i;
	UBYTE * pData = (UBYTE *)buffer;

	printf("Received EEDID buffer\n");
	for (i = 0; i < 16; i++) {
		printf("%02x ", pData[i]);
	}
	printf("\n");
	BKNI_Free(buffer);
	return OK;
}

HDI_STATUS COREVideoFieldFrameTickXt
  (
	const USHORT num_args,
	DEVICE_NO    device_no,
	BOOLEAN      frame,
	const UBYTE *AVC_string_p,
	...
	)
{
	BKNI_Printf("%s.\n", AVC_string_p);
	return OK;
}


HDI_STATUS CORESetSDAnalogOutCapabilities(SD_ANALOG_OUTPUT_CAPABILITY *capabilities)
{
	return OK;
}
