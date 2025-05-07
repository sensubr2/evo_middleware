/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  General SNMP search and compare functions 
 * Filename:     trvars.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Aug 18 2003 16:22:04  $
 * Version:  $Revision:   1.1  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
 
/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trdefs.h"
#include "trv3def.h"
#include "trasn1.h"
#include "trimpl.h"
#include "trmib.h"
#include "trconsts.h"
#include "trmib2.h"

#ifdef TM_SNMP_AGENT_V3
#include "trsnmpv3.h"
#include "trdeskey.h"
#endif /* TM_SNMP_AGENT_V3 */

#include "stbd_var.h"
#include "core_var.h"
#ifdef SNMP_USED
#include "mormib_v.h"
#endif /* SNMP_USED */
#include "trvars.h"
#include "trconcpt.h"
#include "trintapi.h"

static int tfCompareTree (oid * name1, int len1, oid * name2, int len2);

/************************************************************
*
* FUNCTION: tfGetStatPtr 
*
* PURPOSE
*  Traverse veriables tree and return a pointer to the named variable, 
*  as well as its type, length, and access control list
*
* PARAMETERS:
*  name(IN/OUT)
*    variable OID on input, matched OID on output
*  namelen(IN/OUT)
*    pointer to number of suboids in name on input, number of suboids in 
*    matched name on output
*  type(OUT)
*    pointer to type of matched variable
*  len(OUT)
*    pointer to length of matched variable
*  is_defaulted(OUT)
*    pointer to flag which is TRUE if the variable contains DEFVAL clause
*  acl(OUT)
*    pointer to access control list value
*  exact(IN)
*    TRUE if exact match wanted
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*  noSuchObject(OUT)
*    pointer to flag which is TRUE if the variable not found
*
* RETURNS
*  If an exact match for the variable name exists, it is returned. 
*  If not, and exact is false, the next variable lexicographically 
*  after the requested one is returned. If no appropriate variable 
*  can be found, NULL is returned
*
*************************************************************/
unsigned char *
tfGetStatPtr (
    oid * name,       /* IN - name of var, OUT - name matched */
    int *namelen,     /* IN -number of sub-ids in name, 
                         OUT - subid-is in matched name */
    unsigned char *type,        /* OUT - type of matched variable */
    int *len,         /* OUT - length of matched variable */
    unsigned short *acl,        /* OUT - access control list */
    unsigned char *is_defaulted,
    int exact,        /* IN - TRUE if exact match wanted */
    int (**write_method) (
        int action, unsigned char *var_val,
        unsigned char var_val_type, int var_val_len, oid * name, int length),
    /* OUT - pointer to function called to set variable, 
       otherwise 0 */
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length),
    int *noSuchObject)
{
    const struct tsSnmpSubtree *tp;
    struct tsSnmpVariable *vp;
    struct tsSnmpVariable compat_var;
    struct tsSnmpVariable *cvp;
    int x;
    int y;
    unsigned char *access = (unsigned char *) 0;
    int result, treeresult;
    oid *suffix;
    int suffixlen;
    int found = FALSE;
    oid save[TM_SNMP_MAX_NAME_LEN];
    int savelen;

/* initialize to default values */
    savelen = 0;
    vp = (struct tsSnmpVariable *) 0;
    
    cvp = (struct tsSnmpVariable *) &compat_var;
    if (!exact)
    {
        tm_snmp_bcpy ((char *) save, (char *) name, *namelen * sizeof (oid));
        savelen = *namelen;
    }

    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    for (y = 0, tp = tvSnmpSubtrees;
         y < sizeof (tvSnmpSubtrees) / sizeof (struct tsSnmpSubtree);
         tp++, y++)
    {
        treeresult = tfCompareTree (name, *namelen,
                                    (oid *) tp->name, (int) tp->namelen);
        if (treeresult == 0 || (!exact && treeresult < 0))
        {
            result = treeresult;
            suffixlen = *namelen - tp->namelen;
            suffix = name + tp->namelen;
            /* the following is part of the setup for the compatability
               structure below that has been moved out of the main loop.
             */
            tm_snmp_bcpy ((char *) cvp->svarName, (char *) tp->name,
                       tp->namelen * sizeof (oid));
            for (x = 0, vp = tp->variables; x < tp->variables_len;
                 vp = (struct tsSnmpVariable *)
                     ((char *) vp + tp->variables_width), x++)
            {
                /* if exact and ALWAYS if next  and result >= 0 */
                if (exact || result >= 0)
                    result = tfCompareTree (suffix, suffixlen,
                                            (oid *) vp->svarName,
                                            (int) vp->svarNameLen);

                if ((!exact && (result <= 0)) || (exact && (result == 0)))
                {
                    /* builds an old (long) style variable structure to retain
                       compatability with var_* functions written previously.
                     */
                    tm_snmp_bcpy (
                        (char *) (cvp->svarName + tp->namelen),
                        (char *) vp->svarName, vp->svarNameLen * sizeof (oid));
                    cvp->svarNameLen =
                        (unsigned char) (tp->namelen + vp->svarNameLen);
                    cvp->svarType = vp->svarType;
                    cvp->svarMagic = vp->svarMagic;
                    cvp->svarAcl = vp->svarAcl;
                    cvp->svarIsDefaulted = vp->svarIsDefaulted;
                    cvp->svarFindVar = vp->svarFindVar;

                    access =
                        (*(vp->svarFindVar)) (
                            cvp, name, namelen, exact, len,
                            write_method, create_method, delete_method);
                    *acl = vp->svarAcl;
                    *is_defaulted = vp->svarIsDefaulted;
/* printf("after findVar, acl = %d\n", *acl); */
                    if (exact)
                        found = TRUE;
                    /* this code is incorrect if there is
                       a view configuration that exludes a particular
                       instance of a variable.  It would return noSuchObject,
                       which would be an error 
                     */

                    if (access != (unsigned char *) 0)
                        break;
                }

                if (exact && (result <= 0))
                {
                    *type = vp->svarType;
                    *acl = vp->svarAcl;
                    *is_defaulted = vp->svarIsDefaulted;
                    *noSuchObject = (found ? FALSE : TRUE);
/* printf("exac && result < 0, acl = %d\n", *acl); */
        /**
            if (found)
              *noSuchObject = FALSE;
            else
              *noSuchObject = TRUE;
	**/
                    return (unsigned char *) 0;
                }

            }
            if (access != (unsigned char *) 0)
                break;
        }
    }

    if (y == sizeof (tvSnmpSubtrees) / sizeof (struct tsSnmpSubtree))
    {
        if (!access && !exact)
        {
            tm_snmp_bcpy (
                (char *) name, (char *) save, savelen * sizeof (oid));
            *namelen = savelen;
        }
        *noSuchObject = (found ? FALSE : TRUE);
        /**
	if (found)
		*noSuchObject = FALSE;
	else
		*noSuchObject = TRUE;
	**/
        return (unsigned char *) 0;
    }
    
    if (vp != (struct tsSnmpVariable *) 0)
    {
/* vp now points to the appropriate struct */
        *type = vp->svarType;
        *acl = vp->svarAcl;
        *is_defaulted = vp->svarIsDefaulted;
    }

/* printf("returning acl = %d, default = %d\n", *acl, *is_defaulted); */
    return (access);
}

/************************************************************
*
* FUNCTION: tfCompare 
*
* PURPOSE
*  Lexicographically compare two OIDs
*
* PARAMETERS:
*  name1(IN)
*    first OID
*  len1(IN)
*    length of first OID
*  name2(IN)
*    second OID
*  len2(IN)
*    length of second OID
*
* RETURNS
*  -1, 0, or 1 if the 1st OID is lexicographically less, equal, 
*  or larger than the 2nd OID
*
*************************************************************/
int
tfCompare (const oid * name1, int len1, const oid * name2, int len2)
{
    int len = (len1 < len2) ? len1 : len2;

    while (len-- > 0)
    {
        if (*name1 < *name2)
            return -1;
        if (*name2++ < *name1++)
            return 1;
    }
    return (len1 < len2) ? -1 : (len2 < len1) ? 1 : 0;
}


/************************************************************
*
* FUNCTION: tfCompareTree 
*
* PURPOSE
*  Lexicographically compare two OIDs in tree groups
*
* PARAMETERS:
*  name1(IN)
*    first OID
*  len1(IN)
*    length of first OID
*  name2(IN)
*    second OID
*  len2(IN)
*    length of second OID
*
* RETURNS
*  -1, 0, or 1 if the 1st OID is lexicographically less, equal, 
*  or larger than the 2nd OID
*
*************************************************************/
static int
tfCompareTree (oid * name1, int len1, oid * name2, int len2)
{
    int len = (len1 < len2) ? len1 : len2;

    while (len-- > 0)
    {
        if (*name1 < *name2)
            return -1;
        if (*name2++ < *name1++)
            return 1;
    }
    return (len1 < len2) ? -1 : 0;
}

/************************************************************
*
* FUNCTION: tfFindDefvals 
*
* PURPOSE
*  Traverse veriables tree and find if the variable contains DEFVAL clause
*
* PARAMETERS:
*  cc_start(IN/OUT)
*    pointer to struct collect_concept with the most significant
*    subOIDs pointing to a variable in the tree; on return the
*    field no_defval_columns is filled
*
* RETURNS
*  None
*
*************************************************************/
void
tfFindDefvals (struct tsSnmpCollectConcept *cc_start)
{
    struct tsSnmpCollectConcept *cc_entry;
    const struct tsSnmpSubtree *tp;
    struct tsSnmpVariable *vp;
    int j, k, i;

    cc_entry = cc_start;
    while (cc_entry)
    {
        for (i = 0, tp = tvSnmpSubtrees;
             i < sizeof (tvSnmpSubtrees) / sizeof (struct tsSnmpSubtree);
             tp++, i++)
        {
            if (cc_entry->sccConceptRootLen)
            {
                if (!tfCompare
                    (cc_entry->sccConceptRoot, cc_entry->sccConceptRootLen,
                     tp->name, cc_entry->sccConceptRootLen))
                {
                    j = 0;
                    for (k = 0, vp = tp->variables; k < tp->variables_len;
                         vp =
                         (struct tsSnmpVariable *) ((char *) vp +
                                              tp->variables_width), k++)
                    {
                        if (!vp->svarIsDefaulted)
                            cc_entry->sccNoDefvalCols[j++] = vp->svarName[0];
                        if (j == TM_SNMP_NUM_COLS_IN_CONCEPT_ENTRY)
                            return;
                    }
                }
            }
        }
        cc_entry = cc_entry->next;
    }
}
