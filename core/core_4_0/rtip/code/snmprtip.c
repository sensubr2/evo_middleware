/*                                                                      */
/* SNMPRTIP.C - SNMP's Interface to RTIP functions for table processing */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/* Module description:                                                  */
/*   This moduld contains SNMP's Interface to RTIP functions for table  */
/*   processing                                                         */

#include "osenv.h"  /* IPW */
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "osport.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
#include "md5.h"
#endif
#include "inlines.h"
#include "xtype.h"
#include "apitype.h"
#include "apiofs.h"


/* ********************************************************************   */
#define DEBUG_SNMP_RTIP 0

#define SAT_TYPE 1      /* Address Translation Table */
#define SNM_TYPE 2      /* ip Net To Media Net Address */

#define NIS_UP      0x1
#define NIS_DOWN    0x2
#define NIS_TESTING 0x3

/* interface type   */
/* #define SNMP_OTHER      1    ** none of the following ** (already declared in snmp.h) */
#define SNMP_ETHERNET   6
#define SNMP_PPP        23
#define SNMP_LOOPBACK   24
#define SNMP_SLIP       28
#define SNMP_DOCSIS     127      
#define SNMP_DVBRC      146      


#if (INCLUDE_ARP)
  /* ipNetToMediaType   */
  #define NM_OTHER    1
  #define NM_INVALID  2
  #define NM_DYNAMIC  3
  #define NM_STATIC   4
#endif /* INCLUDE_ARP */

/* rs232PortType   */
#define RS_OTHER_TYPE 1
#define RS_RS232_TYPE 2
#define RS_RS422_TYPE 3
#define RS_RS423_TYPE 4
#define RS_V35_TYPE   5

/* rs232AsyncPortStopBits   */
#define RS_STOP_1   1
#define RS_STOP_2   2
#define RS_STOP_25  3
#define RS_STOP_DYN 4

/* rs232AsyncPortParity   */
#define RS_PARITY_NONE  1
#define RS_PARITY_ODD   2
#define RS_PARITY_EVEN  3
#define RS_PARITY_MARK  4
#define RS_PARITY_SPACE 5

/* rs232AsyncPortAutoBand   */
#define SNMP_ENABLED    1
#define SNMP_DISABLED   2

/* rs232PortInFlowType and rs232PortOutFlowType   */
#define RS_FLOW_NONE    1
#define RS_FLOW_CTSTRS  2
#define RS_FLOW_DSRDTR  3

/* rs232InSigName and rs232OutSigName   */
#define RIO_SIG_RTS     1   /* Request to Send */
#define RIO_SIG_CTS     2   /* Clear to Send */
#define RIO_SIG_DSR     3   /* Data Set Ready - read from CR */
#define RIO_SIG_DTR     4   /* Data Terminal Ready */
#define RIO_SIG_RI      5   /* Ring Indicator - read from CR */
#define RIO_SIG_DCD     6   /* Received Line Signal Detector */
#define RIO_SIG_SQ      7   /* Signal Quality Detector */
#define RIO_SIG_SRS     8   /* Data Signaling Rate Selector */
#define RIO_SIG_SRTS    9   /* Secondary Request to Send */
#define RIO_SIG_SCTS    10  /* Secondary Clear to Send */
#define RIO_SIG_SDCD    11  /* Secondary Received Line Signal Detector */
#define RIO_LAST_SIG    RIO_SIG_DTR     /* last supported signal */

/* rs232InSigState and rs232OutSigState    */
#define RIO_SIG_NONE    1
#define RIO_SIG_ON      2
#define RIO_SIG_OFF     3

/* paramter to sio_getn   */
#define IN_SIGNAL       1
#define OUT_SIGNAL      2

/* ********************************************************************   */
#if (INCLUDE_ARP)
extern ARPCACHE  tc_arpcache[CFG_ARPCLEN];      /* arp cache */
#endif /* INCLUDE_ARP */
extern EDEVTABLE  *devices_ptr;
extern ROUTE  rt_table[CFG_RTSIZE];   /* routing table */
extern int  total_devices;
extern byte  tcp_state_to_snmp[14];
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
extern RS232_IF_INFO  rs232_if_info_arry[CFG_NUM_RS232];
#endif

/* ********************************************************************   */
/* internal routine prototypes                                            */

int sae_match(PSNBENTRY bindl, int *iface, word *field, BOOLEAN getn);
int sae_findnext(int iface);
#if (INCLUDE_ARP)
int at_match(PSNBENTRY bindl, int *iface, int *entry, word *field,
             int type, BOOLEAN getn);
int at_findnext(int entry, int  iface);
int atcmp(PARPCACHE pae1, PARPCACHE pae2);
#endif /* INCLUDE_ARP */
int sif_match(PSNBENTRY bindl, int *iface, word *field, BOOLEAN getn);
int srt_match(PSNBENTRY bindl, PROUTE *rtp, int *rtl, word *field, BOOLEAN getn);
PROUTE srt_findnext(PROUTE rtp, int *rtl);
int stc_findnext(int tcbn);
int stc_match(PSNBENTRY bindl, word *field, int *tcbn, BOOLEAN getn);
int sntcpcmp(int tcb1, int tcb2);
int snudpcmp(int tcb1, int tcb2);
int sud_match(PSNBENTRY bindl, word *field, int *tcbn, BOOLEAN getn);
int sud_findnext(int tcbn);
int srs_match(PSNBENTRY bindl, word *field, int *minor_no, BOOLEAN getn);
int srs_findnext(int minor_no);
int srio_findnext(int signal);
int srio_match(PSNBENTRY bindl, word *field, int *minor_no, int *signal, BOOLEAN getn);
int sri_get(struct req_desc *rqdp, PSNBENTRY bindl);
int sro_get(struct req_desc *rqdp, PSNBENTRY bindl);
int set_match(PSNBENTRY bindl, int *device_no, word *field, BOOLEAN getn);

/* ********************************************************************   */
/* TABLE GET/SET ROUTINES                                                 */
/* ********************************************************************   */

/* ********************************************************************   */
/* ipAddrTable - IP address table - Interface Table                       */
/*      accesses the interface table accessing table in lex order of      */
/*      IP addresses                                                      */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * sae_get - perform a get on a variable in the IP Address Entry Table
 *------------------------------------------------------------------------
 */
int sae_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
int    iface;
word   field;
PIFACE pi;
dword  frag_size;
    
    ARGSUSED_PVOID(rqdp);

    if (sae_match(bindl, &iface, &field, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;
    PI_FROM_OFF(pi, iface-1)
    if (!pi)
        return SERR_NO_SUCH;

    switch (field) 
    {
    case 1:     /* ipAdEntAddr */
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_movebytes(SVIPADDR(bindl), pi->addr.my_ip_addr, IP_ALEN);
        return SNMP_OK;
    case 2:     /* ipAdEntIfIndex */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = iface;
        return SNMP_OK;
    case 3:     /* ipAdEntNetMask */
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_movebytes(SVIPADDR(bindl), pi->addr.my_ip_mask, IP_ALEN);
        return SNMP_OK;
    case 4:     /* ipAdEntBcastAddr */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = 1;   /* ip_broadaddr & 0x1 which always = 1 */
        return SNMP_OK;
    case 5:     /* ipAdEntReasmMaxSize */
        SVTYPE(bindl) = ASN1_INT;
#if (INCLUDE_FRAG)
        frag_size = pi->addr.max_reasm_size;
        
        if (frag_size > 0xffff)                 /* limit to range specifed */
            frag_size = 0xffff;                 /* in RFC */
#else
        frag_size = 0;
#endif
        SVINT(bindl) = (long)frag_size;
        return SNMP_OK;
    default:
        break;
    }
    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * sae_getf - perform a getfirst on a variable in the IPAddr Entry Table
 *------------------------------------------------------------------------
 */
int sae_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
int     iface, oidi;
PIFACE  pi;

    ARGSUSED_PVOID(rqdp);

    iface = sae_findnext(-1);

    PI_FROM_OFF(pi, iface-1)
    if (!pi)
        return SERR_NO_SUCH;

    /* write the objid into the bindings list and call get func   */
    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);
    oidi = mip->mi_objid.len;

    bindl->sb_oid.id[oidi++] = (word) 1;    /* field */
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], pi->addr.my_ip_addr);
    bindl->sb_oid.len = (word)(oidi + IP_ALEN);
    
    return sae_get(rqdp, bindl);
}

/*------------------------------------------------------------------------
 * sae_getn - perform a getnext on a variable in the IPAddr Entry Table
 *------------------------------------------------------------------------
 */
int sae_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
word    field;
int     iface, oidi;
PIFACE  pi;

    if (sae_match(bindl, &iface, &field, TRUE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;

    if ((iface = sae_findnext(iface)) == -1) 
    {
        iface = sae_findnext(-1);    
        if (++field > SNUMF_AETAB) 
            return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
    }
    PI_FROM_OFF(pi, iface-1)
    if (!pi)
        return SERR_NO_SUCH;

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    oidi = SAE_OIDLEN;
    bindl->sb_oid.id[oidi++] = field;
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], pi->addr.my_ip_addr);
    bindl->sb_oid.len = (word)(oidi + IP_ALEN);

    return sae_get(rqdp, bindl);
}

/*------------------------------------------------------------------------
 * sae_set - return error: the IP Address Entry Table is read-only
 *------------------------------------------------------------------------
 */
int sae_set(PSNBENTRY bindl, PMIB mip)
{
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);

    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * sae_match - check if a variable exists in the IP Address Entry Table
 *------------------------------------------------------------------------
 */
int sae_match(PSNBENTRY bindl, int *iface, word *field, BOOLEAN getn)
{
int     oidi;
PIFACE  pi;

    oidi = SAE_OIDLEN;  /* skip over fixed part of objid */

    /* extract field from object id   */
    if ((*field = bindl->sb_oid.id[oidi++]) > SNUMF_AETAB)
        return SERR_GEN_ERR;

    /* extract iface from object id if included in it or get first      */
    /* one if it is not                                                 */
    /* if not included in obj id; i.e doing a GetNext request and have  */
    /* processed all of the object id, then the manager                 */
    /* passed only the field and not the interface in the               */
    /* object id, therefore, start with the first interface             */
    /* NOTE: getn will increment the iface to 1 since it is a GetNext   */
    /*       which correlates to first interface (offset 0)             */
    if (getn && (oidi == bindl->sb_oid.len))
        *iface = -1;    /* force getn to find first, i.e. call sae_findnext(-1) */
    else
    {
        for (*iface = 1; *iface <= CFG_NIFACES; (*iface)++)
        {
            PI_FROM_OFF(pi, *iface-1)
            if (!pi)
                return SERR_NO_SUCH;
            if (soipequ((PFWORD)&bindl->sb_oid.id[oidi], 
                        pi->addr.my_ip_addr, IP_ALEN))
                break;
        }
        oidi += IP_ALEN;
    }

    if (*iface > CFG_NIFACES)
        return SERR_GEN_ERR;


    if (oidi != bindl->sb_oid.len)  /* verify oidi at end of objid  */
        return SERR_GEN_ERR;
    return SNMP_OK;
}

/*-----------------------------------------------------------------------
 * sae_findnext - find the next interface in the lexical ordering
 *-----------------------------------------------------------------------
 */
int sae_findnext(int iface)
{
int     i, nextif;
PIFACE  pi1, pi2, pi_next;
    
    pi_next = pi2 = (PIFACE)0;  /* keep compiler happy */
    for (nextif = -1, i = 1; i <= CFG_NIFACES; ++i) 
    {
        PI_FROM_OFF(pi1, i-1)
        if (!pi1)
            return -1;
        if ( !(pi1->addr.valid_flags & IP_ADDR_VALID) )
            continue;

        if (iface >= 0)
        {
            PI_FROM_OFF(pi2, iface-1)
            if (!pi2)
            {
                return -1;
            }
            else if (blkcmp(pi1->addr.my_ip_addr, pi2->addr.my_ip_addr, IP_ALEN) <= 0)
            {
                continue;
            }
        }

        if (nextif > 0)
        {
            PI_FROM_OFF(pi_next, nextif-1)
            if (!pi_next)
                return -1;
        }
        if ( nextif < 0 || blkcmp(pi1->addr.my_ip_addr, 
                                  pi_next->addr.my_ip_addr, IP_ALEN) < 0 )
            nextif = i;
    }
    return nextif;
}

/* ********************************************************************   */
/* at - atTable - Arp Cache table                                         */
/* nm - ipNetToMediaTable - Arp Cache table                               */
/*      accesses Arp cache in lex order of IP address starting with       */
/*      the first interface                                               */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * at_get - do a get on a variable in the Address Translation Table
 *------------------------------------------------------------------------
 */
int at_get(struct req_desc *rqdp, PSNBENTRY bindl, int type)
{
#if (INCLUDE_ARP)
    int     iface, entry;
    word    field;

    if (at_match(bindl, &iface, &entry, &field, type, FALSE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("at_get - no match", LEVEL_2,  NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    switch (field) 
    {
    case 1:     /* atIfIndex, ipNetToMediaIndex */
        DEBUG_LOG("at_get - matched - get field, atIfIndex", 
            LEVEL_2, EBS_INT1, entry, 0);
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = iface;
        return SNMP_OK;
    case 2:     /* atPhysAddress, ipNetToMediaPhysAddress */
        DEBUG_LOG("at_get - matched - get field = atPhysAddress", 
            LEVEL_2, NOVAR, 0, 0);
        SVTYPE(bindl) = ASN1_OCTSTR;
        SVSTR(bindl) = (PFCHAR)os_snmp_mem_alloc(ETH_ALEN, rqdp);
        if (!SVSTR(bindl))
            return SERR_ALLOC_FAIL;
        tc_movebytes((PFBYTE)SVSTR(bindl), tc_arpcache[entry-1].arpc_hw_addr,
            ETH_ALEN);
        SVSTRLEN(bindl) = ETH_ALEN;
        return SNMP_OK;
    case 3:     /* atNetAddress, ipNetToMediaNetAddress */
        DEBUG_LOG("at_get - matched - get field = atNetAddress", 
            LEVEL_2, NOVAR, 0, 0);
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_movebytes(SVIPADDR(bindl), tc_arpcache[entry-1].arpc_ip_addr,
            IP_ALEN);
        return SNMP_OK;
    case 4:     /* ipNetToMediaType */
        if (type == SNM_TYPE)
        {
            DEBUG_LOG("at_get - matched - get field = Type", LEVEL_2, NOVAR, 0, 0);
            SVTYPE(bindl) = ASN1_INT;
            SVINT(bindl) = NM_DYNAMIC;
            return SNMP_OK;
        }
    default:
        DEBUG_LOG("at_get - matched - get field = unknown = ", LEVEL_2, EBS_INT1, field, 0);
        break;
    }
#else
    ARGSUSED_PVOID(rqdp);
    ARGSUSED_PVOID(bindl);
    ARGSUSED_INT(type);
#endif /* INCLUDE_ARP */
    
    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * at_getf - do a getfirst on a variable in the Address Translation Table
 *------------------------------------------------------------------------
 */
int at_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int type)
{
#if (INCLUDE_ARP)
    int     iface, entry, oidi;

    DEBUG_LOG("at_getf called", LEVEL_2, NOVAR, 0, 0);  
    entry = -1;
#if (CFG_NIFACES == 1)
    iface = 1;
    entry = at_findnext(-1, iface);
#else
    for (iface=1; iface <= CFG_NIFACES; ++iface)
    {
        if ((entry = at_findnext(-1, iface)) > 0)
            break;
    }
#endif

    if (entry < 0)   /* no active interface found */
    {
        if (mip->mi_next)
            return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
        return SERR_NO_SUCH;        /* no next node */
    }
    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);
    oidi = mip->mi_objid.len;

    bindl->sb_oid.id[oidi++] = 1;       /* field    */
    bindl->sb_oid.id[oidi++] = (word)iface;
    bindl->sb_oid.id[oidi++] = 1;
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], 
             tc_arpcache[entry-1].arpc_ip_addr);
    bindl->sb_oid.len = oidi + IP_ALEN;

    return at_get(rqdp, bindl, type);
#else
    ARGSUSED_INT(type);
    if (mip->mi_next)
        return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
    return SERR_NO_SUCH;        /* no next node */
#endif /* INCLUDE_ARP */
}

/*------------------------------------------------------------------------
 * at_getn - do a getnext on a variable in the Address Translation Table
 *------------------------------------------------------------------------
 */
int at_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip,
            int type)
{
#if (INCLUDE_ARP)
    int entry, iface, oidi, i;
    word field;
    BOOLEAN start_over;
    word num_fields;

    DEBUG_LOG("at_getn called", LEVEL_2, NOVAR, 0, 0);  

    start_over = FALSE;
    if (at_match(bindl, &iface, &entry, &field, type, TRUE) == SERR_GEN_ERR)
    {
        DEBUG_ERROR("at_getn - no match",  NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }

    if (type == SNM_TYPE)
        num_fields = SNUMF_NMTAB;
    else
        num_fields = SNUMF_ATTAB;

    for (i=1; field <= num_fields && i<=CFG_NIFACES; ++i) 
    {
        /* for given iface, find next resolved arp entry   */
        if ((entry = at_findnext(entry, iface)) > 0)
            break;

        /* no more arpcache entries, move on to next interface;   */
        /* if at end of interfaces, move on to the next field     */
        if (++iface > CFG_NIFACES) 
        {
            DEBUG_LOG("at_get - set iface to 1", LEVEL_2, NOVAR, 0, 0);
            iface = 1;  /* start over again with first interface */
            ++field;    /*   but next field */
            if (!start_over)    /* only start over once */
            {
              i = 1; 
              start_over = TRUE;
            }
        }
    }

    if (entry <= 0)   /* no active interface found */
    {
        DEBUG_LOG("at_get - no entry",  LEVEL_2, NOVAR, 0, 0);
        return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
    }
    DEBUG_LOG("at_get - entry found - entry, iface = ",  LEVEL_2, 
        EBS_INT2, entry, iface);

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    /* ORDER IN MSG IS FIELD, IFACE, IPADDR   */
    oidi = SAT_OIDLEN;  /* skip the 3.1.1 */
    bindl->sb_oid.id[oidi++] = field;
    bindl->sb_oid.id[oidi++] = (word)iface;
    bindl->sb_oid.id[oidi++] = 1;
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], 
             tc_arpcache[entry-1].arpc_ip_addr);
    bindl->sb_oid.len = oidi + IP_ALEN;
    
    return at_get(rqdp, bindl, type);
#else
    ARGSUSED_INT(type);
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;        /* no next node */
#endif /* INCLUDE_ARP */
}

/*------------------------------------------------------------------------
 * at_verify - do a set on a variable in the Address Translation Table
 *------------------------------------------------------------------------
 */
int at_verify(PSNBENTRY bindl, PMIB mip, int type)
{
#if (INCLUDE_ARP)
    int     iface, entry;
    word    field;
    
    ARGSUSED_PVOID(mip);

    if (at_match(bindl, &iface, &entry, &field, type, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;
    switch (field) 
    {
    case 1:     /* atIfIndex */
        if (SVTYPE(bindl) != ASN1_INT)
            return SERR_BAD_VALUE;
        if (SVINT(bindl) <= 0)
            return SERR_BAD_VALUE;
        if ((int)SVINT(bindl) > CFG_NIFACES)
            return SERR_BAD_VALUE;
        return SNMP_OK;
    case 2:     /* atPhysAddress */
        if (SVTYPE(bindl) != ASN1_OCTSTR)
            return SERR_BAD_VALUE;
        if (SVSTRLEN(bindl) != ETH_ALEN)
            return SERR_BAD_VALUE;
        return SNMP_OK;
    case 3:     /* atNetAddress */
        if (SVTYPE(bindl) != ASN1_IPADDR)
            return SERR_BAD_VALUE;
        return SNMP_OK;
    case 4:     /* ipNetToMediaType */
        if (type == SNM_TYPE)
        {
            if (SVTYPE(bindl) != ASN1_INT)
                return SERR_BAD_VALUE;
            if (SVINT(bindl) == NM_INVALID)
                tc_arp_purge_timeout(entry-1);
            return SNMP_OK;
        }
    default:
        break;
    }
#else
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);
    ARGSUSED_INT(type);
#endif /* INCLUDE_ARP */

    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * at_set - do a set on a variable in the Address Translation Table
 *------------------------------------------------------------------------
 */
int at_set(PSNBENTRY bindl, PMIB mip, int type)
{
#if (INCLUDE_ARP)
    int     iface, entry;
    word    field;
    
    ARGSUSED_PVOID(mip);

    if (at_match(bindl, &iface, &entry, &field, type, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;
    switch (field) 
    {
    case 1:     /* atIfIndex */
        /* NOTE: already verified     */
        /* NOTE: only effects retries */
        PI_FROM_OFF(tc_arpcache[entry-1].pi, (int)SVINT(bindl-1))
        return SNMP_OK;
    case 2:     /* atPhysAddress */
        /* NOTE: already verified   */
        tc_movebytes(tc_arpcache[entry-1].arpc_hw_addr, 
                     (PFBYTE)SVSTR(bindl),
                     ETH_ALEN);
        if (tc_comparen((PFBYTE)SVSTR(bindl), nulladdr, ETH_ALEN))
            tc_arpcache[entry-1].arpc_state = ARPC_STATE_FREE;
        return SNMP_OK;
    case 3:     /* atNetAddress */
        tc_movebytes(tc_arpcache[entry-1].arpc_ip_addr, SVIPADDR(bindl), IP_ALEN);
        return SNMP_OK;
    case 4:     /* ipNetToMediaType */
        if (type == SNM_TYPE)
        {
            /* NOTE: already verified   */
            if (SVINT(bindl) == NM_INVALID)
                tc_arp_purge_timeout(entry-1);
            return SNMP_OK;
        }
    default:
        break;
    }
#else
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);
    ARGSUSED_INT(type);
#endif /* INCLUDE_ARP */

    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * at_match - check if a variable exists in the Addr Translation Table
 *------------------------------------------------------------------------
 */
#if (INCLUDE_ARP)
int at_match(PSNBENTRY bindl, int *iface, int *entry, word *field,
             int type, BOOLEAN getn)
{
    int     oidi;
    PARPCACHE pae;
    PIFACE pi;
    word num_fields;

    /* ORDER IN MSG IS FIELD, IFACE, IPADDR   */

    if (type == SNM_TYPE)
        num_fields = SNUMF_NMTAB;
    else
        num_fields = SNUMF_ATTAB;

    oidi = SAT_OIDLEN;
    if ((*field = bindl->sb_oid.id[oidi++]) > num_fields)
    {
        DEBUG_ERROR("at_match - field to large", EBS_INT1, *field, 0);
        return SERR_GEN_ERR;
    }

    /* extract iface from object id if included in it or get first      */
    /* one if it is not;                                                */
    /* if not included in obj id; i.e doing a GetNext request and have  */
    /* processed all of the object id, then the manager                 */
    /* passed only the field and not the interface in the               */
    /* object id, therefore, start with the first interface             */
    /* NOTE: getn will increment the iface to 1 since it is a GetNext   */
    /*       which correlates to first interface (offset 0)             */
    if (getn && (oidi == bindl->sb_oid.len))
    {
        /* force getn to do a find first entry; i.e. at_findnext(-1, 1)   */
        *entry = -1;
        *iface = 1;
    }
    else
    {
        if ((*iface = (int)bindl->sb_oid.id[oidi++]) > CFG_NIFACES)
        {
            DEBUG_ERROR("at_match - iface to large", EBS_INT1, *iface, 0);
            return SERR_GEN_ERR;
        }
        oidi++;     /* skip over the 1 */
        /*
         * oidi now points to IPaddr.  Read it and match it against
         * the correct arp cache entry to get entry number
         */
        for (*entry = 1; *entry <= CFG_ARPCLEN; (*entry)++) 
        {
            pae = (PARPCACHE)&tc_arpcache[(*entry)-1];
            PI_FROM_OFF(pi, (*iface)-1)
            if (pae->arpc_state != ARPC_STATE_FREE &&
                pae->pi == pi &&
                soipequ((PFWORD)&bindl->sb_oid.id[oidi], pae->arpc_ip_addr, IP_ALEN))
                break;
        }
        oidi += IP_ALEN;
    }

    if (*entry > CFG_ARPCLEN)
    {
        DEBUG_ERROR("at_match - entry to large", EBS_INT1, *entry, 0);
        return SERR_GEN_ERR;
    }
    if (oidi != bindl->sb_oid.len)
    {
        DEBUG_ERROR("at_match - len to large", EBS_INT1, bindl->sb_oid.len, 0);
        return SERR_GEN_ERR;    /*  oidi is not at end of objid */
    }
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * at_findnext - for given iface, find next resolved arp entry
 *------------------------------------------------------------------------
*/
int at_findnext(int entry, int iface)
{
int i, next;
PARPCACHE pae;
PIFACE pi;

    DEBUG_LOG("at_findnext - entry, iface = ", LEVEL_2, EBS_INT2, entry, iface);
    next = -1;
    for (i = 1; i <= CFG_ARPCLEN; ++i) 
    {
        pae = (PARPCACHE)&tc_arpcache[i-1];     /* new one to check for */
        PI_FROM_OFF(pi, iface-1)
        if (pae->arpc_state == ARPC_STATE_FREE ||
            pae->pi != pi ||
            (entry > 0 && atcmp(pae, (PARPCACHE)&tc_arpcache[entry-1]) <= 0))
            continue;
        if (next < 0 || atcmp(pae, (PARPCACHE)&tc_arpcache[next-1]) < 0)
            next = i;
    }
    return next;
}

/*------------------------------------------------------------------------
 * atcmp - compare two ARP table entries in SNMP lexicographic order
 *------------------------------------------------------------------------
 */
int atcmp(PARPCACHE pae1, PARPCACHE pae2)
{
    /* return 0 if they match; -1 if pae1 < pae2; +1 if pae1 > pae2   */
    return blkcmp(pae1->arpc_ip_addr, pae2->arpc_ip_addr, IP_ALEN);
}
#endif /* INCLUDE_ARP */

/*------------------------------------------------------------------------
 * sat - Address Translation Table
 *------------------------------------------------------------------------
 */
int sat_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
    return(at_get(rqdp, bindl, SAT_TYPE));
}

int sat_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
    return(at_getf(rqdp, bindl, mip, SAT_TYPE));
}

int sat_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
    return(at_getn(rqdp, bindl, mip, SAT_TYPE));
}

int sat_verify(PSNBENTRY bindl, PMIB mip)
{
    return(at_verify(bindl, mip, SAT_TYPE));
}

int sat_set(PSNBENTRY bindl, PMIB mip)
{
    return(at_set(bindl, mip, SAT_TYPE));
}

/*------------------------------------------------------------------------
 * snm - IP Net To Media Table
 *------------------------------------------------------------------------
 */
int snm_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
    return(at_get(rqdp, bindl, SNM_TYPE));
}

int snm_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
    return(at_getf(rqdp, bindl, mip, SNM_TYPE));
}

int snm_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
    return(at_getn(rqdp, bindl, mip, SNM_TYPE));
}

int snm_verify(PSNBENTRY bindl, PMIB mip)
{
    return(at_verify(bindl, mip, SNM_TYPE));
}

int snm_set(PSNBENTRY bindl, PMIB mip)
{
    return(at_set(bindl, mip, SNM_TYPE));
}


/* ********************************************************************   */
/* if - Interface Table - Device Table and Interface Table                */
/*      accesses the RTIP device table starting at offset 0; gets         */
/*      some information from the interface table                         */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * sif_get - perform a get on a variable in the Interfaces Table
 *------------------------------------------------------------------------
 */
int sif_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
int device_no;
dword sl;
word field;
int device_id;    
int iface_type;    
PIFACE pi;
PFCHAR dn;
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
PRS232_IF_INFO pinfo;
#endif
    
    if (sif_match(bindl, &device_no, &field, FALSE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("sif_get - match failed = ", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    DEBUG_LOG("sif_get - after match: device_no, field = ", LEVEL_2, EBS_INT2, device_no, field);

    pi = tc_ino2_device(device_no-1);

    /* update the statistics in the interface structure   */
    if (pi && !(*(pi->pdev->statistics))(pi))
    {
        DEBUG_ERROR("sif_get - statistics routine failed: device_no = ",
            EBS_INT1, (dword)device_no - 1, 0);
    }

    switch (field) 
    {
    case 1:     /* ifIndex */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = device_no;
        return SNMP_OK;
    case 2:     /* ifDescr */
        SVTYPE(bindl) = ASN1_OCTSTR;
        dn = devices_ptr[device_no-1].device_name;
        SVSTRLEN(bindl) = sl = tc_strlen(dn);
        SVSTR(bindl) = (PFCHAR)os_snmp_mem_alloc((int)sl, rqdp);
        if (!SVSTR(bindl))
        {
            DEBUG_ERROR("sif_get - os_snmp_mem_alloc failed", NOVAR, 0, 0);
            return SERR_ALLOC_FAIL;
        }
        tc_movebytes((PFBYTE)SVSTR(bindl), dn, sl);
        return SNMP_OK;
    case 3:     /* ifType */
        SVTYPE(bindl) = ASN1_INT;
        iface_type = devices_ptr[device_no-1].iface_type;
        if (iface_type == ETHER_IFACE)
            SVINT(bindl) = SNMP_ETHERNET;
        else if (iface_type == RS232_IFACE)
        {
            device_id = devices_ptr[device_no-1].device_id;
            if ( (device_id == SLIP_DEVICE) || (device_id == CSLIP_DEVICE) )
                SVINT(bindl) = SNMP_SLIP;
            else if (device_id == PPP_DEVICE)
                SVINT(bindl) = SNMP_PPP;
            else
                SVINT(bindl) = SNMP_OTHER;      /* should never happen */
        }
        else if (iface_type == CABLE_IFACE)
        {
            switch ((CABLE_STANDARD)(devices_ptr[device_no-1].default2.cable_type))
            {
            case CS_DVBRC:
                SVINT(bindl) = SNMP_DVBRC;
                break;
            case CS_DOCSIS:
                SVINT(bindl) = SNMP_DOCSIS;
                break;
            default:
                SVINT(bindl) = SNMP_OTHER;      /* should never happen */
                break;
            }
        }
        else if (iface_type == LOOP_IFACE)
            SVINT(bindl) = SNMP_LOOPBACK;
        else 
            SVINT(bindl) = SNMP_OTHER;          /* should never happen */
        return SNMP_OK;
    case 4:     /* ifMtu */
        SVTYPE(bindl) = ASN1_INT;
        /* it is illegal to return 0 for int but it is the only thing   */
        /* that makes sense if the device is closed                     */
        if (pi)
            SVINT(bindl) = pi->addr.mtu;    /* if not set up will return 0 */
        else
            SVINT(bindl) = 0;               /* not open;  */
        return SNMP_OK;
    case 5:     /* ifSpeed */
        SVTYPE(bindl) = ASN1_GAUGE;
        iface_type = devices_ptr[device_no-1].iface_type;
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
        if (iface_type == RS232_IFACE)
        {
            if (pi)
            {
                pinfo = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];
                SVGAUGE(bindl) = (dword)(pinfo->baud_rate) * 100;       
            }
            else        /* not open so return default */
                SVGAUGE(bindl) = (dword)(devices_ptr[device_no-1].default2.baud_rate) * 100;
        }
        else
#endif
            SVGAUGE(bindl) = devices_ptr[device_no-1].speed;
        return SNMP_OK;
    case 6:     /* ifPhysAddress */
        SVTYPE(bindl) = ASN1_OCTSTR;
        iface_type = devices_ptr[device_no-1].iface_type;
        if ( (iface_type == RS232_IFACE) || (iface_type == LOOP_IFACE) )
            SVSTRLEN(bindl) = 0;
        else
        {
            SVSTR(bindl) = (PFCHAR)os_snmp_mem_alloc(ETHER_ADDR_LEN, rqdp);
            if (!SVSTR(bindl))
                return SERR_ALLOC_FAIL;
            SVSTRLEN(bindl) = ETHER_ADDR_LEN;
            if (pi)
                tc_movebytes((PFBYTE)SVSTR(bindl), pi->addr.my_hw_addr, ETHER_ADDR_LEN);
            else
                tc_movebytes((PFBYTE)SVSTR(bindl), nulladdr, ETHER_ADDR_LEN);
                        /* not open so don't know ether so return 0   */
        }
        return SNMP_OK;
    case 7:     /* ifAdminStatus */
    case 8:     /* ifOperStatus */
        SVTYPE(bindl) = ASN1_INT;
        if (pi && pi->open_count)
            SVINT(bindl) = NIS_UP;
        else
            SVINT(bindl) = NIS_DOWN;
        return SNMP_OK;
    case 9:     /* ifLastChange */
        SVTYPE(bindl) = ASN1_TIMETICKS;
        if (pi)
            SVTIMETICKS(bindl) = pi->lastchange;
        else
            SVTIMETICKS(bindl) = 0;       /* tbd - either don't free */
                                    /* interface when close or track   */
                                    /* this in device table            */
        return SNMP_OK;
    case 10:    /* ifInOctets */
#if (INCLUDE_KEEP_STATS)
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) = pi->stats.rcv_bytes;
            else
                SVCOUNTER(bindl) = 0;       /* close */

            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 11:    /* ifInUcastPkts */
#if (INCLUDE_KEEP_STATS)
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) =  pi->stats.rcv_ucast;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 12:    /* ifInNUcastPkts */
#if (INCLUDE_KEEP_STATS)
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) =  pi->stats.rcv_nucast;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 13:    /* ifInDiscards */
#if (INCLUDE_KEEP_STATS)
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) = pi->stats.interface_packets_lost;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 14:    /* ifInErrors */
#if (INCLUDE_KEEP_STATS)
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) = pi->stats.interface_errors_in + 
                                   pi->stats.ip_cksum +
#if (!INCLUDE_FRAG)
                                   pi->stats.ip_fragments +
#endif
                                   pi->stats.ip_options;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 15:    /* ifInUnknownProtos */
#if (INCLUDE_KEEP_STATS)
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) = pi->stats.ip_unknown + 
                                   pi->stats.unk_packets;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 16:    /* ifOutOctets */
#if (INCLUDE_KEEP_STATS)
            DEBUG_LOG("sif_get - start 16 - device_no, field = ", LEVEL_2, EBS_INT2, device_no, field);
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) = pi->stats.xmit_bytes;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            DEBUG_LOG("sif_get - end 16 - device_no, field = ", LEVEL_2, EBS_INT2, device_no, field);
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 17:    /* ifOutUcastPkts */
#if (INCLUDE_KEEP_STATS)
            DEBUG_LOG("sif_get - start 17 - device_no, field = ", LEVEL_2, EBS_INT2, device_no, field);
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) =  pi->stats.xmit_ucast;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            DEBUG_LOG("sif_get - 17 - device_no, field = ", LEVEL_2, EBS_INT2, device_no, field);
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 18:    /* ifOutNUcastPkts */
#if (INCLUDE_KEEP_STATS)
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) =  pi->stats.xmit_nucast;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 19:    /* ifOutDiscards */
        SVTYPE(bindl) = ASN1_COUNTER;
        SVCOUNTER(bindl) = 0;
        return SNMP_OK;
    case 20:    /* ifOutErrors */
#if (INCLUDE_KEEP_STATS)
            SVTYPE(bindl) = ASN1_COUNTER;
            if (pi)
                SVCOUNTER(bindl) = pi->stats.interface_errors_out;
            else
                SVCOUNTER(bindl) = 0;       /* close */
            return SNMP_OK;
#else
            return SERR_NO_SUCH;
#endif
    case 21:    /* ifOutQLen */
        SVTYPE(bindl) = ASN1_GAUGE;
        SVGAUGE(bindl) = 0;
        return SNMP_OK;
    case 22:    /* ifSpecific */
        DEBUG_LOG("sif_get - start 22 - device_no, field = ", LEVEL_2, EBS_INT2, device_no, field);
        SVTYPE(bindl) = ASN1_OBJID;
        SVOIDLEN(bindl) = devices_ptr[device_no-1].media_mib.len;
        tc_movebytes((PFBYTE)SVOID_ID(bindl), 
                     (PFBYTE)devices_ptr[device_no-1].media_mib.id, 
                     devices_ptr[device_no-1].media_mib.len * 2);
        DEBUG_LOG("sif_get - end 22 - media_mib.len = ", LEVEL_2, EBS_INT1, 
            devices_ptr[device_no-1].media_mib.len, 0);
        return SNMP_OK;
    default:
        DEBUG_LOG("sif_get - default", LEVEL_3, NOVAR, 0, 0);
        break;
    }
    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * sif_getf - perform a getfirst on a variable in the Interfaces Table
 *------------------------------------------------------------------------
 */
int sif_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
word oidi;
int ret_val;

    DEBUG_LOG("sif_getf called", LEVEL_2, NOVAR, 0, 0); 

    ARGSUSED_PVOID(rqdp);

    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);
    oidi = mip->mi_objid.len;

    bindl->sb_oid.id[oidi++] = 1;       /* field    */
    bindl->sb_oid.id[oidi++] = 1;       /* interface - type INTEGER so start
                                           with 1 which correlates to offset
                                           0 */
    bindl->sb_oid.len = oidi;
    
    ret_val = sif_get(rqdp, bindl);
    DEBUG_LOG("getf - sif_get returned = ", LEVEL_3, EBS_INT1, ret_val, 0);
    return(ret_val);
}

/*------------------------------------------------------------------------
 * sif_getn - perform a getnext on a variable in the Interfaces Table.
 *------------------------------------------------------------------------
 */
int sif_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
word oidi;
int device_no;
word field;
int ret_val;

    DEBUG_LOG("sif_getn called - CFG_NIFACES", LEVEL_2, EBS_INT1, 0, 0);  

    if (sif_match(bindl, &device_no, &field, TRUE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("sif_getn - no match", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }

    DEBUG_LOG("sif_getn - match - before device incr, device_no, field = ", LEVEL_2, 
        EBS_INT2, device_no, field);

    /* get next device entry (based on device table);                  */
    /* NOTES: we have a loop here checking the open field in case an   */
    /*        application is dyamically changing the device table;     */
    /*        when the total devices is counted initially, it keys off */
    /*        the device_id field but while running we key off of the  */
    /*        open field                                               */
    do 
    {
        device_no++;
    } while ( (devices_ptr[device_no-1].open == NULLP_FUNC) && 
              (device_no <= total_devices) );

    /* if processed all the entries move on to the next field starting   */
    /* at the first entry                                                */
    if (device_no > total_devices) 
    {
        device_no = 1;
        DEBUG_LOG("sif_getn - set device_no to 1", LEVEL_2, NOVAR, 0, 0);

        /* if all the fields have been processed, get the next entry in   */
        /* the mib table                                                  */
        if (++field > SNUMF_IFTAB)
        {
            DEBUG_LOG("sif_getn - field to large - call do_snfunc", LEVEL_2, NOVAR, 0, 0);
            return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
        }
    }

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    /* ORDER IN MSG IS FIELD, IFACE   */
    oidi = SIF_OIDLEN;  /* skip the 2.2.1 */
    bindl->sb_oid.id[oidi++] = field;
    bindl->sb_oid.id[oidi++] = (word)device_no;
    bindl->sb_oid.len = oidi;

    ret_val = sif_get(rqdp, bindl);
    DEBUG_LOG("getn - sif_get returned = ", LEVEL_3, EBS_INT1, ret_val, 0);
    return(ret_val);
}

/*------------------------------------------------------------------------
 * sif_verify - perform a verify on a variable in the Interfaces Table
 *------------------------------------------------------------------------
 */
int sif_verify(PSNBENTRY bindl, PMIB mip)
{
int device_no;
word field;

    ARGSUSED_PVOID(mip);

    if (sif_match(bindl, &device_no, &field, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;

    /* the only settable object here is ifAdminStatus (ifEntry 7)   */
    if (field != 7)
        return SERR_NO_SUCH;
    if (SVTYPE(bindl) != ASN1_INT)
        return SERR_BAD_VALUE;
    if (SVINT(bindl) < 1 || SVINT(bindl) > 3)
        return SERR_BAD_VALUE;

    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * sif_set - perform a set on a variable in the Interfaces Table
 *------------------------------------------------------------------------
 */
int sif_set(PSNBENTRY bindl, PMIB mip)
{
int device_no;
int iface;
word field;
PIFACE pi;
int i;
int iface_type;
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
PRS232_IF_INFO pinfo;
#endif

    ARGSUSED_PVOID(mip);

    if (sif_match(bindl, &device_no, &field, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;

    /* NOTE: already verified   */

    /* value is OK, so install it; first get interface   */
    /* NOTE: if pi is returned, device is opened         */
    pi = tc_ino2_device(device_no);

    /* NOTE: a set_ip must have previously been done on this interface       */
    /*       so that interface info is known; in other words the application */
    /*       needs to do the first xn_interface_open or xn_attach and do     */
    /*       a set_ip before SNMP can reopen the interface                   */
    if (SVINT(bindl) == NIS_UP)
    {
        if (!pi || !pi->open_count)
        {
            iface_type = devices_ptr[device_no-1].iface_type;
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
            if (iface_type == RS232_IFACE)
            {
                pinfo = (PRS232_IF_INFO)&rs232_if_info_arry[devices_ptr[device_no].minor_number];
                xn_attach(device_no-1, 
                          devices_ptr[device_no].minor_number, 
                          pi->addr.his_ip_addr, pinfo->comm_port, 
                          pinfo->baud_rate, pinfo->handshake_type,
                          (PFBYTE)0, 0,    /* tbd */
                          (PFBYTE)0, 0);    /* tbd */
            }
            else
#endif
                xn_interface_open(device_no-1, 
                                  devices_ptr[device_no].minor_number);
        }
    }
    else if ( (SVINT(bindl) == NIS_DOWN) || (SVINT(bindl) == NIS_TESTING) )
    {
        if (pi)  /* if !pi then already down */
        {
            iface = pi->ctrl.index;
            for (i=0; i<pi->open_count; i++)
                xn_interface_close(iface-1);
        }
    }
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * sif_match - check if a variable exists in the Interfaces Table.
 *------------------------------------------------------------------------
 */
int sif_match(PSNBENTRY bindl, int *device_no, word *field, BOOLEAN getn)
{
int     oidi;

    oidi = SIF_OIDLEN;

    /* extract field from object id   */
    if ((*field = bindl->sb_oid.id[oidi++]) > SNUMF_IFTAB)
        return SERR_GEN_ERR;

    /* extract device_no from object id if included in it or get first     */
    /* one if it is not                                                    */
    /* if doing a GetNext request and have processed all of the object id, */
    /* the manager passed only the field and not the interface in the      */
    /* object id, therefore, start with the first interface                */
    /* NOTE: getn will increment the device_no to 1 since it is a GetNext  */
    /*       which correlates to first device (offset 0)                   */
    if (getn && (oidi == bindl->sb_oid.len))
        *device_no = 0;
    else if ((*device_no = bindl->sb_oid.id[oidi++]) > total_devices)
        return SERR_GEN_ERR;
    if (oidi != bindl->sb_oid.len) 
        return SERR_GEN_ERR;    /* oidi is not at end of objid */

    DEBUG_LOG("sif_match - match - return device_no, field = ", LEVEL_2, 
        EBS_INT2, *device_no, *field);

    return SNMP_OK;
}

/* ********************************************************************    */
/* rt - ipRouteTable - routing table                                       */
/*      accesses the RTIP routing table in lex order of network IP address */
/*      (i.e. rt_dest)                                                     */
/* ********************************************************************    */

/*------------------------------------------------------------------------
 * srt_get - perform a get on a variable in the Routing Table
 *------------------------------------------------------------------------
 */
int srt_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
PROUTE rtp;
int rtl;
word field;

    ARGSUSED_PVOID(rqdp);

    if (srt_match(bindl, &rtp, &rtl, &field, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;

    switch (field) 
    {
    case 1:     /* ipRouteDest */
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_movebytes(SVIPADDR(bindl), rtp->rt_dest, IP_ALEN);
        return SNMP_OK;
    case 2:     /* ipRouteIfIndex */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = (long)rtp->rt_iface + 1;
        return SNMP_OK;
    case 3:     /* ipRouteMetric1 */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = (long)rtp->rt_metric;
        return SNMP_OK;
    case 4:     /* ipRouteMetric2 */
    case 5:     /* ipRouteMetric3 */
    case 6:     /* ipRouteMetric4 */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = -1;
        return SNMP_OK;
    case 7:     /* ipRouteNextHop */
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_movebytes(SVIPADDR(bindl), rtp->rt_gw, IP_ALEN);
        return SNMP_OK;
    case 8:     /* ipRouteType */
        SVTYPE(bindl) = ASN1_INT;
        if (rtp->rt_metric)
            SVINT(bindl) = 4;   /* remote */
        else
            SVINT(bindl) = 3;   /* direct */
        return SNMP_OK;
    case 9:     /* ipRouteProto */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = rtp->snmp_proto;
        return SNMP_OK;
    case 10:        /* ipRouteAge */
        {
            dword ageInSeconds;

            /* WHF 20Jun2000: The saved route_age is SysUpTime when route 
               was last updated (or otherwise determined to be correct [not
               currently implemented]); we need to return the AGE of the 
               entry in seconds */
            calc_sys_up_time();
            ageInSeconds = (MIB_VAR(SysUpTime) - rtp->route_age) / 100; /* (SysUpTime unit is 0.01 secs) */
            SVTYPE(bindl) = ASN1_INT;
            SVINT(bindl) = (long)ageInSeconds;
        }
        return SNMP_OK;
    case 11:        /* ipRouteMask */
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_movebytes(SVIPADDR(bindl), rtp->rt_mask, IP_ALEN);
        return SNMP_OK;
    case 12:        /* ipRouteMetric5 */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = -1;
        return SNMP_OK;
    case 13:    /* ipRouteInfo */
        SVTYPE(bindl) = ASN1_OBJID;
        SVOIDLEN(bindl) = mib_not_avail.len;
        tc_movebytes((PFBYTE)SVOID_ID(bindl), (PFBYTE)mib_not_avail.id, 
                     mib_not_avail.len * 2);
        return SNMP_OK;
    default:
        break;
    }
    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * srt_getf - perform a getfirst on a variable in the Routing Table
 *------------------------------------------------------------------------
*/
int srt_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
int    rtl;
word   oidi;
PROUTE rtp;

    rtl = -1;   /* use first field, first route */
    rtp = (PROUTE)0;    /* keep compiler happy; rtp is not used by srt_findnext */
                        /* if rtl is -1   */
    if ((rtp = srt_findnext(rtp, &rtl)) == 0) 
    {
        if (mip->mi_next)
            return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
        return SERR_NO_SUCH;    /* no next node */
    }
    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);
    oidi = mip->mi_objid.len;
    
    bindl->sb_oid.id[oidi++] = 1;       /* field */
    sip2ocpy(&bindl->sb_oid.id[oidi], rtp->rt_dest);
    bindl->sb_oid.len = oidi + IP_ALEN;
    
    return srt_get(rqdp, bindl);
}

/*------------------------------------------------------------------------
 * srt_getn - perform a getnext on a variable in the Routing Table
 *------------------------------------------------------------------------
 */
int srt_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
PROUTE rtp;
int    rtl;
word   oidi;
word   field;

    /* find routing table entry which matches bindl->sb_oid.id[oidi]   */
    if (srt_match(bindl, &rtp, &rtl, &field, TRUE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;

    /* then get the one which is lexically next   */
    if ((rtp = srt_findnext(rtp, &rtl)) == 0) 
    {
        rtp = (PROUTE) 0;
        rtl = -1;   /* start over with next field */
        rtp = srt_findnext(rtp, &rtl);
        if ( (++field > SNUMF_RTTAB) || (rtp == (PROUTE)0) )
            return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
    }

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    oidi = SRT_OIDLEN;  /* skip the 4.21.1 */
    bindl->sb_oid.id[oidi++] = field;
    sip2ocpy(&bindl->sb_oid.id[oidi], rtp->rt_dest);
    bindl->sb_oid.len = oidi + IP_ALEN;

    return srt_get(rqdp, bindl);
}

/*------------------------------------------------------------------------
 * srt_verify - perform a verify operation on a variable in the Routing Table
 *------------------------------------------------------------------------
 */
int srt_verify(PSNBENTRY bindl, PMIB mip)
{
PROUTE rtp;
int    rtl;
word   field;

    ARGSUSED_PVOID(mip);

    if (srt_match(bindl, &rtp, &rtl, &field, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;
    switch (field) 
    {
    case 1:     /* ipRouteDest */
        if (SVTYPE(bindl) != ASN1_IPADDR)
            return SERR_BAD_VALUE;
        break;
    case 2:     /* ipRouteIfIndex */
        if (SVTYPE(bindl) != ASN1_INT ||
            SVINT(bindl) <= 0 || 
            (long)SVINT(bindl) > (long)CFG_NIFACES)
            return SERR_BAD_VALUE;
        break;
    case 3:     /* ipRouteMetric1 */
        if ( (SVTYPE(bindl) != ASN1_INT) || (SVINT(bindl) < 0) )
            return SERR_BAD_VALUE;
        break;
    case 4:     /* ipRouteMetric2 */
    case 5:     /* ipRouteMetric3 */
    case 6:     /* ipRouteMetric4 */
    case 12:    /* ipRouteMetric5 */
        break;
    case 7:     /* ipRouteNextHop */
        if (SVTYPE(bindl) != ASN1_IPADDR)
            return SERR_BAD_VALUE;
        break;
    case 8:     /* ipRouteType */
        /* route type is invalid (2) ==> should remove route
           from routing table  - NOTE: 3 and 4 are ignored - tbd */
        if (SVTYPE(bindl) != ASN1_INT || SVINT(bindl) < 1 || SVINT(bindl) > 4)
            return SERR_BAD_VALUE;
        break;
    case 10:        /* ipRouteAge */
        if (SVTYPE(bindl) != ASN1_INT || SVINT(bindl) < 0)
            return SERR_BAD_VALUE;
        break;
    case 11:        /* ipRouteMask */
        if (SVTYPE(bindl) != ASN1_IPADDR)
            return SERR_BAD_VALUE;
        break;
    case 9:     /* ipRouteProto */
    case 13:    /* ipRouteInfo */
    default:
        return SERR_NO_SUCH;
    }
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * srt_set - perform a set operation on a variable in the Routing Table
 *------------------------------------------------------------------------
 */
int srt_set(PSNBENTRY bindl, PMIB mip)
{
PROUTE rtp;
int    rtl;
word   field;

    ARGSUSED_PVOID(mip);

    if (srt_match(bindl, &rtp, &rtl, &field, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;
    switch (field) 
    {
    case 1:     /* ipRouteDest */
        /* NOTE: already verified   */
        tc_movebytes(rtp->rt_dest, SVIPADDR(bindl), IP_ALEN);
        break;
    case 2:     /* ipRouteIfIndex */
        /* NOTE: already verified   */
        rtp->rt_iface = (word)(SVINT(bindl) - 1); 
        break;
    case 3:     /* ipRouteMetric1 */
        /* NOTE: already verified   */
        if (SVINT(bindl) > RTM_INF)
            rtp->rt_metric = RTM_INF;
        else
            rtp->rt_metric = (word)SVINT(bindl);   
        break;
    case 4:     /* ipRouteMetric2 */
    case 5:     /* ipRouteMetric3 */
    case 6:     /* ipRouteMetric4 */
    case 12:    /* ipRouteMetric5 */
        break;
    case 7:     /* ipRouteNextHop */
        /* NOTE: already verified   */
        tc_movebytes(rtp->rt_gw, SVIPADDR(bindl), IP_ALEN);
        break;
    case 8:     /* ipRouteType */
        /* route type is invalid (2) ==> should remove route
           from routing table  - NOTE: 3 and 4 are ignored - tbd */
        /* NOTE: already verified   */
        if (SVINT(bindl) == 2)
            (void) rt_del(rtp->rt_dest, rtp->rt_mask);
        break;
    case 10:        /* ipRouteAge */
        /* NOTE: already verified   */
        rtp->route_age = (word)SVINT(bindl);    /* this will be calc below */
                                                /* but it is read-write   */
                                                /* so we will set it      */
        break;
    case 11:        /* ipRouteMask */
        /* NOTE: already verified   */
        tc_movebytes(rtp->rt_mask, SVIPADDR(bindl), IP_ALEN);
        break;
    case 9:     /* ipRouteProto */
    case 13:    /* ipRouteInfo */
    default:
        return SERR_NO_SUCH;
    }
    calc_sys_up_time();
    rtp->route_age = MIB_VAR(SysUpTime);

#if (INCLUDE_UDP_IFACE_CACHE && CFG_SYNCHRONIZE_UDP_IFACE_CACHE)
    /* Since rotues may have changed clear all sockets that may be
       caching a route */
    clear_udp_iface_cache();
#endif

    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * srt_match - check if a variable exists in the current Routing Table
 *------------------------------------------------------------------------
 */
int srt_match(PSNBENTRY bindl, PROUTE *rtp, int *rtl, 
              word *field, BOOLEAN getn)
{
int     oidi;
BOOLEAN found;

    oidi = SRT_OIDLEN;
    if ((*field = bindl->sb_oid.id[oidi++]) > SNUMF_RTTAB)
        return SERR_GEN_ERR;

    /* extract IP address from object id if included in it or get first    */
    /* one if it is not                                                    */
    /* if not included in obj id; i.e doing a GetNext request and have     */
    /* processed all of the object id, then the manager                    */
    /* passed only the field and not the IP address in the                 */
    /* object id, therefore, start with the first route                    */
    if (getn && (oidi == bindl->sb_oid.len))
    {
        found = TRUE;
        *rtl = -1;  /* force getn to find first, i.e. call srt_findnext(rtp, -1) */
    }
    else
    {
        /* oidi points to IP address to match in the routing table.   */
        for (found = FALSE, *rtl = 0; !found && *rtl < CFG_RTSIZE; (*rtl)++)  
        {
            *rtp = (PROUTE)&rt_table[*rtl];
            found = soipequ((PFWORD)&bindl->sb_oid.id[oidi],
                            (*rtp)->rt_dest, IP_ALEN);
            if (found)
                break;
        }
        oidi += IP_ALEN;
    }

    /* if not there or not at end of object id, error   */
    if (!found || oidi != bindl->sb_oid.len) 
        return SERR_GEN_ERR;
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * srt_findnext - find next route in the lexicographic ordering
 *------------------------------------------------------------------------
 */
PROUTE srt_findnext(PROUTE rtp, int *rtl)
{
PROUTE nextrtp, trtp;
int         i, nextrtl;

    nextrtp = (PROUTE)0;        /* keep compiler happy */
    
    /* loop thru table and for                                           */
    /*   get_first - find entry with the smallest dest address           */
    /*   get_next  - find entry with the smallest dest address but it    */
    /*               must be greater than the one returned the last time */
    for (i = 0, nextrtl = -1; i < CFG_RTSIZE; i++)
    {
        trtp = (PROUTE)&rt_table[i];
        if (RT_FREE(trtp))
            continue;

        /* if get_next (i.e. not get_first) and current entry is less or equal   */
        /* to prev one, than one looking for next one of, then skip it           */
        if (*rtl >= 0 &&        
            blkcmp(trtp->rt_dest, rtp->rt_dest, IP_ALEN) <= 0)
            continue;

        /* if have not found one or current entry is less than one already   */
        /* found                                                             */
        if (nextrtl < 0 || 
            blkcmp(trtp->rt_dest, nextrtp->rt_dest, IP_ALEN) < 0) 
        {
            nextrtp = trtp;
            nextrtl = i;
        }
    }
    if (nextrtl == -1)  /* no next route found */
        return 0;
    *rtl = nextrtl;
    return nextrtp;
}

/* ********************************************************************   */
/* tc - TCP table                                                         */
/*      accesses TCP connections in lex order of IP source address,       */
/*      source port, IP dest address, dest port                           */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * stc_get - perform a get on a variable in the TCP connections table
 *------------------------------------------------------------------------
 */
int stc_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
#if (INCLUDE_TCP)
word     field;
int      tcbn;
PTCPPORT pport;
int      match_res;

    ARGSUSED_PVOID(rqdp);

    match_res = stc_match(bindl, &field, &tcbn, FALSE);
    if ( match_res == SERR_GEN_ERR ||
         ((pport = (PTCPPORT)sock_to_port(tcbn+CFG_NUDPPORTS)) == 0) )
    {
        DEBUG_LOG("stc_get - match not found - ERROR!!!", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    DEBUG_LOG("stc_get - match found - tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);
    switch (field) 
    {
    case 1:     /* tcpConnState */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = tcp_state_to_snmp[pport->state]; 
        break;
    case 2:     /* tcpConnLocalAddress */
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_mv4(SVIPADDR(bindl), pport->out_ip_temp.ip_src, IP_ALEN);
        break;
    case 3:     /* tcpConnLocalPort */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = net2hs(pport->out_template.tcp_source); 
        break;
    case 4:     /* tcpConnRemAddress */
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_mv4(SVIPADDR(bindl), pport->out_ip_temp.ip_dest, IP_ALEN);
        break;
    case 5:     /* tcpConnRemPort */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = net2hs(pport->out_template.tcp_dest);
        break;
    default:
        return SERR_NO_SUCH;
    }
    return SNMP_OK;
#else
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * stc_getf - do a getfirst on a variable in the TCP connection table
 *------------------------------------------------------------------------
 */

int stc_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_TCP)
word oidi;
int  tcbn;
PTCPPORT pport;

    DEBUG_LOG("stc_getf called", LEVEL_2, NOVAR, 0, 0);

    /* find first connection, if any   */
    tcbn = stc_findnext(-1);
    DEBUG_LOG("stc_getf - findnext tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);
    if ( (tcbn < 0) || 
         ((pport = (PTCPPORT)sock_to_port(tcbn+CFG_NUDPPORTS)) == 0) )
    {
        if (mip->mi_next)
            return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
        return SERR_NO_SUCH;
    }
    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);  
    oidi = mip->mi_objid.len;

    bindl->sb_oid.id[oidi++] = 1;   /* field */
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], 
             pport->out_ip_temp.ip_src);
    oidi += IP_ALEN;
    bindl->sb_oid.id[oidi++] = net2hs(pport->out_template.tcp_source);
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], 
             pport->out_ip_temp.ip_dest);
    oidi += IP_ALEN;
    bindl->sb_oid.id[oidi++] = net2hs(pport->out_template.tcp_dest);
    bindl->sb_oid.len = oidi;

    return stc_get(rqdp, bindl);
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * stc_getn - do a getnext on a variable in the TCP connection table
 *------------------------------------------------------------------------
 */
int stc_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_TCP)
word oidi;
int  tcbn, tcbn_sav;
word field;
PTCPPORT pport;

    ARGSUSED_PVOID(rqdp);

    DEBUG_LOG("stc_getn called", LEVEL_2, NOVAR, 0, 0);

    if (stc_match(bindl, &field, &tcbn, TRUE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("stc_getn - could not find a match", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }

    DEBUG_LOG("stc_getn - match tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);

    /* search for next connection   */
    pport = (PTCPPORT)0;
    if (tcbn >= 0)
        pport = (PTCPPORT)sock_to_port(tcbn+CFG_NUDPPORTS);

    tcbn_sav = tcbn;
    if ( ( (tcbn = stc_findnext(tcbn)) < 0) || (tcbn_sav >= 0 && !pport) )
    {
        tcbn = stc_findnext(-1);
        DEBUG_LOG("stc_getn - first findnext tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);
        if (++field > SNUMF_TCTAB)
            return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    }
    DEBUG_LOG("stc_getn - findnext tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);

    pport = (PTCPPORT)0;
    if (tcbn >= 0)
        pport = (PTCPPORT)sock_to_port(tcbn+CFG_NUDPPORTS);
    if (!pport)
        return SERR_NO_SUCH;

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    oidi = STC_OIDLEN;  /* skip the 6.13.1 */

    bindl->sb_oid.id[oidi++] = field;
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], 
             pport->out_ip_temp.ip_src);
    oidi += IP_ALEN;
    bindl->sb_oid.id[oidi++] = net2hs(pport->out_template.tcp_source);
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], 
             pport->out_ip_temp.ip_dest);
    oidi += IP_ALEN;
    bindl->sb_oid.id[oidi++] = net2hs(pport->out_template.tcp_dest);
    bindl->sb_oid.len = oidi;

    return stc_get(rqdp, bindl);
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * stc_verify - do a verify on a variable in the TCP Connection Table
 *------------------------------------------------------------------------
 */
int stc_verify(PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_TCP)
int tcbn;
word field;
PTCPPORT pport;

    ARGSUSED_PVOID(mip);

    if (stc_match(bindl, &field, &tcbn, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;

    /* the only settable object here is tcpConnState (tcEntry 1)   */
    if (field != 1)
        return SERR_NO_SUCH;
    if (SVTYPE(bindl) != ASN1_INT)
        return SERR_BAD_VALUE;

    /* the only valid state to set to is deleteTCP   */
    if (SVINT(bindl) != 12)
        return SERR_BAD_VALUE;

    /* delete the tcb - i.e. close the connection   */
    if ( ((pport = (PTCPPORT)sock_to_port(tcbn+CFG_NUDPPORTS)) != (PTCPPORT)0) &&
         (pport->state != TCP_S_FREE) )
    {
        return SNMP_OK;
    }

    return SERR_NO_SUCH;
#else
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * stc_set - do a set on a variable in the TCP Connection Table
 *------------------------------------------------------------------------
 */
int stc_set(PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_TCP)
int tcbn;
word field;
PTCPPORT pport;

    ARGSUSED_PVOID(mip);

    if (stc_match(bindl, &field, &tcbn, FALSE) == SERR_GEN_ERR)
        return SERR_NO_SUCH;

    /* NOTE: already verified   */

    /* delete the tcb - i.e. close the connection   */
    if ( ((pport = (PTCPPORT) sock_to_port(tcbn+CFG_NUDPPORTS)) != (PTCPPORT)0) &&
         (pport->state != TCP_S_FREE) )
    {
        pport->state = TCP_S_CLOSED;
        /* tbd - should we set flag so will delete?   */
        /* tbd - can send reset                       */
        return SNMP_OK;
    }

    return SERR_NO_SUCH;
#else
    return SERR_NO_SUCH;
#endif
}

#if (INCLUDE_TCP)
/*---------------------------------------------------------------------
 * stc_match - check if a variable exists in the TCP connections table
 *---------------------------------------------------------------------
 */
int stc_match(PSNBENTRY bindl, word *field, int *tcbn, BOOLEAN getn)
{
int      oidi = STC_OIDLEN;
byte     lip[IP_ALEN];
byte     rip[IP_ALEN];
word     lport, rport;
PTCPPORT pport;

    if ((*field = bindl->sb_oid.id[oidi++]) > SNUMF_TCTAB)
        return SERR_GEN_ERR;

    /* extract IP and port addresses from object id if included in it or get first    */
    /* one if it is not                                                               */
    /* if not included in obj id; i.e doing a GetNext request and have                */
    /* processed all of the object id, then the manager                               */
    /* passed only the field and not the IP and port addresses in the                 */
    /* object id, therefore, start with the lexically first connection                */
    if (getn && (oidi == bindl->sb_oid.len))
        *tcbn = -1; /* force getn to find first, i.e. call stc_findnext(-1) */
    else
    {
        so2ipcpy((PFBYTE)lip, (PFWORD)&bindl->sb_oid.id[oidi]);
        oidi += IP_ALEN;
        lport = bindl->sb_oid.id[oidi++];
        so2ipcpy((PFBYTE)rip, (PFWORD)&bindl->sb_oid.id[oidi]);
        oidi += IP_ALEN;
        rport = bindl->sb_oid.id[oidi++];
        DEBUG_LOG("stc_match - try to match ->lport, rport", LEVEL_2, EBS_INT2, lport, rport);
        DEBUG_LOG("lip", LEVEL_2, IPADDR, (PFBYTE)lip, 0);
        DEBUG_LOG("rip", LEVEL_2, IPADDR, (PFBYTE)rip, 0);

        for (*tcbn = 0; *tcbn < CFG_NTCPPORTS; ++(*tcbn)) 
        {
            if ( ((pport = (PTCPPORT)sock_to_port(*tcbn+CFG_NUDPPORTS)) == (PTCPPORT)0) ||
                 (pport->state == TCP_S_FREE)            ||
                 (pport->state == TCP_S_ALLOCED) )
                continue;
            DEBUG_LOG("stc_match - try ", LEVEL_2, EBS_INT1, *tcbn, 0);
            if ( lport == net2hs(pport->out_template.tcp_source) &&
                 rport == net2hs(pport->out_template.tcp_dest) &&
                 tc_cmp4((PFBYTE)rip, pport->out_ip_temp.ip_dest, 4) &&
                 tc_cmp4((PFBYTE)lip, pport->out_ip_temp.ip_src, 4) )
                break;
        }
        DEBUG_LOG("stc_match - tcbn = ", LEVEL_2, EBS_INT1, *tcbn, 0);
        DEBUG_LOG("stc_match - oidi, sb_oid.len = ", LEVEL_2, EBS_INT2, 
            oidi, bindl->sb_oid.len);
    }

    if (*tcbn >= CFG_NTCPPORTS || oidi != bindl->sb_oid.len)
    {
        DEBUG_LOG("stc_match - NO MATCH!!! = ", LEVEL_2, NOVAR, 0, 0);
        return SERR_GEN_ERR;
    }
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * stc_findnext - search the TCP connection table for the next valid entry
 *------------------------------------------------------------------------
 */
int stc_findnext(int tcbn)
{
int i, next;
PTCPPORT pport;

    for (i = 0, next = -1; i < CFG_NTCPPORTS; ++i) 
    {
        if ( ((pport = (PTCPPORT)sock_to_port(i+CFG_NUDPPORTS)) == (PTCPPORT)0) ||
             (pport->state == TCP_S_FREE) ||
             (pport->state == TCP_S_ALLOCED) ||
             (tcbn >= 0 && sntcpcmp(i, tcbn) <= 0) )
            continue;
        if (next < 0 || sntcpcmp(i, next) < 0)
            next = i;
    }
    DEBUG_LOG("stc_findnext = ", LEVEL_2, EBS_INT1, next, 0);
    return next;
}

/*------------------------------------------------------------------------
 * sntcpcmp - compare two TCP connections in SNMP lexical ordering
 *------------------------------------------------------------------------
 */
int sntcpcmp(int tcb1, int tcb2)
{
int rv;
PTCPPORT pport1;
PTCPPORT pport2;

    pport1 = (PTCPPORT) sock_to_port(tcb1+CFG_NUDPPORTS);
    pport2 = (PTCPPORT) sock_to_port(tcb2+CFG_NUDPPORTS);

    if (!pport1 || !pport2)
        return(0);

    rv = blkcmp(pport1->out_ip_temp.ip_src, 
                pport2->out_ip_temp.ip_src, IP_ALEN);
    if (rv)
        return rv;

    rv = net2hs(pport1->out_template.tcp_source) - 
         net2hs(pport2->out_template.tcp_source);
    if (rv)
        return rv;

    rv = blkcmp(pport1->out_ip_temp.ip_dest,
                pport2->out_ip_temp.ip_dest, IP_ALEN);
    if (rv)
        return rv;

    rv = net2hs(pport1->out_template.tcp_dest) - 
         net2hs(pport2->out_template.tcp_dest);
    if (rv)
        return rv;

    return 0;
}
#endif

/* ********************************************************************   */
/* ud - UDP table                                                         */
/*      accesses UDP table in lex order of IP source address, source port */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * sud_get - perform a get on a variable in the UDP Listener table
 *------------------------------------------------------------------------
 */
int sud_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
word    field;
int     tcbn;
PUDPPORT pport;

    ARGSUSED_PVOID(rqdp);

    if ( sud_match(bindl, &field, &tcbn, FALSE) == SERR_GEN_ERR ||
         ((pport = (PUDPPORT)sock_to_port(tcbn)) == 0) )
    {
        DEBUG_LOG("sud_get - match not found - ERROR!!!", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    DEBUG_LOG("sud_get - match found - tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);
    switch (field) 
    {
    case 1:     /* udpLocalAddress */
        SVTYPE(bindl) = ASN1_IPADDR;
        tc_mv4(SVIPADDR(bindl), pport->ip_connection.ip_src, IP_ALEN);
        break;
    case 2:     /* udpLocalPort */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = net2hs(pport->udp_connection.udp_source); 
        break;
    default:
        return SERR_NO_SUCH;
    }
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * sud_getf - do a getfirst on a variable in the UDP Listener table
 *------------------------------------------------------------------------
 */

int sud_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
word     oidi;
int      tcbn;
PUDPPORT pport;

    DEBUG_LOG("sud_getf called", LEVEL_2, NOVAR, 0, 0);

    /* find first listener, if any   */
    tcbn = sud_findnext(-1);
    DEBUG_LOG("sud_getf - findnext tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);
    if ( (tcbn < 0) || ((pport = (PUDPPORT)sock_to_port(tcbn)) == 0) )
    {
        if (mip->mi_next)
            return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
        return SERR_NO_SUCH;
    }
    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);  
    oidi = mip->mi_objid.len;

    bindl->sb_oid.id[oidi++] = 1;   /* field */
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], 
             pport->ip_connection.ip_src);
    oidi += IP_ALEN;
    bindl->sb_oid.id[oidi++] = net2hs(pport->udp_connection.udp_source);
    bindl->sb_oid.len = oidi;

    return sud_get(rqdp, bindl);
}

/*------------------------------------------------------------------------
 * sud_getn - do a getnext on a variable in the UDP listener table
 *------------------------------------------------------------------------
 */
int sud_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
word     oidi;
int      tcbn;
word     field;
PUDPPORT pport;

    ARGSUSED_PVOID(rqdp);

    DEBUG_LOG("sud_getn called", LEVEL_2, NOVAR, 0, 0);

    if (sud_match(bindl, &field, &tcbn, TRUE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("sud_getn - could not find a match", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }

    DEBUG_LOG("sud_getn - match tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);

    /* search for next connection   */
    if ((tcbn = sud_findnext(tcbn)) < 0) 
    {
        tcbn = sud_findnext(-1);
        DEBUG_LOG("sud_getn - first findnext tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);
        if (++field > SNUMF_UDTAB)
        {
            /* process next entry in MIB table; if at end of table         */
            /* return error                                                */
            /* NOTE: this only needs to be done if UDP table is last entry */
            /*       in MIB table                                          */
            if (mip->mi_next)
                return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
            return SERR_NO_SUCH;
        }
    }

    /* Make sure we got a port   */
    if ( (pport = (PUDPPORT) sock_to_port(tcbn)) == 0 )
        return SERR_NO_SUCH;

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    DEBUG_LOG("sud_getn - findnext tcbn = ", LEVEL_2, EBS_INT1, tcbn, 0);
    oidi = SUD_OIDLEN;  /* skip the 7.5.1 */

    bindl->sb_oid.id[oidi++] = field;
    sip2ocpy((PFWORD)&bindl->sb_oid.id[oidi], 
             pport->ip_connection.ip_src);
    oidi += IP_ALEN;
    bindl->sb_oid.id[oidi++] = net2hs(pport->udp_connection.udp_source);
    bindl->sb_oid.len = oidi;

    return sud_get(rqdp, bindl);
}

/*------------------------------------------------------------------------
 * sud_set - return error: the UDP Listener Table is read-only
 *------------------------------------------------------------------------
 */
int sud_set(PSNBENTRY bindl, PMIB mip)
{
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);

    return SERR_NO_SUCH;
}

/*---------------------------------------------------------------------
 * sud_match - check if a variable exists in the UDP connections table
 *---------------------------------------------------------------------
 */
int sud_match(PSNBENTRY bindl, word *field, int *tcbn, BOOLEAN getn)
{
int     oidi = SUD_OIDLEN;
byte    lip[IP_ALEN];
word    lport;
PUDPPORT pport;

    if ((*field = bindl->sb_oid.id[oidi++]) > SNUMF_UDTAB)
        return SERR_GEN_ERR;

    /* extract IP and port addresses from object id if included in it or get first    */
    /* one if it is not                                                               */
    /* if not included in obj id; i.e doing a GetNext request and have                */
    /* processed all of the object id, then the manager                               */
    /* passed only the field and not the IP and port addresses in the                 */
    /* object id, therefore, start with the lexically first connection                */
    if (getn && (oidi == bindl->sb_oid.len))
        *tcbn = -1; /* force getn to find first, i.e. call stc_findnext(-1) */
    else
    {
        so2ipcpy((PFBYTE)lip, (PFWORD)&bindl->sb_oid.id[oidi]);
        oidi += IP_ALEN;
        lport = bindl->sb_oid.id[oidi++];
        DEBUG_LOG("sud_match - try to match ->lport", LEVEL_2, EBS_INT1, lport, 0);
        DEBUG_LOG("lip", LEVEL_2, IPADDR, (PFBYTE)lip, 0);

        for (*tcbn = 0; *tcbn < CFG_NUDPPORTS; ++(*tcbn)) 
        {
            pport = (PUDPPORT) sock_to_port(*tcbn);
            if (pport == (PUDPPORT)0) 
                continue;

            DEBUG_LOG("sud_match - try ", LEVEL_2, EBS_INT1, *tcbn, 0);
            if ( lport == net2hs(pport->udp_connection.udp_source) &&
                tc_cmp4((PFBYTE)lip, pport->ip_connection.ip_src, 4) )
                break;
        }
        DEBUG_LOG("sud_match - tcbn = ", LEVEL_2, EBS_INT1, *tcbn, 0);
        DEBUG_LOG("sud_match - oidi, sb_oid.len = ", LEVEL_2, EBS_INT2, 
            oidi, bindl->sb_oid.len);
    }

    if (*tcbn >= CFG_NUDPPORTS || oidi != bindl->sb_oid.len)
    {
        DEBUG_LOG("sud_match - NO MATCH!!! = ", LEVEL_2, NOVAR, 0, 0);
        return SERR_GEN_ERR;
    }
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * sud_findnext - search the UDP listener table for the next valid entry
 *------------------------------------------------------------------------
 */
int sud_findnext(int tcbn)
{
int i, next;

    for (i = 0, next = -1; i < CFG_NUDPPORTS; ++i) 
    {
        if (sock_to_port(i) == (PANYPORT)0) 
            continue;

        if (tcbn >= 0 && snudpcmp(i, tcbn) <= 0) 
            continue;
        if (next < 0 || snudpcmp(i, next) < 0)
            next = i;
    }
    DEBUG_LOG("sud_findnext = ", LEVEL_2, EBS_INT1, next, 0);
    return next;
}

/*------------------------------------------------------------------------
 * snudpcmp - compare two UDP connections in SNMP lexical ordering
 *------------------------------------------------------------------------
 */
int snudpcmp(int tcb1, int tcb2)
{
int rv;
PUDPPORT pport1;
PUDPPORT pport2;

    pport1 = (PUDPPORT) sock_to_port(tcb1);
    pport2 = (PUDPPORT) sock_to_port(tcb2);
    if (!pport1 || !pport2)
        return(0);

    rv = blkcmp(pport1->ip_connection.ip_src, 
                pport2->ip_connection.ip_src, IP_ALEN);
    if (rv)
        return rv;

    rv = net2hs(pport1->udp_connection.udp_source) - 
         net2hs(pport2->udp_connection.udp_source);
    if (rv)
        return rv;

    return 0;
}

/* ********************************************************************   */
/* rs - RS232 Port table                                                  */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * srs_get - perform a get on a variable in the RS232 Port table
 *------------------------------------------------------------------------
 */
int srs_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
word    field;
int     minor_no;
PIFACE  pi;
PRS232_IF_INFO pinfo;
int device_off;

    ARGSUSED_PVOID(rqdp);

    /* get next rs232 device    */
    if (srs_match(bindl, &field, &minor_no, FALSE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("srs_get - match not found - ERROR!!!", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    DEBUG_LOG("srs_get - match found - minor_no, field = ", LEVEL_2, EBS_INT2, minor_no, field);

    pi = rs232_if_info_arry[minor_no-1].rs232_pi;       /* 0 if closed */
    pinfo = (PRS232_IF_INFO)&rs232_if_info_arry[minor_no-1];

    /* find device table entry   */
    device_off = tc_find_iface_minor(RS232_IFACE, minor_no-1);
    if (device_off < 0)         /* should never happen */
        return SERR_NO_SUCH;

#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("srs_get: field, minor_number = ", EBS_INT2, field, minor_no);
#endif
    switch (field) 
    {
    case 1:     /* rs232PortIndex */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = minor_no;
        break;
    case 2:     /* rs232PortType */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = RS_RS232_TYPE;
        break;
    case 3:     /* rs232PortInSigNumber */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = 0;       /* tbdtbd */
        break;
    case 4:     /* rs232PortOutSigNumber */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = 0;       /* tbdtbd */
        break;
    case 5:     /* rs232PortInSpeed */
    case 6:     /* rs232PortOutSpeed */
        /* if interface has never been opened, pi will be 0, then do not   */
        /* fill in the value                                               */
        SVTYPE(bindl) = ASN1_INT;
        if (pi)
            SVINT(bindl) = (long)pinfo->baud_rate * 100L;       
        else        /* not open so return default from device table */
            SVINT(bindl) = (long)devices_ptr[device_off].default2.baud_rate * 100L;     
        break;
    case 7:     /* rs232PortInFlowType */
    case 8:     /* rs232PortOutFlowType */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = RS_FLOW_NONE;        /* default */
        if (pi)
        {
            if (pinfo->handshake_type == 'R')
                SVINT(bindl) = RS_FLOW_CTSTRS;      
            else if (pinfo->handshake_type == 'D')
                SVINT(bindl) = RS_FLOW_DSRDTR;      
        }
        break;
    default:
#if (DEBUG_SNMP_RTIP)
        DEBUG_ERROR("srs_get: NO SUCH", NOVAR, 0, 0);
#endif
        return SERR_NO_SUCH;
    }
    return SNMP_OK;
#else
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * srs_getf - do a getfirst on a variable in the RS232 Port table
 *------------------------------------------------------------------------
 */

int srs_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
word   oidi;
int    minor_no;

    DEBUG_LOG("srs_getf called", LEVEL_2, NOVAR, 0, 0);

    /* find first rs232 port, if any   */
    minor_no = srs_findnext(-1);
    DEBUG_LOG("srs_getf - findnext minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);
    if (minor_no < 0) 
    {
        if (mip->mi_next)
            return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
#if (DEBUG_SNMP_RTIP)
        DEBUG_ERROR("srs_getf (1): NO SUCH", NOVAR, 0, 0);
#endif
        return SERR_NO_SUCH;
    }
    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);  
    oidi = mip->mi_objid.len;

    bindl->sb_oid.id[oidi++] = 1;       /* field */
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)minor_no;  
                        /* port number - needs to start with 1   */
    bindl->sb_oid.len = oidi;

    return srs_get(rqdp, bindl);
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * srs_getn - do a getnext on a variable in the RS232 Port table
 *------------------------------------------------------------------------
 */
int srs_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
word   oidi;
int    minor_no;
word   field;

    ARGSUSED_PVOID(rqdp);

    DEBUG_LOG("srs_getn called", LEVEL_2, NOVAR, 0, 0);

    if (srs_match(bindl, &field, &minor_no, TRUE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("srs_getn - could not find a match", LEVEL_2, NOVAR, 0, 0);
#if (DEBUG_SNMP_RTIP)
        DEBUG_ERROR("srs_getn (1): NO SUCH", NOVAR, 0, 0);
#endif
        return SERR_NO_SUCH;
    }

    DEBUG_LOG("srs_getn - match minor_no, field = ", LEVEL_2, EBS_INT2, minor_no, field);

    /* search for next port table number   */
    if ((minor_no = srs_findnext(minor_no)) < 0) 
    {
        minor_no = srs_findnext(-1);
        DEBUG_LOG("srs_getn - first findnext minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);
        if (++field > SNUMF_RATAB)
        {
            /* process next entry in MIB table; if at end of table           */
            /* return error                                                  */
            /* NOTE: this only needs to be done if RS232 table is last entry */
            /*       in MIB table                                            */
            if (mip->mi_next)
                return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
#if (DEBUG_SNMP_RTIP)
            DEBUG_ERROR("srs_getn (2): NO SUCH", NOVAR, 0, 0);
#endif
            return SERR_NO_SUCH;
        }
    }
    DEBUG_LOG("srs_getn - findnext minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    oidi = SRS_OIDLEN;  /* skip the 10.33.2.1 */
    bindl->sb_oid.id[oidi++] = field;
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)minor_no;
    bindl->sb_oid.len = oidi;

    return srs_get(rqdp, bindl);
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * srs_set - return error: the RS232 Port Table is read-only
 *------------------------------------------------------------------------
 */
int srs_set(PSNBENTRY bindl, PMIB mip)
{
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);

    return SERR_NO_SUCH;
}

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
/*---------------------------------------------------------------------
 * srs_match - check if a variable exists in the RS232 Port table
 *---------------------------------------------------------------------
 */
int srs_match(PSNBENTRY bindl, word *field, int *minor_no, BOOLEAN getn)
{
int     oidi;

    oidi = SRS_OIDLEN;

    /* extract field from object id   */
    if ((*field = bindl->sb_oid.id[oidi++]) > SNUMF_RSTAB)
        return SERR_GEN_ERR;

    /* extract minor_no from object id if included in it or get first      */
    /* one if it is not                                                    */
    /* if doing a GetNext request and have processed all of the object id, */
    /* the the manager passed only the field and not the interface in the  */
    /* object id, therefore, start with the first interface                */
    /* NOTE: getn will increment the minor_no to 1 since it is a GetNext   */
    /*       which correlates to first interface (offset 0)                */
    if (getn && (oidi == bindl->sb_oid.len))
        *minor_no = -1; /* force getn to find first, i.e. call srs_findnext(-1) */
    else if ((*minor_no = bindl->sb_oid.id[oidi++]) > (int)MIB_VAR(Rs232Number))
        return SERR_GEN_ERR;
    if (oidi != bindl->sb_oid.len) 
        return SERR_GEN_ERR;    /* oidi is not at end of objid */
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * srs_findnext - search the RS232 Port table for the next valid entry
 *------------------------------------------------------------------------
 */
int srs_findnext(int minor_no)
{
int next;

    DEBUG_LOG("srs_findnext - minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);
    if (minor_no == -1)
        next = 1;
    else
        next = minor_no + 1;

    if (next > (int)MIB_VAR(Rs232Number))
        next = -1;

    return next;
}
#endif

/* ********************************************************************   */
/* ra - RS232 Async Port table                                            */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * sra_get - perform a get on a variable in the RS232 Aysnc Porttable
 *------------------------------------------------------------------------
 */
int sra_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
word    field;
int     minor_no;
PRS232_IF_INFO pif_info;

    ARGSUSED_PVOID(rqdp);

#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sra_get: ", NOVAR, 0, 0);
#endif
    if (srs_match(bindl, &field, &minor_no, FALSE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("sra_get - match not found - ERROR!!!", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    DEBUG_LOG("sra_get - match found - minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);

    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[minor_no-1];

    /* update the statistics in the interface structure   */
    if (pif_info->rs232_pi && pif_info->rs232_pi->pdev &&
        !(*(pif_info->rs232_pi->pdev->statistics))(pif_info->rs232_pi))
    {
        DEBUG_ERROR("sra_get - statistics routine failed: minor_no = ",
            EBS_INT1, (dword)minor_no-1, 0);
    }

    switch (field) 
    {
    case 1:     /* rs232AsyncPortIndex */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = minor_no;
        break;
    case 2:     /* rs232AsyncPortBits */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = 8;
        break;
    case 3:     /* rs232AsyncStopBits */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = RS_STOP_1;
        break;
    case 4:     /* rs232AsyncPortParity */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = RS_PARITY_NONE;
        break;
    case 5:     /* rs232AsyncAutoBand */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = SNMP_DISABLED;
        break;
    case 6:     /* rs232AsyncPortParityErrs */
        SVTYPE(bindl) = ASN1_COUNTER;
        SVCOUNTER(bindl) = pif_info->stats.parity_errors_in;
        break;
    case 7:     /* rs232AsyncPortFramingErrs */
        SVTYPE(bindl) = ASN1_COUNTER;
        SVCOUNTER(bindl) = pif_info->stats.framing_errors_in;
        break;
    case 8:     /* rs232AsyncPortOverrunErrs */
        SVTYPE(bindl) = ASN1_COUNTER;
        SVCOUNTER(bindl) = pif_info->stats.overrun_errors_in;
        break;
    default:
        return SERR_NO_SUCH;
    }
    return SNMP_OK;
#else
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sra_getf - do a getfirst on a variable in the RS232 Aysnc Porttable
 *------------------------------------------------------------------------
 */

int sra_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
word   oidi;
int    minor_no;

#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sra_getf: ", NOVAR, 0, 0);
#endif
    DEBUG_LOG("sra_getf called", LEVEL_2, NOVAR, 0, 0);

    /* find first rs232 port, if any   */
    minor_no = srs_findnext(-1);
    DEBUG_LOG("sra_getf - findnext minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);
    if (minor_no < 0) 
    {
        if (mip->mi_next)
            return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
        return SERR_NO_SUCH;
    }
    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);  
    oidi = mip->mi_objid.len;

    bindl->sb_oid.id[oidi++] = 1;       /* field */
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)minor_no;  
                        /* port number - needs to start with 1   */
    bindl->sb_oid.len = oidi;

    return sra_get(rqdp, bindl);
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sra_getn - do a getnext on a variable in the RS232 Aysnc Porttable
 *------------------------------------------------------------------------
 */
int sra_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
word   oidi;
int    minor_no;
word   field;

    ARGSUSED_PVOID(rqdp);
#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sra_getn: ", NOVAR, 0, 0);
#endif

    DEBUG_LOG("sra_getn called", LEVEL_2, NOVAR, 0, 0);

    if (srs_match(bindl, &field, &minor_no, TRUE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("sra_getn - could not find a match", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }

    DEBUG_LOG("sra_getn - match minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);

    /* search for next port table number   */
    if ((minor_no = srs_findnext(minor_no)) < 0) 
    {
        minor_no = srs_findnext(-1);
        DEBUG_LOG("sra_getn - first findnext minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);
        if (++field > SNUMF_RATAB)
        {
            /* process next entry in MIB table; if at end of table           */
            /* return error                                                  */
            /* NOTE: this only needs to be done if RS232 table is last entry */
            /*       in MIB table                                            */
            if (mip->mi_next)
                return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
            return SERR_NO_SUCH;
        }
    }
    DEBUG_LOG("sra_getn - findnext minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    oidi = SRA_OIDLEN;  /* skip the 10.33.2.1 */
    bindl->sb_oid.id[oidi++] = field;
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)minor_no;
    bindl->sb_oid.len = oidi;

    return sra_get(rqdp, bindl);
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sra_set - return error: the RS232 Aysnc PortTable is read-only
 *------------------------------------------------------------------------
 */
int sra_set(PSNBENTRY bindl, PMIB mip)
{
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);

    return SERR_NO_SUCH;
}

/* ********************************************************************   */
/* ri/ro - RS232 Input/Output Signal table                                */
/* ********************************************************************   */

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
/*------------------------------------------------------------------------
 * srio_getf - do a getfirst on a variable in the RS232 Input/Output Signal table
 *------------------------------------------------------------------------
*/

int srio_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int type)
{
word oidi;
int  minor_no;
int  signal;

    DEBUG_LOG("srio_getf called", LEVEL_2, NOVAR, 0, 0);

    /* find first rs232 port, if any   */
    signal = srio_findnext(-1);
    minor_no = srs_findnext(-1);
    DEBUG_LOG("srio_getf - findnext minor_no = ", LEVEL_2, EBS_INT1, minor_no, 0);
    if (minor_no < 0) 
    {
        if (mip->mi_next)
            return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
        return SERR_NO_SUCH;
    }
    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);  
    oidi = mip->mi_objid.len;

    bindl->sb_oid.id[oidi++] = 1;       /* field */
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)minor_no;  
                    /* port number - needs to start with 1   */
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)signal;    
    bindl->sb_oid.len = oidi;

    if (type == IN_SIGNAL)
        return sri_get(rqdp, bindl);
    else
        return sro_get(rqdp, bindl);
}

/*------------------------------------------------------------------------
 * srio_getn - do a getnext on a variable in the RS232 Input Signal table
 *------------------------------------------------------------------------
 */
int srio_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int type)
{
word    oidi;
int     minor_no;
word    field, i;
int     signal;
BOOLEAN start_over;

    ARGSUSED_PVOID(rqdp);

    DEBUG_LOG("srio_getn called", LEVEL_2, NOVAR, 0, 0);

    start_over = FALSE;

    if (srio_match(bindl, &field, &minor_no, &signal, TRUE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("srio_getn - could not find a match", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }

    DEBUG_LOG("srio_getn - match minor_no, field = ", LEVEL_2, EBS_INT2, minor_no, field);
#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("srio_getn - match minor_no, field = ", EBS_INT2, minor_no, field);
#endif

    /* search for next field, minor_no, signal   */
    for (i=1; field <= SNUMF_RITAB && i<=SNUMF_RITAB; ++i) 
    {
        /* for given iface, find next signal   */
        if ((signal = srio_findnext(signal)) >= 0)
            break;

        /* no more signals, move on to next interface;        */
        /* if at end of interfaces, move on to the next field */
        if (++minor_no > (int)MIB_VAR(Rs232Number)) 
        {
            DEBUG_LOG("at_get - set minor_no to 1", LEVEL_2, NOVAR, 0, 0);
            minor_no = 1;   /* start over again with first interface and next field */
            if (++field > SNUMF_RITAB)
            {
                /* process next entry in MIB table; if at end of table           */
                /* return error                                                  */
                /* NOTE: this only needs to be done if RS232 table is last entry */
                /*       in MIB table                                            */
                if (mip->mi_next)
                {
                    return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
                }
                return SERR_NO_SUCH;
            }
            if (!start_over)    /* only start over once */
            {
              i = 1; 
              start_over = TRUE;
            }
        }
    }

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    oidi = SRI_OIDLEN;  /* skip the 10.33.5.1 */
    bindl->sb_oid.id[oidi++] = field;
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)minor_no;
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)signal;
    bindl->sb_oid.len = oidi;

    if (type == IN_SIGNAL)
        return sri_get(rqdp, bindl);
    else
        return sro_get(rqdp, bindl);
}

/*---------------------------------------------------------------------
 * srio_match - check if a variable exists in the RS232 Input Signal table
 *---------------------------------------------------------------------
 */
int srio_match(PSNBENTRY bindl, word *field, int *minor_no, int *signal, BOOLEAN getn)
{
int     oidi;

    oidi = SRI_OIDLEN;

    /* extract field from object id   */
    if ((*field = bindl->sb_oid.id[oidi++]) > SNUMF_RSTAB)
        return SERR_GEN_ERR;

    /* extract minor_no from object id if included in it or get first      */
    /* one if it is not                                                    */
    /* if doing a GetNext request and have processed all of the object id, */
    /* the the manager passed only the field and not the interface in the  */
    /* object id, therefore, start with the first interface                */
    /* NOTE: getn will increment the minor_no to 1 since it is a GetNext   */
    /*       which correlates to first interface (offset 0)                */
    if (getn && (oidi == bindl->sb_oid.len))
    {
        *signal = -1;   /* force getn to find first, i.e. call srio_findnext(-1) */
        *minor_no = srs_findnext(-1);
    }
    else
    {
        if ((*minor_no = bindl->sb_oid.id[oidi++]) > (int)MIB_VAR(Rs232Number))
            return SERR_GEN_ERR;
        if ((*signal = bindl->sb_oid.id[oidi++]) > RIO_LAST_SIG)
            return SERR_GEN_ERR;
    }
    if (oidi != bindl->sb_oid.len) 
        return SERR_GEN_ERR;    /* oidi is not at end of objid */
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * srio_findnext - search the RS232 Input Signal table for the next valid signal
 *------------------------------------------------------------------------
 */
int srio_findnext(int signal)
{
int next;

    DEBUG_LOG("srio_findnext - signal = ", LEVEL_2, EBS_INT1, signal, 0);
    if (signal == -1)
        next = 1;
    else
        next = signal + 1;

    if (next > RIO_LAST_SIG)
        next = -1;

    return next;
}
#endif

/* ********************************************************************   */
/* ri - RS232 Input Signal table                                          */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * sri_get - perform a get on a variable in the RS232 Port table
 *------------------------------------------------------------------------
 */
int sri_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
word    field;
int     minor_no;
int     signal;

    ARGSUSED_PVOID(rqdp);
#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sri_get entered", NOVAR, 0, 0);
#endif
    if (srio_match(bindl, &field, &minor_no, &signal, FALSE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("sri_get - match not found - ERROR!!!", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    DEBUG_LOG("sri_get - match found - minor_no, field = ", LEVEL_2, EBS_INT2, minor_no, field);

    switch (field) 
    {
    case 1:     /* rs232InSigPortIndex */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = minor_no;
        break;
    case 2:     /* rs232InSigName */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = signal;
        break;
    case 3:     /* rs232InSigState */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = RIO_SIG_NONE;
        break;
    case 4:     /* rs232InSigChanges */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl) = 0;
        break;
    default:
        return SERR_NO_SUCH;
    }
    return SNMP_OK;
#else
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sri_getf - do a getfirst on a variable in the RS232 Input Signal table
 *------------------------------------------------------------------------
*/

int sri_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))

#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sri_getf called", NOVAR, 0, 0);
#endif
    DEBUG_LOG("sri_getf called", LEVEL_2, NOVAR, 0, 0);

    return(srio_getf(rqdp, bindl, mip, IN_SIGNAL));
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sri_getn - do a getnext on a variable in the RS232 Input Signal table
 *------------------------------------------------------------------------
 */
int sri_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sri_getn called", NOVAR, 0, 0);
#endif
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
    return(srio_getn(rqdp, bindl, mip, IN_SIGNAL));
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sri_set - return error: the RS232 Input Signal Table is read-only
 *------------------------------------------------------------------------
 */
int sri_set(PSNBENTRY bindl, PMIB mip)
{
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);

    return SERR_NO_SUCH;
}


/* ********************************************************************   */
/* ro - RS232 Output Signal table                                         */
/* ********************************************************************   */
                           
/*------------------------------------------------------------------------
 * sro_get - perform a get on a variable in the RS232 Output Signal table
 *------------------------------------------------------------------------
 */
int sro_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
word    field;
int     minor_no;
int     signal;

#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sro_get called", NOVAR, 0, 0);
#endif
    ARGSUSED_PVOID(rqdp);

    if (srio_match(bindl, &field, &minor_no, &signal, FALSE) == SERR_GEN_ERR)
    {
        DEBUG_ERROR("sri_get - match not found - ERROR!!!", NOVAR, 0, 0);
        DEBUG_LOG("sri_get - match not found - ERROR!!!", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sro_get - match found - minor_no, field = ", EBS_INT2, minor_no, field);
    DEBUG_ERROR("sro_get - match found - signal = ", EBS_INT1, signal, 0);
#endif
    DEBUG_LOG("sro_get - match found - minor_no, field = ", LEVEL_2, EBS_INT2, minor_no, field);

    switch (field) 
    {
    case 1:     /* rs232OutSigPortIndex */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl)  = minor_no;
        break;
    case 2:     /* rs232OutSigName */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl)  = signal;
        break;
    case 3:     /* rs232OutSigState */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl)  = RIO_SIG_NONE;
        break;
    case 4:     /* rs232OutSigChanges */
        SVTYPE(bindl) = ASN1_INT;
        SVINT(bindl)  = 0;
        break;
    default:
        DEBUG_ERROR("sro_get: return SERR_NO_SUCH", NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    return SNMP_OK;
#else
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sro_getf - do a getfirst on a variable in the RS232 Output Signal table
 *------------------------------------------------------------------------
 */

int sro_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sro_getf called", NOVAR, 0, 0);
#endif
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))

    DEBUG_LOG("sro_getf called", LEVEL_2, NOVAR, 0, 0);

    return(srio_getf(rqdp, bindl, mip, OUT_SIGNAL));
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sro_getf return SERR_NO_SUCH", NOVAR, 0, 0);
#endif
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sro_getn - do a getnext on a variable in the RS232 Output Signal table
 *------------------------------------------------------------------------
 */
int sro_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
#if (DEBUG_SNMP_RTIP)
    DEBUG_ERROR("sro_getn called", NOVAR, 0, 0);
#endif
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
    return(srio_getn(rqdp, bindl, mip, OUT_SIGNAL));
#else
    if (mip->mi_next)
        return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
    return SERR_NO_SUCH;
#endif
}

/*------------------------------------------------------------------------
 * sro_set - return error: the RS232 Output SignalTable is read-only
 *------------------------------------------------------------------------
 */
int sro_set(PSNBENTRY bindl, PMIB mip)
{
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);

    return SERR_NO_SUCH;
}


/* ********************************************************************         */
/* dot3 - Ethernet-like Statistics Table - Device Table and Interface Table (?) */
/*      accesses the RTIP device table starting at offset 0; gets               */
/*      some information from the interface table                               */
/* ********************************************************************         */

/*------------------------------------------------------------------------
 * set_get - perform a get on a variable in the Ethernet Table
 *------------------------------------------------------------------------
 */
int set_get(struct req_desc *rqdp, PSNBENTRY bindl)
{
int device_no;
word field;
PIFACE pi;
PETHER_STATS ether_statistics;          /* ethernet specific statistics */

    ARGSUSED_PVOID( rqdp);

    if (set_match(bindl, &device_no, &field, FALSE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("set_get - match failed = ", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }
    DEBUG_LOG("set_get - after match: device_no, field = ", LEVEL_2, EBS_INT2, device_no, field);

    pi = tc_ino2_device(device_no-1);

    /* 1-16 are ether statistics which are set to 0 if device is closed;   */
    /* 17 should be processed as normal                                    */
    if (!pi)
    {
        if ( (field >= 1) && (field <= 16) )
        {
            SVTYPE(bindl) = ASN1_INT;
            SVINT(bindl) = 0;
            return SNMP_OK;
        }
        else if (field != 17)
            return SERR_NO_SUCH;
    }
    else
    {
      ether_statistics = 0;
      ether_statistics = pi->driver_stats.ether_stats;

      switch (field) 
      {
      case 1:     /* dot3StatsIndex */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = device_no;
          return SNMP_OK;
      case 2:     /* dot3StatsAlignmentErrors */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->rx_frame_errors;
          return SNMP_OK;
      case 3:     /* dot3StatsFCSErrors */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->rx_crc_errors;
          return SNMP_OK;
      case 4:     /* dot3StatsSingleCollisionsFrames */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->one_collision;
          return SNMP_OK;
      case 5:     /* dot3StatsMultipleCollisionFrames */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->multiple_collisions;
          return SNMP_OK;
      case 6:     /* dot3StatsSQETestErrors */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = 0;           /* tbd */
          return SNMP_OK;
      case 7:     /* dot3StatsDeferredTransmissions */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->tx_delayed;
          return SNMP_OK;
      case 8:     /* dot3StatsLateCollisions */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->owc_collision;
          return SNMP_OK;
      case 9:     /* dot3StatsExcessiveCollisions */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->collision_errors;
          return SNMP_OK;
      case 10:        /* dot3StatsInternalMacTransmitErrors */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->tx_other_errors;
          return SNMP_OK;
      case 11:        /* dot3StatsCarrierSenseErrors */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->tx_carrier_errors;
          return SNMP_OK;
      case 13:        /* dot3StatsFrameTooLongs */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->rx_frame_errors;
          return SNMP_OK;
      case 16:        /* dot3StatsInternalMacReceiveErrors */
          SVTYPE(bindl) = ASN1_INT;
          SVINT(bindl) = ether_statistics->rx_other_errors;
          return SNMP_OK;
      case 17:        /* dot3StatsEtherChipSet */
          SVTYPE(bindl) = ASN1_OBJID;
          SVOIDLEN(bindl) = devices_ptr[device_no-1].media_mib.len;
          tc_movebytes((PFBYTE)SVOID_ID(bindl), 
                       (PFBYTE)devices_ptr[device_no-1].media_mib.id, 
                       devices_ptr[device_no-1].media_mib.len * 2);
          return SNMP_OK;

      default:
          DEBUG_LOG("set_get - default - field = ", LEVEL_3, EBS_INT1, field, 0);
          break;
      }
    }
    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * get_first_ether and get_next_ether 
 *------------------------------------------------------------------------
 */
/* get first ethernet interface, doesn't care if device is open   */
int get_first_ether(void)
{
int device_no;

    /* find the first device of ethernet type   */
    for (device_no=1; device_no <= total_devices; device_no++) 
    {
        if (devices_ptr[device_no-1].iface_type == ETHER_IFACE)
            return(device_no); /* 22May00 WHF: Fix from Sarah Richardson */
    }

    return(-1); /* 22May00 WHF: Fix from Sarah Richardson */
}

/* get next ethernet interface, doesn't care if device is open   */
int get_next_ether(int device_no)
{
int nxt_device_no;

    /* find the first device of ethernet type   */
    for (nxt_device_no=device_no+1; nxt_device_no <= total_devices; 
         nxt_device_no++) 
    {
        if (devices_ptr[nxt_device_no-1].iface_type == ETHER_IFACE)
            break;
    }
    return(nxt_device_no);
}

/*------------------------------------------------------------------------
 * set_getf - perform a getfirst on a variable in the Ethernet Table
 *------------------------------------------------------------------------
 */
int set_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
word oidi;
int  ret_val;
int  device_no;

    DEBUG_LOG("set_getf called", LEVEL_2, NOVAR, 0, 0); 

    ARGSUSED_PVOID(rqdp);

    tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id, 
                 mip->mi_objid.len*2);
    oidi = mip->mi_objid.len;

    /* find the first device of ethernet type   */
    device_no = get_first_ether();

    /* 22May00 WHF: Fix from Sarah Richardson to permit MIB walk when no
     *              Ethernet interface present.
     */
    if (device_no < 0) 
    {
        if (mip->mi_next)
            return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
        return SERR_NO_SUCH;
    }
    
    bindl->sb_oid.id[oidi++] = 1;                       /* field    */
    bindl->sb_oid.id[oidi++] = (OBJSUBIDTYPE)device_no; /* interface */
    bindl->sb_oid.len = oidi;
    
    ret_val = set_get(rqdp, bindl);
    DEBUG_LOG("getf - set_get returned = ", LEVEL_3, EBS_INT1, ret_val, 0);
    return(ret_val);
}

/*------------------------------------------------------------------------
 * set_getn - perform a getnext on a variable in the Ethernet Table.
 *------------------------------------------------------------------------
 */
int set_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip)
{
word oidi;
int  device_no;
word field;
int  ret_val;

    DEBUG_LOG("set_getn called - CFG_NIFACES", LEVEL_2, EBS_INT1, 0, 0);  

    if (set_match(bindl, &device_no, &field, TRUE) == SERR_GEN_ERR)
    {
        DEBUG_LOG("set_getn - no match", LEVEL_2, NOVAR, 0, 0);
        return SERR_NO_SUCH;
    }

    DEBUG_LOG("set_getn - match - before device incr, device_no, field = ", LEVEL_2, 
        EBS_INT2, device_no, field);

    /* get next device entry; if processes all the entries move on to   */
    /* the next field starting at the first entry                       */

    if (device_no == 0)
    {
        device_no = get_first_ether();
        /* 22May00 WHF: Fix from Sarah Richardson to permit MIB walk when no
         *              Ethernet interface present.
         */
        if (device_no < 0)
            return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
    }
    else
        device_no = get_next_ether(device_no);

    if (device_no > total_devices) 
    {
        device_no = get_first_ether();
        /* 22May00 WHF: Fix from Sarah Richardson to permit MIB walk when no
         *              Ethernet interface present.
         */
        if (device_no < 0)
            return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);

        DEBUG_LOG("set_getn - set device_no to 1", LEVEL_2, NOVAR, 0, 0);

        /* if all the fields have been processed, get the next entry in   */
        /* the mib table                                                  */
        /* NOTE: fields 12, 14 and 15 are not assigned                    */
        field++;
        while ( (field == 12) || (field == 14) || (field == 15) )
            field++;
        if (field > SNUMF_ETTAB)
        {
            DEBUG_LOG("set_getn - field to large - call do_snfunc", LEVEL_2, NOVAR, 0, 0);
            return do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF);
        }
    }

    /* The fixed part of the objid is correct. Update the rest of the OID
       with the info for the next item */
    /* ORDER IN MSG IS FIELD, IFACE   */
    oidi = SET_OIDLEN;  /* skip the 2.2.1 */
    bindl->sb_oid.id[oidi++] = field;
    bindl->sb_oid.id[oidi++] = (word)device_no;
    bindl->sb_oid.len = oidi;

    ret_val = set_get(rqdp, bindl);
    DEBUG_LOG("getn - set_get returned = ", LEVEL_3, EBS_INT1, ret_val, 0);
    return(ret_val);
}

/*------------------------------------------------------------------------
 * set_set - perform a set on a variable in the Ethernet Table
 *------------------------------------------------------------------------
 */
int set_set(PSNBENTRY bindl, PMIB mip)
{
    ARGSUSED_PVOID(bindl);
    ARGSUSED_PVOID(mip);

    return SERR_NO_SUCH;
}

/*------------------------------------------------------------------------
 * set_match - check if a variable exists in the Ethernet Table.
 *------------------------------------------------------------------------
 */
int set_match(PSNBENTRY bindl, int *device_no, word *field, BOOLEAN getn)
{
int     oidi;

    oidi = SET_OIDLEN;

    /* extract field from object id   */
    if ((*field = bindl->sb_oid.id[oidi++]) > SNUMF_ETTAB)
        return SERR_GEN_ERR;

    /* extract device_no from object id if included in it or get first     */
    /* one if it is not                                                    */
    /* if doing a GetNext request and have processed all of the object id, */
    /* the manager passed only the field and not the interface in the      */
    /* object id, therefore, start with the first interface                */
    /* NOTE: getn will increment the device_no to 1 since it is a GetNext  */
    /*       which correlates to first device (offset 0)                   */
    if (getn && (oidi == bindl->sb_oid.len))
        *device_no = 0;
    else if ((*device_no = bindl->sb_oid.id[oidi++]) > total_devices)
        return SERR_GEN_ERR;
    if (oidi != bindl->sb_oid.len) 
        return SERR_GEN_ERR;    /* oidi is not at end of objid */

    DEBUG_LOG("set_match - match - return device_no, field = ", LEVEL_2, 
        EBS_INT2, *device_no, *field);

    return SNMP_OK;
}


/* ********************************************************************   */
/* VARIABLE GET/SET ROUTINES                                              */
/* ********************************************************************   */

/*------------------------------------------------------------------------
 * system up time - set and get routines
 *------------------------------------------------------------------------
 */
void calc_sys_up_time(void)
{
    MIB_VAR(SysUpTime) = ( (ks_get_ticks() - sys_up_time) * 100 ) / ks_ticks_p_sec();
}

int sut_set(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op)
{
    ARGSUSED_INT(op);
    ARGSUSED_PVOID(rqdp);
    ARGSUSED_PVOID(mip);
    ARGSUSED_PVOID(bindl);

    /* system up time is not writeable but if it were this is an     */
    /* example of what you would do to set the variable in the       */
    /* MIB table; this is the only example of setting a variable     */
    /* using the T_VAR type                                          */
    /* NOTE: snverleaf which calls this routine cannot check if the  */
    /*       type in the request matches the type in the table since */
    /*       the type is the table is T_VAR but verify knows         */
    /*       the type                                                */

/* this should be in a verify routine called thru the mib table   */
/*  if (SVTYPE(bindl) != ASN1_TIMETICKS)                          */
/*      return SERR_BAD_VALUE;                                    */
/*  return(do_set(rqdp, bindl, mip, (char *)&MIB_VAR(SysUpTime),  */
/*                ASN1_TIMETICKS));                               */
    return SERR_NO_SUCH;
}

int sut_get(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op)
{
    calc_sys_up_time();

    return(do_get(rqdp, bindl, mip, op, (char *)&MIB_VAR(SysUpTime), 
                  ASN1_TIMETICKS));
}

#if (INCLUDE_SNMPV2)
int agt_get(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op)
{
    calc_sys_up_time();

    return(do_get(rqdp, bindl, mip, op, (char *)&MIB_VAR(SysUpTime), 
                  ASN1_UINT32));
}
#endif

/* ********************************************************************   */
/* SET VERIFICATION ROUTINES (for all types execpt T_TABLE)               */
/* ********************************************************************   */

/* verify set request for system contact in system table;            */
/* i.e. makes sure name is not too long to fit into SysContact field */
/* of mib_vars                                                       */
int syscontact_verify(PSNBENTRY bindl, PMIB mip)
{
/*  DEBUG_ERROR("syscontact_verify: rqst, limit = ", EBS_INT2,    */
/*      SVSTRLEN(bindl), CFG_SNMP_CON_LEN);                       */

    ARGSUSED_PVOID(mip);

    if (SVSTRLEN(bindl) > CFG_SNMP_CON_LEN)
        return SERR_BAD_VALUE;

    return(SNMP_OK);
}

/* verify set request for system name in system table;            */
/* i.e. makes sure name is not too long to fit into SysName field */
/* of mib_vars                                                    */
int sysname_verify(PSNBENTRY bindl, PMIB mip)
{
/*  DEBUG_ERROR("sysname_verify: rqst, limit = ", EBS_INT2,    */
/*      SVSTRLEN(bindl), CFG_SNMP_NAME_LEN);                   */

    ARGSUSED_PVOID(mip);

    if (SVSTRLEN(bindl) > CFG_SNMP_NAME_LEN)
        return SERR_BAD_VALUE;

    return(SNMP_OK);
}

/* verify set request for system location in system table;            */
/* i.e. makes sure name is not too long to fit into SysLocation field */
/* of mib_vars                                                        */
int sysloc_verify(PSNBENTRY bindl, PMIB mip)
{
/*  DEBUG_ERROR("sysloc_verify: rqst, limit = ", EBS_INT2,    */
/*      SVSTRLEN(bindl), CFG_SNMP_LOC_LEN);                   */

    ARGSUSED_PVOID(mip);

    if (SVSTRLEN(bindl) > CFG_SNMP_LOC_LEN)
        return SERR_BAD_VALUE;

    return(SNMP_OK);
}

/* verify set request for IP time-to-live in system table;           */
/* i.e. makes sure name is not too long to fit into ip_ttl_val field */
/* of mib_vars                                                       */
int ipttl_verify(PSNBENTRY bindl, PMIB mip)
{
    ARGSUSED_PVOID(mip);

    /* ip ttl is filled into a 8bit field in IP header so make   */
    /* sure it will fit                                          */
    if (SVINT(bindl) > 0xff)        
        return SERR_BAD_VALUE;

    return(SNMP_OK);
}
