/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 3.1
*  Task/Module Name    :  cable modem diagnostics
*  File Name           :  cmdiags.c
*  Author              :  Jeremy Samways
*
*  Description         :  Cable modem diagnostics functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:58:44  $
*
******************************************************************************/

#ifdef SNMP_USED
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdicable.h"
#include "device.h"
#include "hdicable.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "ip_util.h"
#include "rtc.h"
#include "in_modem.h"
#include "coretask.h"
#include "svmdiags.h"
#include "ipevent.h"
#ifdef NORTH_AMERICAN_CABLE
#include "oobfilt.h"
#include "oobsisvr.h"
#endif
#include "coredbg.h"

/* Intramodule includes */
#include "trapi.h"
#include "trmib2.h"
#include "trconcpt.h"
#include "trintapi.h"
#include "cmdiags.h"
#include "nwtype.h"
#include "nwapi.h"

#define DOCSIS_QAM256 4
#define CMTS_MAC_SIZE 6
#define CMTS_MAC_STRING_LEN 20
#define LOOPBACK_PLUS_ONE_REAL_IF 2
#define REAL_IF    2
#ifdef REMOTE_PANORAMA
#define CLOCK_TICKS_PER_SEC     (100UL)
#endif /* REMOTE_PANORAMA */

/*
    DOCSIS downstream symbol rates  specified (and fixed!) by
    by the 'Radio frequency Interface Spec 1.1' page 46
*/
#define DOCSIS_DOWNSTREAM_64QAM_SYM_RATE  (5056)
#define DOCSIS_DOWNSTREAM_256QAM_SYM_RATE (5360)
#define US_DOCSIS_CHAN_WIDTH              (6000000)

#define EURO_DOCSIS_DOWNSTREAM_64QAM_SYM_RATE  (6952)
#define EURO_DOCSIS_DOWNSTREAM_256QAM_SYM_RATE (6952)
#define EURO_DOCSIS_CHAN_WIDTH                 (8000000)

STATUS GetOOBTableIndex(USHORT index, ULONG *address, USHORT *port, TABLE_TYPE *tabid, USHORT *pid);


static UBYTE cmtsMacAddress[CMTS_MAC_STRING_LEN];
static ULONG cmtsUCID = 0;
/* Indexes into the SNMP objects array */
enum VCID_index
{
    VCID_CMTS_mac,
    VCID_UCID
};

/* SNMP objects that can be queried from this function */
static OID_AND_SIZE vc_oids[] = {
        /* 0 */   { 14, { 1,3,6,1,2,1,10,127,1,1,2,1,1,4 } }, /* CMTS mac address        */
        /* 1 */   { 14, { 1,3,6,1,2,1,10,127,1,2,1,1,1,2 } }  /* UCID (router port #) */
};

/* Indexes into the SNMP objects array */
enum modem_info
{
    DS_ch_freq = 0,
    DS_qam_mode,
    DS_ch_width,
    DS_lock,
    DS_SNR,
    US_ch_freq,
    US_ch_width,
    US_tx_power,
    US_mod_profile,
    UCID,
    sysUpTime
};

    /* SNMP object Ids that will be queried in the cable modem */
static OID_AND_SIZE docsis_oids[] = {
        /* 0 */   { 14, { 1,3,6,1,2,1,10,127,1,1,1,1,2,3 } }, /* DS Channel freq.      */
        /* 1 */   { 14, { 1,3,6,1,2,1,10,127,1,1,1,1,4,3 } }, /* DS QAM mode           */
        /* 2 */   { 14, { 1,3,6,1,2,1,10,127,1,1,1,1,3,3 } }, /* DS channel width      */
        /* 3 */   { 14, { 1,3,6,1,2,1,10,127,1,2,2,1,1,2 } }, /* DS lock               */
        /* 4 */   { 14, { 1,3,6,1,2,1,10,127,1,1,4,1,5,3 } }, /* DS SNR                */

        /* 5 */   { 14, { 1,3,6,1,2,1,10,127,1,1,2,1,2,4 } }, /* US Channel freq.      */
        /* 6 */   { 14, { 1,3,6,1,2,1,10,127,1,1,2,1,3,4 } }, /* US Channel width      */
        /* 7 */   { 14, { 1,3,6,1,2,1,10,127,1,2,2,1,3,2 } }, /* US TX power           */
        /* 8 */   { 14, { 1,3,6,1,2,1,10,127,1,1,2,1,4,4 } }, /* US modulation profile */
        /* 9 */   { 14, { 1,3,6,1,2,1,10,127,1,1,2,1,1,4 } }, /* UCID (router port#)   */
        /*10 */   {  9, { 1,3,6,1,2,1, 1,  3,0 } }            /* sysUpTime               */
};

/* Indexes into the SNMP objects array */
enum NI_oid_index
{
    NICM_IP_address = 0,
    NICM_sub_net,
    NICM_config_file,
    NICM_DHCP_server,
    NICM_Ucast_out,
    NICM_Ucast_in,
    NICM_Mcast_out,
    NICM_Mcast_in,
    NICM_CMTS,
    NICM_Ip_Gateway
};

/* Enumeration for the values returned from the cable labs MIB */
typedef enum
{
    DOCSISDSQAM64 = 3,
    DOCSISDSQAM256 = 4
} DOCSISDSQAMMODES;


/* SNMP object Ids that can be queried in the cable modem by this function */
static OID_AND_SIZE NI_oid_list[] = {
                /* 0 */ { 10,  { 1,3,6,1,2,1,4,20,1,1 } }, /* CM IP address        */
                /* 1 */ { 10,  { 1,3,6,1,2,1,4,20,1,3 } }, /* CM sub network mask  */
                /* 2 */ { 11,  { 1,3,6,1,2,1,69,1,4,5,0 } },          /* CM config file       */
                /* 3 */ { 11,  { 1,3,6,1,2,1,69,1,4,2,0 } },         /* CM DHCP server       */
                /* 4 */ { 11,  { 1,3,6,1,2,1,2,2,1,17,2 } },         /* CM UCast out         */
                /* 5 */ { 11,  { 1,3,6,1,2,1,2,2,1,11,2 } },         /* CM UCast in          */
                /* 6 */ { 11,  { 1,3,6,1,2,1,2,2,1,18,2 } },         /* CM MCast out         */
                /* 7 */ { 11,  { 1,3,6,1,2,1,2,2,1,12,2 } },         /* CM MCast in          */
                /* 8 */ { 14,  { 1,3,6,1,2,1,10,127,1,2,1,1,1,2 } }, /* CMTS mac address     */
                /* 9 */ { 11, {1,3,6,1,2,1,4,22,1,3,2}}              /* CM gate way ip */
};


/*******************************************************************************
 *
 *  Function Name : IPDiagnosticsHandler
 *  Description   : Called by the service monitor diagnostics in response to an
 *                  SNMP query or APIGetDiagnostics(), COREGetDiagnostics() call
 *                    The handler functions are called in series until a handler is
 *                  found that is able to return the data.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *
 *  Changes       : diagnostic_parameter    - A union to return the data
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS IPDiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;
/*
  These are edge cases handled by netdiags.c and networkwrapper in
  CDI boxes hence we dont need to handle them here
*/
#ifdef NORTH_AMERICAN_CABLE

    switch (diagnostic_type)
    {
        case STB_IP_ADDRESS:
        GetIpAddress(diagnostic_parameter);
        diag_ret_status = HANDLED_OK;
        break;

        case STB_MAC_ADDRESS:
        GetMacAddress(diagnostic_parameter);
        diag_ret_status = HANDLED_OK;
        break;

        case DOCSIS_CM_STATUS:
        GetCMStatus(diagnostic_parameter);
        diag_ret_status = HANDLED_OK;
        break;

        case DOCSIS_MAC_ADDRESS :
        GetCMacAddress(diagnostic_parameter);
        diag_ret_status = HANDLED_OK;
        break;

        case EXTERNAL_MAC_ADDRESS :
        GetExtMacAddress(diagnostic_parameter);
        diag_ret_status = HANDLED_OK;
        break;

        default:
        break;
  }
#endif

  return diag_ret_status;
}


/*******************************************************************************
 *
 *  Function Name : LocalInfoDiagHandler
 *  Description   : Called by the service monitor diagnostics in response to an
 *                  SNMP query or APIGetDiagnostics(), COREGetDiagnostics() call
 *                    The handler functions are called in series until a handler is
 *                  found that is able to return the data.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *
 *  Changes       : diagnostic_parameter    - A union to return the data
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS LocalInfoDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;
    ttSnmpTrapParms        entryPtr;
    ttUserBtEntryPtr    boot_entry;

#if (!defined(CDI) || defined(TRECK_DHCP_CLIENT_CDI))

    ttUserInterface     ethernet_if_handle;

    ethernet_if_handle = (ttUserInterface)GetEthernetIfHandle();
     switch (diagnostic_type)
    {
        case LI_OOB_NMS_TABLE :
        {
            if(tfDisplayTrapEntry(&entryPtr, diagnostic_parameter->ipTable.instance) == TM_SNMPAPI_NOERROR)
            {
                diagnostic_parameter->ipTable.ip_address.type = IPV4_ADDRESS_TYPE;
                diagnostic_parameter->ipTable.ip_address.address.IPv4_Address = entryPtr.stpDestIp;
                diag_ret_status = HANDLED_OK;
            }
        }
        break;

        case LI_OOB_NMS_ADDR_COUNT :
        {
            if(ethernet_if_handle != NULL)
            {
                boot_entry = tfConfGetBootEntry(ethernet_if_handle, 0);
                if(boot_entry != (ttUserBtEntryPtr)0)
                {
                    diagnostic_parameter->nms_addr_count = boot_entry->btuSnmpTrapNo;
                    diag_ret_status = HANDLED_OK;
                }
                else
                {
                    TRECK_MSG((CORE_SEVERITY_NONE,
						       INS_FILE_LINE,
						       "LocalInfoDiagHandler",
						       "error LI_OOB_NMS_ADDR_COUNT unable to get boot entry"));
                    diag_ret_status = HANDLED_ERROR;
                }

            }
        }
        break;

        default :
        break;
    }

#else
/*These are managed by apiprov.c now is it required here ??*/
#ifdef NORTH_AMERICAN_CABLE
    ttUserInterface        cmIf;
    int                 instance;
    SERVER_CONFIG        server_config;

    switch (diagnostic_type)
    {
        case LI_VOD_NODE_GROUP_ID :
        {
            cmIf = GetIfHandle();
            if(cmIf != NULL)
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    memcpy(diagnostic_parameter->vod_node_group_id, boot_entry->btuNodeGroupId, 6);
                    diag_ret_status = HANDLED_OK;
                }
            }
        }
        break;

        case LI_REGION_ID :
        {
            cmIf = GetIfHandle();
            if(cmIf != NULL)
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    diagnostic_parameter->region_id = boot_entry->btuRegionId;
                    diag_ret_status = HANDLED_OK;
                }
            }
        }
        break;

        case LI_LEP_ID :
        {
            /* Not for phase 1 rcn */
            /* TODO */
        }
        break;

        case LI_OOB_ADDR_TABLE :
        {

            if(GetOOBTableIndex(diagnostic_parameter->oobAddrTable.instance,
                                &diagnostic_parameter->oobAddrTable.ip_address,
                                &diagnostic_parameter->oobAddrTable.port,
                                (TABLE_TYPE *)&diagnostic_parameter->oobAddrTable.table_id,
                                &diagnostic_parameter->oobAddrTable.pid) == OK)
            {
                diag_ret_status = HANDLED_OK;
            }
        }
        break;

        case LI_OOB_EMM_TABLE :
        {
            /* TODO */
            if(DBMAN_GetOobEmmConfig(diagnostic_parameter->oobEmmTable.instance,
                                    &diagnostic_parameter->oobEmmTable.ip_address,
                                    &diagnostic_parameter->oobEmmTable.port) == OK)
            {
                diag_ret_status = HANDLED_OK;
            }

        }
        break;

        case LI_OOB_OIG_TABLE :
        {
            if(DVBSI_GetServerConfig(diagnostic_parameter->oigTable.instance, &server_config) == OK)
            {
                diagnostic_parameter->oigTable.ip_address = server_config.group;
                diagnostic_parameter->oigTable.status     = server_config.state + 1;
                memcpy(&diagnostic_parameter->oigTable.last_access,
                       &server_config.last_access_time, sizeof(NDS_TIME));
                diag_ret_status = HANDLED_OK;
            }
        }
        break;

        case LI_OOB_NMS_TABLE :
        {
            if(tfDisplayTrapEntry(&entryPtr, diagnostic_parameter->ipTable.instance) == TM_SNMPAPI_NOERROR)
            {
                diagnostic_parameter->ipTable.ip_address = entryPtr.stpDestIp;
                diag_ret_status = HANDLED_OK;
            }
        }
        break;

        case LI_FIPS_CODE_TABLE :
        {
            cmIf = GetIfHandle();
            if(cmIf != NULL)
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    instance = diagnostic_parameter->fips_code.instance;
                    if(instance < boot_entry->btuNumFIPSCodes)
                    {
                        memcpy(diagnostic_parameter->fips_code.fips_code, &boot_entry->btuFipsCodeList[instance*FIPS_CODE_SIZE], FIPS_CODE_SIZE);
                        diag_ret_status = HANDLED_OK;
                    }
                }
            }
        }
        break;

        default :
        break;
    }
#else /*NORTH_AMERICAN_CABLE*/

    ttUserInterface     ethernet_if_handle;

    ethernet_if_handle = (ttUserInterface)GetEthernetIfHandle();
     switch (diagnostic_type)
    {
        case LI_OOB_NMS_TABLE :
        {
            if(tfDisplayTrapEntry(&entryPtr, diagnostic_parameter->ipTable.instance) == TM_SNMPAPI_NOERROR)
            {
                diagnostic_parameter->ipTable.ip_address.type = IPV4_ADDRESS_TYPE;
                diagnostic_parameter->ipTable.ip_address.address.IPv4_Address = entryPtr.stpDestIp;
            }
            else
            {
                diagnostic_parameter->ipTable.ip_address.type = IPV4_ADDRESS_TYPE;
                diagnostic_parameter->ipTable.ip_address.address.IPv4_Address = 0;
            }
            diag_ret_status = HANDLED_OK;
        }
        break;

        case LI_OOB_NMS_ADDR_COUNT :
        {
            if(ethernet_if_handle != NULL)
            {
                boot_entry = tfConfGetBootEntry(ethernet_if_handle, 0);
                if(boot_entry != (ttUserBtEntryPtr)0)
                {
                    diagnostic_parameter->nms_addr_count = boot_entry->btuSnmpTrapNo;
                    diag_ret_status = HANDLED_OK;
                }
                else
                {
                    TRECK_MSG((CORE_SEVERITY_NONE,
						       INS_FILE_LINE,
						       "LocalInfoDiagHandler",
						       "error LI_OOB_NMS_ADDR_COUNT unable to get boot entry"));
                    diag_ret_status = HANDLED_ERROR;
                }

            }
        }
        break;

        default :
        break;
    }
#endif
#endif
    return(diag_ret_status);
}

/******************************************************************************
 *
 *  Function Name : RetrieveVendorClassIDInfo
 *
 *  Description   : This function acquires the CMTS MAC and upstream channel ID
 *                  via the SNMP maintenance address 192.168.100.1. This
 *                  information is then retrieved using the functions :
 *                        GetCmtsMAC()
 *                        GetCmtsUCID()
 *
 *
 *  Returns       : void
 *
 ******************************************************************************/
void RetrieveVendorClassIDInfo(void)
{
    UBYTE  *data;
    USHORT size;

    memset(cmtsMacAddress, 0, MAC_ADDR_SIZE);

    TRECK_MSG((CORE_SEVERITY_ENTRY,
                   INS_FILE_LINE,
                   "RetrieveVendorClassIDInfo",
                   "About to ask the cable modem for UCID & MAC "));

    if(GetCMSNMPIf(vc_oids[VCID_CMTS_mac].obj,
                   vc_oids[VCID_CMTS_mac].size, &data, &size) == OK)
    {
        if (size == 1)
        {
            cmtsUCID = data[0] ;
        }
        else if (size == 2)
        {
            cmtsUCID = (data[0] << 8) | data[1];
        }

         TRECK_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "RetrieveVendorClassIDInfo",
                    "acquired the UCID from the cable modem : %lu", cmtsUCID));
    }
    if(GetCMSNMPIf(vc_oids[VCID_UCID].obj,
                   vc_oids[VCID_UCID].size, &data, &size) == OK)
    {
        sprintf(cmtsMacAddress, "%02x:%02x:%02x:%02x:%02x:%02x",
                        data[0],
                        data[1],
                        data[2],
                        data[3],
                        data[4],
                        data[5]);
        TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "RetrieveVendorClassIDInfo",
                   "RetrieveVendorClassIDInfo : MAC Address : %s", cmtsMacAddress));
    }
}

/******************************************************************************
 *
 *  Function Name : GetCmtsMAC
 *
 *  Description   : Called by the dhcp code so it can insert the MAC address
 *                  of the CMTS into the DHCP discover packet in the vendor
 *                  class ID option
 *
 *
 *  Returns       : void
 *
 ******************************************************************************/
UBYTE *GetCmtsMAC(void)
{
    return(cmtsMacAddress);
}
/******************************************************************************
 *
 *  Function Name : GetCmtsUCID
 *
 *  Description   : Called by the dhcp code so it can insert the MAC address
 *                  of the CMTS into the DHCP discover packet in the vendor
 *                  class ID option
 *
 *
 *  Returns       : void
 *
 ******************************************************************************/
ULONG GetCmtsUCID(void)
{
    return(cmtsUCID);
}


/******************************************************************************
 *
 *  Function Name : GetOOBTableIndex
 *
 *  Description   : Get an instance from the OOB address table
 *
 *  Inputs          : index
 *  Outputs       : address, port#, id & PID
 *
 *  Returns       : OK if the instance exists
 *
 ******************************************************************************/


#ifdef NORTH_AMERICAN_CABLE

STATUS GetOOBTableIndex(USHORT index, ULONG *address, USHORT *port, TABLE_TYPE *tabid, USHORT *pid)
{
    USHORT i = 0, found = 0;
    UBYTE group_instance = 0, table_instance = 0;
    STATUS status = ERROR;

    while(i  <= index)
    {
        status = DBMAN_GetOobSiConfig(group_instance,
                                table_instance,
                                address,
                                port,
                                tabid,
                                pid);
        if(status != OK)
        {
            status = ERROR;
            /* Empty list so break */
            if(table_instance == 0 && group_instance == 0)
            {
                break;
            }

            group_instance++;
            table_instance = 0;
            /* Make sure we break at the end of the list
               because the last attempt failed and this attempt failed. */
            if(found == 0)
            {
                break;
            }
            found = 0;
        }
        else
        {
            i++;
            table_instance++;
            status = OK;
            found = 1;
        }
    }

    return(status);
}


#endif
/*******************************************************************************
 *
 *  Function Name : DocsisInfoDiagHandler
 *  Description   : Called by the service monitor diagnostics in response to an
 *                  SNMP query or APIGetDiagnostics(), COREGetDiagnostics() call
 *                    The handler functions are called in series until a handler is
 *                  found that is able to return the data.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *
 *  Changes       : diagnostic_parameter    - A union to return the data
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS DocsisInfoDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;
    UBYTE  *data;
    USHORT  size;
    ULONG   qam, status, chan_width;
    ULONG  *count;
    int     len;

    do
    {

        if(FALSE == IsCableModemConfigured())
        {
            break;
        }

        /* Mapping to the enum in the docsis dev mib */
        enum modem_status
        {
            MS_other = 1,
             MS_notReady,
             MS_notSynchronized,
             MS_phySynchronized,
             MS_usParametersAcquired,
             MS_rangingComplete,
             MS_ipComplete,
             MS_todEstablished,
             MS_securityEstablished,
             MS_paramTransferComplete,
             MS_registrationComplete,
             MS_operational,
             MS_accessDenied
        };

        switch (diagnostic_type)
        {
            case DOCSIS_DS_CHANNEL_FREQ :
            {
                if(GetCMSNMPIf(docsis_oids[DS_ch_freq].obj,
                               docsis_oids[DS_ch_freq].size, &data, &size) == OK)
                {
                    /* conversion in units of tenths of Kilo Hertz */
                    diagnostic_parameter->cable_ts_frequency = ((ULONG)getSNMPLong(data, size))/100;
                }
                else
                {
                    TRECK_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "DocsisInfoDiagnosticsHandler",
                              "Error Unable to get frequency"));
                }
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_DS_QAM_MODE :
            {
                if(GetCMSNMPIf(docsis_oids[DS_qam_mode].obj,
                               docsis_oids[DS_qam_mode].size, &data, &size) == OK)
                {
                    diagnostic_parameter->cable_qam_modulation_mode = (UBYTE)getSNMPLong(data, size);
                }
                else
                {
                    diagnostic_parameter->cable_qam_modulation_mode = 0;
                }

                /* Convert Cable labs enumeration into core enum */
                if(diagnostic_parameter->cable_qam_modulation_mode == DOCSISDSQAM256)
                {
                    diagnostic_parameter->cable_qam_modulation_mode = DVB_QAM256;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_DS_SYMBOL_RATE :
            {
                if(OK == GetCMSNMPIf(docsis_oids[DS_ch_width].obj,
                               docsis_oids[DS_ch_width].size, &data, &size))
                {
                    chan_width = diagnostic_parameter->cable_symbol_rate = (ULONG)getSNMPLong(data, size);
                    if(OK != GetCMSNMPIf(docsis_oids[DS_qam_mode].obj,
                                   docsis_oids[DS_qam_mode].size, &data, &size))
                    {
                        break;
                    }
                    qam = getSNMPLong(data, size);
                    switch (chan_width)
                    {
                        case US_DOCSIS_CHAN_WIDTH:
                        {
                            if(qam == DOCSIS_QAM256)
                            {
                                diagnostic_parameter->cable_symbol_rate = DOCSIS_DOWNSTREAM_256QAM_SYM_RATE;
                            }
                            else
                            {
                                diagnostic_parameter->cable_symbol_rate = DOCSIS_DOWNSTREAM_64QAM_SYM_RATE;
                            }
                        }
                        break;

                        case EURO_DOCSIS_CHAN_WIDTH:
                        {
                            if(qam == DOCSIS_QAM256)
                            {
                                diagnostic_parameter->cable_symbol_rate = EURO_DOCSIS_DOWNSTREAM_256QAM_SYM_RATE;
                            }
                            else
                            {
                                diagnostic_parameter->cable_symbol_rate = EURO_DOCSIS_DOWNSTREAM_64QAM_SYM_RATE;
                            }
                        }
                        break;

                        default:
                        break;
                     }
                     /* conversion in units of tenths of Kilo symbols per second  */
                     diagnostic_parameter->cable_symbol_rate *= 10;
                }
                else
                {
                    diagnostic_parameter->cable_symbol_rate = 0;
                }
                   diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_DS_PACKET_SYNC :
            case DOCSIS_DS_SIGNAL_LOCK :
            {
                if(OK != GetCMSNMPIf(docsis_oids[DS_lock].obj,
                               docsis_oids[DS_lock].size, &data, &size))
                {
                    break;
                }

                status = (ULONG)getSNMPLong(data, size);
                switch(status)
                {
                    case MS_rangingComplete :
                    case MS_ipComplete :
                    case MS_todEstablished :
                    case MS_securityEstablished :
                    case MS_paramTransferComplete :
                    case MS_registrationComplete :
                    {
                        diagnostic_parameter->lock_status = REGISTERING;
                    }
                    break;

                    case MS_operational :
                    {
                        diagnostic_parameter->lock_status = REGISTERED;
                    }
                    break;

                    case MS_other :
                    case MS_accessDenied :
                    case MS_notReady :
                    case MS_notSynchronized :
                    case MS_phySynchronized :
                    case MS_usParametersAcquired :
                    default :
                    {
                        diagnostic_parameter->lock_status = RANGING;
                    }
                    break;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_DS_SNR :
            {
                if(GetCMSNMPIf(docsis_oids[DS_SNR].obj,
                               docsis_oids[DS_SNR].size, &data, &size) == OK)
                {
                    diagnostic_parameter->power_DBMv = (USHORT)getSNMPLong(data, size);
                }
                else
                {
                    diagnostic_parameter->power_DBMv = 0;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;

            /* DOCSIS upstream info */
            case DOCSIS_US_CHANNEL_FREQ :
            {
                if(GetCMSNMPIf(docsis_oids[US_ch_freq].obj,
                               docsis_oids[US_ch_freq].size, &data, &size) == OK)
                {
                    /* conversion in units of tenths of Kilo Hertz */
                    diagnostic_parameter->cable_ts_frequency = ((ULONG)getSNMPLong(data, size))/100;
                }
                else
                {
                    diagnostic_parameter->cable_ts_frequency = 0;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_US_SYMBOL_RATE :
            {
                if(GetCMSNMPIf(docsis_oids[US_ch_width].obj,
                               docsis_oids[US_ch_width].size, &data, &size) == OK)
                {
                    diagnostic_parameter->cable_symbol_rate = getSNMPLong(data, size);
                    /* See table 4-3 in the DOCSIS RF spec */
                    diagnostic_parameter->cable_symbol_rate = (((diagnostic_parameter->cable_symbol_rate * 100) / 125) / 1000);
                }
                else
                {
                    diagnostic_parameter->cable_symbol_rate = 0;
                }
                /* conversion in units of tenths of Kilo symbols per second  */
                diagnostic_parameter->cable_symbol_rate *= 10;
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_US_TX_POWER :
            {
                if(GetCMSNMPIf(docsis_oids[US_tx_power].obj,
                               docsis_oids[US_tx_power].size, &data, &size) == OK)
                {
                    diagnostic_parameter->power_DBMv = (USHORT)getSNMPLong(data, size);
                }
                else
                {
                    diagnostic_parameter->power_DBMv = 0;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_US_MODULATION_PROFILE :
            {
                if(GetCMSNMPIf(docsis_oids[US_mod_profile].obj,
                               docsis_oids[US_mod_profile].size, &data, &size) == OK)
                {
                    diagnostic_parameter->cable_modulation_profile = getSNMPLong(data, size);
                }
                else
                {
                    diagnostic_parameter->cable_modulation_profile = 0;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_US_UCID :
            {
                if(GetCMSNMPIf(docsis_oids[UCID].obj,
                               docsis_oids[UCID].size, &data, &size) == OK)
                {
                    diagnostic_parameter->ucid = getSNMPLong(data, size);
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;
/*
    For cdi boxes docsis modem is reconized as eth1 and this
    diagnosis is made from netdiags.c using iphelper library
*/
#ifdef NORTH_AMERICAN_CABLE
            case DOCSIS_IP_DNS_SERVER :
            {
                GetDNSAddress(diagnostic_parameter);
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_IP_DHCP_SERVER :
            {
                GetDHCPAddress(diagnostic_parameter);
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_IP_DEFAULT_GW :
            {
               GetDefaultGW(diagnostic_parameter);
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_IP_SUBNET_MASK :
            {
                GetNetMask(diagnostic_parameter);
                diag_ret_status = HANDLED_OK;
            }
            break;

            case DOCSIS_IP_UNI_TX_COUNT :
            {
                if(GetIfHandle() != NULL)
                {
                    if(tfGetNumberIfs() >= LOOPBACK_PLUS_ONE_REAL_IF)
                    {
                        count = (ULONG *)tfIfGroupInfoGet (LOOPBACK_PLUS_ONE_REAL_IF,
                                                           TM_MIB_IFOUTUCASTPKTS,
                                                           &len);
                        if(count != NULL)
                        {
                            diagnostic_parameter->packet_counter = *count;
                            diag_ret_status = HANDLED_OK;
                        }
                    }
                }
            }
            break;

            case DOCSIS_IP_UNI_RX_COUNT :
            {
                if(GetIfHandle() != NULL)
                {
                    if(tfGetNumberIfs() >= LOOPBACK_PLUS_ONE_REAL_IF)
                    {
                        count = (ULONG *)tfIfGroupInfoGet (LOOPBACK_PLUS_ONE_REAL_IF,
                                                       TM_MIB_IFINUCASTPKTS,
                                                       &len);
                        if(count != NULL)
                        {
                            diagnostic_parameter->packet_counter = *count;
                            diag_ret_status = HANDLED_OK;
                        }
                    }
                }
            }
            break;
#endif

            case DOCSIS_IP_SYS_UPTIME :
            {
                if(GetCMSNMPIf(docsis_oids[sysUpTime].obj,
                               docsis_oids[sysUpTime].size, &data, &size) == OK)
                {
                    diagnostic_parameter->sys_up_time = getSNMPLong(data, size);
                }
                else
                {
                    diagnostic_parameter->sys_up_time = 0;
                }
                diag_ret_status = HANDLED_OK;
            }
            break;
            default:
            break;
        }
    }while(FALSE);
    return (diag_ret_status);
}

/*******************************************************************************
 *
 *  Function Name : NetworkInfoDiagHandler
 *  Description   : Called by the service monitor diagnostics in response to an
 *                  SNMP query or APIGetDiagnostics(), COREGetDiagnostics() call
 *                    The handler functions are called in series until a handler is
 *                  found that is able to return the data.
 *
 *  Parameters    : diagnostic_type - The diagnostics data required
 *
 *  Changes       : diagnostic_parameter    - A union to return the data
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS NetworkInfoDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
     DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;
    ttUserInterface        cmIf;
    ttUserBtEntryPtr    boot_entry;
    ttIgmpEntryPtr        igmpEntryPtr;
    ttDeviceEntryPtr    devEntryPtr;
    int                    length_ptr;
    USHORT                loop;
    long               *counter;
    UBYTE  *data;
    USHORT size;
    NW_IFACE_NAME  *xnet_ifName_lan = (NW_IFACE_NAME *)XNET_IFNAME_LAN;
    NW_MEDIA_SETTINGS cm_lanport_setting;
    NW_UINT32_T cm_lanport_carrier = NW_MEDIA_CARRIER_OFF;
    NW_STATUS nw_status = NWS_NOT_OK;

    TRECK_MSG((CORE_SEVERITY_ENTRY,
                   INS_FILE_LINE,
                   "NetworkInfoDiagHandler",
                   "NetworkInfoDiagHandler entry"));

    do
    {
        if(FALSE == IsCableModemConfigured())
        {
            break;
        }

/*
    These are edge cases for CDI boxes needs to be handled
    by netdiags.c using iphelper in case of boxes which doesnt
    use dhcp client in middleware. For Boxes using TRECK_DHCP_CLIENT_CDI
    these are handled by ethdiags.c
*/
#ifdef NORTH_AMERICAN_CABLE
        /* These diagnostics are from the Core IP stack not the cable modem */

        cmIf = GetIfHandle();
        if(NULL == cmIf)
        {
            break;
        }

        switch (diagnostic_type)
        {
            /* These diagnostics are from the Core IP stack not the cable modem */
            case STB_NI_IP_ADDRESS :
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    diagnostic_parameter->ip_address = boot_entry->btuYiaddr;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_SUB_NET_MASK :
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    diagnostic_parameter->ip_address = boot_entry->btuNetMask;
                    diag_ret_status = HANDLED_OK;
                }

            }
            break;

            case STB_NI_DEFAULT_GATEWAY :
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    diagnostic_parameter->ip_address = boot_entry->btuDefRouter;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_DNS_SERVER_TABLE :
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    if(diagnostic_parameter->ipTable.instance == 0)
                    {
                        diagnostic_parameter->ipTable.ip_address = boot_entry->btuDns1ServerIpAddress;
                        diag_ret_status = HANDLED_OK;
                    }
                    else if(diagnostic_parameter->ipTable.instance == 1)
                    {
                        diagnostic_parameter->ipTable.ip_address = boot_entry->btuDns2ServerIpAddress;
                        diag_ret_status = HANDLED_OK;
                    }
                }
            }
            break;

            case STB_NI_DHCP_SERVER :
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    diagnostic_parameter->ip_address = boot_entry->btuDhcpServerId;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_UNI_TX_COUNT :
            {
                counter = tfIfGroupInfoGet(LOOPBACK_PLUS_ONE_REAL_IF, TM_MIB_IFOUTUCASTPKTS, &length_ptr);
                if(counter != NULL)
                {
                    diagnostic_parameter->packet_counter = *counter;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_UNI_RX_COUNT :
            {
                counter = tfIfGroupInfoGet(LOOPBACK_PLUS_ONE_REAL_IF, TM_MIB_IFINUCASTPKTS, &length_ptr);
                if(counter != NULL)
                {
                    diagnostic_parameter->packet_counter = *counter;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_MCAST_TX_COUNT :
            {
                counter = tfIfGroupInfoGet(LOOPBACK_PLUS_ONE_REAL_IF, TM_MIB_IFOUTNUCASTPKTS, &length_ptr);
                if(counter != NULL)
                {
                    diagnostic_parameter->packet_counter = *counter;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_MCAST_RX_COUNT :
            {
                counter = tfIfGroupInfoGet(LOOPBACK_PLUS_ONE_REAL_IF, TM_MIB_IFINNUCASTPKTS, &length_ptr);
                if(counter != NULL)
                {
                    diagnostic_parameter->packet_counter = *counter;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_NI_MCAST_TABLE :
            {
                devEntryPtr = (ttDeviceEntryPtr)cmIf;
                loop = 0;
                igmpEntryPtr = devEntryPtr->devIgmpPtr;
                while (igmpEntryPtr != NULL)
                {
                    if(loop == diagnostic_parameter->ipTable.instance)
                    {
                        diagnostic_parameter->ipTable.ip_address = igmpEntryPtr->igmpHostGroup;
                        diag_ret_status = HANDLED_OK;
                        break;
                    }
                    igmpEntryPtr = igmpEntryPtr->igmpNextPtr;
                    loop++;
                }
            }
            break;

            case STB_CM_DEFAULT_GATEWAY :
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    memcpy(&diagnostic_parameter->ip_address, &boot_entry->btuDefRouter, sizeof(ULONG));
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

#ifdef REMOTE_PANORAMA
            case STB_NI_LAN_UP_TIME :
            {
                boot_entry = tfConfGetBootEntry(cmIf, 0);

                if(boot_entry)
                {
                    diagnostic_parameter->lan_up_time_in_secs = (boot_entry->btuLanUpTime > 0 ) ? ((OSTimeGet() - boot_entry->btuLanUpTime)/CLOCK_TICKS_PER_SEC) : 0;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;
#endif /* REMOTE_PANORAMA */

            default :
            break;

        }
#endif
        switch (diagnostic_type)
        {
            case STB_NI_OOB_DATA_CHANNEL_TYPE :
            {
                diagnostic_parameter->channel_type = docsis;
                diag_ret_status = HANDLED_OK;
            }
            break;

            /* CM Network information - The following are all diagnostics from the cable modem
                                        not the Core Ip stack !*/
            case STB_CM_IP_ADDRESS :
            {
                if(GetNextCMSNMPIf(NI_oid_list[NICM_IP_address].obj,
                                   NI_oid_list[NICM_IP_address].size, &data, &size) == OK)
                {
                    memcpy(&diagnostic_parameter->ip_address.address.IPv4_Address, data, sizeof(ULONG));
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diag_ret_status = HANDLED_OK;
                }
                else
                {
                    TRECK_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "NetworkInfoDiagnosticsHandler",
                               "Error couldnt get the ip address from the snmp\n"));
                }
            }
            break;

            case STB_CM_SUB_NET_MASK :
            {
                if(GetNextCMSNMPIf(NI_oid_list[NICM_sub_net].obj, NI_oid_list[NICM_sub_net].size, &data, &size) == OK)
                {
                    memcpy(&diagnostic_parameter->ip_address.address.IPv4_Address, data, sizeof(ULONG));
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_DEFAULT_GATEWAY :
            {
#ifndef NORTH_AMERICAN_CABLE
                if(GetNextCMSNMPIf(NI_oid_list[NICM_Ip_Gateway].obj, NI_oid_list[NICM_Ip_Gateway].size, &data, &size) == OK)
                {
                    memcpy(&diagnostic_parameter->ip_address.address.IPv4_Address, data, sizeof(ULONG));
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diag_ret_status = HANDLED_OK;
                }
#endif
            }
            break;

            case STB_CM_CONFIG_FILE :
            {
                if(GetCMSNMPIf(NI_oid_list[NICM_config_file].obj,
                                   NI_oid_list[NICM_config_file].size, &data, &size) == OK)
                {
                    memcpy(&diagnostic_parameter->config_file_name, data, size);
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_DHCP_SERVER :
            {
                if(GetCMSNMPIf(NI_oid_list[NICM_DHCP_server].obj,
                                   NI_oid_list[NICM_DHCP_server].size, &data, &size) == OK)
                {
                    memcpy(&diagnostic_parameter->ip_address.address.IPv4_Address, data, sizeof(ULONG));
                    diagnostic_parameter->ip_address.type = IPV4_ADDRESS_TYPE;
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_UNI_TX_COUNT :
            {
                if(GetCMSNMPIf(NI_oid_list[NICM_Ucast_out].obj,
                                   NI_oid_list[NICM_Ucast_out].size, &data, &size) == OK)
                {
                    diagnostic_parameter->counter = getSNMPLong(data, size);
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_UNI_RX_COUNT :
            {
                if(GetCMSNMPIf(NI_oid_list[NICM_Ucast_in].obj,
                                   NI_oid_list[NICM_Ucast_in].size, &data, &size) == OK)
                {
                    diagnostic_parameter->counter = getSNMPLong(data, size);
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_MCAST_TX_COUNT :
            {
                if(GetCMSNMPIf(NI_oid_list[NICM_Mcast_out].obj,
                                   NI_oid_list[NICM_Mcast_out].size, &data, &size) == OK)
                {
                    diagnostic_parameter->counter = getSNMPLong(data, size);
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_MCAST_RX_COUNT :
            {
                if(GetCMSNMPIf(NI_oid_list[NICM_Mcast_in].obj,
                                   NI_oid_list[NICM_Mcast_in].size, &data, &size) == OK)
                {
                    diagnostic_parameter->counter = getSNMPLong(data, size);
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_CMTS_MAC_ADDRESS :
            {
                if(GetCMSNMPIf(NI_oid_list[NICM_CMTS].obj,
                                   NI_oid_list[NICM_CMTS].size, &data, &size) == OK)
                {
                    memcpy(&diagnostic_parameter->mac_address, data, CMTS_MAC_SIZE);
                    diag_ret_status = HANDLED_OK;
                }
            }
            break;

            case STB_CM_LANPORT_CONNECTION_STATUS :
            {


                nw_status = NWGetPhysicalMediaStatusEx(*xnet_ifName_lan, &cm_lanport_carrier, &cm_lanport_setting);
                TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NetworkInfoDiagHandler:STB_CM_LANPORT_CONNECTION_STATUS",
                    "NWGetPhysicalMediaStatusEx nw_status %d, %s, cm_lanport_carrier %d\n", nw_status, *xnet_ifName_lan, cm_lanport_carrier));

                if(nw_status == NWS_OK)
                {
                    if(cm_lanport_carrier == NW_MEDIA_CARRIER_DETECTED)
                    {
                        diagnostic_parameter->cm_lanport_connection_status = TRUE;
                    }
                    else
                    {
                        diagnostic_parameter->cm_lanport_connection_status = FALSE;
                    }
                    diag_ret_status = HANDLED_OK;
                }
                else
                {
                    diag_ret_status = HANDLED_ERROR;
                    TRECK_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "NetworkInfoDiagnosticsHandler", "STB_CM_LANPORT_CONNECTION_STATUS failed to get status\n"));
                }
            }
            break;

            /* Not supported yet - we don't do DSG yet ! */
            case STB_NI_TUNNEL_TABLE :
            default :
            break;

        }
    }while(FALSE);

    return(diag_ret_status);
}
#else
static int dummy_cmdiags = 65; /* To keep some compilers mouth shut and
                            make it happy by giving some piece of code to compile*/
#endif /*SNMP_USED*/
