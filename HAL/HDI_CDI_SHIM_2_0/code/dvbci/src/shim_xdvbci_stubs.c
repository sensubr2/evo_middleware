#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"

#include "type.h"
#include "xdvbci.h"
#include "hditype.h"
#include "ucos.h"
#include "sched.h"
#include "pthread.h"
#include "semaphore.h"

#include "shim_xdvbci_test.h"
#include "shim_xdvbci_common.h"

sem_t pollSem, pollEntrySem;
sem_t resourceSem;
sem_t globalEventSem;
pthread_t threadIDHigh;
pthread_attr_t attrHigh;
uint8_t apduData[256];
int apduLength;
XDVBCIEvent globalEvent;

void updateStructForSession(int resourceID, int session_handle, int slot_handle)
{
    globalEvent.event = XDVBCI_EVENT_SESSION_REQUESTED;
    globalEvent.session_handle = session_handle;
    globalEvent.resource_id[0] = ((resourceID & 0xFF000000) >> 24);
    globalEvent.resource_id[1] = ((resourceID & 0xFF0000) >> 16);
    globalEvent.resource_id[2] = ((resourceID & 0xFF00) >> 8);
    globalEvent.resource_id[3] = (resourceID & 0xFF);
    globalEvent.slot_handle = slot_handle;  
}

void updateStructForSessionClose(int resourceID, int session_handle, int slot_handle)
{
    globalEvent.event = XDVBCI_EVENT_SESSION_CLOSED;
    globalEvent.session_handle = session_handle;
    globalEvent.resource_id[0] = ((resourceID & 0xFF000000) >> 24);
    globalEvent.resource_id[1] = ((resourceID & 0xFF0000) >> 16);
    globalEvent.resource_id[2] = ((resourceID & 0xFF00) >> 8);
    globalEvent.resource_id[3] = (resourceID & 0xFF);
    globalEvent.slot_handle = slot_handle;  
}

void updataStructForModuleInserted(int session_handle, int slot_handle)
{
    globalEvent.event = XDVBCI_EVENT_MODULE_INSERTED;
    globalEvent.session_handle = session_handle;
    globalEvent.resource_id[0] = ((RESOURCE_IDENTIFIER_CA_SUPPORT & 0xFF000000) >> 24);
    globalEvent.resource_id[1] = ((RESOURCE_IDENTIFIER_CA_SUPPORT & 0xFF0000) >> 16);
    globalEvent.resource_id[2] = ((RESOURCE_IDENTIFIER_CA_SUPPORT & 0xFF00) >> 8);
    globalEvent.resource_id[3] = (RESOURCE_IDENTIFIER_CA_SUPPORT & 0xFF);
    globalEvent.slot_handle = slot_handle;  
}

void updataStructForModuleRemoved(int session_handle, int slotHndle)
{
    globalEvent.event = XDVBCI_EVENT_MODULE_REMOVED;
    globalEvent.session_handle = session_handle;
    globalEvent.resource_id[0] = ((RESOURCE_IDENTIFIER_CA_SUPPORT & 0xFF000000) >> 24);
    globalEvent.resource_id[1] = ((RESOURCE_IDENTIFIER_CA_SUPPORT & 0xFF0000) >> 16);
    globalEvent.resource_id[2] = ((RESOURCE_IDENTIFIER_CA_SUPPORT & 0xFF00) >> 8);
    globalEvent.resource_id[3] = (RESOURCE_IDENTIFIER_CA_SUPPORT & 0xFF);
    globalEvent.slot_handle = slotHndle;    
}

void updateDateAndTimeData(int session_handle, int slotHndle)
{
    apduData[0] = ((Tdate_time_enq & 0xFF0000) >> 16);
    apduData[1] = ((Tdate_time_enq & 0xFF00) >> 8);
    apduData[2] = (Tdate_time_enq & 0xFF);
    apduData[3] = 1;
    apduData[4] = 1;

    apduLength = 5;

    globalEvent.event = XDVBCI_EVENT_APDU_RECEIVED;
    globalEvent.session_handle = session_handle;
    globalEvent.resource_id[0] = ((RESOURCE_IDENTIFIER_DATE_TIME & 0xFF000000) >> 24);
    globalEvent.resource_id[1] = ((RESOURCE_IDENTIFIER_DATE_TIME & 0xFF0000) >> 16);
    globalEvent.resource_id[2] = ((RESOURCE_IDENTIFIER_DATE_TIME & 0xFF00) >> 8);
    globalEvent.resource_id[3] = (RESOURCE_IDENTIFIER_DATE_TIME & 0xFF);
    globalEvent.slot_handle = slotHndle;    
    
}


void updateProfileReuqestData(int session_handle, int slotHndle)
{
    apduData[0] = ((Tprofile_enq & 0xFF0000) >> 16);
    apduData[1] = ((Tprofile_enq & 0xFF00) >> 8);
    apduData[2] = (Tprofile_enq & 0xFF);

    apduLength = 3;

    globalEvent.event = XDVBCI_EVENT_APDU_RECEIVED;
    globalEvent.session_handle = session_handle;
    globalEvent.resource_id[0] = ((RESOURCE_IDENTIFIER_RESOURCE_MANAGER & 0xFF000000) >> 24);
    globalEvent.resource_id[1] = ((RESOURCE_IDENTIFIER_RESOURCE_MANAGER & 0xFF0000) >> 16);
    globalEvent.resource_id[2] = ((RESOURCE_IDENTIFIER_RESOURCE_MANAGER & 0xFF00) >> 8);
    globalEvent.resource_id[3] = (RESOURCE_IDENTIFIER_RESOURCE_MANAGER & 0xFF);
    globalEvent.slot_handle = slotHndle;    
    
}


void updateAppInfoReuqestData(int session_handle, int slotHndle)
{
    apduData[0] = ((Tapplication_info & 0xFF0000) >> 16);
    apduData[1] = ((Tapplication_info & 0xFF00) >> 8);
    apduData[2] = (Tapplication_info& 0xFF);
    apduData[3] = 6;
    apduData[4] = 1;
    apduData[5] = 123;
    apduData[6] = 255;
    apduData[7] = 123;
    apduData[8] = 231;
    apduData[9] = 98;
    apduLength = 10;

    globalEvent.event = XDVBCI_EVENT_APDU_RECEIVED;
    globalEvent.session_handle = session_handle;
    globalEvent.resource_id[0] = ((RESOURCE_IDENTIFIER_APP_INFO & 0xFF000000) >> 24);
    globalEvent.resource_id[1] = ((RESOURCE_IDENTIFIER_APP_INFO & 0xFF0000) >> 16);
    globalEvent.resource_id[2] = ((RESOURCE_IDENTIFIER_APP_INFO & 0xFF00) >> 8);
    globalEvent.resource_id[3] = (RESOURCE_IDENTIFIER_APP_INFO & 0xFF);
    globalEvent.slot_handle = slotHndle;    
    
}


void dateAndTimeRequestTest(void )
{
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_DATE_TIME, 1234, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateDateAndTimeData(1234, 3456);
    sem_post(&pollSem);
}

void profileRequestTest(void)
{
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_RESOURCE_MANAGER, 1234, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateProfileReuqestData(1234, 3456);
    sem_post(&pollSem);
}


void AppInfoRequestTest(void)
{
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_DATE_TIME, 1234, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateAppInfoReuqestData(1234, 3456);
    sem_post(&pollSem);
}

void sessionListAggressiveTest(void)
{
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_APP_INFO, 1234, 3456);
    sem_post(&pollSem); 
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_APP_INFO, 1236, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_APP_INFO, 1237, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_APP_INFO, 1238, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    /*updataStructForModuleRemoved(1234, 3456);
    sem_post(&pollSem); */
    //usleep(200000);
    updateStructForSessionClose(RESOURCE_IDENTIFIER_APP_INFO, 1234, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_APP_INFO, 1234, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSessionClose(RESOURCE_IDENTIFIER_APP_INFO, 1234, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSessionClose(RESOURCE_IDENTIFIER_APP_INFO, 1235, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSessionClose(RESOURCE_IDENTIFIER_APP_INFO, 1236, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSessionClose(RESOURCE_IDENTIFIER_APP_INFO, 1237, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSessionClose(RESOURCE_IDENTIFIER_APP_INFO, 1238, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSessionClose(RESOURCE_IDENTIFIER_APP_INFO, 1234, 3456);
    sem_post(&pollSem); 
}


/**********************************************************************************
******************************          main        *******************************
***********************************************************************************/

int main()
{
    printf("\n--------- starting the resource level testing ---------\n");
    sem_init(&pollSem, 0, 0);
    sem_init(&pollEntrySem, 0, 1);
    HDICiInit();
    HDICiSetOperatingMode(0);
    //usleep(200000);
#if 0   
    updataStructForModuleInserted(1234, 3456);
    sem_post(&pollSem);
    //usleep(200000);
    updateStructForSession(RESOURCE_IDENTIFIER_APP_INFO, 1234, 3456);
    sem_post(&pollSem); 
    printf("\n******************* dt test ********************\n");
    dateAndTimeRequestTest();
    printf("\n******************* profile test ********************\n");
    profileRequestTest();
    printf("\n******************* appInfo test ********************\n");
    AppInfoRequestTest();
    printf("\n******************* stress test ********************\n");
    sessionListAggressiveTest();
#endif
    while(1) {sleep(1);}
    //xResource_task(NULL);

}


#if 0
int32_t xdvbci_apdu_send(const int32_t slot_handle,
                         const int32_t session_handle,
                         const int32_t length,
                         const uint8_t *data)
{
    uint8_t dataSend[length];
    int tag = 0;
    int dataLength = 0, u = 0;
    
    printf("Inside the function %s\n", __FUNCTION__);
    memcpy(dataSend, data, length);

    tag = (dataSend[0] << 16) | (dataSend[1] << 8) | dataSend[2];
    printf("data tag  = 0x%x\n", tag);

    dataLength = length_field(&(dataSend[3]));
    if(dataLength < 128)
        u = 1;
    else if(dataLength < 256)
        u = 2;
    else
        u = 3;

    printf("dataLength = %d\n", dataLength);
    return 0;
}

int32_t xdvbci_session_open(const int32_t slot_handle,
                            const XDVBCIResourceId resource_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 1235;
}

void xdvbci_session_close(
                       const int32_t slot_handle,
                       const int32_t session_handle)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return;
}
int32_t xdvbci_session_accept(
                       const int32_t slot_handle,
                       const int32_t session_handle,
                       const uint8_t decision)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

int32_t xdvbci_apdu_receive(const int32_t slot_handle,
                            int32_t *session_handle,
                            int32_t *length,
                            uint8_t *data)
{
    printf("Inside the function %s\n", __FUNCTION__);
    memcpy(data, apduData, apduLength);
    *length = apduLength;
    return 0;
}

void xdvbci_bypass_slot(const int32_t slot_handle,
                              const int32_t control)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return;
}
int32_t xdvbci_reset(const int32_t slot_handle)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

int32_t xdvbci_initialise(int priority)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

void xdvbci_open(DeviceName device, const uint32_t slot, int32_t *slot_handle)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return;
}

void xdvbci_close(const int32_t slot_handle)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return;
}

void xdvbci_subscribe_events(
                   const int32_t slot_handle,
                   const uint32_t events)
{
    printf("Inside the function %s\n", __FUNCTION__);
}

int32_t xdvbci_poll(XDVBCIEvent *event,
                    const int    timeout)
{
    printf("Inside the function %s\n", __FUNCTION__);
    sem_wait(&pollEntrySem);
    sem_wait(&pollSem);
    *event = globalEvent;
    sem_post(&pollEntrySem);
    return 0;
}

#endif
HDI_STATUS CORECiCaRegister(void)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiCaListCaSystemId (USHORT *list,
                                   USHORT nb_ca_system_id)
{
    printf("Inside the function %s, nb_ca_system_id = %d\n", 
        __FUNCTION__, nb_ca_system_id);
    int i = 0;
    uint16_t pid[3] = {2048, 2049, 2050};
    //uint16_t pid[3] = {502, 602, 702};
    while(i < nb_ca_system_id){
        printf("%d . ID = 0x%x\n", i+1, list[i]);
        i++;
    }
    if(list[0] == 0xb000){
    printf("Sending CONAX PMT\n");
    uint16_t pid[3] = {2048, 2049, 2050};
    HDICiRouteSlot(0, 0);
    HDICiNotifyCamPmt(CONAX402_PMT, 50, 0);
    HDICiStartDescramble(&pid, 3, 0);
    }else{
#if 0   
    printf("Sending Cryptoworks PMT\n");
    uint16_t pid[3] = {2048, 2049, 2050};
    HDICiRouteSlot(0, 0);
    HDICiNotifyCamPmt(Cryptowork_TRAVEL_PMT, 87, 0);
    HDICiStartDescramble(&pid, 3, 0);
#else
    printf("Sending Cryptoworks PMT\n");
    uint16_t pid[2] = {2107, 2167};
    //cdi_devices();
    
    HDICiRouteSlot(0, 0);
    HDICiNotifyCamPmt(CryptoWorks_dgn_5e6, 50, 0);
    HDICiStartDescramble(&pid, 2, 0);
    
#endif
    }
    return 0;
}

HDI_STATUS CORECiCaUnregister(void)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiDtTimeRequest(  ULONG   *utc_time, 
                                        SHORT   *local_offset)
{
    printf("Inside the function %s\n", __FUNCTION__);
    *utc_time = 100;
    *local_offset = 0;
    return 0;
}

HDI_STATUS CORECiHcTune(USHORT network_id,
                               USHORT original_network_id,
                               USHORT transport_stream_id,
                               USHORT service_id,
                               USHORT reference,
                               USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiHcReplace( USHORT old_pid,
                                    USHORT new_pid,
                                    USHORT reference,
                                    USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiHcClear(USHORT reference,
                                USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}


HDI_STATUS CORECiMmiOpen(UBYTE mmi_id,
                                USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiMmiClose(UBYTE mmi_id,
                                USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiInsertModule (USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiExtractModule (USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiMmiTables ( UBYTE *list_char_tables,
                                    ULONG max_size,
                                    USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}


HDI_STATUS CORECiMmiListAppli(CI_MSG_INFO_APPLI_CHANGE  *list_appli,
                                     USHORT slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}


HDI_STATUS CORECiMmiCmd (UBYTE           mmi_id,
                                CI_MMI_TYPE     mmi_type,
                                CI_MMI_DATA     *mmi_data,
                                USHORT          slot_id)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}

HDI_STATUS CORECiSlotCapabilites(USHORT slot_id,
    UBYTE num_of_tuner_devices, DEVICE_NO * array_of_tuner_numbers)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}


OS_EVENT * OSSemCreate(USHORT cnt)
{
    OS_EVENT *retval = NULL;
    //printf("Inside the function %s\n", __FUNCTION__);
    retval = (OS_EVENT *)malloc(sizeof(OS_EVENT));
    return ;
}

void OSSemPend(OS_EVENT * pevent, USHORT timeout, UBYTE * err)
{
    //printf("Inside the function %s\n", __FUNCTION__);
    return;
}

OS_STATUS OSSemPost(OS_EVENT * pevent)
{
    //printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}


OS_STATUS OSAddTask(void(* task)(void * pd), UBYTE priority, ULONG * stack_start, USHORT stack_size)
{
    struct sched_param paramHigh = {(int)priority};
    int Status = 0;

    //printf("Inside the function %s\n", __FUNCTION__);
        
    pthread_attr_init(&attrHigh);
    pthread_attr_setschedpolicy( &attrHigh, SCHED_RR);
    pthread_attr_setschedparam(&attrHigh, &paramHigh);

   if((Status = pthread_create(&threadIDHigh, &attrHigh, task, NULL)) != 0)
   {
        printf("BABU: High priority task creation FAILED!! os_err = %d\n", Status);
        return;
   }
   else
   {
        //printf("BABU: Highest priority task created SUCCESSFULLY\n");
   }

    return 0;
}


HDI_STATUS AttachDemuxSource(DEVICE_NO demux_no, DeviceName * devicename)
{
    printf("Inside the function %s\n", __FUNCTION__);
    return 0;
}
