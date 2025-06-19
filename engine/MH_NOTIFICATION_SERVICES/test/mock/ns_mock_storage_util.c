#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apidlddg.h"

#include "apihdtv.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "xtvtypes.h"
#include "apidld.h"
#include "apicontext.h"


/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*AppEngine includes */
#include "nvcfg.h"
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "xtvcontrol.h"
#include "istorage.h"
#include "dvbsim.h"
#include "system.h"
#include "favourites.h"

STATUS  STORAGE_API_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    return OK;
}
STATUS  STORAGE_API_GetDolbyDigitalSettings(
    NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,USHORT nvram_index)
{
    return OK;
}
STATUS  STORAGE_API_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    return OK;
}
STATUS  STORAGE_API_GetRegionInfo(_out_ NVRAM_REGION_INFO *region_info)
{
    return OK;
}
STATUS  STORAGE_API_GetIPConfigControl(_out_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config, _in_ USHORT nvram_index)
{
    return OK;
}