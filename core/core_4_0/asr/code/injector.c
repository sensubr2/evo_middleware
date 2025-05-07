
/* Gerneral includes */
#include "stdio.h"
#include "string.h"
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apidev.h"

#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "hdishim_genericrw.h"
#include "shim_vendor_data.h"
#endif

#include "apixdbg.h"

/* Intramodule includes */
#include "process_rf4ce_generic_rw.h"
#include "voice_detector.h"
#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"

#ifdef ENABLE_VOICE_INJECTION
typedef enum injector_state_tag
{
    INJECTOR_STATE_START,
    INJECTOR_STATE_STOP,
    INJECTOR_STATE_INVALID
}INJECTOR_STATE;

#define MAX_FILE_LENGTH        80

static UBYTE remote_addr[MAX_RF4CE_DEVICE_ADDRESS_LENGTH] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
static UBYTE startPacket[] = { 0xD, 0x0, 0x0, 0x0, 0xC, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };
static UBYTE dataPacket[] = { 0xD, 0x0, 0x0, 0x0, 0x61, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x0, 0xB1, 0x36, 0x44, 0xA8, 0x0, 0x0, 0x0, 0x0, 0xFF, 0xFF, 0xFF, 0xC, 0x88, 0x0, 0x88, 0x0, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x80, 0x0, 0x8, 0x0, 0x8, 0x80, 0x0, 0x0, 0x10, 0x10, 0x1, 0x22, 0x20, 0x11, 0x31, 0x91, 0x23, 0x31, 0x33, 0x70, 0x1, 0x20, 0x83, 0x52, 0x44, 0x3, 0x40, 0x98, 0x33, 0x13, 0x33, 0x73, 0x32, 0x32, 0x41, 0x33, 0x11, 0x62, 0x10, 0x25, 0x30, 0x34, 0x94, 0x4, 0x0, 0x39, 0x11, 0x43, 0xA3, 0x4A, 0x13, 0x17, 0x14, 0x28, 0x3, 0x12, 0x35, 0x49, 0x81, 0x21, 0x13, 0x4C, 0x4, 0x1, 0x33, 0x32, 0x36, 0x11 };
static UBYTE stopPacket[] = { 0xD, 0x0, 0x0, 0x0, 0x8, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x0, 0xD7, 0x36, 0x43 };
static HDISHIM_RF4CE_GENERICRW_DATA genericRW_data;

static HDISHIM_RF4CE_GENERICRW_DATA* CreateDataPacket(UBYTE* data, ULONG length, ULONG seqNUmber);
static HDISHIM_RF4CE_GENERICRW_DATA* CreateStopPacket();
static HDISHIM_RF4CE_GENERICRW_DATA* CreateStartPacket();
static HDI_STATUS SendRF4CEPacket(HDISHIM_RF4CE_GENERICRW_DATA *packetToSend);
static HDISHIM_RF4CE_GENERICRW_DATA* FrameRF4CEGenericRWData(UBYTE *addr, USHORT length, UBYTE *packet);
static BYTE * BaseFileName(BYTE * fileName);
static STATUS CreateInjectorSem();
static STATUS DestroyInjectorSem();

static OS_EVENT *injector_task_sem;
static OS_EVENT *injector_access_sem;
static UBYTE* injector_name = NULL;
static INJECTOR_STATE injector_state = INJECTOR_STATE_INVALID;
static ULONG injector_send_delay = 3; /*30 ms*/

#define INJECTOR_MOD_DEBUG(_X_) //CoreDebug _X_; CoreDebug("\n");
#define INJECTOR_MOD_HIGH(_X_) //CoreDebug _X_; CoreDebug("\n");
#define INJECTOR_MOD_ERROR(_X_) //CoreDebug _X_; CoreDebug("\n");

static HDISHIM_RF4CE_GENERICRW_DATA* FrameRF4CEGenericRWData(UBYTE *addr, USHORT length, UBYTE *packet)
{
    genericRW_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(genericRW_data.data.rf4ce_data_ex.address, addr, MAX_RF4CE_DEVICE_ADDRESS_LENGTH);
    genericRW_data.data.rf4ce_data_ex.length = length;
    memcpy(genericRW_data.data.rf4ce_data_ex.payload, packet, length);

    return &genericRW_data;
}

static BYTE * BaseFileName(BYTE * fileName)
{
    BYTE  *p;
    int out;
    p = strrchr(fileName, '/');

    out = p - fileName + 1;

    return &fileName[out];
}

static HDI_STATUS SendRF4CEPacket(HDISHIM_RF4CE_GENERICRW_DATA *packetToSend)
{
    return SHIM_RF_GenericRWReadData(packetToSend);
}

static HDISHIM_RF4CE_GENERICRW_DATA* CreateStartPacket()
{
    HDISHIM_RF4CE_GENERICRW_DATA* packet = FrameRF4CEGenericRWData(remote_addr, sizeof(startPacket), startPacket);

    return packet;
}

static HDISHIM_RF4CE_GENERICRW_DATA* CreateStopPacket()
{
    HDISHIM_RF4CE_GENERICRW_DATA* packet = FrameRF4CEGenericRWData(remote_addr, sizeof(stopPacket), stopPacket);

    return packet;
}

static HDISHIM_RF4CE_GENERICRW_DATA* CreateDataPacket(UBYTE* data, ULONG length, ULONG seqNUmber)
{
    HDI_STATUS status = OK;
    HDISHIM_RF4CE_GENERICRW_DATA *created_data = NULL;
    uint8_t *address = NULL;
    ULONG dataLen = 0;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE *rx_payload = NULL;
    HDISHIM_RF4CE_GENERICRW_DATA bk_data;

    bk_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(bk_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    bk_data.data.rf4ce_data_ex.length = 105;
    memcpy(bk_data.data.rf4ce_data_ex.payload, dataPacket, sizeof(dataPacket));

    status = HDISHIM_ParseGenericRWData(&bk_data, &address, &dataLen, &parsed_data);

    rx_payload = (UBYTE *)parsed_data.vendor_data.rx_data.payload;

    rx_payload[UAPI_PAYLOAD_SEQNUM_OFFSET] = seqNUmber;
    memcpy(&rx_payload[UAPI_PAYLOAD_AUDIO_START_OFFSET], data, length);
    status = HDISHIM_CreateGenericRWData(remote_addr, 105, &parsed_data, &genericRW_data);

    return &genericRW_data;
}

static STATUS GetAudioData(UBYTE* filePath, UBYTE **data, ULONG * fileSize)
{
    FILE *fd;
    UBYTE *inbuf = NULL;
    STATUS ret = ERROR;
    ULONG read;

    if ((filePath != NULL) && (data != NULL) && (fileSize != NULL))
    {
        *data = NULL;
        *fileSize = 0;

        fd = fopen(filePath, "rb");
        if (fd != NULL)
        {
            fseek(fd, 0, SEEK_END);
            *fileSize = ftell(fd);
            fseek(fd, 0, SEEK_SET);

            inbuf = (unsigned char *)malloc(*fileSize * sizeof(char));
            if (inbuf != NULL)
            {
                read = fread(inbuf, 1, *fileSize, fd);
                *data = inbuf;
                INJECTOR_MOD_DEBUG(("ADPCM file opened :[%s] fd[0x%X] Len[%d] read[%d]", filePath, fd, *fileSize, read));
                fclose(fd);
                ret = OK;
            }
            else
            {
                INJECTOR_MOD_ERROR(("Alloc Failed"));
                fclose(fd);
                ret = ERROR;
            }

            INJECTOR_MOD_HIGH(("ADPCM file opened :[%s] Len[%d]", BaseFileName(filePath), *fileSize));
        }
    }
    else
    {
        INJECTOR_MOD_DEBUG(("Param Error"));
        ret = PARAMETER_ERROR;
    }

    return ret;
}

void InjectVoiceData(UBYTE *fileName)
{
    FILE *fd;
    unsigned char *inbuf = NULL;
    STATUS ret_val = NOT_OK;
    BOOLEAN loop = TRUE;
    ULONG counter = 0;
    LONG packet_index = 0, read = 0;
    ULONG seqNUmber = 0;
    HDISHIM_RF4CE_GENERICRW_DATA *packetToSend = NULL;
    UBYTE *data = NULL, os_err;
    ULONG fileSize = 0;
    INJECTOR_STATE state = INJECTOR_STATE_INVALID;
    UBYTE dataFile[MAX_FILE_LENGTH] = "/NDS/config/";

    if(fileName == NULL)
    {
        fileName = "test.adpcm";
    }

    strcat(dataFile, fileName);

    ret_val = GetAudioData(dataFile, &data, &fileSize);

    INJECTOR_MOD_HIGH(("ADPCM file opened :[%s] Len[%d] ret_val[0x%X]", BaseFileName((BYTE *)dataFile), fileSize, ret_val));

    if(ret_val == OK)
    {
        packetToSend = CreateStartPacket();
        SendRF4CEPacket(packetToSend);

        INJECTOR_MOD_HIGH(("ADPCM StartPacket sent"));

        OSTimeDly(1);

        while (TRUE)
        {

            OSSemPend(injector_access_sem, OS_NO_TIMEOUT, &os_err);
            state = injector_state;
            OSSemPost(injector_access_sem);

            if ((counter >= fileSize) || (state != INJECTOR_STATE_START))
            {
                INJECTOR_MOD_HIGH(("ADPCM Data Completed counter[%d] fileSize[%d] state[%d]", counter, fileSize, state));
                break;
            }

            packetToSend = CreateDataPacket(&data[counter], 84, seqNUmber++);
            SendRF4CEPacket(packetToSend);

            counter += 84;
            OSTimeDly(injector_send_delay);
        }

        packetToSend = CreateStopPacket();
        SendRF4CEPacket(packetToSend);
        INJECTOR_MOD_HIGH(("ADPCM StopPacket sent"));
    }

    free(data);
    data = NULL;

    INJECTOR_MOD_HIGH(("seqNUmber[%d]", seqNUmber-1));
}

static STATUS CreateInjectorSem()
{
    STATUS retval = NOT_OK;

    injector_task_sem = OSSemCreate(0);
    injector_access_sem = OSSemCreate(1);

    if((injector_task_sem != NULL) && (injector_access_sem != NULL))
    {
        retval = OK;
        INJECTOR_MOD_DEBUG(("CreateInjectorSem() Success"));
    }
    else
    {
        INJECTOR_MOD_ERROR(("CreateInjectorSem() failed"));
        retval = ERROR;
    }
    return retval;
}

static STATUS DestroyInjectorSem()
{
    STATUS retval = NOT_OK;

    if(injector_task_sem != NULL)
    {
        OSSemDestroy(injector_task_sem);
        injector_task_sem = NULL;
    }

    if(injector_access_sem != NULL)
    {
        OSSemDestroy(injector_access_sem);
        injector_access_sem = NULL;
    }

    return retval;
}

static STATUS InjectorInit()
{
    STATUS ret_status = NOT_OK;

    ret_status = CreateInjectorSem();
    if(ret_status != OK)
    {
        ret_status = DestroyInjectorSem();
        INJECTOR_MOD_ERROR(("APIInitInjector DestroyInjectorSem ret_status[0x%X]", ret_status));
    }

    INJECTOR_MOD_HIGH(("APIInitInjector() ret_status[0x%X]", ret_status));

    return ret_status;
}

void InjectorTask(void *pdata)
{
    UBYTE os_err;
    STATUS ret_status = NOT_OK;
    UBYTE *fileName = NULL;
    INJECTOR_STATE state;

    INJECTOR_MOD_DEBUG(("InjectorTask() Started"));

    OSSemPend (task_sync_sem, 0,  &os_err);
    InjectorInit();
    OSSemPost(task_sync_sem);

    while (TRUE)
    {
        OSSemPend(injector_task_sem, OS_NO_TIMEOUT, &os_err);
        OSSemPend(injector_access_sem, OS_NO_TIMEOUT, &os_err);
        fileName = injector_name;
        state = injector_state;
        INJECTOR_MOD_HIGH(("InjectorTask() fileName[%s] injector_state[%d]", fileName, injector_state));
        OSSemPost(injector_access_sem);

        if(state == INJECTOR_STATE_START)
        {
            InjectVoiceData(fileName);
        }

        INJECTOR_MOD_DEBUG(("InjectorTask: state[%d]\n", state));

        OSTimeDly(2);
    }
}


STATUS APIStartInjector(UBYTE *fileName)
{
    UBYTE os_err;

    OSSemPend(injector_access_sem, OS_NO_TIMEOUT, &os_err);
    injector_name = fileName;
    injector_state = INJECTOR_STATE_START;
    INJECTOR_MOD_HIGH(("APIStartInjector() fileName[%s] injector_state[%d]", fileName, injector_state));

    OSSemPost(injector_access_sem);

    OSSemPost(injector_task_sem);

    return OK;
}

#endif /* ENABLE_VOICE_INJECTION */


