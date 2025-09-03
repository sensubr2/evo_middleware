#include <stdio.h>
#include "harm_api.h"
#include "ndstypes.h"
#include "nsk2hdi.h"

#define TRUE 1
#define FALSE 0 

extern int RealVerifier; /* defined in harm_api.c */

NDS_UBYTE	*EmmBuf[2];
NDS_UBYTE	EmmBufCounter=0, EcmBufCounter=0;

CONTROL_DATA ControlData[8];

ECM_MESSAGE EcmMessage[4];

int ReleaseEMM = TRUE, ReleaseECM = TRUE, TwoDiffKeys = FALSE;

extern unsigned int num_of_emms;
extern unsigned int ecm_test_num;
extern unsigned int emm_test_num;
extern unsigned int des_test_num;

extern CARD_INSERTED_CB_FN      *NSK2HARM_CardInserted;
extern CARD_REMOVED_CB_FN * NSK2HARM_CardRemoved ;
extern SET_SCR_HW_INF_CB_FN     *NSK2HARM_SetScreaderHwInfo;

extern int ResetEcmCounter;

#ifndef REAL_VERIFIER
NDS_STATUS32 NSK2HDX_SetScreaderHwInfo(NDS_ULONG *screader_ids, NDS_ULONG number_of_screaders)
{
	NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;

    if (NSK2HARM_SetScreaderHwInfo != NULL)
    {
        NSK2HARM_SetScreaderHwInfo(screader_ids, number_of_screaders);
    }

	return status;
}

NDS_STATUS32 NSK2HDX_SetEmmHwInfo(NDS_ULONG num_emm_buffers)
{
	NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;

	status = NSK2HARM_SetEmmHwInfo(num_emm_buffers);

	return status;
}

NDS_STATUS32 NSK2HDX_SetEcmHwInfo(NDS_ULONG num_ecm_buffers)
{
	NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;

	status = NSK2HARM_SetEcmHwInfo(num_ecm_buffers);

	return status;
}
#endif /* REAL_VERIFIER */

NDS_STATUS32 NSK2HDX_CardInserted(NDS_ULONG screader_id)
{
	NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;
	
#ifdef REAL_VERIFIER	
	if(RealVerifier)
		return _NSK2HDX_CardInserted(screader_id);
#endif
	if(NSK2HARM_CardInserted)
		NSK2HARM_CardInserted(screader_id);

	return status;
}

NDS_STATUS32 NSK2HDX_CardRemoved(NDS_ULONG screader_id)
{
	NDS_STATUS32 status = NSK2HDI_STATUS_OK;

#ifdef REAL_VERIFIER
	if(RealVerifier)
		return _NSK2HDX_CardRemoved(screader_id);
#endif
	if(NSK2HARM_CardRemoved)
	NSK2HARM_CardRemoved(screader_id);

	return status;
}

NDS_STATUS32 NSK2HDX_CardError(NDS_ULONG screader_id)
{
	NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;

#ifdef REAL_VERIFIER
	if(RealVerifier)
		return _NSK2HDX_CardError(screader_id);
#endif

	status = NSK2HARM_CardError(screader_id);

	return status;
}


extern EMM_ARRIVED_CB_FN * NSK2HARM_EmmArrived;

NDS_STATUS32 NSK2HDX_EmmArrived (NDS_ULONG x_connection, NDS_UBYTE *emm_buf)
{
	NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;

    if(des_test_num == 660 || des_test_num == 662 )
    {
        printf("des_test_num %d - num_of_emms %d, emm_buf[29] %x, emm_buf[30] %x\n",des_test_num, num_of_emms,  emm_buf[29], emm_buf[30]);
		num_of_emms++;
	}
#ifdef REAL_VERIFIER
	if(RealVerifier)
		return _NSK2HDX_EmmArrived (x_connection, emm_buf);
#endif
	if(emm_test_num) {

        /*printf ("RAHDBG::emm_test_num = %u \n",emm_test_num); */

		NSK2HARM_EmmArrived(x_connection, emm_buf);
		if(ReleaseEMM) {
		
            EmmBufCounter = 0;
            /*printf ("RAHDBG::ReleaseEMM = %u \n",ReleaseEMM); */
			
			status = NSK2HDX_EmmProcessingFinished(emm_buf);

		} else {
			
            /*printf ("RAHDBG::ReleaseEMM = %u \n",ReleaseEMM);*/

			EmmBuf[EmmBufCounter++] = emm_buf;
		}
	
	} else {

        /*printf ("RAHDBG::emm_test_num = %u \n",emm_test_num);*/

		status = NSK2HDX_EmmProcessingFinished(emm_buf);

	}
	return status;
}

extern EMM_BUFF_OVERFLOW_CB_FN * NSK2HARM_EmmBufferOverflow;

NDS_STATUS32 NSK2HDX_EmmBufferOverflow (NDS_ULONG x_connection)
{
	NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;
#ifdef REAL_VERIFIER
  	if(RealVerifier)
	return _NSK2HDX_EmmBufferOverflow(x_connection);
#endif
    if ( NULL != NSK2HARM_EmmBufferOverflow )
    {
	NSK2HARM_EmmBufferOverflow(x_connection);
    }
    else
    {
	    status = NSK2HDI_STATUS_FAILED;
    }

	return status;
}

extern ECM_ARRIVED_CB_FN * NSK2HARM_EcmArrived;

NDS_STATUS32 NSK2HDX_EcmArrived (NDS_ULONG x_connection, NDS_USHORT ecm_pid, NDS_UBYTE *ecm_buf, NDS_UBYTE polarity)
{

    NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;
	static ecm_count = 0;
	static num_of_ecms_vid = 0, num_of_ecms_aud = 0;
unsigned int i;
    unsigned char ca_value[4] = {0x01, 0x00, 0x02, 0x00};
    int VideoCmChannelHandle=0;
    int AudioCmChannelHandle=0;

	if(RealVerifier)
		return _NSK2HDX_EcmArrived (x_connection, ecm_pid, ecm_buf, polarity);

    if(ResetEcmCounter) {
        ResetEcmCounter = FALSE;
        ecm_count = 0;
    }

    printf("%s - des_test_num %d x_connection = %d, ecm_pid = %04x, type is %s (%d)\n", __FUNCTION__, des_test_num,
    x_connection, ecm_pid, polarity == 1? "odd": "even", polarity);

	if(des_test_num) 
    {

		ecm_count++;

		if(!TwoDiffKeys) {

            if(des_test_num == 771 ) {

                switch(ecm_count) {
			
					case 1:
                        status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
			            status = HDX_ExtendedSetDescrambler(x_connection, 0x280, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
                        break;

                    case 2:

                        break;

                    case 3:
                        status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
			            status = HDX_ExtendedSetDescrambler(x_connection, 0x280, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
                        break;

                    case 4:

                        break;
                }

            } else {
                
                if(des_test_num == 774) {
    
                    status = HDX_SetCaValue(x_connection, ca_value[ecm_count-1]);
                }

                if(des_test_num == 779) {

                    if(ecm_count == 2) {
                        
                        status = NSK2HARM_SetSecondaryCMChannel(x_connection, 0x200, &VideoCmChannelHandle);
                        if (status) {
                            printf("NSK2HARM_SetSecondaryCMChannel() failed (%d)\n", status );
                        }

                        status = HARM2HDI_CmChannelDevice_InvalidateKeys(VideoCmChannelHandle);
                        if (status) {
                            printf("HARM2HDI_CmChannelDevice_InvalidateKeys() failed (%d)\n", status );
                        }

                        status = HARM2HDI_CmChannelDevice_Close(VideoCmChannelHandle);
                        if (status) {
                            printf("HARM2HDI_CmChannelDevice_Close() failed (%d)\n", status );
                        }

                        status = NSK2HARM_SetSecondaryCMChannel(x_connection, 0x280, &AudioCmChannelHandle);
                        if (status) {
                            printf("NSK2HARM_SetSecondaryCMChannel() failed (%d)\n", status );
                        }

                        status = HARM2HDI_CmChannelDevice_InvalidateKeys(AudioCmChannelHandle);
                        if (status) {
                            printf("HARM2HDI_CmChannelDevice_InvalidateKeys() failed (%d)\n", status );
                        }

                        status = HARM2HDI_CmChannelDevice_Close(AudioCmChannelHandle);
                        if (status) {
                            printf("HARM2HDI_CmChannelDevice_Close() failed (%d)\n", status );
                        }
                    }
                }

			status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
			status = HDX_ExtendedSetDescrambler(x_connection, 0x280, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
            }
		
			if(ecm_count==4)
				ecm_count=0;
		} else {
			
			if(des_test_num == 628) {

				switch(ecm_count) {
			
					case 1:
						status = HDX_ExtendedSetDescrambler(x_connection, 0x281, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, 1);
						status = NSK2HDX_StopEcm(x_connection,0x504); /* stop audio */
						break;
					case 2:
						status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, 1);
						break;
					case 3:
						status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, 0);
						status = NSK2HDX_StopEcm(x_connection, 0x500); /* stop video */
						sleep(4);
						status = NSK2HDX_RequestEcm(x_connection, 0x504); /* start audio */
						break;
					case 4:
						status = HDX_ExtendedSetDescrambler(x_connection, 0x281, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, 1);
						break;
					case 5:
						status = HDX_ExtendedSetDescrambler(x_connection, 0x281, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, 0);
						sleep(5);
						status = NSK2HDX_RequestEcm(x_connection, 0x500); /* start video */
						break;
					
				}
				
				if(ecm_count==5)
					ecm_count=0;
				
			} else {
			
				switch(ecm_count) {
				case 1:
					status = HDX_ExtendedSetDescrambler(x_connection, 0x281, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
					break;
				case 2:
					status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
					break;
				case 3:
					status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
					break;
				case 4:
					status = HDX_ExtendedSetDescrambler(x_connection, 0x281, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
					break;
				case 5:
					status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
					break;
				case 6:
					status = HDX_ExtendedSetDescrambler(x_connection, 0x281, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
					break;
				case 7:
					status = HDX_ExtendedSetDescrambler(x_connection, 0x200, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
					break;
				case 8:
					status = HDX_ExtendedSetDescrambler(x_connection, 0x281, sizeof(ControlData[ecm_count-1].Buffer), ControlData[ecm_count-1].Buffer, polarity);
					break;
				
			}

			if(ecm_count==8)
				ecm_count=0;

			}

		}
	}

	if(ecm_test_num) {
		NSK2HARM_EcmArrived(x_connection, ecm_pid, ecm_buf, polarity);

		if(ReleaseECM) {

            EcmBufCounter = 0;
            printf("ReleaseECM  = TRUE\n");
			status = NSK2HDX_EcmProcessingFinished(ecm_pid, ecm_buf, polarity);

		} else {

            printf("ReleaseECM  = FALSE\n");

			EcmMessage[EcmBufCounter].ecm_buf = ecm_buf;
			EcmMessage[EcmBufCounter].ecm_pid = ecm_pid;
			EcmMessage[EcmBufCounter].polarity = polarity;
			EcmBufCounter++;

		}

	} else {

        printf("ecm_test_num  = FALSE\n");
		status = NSK2HDX_EcmProcessingFinished(ecm_pid, ecm_buf, polarity);

	}


	return status;
}
