/*                                                                      */
/* SNMPUTIL.C - SNMP Utility Functions                                  */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/* Module description:                                                  */
/*    This module contains various utilities for SNMP.                  */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "osport.h"  /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
#include "md5.h"
#endif
#include "os.h"
#include <string.h>


/* **********************************************************       */
/* Set the error status and error index in a request descriptor.    */
#define seterr(errval)  rqdp->err_stat = (byte)errval;  \
                        rqdp->err_idx  = (byte)i;

/* **********************************************************     */
/* return length of an ASN.1 object given the length of the value */
dword a1len(dword len, BOOLEAN include_len)
{
dword ret_val;
dword rval;

    ret_val = 1;
    if (include_len)
      ret_val += len;

    /* if len < 128 then use short form   */
    if (len < CHAR_HIBIT) 
    {
        rval = ret_val + 1;
        return(rval);
    }
    /* use long form, where bit 7 = 1, and bits 6 - 0 encode the
        number of subsequent octets that specify the length */
    if (len <= 255) 
    {
        rval = ret_val + 2;
        return(rval);
    }
    /* else, assume len <= 65535 (2^16 - 1)   */
    return(ret_val + 3);
}

/* return length of an ASN.1 object; where length is in long form   */
dword a1len_ld(dword len, BOOLEAN include_len)
{
dword ret_val;

    ret_val = 1;
    if (include_len)
      ret_val += len;

    /* length is in long form   */
    return(ret_val + 3);
}

/* reads an ASN.1 object from buf and fills in the parameters in obj   */
dword asn1_read(struct asn1_object *obj, PFBYTE buf)
{
dword lenlen;
dword temp;

    obj->type  = *buf;  
    obj->len   = a1readlen(buf+1, &lenlen);
    obj->value = (PFVOID)(buf+1+lenlen);

    temp = 1+lenlen+obj->len;
    return(temp);
}

/* writes the ASN.1 object pointed to by value into the buffer buf   */
dword asn1_write(byte type, dword len, PFVOID value, PFBYTE buf)
{
dword lenlen;
dword rval;

    *buf = type;    
    lenlen = a1writelen(buf+1, len);

    if (!value)
        return(1+lenlen);

    tc_movebytes((PFBYTE)(buf+1+lenlen), (PFBYTE)value, len);

    rval = lenlen + len + 1;
    return(rval);
}


/* same as asn1_write(), but forces the length to be stored in long form   */
dword asn1_write_ld(byte type, dword len, PFVOID value, PFBYTE buf)
{
dword lenlen;
dword rval;

    *buf = type;    
    lenlen = a1writelen_ld(buf+1, len);

    if (!value)
        return(1+lenlen);

    tc_movebytes((PFBYTE)(buf+1+lenlen), (PFBYTE)value, len);

    rval = lenlen + len + 1;
    return(rval);
}



/* sna2b.c - sna2b   */
/*------------------------------------------------------------------------
 * sna2b - convert an ASN.1 encoded binding into internal form
 *------------------------------------------------------------------------
 */
/* loops thru rqdp and extracts suffix id's of sb_a1str entries   */
/* (ANS.1 rep) and stores them in rqdp->sb_oid->id; also sets     */
/* rqdp->sb_oid->len to the number of entries in id               */
/* returns -1 upon error and 0 upon success                       */
int sna2b(struct req_desc *rqdp)
{
PFBYTE   sp;
PSNBENTRY bl;
dword    lenlen, objidlen, vallen;
byte     type;
int      i;
    
    for (bl = rqdp->bindlf, i = 1; bl; bl = bl->sb_next, i++) 
    {
        sp = bl->sb_a1str;  /* ANS.1 representation */

        /* match the sequence operator and length of bindings   */
        if (*sp++ != ASN1_SEQ )
        {
            seterr(SERR_GEN_ERR);
            return(-1);
        }
        
        a1readlen(sp, &lenlen);
        sp += lenlen;

        /* object identifier type, length, objid   */
        if (*sp++ != ASN1_OBJID)
        {
            seterr(SERR_GEN_ERR);
            return(-1);
        }

        objidlen = a1readlen(sp, &lenlen);
        sp += lenlen;

        /* extract the suffix of the object id (it gets put in   */
        /* bl->sb_oid->id and length in bl->sb_oid->len          */
        if (a1readoid(sp, objidlen, (POID)&bl->sb_oid) == SERR_GEN_ERR)
        {
            seterr(SERR_GEN_ERR);
            return(-1);
        }
        sp += objidlen;

        /* object's value - needed for set   */
        type = *sp++;
        vallen = a1readlen(sp, &lenlen);
        sp += lenlen;

        if (a1readval((PSNVAL)&bl->sb_val, type, vallen, sp) == SERR_GEN_ERR)
        {
            seterr(SERR_GEN_ERR);
            return(-1);
        }
        /* sp += vallen;   */
        bl->sb_a1slen = 0;
    }
    return(0);
}

/* snb2a.c - snb2a   */
/*------------------------------------------------------------------------
 * snb2a - convert the list of bindings from internal form into ASN.1
 *------------------------------------------------------------------------
 */
int snb2a_one(struct req_desc *rqdp, PSNBENTRY bl, PFBYTE snmpbuf)
{
PFBYTE   bp;
dword    len;
PFBYTE   ap;

    bp = snmpbuf;   /* used for temporary working space */
    *bp++ = ASN1_OBJID;

    /* write the oid for the value    */
    bp += a1writeoid(bp, (POID)&bl->sb_oid);

    /* write the value   */
    bp += a1writeval(bl, bp);

    /*
        * We need to allocate bytes in sb_a1str but can't do it
        * until we know how many bytes it takes to write the
        * length of the binding,  so we write that length into
        * snmpbuf at the end of the binding. Then we can alloc
        * space, and transfer the data.
        */
    len = a1writelen(bp, (dword)(bp - snmpbuf));
    bl->sb_a1slen = (dword)(bp - snmpbuf) + len + 1;
    ap = bl->sb_a1str = os_snmp_mem_alloc((int)bl->sb_a1slen, rqdp);
    if (!ap)
    {
        DEBUG_ERROR("os_snmp_mem_alloc failed", NOVAR, 0, 0);
        return(-1);
    }
    *ap++ = ASN1_SEQ;
    tc_movebytes(ap, bp, len);  /* write in the length spec.    */
    ap += len;
    tc_movebytes(ap, snmpbuf, (bp - snmpbuf));

    return(0);
}

int snb2a(struct req_desc *rqdp)
{
DCU       msg;
PFBYTE    snmpbuf;
PSNBENTRY bl;

    msg = os_alloc_packet(CFG_ETHERSIZE, SNMP_SNB2A_ALLOC);
    if (!msg)
        return(SERR_ALLOC_FAIL);

    snmpbuf = DCUTODATA(msg);

    for (bl = rqdp->bindlf; bl; bl = bl->sb_next) 
    {
        if (snb2a_one(rqdp, bl, snmpbuf) == -1)
        {
            os_free_packet(msg);
            return(-1);
        }
    }

    os_free_packet(msg);
    return(SNMP_OK);
}

/* a1rwlen.c - a1readlen, a1writelen   */
/*------------------------------------------------------------------------
 * a1readlen - read and return the length of an ASN.1 encoded object
 *------------------------------------------------------------------------
 */
/* lenlen = length of length specification   */
dword a1readlen(PFBYTE pack, dword *lenlen)
{
dword totlen;
word  i;
byte  c; 
    /* if the high bit is NOT set, then len is in short form, i.e.
       it is 1 byte (the lower 7 bits specify the length */
    if (!((*pack) & CHAR_HIBIT)) 
    {
        *lenlen = 1;
        c = *pack;
        return (dword)c & ~CHAR_HIBIT;   /* use only low bits */
    }

    /*
     * else, using long form where bit 7 = 1, and bits 6 - 0 encode
     * the number of subsequent octets that specify the length
     */
    c = *pack++; 
    *lenlen = ((dword)c & ~CHAR_HIBIT) + 1; 

    for (i = 0, totlen = 0; i < (*lenlen) - 1; i++)
    {
        c = *pack++;
        totlen = (totlen << CHAR_BITS) | c; /* BUGBUG new */

    }
    return totlen;
}

/*------------------------------------------------------------------------
 * a1writelen - write the length of an object in ASN.1 encoded form
 *------------------------------------------------------------------------
 */
/* returns number of bytes required   */

dword a1writelen(PFBYTE pp, dword len)
{
    /* if len < 128 then use short form   */
    if (len < CHAR_HIBIT) 
    {
        *pp = (byte)len;
        return 1;
    }
    /* use long form, where bit 7 = 1, and bits 6 - 0 encode the
        number of subsequent octets that specify the length */
    if (len <= 255) 
    {
        *pp++ = CHAR_HIBIT | 1;
        *pp = (byte)(len & 0xff);
        return 2;
    }
    /* else, assume len <= 65535 (2^16 - 1)   */
    *pp++ = CHAR_HIBIT | 2;
    *pp++ = (byte)(len >> CHAR_BITS);
    *pp = (byte)(len & 0xff);
    return 3;
}

dword a1writelen_ld(PFBYTE pp, dword len)
{
    /* assume len <= 65535 (2^16 - 1) */
    *pp++ = CHAR_HIBIT | 2;
    *pp++ = (byte)(len >> CHAR_BITS);
    *pp = (byte)(len & 0xff);
    return 3;
}


/* a1rwint.c - a1readint, a1writeint   */
/*------------------------------------------------------------------------
 * a1readint - convert an ASN.1 encoded integer into a machine integer
 *------------------------------------------------------------------------
 */
/* returns TRUE on success, FALSE on failure   */
BOOLEAN a1readint(PFBYTE pack, dword len, long *ret_val)
{
byte  neg;
dword tlen;
byte  c;
    
    if ((tlen = len) > sizeof(long))
        return FALSE;
    c = *pack;
    *ret_val = (long)c & ~CHAR_HIBIT;
    neg = (byte)(c & CHAR_HIBIT);
    for (tlen--, pack++ ; tlen > 0 ; tlen--, pack++)
    {
        c = *pack;
        *ret_val = (long)(((dword)*ret_val << CHAR_BITS) | c);
    }
    if (neg)
        *ret_val -= (1L << ((len * CHAR_BITS) - 1));
    return TRUE;
    
}

/*------------------------------------------------------------------------
 * a1writeint - convert an integer into its ASN.1 encoded form
 *------------------------------------------------------------------------
 */
dword a1writeint(long val, PFBYTE buffp, int a1type)
{
dword tmp;
byte numbytes;
PFBYTE bp;

    bp = buffp;
    
    if (A1_SIGNED(a1type) && val < 0)
    {
        tmp = (dword)(-val);
    }
    else
    {
        tmp = (dword)val;
    }
    
    if (tmp < (dword) CHAR_HIBIT)
        *bp++ = numbytes = (byte) 1;
    else if (tmp < (dword) BYTE2_HIBIT)
        *bp++ = numbytes = (byte) 2;
    else if (tmp < (dword) BYTE3_HIBIT)
        *bp++ = numbytes = (byte) 3;
    else if (tmp < (dword) BYTE4_HIBIT)
        *bp++ = numbytes = (byte) 4;
    else    /* 5 bytes for long with high bit set */
    {
        *bp++ = (byte) 5;   /* length */
        *bp++ = (byte) 0;
        numbytes = 4;
    }
    val = (long)hl2net((dword)val);
    tc_movebytes(bp, ((PFBYTE) &val) + (sizeof(long) - numbytes), numbytes);
    bp += numbytes;
    return (dword)(bp - buffp);
}

/* a1rwoid.c - a1readoid, a1writeoid   */
/*------------------------------------------------------------------------
 * a1readoid - convert an ASN.1 encoded object id into internal form
 *------------------------------------------------------------------------
 */
/* pack     = input  = ASN.1 format                                    */
/* objid    = output = internal format                                 */
/* objidlen = input  = length of pack                                  */
/* one value in the ASN.1 data (x.y.z) is stored as follows in base 2: */
/*    1aaaabbb 1bccccdd 1ddeeeef 0fffgggg                              */
/* which represents the binary number aaaabbbbccccddddeeeeffffgggg     */
int a1readoid(PFBYTE pack, dword objidlen, POID objid)
{
word    val;
PFBYTE  pp;
byte    c; 

    objid->len = 0;
    pp = pack;
    
    for (; pp < pack + objidlen; objid->len++) 
    {
        /* if short form   */
        if (! (*pp & CHAR_HIBIT)) 
        {
            objid->id[objid->len] = *pp++;
            continue;
        }

        /* if long form, where bits 6 - 0 of each      */
        /* octet are used; (bit 7 == 0) ==> last octet */
        val = 0;
        do
        {
            c = *pp;
            val = (word)(val << 7) | (c & ~CHAR_HIBIT);
        }
        while (*pp++ & CHAR_HIBIT);   /* high bit set */
        objid->id[objid->len] = val; 
    }

    return SNMP_OK;
}


/*------------------------------------------------------------------------
 * a1writeoid - convert an object id into ASN.1 encoded form
 *------------------------------------------------------------------------
 */
dword a1writeoid(PFBYTE packp, POID oidp)
{
PFBYTE  pp;
dword   i;
PFBYTE  objidp, lenp;

    pp = packp;
    lenp = pp++;    /* save location of objid len */
    objidp = pp;

    for (i=0; i < oidp->len; i++)
    {
        if (oidp->id[i] < CHAR_HIBIT)   /* short form */
            *pp++ = (byte)oidp->id[i];
        else                /* long form */
        {
            if (oidp->id[i] >= (BYTE2_HIBIT >> 1))
                *pp++ = (byte) ((oidp->id[i] >> 14) | CHAR_HIBIT);
            *pp++ = (byte) ((oidp->id[i] >> 7) | CHAR_HIBIT);
            *pp++ = (byte) ((oidp->id[i] & ~CHAR_HIBIT));
        }
    }
    *lenp = (byte)(pp - objidp);    /* assign the length of the objid */
    return (dword)(pp - packp);
}

/* a1rwval.c - a1readval, a1writeval   */
/*------------------------------------------------------------------------
 * a1readval - convert object in ASN.1 encoded form into internal form
 *------------------------------------------------------------------------
 */
int a1readval(PSNVAL val, int type, dword vallen, PFBYTE pack)
{
long val_int;

    val->sv_type = (byte)type;
    
    switch (type) 
    {
    case ASN1_INT:
    case ASN1_COUNTER:
    case ASN1_GAUGE:
    case ASN1_TIMETICKS:
        if (a1readint(pack, vallen, &val_int))
        {
            val->sv_val.sv_int = val_int;
            return SNMP_OK;
        }
        else
            return SERR_GEN_ERR;
    case ASN1_OCTSTR:
        val->sv_val.sv_str.sv_len = vallen;
        val->sv_val.sv_str.sv_str = (PFCHAR) pack;
        return SNMP_OK;
    case ASN1_NULL:
        return SNMP_OK;
    case ASN1_OBJID:
        return a1readoid(pack, vallen, &(val->sv_val.sv_oid));
    case ASN1_IPADDR:
        tc_movebytes(val->sv_val.sv_ipaddr, pack, vallen);
        return SNMP_OK;
    default:
        return SERR_GEN_ERR;
    }
}

/*------------------------------------------------------------------------
 * a1writeval - convert the value of a variable into ASN.1 equivalent.
 *------------------------------------------------------------------------
 */
/* Return number of bytes required.   */
dword a1writeval(PSNBENTRY bl, PFBYTE bp)
{
PFBYTE origbp;

    origbp = bp;
    *bp++ = SVTYPE(bl);
    
    switch (SVTYPE(bl)) 
    {
    case ASN1_INT:
    case ASN1_COUNTER:
    case ASN1_GAUGE:
    case ASN1_TIMETICKS:
        bp += a1writeint(SVINT(bl), bp, SVTYPE(bl));
        break;
    case ASN1_NULL:
        *bp++ = (byte) 0;
        break;
    case ASN1_OCTSTR:
        bp += a1writelen(bp, SVSTRLEN(bl));
        tc_movebytes(bp, (PFBYTE)SVSTR(bl), SVSTRLEN(bl));
        bp += SVSTRLEN(bl);
        break;
    case ASN1_IPADDR:
        *bp++ = IP_ALEN;
        tc_mv4(bp, SVIPADDR(bl), IP_ALEN);
        bp += IP_ALEN;
        break;
    case ASN1_OBJID:
        bp += a1writeoid(bp, (POID)&bl->sb_val.sv_val.sv_oid);
        break;
    default:
        break;
    }
    
    return (dword)(bp - origbp);
}

/* snoip.c - sip2ocpy, so2ipcpy, soipequ   */
/*---------------------------------------------------------------------
 * sip2ocpy - copy an IP address into the object id structure
 *---------------------------------------------------------------------
 */
void sip2ocpy(PFWORD oidp, PFBYTE pip)
{
int     i;
    
    for (i = 0; i < IP_ALEN; i++)
        *oidp++ = (word)pip[i];
}

/*---------------------------------------------------------------------
 * so2ipcpy - copy 4 sub-object ids into an IP address array
 *---------------------------------------------------------------------
 */
void so2ipcpy(PFBYTE pip, PFWORD oidp)
{
int     i;
    
    for (i = 0; i < IP_ALEN; i++)
        pip[i] = (byte)(oidp[i] & 0x00ff);
}

/*---------------------------------------------------------------------
 * soipequ - test equality between an object id and an IP address
 *---------------------------------------------------------------------
 */
BOOLEAN soipequ(PFWORD oidp, PFBYTE pip, int len)
{
int     i;
    
    for (i = 0; i < len; i++) 
    {
        if (pip[i] != (byte) oidp[i]) 
            return(FALSE);
    }
    return(TRUE);
}

/* snerr.c - snerr   */
/*------------------------------------------------------------------------
 * snerr - tell the user that an erroneous packet was received
 *------------------------------------------------------------------------
 */
void snerr(struct req_desc *rqdp)
{
PSNBENTRY bindl;
dword index;
    
    if (sna2b(rqdp) == SERR_GEN_ERR)
        return;
    for (bindl = rqdp->bindlf, index = 1; bindl && index != rqdp->err_idx;
        bindl = bindl->sb_next, index++)
        /* empty */;
    DEBUG_ERROR("Received error for object - err stat = ", EBS_INT1, 
        rqdp->err_stat, 0);
#if (DEBUG_SNMP)
    snmpprint_objid(&bindl->sb_oid);
#endif
}

/*---------------------------------------------------------------------
 * blkcmp - test equality between two blocks of bytes
 *---------------------------------------------------------------------
 */
/* if they match       : returns 0                */
/* if they do not match: returns -1 if s1 is < s2 */
/*                     : returns +1 if s1 is > s2 */
int blkcmp(PFBYTE s1, PFBYTE s2, int n)      /*__fn__*/
{
int index;

    for (index = 0; index < n; index++)
    {
        if (s1[index] != s2[index])
            break;
    }

    if (index == n)
        return 0;
    if (s1[index] < s2[index])
        return -1;
    else
        return 1;

}

/*---------------------------------------------------------------------
 * memory allocation and free using DCUs
 *---------------------------------------------------------------------
 */

PFBYTE os_snmp_mem_alloc(int size, struct req_desc *rqdp)
{
PFBYTE mem_ptr;
DCU msg;

/*  DEBUG_ERROR("dcu mem alloc called - size = ", EBS_INT1, size, 0);   */

#if LONG_W_ALLIGN
	  size += (4 - (size & 0x03)); /* WHF 15May2000 Round up to 4-byte boundary */
#endif

    if (size > CFG_ETHERSIZE)
    {
        DEBUG_ERROR("dcu mem alloc TOO BIG for DCU - size = ", EBS_INT1, size, 0);
        return((PFBYTE)0);
    }

    /* allocate a DCU if needed   */
    if ( !rqdp->root_dcu || ((rqdp->curr_offset + (dword)size) > CFG_ETHERSIZE) )
    {
        msg = os_alloc_packet(CFG_ETHERSIZE, SNMP_DYN_ALLOC);
        if (!msg)
        {
            DEBUG_ERROR("snmp_mem_alloc() - os_alloc_packet failed", 
                NOVAR, 0, 0);
            return((PFBYTE)0);
        }
/*      DEBUG_ERROR("snmp_mem_alloc() - os_alloc_packet at",    */
/*              EBS_INT1, msg, 0);                              */
        OS_CLAIM_CRITICAL(SNMP_CLAIM_CRITICAL)   
        rqdp->root_dcu = os_list_add_front_off(rqdp->root_dcu, 
                                               (POS_LIST) msg, 
                                               ZERO_OFFSET);
        rqdp->curr_offset = 0;
        OS_RELEASE_CRITICAL();
    }
    else
    {
        msg = (DCU)(rqdp->root_dcu);
/*      DEBUG_ERROR("snmp_mem_alloc() - use packet at",    */
/*              DINT1, msg, 0);                            */
    }

    /* return pointer to memory   */
    mem_ptr = DCUTODATA(msg) + rqdp->curr_offset;
    rqdp->curr_offset += (dword)size;

    return(mem_ptr);
}


void os_snmp_mem_free(struct req_desc * rqdp)       /*__fn__*/
{
DCU r;

    DEBUG_LOG("snmp_mem_free entered", LEVEL_3, 
                NOVAR, 0, 0);
    OS_CLAIM_CRITICAL(SNMP_RELEASE_CRITICAL);
    DEBUG_LOG("snmp_mem_free enter loop", LEVEL_3, 
                NOVAR, 0, 0);
    while (rqdp->root_dcu)
    {
        r = (DCU) rqdp->root_dcu;
        DEBUG_LOG("snmp_mem_free() - try to free packet at", LEVEL_3, 
                DINT1, r, 0);
        rqdp->root_dcu = os_list_remove_off(rqdp->root_dcu, 
                                            rqdp->root_dcu, 
                                            ZERO_OFFSET);
        DEBUG_LOG("snmp_mem_free() - freed packet at", LEVEL_3, 
                DINT1, r, 0);
        os_free_packet(r);
    }
    OS_RELEASE_CRITICAL();
}
