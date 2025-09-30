#include "type.h"
#include "device.h"

/* Xtv related header files */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "xsignup.h"

/* Core headers */
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "appmgr.h"
#include "apidbm.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "apidev.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "purchase.h"
#include "stream.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"

PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION *pDuration )
{
    XSTATUS ret = X_OK ;

    return ret;
}

PUBFUNC XSTATUS XSETUP_SetStartRecordGuardTime (_in_ XDURATION duration)
{
    XSTATUS ret = X_OK ;

    return ret;
}

PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (XDURATION *pDuration                  )
{
    XSTATUS ret = X_OK ;

    return ret;
}

PUBFUNC XSTATUS XSETUP_SetEndRecordGuardTime (_in_ XDURATION duration)
{
    XSTATUS ret = X_OK ;

    return ret;
}

XSTATUS
    XTVCONTROL_GetDeletionMode(_out_ XDEL_MODE *disk_deletion_mode)
{
    XSTATUS ret = X_OK ;
    *disk_deletion_mode = E_XDEL_MODE_WARN;

    return ret;
}

XSTATUS
    XTVCONTROL_SetDeletionMode(_in_ XDEL_MODE disk_deletion_mode)
{
    XSTATUS ret = X_OK ;

    return ret;
}

XSTATUS
    XTVCONTROL_GetRecordGuardTime(_in_ XTV_GUARD_TIME_TYPE guard_time_type, _out_ XLONG *duration)
{
    XSTATUS ret = X_OK ;

    return ret;
}

XSTATUS
    XTVCONTROL_SetRecordGuardTime(_in_ XTV_GUARD_TIME_TYPE guard_time_type,_in_ XULONG duration)
{
    XSTATUS ret = X_OK ;

    return ret;
}

