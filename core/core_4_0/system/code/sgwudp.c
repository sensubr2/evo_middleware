/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : system
*  File Name           : Sgwudp.c
*  Author              : Aravind.HT
*  Originated          :
*
*  Description         : This module is used whenever any Network Correspondence
*                        between a client(STB) and the Gateway has to be secured
*                        by using of Authenticate-Authentication mechanism
*                        Verifier is consulted for the purpose of calculating the
*                        the resposnse for the challenge issues by the Gateway.
*                        The process is initiated by the Gateway by first
*                        challenging a client request with a "nonce". The
*                        Secure Gateway Client then contacts the verifier to
*                        provide an appropriate response based on this "nonce",
*                        which is later sent back to the Gateway as the Authenitcation.
*                        This client is meant to be called by a client even in case of
*                        Authentication not being required by the Gateway, in which case,
*                        the request that was passed to this module is returned
*                        unmodified.
*                      :
*
******************************************************************************
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:     $$Author:   $$Date:   $
*
******************************************************************************/
#ifdef OQTP_SGW_USED
#include "type.h"       /* Using basic type defs    */
#include "ucos.h"       /* Using Semaphore          */
#include "socket.h"     /* Using struct sockaddr_in */
#include "apitype.h"
#include "sgwudp.h"

#include "n3t008.h"     /* These need to be replaced with the appropriate CASM equivalents */
#include "sgw_api.h"

#include "apixdbg.h"
#include "coredbg.h"    /* Using SGW_DBG_MSG        */

#include "apierror.h"
#include "diagerror.h"
#define INVALID_SGW_INFO_TABLE_INDEX (-1)

char sgw_message_tag[11] = "NDS_DIGEST";
SGW_CLIENT  sgw_info_table[SGW_MAX_NUM_CLIENTS];


/*********************************************************************************************
                            Function Prototypes
*********************************************************************************************/
static BOOLEAN IsAppendPacket(SHORT index);

static BOOLEAN IsClientLockedOut(SHORT index);

static void PrintAuthenticationHeader(USHORT index);

static void PrintAuthenticateHeader(UBYTE *sgw_pack);

static STATUS UpdateInfoTableServerLockOut(SHORT index);

static STATUS AppendAuthenticationHeader(UBYTE *sgw_pack,
                                         ULONG sgw_pack_len,
                                         UBYTE **pack,
                                         ULONG *pack_len,
                                         SHORT index);


static SGW_STATUS ProcessIncomingPacket(UBYTE *sgw_pack,
                                         ULONG sgw_pack_len,
                                         UBYTE **pack,
                                         ULONG *pack_len,
                                         SHORT index,
                                         struct sockaddr_in server_addr);


static SGW_STATUS ProcessOutgoingPacket(UBYTE *sgw_pack,
                                        ULONG sgw_pack_len,
                                        UBYTE **pack,
                                        ULONG *pack_len,
                                        SHORT index);

static SGW_STATUS ProcesSGWIncomingPacket(UBYTE *sgw_pack,
                                           ULONG sgw_pack_len,
                                           UBYTE **pack,
                                           ULONG *pack_len,
                                           SHORT index,
                                           struct sockaddr_in server_addr);

static SHORT FindSGWInfoTableIndex(struct sockaddr_in server_addr);

static USHORT ConvertAsciiToHex(UBYTE *str, UBYTE *hex,USHORT len);

static STATUS SGWInfoTableDelEntry(struct sockaddr_in server_addr);

static void ConvertHexToAscii(UBYTE *nonce_ver,UBYTE *nonce,USHORT len);

static SGW_STATUS FormSGWAuthenticationHeader(SHORT index, const UBYTE *nonce);

static SGW_STATUS UpdateInfoTable(SHORT *index_p, struct sockaddr_in server_addr, const UBYTE *nonce);


/*********************************************************************************************
 *
 *  Function Name : FindSGWInfoTableIndex
 *  Description   : Finds the index of the matching element in the sgw_info_table.
 *                  If no match is found, INVALID_SGW_INFO_TABLE_INDEX is returned.
 *
 *  Parameters    : IN: struct sockaddr_in server_addr.
 *
 *  Changes       :
 *  Returns       : SHORT index.
 *
 *********************************************************************************************/
static SHORT FindSGWInfoTableIndex(struct sockaddr_in server_addr)
{

    SHORT i = 0;
    SHORT index = INVALID_SGW_INFO_TABLE_INDEX;

    for(; i < SGW_MAX_NUM_CLIENTS; i++)
    {
        if((server_addr.sin_addr == sgw_info_table[i].server.sin_addr)
            && (server_addr.sin_port == sgw_info_table[i].server.sin_port))
        {
            index = i;
            SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FindSGWInfoTableIndex", "Sgwupd.c :\t FindSGWInfoTableIndex() found Index = %d", i));
            break;
        }
    }

    return (index);
}

/*********************************************************************************************
 *
 *  Function Name : SGWUdpInitialize
 *  Description   : Initializes the SGW-UDP module...creates the semaphore only once at
 *                  startup.
 *
 *  Parameters    :
 *  Changes       : Sgw_udp_sem declared in sgwudp.h
 *  Returns       : SGW_STATUS status.
 *
 *********************************************************************************************/

SGW_STATUS SGWUdpInitialize()
{
    SGW_STATUS status = SGW_NOT_OK;

    if(NULL == sgw_udp_sem)
    {
        SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SGWUdpInitialize()", "Initializing Semaphore For First Time"));
        sgw_udp_sem = OSSemCreate(1);   /* Creating with initial state as unlocked */
        status = SGW_OK;
    }

    return status;

}

/*********************************************************************************************
 *
 *  Function Name : SGWProcessIncomingPacket
 *  Description   : Processes the received packet.
 *                  Calls the internal function ProcessIncomingPacket() to do so.
 *
 *
 *  Parameters    : IN:  UBYTE *sgw_pack, ULONG sgw_pack_len, struct sockaddr_in server_addr.
 *                  OUT: UBYTE **pack, ULONG *pack_len.
 *  Changes       : UBYTE **pack, ULONG *pack_len
 *  Returns       : SGW_STATUS
 *
 *********************************************************************************************/
SGW_STATUS SGWProcessIncomingPacket(UBYTE *sgw_pack,
                                     ULONG sgw_pack_len,
                                     UBYTE **pack,
                                     ULONG *pack_len,
                                     struct sockaddr_in server_addr)
{
    UBYTE err = 0;
    SGW_STATUS status = SGW_NOT_OK;
    SHORT index = INVALID_SGW_INFO_TABLE_INDEX;

    if( NULL == sgw_pack || NULL == pack || sgw_pack_len < 0)
    {
        status = SGW_PARAM_NOT_OK;
    }
    else if(sgw_udp_sem != NULL)    /* First check if the semaphore is initialised or not */
    {

        OSSemPend(sgw_udp_sem, 0, &err);    /* Lock it   */

        index = FindSGWInfoTableIndex(server_addr);
        status = ProcessIncomingPacket(sgw_pack, sgw_pack_len, pack, pack_len, index, server_addr);

        OSSemPost(sgw_udp_sem);             /* Unlock it */
    }

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SGWProcessIncomingPacket()", " status = %d\n",status));

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : SGWProcessOutgoingPacket
 *  Description   : This processes all the outgoing packet for a client who calls this.
 *                  This calls the internal function ProcessOutgoingPacket() to do so.
 *
 *  Parameters    : IN :    UBYTE *sgw_pack, ULONG sgw_pack_len, struct sockaddr_in server_addr
 *                  OUT:    UBYTE **pack
 *                  IN/OUT: ULONG *pack_len
 *  Changes       : UBYTE **pack, ULONG *pack_len
 *  Returns       : SGW_STATUS
 *
 *  NOTE:-        : here the client is supposed to allocate MTU of memmory for th outgoing packet
 *                  by itself. The size of the packet has to be indicated by the pack_len param.
 *                  If this size is less than SGW_MAX_PACKET_SIZE, we return SGW_PARAM_NOT_OK.
 *
 *********************************************************************************************/
SGW_STATUS SGWProcessOutgoingPacket(UBYTE *sgw_pack,
                                    ULONG sgw_pack_len,
                                    UBYTE **pack,
                                    ULONG *pack_len,
                                    struct sockaddr_in dest_addr)
{
    UBYTE err = 0;
    SGW_STATUS status = SGW_NOT_OK;
    SHORT index = INVALID_SGW_INFO_TABLE_INDEX;

    if((NULL == sgw_pack) ||
       (NULL == pack) ||
       (sgw_pack_len < 0))
    {
       status = SGW_PARAM_NOT_OK;
    }
    else if(sgw_udp_sem != NULL)    /* First check if the semaphore is initialised or not */
    {
        OSSemPend(sgw_udp_sem, 0, &err);    /* Lock it   */

        index = FindSGWInfoTableIndex(dest_addr);
        status = ProcessOutgoingPacket(sgw_pack, sgw_pack_len, pack, pack_len, index);

        OSSemPost(sgw_udp_sem);             /* Unlock it */
    }

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SGWProcessOutgoingPacket()", "status = %d\n",status));

    return status;

}

/*********************************************************************************************
 *
 *  Function Name : AppendAuthenticationHeader
 *  Description   : This function is responsible for modifying the client-supplied payload
 *                  and to append the Authentication header to it. It consults the
 *                  sgw_info_table for this purpose.
 *
 *  Parameters    : IN : UBYTE *sgw_pack, ULONG sgw_pack_len, SHORT index
 *                  OUT: UBYTE **pack, ULONG *pack_len,
 *  Changes       : UBYTE **pack, ULONG *pack_len
 *  Returns       : STATUS (OK,NOT_OK)
 *
 *********************************************************************************************/
static STATUS AppendAuthenticationHeader(UBYTE *sgw_pack,
                                         ULONG sgw_pack_len,
                                         UBYTE **pack,
                                         ULONG *pack_len,
                                         SHORT index)
{
    USHORT header_len = 0;
    STATUS status = NOT_OK;

    SGW_AUTHENTICATION_HEADER *hdr_ptr;


    if(INVALID_SGW_INFO_TABLE_INDEX != index)
    {
        hdr_ptr = &(sgw_info_table[index].authentication_header);

        header_len = ntohs(*((USHORT *)&(hdr_ptr->header_length)));

        /* No space to put the header */
        if(header_len > (SGW_MAX_PACKET_SIZE - sgw_pack_len))
        {
            status = NOT_OK;
        }
        else
        {
            memmove( (sgw_pack + header_len), (sgw_pack), (sgw_pack_len));
            memcpy( (char *)sgw_pack, (const char *)&(sgw_info_table[index].authentication_header), header_len);

            *pack_len = (sgw_pack_len + header_len);

            *pack = sgw_pack;

            status = OK;
            SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AppendAuthenticationHeader", "Pack_len: %d,  HeaderLen = %d\n",sgw_pack_len, header_len));
            SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AppendAuthenticationHeader", "Finished Appending the Authentication Header-- HeaderLen = %d\n",*pack_len));
        }
    }

    return status;

}


/*********************************************************************************************
 *
 *  Function Name : UpdateInfoTable
 *  Description   : After successfully calculating the Username and Response by corresponding
 *                  with the Verifier using the "nonce", the sgw_info_table is updated to
 *                  contain a mapping of server information and the Authentication information
 *                  needed for that server. This Authentication information is appended to eah
 *                  packet. If a previous entry matching to this server exists, it is updated
 *                  with the new information else, a new entry corresponding to this server is
 *                  created and information is populated.
 *
 *  Parameters    : IN: SHORT index, const UBYTE *nonce
 *  Changes       : sgw_info_table entry.
 *  Returns       : STATUS(OK,NOT_OK)
 *
 *********************************************************************************************/
static SGW_STATUS UpdateInfoTable(SHORT *index_p, struct sockaddr_in server_addr, const UBYTE *nonce)
{

    SHORT i = 0;
    SHORT index = *index_p;
    BOOLEAN slot_found = FALSE;
    SGW_STATUS sgw_status = SGW_NOT_OK;

    /*Havent found a matching entry, so need to create one. Find an empty slot*/
    if(INVALID_SGW_INFO_TABLE_INDEX == index)
    {
        for(i = 0; i < SGW_MAX_NUM_CLIENTS; i++)
        {
            if((sgw_info_table[i].server.sin_addr == 0) &&
               (sgw_info_table[i].server.sin_port == 0))
            {
                /* now, pull down the server info that was earlier stored */
                /* See FindSGWInfoTableIndex() */
                memcpy((char *)&(sgw_info_table[i].server), (const char *)&server_addr, sizeof(struct sockaddr_in));
                slot_found = TRUE;
                *index_p = index = i;  /* Update the index that was used, it is no longer INVALID */
                break;
            }
        }
    }
    else if (index < SGW_MAX_NUM_CLIENTS)
    {
        slot_found = TRUE;
    }


    /*we have found a slot*/
    if(TRUE == slot_found)
    {
        sgw_info_table[index].lock_out = FALSE;

        sgw_status = FormSGWAuthenticationHeader(index, nonce);

        SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormSGWAuthenticationHeader()", "status = %d\n ",sgw_status));

        if(SGW_OK != sgw_status)
        {
            SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormSGWAuthenticationHeader()","status != OK\n "));
            /*Reset the info table, as there was some error*/
            /* we may need to reuse this slot the next time*/

            memset((void *)&(sgw_info_table[index]), 0, sizeof(SGW_CLIENT));
            sgw_info_table[index].authenticate = (BOOLEAN)FALSE;
            sgw_info_table[index].lock_out = (BOOLEAN)FALSE;
        }

        PrintAuthenticationHeader(index);

    }

    return sgw_status;

}

/*********************************************************************************************
 *
 *  Function Name : UpdateInfoTableServerLockOut
 *  Description   : This is used to update the sgw_info_table. A particular lock_out flag
 *                  corresponding to a particular server is set to TRUE reflecting that any
 *                  further attempts from this client to that particular server are not
 *                  allowed. This usually happens after a number of INVALID attempts at
 *                  authnetication.
 *
 *  Parameters    : IN : SHORT index
 *  Changes       : sgw_info_table entry (lock out flag)
 *  Returns       : STATUS(OK,NOT_OK)
 *
 *********************************************************************************************/
static STATUS UpdateInfoTableServerLockOut(SHORT index)
{

    STATUS status = NOT_OK;

    if(INVALID_SGW_INFO_TABLE_INDEX != index)
    {
        sgw_info_table[index].lock_out = TRUE;
        status = OK;
    }

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : IsClientLockedOut
 *  Description   : checks if a server has locked out the client and returns TRUE or FALSE.
 *
 *  Parameters    : IN: SHORT index
 *  Changes       : none.
 *  Returns       : BOOLEAN(TRUE,FALSE)
 *
 *********************************************************************************************/
static BOOLEAN IsClientLockedOut(SHORT index)
{

    BOOLEAN status = TRUE;

    if( (INVALID_SGW_INFO_TABLE_INDEX == index) || (sgw_info_table[index].lock_out == FALSE) )
                                                    /*wont reach this check if INVALID_SGW_INFO_TABLE_INDEX*/
    {
        status = FALSE;
    }

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : IsAppendPacket
 *  Description   : Checks if a packet destined to a server has to be appended with the
 *                  Authentication header or not.
 *
 *  Parameters    : SHORT index
 *  Changes       : none.
 *  Returns       : BOOLEAN(TRUE,FALSE)
 *
 *********************************************************************************************/
static BOOLEAN IsAppendPacket(SHORT index)
{

    BOOLEAN status = FALSE;

    if(INVALID_SGW_INFO_TABLE_INDEX != index)
    {
        /* Index is valid...now check for the specific field */
        status = sgw_info_table[index].authenticate;
    }

    /* if no entry is found(index is INVALID), no need to append the packet. so return FALSE */

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : SGWInfoTableDelEntry
 *  Description   : After the client "tears down" a session with a particular server,
 *                  the corresponding entry in the sgw_info_table has to be deleted.
 *                  The reason behind this is that, if left undeleted, the same information
 *                  (Authentication) may be used for any ensuing sessions, which may be wrong and
 *                  hence fail. If deleted, we will recalculate the new Username, Response based
 *                  on the newly supplied "nonce" by the server when a new session is in question.
 *
 *  Parameters    : struct sockaddr_in server_addr
 *  Changes       : sgw_info_table entry
 *  Returns       : STATUS(OK,NOT_OK)
 *
 *********************************************************************************************/
static STATUS SGWInfoTableDelEntry(struct sockaddr_in server_addr)
{
    USHORT index = 0;
    STATUS status = FALSE;

    for(index = 0; index < SGW_MAX_NUM_CLIENTS; index++)
    {
        if((server_addr.sin_addr  == sgw_info_table[index].server.sin_addr)
           && (server_addr.sin_port  == sgw_info_table[index].server.sin_port))
        {
            memset((void *)&(sgw_info_table[index]), 0, sizeof(SGW_CLIENT));
            break;
        }
    }

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : ProcessIncomingPacket
 *  Description   :
 *  Parameters    : IN:  UBYTE *sgw_pack, ULONG sgw_pack_len, SHORT index.
 *                  OUT: UBYTE **pack, ULONG *pack_len.
 *  Changes       : UBYTE **pack, ULONG *pack_len
 *  Returns       : SGW_STATUS
 *
 *********************************************************************************************/
static SGW_STATUS ProcessIncomingPacket(UBYTE *sgw_pack,
                                         ULONG sgw_pack_len,
                                         UBYTE **pack,
                                         ULONG *pack_len,
                                         SHORT index,
                                         struct sockaddr_in server_addr)
{
    SGW_STATUS status = SGW_NOT_OK;
    SGW_AUTHENTICATE_HEADER *header_ptr = sgw_pack;
    DIAG_ERROR_INFO error_info = {0};

    if(0 == strncmp(header_ptr->message_tag, sgw_message_tag, SGW_MESSAGE_TAG_SIZE)
        &&(SGW_SERVER_CHALLENGE == header_ptr->message_type)
        &&(SGW_SYNTAX_VERSION == header_ptr->syntax_version)
        &&(SGW_REALM == header_ptr->realm)
        &&(SGW_NDS_DEFAULT_ALGORITHM == header_ptr->algorithm_type))
    {
        SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcesSGWIncomingPacket()", "Source is SGW"));

        PrintAuthenticateHeader(sgw_pack);

        status = ProcesSGWIncomingPacket(sgw_pack, sgw_pack_len, pack, pack_len, index, server_addr);

        SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcesSGWIncomingPacket", "status = %d\n",status));
    }
    else
    {
        *pack_len   = sgw_pack_len;
        *pack       = sgw_pack;
        status      = SGW_OK;

        SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcesSGWIncomingPacket()", "Source is not SGW"));
    }
    if(SGW_OK != status)
    {
        error_info.error_code = SGW_UNSPECIFIED;
        StoreDiagErrorInfo(SGW_COMM, &error_info, 1);
    }
    return status;
}


/*********************************************************************************************
 *
 *  Function Name : ProcessOutgoingPacket
 *  Description   : This processes all the outgoing packet for a client who calls this.
 *                  The main purpose of this function is to add the Authentication header
 *                  required for the Secure Gateway authentication. If a particular client is
 *                  not required to provide this authentication, the Authentication header is
 *                  not appended to the payload supplied by the client and is returned unmodified.
 *                  The client is required to supply the payload with enough memory reserved to
 *                  append the Authentication header.
 *                  After consulting the sgw_info_table, which contains the Authentication-header
 *                  -to-an-individual-server mapping the header is appended and the modified
 *                  payload returned to the client.
 *                  This is also responsible for checking if a client was previously blocked out
 *                  and if so, any further attempt by that client is refused with SGW_LOCKOUT.
 *
 *
 *
 *  Parameters    : IN :    UBYTE *sgw_pack, ULONG sgw_pack_len, SHORT index
 *                  OUT:    UBYTE **pack
 *                  IN/OUT: ULONG *pack_len
 *  Changes       : UBYTE **pack, ULONG *pack_len
 *  Returns       : SGW_STATUS
 *
 *  NOTE:-        : here the client is supposed to allocate MTU of memmory for th outgoing packet
 *                  by itself. The size of the packet has to be indicated by the pack_len param.
 *                  If this size is less than SGW_MAX_PACKET_SIZE, we return SGW_PARAM_NOT_OK.
 *
 *********************************************************************************************/
static SGW_STATUS ProcessOutgoingPacket(UBYTE *sgw_pack,
                                        ULONG sgw_pack_len,
                                        UBYTE **pack,
                                        ULONG *pack_len,
                                        SHORT index)
{
    SGW_STATUS status = SGW_NOT_OK;

    switch(IsClientLockedOut(index))
    {
        case FALSE:
        {
            /*look up the table if we need to append the SGW_AUTHENTICATION_MESSAGE to the packect*/
            if(TRUE == IsAppendPacket(index))
            {
                if(OK == AppendAuthenticationHeader(sgw_pack,
                                                    sgw_pack_len,
                                                    pack,
                                                    pack_len,
                                                    index))
                {
                    status = SGW_OK;
                }
            }
            else
            {
                /*nothing to be done for the packet*/
                *pack_len = sgw_pack_len;
                *pack = sgw_pack;
                status = SGW_OK;
            }
            break;
        }
        case TRUE:
        {
            status = SGW_LOCKOUT;
            break;
        }
        default:
        {
            status = SGW_NOT_OK;
            break;
        }
    }

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : ProcessSGWIncommingPacket
 *  Description   :
 *  Parameters    : IN:  UBYTE *sgw_pack, ULONG sgw_pack_len, SHORT index.
 *                  OUT: UBYTE **pack, ULONG *pack_len.
 *  Changes       : UBYTE **pack, ULONG *pack_len
 *  Returns       : SGW_STATUS
 *
 *********************************************************************************************/
static SGW_STATUS ProcesSGWIncomingPacket(UBYTE *sgw_pack,
                                           ULONG sgw_pack_len,
                                           UBYTE **pack,
                                           ULONG *pack_len,
                                           SHORT index,
                                           struct sockaddr_in server_addr)
{
    USHORT sgw_header_length = 0;
    SGW_STATUS status = SGW_NOT_OK;
    SGW_AUTHENTICATE_HEADER *hdr_ptr = sgw_pack;
    DIAG_ERROR_INFO error_info = {0};

    /*check for the type of message :- Authenticate or Authentication */
    switch(hdr_ptr->tag)
    {
        /*is asking for new authorization or reporting an error*/
        case SGW_AUTHENTICATE_TAG:
        {
            /*check if server has locked_out the client*/
            if(SGW_IS_OPEN != hdr_ptr->lockout_flag)
            {
                /*update the lockout flag in the info table*/
                if(OK == UpdateInfoTableServerLockOut(index))
                {
                    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcesSGWIncomingPacket", "Sgwudp.c:\tClient is being Locked OUT\n"));
                    status = SGW_LOCKOUT;
                }
            }
            /*is the server asking for an authorization*/
            else if(SGW_AUTHORIZATION_REQUIRED == ntohs(*((USHORT *)&(hdr_ptr->authentication_error_code))) )
            {
                SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcesSGWIncomingPacket", "Server Asking For Authntication"));

                /*Update info table with USN-Response queried from verifier*/
                /* If no entry is present, an entry is created and the index field updated*/
                status = UpdateInfoTable(&index, server_addr, hdr_ptr->nonce);

                if(SGW_OK == status)
                {
                    if(OK == AppendAuthenticationHeader(sgw_pack, sgw_pack_len, pack, pack_len, index))
                    {
                        status = SGW_RESEND_PACK;
                    }
                    else
                    {
                        status = SGW_NOT_OK;
                    }

                }
                else
                {
                    error_info.error_code = SGW_AUTHORISATION_ERROR;
                    StoreDiagErrorInfo(SGW_COMM, &error_info, 1);
                }
            }
            break;
        }
        /* This is just a normal packet with authentication header returned from SGW*/
        /* No Error and No Authorization requested, so just strip the header.*/
        case SGW_AUTHENTICATION_TAG:
        {
            /* we just need to strip the header and return the packet*/
            sgw_header_length = ntohs(*((USHORT *)&(hdr_ptr->header_length)));

            if(sgw_pack_len > sgw_header_length)
            {
                *pack = sgw_pack + sgw_header_length;
                *pack_len = sgw_pack_len - sgw_header_length;
                status = SGW_OK;
            }
            else
            {
                status = SGW_NOT_OK;
            }

            break;
        }
        /*should not reach here*/
        default:
            break;
    }

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : FormSGWAuthenticationHeader
 *  Description   : Forms the Authentication Header and stores the same.
 *                  Any time a header needs to be appended, we do a memcpy of this.
 *
 *  Parameters    : IN: SHORT index, struct sockaddr_in server_addr, const UBYTE *nonce.
 *
 *  Changes       :
 *  Returns       : STATUS(OK,NOT_OK)
 *
 *********************************************************************************************/
static SGW_STATUS FormSGWAuthenticationHeader(SHORT index, const UBYTE *nonce)
{
    USHORT offset = 0;
    SGW_STATUS status = SGW_OK;
    ULONG  card_status = 0;
    UBYTE nonce_ascii[50] = {0};
    UBYTE username[SGW_MAX_STRING_SIZE] = {0};
    UBYTE response[SGW_MAX_STRING_SIZE] = {0};

    /* pointers used for easy navigation of the structure instead of array indexing each time*/
    SGW_AUTHENTICATION_HEADER *hdr_ptr = NULL;

    memset((void *)username, 0, SGW_MAX_STRING_SIZE);
    memset((void *)response, 0, SGW_MAX_STRING_SIZE);
    memset((void *)nonce_ascii, 0, 50);

    /* now populate all the fields of the Authentication message header*/
    ConvertHexToAscii(nonce_ascii, nonce, SGW_MAX_NONCE_SIZE);

#ifdef OQTP_SGW_USED
    card_status = NDS_Authenticate(nonce_ascii, username, response);
#endif

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormSGWAuthenticationHeader","index = %d",index));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormSGWAuthenticationHeader", "NDS_Authenticate = %d", card_status));

    if(OK == card_status)
    {
        hdr_ptr = &(sgw_info_table[index].authentication_header);
        sgw_info_table[index].authenticate = TRUE;
        sgw_info_table[index].lock_out     = FALSE;

        memcpy((char *)hdr_ptr->message_tag, (const char *)sgw_message_tag, SGW_MESSAGE_TAG_SIZE);

        hdr_ptr->syntax_version = SGW_SYNTAX_VERSION;
        hdr_ptr->message_type   = SGW_CLIENT_AUTHENTICATED_REQUEST;

        /* htons() used as the info destination byte order is unknown */
        *((USHORT*)&(hdr_ptr->header_length)) = htons(sizeof(SGW_AUTHENTICATION_HEADER));

        hdr_ptr->tag = SGW_AUTHENTICATION_TAG;

        /* Calculating the Offset dynamically.... */
        offset = (USHORT)(&(((SGW_AUTHENTICATION_HEADER *)0)->nonce));

        *((USHORT*)&(hdr_ptr->length) ) = htons(sizeof(SGW_AUTHENTICATION_HEADER) - offset);

        memcpy((char *)&(hdr_ptr->nonce), nonce, SGW_MAX_NONCE_SIZE);

        hdr_ptr->algorithm_type = SGW_NDS_DEFAULT_ALGORITHM;

        hdr_ptr->realm = SGW_REALM;
        hdr_ptr->username_length = SGW_USERNAME_SIZE;

        ConvertAsciiToHex(response, hdr_ptr->response, SGW_RESPONSE_SIZE);

        memcpy( (char *)hdr_ptr->username, (const char *)username, SGW_USERNAME_SIZE );

    }
    else    /*convert the verifier error code to SGW local error codes*/
    {
        switch(card_status)
        {
            case SGW_STATUS_FAIL:
                status = SGW_CARD_STATUS_FAIL;
                break;
            case SGW_IN_PROGRESS:
                status = SGW_CARD_IN_PROGRESS;
                break;
            case SGW_NOT_ENOUGH_BUFFER_SPACE:
                status = SGW_CARD_NOT_ENOUGH_BUFFER_SPACE;
                break;
            case SGW_AUTHENTICATION_FAILED:
                status = SGW_CARD_AUTHENTICATION_FAILED;
                break;
            case SGW_COMMUNICATION_TIMEOUT:
                status = SGW_CARD_COMMUNICATION_TIMEOUT;
                break;
            case SGW_DATA_INVALID:
                status = SGW_CARD_DATA_INVALID;
                break;
            case SGW_NO_FREE_BUFFER:
                status = SGW_CARD_NO_FREE_BUFFER;
                break;
            case SGW_INVALID_ID:
                status = SGW_CARD_INVALID_ID;
                break;
            case SGW_INVALID_CHALLENGE:
                status = SGW_CARD_INVALID_CHALLENGE;
                break;
            case SGW_BUFFER_OVERFLOW:
                status = SGW_CARD_BUFFER_OVERFLOW;
                break;
            case SGW_SEND_OVERFLOW:
                status = SGW_CARD_SEND_OVERFLOW;
                break;
            case SGW_SEND_FAILURE :
                status = SGW_CARD_SEND_FAILURE;
                break;
            default:
                status = SGW_NOT_OK;
                break;
            }

        SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormSGWAuthenticationHeader", "NDS_Authenticate() = %d",status));
    }

    return status;

}

/*********************************************************************************************
 *
 *  Function Name : ConvertHexToAscii
 *  Description   : Converts a given HEX string to its Ascii equivalent
 *
 *  Parameters    : IN:    UBYTE *nonce,int len
 *                  IN/OUT:UBYTE *nonce_ver
 *
 *  Changes       : *nonce_ver
 *  Returns       : void
 *
 *********************************************************************************************/
static void ConvertHexToAscii(UBYTE *nonce_ver, UBYTE *nonce, USHORT len)
{
    USHORT i = 0;

    while(i < len)
    {
        nonce_ver[i*2] = (nonce[i] >> 4) & 0x0F;

        if(nonce_ver[i*2] >= 0 && nonce_ver[i*2] < 0x0A)
        {
            nonce_ver[i*2] += '0';
        }
        else if(nonce_ver[(i*2)] >= 0x0A && nonce_ver[(i*2)] <= 0x0F)
        {
            nonce_ver[(i*2)] += 'A'-10;
        }

        nonce_ver[(i*2)+1] = nonce[i] & 0x0F;

        if(nonce_ver[(i*2)+1] >= 0 && nonce_ver[(i*2)+1] < 0x0A)
        {
            nonce_ver[(i*2)+1] += '0';
        }
        else if(nonce_ver[(i*2)+1] >= 0x0A && nonce_ver[(i*2)+1] <= 0x0F)
        {
            nonce_ver[(i*2)+1] += 'A'-10;
        }

        i++;
    }
}

/*********************************************************************************************
 *
 *  Function Name : ConvertAsciiToHex
 *  Description   : Converts a given ascii character string to its Hex equivalent
 *
 *  Parameters    : IN:    UBYTE *str,int len
 *                  IN/OUT:UBYTE *hex
 *
 *  Changes       : *hex
 *  Returns       : USHORT j(lenght of the Hex Array of bytes)
 *
 *********************************************************************************************/
static USHORT ConvertAsciiToHex(UBYTE *str, UBYTE *hex, USHORT len)
{
    UBYTE temp1 = 0;
    UBYTE temp2 = 0;
    USHORT i = 0, j = 0;

    while(j < len)
    {
        while((str[i] != '-') && (str[i] != 0) && (j < len) )
        {
            if('0' <= str[i] && '9' >= str[i])
                temp1 = (str[i]- '0');
            else if('a' <= str[i] && 'f' >= str[i])
                temp1 = (str[i]- 'a') + 10;
            else if('A' <= str[i] && 'F' >= str[i])
                temp1 = (str[i]- 'A') + 10;
            ++i;

            if('0' <= str[i] && '9' >= str[i])
                temp2 = (str[i]- '0') ;
            else if('a' <= str[i] && 'f' >= str[i])
                temp2 = (str[i]- 'a') + 10 ;
            else if('A' <= str[i] && 'F' >= str[i])
                temp2 = (str[i]- 'A') + 10 ;
            ++i;

            hex[j++] = (temp1 << 4) | temp2;

        }
        ++i;
    }

    return j;
}


/*********************************************************************************************
 *
 *  Function Name : PrintAuthenticationHeader
 *  Description   : Debug Print of the Authentication Header that was calculated
 *
 *  Parameters    : IN: index (this is the index of  an entry in the sgw_info_table)
 *
 *  Changes       : none
 *  Returns       : void
 *
 *********************************************************************************************/
static void PrintAuthenticationHeader(USHORT index)
{
    USHORT i = 0;
    SGW_AUTHENTICATION_HEADER *ptr = NULL;
    UBYTE message[50] = {0};

    ptr =  (SGW_AUTHENTICATION_HEADER *)&(sgw_info_table[index].authentication_header);

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\n*******************   SGW AuthenticatION HEADER   ****************************\n"));

    memcpy((char *)message,(const char *)ptr->message_tag,SGW_MESSAGE_TAG_SIZE);

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "Message Tag     = %s\n",message));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "Syntax Verion   = %d\n",ptr->syntax_version));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "Message_type    = %d\n",ptr->message_type));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "Header Length   = %d\n",ntohs(*(USHORT *)&(ptr->header_length))));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tAuthentication Tag            = %d\n",ptr->tag));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tAuthentication Length         = %d\n",ntohs(*(USHORT *)&(ptr->length))));

    memset((void *)message, 0, 50);
    memcpy((char *)message, (const char *)ptr->nonce, SGW_MAX_NONCE_SIZE);

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tAuthentication NONCE = "));

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader", "\n"));


    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tAuthentication Algorithm Type = %d\n",ptr->algorithm_type));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tAuthentication Realm          = %d\n",ptr->realm));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tAuthentication USN Length     = %d\n",ptr->username_length));

    memset((void *)message, 0, 50);
    memcpy((char *)message, (const char *)ptr->username,SGW_USERNAME_SIZE);

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tAuthentication USN            = %s\n",message));

    memset((void *)message, 0, 50);
    memcpy((char *)message, (const char *)ptr->response,SGW_RESPONSE_SIZE);

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tAuthentication RESPONSE in hex   = "));

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\n"));

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\tresponse length = %d\n",SGW_RESPONSE_SIZE));

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticationHeader",
                 "\n******************************************************************\n"));

}


/*********************************************************************************************
 *
 *  Function Name : PrintAuthenticatenHeader
 *  Description   : Debug Print of the Authenticate Header that was received from the Gateway.
 *
 *  Parameters    : UBYTE *sg_pack(pointer to the buffer containing the header)
 *
 *  Changes       : none
 *  Returns       : void
 *
 *********************************************************************************************/
static void PrintAuthenticateHeader(UBYTE *sgw_pack)
{

    SGW_AUTHENTICATE_HEADER *ptr = sgw_pack;
    UBYTE str[50] = {0};
    USHORT *temp = NULL;
    USHORT i = 0;

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader",
                 "\n*******************   SGW AuthenticatE HEADER   ****************************\n"));

    memcpy((char *)str,(const char *)ptr->message_tag, SGW_MESSAGE_TAG_SIZE);
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader",
                 "\nptr->message_tag = %s\n", str));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader",
                 "\nptr->syntax_version = %d\n", ptr->syntax_version));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader",
                 "\nptr->message_type = %d\n", ptr->message_type));
    temp = &(ptr->header_length);
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader",
                 "\nptr->header_len = %d\n", ntohs(*temp)));
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader",
                 "\nptr->tag = %d\n", ptr->tag));
    temp = &(ptr->length);
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader",
                 "\nptr->length = %d\n", ntohs(*temp)));
    temp = &(ptr->authentication_error_code);
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader",
                 "\nptr->authentication_error_code = %d\n", ntohs(*temp)));
    memset((void *)str,'\0',50);
    memcpy((char *)str,(const char *)ptr->nonce,SGW_MAX_NONCE_SIZE);
    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader", "\nptr->nonce = "));

    SGW_DBG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintAuthenticateHeader", "\nptr->algorithm_type = %d nptr->realm = %d nptr->lockout_flag = %d\n",
                                                        ptr->algorithm_type, ptr->realm, ptr->lockout_flag));

}
#endif /* OQTP_SGW_USED */


