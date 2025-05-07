/*                                                                         */
/* SNMPPROC.C - SNMP Processing Functions                                  */
/*                                                                         */
/* EBS - RTIP                                                              */
/*                                                                         */
/* Copyright Peter Van Oudenaren , 1993                                    */
/* All rights reserved.                                                    */
/* This code may not be redistributed in source or linkable object form    */
/* without the consent of its author.                                      */
/*                                                                         */
/* Module description:                                                     */
/*    This module contains routines called by API to process SNMP packets, */
/*    perform initialization, etc.                                         */

#include "osenv.h"  /* IPW */
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#include "socket.h"
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
#include "md5.h"
#endif


#define DISPLAY_RAW_DATA 0

#define DEBUG_BULK     0
#define DEBUG_BULK_LEN 0

/* set to test GET_BULK (once we have a manager which supports GET_BULK   */
/* this can be eliminated)                                                */
#define TEST_BULK 0

#if (TEST_BULK)
#define GET_BULK_VER    0 /* should be 1, but set to 0 for testing  */
#else
#define GET_BULK_VER    1 /* version which supports GET_BULK */
#endif

/* **********************************************************    */
/* tbd                                                           */
struct clktime
{
    int time;
};
struct clktime clktime;

/* **********************************************************       */
/* Set the error status and error index in a request descriptor.    */
#define seterr(errval)  rqdp->err_stat = (byte)errval;  \
                        rqdp->err_idx  = (byte)i;

/* **********************************************************    */
extern EDEVTABLE  *devices_ptr;
extern int  total_devices;

#if (INCLUDE_TRAPS)
extern int  trap_socket;
#endif
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
extern struct snmpv2u_user_entry  *snmpv2u_users_ptr;
extern int const  num_snmpv2u_users;
#endif

/* ********************************************************************   */
BOOLEAN verify_community_name(byte pdu_type, struct asn1_object *obj);
int snvertable(PSNBENTRY bindl, PMIB mip);
int snverleaf(PSNBENTRY bindl, PMIB mip, BOOLEAN authentication);

#if (INCLUDE_SNMPV2)
/* ********************************************************************   */
int des_decrypt(PFBYTE snmppack, dword len)
{
    ARGSUSED_PVOID(snmppack);
    ARGSUSED_INT(len);

    /* your code goes here   */
    return(0);  
}

int des_encrypt(PFBYTE snmppack, dword len)
{
    ARGSUSED_PVOID(snmppack);
    ARGSUSED_INT(len);

    /* your code goes here   */
    return(0);  
}

#endif


/* ********************************************************************   */
#if (DISPLAY_RAW_DATA)
void out_raw_data(PFCHAR str,PFBYTE data,int len)
{
int n;
char c;
char linebuf[200];

    for (n=0; n<len; n++)
    {
        c=data[n];
        if ((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0'&&c<='9'))
        {
            linebuf[n]=c;
        }
        else
        {
            linebuf[n]='.';
        }
    }
    linebuf[len]='\0';
    DEBUG_ERROR(str,STR1,linebuf,0);
}
#endif

/* ********************************************************************   */
#if (DEBUG_SNMP)
void _hexdump(PFBYTE data, int len)
{
char linebuf[200];
char numbuf[30];
int i;

    linebuf[0] = '\0';

    for (i=0; i<len; i++)
    {
        if (i>0 && i%16 == 0)
        {
            DEBUG_ERROR(": ", STR1, linebuf, 0);
            tc_strcpy(linebuf, "");
        }                       

        tc_itoa(data[i], numbuf, 16);
        if (tc_strlen(numbuf) == 1)
            tc_strcat(linebuf, "0");
        tc_strcat(linebuf, numbuf);
        tc_strcat(linebuf, " ");
        if (data[i] >= ' ' && data[i] < 127)
        {         
          int l = tc_strlen(linebuf);
          
          linebuf[l++] = data[i];
          linebuf[l] = 0;
        }
        else
        {
          tc_strcat(linebuf, ".");
        }
        tc_strcat(linebuf, "] ");
    }

    DEBUG_ERROR(": ", STR1, linebuf, 0);
}

#endif

#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
/* ********************************************************************   */
/* converts intermediary key to key                                       */
void _ikey_to_key(PFBYTE ikey, PFBYTE agentID, PFBYTE key)
{
MD5_CTX MD;
char buf[64];

    tc_movebytes((PFBYTE)buf, ikey, 16);
    tc_movebytes((PFBYTE)(buf+16), agentID, 12);
    tc_movebytes((PFBYTE)(buf+28), ikey, 16);
    
    MD5Init(&MD);
    MD5Update (&MD, (byte *)buf, 44);
    MD5Final (&MD);

    tc_movebytes(key, MD.digest, 16);
}


/* password to key conversion   */
void _password_to_key(PFCHAR password, int passwordlen, PFBYTE agentID,
                      PFBYTE key)
{
MD5_CTX MD;
PFCHAR  cp;
char    password_buf[64];
int     password_index = 0;
dword   count = 0, i;

    MD5Init (&MD);   /* initialize MD5 */

    /* loop until we've done 1 Megabyte   */
    while (count < 1048576L)
    {
        cp = password_buf;
        for (i = 0; i < 64; i++) 
        {
/*          *cp++ = password[ password_index++ % passwordlen ];   */
            *cp++ = password[password_index++];
            if (password_index >= passwordlen)
                password_index = 0;
        }

        MD5Update(&MD, (byte *)password_buf, 64);
        count += 64;
    }
    MD5Final(&MD);              /* tell MD5 we're done */

    _ikey_to_key(MD.digest, agentID, key);

}

/* set up AgentID MIB variable; the RFCs specify it must be a unique   */
/* identifier and recomend using IP address; we use IP address for     */
/* the first open interface we find since that will be unique          */
/* i.e. no other hosts on the network will have the same IP address    */
/*                                                                     */
/* returns TRUE if successful; FALSE if failure                        */
/*                                                                     */
BOOLEAN snmp_fill_in_agentID(void)
{
PIFACE pi;
int    iface_no;

#if (CFG_NIFACES == 1)
    for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
#else
    iface_no = 0;
#endif
    {
        pi = tc_ino2_iface(iface_no, DONT_SET_ERRNO);
        if (pi && (pi->addr.valid_flags & IP_ADDR_VALID) &&
            (pi->pdev->iface_type != LOOP_IFACE))
        {
            /* AgentID is a field-length string    */
            MIB_VAR(AgentID)[0]=12;
            tc_memset(&(MIB_VAR(AgentID)[1]), 0, 12);
            tc_mv4((PFCHAR)&(MIB_VAR(AgentID)[9]), pi->addr.my_ip_addr,
                   IP_ALEN);
            return(TRUE);
        }
    }
    set_errno(EIFACECLOSED);
    return(FALSE);
}

#endif      /* INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE */



/* ********************************************************************      */
/* init_snmp - initialize the data structures for the SNMP server and client */
/* ********************************************************************      */
void init_snmp(void)
{
#if (INCLUDE_TRAPS)
    /* set to illegal value; will be set to legal value when connection   */
    /* is established;                                                    */
    /* when xn_snmp_config() is call, snmp_trap_setup() will be called    */
    /* to setup socket for traps                                          */
    trap_socket = -1;
#endif
}

/* ********************************************************************   */
/* sninit - initialize the data structures for the SNMP server and client */
/* ********************************************************************   */
BOOLEAN sninit(void)
{
int i;
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
int n;
#endif

    if (snmpinitialized)
        return(TRUE);   /* if SNMP data structures already initialized */
    snmpinitialized = TRUE;

#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
    SNMP_SAY("Initializing SNMPv2u security . . .", NOVAR, 0, 0);

    if (!snmp_fill_in_agentID())
        return(FALSE);

    for (n=0; n < num_snmpv2u_users; n++)
    {
        /* if password is empty string, then authkey gives us the intermediary   */
        /* key                                                                   */
        if (tc_strcmp(snmpv2u_users_ptr[n].password, "") != 0)
        {
            _password_to_key(snmpv2u_users_ptr[n].password,
                             tc_strlen(snmpv2u_users_ptr[n].password), 
                             &(MIB_VAR(AgentID)[1]),
                             snmpv2u_users_ptr[n].authkey);

        }
        else
        {
            _ikey_to_key(snmpv2u_users_ptr[n].authkey, 
                         &(MIB_VAR(AgentID)[1]),
                         snmpv2u_users_ptr[n].authkey); 
        }
    }

    SNMP_SAY("Initializing SNMPv2u security DONE", NOVAR, 0, 0);
#endif  /* INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE */

    /* clear all mib variables and community info                     */
    /* NOTE: xn_snmp_config() will set up community info and a few of */
    /*       the mib variables                                        */
    tc_memset((PFBYTE)&mib_vars, 0, sizeof(struct mib_variables));
    tc_memset((PFBYTE)&snmp_internal_info, 0, sizeof(struct snmp_info));

    sys_up_time = ks_get_ticks();       /* used to calc SysUpTime */
    for (i=0; i < CFG_NIFACES; i++)
        ifaces[i].lastchange = 0;

    /* initialize hast table - i.e. add all types of requests to the    */
    /* hash table                                                       */
    hashinit();

    /* count the number of valid devices in the device table   */
    MIB_VAR(IfNumber) = 0;
    for (i=0; i < total_devices; i++)
    {
        if (devices_ptr[i].open != NULLP_FUNC)
            MIB_VAR(IfNumber)++;
    }
    
    /* non-zero int/counter initializations   */
    MIB_VAR(IpReasmTimeout) = CFG_IP_FRAG_TTL;
    MIB_VAR(IpFragFails) = 0;
    MIB_VAR(TcpRtoAlgorithm) = 4;           /* Van Jacobson algorithm */
    MIB_VAR(TcpRtoMin) = CFG_MINRTO;
    MIB_VAR(TcpRtoMax) = CFG_MAXRTO;
    MIB_VAR(TcpMaxConn) = CFG_NTCPPORTS;

    /* loop thru device table and get number of RS232 ports; limit it   */
    /* by how many rs232 interfaces the configuration parameter says in */
    /* case they do not agree                                           */
    MIB_VAR(Rs232Number) = 0;
    for (i=0; i<total_devices; i++)
    {
        if (devices_ptr[i].iface_type == RS232_IFACE) 
            MIB_VAR(Rs232Number)++;
    }

    if (MIB_VAR(Rs232Number) > CFG_NUM_RS232)
            MIB_VAR(Rs232Number) = CFG_NUM_RS232;
        
    MIB_VAR(SnmpOutEnableAuthTraps) = TRAP_DISABLED;

    init_snmp();

    return(TRUE);
}

/* ********************************************************************   */
/* tc_strcpy_fl - copy string to field-length encoded string              */
/* ********************************************************************   */

/* copies string src to string dest putting it in field-length encoded   */
/* format (i.e. length in first byte followed by stringw                 */
void tc_strcpy_fl(PFCHAR dest, PFCHAR src) 
{   
    dest[0] = (char)tc_strlen(src);
    tc_strcpy(dest+1, src);
}


/* ********************************************************************   */
/* SNMP V2                                                                */
/* ********************************************************************   */
#if (INCLUDE_SNMPV2)

/* extract V2u info; (this is in the same field as the community name for   */
/* V1 and V2 but the format for V2u is defined by struct snmpv2u_info_hdr). */
/* Data with variable length fields follow the snmpv2u_info_hdr.            */
/*                                                                          */
/* The format of the input packet (starting at place community name is      */
/* for V1, V2) consists of:                                                 */
/*   type, totallen, data1                                                  */
/* Note: the parameters buf points to data1 and len is the totallen         */
/*                                                                          */
/* data1 consists of struct snmpv2u_info_hdr following by variable data     */
/*                                                                          */
/* The variable data area consists of:                                      */
/*   len, username, len, authDigest, contextSelector                        */
/*                                                                          */
int _get_snmpv2u_info(struct snmpv2u_info *v2u_info, PFVOID buf, dword len)
{
PFBYTE data;

    v2u_info->hdr = (struct snmpv2u_info_hdr *)buf;
    data = (PFBYTE)buf+sizeof(struct snmpv2u_info_hdr);

    v2u_info->userLen =* data++;
    v2u_info->userName = (PFCHAR)data;
    data += v2u_info->userLen;

    v2u_info->authLen =* data++;
    v2u_info->authDigest = data;
    data += v2u_info->authLen;

    v2u_info->contextSelector = data;
    v2u_info->contextLen = (byte)(((PFBYTE)buf+len) - data);

    return(0);
}

#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
int _get_snmpv2u_user_num(PFCHAR username)
{
int n;
    
    for (n=0; n < num_snmpv2u_users; n++)
    {
        if (tc_strcmp(username, snmpv2u_users_ptr[n].username) == 0)
            return(n);
    }

    return(-1); 
}
#endif

#endif

/* ********************************************************************   */
/* snparse - convert the ASN.1-encoded SNMP packet into internal form     */
/* ********************************************************************   */
/* creates a linked list of requests.  For each request only the ANS.1    */
/* name and the variable binding length are extracted.  A pointer back    */
/* to the name in the input message is saved.                             */
/* rqdp     = output = internal format of request                         */
/* snmppack = input  = request in ASN.1 format                            */
int snparse(struct req_desc *rqdp, PFBYTE snmppack, dword len)
{
PSNBENTRY bl, lastbl;
PFBYTE packp;
PFBYTE endp;
struct asn1_object obj, comm_obj;
byte pdu_type;
/* int i=1; */
#if (INCLUDE_SNMPV2)
    int retval;
    struct snmpv2u_info v2u_info;
#if (INCLUDE_SNMPV2_AUTHENTICATE)
        MD5_CTX MD;
        char oldkey[16];
#endif
#endif
dword temp;   /* temp is used to solve a Microsoft optimization bug */
byte c;
long val;
/* word w; */

    SNMP_SAY("Parsing SNMP Packet . . .", NOVAR, 0, 0);

    /* initialize data   */
    rqdp->authentication = FALSE;
    rqdp->privacy = 0;

#if (DEBUG_SNMP && SNMPV2_DUMP_PACKETS)
    _hexdump(snmppack, len);
#endif


#if (INCLUDE_SNMPV2)
    retval = des_decrypt(snmppack, len);
    if (retval == -1)
    {
        return(-1);
    }
#endif

    packp = snmppack;
    endp = packp+len;

    /* read sequence header   */
    asn1_read(&obj, packp); 
    if (obj.type != ASN1_SEQ)
    {
        DEBUG_ERROR("snparse: Must start with ASN1 Sequence!", NOVAR, 0, 0);
        return(-1);
    }
    packp = (PFBYTE)obj.value;  /* point to next object (there is no */
                                /* value for this object)   */

    /* read version number   */
    temp = asn1_read(&obj, packp);  
    packp += temp;
    c = *((PFBYTE)obj.value);  /* 5-20-99 - Use intermediate byte  */
    rqdp->version = (int) c;   /* to eliminate segment faults */

    if (obj.type != ASN1_INT || obj.len != SVERS_LEN || 
        rqdp->version > SNMP_MAX_VERSION)
    {
        DEBUG_ERROR("snparse: Bad version field!", NOVAR, 0, 0);
        return(-1);
    }

    SNMP_SAY("version=", DINT1, (dword)rqdp->version, 0);

    /* read community string                                                */
    /* v1 and v2c have community name (len, commname) whereas v2u has       */
    /* a different format which will be decoded by _get_snmpv2u_info below; */
    /* NOTE: that snmpv2u still consists of type,len,data for this field    */
    /* so asn1_read is called regardless of SNMP version                    */
    temp = asn1_read(&comm_obj, packp); 
    packp += temp;

    /* verify the type of the community name; the actual name will   */
    /* be verifyed below after we extract the type of command        */
    if (comm_obj.type != ASN1_OCTSTR)
    {
        DEBUG_ERROR("snparse: Community string is of wrong type!", NOVAR, 0, 0);
        return(-1);
    }

    /* check version where:   */
    /*   0=v1, 1=v2c; 2=v2u   */
    if (rqdp->version < 2)  /* SNMPv1 or SNMPv2c */
    {
        /* save the community name for output   */
        tc_strncpy(rqdp->comm_name, (PFCCHAR)comm_obj.value, comm_obj.len);
        rqdp->comm_name_len = (word)comm_obj.len;
    }

#if (INCLUDE_SNMPV2)
    if (rqdp->version == 2) /* SNMPv2u */
    {
        _get_snmpv2u_info(&v2u_info, comm_obj.value, comm_obj.len);

        if (v2u_info.hdr->model != 1)
        {
            MIB_VAR(UsecStatsBadParameters)++;
            return(-1);
        }
    
        SNMP_SAY("qos=", DINT1, (dword)v2u_info.hdr->qos, 0);
        
        if ((v2u_info.hdr->qos & 0x03) == 1)
            rqdp->authentication = TRUE;
        if ((v2u_info.hdr->qos & 0x03) == 2)
        {
            rqdp->authentication = TRUE;
            rqdp->privacy = 1;
        }
        if (rqdp->privacy)
        {
            /* privacy not supported   */
            MIB_VAR(UsecStatsUnsupportedQos)++;             
            return(-1);
        }
        
        /* save username   */
        tc_strncpy(rqdp->username, v2u_info.userName, v2u_info.userLen);
        rqdp->username[v2u_info.userLen] = '\0';
        rqdp->userlen = v2u_info.userLen;

        /* output username   */
        SNMP_SAY("user name=", STR1, rqdp->username, 0);

#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
        rqdp->usernum = _get_snmpv2u_user_num(rqdp->username);

        if (rqdp->usernum == -1)
        {
            DEBUG_ERROR("snparse: Unknown username.", NOVAR, 0, 0);
            MIB_VAR(UsecStatsUnknownUserNames)++;

            /* if not "public", return error   */
            if (tc_stricmp(rqdp->username, "public"))
                return(-1);
        }
#endif  /* INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE */


        /* context selector not supported    */

        if (rqdp->authentication)
        {
#if (INCLUDE_SNMPV2_AUTHENTICATE)
            /* save key they sent us   */
            tc_movebytes((PFBYTE)oldkey, v2u_info.authDigest, 16);

            /* copy user authentication key into message   */
            tc_movebytes(v2u_info.authDigest, 
                         snmpv2u_users_ptr[rqdp->usernum].authkey, 16);

            /* calculate message digest:   */
            MD5Init(&MD);
            MD5Update(&MD, snmppack, len);
            MD5Update(&MD, snmpv2u_users_ptr[rqdp->usernum].authkey, 16);
            MD5Final (&MD);
            if (tc_comparen(oldkey, MD.digest, 16))
            {
                SNMP_SAY("Message is authentic.", NOVAR, 0, 0);
            }
            else
            {
                MIB_VAR(UsecStatsWrongDigestValues)++;

#if (DEBUG_SNMP)
                SNMP_SAY("Message is unauthentic.", NOVAR, 0, 0);
                SNMP_SAY("Their key: ", NOVAR, 0, 0);
                _hexdump(oldkey, 16);
                SNMP_SAY("should be:", NOVAR, 0, 0);
                _hexdump(MD.digest, 16);
#endif
                return(-1);
            }
#else   /* INCLUDE_SNMPV2_AUTHENTICATE */
            return(-1);                           /* we don't support  */
                                                  /* authentication   */
#endif
        }
    }       
#endif
    
    SNMP_SAY("authentication=", DINT1, (dword)rqdp->authentication, 0);
    SNMP_SAY("privacy=", DINT1, (dword)rqdp->privacy, 0);

    /* read PDU   */
    rqdp->pdutype_pos = (dword)(packp - snmppack);
    rqdp->reqtype = *packp;

    asn1_read(&obj, packp); 
    packp = (PFBYTE)obj.value;
    pdu_type = obj.type;
    SNMP_SAY("PDU Type=", DINT1, (dword)pdu_type, 0);
    if (pdu_type == PDU_TRAP)
    {
        return(-1);
    }

    /* now that we know the type of the request, verify the community   */
    /* name based upon the type                                         */
    if (rqdp->version < 2)  /* SNMPv1 or SNMPv2c */
    {
        if (!verify_community_name(pdu_type, &comm_obj))
            return(-1);
    }

    /* read request-id   */
    temp = asn1_read(&obj, packp);  
    packp += temp;
    rqdp->reqidlen = (word)obj.len;
    tc_movebytes(rqdp->reqid, obj.value, obj.len);

    /* read error status (or non-repeaters used by V2 get bulk)   */
    temp = asn1_read(&obj, packp);  
    packp += temp;
    rqdp->err_stat = *((PFBYTE)(obj.value));
    rqdp->err_stat_pos = (dword)((PFBYTE)(obj.value) - snmppack);

    /* read error index (or max-repetitions used by V2 get bulk)   */
    temp = asn1_read(&obj, packp);  
    packp += temp;
    if (obj.type == ASN1_INT)
    {
    	if (a1readint((PFBYTE)(obj.value), obj.len, &val))
    		rqdp->err_idx = (dword)val;
    	else
    		return -1;
    }
    else
    {
    	return -1;
    }
    rqdp->err_idx_pos = (dword)((PFBYTE)obj.value - snmppack);

#if (TEST_BULK)
    rqdp->reqtype = PDU_GETBULK;
    rqdp->version = GET_BULK_VER;
#endif

    /* read varbindlist sequence header   */
    asn1_read(&obj, packp); 
    packp = (PFBYTE)obj.value;

    rqdp->bindlf = rqdp->bindle = lastbl = (PSNBENTRY)0;

    /* generate the variable binding list in internal format   */
    while (packp < endp)
    {
        /* read variable binding and put into doubly linked list   */
        /* allocate the new entry                                  */
        bl = (PSNBENTRY)os_snmp_mem_alloc(sizeof(struct snbentry), rqdp);
        if (!bl)
        {
            return(-1);
        }
        bl->sb_next = 0;
        bl->sb_prev = 0;

        /* put the new entry in the linked list   */
        if (rqdp->bindlf)   /* if not first entry */
        {
            lastbl->sb_next = bl;
            bl->sb_prev = lastbl;
            lastbl = bl;
        } 
        else                /* if first entry */
            lastbl = rqdp->bindlf = bl;

        bl->sb_a1str = packp;

        /* read varbind sequence   */
        temp = asn1_read(&obj, packp);  
        packp += temp;
        bl->sb_a1slen = obj.len;
    }

    rqdp->bindle = lastbl;
        
    SNMP_SAY("Parsing SNMP Packet DONE", NOVAR, 0, 0);

    return(0);
}



/* verify the community name from the input packet against legal   */
/* community names for that type of request (GET vs SET);          */
/* the community name is in obj                                    */
BOOLEAN verify_community_name(byte pdu_type, struct asn1_object *obj)
{
BOOLEAN found;
PFCHAR comm_name;
int i;

    found = FALSE;

#if (INCLUDE_SNMPV2)
    if ( (pdu_type == PDU_GET) || (pdu_type == PDU_GETN) || 
         (pdu_type == PDU_GETBULK) )
#else
    if ( (pdu_type == PDU_GET) || (pdu_type == PDU_GETN))
#endif
    {
        for (i=0; i<snmp_internal_info.num_community_get; i++)
        {
            comm_name = (PFCHAR)&(snmp_internal_info.community_get[i][0]);

            if (tc_strncmp((PFCHAR)(obj->value), comm_name, obj->len) == 0)
            {
                if (tc_strlen(comm_name) != obj->len)
                    continue;
                found = TRUE;
                break;
            }
        }
    }

    else if (pdu_type == PDU_SET)
    {
        for (i=0; i<snmp_internal_info.num_community_set; i++)
        {
            comm_name = (PFCHAR)&(snmp_internal_info.community_set[i][0]);

            if (tc_strncmp((PFCHAR)(obj->value), comm_name, obj->len) == 0)
            {
                if (tc_strlen(comm_name) != obj->len)
                    continue;
                found = TRUE;
                break;
            }
        }
    }

    /* return error if community name illegal (purposely done after error   */
    /* inforation set up so can send response                               */
    if (!found)
    {
        char cname[64];
        word cname_len = (word)(obj->len);
        
        if (cname_len > sizeof(cname)-1)
        {
          cname_len = sizeof(cname)-1;
        }
        tc_strncpy(cname, (PFCHAR)(obj->value), cname_len);             
        cname[cname_len] = 0;
        DEBUG_ERROR("Community name not found - bad! Name=", STR1, cname, 0);
#if (INCLUDE_TRAPS && INCLUDE_RTIP_TRAP)
            /* if enable via SNMP manager (user)   */
            if (MIB_VAR(SnmpOutEnableAuthTraps) == TRAP_ENABLED) 
            {
                SEND_SNMP_TRAP(TRAP_AUTH_FAIL, 0, (POID)0, 
                               (struct req_desc *)0);
            }
#endif
        return(FALSE);
    }
    return(TRUE);
}

/* ********************************************************************   */
/* snverify - verify the list of specified variable bindings              */
/* ********************************************************************   */
int snverify(struct req_desc *rqdp)
{
PSNBENTRY bl;
PMIB np;
int i, err;
byte request_type;

    for (bl = rqdp->bindlf, i = 1; bl; bl = bl->sb_next, i++) 
    {
        /* snmpprint_one(bl);   */
        request_type = rqdp->reqtype;

        if (request_type != PDU_SET)
        {
            continue;
        }

        /* **************************************************   */
        /* use getmib to look up object id                      */
        np = getmib(&bl->sb_oid);

        /* if did not find a mib table entry matching the request,   */
        /* return error                                              */
        if (!np)
        {
            seterr(SERR_NO_SUCH);
            return -1;
        }

        /* **************************************************   */
        /* call function to apply specified operation           */
        if (np->mi_vartype == T_TABLE)
            err = snvertable(bl, np);
        else
            err = snverleaf(bl, np, rqdp->authentication);
        if (err)
        {
            DEBUG_LOG("snverify - snleaf/sntable returned error", 
                LEVEL_2, NOVAR, 0, 0);
            seterr(err);
            return -1;
        }
        else
        {
            DEBUG_LOG("snverify - snleaf/sntable succeeded", 
                LEVEL_2, NOVAR, 0, 0);
        }
    }
    return 0;
}

/* ********************************************************************   */
/* snrslv - resolve the list of specified variable bindings               */
/* ********************************************************************   */

/* resolve one variable binding specified by bl       */
/* returns 0 upon success; snmp error code upon error */
int snrslv_one(struct req_desc *rqdp, PSNBENTRY bl, int request_type)
{
PMIB np;
int  err;
int  op;
word old_len;

    op = 0;   /* keep compiler happy */

    /* **************************************************   */
    /* use getmib to look up object id                      */
    if ((np = getmib(&bl->sb_oid)) == 0) 
    {
        /* if getnext, then look for instance of the variable; i.e.    */
        /* an instance of an object x is x.0, therefore, a GETNEXT of  */
        /* x is the same as a GET of x.0                               */
        /* NOTE: the mib table contains instances of the variable, i.e */
        /*       x.0                                                   */
        if ( (request_type == PDU_GETN) && 
             (bl->sb_oid.len < SMAXOBJID) ) /* make sure there is room */
        {
            old_len = bl->sb_oid.len;
            /* convert oid to instance of oid; i.e. x to x.0   */
            bl->sb_oid.id[bl->sb_oid.len] = 0;
            bl->sb_oid.len++;

            /* try to get the instance   */
            if ((np = getmib(&bl->sb_oid)) == 0) 
            {
              bl->sb_oid.len = old_len;
              
              /* [i_a] addition: GETN --> traverse tree to next matching item, as long at the first section
               * of the item OID matches the complete sb_oid length.
               * If we would like to support 'walks' starting at .0 or some other non-specified item, we
               * should just look for the next entry in the MIB table that has an OID >= sb_oid, based on
               * left-to-right dotted number comparison, ie. .1.3.6.1.4.1 is larger than .1.3.6.1.3.9
               */
              if ((np = getnextmib(&bl->sb_oid, TRUE /* just find next item */ )) == 0) 
              {
                return(SERR_NO_SUCH);
              }
              /*
               * [i_a] patch OID to value found... 
               */                             
              tc_movebytes((PFBYTE)bl->sb_oid.id, (PFBYTE)np->mi_objid.id, np->mi_objid.len * sizeof(np->mi_objid.id[0]) /* 2 */);
              bl->sb_oid.len = np->mi_objid.len;
            }
            else
            {
              /* [i_a] only rewrite it as a 'GET' instead of 'GETNEXT' request if getmib() brought 
               * the result. getnextmib() may very likely land on an AGGREGATE and barf undesirably
               * a little bit further below.
               * Hmmm, would the old code (without getnextmib()) _ever_ touch the 
               *           if (request_type != PDU_GETN) 
               * code about 10..20 lines below here?
               */                     
              /* assert(request_type == PDU_GETN);   */
              INCR_SNMP(SnmpInGetNexts)

              /* instance found, therefore, need to do a GET instead      */
              /* of GETNEXT                                               */
              request_type = PDU_GET;
            }
        }
    }

    /* if did not find a mib table entry matching the request,   */
    /* return error                                              */
    if (!np)
    {
        return(SERR_NO_SUCH);
    }

    /* **************************************************   */
    /* call function to apply specified operation           */
    if (np->mi_vartype == T_AGGREGATE) 
    {               
        /* AGGREGATE                                   */
        /* only getnext allows nonexistent names       */
        if (request_type != PDU_GETN) 
        {
            DEBUG_LOG("snrslv_one - not PDU_GETN - return NO_SUCH", LEVEL_3,
                NOVAR, 0, 0);
            return(SERR_NO_SUCH);
        }

        INCR_SNMP(SnmpInGetNexts)

        /* AGGREGATE always gets next entry in table; i.e.               */
        /* call the function on the next var in lexi-order in mib table; */
        /* use getfirst instead of getnext on an aggregate since         */
        /* processing the next entry;                                    */
        /* calls snleaf(), sntable() etc;                                */
        DEBUG_LOG("snrslv_one - function - call snleaf or sntable", 
            LEVEL_2, NOVAR, 0, 0);

        err = do_snfunc(rqdp, bl, np->mi_next, SOP_GETF);
        if (err)
        {
            DEBUG_LOG("snrslv_one - snleaf/sntable returned error", LEVEL_2, 
                NOVAR, 0, 0);
            return(err);
        }
        else
        {
            DEBUG_LOG("snrslv_one - snleaf/sntable succeeded", LEVEL_2, 
                NOVAR, 0, 0);
            INCR_SNMP(SnmpInTotalReqVars)
        }
    } 
    
    /* **************************************************   */
    else 
    { 
        /* VARIABLE or TABLE                                */
        /* function in table ==> single item or table       */
        /* convert PDU_xxx to SOP_xxx i.e. a0->0, a1->1 etc */
        switch (request_type) 
        {
        case PDU_GET:   
            INCR_SNMP(SnmpInGetRequests)
            op = SOP_GET;   
            break;
        case PDU_GETN:  
            INCR_SNMP(SnmpInGetNexts)
            op = SOP_GETN;  
            break;
        case PDU_SET:   
            INCR_SNMP(SnmpInSetRequests)
            op = SOP_SET;   
            break;
#if (INCLUDE_SNMPV2)
        case PDU_GETBULK:   
            INCR_SNMP(SnmpInGetRequests)
            op = SOP_GETBULK;   
            break;
#endif
        default:
            DEBUG_ERROR("snrslv_one: unsupported PDU type =", EBS_INT1, request_type, 0);
            return(SERR_NO_SUCH);
        }

        /* use getfirst for getnext on table entry    */
        if (OIDEQU(&bl->sb_oid, &np->mi_objid) &&
            np->mi_vartype == T_TABLE) 
        {
            if (op == SOP_GETN)
                op = SOP_GETF;
        }

        /* call snleaf(), snvar() or sntable() etc to process the request   */
        DEBUG_LOG("snrslv_one - item or table - call snleaf or sntable", 
            LEVEL_2, NOVAR, 0, 0);
        err = do_snfunc(rqdp, bl, np, op);
        if (err)
        {
            return(err);
        }
        else
        {
            switch (op) 
            {
            case SOP_GET:   
            case SOP_GETF:
            case SOP_GETN:  
#if (INCLUDE_SNMPV2)
            case SOP_GETBULK:   
#endif
            default:
                INCR_SNMP(SnmpInTotalReqVars)
                break;
            case SOP_SET:   
                INCR_SNMP(SnmpInTotalSetVars)
                break;
            }
        }
    }
    return(0);  /* success */
}

/* resolve variable binding list                       */
/* handles GETBULK requests                            */
/* checks if response would exceed output buffer size  */
int snrslv(struct req_desc *rqdp, dword head_size, dword max_data_size)
{
PSNBENTRY bl;
DCU       msg;
PFBYTE    snmpbuf;
int i;
byte request_type;
#if (INCLUDE_SNMPV2 && SUPPORT_GET_BULK)
PSNBENTRY bl_prev, bl_new;
int j,var_depth;
int non_repeaters;      /* first non_repeaters have one binding */
int max_repetitions;    /* rest have max_repetition bindings */
#if (DEBUG_SNMP)
int var_bindings=0;
#endif
#endif
#if (INCLUDE_SNMPV2)
dword total_len;
#endif
int rslt;

    msg = os_alloc_packet(CFG_ETHERSIZE, SNMP_RSLV_ALLOC);
    if (!msg)
        return(SERR_ALLOC_FAIL);

    snmpbuf = DCUTODATA(msg);

    request_type = rqdp->reqtype;

#if (INCLUDE_SNMPV2 && SUPPORT_GET_BULK)
    total_len = head_size;  /* tbd - MATT?? (was = 0) */

    non_repeaters = -1;
    max_repetitions = 1;
    if (rqdp->version >= GET_BULK_VER)  /* SNMPv2 */
    {
        if (request_type == PDU_GETBULK)
        {
            non_repeaters   = rqdp->err_stat;
            max_repetitions = (int)(rqdp->err_idx);
            SNMP_SAY("snrslv: doing GETBULK request . . .",
                NOVAR, 0, 0);
        }
    }

    bl_prev = (PSNBENTRY)0;
#endif

#if (TEST_BULK)
    non_repeaters=100;
    max_repetitions=1;
#endif

#if (INCLUDE_SNMPV2 && SUPPORT_GET_BULK)
    SNMP_SAY("rslv: non_repeaters, max_repetitions = ", EBS_INT2, 
        non_repeaters, max_repetitions);
#endif

    /* **************************************************   */
#if (DEBUG_BULK)
    DEBUG_ERROR("snrslv: NEW REQUEST", NOVAR, 0, 0);
    snmpprint_objid(&(rqdp->bindlf->sb_oid));
#endif
    for (bl = rqdp->bindlf, i = 1; bl; bl = bl->sb_next, i++) 
    {
        switch(request_type)
        {
        case PDU_GETN:
        case PDU_GET:
        case PDU_SET:

            rslt = snrslv_one(rqdp, bl, request_type);
            if (rslt != 0)
            {
                seterr(rslt);
                os_free_packet(msg);
                return(-1);
            }
            if (snb2a_one(rqdp, bl, snmpbuf) == -1)
            {
                os_free_packet(msg);
                return(-1);
            }

            break;

#if (INCLUDE_SNMPV2 && SUPPORT_GET_BULK)
        case PDU_GETBULK:

            if (i-1 < non_repeaters)
                var_depth = 1;
            else
                var_depth = max_repetitions;

            for (j=0; j<var_depth; j++)
            {
                if (j >= 1)
                {
                    SNMP_SAY("process bulk - we have a repeater: i, j = ",
                        EBS_INT2, i, j);
                    /* we have a repeater;                                   */
                    /* add a new binding                                     */
                    /* read variable binding and put into doubly linked list */
                    /* allocate the new entry                                */
                    bl_new = (PSNBENTRY)os_snmp_mem_alloc(sizeof(struct snbentry),
                        rqdp);
                    if (!bl_new)
                    {
                        /*seterr(SERR_ALLOC_FAIL);   */
                        os_free_packet(msg);
                        return(-1);
                    }

                    /* put the new entry in the linked list   */
                    /* NOTE: will never be first entry        */
                    bl_new->sb_next = bl->sb_next;
                    if (bl->sb_next)          /* if two already in list */
                        bl->sb_next->sb_prev = bl_new;
                    bl->sb_next = bl_new;
                    bl_new->sb_prev = bl;

                    /* copy the OID to the new binding (filled in by sna2b)   */
                    /* NOTE: since bl is resolved, it will have the correct   */
                    /*       OID (i.e. since it was a GETN)                   */
                    OIDCPY(bl_new->sb_oid, bl->sb_oid);

                    bl = bl_new;
                }

                rslt = snrslv_one(rqdp, bl,
                               (i-1<non_repeaters?PDU_GET:PDU_GETN));
                if (rslt != 0)
                {
                    /* could be at end of table; if so then delete the   */
                    /* last entry put in variable binding and return     */
                    /* what we have so far                               */
                    if (rslt == SERR_NO_SUCH)
                    {
                        if (bl_prev)
                        {
                            DEBUG_LOG("snrslv: end of table",
                                LEVEL_3, NOVAR, 0, 0);
                            /* drop the current binding   */
                            bl_prev->sb_next = (PSNBENTRY)0;

                            /* if prev, then list not empty so return what       */
                            /* there is so far                                   */
                            /* NOTE: don't need to free memory since at the end  */
                            /*       it will be freed and the DCUs are linked    */
                            /*       in the rqdp structure even though this last */
                            /*       binding is dropped                          */
                            break;
                        }
                    }
                    seterr(rslt);
                    os_free_packet(msg);
                    return(-1);
                }
                if (snb2a_one(rqdp, bl, snmpbuf) == -1)
                {
                    os_free_packet(msg);
                    return(-1);
                }
             
#if (DEBUG_SNMP)
                var_bindings++;
#endif

                /* for V2, bulk request check if the last one exceeded the   */
                /* limit                                                     */
                total_len += bl->sb_a1slen;
#if (DEBUG_BULK_LEN)
                DEBUG_ERROR("snrslv: total_len = ", EBS_INT1, total_len, 0);
#endif
                DEBUG_LOG("snrslv: total_len = ", LEVEL_3, EBS_INT1, total_len, 0);
                if (total_len > max_data_size)
                {
#if (DEBUG_BULK)
                    DEBUG_ERROR("snrslv: limit exceeded: delete last binding: total_len = ", 
                        EBS_INT1, total_len, 0);
#endif
                    DEBUG_LOG("snrslv: limit exceeded: total_len = ", LEVEL_3,
                        EBS_INT1, total_len, 0);
                    if (bl_prev)
                    {
                        DEBUG_LOG("snrslv: too big: drop current binding",
                            LEVEL_3, NOVAR, 0, 0);
                        /* drop the current binding   */
                        bl_prev->sb_next = (PSNBENTRY)0;
                
                        /* NOTE: don't need to free memory since at the end   */
                        /*       it will be freed and the DCUs are linked     */
                        /*       in the rqdp structure even though this last  */
                        /*       binding is dropped                           */
                    }

                    /* return with no variable bindings since there is no   */
                    /* room;                                                */
                    /* if one is too big there is problem or the MTU is way */
                    /* to small;                                            */
                    else
                    {
                        rqdp->bindlf = (PSNBENTRY)0;
                    }
                    /* we are completely done   */
                    goto snrslv_done;
                }
                bl_prev = (PSNBENTRY)bl;
            }
            break;
#endif
        default:
            DEBUG_ERROR("snrslv: unsupported PDU type =", EBS_INT1, request_type, 0);
            seterr(SERR_NO_SUCH);
            os_free_packet(msg);
            return(-1);
        }
    }           /* end of for loop thru variable bindings */

#if (DEBUG_SNMP)
    DEBUG_LOG("snrslv: var_bindings=", LEVEL_3, EBS_INT1, var_bindings, 0);
#endif

snrslv_done:

    os_free_packet(msg);
    return 0;
}

/* ********************************************************************   */
/* mksnmp - format an SNMP response                                       */
/*                                                                        */
/*    Formats an SNMP response based upon the variable bindings           */
/*    in rqdp.  The formatted buffer is returned in snmppack.             */
/*                                                                        */
/*    Returns the length of the formatted data                            */
/*                                                                        */

int mksnmp(struct req_desc *rqdp, PFBYTE snmppack)
{
dword len = 0;
dword sequence_start;
dword pdu_header_pos;
dword pdu_start_pos;
dword varbindl_start;
dword varbind_start;
PSNBENTRY bl;
word temp_word;
#if (DEBUG_SNMP)
    int var_bindings=0;
#endif
#if (INCLUDE_SNMPV2)
    dword agentTime;
    byte qos;
    int retval;
    dword community_hdr_start;
    dword community_start;
    word max_size;
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
        MD5_CTX MD;
        int authdigest_start = 0;
#endif
#endif

    SNMP_SAY("Formatting output packet . . .",NOVAR,0,0);

    /* write sequence header -- we'll put the correct size in later   */
    len += asn1_write(ASN1_SEQ, 32000, 0, &(snmppack[len]));
    sequence_start = len;

    /* write version number   */
    len += asn1_write(ASN1_INT, 1, (PFVOID)&(rqdp->version), &(snmppack[len]));

    /* write community string (this is the name from the input packet)   */
    if (rqdp->version == 0 || rqdp->version == 1)
    {
        len += asn1_write(ASN1_OCTSTR,
                        rqdp->comm_name_len,
                        (PFVOID)rqdp->comm_name,
                        &(snmppack[len]));
    }

#if (INCLUDE_SNMPV2)
    if (rqdp->version == 2)
    {
        /* write community header -- fill in correct size later   */
        community_hdr_start = len;
        len += asn1_write(ASN1_OCTSTR, 32000, 0, &(snmppack[len]));
        community_start = len;

        /* write model   */
        snmppack[len++] = 1;

        /* write quality of service byte:              */
        qos = 0;        /* for case: !rqdp->authentication && !rqdp->privacy */
        if (rqdp->authentication && !rqdp->privacy)
            qos = 1;
        if (rqdp->authentication && rqdp->privacy)
            qos = 2;
        snmppack[len++] = qos;

        /* write agentID   */
        tc_movebytes(&(snmppack[len]), (PFBYTE)&(MIB_VAR(AgentID)[1]), 12);
        len += 12;

        /* write agentBoots   */
        tc_movebytes(&(snmppack[len]), (PFBYTE)&(MIB_VAR(AgentBoots)), 4);
        len += 4;

        /* write agentTime   */
        agentTime = ks_get_ticks();
        tc_movebytes(&(snmppack[len]), (PFBYTE)&agentTime, 4);
        len += 4;

        /* write max_size; tbd: configuration for this   */
        max_size = 1024;
        tc_movebytes(&(snmppack[len]), (PFBYTE)&max_size, 2);
        len += 2;

        /* write username len & username   */
        snmppack[len++] = rqdp->userlen;
        tc_movebytes(&(snmppack[len]), (PFBYTE)rqdp->username, rqdp->userlen);
        len += rqdp->userlen;

        /* write authentication info   */
        if (!rqdp->authentication)
        {
            snmppack[len++] = 0;
        }
        else
        {
            snmppack[len++] = 16;
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
            authdigest_start = len;
#endif
            len += 16; /* we'll fill in the authdigest later */
        }

        /* context selector not supported                                      */
        /* put the correct community length in -- force the long definite form */
        asn1_write_ld(ASN1_OCTSTR, len-community_start,
            0, &(snmppack[community_hdr_start]));
    }
#endif

    /* PDU header -- fill in length later ***hacked***   */
    pdu_header_pos = len;
    len += asn1_write(PDU_RESP, 32000, 0, &(snmppack[len]));
    pdu_start_pos = len;

    /* write request ID:   */
    len += asn1_write(ASN1_INT, rqdp->reqidlen, (PFVOID)rqdp->reqid, 
                    &(snmppack[len]));

    /* write error status   */
    len += asn1_write(ASN1_INT, 1, (PFVOID)&(rqdp->err_stat), &(snmppack[len]));

    /* write error index                 */
    /*temp_word = hs2net(rqdp->err_idx); */
    temp_word = 0; /* ***hack***    */
    len += asn1_write(ASN1_INT, 1, (PFVOID)&temp_word, &(snmppack[len]));

    /* we'll fill in varbind length at the end.   */
    varbindl_start = len;
    len += asn1_write_ld(ASN1_SEQ, 1, 0, &(snmppack[len]));
    varbind_start = len;

#if (DEBUG_BULK_LEN)
    DEBUG_ERROR("mksnmp: actual header len = ", EBS_INT1, len, 0);
#endif
    for (bl = rqdp->bindlf; bl != 0; bl = bl->sb_next)
    {
        tc_movebytes(&(snmppack[len]), (PFBYTE)bl->sb_a1str, bl->sb_a1slen);
        len += bl->sb_a1slen;
#if (DISPLAY_RAW_DATA)
        out_raw_data("var: ",bl->sb_a1str,bl->sb_a1slen);
#endif
#if (DEBUG_SNMP)
        var_bindings++;
#endif
    }
    SNMP_SAY("var_bindings=",EBS_INT1,var_bindings,0);

    /* now fill in all the stuff we left out                */
    /* write varbind length -- force the long definite form */
    asn1_write_ld(ASN1_SEQ, len-varbind_start, 0, &(snmppack[varbindl_start]));

    /* write pdu length   */
    asn1_write_ld(PDU_RESP, len-pdu_start_pos, 0, &(snmppack[pdu_header_pos]));

    /* write total sequence length   */
    asn1_write_ld(ASN1_SEQ, len-sequence_start, 0, snmppack);

#if (INCLUDE_SNMPV2)
    /* fill in authdigest if necessary   */
    if ((rqdp->version == 2) && (rqdp->authentication))
    {
#if (INCLUDE_SNMPV2_AUTHENTICATE)
        /* put the user key into the authdigest   */
        tc_movebytes(&(snmppack[authdigest_start]),
        snmpv2u_users_ptr[rqdp->usernum].authkey, 16);

        /* calculate digest   */
        MD5Init(&MD);
        MD5Update(&MD, snmppack, len);
        MD5Update(&MD, snmpv2u_users_ptr[rqdp->usernum].authkey, 16);
        MD5Final (&MD);
        /* put digest into message   */
        tc_movebytes(&(snmppack[authdigest_start]), MD.digest, 16);
#else
        return(-1);
#endif
    }

    retval = des_encrypt(snmppack, len);
    if (retval == -1)
        return(-1);
#endif


#if (DEBUG_SNMP && SNMPV2_DUMP_PACKETS)
    _hexdump(snmppack, len);
#endif

    return((int)len);      
}

/* ********************************************************************   */
/* calc_snmp_head_size - calculates size of SNMP header                   */
/*                                                                        */
/*    Calculates size of header of response                               */
/*                                                                        */
/*    Returns the length of the formatted data                            */
/*                                                                        */

dword calc_snmp_head_size(struct req_desc *rqdp)
{
dword i = 0;

    /* write sequence header -- we'll put the correct size in later   */
    i += a1len(32000, FALSE);

    /* write version number   */
    i += a1len(1, TRUE);

    /* write community string (this is the name from the input packet)   */
    if (rqdp->version == 0 || rqdp->version == 1)
    {
        i += a1len(rqdp->comm_name_len, FALSE);     /* length */
        i += rqdp->comm_name_len;                   /* comm name */
    }

#if (INCLUDE_SNMPV2)
    if (rqdp->version == 2)
    {
        /* write community header -- fill in correct size later   */
        i += a1len(32000, FALSE);                   /* length */
        i += rqdp->comm_name_len;                   /* comm name */

        /* write model   */
        i++;

        /* write quality of service byte:              */
        i++;

        /* write agentID   */
        i += 12;

        /* write agentBoots   */
        i += 4;

        /* write agentTime   */
        i += 4;

        /* write max_size; tbd: configuration for this   */
        i += 2;

        /* write username len & username   */
        i++;
        i += rqdp->userlen;

        /* write authentication info   */
        if (!rqdp->authentication)
        {
            i++;
        }
        else
        {
            i++;
            i += 16; /* we'll fill in the authdigest later */
        }
    }
#endif

    /* PDU header -- fill in length later ***hacked***   */
    i += a1len(32000, FALSE);

    /* write request ID:   */
    i += a1len(rqdp->reqidlen, TRUE);

    /* write error status   */
    i += a1len(1, TRUE);

    /* write error index   */
    i += a1len(1, TRUE);

    /* we'll fill in varbind length at the end.   */
    i += a1len_ld(1, FALSE);

    return(i);      
}

/* ********************************************************************   */
/* check_size_mksnmp - checks if size of SNMP response is too big         */
/*                                                                        */
/*    Checks if size of response will fit in max_resp_len bytes.          */
/*                                                                        */
/*    Returns the length of the formatted data or -1 if it will           */
/*    be too big.                                                         */
/*                                                                        */

int check_size_mksnmp(struct req_desc *rqdp, dword max_resp_len)
{
dword     len;
PSNBENTRY bl;

    len = calc_snmp_head_size(rqdp);

    for (bl = rqdp->bindlf; bl != 0; bl = bl->sb_next)
    {
        if ((len + bl->sb_a1slen) > max_resp_len)
        {
            DEBUG_ERROR("check_size_mksnmp: act, max", EBS_INT2, 
                len + bl->sb_a1slen, max_resp_len);
            rqdp->err_stat = SERR_TOO_BIG;
            rqdp->err_idx  = len;
            return(-1);
        }
        len += bl->sb_a1slen;
    }

    if (len > max_resp_len)
    {
        DEBUG_ERROR("check_size_mksnmp: len, exp", EBS_INT2, len, max_resp_len);
        rqdp->err_stat = SERR_TOO_BIG;
        rqdp->err_idx  = len;
        return(-1);
    }

    return (int)len;      
}



#if (INCLUDE_TRAPS)
/* ********************************************************************   */
/* snmp_trap_setup - setup connection for sending traps                   */
/* ********************************************************************   */
BOOLEAN snmp_trap_setup(void)
{
    /* Allocate a socket for the SNMP traps if this is the   */
    /* first time the configuration is done                  */
    if (trap_socket < 0)
    {
        trap_socket =  socket(AF_INET, SOCK_DGRAM, 0);
    }

    /* If we cannot allocate the socket, print error message   */
    if (trap_socket < 0)  
    {
        DEBUG_ERROR("snmp_trap_setup: Could not allocate a socket for SNMP traps",
                    NOVAR, 0, 0);
        return(FALSE);
    }
    return(TRUE);
}

#if (INCLUDE_SNMPV2)
/* ********************************************************************   */
int mk_v2trap(PFBYTE snmppack, struct req_desc *rqdp, POID enterprise_oid,  
              int sp_trap_no, int gn_trap_no)
{
dword len = 0;
dword sequence_start;
dword pdu_header_pos;
dword pdu_start_pos;
dword varbindl_start;
dword varbind_start;
PSNBENTRY bl;
word temp_word;
#if (DEBUG_SNMP)
    int var_bindings=0;
#endif
int retval;
byte reqid[10]={0}; /* tbd */
struct snbentry sysUpTime_snb={SYSUPTIME_OID,{ASN1_OBJID,{0}},0,0,0,0};
struct snbentry snmpTrapOID_snb={SYSUPTIME_OID,{ASN1_OBJID,{0}},0,0,0,0};
DCU msg;
PFBYTE snmp_tempbuf;
struct oid trap_oid_table[]={
    SNMPTRAP_COLDSTART_OID,
    SNMPTRAP_WARMSTART_OID,
    SNMPTRAP_LINKDOWN_OID,
    SNMPTRAP_LINKUP_OID,
    SNMPTRAP_AUTHFAIL_OID,
    SNMPTRAP_EGPLOSS_OID
};

    ARGSUSED_INT(gn_trap_no);

    SNMP_SAY("Formatting V2 output packet . . .",NOVAR,0,0);

    /* get temporary scratch buffer for snb2a_one   */
    msg = os_alloc_packet(CFG_ETHERSIZE, SNMP_MKTRAPV2_ALLOC);
    if (!msg)
        return(-1);

    snmp_tempbuf = DCUTODATA(msg);

    /* set up value fields for sysUpTime_snb and snmpTrapOID_snb   */
    calc_sys_up_time();
    tc_movebytes(&(sysUpTime_snb.sb_val.sv_val.sv_int),
        &(MIB_VAR(SysUpTime)),sizeof(dword));
    tc_movebytes(&(snmpTrapOID_snb.sb_val.sv_val.sv_oid),
                 enterprise_oid ?
                 enterprise_oid:&(trap_oid_table[sp_trap_no]),sizeof(struct oid));

    /* write sequence header -- we'll put the correct size in later   */
    len += asn1_write(ASN1_SEQ, 32000, 0, &(snmppack[len]));
    sequence_start = len;

    /* write version number   */
    rqdp->version=1;
    len += asn1_write(ASN1_INT, 1, (PFVOID)&(rqdp->version), &(snmppack[len]));

    /* write community string   */
    len += asn1_write(ASN1_OCTSTR,
                    tc_strlen(snmp_internal_info.community_out_trap),
                    (PFVOID)snmp_internal_info.community_out_trap,
                    &(snmppack[len]));

    /* PDU header -- fill in length later ***hacked***   */
    pdu_header_pos = len;
    len += asn1_write(PDU_RESP, 32000, 0, &(snmppack[len]));
    pdu_start_pos = len;

    /* write request ID    */
    len += asn1_write(ASN1_INT,10,(PFVOID)reqid, 
                    &(snmppack[len]));

    /* write error status   */
    rqdp->err_stat=0; /* tbd */
    len += asn1_write(ASN1_INT, 1, (PFVOID)&(rqdp->err_stat), &(snmppack[len]));

    /* write error index                 */
    /*temp_word = hs2net(rqdp->err_idx); */
    temp_word = 0; /* ***hack***    */
    len += asn1_write(ASN1_INT, 1, (PFVOID)&temp_word, &(snmppack[len]));

    /* we'll fill in varbind length at the end.   */
    varbindl_start = len;
    len += asn1_write_ld(ASN1_SEQ, 1, 0, &(snmppack[len]));
    varbind_start = len;

    /* write sysUpTime and snmpTrapOID into outgoing packet   */
    if (snb2a_one(rqdp,&sysUpTime_snb,snmp_tempbuf) == -1)
    {
        os_free_packet(msg);
        return(-1);
    }

    tc_movebytes(&(snmppack[len]),
        (PFBYTE)sysUpTime_snb.sb_a1str,
        sysUpTime_snb.sb_a1slen);
    len += sysUpTime_snb.sb_a1slen;

    if (snb2a_one(rqdp,&snmpTrapOID_snb,snmp_tempbuf) == -1)
    {
        os_free_packet(msg);
        return(-1);
    }

    tc_movebytes(&(snmppack[len]), (PFBYTE)snmpTrapOID_snb.sb_a1str,
        snmpTrapOID_snb.sb_a1slen);
    len += snmpTrapOID_snb.sb_a1slen;

    /* convert bindings to ASN.1 notation   */
    if (snb2a(rqdp) != SNMP_OK)
    {
        DEBUG_ERROR("mk_v2trap: snb2a failed", NOVAR, 0, 0);
        if (msg)
            os_free_packet(msg);
        return -1;
    }

    /* write variable bindings in rqdp into outgoing packet   */
    for (bl = rqdp->bindlf; bl != 0; bl = bl->sb_next)
    {
        tc_movebytes(&(snmppack[len]), (PFBYTE)bl->sb_a1str, bl->sb_a1slen);
        len += bl->sb_a1slen;
#if (DISPLAY_RAW_DATA)
        out_raw_data("var: ",bl->sb_a1str,bl->sb_a1slen);
#endif
#if (DEBUG_SNMP)
        var_bindings++;
#endif
    }
    SNMP_SAY("var_bindings=",EBS_INT1,var_bindings,0);

    /* now fill in all the stuff we left out                */
    /* write varbind length -- force the long definite form */
    asn1_write_ld(ASN1_SEQ, len-varbind_start, 0, &(snmppack[varbindl_start]));

    /* write pdu length   */
    asn1_write_ld(PDU_RESP, len-pdu_start_pos, 0, &(snmppack[pdu_header_pos]));

    /* write total sequence length   */
    asn1_write_ld(ASN1_SEQ, len-sequence_start, 0, snmppack);

    retval = des_encrypt(snmppack, len);
    if (retval == -1)
    {
        os_free_packet(msg);
        return(-1);
    }

#if (DEBUG_SNMP && SNMPV2_DUMP_PACKETS)
    _hexdump(snmppack, len);
#endif

    os_free_packet(msg);
    return (int)len;      
}
#endif /* INCLUDE_SNMP */


/* ********************************************************************   */
int mktrap(PFBYTE snmppack, PFBYTE buffer2, int buf_len, 
           struct req_desc *rqdp, POID enterprise_oid,  
           int sp_trap_no, int gn_trap_no, PFBYTE my_ip)
{
PFBYTE pp, cp;
PSNBENTRY bl;
byte tmpbuff[40];
dword  len, estlen;
DCU msg;
dword res_len;

    SNMP_SAY("Formatting trap packet.",NOVAR,0,0);

    if (!buffer2)
    {
        msg = os_alloc_packet(CFG_ETHERSIZE, SNMP_MKTRAP_ALLOC);
        if (!msg)
        {
            /* return(SERR_ALLOC_FAIL);   */
            rqdp->err_stat = SERR_ALLOC_FAIL;
            rqdp->err_idx = 0;
            return(-1); /* [i_a] errorcode must be set, as LENGTH is returned. SERR_ALLOC_FAIL is a POSSITIVE number and will look like 'OK' to caller */
        }
        buffer2 = DCUTODATA(msg);
    }
    else 
    {
        msg = (DCU)0;
    }

    pp = buffer2;   /* set up pointer to write to buffer */

    if (rqdp->reqidlen == 0) 
    {               /* if id len == 0, get new reqid    */
        tc_movebytes(rqdp->reqid, (PFBYTE) &clktime, sizeof(clktime));
        rqdp->reqidlen = sizeof(clktime);
    }

    /* convert bindings to ASN.1 notation   */
    if (snb2a(rqdp) != SNMP_OK)
    {
        DEBUG_ERROR("mktrap: snb2a failed", NOVAR, 0, 0);
        if (msg)
            os_free_packet(msg);
        return -1;
    }

    /* check total length of the packet to be created                  */
    /* add up total length of ASN.1 representations of variables       */
    for (estlen=0, bl=rqdp->bindlf; (int)(estlen)<buf_len && bl; bl=bl->sb_next) 
        estlen += bl->sb_a1slen;

    /* if too long, or if adding the header makes it too long,   */
    /* set error status to tooBig and return                     */
    if (bl || ((int)(estlen + SNMAXHLEN) >= buf_len)) 
    {
        rqdp->err_stat = SERR_TOO_BIG;
        rqdp->err_idx = 0;
        if (msg)
            os_free_packet(msg);
        return -1;
    }

    /* go backwards through snbentry, writing out the bindings    */
    for (bl=rqdp->bindle; bl; bl=bl->sb_prev) 
    {
        cp = (PFBYTE)&bl->sb_a1str[bl->sb_a1slen-1];
        while (cp >= bl->sb_a1str)
            *pp++ = *cp--;
    }
    /* write the length of the bindings and an ASN1_SEQ type      */
    len = a1writelen(tmpbuff, (dword)(pp - buffer2));
    for (cp = &tmpbuff[len-1]; cp >= tmpbuff; ) 
        *pp++ = *cp--;
    *pp++ = ASN1_SEQ;

    /* **********************   */
    /* timestamp                */
    calc_sys_up_time();
    len = a1writeint((long)MIB_VAR(SysUpTime), tmpbuff, ASN1_INT);
    for (cp = &tmpbuff[len-1]; cp >= tmpbuff; ) 
        *pp++ = *cp--;
    *pp++ = ASN1_TIMETICKS;

    /* write the generic trap type    */
    len = a1writeint((long)(gn_trap_no), tmpbuff, ASN1_INT);
    for (cp = &tmpbuff[len-1]; cp >= tmpbuff; ) 
        *pp++ = *cp--;
    *pp++ = ASN1_INT;

    /* write the specific trap type   */
    len = a1writeint((long)(sp_trap_no), tmpbuff, ASN1_INT);
    for (cp = &tmpbuff[len-1]; cp >= tmpbuff; ) 
        *pp++ = *cp--;
    *pp++ = ASN1_INT;

    /* agent address   */
    tc_mv4(tmpbuff, my_ip, IP_ALEN);
    for (cp = &tmpbuff[IP_ALEN-1]; cp >= tmpbuff; ) 
        *pp++ = *cp--;
    *pp++ = IP_ALEN;
    *pp++ = ASN1_IPADDR;

    /* write either supplied OID or one from the MIB table   */
    if (enterprise_oid)
        len = a1writeoid(tmpbuff, enterprise_oid);
    else
        len = a1writeoid(tmpbuff, (POID)&MIB_VAR(SysObjectID));

    for (cp = &tmpbuff[len-1]; cp >= tmpbuff; ) 
        *pp++ = *cp--;
    *pp++ = ASN1_OBJID;

    /* write the packet length and pdutype   */
    len = a1writelen(tmpbuff, (dword)(pp - buffer2));
    for (cp = &tmpbuff[len-1]; cp >= tmpbuff; )
        *pp++ = *cp--;
    *pp++ = PDU_TRAP;

    /* write the community and the version                       */
    /* NOTE: snvcback is already backwards and includes ASN1_INT */
    tc_movebytes(pp, (PFBYTE)snvcback_trap, snvclen_trap);
    pp += snvclen_trap;

    /* write the total packet length   */
    len = a1writelen(tmpbuff, (dword)(pp - buffer2));
    for (cp = &tmpbuff[len-1]; cp >= tmpbuff; )
        *pp++ = *cp--;
    *pp++ = ASN1_SEQ;

    /* reverse the entire finished packet   */
    res_len = (dword)(pp - buffer2);
    for (--pp, cp = snmppack; (ADDR_GR_EQUAL(pp,buffer2) && res_len > 0); )
    {
        *cp++ = *pp--;
        res_len--;
    }

    if (msg)
        os_free_packet(msg);
    return (int)(cp - snmppack);
}

#endif /* INCLUDE_TRAPS */

