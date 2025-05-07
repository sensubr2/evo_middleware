/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.1
*  Task/Module Name    : STB to Cable Modem SNMP interface
*  File Name           : snmpsend.c
*  Author              : Jeremy Samways
*  Originated          : 
*
*  Description         : Functions for querying the cable modem diagnostics
*                        using SNMP.
*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.5  $$Author:   blands  $$Date:   Sep 08 2004 14:13:12  $
*
******************************************************************************/

/* ANSI includes */
#include <time.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apievent.h"

/* Intermodule includes */
#include "coredbg.h"
#include "svmdiags.h"

/* Intramodule includes */
#include "trsocket.h"
#include "trasn1.h"
#include "trdebug.h"
#include "trapi.h"
#include "device.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "svmdiags.h"
#include "cmdiags.h"
#include "ip_util.h"

#define API_WAIT_TICKS  (5)
#define API_TRY_TIMES   (3)

/* Sizes  */
#if 0 /*please change when implemented in the CMTS */
#define TEMPLATE_PACKET_LENGTH 41
#else
#define TEMPLATE_PACKET_LENGTH_FOR_GET 47  /* change in the length for the 'gN30trVW04dy' SNMP read community string */
#endif
#define TEMPLATE_PACKET_LENGTH_FOR_SET 58
#define MAX_INCOMING_PACKET_SIZE 512
/* Positions of fields in the template packet */
#if 0 /*please change when implemented in CMTS*/
#define PDU_LENGTH            14
#define REQUEST_ID            17
#define ERROR_ID            21
#define SEQUENCE_LENGTH1    26
#define SEQUENCE_LENGTH2    28
#define OID_START            29
#else
#define PDU_LENGTH            20
#define REQUEST_ID            23
#define ERROR_ID            27
#define SEQUENCE_LENGTH1    32
#define SEQUENCE_LENGTH2    34
#define OID_START            35
#endif/* 0 */
/* Protocol values */
#define SNMPPORT           161
#define SNMPTIMEOUT_SEC            1
#define SNMPTIMEOUT_MICRO_SEC      0
#define SNMP_NO_ERROR        0
/* PDU-TYPE */
#define GET_PDU                  0xA0
#define GET_NEXT_PDU          0xA1
#if 0 /*please change when implemented in the CMTS*/
#define PDU_TYPE_FIELD            13
#else
#define PDU_TYPE_FIELD            19  /* change in the field value for the 'gN30trVW04dy' SNMP read community string */
#endif
#define SNMP_NULL                 5

#define SNMP_CLIENT_PORT      6667
#define OID_TYPE              06

#ifndef MIN_FREQUENCY
#define MIN_FREQUENCY         88000000
#endif

#ifndef MAX_FREQUENCY
#define MAX_FREQUENCY         860000000
#endif

/* The template packet */
#if 0
UBYTE sendPacket[] = {
0x30, 0x27, 0x02, 0x01, 0x00, 0x04, 0x06, 0x70, 
0x75, 0x62, 0x6c, 0x69, 0x63, 0xa0, 0x1a, 0x02, 
0x02, 0x16, 0x6e, 0x02, 0x01, 0x00, 0x02, 0x01, 
0x00, 0x30, 0x0e, 0x30, 0x0c, 0x06, 0x08, 0x2b, 
0x06, 0x01, 0x02, 0x01, 0x01, 0x01, 0x00, 0x05, 
0x00, 0x00, 0x00, 0x00 };
#else
static UBYTE sendGetPacket[] = {
0x30, 0x2D, 0x02, 0x01, 0x00, 0x04, 0x0c,  'g',    /* Changed the SNMP read Community string  */
 'N',  '3',  '0',  't',  'r',  'V',  'W',  '0',    /*         from 'public' to 'gN30trVW04dy' */
 '4',  'd',  'y', 0xa0, 0x1a, 0x02, 0x02, 0x16,
0x6e, 0x02, 0x01, 0x00, 0x02, 0x01, 0x00, 0x30,
0x0e, 0x30, 0x0c, 0x06, 0x08, 0x2b, 0x06, 0x01,
0x02, 0x01, 0x01, 0x01, 0x00, 0x05, 0x00, 0x00,
0x00, 0x00 };
#endif   /* 0 */

static UBYTE sendSetPacket[] = {
0x30, 0x38, 0x02, 0x01, 0x01, 0x04, 0x0c,  'g',     /*Changed the SNMP read Community string  */
 'N',  '3',  '0',  't',  'r',  'V',  'W',  '0',     /*        from 'public' to 'gN30trVW04dy' */
 '4',  'd',  'y', 0xa3, 0x25, 0x02, 0x02, 0x16,
0x6e, 0x02, 0x01, 0x00, 0x02, 0x01, 0x00, 0x30,
0x19, 0x30, 0x17, 0x06, 0x0f, 0x2b, 0x06, 0x01,
0x04, 0x01, 0x81, 0xd3, 0x3d, 0x01, 0x01, 0x04,
0x01, 0x01, 0x01, 0x00, 0x02, 0x04, 0x05, 0x3e,
0xc6, 0x00 }; 

static int buildGetSNMPPacket(oid * oidPtr,int oidLen);
static int buildSetSNMPPacket(oid * oidPtr,int oidLen,int value,int length);
static STATUS SetCMSNMPIf(oid *query, int querylen, long value, USHORT val_len,
                          UBYTE **result, USHORT *length);
STATUS SetCMFrequency(ULONG ds_frequency);


static UBYTE    pduBuffer[MAX_INCOMING_PACKET_SIZE];
static int      f_cmSNMPsd = -1;
static USHORT   requestId = 0x6969;

/******************************************************************************
 *
 *  Function Name : initCMSNMPIf
 *  Description   : Open the diagnostics socket on interface 192.168.200.2
 *                  and then connect it to 192.168.200.1
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
void initCMSNMPIf(void)
{

    struct sal_sockaddr_in addr;
    int failed = 0;
    int errorCode = 0;

    f_cmSNMPsd = sal_socket(AF_INET, SOCK_DGRAM, IP_PROTOIP);

    if ( f_cmSNMPsd < 0)
    {
        /* Retrieve the socket error for failed socket call */
        errorCode = sal_getlasterror();
        TRECK_MSG((CORE_SEVERITY_CRITICAL, 
                   INS_FILE_LINE,
                   "initCMSNMPIf", 
                   "Socket Failed errorCode = %d\n",
                    errorCode));
        failed = 1;
    }

    if (failed == 0)
    {
        addr.sin_family = AF_INET;
        addr.sin_port = sal_htons(SNMPPORT);
        addr.sin_addr = sal_inet_addr(SNMP_QUERY_ADDRESS);

    }
    if ( (errorCode == -1) && (failed == 0) )
    {
        /* Retrieve the socket error for failed bind call */
        errorCode = sal_getlasterror();
        TRECK_MSG((CORE_SEVERITY_CRITICAL, 
                   INS_FILE_LINE,
                   "initCMSNMPIf", 
                   "Connect Failed"));
        failed = 1;
    }

    if (failed == 0)
    {
        memset(&addr,0,sizeof(struct sockaddr_in));
        addr.sin_family = SAL_AF_INET;
        addr.sin_addr = sal_htonl(INADDR_ANY);
        addr.sin_port = sal_htons(SNMP_CLIENT_PORT);
        memset(addr.sin_zero, '\0', sizeof addr.sin_zero);

        errorCode = sal_bind(f_cmSNMPsd, (SAL_PCSOCKADDR)&addr,sizeof(struct sal_sockaddr_in));

        if(errorCode == -1)
        {
            errorCode = sal_getlasterror();
            TRECK_MSG((CORE_SEVERITY_CRITICAL, 
                       INS_FILE_LINE,
                       "initCMSNMPIf", 
                       "Bind Failed"));
            sal_closesocket(f_cmSNMPsd);
        }
    }


    if(failed == 1)
    {
        /* We'll need to reiniatalise the socket as it didn't work this time for some reason */
        f_cmSNMPsd = -1;
    }

    TRECK_MSG((CORE_SEVERITY_CRITICAL, 
               INS_FILE_LINE,
               "initCMSNMPIf", 
               "Exiting with %d\n",
                errorCode));

}

/******************************************************************************
 *
 *  Function Name : killCMDSNMPIf
 *  Description   : Close the diagnostics socket
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
void killCMDSNMPIf(void)
{
    if (f_cmSNMPsd != -1)
    {
        /* All done. Close the socket */
        /*We dont really need to check for return value of close*/
        (void)sal_closesocket(f_cmSNMPsd);
    }
}

/******************************************************************************
 *
 *  Function Name : GetNextCMSNMPIf
 *  Description   : Make an SNMP GET-NEXTquery to the CM
 *
 *  Input Params  : query - an array of longs the contains the OID to be queried
 *                  querylen - The number of objects in the query array
 *  Output Params : none
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS    GetNextCMSNMPIf(ULONG *query, int querylen, UBYTE **result, USHORT *length)
{
    STATUS stat;
    sendGetPacket[PDU_TYPE_FIELD] = GET_NEXT_PDU;
    stat = GetCMSNMPIf(query, querylen, result, length);
    sendGetPacket[PDU_TYPE_FIELD] = GET_PDU;

    return(stat);
}


/******************************************************************************
 *
 *  Function Name : GetCMSNMPIf
 *  Description   : Make an SNMP query to a cable modem via the 'maintenance'
 *                : address.
 *
 *  Input Params  : query - an array of longs the contains the OID to be queried
 *                  querylen - The number of objects in the query array
 *  Output Params : none
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS GetCMSNMPIf(oid *query, int querylen, UBYTE **result, USHORT *length)
{
    struct sal_fd_set       f_read;
    struct timeval        wait_time;
    int                    len1 = 0;
    int                    len2 = 0;
    int                    errorCode  = 0;
    USHORT                status = NOT_OK;
    UBYTE                count;
    UBYTE               *ptr;
    ULONG                 length_addr;
    sal_sockaddr_in     addr;

    /* Empty the PDU Tx/Recv buffer - we don't want any bits of the old packet
       left in the buffer. */
    memset(pduBuffer, 0, MAX_INCOMING_PACKET_SIZE);

    /* Build a GET-REQUEST PDU in the pdu buffer */
    len1 = buildGetSNMPPacket(query, querylen);
    if (len1>0)
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "GetCMSNMPIf",
                   "buildGetSNMPPacket success"));
    }

    
    do
    {

        if( f_cmSNMPsd == -1 ) 
        {
           TRECK_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "GetCMSNMPIf",
                      "Check the socket descriptor"));
           break;
        }
        addr.sin_family = AF_INET;
        addr.sin_port = sal_htons(SNMPPORT);
        addr.sin_addr = sal_inet_addr(SNMP_QUERY_ADDRESS);
        
        /* Send the SNMP GET to address */
        len2 = sal_sendto(f_cmSNMPsd,(SAL_PFCCHAR)pduBuffer, len1, 0, (struct sockaddr *)&addr, sizeof(struct sockaddr_in));

        TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "GetCMSNMPIf",
               "Sent %d bytes required to send %d bytes",
               len2,
               len1));

        len1 = len2;
        len2 = 0;
        if (len1 <= 0)
        {
            errorCode = sal_getlasterror();
            TRECK_MSG((CORE_SEVERITY_NONE, 
                       INS_FILE_LINE,
                       "GetCMSNMPIf",
                       "ERROR UNABLE TO SEND DATA!!, error code is %d",
                       errorCode ));
            break;
        }
        sal_fdzero(&f_read);
        sal_fdset(f_cmSNMPsd, &f_read);



        /* Wait for a max of SNMPTIMEOUT seconds for the CM to reply */
        /* Set up the timeout values for the socket */


        wait_time.tv_sec = SNMPTIMEOUT_SEC;
        wait_time.tv_usec = SNMPTIMEOUT_MICRO_SEC;

        /* Wait to see if we timeout or recv data */
        if (sal_select(f_cmSNMPsd+1, &f_read, 0, 0, &wait_time) > 0)

        {
            /* Wait to receive the SNMP RESPONSE */
            length_addr = sizeof(struct sockaddr_in);
            len2 = sal_recvfrom(f_cmSNMPsd,
                                (SAL_PFCHAR)pduBuffer,
                                MAX_INCOMING_PACKET_SIZE,
                                0,
                                (struct sockaddr *)&addr,
                                (int *)&length_addr);
            if(len2 > 0)
            {
                /* We received a RESPONSE or ERROR packet */
                /* Check there wasn't an error */
                if(pduBuffer[ERROR_ID] == SNMP_NO_ERROR)
                {  
                    /* OK */
                    status = OK;

                /* LEN1 holds the length of the SNMP request packet. Since the agent
                             will always append the result to the request packet we can use this
                             length to find the result in the returned response packet - unless
                             the agent didn't replace the Null with the real value and instead
                             appended it to the end !!!!! 
                             */
                    ptr = &pduBuffer[SEQUENCE_LENGTH2];
                    /* Skip to the next TLV */
                    ptr+=2;
                    /* Skip the OID TLV - The pointer is now pointing to the length part
                                       so increment the pointer by this ammount to skip the tlv          */
                    ptr+=*ptr;
                    /* Skip the type of the answers TLV */
                    ptr+=2;

                    /* Read the ASN1 encoded length value */
                    *length = *(ptr);

                    /* If the top bit is set of the length value the result is 
                                       bigger than 128 bytes */
                    if(*length & 0x80)
                    {
                        *length   = 0;
                        count      = 0;
                        /* compute the length of the result/value by combining the bytes */
                        while(*ptr & 0x80)
                        {
                            *length = *length << 7;
                            *length += *ptr & 0x7f;

                            count++;
                            /* We can only do this a max of four times anything bigger won't
                                                      fit in a long */
                            if(count == 4)
                            {
                                break;
                            }
                            ptr++;
                        }
                    }
                    ptr++;
                    *result = ptr;
                }
            }
            else
            {
                errorCode = sal_getlasterror();        	
                TRECK_MSG((CORE_SEVERITY_NONE, 
                           INS_FILE_LINE,
                           "GetCMSNMPIf",
                           "recieve was NOT successful!!, error code is %d",errorCode ));
            }
        }
        else
        {
            errorCode = sal_getlasterror();
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "GetCMSNMPIf", 
                       "select was NOT successful!!, error code is %d", errorCode));
        }
    }while(0);
    return(status);
}

/******************************************************************************
 *
 *  Function Name : buildGetSNMPPacket
 *  Description   : build an SNMP packet to send to the connexant CM
 *                  Uses a packet that was grabbed in the sniffer program and 
 *                  then changes the OID and updates all the length fields.
 *                  This is marginally easier than making one from scratch!
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
static int buildGetSNMPPacket(oid *oidPtr, int oidLen)
{
    int space  = 0;
    UBYTE *pkt = pduBuffer;

    /* An SNMP ReadRequest packet is composed of a series of TLVs (Type, Length, Value)

        |T 0x30 sequence |L 0x27|V                    - A sequence of values follows 
        |T 0x02 integer  |L 0x01|V 0x01|            - Version of the protocol (1 - SNMPv1)
        |T 0x04 Octet[]  |L 0x06|V P|U|B|L|I|C|        - The community string  
        |T 0xA0 GET req. |L 0x1a|V                    - Get request PDU
        |T 0x02 integer  |L 0x02|V 0x166e|            - Request ID
        |T 0x02 integer  |L 0x01|V 0x00|            - Error status always 0 in a request packet
        |T 0x02 integer  |L 0x01|V 0x00|            - Error index always 0 in a request packet
        |T 0x30 sequence |L 0x2b|V                    - Another sequence !?!?!
        |T 0x30 sequence |L 0x29|V                    - The varbind list
        |T 0x06 Octet[]  |L 0x0a|V 1.3.6.1.2.1.1.1.0- The OID
        |T 0x05             |L 0x00|V                    - The empty result buffer


        As you can see the packet contains seuqnces of values. As we need to change the length of
        the OID for different SNMP requests - The length of the sequences will also change. And so
        we will need to update these before we send the packet otherwise the agent will discard the
        packet because it will be invalid....

     */
        
    /* Copy into our buffer the request packet */
    memcpy(pduBuffer, sendGetPacket, TEMPLATE_PACKET_LENGTH_FOR_GET);

    pkt = (pduBuffer + OID_START);

    /* Calculate the ammount of space that remains in the buffer */
    space = MAX_INCOMING_PACKET_SIZE - TEMPLATE_PACKET_LENGTH_FOR_GET;
    /* Write the OID as ASN1 into the packet buffer - this will change
       pkt to point to after the OID in the packet */
    pkt = asn_build_objid (pkt, &space, OID_TYPE, oidPtr, oidLen);

    /* Write the size of the sequences before the OID in the packet 
       this is calculated from 
       Total packet buffer size - length of the template packet -
       space used by the new OID value encoded as ASN1 +
       2 bytes for the result buffer 

        This part of the packet is encoded as the following TLVs :
        
        +--------------+----+--------------+----+-------------+----+-----------+
        |SEQ TYPE 0x30 |LEN1|SEQ TYPE 0x30 |LEN2|OID TYPE 0x06|LEN3| OID bytes |
        +--------------+----+--------------+----+-------------+----+-----------+

     */

    /* Inserting of the sequence lengths into the packet has to be done back to
       front, as we don't know how long the ASN1 encoded OID is until we have
       written it into the packet buffer */
    /* LEN1 */
    pduBuffer[SEQUENCE_LENGTH2] = (MAX_INCOMING_PACKET_SIZE - TEMPLATE_PACKET_LENGTH_FOR_GET- space) + 2; 
    /* LEN2 */
    pduBuffer[SEQUENCE_LENGTH1] = (pduBuffer[SEQUENCE_LENGTH2]) + 2;
    /* Increment the request Id number */
    pduBuffer[REQUEST_ID] = requestId / 0xff; /* Shift right 8 bits */ 
    pduBuffer[REQUEST_ID] = requestId & 0xff; /* Mask top 8 bits */
    requestId++;

    /* Write the empty result space at the end of the packet */
    *pkt++ = 0x05;    
    *pkt++ = 0x00;

    /* Update the PDU length - pkt now points to the byte after the packet */
    pduBuffer[PDU_LENGTH] = (pkt-pduBuffer-PDU_LENGTH)-1;

/*    
    DEBUG_ERROR("buildSNMPPacket : REQUEST_ID is : ", EBS_INT1, requestId-1, 0);
    DEBUG_ERROR("buildSNMPPacket : SEQUENCE_LENGTH1 is : ", EBS_INT1, pduBuffer[SEQUENCE_LENGTH1], 0);
    DEBUG_ERROR("buildSNMPPacket : SEQUENCE_LENGTH2 is : ", EBS_INT1, pduBuffer[SEQUENCE_LENGTH2], 0);
    DEBUG_ERROR("buildSNMPPacket : PDU_LENGTH is : ", EBS_INT1, pduBuffer[PDU_LENGTH], 0);
*/    

    pduBuffer[1] = (pkt - pduBuffer) - 2;

    /* Return the length of our SNMP packet */
    return (pkt - pduBuffer);
}

/******************************************************************************
 *
 *  Function Name : SetCMSNMPIf
 *  Description   : Makes an SNMP query to a cable modem via the 'maintenance' address.
 *
 *  Input Params  : query - an array of longs the contains the OID to be queried
 *                  querylen - The number of objects in the query array
 *                  value - The value to be set
 *                  val_len - The number of bytes in the value or the length of the value
 *
 *  Output Params : result - will contain address of the value/result in the SNMP response packet.
 *                  length - will have the length of result
 *  Changes             : 
 *  Returns             : OK on success and NOT_OK on failure 
 *    
 ******************************************************************************/
static STATUS SetCMSNMPIf(oid *query, int querylen, long value, USHORT val_len, UBYTE **result, USHORT *length)
{
    struct sal_fd_set     f_read;
    struct timeval        wait_time;
    int                   len1 = 0;
    int                   len2 = 0;
    int                   errorCode  = 0;
    USHORT                status = NOT_OK;
    UBYTE                 count;
    UBYTE                 *ptr;
    ULONG                 length_addr;
    sal_sockaddr_in       addr;
    

    /* Empty the PDU Tx/Recv buffer - we don't want any bits of the old packet
       left in the buffer. */
    memset(pduBuffer, 0, MAX_INCOMING_PACKET_SIZE);

        
    /* Build a SET-REQUEST PDU in the pdu buffer */
    len1 = buildSetSNMPPacket(query, querylen,value, val_len);
    
    
    if (len1>0)
    {
        TRECK_MSG((CORE_SEVERITY_NONE, 
                   INS_FILE_LINE,
                   "SetCMSNMPIf", 
                   "buildSetSNMPpacket success"));
    }

    
    do
    {
        
        if( f_cmSNMPsd == -1 ) 
        {
            TRECK_MSG((CORE_SEVERITY_NONE, 
                       INS_FILE_LINE,
                       "SetCMSNMPIf",
                       "Check the socket descriptor"));
            break;
        }

        addr.sin_family = AF_INET;
        addr.sin_port = sal_htons(SNMPPORT);
        addr.sin_addr = sal_inet_addr(SNMP_QUERY_ADDRESS);

        /* Send the SNMP SET to address */
        len2 = sal_sendto(f_cmSNMPsd,
                          (SAL_PFCCHAR)pduBuffer,
                          len1,
                          0,
                          (struct sockaddr *)&addr,
                          sizeof(struct sockaddr_in));
    
    
        TRECK_MSG((CORE_SEVERITY_NONE, 
                   INS_FILE_LINE,
                   "SetCMSNMPIf",
                   "Sent %d bytes required to send %d bytes",
                   len2,
                   len1));

        len1 = len2;
        len2 = 0;
        if(len1 < 0)
        {
            errorCode = sal_getlasterror();
            TRECK_MSG((CORE_SEVERITY_NONE, 
                       INS_FILE_LINE,
                       "SetCMSNMPIf",
                       "ERROR UNABLE TO SEND DATA!!, error code is %d",errorCode));
            break;
        }
        sal_fdzero(&f_read);
        sal_fdset(f_cmSNMPsd, &f_read);



        /* Wait for a max of SNMPTIMEOUT seconds for the CM to reply */
        /* Set up the timeout values for the socket */


        wait_time.tv_sec = SNMPTIMEOUT_SEC;
        wait_time.tv_usec = SNMPTIMEOUT_MICRO_SEC;

        /* Wait to see if we timeout or recv data */
        if(sal_select(f_cmSNMPsd+1, &f_read, 0, 0, &wait_time) > 0)

        {
            /* Wait to receive the SNMP RESPONSE */
            length_addr = sizeof(struct sockaddr_in);
            len2 = sal_recvfrom(f_cmSNMPsd, 
                                (SAL_PFCHAR)pduBuffer,
                                MAX_INCOMING_PACKET_SIZE,
                                0,
                                (struct sockaddr *)&addr,
                                (int*)&length_addr);
        
            if(len2 > 0)
            {
            
                /* We received a RESPONSE or ERROR packet */
                /* Check there wasn't an error */
                if(pduBuffer[ERROR_ID] == SNMP_NO_ERROR)
                {  
                    /* OK */
                    status = OK;
                

                /* LEN1 holds the length of the SNMP request packet. Since the agent
                             will always append the result to the request packet we can use this
                                 length to find the result in the returned response packet - unless
                                 the agent didn't replace the Null with the real value and instead
                                 appended it to the end !!!!! 
                             */
                    ptr = &pduBuffer[SEQUENCE_LENGTH2];
                    /* Skip to the next TLV */
                    ptr+=2;
                    /* Skip the OID TLV - The pointer is now pointing to the length part
                                     so increment the pointer by this ammount to skip the tlv          */
                    ptr+=*ptr;
                    /* Skip the type of the answers TLV */
                    ptr+=2;

                    /* Read the ASN1 encoded length value */
                    *length = *(ptr);

                    /* If the top bit is set of the length value the result is 
                                        bigger than 128 bytes */
                    if(*length & 0x80)
                    {
                        *length   = 0;
                        count      = 0;
                        /* compute the length of the value/result by combining the bytes */
                        while(*ptr & 0x80)
                        {
                            *length = *length << 7;
                            *length += *ptr & 0x7f;

                            count++;
                            /* We can only do this a max of four times anything bigger won't
                                                  fit in a long */
                            if(count == 4)
                            {
                                break;
                            }
                            ptr++;
                        }
                    }
                    ptr++;
                    *result = ptr;
            
                }
            }
            else
            {
                errorCode = sal_getlasterror();
                TRECK_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           "SetCMSNMPIf",
                           "recieve was NOT successful!!, error code is %d",
                           errorCode));
            }
        }
        else
        {
        
            errorCode = sal_getlasterror();
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "SetCMSNMPIf",
                       "select was NOT successful!!, error code is %d",
                       errorCode));
        }
    }while(0);
    return(status);
}


/******************************************************************************
 *
 *  Function Name : buildSetSNMPPacket
 *  Description   : build an SNMP packet to send to the connexant CM
 *                  Uses a packet that was grabbed in the sniffer program and 
 *                  then changes the OID and updates all the length fields.
 *                  This is marginally easier than making one from scratch!
 *  Input Params  : oidPtr - an array of longs the contains the OID to be queried
 *                  oidLen - The number of objects in the query array
 *                  value - contains the value to be set
 *                  length - contains the length of the value
 *  Output Params : none
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
static int buildSetSNMPPacket(oid *oidPtr, int oidLen, int value, int length)
{
    int space  = 0;
    UBYTE *pkt = pduBuffer;
	/* new_value will have MSB is lower address */
    int new_value  = sal_htonl(value);
    

    /* An SNMP WriteRequest packet is composed of a series of TLVs (Type, Length, Value)

        |T 0x30 sequence |L 0x27|V                    - A sequence of values follows 
        |T 0x02 integer  |L 0x01|V 0x01|            - Version of the protocol (1 - SNMPv1)
        |T 0x04 Octet[]  |L 0x06|V P|U|B|L|I|C|        - The community string  
        |T 0xA3 SET req. |L 0x1a|V                    - Get request PDU
        |T 0x02 integer  |L 0x02|V 0x166e|            - Request ID
        |T 0x02 integer  |L 0x01|V 0x00|            - Error status always 0 in a request packet
        |T 0x02 integer  |L 0x01|V 0x00|            - Error index always 0 in a request packet
        |T 0x30 sequence |L 0x2b|V                    - Another sequence !?!?!
        |T 0x30 sequence |L 0x29|V                    - The varbind list
        |T 0x06 Octet[]  |L 0x0a|V 1.3.6.1.2.1.1.1.0- The OID
        |T 0x02             |L 0x04|V 0x053ec600       - The Value to be set


        As you can see the packet contains seuqnces of values. As we need to change the length of
        the OID for different SNMP requests - The length of the sequences will also change. And so
        we will need to update these before we send the packet otherwise the agent will discard the
        packet because it will be invalid....

     */
     
    /* Copy into our buffer the request packet */
    memcpy(pduBuffer, sendSetPacket, TEMPLATE_PACKET_LENGTH_FOR_SET);

    pkt = (pduBuffer + OID_START);

    /* Calculate the ammount of space that remains in the buffer */
    space = MAX_INCOMING_PACKET_SIZE - TEMPLATE_PACKET_LENGTH_FOR_SET;
    /* Write the OID as ASN1 into the packet buffer - this will change
       pkt to point to after the OID in the packet */
    pkt = asn_build_objid (pkt, &space, OID_TYPE, oidPtr, oidLen);
	
    /* Write the size of the sequences before the OID in the packet 
       this is calculated from 
       Total packet buffer size - length of the template packet -
       space used by the new OID value encoded as ASN1 +
       2 bytes for the result buffer 

        This part of the packet is encoded as the following TLVs :
        
        +--------------+----+--------------+----+-------------+----+-----------+
        |SEQ TYPE 0x30 |LEN1|SEQ TYPE 0x30 |LEN2|OID TYPE 0x06|LEN3| OID bytes |
        +--------------+----+--------------+----+-------------+----+-----------+

     */

    /* Inserting of the sequence lengths into the packet has to be done back to
       front, as we don't know how long the ASN1 encoded OID is until we have
       written it into the packet buffer */
    /* LEN1 */
    pduBuffer[SEQUENCE_LENGTH2] = (MAX_INCOMING_PACKET_SIZE - TEMPLATE_PACKET_LENGTH_FOR_SET - space) + 2 + length; 
    /* LEN2 */
    pduBuffer[SEQUENCE_LENGTH1] = (pduBuffer[SEQUENCE_LENGTH2]) + 2;
    /* Increment the request Id number */
    pduBuffer[REQUEST_ID] = requestId / 0xff; /* Shift right 8 bits */ 
    pduBuffer[REQUEST_ID] = requestId & 0xff; /* Mask top 8 bits */
    requestId++;

	
    /* Write the value in TLV format at the end of the packet */
    *pkt++ = 0x02; /* Integer type */  
    *pkt++ = length;
    /* Copy the new_value in the packet */
    memcpy(pkt,(UBYTE*)&new_value,length);
    pkt+=length;
    /* Update the PDU length - pkt now points to the byte after the packet */
    pduBuffer[PDU_LENGTH] = (pkt - pduBuffer - PDU_LENGTH)-1;

/*    
    DEBUG_ERROR("buildSNMPPacket : REQUEST_ID is : ", EBS_INT1, requestId-1, 0);
    DEBUG_ERROR("buildSNMPPacket : SEQUENCE_LENGTH1 is : ", EBS_INT1, pduBuffer[SEQUENCE_LENGTH1], 0);
    DEBUG_ERROR("buildSNMPPacket : SEQUENCE_LENGTH2 is : ", EBS_INT1, pduBuffer[SEQUENCE_LENGTH2], 0);
    DEBUG_ERROR("buildSNMPPacket : PDU_LENGTH is : ", EBS_INT1, pduBuffer[PDU_LENGTH], 0);
*/    

    pduBuffer[1] = (pkt - pduBuffer) -2;

    /* Return the length of our SNMP packet */
    return (pkt - pduBuffer);
}


/******************************************************************************
 *
 *  Function Name : getSNMPLong
 *  Description   : extract an integer from an snmp packet
 *  Input Params  : data  - a pointer to the integer in the SNMP packet
 *                  size  - size of the integer in bytes
 *  Output Params : none
 *  Changes       : 
 *  Returns       : The integer as a long
 *    
 ******************************************************************************/
long getSNMPLong(UBYTE *data, USHORT size)
{
    ULONG tmp;
    USHORT loop;

    tmp = 0;

    for(loop = 0; loop < size; loop++)
    {
        tmp = tmp << 8;
        tmp += data[loop];
    }

    return(tmp);
}

/******************************************************************************
 *
 *  Function Name : GetExternalCMStatus
 *  Description   : checks whether a cable modem is connected to the STB and whether the
                  cable modem has gone online
 *  Input Params  : none            
 *  Output Params : none
 *  Changes       : 
 *  Returns       : the status: 1 if success 0 if unsuccessful
 *    
 ******************************************************************************/

CMSTATUS GetExternalCMStatus(void)
{  
    UBYTE  *data;
    USHORT size;
    UBYTE cm_status = CM_ACQUIRED_PRIVATEIP;
    oid docsDevServerBootState[11] = {1, 3, 6, 1, 2, 1, 69, 1, 4, 1, 0}; /*OID to check CM status*/

	
    if(GetCMSNMPIf(docsDevServerBootState, 11, &data, &size) == OK)
    {
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetExternalCMStatus", "cable modem present!!"));

        if(getSNMPLong(data,size) == (int)1)    /* 1= operational for this OID*/
        {
               TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetExternalCMStatus", "modem has finished connecting"));
               cm_status = CM_ACQUIRED_PUBLICIP;
        }
        else
        {
            TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetExternalCMStatus", "modem has NOT finished connecting"));
        }
    }
    else
    {
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetExternalCMStatus", "This is not a cable modem"));
        cm_status = CM_NOT_CM_DEVICE;
    }

    return(cm_status);
}


/******************************************************************************
 *
 *  Function Name : SetCMFrequency
 *  Description   : Sets the downstream frequency of cable modem
 *  Input Params  : ds_frequency - frequency in hz            
 *  Output Params : none
 *  Changes       : 
 *  Returns       : the status:  OK if successful, ERROR if unsuccessful
 *    
 ******************************************************************************/

STATUS SetCMFrequency(ULONG ds_frequency)
{  
    UBYTE  *snmp_result_data;
    USHORT snmp_result_size;
    STATUS cm_freq_status = ERROR;
    oid CMDownstreamFrequemcy[] = {1, 3, 6, 1, 4, 1, 27069, 1, 1, 4, 1, 1, 1, 0}; /*OID to set CMDownstreamFrequency*/

    if(ds_frequency < MIN_FREQUENCY || ds_frequency > MAX_FREQUENCY) 
    {
       TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "SetCMFrequency",
                   "Frequency is out of range"));
       cm_freq_status = ERROR;
    }
    else 
    {
	
       if(SetCMSNMPIf(CMDownstreamFrequemcy,
                      sizeof(CMDownstreamFrequemcy)/sizeof(oid),
                      ds_frequency,
                      sizeof(ds_frequency),
                      &snmp_result_data, 
                      &snmp_result_size) == OK)
       {
           TRECK_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "SetCMFrequency",
                      "SNMPSet was successful"));
           if(getSNMPLong(snmp_result_data,snmp_result_size) == ds_frequency)   
           {
              		  
                 TRECK_MSG((CORE_SEVERITY_NONE, 
                            INS_FILE_LINE,
                            "SetCMFrequency",
                            "Could set the frequency"));
			  
                 cm_freq_status = OK;
           }
           else
           {
               TRECK_MSG((CORE_SEVERITY_NONE, 
                          INS_FILE_LINE,
                          "SetCMFrequency",
                          "unknown error"));
               cm_freq_status = ERROR;
           }
       }
       else
       {
           TRECK_MSG((CORE_SEVERITY_NONE, 
                      INS_FILE_LINE,
                      "SetCMFrequency",
                      "Could not set the frequency, check the driver!!"));
           cm_freq_status = ERROR;
       }
    }

    return(cm_freq_status);
}



#if 0

/* Test code for above functions */

void TestSNMPSend()
{
    DIAGNOSTIC_PARAMETER diagnostic_parameter;
    UBYTE  *data;
    USHORT size;
    oid myoid1[] = { 1, 3, 6, 1, 2, 1, 1, 4, 0 };
    oid myoid2[] = { 1, 3, 6, 1, 2, 1, 69, 1, 3, 1, 0 };
    oid myoid3[] = { 1, 3, 6, 1, 2, 1, 69, 1, 3, 2, 0 };
    oid myoid4[] = { 1, 3, 6, 1, 2, 1, 69, 1, 3, 3, 0 };

    GetCMSNMPIf(myoid1,  9, &data, &size);
    if(data)
    printf("\nFirst data bytes are : %02x %02x %02x %02x %02x %02x %02x %02x",
        data[0], data[1], data[2], data[3], data[4], data[5], data[6], data[7] );
    else
    {
        printf("Unable to get data from snmp\n");
    }
    printf("\nLength of the data is %d bytes.", size);
    GetCMSNMPIf(myoid2, 11, &data, &size);
    if(data)
    printf("\nFirst data bytes are : %02x %02x %02x %02x %02x %02x %02x %02x",
        data[0], data[1], data[2], data[3], data[4], data[5], data[6], data[7] );
    else
    {
        printf("Unable to get data from snmp\n");
    }
    printf("\nLength of the data is %d bytes.", size);
    GetCMSNMPIf(myoid3, 11, &data, &size);
    printf("\nFirst data bytes are : %02x %02x %02x %02x %02x %02x %02x %02x",
        data[0], data[1], data[2], data[3], data[4], data[5], data[6], data[7] );
    printf("\nLength of the data is %d bytes.", size);
    GetCMSNMPIf(myoid4, 11, &data, &size);
    printf("\nFirst data bytes are : %02x %02x %02x %02x %02x %02x %02x %02x",
        data[0], data[1], data[2], data[3], data[4], data[5], data[6], data[7] );
    printf("\nLength of the data is %d bytes.", size);

    printf("\nDiagnostics info from the connexant modem:");
    printf("\n------------------------------------------");

    APIGetDiagnosticParameter(DOCSIS_DS_QAM_MODE, &diagnostic_parameter);
    printf("\nDS QAM mode = %d", diagnostic_parameter.cable_qam_modulation_mode);

    APIGetDiagnosticParameter(DOCSIS_DS_CHANNEL_FREQ, &diagnostic_parameter);
    printf("\nDS frequency = %d", diagnostic_parameter.cable_ts_frequency);

    APIGetDiagnosticParameter(DOCSIS_DS_SYMBOL_RATE, &diagnostic_parameter);
    printf("\nDS Symbol rate = %d", diagnostic_parameter.cable_symbol_rate);

    APIGetDiagnosticParameter(DOCSIS_DS_SNR, &diagnostic_parameter);
    printf("\nDS SNR = %d", diagnostic_parameter.power_DBMv);

    APIGetDiagnosticParameter(DOCSIS_US_CHANNEL_FREQ, &diagnostic_parameter);
    printf("\nUS freq = %d", diagnostic_parameter.cable_ts_frequency);

    APIGetDiagnosticParameter(DOCSIS_US_SYMBOL_RATE, &diagnostic_parameter);
    printf("\nUS Symbol rate = %d", diagnostic_parameter.cable_symbol_rate);

    APIGetDiagnosticParameter(DOCSIS_US_TX_POWER, &diagnostic_parameter);
    printf("\nUS TX power = %d", diagnostic_parameter.power_DBMv);

    /* DOCSIS Internet Protocol info */
#if 1
    diagnostic_parameter.ip_address.address.IPv4_Address = 0;
    APIGetDiagnosticParameter(STB_CM_IP_ADDRESS, &diagnostic_parameter);
    printf("\n STB_CM_IP_ADDRESS = 0x%x\n", diagnostic_parameter.ip_address.address.IPv4_Address);

    APIGetDiagnosticParameter(DOCSIS_IP_DNS_SERVER, &diagnostic_parameter);
    printf("\n DOCSIS_IP_DNS_SERVER = 0x%x\n", diagnostic_parameter.ip_address.address.IPv4_Address);

    APIGetDiagnosticParameter(STB_CM_DHCP_SERVER, &diagnostic_parameter);
    printf("\n STB_CM_DHCP_SERVER = 0x%x\n", diagnostic_parameter.ip_address.address.IPv4_Address);

    APIGetDiagnosticParameter(STB_CM_DEFAULT_GATEWAY, &diagnostic_parameter);
    printf("\n STB_CM_DEFAULT_GATEWAY = 0x%x\n", diagnostic_parameter.ip_address.address.IPv4_Address);

    APIGetDiagnosticParameter(DOCSIS_IP_SUBNET_MASK, &diagnostic_parameter);
    printf("\n STB_CM_SUB_NET_MASK = 0x%x\n", diagnostic_parameter.ip_address.address.IPv4_Address);

    APIGetDiagnosticParameter(DOCSIS_IP_UNI_TX_COUNT, &diagnostic_parameter);
    printf("\n STB_CM_UNI_TX_COUNT = %d\n", diagnostic_parameter.packet_counter);

    APIGetDiagnosticParameter(DOCSIS_IP_UNI_RX_COUNT, &diagnostic_parameter);
    printf("\n DOCSIS_IP_UNI_RX_COUNT = %d\n", diagnostic_parameter.packet_counter);

    APIGetDiagnosticParameter(DOCSIS_IP_SYS_UPTIME, &diagnostic_parameter);
    printf("\n DOCSIS_IP_SYS_UPTIME = %d\n", diagnostic_parameter.sys_up_time);
#endif
}
#endif


