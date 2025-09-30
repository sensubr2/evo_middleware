/*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Generic
*  Task/Module Name    : Network Wrapper
*  File Name           : cmstatus.c
*  Author              : Felix J.
*  Originated          :
*
*  Description         : Contains functions that enable the STB to check the 
*                             status of the CM i.e. whether it is online or offline.
*                             This is accomplished by performing a SNMP GET from 
*                             the Cable Modem MIB
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* ULive01271204 */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e578 -e148 -e38*/

#include<stdio.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<arpa/inet.h>
#include<sys/select.h>
#include<sys/time.h>
#include<sys/types.h>
#include<unistd.h>
#include<string.h>
#include<stdlib.h>
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"

/* network wrapper include */
#include "nwtype.h"
#include "nwapi.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e578 +e148 +e38*/

typedef enum _cmstatus
{
    CM_ACQUIRED_PRIVATEIP=0,
	CM_ACQUIRED_PUBLICIP,
	CM_NOT_CM_DEVICE
}CMSTATUS;


#ifndef OK
#define OK 1
#endif

#ifndef NOT_OK
#define NOT_OK 0
#endif


typedef unsigned long oid;

/* Additionals*/
#define MAX_INCOMING_PACKET_SIZE (512)
#define SNMPPORT                 (161)
#define SNMP_QUERY_ADDRESS  "192.168.100.1"
#define SNMPTIMEOUT_SEC          (1)
#define SNMPTIMEOUT_MICRO_SEC    (0)
#define SNMP_NO_ERROR            (0)
#define PDU_LENGTH               (20)
#define REQUEST_ID               (23)
#define ERROR_ID                 (27)
#define SEQUENCE_LENGTH1         (32)
#define SEQUENCE_LENGTH2         (34)
#define OID_START                (35)
#define TEMPLATE_PACKET_LENGTH_FOR_GET (47)
#define OID_TYPE                 (06)
#define TM_SNMP_MAX_NAME_LEN            (128) /* number subid's in objid */
#define ASN_LONG_LEN             (0x80)




typedef const char  * PFCCHAR;
typedef char  * PFCHAR;


typedef unsigned short STATUS;


static int buildGetSNMPPacket(oid * oidPtr,int oidLen, UBYTE *pduBuffer);
static unsigned char *asn_build_objid (unsigned char *data, int *datalength,unsigned char type, oid * objid, int objidlength);
static unsigned char *asn_build_header (unsigned char *data,int *datalength,unsigned char type,int length);  
static unsigned char *asn_build_length (unsigned char *data,int *datalength,int length);
static long getSNMPLong(UBYTE *data, USHORT size);

  
static STATUS GetCMSNMPIf(oid *query, int querylen, UBYTE **result, USHORT *length, UBYTE *pdu, int cmSNMPsd);
static CMSTATUS GetExternalCMStatus(int cmSNMPsd);
static int initCMSNMPIf(void);

static void killCMDSNMPIf(int cmSNMPsd);


NW_STATUS MWGetCMStatus(NW_UINT32_T * const carrier)
{
    NW_STATUS ret_val = NWS_NOT_OK;
    CMSTATUS cm_status = CM_NOT_CM_DEVICE;
    int      cmSNMPsd = -1;
    
    cmSNMPsd = initCMSNMPIf();
    
    if( cmSNMPsd < 0 )
    {
        ret_val = NWS_NOT_OK;
    }
    else
    {
        cm_status =  GetExternalCMStatus(cmSNMPsd);
    
        if( cm_status == CM_NOT_CM_DEVICE)
        {
            /* Some times we get CM_NOT_CM_DEVICE when CM goes offline
                     set the carrier as NW_MEDIA_CARRIER_OFF */
            *carrier = NW_MEDIA_CARRIER_OFF;
            ret_val = NWS_NOT_OK;
        }
        else
        {
            if( cm_status == CM_ACQUIRED_PUBLICIP)
            {
                *carrier = NW_MEDIA_CARRIER_DETECTED;
                
            }
            else
            {
                *carrier = NW_MEDIA_CARRIER_OFF;
                
            }
            ret_val = NWS_OK;
        }
    }
    killCMDSNMPIf(cmSNMPsd);
    return ret_val;
}

/* end */

static CMSTATUS GetExternalCMStatus(int cmSNMPsd)
{  
    UBYTE  *data;
    USHORT size;
    CMSTATUS cm_status = CM_ACQUIRED_PRIVATEIP;
    oid docsDevServerBootState[11] = {1, 3, 6, 1, 2, 1, 69, 1, 4, 1, 0}; /*OID to check CM status*/
    UBYTE    pduBuffer[MAX_INCOMING_PACKET_SIZE];

    if(GetCMSNMPIf(docsDevServerBootState, 11, &data, &size, pduBuffer, cmSNMPsd) == OK)
    {
        CM_MSG(("GetExternalCMStatus: cable modem present!!"));

        if(getSNMPLong(data,size) == (int)CM_ACQUIRED_PUBLICIP)    /* 1= operational for this OID*/
        {
               CM_MSG(("GetExternalCMStatus: modem has finished connecting"));
               cm_status = CM_ACQUIRED_PUBLICIP;
        }
        else
        {
            CM_MSG(("GetExternalCMStatus: modem has NOT finished connecting"));
        }
    }
    else
    {
        CM_MSG(("GetExternalCMStatus: This is not a cable modem"));
        cm_status = CM_NOT_CM_DEVICE;
    }

    return(cm_status);
}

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
static int initCMSNMPIf(void)
{

    int failed = 0;
    int cmSNMPsd = -1;

    cmSNMPsd = socket(AF_INET, SOCK_DGRAM, 0);

    if ( cmSNMPsd < 0)
    {
        
        CM_ERR(("initCMSNMPIf: Socket creation Failed"));
        failed = 1;
    }

   
    if(failed == 1)
    {
        /* We'll need to reiniatalise the socket as it didn't work this time for some reason */
        cmSNMPsd = -1;
    }
    return cmSNMPsd;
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
static void killCMDSNMPIf(int cmSNMPsd)
{
    if (cmSNMPsd != -1)
    {
        /* All done. Close the socket */
        /*We dont really need to check for return value of close*/
        (void)close(cmSNMPsd);
    }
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
static STATUS GetCMSNMPIf(oid *query, int querylen, 
                            UBYTE **result, USHORT *length,
                            UBYTE * pduBuffer, int cmSNMPsd)
{
    fd_set       f_read;
    struct timeval        wait_time;
    int                    len1 = 0;
    int                    len2 = 0;
    USHORT                status = NOT_OK;
    UBYTE                count = 0;
    UBYTE               *ptr = 0;
    unsigned int         length_addr = 0;
    struct sockaddr_in     addr;


    if( cmSNMPsd == -1 ) 
    {
       CM_MSG(("GetCMSNMPIf: Check the socket descriptor"));
    }
    else
    {
        memset(&addr,0,sizeof(addr));

        /* Empty the PDU Tx/Recv buffer - we don't want any bits of the old packet
                  left in the buffer. */
        memset(pduBuffer, 0, MAX_INCOMING_PACKET_SIZE);
        CM_MSG(("GetCMSNMPIf In GetCMSNMPIf\n"));

        /* Build a GET-REQUEST PDU in the pdu buffer */
        len1 = buildGetSNMPPacket(query, querylen, pduBuffer);
          CM_MSG(("wx  buildGetSNMPPacket exit\n"));
        do
        {

            addr.sin_family = AF_INET;
            addr.sin_port = htons(SNMPPORT);
            addr.sin_addr.s_addr = inet_addr(SNMP_QUERY_ADDRESS);
            
            /* Send the SNMP GET to address */
            len2 = sendto(cmSNMPsd,(PFCCHAR)pduBuffer, (unsigned int)len1, 0, (struct sockaddr *)&addr, sizeof(struct sockaddr_in));
                    
            len1 = len2;
            len2 = 0;
            if (len1 <= 0)
            {
                CM_ERR(("GetCMSNMPIf: ERROR UNABLE TO SEND DATA!!"));
                break;
            }
            FD_ZERO(&f_read);
            FD_SET(cmSNMPsd, &f_read);



            /* Wait for a max of SNMPTIMEOUT seconds for the CM to reply */
            /* Set up the timeout values for the socket */


            wait_time.tv_sec = SNMPTIMEOUT_SEC;
            wait_time.tv_usec = SNMPTIMEOUT_MICRO_SEC;

            /* Wait to see if we timeout or recv data */
            if (select(cmSNMPsd+1, &f_read, 0, 0, &wait_time) > 0)

            {
                /* Wait to receive the SNMP RESPONSE */
                length_addr = sizeof(struct sockaddr_in);
                len2 = recvfrom(cmSNMPsd,
                                    (PFCHAR)pduBuffer,
                                    MAX_INCOMING_PACKET_SIZE,
                                    0,
                                    (struct sockaddr *)&addr,
                                    &length_addr);
                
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
                                *length = (USHORT)(*length << 7);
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
                    CM_ERR(("GetCMSNMPIf: recieve was NOT successful!"));
                }
            }
            else
            {
                CM_ERR(("GetCMSNMPIf: select was NOT successful!!"));
            }
        }while(FALSE);
    }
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
static int buildGetSNMPPacket(oid *oidPtr, int oidLen, UBYTE *pduBuffer)
{
    int space  = 0;
    static UBYTE    requestId = 1;
    UBYTE sendGetPacket[] = {
            0x30, 0x2D, 0x02, 0x01, 0x00, 0x04, 0x0c,  'g',    /* Changed the SNMP read Community string  */
            'N',  '3',  '0',  't',  'r',  'V',  'W',  '0',    /*         from 'public' to 'gN30trVW04dy' */
            '4',  'd',  'y', 0xa0, 0x1a, 0x02, 0x02, 0x16,
            0x6e, 0x02, 0x01, 0x00, 0x02, 0x01, 0x00, 0x30,
            0x0e, 0x30, 0x0c, 0x06, 0x08, 0x2b, 0x06, 0x01,
            0x02, 0x01, 0x01, 0x01, 0x00, 0x05, 0x00, 0x00,
            0x00, 0x00 };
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
    pduBuffer[SEQUENCE_LENGTH2] = (UBYTE)(((MAX_INCOMING_PACKET_SIZE) - (TEMPLATE_PACKET_LENGTH_FOR_GET)) - (space)) + (2); 
    /* LEN2 */
    pduBuffer[SEQUENCE_LENGTH1] = (pduBuffer[SEQUENCE_LENGTH2]) + 2;
    if( requestId == 0 )
    {
        requestId = 1;
    }
    /* Increment the request Id number */
    pduBuffer[REQUEST_ID] = requestId;
    requestId++;

    /* Write the empty result space at the end of the packet */
    *pkt++ = 0x05;    
    *pkt++ = 0x00;

    /* Update the PDU length - pkt now points to the byte after the packet */
    pduBuffer[PDU_LENGTH] = (UBYTE)((pkt-pduBuffer)-(PDU_LENGTH))-1;

/*    
    DEBUG_ERROR("buildSNMPPacket : REQUEST_ID is : ", EBS_INT1, requestId-1, 0);
    DEBUG_ERROR("buildSNMPPacket : SEQUENCE_LENGTH1 is : ", EBS_INT1, pduBuffer[SEQUENCE_LENGTH1], 0);
    DEBUG_ERROR("buildSNMPPacket : SEQUENCE_LENGTH2 is : ", EBS_INT1, pduBuffer[SEQUENCE_LENGTH2], 0);
    DEBUG_ERROR("buildSNMPPacket : PDU_LENGTH is : ", EBS_INT1, pduBuffer[PDU_LENGTH], 0);
*/    

    pduBuffer[1] = (UBYTE)(pkt - pduBuffer) - 2;

    /* Return the length of our SNMP packet */
    return (pkt - pduBuffer);
}



/*
 * asn_build_objid - Builds an ASN object identifier object containing the
 * input string.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the beginning of the next object.
 *
 *  Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.

  unsigned char * asn_build_objid(
      unsigned char     *data         IN - pointer to start of object
      int        *datalength   IN/OUT - number of valid bytes left in buffer
      int        type         IN - asn type of object
      oid        *objid        IN - pointer to start of input buffer
      int         objidlength  IN - number of sub-id's in objid
 */
unsigned char *
asn_build_objid (unsigned char *data, int *datalength,
                 unsigned char type, oid * objid, int objidlength)
{
/*
 * ASN.1 objid ::= 0x06 asnlength subidentifier {subidentifier}*
 * subidentifier ::= {leadingbyte}* lastbyte
 * leadingbyte ::= 1 7bitvalue
 * lastbyte ::= 0 7bitvalue
 */
    int asnlength;
    register oid *op = objid;
/***
    unsigned char objid_size[TM_SNMP_MAX_NAME_LEN ];
***/
    unsigned char *objid_size;
    register unsigned long objid_val;
    unsigned long first_objid_val;
    register int i;

    objid_size = (unsigned char *)malloc(TM_SNMP_MAX_NAME_LEN * sizeof(char));
    if(!objid_size)
        return NULL;
    /* check if there are at least 2 sub-identifiers */
    if (objidlength < 2)
    {
        /* there are not, so make OID have two with value of zero */
        objid_val = 0;
        objidlength = 2;
    }
    else
    {
        /* combine the first two values */
        objid_val = (op[0] * 40) + op[1];
        op += 2;
    }
    first_objid_val = objid_val;

/* calculate the number of bytes needed to store the encoded value */
    for (i = 1, asnlength = 0;;)
    {
        if (objid_val < (unsigned) 0x80)
        {
            objid_size[i] = 1;
            asnlength += 1;
        }
        else if (objid_val < (unsigned) 0x4000)
        {
            objid_size[i] = 2;
            asnlength += 2;
        }
        else if (objid_val < (unsigned) 0x200000)
        {
            objid_size[i] = 3;
            asnlength += 3;
        }
        else if (objid_val < (unsigned) 0x10000000)
        {
            objid_size[i] = 4;
            asnlength += 4;
        }
        else
        {
            objid_size[i] = 5;
            asnlength += 5;
        }
        i++;
        if (i >= (int) objidlength)
            break;
        objid_val = *op++;
    }

    /* store the ASN.1 tag and length */
    data = asn_build_header (data, datalength, type, asnlength);
/**if(_asn_build_header_check("build objid", data, *datalength, asnlength))**/
    if (data == 0)
    {
        free(objid_size);
        return NULL;
    }

    /* store the encoded OID value */
    for (i = 1, objid_val = first_objid_val, op = objid + 2;
         i < (int) objidlength; i++)
    {
        if (i != 1)
            objid_val = *op++;
        switch (objid_size[i])
        {
        case 1:
            *data++ = (unsigned char) objid_val;
            break;

        case 2:
            *data++ = (unsigned char) ((objid_val >> 7) | 0x80);
            *data++ = (unsigned char) (objid_val & 0x07f);
            break;

        case 3:
            *data++ = (unsigned char) ((objid_val >> 14) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 7) & 0x7f) | 0x80);
            *data++ = (unsigned char) (objid_val & 0x07f);
            break;

        case 4:
            *data++ = (unsigned char) ((objid_val >> 21) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 14) & 0x7f) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 7) & 0x7f) | 0x80);
            *data++ = (unsigned char) (objid_val & 0x07f);
            break;

        case 5:
            *data++ = (unsigned char) ((objid_val >> 28) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 21) & 0x7f) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 14) & 0x7f) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 7) & 0x7f) | 0x80);
            *data++ = (unsigned char) (objid_val & 0x07f);
            break;
        default:
            break;
        }
    }

    /* return the length and data ptr */
    *datalength -= asnlength;
    free(objid_size);
    return data;
}



/*
 ** asn_build_header
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(IN)        - asn type of object;
 *                      length(IN)      - length of object;
 *
 *  DESCRIPTION: 	Builds an ASN header for an object with the ID and
 * 			length specified.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

static unsigned char *
asn_build_header(
    unsigned char *data,/* IN - pointer to start of object */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char type, /* IN - ASN type of object */
    int length)         /* IN - length of object */
{
    if (*datalength < 1)
        return 0;

    *data++ = type;
    (*datalength)--;

    return (asn_build_length(data, datalength, length));
}

/*
 ** asn_build_length
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      length(IN)      - length of object;
 *
 *  DESCRIPTION:        Builds an ASN header for an object with the 
 *                      length specified.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

static unsigned char *asn_build_length (unsigned char *data,int *datalength,int length)
{
    unsigned char *start_data = data;

    /* no indefinite lengths sent */
    if (length < 0x80)
    {
        if (*datalength < 1)
        {
            //tm_snmp_log_msg0 ("build_length\n");
            return 0;
        }
        *data++ = (unsigned char) length;
    }
    else if (length <= 0xFF)
    {
        if (*datalength < 2)
        {
            //tm_snmp_log_msg0 ("build_length\n");
            return 0;
        }
        *data++ = (unsigned char) (0x01 | ASN_LONG_LEN);
        *data++ = (unsigned char) length;
    }
    else
    {                           /* 0xFF < length <= 0xFFFF */
        if (*datalength < 3)
        {
            //tm_snmp_log_msg0 ("build_length\n");
            return 0;
        }
        *data++ = (unsigned char) (0x02 | ASN_LONG_LEN);
        *data++ = (unsigned char) (((unsigned)length >> 8) & 0xFF);
        *data++ = (unsigned char) (length & 0xFF);
    }
    *datalength -= (int) (data - start_data);
    return data;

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
static long getSNMPLong(UBYTE *data, USHORT size)
{
    LONG tmp = 0;
    USHORT loop = 0;

    for(loop = 0; loop < size; loop++)
    {
        tmp = (int)((unsigned)tmp << 8);
        tmp += data[loop];
    }

    return(tmp);
}




