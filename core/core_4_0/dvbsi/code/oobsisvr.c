/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    DVBSI
*  File Name           :    OobSiSvr.c
*  Author              :    Chris Power
*  Creation Date       :    10/10/02
*
*  Description         :    This file contains the data_server class.
*                      :    This functionality is used to provide on-demand
*                      :    SI, by a generic data server.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:44:54  $
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "apisienq.h"
#include "ucos.h"
#include "socket.h"
#include "cmi_cmm.h"
#include "oobsisvr.h"
#include "oob_nq.h"
#include "coretask.h"
#include "apiofs.h"
#include "apirtc.h"
#include "rtc.h"
#include "httpcevt.h"

#define DEMAND_SI_ERROR                 (10)
#define INVALID_FILENAME                (DEMAND_SI_ERROR + 1)
#define ON_DEMAND_SERVER_NOT_SET        (DEMAND_SI_ERROR + 2)
#define RETURN_BUFFER_NOT_VALID         (DEMAND_SI_ERROR + 3)
#define MEMORY_REQUEST_ERROR            (DEMAND_SI_ERROR + 4)
#define ON_DEMAND_SERVERS_NOT_AVAILABLE (DEMAND_SI_ERROR + 5)
#define TFTP_REQUEST_ERROR              (DEMAND_SI_ERROR + 6)
#define TFTP_BAD_REQUEST                (DEMAND_SI_ERROR + 7)

#define TFTP_PORT                       (69)

#define MAX_REQUESTS_BETWEEN_RECOVERY   (26) /* must be less than 254 if using UBYTE! 255 is sentinal value */

/* must mach up with descriptor codings */
#define TFTP                            (1)
#define FTP                             (2)
#define HTTP                            (3)

/* OOB-SI (PI) Ping class methods */
#define IS_ALIVE_REQUEST_FILENAME       ("PIIA/QUJD") /* pre encoded request - "PIIA/ABC" */
#define IS_ALIVE_RESPONSE_SIZE          (9)/* encoded size */
#define IS_ALIVE_OFFSET_TO_STATUS       (3)

#define DELAY_500_MS (50)

static STATUS Initialise(DATA_SERVER *self);
static void SetServer(DATA_SERVER *self, UBYTE protocol, ULONG timeout, ULONG retries, UBYTE *p_name, USHORT name_length);
static STATUS GetServer(DATA_SERVER *self, UBYTE instance, SERVER_CONFIG *server_config);
static STATUS GetDataFile(DATA_SERVER *self, UBYTE *name, BOOLEAN binary_file, UBYTE *p_data, USHORT *data_length);
static STATUS PingServers(DATA_SERVER *self);
static STATUS Access(DATA_SERVER *self, UBYTE timeout);
static void Release(DATA_SERVER *self);

/* private and virtual functions */
static STATUS TFTPGetDataFile(SI_SERVER *server, UBYTE *name, BOOLEAN binary_file, UBYTE *p_data, USHORT *data_length);

const DATA_SERVER_CLASS oob_server_class =
{
    Initialise,
    SetServer,
    GetServer,
    GetDataFile,
    PingServers,
    Access,
    Release,
};

DATA_SERVER oob_server =
{
    &oob_server_class,
    NULL,
    {
        {NULL, 0, OOB_SI_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OOB_SI_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OOB_SI_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OOB_SI_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OOB_SI_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OOB_SI_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OOB_SI_SERVER_NOT_CONFIGURED, 0, 0},
        {NULL, 0, OOB_SI_SERVER_NOT_CONFIGURED, 0, 0}

    },
    0
};

#define TM_TYPE_BINARY  (2)
#define TM_TYPE_ASCII   (0)
#define TM_BLOCKING_ON   1

#define TFTP_PROTOCOL_ERROR (-7) /* TFTP_PROTOCOL_ERROR == TM_TFTP_PROTOCOL_ERROR == -7 */
extern int tfTftpSetTimeout(int timeout, int retry);
extern ULONG ExtendedTftpGet(char *filename, struct sockaddr *remote_addr, char *tftpbuf, ULONG bufsize, USHORT mode,ULONG blocking, UBYTE nds_flags);
extern unsigned int inet_aton(char *strPtr);
#define NDS_TRECK_TFTP_ALLOW_NO_ACK (0x01)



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
    return oob_server.class->GetServer(&oob_server, instance, server_config);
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
            self->servers[i].state = OOB_SI_SERVER_NOT_CONFIGURED;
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

    for(i = 0; i < MAX_REDUNDANT_SERVERS; i++)
    {
        if(self->servers[i].state == OOB_SI_SERVER_NOT_CONFIGURED)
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

                    /* and finaly find the port number */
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

                    if(self->servers[i].group != 0)
                    {
                        self->servers[i].state = OOB_SI_SERVER_OK;
                        CMIMemoryUnlock(self->servers[i].tag);
                    }
                    else
                    {
                        CMIMemoryRelease(&self->servers[i].tag);
                    }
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
        (self->servers[instance].state != OOB_SI_SERVER_NOT_CONFIGURED))
    {
        if((self->class->Access)(self, OOB_SI_DBM_TIMEOUT) == OK)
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
            if(self->servers[i].state == OOB_SI_SERVER_OK)
            {
                status = OK;
            }
            else if(self->servers[i].state == OOB_SI_SERVER_DOWN)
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

            if(self->servers[self->active_server].state == OOB_SI_SERVER_OK)
            {
                /* we have the server to request from */
                tfTftpSetTimeout((int)self->servers[self->active_server].timeout,
                                 (int)self->servers[self->active_server].retries);

                /* update last access time */
                GetLocalNdsCurrentTime(&self->servers[self->active_server].last_access_time);
                
                switch(self->servers[self->active_server].protocol)
                {
                    case TFTP:
                        status = TFTPGetDataFile(&self->servers[self->active_server],
                                                 name,
                                                 binary_file,
                                                 p_data,
                                                 data_length);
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
                    self->servers[self->active_server].state = OOB_SI_SERVER_DOWN;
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

                sprintf(p_full_filename, "%s/%s", (char *)p_server_name, (char *)name);

                remote_addr.sin_family = AF_INET;
                remote_addr.sin_port = htons(server->port);
                /*remote_addr.sin_port = htons(TFTP_PORT);*/

                remote_addr.sin_addr = htonl(server->group);

/*                OOBSISVR_DEBUG_TS("ExtendedTftpGet+\n");*/
                server_response = ExtendedTftpGet(p_full_filename,
                                                 (PSOCKADDR)&remote_addr,
                                                 (char *)p_data,
                                                 *data_length,
                                                 (binary_file?TM_TYPE_BINARY:TM_TYPE_ASCII),
                                                 TM_BLOCKING_ON,
                                                 NDS_TRECK_TFTP_ALLOW_NO_ACK);

                /*
                 * TFTP_PROTOCOL_ERROR == (-7)
                 *
                 * no interface file at the moment!
                 */
                if(server_response == TFTP_PROTOCOL_ERROR)
                {
                    /* the request could not be serviced by the server */
                    status = TFTP_BAD_REQUEST;
                }
                else if((server_response <= 0) ||
                        (server_response > MAX_ON_DEMAND_SI_RESPONSE_SIZE))
                {
/*                    OOBSISVR_DEBUG_TS("ExtendedTftpGet--\n");*/
                    status = TFTP_REQUEST_ERROR;
                }
                else
                {
                    /* server response contains number of bytes received */
                    *data_length = server_response;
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
        if(self->servers[i].state == OOB_SI_SERVER_DOWN)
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
            if((*oob_server.class->Access)(&oob_server, 0) == OK)
            {
                if(self->servers[i].state == OOB_SI_SERVER_DOWN)
                {
                    tfTftpSetTimeout((int)self->servers[i].timeout,
                                     (int)self->servers[i].retries);

                    switch(self->servers[i].protocol)
                    {
                    case TFTP:

                        /* clear any previous responses */
                        memset(p_data, 0, IS_ALIVE_RESPONSE_SIZE);
                        memset(p_response, 0, IS_ALIVE_RESPONSE_SIZE);

                        response_size = IS_ALIVE_RESPONSE_SIZE;
                        status = TFTPGetDataFile(&self->servers[i],
                                                 (UBYTE *)IS_ALIVE_REQUEST_FILENAME,
                                                 TM_TYPE_BINARY,
                                                 p_data,
                                                 &response_size);

                        if(status == OK)
                        {
                            USHORT response_len = IS_ALIVE_RESPONSE_SIZE;

                            if((p_data[IS_ALIVE_OFFSET_TO_STATUS] & 0x03) != 0x02)
                            {
                                status = ERROR;
                            }
                            else
                            {
                                self->servers[i].state = OOB_SI_SERVER_OK;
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

                (*oob_server.class->Release)(&oob_server);  

                OSTimeDly(DELAY_500_MS);

            } /* end if Access was successful */
        }
        APIPseudoFree(p_data);
        APIPseudoFree(p_response);
    }

    return(status);
}

