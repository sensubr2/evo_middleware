/*****************************************************************************
*  Copyright (c) 2006  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
* Project Name                       :  METRO
* Task/Module Name                :  
* File Name                          : hdifront_ip.c 
* Author                             :  
* Originated                         :  
*
* Description         :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00621490 -USB ethernet Network device support modifications
CQ=>ULive00621500 -IP FrontEnd modifications
CQ=>ULive00664091 - GET CR#52: Cable STBs working behind 3rd party IP Routers - Merge all ER40 changes into the ER41 code base - v1.26 
CQ=>ULive00762125 - NDS-[VOD] A/V does not resume in PIG on removing and reconnecting Ethernet cable during trick mode operation on VOD asset. - v1.48
CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.66
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89
CQ=>ULive00859707- SHIM configuration for number of tuner and IP front ends v1.90
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive01265629 - Compilation breaks seen on STBS platform v2.70 
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01468675 - CLONE of 1468054: SHIM changes to support IP FE & TS playback (using Memory FE) co-existence - vCI_262
Warning removal CQ used => ULive01497154 CI_308
CQ=>ULive02079227 - Modify IP_FE task ethernet sleep time as user configurable CI_464
CQ=>ULive02380415-[Genie] Genie Changes for simulating device-unconnected status on stb boot-up
CQ=>ULive02384788 CLONE of 2384205: Astro | Enabling SI multicast feature in PACE 7356 - SHIM Changes
CQ=>ULive02385432 No AV on any service instead NCNA is displayed in both Hybrid and IP mode (no recovery)
*/


#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stropts.h>
#include <semaphore.h>
#include <errno.h>

#include "common.h"
#include "type.h"
#include "hditype.h"
#include "ucos.h"

#include "swconfig.h"
#include "hdifront.h"
#include "hdidebug.h"
#include "drvinit.h"
#include "hdievent.h"
#include "hx_vcr.h"
#include "hdiipstr.h"
#include "ms.h"
#include "ipfrontend.h"
#include "shim_ip.h"
#include "shim_ip_fe.h"
#include "shim_mswrapper.h"
#include "osw_iface.h"
#include "osw_ether.h"

#include <arpa/inet.h>   /* inet_pton() */

#if defined(ETH_STATUS_NOTIFICATION) || defined (IP_FRONTEND_SUPPORTED)
#include "nwtype.h"
#include "nwapi.h"
#endif /* ETH_STATUS_NOTIFICATION */

#include "shim_debug.h"
#include "cdi_proxy.h"

#ifndef SHIM_CONFIG_NO_ETH_TASK_SLEEP_TIME
#define SHIM_CONFIG_NO_ETH_TASK_SLEEP_TIME  5  /* Default */
#endif /* !SHIM_CONFIG_NO_ETH_TASK_SLEEP_TIME */

#if defined(IP_FRONTEND_SUPPORTED) || defined(ETH_STATUS_NOTIFICATION)
void   IPFrontEndTask(void *pData);
#endif

#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES 
extern MemoryFrontEndDevice MemoryFEDevice[];
#endif

#ifdef IP_FRONTEND_SUPPORTED
HDI_STATUS getIPFEConfiguredMode(int dev_no, unsigned long *mode);
HDI_STATUS SHIM_ActivateIPFrontEnd (XCONNECTION xconnection,
                                                                  DEVICE_NO device_no,
                                                                  SHIM_IP_CONFIG ip_config) ;

/*Data structure that mains info about IPFE*/
static IPFrontEndDevice	IPFEDevice[SHIM_MAX_IP_FRONT_ENDS];
int ipFENetSrcCount = 0;


#ifndef IP_FRONT_END_FEATURE_DYNAMIC_GROUPS
#define IP_FRONT_END_FEATURE_DYNAMIC_GROUPS  (0x00000004U)
#endif

/*internal static funtions*/
static HDI_STATUS IPFE_PopulateSrcDest(unsigned long ip_fe_protocol,const char *src_ip_addr, unsigned short src_port_no, const char *dest_ip_addr, unsigned short dest_port,int filter_type,IPFrontEndSocket *ipfe_socket);
static HDI_STATUS populateSocket(const char *ip_addr,unsigned short port_no,int  protocol,struct sockaddr_storage *ipfe_sock);
void postIPLockEventToCore(XCONNECTION xconnection);
void postIPUnlockEventToCore(XCONNECTION xconnection);
void PostIPFrontEndStatusToCore(IPFE_LOCK_STATUS NewStatus,int frontend_index);
static void IpFrontEndLockStatusNotificationHandling(unsigned int devNum, unsigned int nwCarrierState, bool force_flag);

/******************************************************************************
 * Function     : populateSocket
 * Description  : This function checks to see whether the family of the ip address passed, meets with
 *                   the family ip front end is configured for and also populates sockaddr_storage of IPFrontEndSocket
 * Inputs       : ip_addr   -> pointer to the IP address data structure
 *                port_no   -> port number 
 *                protocol  -> Type of IP Protocol (V4 or V6)
 *                ipfe_sock -> pointer to IP frontend socket storage structure
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/

static HDI_STATUS populateSocket(const char *ip_addr,unsigned short port_no,int  protocol,struct sockaddr_storage *ipfe_sock)
{
	struct sockaddr_in ip4;
	struct sockaddr_in6 ip6;
	HDI_STATUS  retval = OK;
	/* If protocol is IPV4 then copy it in IPV4 format. */
	do
	{
      if( protocol == AF_INET )
		{
			/* Convert the address from network to presenattion. */
			if(inet_pton(AF_INET, ip_addr, &(ip4.sin_addr) )<= 0 )
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"AF_INET Wrong address format : %s",ip_addr);
				retval = NOT_OK;
				break;
			}
			ip4.sin_family=AF_INET;
			/*covert the port to n/w byte order*/
			ip4.sin_port=htons(port_no);
			/*copy the ip4 to sockaddr_storage*/
			memcpy(ipfe_sock, &ip4, sizeof(struct sockaddr_in));
		}
      else if( protocol == AF_INET6 )
		{
			/* Convert the address from network to presenattion. */
			if(inet_pton(AF_INET6, ip_addr, &(ip6.sin6_addr) )<= 0 )
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"AF_INET6 Wrong address format : %s",ip_addr);
				retval = NOT_OK;
				break;
			}
			/*copy the address family*/
			ip6.sin6_family=AF_INET6;

			/*covert the port to n/w byte order*/
			ip6.sin6_port=htons(port_no);

			/*copy the ip6 to sockaddr_storage*/
			memcpy(ipfe_sock, &ip6, sizeof(struct sockaddr_in6));
		}
		else /* This should not happen there should eb an valid Protocol set. */
		{

         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Unknown protocol type");
			retval = NOT_OK;
		}
	}while(FALSE);
	return retval;
}

/******************************************************************************
 * Function     : IPFE_PopulateSrcDest 
 * Description  : This function populates  Source and Destination of IPFrontEndSocket with the given parameters 
 *                  that will be passed to Driver
 * Inputs       : ip_fe_protocol -> IP Frontend Protocol Type 
 *                src_ip_addr    -> Source IP address
 *                src_port_no    -> Source Port 
 *                dest_ip_addr   -> Destination IP address
 *                dest_port      -> Destination Port
 *                filter_type    -> Type of Filter (Mask)
 *                ipfe_socket    -> pointer to IP frontend socket structure
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/
static HDI_STATUS IPFE_PopulateSrcDest(unsigned long ip_fe_protocol,const char *src_ip_addr, unsigned short src_port_no, const char *dest_ip_addr, unsigned short dest_port,int filter_type,IPFrontEndSocket *ipfe_socket)
{
   HDI_STATUS  retval = OK;
   int protocol=0;
   /* Depending on the type of filter mask perform setting of filter mask. */
   do
   {
      if(ip_fe_protocol == IP_FRONT_END_PROTOCOL_IPV4)
      {    
         protocol=AF_INET;
      }
      else if(ip_fe_protocol == IP_FRONT_END_PROTOCOL_IPV4)
      {
         protocol=AF_INET6;
      }

      if(protocol == 0)
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid parameter ip_fe_protocol %d",ip_fe_protocol);
         retval=PARAMETER_ERROR;
         break;
      }

      /* If the Filter mask is of type of  SRC/SRC_DST then copy the source address and Port*/
      if( ( filter_type & IP_FRONT_END_FILTERMASK_SRC ) ||
            ( filter_type & IP_FRONT_END_FILTERMASK_SRC_DST ) )
      {
         /*process source_ipaddress and  source_port here*/
         if( ( src_ip_addr != NULL ) && (src_port_no > 0 ) )
         {
            /*this function checks validity of address family of ip addr and also populates source of ipfe_socket */
            if(populateSocket(src_ip_addr,src_port_no,protocol,&(ipfe_socket->source)) != OK)
            {
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE ipfe_populateSrcOrDest for source IPFEdevice");
               retval = NOT_OK;
               break;
            }
         }
         else
         {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE Invalid source_ipaddress,source_port for IPFE device");
            retval = PARAMETER_ERROR;
            break;
         }     
      }
      /* If the Filter mask is of type of  DST/SRC_DST then copy the destination address and port. */
      if( ( filter_type & IP_FRONT_END_FILTERMASK_DST  ) || 
            ( filter_type & IP_FRONT_END_FILTERMASK_SRC_DST ) )
      {
         /*process dest_ipaddress and  dest_port here*/
         if(dest_ip_addr != NULL && dest_port > 0)
         {
            /*this function checks validity of address family of ip addr and also populates source of ipfe_socket */
            if(populateSocket(dest_ip_addr, dest_port,protocol,&(ipfe_socket->destination)) != OK)
            {

               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE ipfe_populateSrcOrDest for destinaton IPFEdevice");
               retval = NOT_OK;
               break;
            }           
         }
         else
         {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE Invalid dest_ipaddress,dest_port for IPFEdevice");
            retval = PARAMETER_ERROR;
            break;
         }
      }  
   }while(FALSE);
   return retval;
}
/******************************************************************************
 * Function     : IPFEInit 
 * Description  : This API perfroms the intialization of the data structure
 * Inputs       : None 
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/
HDI_STATUS IPFEInit(void)
{
#ifndef IP_FRONTEND_SUPPORTED
       return FEATURE_NOT_SUPPORTED;
#else	
    int dev_no;
    HDI_STATUS retval = OK;
    int xconnection_index=0;
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Initialization");
    
    for(dev_no = 0; dev_no<SHIM_MAX_IP_FRONT_ENDS ;dev_no++)
    {
        IPFEDevice[dev_no].state=IPFE_STATE_CLOSED;
        IPFEDevice[dev_no].fd=-1;
        IPFEDevice[dev_no].sem_IPFeStatus = OSSemCreate(1);
        IPFEDevice[dev_no].ipFENetSrcList = NULL;
        
        for( xconnection_index =0;xconnection_index < MAX_IP_TUNER_XCONNECTIONS ; xconnection_index++)
        {
            IPFEDevice[dev_no].xconnection[xconnection_index] = XCONNECTION_INVALID;
        }
        
        IPFEDevice[dev_no].num_shares = 0;
    }

    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Return Value = %d ",retval);
    return retval;
#endif	
}


/* This is required for opening the IP-Front end device; if it is already open it should return success.*/
HDI_STATUS IPFEOpen(int dev_no)
{
#ifndef IP_FRONTEND_SUPPORTED  
	return FEATURE_NOT_SUPPORTED;
#else
	int caps_version = 0;
	char ipfe_path[NDS_MAX_DEV_LENGTH];
	int    ipfe_fd; 	
	HDI_STATUS retval=NOT_OK;
       IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," devno %d ",dev_no);

	do
	{
		/* Check the device state, if it is clsoed then open the device otherwise return success. */
		if(IPFEDevice[dev_no].state != IPFE_STATE_CLOSED )
		{
                   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"IPFE device %d has been opened already\n",dev_no);
			retval = OK;
			break;
		}
		memset(ipfe_path,'\0',NDS_MAX_DEV_LENGTH);
		sprintf(ipfe_path,"%s%u",IPFE_DEVICE_NAME, dev_no);

		/* Open IP Front End device */
		if((ipfe_fd= IP_FRONT_END_OPEN(ipfe_path, O_RDWR)) == -1)
		{
                IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE open() IPFE %d device, errno = %d\n",dev_no,errno);
                break;
		}

             IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," SUCCESS open() IPFE %d device successfully\n",dev_no);
             
		IPFEDevice[dev_no].fd=ipfe_fd;
		IPFEDevice[dev_no].state=IPFE_STATE_OPENED;

		/* Get capabilities version */
		if(IP_FRONT_END_IOCTL(ipfe_fd,IP_FRONT_END_GET_CAPS_EX_VERSIONS,&caps_version) == -1)
		{
                IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FAILURE  IOCTL IP_FRONT_END_GET_CAPS_EX_VERSIONS for IP Frontend %d. errno=%d\n", dev_no, errno);
                /*close the IPFE fd*/
                IPFEClose(dev_no);
                break;
		}
		/*check the capabilities version*/
		if(caps_version != IP_FRONT_END_CAP_V0)
		{
                 IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FAILURE Capabilities Vesrion Not supported for IP Frontend %d\n", dev_no);
			/*close the IPFE fd*/
			IPFEClose(dev_no);
			break;
		}
        
		IPFEDevice[dev_no].caps.version=IP_FRONT_END_CAP_V0;
		IPFEDevice[dev_no].caps.capabilitySize=sizeof(IPFrontEndCapsV0);
		IPFEDevice[dev_no].caps.capability=(IPFrontEndCapsV0 *)malloc(sizeof(IPFrontEndCapsV0));
		
		if(IPFEDevice[dev_no].caps.capability == NULL)
		{
                IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "FAILURE malloc for IP Frontend %d\n", dev_no);
                IPFEClose(dev_no);
                break;
		}
        
		/*get the capabilities of IPFE device*/
		if(IP_FRONT_END_IOCTL(ipfe_fd, IP_FRONT_END_GET_CAPS_EX, &IPFEDevice[dev_no].caps)==-1)
		{
                 IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FAILURE  IOCTL IP_FRONT_END_GET_CAPS_EX for IP Frontend %d. errno=%d\n", dev_no, errno);
			/*close the IPFE fd*/
			IPFEClose(dev_no);
			break;
		}
              IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," ************* IPFE %d capabalities ***************",dev_no);
              IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ipfe_caps->features=%d\nipfe_caps->protocols=%d\n",( (IPFrontEndCapsV0 *)IPFEDevice[dev_no].caps.capability)->features,( (IPFrontEndCapsV0 *)IPFEDevice[dev_no].caps.capability)->protocols);
		retval = OK;						
	}while(FALSE);
       IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Return Value = %d ",retval);
	return retval;
#endif
}

		
/*This should perform configuration of IP-Front end device to the requested mode through IP_FRONT_END_CONFIGURE ioctl.*/           
HDI_STATUS IPFEConfigure (int dev_no, int protocol, int mode)
{
#ifndef IP_FRONTEND_SUPPORTED
	return FEATURE_NOT_SUPPORTED;
#else
	HDI_STATUS retval = OK;
	IPFrontEndCapsV0  *ipfe_caps=NULL;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Device Number =%d protocol = %d mode = %d\n",dev_no,protocol,mode);
	do
	{
		/*do state checking to know the device is in opened*/
		if(IPFEDevice[dev_no].state == IPFE_STATE_OPENED )
		{
			/* Check the protocol information it should be either of IPV4 or IPV6. */
			if(!(protocol & IP_FRONT_END_PROTOCOL_IPV4) && !(protocol & IP_FRONT_END_PROTOCOL_IPV6))
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE improper value of protocol =%d\n",protocol);
				retval = PARAMETER_ERROR;
				break;
			}
			/* Check the mode information it should be either of Direct Mode or Buffered mode. */
			if(!(mode & IP_FRONT_END_MODE_DIRECT) && !(mode& IP_FRONT_END_MODE_BUFFERED))
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "FAILURE improper value of mode =%d\n",mode);
				retval = PARAMETER_ERROR;
				break;
			}
			ipfe_caps=(IPFrontEndCapsV0 *)IPFEDevice[dev_no].caps.capability;
			/*check whether protocol and mode are supported by the IPFE*/
			if(!(ipfe_caps->protocols & protocol) || !(ipfe_caps->features & mode))
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE protocol = %d  ,feature =%d not supported by the ipfe =%d\n",mode);
				retval = PARAMETER_ERROR;
				break;
			}
			/*store the configs in the data structure */
			IPFEDevice[dev_no].config.mode=mode;
			IPFEDevice[dev_no].config.protocol=protocol;
			memset(IPFEDevice[dev_no].config.interfaceName,0,IF_NAMESIZE);
			strcpy(IPFEDevice[dev_no].config.interfaceName,IPFE_INTERFACE_NAME);

         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," configure mode = %d\n protocol = %d,",mode,protocol);
			if (IP_FRONT_END_IOCTL(IPFEDevice[dev_no].fd,IP_FRONT_END_CONFIGURE,&IPFEDevice[dev_no].config) == -1)
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FAILURE  IOCTL IP_FRONT_END_CONFIGURE for IPFE device %d. errno=%d\n", dev_no, errno);
				retval = NOT_OK;
			}
			else
			{
				/* Device Configuration is successfull change the device state information. */
				IPFEDevice[dev_no].state = IPFE_STATE_CONFIGURED;
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS  IOCTL IP_FRONT_END_CONFIGURE for IPFE device %d", dev_no);
			}
		}
		else if ( IPFEDevice[dev_no].state > IPFE_STATE_OPENED )
		{
			if ( IPFEDevice[dev_no].config.mode != mode )
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device is already configured with diffrent mode Requested Mode = %d Configured Mode = %d\n",mode,IPFEDevice[dev_no].config.mode);
				retval = NOT_OK;
			}
			else if ( IPFEDevice[dev_no].config.protocol != protocol )
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Device is already configured with diffrent protocol Requested protocol = %d Configured protocol = %d\n",protocol,IPFEDevice[dev_no].config.protocol);
				retval = NOT_OK;
			}
			else
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Device is already configured for the request MODE and Protocol");
			}
		}
		else
		{
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"improper state %d FAILURE IPFE device %d",IPFEDevice[dev_no].state,dev_no);
			retval = NOT_OK;
		}
	}while(FALSE);
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Return Value = %d ",retval);
	return retval;
#endif			
	}


/*This should add to the device source list by using IP_FRONT_END_ADD_GROUP ioctl.*/
 HDI_STATUS IPFEAddGroup(int  dev_no, const char *src_ip_addr, unsigned short src_port_no, const char *dest_ip_addr, unsigned short dest_port, int filter_type)
{
#ifndef IP_FRONTEND_SUPPORTED
	return FEATURE_NOT_SUPPORTED;
#else
	HDI_STATUS retval = NOT_OK;
	IPFrontEndSocket ipfe_socket;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"dev_no = %d ,SRC IP = %s, SRC Port = %d ,DEST IP = %s, DEST port  =%d  filter_type = %d", \
         dev_no,src_ip_addr,src_port_no,dest_ip_addr,dest_port,filter_type);
	memset(&ipfe_socket,0,sizeof(IPFrontEndSocket));
	
	
	/* If the device is in configured state or in the state where GROUPS are added then further GROUPs 
	can be added. */
	do
	{
		if( IPFEDevice[dev_no].state & ( IPFE_STATE_CONFIGURED | IPFE_STATE_CONFIGURED_TO_START | IPFE_STATE_STARTED ) )
		{
			/* Update the data structure to the format the CDI drivers understand. */
         if(IPFE_PopulateSrcDest(IPFEDevice[dev_no].config.protocol,src_ip_addr,src_port_no,dest_ip_addr,dest_port,filter_type,&ipfe_socket) != OK)
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FAILURE of ipfe_populateSocket for IP Front End =%d \n",dev_no);
				break;
			}
			ipfe_socket.filterMask=filter_type;	/* update the filtermask information. */
			
			if (IP_FRONT_END_IOCTL(IPFEDevice[dev_no].fd, IP_FRONT_END_ADD_GROUP,&ipfe_socket) == -1)
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FAILURE on IOCTL IP_FRONT_END_ADD_GROUP for IP Front End = %d errno=%d\n",dev_no, errno);
			}
			else
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS on IOCTL IP_FRONT_END_ADD_GROUP for IP Front End = %d ",dev_no);
		                if(IPFEDevice[dev_no].state != IPFE_STATE_STARTED)
		                {
						    IPFEDevice[dev_no].state = IPFE_STATE_CONFIGURED_TO_START;
		                }
				retval = OK;
			}
		}
		else
		{
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE  improper state=%d IP Front End = %d\n",IPFEDevice[dev_no].state,dev_no);
		}
	}while(FALSE);
	return retval;
#endif		
	}


/* This should remove from device source list by using IP_FRONT_END_REMOVE_GROUP ioctl*/ 
HDI_STATUS IPFERemoveGroup(int  dev_no, const char *src_ip_addr, unsigned short src_port_no, const char *dest_ip_addr, unsigned short dest_port, int filter_type)
{
#ifndef IP_FRONTEND_SUPPORTED
       return FEATURE_NOT_SUPPORTED;
#else
	HDI_STATUS retval = OK;
	IPFrontEndSocket ipfe_socket;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"dev_no = %d, SRC IP = %s, SRC Port = %d ,DEST IP = %s, DEST port  =%d  filter_type = %d", \
         dev_no,src_ip_addr,src_port_no,dest_ip_addr,dest_port,filter_type);
	/* If the device is in configured state then perform removing of the group information. */
	if( IPFEDevice[dev_no].state & ( IPFE_STATE_CONFIGURED_TO_START | IPFE_STATE_STARTED) )
	{
		/*!!!!!!!!!!!!!!!!!!
			WE NEED TO KEEP TRACK OF REMOVED GROUPS AND CHANGE THE STATE OF THE DEVICE 
			ACCORDINGLY. 
			!!!!!!!!!!!!!!!!!!!!!!!*/
        memset(&ipfe_socket,0,sizeof(IPFrontEndSocket));
      if( IPFE_PopulateSrcDest(IPFEDevice[dev_no].config.protocol,src_ip_addr,src_port_no,dest_ip_addr,dest_port,filter_type,&ipfe_socket) == OK )
		{
			ipfe_socket.filterMask=filter_type;	/* update the filtermask information. */
		       if (IP_FRONT_END_IOCTL(IPFEDevice[dev_no].fd, IP_FRONT_END_REMOVE_GROUP,&ipfe_socket) == -1)
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE on IOCTL IP_FRONT_END_REMOVE_GROUP for IP Front End = %d errno=%d\n",dev_no, errno);
	 		    retval= NOT_OK;
	    	        }
			else
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," SUCCESS on IOCTL IP_FRONT_END_REMOVE_GROUP for IP Front End = %d",dev_no);
			     retval = OK;
			}
		}
		else
		{
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FAILURE of ipfe_populateSocket for IP Front End =%d \n",dev_no);
		}
	}
	else
	{
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE improper state=%d for IP Front End = %d \n",IPFEDevice[dev_no].state,dev_no);
	    retval= NOT_OK;
	}
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Return Value = %d ",retval);
	return retval; 
#endif	
}

/* This should start the IP-Front end device by using IP_FRONT_END_START ioctl.*/
 HDI_STATUS IPFEStart(int dev_no)
{
#ifndef IP_FRONTEND_SUPPORTED
	return FEATURE_NOT_SUPPORTED;
#else
	HDI_STATUS retval = OK;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"dev_no  = %d ",dev_no);
	do
	{
		/* If device is already running then don't perform start of the device. */
		if(IPFEDevice[dev_no].state == IPFE_STATE_STARTED)
		{
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Device is already in running state");
			break;
		}
		/* If there are certain groups added to the device then perform start of the device */
		if(IPFEDevice[dev_no].state == IPFE_STATE_CONFIGURED_TO_START)
		{
			/* It is required to start IP-Front End device only in case of Direct mode.	
			    In case of buffered mode MS will start this device. */
			if( (IPFEDevice[dev_no].config.mode & IP_FRONT_END_MODE_DIRECT) && 
				(IP_FRONT_END_IOCTL(IPFEDevice[dev_no].fd, IP_FRONT_END_START,NULL) == -1) )
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE on IOCTL IP_FRONT_END_START for IP Front End = %d errno=%d",dev_no, errno);
				retval= NOT_OK;
			}
			else  
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," SUCCESS on IOCTL IP_FRONT_END_START for IP Front End = %d",dev_no);
				IPFEDevice[dev_no].state = IPFE_STATE_STARTED;
			}
		}
		else if( (IPFEDevice[dev_no].state == IPFE_STATE_CONFIGURED) && (IPFEDevice[dev_no].interfaceCarrierState == INTERFACE_CARRIER_OFF) )
		{
			IPFEDevice[dev_no].state = IPFE_STATE_CONFIGURED_CARRIER_OFF;
		}
		else
		{
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE improper state=%d IP Front End = %d \n",IPFEDevice[dev_no].state,dev_no);
			retval= NOT_OK;	
		}
	}while(FALSE);
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Return Value = %d ",retval);
	return retval;
#endif
}
 
/*This should stop the IP-Front end device by using IP_FRONT_END_STOP ioctl.*/
HDI_STATUS IPFEStop (int dev_no)
{
#ifndef IP_FRONTEND_SUPPORTED
      return FEATURE_NOT_SUPPORTED;
#else
	HDI_STATUS retval = OK;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"dev_no  = %d ",dev_no);
	/* If the device is in running state then stop the front end device. */
	if(IPFEDevice[dev_no].state == IPFE_STATE_STARTED)
	{
		/* It is required to STOP IP-Front End device only in case of Direct mode.	
		    In case of buffered mode MS will STOP this device. */
		if( (IPFEDevice[dev_no].config.mode & IP_FRONT_END_MODE_DIRECT) &&
			(IP_FRONT_END_IOCTL(IPFEDevice[dev_no].fd, IP_FRONT_END_STOP,NULL) == -1) )
	    {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE on IOCTL IP_FRONT_END_STOP for IP Front End = %d errno=%d",dev_no, errno);
	 	 retval= NOT_OK;	
	    }
	    else
	    {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," SUCCESS on IOCTL IP_FRONT_END_STOP for IP Front End = %d",dev_no);
	 	    IPFEDevice[dev_no].state = IPFE_STATE_CONFIGURED_TO_START;
	     }
	}
	else if(IPFEDevice[dev_no].state == IPFE_STATE_CONFIGURED_TO_START)
	{
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device is in Stopped State =%d IP Front End = %d ",IPFEDevice[dev_no].state,dev_no);
	    retval= OK;
	}
	else
	{
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," FAILURE improper state=%d IP Front End = %d \n",IPFEDevice[dev_no].state,dev_no);
	    retval= NOT_OK;	
	}
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Return Value = %d ",retval);
	return retval;
#endif					
}

/* This will close the IP_front device and move the device state to close. The device should be closed only if it is in stopped state.*/ 
 HDI_STATUS IPFEClose (int dev_no)
{
#ifndef IP_FRONTEND_SUPPORTED
	return FEATURE_NOT_SUPPORTED;
#else
	HDI_STATUS retval = OK;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"dev_no  = %d ",dev_no);
	do
	{
		/* If the IP front end device is openend then we need to close the device. */
		if( IPFEDevice[dev_no].state != IPFE_STATE_CLOSED )
		{       
			/* If device is in running state then we should STOP the device and 
			then perform closing of the device as per CDI spec. */
			if( ( IPFEDevice[dev_no].state == IPFE_STATE_STARTED ) && 
				( IPFEStop(dev_no) == NOT_OK) )
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not able to STOP the device Aborting CLOSE");
				retval = NOT_OK;
				break;
			}
			/* Perform closing of the device. */
			if(IP_FRONT_END_CLOSE(IPFEDevice[dev_no].fd) == -1)
			{
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"close for IPFrontEnd device %d",dev_no);
				retval = NOT_OK;
			}
			else
			{
				IPFEDevice[dev_no].state = IPFE_STATE_CLOSED;
				IPFEDevice[dev_no].fd=-1;
				free(IPFEDevice[dev_no].caps.capability);
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS:  close for IPFrontEnd device %d ",dev_no);
			}
		}
		else
		{
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFrontEnd device %d IS in Closed State",dev_no);
			retval=OK;	
		}
	}
	while(FALSE);
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Return Value = %d ",retval);
	return retval;
#endif		
}

/******************************************************************************
 * Function     : getIPFEConfiguredMode 
 * Description  : This API is used to retrieve the IP FrontEnd Configuration mode
 * Inputs       : dev_no -> Device Identifier 
 *                mode   -> pointer to hold IP FrontEnd Configuration mode
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/

HDI_STATUS getIPFEConfiguredMode(int dev_no, unsigned long *mode)
{
	HDI_STATUS retVal = NOT_OK;
	
/* Parse through the list to find is there any matching xconnection. if it is not in the begining. */
	if(dev_no<SHIM_MAX_IP_FRONT_ENDS)
	{
		*mode = IPFEDevice[dev_no].config.mode; /* Updating mode information. */
		retVal = OK;
	}
	else
	{
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid Device number = %d\n",dev_no);
		
	}
	return retVal;
}

/******************************************************************************
 * Function     : add_entry_to_list
 * Description  : This function will be used to add the SHIM_IP_NET_SRC information entry to the list 
  * Inputs      : xconnection -> Connection Handle
 *                device_no   -> Device Identifier
 *                ipnet       -> pointer to the data structure, contains IP-Address, Port and filter type information source
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/

static HDI_STATUS add_entry_to_list(XCONNECTION xconnection, DEVICE_NO device_no,SHIM_IP_NET_SRC* ipnet)
{
   HDI_STATUS      status = OK;
   IP_NET_SRC_LIST *newIpNetSrcList = NULL;

   do
   {
      /* Make sure it is a valid device number. */
      if(device_no >= SHIM_MAX_IP_FRONT_ENDS)
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wrong device Number = %d\n",device_no);
         status = NOT_OK;
         break;
      }
      /* Parse through the list to find is there any request for the xconnection. */
      if(ipnet != NULL)
      {
         newIpNetSrcList = (IP_NET_SRC_LIST*)malloc(sizeof(IP_NET_SRC_LIST));
         /* If memory is not available then report error */
         if(newIpNetSrcList == NULL)
         {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Memory for new newIpNetSrcList entry");
            status = NOT_OK;
            break;
         }

         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"filterType = %d ip_address = %s port_num = %d",ipnet->filterType,ipnet->dest_ip_address,ipnet->dest_port_num);  

         memcpy(&newIpNetSrcList->ipNetSrc,ipnet,sizeof(SHIM_IP_NET_SRC));

         /* Since it is a new entry place it on the top position of the list. */
         newIpNetSrcList->next = IPFEDevice[device_no].ipFENetSrcList;
         IPFEDevice[device_no].ipFENetSrcList = newIpNetSrcList;

         /* If carrier is not there then we need to post unlock */
         if(IPFEDevice[device_no].interfaceCarrierState == INTERFACE_CARRIER_OFF)
         {
            postIPUnlockEventToCore(xconnection);
         }
         else
         {
            postIPLockEventToCore(xconnection);
         }
      }
   }while(FALSE);
   return status;/* return the status */
}

/******************************************************************************
 * Function     : remove_from_filter
 * Description  : This function will compare the parameters and if there is a matching entry 
 *                      then it will remove that entry from the list. 
 * Inputs       : device_no -> Device Identifier
 *                ipnet1    -> pointer to the data structure, contains IP-Address, Port and filter type information source
 *                ipnet2    -> pointer to the data structure, contains IP-Address, Port and filter type information source
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/

static HDI_STATUS remove_from_filter(DEVICE_NO device_no,const SHIM_IP_NET_SRC* ipnet1,const SHIM_IP_NET_SRC* ipnet2) 
{
   int filter_type = -1; /* This will be used to set the filter type. */
   bool found=FALSE; 
   HDI_STATUS status = OK;
   /* if it is source only address format */

   switch(ipnet1->filterType)
   {
      case SHIM_IP_FILTER_SRC_ONLY:
        if((ipnet1->filterType == ipnet2->filterType) &&   \
               (ipnet2->src_port_num == ipnet1->src_port_num) && \
               (strcmp(ipnet2->src_ip_address,ipnet1->src_ip_address) == 0))
         {
            filter_type=IP_FRONT_END_FILTERMASK_SRC;
            found = TRUE;
         }
         break;

      case SHIM_IP_FILTER_DEST_ONLY:
        if((ipnet1->filterType == ipnet2->filterType) &&  \
               (ipnet2->dest_port_num == ipnet1->dest_port_num) && \
               (strcmp(ipnet2->dest_ip_address,ipnet1->dest_ip_address) == 0))
         {
            filter_type=IP_FRONT_END_FILTERMASK_DST;
            found = TRUE;
         }
         break;

      case SHIM_IP_FILTER_SRC_DEST:
         if( (ipnet1->filterType == ipnet2->filterType)  &&   \
               (ipnet2->src_port_num == ipnet1->src_port_num) && \
               (ipnet2->dest_port_num == ipnet1->dest_port_num) && \
               (strcmp(ipnet2->src_ip_address,ipnet1->src_ip_address) == 0) &&  \
               (strcmp(ipnet2->dest_ip_address,ipnet1->dest_ip_address) == 0) ) 
         {

            filter_type=IP_FRONT_END_FILTERMASK_SRC_DST;
            found = TRUE;
         }
         break;

      default:
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Improper filter type %d",filter_type);
         status = NOT_OK;
         break;
   }

   if(found)
   {
      status=IPFERemoveGroup(device_no, ipnet1->src_ip_address,ipnet1->src_port_num,ipnet1->dest_ip_address,ipnet1->dest_port_num, filter_type);
      if(status != OK)
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," IPFERemoveGroup failed");
      }
   }
   else
   {
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Does not match\n");
      status= NOT_OK;
   }

   return status;
}

/******************************************************************************
 * Function     : remove_entry_from_list
 * Description  : This function will use to remove the SHIM_IP_NET_SRC information entry from the list 
  * Inputs      : xconnection -> Connection Handle
 *                device_no   -> Device Identifier
 *                ipnet       -> pointer to the data structure, contains IP-Address, Port and filter type information source
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/

static HDI_STATUS remove_entry_from_list(XCONNECTION xconnection, DEVICE_NO device_no,SHIM_IP_NET_SRC* ipnet)
{
   HDI_STATUS      status = OK;
   IP_NET_SRC_LIST *tempIpNetSrcList = NULL;
   IP_NET_SRC_LIST *freeIpNetSrcList = NULL;

   do
   {
      /* Make sure it is a valid device number. */
      if(device_no >= SHIM_MAX_IP_FRONT_ENDS)
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wrong device Number = %d\n",device_no);
         status = NOT_OK;
         break;
      }     
      /* Check is it first in the List */
      if(IPFEDevice[device_no].ipFENetSrcList == NULL)
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"List is Empty Nothing to remove");       
         break;
      }
      tempIpNetSrcList = IPFEDevice[device_no].ipFENetSrcList;
      /* Check is it the first entry in the list if it is then release it */
      /* Compare the IP-Address and Port information, If it matches then release the entry. */
      /* First we will check the filter type and accordingly we will check the ip address and Port. */

      if( NULL != ipnet )
      {
         if(remove_from_filter(device_no,ipnet,&tempIpNetSrcList->ipNetSrc) == OK)
         {
            IPFEDevice[device_no].ipFENetSrcList = tempIpNetSrcList->next;
            free(tempIpNetSrcList); /* Release the IPNet Src list. */
         }
         else
         {
            /* Point to the next entry in the List, since comparison of the first entry is done already. */
            freeIpNetSrcList = tempIpNetSrcList->next;
            while(freeIpNetSrcList != NULL)
            {
               if(remove_from_filter(device_no,ipnet,&freeIpNetSrcList->ipNetSrc) == OK)
               {
                  tempIpNetSrcList->next = freeIpNetSrcList->next ;
                  free(freeIpNetSrcList);
                  break;
               }
               tempIpNetSrcList = freeIpNetSrcList;
               freeIpNetSrcList =freeIpNetSrcList->next;/* Point to the next entry in the list. */
            }
         }
      }
      else /* This will happen when core calls deactivate to remove all entries for that device on the particualr xconnection. */
      {
         while(tempIpNetSrcList != NULL)
         {
            /* Forcing all the Group updates are there in the list. */
            if(remove_from_filter(device_no,&tempIpNetSrcList->ipNetSrc,&tempIpNetSrcList->ipNetSrc) == OK)
            {
               freeIpNetSrcList = tempIpNetSrcList;
               tempIpNetSrcList = tempIpNetSrcList->next;
               free(freeIpNetSrcList);
            }
            else
            {
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Majour error while removing the Entries",xconnection);        
               status = NOT_OK; 
               break;
            }
         }           
      }
   }while(FALSE);
   return status;
}

/******************************************************************************
 * Function     : getDeviceNumber
 * Description  :  
 * Inputs       : xconnection  -> Connection Handle
 *                device_no    ->  Device Identifier
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/
static HDI_STATUS getDeviceNumber(XCONNECTION xconnection, DEVICE_NO *device_no)
{
    int dev_no=0;
    int xconnection_index=0;

    *device_no = -1;

    /* Parse through the list to find is there any matching xconnection. if it is not in the begining. */
    for(dev_no=0;dev_no<SHIM_MAX_IP_FRONT_ENDS;dev_no++)
    {
        for(xconnection_index=0;xconnection_index<IPFEDevice[dev_no].num_shares;xconnection_index++)
        {
            if(IPFEDevice[dev_no].xconnection[xconnection_index]== xconnection)
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"There is an entry for this Xconnection = %d\n",xconnection);        
                *device_no = dev_no;
                return OK;
            }
        }   
    }
    return NOT_OK;
}
/******************************************************************************
 * Function     : postIPUnlockEventToCore 
 * Description  : Functions posts IPFrontend Unlocked event to CORE 
 * Inputs       : xconnection  -  connection identifier
 * Ouputs       : None
 * Returns      : None
 ******************************************************************************/

void postIPLockEventToCore(XCONNECTION xconnection)
{
   HDISHIM_PL_IP_FRONT_END_LOCKED lock;
   lock.xconnection = xconnection;

   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%d postIPLockEventToCore() :Posting the event HDI_EV_IP_FRONT_END_LOCKED_XT \n ",OSTimeGet());

   OSQPostToCore(HDISHIM_EV_IP_FRONT_END_LOCKED, &lock,
         (USHORT)sizeof(HDISHIM_PL_IP_FRONT_END_NOT_LOCKED));
   return;
}

/******************************************************************************
 * Function     : postIPUnlockEventToCore 
 * Description  : Functions posts IPFrontend Unlocked event to CORE 
 * Inputs       : xconnection  -  connection identifier
 * Ouputs       : None
 * Returns      : None
 ******************************************************************************/

void postIPUnlockEventToCore(XCONNECTION xconnection)
{
   HDISHIM_PL_IP_FRONT_END_NOT_LOCKED unLock;
   unLock.xconnection = xconnection;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting HDISHIM_EV_IP_FRONT_END_NOT_LOCKED notification to Xconnection %d\n",xconnection);
   unLock.lock_failure_reason = SHIM_IP_ETH_DOWN;
   OSQPostToCore(HDISHIM_EV_IP_FRONT_END_NOT_LOCKED, &unLock,
         (USHORT)sizeof(HDISHIM_PL_IP_FRONT_END_NOT_LOCKED));
   return;
}








void PostIPFrontEndStatusToCore(IPFE_LOCK_STATUS NewStatus,int frontend_index)
{
    int tuneshareIndex = 0;
    HDI_PL_IP_FRONT_END_LOCKED_XT  pLocked;
    HDI_PL_IP_FRONT_END_NOT_LOCKED_XT  pNotLocked;

    /* Semaphore is taken in the caller context */    
    if (NewStatus == IP_FRONT_END_LOCKED)
    {
        /* For all the XConn's shared by the device post the locked event */
        for(tuneshareIndex = 0; tuneshareIndex < IPFEDevice[frontend_index].num_shares; tuneshareIndex++)
        {
            pLocked.xconnection = IPFEDevice[frontend_index].xconnection[tuneshareIndex];

            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Posting HDI_EV_IP_FRONT_END_LOCKED_XT to the core. XConn = %d \n",pLocked.xconnection);                						
            OSQPostToCore(HDI_EV_IP_FRONT_END_LOCKED_XT, &pLocked,
            (USHORT)sizeof(HDI_PL_IP_FRONT_END_LOCKED_XT));
        }
	
    }
    else
    {
        /* For all the XConn's shared by the device post the unlocked event */                                             
        for (tuneshareIndex = 0; tuneshareIndex < IPFEDevice[frontend_index].num_shares;tuneshareIndex++)
        {
            pNotLocked.xconnection = IPFEDevice[frontend_index].xconnection[tuneshareIndex];
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Posting HDI_EV_IP_FRONT_END_NOT_LOCKED_XT to the core. XConn = %d \n",pNotLocked.xconnection);                						
            OSQPostToCore(HDI_EV_IP_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
            (USHORT)sizeof(HDI_PL_IP_FRONT_END_NOT_LOCKED_XT));
        }
    }

}















/******************************************************************************
 * Function     : remove_from_ipv4_filter
 * Description  : This function will compare the parameters and if there is a matching entry 
 *                      then it will remove that entry from the list. 
 * Inputs       : device_no -> Device Identifier
 *                ipnet1    -> pointer to the data structure, contains IP-Address, Port and filter type information source
 *                ipnet2    -> pointer to the data structure, contains IP-Address, Port and filter type information source
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/

static HDI_STATUS remove_from_ipv4_filter(DEVICE_NO device_no,const IPV4_ADDRESS_FILTER* ipnet1,const IPV4_ADDRESS_FILTER* ipnet2) 
{
   int filter_type = -1; /* This will be used to set the filter type. */
   bool found=FALSE; 
   HDI_STATUS status = OK;
   /* if it is source only address format */

   switch(ipnet1->mask)
   {
      case IP_FILTER_MASK_SRC:
        if((ipnet2->src_port_num == ipnet1->src_port_num) &&   \
               (ipnet2->src_ip_addr[0] == ipnet1->src_ip_addr[0]) && \
               (ipnet2->src_ip_addr[1] == ipnet1->src_ip_addr[1]) && \
               (ipnet2->src_ip_addr[2] == ipnet1->src_ip_addr[2]) && \
               (ipnet2->src_ip_addr[3] == ipnet1->src_ip_addr[3]))
         {
            filter_type=IP_FRONT_END_FILTERMASK_SRC;
            found = TRUE;
         }

         break;
      

      case IP_FILTER_MASK_DST:
        if((ipnet2->dst_port_num== ipnet1->dst_port_num) &&   \
               (ipnet2->dst_ip_addr[0] == ipnet1->dst_ip_addr[0]) && \
               (ipnet2->dst_ip_addr[1] == ipnet1->dst_ip_addr[1]) && \
               (ipnet2->dst_ip_addr[2] == ipnet1->dst_ip_addr[2]) && \
               (ipnet2->dst_ip_addr[3] == ipnet1->dst_ip_addr[3]))
         {
            filter_type=IP_FRONT_END_FILTERMASK_DST;
            found = TRUE;
         }

         break;

      case IP_FILTER_MASK_SRC_DST:
         if((ipnet2->src_port_num == ipnet1->src_port_num) &&   \
               (ipnet2->src_ip_addr[0] == ipnet1->src_ip_addr[0]) && \
               (ipnet2->src_ip_addr[1] == ipnet1->src_ip_addr[1]) && \
               (ipnet2->src_ip_addr[2] == ipnet1->src_ip_addr[2]) && \
               (ipnet2->src_ip_addr[3] == ipnet1->src_ip_addr[3]) && \
               (ipnet2->dst_port_num  == ipnet1->dst_port_num) &&   \
               (ipnet2->dst_ip_addr[0] == ipnet1->dst_ip_addr[0]) && \
               (ipnet2->dst_ip_addr[1] == ipnet1->dst_ip_addr[1]) && \
               (ipnet2->dst_ip_addr[2] == ipnet1->dst_ip_addr[2]) && \
               (ipnet2->dst_ip_addr[3] == ipnet1->dst_ip_addr[3]))               
         {

            filter_type=IP_FRONT_END_FILTERMASK_SRC_DST;
            found = TRUE;
         }
         
         break;

      default:
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Improper filter type %d",filter_type);
         status = NOT_OK;
         break;
   }

   if(found)
   {
      char                     src_ip_address[IP_ADDR_LEN];
      char                     dest_ip_address[IP_ADDR_LEN];
   
      sprintf(src_ip_address, "%d.%d.%d.%d", ipnet1->src_ip_addr[0],ipnet1->src_ip_addr[1],ipnet1->src_ip_addr[2],ipnet1->src_ip_addr[3]);
      sprintf(dest_ip_address, "%d.%d.%d.%d", ipnet1->dst_ip_addr[0],ipnet1->dst_ip_addr[1],ipnet1->dst_ip_addr[2],ipnet1->dst_ip_addr[3]);
   
      status=IPFERemoveGroup(device_no, src_ip_address ,ipnet1->src_port_num,dest_ip_address,ipnet1->dst_port_num, filter_type);
      if(status != OK)
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," IPFERemoveGroup failed");
      }
   }
   else
   {
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Does not match\n");
      status= NOT_OK;
   }

   return status;
}


/******************************************************************************
 * Function     : remove_entry_from_ip_list
 * Description  : This function will use to remove the SHIM_IP_NET_SRC information entry from the list 
  * Inputs      : xconnection -> Connection Handle
 *                device_no   -> Device Identifier
 *                ipnet       -> pointer to the data structure, contains IP-Address, Port and filter type information source
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/

static HDI_STATUS remove_entry_from_ip_list(DEVICE_NO device_no,void *ipnet, int protocolType)
{
   HDI_STATUS      status = OK;


   do
   {
          /* Make sure it is a valid device number. */
          if(device_no >= SHIM_MAX_IP_FRONT_ENDS)
          {
             IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wrong device Number = %d\n",device_no);
             status = NOT_OK;
             break;
          }     

          if(IP_FRONT_END_PROTOCOL_IPV4 == protocolType) 
          {
                  IPV4_NET_SRC_LIST_EX *tempIpNetSrcList = NULL;
                  IPV4_NET_SRC_LIST_EX *freeIpNetSrcList = NULL;              
  
                   /* Check is it first in the List */
                   if(IPFEDevice[device_no].ipFENetSrcListV4Ex== NULL)
                   {
                      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"List is Empty Nothing to remove");       
                      break;
                   }
                   tempIpNetSrcList = IPFEDevice[device_no].ipFENetSrcListV4Ex;
                   /* Check is it the first entry in the list if it is then release it */
                   /* Compare the IP-Address and Port information, If it matches then release the entry. */
                   /* First we will check the filter type and accordingly we will check the ip address and Port. */
             
                   if( NULL != ipnet )
                   {
                      if(remove_from_ipv4_filter(device_no,ipnet,&tempIpNetSrcList->ipNetSrc) == OK)
                      {
                         IPFEDevice[device_no].ipFENetSrcListV4Ex = tempIpNetSrcList->next;
                         free(tempIpNetSrcList); /* Release the IPNet Src list. */
                      }
                      else
                      {
                         /* Point to the next entry in the List, since comparison of the first entry is done already. */
                         freeIpNetSrcList = tempIpNetSrcList->next;
                         while(freeIpNetSrcList != NULL)
                         {
                            if(remove_from_ipv4_filter(device_no,ipnet,&freeIpNetSrcList->ipNetSrc) == OK)
                            {
                               tempIpNetSrcList->next = freeIpNetSrcList->next ;
                               free(freeIpNetSrcList);
                               break;
                            }
                            tempIpNetSrcList = freeIpNetSrcList;
                            freeIpNetSrcList =freeIpNetSrcList->next;/* Point to the next entry in the list. */
                         }
                      }
                   }
                   else /* This will happen when core calls deactivate to remove all entries for that device on the particualr xconnection. */
                   {
                      while(tempIpNetSrcList != NULL)
                      {
                         /* Forcing all the Group updates are there in the list. */
                         if(remove_from_ipv4_filter(device_no,&tempIpNetSrcList->ipNetSrc,&tempIpNetSrcList->ipNetSrc) == OK)
                         {
                            freeIpNetSrcList = tempIpNetSrcList;
                            tempIpNetSrcList = tempIpNetSrcList->next;
                            free(freeIpNetSrcList);
                         }
                         else
                         {
                            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Major error while removing the Entries");        
                            status = NOT_OK; 
                            break;
                         }
                      }           
                   }
           }      
    }while(FALSE);
    return status;
}


/******************************************************************************
 * Function     : add_entry_to_ipv4_list
 * Description  : This function will be used to add the SHIM_IP_NET_SRC information entry to the list 
  * Inputs      : xconnection -> Connection Handle
 *                device_no   -> Device Identifier
 *                ipnet       -> pointer to the data structure, contains IP-Address, Port and filter type information source
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/

static HDI_STATUS add_entry_to_ip_list(DEVICE_NO device_no,void *ipnet, int protocolType)
{
    HDI_STATUS      status = OK;
    unsigned int network_carrier_state = INTERFACE_CARRIER_OFF;

   do
   {
      /* Make sure it is a valid device number. */
      if(device_no >= SHIM_MAX_IP_FRONT_ENDS)
      {
           IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wrong device Number = %d\n",device_no);
           status = NOT_OK;
           break;
      }
      /* Parse through the list to find is there any request for the xconnection. */
      if(ipnet != NULL)
      {

               if(IP_FRONT_END_PROTOCOL_IPV4 == protocolType) 
               {
                    
                    IPV4_NET_SRC_LIST_EX *newIpNetSrcList = NULL;

                    newIpNetSrcList = (IPV4_NET_SRC_LIST_EX*)malloc(sizeof(IPV4_NET_SRC_LIST_EX));
                    /* If memory is not available then report error */
                    if(newIpNetSrcList == NULL)
                    {
                       IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Memory for new newIpNetSrcList entry");
                       status = NOT_OK;
                       break;
                    }

                    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"filterType = %d ip_address = %s port_num = %d",((IPV4_ADDRESS_FILTER *)ipnet)->mask,((IPV4_ADDRESS_FILTER *)ipnet)->dst_ip_addr,((IPV4_ADDRESS_FILTER *)ipnet)->dst_port_num);  
           
                    memcpy(&newIpNetSrcList->ipNetSrc,(IPV4_ADDRESS_FILTER *)ipnet,sizeof(IPV4_ADDRESS_FILTER));
           
                    /* Since it is a new entry place it on the top position of the list. */
                    newIpNetSrcList->next = IPFEDevice[device_no].ipFENetSrcListV4Ex;
                    IPFEDevice[device_no].ipFENetSrcListV4Ex = newIpNetSrcList;

                    if(NWGetPhysicalMediaStatus(IPFEDevice[device_no].config.interfaceName, &network_carrier_state)!= -1)/* TBD till Network wrapper is added */
                    {
                        IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"interfaceCarrierState = %d; IpFrontEndLockStatusNotificationHandling is invoked to notify lock status",
                            IPFEDevice[device_no].interfaceCarrierState);  

                        /* If the IP lock status is not notified by IpFrontEndLockStatusNotificationHandling,
                         * notification is sent here; hence force_flag is made as true
                         */
                        IpFrontEndLockStatusNotificationHandling(device_no,network_carrier_state,true);
                    }
                    else
                    {
                        IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"add_entry_to_ip_list- Not Able to get the Carrier State"); 
                    }
                } 
      }
   }while(FALSE);
   return status;/* return the status */
}

#endif




/*******************************************************************************
 *
 *  Function Name : HDIRequestIPFrontEndStatusXt
 *  Description      : This function allows the Core to request the current lock status of an IP front end module. 
 *
 *
 *  Parameters     : 
 *                          device_no  -  input param -> connection identifier
 *                          lock_status_p - output param
 *                          locked_info_p - output param
 *  
 *  Returns           : OK 
 *                          NOT_OK 
 *                          PARAMETER_ERROR
 *                          NO_XCONNECTION
 *                          HARDWARE_RESTRICTION
 *                          FEATURE_NOT_SUPPORTED
 ******************************************************************************/
HDI_STATUS HDIRequestIPFrontEndStatusXt (DEVICE_NO device_no, IPFE_LOCK_STATUS *lock_status_p, IPFE_RUNNING_STATUS *locked_info_p)
{
          HDI_STATUS      status = OK;
          IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," IPFE Number = %d ",device_no);

#ifdef NO_CODE
          if(IPFEDevice[device_no].interfaceCarrierState == INTERFACE_CARRIER_DETECTED)
          {
          
              *lock_status_p = IP_FRONT_END_LOCKED;

          }
          else
          {

              *lock_status_p = IP_FRONT_END_NOT_LOCKED;

          }
 #endif
          /* 
                Presently returning Feature Not Supported as it is not used by CORE.  
                In case where IP FE device is present it is NOT supported by drivers and
                in case where IP FE device not present and MS is involved and  Mediastreamer has to support this.
                Currently not supported my MS as well.

          */
          status = FEATURE_NOT_SUPPORTED;
 
          IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," Return Value =  %d",status);          
          return status;
                    
}
























/*******************************************************************************
 *
 *  Function Name : HDIRequestIPLockXt
 *  Description      : This function allows the Core to update the IP address filters of IP front-end. 
 *				
 *
 *  Parameters     : 
 *                          xconnection  -  connection identifier
 *                          NET_SOURCES netSrc - Contains IP-Address, Port and filter type information
 *  Changes         : It changes the device state to running if it is not running. 
 *  
 *  Returns           : OK 
 *                          NOT_OK 
 *                          PARAMETER_ERROR
 *                          NO_XCONNECTION
 *                          HARDWARE_RESTRICTION
 *                          FEATURE_NOT_SUPPORTED
 ******************************************************************************/
HDI_STATUS HDIRequestIPLockXt (DEVICE_NO ipfe_no, ACTION_TYPE action, IP_ADDRESS_FILTER_LIST* addr_filter_list_p)

{
    HDI_STATUS      status = OK;
    int protocolType=0; /* This is used for setting the protocol type. */
#ifdef  SHIM_CONFIG_NUM_IPFRONTEND_DEVICES
    UBYTE  os_err=OS_NO_ERR;
    int idx=0;
    IPV4_ADDRESS_FILTER* ipNetSrc;
    IPFrontEndCapsV0  *ipfe_caps=NULL;
    unsigned char isFE_DeviceRunning = 0;
    int filter_type = -1; /* This will be used to set the filter type. */
#endif /* SHIM_CONFIG_NUM_IPFRONTEND_DEVICES */    

    
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," IPFE Number = %d, Action = %d",ipfe_no,action);

    do
    {
                         if((action != ADD) && (action != REMOVE) && (action != REMOVE_ALL))
                         {
                             SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid action value (%d) passed. ",action);
                             status = PARAMETER_ERROR;
                             break;
                         }
                             
                         if ((NULL == addr_filter_list_p) && (action != REMOVE_ALL))
                         {
                           IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Null IP_ADDRESS_FILTER_LIST pointer passed ");
                           status = PARAMETER_ERROR;
                           break;
                         }

                        /* Check the protocol type. */
                        if( addr_filter_list_p != NULL )
                        {
                            if(addr_filter_list_p->version == IP_VERSION_4) 
                            {
                                protocolType = IP_FRONT_END_PROTOCOL_IPV4;
                                
                            }
                            else if(addr_filter_list_p->version == IP_VERSION_6) 
                            {
                                protocolType = IP_FRONT_END_PROTOCOL_IPV6;
                            }
                            else
                            {
                                 status = NOT_OK;
                                 break;
                            } 
                        }
         /*check the parameters */
#ifdef  SHIM_CONFIG_NUM_IPFRONTEND_DEVICES 

                      if(ipfe_no > (SHIM_CONFIG_NUM_IPFRONTEND_DEVICES - 1))
                      {
                          SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid ipfe_no value (%d) passed. ",ipfe_no);
                          status = PARAMETER_ERROR;
                          break;
                      }       
                                              
                      switch(action)
                      {
                            case ADD:
                                /* ADD IP GROUP */
                
                                    if(IPFEDevice[ipfe_no].config.mode & IP_FRONT_END_MODE_DIRECT)    
                                    {
                                        OSSemPend(IPFEDevice[ipfe_no].sem_IPFeStatus,0,&os_err);
                                        if(OS_NO_ERR != os_err)
                                        {
                                            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                                            status = NOT_OK;
                                            break;
                                        }
                
                                        /* Pefrom Opening of the device, Here is in case of IP Front-End Device 
                                            to switch between modes and protocol it is required to close and re-open the device. */
                                        if(IPFEOpen(ipfe_no) != OK )
                                        {
                                               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Able to Stop the device");
                                               status = NOT_OK;
                                               break;
                                        }
                                      
                                        /* Go Through the List and all the IP address and port numbers. */
                                        for(idx= 0 ; idx < addr_filter_list_p->list_num; idx++)
                                        {
                                            ipNetSrc = &addr_filter_list_p->ip_address.ipv4_list[idx];  /* Copy from the list. */
                
                                            if(ipNetSrc == NULL) /* If the entry is null then it is a parameter error. */
                                            {
                                                   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter of SHIM_IP_NET_SRC list");
                                                   status = PARAMETER_ERROR;
                                                   break;
                                            }
                
                                            /* If device is in opened state then only configuring of device is allowed otherwise it is not allwoed. */
                                            if(IPFEDevice[ipfe_no].state == IPFE_STATE_OPENED )
                                            {
                                                /* Configure the ip front end device. the protocol requested and mode as direct always. */
                                                if(IPFEConfigure(ipfe_no,protocolType,IP_FRONT_END_MODE_DIRECT) != OK)
                                                {
                                                    status = NOT_OK;
                                                    break;
                                                }
                                            }
                                            else if(IPFEDevice[ipfe_no].config.protocol != protocolType)
                                            /* Check the request Protocol configured is of the same requested type. */
                                            {
                                                   status = NOT_OK;
                                                   break;
                                            }
                                
                                            ipfe_caps=(IPFrontEndCapsV0 *)IPFEDevice[ipfe_no].caps.capability;
                                
                                            /* Check whether the device is runnig if it is then we need to stop the
                                                device and then add the Group information */
                                            if(
#ifdef IP_FRONT_END_FEATURE_DYNAMIC_GROUPS                  
                                            !( ipfe_caps->features & IP_FRONT_END_FEATURE_DYNAMIC_GROUPS ) &&
#endif          
                                                    (IPFEDevice[ipfe_no].state == IPFE_STATE_STARTED ) )
                                            {
                                                /* Device is running need to stop the device before adding the group. */
                                                if(IPFEStop(ipfe_no) != OK)
                                                {
                                                    status = NOT_OK;
                                                    break;
                                                }
                                                isFE_DeviceRunning = 1;
                                            }
                                            else if(IPFEDevice[ipfe_no].state == IPFE_STATE_CONFIGURED_CARRIER_OFF)
                                            {
                                                IPFEDevice[ipfe_no].state = IPFE_STATE_CONFIGURED;
                                                isFE_DeviceRunning = 1;
                                            }
                                            
                                            /* Set the source and destination IP address depending on filter type. */
                                            if( ipNetSrc->mask == IP_FILTER_MASK_SRC ) /* If it is of source Only */
                                            {
                                                char                     src_ip_address[IP_ADDR_LEN];
                                                sprintf(src_ip_address, "%d.%d.%d.%d", ipNetSrc->src_ip_addr[0],ipNetSrc->src_ip_addr[1],ipNetSrc->src_ip_addr[2],ipNetSrc->src_ip_addr[3]);
                                                filter_type = IP_FRONT_END_FILTERMASK_SRC;
                                                status = IPFEAddGroup(ipfe_no, src_ip_address,ipNetSrc->src_port_num,NULL,0, filter_type);
                                            }
                                            else if( ipNetSrc->mask == IP_FILTER_MASK_DST) 
                                            {
                                                char                     dest_ip_address[IP_ADDR_LEN];
                                                sprintf(dest_ip_address, "%d.%d.%d.%d", ipNetSrc->dst_ip_addr[0],ipNetSrc->dst_ip_addr[1],ipNetSrc->dst_ip_addr[2],ipNetSrc->dst_ip_addr[3]);
                                                filter_type = IP_FRONT_END_FILTERMASK_DST;
                                                status = IPFEAddGroup(ipfe_no,NULL,0,dest_ip_address,ipNetSrc->dst_port_num, filter_type);
                                            }
                                            else if( ipNetSrc->mask == IP_FILTER_MASK_SRC_DST) 
                                            {
                                                char                     src_ip_address[IP_ADDR_LEN];
                                                char                     dest_ip_address[IP_ADDR_LEN];
                                                sprintf(src_ip_address, "%d.%d.%d.%d", ipNetSrc->src_ip_addr[0],ipNetSrc->src_ip_addr[1],ipNetSrc->src_ip_addr[2],ipNetSrc->src_ip_addr[3]);
                                                sprintf(dest_ip_address, "%d.%d.%d.%d", ipNetSrc->dst_ip_addr[0],ipNetSrc->dst_ip_addr[1],ipNetSrc->dst_ip_addr[2],ipNetSrc->dst_ip_addr[3]);
                                                /* Both SRC and destination is not supported since there is only one entry in the data structure. */
                                                filter_type = IP_FRONT_END_FILTERMASK_DST;
                                                status = IPFEAddGroup(ipfe_no,src_ip_address,ipNetSrc->src_port_num,dest_ip_address,ipNetSrc->dst_port_num, filter_type);
                                                   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IP_FILTER_MASK_SRC_DST is not supported configured to Destination only mode");
                                            }
                                            else
                                            {
                                                    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unknown filter type = %d\n",ipNetSrc->mask);
                                                status = PARAMETER_ERROR;
                                                break;
                                            }
                                            /* If all the operation for requested ip and port is success then we will add the requested info into the list */
                                            if(add_entry_to_ip_list(ipfe_no,(void *)ipNetSrc,protocolType) !=  OK)
                                            {
                                                   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "add_entry_to_list failed");
                                                status = NOT_OK;
                                                break;
                                            }
                                            /* If status is success then notify IP LOCK to core. */
                                            /* IPFEDevice[ipfe_no].interfaceCarrierState = INTERFACE_CARRIER_DETECTED;*/ /* Indicates that carrier exist. */          
                                        }
                                        /* If the front end device was stopped for configuring then restart the device. */
                                        if(isFE_DeviceRunning == 1)
                                        {
                                            /* Device was stopped required to restart the device. */
                                            if(IPFEStart(ipfe_no) != OK)
                                            {
                                               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Able to start the device");
                                                status = NOT_OK;
                                                break;
                                            }
                                        }                
                                        OSSemPost(IPFEDevice[ipfe_no].sem_IPFeStatus);
                                        }
                                                                             
                               break;
                         
                            case REMOVE:
                                /* REMOVE IP GROUP */

                                        OSSemPend(IPFEDevice[ipfe_no].sem_IPFeStatus,0,&os_err);
                                        if(OS_NO_ERR != os_err)
                                        {
                                            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                                            status = NOT_OK;
                                            break;
                                        }                                
                                
                                       /* Go Through the List and all the IP address and port numbers. */
                                       for(idx= 0 ; idx < addr_filter_list_p->list_num ; idx++)
                                       {
                                           ipNetSrc = &addr_filter_list_p->ip_address.ipv4_list[idx]; /* Copy from the list. */
                                           if(ipNetSrc == NULL) /* If the entry is null then it is a parameter error. */
                                           {
                                                IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Able to Stop the device");
                                                status = PARAMETER_ERROR;                                               
                                                break;
                                           }
                           
                                           ipfe_caps=(IPFrontEndCapsV0 *)IPFEDevice[ipfe_no].caps.capability;
                           
                                           /* Check whether the device is runnig if it is then we need to stop the
                                               device and then add the Group information */
                                           if( 
#ifdef IP_FRONT_END_FEATURE_DYNAMIC_GROUPS  
                                           !( ipfe_caps->features & IP_FRONT_END_FEATURE_DYNAMIC_GROUPS ) &&
#endif              
                                                       ( IPFEDevice[ipfe_no].state == IPFE_STATE_STARTED ) )
                                           {
                                               /* Device is running need to stop the device before adding the group. */
                                               if(IPFEStop(ipfe_no) != OK)
                                               {
                                                    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Invalid Parameter of SHIM_IP_NET_SRC list");
                                                    status = NOT_OK;
                                                    break;
                                               }
                                               isFE_DeviceRunning = 1;
                                           }
                                           /* If all the operation  requested for ip and port is success then we will remove the requested info from the list  and device. */
                                           if(remove_entry_from_ip_list(ipfe_no,ipNetSrc,protocolType) !=  OK)
                                           {
                                                  IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"add_entry_to_list failed");
                                                  status = NOT_OK;
                                                  break;
                                           }
                                       }
                                       /* If the front end device was stopped for configuring then restart the device. */
                                       if(isFE_DeviceRunning == 1)
                                       {
                                           /* Device was stopped required to restart the device. */
                                           if(IPFEStart(ipfe_no) != OK)
                                           {
                                                IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Not Able to start the device");
                                                status = NOT_OK;
                                                break;
                                           }
                                       }
                                       OSSemPost(IPFEDevice[ipfe_no].sem_IPFeStatus);
                
                               break;
                         
                            case REMOVE_ALL:
                                /* REMOVE ALL IP GROUPS */

                                       OSSemPend(IPFEDevice[ipfe_no].sem_IPFeStatus,0,&os_err);
                                       if(OS_NO_ERR != os_err)
                                       {
                                           IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                                           status = NOT_OK;
                                           break;
                                       }                                  

                                       status = remove_entry_from_ip_list(ipfe_no,NULL,protocolType);
                                       IPFEDevice[ipfe_no].ipFENetSrcListV4Ex = NULL;
                                       /* Check whether the entry is updated successfully*/    

                                       OSSemPost(IPFEDevice[ipfe_no].sem_IPFeStatus);
                                       
                
                               break;
                         
                            default:
                               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Improper action %d",action);
                               status = NOT_OK;
                               break;
                         }

#elif defined(SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES)

                   if(ipfe_no > (SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES - 1))
                   {
                        IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid ipfe_no value (%d) passed. ",ipfe_no);
                        status = PARAMETER_ERROR;
                        break;
                   }       

                   if(MemoryFEDevice[ipfe_no].in_use == TRUE)
                   {
                                                  
#ifdef SHIM_IP_UDP_MULTICAST
                        status = HDI2MSUpdateMulticastAddress(MemoryFEDevice[ipfe_no].dummy_xconnection,action, addr_filter_list_p);
#endif
                                   
                   }
                   else
                   {
                          IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Front END %d is not activated before and should be activated first before Request for lock is called %d",ipfe_no);
                          status = NOT_OK; 
                   }

#endif  /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES */

     }while(0);


     IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," Return Value =  %d",status);		  
     return status;


}




































/*******************************************************************************
 *
 *  Function Name : HDISHIM_AddIPgroup
 *  Description    :   Functions will allow CORE to add a new IP-Address and Port to the device, to 
 *				get data from the device.
 *
 *  Parameters   : 
 *                          xconnection  -  connection identifier
 *                          NET_SOURCES netSrc - Contains IP-Address, Port and filter type information
 *  Changes       : It changes the device state to running if it is not running. 
 *  
 *  Returns        : OK - If the IP-address and PORT is configured successfully to the device.
 *                       NOT_OK - It there was an error while adding to the group.
 *  
 ******************************************************************************/
HDI_STATUS HDISHIM_AddIPgroup(XCONNECTION xconnection, SHIM_NET_SOURCES netSrc) 
{
    HDI_STATUS      status = OK;
#ifdef IP_FRONTEND_SUPPORTED
   SHIM_HDI2MS_OPEN_PARAMS open_params;
    int protocolType=0; /* This is used for setting the protocol type. */
    unsigned long  dev_no = -1UL;
    int filter_type = -1; /* This will be used to set the filter type. */
    unsigned char isFE_DeviceRunning = 0;
    SHIM_IP_NET_SRC *ipNetSrc;
    int idx=0;
    UBYTE  os_err=OS_NO_ERR;
	IPFrontEndCapsV0  *ipfe_caps=NULL;

   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," xconnection %d, no of items %d",xconnection,netSrc.no_of_items);
    //check the parameters
	if (NULL == netSrc.list || netSrc.no_of_items < 1) 
	{
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PARAMETER ERROR");
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," Return Value =  %d",PARAMETER_ERROR);        
		return PARAMETER_ERROR;
	}
	/* Get the device number for the particular xconnection for which activate is done already. */
	if(getDeviceNumber(xconnection,&dev_no) != OK)
	{
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"getDeviceNumber failed Need to Call HDIActivateIP\n");
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," Return Value =  %d",NOT_OK);        
           return NOT_OK;
	}
	if(IPFEDevice[dev_no].config.mode & IP_FRONT_END_MODE_DIRECT)
	{
	OSSemPend(IPFEDevice[dev_no].sem_IPFeStatus,0,&os_err);
	if(OS_NO_ERR != os_err)
	{
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," Return Value =  %d",status);        
		return NOT_OK;
	}
	do
	{
		/* Pefrom Opening of the device, Here is in case of IP Front-End Device 
			to switch between modes and protocol it is required to close and re-open the device. */
		if(IPFEOpen(dev_no) != OK )
		{
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Able to Stop the device");
	           status = NOT_OK;
	           break;
		}

		/* Go Through the List and all the IP address and port numbers. */
		for(idx= 0 ; idx < netSrc.no_of_items ; idx++)
		{
			ipNetSrc = &netSrc.list[idx]; /* Copy from the list. */
			if(ipNetSrc == NULL) /* If the entry is null then it is a parameter error. */
			{
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter of SHIM_IP_NET_SRC list");
		           status = PARAMETER_ERROR;
		           break;
			}
			/* Check the protocol type. */
			if(ipNetSrc->protocol_type == SHIM_IPFE_IP_PRO_INET) 
			{
				protocolType = IP_FRONT_END_PROTOCOL_IPV4;
			}
			else if(ipNetSrc->protocol_type == SHIM_IPFE_IP_PRO_INET6) 
			{
				protocolType = IP_FRONT_END_PROTOCOL_IPV6;
			}
			else
			{
		           status = NOT_OK;
		           break;
			}
			/* If device is in opened state then only configuring of device is allowed otherwise it is not allwoed. */
			if(IPFEDevice[dev_no].state == IPFE_STATE_OPENED )
			{
				/* Configure the ip front end device. the protocol requested and mode as direct always. */
				if(IPFEConfigure(dev_no,protocolType,IP_FRONT_END_MODE_DIRECT) != OK)
				{
			           status = NOT_OK;
			           break;
				}
			}
			else if(IPFEDevice[dev_no].config.protocol != protocolType)
			/* Check the request Protocol configured is of the same requested type. */
			{
			           status = NOT_OK;
			           break;
			}

			ipfe_caps=(IPFrontEndCapsV0 *)IPFEDevice[dev_no].caps.capability;

			/* Check whether the device is runnig if it is then we need to stop the
				device and then add the Group information */
			if(
#ifdef IP_FRONT_END_FEATURE_DYNAMIC_GROUPS					
			!( ipfe_caps->features & IP_FRONT_END_FEATURE_DYNAMIC_GROUPS ) &&
#endif			
                	(IPFEDevice[dev_no].state == IPFE_STATE_STARTED ) )
			{
				/* Device is running need to stop the device before adding the group. */
				if(IPFEStop(dev_no) != OK)
				{
					status = NOT_OK;
					break;
				}
				isFE_DeviceRunning = 1;
			}
			else if(IPFEDevice[dev_no].state == IPFE_STATE_CONFIGURED_CARRIER_OFF)
			{
				IPFEDevice[dev_no].state = IPFE_STATE_CONFIGURED;
				isFE_DeviceRunning = 1;
			}
			
			/* Set the source and destination IP address depending on filter type. */
			if( ipNetSrc->filterType & SHIM_IP_FILTER_SRC_ONLY ) /* If it is of source Only */
			{
				filter_type = IP_FRONT_END_FILTERMASK_SRC;
				status = IPFEAddGroup(dev_no, ipNetSrc->src_ip_address,ipNetSrc->src_port_num,NULL,0, filter_type);
			}
			else if( ipNetSrc->filterType & SHIM_IP_FILTER_DEST_ONLY ) 
			{
				filter_type = IP_FRONT_END_FILTERMASK_DST;
				status = IPFEAddGroup(dev_no,NULL,0,ipNetSrc->dest_ip_address,ipNetSrc->dest_port_num, filter_type);
			}
			else if( ipNetSrc->filterType & SHIM_IP_FILTER_SRC_DEST ) 
			{
				/* Both SRC and destination is not supported since there is only one entry in the data structure. */
				filter_type = IP_FRONT_END_FILTERMASK_DST;
				status = IPFEAddGroup(dev_no,ipNetSrc->src_ip_address,ipNetSrc->src_port_num,ipNetSrc->dest_ip_address,ipNetSrc->dest_port_num, filter_type);
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_IP_FILTER_SRC_DEST is not supported configured to Destination only mode");
			}
			else
			{
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unknown filter type = %d\n",ipNetSrc->filterType);
				status = PARAMETER_ERROR;
				break;
			}
			/* If all the operation for requested ip and port is success then we will add the requested info into the list */
            if(add_entry_to_list(xconnection,dev_no,ipNetSrc) !=  OK)
			{
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "add_entry_to_list failed");
				status = NOT_OK;
				break;
			}
			/* If status is success then notify IP LOCK to core. */
			IPFEDevice[dev_no].interfaceCarrierState = INTERFACE_CARRIER_DETECTED;/* Indicates that carrier exist. */			
		}
		/* If the front end device was stopped for configuring then restart the device. */
		if(isFE_DeviceRunning == 1)
		{
			/* Device was stopped required to restart the device. */
			if(IPFEStart(dev_no) != OK)
			{
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Able to start the device");
				status = NOT_OK;
				break;
			}
		}
	}while(FALSE);
	OSSemPost(IPFEDevice[dev_no].sem_IPFeStatus);
	}
	else
	{
#ifdef METRO_IP_TUNING
		open_params.conn_type = MS_XCON_TYPE_CLIENT_LIVE;
#endif
		memcpy((void *)&open_params.open_params, (void *)&(netSrc), sizeof(SHIM_NET_SOURCES));

		status = HDI2MSOpenItem(xconnection, open_params, NULL);
	}
#else
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," xconnection %d, no of items %d",xconnection,netSrc.no_of_items);
   status = FEATURE_NOT_SUPPORTED;
#endif	

   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," Return Value =  %d",status);        
   return status;
}
/******************************************************************************
 * Function     : HDISHIM_RemoveIPgroup
 * Description  :  Functions will be allowed CORE to remove IP-Address and Port from the device, 
 * Inputs       : xconnection  -  connection identifier
 *                netSrc - Contains IP-Address, Port and filter type information of the source
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 ******************************************************************************/
HDI_STATUS HDISHIM_RemoveIPgroup(XCONNECTION xconnection, SHIM_NET_SOURCES netSrc) 
{
    HDI_STATUS      status = OK;
#ifdef IP_FRONTEND_SUPPORTED
   SHIM_HDI2MS_OPEN_PARAMS open_params;
    unsigned long  dev_no = -1UL;
    unsigned char isFE_DeviceRunning = 0;
    SHIM_IP_NET_SRC *ipNetSrc;
    int idx=0;
    UBYTE  os_err=OS_NO_ERR;
    IPFrontEndCapsV0  *ipfe_caps=NULL;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," xconnection %d, no of items %d",xconnection,netSrc.no_of_items);

    //check the parameters
    if (NULL == netSrc.list || netSrc.no_of_items < 1) 
    {
        IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "PARAMETER ERROR\n");
        return PARAMETER_ERROR;
    }
    /* Get the device number for the particular xconnection for which activate is done already. */
    if(getDeviceNumber(xconnection,&dev_no) != OK)
    {
        IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"getDeviceNumber failed Need to Call HDIActivateIP\n");
        return NOT_OK;
    }
    if(IPFEDevice[dev_no].config.mode & IP_FRONT_END_MODE_DIRECT)
    {   
        OSSemPend(IPFEDevice[dev_no].sem_IPFeStatus,0,&os_err);
        if(OS_NO_ERR != os_err)
        {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d\n",os_err);
            return NOT_OK;
        }
        do
        {
            /* Go Through the List and all the IP address and port numbers. */
            for(idx= 0 ; idx < netSrc.no_of_items ; idx++)
            {
                ipNetSrc = &netSrc.list[idx]; /* Copy from the list. */
                if(ipNetSrc == NULL) /* If the entry is null then it is a parameter error. */
                {
                    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Able to Stop the device");
                    status = PARAMETER_ERROR;
                    break;
                }

                ipfe_caps=(IPFrontEndCapsV0 *)IPFEDevice[dev_no].caps.capability;

                /* Check whether the device is runnig if it is then we need to stop the
                    device and then add the Group information */
                if( 
#ifdef IP_FRONT_END_FEATURE_DYNAMIC_GROUPS  
                !( ipfe_caps->features & IP_FRONT_END_FEATURE_DYNAMIC_GROUPS ) &&
#endif              
                            ( IPFEDevice[dev_no].state == IPFE_STATE_STARTED ) )
                {
                    /* Device is running need to stop the device before adding the group. */
                    if(IPFEStop(dev_no) != OK)
                    {
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Invalid Parameter of SHIM_IP_NET_SRC list");
                        status = NOT_OK;
                        break;
                    }
                    isFE_DeviceRunning = 1;
                }
                /* If all the operation  requested for ip and port is success then we will remove the requested info from the list  and device. */
            if(remove_entry_from_list(xconnection,dev_no,ipNetSrc) !=  OK)
                {
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"add_entry_to_list failed");
                    status = NOT_OK;
                    break;
                }
            }
            /* If the front end device was stopped for configuring then restart the device. */
            if(isFE_DeviceRunning == 1)
            {
                /* Device was stopped required to restart the device. */
                if(IPFEStart(dev_no) != OK)
                {
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Not Able to start the device");
                    status = NOT_OK;
                    break;
                }
            }
        }while(FALSE);
        OSSemPost(IPFEDevice[dev_no].sem_IPFeStatus);
    }
    else
    {
#ifdef METRO_IP_TUNING
        open_params.conn_type = MS_XCON_TYPE_CLIENT_LIVE;
#endif
      //  memcpy((void *)&open_params, (void *)&(open_params.open_params.client_live_params.client_live_net_sources), sizeof(SHIM_HDI2MS_OPEN_PARAMS));
        memcpy((void *)&open_params.open_params, (void *)&(netSrc), sizeof(SHIM_NET_SOURCES));

        status = HDI2MSOpenItem(xconnection, open_params, NULL);
    }
#else
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," xconnection %d, no of items %d",xconnection,netSrc.no_of_items);
   status = FEATURE_NOT_SUPPORTED;
#endif
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," Return Value =  %d",status);        
   return status;
}
#ifdef IP_FRONTEND_SUPPORTED

/******************************************************************************
 * Function     : SHIM_ActivateIPFrontEnd 
 * Description  : This routine is used to activate specified front end device  and assign it for use by an Xconnection
 *                NOTE    - It is only applicable to an STB with multiple front ends.
 * Inputs       : xconnection  -> connection handle
 *                device_no    -> device id
 *                ip_config    -> ip configutation data structure, contains mode and protoocol type.
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 *                             FEATURE_NOT_SUPPORTED if only one front end is provided.
 *                             HARWARE_RESTRICTION if the requested one is not supported.
 ******************************************************************************/

HDI_STATUS SHIM_ActivateIPFrontEnd (XCONNECTION xconnection,
      DEVICE_NO device_no, SHIM_IP_CONFIG ip_config)

{
   HDI_STATUS retval = OK;
   UBYTE os_err=OS_NO_ERR;
   int protocol,mode;     

   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," xconnection %d, device no  %d",xconnection,device_no);

   if((ip_config.ipfe_mode != SHIM_IPFE_BUFFERED_MODE) && (ip_config.ipfe_mode != SHIM_IPFE_DIRECT_MODE))
   {
      return PARAMETER_ERROR;
   }
   if((ip_config.protocol_type != SHIM_IPFE_IP_PRO_INET) && (ip_config.protocol_type != SHIM_IPFE_IP_PRO_INET6))
   {
      return PARAMETER_ERROR;
   }

   OSSemPend(IPFEDevice[device_no].sem_IPFeStatus,0,&os_err);
   if(OS_NO_ERR != os_err )
   {
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "OSSemPend failure error: %d for Device Index = %d",os_err,device_no);
      return NOT_OK;
   }
   do
   {
      if(IPFEDevice[device_no].num_shares >= MAX_IP_TUNER_XCONNECTIONS)
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," IP-Frontend device %d already fully used", (int)device_no);
         retval = MAX_XCONNECTIONS_ASSIGNED;
         break;
      }
      else
      {
         IPFEDevice[device_no].xconnection[IPFEDevice[device_no].num_shares++] = xconnection;
         retval = OK;
      }

      if( (IPFEDevice[device_no].state == IPFE_STATE_CLOSED ) && 
            (IPFEOpen(device_no) != OK ) )
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," IPFEOpen failed for %d\n",device_no);
         retval = NOT_OK;
         break;
      }

      if(ip_config.ipfe_mode == SHIM_IPFE_DIRECT_MODE)  
      {
         mode=IP_FRONT_END_MODE_DIRECT;
      }
      else
      {
         mode=IP_FRONT_END_MODE_BUFFERED;
      }

      if(ip_config.protocol_type == SHIM_IPFE_IP_PRO_INET)
      {
         protocol=IP_FRONT_END_PROTOCOL_IPV4;
      }
      else
      {
         protocol=IP_FRONT_END_PROTOCOL_IPV6;
      }
      if(IPFEConfigure(device_no,protocol,mode) != OK)
         /* Configure the ip front end device. the protocol requested and mode as direct always. */
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," IPFEConfigure failed for %d",device_no);
         retval = NOT_OK;
         break;
      }

      /* Check whether the entry is updated successfully*/
      if(retval == NOT_OK)
      {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," failed");
      }
   }while(0);
   OSSemPost(IPFEDevice[device_no].sem_IPFeStatus);


   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Return Value =  %d",retval);        
   return retval; 
}

#endif
/******************************************************************************
 * Function     : HDISHIM_ActivateIPFrontEnd 
 * Description  : This routine is used to activate specified front end device  and assign it for use by an Xconnection
 *                NOTE    - It is only applicable to an STB with multiple front ends.
 * Inputs       : xconnection  -> connection handle
 *                device_no    -> device id
 * Ouputs       : None
 * Returns      : HDI_STATUS
 *                   OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED 
 *                             FEATURE_NOT_SUPPORTED if only one front end is provided.
 *                             HARWARE_RESTRICTION if the requested one is not supported.
 ******************************************************************************/

HDI_STATUS HDISHIM_ActivateIPFrontEnd (XCONNECTION xconnection,
      DEVICE_NO device_no)

{
   HDI_STATUS retval = OK;
#ifndef IP_FRONTEND_SUPPORTED
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," xconnection %d, device no  %d",xconnection,device_no);
    retval = FEATURE_NOT_SUPPORTED;
#else
    SHIM_IP_CONFIG ip_config;

    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Entry");   
    ip_config.ipfe_mode = SHIM_IPFE_DIRECT_MODE;
    /* As of now we are assigning the mode directly. To be revisited */
    ip_config.protocol_type = SHIM_IPFE_IP_PRO_INET;

   retval = SHIM_ActivateIPFrontEnd(xconnection,device_no,ip_config);        
#endif

   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Return Value =  %d",retval);        
   return retval; 
}


/************************************************************************
 *    HDI_STATUS HDISHIM_DeactivateIPFrontEnd (XCONNECTION xconnection,
 *                                        DEVICE_NO device_no)
 *    FUNCTION    -
 *        - disassociate a particular front end device
 *
 *    INPUTS    -    xconnection    = connection handle
 *                device_no    = device id
 *    OUTPUTS    - HDI STATUS
 *        - return FEATURE_NOT_SUPPORTED if only one front end is provided.
 *        - return HARWARE_RESTRICTION if the requested one is not supported.
 *
 *    NOTE    - It is only applicable to an STB with multiple front ends.
 *
 *    STATUS    - implemented
 ***********************************************************************/
HDI_STATUS HDISHIM_DeactivateIPFrontEnd(XCONNECTION xconnection,
                                    DEVICE_NO device_no)
{
    HDI_STATUS status = OK;
#ifdef IP_FRONTEND_SUPPORTED
    UBYTE os_err=OS_NO_ERR;
    unsigned char isFE_DeviceRunning = 0;
    int xconnection_index=0;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," xconnection %d, device no  %d",xconnection,device_no);

    OSSemPend(IPFEDevice[device_no].sem_IPFeStatus,0,&os_err);
    if(OS_NO_ERR != os_err )
    {
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "OSSemPend failure %d\n",os_err);
        return NOT_OK;
    }
    do
    {
        /* Look for the matching xconnection */
        for(xconnection_index=0; xconnection_index < IPFEDevice[device_no].num_shares; xconnection_index++)
        {
            if(IPFEDevice[device_no].xconnection[xconnection_index] == xconnection)
            {
                /* Move the remainder of xconnections down in the array */
                while(xconnection_index < IPFEDevice[device_no].num_shares)
                {
                    IPFEDevice[device_no].xconnection[xconnection_index] = IPFEDevice[device_no].xconnection[xconnection_index+1];
                    xconnection_index++;
                }
                /* Final array element will always be -1 as we are removing an xconnection */
                IPFEDevice[device_no].xconnection[MAX_IP_TUNER_XCONNECTIONS-1] = -1;
                IPFEDevice[device_no].num_shares--;
                break; /* i would probably get us out of this loop anyway */
            }
        }

        if(IPFEDevice[device_no].num_shares == 0)
        {
            /* If device is in running state it is required to stop the device before removing the GROUP from the list. */
            if(IPFEDevice[device_no].state == IPFE_STATE_STARTED )
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device is in running state Required to stop the device\n");
                /* Device is running need to stop the device before adding the group. */
                if(IPFEStop(device_no) != OK)
                {
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Able to Stop the device \n");
                    status = NOT_OK;
                    break;
                }
                isFE_DeviceRunning = 1;
            }
            else if(IPFEDevice[device_no].state <= IPFE_STATE_CONFIGURED) /* It will be in this state when nothing is configured. */
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Device is not in configured state to perform this operation\n");
                status = NOT_OK;/* This is an error case */
                break;
            }

            status = remove_entry_from_list(xconnection,device_no,NULL);
            IPFEDevice[device_no].ipFENetSrcList = NULL;
            /* Check whether the entry is updated successfully*/
            if(status != OK)
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "remove_entry_from_list failed");
                status = NOT_OK;
                break;
            }
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, " Frontend device %d is now Deactivated\n", (int)device_no);
        }
        else
        {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Frontend device %d still have Active Xconnection \n", (int)device_no);
            break; /* Since the the IPFE device is shared with another xconnection we should not close the device even though there are no IP groups Added */
        }

        /* If the front end device was stopped for removing then start the device.
        Also it is good idea to check is there further entries in the list, If no more then keep the device in stopped state. */
        if( (isFE_DeviceRunning == 1) && ( IPFEDevice[device_no].ipFENetSrcList != NULL ) )
        {
            /* Device was stopped required to restart the device. */
            if(IPFEStart(device_no) != OK)
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Not Able to start the device");
                status = NOT_OK;
                break;
            }
        }
        /* It is a good idea to close the device when there is no more entries in the list
        so that device can be configured to diffrent more or protocol. */
        if(IPFEDevice[device_no].ipFENetSrcList == NULL)
        {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Closing the device since no more entries\n");
            if(IPFEClose(device_no) != OK)
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not Able to Close the device");
                status = NOT_OK;
                break;
            }
            /* Reset the complete data structure related to this device. */
            IPFEDevice[device_no].fd = -1;
            memset(&IPFEDevice[device_no].caps,0,sizeof(IPFrontEndCapsEx));

            memset(&IPFEDevice[device_no].config,0,sizeof(IPFrontEndConfiguration));
            IPFEDevice[device_no].state = IPFE_STATE_CLOSED;
            IPFEDevice[device_no].ipFENetSrcList = NULL;
        }
    }while(FALSE);

    OSSemPost(IPFEDevice[device_no].sem_IPFeStatus);
#else
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," xconnection %d, device no  %d",xconnection,device_no);
   status = FEATURE_NOT_SUPPORTED;
#endif  
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Return Value %d",status);        
   return status;
}















/************************************************************************
 *    HDI_STATUS SHIMDeactivateIPFrontEnd (XCONNECTION xconnection,
 *                                        DEVICE_NO device_no)
 *    FUNCTION    -
 *        - disassociate a particular front end device
 *
 *    INPUTS    -    xconnection    = connection handle
 *                device_no    = device id
 *    OUTPUTS    - HDI STATUS
 *        - return FEATURE_NOT_SUPPORTED if only one front end is provided.
 *        - return HARWARE_RESTRICTION if the requested one is not supported.
 *
 *    NOTE    - It is only applicable to an STB with multiple front ends.
 *
 *    STATUS    - implemented
 ***********************************************************************/
HDI_STATUS SHIMDeactivateIPFrontEnd(XCONNECTION xconnection,
                                    DEVICE_NO device_no)
{
    HDI_STATUS status = OK;
#ifdef IP_FRONTEND_SUPPORTED
    UBYTE os_err=OS_NO_ERR;
    unsigned char isFE_DeviceRunning = 0;
    int xconnection_index=0;
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," xconnection %d, device no  %d",xconnection,device_no);

    OSSemPend(IPFEDevice[device_no].sem_IPFeStatus,0,&os_err);
    if(OS_NO_ERR != os_err )
    {
      IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "OSSemPend failure %d\n",os_err);
        return NOT_OK;
    }
    do
    {
        /* Look for the matching xconnection */
        for(xconnection_index=0; xconnection_index < IPFEDevice[device_no].num_shares; xconnection_index++)
        {
            if(IPFEDevice[device_no].xconnection[xconnection_index] == xconnection)
            {
                /* Move the remainder of xconnections down in the array */
                while(xconnection_index < IPFEDevice[device_no].num_shares)
                {
                    IPFEDevice[device_no].xconnection[xconnection_index] = IPFEDevice[device_no].xconnection[xconnection_index+1];
                    xconnection_index++;
                }
                /* Final array element will always be -1 as we are removing an xconnection */
                IPFEDevice[device_no].xconnection[MAX_IP_TUNER_XCONNECTIONS-1] = -1;
                IPFEDevice[device_no].num_shares--;
                break; /* i would probably get us out of this loop anyway */
            }
        }

        if(IPFEDevice[device_no].num_shares == 0)
        {
            /* If device is in running state it is required to stop the device before removing the GROUP from the list. */
            if(IPFEDevice[device_no].state == IPFE_STATE_STARTED )
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device is in running state Required to stop the device\n");
                /* Device is running need to stop the device before adding the group. */
                if(IPFEStop(device_no) != OK)
                {
               IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Able to Stop the device \n");
                    status = NOT_OK;
                    break;
                }
                isFE_DeviceRunning = 1;
            }
            else if(IPFEDevice[device_no].state <= IPFE_STATE_CONFIGURED) /* It will be in this state when nothing is configured. */
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Device is not in configured state to perform this operation\n");
                status = NOT_OK;/* This is an error case */
                break;
            }

            status = remove_entry_from_ip_list(device_no,NULL,IPFEDevice[device_no].config.protocol);
            IPFEDevice[device_no].ipFENetSrcListV4Ex= NULL;
            /* Check whether the entry is updated successfully*/
            if(status != OK)
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "remove_entry_from_list failed");
                status = NOT_OK;
                break;
            }
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, " Frontend device %d is now Deactivated\n", (int)device_no);
        }
        else
        {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Frontend device %d still have Active Xconnection \n", (int)device_no);
            break; /* Since the the IPFE device is shared with another xconnection we should not close the device even though there are no IP groups Added */
        }

        /* If the front end device was stopped for removing then start the device.
        Also it is good idea to check is there further entries in the list, If no more then keep the device in stopped state. */
        if( (isFE_DeviceRunning == 1) && ( IPFEDevice[device_no].ipFENetSrcListV4Ex != NULL ) )
        {
            /* Device was stopped required to restart the device. */
            if(IPFEStart(device_no) != OK)
            {
                IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Not Able to start the device");
                status = NOT_OK;
                break;
            }
        }
        /* It is a good idea to close the device when there is no more entries in the list
        so that device can be configured to diffrent more or protocol. */
        if(IPFEDevice[device_no].ipFENetSrcListV4Ex == NULL)
        {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Closing the device since no more entries\n");
            if(IPFEClose(device_no) != OK)
            {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not Able to Close the device");
                status = NOT_OK;
                break;
            }
            /* Reset the complete data structure related to this device. */
            IPFEDevice[device_no].fd = -1;
            memset(&IPFEDevice[device_no].caps,0,sizeof(IPFrontEndCapsEx));

            memset(&IPFEDevice[device_no].config,0,sizeof(IPFrontEndConfiguration));
            IPFEDevice[device_no].state = IPFE_STATE_CLOSED;
            IPFEDevice[device_no].ipFENetSrcListV4Ex = NULL;
        }
    }while(FALSE);

    OSSemPost(IPFEDevice[device_no].sem_IPFeStatus);
#else
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR," xconnection %d, device no  %d",xconnection,device_no);
   status = FEATURE_NOT_SUPPORTED;
#endif  
   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Return Value %d",status);        
   return status;
}


























#ifdef ETH_STATUS_NOTIFICATION

ETHERNET_CONFIG_STATE ethConfigState = ETHERNET_CONFIG_STATE_UNKNOWN;
/* This will be used to notify core based on ethernet pluged and unplugged. */
INTERFACE_CARRIER_STATE  ethCarrierState = INTERFACE_CARRIER_UNKNOWN;
char *ethInterfaceName;
void postEthernetStatus(HDI_STATUS ethStatus);

NETWORK_DEVICE etherDevices[MAX_ETHERNET_DEVICES];
/* This is already part of the above structure */
static OS_EVENT  *semEtherdevice;

void postNetworkStatus(char *ifName, HDI_STATUS ethStatus);
extern OSW_STATUS CORENotifyNetworkDeviceStatus(OSW_NETWORK_DEVICE_STATUS *oswStatus);

#endif

#ifdef IP_FRONTEND_SUPPORTED
/*******************************************************************************
 *
 *  Function Name : IpFrontEndLockStatusNotificationHandling
 *  Description   : Based on carrier status given, this function shall check the
 *                  notification required for xconn using the device number given.
 *  Parameters    : devNum - device number
 *                  nwCarrierState - network carrier status
 *                  force_flag - force flag
 *  Changes       :
 *  Returns       : None
 *  Assumption    : 1. IPFEDevice[dev_no].sem_IPFeStatus is locked before invoking this function
 *                  2. ( IPFEDevice[dev_no].state >= IPFE_STATE_CONFIGURED ) condition is met before calling this
 *                  3. nwCarrierState is queried from network wrapper and the status given while invoking this function
 ******************************************************************************/
static void IpFrontEndLockStatusNotificationHandling(unsigned int devNum, unsigned int nwCarrierState, bool force_flag)
{
#ifndef SHIM_IP_REFACTORING        
    int xconnection_index=0;
#endif        
    if(devNum < SHIM_MAX_IP_FRONT_ENDS)
    {
        /* Need to check the carrier state. */
        if(nwCarrierState == NW_MEDIA_CARRIER_OFF)/* No carrier */
        {
            /* If the previous state was no carrier we need to notify all the clients about the lock notification. */
            if((IPFEDevice[devNum].interfaceCarrierState != INTERFACE_CARRIER_OFF ) || (true == force_flag))
            {
#ifndef SHIM_IP_REFACTORING                                      
                /* Need to notify all the xconenctions */
                for(xconnection_index=0; xconnection_index < IPFEDevice[devNum].num_shares; xconnection_index++)
                {
                   postIPUnlockEventToCore(IPFEDevice[devNum].xconnection[xconnection_index]);
                }
#else
                PostIPFrontEndStatusToCore(IP_FRONT_END_NOT_LOCKED, devNum);
#endif /* SHIM_IP_REFACTORING */ 
            }
            IPFEDevice[devNum].interfaceCarrierState = INTERFACE_CARRIER_OFF; /* Which indicates carrier dosn't exist. */
        }
        else if(nwCarrierState == NW_MEDIA_CARRIER_DETECTED)/* Carrier detected */
        {
            /* If the previous state was no carrier we need to notify all the clients about the lock notification. */
            if((IPFEDevice[devNum].interfaceCarrierState != INTERFACE_CARRIER_DETECTED) || (true == force_flag))
            {
#ifndef SHIM_IP_REFACTORING                                         
                /* Need to notify all the xconenctions */
                for(xconnection_index=0; xconnection_index < IPFEDevice[devNum].num_shares; xconnection_index++)
                {
                    postIPLockEventToCore(IPFEDevice[devNum].xconnection[xconnection_index]);
                }
#else
                PostIPFrontEndStatusToCore(IP_FRONT_END_LOCKED, devNum);
#endif /* SHIM_IP_REFACTORING */ 
            }
            IPFEDevice[devNum].interfaceCarrierState = INTERFACE_CARRIER_DETECTED; /* Which indicates carrier exist. */
        }
        else
        {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IpFrontEndLockStatusNotificationHandling - Invalid Carrier status"); 
        }
    }
    else
    {
        IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IpFrontEndLockStatusNotificationHandling - Invalid device number"); 
    }
}
#endif /* IP_FRONTEND_SUPPORTED */

#if defined(IP_FRONTEND_SUPPORTED) || defined(ETH_STATUS_NOTIFICATION)
extern OS_EVENT *driver_sync_sem;
/*******************************************************************************
 *
 *  Function Name : IPFrontEndTask
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *        OK: the information has been stored properly.
 *        NOT_OK: number of front-ends too high.
 *
 ******************************************************************************/
/* This task will monitor the IP-Front End device. */
void IPFrontEndTask(void *pData)
{
	unsigned int carrierState=0;
	UBYTE  os_err=OS_NO_ERR;
	unsigned char timeDelay = 200;
#ifdef ETH_STATUS_NOTIFICATION
	int ifIndex;
#endif
#ifdef IP_FRONTEND_SUPPORTED
        unsigned int dev_no=0;
#ifndef SHIM_IP_REFACTORING        
        int xconnection_index=0;
#endif        
#endif
	OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
	OSSemPost(driver_sync_sem);


   while(TRUE) /* This is a for ever loop where we will be monitoring the ethernet status */
	{
#ifdef IP_FRONTEND_SUPPORTED

		/* check that all the devices are in configured state. if it  is then check the interface status. */
		for(dev_no=0;dev_no<SHIM_MAX_IP_FRONT_ENDS;dev_no++)
		{
			OSSemPend(IPFEDevice[dev_no].sem_IPFeStatus,0,&os_err);
			if(OS_NO_ERR != os_err)
			{
                        IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err); 
			}
			/* check whether the device is in configured state. */
			if( IPFEDevice[dev_no].state >= IPFE_STATE_CONFIGURED )
			{
                if(NWGetPhysicalMediaStatus(IPFEDevice[dev_no].config.interfaceName, &carrierState)!= -1)/* TBD till Network wrapper is added */
                {
                    IpFrontEndLockStatusNotificationHandling(dev_no,carrierState,false);

                    if(carrierState == NW_MEDIA_CARRIER_OFF)/* No carrier */
                    {
                        timeDelay = SHIM_CONFIG_NO_ETH_TASK_SLEEP_TIME;/* it will be used to make thread idle before perfoming next query on the device. */
                    }
                    else if(carrierState == NW_MEDIA_CARRIER_DETECTED)/* Carrier detected */
                    {
                        timeDelay = 200;/* it will be used to make thread idle before perfoming next query on the device. */
                    }
                }
                else
                {
                    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not Able to get the Carrier State"); 
                }
			}
			OSSemPost(IPFEDevice[dev_no].sem_IPFeStatus);  /* Release the semaphore. */
		}
#endif /* IP_FRONTEND_SUPPORTED */
#ifdef ETH_STATUS_NOTIFICATION

	if (strcmp (ethInterfaceName,""))   {
		
     		/* If Core has requested for ethernet interface OPEN then it is expecting PLUG and UN-PLUG
     		    notification. */
     		if(ethConfigState == ETHERNET_CONFIG_STATE_OPEN || ethConfigState == ETHERNET_CONFIG_STATE_CLOSE|| ethConfigState == ETHERNET_CONFIG_STATE_INIT)
     		{
     			if(NWGetPhysicalMediaStatus(ethInterfaceName, &carrierState)!= -1)/* TBD till Network wrapper is added */
     			{
     				timeDelay = SHIM_CONFIG_NO_ETH_TASK_SLEEP_TIME;/* it will be used to make thread idle before perfoming next query on the device. */
     				/* Need to check the carrier state. */
     				if(carrierState == NW_MEDIA_CARRIER_OFF)/* No carrier */
     				{
     					/* If the previous state was carrier detected we need to notify carrier not detected notification. */
     					if( ( ethCarrierState == INTERFACE_CARRIER_DETECTED ) || ( ethCarrierState == INTERFACE_CARRIER_UNKNOWN ) )
     					{
     						/* Need to perform NO-Carrier notification */
     						postEthernetStatus(NOT_OK);
     						ethCarrierState = INTERFACE_CARRIER_OFF; /* Which indicates carrier dosn't exist. */
     					}
     				}
     				else if(carrierState == NW_MEDIA_CARRIER_DETECTED)/* Carrier detected */
     				{
     					timeDelay = 200;/* it will be used to make thread idle before perfoming next query on the device. */
     					/* If the previous state was no carrier detected we need to notify carrier detected notification. */
     					if( ( ethCarrierState == INTERFACE_CARRIER_OFF ) || ( ethCarrierState == INTERFACE_CARRIER_UNKNOWN ) )
     					{
     						/* Need to perform Carrier detected notification. */
     						postEthernetStatus(OK);
     						ethCarrierState = INTERFACE_CARRIER_DETECTED; /* Which indicates carrier exist. */
     					}
     				}
     			}
     			else
     			{
     				IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFrontEndTask: Not Able to get the Carrier State\n");
     			}
     		}
	    }
	    else {
                OSSemPend(semEtherdevice,0,&os_err);
                if(OS_NO_ERR != os_err)
                {
                    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFrontEndTask - OSSemPend failure %d\n",os_err);
                }  
   
                for (ifIndex=0; ifIndex<MAX_ETHERNET_DEVICES; ifIndex++)
                {
                    /* Check if the device is initialized or not. We have to poll for carrier state only for initialized devices */
                    if (etherDevices[ifIndex].ethConfigState != ETHERNET_CONFIG_STATE_UNKNOWN)
                    {
                        /* Using the API exported by network wrapper get the carrier state */ 
                        if(NWGetPhysicalMediaStatus(etherDevices[ifIndex].interfaceName, &carrierState)!= -1)
                        {

                            /* Need to check the carrier state. */
                            if(carrierState == NW_MEDIA_CARRIER_OFF) /* No carrier */
                            {                            
                                timeDelay = SHIM_CONFIG_NO_ETH_TASK_SLEEP_TIME; /* it will be used to make thread idle before perfoming next query on the device. */
                                /* If the previous state was carrier detected we need to notify carrier not detected notification. */
                                if( (etherDevices[ifIndex].ethCarrierState == INTERFACE_CARRIER_DETECTED)
                                    || (etherDevices[ifIndex].ethCarrierState == INTERFACE_CARRIER_UNKNOWN))
                                {
                                    /* Need to perform NO-Carrier notification */
                                                 postNetworkStatus(etherDevices[ifIndex].interfaceName, NOT_OK);
                                    etherDevices[ifIndex].ethCarrierState = INTERFACE_CARRIER_OFF; /* Which indicates carrier dosn't exist. */
                                }
                            }
                            else if(carrierState == NW_MEDIA_CARRIER_DETECTED)/* Carrier detected */
                            {
                                timeDelay = 200; /* it will be used to make thread idle before perfoming next query on the device. */
                                /* If the previous state was no carrier detected we need to notify carrier detected notification. */
                                if( (etherDevices[ifIndex].ethCarrierState == INTERFACE_CARRIER_OFF )
                                    || ( etherDevices[ifIndex].ethCarrierState == INTERFACE_CARRIER_UNKNOWN ))
                                {
                                    /* Need to perform Carrier detected notification. */
                                                 postNetworkStatus(etherDevices[ifIndex].interfaceName, OK);
                                    etherDevices[ifIndex].ethCarrierState = INTERFACE_CARRIER_DETECTED; /* Which indicates carrier exists. */
                                }
                            }
                        }
                        else
                        {
                            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFrontEndTask: Not Able to get the Carrier State\n");
                        }
                    }
                }
                OSSemPost(semEtherdevice);  /* Release the semaphore. */
	         }
#endif /* ETH_STATUS_NOTIFICATION */
		OSTimeDly(timeDelay);/* Number of  tics sleep before next check, since ethernet is plugged out. */
	}
}
#endif /* #if defined(IP_FRONTEND_SUPPORTED) || defined(ETH_STATUS_NOTIFICATION) */

#ifdef ETH_STATUS_NOTIFICATION
/*******************************************************************************
 *
 *	Function Name : EtherInit
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS EtherInit(void)
{
    int ifIndex;
    ethInterfaceName = (char *)malloc(sizeof(char) * (strlen(SHIM_CONFIG_ETH_INTERFACE_NAME) + 1));
	if(NULL == ethInterfaceName)
	{
	   IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Memomry Allocation Failed");
	   return NOT_OK;
	}
     memset(ethInterfaceName,0,(strlen(SHIM_CONFIG_ETH_INTERFACE_NAME) + 1));
    /* For creating semaphore */
    if((semEtherdevice = OSSemCreate(1)) == NULL)
    {
        IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"sem create failed\n");
        return NOT_OK;
    }

    /* Initialize the members of the structure */
    for (ifIndex=0; ifIndex<MAX_ETHERNET_DEVICES; ifIndex++)
    {
        memset(etherDevices[ifIndex].interfaceName,0,MAX_INTERFACE_NAME_LEN);
        etherDevices[ifIndex].ethConfigState = ETHERNET_CONFIG_STATE_UNKNOWN;
        etherDevices[ifIndex].ethCarrierState = INTERFACE_CARRIER_UNKNOWN;        
    }
    
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : SHIM_EthernetInitialise
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS SHIM_EthernetInitialise(char *ifName)
{

	unsigned int carrierState=0;
	/* Check whether the Ethernet Interface is in not configured state. */
	if (strcmp (ethInterfaceName,ifName)==0)
		{
		
	if(ethConfigState >= ETHERNET_CONFIG_STATE_CLOSE)
	{
		ethConfigState = ETHERNET_CONFIG_STATE_INIT;
		if(NWGetPhysicalMediaStatus(ethInterfaceName, &carrierState) !=-1)
		{
			if(carrierState == NW_MEDIA_CARRIER_OFF)/* No carrier */
			{
				/* Need to perform NO-Carrier notification */
				postEthernetStatus(NOT_OK);
				ethCarrierState = INTERFACE_CARRIER_OFF; /* Which indicates carrier dosn't exist. */
			}
			else if(carrierState == NW_MEDIA_CARRIER_DETECTED)/* Carrier detected */
			{
				/* Need to perform Carrier detected notification. */
				postEthernetStatus(OK);
				ethCarrierState = INTERFACE_CARRIER_DETECTED; /* Which indicates carrier exist. */
			}
		}
	}
	else
	{
		IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIEthernetInitialise: Ethernet is in Configured state\n");
	}
		}
	else
		{   

            int ifIndex;
            UBYTE os_err = OS_NO_ERR;
            
            OSSemPend(semEtherdevice,0,&os_err);
            if (OS_NO_ERR != os_err)
            {
                IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_EthernetInitialise - OSSemPend failure %d\n",os_err);
                return NOT_OK;
            }
            
            /* To check if the device is previously initialised */
            for (ifIndex=0; ifIndex<MAX_ETHERNET_DEVICES; ifIndex++)
            {
                if( etherDevices[ifIndex].ethConfigState != ETHERNET_CONFIG_STATE_UNKNOWN 
                    && !strcmp(ifName, etherDevices[ifIndex].interfaceName))
                {
                    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Interface already initialised %d\n", ifIndex);
                    OSSemPost(semEtherdevice);  /* Release the semaphore. */   
                    return OK;
                }
            }
        
            /* To find the first free slot */
            for (ifIndex=0; ifIndex<MAX_ETHERNET_DEVICES; ifIndex++)
            {
                if (etherDevices[ifIndex].ethConfigState == ETHERNET_CONFIG_STATE_UNKNOWN 
                    && etherDevices[ifIndex].ethCarrierState == INTERFACE_CARRIER_UNKNOWN)
                {
                    strcpy(etherDevices[ifIndex].interfaceName,ifName);
                    etherDevices[ifIndex].ethConfigState = ETHERNET_CONFIG_STATE_OPEN;
                    OSSemPost(semEtherdevice);  /* Release the semaphore. */
                    return OK;
                }
            }
        
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Cannot Initialise more than %d devices\n", MAX_ETHERNET_DEVICES);    
            OSSemPost(semEtherdevice);  /* Release the semaphore. */
		}	
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : SHIM_EthernetOpen
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS SHIM_EthernetOpen(char *ifName)
{
    HDI_STATUS retVal = NOT_OK;
    if (strcmp (ethInterfaceName,ifName)==0)
    {
        if((ethConfigState >= ETHERNET_CONFIG_STATE_INIT) && (ethConfigState <= ETHERNET_CONFIG_STATE_CLOSE))
        {
            ethConfigState = ETHERNET_CONFIG_STATE_OPEN;
            /* This is done because based on the ethernet plugged or UN-Plugged notification
            core should be notified. */
            ethCarrierState = INTERFACE_CARRIER_UNKNOWN;
            retVal = OK;
        }
        else
        {
            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIEthernetOpen: Ethernet Interface is not Initialised\n");
        }
    }
    else
    {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"HDIEthernetOpen: HDIEthernetInitialise is not invoked\n");
         return OK;
    }
    return retVal;
}

/*******************************************************************************
 *
 *  Function Name : SHIM_EthernetClose
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS SHIM_EthernetClose(char *ifName)
{
	if (strcmp (ethInterfaceName,ifName)==0)
	    {
        	/* The ethernet interface is in closed state. Irrespective of any state.*/
        	ethConfigState = ETHERNET_CONFIG_STATE_CLOSE;
	    }
	else 
		{
		    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIEthernetClose: HDIEthernetInitialise is not invoked\n");
		}
		return OK;
}

/*******************************************************************************
 *
 *  Function Name : SHIM_EthernetDown
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS SHIM_EthernetDown(char *ifName)
{

	if (strcmp (ethInterfaceName,ifName)==0)   
		 {
             /* The ethernet interface is of unknown state. Irrespective of any state.*/
             ethConfigState = ETHERNET_CONFIG_STATE_UNKNOWN;
         }
	else {
             int ifIndex;
             UBYTE os_err = OS_NO_ERR;
             
             OSSemPend(semEtherdevice,0,&os_err);
             if(OS_NO_ERR != os_err)
             {
                 IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_EthernetDown - OSSemPend failure %d\n",os_err);
                 return NOT_OK;
             }
             
             /* The ethernet interface is set to unknown state. Irrespective of any state.*/
             for (ifIndex=0; ifIndex<MAX_ETHERNET_DEVICES; ifIndex++)
             {
                 if(!strcmp(ifName, etherDevices[ifIndex].interfaceName))
                 {
                     etherDevices[ifIndex].ethConfigState = ETHERNET_CONFIG_STATE_UNKNOWN;
                     etherDevices[ifIndex].ethCarrierState = INTERFACE_CARRIER_UNKNOWN;            
                     memset(etherDevices[ifIndex].interfaceName,0,MAX_INTERFACE_NAME_LEN);            
                     IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Interface %s is down\n", ifName);
                     OSSemPost(semEtherdevice);  /* Release the semaphore. */
                     return OK;
                 }
             }
         
             IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No interface found with interface name. Probably it is already disabled %s\n", ifName);
             OSSemPost(semEtherdevice);  /* Release the semaphore. */
		}	
    return OK;
}

/* This function will post ethernet status to core based on the input parameter. */
void postEthernetStatus(HDI_STATUS ethStatus)
{
	HDI_PL_ETHERNET_STATUS pEthStatus;
	pEthStatus.status = ethStatus;
	OSQPostToCore(HDI_EV_ETHERNET_STATUS, &pEthStatus,
		                  (USHORT)sizeof(HDI_PL_ETHERNET_STATUS));
}

void postNetworkStatus(char *ifName, HDI_STATUS ethStatus)
{
       OSW_NETWORK_DEVICE_STATUS oswStatus;
       /* Posting to the core about status for hot plug ethernet device*/
       strcpy(oswStatus.interfaceName, ifName);
       if (ethStatus == OK)
            oswStatus.carrierStatus = MEDIA_CARRIER_DETECTED;
       else
            oswStatus.carrierStatus = MEDIA_CARRIER_NOT_DETECTED;

       CORENotifyNetworkDeviceStatus(&oswStatus);
}

USHORT GetNumberOfActiveEthernetConnections(void)
{
       USHORT numEthernetDevices=0;
       USHORT ifIndex=0;

	for (ifIndex=0; ifIndex<MAX_ETHERNET_DEVICES; ifIndex++)
	{
		if( (etherDevices[ifIndex].ethConfigState == ETHERNET_CONFIG_STATE_OPEN) &&
			(etherDevices[ifIndex].ethCarrierState = INTERFACE_CARRIER_DETECTED))
		{
			numEthernetDevices++;
		}
	}

	return (numEthernetDevices);
}

#endif /* ETH_STATUS_NOTIFICATION */


