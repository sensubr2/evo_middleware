/*                                                                      */
/* SNMPTBL.C - SNMP Mib Table Processing Functions                      */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/* Module description:                                                  */
/*    This module contains routines to process the MIB table.           */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
#include "md5.h"
#endif
#include <string.h>  /* IPW */


#define DEBUG_MIB_LOOKUP 0

extern PSNHNODE  snhtab[S_HTABSIZ];
extern struct snhnode  hashnode[MIB_TABLE_SIZE];
extern struct tab_info  *  tabtab_ptr;
extern struct mib_info  mib[MIB_TABLE_SIZE];

/* snhash.c - getmib, hashoid, hashinit   */
/*------------------------------------------------------------------------
 * getmib - find mib record for the given object id
 *------------------------------------------------------------------------
 */
PMIB getmib(POID oip)
{
PSNHNODE hp;
int     loc, i;

#if (DEBUG_MIB_LOOKUP)
    DEBUG_ERROR("getmib: lookup oid", NOVAR, 0, 0);
    snmpprint_objid(oip);
#endif
    /* try the regular hash table first  */
    loc = hashoid(oip); 
    for (hp = snhtab[loc]; hp; hp = hp->sh_next) 
    {
        if (OIDEQU(oip, &hp->sh_mip->mi_objid)) 
        {
            DEBUG_LOG("match hash table entry", LEVEL_2, NOVAR, 0, 0);
            return hp->sh_mip;
        }
    }

    /* try the table table   */
    for (i = 0; ; ++i)  
    {
        if (tabtab_ptr[i].ti_get == NULLP_SFUNC)
            break;

        /* see if the OID is a table entry;                              */
        /* NOTE: only compare the length of the table entry, not the OID */
        /*       searching for.                                          */
        if (tc_comparen((PFBYTE)tabtab_ptr[i].ti_mip->mi_objid.id, 
                        (PFBYTE)oip->id,
                        tabtab_ptr[i].ti_mip->mi_objid.len * 2))
        {
            DEBUG_LOG("match table table entry", LEVEL_2, NOVAR, 0, 0);
            return tabtab_ptr[i].ti_mip;
        }
    }
    DEBUG_ERROR("getmib - no entry found", NOVAR, 0, 0);
#if (DEBUG_SNMP)
    snmpprint_objid(oip);
#endif
    return 0;
}

/*------------------------------------------------------------------------
 * getnextmib - find mib record following the given object id.
 *
 * This code assumes the MIB table in SNMPDATA.C is sorted from low to high OID!!!
 *------------------------------------------------------------------------
 */
PMIB getnextmib(POID oip, int start_doesnt_have_to_match_oid)
{
  int i;
  int pos;
  PMIB mp;

  /* the hash table is of no use now, so we need to scan the mib table itself :-(   */
  for (i = 0; i < MIB_TABLE_SIZE; i++)
  {
    mp = (PMIB)&mib[i];

    for (pos = 0; pos < mp->mi_objid.len; pos++)
    {
      if (pos >= oip->len)
      {
#if (DEBUG_MIB_LOOKUP)
        DEBUG_ERROR("getnextmib - found MIB table entry - by size", NOVAR, 0, 0);
        snmpprint_objid(oip);
        snmpprint_objid(&mp->mi_objid);
#endif
        /* given OID smaller than given MP->OID as it's got less numbers: OK   */
        return mp;
      }
      
      /* given OID has number at same pos: compare ...   */
      if (oip->id[pos] > mp->mi_objid.id[pos])
      {
        /* given OID larger in value than table entry: faulty! try next table entry   */
        break;
      }
      if (oip->id[pos] < mp->mi_objid.id[pos])
      {
#if (DEBUG_MIB_LOOKUP)                        
        if (start_doesnt_have_to_match_oid)
        {
          DEBUG_ERROR("getnextmib - found MIB table entry - by value", NOVAR, 0, 0);
          snmpprint_objid(oip);
          snmpprint_objid(&mp->mi_objid);
        }
        else
        {
          DEBUG_ERROR("getnextmib - no entry found", NOVAR, 0, 0);
          snmpprint_objid(oip);
        }
#endif

        /* given OID smaller in value than table entry: OK   */
        return (start_doesnt_have_to_match_oid ? mp : 0);
      }
      /* identical? check next dotted number...   */
    }
  }
  
#if (DEBUG_SNMP)
  DEBUG_ERROR("getnextmib - no entry found", NOVAR, 0, 0);
  snmpprint_objid(oip);
#endif
  return 0;
}


/*------------------------------------------------------------------------
 * hashoid - hash the object id
 *------------------------------------------------------------------------
 */
int hashoid(POID oip)
{
unsigned tot;
int i;

    for (tot = 0, i = oip->len - 1; i >= 0; i--) 
        tot = tot * S_HTRADIX + oip->id[i];
    return tot % S_HTABSIZ;
}

/*------------------------------------------------------------------------
 * hashinit - initialize the hash table and table table
 *------------------------------------------------------------------------
 */
void hashinit(void)
{
int i;
PSNHNODE *ht;
PMIB mp;
PMIB lastnodep;
PSNHNODE hp;
int loc, tabtabct;

    /* clear the hash table   */
    ht = snhtab;
    for (i = 0; i < S_HTABSIZ; i++)
        *ht++ = 0;
    lastnodep = 0;

    tabtabct = 0;

    /* insert all mib entries (mib table) into hash table (snhtab); the   */
    /* entries inserted are allocated in hashnode structure               */
    for (i=0, mp = (PMIB)(&mib[MIB_TABLE_SIZE - 1]); i<MIB_TABLE_SIZE; 
         i++, mp--) 
    {
        loc = hashoid(&mp->mi_objid);           /* get the hash value */

        hp = (PSNHNODE)&hashnode[i];    
        hp->sh_mip = mp;                        /* point to the mib record */

        /* insert at beginning of hash bucked   */
        hp->sh_next = snhtab[loc];
        snhtab[loc] = hp;

        /* link all the entries in the mib table for use by getnext;     */
        /* NOTE: by using counter tabtabct and just incrementing it for  */
        /*       each entry, this assumes the entries in the table table */
        /*       are in the same order as the appear in the MIB table    */
        /*       but in reverse order                                    */
        mp->mi_next = lastnodep;

        if (mp->mi_vartype == T_TABLE) 
            tabtab_ptr[tabtabct++].ti_mip = mp;
        if (mp->mi_vartype != T_AGGREGATE)
            lastnodep = mp;
    }
}

/* call for op == SOP_GETF                                                */
/* process all sets except for vartab and tabtab; those have their own    */
/* xxx_set routines in snmprtip.c                                         */
/* bindl contains the information about variable to set (i.e oid, pointer */
/* to variable etc)                                                       */
int do_set(PSNBENTRY bindl, char * param, int var_type)
{
struct oid  *oip;

    /* **************************************************   */
    switch(var_type) 
    {
    case ASN1_INT:
    case ASN1_TIMETICKS:
    case ASN1_GAUGE:
    case ASN1_COUNTER:
        if (SVTYPE(bindl) != var_type)
            return SERR_BAD_VALUE;
        if (param == 0)
            return SERR_NO_SUCH;
        long_to_bytes((PFDWORD)param, (dword)(SVINT(bindl))); /* 5-20-99 use long_to_bytes */
        break;
    case ASN1_OCTSTR:
        if (SVTYPE(bindl) != ASN1_OCTSTR)
            return SERR_BAD_VALUE;

        param[0] = (char)SVSTRLEN(bindl);
        tc_movebytes((PFCHAR)&(param[1]), 
            (PFBYTE)SVSTR(bindl), (byte)SVSTRLEN(bindl));
        break;

    case ASN1_OBJID:
        if (SVTYPE(bindl) != ASN1_OBJID)
            return SERR_BAD_VALUE;
        oip = (POID) param;
        oip->len = (word)SVSTRLEN(bindl);
        tc_movebytes((PFBYTE)oip->id, (PFBYTE)SVSTR(bindl), oip->len * 2);
        break;

    default:
        DEBUG_ERROR("do_set: unsupported ASN.1 type =", EBS_INT1, var_type, 0);
        return SERR_GEN_ERR;
    }
    return SNMP_OK;
}

int do_get(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op, char * param, int var_type)
{
dword       len;
byte        *strp;
struct oid  *oip;

    /* **************************************************   */
    /* authenticate the GET/GETN request                    */
#if (INCLUDE_SNMPV2_AUTHENTICATE)
    if ( (mip->mi_readtype == MIB_NO_READ) ||
         ((mip->mi_readtype == MIB_AUTH_READ) && !rqdp->authentication) )
#else
    if (mip->mi_readtype == MIB_NO_READ)
#endif
    {
        DEBUG_ERROR("SERR_GEN_ERR",NOVAR,0,0);
        return SERR_GEN_ERR;
    }

    /* **************************************************   */
    if (op == SOP_GETF) 
    {
        /* put the correct objid into the binding list.                */
        /* NOTE: this is needed since a GETNEXT will be converted to a */
        /*       GETFIRST; in the reply we need to return the NEXT     */
        /*       OID and not the one in the request                    */
        bindl->sb_oid.len = mip->mi_objid.len;
        tc_movebytes((PFBYTE)bindl->sb_oid.id, (PFBYTE)mip->mi_objid.id,
                     mip->mi_objid.len * 2);
    }

    /* **************************************************   */
    SVTYPE(bindl) = (byte)var_type;

    switch(var_type) 
    {
    case ASN1_INT:
    case ASN1_TIMETICKS:
    case ASN1_GAUGE:
    case ASN1_COUNTER:
        SVINT(bindl) = (long)byte_to_long((PFDWORD) param);  /* 5-20-99 use byte_to_long */
        break;
    case ASN1_OCTSTR:
        strp = (byte *)param;
        if (strp == (byte *)0) 
        {
            SVSTRLEN(bindl) = 0;
            SVSTR(bindl) = (PFCHAR)0;
            break;
        }

        /* octet-strings are field-length encoded in RTIP MIB table   */
        /* data                                                       */
        len = SVSTRLEN(bindl) = strp[0];
        SVSTR(bindl) = (PFCHAR)os_snmp_mem_alloc((int)len, rqdp);
        if (!SVSTR(bindl))
            return(SERR_ALLOC_FAIL);
        tc_movebytes((PFBYTE)SVSTR(bindl), &(strp[1]), len);
        break;
    case ASN1_OBJID:
        oip = (POID) param;
        SVOIDLEN(bindl) = oip->len;
        tc_movebytes((PFBYTE)SVOID_ID(bindl), (PFBYTE)oip->id, oip->len * 2);
        break;
    case ASN1_IPADDR:
        tc_movebytes(SVIPADDR(bindl), (PFBYTE)param, IP_ALEN);
        break;
    default:
        DEBUG_ERROR("do_get: unsupported ASN.1 type =", EBS_INT1, var_type, 0);
        return SERR_GEN_ERR;
    }
    return SNMP_OK;
}

/*------------------------------------------------------------------------
 * snverleaf - perform verification of the requested operation on the leaf 
 *             SNMP variable; called for SET requests only
 *------------------------------------------------------------------------
 */
int snverleaf(PSNBENTRY bindl, PMIB mip, BOOLEAN authentication)
{
    DEBUG_LOG("snverleaf called - op type = ", LEVEL_2, EBS_INT1, 
        mip->mi_vartype, 0);    

    /* authenticate the SET request   */
#if (INCLUDE_SNMPV2_AUTHENTICATE)
    if ( (mip->mi_writetype == MIB_NO_WRITE) ||
         ((mip->mi_writetype == MIB_AUTH_WRITE) && !authentication) )
#else
    ARGSUSED_INT(authentication);
    
    if (mip->mi_writetype == MIB_NO_WRITE)
#endif
    {
        DEBUG_ERROR("SERR_READ_ONLY",NOVAR,0,0);
        return SERR_READ_ONLY;
    }

    /*    */
    switch(mip->mi_vartype) 
    {
    case ASN1_INT:        
    case ASN1_TIMETICKS:    /* non-neg */
    case ASN1_GAUGE:        /* 0-2^32-1 (4294967295)-latches at max */
    case ASN1_COUNTER:      /* 0-2^32-1 (4294967295)-wraps */
        if (SVTYPE(bindl) != mip->mi_vartype)
            return SERR_BAD_VALUE;
        if (MI_PARAM(mip) == 0)
            return SERR_NO_SUCH;
        break;
    case ASN1_OCTSTR:
        if (SVTYPE(bindl) != ASN1_OCTSTR)
            return SERR_BAD_VALUE;
        break;
    case ASN1_OBJID:
        if (SVTYPE(bindl) != ASN1_OBJID)
            return SERR_BAD_VALUE;
        break;
    default:
        DEBUG_ERROR("snverleaf: unsupported ASN.1 type =", EBS_INT1, mip->mi_vartype, 0);
        return SERR_GEN_ERR;
    }

    /* if a special verification routine is specified in the MIB table   */
    /* then call it; this is usually to check range of value setting     */
    /* or length of ASN1_OCTSTR to make sure length is not too long      */
    /* NOTE: to T_VAR will not verify type as done above so verify       */
    /*       routine should do the check                                 */
    if (mip->mi_verify)
        return((mip->mi_verify)(bindl, mip));

    return SNMP_OK;
}

/* snleaf.c - snleaf   */
/*------------------------------------------------------------------------
 * snleaf - perform the requested operation on the leaf SNMP variable
 *------------------------------------------------------------------------
 */
static int snleaf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op)
{
    DEBUG_LOG("snleaf called - op type = ", LEVEL_2, EBS_INT1, op, 0);  

    /* **************************************************   */
    if (op == SOP_GETN) 
    {
        /* NOTE: recursive call                                           */
        /* NOTE: get next entry in mib table; SOP_GETF will force correct */
        /*       OID to be put in the response                            */
        if (mip->mi_next)
            return(do_snfunc(rqdp, bindl, mip->mi_next, SOP_GETF));
        return SERR_NO_SUCH;
    }

    /* **************************************************   */
    if (op == SOP_SET) 
    {
        return(do_set(bindl, MI_PARAM(mip), mip->mi_vartype));
    }

    return(do_get(rqdp, bindl, mip, op, MI_PARAM(mip), mip->mi_vartype));
}

/* snvar.c - snvar   */
/*------------------------------------------------------------------------
 * snvar - call function to operate on a var-embedded variable
 *------------------------------------------------------------------------
 */
static int snvar(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op)
{
struct var_info *pti = (struct var_info *)MI_PARAM(mip);

    DEBUG_LOG("snvar called", LEVEL_2, NOVAR, 0, 0);    

    /*
     * MI_PARAM(mip) holds a pointer to an entry in tabtab that
     * contains the pointers to functions for each var
     */
    switch (op) 
    {
    case SOP_GET:
    case SOP_GETF:
        return pti->var_get(rqdp, bindl, mip, op);
    case SOP_SET:
        return pti->var_set(rqdp, bindl, mip, op);
    case SOP_GETN:
        return(snleaf(rqdp, bindl, mip, op));
    default:
        break;
    }
    return SERR_GEN_ERR;
}

/*------------------------------------------------------------------------
 * snvertable - call function to operate on a table-embedded variable;
 *              only called for SET request for table entries
 *------------------------------------------------------------------------
 */
int snvertable(PSNBENTRY bindl, PMIB mip)
{
struct tab_info *pti = (struct tab_info *)MI_PARAM(mip);

    DEBUG_LOG("snvertable called", LEVEL_2, NOVAR, 0, 0);   
    /*
     * MI_PARAM(mip) holds a pointer to an entry in tabtab that
     * contains the pointers to functions for each table
     */
    /* verify entry in the set request;                           */
    /* if a verify routine does not exist, that means there is no */
    /* need to verify                                             */
    if (pti->ti_verify)
    {
        return(pti->ti_verify(bindl, mip));
    }
    return 0;   /* return success if no verify routine */
}

/* sntable.c - sntable   */
/*------------------------------------------------------------------------
 * sntable - call function to operate on a table-embedded variable
 *------------------------------------------------------------------------
 */
static int sntable(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op)
{
struct tab_info *pti = (struct tab_info *)MI_PARAM(mip);

    DEBUG_LOG("sntable called", LEVEL_2, NOVAR, 0, 0);  
    /*
     * MI_PARAM(mip) holds a pointer to an entry in tabtab that
     * contains the pointers to functions for each table
     */
    switch (op) 
    {
    case SOP_GET:
        return pti->ti_get(rqdp, bindl);
    case SOP_GETF:
        return pti->ti_getf(rqdp, bindl, mip);
    case SOP_SET:
        return pti->ti_set(bindl, mip);
    case SOP_GETN:
        return pti->ti_getn(rqdp, bindl, mip);
    default:
        break;
    }
    return SERR_GEN_ERR;
}

/*------------------------------------------------------------------------
 * do_snfunc - perform function on mib variable (snleaf, sntable etc)
 *             based upon type of the SNMP variable
 *------------------------------------------------------------------------
 */
int do_snfunc(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op)
{
    switch (mip->mi_vartype)
    {
    case T_AGGREGATE:
        break;
    case T_VAR:
        return(snvar(rqdp, bindl, mip, op));
    case T_TABLE:
        return(sntable(rqdp, bindl, mip, op));
    default:
        return(snleaf(rqdp, bindl, mip, op));
    }
    return(SERR_NO_SUCH);   /* should never happen */
}









