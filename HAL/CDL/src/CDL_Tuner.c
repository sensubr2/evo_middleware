/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  

  =======================================
\*****************************************************************************/

/* Standard */
#include <stdio.h>
#include <string.h>

/* CDL */
#include "CDL_Debug.h"
#include "CDL_DeviceManager.h"
#include "CDL_ParameterBag.h"
#include "CDL_BasicServices.h"
//#include "CDL_stubs.h"

/* CDI */
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <poll.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <pthread.h>
#include <sys/select.h>
#include <poll.h>
#include <errno.h>
#include <common.h>
#include <lnb.h>
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
	#include <dsstuner.h>
	#include <dssdemuxcommon.h>
	#include <dssdemuxcontrol.h>
	#include <dssdemuxtschannel.h>
	#include <dssdemuxelementaryfilter.h>
	#include <dssdecoderstreamformat.h>
#else
	#include <tuner.h>
	#include <demuxcommon.h>
	#include <demuxcontrol.h>
	#include <demuxtschannel.h>
	#include <demuxelementaryfilter.h>
#endif
#include <demuxtpidfilter.h>
#include <demuxclockfilter.h>
#include <demuxremux.h>
#include <clocksync.h>
#include <decoderstreamformat.h>
#include <videodecoder.h>
#include <audiodecoder.h>
#include <surface.h>
#include <blender.h>
#include <denc.h>
#include <audiooutput.h>
#include <scart.h>
#include <spdifformatter.h>
#include <digitaloutput.h>
#include <audiomixer.h>
#include <dvihdmi.h>
#include <hddac.h>
#include <viewport.h>


#ifdef _COMP_ST5100
#include <stropts.h>
//	extern int ioctl( int file, int command, ...  );
#endif
#ifdef _COMP_STBS
#include <stropts.h>
//	extern int ioctl( int file, int command, ...  );
#endif



/*===========================================================================*/


/* open */
int CDL_openDevice(char* cdiDeviceEntry,int *cdiDeviceHandle)
{
	int DeviceHandle = -1;

	DeviceHandle = open(cdiDeviceEntry,  O_RDWR);
	
	if(DeviceHandle < 0)
    {
		CDL_TRACE(CDL_ERR, "openDevice: open(%s) failed, returned 0x%x",cdiDeviceEntry, DeviceHandle);
		return 1;
    }
	
	*cdiDeviceHandle = DeviceHandle;

    CDL_TRACE(CDL_NORM, "openDevice: open(%s) return handle = 0x%x ",cdiDeviceEntry,DeviceHandle);
	return 0;
}

int CDL_closeDevice(int cdiDeviceHandle)
{
	
	if(close(cdiDeviceHandle))
    {
		CDL_TRACE(CDL_ERR, "close device: close(0x%x) failed",cdiDeviceHandle);
		return -11;
    }
	
	return 0;
}




/* Power on the LNB */
int CDL_Set_LNB_On(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_LNB,0,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, LNB_POWER_CONTROL, 1))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(LNB, LNB_POWER_CONTROL, 1)");

	return 0;
}

/* Power off the LNB */
int CDL_Set_LNB_Off(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_LNB,0,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, LNB_POWER_CONTROL, 0))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(LNB, LNB_POWER_CONTROL, 0)");

	return 0;
}








/* Get LNB Caps */
int CDL_GetCaps_LNB(int mediaConnection)
{
	int  cdiDeviceHandle;
	LNBCaps caps;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_LNB,0,&cdiDeviceHandle);

	/* Get Caps from LNB */
	if (ioctl (cdiDeviceHandle, LNB_GET_CAPS, &caps))
	{
		printf("ERROR: ioctl(LNB_GET_CAPS) - failed ,errno=%d\n", errno);
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(LNB_GET_CAPS) - failed ,errno=%d\n", errno);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(LNB_GET_CAPS)");

	CDL_TRACE(CDL_NORM,"lnb caps = {diSEqC=0x%x, polarisations=0x%x, bands=0x%x}",
                caps.diSEqC,
                caps.polarisations,
                caps.bands);
	printf("lnb caps = {diSEqC=0x%x, polarisations=0x%x, bands=0x%x}\n",
                caps.diSEqC,
                caps.polarisations,
                caps.bands);
	return 0;
}






int CDL_GetCaps_TunerCaps(int mediaConnection)
{
	int  cdiDeviceHandle;
	TunerCaps caps;           // CDI
	cdlTunerCaps tunerCaps;   // CDL

	
	

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,0,&cdiDeviceHandle);

	// Get Tuner mode from global bag
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);
	caps.mode = tunerCaps.mode;

	/* Get Caps from LNB */
	if (ioctl (cdiDeviceHandle, TUNER_GET_CAPS, &caps))
	{
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(TUNER_GET_MODES) - failed ,errno=%d\n", errno);
		return 1;
	}

	 switch (caps.mode)
        {
        case TUNER_MODE_SAT_DVB_S:
			tunerCaps.frequencyMin       = caps.u.DVBS.frequencyMin;
			tunerCaps.frequencyMax	      = caps.u.DVBS.frequencyMax;
			tunerCaps.symbolRateMin      = caps.u.DVBS.symbolRateMin; 
			tunerCaps.symbolRateMax      = caps.u.DVBS.symbolRateMax;
			tunerCaps.fecs               = caps.u.DVBS.fecs;
			tunerCaps.carrierLockTimeMax = caps.u.DVBS.carrierLockTimeMax;
			tunerCaps.signalStrengthMin  = caps.u.DVBS.signalStrengthMin; 
			tunerCaps.signalStrengthMax  = caps.u.DVBS.signalStrengthMax;
			tunerCaps.numLNBConnections  = caps.u.DVBS.numLNBConnections;	
			CDL_TRACE(CDL_NORM, "tuner caps = {%d-%d, %d-%d, 0x%x, %d, %d-%d, %d}\n",
                    caps.u.DVBS.frequencyMin, caps.u.DVBS.frequencyMax,
                    caps.u.DVBS.symbolRateMin, caps.u.DVBS.symbolRateMax,
                    caps.u.DVBS.fecs,
                    caps.u.DVBS.carrierLockTimeMax,
                    caps.u.DVBS.signalStrengthMin, caps.u.DVBS.signalStrengthMax,
                    caps.u.DVBS.numLNBConnections);
            break;

        case TUNER_MODE_TER_DVB_T:
			tunerCaps.frequencyMin       = caps.u.DVBT.frequencyMin;
			tunerCaps.frequencyMax       = caps.u.DVBT.frequencyMax;
            tunerCaps.codeRates          = caps.u.DVBT.codeRates;
            tunerCaps.carrierLockTimeMax = caps.u.DVBT.carrierLockTimeMax;
            tunerCaps.signalStrengthMin  = caps.u.DVBT.signalStrengthMin;
			tunerCaps.signalStrengthMax  = caps.u.DVBT.signalStrengthMax;

			CDL_TRACE(CDL_NORM, "tuner caps = {%d-%d, 0x%x, %d, %d-%d, %d}\n",
                    caps.u.DVBT.frequencyMin, caps.u.DVBT.frequencyMax,
                    caps.u.DVBT.codeRates,
                    caps.u.DVBT.carrierLockTimeMax,
                    caps.u.DVBT.signalStrengthMin, caps.u.DVBT.signalStrengthMax);

        case TUNER_MODE_CAB_ANNEX_A:
			tunerCaps.frequencyMin       = caps.u.cable.frequencyMin;
			tunerCaps.frequencyMax       = caps.u.cable.frequencyMax;
            tunerCaps.symbolRateMin      = caps.u.cable.symbolRateMin;
			tunerCaps.symbolRateMax      = caps.u.cable.symbolRateMax;
            tunerCaps.carrierLockTimeMax = caps.u.cable.carrierLockTimeMax;
            tunerCaps.signalStrengthMin  = caps.u.cable.signalStrengthMin; 
			tunerCaps.signalStrengthMax  = caps.u.cable.signalStrengthMax;
			CDL_TRACE(CDL_NORM, "tuner caps = {%d-%d, %d-%d, %d, %d-%d}\n",
                    caps.u.cable.frequencyMin, caps.u.cable.frequencyMax,
                    caps.u.cable.symbolRateMin, caps.u.cable.symbolRateMax,
                    caps.u.cable.carrierLockTimeMax,
                    caps.u.cable.signalStrengthMin, caps.u.cable.signalStrengthMax);
            break;

        default:
            break;
	 }

	CDL_SetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);


	CDL_TRACE(CDL_NORM, "ioctl(TUNER_GET_MODES) - Return OK");

	return 0;
}


int CDL_Print_TunerCaps(int mediaConnection)
{
	cdlTunerCaps tunerCaps;
	
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);
	
	CDL_TRACE(CDL_NORM, "Tuner Caps: mode: %d,",tunerCaps.mode);
	CDL_TRACE(CDL_NORM, "Tuner Caps: frequencyMin: %d,",tunerCaps.frequencyMin);
	CDL_TRACE(CDL_NORM, "Tuner Caps: frequencyMax: %d,",tunerCaps.frequencyMax);
	CDL_TRACE(CDL_NORM, "Tuner Caps: symbolRateMin: %d,",tunerCaps.symbolRateMin);
	CDL_TRACE(CDL_NORM, "Tuner Caps: symbolRateMax: %d,",tunerCaps.symbolRateMax);
	CDL_TRACE(CDL_NORM, "Tuner Caps: fecs: %d,",tunerCaps.fecs);
	CDL_TRACE(CDL_NORM, "Tuner Caps: carrierLockTimeMax: %d,",tunerCaps.carrierLockTimeMax);
	CDL_TRACE(CDL_NORM, "Tuner Caps: signalStrengthMin: %d,",tunerCaps.signalStrengthMin);
	CDL_TRACE(CDL_NORM, "Tuner Caps: signalStrengthMax: %d,",tunerCaps.signalStrengthMax);
	CDL_TRACE(CDL_NORM, "Tuner Caps: numLNBConnections: %d,",tunerCaps.numLNBConnections);
	CDL_TRACE(CDL_NORM, "Tuner Caps: codeRates: %d,",tunerCaps.codeRates);
	return 0;
}





int CDL_GetCaps_TunerGetScanCaps(int mediaConnection)
{
	int  cdiDeviceHandle;
	TunerScanCaps caps;   // CDI struct
	cdlTunerCaps tunerCaps;   // CDL

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,0,&cdiDeviceHandle);

	// Get Tuner mode from global bag
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);
	caps.mode = tunerCaps.mode;

	/* Get Caps Scan caps from Tuner */
	if (ioctl (cdiDeviceHandle, TUNER_GET_SCAN_CAPS, &caps))
	{
		printf(" NATI: ERROR: ioctl(TUNER_GET_SCAN_CAPS) - failed ,errno=%d\n", errno);
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(TUNER_GET_SCAN_CAPS) - failed ,errno=%d\n", errno);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(TUNER_GET_SCAN_CAPS) - OK");

	CDL_TRACE(CDL_NORM,"tuner scan caps = {mode: 0x%x, scanFeatures: 0x%x, carrierOffsetMax: %d}", caps.mode, caps.scanFeatures, caps.carrierOffsetMax);

	if ((caps.scanFeatures & (TUNER_FEATURE_SCAN_AUTOFEC|TUNER_FEATURE_SCAN_AUTOSYMBOLRATE|TUNER_FEATURE_SCAN_AUTOMODULATION))
        != (TUNER_FEATURE_SCAN_AUTOFEC|TUNER_FEATURE_SCAN_AUTOSYMBOLRATE|TUNER_FEATURE_SCAN_AUTOMODULATION))
    {
        CDL_TRACE(CDL_WARN," Tuner does not support full automatic scanning. Using default transponders.");
        return 1;
    }
	return 0;
}


int CDL_Set_TunerScanConfigure(int mediaConnection)
{
	int  cdiDeviceHandle;
	TunerScanConfigure config;  // CDI struct
	cdlTunerCaps tunerCaps;   // CDL

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,0,&cdiDeviceHandle);

	// Get Tuner mode from global bag
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void *)&tunerCaps);
	config.mode = tunerCaps.mode;
    config.modulations = 0;
    config.fecs = 0;
    config.numSymbolRates = 0;

	/* Get Caps Scan caps from Tuner */
	if (ioctl (cdiDeviceHandle, TUNER_SCAN_CONFIGURE, &config))
	{
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(TUNER_SCAN_CONFIGURE) - failed ,errno=%d\n", errno);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(TUNER_SCAN_CONFIGURE) - OK");

	return 0;
}



/*****************************************************************************************************************/

int CDL_GetCaps_TunerMode(int mediaConnection,int tuner_handle)
{
	uint32_t tunermodes;
	cdlTunerCaps tunerCaps;


	/* Get Caps from Tuner */
	if (ioctl (tuner_handle, TUNER_GET_MODES, &tunermodes))
	{
		CDL_TRACE(CDL_ERR, "ERROR: ioctl(TUNER_GET_MODES) - failed ,errno=%d\n", errno);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(TUNER_GET_MODES)");

	

	if (tunermodes & TUNER_MODE_SAT_DVB_S)
    {
        tunerCaps.mode = TUNER_MODE_SAT_DVB_S;
        CDL_TRACE(CDL_NORM, "tuner is used in TUNER_MODE_SAT_DVB_S mode");
    }
    else
    if (tunermodes & TUNER_MODE_TER_DVB_T)
    {
        tunerCaps.mode = TUNER_MODE_TER_DVB_T;
        CDL_TRACE(CDL_NORM, "tuner is used in TUNER_MODE_TER_DVB_T mode");
    }
    else
    if ((tunermodes & TUNER_MODE_CAB_ANNEX_A)
    ||  (tunermodes & TUNER_MODE_CAB_ANNEX_B)
    ||  (tunermodes & TUNER_MODE_CAB_ANNEX_C)
    ||  (tunermodes & TUNER_MODE_CAB_ANNEX_D))
    {
        tunerCaps.mode = TUNER_MODE_CAB_ANNEX_A;
        CDL_TRACE(CDL_NORM, "tuner is used in TUNER_MODE_CAB_ANNEX_* mode");
    }
    else
    {
        tunerCaps.mode = 0;
        CDL_TRACE(CDL_ERR, "tuner is used in an unknown mode");
    }

	// Save Tuner mode in global bag
	CDL_SetParam(mediaConnection,CDL_PARAM_TUNER_CAPS,(void*)&tunerCaps);

	return 0;
}

int CDL_Attach_Tuner_LNB(int tuner_handle, int lnb_id)
{

	if (ioctl (tuner_handle, TUNER_ATTACH_LNB, lnb_id))
	{	
		CDL_TRACE(CDL_ERR, "ioctl(LNB, TUNER_ATTACH_LNB, %d)",lnb_id);
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(LNB, TUNER_ATTACH_LNB, %d)",lnb_id);

	return 0;
}

/* set LNB */
int CDL_Set_LNB(int mediaConnection, int lnb_handle)
{
	int    cdiDeviceHandle;
	int rv,power = 1;
	
	LNBConfiguration lnbconfig;
	int polarity;
	int band;


	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_LNB_POLARISATION,(void*)&polarity);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_LNB_BAND,(void*)&band);


	/* configure LNB polarisation*/
	switch (polarity)
	{
		case XL_POLARITY_VERTICAL:
			lnbconfig.polarisation = LNB_POLARISATION_VERTICAL;
			CDL_TRACE(CDL_NORM, "lnb polarisation type = LNB_POLARISATION_VERTICAL");
			break;
		case XL_POLARITY_HORIZONTAL:
			lnbconfig.polarisation = LNB_POLARISATION_HORIZONTAL;
			CDL_TRACE(CDL_NORM, "lnb polarisation type = LNB_POLARISATION_HORIZONTAL");
			break;
		case XL_POLARITY_LHCP:
			lnbconfig.polarisation = LNB_POLARISATION_LHCP;
			CDL_TRACE( CDL_NORM, "lnb polarisation type = LNB_POLARISATION_LHCP");
			break;
		case XL_POLARITY_RHCP:
			lnbconfig.polarisation = LNB_POLARISATION_RHCP;
			CDL_TRACE( CDL_NORM, "lnb polarisation type = LNB_POLARISATION_RHCP");
			break;
		case XL_POLARITY_NONE:
			lnbconfig.polarisation = LNB_POLARISATION_NONE;
			CDL_TRACE(CDL_NORM, "lnb polarisation type = LNB_POLARISATION_NONE");
			break;
		default :
			CDL_TRACE( CDL_ERR, "lnb polarisation type %d not suported !!!",polarity);
			return 1;
			break;
	} /* switch */


	/* configure LNB band*/
	switch (band)
	{
		case XL_LNB_BAND_NONE:
			lnbconfig.band = LNB_BAND_NONE;
			CDL_TRACE(CDL_NORM, "configureFEDevices: lnb band type = LNB_BAND_NONE");
			break;
		case XL_LNB_BAND_LOW:
			lnbconfig.band = LNB_BAND_LOW;
			CDL_TRACE(CDL_NORM, "configureFEDevices: lnb band type = LNB_BAND_LOW");
			break;
		case XL_LNB_BAND_HIGH:
			lnbconfig.band = LNB_BAND_HIGH;
			CDL_TRACE(CDL_NORM, "configureFEDevices: lnb band type = LNB_BAND_HIGH");
			break;
		default :
			CDL_TRACE(CDL_ERR, "configureFEDevices: lnb band type %d not suported !!!", band);
			return 1;
			break;
	} /* switch */
	


	if (ioctl (lnb_handle, LNB_CONFIGURE, &lnbconfig))
	{
		CDL_TRACE(CDL_ERR,"ioctl(0x%x, LNB_CONFIGURE, &lnbconfig) failed!\n",cdiDeviceHandle);
		return 1;
	}
	CDL_TRACE(CDL_NORM,"ioctl(0x%x, LNB_CONFIGURE, &lnbconfig)\n",cdiDeviceHandle);

	return 0;
}
/* Configure Tuner - Tune */
int CDL_Set_Tuner_Tune(int mediaConnection,int cdiDeviceHandle)
{

	int Fec;
	int Modulation;
	int Inversion;
	int RollOff;
	int AmcOpIdentifier;
	int Transport;
	unsigned long Frequency;
	unsigned long SymbolRate;

	uint32_t tmp_freq = 1140000;
	uint32_t       fecRate;
	uint32_t       tunerModulation;
//	uint32_t       tuneAmcOpIdentifier;
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
	TunerDssTune   DssTune;
	TunerDssStatus DssTunerStatus;
#endif
	TunerTune      tune;
	TunerStatus    tunerStatus;
	struct pollfd  tunerPoll;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_TUNER,0,&cdiDeviceHandle);


	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_FEC,(void*)&Fec);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_MODULATION,(void*)&Modulation);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_INVERSION,(void*)&Inversion);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_ROLL_OFF,(void*)&RollOff);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TRANSPORT,(void*)&Transport);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_FREQUENCY,(void*)&Frequency);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_SYMBOL_RATE,(void*)&SymbolRate);

	/* Get Parameter */
	CDL_GetParam(mediaConnection,CDL_PARAM_TUNER_SYMBOL_RATE,(void*)&AmcOpIdentifier);


	switch (Fec)
	{
		case XL_FEC_RATE_AUTO:
			fecRate = TUNER_FEC_AUTO;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_AUTO\n");
			break;
		 case XL_FEC_RATE_1_4:
			fecRate = TUNER_FEC_1_4;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_1_4\n");
			break;
		case XL_FEC_RATE_1_3:
			fecRate = TUNER_FEC_1_3;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_1_3\n");
			break;
		case XL_FEC_RATE_2_5:
			fecRate = TUNER_FEC_2_5;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_2_5\n");
			break;
		case XL_FEC_RATE_5_11:
			fecRate = TUNER_FEC_5_11;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_5_11\n");
			break;
		case XL_FEC_RATE_1_2:
			fecRate = TUNER_FEC_1_2;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_1_2\n");
			break;
		case XL_FEC_RATE_3_5:
			fecRate = TUNER_FEC_3_5;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_3_5\n");
			break;
		 case XL_FEC_RATE_2_3:
			fecRate = TUNER_FEC_2_3;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_2_3\n");
			break;
		case XL_FEC_RATE_3_4:
			fecRate = TUNER_FEC_3_4;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_3_4\n");
			break;
		case XL_FEC_RATE_4_5:
			fecRate = TUNER_FEC_4_5;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_4_5\n");
			break;
		case XL_FEC_RATE_5_6:
			fecRate = TUNER_FEC_5_6;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_5_6\n");
			break;
		case XL_FEC_RATE_6_7:
			fecRate = TUNER_FEC_6_7;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_6_7\n");
			break;
		case XL_FEC_RATE_7_8:
			fecRate = TUNER_FEC_7_8;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_7_8\n");
			break;
		case XL_FEC_RATE_8_9:
			fecRate = TUNER_FEC_8_9;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_8_9\n");
			break;
		case XL_FEC_RATE_9_10:
			fecRate = TUNER_FEC_9_10;
			CDL_TRACE(CDL_NORM, "FEC.....................TUNER_FEC_9_10\n");
			break;

		default :
			CDL_TRACE(CDL_ERR, "FEC rate %d not suported !!!", Fec);
			return 1;
			break;
	} /* switch */

	switch (Modulation)
	{
		case XL_MODULATION_RATE_4_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............4_QAM");
			tunerModulation = TUNER_MODULATION_4_QAM;
			break;
		case XL_MODULATION_RATE_16_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............16_QAM");
			tunerModulation = TUNER_MODULATION_16_QAM;
			break;
		case XL_MODULATION_RATE_32_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............32_QAM");
			tunerModulation = TUNER_MODULATION_32_QAM;
			break;
		case XL_MODULATION_RATE_64_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............64_QAM");
			tunerModulation = TUNER_MODULATION_64_QAM;
			break;
		case XL_MODULATION_RATE_128_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............128_QAM");
			tunerModulation = TUNER_MODULATION_128_QAM;
			break;
		case XL_MODULATION_RATE_256_QAM:
			CDL_TRACE(CDL_NORM, "modulation..............256_QAM");
			tunerModulation = TUNER_MODULATION_256_QAM;
			break;
		case XL_MODULATION_RATE_QPSK:
			CDL_TRACE(CDL_NORM, "modulation..............QPSK");
			tunerModulation = TUNER_MODULATION_QPSK;
			break;
		case XL_MODULATION_RATE_8PSK:
			CDL_TRACE(CDL_NORM, "modulation..............8PSK");
			tunerModulation = TUNER_MODULATION_8PSK;
			break;
		case XL_MODULATION_RATE_OQPSK:
			CDL_TRACE(CDL_NORM, "modulation..............OQPSK");
			tunerModulation = TUNER_MODULATION_OQPSK;
			break;
		case XL_MODULATION_RATE_16APSK:
			CDL_TRACE(CDL_NORM, "modulation..............16APSK");
			tunerModulation = TUNER_MODULATION_16APSK;
			break;
		case XL_MODULATION_RATE_32APSK:
			CDL_TRACE(CDL_NORM, "modulation..............32APSK");
			tunerModulation = TUNER_MODULATION_32APSK;
			break;
		case XL_MODULATION_RATE_NTSC_M:
			CDL_TRACE(CDL_NORM, "modulation..............NTSC_M");
			tunerModulation = TUNER_MODULATION_NTSC_M;
			break;
		case XL_MODULATION_RATE_8VSB:
			CDL_TRACE(CDL_NORM, "modulation..............8VSB");
			tunerModulation = TUNER_MODULATION_8VSB;
			break;
		case XL_MODULATION_RATE_16VSB:
			CDL_TRACE(CDL_NORM, "modulation..............16VSB");
			tunerModulation = TUNER_MODULATION_16VSB;
			break;
		case XL_MODULATION_RATE_2VSB:
			CDL_TRACE(CDL_NORM, "modulation..............2VSB");
			tunerModulation = TUNER_MODULATION_2VSB;
			break;
		case XL_MODULATION_RATE_4VSB:
			CDL_TRACE(CDL_NORM, "modulation..............4VSB");
			tunerModulation = TUNER_MODULATION_4VSB;
			break;
		case XL_MODULATION_RATE_E8VSB:
			CDL_TRACE(CDL_NORM, "modulation..............E8VSB");
			tunerModulation = TUNER_MODULATION_E8VSB;
			break;
		default:
			CDL_TRACE(CDL_ERR, "modulation %d not suported !!!", Modulation);
			return 1;
			break;
	}

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
	/* only for AMC tuning */
	if (Transport == XL_TRANSPORT_SAT_AMC)
	{
		switch (AmcOpIdentifier)
		{
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_1:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_1");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_1;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_2:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_2");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_2;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_3:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_3");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_3;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_4:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_4");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_4;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_5:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_5");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_5;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_6:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_6");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_6;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_7:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_7");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_7;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_8:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_8");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_8;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_9:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_9");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_9;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_10:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_10");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_10;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_11:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_11");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_11;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_12:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_12");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_12;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_13:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_13");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_13;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_14:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_14");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_14;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_15:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_15");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_15;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_16:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_16");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_16;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_17:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_17");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_17;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_18:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_18");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_18;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_19:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_19");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_19;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_20:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_20");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_20;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_21:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_21");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_21;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_22:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_22");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_22;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_23:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_23");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_23;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_24:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_24");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_24;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_25:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_25");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_25;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_26:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_26");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_26;
				break;
			case XL_TUNER_OP_IDENTIFIER_MODE_OPID_27:
				CDL_TRACE(CDL_NORM, "OpIdentifier............OPID_27");
				tuneAmcOpIdentifier = TUNER_AMC_OPID_27;
				break;
			default:
				CDL_TRACE(CDL_ERR, "Amc Op Identifier %d not suported !!!", AmcOpIdentifier);
				return 1;
				break;
		}
	} 
#endif

	switch (Transport)
	{
		case XL_TRANSPORT_SAT_DVB_S:
				tune.mode = TUNER_MODE_SAT_DVB_S;
				tune.u.DVBS.frequency = (uint32_t)Frequency;
				tune.u.DVBS.symbolRate = (uint32_t)SymbolRate;
				tune.u.DVBS.fec = fecRate;
				tune.u.DVBS.inversion = TUNER_INVERSION_AUTO;
				CDL_TRACE(CDL_NORM, "Symbol Rate.............%lu",(unsigned long)tune.u.DVBS.symbolRate);
				CDL_TRACE(CDL_NORM, "Frequency  .............%lu",(unsigned long)tune.u.DVBS.frequency);
				CDL_TRACE(CDL_NORM, "Inversion...............TUNER_INVERSION_AUTO");
				CDL_TRACE(CDL_NORM, "Mode....................TUNER_MODE_SAT_DVB_S");
				break;
		case XL_TRANSPORT_SAT_DVB_S2:
				tune.mode = TUNER_MODE_SAT_DVB_S2;
				tune.u.DVBS2.modulation.qam = 0;
				tune.u.DVBS2.modulation.analogue = 0;
				tune.u.DVBS2.modulation.vsb = 0;
				tune.u.DVBS2.modulation.psk = tunerModulation;
				tune.u.DVBS2.frequency = (uint32_t)Frequency;
				tune.u.DVBS2.symbolRate = (uint32_t)SymbolRate;
				tune.u.DVBS2.fec = fecRate;
				tune.u.DVBS2.inversion = TUNER_INVERSION_AUTO;
				tune.u.DVBS2.rollOff = TUNER_ROLL_OFF_AUTO;
				CDL_TRACE(CDL_NORM, "Symbol Rate.............%lu", (unsigned long)tune.u.DVBS2.symbolRate);
				CDL_TRACE(CDL_NORM, "Frequency  .............%lu", (unsigned long)tune.u.DVBS2.frequency);
				CDL_TRACE(CDL_NORM, "Inversion...............TUNER_INVERSION_AUTO");
				CDL_TRACE(CDL_NORM, "rollOff.................TUNER_ROLL_OFF_AUTO");
				CDL_TRACE(CDL_NORM, "Mode....................TUNER_MODE_SAT_DVB_S2");
				break;
		case XL_TRANSPORT_TER_ATSC:
				tune.mode = TUNER_MODE_TER_ATSC;
				tune.u.ATSC.modulation.psk = 0;
				tune.u.ATSC.modulation.qam = 0;
				tune.u.ATSC.modulation.analogue = 0;
				tune.u.ATSC.modulation.vsb = tunerModulation;
				tune.u.ATSC.frequency = (uint32_t)Frequency;
				tune.u.ATSC.fec = fecRate;
				tune.u.ATSC.inversion = TUNER_INVERSION_AUTO;
				tunerStatus.mode = TUNER_MODE_TER_ATSC;
				CDL_TRACE(CDL_NORM, "configureFEDevices: Tuning TUNER_MODE_TER_ATSC... frequency = %lu", tune.u.ATSC.frequency);
				break;
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
				DssTune.mode = TUNER_MODE_SAT_AMC;
				DssTune.u.DssAmc.opIdentifier = tuneAmcOpIdentifier;
				DssTune.u.DssAmc.frequency = Frequency;
				DssTune.u.DssAmc.symbolRate = SymbolRate;
				DssTune.u.DssAmc.inversion = TUNER_INVERSION_AUTO;
				DssTune.u.DssAmc.rollOff    = TUNER_ROLL_OFF_0_20;
				/* seen in jethead and dont understand these 3 parameters */
				DssTune.u.DssAmc.pilotIndicator = 1;
				DssTune.u.DssAmc.goldCodeSeq = 1;
				memset(DssTune.u.DssAmc.plhuw, 0, sizeof(DssTune.u.DssAmc.plhuw));  /* don't know what to put here... */

				break;
		case XL_TRANSPORT_SAT_DSS:
				DssTune.mode = TUNER_MODE_SAT_DSS;
				DssTune.u.DssLegacy.frequency = Frequency;
				DssTune.u.DssLegacy.symbolRate = SymbolRate;
				DssTune.u.DssLegacy.fec = fecRate;
				DssTune.u.DssLegacy.inversion = TUNER_INVERSION_AUTO;
				DssTunerStatus.mode = TUNER_MODE_SAT_DSS;
				CDL_TRACE(CDL_NORM, "configureFEDevices: Tuning TUNER_MODE_SAT_DSS... frequency = %lu, symb_rate = %lu\n", DssTune.u.DssLegacy.frequency, DssTune.u.DssLegacy.symbolRate);
				break;
#endif
		default :
				CDL_TRACE(CDL_ERR, "Transport stream type %d not suported !!!",Transport);
				return 1;
				break;

	} /* switch */

	tunerStatus.mode  =  tune.mode;
	CDL_TRACE(CDL_NORM,"Tuning ....................................................\n");


	switch  (Transport)
	{
		case XL_TRANSPORT_SAT_DVB_S:
		case XL_TRANSPORT_SAT_DVB_S2:
		case XL_TRANSPORT_TER_ATSC:
			if (ioctl (cdiDeviceHandle, TUNER_TUNE, &tune))
			{
				CDL_TRACE(CDL_ERR,"ioctl(TUNER, TUNER_TUNE, &tune) failed!\n", cdiDeviceHandle);
				return 1;
			}
			CDL_TRACE(CDL_NORM,"ioctl(TUNER, TUNER_TUNE, &tune) success!\n", cdiDeviceHandle);
			break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
		case XL_TRANSPORT_SAT_DSS:
			if (ioctl (cdiDeviceHandle, TUNER_TUNE_DSS, &DssTune))
			{
				CDL_TRACE(CDL_ERR,"ioctl(TUNER, TUNER_TUNE_DSS, &tune) failed!\n");
				return 1;
			}
			CDL_TRACE(CDL_NORM,"ioctl(TUNER, TUNER_TUNE_DSS, &tune)!\n");
			break;
#endif 

		default:
			CDL_TRACE(CDL_ERR, "Transport stream type %d not suported !!!",Transport);
			return 1;
	}

	/* Wait for a tuner Lock */
	if (ioctl (cdiDeviceHandle, TUNER_SUBSCRIBE_EVENTS, TUNER_EVENT_SYNC_LOCKED))
	{
		CDL_TRACE(CDL_NORM,"ioctl(0x%x, TUNER_SUBSCRIBE_EVENTS, TUNER_EVENT_SYNC_LOCKED) failed!\n",cdiDeviceHandle);
		return 1;
	}

	tunerPoll.fd = cdiDeviceHandle;
	tunerPoll.events = POLLPRI;

	if (poll((void*)&tunerPoll,1,LOCK_TIMEOUT) == 0)
	{
		CDL_TRACE(CDL_NORM,"Tuner lock timeout !!! \n");
        CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
        return 1;
	}

	/* verify tunner is tuned properly */
	switch  (Transport)
	{
		case XL_TRANSPORT_SAT_DVB_S:
		case XL_TRANSPORT_SAT_DVB_S2:
		case XL_TRANSPORT_TER_ATSC:
			if (ioctl (cdiDeviceHandle, TUNER_GET_STATUS, &tunerStatus))
			{
				CDL_TRACE(CDL_ERR,"ioctl(0x%x, TUNER_GET_STATUS, &tunerStatus) failed!\n", cdiDeviceHandle);
				return 1;
			}
			CDL_TRACE(CDL_NORM,"ioctl(0x%x, TUNER_GET_STATUS, &tunerStatus)\n", cdiDeviceHandle);
			break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
		case XL_TRANSPORT_SAT_DSS:
			if (ioctl (cdiDeviceHandle, TUNER_GET_DSS_STATUS, &DssTunerStatus))
			{
				CDL_TRACE(CDL_ERR,"ioctl(0x%x, TUNER_GET_DSS_STATUS, &DssTunerStatus) failed!\n", cdiDeviceHandle);
				return 1;
			}
			CDL_TRACE(CDL_NORM,"ioctl(0x%x, TUNER_GET_DSS_STATUS, &DssTunerStatus) \n", cdiDeviceHandle);
			break;
#endif

		default:
			CDL_TRACE(CDL_ERR, "Transport stream type %d not suported !!!",Transport);
			return 1;
	}


	switch (Transport)
	{
		case XL_TRANSPORT_SAT_DVB_S:
			if (!(tunerStatus.u.DVBS.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;
		case XL_TRANSPORT_SAT_DVB_S2:
			if (!(tunerStatus.u.DVBS2.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;
		case XL_TRANSPORT_TER_ATSC:
			if (!(tunerStatus.u.ATSC.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
			if (!(DssTunerStatus.u.DssAmc.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;
		case XL_TRANSPORT_SAT_DSS:
			if (!(DssTunerStatus.u.DssLegacy.signalStatus & TUNER_SIGNAL_SYNC))
			{
				CDL_TRACE(CDL_NORM,"Tuner is NOT LOCKED\n");
				return 1;
			}
			break;
#endif
		default :
			break;
	} /* switch */

	CDL_TRACE(CDL_NORM,"Tuner is LOCKED\n");
	return 0;
}




