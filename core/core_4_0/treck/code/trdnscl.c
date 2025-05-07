/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.0
*  Task/Module Name    : DNS client
*  File Name           : trdnscl.c
*  Author              : Jeremy Samways
*  Originated          : 29 August 2001
*
*  Description         : DNS client - support for gethostbyname
*                        Read RFC1035 for a full explanation.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.7  $$Author:   THOMASN  $$Date:   Aug 19 2003 11:57:44  $
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "ucos.h"
#include "trsocket.h"
#include "trmacro.h"
#include "trdnscl.h"
#include "trdebug.h"
#include "trtype.h"
#include "trproto.h"
#ifdef CDI
#ifndef TRECK_DHCP_CLIENT_CDI
#include "nwtype.h"
#include "nwapi.h"
#endif
#endif

#include "apixdbg.h"

#include "coredbg.h"

/*
 * Forward references
 */

PFHOSTENT gethostbyname (char *name);

void dnsInitHostent          (PFHOSTENT p_host);
static int  dnsGetHostByName(struct hostent *p_host,
                            char *hostname,
                            unsigned long server_index);
int getNumberOfDnsServer(void);

extern STATUS UtilDNSFindInCache(BYTE* fqdn , HOSTENT** p_host);
extern STATUS UtilDNSAddToCache(BYTE* fqdn , HOSTENT* p_host, BOOLEAN bDottedDecimal);
extern STATUS UtilDNSUpdateToCache(BYTE* fqdn , HOSTENT* p_host, BOOLEAN bDottedDecimal);
extern STATUS UtilDNSSetHostByName(BYTE* name , ULONG ip_addr);

/***********************************************************************/

static ULONG       theServerList[DNSMAXSERVERS + 1];

/****************************************************************************
 *
 *  Function Name : sethostbyname
 *  Description   : Stores the IP address and corresponding host name in cache. This function
 *                       is used for the host names whose ip address is not in DNS server.
 *                       TTL value for this host name is not valid. This is equivalent to host.cfg in linux
 *
 *  Input Params  : name -  Fully qualified domain name
 *              ipaddress - Ip address corresponding to name
 *
 *  Output Params :
 *  Changes       :
 *  Returns       : 0 Success or -1 Failure
 *
 ******************************************************************************/
int sethostbyname(char *name, ULONG ipaddr)
{
    int        ret_val = -1;

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "sethostbyname Entrying",
               "name = %s ipaddress = %u",name == NULL?"NULL":name,ipaddr));

    /* Make sure the cache is initialised and a valid name is sent */
    if(NULL == name)
    {
        ret_val = -1;
    }
    else
    {
        if(OK == UtilDNSSetHostByName(name,ipaddr))
        {
            ret_val = 0;
        }
    }

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "sethostbyname ",
               "Exiting  ret_val = %d", ret_val));

    return ret_val;
}
/****************************************************************************
 *
 *  Function Name : dnsresolvename
 *  Description   : Resolves the fqdn synchronously
 *
 *  Input Params  : name -  Fully qualified domain name
 *              host - Ip address corresponding to name
 *           bDottedDecimal :- out param indicating if the fqdn was dotted decimal or not
 *
 *  Output Params :
 *  Changes       :
 *  Returns       : 0 Success or -1 Failure
 *
 ******************************************************************************/
UBYTE dnsresolvename (char *name, HOSTENT  *host , BOOLEAN* bDottedDecimal)
{
    LONG       no_of_dns_servers = 0;
    USHORT      indx  = 0;
    ULONG       ip_addr = 0;
    UBYTE status = NOT_OK;

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "dnsresolvename ","Entrying"));

    *bDottedDecimal = FALSE;

    /*if the ip address is in dotted decimal notation. inet_aton()  and add to cache*/
    if((ip_addr = inet_aton(name)) != 0)
    {
        host->ip_addr.s_un.s_addr = ip_addr;
        host->h_ttl = MIN_TTL;
        host->h_addrtype = AF_INET;
        host->h_length = DNSIPADDRSIZE;
        *bDottedDecimal = TRUE;
        status = OK;
    }
    else
    {
        /*if ip address is not in dotted decimal and is a FQDN then send a DNS
        request for each of the DNS servers. in the DNS response the ip addr
        will be received*/
        TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "dnsresolvename() ",
                   "going to DNS server to resolve name string=%s",name));

        /* Fet the number of registered dns servers */
        no_of_dns_servers = getNumberOfDnsServer();

        while(indx < no_of_dns_servers)
        {
            /* Send a request to the server number = indx*/
            if(dnsGetHostByName(host, name,indx) == 0)
            {
                /* We got a response so add it to the cache */
                status = OK;
                break;
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_WARNING,
                         INS_FILE_LINE,
                         "dnsresolvename() ",
                         "ERROR: Name could not be resolved by DNS Server number %d  ",indx
                        ));

                indx++;
            }
        }
    }

        TRECK_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "dnsresolvename() ",
                   "going to DNS server to resolve name END : status: %d",status));

    /* Return the host details */
    return status;
 }

/****************************************************************************
 *
 *  Function Name : forcedgethostbyname
 *  Description   : Discover the IP address of a host given the fully
 *                  qualified domain name by always querying from DNS
 *                  server and never taking from cache.
 *  Input Params  : name[in] -  Fully qualified domain name
 *
 *  Output Params :
 *  Changes       :
 *  Returns       : A hostent structure containing the IP address, or NULL.
 *
 ******************************************************************************/

PFHOSTENT forcedgethostbyname(char *name)
{
    UBYTE status = NOT_OK;
    STATUS      dns_cache_add_status = NOT_OK;
    HOSTENT     host;
    PFHOSTENT   p_host = NULL;
    BOOLEAN bdotteddecimal = FALSE;
    /* CQ978339 */
    struct sal_un_in_addr temp_addr[CFG_MAX_HX_ADDRS-1];

    /* Make sure the cache is initialised and a valid name is passed*/
    if((NULL == name) || (*name == '\0'))
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "forcedgethostbyname() ",
                "Error. Invalid parameters passed"));

        return NULL;
    }

    dnsInitHostent(&host);

    /*CQ978339 We need to initialize h_addr_list[1] and [2]  here else
      if multiple IP addresses are available for this host it won't
      be parsed .
      Note : This is because DNS client stores the first IP address
      in ip_addr variable in HOSTENT structure itself */

    /* CQ 992431  */
    memset(temp_addr, 0 , sizeof(temp_addr));

    host.h_addr_list[1] = (PFCHAR)(&temp_addr[0]);
    host.h_addr_list[2] = (PFCHAR)(&temp_addr[1]);

    status = dnsresolvename(name,&host,&bdotteddecimal);

    if(OK == status)
    {
        dns_cache_add_status = UtilDNSUpdateToCache(name,&host,bdotteddecimal);
    }

    if(OK == dns_cache_add_status)
    {
        if(OK == UtilDNSFindInCache(name,&p_host))
        {
            TRECK_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "forcedgethostbyname() ",
                    "host name = %s resolved", name));
        }
    }

    return p_host;

}

/****************************************************************************
 *
 *  Function Name : gethostbyname
 *  Description   : Discover the IP address of a host given the fully
 *                  qualified domain name.
 *
 *  Input Params  : name[in] -  Fully qualified domain name
 *
 *  Output Params :
 *  Changes       :
 *  Returns       : A hostent structure containing the IP address, or NULL.
 *
 ******************************************************************************/
PFHOSTENT gethostbyname (char *name)
{
    PFHOSTENT   p_host = NULL;
    HOSTENT     host;
    STATUS      dns_cache_add_status = NOT_OK;
    UBYTE status = NOT_OK;
    BOOLEAN bDottedDecimal = FALSE;
    struct sal_un_in_addr temp_addr[CFG_MAX_HX_ADDRS-1];

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "gethostbyname Entrying",
               "name = %s ", (name == NULL?"NULL":name)));

    /* Make sure the cache is initialised and a valid name is passed*/
    if((NULL == name) || (*name == '\0'))
    {
        return NULL;
    }

    dnsInitHostent(&host);

    if(OK == UtilDNSFindInCache(name,&p_host))
    {
        TRECK_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "gethostbyname() ",
                "host name = %s already in cache", name));
    }
    else
    {

        /* CQ978339 We need to initialize h_addr_list[1] and [2]  here else
          if multiple IP addresses are available for this host it won't
          be parsed .
          Note : This is because DNS client stores the first IP address
          in ip_addr variable in HOSTENT structure itself */

        /* CQ 992431  */
        memset(temp_addr, 0 , sizeof(temp_addr));

        host.h_addr_list[1] = (PFCHAR)(&temp_addr[0]);
        host.h_addr_list[2] = (PFCHAR)(&temp_addr[1]);

        status = dnsresolvename(name,&host,&bDottedDecimal);

        if(OK == status)
        {
            dns_cache_add_status = UtilDNSAddToCache(name,&host,bDottedDecimal);
        }

        if(OK == dns_cache_add_status)
        {
            if(OK == UtilDNSFindInCache(name,&p_host))
            {
                TRECK_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "gethostbyname() ",
                        "host name = %s retreived from cache", name));
            }
        }
    }

    /* Return the host details */
    return p_host;
 }

/****************************************************************************
 *
 *  Function Name : buildQuestion
 *  Description   : Fills in the question section of a DNS request. This
 *                  naturally includes the hostname we are trying to discover
 *                  the IP address for.
 *
 *  Input Params  : hostname -  Fully qualified domain name
 *                  questsec -  Pointer to the question section of the packet
 *
 *  Output Params : questsec -  The completed question section of the packet.
 *  Changes       :
 *  Returns       : The number of bytes in the question section.
 *
 ******************************************************************************/
static int buildQuestion(char *hostname, char *questsec)
{
    char *src, *dest, *lengthOctet;
    word len = 0; /* Needs to be bigger than 255 for error check ! */
    src            = hostname;
    dest           = questsec;
    lengthOctet    = questsec;

    dest++;

    do
    {
        /* Copy up until NULL or full stop */
        while(*src && *src != '.')
        {
            *dest++ = *src++;
            len++;
        }

       /* Insert the length octet */
        *lengthOctet = (char)len;

        /* Check for error */
        if(len > 255) return -1;

        /* Reset the length counter */
        len = 0;

        /* Terminate just in case this is the last time thru ! */
        *dest = 0;

        /* Point at the new length octet */
        lengthOctet = dest;

        /* Skip the . */
        src++;
        dest++;


    } while( *(src-1) );

    *dest++ = 0x0;
    *dest++ = DNSTYPEA;
    *dest++ = 0x0;
    *dest++ = DNSIN;

    return(dest - questsec);
}

/****************************************************************************
 *
 *  Function Name : buildPacket
 *  Description   : Create a DNS request packet.
 *
 *  Input Params  : packet   -  An empty packet
 *                  hostname -  Hostname to find address for.
 *
 *  Output Params : packet   -  A complete DNS packet.
 *  Changes       :
 *  Returns       : Number of bytes to send.
 *
 ******************************************************************************/
static int buildPacket(DNSPACKET *packet, char *hostname)
{
    int size = 0;
    static int magic = 664;

    /* Build the header */
    /* Increment the packet identifier each time we do a dns request */
    packet->h.ident   = magic++;
    packet->h.flags   = sal_htons(DNSRD);
    packet->h.qdcount = sal_htons(0x01);
    packet->h.ancount = 0;
    packet->h.nscount = 0;
    packet->h.arcount = 0;

    /* build the question section */
    size = buildQuestion(hostname, (char*)packet->x);

    /* Return the total size of the packet */
    size += sizeof(DNSHEAD);

    return(size);
}

/****************************************************************************
 *
 *  Function Name : decodeDomainName
 *
 *  Description   : Copy the packed domain name to the specified destination,
 *                  using any pointers contained within the data. The data
 *                  is encoded as a length octet and then a series of chars.
 *                  To save space in DNS replies, the name server will avoid
 *                  storing duplicate domain strings by creating pointers in
 *                  the data to other domain strings. Pointers are held in
 *                  two consecutive data bytes. These pointers can be
 *                  identified by checking the top two bits of a data byte
 *                  for 11000000.The rest of the bits are used to hold an
 *                  offset to the string to be copied.
 *
 *  Input Params  : src    -    Pointer to an encoded domain string
 *                  dest   -    Buffer to copy decoded string into
 *                  packet -    Pointer to the start of the packet.
 *
 *  Output Params :
 *  Changes       :
 *  Returns       : Pointer to the end of the packed string.
 *
 *
 *  POINTER EXAMPLE :  a pointer to a domain string 26 bytes
 *  from the start of the packet.
 *
 *         +---+---+---+---+---+---+---+---+
 *         | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
 *         +---+---+---+---+---+---+---+---+
 *         |      0xC      |      0x0      |
 *         +---------------+---------------+
 *
 *         +---+---+---+---+---+---+---+---+
 *         | 0 | 0 | 0 | 1 | 1 | 0 | 1 | 0 |
 *         +---+---+---+---+---+---+---+---+
 *         |      0x1      |      0xA      |
 *         +---------------+---------------+
 *
 *
 *  PACKED STRING EXAMPLE :
 *  Normal packed domain strings are comprised of a length
 *  octet and then 'length' characters.
 *
 *
 *     04 72 62 73 31 06 76 69 72 74 75 61 03 63 6f 6d 02 62 72 00
 *      ^              ^                    ^           ^        ^
 *      |  r  b  s  1  |  v  i  r  t  u  a  |  c  o  m  |  b  r  |
 *
 *      Length         Length               Length      Length   End
 *
 *
 ******************************************************************************/
static byte *decodeDomainName(byte *src, byte *dest, byte *packet)
{
    byte *saved = 0;
    int i, j;
    word ptr;

    /* Unpack the string accounting for pointers within it */
    while(*src)
    {
        i = *src;

        /* If the top two bits are set then we found a pointer */
        if(((*src) & 0xc0) == 0xc0)
        {

            /* extract it */
            ptr = ((*src++ & 0x3f) * 256);
            ptr += (*src++);

            /* If this is the first time we are following a pointer then we need to save
               our original position within the data. */
            if(!saved)
            {

                saved = src;
            }

            /* Calculate a real pointer */
            src = (byte*)packet + ptr;

            /* So copy it to the buffer */
            i = *src;

        }

        /* Copy the ASCII and put the dots back in */
        /* 4rbs16virtua3com2br */
        /* rbs1.virtua.com.br  */

        src++;
        for(j = 0; j < i; j++)
        {
           *(dest++) = *(src++);
        }
        *dest++ = '.';
    }
    dest--;
    *dest = '\0';

    /* If we followed a pointer to another domain string, restore the src pointer so that it
       points to the next bit of data in the packet. */
    if(saved)
    {
        src = saved;
    }
    else
    {
        src++;
    }
	
    return src;
}

/****************************************************************************
 *
 *  Function Name : extractRecord
 *
 *  Description   : A DNS response packet contains a series of resource
 *                  records. This function extracts the next record from
 *                  the packet and updates the pointer to point at the next
 *                  resource record.
 *
 *  Input Params  : packet   -  A packet
 *                  recstart -  Pointer to the start of the next RR
 *                  resrec   -  Resource record structure to fill in.
 *
 *  Output Params :
 *  Changes       :
 *  Returns       : Pointer to the next resource record
 *
 *
 *   A resource record is stored in memory like this :
 *
 *                                    1  1  1  1  1  1
 *      0  1  2  3  4  5  6  7  8  9  0  1  2  3  4  5
 *    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
 *    |                                               |
 *    /                                               /
 *    /                      NAME                     /
 *    |                                               |
 *    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
 *    |                      TYPE                     |
 *    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
 *    |                     CLASS                     |
 *    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
 *    |                      TTL                      |
 *    |                                               |
 *    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
 *    |                   RDLENGTH                    |
 *    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--|
 *    /                     RDATA                     /
 *    /                                               /
 *    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
 *
 *
 ******************************************************************************/
static byte *extractRecord(byte *packet, byte *recstart, DNSRESREC *resrec )
{
    int i;
    byte *src, *dest, buff[DNSNAMELEN];

    memset(resrec, 0, sizeof(DNSRESREC));

    src  = recstart;
    dest = resrec->rname;

    /* RNAME  (Resource name)*/
    src = decodeDomainName(src, dest, packet);

    /* RTYPE  (Type of record A = address, CNAME = alias) */
    resrec->rtype    = ((*src++) * 256);
    resrec->rtype    +=(*src++);

    /* RCLASS (Class of address DNSIN = internet addresses) */
    resrec->rclass   = ((*src++) * 256);
    resrec->rclass   +=(*src++);

    /* RTTL (Time-to-live in seconds) */
    /*
     * CQ 4729: Fix compiler warning about implicit narrowing cast.
     */
    resrec->rttl     = ((dword)(*src++) * 16777216);
    resrec->rttl     +=((dword)(*src++) * 65536);
    resrec->rttl     +=((dword)(*src++) * 256);
    resrec->rttl     += (dword)(*src++);

    /* RDLENGTH (Number of bytes in rdata) */
    resrec->rdlength = ((*src++) * 256);
    resrec->rdlength +=(*src++);

    /* Copy the RDATA section of the record */
    for(i = 0;i < resrec->rdlength; i++)
    {
        buff[i] = *src++;
    }
    if(resrec->rclass == DNSIN)
    {
        if(resrec->rtype == DTYPECNAME)
        {

            /* We found an alias so fill in the details in the rdata field */
            decodeDomainName(buff, resrec->rdata, packet);

        }
        else if(resrec->rtype == DNSTYPEA)
        {

            /* We found an IP address so copy it to rdata */
            memcpy(resrec->rdata, buff, DNSIPADDRSIZE);
        }
    }

    return src;
}

/****************************************************************************
 *
 *  Function Name : interpretPacket
 *  Description   : Interpret the DNS response packet. Extract the data we
 *                  need from it, and fill in a hostent structure.
 *
 *  Input Params  : packet   -  The incoming packet
 *                  p_host   -  Pointer to the host entry
 *
 *  Output Params :
 *  Changes       :
 *  Returns       : 0 for success, -1 on failure.
 *
 *  A DNS message is organised like this :
 *
 *    +---------------------+
 *    |        Header       |
 *    +---------------------+
 *    |       Question      | the question for the name server
 *    +---------------------+
 *    |        Answer       | RRs answering the question
 *    +---------------------+
 *    |      Authority      | RRs pointing toward an authority
 *    +---------------------+
 *    |      Additional     | RRs holding additional information
 *    +---------------------+
 *
 *    RR = Resource Record.
 *
 *    (This diagram is nicked from RFC 1035)
 *
 ******************************************************************************/
static int interpretPacket(DNSPACKET *packet, HOSTENT *p_host)
{
    DNSRESREC resr;
    int ret = -1, i, aliases, addresses;
    byte *packptr = (byte *)&packet->x;

    aliases = 0;
    addresses = 0;

    packet->h.ancount = sal_ntohs(packet->h.ancount);

    /* CQ978339 : We initialize the ttl to zero */
    p_host->h_ttl = 0;

    /* Skip the question */
    while(*packptr++);

    /* Skip QTYPE, QCLASS */
    packptr+=4;

    /* For each answer */
    for(i = 0; i < packet->h.ancount; i++)
    {
        packptr = extractRecord((byte*)&packet->h, packptr, &resr);

        /* Iterate through answers until Ip address found */
        if(resr.rclass == DNSIN)
        {
            if(resr.rtype == DNSTYPEA)
            {
                /* Fill in hostent structure */
                ret = 0;

                if(addresses == 0)
                {
                    /* CQ978339 We always copy the first IP address to ip_addr of HOSTENT because
                       the caller might have not allocated memory for h_addr_list */

                    memcpy(&p_host->ip_addr.s_un.s_addr, &(resr.rdata[0]), DNSIPADDRSIZE);
                    p_host->h_addrtype = AF_INET;
                    addresses++;
                }
                else if((addresses < CFG_MAX_HX_ADDRS) && (NULL != p_host->h_addr_list[addresses]))
                {
                    /*CQ978339 Copy the remaninig addresses only if caller has allocated memory for the same */
                    memcpy(p_host->h_addr_list[addresses] , &(resr.rdata[0]) , DNSIPADDRSIZE);
                    addresses++;
                }

                /* Fill TTL(secs) in hostent structure */
                /* CQ978339 Note : If we have multiple IP addresses for a domain each with a
                   different TTL then we consider the least TTL for all the IP addresss */

                if((0 == p_host->h_ttl )|| (resr.rttl < p_host->h_ttl))
                {
                    p_host->h_ttl = resr.rttl;
                }
            }
            else if(resr.rtype == DTYPECNAME)
            {
                /* We only have room for the first alias. It would
                   be nicer to store all the aliases in a static array
                   and then point the hostent structure at them. */

                if(aliases == 0)
                {
                    strncpy(p_host->alias, (const char*)resr.rdata, (CFG_DNS_NAME_LEN + 1));
                    p_host->alias[CFG_DNS_NAME_LEN]='\0';
                    aliases++;
                }
            }
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : dnsGetHostByName
 *
 *  Description   : Send a DNS request to a specific name server and await a
 *                  DNS response. Decode the response and fill in a hostent
 *                  structure with the IP address returned.
 *
 *  Input Params  : p_host   -  [out]Hostent structure to fill in.
 *                  hostname -  [in]Host we are trying to discover address of.
 *                  server_index -[in]index to server list
 *
 *  Output Params : p_host   -  A completed host entry
 *  Changes       :
 *  Returns       : 0 success, -1 failure
 *
 ******************************************************************************/
static int dnsGetHostByName(struct hostent *p_host,
                            char *hostname,
                            unsigned long server_index)
{
    int sd = INVALID_SOCKET;
    int funcRet = -1;
    ULONG last_select_time;
    ULONG time_difference;
    LONG packet_size;

    BOOLEAN done = FALSE;
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    ULONG retry = TRECK_DNS_RETRIES;
#else
    ULONG retry = 0;
#endif
    DNSPACKET *packet = NULL;
    TR_DNS_REQUEST send_req;
    TR_DNS_RESPONSE dns_response;

    struct fd_set   f_read;
    struct timeval  wait_time;

    do
    {
        /*frame the payload used to send request to DNS server*/
        send_req.dns_packet = &packet;
        send_req.fd = &sd;
        send_req.fqdn = hostname;

#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#ifdef ENABLE_ALTERNATE_DNS_SERVER_RETRY
        /* ULive01938533: CLONE of 1746126: [Viasat OTT MNT] To retry alternate 
    	DNS server , instead of trying 1st server for 3 times and the ...*/
    	send_req.server_index = retry % getNumberOfDnsServer();
#else
        send_req.server_index = server_index;
#endif
#else /* else of  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/
	/* invoke getValidDNSServerIndex() to get valid server index based on interface availability */
	retry = getValidDNSServerIndex(retry);
    	send_req.server_index = retry;		
#endif
        send_req.packet_size = &packet_size;

#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        /*Send the request to the DNS server*/
        if(TRUE == UtilTrSendDNSRequest(&send_req))
#else
        if((retry <= TRECK_DNS_RETRIES) && (TRUE == UtilTrSendDNSRequest(&send_req)))
#endif			
        {
               sal_fdzero((SAL_PFDSET)&f_read);
               sal_fdset(sd, (SAL_PFDSET)&f_read);

               /* Wait TRECK_DNS_TIMEOUT seconds for a reply */
               wait_time.tv_sec = TRECK_DNS_TIMEOUT;
               wait_time.tv_usec = 0;

               last_select_time = OSTimeGet();

                  /* Wait for it... */
           wait_on_loop:
               if (sal_select(sd + 1, (SAL_PFDSET)&f_read, 0, 0, (SAL_PCTIMEVAL)&wait_time) > 0)
               {
                   dns_response.dns_packet = packet;
                   dns_response.fd = &sd;
                   dns_response.fqdn = hostname;
                   dns_response.p_host = p_host;

                   done = UtilTrRetreiveDNSData(&dns_response);

                   if(TRUE == done)
                   {
                     funcRet = 0;
                   }
               }
               else if(sal_getlasterror() == E_INTR) /*This system call has been interrupted*/
               {
                    /*
                       When there is an interrupt we calculate the current time and find the
                       time we had been waiting for reply, if we still have some time left we
                       proceed waiting for the packet else we go ahead with next retry
                    */
                    time_difference = OSTimeGet() - last_select_time;

                    if((time_difference/100) < (ULONG)wait_time.tv_sec)
                    {

                        wait_time.tv_sec = (LONG)time_difference/100;
                        wait_time.tv_usec = 0;

                    }
                    else
                    {

                        wait_time.tv_sec = 0;
                        wait_time.tv_usec = 0;

                    }
                    if(wait_time.tv_sec > 0) /*Select interrupted within time out so jump to
                                               wait_on_loop and do select again for remaining time */
                    {
                        TRECK_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "dnsGetHostByName",
                                   "Interrupt occured during select trying select again"));

                       goto wait_on_loop;
                    }
               }

#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
               retry--;
               if((0 == retry) && (FALSE == done)) /* Check all retries are completed but still no success then make done=TRUE to come out */
#else
               retry++;
               if((retry > TRECK_DNS_RETRIES) && (FALSE == done)) /* Check all retries are completed but still no success then make done=TRUE to come out */
#endif
               {
                   TRECK_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "dnsGetHostByName",
                              "Maximum retries completed with no success"));

                   /*We have tried retry times to get the host and no success so go our of the do-while now */
                   done = TRUE;
               }
        }
        else
        {
            /*if send failed but some resources we not freed we need to
            free here*/
            if(sd != INVALID_SOCKET)
            {
                sal_closesocket(sd);
                sd = INVALID_SOCKET;
            }

            if(NULL != packet)
            {
                tfFreeRawBuffer((ttRawBufferPtr)packet );
                packet = NULL;
            }

            /*When dns servers are not set we must break out of loop*/

            done = TRUE;

            TRECK_MSG((CORE_SEVERITY_CRITICAL,
                       INS_FILE_LINE,
                       "dnsGetHostByName",
                       "ERROR in sending DNS Request"));
        }
    }while(!done);

    /*if receive succeded or failed( after all the retries )we need to free the
    resourced during sending here and receiving here*/
    if(sd != INVALID_SOCKET)
    {
        sal_closesocket(sd);
        sd = INVALID_SOCKET;
    }

    if(NULL != packet)
    {
        tfFreeRawBuffer((ttRawBufferPtr)packet );
        packet = NULL;
    }

    return funcRet;
}

/****************************************************************************
 *
 *  Function Name : dnsInit
 *  Description   : Initialise the host cache and list of DNS servers.
 *
 *  Input Params  : None
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
void dnsInit()
{
    int i;

  /* Initialise the 0 terminated list of servers */
    for(i = 0; i < DNSMAXSERVERS+1; i++)
    {
        theServerList[i] = 0;
    }
}

/****************************************************************************
 *
 *  Function Name : dnsGetServer
 *  Description   : Get the IP address of a DNS server from the list of
 *                  servers.
 *
 *  Input Params  : index   - Index into the list of DNS servers.
 *
 *  Output Params : address - The IP address of the DNS server.
 *  Changes       :
 *  Returns       : 0 - success, -1 failure.
 *
 ******************************************************************************/

#if (defined CDI) && !(defined TRECK_DHCP_CLIENT_CDI )
/*
    For maintainabilty of code we have two different
    implementation of same function. Else it results in
    too many #ifs and endifs.

    In Case of CDI boxes which doesnt use TRECK_DHCP
    we just initialize this array of dns and give the
    value from same.

    Reason of not caching :-
    We dont have control over dhcp client or how the DNS
    ip is set in these boxes. We cannot just rely on value
    already set.

    Fix Me :-
    It may happen that when DNS server changes even the
    values returned by them changes. We need to handle the
    same
*/
int  dnsGetServer(ULONG *address, USHORT index)
{
    int ret      = -1;

    UBYTE iterator = 0;
    UBYTE initializer = 0;

    NW_IP_ADDR if_ip_addresses[NET_DNS_MAX_NAMESERVERS];
    NW_UINT32_T num_addresses = NET_DNS_MAX_NAMESERVERS;
    NW_UINT8_T num_addresses_returned = 0;
    NW_STATUS status = NWS_OK;

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "dnsGetServer Entrying",
               "index = %d ", index));


    /* Get the dns server from Network wrapper */
    status = NWGetDNSServers(if_ip_addresses, num_addresses, &num_addresses_returned);

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "dnsGetServer()",
               "NWGetDNSServers return_status = %d number_of_address returned = %d ",status, num_addresses_returned));

    if((NWS_OK == status) && (num_addresses_returned > 0))
    {
        for(iterator = 0; iterator < num_addresses_returned; iterator++)
        {
            /* Check if IP-v4 address */
            TRECK_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "dnsGetServer()",
                       "NWGetDNSServers AF_TYPE returned  = %s ",AF_INET == if_ip_addresses[iterator].type ? "AF_INET":"AF_INET6"));

            if(AF_INET == if_ip_addresses[iterator].type)
            {
                 theServerList[initializer++] = if_ip_addresses[iterator].address.ipv4_addr;
                 if(DNSMAXSERVERS == initializer)
                 {
                    break; /* Here we copy only max 2 values to theServerList*/
                 }
            }
        }
    }

#ifdef TEST_DNS_SERVER_IN_NDS_LAB_INDIA

        theServerList[0] = sal_inet_aton("10.201.0.187");
        theServerList[1] = sal_inet_aton("10.201.0.209");
        initializer = 2;

#endif

    TRECK_MSG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "dnsGetServer()",
               "initializer = %d index  = %d ",initializer, index));

    if((0 < initializer) &&
       (index < DNSMAXSERVERS)&&
        ((initializer-1) >= index))
    /*We make sure initializer doesnt cross DNS_MAX_Server in previous loops,index is checked here.*/

    {
        *address = theServerList[index];
        ret      = 0;
    }

    return ret;
}

#else

int  dnsGetServer(ULONG *address, USHORT indx)
{
    int ret      = -1;

    if(indx < DNSMAXSERVERS)
    {
        *address = theServerList[indx];
        ret      = 0;
    }

    return ret;
}

#endif
/****************************************************************************
 *
 *  Function Name : getNumberOfDnsServer
 *  Description   : get number of dns servers
 *
 *
 *  Input Params  : None
 *
 *  Output Params :
 *  Changes       :
 *  Returns       : number of valid DNS servers set
 *
 ******************************************************************************/
int getNumberOfDnsServer(void)
{
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    int indx = 0;

    while(indx < DNSMAXSERVERS)
    {
        if(theServerList[indx] != 0)
        {
            indx++;
        }
        else
        {
            break;
        }
    }
#else
	int indx = DNSMAXSERVERSPERINTERFACE * DNSMAXINTERFACESSUPPORTED;
#endif

    return indx;
}

/****************************************************************************
 *
 *  Function Name : dnsSetServer
 *  Description   : Set the IP address of a DNS server in the list of
 *                  servers.
 *
 *  Input Params  : index   - Index into the list of DNS servers.
 *                  address - The IP address of the DNS server.
 *  Output Params :
 *  Changes       :
 *  Returns       : 0 - success, -1 failure.
 *
 ******************************************************************************/
int  dnsSetServer(ULONG  address, USHORT indx)
{
    int ret      = -1;

    if(indx < DNSMAXSERVERS)
    {
        theServerList[indx] = address;
        ret      = 0;
    }

    return ret;
}
/****************************************************************************
 *
 *  Function Name : dnsInitHostent
 *  Description   : Initialise a host structure.
 *
 *  Input Params  : p_host - Host structure to initialise
 *
 *  Output Params : Nothing
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
void dnsInitHostent(PFHOSTENT p_host)
{
    memset(p_host, 0, sizeof(HOSTENT));
    p_host->h_length = 0;
    p_host->h_addrtype = AF_INET;
    p_host->h_name = p_host->sz_name;
    p_host->h_addr = (PFCHAR)&p_host->ip_addr;
    p_host->h_aliases[0] = p_host->alias;
    p_host->h_ttl = 0;
    p_host->sz_name[0] = '\0';
    p_host->ip_addr.s_un.s_addr = 0L;
    p_host->h_addr_list[1] = NULL;
    p_host->h_addr_list[2] = NULL;

}
/****************************************************************************
 *
 *  Function Name : UtilTrSendDNSRequest
 *  Description   : Build DNS Req packet.Create socket and send req to DNS
 *                  server
 *
 *  Input Params  : dns_request - dns request params
 *
 *  Output Params : Nothing
 *  Changes       : Nothing
 *  Returns       : BOOLEAN :- TRUE on success and FALSE on failure
 *
 ******************************************************************************/
BOOLEAN UtilTrSendDNSRequest(TR_DNS_REQUEST* dns_request)
{
    LONG nRet = 0;
    struct sockaddr_in saServer;
    ULONG       server = 0;
    BOOLEAN ret = FALSE;
    DNSPACKET** dns_packet = dns_request->dns_packet;
    int* sd = dns_request->fd;

    do
    {
        if(NULL == *dns_packet)
        {
            /* get buffer for the DNS packet */
            *dns_packet = (DNSPACKET*)tfGetRawBuffer(sizeof(DNSPACKET));

            if(TM_VOID_NULL_PTR != *dns_packet )
            {
                /*Create a DNS request packet*/
                (*(dns_request->packet_size)) = buildPacket(*dns_packet,dns_request->fqdn);
            }
            else
            {
                TRECK_MSG((CORE_SEVERITY_FATAL,
                   INS_FILE_LINE,
                   "UtilTrSendDNSRequest",
                   "Packet allocation error"));
                break;/*do not continue if there is no dns request packet allocated*/
            }
        }

        if(INVALID_SOCKET == *sd)
        {
            /*Update the DNS Session with new socket created. */
            *sd = sal_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            if(INVALID_SOCKET == *sd)
            {
                break;
            }
        }

        /*Send the DNS request packet to the server*/

        /*Fetch the DNS server ip address based on the server index*/
        if((dnsGetServer(&server, dns_request->server_index) == 0) && (server != 0))
        {
            saServer.sin_family = AF_INET;
            saServer.sin_addr = server;
            saServer.sin_port = sal_htons(DNSPORT);

                TRECK_MSG((CORE_SEVERITY_WARNING,
                           INS_FILE_LINE,
                           "UtilTrSendDNSRequest",
                           "DNS server index: %d  server ip: 0x%x",
                           dns_request->server_index,server));
				
            nRet = sal_sendto(*sd,                     /* Socket               */
                         (SAL_PFCCHAR)(*dns_packet) ,  /* Data buffer          */
                         (*(dns_request->packet_size)),  /* Length of data       */
                         0,                            /* Flags                */
                         (SAL_PCSOCKADDR)&saServer,    /* Server address       */
                         sizeof(struct sockaddr_in));  /* Length of address    */


            if (nRet == TM_SOCKET_ERROR)
            {
                TRECK_MSG((CORE_SEVERITY_WARNING,
                           INS_FILE_LINE,
                           "UtilTrSendDNSRequest",
                           "couldnt sendto  error = %d ",sal_getlasterror()));

            }
            else
            {
                /*set return to true as the dns request was sent succesfully*/
                ret = TRUE;

                TRECK_MSG((CORE_SEVERITY_WARNING,
                           INS_FILE_LINE,
                           "UtilTrSendDNSRequest",
                           "DNS Request sent to server 0x%x of size %d for FQDN %s",
                           server,(*(dns_request->packet_size)),dns_request->fqdn));
            }
        }
        else
        {
            TRECK_MSG((CORE_SEVERITY_WARNING,
                       INS_FILE_LINE,
                       "UtilTrSendDNSRequest",
                       "Error in getting server "));

        }



    }while(FALSE);


    return ret;
}
/****************************************************************************
 *
 *  Function Name : UtilTrRetreiveDNSData
 *  Description   : Receive data from the DNS server
 *
 *
 *  Input Params  : dns_response - dns response parameters
 *
 *  Output Params : Nothing
 *  Changes       : Nothing
 *  Returns       : BOOLEAN :- TRUE on success and FALSE on failure
 *
 ******************************************************************************/
BOOLEAN UtilTrRetreiveDNSData(TR_DNS_RESPONSE* dns_response)
{
    LONG i_len = 0,funcRet =0 ;
    BOOLEAN ret_status = FALSE;

    /*UDP response receive from the server*/
    i_len = sal_recvfrom(*(dns_response->fd), (char*)dns_response->dns_packet, DNSNAMELEN, 0, 0, 0);

    if (i_len > 0)
    {
       /* Interpret the response dns_packet */
       funcRet = interpretPacket(  dns_response->dns_packet, dns_response->p_host );

        if (0 == funcRet)
        {
          /* Success */
            strcpy(dns_response->p_host->sz_name, dns_response->fqdn);
            ret_status = TRUE;
        }
        else
        {
            TRECK_MSG((CORE_SEVERITY_WARNING,
                       INS_FILE_LINE,
                       "UtilRetreiveDNSData",
                       "Failed to interpret the response received"));
        }
    }
    else
    {
         TRECK_MSG((CORE_SEVERITY_WARNING,
                    INS_FILE_LINE,
                    "UtilRetreiveDNSData",
                    "recvfrom failed error = %d ",sal_getlasterror()));

    }
    return ret_status;
}
/****************************************************************************
 *
 *  Function Name : UtilTrFreeRawBuffer
 *  Description   : Memory free of the corresponsing treck allocation
 *
 *
 *  Input Params  : dns_packet - dns packet memory to be freed
 *
 *  Output Params : Nothing
 *  Changes       : Nothing
 *  Returns       : void
 ******************************************************************************/
void UtilTrFreeRawBuffer(void* dns_packet)
{
    tfFreeRawBuffer((ttRawBufferPtr)dns_packet );
}

