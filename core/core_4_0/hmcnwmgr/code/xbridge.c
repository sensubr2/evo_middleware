/*
    Copyright (c) Synamedia Limited 2019
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <unistd.h>
/* General includes */
#include "type.h"
#include "ucos.h"


#include "xbridge.h"


int32_t nm_xnet_bridge_create (const XNetIfName brName, const uint8_t stpControl);
int32_t nm_xnet_bridge_delete(const XNetIfName brName);
int32_t nm_xnet_bridge_add_interface(const XNetIfName brName,const XNetIfName ifName);
int32_t nm_xnet_bridge_del_interface (const XNetIfName brName, const XNetIfName ifName);

static int f_first_interface_added = 0;

#if 0
#define XNET_BR_DBG(_X_) printf("\n [HRB:BR]:%s %d> ",__FILE__, __LINE__); printf _X_;printf("\n")
#define XNET_BR_ENTRY_DBG(_X_)   printf(_X_,__FILE__, __LINE__);printf("\n")
#define XNET_BR_EXIT_DBG(_X_)   printf(_X_,__FILE__, __LINE__);printf("\n")
#else
#define XNET_BR_DBG(_X_)
#define XNET_BR_ENTRY_DBG(_X_)
#define XNET_BR_EXIT_DBG(_X_)
#endif

#define MAX_COMMAND_SIZE  (200)

extern int nvram_set(const char *name, const char *value);
extern char * nvram_get(const char *name);
extern int nvram_unset(const char *name);
extern int nvram_commit(void);

int32_t xnet_bridge_initialise(const int priority)
{
    XNET_BR_ENTRY_DBG("xnet_bridge_initialise entry");

    XNET_BR_DBG((" xnet_bridge_initialise  priority %d and No action taken in Init",priority));

    XNET_BR_EXIT_DBG("xnet_bridge_initialise exit");
    return 0;
}

void xnet_bridge_terminate(void)
{
    XNET_BR_ENTRY_DBG("xnet_bridge_terminate entry");

    XNET_BR_EXIT_DBG("xnet_bridge_terminate exit");
}

void xnet_bridge_get_interface_versions(uint32_t * versions)
{
    XNET_BR_ENTRY_DBG("xnet_bridge_get_interface_versions entry");

    *versions = XNET_BRIDGE_INTERFACE_V0;
    XNET_BR_DBG((" xnet_bridge_get_interface  versions %d",*versions));

    XNET_BR_EXIT_DBG("xnet_bridge_get_interface_versions exit");
}


void xnet_bridge_get_interface(uint32_t interfaceVersion,
                               void *ptrInterface)
{

    XNetBridgeInterfaceV0 *PtrNetBridge;

    XNET_BR_ENTRY_DBG("xnet_bridge_get_interface entry");

    if((interfaceVersion == XNET_BRIDGE_INTERFACE_V0) && (ptrInterface != NULL))
    {
        PtrNetBridge = (XNetBridgeInterfaceV0 *)ptrInterface;
        PtrNetBridge->creation = nm_xnet_bridge_create;
        PtrNetBridge->deletion = nm_xnet_bridge_delete;
        PtrNetBridge->addInterface = nm_xnet_bridge_add_interface;
        PtrNetBridge->delInterface =nm_xnet_bridge_del_interface;
        XNET_BR_DBG((" xnet_bridge_get_interface  PtrNetBridge->creation 0x%x",PtrNetBridge->creation));
        XNET_BR_DBG((" xnet_bridge_get_interface  PtrNetBridge->deletion 0x%x",PtrNetBridge->deletion));
        XNET_BR_DBG((" xnet_bridge_get_interface  PtrNetBridge->addInterface 0x%x",PtrNetBridge->addInterface));
        XNET_BR_DBG((" xnet_bridge_get_interface  PtrNetBridge->delInterface 0x%x",PtrNetBridge->delInterface));
    }
    XNET_BR_EXIT_DBG("xnet_bridge_get_interface exit");
}


int32_t nm_xnet_bridge_create (const XNetIfName brName, const uint8_t stpControl)
{
    int32_t ret_val=0;
    char command[MAX_COMMAND_SIZE];

    XNET_BR_ENTRY_DBG("nm_xnet_bridge_create entry ");
    memset(command, 0, MAX_COMMAND_SIZE);
    strcpy(command, "brctl addbr ");
    strcat(command, brName);
    ret_val = system(command);

    if(ret_val != -1)
    {
        ret_val = 0;
        f_first_interface_added = 0;
    }

    XNET_BR_EXIT_DBG("xnet_bridge_get_interface exit");
    return ret_val;
}

int32_t nm_xnet_bridge_delete(const XNetIfName brName)
{
    int32_t ret_val=0;
    char command[MAX_COMMAND_SIZE];

    XNET_BR_ENTRY_DBG("nm_xnet_bridge_delete entry");
    memset(command, 0, MAX_COMMAND_SIZE);
    strcpy(command, "brctl delbr ");
    strcat(command, brName);

    XNET_BR_DBG(("system command to execute: [%s]",command ));
    ret_val = system(command);

    XNET_BR_DBG((" nm_xnet_bridge_delete  Bridge name[%s]  ret_val=%d",brName,ret_val ));
    if(ret_val != -1)
    {
        f_first_interface_added = 0;
        ret_val = 0;
    }
    XNET_BR_EXIT_DBG("nm_xnet_bridge_delete exit");
    return ret_val;
}

int32_t nm_xnet_bridge_add_interface(const XNetIfName brName,const XNetIfName ifName)
{
    int32_t ret_val=0;
    char buf[MAX_COMMAND_SIZE] = {0};

    XNET_BR_ENTRY_DBG("nm_xnet_bridge_add_interface entry");

    if(strcmp(brName, "br0") == 0) {
#if 1
        sprintf(buf, "%s %s\"", "nvram set lan_ifnames=\"rgmii_1 eth2", ifName);
#else
        sprintf(buf, "%s %s", "rgmii_1 eth2", ifName);
        nvram_set("lan_ifnames", buf);
#endif
    } else {
#if 1
        sprintf(buf, "%s%s\"", "nvram set lan1_ifnames=\"", ifName);
#else
        nvram_set("lan1_ifnames", ifName);
#endif
    }

#if 1
    printf("SAIA:************&&&&&&&&& %s &&&&&&&&&&&&*************\n", buf);
    system(buf);

    printf("SAIA:: nvram Commit\n");
    system("nvram commit");
#else
    nvram_commit();
#endif

    system("sync");

    printf("SAIA:: rc restart\n");
    system("rc restart");

    if(strcmp(brName, "br0") == 0) {
        system("udhcpc -i br0");
    }

    XNET_BR_EXIT_DBG("nm_xnet_bridge_add_interface exit");
    return ret_val;
}

int32_t nm_xnet_bridge_del_interface (const XNetIfName brName, const XNetIfName ifName)
{
    int32_t ret_val=0;
    char buf[MAX_COMMAND_SIZE] = {0};

    XNET_BR_ENTRY_DBG("nm_xnet_bridge_del_interface entry");

    if(strcmp(brName, "br0") == 0) {
        sprintf(buf, "%s", "nvram set lan_ifnames=\"rgmii_1 eth2\"");
    } else {
        sprintf(buf, "%s", "nvram set lan1_ifnames=\"\"");
    }

    printf("SAIR:************&&&&&&&&& %s &&&&&&&&&&&&*************\n", buf);
    system(buf);

    system("nvram commit");
    system("sync");

    system("rc restart");

    XNET_BR_EXIT_DBG("nm_xnet_bridge_del_interface exit");
    return ret_val;
}


