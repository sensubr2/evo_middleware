#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* API Includes */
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
#include "apidld.h"
#include "apicontext.h"
#include "apicaprv.h"
#include "apidbm.h"
#include "apisienq.h"



/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvcfg.h"
#include "client_cfg.h"
#include "istorage.h"


STATUS ENGAPIStorageGetIPParameter (_in_ IP_PARAMETER ip_parameter,
    _out_ UBYTE* address, _out_ IP_VERSION* ip_version)
{
	return OK;
}

