/*
Copyright ((c)) NDS Limited 2005-2016

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 3
*/

/*
FOS header file for the general helper.
This file is immutable. Do not edit.
*/


/* System */
#include <string.h>
#include <assert.h>
#include <fcntl.h>
#include<stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <ctype.h>
#include <errno.h>
#include <semaphore.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/poll.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/time.h>
#include <math.h>

/* CDI */
#include "xmoca.h"


/**** App helper functions */
static unsigned char     privacy_en = 0;

static XMoCAIfName ifName = "moca0";
static XMoCACapsEx caps;
static XMoCACapsV0 capsV0;
static XMoCACapsV1 capsV1;
static XMoCAConfig config;
static XMoCAStatus get_status;
static XMoCAInterfaceInfo interface_info;
static XMoCANetworkInfo network_info;
static XMoCAManagedInfo managed_info;
static XMoCAMacStats node_stats;
static XMoCAL2meQuery l2me_query;
static XMoCAL2meResult l2me_result;
static XMoCABandEInfo info;

void GetNodeInfo();
static char *MocaEvent2String(uint32_t event);


int f;
int             ret = 0;
unsigned int    i = 0;
int             event_queue_fd;
uint32_t        events_mask;
uint32_t        timeout, l2me_ops;
char pass[17];


/*******************************************************************************
 *  Function Name : GetInput
 *  Description   : thread function to get input from user
 ******************************************************************************/

void *GetInput()
{

    while(1)
    {	
        getchar();
        if (getchar() == '\n')
        {
            printf("\nEnter your Choice:\n"
                   " 1  - Enable Moca \n"
                   " 2  - Disable Moca \n"
                   " 3  - Re-Configure Moca \n"
                   " 4  - Enable Encryption\n"
                   " 5  - Disable Encryption\n"
                   " 6  - Moca Diagnostics\n"
                   " 7  - Enable Bridge\n"
                   " 8  - Disable Bridge\n"
                   " 9  - Reset Moca \n");			
            }
         char ifconfig;
         int input;
         scanf("%d",&input);
         switch(input)
         {
             case 1:
                 EnableMocaInterface();
                 break;

             case 2:
                 DisableMocaInterface();
                 break;

             case 3:
                 DisableMocaInterface();
                 printf("Enter the channel frequency in MHZ\n");
             back:
                scanf("%d",&f);
                switch(f)
               {
                    case 525:
                       config.channelFrequency = XMOCA_CHANNEL_FREQUENCY_525MHZ;
                       break;
	
                    case 550:
                       config.channelFrequency = XMOCA_CHANNEL_FREQUENCY_550MHZ;
                       break;
				
                    case 575:
                       config.channelFrequency = XMOCA_CHANNEL_FREQUENCY_575MHZ;
                       break;

                    case 600:
                       config.channelFrequency = XMOCA_CHANNEL_FREQUENCY_600MHZ;
                       break;
					
                    case 625:
                       config.channelFrequency = XMOCA_CHANNEL_FREQUENCY_625MHZ;
                       break;

                    default:
                       printf("enter valid frequency\n");
                       goto back;
                 }
                 MocaReConfigure();
                 EnableMocaInterface();
                 break;


             case 4:
                 DisableMocaInterface();
                 ret = xmoca_get_status (ifName, &get_status);
                 if(get_status.interfaceState =2)
                 {
                    privacy_en = 1;
                    printf("enter the 17 digit password\n");
                    scanf("%s",pass);
                    config.passwordLength = 17;
                    strncpy ((char *) config.password, pass, 17);
                 }
                 MocaReConfigure();
                 EnableMocaInterface();
                 printf("password is enabled\n");
                 break;

             case 5:
                 DisableMocaInterface();
                 ret = xmoca_get_status (ifName, &get_status);
                 if(get_status.interfaceState =2)
                 {
                    privacy_en = 0;
                    config.passwordLength = 0;
                    config.password[0] = '\0';
                 }
                 MocaReConfigure();
                 EnableMocaInterface();
                 printf("password is disabled\n");
                 break;
					
             case 6:
                 MocaDiagnostics();
                 break;
					
             case 7:
                 DisableMocaInterface();
                 ret = xmoca_get_status (ifName, &get_status);
                 if(get_status.interfaceState =2)
                 {
                    config.enableBridging = 1;
                 }
                 MocaReConfigure();
                 EnableMocaInterface();
                 ifconfig;
                 break;

             case 8:
                 DisableMocaInterface();
                 ret = xmoca_get_status (ifName, &get_status);
                 if(get_status.interfaceState =2)
                 {
                    config.enableBridging = 0;
                 }
                 MocaReConfigure();
                 EnableMocaInterface();
                 ifconfig;
                 break;

             case 9:
                 MocaL2mecaps();
                 MocaResetRequest();
                 break;

             default:
                 printf("Invalid option selected \n");
                 break;
         }
     }
}



int main (int argc, char *argv[])
{
    MocaInitialise();
    MocaGetCapsAndVersion();
    MocaConfigure();
    MocaOpenEventQueue();
    MocaSubscribeForEvents();
    EnableMocaInterface();
    MocaL2mecaps();
    pthread_t id; 
    int ret;
	
    /* 8. Poll for the event(s) */
    printf ("\n ----------- Poll for the event -------------- \n");
    struct pollfd   poller;
    XMoCAEvent      moca_event;
    int             event;

    poller.fd = event_queue_fd;
    poller.events = POLLIN;
    poller.revents = 0;

    ret=pthread_create(&id,NULL,GetInput,NULL);

    while(1)
    {
        memset(&moca_event,0,sizeof(XMoCAEvent));
        event = poll (&poller, 1, -1);
        if (event == 0)
        {
            printf ("\n\t Event poll timed out. \n");
        }
        else if (event < 0)
        {
            printf ("\t Event poll failed. \n");
        }
         /* 9. MoCA get event(s) */
        printf ("\n ----------- XMOCA_GET_EVENT -------------- \n");
        if (poller.revents & POLLIN)
        {
            ret = xmoca_get_event (event_queue_fd, &moca_event);
            printf("\nxmoca_get_event: 0x%x\n",moca_event.event);
            if (ret != 0)
            {
               printf ("xmoca_get_event() returned an error, errno = %08x \n", errno);
               printf ("Exiting the test app!! \n");
               return (-1);
            }
            else
            {
                printf("========================================================");
                printf ("\n\t Rx Event (%s)%#x on i/f: %s\n",MocaEvent2String(moca_event.event),moca_event.event,moca_event.ifName);
                printf("========================================================\n");
                switch(moca_event.event)
                {
                    case XMOCA_EVENT_NODE_JOINED:
                        MocaGetinterfacestatus();
                        MocaGetInterfaceInfo();
                        MocaGetNetworkInfo();
                        GetNodeInfo();
                        break;

                    case XMOCA_EVENT_NODE_DROPPED:
                         break;

                    case XMOCA_EVENT_NETWORK_NC_HANDOFF:
                    case XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED:
                        MocaGetinterfacestatus();
                        MocaGetNetworkInfo();
                        break;

                    case XMOCA_EVENT_NETWORK_RESET:
                        break;

                    case XMOCA_EVENT_RESET_FAILED:
                        break;

                    case XMOCA_EVENT_L2ME_SUCCESS:
                        break;
                    case XMOCA_EVENT_L2ME_FAILED:
                        break;

                     default:
                        break;
                }
            }
        }
    }
}


/*******************************************************************************
 *  Function Name : GetNodeInfo
 *  Description   : This function gives information about node
 ******************************************************************************/
void GetNodeInfo()
{
    int ret;
    printf ("\n ----------- XMOCA_GET_NODE_INFO -------------- \n");
    ret = xmoca_get_node_info (ifName, &node_stats);
    if (ret != 0)
    {
        printf ("xmoca_get_node_info() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        //return (-1);
    }
    else
    {
        printf ("MoCA node information :"
             "\n\t stats.GUID                    = 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x:0x%x:0x%x"
             "\n\t stats.txPkts                  = %d"
             "\n\t stats.rxPkts                  = %d \n",
             node_stats.nodeGuid[0], node_stats.nodeGuid[1],
             node_stats.nodeGuid[2], node_stats.nodeGuid[3],
             node_stats.nodeGuid[4], node_stats.nodeGuid[5],
             node_stats.nodeGuid[6], node_stats.nodeGuid[7], node_stats.txPktCount, node_stats.rxPktCount);
    }
}


/*******************************************************************************
 *  Function Name : MocaInitialise
 *  Description   : This function is for intialising moca
 ******************************************************************************/
int MocaInitialise()
{
    printf ("\n ----------- XMOCA_INITIALISE ------------ \n");
    ret = xmoca_initialise ();
    if (ret != 0)
    {
         printf ("xmoca_initialise() returned an error, errno = %08x \n", errno);
         printf ("Exiting the test app!! \n");
         return (-1);
    }
}


/*******************************************************************************
 *  Function Name : MocaGetCapsAndVersion
 *  Description   : This function is to get capabilities and version of moca
 ******************************************************************************/
int MocaGetCapsAndVersion()
{
    uint32_t      version;
    printf ("\n ----------- XMOCA_GET_CAPS_EX_VERSION -------------- \n");
    strcpy (ifName, "moca0");
    ret = xmoca_get_caps_ex_versions (ifName, &version);
    if (ret != 0)
    {
      printf ("xmoca_get_caps_ex_versions() returned an error, errno = %08x \n", errno);
      printf ("Exiting the test app!! \n");
      return (-1);
    }
    else
    {
      printf ("MoCA interface capabilities version = %d \n", version);
    }

    printf ("\n ----------- XMOCA_GET_CAPS -------------- \n");
    caps.version = version;
    caps.capability = &capsV1;
    ret = xmoca_get_caps_ex (ifName, &caps);
    if (ret != 0)
    {
        printf ("xmoca_get_caps_ex() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
    else
    {
        printf ("MoCA interface capabilities :"
             "\n\t supportedMoCAVersion           = 0x%x"
             "\n\t supportedBands                 = 0x%x"
             "\n\t Basic features                 = 0x%x"
             "\n\t Managed features               = 0x%x"
             "\n\t pQos    features               = 0x%x"
             "\n\t vendor                         = %s"
             "\n\t hwRevision                     = %s\n",
             capsV1.supportedMoCAVersion, capsV1.supportedBands, capsV1.basicFeatures,capsV1.managedFeatures,capsV1.pqosFeatures, capsV1.vendor, capsV1.hwRevision);
    }
}


/*******************************************************************************
*  Function Name : MocaConfigure
*  Description	 : This function is for configure moca parameters
******************************************************************************/

int MocaConfigure()
{
    config.deviceType = XMOCA_DEVICE_OSP;
    config.operatingBand = XMOCA_FREQUENCY_BAND_E;
    config.channelFrequency = XMOCA_CHANNEL_FREQUENCY_525MHZ;
    config.isSingleChannel = 0;
    config.isPreferredNC = 0;
    config.enableBridging = 0;

    if (privacy_en)
    {
        config.passwordLength = 17;
        strncpy ((char *) config.password, "00000000000000000", 17);
    }
    else
    {
        config.passwordLength = 0;
        config.password[0] = '\0';
    }

    config.txBeaconPowerLevel = XMOCA_BEACON_BACKOFF_9DB;

    config.tabooStart = 41;
    config.tabooMask = 0x00f80000;

    printf ("\n ----------- XMOCA_CONFIGURE -------------- \n");
    printf("\nconfig.deviceType %d ",config.deviceType);
    printf("\nconfig.operatingBand %d ",config.operatingBand ); 
    printf("\nconfig.channelFrequency %d ",config.channelFrequency );       
    printf("\nconfig.isSingleChannel %d ",config.isSingleChannel );         
    printf("\nconfig.isPreferredNC %d ",config.isPreferredNC );             
    printf("\nconfig.enableBridging %d ",config.enableBridging );                   
    printf("\nconfig.passwordLength %d ",config.passwordLength );               
    ret = xmoca_configure (ifName, &config);
    if (ret != 0)
    {
        printf ("xmoca_configure() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
}



/*******************************************************************************
*  Function Name : MocaReConfigure
*  Description	 : This function is for Reconfigure moca parameters
******************************************************************************/
int MocaReConfigure()
{
    config.deviceType = XMOCA_DEVICE_OSP;
    config.operatingBand = XMOCA_FREQUENCY_BAND_E;
    config.isSingleChannel = 0;
    config.isPreferredNC = 0;


    config.txBeaconPowerLevel = XMOCA_BEACON_BACKOFF_9DB;

    config.tabooStart = 41;
    config.tabooMask = 0x00f80000;

    printf ("\n ----------- XMOCA_CONFIGURE -------------- \n");
    printf("\nconfig.deviceType %d ",config.deviceType);
    printf("\nconfig.operatingBand %d ",config.operatingBand ); 
    printf("\nconfig.channelFrequency %d ",config.channelFrequency );       
    printf("\nconfig.isSingleChannel %d ",config.isSingleChannel );         
    printf("\nconfig.isPreferredNC %d ",config.isPreferredNC );             
    printf("\nconfig.enableBridging %d ",config.enableBridging );                   
    printf("\nconfig.passwordLength %d ",config.passwordLength );               
    ret = xmoca_configure (ifName, &config);
    if (ret != 0)
    {
        printf ("xmoca_configure() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }

}


/*******************************************************************************
*  Function Name : MocaOpenEventQueue
*  Description	 : This function maintain an event queue
******************************************************************************/
	
int MocaOpenEventQueue()
{
    printf ("\n ----------- XMOCA_OPEN_EVENT_QUEUE -------------- \n");
    event_queue_fd = xmoca_open_event_queue (5);        // queue length of 5
    if (event_queue_fd < 0)
    {
        printf ("xmoca_configure() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
}


/*******************************************************************************
*  Function Name : MocaSubscribeForEvents
*  Description	 : This function for event mask
******************************************************************************/


int MocaSubscribeForEvents()
{
        printf ("\n ----------- XMOCA_SUBSCRIBE_EVENTS -------------- \n");
    
        /* subscribe for the MoCA NODE JOINED event */
        events_mask = (XMOCA_EVENT_NODE_JOINED | 
                       XMOCA_EVENT_NODE_DROPPED |
                       XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED |
                       XMOCA_EVENT_NETWORK_NC_HANDOFF |
                       XMOCA_EVENT_NETWORK_RESET |
                       XMOCA_EVENT_RESET_FAILED |
                       XMOCA_EVENT_ADMISSION_FAILED_PWD |
                       XMOCA_EVENT_ADMISSION_FAILED_TURBO |
                       XMOCA_EVENT_L2ME_SUCCESS|
                       XMOCA_EVENT_L2ME_FAILED);
        ret = xmoca_subscribe_events (event_queue_fd, events_mask);
        if (ret != 0)
    {
        printf ("xmoca_subscribe_events() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
}

/*******************************************************************************
*  Function Name : EnableMocaInterface
*  Description	 : This function enables the interface in network
******************************************************************************/

int EnableMocaInterface()
{
    ret = xmoca_get_status (ifName, &get_status);
    if(get_status.interfaceState!=2)
    {
        printf("Moca Interface is already enabled\n");
    }
    else
    {
        printf ("\n ----------- XMOCA_ENABLE -------------- \n");
        ret = xmoca_enable (ifName);
        if (ret != 0)
        {
            printf ("xmoca_enable() returned an error, errno = %08x \n", errno);
            printf ("Exiting the test app!! \n");
            return (-1);
        }
    }
}

/*******************************************************************************
*  Function Name : DisableMocaInterface
*  Description	 : This function disables the interface in moca network
******************************************************************************/

int DisableMocaInterface()
{
    ret = xmoca_get_status (ifName, &get_status);
    if(get_status.interfaceState==2)
    {
        printf("Moca Interface is already disabled\n");
    }
    else
    {
        printf ("\n ----------- XMOCA_DISABLE -------------- \n");
        ret = xmoca_disable (ifName);
        if (ret != 0)
        {
            printf ("xmoca_disable() returned an error, errno = %08x \n", errno);
            printf ("Exiting the test app!! \n");
            return (-1);
        }
    }
}

/*******************************************************************************
*  Function Name : MocaGetInterfaceInfo
*  Description	 : This function gives information about interface
******************************************************************************/

int MocaGetInterfaceInfo()
{
        printf ("\n ----------- XMOCA_GET_INTERFACE_INFO -------------- \n");
        ret = xmoca_get_interface_info (ifName, &interface_info);
        if (ret != 0)
    {
        printf ("xmoca_get_interface_info() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
    else
    {
       printf("MoCA interface information :"
                 "\n\t nodeId                        = 0x%x"
                 "\n\t txPower                       = %d"
                 "\n\t privacyEnabled                = %d"
                 "\n\t Tx Broadcast Profile      =        \n"
                 "     = %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
                 "     = %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
                 "     = %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
                 "     = %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n \n"
                 "\n\t SW Revision =                 %s   \n",
                 interface_info.nodeId, interface_info.txPower,
                 interface_info.privacyEnabled,
                 interface_info.bcProfile.scMod[0], interface_info.bcProfile.scMod[1],
                 interface_info.bcProfile.scMod[2], interface_info.bcProfile.scMod[3],
                 interface_info.bcProfile.scMod[4], interface_info.bcProfile.scMod[5],
                 interface_info.bcProfile.scMod[6], interface_info.bcProfile.scMod[7],
                 interface_info.bcProfile.scMod[8], interface_info.bcProfile.scMod[9],
                 interface_info.bcProfile.scMod[10], interface_info.bcProfile.scMod[11],
                 interface_info.bcProfile.scMod[12], interface_info.bcProfile.scMod[13],
                 interface_info.bcProfile.scMod[14], interface_info.bcProfile.scMod[15],
                 interface_info.bcProfile.scMod[16], interface_info.bcProfile.scMod[17],
                 interface_info.bcProfile.scMod[18], interface_info.bcProfile.scMod[19],
                 interface_info.bcProfile.scMod[20], interface_info.bcProfile.scMod[21],
                 interface_info.bcProfile.scMod[22], interface_info.bcProfile.scMod[23],
                 interface_info.bcProfile.scMod[24], interface_info.bcProfile.scMod[25],
                 interface_info.bcProfile.scMod[26], interface_info.bcProfile.scMod[27],
                 interface_info.bcProfile.scMod[28], interface_info.bcProfile.scMod[29],
                 interface_info.bcProfile.scMod[30], interface_info.bcProfile.scMod[31], interface_info.swRevision);
    }
}

/*******************************************************************************
*  Function Name : MocaGetNetworkInfo
*  Description	 : This function gives information about network
******************************************************************************/

int MocaGetNetworkInfo()
{
    printf ("\n ----------- XMOCA_GET_NETWORK_INFO -------------- \n");
    ret = xmoca_get_network_info (ifName, &network_info);
    if (ret != 0)
    {
        printf ("xmoca_get_network_info() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
    else
    {
      printf ("MoCA network information :"
                 "\n\t NC Node Id                    = 0x%x"
                 "\n\t numConnectedNodes             = %d"
                 "\n\t specVersion                   = 0x%x \n",
                 network_info.ncNodeId, network_info.numConnectedNodes, network_info.specVersion);
    }
}

/*******************************************************************************
*  Function Name : MocaGetinterfacestatus
*  Description	 : This function gives status of interface
******************************************************************************/

int MocaGetinterfacestatus()
{
        printf ("\n ----------- XMOCA_GET_STATUS -------------- \n");
        ret = xmoca_get_status (ifName, &get_status);
        if (ret != 0)
    {
            printf ("xmoca_get_status() returned an error, errno = %08x \n", errno);
            printf ("Exiting the test app!! \n");
            return (-1);
    }
    else
    {
            printf ("MoCA interface status :"
                 "\n\t interfaceState                = %d"
                 "\n\t isNC                          = %d"
                 "\n\t failedAdmissions              = %d"
                 "\n\t currentFrequency              = %d Mhz\n",
                 get_status.interfaceState, get_status.isNC, get_status.failedAdmissions,get_status.currentFrequency);
    }

}


/*******************************************************************************
*  Function Name : MocaL2mecaps
*  Description	 : This function to get capabilities of L2me
******************************************************************************/

int MocaL2mecaps()
{
     printf ("\n ----------- XMOCA_L2ME_GET_CAPS -------------- \n");
    uint32_t        timeout, l2me_ops;
    ret = xmoca_l2me_get_caps (ifName, &timeout, &l2me_ops);
    if (ret != 0)
    {
        printf ("xmoca_l2me_get_caps() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
    else
    {
        printf ("MoCA L2ME Get Caps :"
             "\n\t timeout                       = %d"
             "\n\t l2me operations               = %08x \n", timeout, l2me_ops);
    }
}


/*******************************************************************************
*  Function Name : MocaResetRequest
*  Description	 : This function send request to reset the network
******************************************************************************/

int MocaResetRequest()
{
    l2me_query.operation = XMOCA_L2ME_RESET_REQUEST;
    ret = xmoca_l2me_start (ifName, &l2me_query);
    if (ret != 0)
    {
        printf ("xmoca_l2me_start() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
    else
    {
        printf ("xmoca_l2me_start() start returned successfully \n");   
    }
}


/*******************************************************************************
*  Function Name : MocaEvent2String
*  Description	 : This function gives information about events in network
******************************************************************************/

static char *MocaEvent2String(uint32_t event)
{
    static char temp_str[64];  /* Keep 10+1 char for Hexa value. */
    char *xmoca_event_str = NULL;

    switch (event)
    {
        case XMOCA_EVENT_NODE_JOINED:
            xmoca_event_str = "XMOCA_EVENT_NODE_JOINED";
            break;
        case XMOCA_EVENT_NODE_DROPPED:
            xmoca_event_str = "XMOCA_EVENT_NODE_DROPPED";
            break;
        case XMOCA_EVENT_NETWORK_RESET:
            xmoca_event_str = "XMOCA_EVENT_NETWORK_RESET";
            break;
        case XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED:
            xmoca_event_str = "XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED";
            break;
        case XMOCA_EVENT_NETWORK_NC_HANDOFF:
            xmoca_event_str = "XMOCA_EVENT_NETWORK_NC_HANDOFF";
            break;
        case XMOCA_EVENT_RESET_FAILED:
            xmoca_event_str = "XMOCA_EVENT_RESET_FAILED";
            break;
        case XMOCA_EVENT_L2ME_SUCCESS:
            xmoca_event_str = "XMOCA_EVENT_L2ME_SUCCESS";
            break;
        case XMOCA_EVENT_L2ME_FAILED:
            xmoca_event_str = "XMOCA_EVENT_L2ME_FAILED";
            break;
        default:
            snprintf(temp_str, sizeof(temp_str), "<Unknown event %#x>", event);
            xmoca_event_str = temp_str;
            break;
    }
    return xmoca_event_str;
}

int MocaDiagnostics()
{
    ret = xmoca_get_node_info (ifName, &node_stats);

    printf ("\n\t MAC address                   = %x:%x:%x:%x:%x:%x"
            "\n\t stats.txPkts                  = %d"
            "\n\t stats.rxPkts                  = %d ",
            node_stats.nodeGuid[0], node_stats.nodeGuid[1],
            node_stats.nodeGuid[2], node_stats.nodeGuid[3],
            node_stats.nodeGuid[4], node_stats.nodeGuid[5],
            node_stats.txPktCount, node_stats.rxPktCount);
	
    ret = xmoca_get_network_info (ifName, &network_info);
    printf ("\n\t NC Node Id                    = 0x%x"
            "\n\t numConnectedNodes             = %d",
            network_info.ncNodeId, network_info.numConnectedNodes);

    ret = xmoca_get_status (ifName, &get_status);
    printf ("\n\t interfaceState                = %d"
            "\n\t isNC                          = %d",
            get_status.interfaceState, get_status.isNC);
    printf("\n\t currentFrequency               =%d Mhz ",get_status.currentFrequency);
    ret = xmoca_get_interface_info (ifName, &interface_info);

    printf ("\n\t privacyEnabled                = %d",interface_info.privacyEnabled);
    printf ("\n\t supportedMoCAVersion          = 0x%x",capsV1.supportedMoCAVersion);
}


