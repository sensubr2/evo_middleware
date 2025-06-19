#include <iostream>
#include <string>
#include <cstring>
#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

/* For Logging */
#include "appenglog.h"

#include "systemconfig.h"
#include "systemutil_thread.h"


#include "device.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "xtv1_037.h"
#include "storage_api.h"
#ifdef __cplusplus
}
#endif

#include "thirdpartyapp_server.h"

#ifdef __cplusplus
extern "C" {
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_THIRDPARTYAPP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static const char *DBUS_SERVER_PATH = "/cisco/evo/ThirdPartyAppData/MWService"; 
static const char *DBUS_SERVER_NAME = "cisco.evo.ThirdPartyAppData.MWService";


extern STATUS ENGAPIHIDEFGetAVPortEDID(AV_OUTPUT_PORT port,UBYTE *edid_buffer,USHORT *pBuffer_len);
extern STATUS STORAGE_GetGeneralSettings(NVRAM_GENERAL_SETTINGS* general_settings);


static DBus::BusDispatcher dispatcher;

ThirdPartyAppDataServer::ThirdPartyAppDataServer(DBus::Connection &connection)
  : DBus::ObjectAdaptor(connection, DBUS_SERVER_PATH)
{
}

std::vector< uint8_t > ThirdPartyAppDataServer::GetEDIDData()
{
    char edid_buffer[MAX_EDID_SIZE_IN_BYTES] = {0};
    unsigned int buffer_len = MAX_EDID_SIZE_IN_BYTES;

    ENGAPIHIDEFGetAVPortEDID(HDMI_AV_PORT,(UBYTE *)edid_buffer, (USHORT*)&buffer_len);

    return std::vector< uint8_t >(edid_buffer, edid_buffer + buffer_len);
}

std::vector< uint8_t > ThirdPartyAppDataServer::GetLanguage()
{
    STATUS status = ERROR;
    UBYTE lang[3] = {0};
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = STORAGE_GetGeneralSettings(&general_settings);
    memcpy((UBYTE*)lang, general_settings.box_language.lang, 3);

    return std::vector< uint8_t >(lang, lang + 3);

}

//Trigger to NotifyEDIDUpdate is not been called from anywhere till now. To be Done
void NotifyEDIDUpdate(std::vector< uint8_t > &EDIDData)
{
 //To be impemented
}


static void* ThirdPartyAppData_DBusThread(void* param)
{

    EPGE_DBG(("ThirdPartyAppData_DBusThread Enter "));

    DBus::_init_threading();
    DBus::default_dispatcher = &dispatcher;
    DBus::Connection bus = DBus::Connection::SessionBus();
    bus.request_name(DBUS_SERVER_NAME);

    ThirdPartyAppDataServer* thirdPartyAppDataServer = new ThirdPartyAppDataServer(bus);

    EPGE_DBG(("ThirdPartyAppData_DBusThread Entering in Loop for APP MGR DBus Msgs "));

    // Wait for DBUS messages
    dispatcher.enter();

    EPGE_DBG(("ThirdPartyAppData_DBusThread Exit "));

    return NULL;
}

STATUS ThirdPartyAppData_DbusInit(void)
{
    pthread_t pid;
    int       retValue;
    STATUS    status  = OK;

    EPGE_DBG(("ThirdPartyAppData_DbusInit Starting"));

    retValue = pthread_create(&pid, NULL, ThirdPartyAppData_DBusThread,reinterpret_cast<void*>(NULL));

    if (retValue != 0)
    {
        std::cerr << "Failed to create ThirdPartyAppData_DBusThread" << std::endl;
        EPGE_ERROR_DBG(("ThirdPartyAppData_DbusInit Thread create failed"));
        status = ERROR;
    }
    else
    {
        EPGE_DBG(("ThirdPartyAppData_DBusThread Thread created"));
    }

    return status ;
}


#ifdef __cplusplus
}
#endif

