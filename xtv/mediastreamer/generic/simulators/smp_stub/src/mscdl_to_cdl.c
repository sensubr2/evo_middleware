#include <stdio.h>
#include "xcon.h"
#include "pmt.h"
#include "CDL_DeviceManager.h"


/* variables */

/* private function declarations */


/* public function implementations */
int InitDevices(void)
{
    CDL_DM_Init();
    return 0;
}

int TermDevices(void)
{
    return 0;
}

int openAndConfigureTuningDevices(int xcon)
{
    int res;    
    CDL_TUNER_PARAM tuner_param;

#ifdef STBS
    /* STBS */
    tuner_param.lnb_band			=XL_LNB_BAND_LOW;
    tuner_param.lnb_polarity		=XL_POLARITY_VERTICAL;
    tuner_param.Fec					=XL_FEC_RATE_3_4;
    tuner_param.Modulation			=XL_MODULATION_RATE_64_QAM;
    tuner_param.Inversion			=1;
    tuner_param.RollOff				=1;
    tuner_param.Transport			=XL_TRANSPORT_SAT_DVB_S;
    tuner_param.Frequency =1150000;//10900000;
    tuner_param.SymbolRate=27500000;//27500;
#else
    tuner_param.lnb_band			=XL_LNB_BAND_LOW;
    tuner_param.lnb_polarity		=XL_POLARITY_VERTICAL;
    tuner_param.Fec					=XL_FEC_RATE_2_3;
    tuner_param.Modulation			=XL_MODULATION_RATE_QPSK;
    tuner_param.Inversion			=1;
    tuner_param.RollOff				=1;
    tuner_param.Transport			=XL_TRANSPORT_SAT_DVB_S;
    tuner_param.Frequency =12207000-10600000;//10900000;
    tuner_param.SymbolRate=27500000;//27500;
#endif
    res = CDL_OpenDevices(xcon);
    if (res == 0)
    {
	CDL_settuner(xcon,tuner_param);
	res = CDL_setupTuner(xcon);
    }
    return res;
}

int closeTuningDevices(int xcon)
{
    return 0;
}


int openLiveDevices(int xcon)
{
    return 0;
}


int attachConfigureAndStartLiveDevices(int  xcon)
{
    TEST_PMT_DATA *p_pmt;

    p_pmt = CDL_GetPmt(xcon);
    CDL_setvideoaudio(xcon,p_pmt);
    return CDL_attachAndConfigure(xcon);	
}


int closeLiveDevices(int xcon)
{	
    return CDL_CloseDevices(xcon);
}


int openRecordDevices(int xcon)
{   
    CDL_setproxy_remux(xcon);
    return 0;
}


int attachAndConfigureRecordDevices(int xcon)
{    
    return CDL_attachAndConfigure(xcon);    
}


int closeRecordDevices(int xcon)
{
    return CDL_CloseDevices(xcon);
}


int openDisplayDevices(int xcon)
{
    int res = CDL_OpenDevices(xcon);
    if (res == 0)
    {
	CDL_setproxy_videoaudio(xcon);
    }
    return res;
}

int openClientDevices(int xcon)
{
    CDL_setproxy_client(xcon);
}

int attachAndConfigurePlaybackDevices(int  xcon)
{
    TEST_PMT_DATA *p_pmt;

    p_pmt = CDL_GetPmt(xcon);
    CDL_setvideoaudio(xcon,p_pmt);
    return CDL_attachAndConfigure(xcon);    
}

int attachAndConfigureClientDevices(int  xcon)
{
    TEST_PMT_DATA *p_pmt;

    p_pmt = CDL_GetPmt(xcon);
    CDL_setvideoaudio(xcon,p_pmt);
    return CDL_attachAndConfigure(xcon);    
}

int closePlaybackDevices(int xcon)
{
    return CDL_CloseDevices(xcon);
}

int closeClientDevices(int xcon)
{
    return CDL_CloseDevices(xcon);
}

int SHIM_Mute(int xcon, int operation)
{
    printf("SHIM_Mute: not implemented in mscdl_to_cdl.c\n");
    return 0;
}
