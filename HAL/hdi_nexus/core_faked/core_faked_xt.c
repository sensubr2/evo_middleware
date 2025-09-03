
//#include <common.h>
#include <ucos.h>

/* header files at settop */
#include "bstd.h"
#include "bkni.h"

#include "xtvtypes.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdivideo.h"

/* Make it greater that the #of demux dev. expected */
#define cMAX_FAKE_DATA_SIZE 16
typedef struct tCoreFakeData 
	{
	ULONG               DemuxCap;
		/*	ULONG               SatTunerCap;*/
  } tCoreFakeData;

tCoreFakeData  CoreFakeData[cMAX_FAKE_DATA_SIZE];
	

HDI_STATUS CORESetRfRangeXt  (RF_FRONT_ENDS front_end,
                              DEVICE_NO device_no,
                              ULONG min_frequency,
							  ULONG max_frequency)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORESetDemuxesXt (DEVICE_NO demuxes)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORESetDemuxCapabilitiesXt (DEVICE_NO device_no,
									   DEMUX_CAPABILITY *capabilties)
{
	BKNI_Printf("CORESetDemuxCapabilitiesXt : %d %08lx.\n",
							device_no, 		*capabilties);
	CoreFakeData[device_no].DemuxCap = (capabilties->capability);
	return OK;
}

HDI_STATUS CORERequestPesTransferXt (DEVICE_NO device_no,
								             UBYTE pes_data_filter_id,
								             USHORT filter_qualifier,
								             USHORT length,
											 PACKET_TRANSFER_PARAMS *buffer_params_p)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS COREPesTransferredXt (DEVICE_NO device_no,
					                     UBYTE pes_data_filter_id,
										 USHORT filter_qualifier)
{
	return FEATURE_NOT_IMPLEMENTED;
}

/* Xt related call back */
#include "hx_vcr.h"
HDI_STATUS CORESetPlaySpeedLimitsXt(LONG minspeed,
		                                  LONG maxspeed,
		                                  ULONG step_granularity)
{
	return FEATURE_NOT_IMPLEMENTED;
}

#if 0
HDI_STATUS COREResolveXconnectionXt (XCONNECTION xconnection,
					                       DEVICE_NO *demux_device_p,
                					       PRODUCER_DEV_TYPE *prod_type_p,
					                       DEVICE_NO *prod_device_p,
					                       CONSUMER_DEV_TYPE *cons_type_p,
					                       DEVICE_NO *cons_device_p)
{
	return FEATURE_NOT_IMPLEMENTED;
}
#endif

HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection,
									USHORT data_length,
									UBYTE *PmtData)
{
	return FEATURE_NOT_IMPLEMENTED;
}



HDI_STATUS CORESetAVDecodersXt (DEVICE_NO  av_decoders)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORESetDecoderCapabilitiesXt(DEVICE_NO device_no,
				                               DECODER_CAPABILITY *capabilities)
{

	
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORESetDecoderOutputXt(DEVICE_NO device_no,
				                               DECODER_OUTPUT_CAPABILITY *capabilities)
{
	return FEATURE_NOT_IMPLEMENTED;
}

/* for hdifrontend_sat.c */
HDI_STATUS CORESetLnbSupportedModesXt(RF_FRONT_ENDS front_end,
				DEVICE_NO device_no,
				BOOLEAN voltage,
                BOOLEAN current,
                BOOLEAN pulse)
	{
	BKNI_Printf("CORESetLnbSupportedModesXt %d %d %d %d %d.\n",
							front_end, 	device_no, 	voltage, current, pulse);			
	/* At this time I am assuming that a simple boolean is enough */
	/*CoreFakeData[device_no].SatTunerCap = voltage & current;*/
	return  OK /*FEATURE_NOT_IMPLEMENTED*/;
}	/* end of CORESetLnbSupportedModesXt() */

HDI_STATUS COREDiseqcResponseXt (DEVICE_NO device_no,
										USHORT response_len,
										const UBYTE *response,
										TAG tag)
{
	return OK;
}

HDI_STATUS COREFTMResponse(USHORT response_len, UBYTE *response_p) 
{ 
	return OK;
}

/***************************************************************************
FakeCOREGetTunerInfo:
	This function a demux_device number based on the tuner capabilities
	set by the front end driver with the CORESetDemuxCapabilitiesXt. This
  demux_dev number can be used by simple_av and other programs can use to 
  program demux_dev number.

Input :
	FrontEnd :      Type of front end SATELLITE/TERRESTRIAL
  TransPortMode : DIRECTV_TRANSPORT / MPEG2_TRANSPORT
  *pUseTunerNum : In the case of satellite this is the tuner number that the 
     program wishes to use. In the case of TERRESTRIAL this will be the
     tuner value (RF_DEV*) returned.
  *pDemuxDevice : The demux device that should be used for this tuner.

Output :
  *pDemuxDevice : Filled in value of demux device number
  
Returns :
  OK if the demux device with the right characteristics founf. 
  NOT_OK otherwise

***************************************************************************/
HDI_STATUS FakeCOREGetTunerInfo
	(
	RF_FRONT_ENDS      FrontEnd,      /* In */
  DEVICE_NO          *pUseTunerNum, /* In/Out RF_DEV0/1/2 */
	DEVICE_NO          *pDemuxDevice  /* Out */
	)
	{
	UBYTE             Count;
  BOOLEAN           FoundIt;
  ULONG             TransportBitmap;
  ULONG             FrontEndBitmap;
  ULONG             Temp;
  HDI_STATUS        HdiStatus;


	FoundIt = FALSE;
	TransportBitmap = 0;
	FrontEndBitmap = 0;

	if (FrontEnd == SATELLITE)
		{
		/* 
		RF_DEV1 = primary
		RF_DEV0 = secondary
		here :
		DMC_SAT_FRONTEND_1 = primary,
		DMC_SAT_FRONTEND_0 = secondary */

		/* Pick front end bitmap we are looking for */
		FrontEndBitmap = 
			(*pUseTunerNum == 3/* RF_DEV3*/) ? DMC_SAT_FRONTEND_3 : 
			(*pUseTunerNum == 2/* RF_DEV2*/) ? DMC_SAT_FRONTEND_2 : 
			(*pUseTunerNum == 1/* RF_DEV1*/) ? DMC_SAT_FRONTEND_1 :
			DMC_SAT_FRONTEND_0/* RF_DEV0*/;
      }
	else
	if (FrontEnd == TERRESTRIAL)
		{
		/* Pick front end bitmap we are looking for */
		/* Only one front end should be enabled. But we will pick
		 for any of them here and then decide later which one
		it is that is really there*/
		FrontEndBitmap = DMC_DTTV_FRONTEND_3 |
				DMC_DTTV_FRONTEND_2 |
				DMC_DTTV_FRONTEND_1 |
				DMC_DTTV_FRONTEND_0;
	   }
	/* Now find the demux device to use */
	FoundIt = FALSE;
	for (Count = 0; (Count < cMAX_FAKE_DATA_SIZE) && (!FoundIt); Count++)
		{
		if (FrontEnd == TERRESTRIAL)
			{
			if ((CoreFakeData[Count].DemuxCap & TransportBitmap) &&
				  (CoreFakeData[Count].DemuxCap & FrontEndBitmap))
				{
				*pDemuxDevice = Count;
				FoundIt = TRUE;

				/* For terrestrial we need to extract the tuner
					 number from the bitmap as well */
				Temp = CoreFakeData[Count].DemuxCap & FrontEndBitmap;
			  *pUseTunerNum = 
			    (Temp & DMC_DTTV_FRONTEND_3) ? 3/*RF_DEV3*/ :
			    (Temp & DMC_DTTV_FRONTEND_2) ? 2/*RF_DEV2*/ :
					(Temp & DMC_DTTV_FRONTEND_1) ? 1/*RF_DEV1*/ :
			    0/*RF_DEV0*/;
				}
			}
		else
		if (FrontEnd == SATELLITE)
			{
			if ((CoreFakeData[Count].DemuxCap & TransportBitmap) &&
				  (CoreFakeData[Count].DemuxCap & FrontEndBitmap))
				{
					/*BKNI_Printf("Found : Cur = %08x Transport = %08x FrontEnd = %08x.\n",
						CoreFakeData[Count].DemuxCap, TransportBitmap, FrontEndBitmap);*/
				*pDemuxDevice = Count;
					
				FoundIt = TRUE;
				}
			else
				{
				/*BKNI_Printf("Not Found : Cur = %08x Transport = %08x FrontEnd = %08x.\n",
					CoreFakeData[Count].DemuxCap, TransportBitmap, FrontEndBitmap);*/
				}
			}
		}

	if (FoundIt)
		HdiStatus = OK;
	else
		HdiStatus = NOT_OK;

	return(HdiStatus);
	 
	}



