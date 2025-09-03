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


/**** Includes */
#ifdef MOCA_COMPILE


/* System */
#include <string.h>
#include <assert.h>
#include <fcntl.h>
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

/* CDI */
#include "xmoca.h"



#define XMOCA_THREAD_PRIORITY 70        // 97
#define XMOCA_QUEUE_DEPTH     10

/**** Statics, typedefs */

/**** App helper functions */
static unsigned char     privacy_en = 1;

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
void GetNodeInfo();


int 			ret = 0;
unsigned int	i = 0;
int 			event_queue_fd;
uint32_t		events_mask;


int ParseMacAddress (char *macAddrString, XMoCAGuid * pMacAddr)
{
    char           *mac;
    char           *mac1;
    uint32_t        i;

    mac = macAddrString;

    for (i = 0; i < sizeof (XMoCAGuid); i++)
    {
        (*pMacAddr)[i] = (uint8_t) (strtol (mac, &mac1, 16));
        if ((i < (sizeof (XMoCAGuid) - 1)) && (*mac1 != ':') && (*mac1 != '.'))
            return (-1);
        if (mac == mac1)
            return (-1);

        mac1++;
        mac = mac1;
    }

    return (0);
}


void ParseFeaturesSupported(uint32_t basicFeatures)
{

    printf("\n************************************* Features Supported***************** \n"); 

     if(basicFeatures & XMOCA_FEATURE_NC_SUPPORTED)
        printf("\n XMOCA_FEATURE_NC_SUPPORTED \n"); 
     if(basicFeatures & XMOCA_FEATURE_BEACON_POWER_CONTROL)
        printf("\n XMOCA_FEATURE_BEACON_POWER_CONTROL \n"); 
     if(basicFeatures & XMOCA_FEATURE_QAM_256_CONSTELLATION)
        printf("\n XMOCA_FEATURE_QAM_256_CONSTELLATION \n"); 
     if(basicFeatures & XMOCA_FEATURE_QAM_1024_CONSTELLATION)
        printf("\n XMOCA_FEATURE_QAM_1024_CONSTELLATION \n"); 
     if(basicFeatures & XMOCA_FEATURE_MANAGED_DEV)
        printf("\n XMOCA_FEATURE_MANAGED_DEV \n"); 
     if(basicFeatures & XMOCA_FEATURE_OSP_DEV)
        printf("\n XMOCA_FEATURE_OSP_DEV \n"); 
     if(basicFeatures & XMOCA_FEATURE_NON_OSP_DEV)
        printf("\n XMOCA_FEATURE_NON_OSP_DEV \n"); 
     if(basicFeatures & XMOCA_FEATURE_OSP_TURBO_DEV)
        printf("\n XMOCA_FEATURE_OSP_TURBO_DEV \n"); 
     if(basicFeatures & XMOCA_FEATURE_INTERMEDIATE_DEV)
        printf("\n XMOCA_FEATURE_INTERMEDIATE_DEV \n"); 
     if(basicFeatures & XMOCA_FEATURE_AUTO_RECONNECT)
        printf("\n XMOCA_FEATURE_AUTO_RECONNECT \n"); 
     if(basicFeatures & XMOCA_FEATURE_HANDOFF_ON_DISABLE)
        printf("\n XMOCA_FEATURE_HANDOFF_ON_DISABLE \n"); 
     if(basicFeatures & XMOCA_FEATURE_L2ME_SUPPORTED)
        printf("\n XMOCA_FEATURE_L2ME_SUPPORTED \n"); 
     if(basicFeatures & XMOCA_FEATURE_BAD_CRC_TOTAL)
        printf("\n XMOCA_FEATURE_BAD_CRC_TOTAL \n"); 
}

int main (int argc, char *argv[])
{
    mocaInitialise();
    mocaGetCapsAndVersion();
    ParseFeaturesSupported(capsV1.basicFeatures);
    mocaConfigure();
    mocaOpenEventQueue();
    mocaSubscribeForEvents();
    enableMocaInterface();
   


    /* 8. Poll for the event(s) */
    printf ("\n ----------- Poll for the event -------------- \n");
    struct pollfd   poller;
    XMoCAEvent      moca_event;
    int             event;

    poller.fd = event_queue_fd;
    poller.events = POLLIN;
    poller.revents = 0;

    while(1)
    {
        memset(&moca_event,0,sizeof(XMoCAEvent));
        event = poll (&poller, 1, 60000);   // wait for 60secs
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

           if (moca_event.event == XMOCA_EVENT_NETWORK_NC_HANDOFF ||
            moca_event.event == XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED )
           {
        
			   mocaGetinterfacestatus();
               mocaGetNetworkInfo();
           }

           if (moca_event.event == XMOCA_EVENT_NODE_JOINED)
           {
              printf ("\n\t MoCA node (i/f: %s) has joined a MoCA network. \n", moca_event.ifName);
           }
           if (moca_event.event == XMOCA_EVENT_NODE_DROPPED)
           {
            printf ("\n\t MoCA node (i/f: %s) has Dropped a MoCA network. \n", moca_event.ifName);
           }

          if (moca_event.event == XMOCA_EVENT_NODE_JOINED )
           {
               mocaGetinterfacestatus();

              /* Sleep for 2 seconds */
               sleep (2);

	           mocaGetInterfaceInfo();
               mocaGetNetworkInfo();
               GetNodeInfo();
		   }
    
       }
    }

     /* Sleep for 2 seconds */
      sleep (2);
      /* 26. Close the MoCA event queue */
      printf ("\n ----------- XMOCA_CLOSE_EVENT_QUEUE -------------- \n");
      xmoca_close_event_queue (event_queue_fd);

      /* 27. Disable the MoCA interface */
      printf ("\n ----------- XMOCA_DISABLE -------------- \n");
      ret = xmoca_disable (ifName);
      if (ret != 0)
    {
        printf ("xmoca_disable() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }

    /* 28. Terminate the MoCA library */
    printf ("\n ----------- XMOCA_TERMINATE -------------- \n");
    xmoca_terminate ();


    TRACE_END ();
    return 0;
}


void GetNodeInfo()
{
    int ret;
    /* 13. MoCA get node information */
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
int mocaInitialise()
{
	 /* 1. Initialize the MoCA helper library */
	   printf ("\n ----------- XMOCA_INITIALISE ------------ \n");
	   ret = xmoca_initialise ();
	   if (ret != 0)
    {
		 printf ("xmoca_initialise() returned an error, errno = %08x \n", errno);
	     printf ("Exiting the test app!! \n");
	     return (-1);
    }
}

int mocaGetCapsAndVersion()
{
	 /* 2. Get the MoCA interface capabilities version */
	 uint32_t 	   version;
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


     /* 3. Get the MoCA interface capabilities */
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


int mocaConfigure()
{
	 /* 4. MoCA interface configure */
    config.deviceType = XMOCA_DEVICE_OSP;
    config.operatingBand = XMOCA_FREQUENCY_BAND_E;
    config.channelFrequency = XMOCA_CHANNEL_FREQUENCY_600MHZ;
    config.isSingleChannel = 0;
    config.isPreferredNC = 0;
    config.enableBridging = 0;

    if (privacy_en)
    {
        config.passwordLength = 17;
        strncpy ((char *) config.password, "9999999999777777777", 17);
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

int mocaOpenEventQueue()
{
	 /* 5. MoCA open event queue */
    printf ("\n ----------- XMOCA_OPEN_EVENT_QUEUE -------------- \n");
    event_queue_fd = xmoca_open_event_queue (5);        // queue length of 5
    if (event_queue_fd < 0)
    {
        printf ("xmoca_configure() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }
}
int mocaSubscribeForEvents()
{
	/* 6. MoCA subscribe events */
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
					   XMOCA_EVENT_SEARCH_FAILED|
					   XMOCA_EVENT_POWER_STATE_UP|
					   XMOCA_EVENT_POWER_STATE_DOWN|
					   XMOCA_EVENT_POWER_STATE_WAKEUP|
					   XMOCA_EVENT_POWER_STATE_FAIL|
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

int enableMocaInterface()
{
/* 7. Enable the MoCA interface */
    printf ("\n ----------- XMOCA_ENABLE -------------- \n");
    ret = xmoca_enable (ifName);
    if (ret != 0)
    {
        printf ("xmoca_enable() returned an error, errno = %08x \n", errno);
        printf ("Exiting the test app!! \n");
        return (-1);
    }

}

int mocaGetInterfaceInfo()
{
	/* 11. MoCA get interface information */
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
	   printf ("MoCA interface information :"
	 		     "\n\t nodeId						 = 0x%x"
				 "\n\t txPower						 = %d"
				 "\n\t privacyEnabled				 = %d"
				 "\n\t Tx Broadcast Profile 	 =		  \n"
				 "	   = %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
				 "	   = %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
				 "	   = %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
				 "	   = %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n \n"
				 "\n\t SW Revision =				 %s   \n",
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

int mocaGetNetworkInfo()
{
	/* 12. MoCA get network information */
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
				 "\n\t NC Node Id					 = 0x%x"
				 "\n\t numConnectedNodes			 = %d"
				 "\n\t specVersion					 = 0x%x \n",
				 network_info.ncNodeId, network_info.numConnectedNodes, network_info.specVersion);
	}
}

int mocaGetinterfacestatus()
{
	/* 10. MoCA get interface status */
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
    			 "\n\t interfaceState				 = %d"
				 "\n\t isNC 						 = %d"
				 "\n\t failedAdmissions 			 = %d"
				 "\n\t currentFrequency 			 = 0x%x \n",
				 get_status.interfaceState, get_status.isNC, get_status.failedAdmissions, get_status.currentFrequency);
	}

}
#endif
