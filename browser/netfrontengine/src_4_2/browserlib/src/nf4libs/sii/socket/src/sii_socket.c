/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/global.h>
#include <sii/global_env.h>
#include <sii/coll.h>
#include <sii/memory.h>
#include <sii/socket.h>

sii_enum(FNetworkConnectionManager_State) {
    FNetworkConnectionManager_State_DORMANT = 0,
    FNetworkConnectionManager_State_WAITING_QUERY,
    FNetworkConnectionManager_State_Enums
};

struct FNetworkConnectionManager_ {
    FNetworkConnectionManager_QueryProc fQueryProc;
    sii_opaque fQueryProcUserData;
    FList fList;
    sii_int fState;
};
typedef struct FNetworkConnectionManager_ FNetworkConnectionManager;

struct FNetworkConnectionManagerItem_ {
    FNetworkConnectionManager_ReplyConfirmProc fCallback;
    sii_opaque fUserData;
};

static FNetworkConnectionManager *
FNetworkConnectionManager_New(FVarBag *in_varbag)
{
    FNetworkConnectionManager *self;
    sii_bool ok;

    self = sii_memory_zeroalloc(sii_sizeof(FNetworkConnectionManager));
    if (sii_nil == self) {
        return sii_nil;
    }
    ok = FList_Initialize(&self->fList, in_varbag);
    if (!ok) {
        sii_memory_free(self);
    }
    return self;
}

static void
FNetworkConnectionManager_Delete(FNetworkConnectionManager *self)
{
    FList_Finalize(&self->fList);
    sii_memory_free(self);
}

sii_bool
sii_package_socket_initialize(void)
{
    FNetworkConnectionManager *mgr;

    mgr = FNetworkConnectionManager_New(FGlobalEnv_VarBag());
    if (sii_nil == mgr) {
        return sii_false;
    }
    sii_global_variable_set(SII_PACKAGE_GLOBAL_SOCKET, mgr);
    return sii_true;
}

void
sii_package_socket_finalize(void)
{
    FNetworkConnectionManager_Delete((FNetworkConnectionManager *)sii_global_variable_get(SII_PACKAGE_GLOBAL_SOCKET));
}

void
FNetworkConnectionManager_SetQueryProc(FNetworkConnectionManager_QueryProc in_callback, sii_opaque in_userdata)
{
    FNetworkConnectionManager *self = (FNetworkConnectionManager *)sii_global_variable_get(SII_PACKAGE_GLOBAL_SOCKET);
    self->fQueryProc = in_callback;
    self->fQueryProcUserData = in_userdata;
}

sii_int
FNetworkConnectionManager_ReplyToQuery(sii_bool in_doconnect)
{
    FNetworkConnectionManager *self;
    FList *list;
    FNetworkConnectionManagerItem *item;
    sii_int ret;

    self = (FNetworkConnectionManager *)sii_global_variable_get(SII_PACKAGE_GLOBAL_SOCKET);

    SII_ASSERT(FNetworkConnectionManager_State_WAITING_QUERY == self->fState);
    if (FNetworkConnectionManager_State_WAITING_QUERY != self->fState) {
        /* Ugh!: there is no way to cancel query to application */
        return SII_E_OK;
    }

    list = &self->fList;
    ret = (in_doconnect ? SII_E_OK : SII_E_GENERIC);

    for (item = FList_First(list); sii_nil != item; item = FList_First(list)) {
        item->fCallback(ret, item->fUserData);
        FList_Unchain(list, item);
    }
    self->fState = FNetworkConnectionManager_State_DORMANT;

    return SII_E_OK;
}

static sii_int
FNetworkConnectionManager_CheckQuery(FNetworkConnectionManager *self)
{
    int err;

    if (sii_nil == self->fQueryProc) {
        err = SII_E_OK;
    } else {
        err = self->fQueryProc(self->fQueryProcUserData);
    }

    switch (err) {
    case SII_E_OK:
    case SII_E_GENERIC:
        self->fState = FNetworkConnectionManager_State_WAITING_QUERY;
        FNetworkConnectionManager_ReplyToQuery(SII_E_OK == err);
        break;
    case SII_E_IOSLEEP:
        self->fState = FNetworkConnectionManager_State_WAITING_QUERY;
        break;
    default:
        SII_ASSERT(sii_false);
        err = SII_E_GENERIC;
        break;
    }
    return err;
}

FNetworkConnectionManagerItem *
FNetworkConnectionManagerItem_New(FNetworkConnectionManager_ReplyConfirmProc in_callback, sii_opaque in_userdata)
{
    FNetworkConnectionManager *cls = (FNetworkConnectionManager *)sii_global_variable_get(SII_PACKAGE_GLOBAL_SOCKET);
    FNetworkConnectionManagerItem *self;

    self = FList_NewItem(&cls->fList, sii_sizeof(FNetworkConnectionManagerItem));
    if (self != sii_nil) {
        self->fCallback = in_callback;
        self->fUserData = in_userdata;
    }
    return self;
}

sii_int
FNetworkConnectionManagerItem_Confirm(FNetworkConnectionManagerItem *self)
{
    FNetworkConnectionManager *cls = (FNetworkConnectionManager *)sii_global_variable_get(SII_PACKAGE_GLOBAL_SOCKET);
    sii_int err;
    
    switch (cls->fState) {
    case FNetworkConnectionManager_State_DORMANT:
        err = FNetworkConnectionManager_CheckQuery(cls);
        if (SII_E_IOSLEEP != err) {
            break;
        }
        /* fall through */
    case FNetworkConnectionManager_State_WAITING_QUERY:
        /* append FNetworkConnectionManagerItem to waiting list */
        FList_Append(&cls->fList, self);
        err = SII_E_IOSLEEP;
        break;
    default:
        SII_ASSERT(sii_false);
        err = SII_E_GENERIC;
        break;
    }
    return err;
}

void
FNetworkConnectionManagerItem_Delete(FNetworkConnectionManagerItem *self)
{
    FNetworkConnectionManager *cls = (FNetworkConnectionManager *)sii_global_variable_get(SII_PACKAGE_GLOBAL_SOCKET);

    FList_DeleteItem(&cls->fList, self);
    if (FList_IsEmpty(&cls->fList)) {
        cls->fState =FNetworkConnectionManager_State_DORMANT;
    }
}
