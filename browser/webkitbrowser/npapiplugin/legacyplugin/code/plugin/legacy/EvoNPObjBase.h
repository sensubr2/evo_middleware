#ifndef _EVONPOBJBASE_H_
#define _EVONPOBJBASE_H_

#include <iostream>
#include <string>
#include <map>
#include <npfunctions.h>
#include "apiofs.h"
#include "apicagen.h"

using namespace std;

typedef struct _SERVICE_SELECTION_STATUS
{
    NPUTF8 *dvbUrl;
    int    serviceStatus;
} SERVICE_SELECTION_STATUS;

typedef struct _ITV_PING_PAYLOAD
{
    PING_HANDLE handle;
    ULONG round_trip_time;
    PING_STATUS ping_status;
    PING_ERROR_CODE error_code;
} ITV_PING_PAYLOAD;

typedef struct _DNS_RESOLVER_DATA
{
    string* resolvedAddr;
    int dnsReslvStatus;
} DNS_RESOLVER_DATA;

typedef struct _NPN_CALLBACK_PAYLOAD
{
    unsigned int id;
    ULONG event;
    union {
        PL_CA_CARD_STATUS pl_card_status;
        SERVICE_SELECTION_STATUS serviceSelection;
#ifdef FEATURE_OVERLAY_APP
        APPMGR_APP_STATE appState;
        APPMGR_APP_MESSAGE_DATA appData;
#endif
        ITV_PING_PAYLOAD ping_data;
        PL_OFS_COMM_LINK_STATUS nw_status;
        DNS_RESOLVER_DATA dns_data;
    } data;
} NPN_CALLBACK_PAYLOAD;

class EvoNPObjBase : public NPObject
{
    public:
        EvoNPObjBase();
        virtual void event(NPN_CALLBACK_PAYLOAD*){};

        static EvoNPObjBase* getTarget(unsigned int);
        static void _Deallocate(NPObject *npobj);
        static void _Invalidate(NPObject *npobj) { };
        static bool _HasMethod(NPObject *npobj, NPIdentifier name);
        static bool _Invoke(NPObject *npobj, NPIdentifier name,
            const NPVariant *args, uint32_t argCount, NPVariant *result);
        static bool _InvokeDefault(NPObject *npobj, const NPVariant *args,
            uint32_t argCount, NPVariant *result) {return false; };
        static bool _HasProperty(NPObject * npobj, NPIdentifier name);
        static bool _GetProperty(NPObject *npobj, NPIdentifier name, NPVariant *result);
        static bool _SetProperty(NPObject *npobj, NPIdentifier name,
            const NPVariant *value);
        static bool _RemoveProperty(NPObject *npobj, NPIdentifier name) {return false; };
        static bool _Enumerate(NPObject *npobj, NPIdentifier **identifier,
            uint32_t *count) {return false; };
        static bool _Construct(NPObject *npobj, const NPVariant *args,
            uint32_t argCount, NPVariant *result) {return false; };

        static void PluginThreadAsyncCall(NPN_CALLBACK_PAYLOAD* npn_payload);

    protected:
        NPP m_npp;

        virtual ~EvoNPObjBase();
        unsigned int getId();

        virtual bool invoke(NPIdentifier name, const NPVariant *args,
            uint32_t argCount, NPVariant *result) { return false;};
        virtual bool hasMethod(NPIdentifier name) { return false; };
        virtual bool hasProperty(NPIdentifier name) { return false; };
        virtual bool setProperty(NPIdentifier name, const NPVariant *value) { return false; };
        virtual bool getProperty(NPIdentifier name, NPVariant *value) { return false; };

    private:
        unsigned int m_id;

        static std::map<unsigned int, EvoNPObjBase*> s_targetMap;
};

#define EVO_INITIALIZE_NP_CLASS(className, npClassVar) \
                NPClass className::npClassVar = \
                {\
                    NP_CLASS_STRUCT_VERSION,\
                    className::Allocate,\
                    EvoNPObjBase::_Deallocate,\
                    EvoNPObjBase::_Invalidate,\
                    EvoNPObjBase::_HasMethod,\
                    EvoNPObjBase::_Invoke,\
                    EvoNPObjBase::_InvokeDefault,\
                    EvoNPObjBase::_HasProperty,\
                    EvoNPObjBase::_GetProperty,\
                    EvoNPObjBase::_SetProperty,\
                    EvoNPObjBase::_RemoveProperty,\
                    EvoNPObjBase::_Enumerate,\
                    EvoNPObjBase::_Construct\
                }
#endif

