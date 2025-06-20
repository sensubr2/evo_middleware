/* ****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGEngine
*  Task/Module Name    :  karaoke Native implementation
*  File Name           :  natkaraokeman.c
*  Author              :
*  Originated          :
*
*******************************************************************************/
#include "type.h"

#ifdef FEATURE_KARAOKE

#if API >= 40
    #include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apievent.h"
#include "apisvm.h"
#include "apisienq.h"

#include "natdata.h"
/* VMEngine specific headers */
#include "vm_defs.h"
#include "mchai.h"
#include "startup.h"

#include "nds_comm.h"
#include "natutil.h"
#include "nat.h"
#include "natkaraokeman.h"

#include "appmgr.h"
/*For Logger*/
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
	#define EPGE_DBG(params)  EPGE_KARAOKE_DBG(params)
#else
	#define EPGE_DBG(params)
#endif

typedef struct _DEVICE_STAT
{
    ULONG device_id;
    struct _DEVICE_STAT    *next;
}DEVICELIST_ENTRY;

static DEVICELIST_ENTRY* devicelistHead = NULL;


/* to add device info to local database for disabling during shutdown*/
static void addToDeviceList(ULONG deviceId)
{
    DEVICELIST_ENTRY* devicelist_entry = NULL;

    EPGE_ENTRY_DBG(("addToDeviceList"));

    devicelist_entry = APIMalloc(sizeof(DEVICELIST_ENTRY));

    if(devicelist_entry != NULL)
    {
        devicelist_entry->device_id = deviceId;
        if(devicelistHead != NULL)
        {
            devicelist_entry->next = devicelistHead;
        }
        else
        {
            devicelist_entry->next = NULL;
        }
        devicelistHead = devicelist_entry;
    }
    else
    {
        EPGE_ERROR_DBG(("addToDeviceList -> APIMalloc failed!!"));
    }

    EPGE_EXIT_DBG(("addToDeviceList"));

}

/* to remove a device from local database once audio mixing is stopped */
static void removeFromDeviceList(ULONG deviceId)
{
    DEVICELIST_ENTRY* devicelist_entry = devicelistHead;
    DEVICELIST_ENTRY* temp_devicelist_entry = NULL;

    EPGE_ENTRY_DBG(("removeFromDeviceList"));

    while(devicelist_entry != NULL)
    {
        if(devicelist_entry->device_id == deviceId)
        {
            if(devicelist_entry == devicelistHead)
            {
                devicelistHead = devicelist_entry->next;
            }
            else
            {
                temp_devicelist_entry->next = devicelist_entry->next;
            }
            APIFree(devicelist_entry);
            break;
        }
        temp_devicelist_entry = devicelist_entry;
        devicelist_entry = devicelist_entry->next;
    }

    EPGE_EXIT_DBG(("removeFromDeviceList"));
}



/*******************************************************************************
*
* Function Name : NATKARAOKEMGR_natplayAudioAndMix
* Description      : native method to start mixing the audio from the PCM player with
*                         the audio from audio decoder
*
* Parameters      :IN : env       - Run time environment
*                       :IN : thisClass - class
*                       :IN : deviceId  - device id of the PCM player
*
* Returns           : NAT_TRUE/NAT_FALSEdepending on the status.
*
*******************************************************************************/
NATEXPORT jboolean NATCALL NATKARAOKEMGR_natplayAudioAndMix(NatEnv* env, jclass thisClass, jint deviceId)
{
    STATUS status = ERROR;
    jboolean jni_return = NAT_FALSE;

    EPGE_ENTRY_DBG(("NATKARAOKEMGR_natplayAudioAndMix"));

    status = APIEnableSoundMixing (deviceId, TRUE );
    EPGE_DBG(("NATKARAOKEMGR_natplayAudioAndMix: status - %d, device id - %d", status, deviceId));

    if(status == OK)
    {
        addToDeviceList(deviceId);
        jni_return = NAT_TRUE;
    }
    else
    {
        jni_return = NAT_FALSE;
    }

    EPGE_EXIT_DBG(("NATKARAOKEMGR_natplayAudioAndMix"));

    return jni_return;
}


/*******************************************************************************
*
* Function Name : NATKARAOKEMGR_natstopAudioAndMix
* Description      : native method to stop mixing the audio from the PCM player with
*                         the audio from audio decoder
*
* Parameters      :IN : env       - Run time environment
*                       :IN : thisClass - class
*                       :IN : deviceId  - device id of the PCM player
*
* Returns           : NAT_TRUE/NAT_FALSEdepending on the status.
*
*******************************************************************************/
NATEXPORT jboolean NATCALL NATKARAOKEMGR_natstopAudioAndMix(NatEnv* env, jclass thisClass, jint deviceId)
{
    STATUS status = ERROR;
    jboolean jni_return = NAT_FALSE;

    EPGE_ENTRY_DBG(("NATKARAOKEMGR_natstopAudioAndMix"));

    status = APIEnableSoundMixing (deviceId, FALSE );
    EPGE_DBG(("NATKARAOKEMGR_natstopAudioAndMix: status - %d", status));

    if(status == OK)
    {
        removeFromDeviceList(deviceId);
        jni_return = NAT_TRUE;
    }
    else
    {
        jni_return = NAT_FALSE;
    }

    EPGE_EXIT_DBG(("NATKARAOKEMGR_natstopAudioAndMix"));

    return jni_return;
}


/*******************************************************************************
*
* Function Name : NATKARAOKEMGR_natconfigurePCMPlayerWeight
* Description      : native method to set the PCM player weight to be mixed with the audio decoder
*                         output at the audio mixer level
*
* Parameters      :IN : env       - Run time environment
*                       :IN : thisClass - class
*                       :IN : deviceId  - device id of the PCM player
*                       :IN : pcmPlayerWeight  - Weight of the pcm player output to be heard.
*
* Returns           : NAT_TRUE/NAT_FALSEdepending on the status.
*
*******************************************************************************/
NATEXPORT jboolean NATCALL NATKARAOKEMGR_natconfigurePCMPlayerWeight(NatEnv* env, jclass thisClass,jint deviceId, jint pcmPlayerWeight)
{

    STATUS status = ERROR;
    API_SOUND_DEVICE_CONFIG pcmplayer_desc = {0};

    EPGE_ENTRY_DBG(("NATKARAOKEMGR_natconfigurePCMPlayerWeight"));

    pcmplayer_desc.device_no = deviceId;
    pcmplayer_desc.sound_device_weight = (UBYTE)pcmPlayerWeight;

    status = APIConfigureSoundMixWeightWithAudioDecoder(pcmplayer_desc);
    EPGE_DBG(("NATKARAOKEMGR_natconfigurePCMPlayerWeight: status - %d", status));

    EPGE_EXIT_DBG(("NATKARAOKEMGR_natconfigurePCMPlayerWeight"));

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}


void com_nds_core_karaokeman_shutdown(void)
{
    STATUS status = ERROR;

    DEVICELIST_ENTRY* devicelist_entry = devicelistHead;

    EPGE_ENTRY_DBG(("com_nds_core_karaokeman_shutdown"));

    while(devicelist_entry != NULL)
    {
        devicelistHead = devicelistHead->next;
        status = APIEnableSoundMixing (devicelist_entry->device_id, FALSE);
        EPGE_DBG(("com_nds_core_karaokeman_shutdown: device- %d, status - %d", devicelist_entry->device_id, status));
        APIFree(devicelist_entry);
        devicelist_entry = devicelistHead;
    }

    EPGE_EXIT_DBG(("com_nds_core_karaokeman_shutdown"));
}

#endif /*FEATURE_KARAOKE*/
