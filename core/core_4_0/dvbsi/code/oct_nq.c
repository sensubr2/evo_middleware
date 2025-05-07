/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    DBManager
*  File Name           :    oct_nq.c
*  Author              :    Chris Power
*  Creation Date       :    15/07/04
*
*  Description         :    This file contains the Out Of Band Configuration
*                      :    table (OCT) enquiry functions.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   abhishekn  $$Date:   Apr 12 2007 15:23:36  $
*
******************************************************************************/
#ifdef OCT_USED

/*Ansi includes*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apiprov.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apirtc.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "dbm_if.h"
#include "provmgr.h"
#include "oct_nq.h"
#include "enqutils.h"
#include "coresock.h"
#include "ca_core.h"
#include "sienq.h"
#include "si_nq.h"
#include "dvb.h"
#include "cmi_cmm.h"
#include "coretask.h"
#include "rtc.h"
#include "ofs.h"
#include "coredbg.h"
#include "dnsutil.h"
#include "dldevent.h"
#if defined(ENABLE_MULTIPLE_USB_DONGLES_SUPPORT) && defined(ENABLE_MULTIPLE_USB_DONGLES_INFO_FROM_OCT)
#include "usbdonglecnfg.h"
#endif
/* Intramodule includes */
#include "httpcevt.h"



#define MAX_NUM_EMMS                    (10) /* max. number to store for diags */
#define DEMAND_SI_ERROR                 (10)
#define INVALID_FILENAME                (DEMAND_SI_ERROR + 1)
#define ON_DEMAND_SERVER_NOT_SET        (DEMAND_SI_ERROR + 2)
#define RETURN_BUFFER_NOT_VALID         (DEMAND_SI_ERROR + 3)
#define MEMORY_REQUEST_ERROR            (DEMAND_SI_ERROR + 4)
#define ON_DEMAND_SERVERS_NOT_AVAILABLE (DEMAND_SI_ERROR + 5)
#define TFTP_REQUEST_ERROR              (DEMAND_SI_ERROR + 6)
#define TFTP_BAD_REQUEST                (DEMAND_SI_ERROR + 7)

#define PROTOCOL_FOR_CDMA_GSM_DONGLE_CONFIGURATION   (27)

#ifdef NORTH_AMERICAN_CABLE
#define TFTP_PORT                       (69)
#else
#define TFTP_PORT                       (3700)
#endif

#define ISDIGIT(c) ((c) >= '0' && (c) <= '9')
#define MAX_REQUESTS_BETWEEN_RECOVERY   (26) /* must be less than 254 if using UBYTE! 255 is sentinal value */

/* must mach up with descriptor codings */
#define TFTP                            (1)
#define FTP                             (2)
#define HTTP                            (3)

/* OIG (PI) Ping class methods */
#define IS_ALIVE_REQUEST_FILENAME       ("PIIA/QUJD") /* pre encoded request - "PIIA/ABC" */
#define IS_ALIVE_RESPONSE_SIZE          (9)/* encoded size */
#define IS_ALIVE_OFFSET_TO_STATUS       (3)

#define DELAY_500_MS (50)

#define TM_TYPE_BINARY  (2)
#define TM_TYPE_ASCII   (0)
#define TM_BLOCKING_ON   1

#define TFTP_PROTOCOL_ERROR (-7) /* TFTP_PROTOCOL_ERROR == TM_TFTP_PROTOCOL_ERROR == -7 */
#define TFTP_ERROR (-6)

#define NDS_TRECK_TFTP_ALLOW_NO_ACK (0x01)

static STATUS Initialise(DATA_SERVER *self);
static void SetServer(DATA_SERVER *self, UBYTE protocol, ULONG timeout, ULONG retries, UBYTE *p_name, USHORT name_length);
static STATUS GetServer(DATA_SERVER *self, UBYTE instance, SERVER_CONFIG *server_config);
static STATUS GetDataFile(DATA_SERVER *self, UBYTE *name, BOOLEAN binary_file, UBYTE *p_data, USHORT *data_length);
static STATUS PingServers(DATA_SERVER *self);
static STATUS Access(DATA_SERVER *self, UBYTE timeout);
static void Release(DATA_SERVER *self);
static void OCTDNSCallback(ASYNC_DNS_STATUS dns_status,ULONG handle , PFHOSTENT* host);
static ASYNC_DNS_STATUS ResolveOCTDNSNames(UBYTE* fqdn , ULONG handle);

const DATA_SERVER_CLASS oct_server_class =
{
    Initialise,
    SetServer,
    GetServer,
    GetDataFile,
    PingServers,
    Access,
    Release,
};

DATA_SERVER oct_server =
{
    &oct_server_class,
    NULL,
    {
        {NULL, 0, OCT_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OCT_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OCT_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OCT_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OCT_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OCT_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OCT_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OCT_SERVER_NOT_CONFIGURED, 0, 0}
    },
    0
};

/* start ULive00964322*/
#ifndef DISABLE_TRECK_DNS_CLIENT 			
static MAP_ASYNC_DNS_HANDLES g_oct_dns_handles[MAX_REDUNDANT_SERVERS];
static OS_EVENT* task_sync_oct_handles;
#endif/*DISABLE_TRECK_DNS_CLIENT*/
/* end ULive00964322*/

static ULONG g_total_dns_reslv = 0;

/* private and virtual functions */
static STATUS TFTPGetDataFile(SI_SERVER *server, UBYTE *name, BOOLEAN binary_file, UBYTE *p_data, USHORT *data_length);

extern int tfTftpSetTimeout(int timeout, int retry);
extern ULONG ExtendedTftpGet(char *filename, struct sockaddr *remote_addr, char *tftpbuf, ULONG bufsize, USHORT mode,ULONG blocking, UBYTE nds_flags);

static STATUS OCT_ExtractEmmGroup(UBYTE *section, UBYTE instance, UBYTE *count, ULONG *group, USHORT *port);
static STATUS OCT_ProcessRegionDescriptors(UBYTE *p_section);

#ifdef CORE_FUTURE_USE
static STATUS OCT_GetTableGroupAndPort(UBYTE table_id, ULONG *group, USHORT *port);
static STATUS OCT_ExtractTableGroupAndPort(UBYTE *section, UBYTE table_id, ULONG *group, USHORT *port);
#endif /* CORE_FUTURE_USE */

/* start ULive00964322*/
#ifndef DISABLE_TRECK_DNS_CLIENT 			
static void InitOCTDNSHandles();
static MAP_ASYNC_DNS_HANDLES* GetFreeOCTDNSMap();
static MAP_ASYNC_DNS_HANDLES* FindOCTDNSMapByAsyncDNSHandle(ULONG async_dns_handle);
static void ResetOCTDNSHandleEntry(MAP_ASYNC_DNS_HANDLES* oct_dns_entry);
#endif /*DISABLE_TRECK_DNS_CLIENT*/

extern STATUS GetSGWAddrFromServerList(UBYTE *sgw_addr);

#ifndef DISABLE_TRECK_DNS_CLIENT 			

/*******************************************************************************
 *
 *  Function Name : InitOCTDNSHandles
 *  Description   : Initialize al the OCT<->Async dns mapping entries
 *
 *  Parameters    : None
 *
 *  Changes       : 
 *  Returns       : void
 *
 ******************************************************************************/
static void InitOCTDNSHandles()
{
	UBYTE i = 0;
	static BOOLEAN oct_sem_created = FALSE;
	
	if(FALSE == oct_sem_created)
	{
		task_sync_oct_handles = OSSemCreate(1);
		oct_sem_created = TRUE;
	}
	
	for(i = 0 ; i < MAX_REDUNDANT_SERVERS;i++)
	{
		g_oct_dns_handles[i].async_dns_handle = INVALID_DNS_HANDLE;
		g_oct_dns_handles[i].oct_handle = INVALID_DNS_HANDLE;
	}
}
/*******************************************************************************
 *
 *  Function Name : GetFreeOCTDNSMap
 *  Description   : Get a free OCT<->Async dns mapping entry
 *
 *  Parameters    : None
 *
 *  Changes       : 
 *  Returns       : MAP_ASYNC_DNS_HANDLES* :- pointer to map entry
 *
 ******************************************************************************/
static MAP_ASYNC_DNS_HANDLES* GetFreeOCTDNSMap()
{
	BYTE i = 0;
	MAP_ASYNC_DNS_HANDLES* ret_oct_dns_map = NULL;
    UBYTE err;

    OSSemPend(task_sync_oct_handles, 0, &err);
	
	
	for(i = 0 ; i < MAX_REDUNDANT_SERVERS;i++)
	{
		if((INVALID_DNS_HANDLE == g_oct_dns_handles[i].oct_handle) && 
			(INVALID_DNS_HANDLE == g_oct_dns_handles[i].async_dns_handle))
		{
			ret_oct_dns_map = &g_oct_dns_handles[i];
			break;
		}
	}
	
    OSSemPost(task_sync_oct_handles);

	return ret_oct_dns_map;
}
/*******************************************************************************
 *
 *  Function Name : FindOCTDNSMapByAsyncDNSHandle
 *  Description   : Find a OCT<->Async dns mapping entry based on async dns parameter
 *
 *  Parameters    : async_dns_handle :- Handle generated by Async DNS(gethostbynameAsync())
 *
 *  Changes       : 
 *  Returns       : MAP_ASYNC_DNS_HANDLES* :- pointer to map entry
 *
 ******************************************************************************/
static MAP_ASYNC_DNS_HANDLES* FindOCTDNSMapByAsyncDNSHandle(ULONG async_dns_handle)
{
	BYTE i = 0;
	MAP_ASYNC_DNS_HANDLES* ret_oct_dns_map = NULL;
    UBYTE err;

    OSSemPend(task_sync_oct_handles, 0, &err);
	
	for(i = 0 ; i < MAX_REDUNDANT_SERVERS;i++)
	{
		if(async_dns_handle == g_oct_dns_handles[i].async_dns_handle)
		{
			ret_oct_dns_map = &g_oct_dns_handles[i];
			break;
		}
	}
	
    OSSemPost(task_sync_oct_handles);

	return ret_oct_dns_map;
}
/*******************************************************************************
 *
 *  Function Name : ResetOCTDNSHandleEntry
 *  Description   : Initizlize the specific OCT DNS handle map entry
 *
 *  Parameters    : oct_dns_entry :- oct dns map entry to be initialized
 *
 *  Changes       : 
 *  Returns       : void
 *
 ******************************************************************************/
static void ResetOCTDNSHandleEntry(MAP_ASYNC_DNS_HANDLES* oct_dns_entry)
{
    UBYTE err;

    OSSemPend(task_sync_oct_handles, 0, &err);

	oct_dns_entry->async_dns_handle = INVALID_DNS_HANDLE;
	oct_dns_entry->oct_handle = INVALID_DNS_HANDLE;
	
    OSSemPost(task_sync_oct_handles);
}

#endif /*DISABLE_TRECK_DNS_CLIENT*/
/* end ULive00964322*/


/*******************************************************************************
 *
 *  Function Name : InitialiseOCTServerInfo
 *  Description   : This function will Initialise the OCT server data structure
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void InitialiseOCTServerInfo(void)
{
    (void)(*oct_server.class->Initialise)(&oct_server);
}


/*******************************************************************************
 *
 *  Function Name : OCT_NewVersion
 *  Description   : This function will parse a new confiuration section
 *
 *  Parameters    : None
 *
 *  Changes       : Possibly OOB table configuration
 *  Returns       : void
 *
 ******************************************************************************/
void OCT_NewVersion(void)
{
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_NewVersion", "OCT_NewVersion+"));

    tid_extensions.sub_table_id_mask = EXTENSIONS_1;
    tid_extensions.table_id_extension_1 = OOB_SI_GLOBAL_REGION_ID;

    if(OpenTable(&access, OCT, 0, GetCommonXconnectionNumber()) == OK)
    {
        while(LocateSubTable(&access, &tid_extensions) == OK)
        {
            if(LocateFirstSection(&access, &section) == OK)
            {

                if(tid_extensions.table_id_extension_1 == OOB_SI_GLOBAL_REGION_ID)
                {
                    /* reinitialise the OOB-SI on demand server allocations but only once... */
                    InitialiseOCTServerInfo();
                }

                do
                {
                    /* nonce is good, now lets parse the OCT... */
                    if(OCT_ProcessRegionDescriptors(section) != OK)
                    {
                        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_NewVersion", "Parsing of OCT Failed for region %d",   \
                                    (section[TABLE_ID_EXTENSION_1_OFFSET] << 8 |        \
                                     section[TABLE_ID_EXTENSION_1_OFFSET + 1])));
                    }
                /*
                 * LocateNextSection should always fail as the OCT is
                 * a single section, but just in case...
                 */
                }
                while(LocateNextSection(&access, &section) == OK);
            }
            else
            {
                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_NewVersion", "Can't locate first section on OCT %d", tid_extensions.table_id_extension_1));
            }

            if(tid_extensions.table_id_extension_1 == OOB_SI_GLOBAL_REGION_ID)
            {
                if(DBMAN_OCT_GetLocalRegionId(&tid_extensions.table_id_extension_1) != OK)
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }/*while(LocateSubTable(&access, &tid_extensions) == OK)*/

        CloseTable(&access);
    }
    else
    {
        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_NewVersion", "Can't open OCT table"));
    }

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_NewVersion", "OCT_NewVersion-"));
}
/*******************************************************************************
 *
 *  Function Name : OCTDNSCallback
 *  Description   : DNS Callback function for all OCT server name resolve req
 *
 *  Parameters    : dns_status :- status of the dns resolution
 *                  handle :- unique handle which is also oct_server's index
 *                  host :- 32 bit ip address of the oct server is contained in this HOSTENT
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OCTDNSCallback(ASYNC_DNS_STATUS dns_status,ULONG handle , PFHOSTENT* host)
{
    OCT_NQ_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "OCTDNSCallback",
                "OCTDNSCallback entry. dns_status = %d , handle = %u",
                dns_status,handle));

    switch(dns_status)
    {
        case UTIL_DNS_OK:
        {
#ifndef DISABLE_TRECK_DNS_CLIENT 			
			MAP_ASYNC_DNS_HANDLES*  oct_dns_handle_map_entry = NULL;

			oct_dns_handle_map_entry = FindOCTDNSMapByAsyncDNSHandle(handle);

			if(oct_dns_handle_map_entry != NULL)
#endif/*DISABLE_TRECK_DNS_CLIENT*/				
			{
			
				if((*oct_server.class->Access)(&oct_server, OCT_DBM_TIMEOUT) == OK)
				{
					if( (host != NULL) && (*host!=NULL) && ((*host)->ip_addr.s_un.s_addr  != 0) )
					{
#ifdef DISABLE_TRECK_DNS_CLIENT
						oct_server.servers[handle].group = (*host)->ip_addr.s_un.s_addr ;
#else					
						oct_server.servers[oct_dns_handle_map_entry->oct_handle].group = (*host)->ip_addr.s_un.s_addr ;
#endif/*DISABLE_TRECK_DNS_CLIENT*/
					}
				
					(*oct_server.class->Release)(&oct_server);
				}
#ifndef DISABLE_TRECK_DNS_CLIENT 		
				
				ResetOCTDNSHandleEntry(oct_dns_handle_map_entry);
#endif/*DISABLE_TRECK_DNS_CLIENT*/
			}		

        }
        break;
        case UTIL_DNS_NAME_RESOLVE_ERROR:
        {
            OCT_NQ_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OCTDNSCallback",
                        "UTIL_DNS_NAME_RESOLVE_ERROR"));

            break;
        }
        case UTIL_DNS_REQUEST_SENT:
        {
            OCT_NQ_MSG((CORE_SEVERITY_LEVEL_MSG, INS_FILE_LINE,
                        "OCTDNSCallback",
                        "UTIL_DNS_REQUEST_SENT"));
            break;
        }
        case UTIL_DNS_REQUEST_OVERLOAD:
        {
            OCT_NQ_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "OCTDNSCallback",
                        "UTIL_DNS_REQUEST_OVERLOAD"));
            break;
        }
        default:
            break;

    }

    if( dns_status !=  UTIL_DNS_REQUEST_SENT)
    {
        g_total_dns_reslv--;

        if(0 == g_total_dns_reslv)
        {
           OSQEasyPost(NULL, 0, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_OCT_SERVER_NAME_RESOLVED);
        }
    }

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "OCTDNSCallback",
                "OCTDNSCallback exit"));
}
/*******************************************************************************
 *
 *  Function Name : OCT_ResolveSrvNames
 *  Description   :
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OCT_ResolveSrvNames(void)
{
    USHORT i;
    UBYTE *p_server_name;
    UBYTE *p_str = NULL;
    UBYTE *p_name_temp = NULL;
    USHORT j = 0;
    UBYTE group_name[MAX_REDUNDANT_SERVERS][MAX_DOMAIN_NAME_LENGTH]= {{0}};
    ASYNC_DNS_STATUS dns_reslv_status = UTIL_DNS_NOT_OK;

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ResolveSrvNames", "OCT_ResolveSrvNames: BEG"));

    if((*oct_server.class->Access)(&oct_server, OCT_DBM_TIMEOUT) == OK)
    {
        for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
        {
            if(oct_server.servers[i].state == OCT_SERVER_OK)
            {
                if(CMIMemoryLock(oct_server.servers[i].tag, (void**)&p_server_name) == OK)
                {
                   /* p_name contains the server name as in OCT */
                    p_str = p_server_name;

                    /* check if protocol field is present */
                    if( *p_str != '/')
                    {
                        /* Check for the protocol field :eg - http */
                        p_name_temp = (UBYTE*)strchr((char*)p_str,':');

                        /* extract the server name */
                        if( p_name_temp && (strchr((char*)p_name_temp+1,':')))
                        {
                            p_str = &((UBYTE *)strchr((char *)p_str,':'))[3];
                        }
                    }
                    else
                    {
                        p_str += 2;
                    }

                    j=0;
                    memset(group_name[i],0,MAX_DOMAIN_NAME_LENGTH);
                    while((*p_str) && (*p_str != '/') && (*p_str != ':'))
                    {
                        group_name[i][j++] = *p_str++;
                    }
                    group_name[i][j] = '\0';

                    CMIMemoryUnlock(oct_server.servers[i].tag);
                }
            }
        }

        (*oct_server.class->Release)(&oct_server);
    }

    for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
    {
        if( group_name[i][0] != '\0' )
        {
            g_total_dns_reslv++;
        }
    }

    for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
    {
        if( group_name[i][0] != '\0' )
        {
            dns_reslv_status = ResolveOCTDNSNames(group_name[i],i);

            if(UTIL_DNS_OK != dns_reslv_status)
            {
                OCT_NQ_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "OCT_ResolveSrvNames",
                            "gethostbyname/gethostbynameAsync Error"));

            }
        }
    }
    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ResolveSrvNames", "END"));
}

/*******************************************************************************
 *
 *  Function Name : OCT_ProcessRegionDescriptors
 *  Description   : This function will run through a region loop parsing
 *                : descriptors and acting on them.
 *
 *  Parameters    : UBYTE *p_section            - pointer to section data
 *                : USHORT *p_bits_processed    - bits processed thus far
 *                : USHORT loop_length          - the length of this region loop.
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS OCT_ProcessRegionDescriptors(UBYTE *p_section)
{
    DESCRIPTOR_HEAD desc;
    STATUS status = OK;
    USHORT bits_processed = OFFSET_TO_SECTION_LENGTH * BITS_IN_BYTE;
    USHORT section_length;

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "OIG_ProcessRegionDescriptors+"));

    section_length = RetrieveShortFromSection(p_section, &bits_processed) & _12_BIT_LENGTH_MASK;
    section_length *= BITS_IN_BYTE;
    section_length += (BITS_IN_BYTE + BITS_IN_SHORT);

    /* determine the outer loop length of the section */
    section_length -= (OOB_CFG_HMAC_LENGTH + OOB_CFG_CRC32_LENGTH);

    bits_processed += BITS_IN_SHORT +       /* region id */
                      BITS_IN_BYTE +        /* reserved + version number + current next indicator */
                      BITS_IN_BYTE +        /* section number */
                      BITS_IN_BYTE +        /* last section number */
                      OOB_CFG_NONCE_LENGTH; /* nonce field length */

    while(bits_processed < section_length)
    {
        ExtractDescriptorHeader(p_section, &bits_processed, &desc);

        switch(desc.tag)
        {
            case NDS_SERVER_NAME_DESCRIPTOR:
            {
                /* extract this descriptor ? */
                UBYTE protocol;
                UBYTE timeout;
                UBYTE retries;

                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "desc 0x%02x (NDS_SERVER_NAME_DESCRIPTOR)", desc.tag));

                if((*oct_server.class->Access)(&oct_server, OCT_DBM_TIMEOUT) == OK)
                {
                    protocol = RetrieveByteFromSection(p_section, &bits_processed);
                    timeout = RetrieveByteFromSection(p_section, &bits_processed);
                    retries = RetrieveByteFromSection(p_section, &bits_processed);

#if defined(ENABLE_MULTIPLE_USB_DONGLES_SUPPORT) && defined(ENABLE_MULTIPLE_USB_DONGLES_INFO_FROM_OCT)
                    if (protocol == PROTOCOL_FOR_CDMA_GSM_DONGLE_CONFIGURATION)
                    {
                        USBDongleCnfg_ReadUsBDongleConfigurationFromOCT(p_section, &bits_processed);
                    }
                    else
#endif
                    {
                        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "Adding OIG %d %d %d", protocol, timeout, retries));
                        (*oct_server.class->SetServer)(&oct_server, protocol, timeout, retries, &p_section[bits_processed >> BITS_TO_BYTES], (desc.length - 3));
                    }
                    (*oct_server.class->Release)(&oct_server);
                }
                else
                {
                    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "could not access oct_server object"));
                    status = ERROR;
                }

                bits_processed = desc.end_of_descriptor;
            }
            break;
#ifdef OOB /* This is required only when we have OOB
              section acquisition */
            case NDS_CA_DOCSIS_GROUP_DESCRIPTOR:
            {
                /* call the verifier interface to configure the OOB EMM task */
                USHORT cas_id;
                UBYTE emm_loop_length;
                CA_ATTRIBUTE ca_attr;

                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "desc 0x%02x (NDS_CA_DOCSIS_GROUP_DESCRIPTOR)", desc.tag));

                while(bits_processed < desc.end_of_descriptor)
                {
                    cas_id = RetrieveShortFromSection(p_section, &bits_processed);

                    emm_loop_length = RetrieveByteFromSection(p_section, &bits_processed);

                    if (CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attr) != NULL)
                    {
                        if(cas_id == ca_attr.ca_system_id)
                        {
                            OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "CASID (%d) found %d entries", cas_id, (emm_loop_length / OOB_CFG_EMM_INSTANCE_LENGTH)));
                        }
                    }
                    bits_processed += (emm_loop_length * BITS_IN_BYTE);
                }

                bits_processed = desc.end_of_descriptor;
            }
            break;
            case NDS_SI_DOCSIS_GROUP_DESCRIPTOR:
            {
                USHORT pid;
                UBYTE table_id;
                ULONG group = RetrieveLongFromSection(p_section, &bits_processed);
                USHORT port = RetrieveShortFromSection(p_section, &bits_processed);

                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "desc 0x%02x (NDS_SI_DOCSIS_GROUP_DESCRIPTOR)", desc.tag));

                while(bits_processed < desc.end_of_descriptor)
                {
                    pid = RetrieveShortFromSection(p_section, &bits_processed);
                    pid &= LOWER_13_BIT_MASK;
                    table_id = RetrieveByteFromSection(p_section, &bits_processed);

                    (void)(*oob_cfg_ctrl.class->AddOOBTableDescription)(&oob_cfg_ctrl, table_id, pid, group, port);
                }

                bits_processed = desc.end_of_descriptor;

            }
            break;
#endif

            /* ULive01505101 - Supporting IP multicast software download through OCT */
#ifdef OCT_USED
            case NDS_IP_SW_DWNLD_GRP_DESC:
            {
                OSQEasyPost(NULL,
                            0,
                            DLD_EV_QUEUE,
                            OSGetTaskID(),
                            DLD_TASK,
                            DLD_EV_NEW_OCT);
                break;
            }
#endif /* OCT_USED */
            default:
                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "desc 0x%02x skipping unknown", desc.tag));
                bits_processed = desc.end_of_descriptor;
            break;
        }
    }

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OIG_ProcessRegionDescriptors", "OCT_ProcessRegionDescriptors-"));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : DBMAN_OCT_GetEmmGroup
 *  Description   : This function will parse the OCT returning the required EMM
 *                : group information
 *
 *  Parameters    : UBYTE instance
 *                : ULONG *group
 *                : USHORT *port
 *
 *  Changes       : group, port
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DBMAN_OCT_GetEmmGroup(UBYTE instance, ULONG *group, USHORT *port)
{
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = ERROR;
    UBYTE count = 0;

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetEmmGroup", "DBMAN_OCT_GetEmmGroup+ instance %d", instance));

    if(OpenTable(&access, OCT, 0, GetCommonXconnectionNumber()) == OK)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
        tid_extensions.table_id_extension_1 = OOB_SI_GLOBAL_REGION_ID;

        while((status != OK) &&
              (LocateSubTable(&access, &tid_extensions) == OK))
        {
            if(LocateFirstSection(&access, &section) == OK)
            {
                do
                {
                    if(OCT_ExtractEmmGroup(section, instance, &count, group, port) == OK)
                    {
                        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetEmmGroup", "OCT_ExtractEmmGroup returned OK group 0x%08x port %d", *group, *port));
                        status = OK;
                    }
                    else
                    {
                        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetEmmGroup", "OCT_ExtractEmmGroup returned an error but found %d instances", count));
                    }
                /*
                 * LocateNextSection should always fail as the OCT is
                 * a single section, but just in case...
                 */
                }
                while((status != OK) &&
                      (LocateNextSection(&access, &section) == OK));

                if(status == OK)
                {
                    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetEmmGroup", "LocateNextSection failed"));
                }
            }
            else
            {
                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetEmmGroup", "LocateFirstSection failed"));
            }

            if(tid_extensions.table_id_extension_1 == OOB_SI_GLOBAL_REGION_ID)
            {
                if(DBMAN_OCT_GetLocalRegionId(&tid_extensions.table_id_extension_1) != OK)
                {
                    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetEmmGroup", "DBMAN_OCT_GetLocalRegionId failed"));
                    break;
                }
                else
                {
                    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetEmmGroup", "found region id %d", tid_extensions.table_id_extension_1));
                }
            }
            else
            {
                /*
                 * we have looked at the global OCT and the
                 * local OCT, thats it I quit!
                 */
                break;
            }
        }
        CloseTable(&access);
    }

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetEmmGroup", "DBMAN_OCT_GetEmmGroup- %d", status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : OCT_ExtractEmmGroup
 *  Description   : This function will parse the OCT returning the required EMM
 *                : group information
 *
 *  Parameters    : UBYTE *section
 *                : UBYTE instance
 *                : UBYTE *count
 *                : ULONG *group
 *                : USHORT *port
 *
 *  Changes       : group, port, count
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OCT_ExtractEmmGroup(UBYTE *section, UBYTE instance, UBYTE *count, ULONG *group, USHORT *port)
{
    DESCRIPTOR_HEAD desc;
    CA_ATTRIBUTE ca_attr;
    USHORT section_length;
    USHORT bits_processed = OFFSET_TO_SECTION_LENGTH * BITS_IN_BYTE;
    USHORT emm_loop_length;
    USHORT cas_id;
    STATUS status = ERROR;

    section_length = RetrieveShortFromSection(section, &bits_processed) & _12_BIT_LENGTH_MASK;

    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ExtractEmmGroup", "OCT_ExtractEmmGroup: OCT section Length %x\n",section_length));

    section_length *= BITS_IN_BYTE;
    section_length += (BITS_IN_BYTE + BITS_IN_SHORT);

    /* determine the outer loop length of the section */
    section_length -= (OOB_CFG_HMAC_LENGTH + OOB_CFG_CRC32_LENGTH);

    bits_processed += BITS_IN_SHORT +       /* region id */
                      BITS_IN_BYTE +        /* reserved + version number + current next indicator */
                      BITS_IN_BYTE +        /* section number */
                      BITS_IN_BYTE +        /* last section number */
                      OOB_CFG_NONCE_LENGTH; /* nonce field length */

    while((status != OK) &&
          (bits_processed < section_length))
    {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ExtractEmmGroup", " OCT_ExtractEmmGroup: ExtractDescriptorHeader: tag 0x%x",desc.tag));
        if(desc.tag == NDS_CA_DOCSIS_GROUP_DESCRIPTOR)
        {
            if(CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attr) != NULL)
            {
                while(status!= OK && bits_processed < desc.end_of_descriptor)
                {
                    cas_id = RetrieveShortFromSection(section, &bits_processed);
                    emm_loop_length = RetrieveByteFromSection(section, &bits_processed);
                    emm_loop_length *= BITS_IN_BYTE;
                    emm_loop_length += bits_processed;

                    if(cas_id == ca_attr.ca_system_id)
                    {
                        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ExtractEmmGroup", "OCT_ExtractEmmGroup: Found our casid in OCT"));

                        while((status != OK) &&
                              (bits_processed < emm_loop_length))
                        {
                            if(*count == instance)
                            {
                                *group = RetrieveLongFromSection(section, &bits_processed);
                                *port = RetrieveShortFromSection(section, &bits_processed);

                                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ExtractEmmGroup", "OCT_ExtractEmmGroup: Entry %d found addr 0x%08x:%d :casid %d", instance, *group, *port,
                                                                cas_id));

                                status = OK;
                            }
                            else
                            {
                                *count += 1;

                                bits_processed += BITS_IN_LONG;     /* IP address */
                                bits_processed += BITS_IN_SHORT;    /* port */

                                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ExtractEmmGroup", "OCT_ExtractEmmGroup: count is %d", *count));
                            }

                        }
                    }
                    else
                    {
                        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ExtractEmmGroup", "OCT_ExtractEmmGroup: Didn't find a casid match, so trying next"));
                        bits_processed = emm_loop_length;
                        *count = 0;
                    }

                }
            }
            else
            {
                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ExtractEmmGroup", "Failed to rerieve the CASID"));            
                break;
            }
        }
        else
        {
            bits_processed = desc.end_of_descriptor;

        }
     }
    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OCT_ExtractEmmGroup", " %d: bits_processed %d, section_length %d ", status,bits_processed,
                        section_length));

    return(status);
}

#ifdef CORE_FUTURE_USE
/*******************************************************************************
 *
 *  Function Name : OCT_GetTableGroupAndPort
 *  Description   : This function will extract the group and port of a specified
 *                : table id from the OCT.
 *
 *  Parameters    : UBYTE table_id
 *                : ULONG *group
 *                : USHORT *port
 *
 *  Changes       : group, port
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OCT_GetTableGroupAndPort(UBYTE table_id, ULONG *group, USHORT *port)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    UBYTE *section;
    STATUS status = NOT_OK;

    if(DBMAN_OCT_GetLocalRegionId(&tid_extensions.table_id_extension_1) != OK)
    {
        /* we have no local region, so lets just look in the global section. */
        tid_extensions.table_id_extension_1 = OOB_SI_GLOBAL_REGION_ID;
    }

    if(OpenTable(&access, OCT, 0, GetCommonXconnectionNumber()) == OK)
    {
        while((status != OK) &&
              (LocateSubTable(&access, &tid_extensions) == OK))
        {
            if(LocateFirstSection(&access, &section) == OK)
            {
                do
                {
                    if(OCT_ExtractTableGroupAndPort(section, table_id, group, port) == OK)
                    {
                        status = OK;
                    }
                /*
                 * LocateNextSection should always fail as the OCT is
                 * a single section, but just in case...
                 */
                }
                while((status != OK) &&
                      (LocateNextSection(&access, &section) == OK));
            }

            if(tid_extensions.table_id_extension_1 == OOB_SI_GLOBAL_REGION_ID)
            {
                /* we have looked in the  local then global sections, we are now done here.*/
                break;
            }
            else
            {
                /* status != OK, so look in the global section */
                tid_extensions.table_id_extension_1 = OOB_SI_GLOBAL_REGION_ID;
            }
        }/*while(LocateSubTable(&access, &tid_extensions) == OK)*/
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : OCT_ExtractTableGroupAndPort
 *  Description   : This function will extract the group and port of a specified
 *                : table id from the OCT.
 *
 *  Parameters    : UBYTE *section
 *                : UBYTE table_id
 *                : ULONG *group
 *                : USHORT *port
 *
 *  Changes       : group, port
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OCT_ExtractTableGroupAndPort(UBYTE *section, UBYTE table_id, ULONG *group, USHORT *port)
{
    DESCRIPTOR_HEAD desc;
    USHORT bits_processed;
    USHORT section_length;
    STATUS status = NOT_OK;

    bits_processed = BITS_IN_BYTE;

    section_length = RetrieveShortFromSection(section, &bits_processed) & _12_BIT_LENGTH_MASK;
    section_length *= BITS_IN_BYTE;
    section_length += (BITS_IN_BYTE + BITS_IN_SHORT);

    /* determine the outer loop length of the section */
    section_length -= (OOB_CFG_HMAC_LENGTH + OOB_CFG_CRC32_LENGTH);

    bits_processed += BITS_IN_SHORT +       /* region id */
                      BITS_IN_BYTE +        /* reserved + version number + current next indicator */
                      BITS_IN_BYTE +        /* section number */
                      BITS_IN_BYTE +        /* last section number */
                      OOB_CFG_NONCE_LENGTH; /* nonce field length */

    while((status != OK) &&
          (bits_processed < section_length))
    {
        ExtractDescriptorHeader(section, &bits_processed, &desc);

        switch(desc.tag)
        {
            case NDS_SI_DOCSIS_GROUP_DESCRIPTOR:
            {
                ULONG tmp_group = RetrieveLongFromSection(section, &bits_processed);
                USHORT tmp_port = RetrieveShortFromSection(section, &bits_processed);

                while(bits_processed < desc.end_of_descriptor)
                {
                    bits_processed += (BITS_RESERVED_3 + BITS_PID);

                    if(table_id == RetrieveByteFromSection(section, &bits_processed))
                    {
                        *group = tmp_group;
                        *port = tmp_port;

                        status = OK;
                    }
                }

                bits_processed = desc.end_of_descriptor;
            }
            break;

            default:
                bits_processed = desc.end_of_descriptor;
                break;
        }
    }

    return(status);
}
#endif /* CORE_FUTURE_USE */



/*******************************************************************************
 *
 *  Function Name : DVBSI_GetServerConfig
 *  Description   : Called by diagnostics code to get server configuration
 *
 *  Parameters    : UBYTE instance -   instance of server
 *
 *  Changes       : SERVER_CONFIG *server_config - server configuration
 *
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS DVBSI_GetServerConfig(UBYTE instance, SERVER_CONFIG *server_config)
{
    return oct_server.class->GetServer(&oct_server, instance, server_config);
}

/*******************************************************************************
 *
 *  Function Name : DVBSI_GetServerConfigByProtocol
 *  Description   : Called by other modules to get server configuration
 *
 *  Parameters    : UBYTE protocol -   Informs whether OIG or PAS or CAMCFORK or SRM
 *
 *  Changes       : SERVER_CONFIG *server_config - server configuration
 *
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS DVBSI_GetServerConfigByProtocol(UBYTE protocol, SERVER_CONFIG *server_config)
{
    UBYTE instance;
    STATUS status;

    for(instance = 0; instance < MAX_REDUNDANT_SERVERS; instance++)
    {
        status = oct_server.class->GetServer(&oct_server, instance, server_config);
        if(server_config->protocol == protocol)
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : DVBSI_GetServerRootPath
 *  Description   : Extract server root path from server name
 *
 *  Parameters    : server_name - Full Name of server including root path
 *                           Eg. oig.dbsvod:1340/SI/
 *                           server_root_path - Root Path of server removing the end '/' stored here
 *                           Eg. /SI/
 *  Changes       :
 *
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS DVBSI_GetServerRootPath(UBYTE *server_name, UBYTE *server_root_path)
{
    STATUS status = NOT_OK;
    UBYTE *p_str, name_length;

    name_length = strlen((char *)server_name);

    /* find the path on the tftp server */
    p_str = (UBYTE*)strchr((char*)server_name, '/');

    if(p_str)
    {
        memcpy(server_root_path, p_str, (size_t)name_length - (size_t)(p_str - server_name));

        if(server_root_path[name_length - (p_str - server_name) - 1] == '/')
            server_root_path[name_length - (p_str - server_name) - 1] = '\0';
        else
            server_root_path[name_length - (p_str - server_name)] = '\0';
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : DVBSI_GetServerDomainName
 *  Description   : Extract server domain name excluding the path from server name
 *
 *  Parameters    : server_name - Full Name of server including root path
 *                           Eg. oig.dbsvod:1340/SI/
 *                           server_domain_name - A fully qualified domain name
 *                           Eg. oig.dbsvod
 *  Changes       :
 *
 *  Returns        : OK or ERROR
 *
 ******************************************************************************/
STATUS DVBSI_GetServerDomainName(UBYTE *server_name, UBYTE *server_domain_name)
{
    STATUS status = OK;
    UBYTE *p_str, *copy_str;

    if(server_name && server_domain_name)
    {
        p_str = server_name;
        copy_str = server_domain_name;

        while((*p_str) && (*p_str != ':') && (*p_str != '/'))
        {
            *copy_str++ = *p_str++;
        }
        *copy_str = '\0';
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : Initialise
 *  Description   : This function initialises the data server structure
 *
 *  Parameters    : DATA_SERVER *self   -   pointer to self.
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS Initialise(DATA_SERVER *self)
{
    STATUS status = ERROR;
    USHORT i;
    UBYTE err = OS_NO_ERR;

#ifndef DISABLE_TRECK_DNS_CLIENT
    InitOCTDNSHandles();
#endif /*DISABLE_TRECK_DNS_CLIENT*/

    if(self->sem == NULL)
    {
        self->sem = OSSemCreate(0);
    }
    else
    {
        OSSemPend(self->sem, 10, &err);
    }

    if(err == OS_NO_ERR)
    {
        self->active_server = 0;

        for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
        {
            if(self->servers[i].tag != NULL)
            {
                CMIMemoryRelease(&self->servers[i].tag);
                self->servers[i].tag = NULL;
            }

            self->servers[i].group    = 0;
            self->servers[i].port     = 0;
            self->servers[i].timeout  = 0;
            self->servers[i].retries  = 0;
            self->servers[i].protocol = 0;
            self->servers[i].state = OCT_SERVER_NOT_CONFIGURED;
            self->servers[i].last_access_time.mjd  = 0;
            self->servers[i].last_access_time.mutc = 0;
        }

        status = OK;
    }

    OSSemPost(self->sem);

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : SetServer
 *  Description   : This function sets the server name by parsing the p_name
 *                : buffer.  The host name is then saved as a ULONG, and the
 *                : path as a CMI string.
 *
 *  Parameters    : DATA_SERVER *self   -   pointer to self.
 *                : UBYTE protocol      -   transfer protocol
 *                : ULONG timeout       -   transfer timeout
 *                : ULONG retries       -   transfer retries
 *                : UBYTE *p_name       -   buffer containing server name
 *                : USHORT name_length  -   length of p_name buffer
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SetServer(DATA_SERVER *self, UBYTE protocol, ULONG timeout, ULONG retries, UBYTE *p_name, USHORT name_length)
{
    USHORT i;
    UBYTE *p_server_name;
    UBYTE *p_str = NULL;
    UBYTE *p_name_temp = NULL;
#ifndef NORTH_AMERICAN_CABLE
      UBYTE group_name[MAX_DOMAIN_NAME_LENGTH];
#endif

    for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
    {
        if(self->servers[i].state == OCT_SERVER_NOT_CONFIGURED)
        {
            self->servers[i].protocol = protocol;
            self->servers[i].timeout  = timeout;
            self->servers[i].retries  = retries;

            if(self->servers[i].tag)
            {
                CMIMemoryRelease(&self->servers[i].tag);
            }

            if(CMIMemoryRequest(&self->servers[i].tag, 0, name_length + 1) == OK)
            {
                if(CMIMemoryLock(self->servers[i].tag, (void**)&p_server_name) != OK)
                {
                    CMIMemoryRelease(&self->servers[i].tag);
                }
                else
                {
#ifdef NORTH_AMERICAN_CABLE
                    /* find the path on the tftp server */
                    p_str = (UBYTE*)strchr((char*)p_name, '/');

                    if((p_str) && (p_str == p_name))
                    {
                        p_str++;
                        p_str = (UBYTE*)strchr((char*)p_name, '/');
                    }

                    if(p_str)
                    {
                        p_str++;

                        memcpy(p_server_name, p_str, (size_t)name_length - (size_t)(p_str - p_name));
                        p_server_name[name_length - (p_str - p_name)] = '\0';
                    }

                    /* now lets find the group number */
                    if(p_name[0] == '/')
                    {
                        p_str = &p_name[1];
                    }
                    else
                    {
                        p_str = p_name;
                    }

                    self->servers[i].group = ntohl(inet_aton((char*)p_str));

#else  /* Support for domain name strings in OCT */

                   /* p_name contains the server name as in OCT */
                    p_str = p_name;

                    memcpy(p_server_name, p_str, (size_t)name_length - (size_t)(p_str - p_name));
                    p_server_name[name_length - (p_str - p_name)] = '\0';

                    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SetServer", "Server Name String from OCT is %s", p_server_name));

                    p_str = p_server_name;

                    /* check if protocol field is present */
                    if( *p_str != '/')
                    {
                        /* Check for the protocol field :eg - http */
                        p_name_temp = (UBYTE*)strchr((char *)p_str,':');

                        /* extract the server name */
                        if( p_name_temp && (strchr((char *)p_name_temp+1,':')))
                        {
                            p_str = &((UBYTE *)strchr((char *)p_str,':'))[3];
                        }
                    }
                    else
                    {
                        p_str += 2;
                    }

                    memset(group_name,0,MAX_DOMAIN_NAME_LENGTH);

#endif
                    /* Store the port */
                    p_str = (UBYTE*)strchr((char*)p_name, ':');

                    if(p_str == NULL)
                    {
                        self->servers[i].port = TFTP_PORT;
                    }
                    else
                    {
                        p_str++;
                        self->servers[i].port = (USHORT)atoi((char*)p_str);
                    }

                    /* initialising with all F's */
                    /* resolving name done in http context */
                    self->servers[i].group = 0xFFFFFFFF;
                    self->servers[i].state = OCT_SERVER_OK;
                    self->servers[i].last_accessed = FALSE;
                    CMIMemoryUnlock(self->servers[i].tag);

                }
            }
            break;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : GetServer
 *  Description   : This function gets the parameters associated with a particular
 *                : server.
 *
 *  Parameters    : DATA_SERVER *self   -   pointer to self.
 *                : UBYTE instance      -   instance of server
 *
 *  Changes       : SERVER_CONFIG *server_config - server configuration
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS GetServer(DATA_SERVER *self,
                        UBYTE instance,
                        SERVER_CONFIG *server_config)
{
    STATUS status = ERROR;
    UBYTE  *p_name;


    if ((instance < MAX_REDUNDANT_SERVERS) &&
        (self->servers[instance].state != OCT_SERVER_NOT_CONFIGURED))
    {
        if((self->class->Access)(self, OCT_DBM_TIMEOUT) == OK)
        {
            server_config->group    = self->servers[instance].group;
            server_config->port     = self->servers[instance].port;
            server_config->protocol = self->servers[instance].protocol;
            server_config->timeout  = self->servers[instance].timeout;
            server_config->retries  = self->servers[instance].retries;
            server_config->state    = self->servers[instance].state;
            server_config->last_access_time = self->servers[instance].last_access_time;

            if(CMIMemoryLock(self->servers[instance].tag, (void**)&p_name) == OK)
            {
                strncpy((char *)server_config->path, (char *)p_name, MAX_PATH_LENGTH);
                server_config->path[MAX_PATH_LENGTH-1] = '\0';

                CMIMemoryUnlock(self->servers[instance].tag);

                status = OK;
            }

            self->class->Release(self);

        }
    }

    return status;

}


/*******************************************************************************
 *
 *  Function Name : GetDataFile
 *  Description   : This function will determine which server from the server
 *                : list to attempt to use, if all servers are down it will
 *                : force a test of each.  If all servers are still down the
 *                : function will return an erorr, otherwise the function will
 *                : attempt to retrieve the file from the server switching on
 *                : the specified protocol.
 *
 *  Parameters    : DATA_SERVER *self   -   pointer to self.
 *                : UBYTE *name
 *                : BOOLEAN binary_file -   type of transfer
 *                : UBYTE *p_data       -   pointer to area to receive file into
 *                : USHORT *data_length  -  IN  - length of receive buffer
 *                                          OUT - amount of data received
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS GetDataFile(DATA_SERVER *self, UBYTE *name, BOOLEAN binary_file, UBYTE *p_data, USHORT *data_length)
{
    STATUS status = ON_DEMAND_SERVERS_NOT_AVAILABLE;
    USHORT entry_server = 0xFFFF;
    UBYTE i;

    if(name == NULL)
    {
        status = INVALID_FILENAME;
    }
    else if ((p_data == NULL) || (*data_length == 0))
    {
        status = RETURN_BUFFER_NOT_VALID;
    }
    else
    {
        /*
         * increment the request count for each server, if
         * the count reaches the maximum then ping if the
         * server is down
         */

        for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
        {
            if(self->servers[i].state == OCT_SERVER_OK &&
            self->servers[i].protocol == OIG_SERVER_PROTOCOL)
            {
                status = OK;
            }
            else if(self->servers[i].state == OCT_SERVER_DOWN &&
            self->servers[i].protocol == OIG_SERVER_PROTOCOL)
            {
                self->servers[i].request_count++;

                if((self->servers[i].request_count >= MAX_REQUESTS_BETWEEN_RECOVERY) ||
                   (self->servers[i].request_count == 1))
                {
                    /*
                     * the count will go to two rather than
                     * one on the first call, no great problem
                     */
                    self->servers[i].request_count++;

                    /*
                     * ping the active server if it is down
                     * after a number of requests from the EPG
                     */
                    OSQEasyPost(NULL,
                                0,
                                HTT_EV_QUEUE,
                                OSGetTaskID(),
                                HTT_TASK,
                                OOB_SI_EV_PING_REQUEST);
                }
            }
        }

        /* if all servers are down then ping immediately, to minimise the time needed
         * to detect recovery.
         */

        if (status == ON_DEMAND_SERVERS_NOT_AVAILABLE)
        {
            OSQEasyPost(NULL,
                        0,
                        HTT_EV_QUEUE,
                        OSGetTaskID(),
                        HTT_TASK,
                        OOB_SI_EV_PING_REQUEST);
        }

        if(status == OK)
        {
            /* reset the status before we go into the while loop */
            status = NOT_OK;
        }
        while((status != ON_DEMAND_SERVERS_NOT_AVAILABLE) &&
              (status != OK))
        {
            /*
             * if this is the first time round the round robin
             * loop remember the active server number
             */
            if(entry_server == 0xFFFF)
            {
                entry_server = self->active_server;
            }
            if(self->servers[self->active_server].state == OCT_SERVER_OK &&
            self->servers[self->active_server].protocol == OIG_SERVER_PROTOCOL)
            {
                /* we have the server to request from */
#ifndef ENABLE_IP_MPF_SUPPORT
                tfTftpSetTimeout((int)self->servers[self->active_server].timeout,
                                 (int)self->servers[self->active_server].retries);
#else
                //TODO: Need to analyze the TFTP support availability as part of libcurl.
#endif /* ENABLE_IP_MPF_SUPPORT */
                OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetDataFile", "tfTftpSetTimeout = %d",(int)self->servers[self->active_server].timeout));

                /* update last access time */
                GetLocalNdsCurrentTime(&self->servers[self->active_server].last_access_time);
                switch(self->servers[self->active_server].protocol)
                {
                    case TFTP: /* OIG protocol */
                        status = TFTPGetDataFile(&self->servers[self->active_server],
                                                 name,
                                                 binary_file,
                                                 p_data,
                                                 data_length);
                        OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetDataFile", "TFTPGetDataFile - ret = %d", status));
                        break;
                    case FTP:
                        status = FEATURE_NOT_SUPPORTED;
                        break;
                    case HTTP:
                        status = FEATURE_NOT_SUPPORTED;
                        break;
                    default:
                        status = FEATURE_NOT_SUPPORTED;
                        break;
                }

                if(status == TFTP_REQUEST_ERROR)
                {
                    self->servers[self->active_server].state = OCT_SERVER_DOWN;
                }
            }

            self->active_server++;
            if(self->active_server >= MAX_REDUNDANT_SERVERS)
            {
                self->active_server = 0;
            }

            /* don't bother with this check if the request worked */
            if(status != OK)
            {
                /*
                 * break if we have tried all of the servers in the list,
                 * or if the TFTP request on the server was invalid,
                 * as it will also be invalid on the other servers too.
                 */
                if((self->active_server == entry_server) ||
                   (status == TFTP_BAD_REQUEST))
                {
                    status = ON_DEMAND_SERVERS_NOT_AVAILABLE;
                }
            }
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : TFTPGetDataFile
 *  Description   : This function will return the length of the server name
 *                : stored in this object.
 *
 *  Parameters    : DATA_SERVER *self   -   pointer to self.
 *                : UBYTE *name         -   NULL terminated string,
 *                :                         name of file to get
 *                : BOOLEAN binary_file -   transfer type flag
 *                :                         TRUE = binary, FALSE = text
 *                : UBYTE *p_data       -   buffer to receive file
 *                : USHORT *data_length  -  IN  - length of receive buffer
 *                                          OUT - amount of data received
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TFTPGetDataFile(SI_SERVER *server, UBYTE *name, BOOLEAN binary_file, UBYTE *p_data, USHORT *data_length)
{
    UBYTE *p_server_name;
    char *p_full_filename;
    int server_response;
    STATUS status = MEMORY_REQUEST_ERROR;
#ifndef NORTH_AMERICAN_CABLE
    UBYTE p_root_path[MAX_DOMAIN_NAME_LENGTH/2],
          p_domain_name[MAX_DOMAIN_NAME_LENGTH];
    PFHOSTENT host_entry;
#endif

    struct sockaddr_in remote_addr;

    if(server->tag == NULL)
    {
        status = ON_DEMAND_SERVER_NOT_SET;
    }
    else
    {
        if(CMIMemoryLock(server->tag, (void**)&p_server_name) == OK)
        {
            if((p_full_filename = APIPseudoMalloc(strlen((char *)p_server_name) + strlen((char *)name) + 2)) != NULL)
            {
                status = OK;

                /*p_full_filename[0] = STRING_TERMINATOR;*/

#ifdef NORTH_AMERICAN_CABLE
                sprintf(p_full_filename, "%s/%s", (char *)p_server_name, (char *)name);
#else
                DVBSI_GetServerRootPath(p_server_name, p_root_path);

                sprintf(p_full_filename, "%s/%s", (char *)p_root_path, (char *)name);
#endif

                remote_addr.sin_family = AF_INET;
                remote_addr.sin_port = htons(server->port);
                /*remote_addr.sin_port = htons(TFTP_PORT);*/

#ifdef NORTH_AMERICAN_CABLE
                remote_addr.sin_addr = htonl(server->group);
#else
                DVBSI_GetServerDomainName(p_server_name, p_domain_name);

                host_entry = gethostbyname((PFCHAR)p_domain_name);

                if(host_entry != NULL)
                {
                    remote_addr.sin_addr = host_entry->ip_addr.s_un.s_addr;
                }
                else
                {
                    status = NOT_OK;
                }

#endif
                /* OOBSISVR_DEBUG_TS("ExtendedTftpGet+\n");*/
                if(status != NOT_OK)
                {
#ifndef ENABLE_IP_MPF_SUPPORT
                    server_response = ExtendedTftpGet(p_full_filename,
                                                     (PSOCKADDR)&remote_addr,
                                                     (char *)p_data,
                                                     *data_length,
                                                     (binary_file?TM_TYPE_BINARY:TM_TYPE_ASCII),
                                                     TM_BLOCKING_ON,
                                                     NDS_TRECK_TFTP_ALLOW_NO_ACK);
#else
                    //TODO: Need to analyze the TFTP support availability as part of libcurl.
#endif /* ENABLE_IP_MPF_SUPPORT */

                    OCT_NQ_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TFTPGetDataFile", "ExtendedTftpGet, server_response %d",server_response));

                    /*
                     * TFTP_PROTOCOL_ERROR == (-7)
                     *
                     * no interface file at the moment!
                     */
                    /*Alex J YES VOD OVER IP 26/11/2005*/
                    /*Changed this condition check, so that if a request fails because of the the fact that the OIG couldn't retrieve
                       any events for the request the succeeding requests should not fail.  */
                    if(server_response ==
#ifdef NORTH_AMERICAN_CABLE
                    TFTP_PROTOCOL_ERROR
#else
                    TFTP_ERROR
#endif
                    )
                    {
                        /* the request could not be serviced by the server */
                        status = TFTP_BAD_REQUEST;
                    }
                    else if((server_response <= 0) ||
                            (server_response > MAX_ON_DEMAND_SI_RESPONSE_SIZE))
                    {
                    /* OOBSISVR_DEBUG_TS("ExtendedTftpGet--\n");*/
                        status = TFTP_REQUEST_ERROR;
                    }
                    else
                    {
                        /* server response contains number of bytes received */
                        *data_length = server_response;
                    }
                }
                APIPseudoFree(p_full_filename);
            }
            CMIMemoryUnlock(server->tag);
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetDataServer
 *  Description   : This function will lock the object for access only by
 *                : the current task.  We will only pend for the object for
 *                : 0.1 of a second as we cannot afford to hold up the
 *                : Database Manager
 *
 *  Parameters    : DATA_SERVER *self   -   pointer to self.
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS Access(DATA_SERVER *self, UBYTE timeout)
{
    UBYTE err;

    OSSemPend(self->sem, timeout, &err);
    return(err);
}

/*******************************************************************************
 *
 *  Function Name : ReleaseDataServer
 *  Description   : This function will release the object for others to use.
 *
 *  Parameters    : DATA_SERVER *self   -   pointer to self.
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void Release(DATA_SERVER *self)
{
    OSSemPost(self->sem);
}

/*******************************************************************************
 *
 *  Function Name : PingServers
 *  Description   : Pings servers to see if they are active again.
 *
 *  Parameters    : DATA_SERVER *self   -   pointer to self.
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS PingServers(DATA_SERVER *self)
{
    UBYTE *p_data = NULL;
    UBYTE *p_response = NULL;
    USHORT response_size;
    STATUS status = OK;
    USHORT i;

    for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
    {
        if(self->servers[i].state == OCT_SERVER_DOWN)
        {
            status = NOT_OK;
        }
    }

    if((status != OK) &&
       ((p_data = APIPseudoMalloc(IS_ALIVE_RESPONSE_SIZE)) != NULL) &&
       ((p_response = APIPseudoMalloc(IS_ALIVE_RESPONSE_SIZE)) != NULL))
    {
        for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
        {
            if((*oct_server.class->Access)(&oct_server, 0) == OK)
            {
                if(self->servers[i].state == OCT_SERVER_DOWN)
                {
#ifndef ENABLE_IP_MPF_SUPPORT
                    tfTftpSetTimeout((int)self->servers[i].timeout,
                                     (int)self->servers[i].retries);
#else
                    //TODO: Need to analyze the TFTP support availability as part of libcurl.
#endif /* ENABLE_IP_MPF_SUPPORT */

                    switch(self->servers[i].protocol)
                    {
                    case TFTP:

                        /* clear any previous responses */
                        memset(p_data, 0, IS_ALIVE_RESPONSE_SIZE);
                        memset(p_response, 0, IS_ALIVE_RESPONSE_SIZE);

                        response_size = IS_ALIVE_RESPONSE_SIZE;
                        status = TFTPGetDataFile(&self->servers[i],
                                                 (UBYTE *)IS_ALIVE_REQUEST_FILENAME,
                                                 TRUE, /* TM_TYPE_BINARY - Gives warnings */
                                                 p_data,
                                                 &response_size);

                        if(status == OK)
                        {
                            if((p_data[IS_ALIVE_OFFSET_TO_STATUS] & 0x03) != 0x02)
                            {
                                status = ERROR;
                            }
                            else
                            {
                                self->servers[i].state = OCT_SERVER_OK;
                            }
                        }

                        /* we've tried pinging this server so reset request count */
                        self->servers[i].request_count = 0;

                        break;
                    case FTP:
                        status = FEATURE_NOT_SUPPORTED;
                        break;
                    case HTTP:
                        status = FEATURE_NOT_SUPPORTED;
                        break;
                    default:
                        status = FEATURE_NOT_SUPPORTED;
                        break;

                    }
                }

                (*oct_server.class->Release)(&oct_server);

                OSTimeDly(DELAY_500_MS);

            } /* end if Access was successful */
        }
        APIPseudoFree(p_data);
        APIPseudoFree(p_response);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : DVBSI_UpdateServerAccessInfo
 *  Description   : Called by other modules to set server access time and status
 *
 *  Parameters    : UBYTE protocol -   Informs whether OIG or PAS or CAMCFORK or SRM
 *                  SERVER_ACCESS_INFO update_type - Indicates to update time
 *                                                      or status
 *                  void *server_status - pointer to server status
 *                  void *server_addr
 *
 *  Changes       :
 *
 *  Returns       : none
 *
 ******************************************************************************/
void DVBSI_UpdateServerAccessInfo(UBYTE protocol, OCT_SERVER_ACCESS_INFO update_type, void *server_status, void *server_addr)
{
    UBYTE instance;
    SERVER_CONFIG temp_serv_config;
    struct sockaddr_in *temp_servaddr = NULL;
    OCT_SERVER_STATE *temp_serv_status = (OCT_SERVER_STATE *)server_status;
    USHORT status = NOT_OK;

    for(instance = 0; instance < MAX_REDUNDANT_SERVERS; instance++)
    {
        status = oct_server.class->GetServer(&oct_server, instance, &temp_serv_config);
        if((temp_serv_config.protocol == protocol) && (OK == status))
        {
/*lint -e616*/   
            switch(protocol)
            {
                case OQTP_SERVER_PROTOCOL:
                    if(server_addr != NULL)
                    {
                        temp_servaddr = (struct sockaddr_in *)server_addr;
                        oct_server.servers[instance].last_accessed = FALSE;
                        if(temp_servaddr->sin_addr == temp_serv_config.group)
                        {
                            oct_server.servers[instance].last_accessed = TRUE;
                        }
                    }

                case SCGW_SERVER_PROTOCOL:
                case PASFE_SERVER_PROTOCOL:
                case SRM_SERVER_PROTOCOL:
                    if(oct_server.servers[instance].last_accessed == TRUE)
                    {
                        if(update_type == OCT_SERVER_STATUS)
                        {
                            oct_server.servers[instance].state = *temp_serv_status;
                        }
                        else
                        {
                            (void)GetUtcNdsCurrentTime(&(oct_server.servers[instance].last_access_time));
                        }
                    }
                break;

                default:
                break;
            }

/*lint +e616*/   

        }
    }

}

/*******************************************************************************
 *
 *  Function Name : DVBSI_UpdateActiveServerInstance
 *  Description   : Called by other modules to set server last used flag
 *
 *  Parameters    : USHORT act_ser_ins -  Instance of the last OCT server
                                          type used
 *                  USHORT protocol   -   The type of server
 *
 *  Changes       :
 *
 *  Returns       : none
 *
 ******************************************************************************/
void DVBSI_UpdateActiveServerInstance(UBYTE act_ser_ins, USHORT protocol)
{
    UBYTE instance;

    /* To check the index whether it is within the range */
    if(act_ser_ins < MAX_REDUNDANT_SERVERS)
    {
        for(instance = 0; instance < MAX_REDUNDANT_SERVERS; instance++)
        {
            if(protocol == oct_server.servers[instance].protocol)
            {
                if(instance != act_ser_ins)
                {
                    oct_server.servers[act_ser_ins].last_accessed = FALSE;
                }
                else
                {
                    oct_server.servers[act_ser_ins].last_accessed = TRUE;
                }
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : ResolveOCTDNSNames
 *  Description   : Uses Treck dns or linux dns to resolve host names
 *                   depending on DISABLE_TRECK_DNS_CLIENT
 *  Parameters    : UBYTE* fqdn[in] - fully qualified domain name
 *                  ULONG handle[in]- unique handle
 *
 *  Changes       :
 *
 *  Returns       : UTIL_DNS_NOT_OK on fail and UTIL_DNS_OK on success
 *
 ******************************************************************************/
static ASYNC_DNS_STATUS ResolveOCTDNSNames(UBYTE* fqdn , ULONG handle)
{
    ASYNC_DNS_STATUS dns_reslv_status = UTIL_DNS_NOT_OK;

#ifdef DISABLE_TRECK_DNS_CLIENT
/*use linux*/
{
    struct hostent *host_entry = NULL;

    host_entry = gethostbyname((BYTE*)fqdn);

    if(host_entry != NULL)
    {
        if(host_entry->h_addrtype == AF_INET)
        {
            OCTDNSCallback(UTIL_DNS_OK,handle , &host_entry);
            dns_reslv_status = UTIL_DNS_OK;
        }
    }
}
#else
/*use treck*/
    ASYNC_DNS_QUERY async_dns_query = {NULL,INVALID_DNS_HANDLE};
    MAP_ASYNC_DNS_HANDLES* oct_dns_map = NULL;
    
    async_dns_query.dns_resp_callback = (DNS_RESP_CB)OCTDNSCallback;     

    if(0 == gethostbynameAsync((BYTE *)fqdn, &async_dns_query))
    {
        oct_dns_map = GetFreeOCTDNSMap();

        if(oct_dns_map != NULL) /* CQ 991409 */
        {
            oct_dns_map->oct_handle = handle;
            oct_dns_map->async_dns_handle = async_dns_query.dns_handle;
        
            dns_reslv_status = UTIL_DNS_OK;
        }
    }
#endif /*DISABLE_TRECK_DNS_CLIENT*/

    return dns_reslv_status;
}

/* CQ989672-HEP Implementation */
/*******************************************************************************
 *
 *  Function Name : CORE_GetSecureGatewayAddr
 *  Description   : gets the secure gateway address details from OCT table
 *
 *  Parameters    :info_available   flag indicates the info available or not
                     SGWAddr        secure gateway address info
 *  Changes       : info_available
                     SGWAddr
 *  Returns       : None
 *
 ******************************************************************************/

void CORE_GetSecureGatewayAddr(BOOLEAN *info_available, UBYTE *SGWAddr)
{
    UBYTE server_instance = 0;
    SERVER_CONFIG server_config;

    if((NULL != info_available) && (NULL != SGWAddr))
    {
        *info_available = FALSE;

        while((DVBSI_GetServerConfig(server_instance, &server_config) == OK)&&(server_instance < MAX_REDUNDANT_SERVERS))
        {
            if((server_config.path[0] != '\0') && (server_config.protocol == SCGW_SERVER_PROTOCOL))
            {
                if(MAX_SERVER_PATH_LENGTH >= strlen((char *)server_config.path))
                {
                     *info_available = TRUE;
                     memcpy((void *)SGWAddr, (const void *)server_config.path, strlen((char *)server_config.path));
                     SGWAddr[strlen((char *)server_config.path)] = '\0';
                }
                else
                {
                    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORE_GetSecureGatewayAddr","Insufficient memory is allocated for SGWAddr"));
                }
                break;
            }
            server_instance++;
        }

#ifndef ENABLE_IP_MPF_SUPPORT
        if(FALSE == *info_available)
        /* Though these code can be placed under HEP FD, these are kept under CMDC FD since we do not have HEP FD */
        {
            /* If SGW address is not available in OCT or OCT is not available, get SGW from server_list set by APISetProvisionInformation*/
            if(OK != GetSGWAddrFromServerList(SGWAddr))
            {
                HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORE_GetSecureGatewayAddr","Getting SGW address from ServerList failed"));
            }
            else
            {
                *info_available = TRUE;
            }
        }
#else
        //TODO: Use NCM interfaces for provisioning info.
#endif /* ENABLE_IP_MPF_SUPPORT */
    }
    else
    {
        HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORE_GetSecureGatewayAddr","Invalid parameters SGWAddr:%u info_available:%u", SGWAddr, info_available));
    }
}

#else
static const char dummy=0; /* ST20 compiler doesn't like empty files */
#endif /* OCT_USED */

