/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   CORE - System
*  File Name            :   hostconfig.c
*  Author               :   Abdul Shukur
*  Originated           :   20/03/2008
*
*  Description          :   Host Configuration implemenatation
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  Mar 20, 2008     1.00        Abdul Shukur    Initial version
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apinvram.h"
#include "apixdbg.h"

#include "coresock.h"

#include "hostconf.h"
#include "coredbg.h"

#ifdef HOST_CONFIG_SUPPORTED

#define NVRAM_BASE_OFFSET               (0)

    /* Maximum Domain name length supported */
#define MAX_NAME_LENGTH                 (31)

    /* Maximum IP address length supported */
#define MAX_ADDRESS_LENGTH              (16)

    /* Maximum entries of hosts file is restricted to 10*/
#define MAX_LOOP_ENTRIES                (10)

    /* Name Resolution Table version Offset */
#define NR_TBL_VER_OFFSET               (2)

typedef struct _host_data
{
    UBYTE entry_number;
    UBYTE name_length;
    BYTE name[MAX_NAME_LENGTH];
    UBYTE address_length;
    BYTE address[MAX_ADDRESS_LENGTH];
}HOST_DATA;

typedef struct _action_data
{
    UBYTE total_length;
    USHORT table_version;
    UBYTE total_entries;
    HOST_DATA host_data[MAX_LOOP_ENTRIES];
}ACTION_DATA;

typedef struct _name_resolution_table
{
    UBYTE action_type;
    ACTION_DATA action_data;
}NAME_RESOLUTION_EMM_DATA;

typedef struct _ip_addr_name
{
    BYTE ip_address[MAX_ADDRESS_LENGTH];
    BYTE name[MAX_NAME_LENGTH];
}IP_ADDR_NAME;

typedef struct _nvram_hosts_data
{
    UBYTE in_use;
    UBYTE total_entries;
    USHORT table_version;
    IP_ADDR_NAME resolution_data[MAX_LOOP_ENTRIES];
    UBYTE chk_sum;
}NVRAM_HOSTS_DATA;


    /* Flag to check whether the NVRAM has valid entries or not */
static BOOLEAN f_valid_nr_entries = FALSE;

    /* Flag to check whether the table version is the latest one or not */
static USHORT f_nr_table_version = 0;

static NAME_RESOLUTION_EMM_DATA host_config_data;


static void InitNameResolutionTable(UBYTE *buffer);

static STATUS UpdateHostFileEntries(void);

static STATUS PersistHostsEntry(NVRAM_HOSTS_DATA *nvram_data);

static STATUS InitialiseNVRAMArea(void);

/*******************************************************************************
 *  Function Name : HandleNameResolutionEMM
 *  Description   : This function will handle the DATA TO IRD EMM
 *
 *  Parameters    : Input : UBYTE *data
 *                          LONG length
 *                  Output: None
 *  Changes       :
 *  Returns       : STATUS
.*                  OK - If HOSTS file and NVRAM updated with hosts entries
 *                       successfully
.*                  NOT_OK - If Not able to update the HOSTS file or NVRAM
 ******************************************************************************/
STATUS HandleNameResolutionEMM(UBYTE *data, LONG length)
{
    STATUS status = NOT_OK;
    USHORT table_version = 0;
    UBYTE  *buff = data + NR_TBL_VER_OFFSET;

    do
    {
        table_version = RetrieveShort(&buff);

        if ((TRUE == f_valid_nr_entries) &&
           (f_nr_table_version == table_version))
        {
            break;
        }

        InitNameResolutionTable(data);

        f_nr_table_version = host_config_data.action_data.table_version;

        status = UpdateHostFileEntries();

        if(status == OK)
        {
            f_valid_nr_entries = TRUE;
        }

    } while (FALSE);

    return status;
}

/*******************************************************************************
 *  Function Name : InitNameResolutionTable
 *  Description   : TThis function will fill up the NAME_RESOLUTION_EMM_DATA
.*                  structure from the payload data.
 *
 *  Parameters    : Input : UBYTE *payload
 *                  Output: None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void InitNameResolutionTable(UBYTE *buffer)
{
    UBYTE count;

    host_config_data.action_type = *(buffer++);
    host_config_data.action_data.total_length = *(buffer++);
    host_config_data.action_data.table_version = RetrieveShort(&buffer);
    host_config_data.action_data.total_entries = *(buffer++);

    for(count = 0;
       ((count < host_config_data.action_data.total_entries) &&
       (count < MAX_LOOP_ENTRIES)); count++)
    {
        host_config_data.action_data.host_data[count].entry_number = *(buffer++);

        host_config_data.action_data.host_data[count].name_length = *(buffer++);

        memcpy(host_config_data.action_data.host_data[count].name, buffer,
               host_config_data.action_data.host_data[count].name_length);

        buffer += host_config_data.action_data.host_data[count].name_length;

        host_config_data.action_data.host_data[count].address_length = *(buffer++);

        memcpy(host_config_data.action_data.host_data[count].address, buffer,
               host_config_data.action_data.host_data[count].address_length);

        buffer += host_config_data.action_data.host_data[count].address_length;
    }
    return;
}

/*******************************************************************************
 *  Function Name : UpdateHostFileEntries
 *  Description   : This function will parse the name resolution EMM
.*                  When the received version number is the latest one,
.*                  it updates the hosts file and NVRAM
 *
 *  Parameters    : Input : None
 *                  Output: None
 *  Changes       :
 *  Returns       : STATUS
.*                  OK - If HOSTS file and NVRAM updated with hosts entries
 *                       successfully
.*                  NOT_OK - If Not able to update the HOSTS file or NVRAM
 ******************************************************************************/
static STATUS UpdateHostFileEntries(void)
{

    STATUS status = NOT_OK;
    LONG length = 0;
    USHORT count;
    UBYTE checksum = 0, total_table_entries = 0;
    UBYTE *buff;
    static NVRAM_HOSTS_DATA persist_data;
    BYTE domain_name[MAX_NAME_LENGTH];
    BYTE ip_addr[MAX_ADDRESS_LENGTH];

    do
    {
        total_table_entries = host_config_data.action_data.total_entries;

        memset(&persist_data, 0, sizeof(persist_data));

#ifdef DISABLE_TRECK_DNS_CLIENT
/*
In case of Boxes which uses linux dns client we delete
all old entries evrytime we receive an emm so that
hostconf file has only the new entries as per current emm
*/

        NWDelAllHostsEntries();

#endif
        for (count = 0;
            ((count < total_table_entries) && (count < MAX_LOOP_ENTRIES));
             count++)
        {
            memset(domain_name,0,sizeof(domain_name));
            memset(ip_addr,0,sizeof(ip_addr));

            memcpy(ip_addr,
                   host_config_data.action_data.host_data[count].address,
                   host_config_data.action_data.host_data[count].address_length);

            memcpy(domain_name,
                   host_config_data.action_data.host_data[count].name,
                   host_config_data.action_data.host_data[count].name_length);

            /*sethostbyname is wrapped by sal for HDI and CDI */
            status = sethostbyname(domain_name,
                                   inet_aton(ip_addr));

            if(status != OK)
            {
                CORE_HOST_CONFIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                            "UpdateHostFileEntries",
                                            "sethostbyname returns status = %d", status));
                break;
            }
        }



        persist_data.in_use = 1;

        persist_data.table_version = host_config_data.action_data.table_version;

        persist_data.total_entries = total_table_entries;

        for (count = 0;
            (count < total_table_entries) && (count < MAX_LOOP_ENTRIES);
             count++)
        {

            memcpy(persist_data.resolution_data[count].ip_address,
                   host_config_data.action_data.host_data[count].address,
                   host_config_data.action_data.host_data[count].address_length);

            memcpy(persist_data.resolution_data[count].name,
                   host_config_data.action_data.host_data[count].name,
                   host_config_data.action_data.host_data[count].name_length);
        }

        length = sizeof(NVRAM_HOSTS_DATA);

        buff = &persist_data;

        while(length--)
        {
            checksum += *(buff++);
        }

            /* 2's complement of the sum of all other bytes*/
        persist_data.chk_sum = ~checksum + 1;

            /* Persist the entries into NVRAM */
        status = PersistHostsEntry(&persist_data);

        if(status != OK)
        {
            CORE_HOST_CONFIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateHostFileEntries",
                                    "PersistHostsEntry returns status = %d", status));
            break;
        }

    }while(FALSE);

    return status;
}

/*******************************************************************************
 *  Function Name : PersistHostsEntry
 *  Description   : This function will update the NVRAM when the new
.*                  EMM is received with aciton type NAME_RESOLUTION_EMM_DATA
.*                  and with latest version number. This will help in
.*                  updating the hosts(RAM) file at the
.*                  initialisation time from NVRAM.
 *
 *  Parameters    : Input : NVRAM_HOSTS_DATA *nvram_data
 *                  Output: None
 *  Changes       :
 *  Returns       : STATUS
.*                  OK - If HOSTS file is updated with hosts entries
 *                       successfully
.*                  NOT_OK - If Not able to update the HOSTS file because of
 *                  error in opening file, or any other reason.
 ******************************************************************************/
static STATUS PersistHostsEntry(NVRAM_HOSTS_DATA *nvram_data)
{
    STATUS status = NOT_OK;

    status = CORE_WriteNvram(HOST_CFG_AREA_NVRAM, NVRAM_BASE_OFFSET,
                             sizeof(NVRAM_HOSTS_DATA), nvram_data);

    return status;

}


/*******************************************************************************
 *  Function Name : InitialiseHostsEntry
 *  Description   : This function will update the HOSTS file with the
.*                  hosts_entries from the NVRAM at the time of initialisation
 *
 *  Parameters    : Input : None
 *                  Output: None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void InitialiseHostsEntry(void)
{
    STATUS status = NOT_OK;

    LONG  count, length;
    UBYTE chk_sum = 0;
    UBYTE *buff;
    static NVRAM_HOSTS_DATA init_hostcfg_nvram_data;

    do {

        status = InitialiseNVRAMArea();

        if(status != OK)
        {
            CORE_HOST_CONFIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InitialiseHostsEntry",
                                    "ERROR!!! Initialising NVRAM Status = %d", status));
            break;
        }

        memset(&init_hostcfg_nvram_data, 0, sizeof(init_hostcfg_nvram_data));

        status = CORE_ReadNvram(HOST_CFG_AREA_NVRAM, NVRAM_BASE_OFFSET,
                                sizeof(init_hostcfg_nvram_data),
                                &init_hostcfg_nvram_data);

        if(status != OK)
        {
            CORE_HOST_CONFIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InitialiseHostsEntry",
                                    "ERROR!!! Reading NVRAM Status = %d", status));
            break;
        }

        buff = &init_hostcfg_nvram_data;
        length = sizeof(init_hostcfg_nvram_data);

        while(length--)
        {
            chk_sum += *(buff++);
        }

        if(chk_sum)
        {
            CORE_HOST_CONFIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InitialiseHostsEntry",
                                 "ERROR!!! Checksum Failed chk_sum = %d", chk_sum));
            break;
        }

        if (init_hostcfg_nvram_data.in_use != 1)
        {
            CORE_HOST_CONFIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InitialiseHostsEntry",
                                 "Not in use"));

            CoreDebug("HCFG: Not in use");
            f_valid_nr_entries = FALSE;
            f_nr_table_version = 0;
            break;
        }

        f_valid_nr_entries = TRUE;
        f_nr_table_version = init_hostcfg_nvram_data.table_version;

        for (count = 0;
            ((count < init_hostcfg_nvram_data.total_entries) &&
            (count < MAX_LOOP_ENTRIES));
            count++)
        {

            /*sethostbyname is wrapped by sal for both cdi and hdi platforms*/
            sethostbyname(&init_hostcfg_nvram_data.resolution_data[count].name[0],
                          inet_aton(&init_hostcfg_nvram_data.resolution_data[count].ip_address[0]));
        }


    }while(FALSE);

    return;
}

/*******************************************************************************
 *  Function Name : InitialiseNVRAMArea
 *  Description   : This function will request for the NVRAM with the size
.*                  required at the time of initialisation
 *
 *  Parameters    : Input : None
 *                  Output: None
 *  Changes       :
 *  Returns       : STATUS
.*                  OK - If NVRAM area is initialised
.*                  NOT_OK - If Not
 ******************************************************************************/
static STATUS InitialiseNVRAMArea(void)
{
    STATUS status = OK;

    status = CORE_RequestNvram(HOST_CFG_AREA_NVRAM, sizeof(NVRAM_HOSTS_DATA));

    CORE_HOST_CONFIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InitialiseNVRAMArea",
                         "RequestNvram returns status = %d", status));

    return status;
}

#endif /* HOST_CONFIG_SUPPORTED */

