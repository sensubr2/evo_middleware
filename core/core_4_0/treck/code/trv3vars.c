/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  SNMPv2 branch of MIB-II functions 
 * Filename:     trv3vars.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:24  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
#include "trdefs.h"
#include "trv3def.h"

#include "trasn1.h"
#include "trsnmp.h"
#include "trimpl.h"
#include "trmib.h"
#include "trconsts.h"

#include "trmib2.h"

#ifdef TM_SNMP_AGENT_V3
#include "trsnmpv3.h"
#include "trdeskey.h"
#endif /* TM_SNMP_AGENT_V3 */

#include "trconcpt.h"

#include "trregstr.h"
#include "trintapi.h"

/* constant declarations and enumerations */

/* type definitions */

/* local function prototypes */
#ifdef TM_SNMP_AGENT_V3

static int tfViewTreefamilyTableEntryGet (
    int, struct tsSnmpVacmViewTreeFamilyTable *);
static int tfVacmAccessTableEntryGet (int, struct tsSnmpVacmAccessTable *);
static int tfVacmSecurityToGroupTableEntryGet (
    int, struct tsSnmpVacmSec2GroupTable *);
static int tfVacmContextTableEntryGet (int, struct tsSnmpVacmContextTable *);
static int tfUsmTableEntryGet (int, struct tsSnmpUsmUserTable *);

static int tfBuildUsmIndex (unsigned char *, struct tsSnmpUsmUserTable *);
static int tfBuildFamilyIndex (
    unsigned char *, struct tsSnmpVacmViewTreeFamilyTable *);

static int tfSetUsmEntry (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfSetUsrSpinlock (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfWriteUsrSpinlock (void);
static int tfSetVacmSpinlock (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfWriteVacmSpinlock (void);
static int tfSetVacmS2gEntry (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfSetVacmAccessEntry (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfSetVacmVtfEntry (
    int, unsigned char *, unsigned char, int, oid *, int);

static int tfWriteUsmEntry (int , unsigned char * , oid * , long , oid * , ttSnmpUsmUserTable * );
static int tfWriteVacmVtfEntry (int , unsigned char * , long , oid * );
static int tfWriteVacmS2gEntry (int , unsigned char * , long , oid * );
static int tfWriteVacmAccessEntry (int , unsigned char * , long , oid * );

static int tfCreateVacmSecToGroupEntry (oid *, int, oid);
static int tfCreateVacmVtfEntry (oid *, int, oid);
static int tfCreateVacmAccessEntry (oid *, int, oid);
static int tfCreateUsmEntry (oid *, int, oid);

static int tfDeleteVacmSecToGroupEntry (oid * , int );
static int tfDeleteVacmAccessEntry (oid * , int );
static int tfDeleteVacmVtfEntry (oid * , int );
static int tfDeleteUsmEntry (oid * , int );

int tfSetSerialNo (int, unsigned char *, unsigned char, int, oid *, int);
int tfWriteSerialNo (void);

#endif /* TM_SNMP_AGENT_V3 */

extern unsigned char *tfGetStatPtr(oid * , int * , unsigned char * , int * ,
	unsigned short * , unsigned char * , int ,
	int (**write_method)(int , unsigned char * , unsigned char , int , oid * , int ),
	int (**create_method)(oid * , int , oid ),
	int (**delete_method)(oid * , int ),
	int * );

/* static const tables */

/* macro definitions */
#define IP2LONG(name,x)	(((name)[(x)]&0x000000ff)<<24)| \
			 (((name)[(x)+1]&0x000000ff)<<16)| \
			 (((name)[(x)+2]&0x000000ff)<<8)| \
			  ((name)[(x)+3]&0x000000ff)

#ifdef TM_SNMP_AGENT_V3
const oid auth[] = { TM_SNMP_USM_NOAUTH_PROTOCOL };
const oid priv[] = { TM_SNMP_USM_NOPRIV_PROTOCOL };
const oid md5p[] = {TM_SNMP_USM_MD5AUTH_PROTOCOL};
const oid shap[] = {TM_SNMP_USM_SHAAUTH_PROTOCOL};
const oid prip[] = {TM_SNMP_USM_DESPRIV_PROTOCOL};
#endif /* TM_SNMP_AGENT_V3 */

extern int tfGenerateKu(unsigned char * , unsigned int , unsigned char * , unsigned int * );
extern int generate_kul(unsigned char * , unsigned int , unsigned char * , unsigned int ,
unsigned char * , unsigned int * );
/************************************************************
*
* FUNCTION: tfBuildUsmIndex
*
* PURPOSE
*  Build an index for usm_user_table
*
* PARAMETERS:
*  index(OUT)
*    index for usm_user_table
*  entry(IN)
*    pointer to usm_user_table struct
*
* RETURNS
*  Index length
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfBuildUsmIndex (unsigned char *index, struct tsSnmpUsmUserTable *entry)
{
    index[0] = (unsigned char) entry->suutEngineIdLen;
    if (index[0])
        tm_snmp_bcpy ((char *) &index[1], (char *) entry->suutEngineId,
                   (int) index[0]);
    index[1 + index[0]] = (unsigned char) entry->suutNameLen;
    if (index[1 + index[0]])
        tm_snmp_bcpy ((char *) &index[2 + index[0]], (char *) entry->suutName,
                   (int) index[1 + index[0]]);
    return index[0] + index[1 + index[0]] + 2;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfUsmTableEntryGet
*
* PURPOSE
*  Fill usm_user_table struct upon receiving a pointer to 
*  this struct with index specified on input
*
* PARAMETERS:
*  exact(IN)
*    TRUE if exact match is requested
*  y(IN)
*    pointer to usm_user_table struct
*
* RETURNS
*  1 if usm_user_table struct is found, 0 otherwise
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfUsmTableEntryGet (int exact, struct tsSnmpUsmUserTable *y)
{
    struct tsSnmpUsmUserTable *tentry;
/***
    unsigned char tindex[TM_SNMP_USR_MAX_SUBOID_LEN],
        aindex[TM_SNMP_USR_MAX_SUBOID_LEN];
***/
    unsigned char *tindex, *aindex;
    int i;
    int aindex_len, tindex_len;

    tindex = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_USR_MAX_SUBOID_LEN * sizeof(char));
    if(!tindex)
        return 0;
    aindex = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_USR_MAX_SUBOID_LEN * sizeof(char));
    if(!aindex)
    {
        tm_snmp_free(tindex);
        return 0;
    }
    aindex_len = tfBuildUsmIndex (aindex, y);
/* tentry = usm_user_entry_start->next; */
    tentry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart->suutNext;
    if (!tentry)
    {
        tm_snmp_free(tindex);
        tm_snmp_free(aindex);
        return 0;
    }
    while (tentry)
    {
        tindex_len = tfBuildUsmIndex (tindex, tentry);
        if ((exact && tindex_len == aindex_len &&
             !tm_snmp_memcmp ((char *) aindex, (char *) tindex, tindex_len)) ||
            (!exact && aindex_len <= tindex_len
             && tm_snmp_memcmp ((char *) aindex, (char *) tindex, tindex_len)
             < 0))
        {
            y->suutEngineIdLen = tentry->suutEngineIdLen;
            tm_snmp_bcpy (
                (char *) y->suutEngineId, (char *) tentry->suutEngineId,
                tentry->suutEngineIdLen);
            y->suutNameLen = tentry->suutNameLen;
            tm_snmp_strncpy (
                y->suutName, tentry->suutName, tentry->suutNameLen);
            tm_snmp_strncpy (y->suutSecurityName, tentry->suutSecurityName,
                          tentry->suutSecurityNameLen);
            y->suutSecurityNameLen = tentry->suutSecurityNameLen;
            y->suutCloneFromLen = tentry->suutCloneFromLen;
            for (i = 0; i < tentry->suutCloneFromLen; i++)
                y->suutCloneFrom[i] = tentry->suutCloneFrom[i];
            y->suutAuthProtocolLen = tentry->suutAuthProtocolLen;
            for (i = 0; i < tentry->suutAuthProtocolLen; i++)
                y->suutAuthProtocol[i] = tentry->suutAuthProtocol[i];
            y->suutAuthKeyChangeLen = tentry->suutAuthKeyChangeLen;
            tm_snmp_strncpy (y->suutAuthKeyChange, tentry->suutAuthKeyChange,
                          tentry->suutAuthKeyChangeLen);
            y->suutOwnAuthKeyChangeLen = tentry->suutOwnAuthKeyChangeLen;
            tm_snmp_strncpy (
                y->suutOwnAuthKeyChange, tentry->suutOwnAuthKeyChange,
                tentry->suutOwnAuthKeyChangeLen);
            y->suutPrivProtocolLen = tentry->suutPrivProtocolLen;
            for (i = 0; i < tentry->suutPrivProtocolLen; i++)
                y->suutPrivProtocol[i] = tentry->suutPrivProtocol[i];
            y->suutPrivKeyChangeLen = tentry->suutPrivKeyChangeLen;
            tm_snmp_strncpy (y->suutPrivKeyChange, tentry->suutPrivKeyChange,
                          tentry->suutPrivKeyChangeLen);
            y->suutOwnPrivKeyChangeLen = tentry->suutOwnPrivKeyChangeLen;
            tm_snmp_strncpy (
                y->suutOwnPrivKeyChange, tentry->suutOwnPrivKeyChange,
                tentry->suutOwnPrivKeyChangeLen);
            y->suutPublicLen = tentry->suutPublicLen;
            tm_snmp_strncpy (y->suutUuPublic, tentry->suutUuPublic,
                          tentry->suutPublicLen);
            y->suutStorageType = tentry->suutStorageType;
            y->suutStatus = tentry->suutStatus;
            tm_snmp_free(tindex);
            tm_snmp_free(aindex);
            return 1;
        }
        tentry = tentry->suutNext;
    }
    tm_snmp_free(tindex);
    tm_snmp_free(aindex);
    return 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVarUsmUser
*
* PURPOSE
*  Obtain usmUserTable variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarUsmUser (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
/***
    oid current[TM_SNMP_MAX_NAME_LEN];
***/
    oid *current;
    int i;
/*****
    struct tsSnmpUsmUserTable usm_user_entry;
*****/
    struct tsSnmpUsmUserTable *usm_user_entry;
/*** IWL 4.9.1 ***/
    struct tsMibSnmp *mib_snmp;
    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;
/*** IWL 4.9.1 ***/
    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return 0;
    usm_user_entry = (struct tsSnmpUsmUserTable *)
        tm_snmp_malloc(sizeof(struct tsSnmpUsmUserTable));
    if(!usm_user_entry)
    {
        tm_snmp_free(current);
        return 0;
    }

    tm_snmp_bcpy ((char *) current, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));

/**	NW: getnext will fail if both indices (engine_id and name) = 0	**/

    usm_user_entry->suutEngineIdLen = exact ? (char) name[12] : 0;
    if (exact)
        for (i = 0; i < (int) name[12]; i++)
            usm_user_entry->suutEngineId[i] = (char) name[13 + i];
    else
        *(usm_user_entry->suutEngineId) = '\0';
    usm_user_entry->suutNameLen =
        exact ? (char) name[12 + 1 + (int) name[12]] : 0;

/*** IWL 4.9.1 ***/
    if(exact && usm_user_entry->suutNameLen > 32)
    {
/*      tm_snmp_log_msg0("VarUsmUser, INCR\n");*/
        tm_snmp_free(current);
        tm_snmp_free(usm_user_entry);
        mib_snmp->snmpInASNParseErrs++;
        return (unsigned char *) 0;
    }
/*** IWL 4.9.1 ***/

    if (exact)
        for (i = 0; i < (int) name[12 + 1 + (int) name[12]]; i++)
            usm_user_entry->suutName[i] =
                (char) name[12 + 1 + (int) name[12] + i + 1];
    else
        *(usm_user_entry->suutName) = '\0';

    *write_method = tfSetUsmEntry;
    *create_method = tfCreateUsmEntry;
    *delete_method = tfDeleteUsmEntry;
    for (;;)
    {
        int length_of_oid;
        if (!tfUsmTableEntryGet (exact, usm_user_entry))
        {        
            tm_snmp_free(current);
            tm_snmp_free(usm_user_entry);
            break;
        }

        current[12] = (oid) usm_user_entry->suutEngineIdLen;
        for (i = 0; i < usm_user_entry->suutEngineIdLen; i++)
            current[13 + i] = (oid) usm_user_entry->suutEngineId[i];
        current[12 + 1 + usm_user_entry->suutEngineIdLen] =
            (oid) usm_user_entry->suutNameLen;
        for (i = 0; i < usm_user_entry->suutNameLen; i++)
            current[14 + i + usm_user_entry->suutEngineIdLen] =
                (oid) usm_user_entry->suutName[i];
        length_of_oid = 12 + 1 + usm_user_entry->suutEngineIdLen +
            1 + usm_user_entry->suutNameLen;
        if ((exact && tfCompare (current, length_of_oid, name, *length) 
             == 0) ||
            (!exact && tfCompare (current, length_of_oid, name, *length) > 0))
        {
            *length = length_of_oid;
            for (i = 0; i < length_of_oid; i++)
                name[i] = current[i];
            switch (vp->svarMagic)
            {
            case TM_MIB_USERSECURITYNAME:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    usm_user_entry->suutSecurityName,
                    usm_user_entry->suutSecurityNameLen);
                *var_len = usm_user_entry->suutSecurityNameLen;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *) 
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USERCLONEFROM:
/**
                tm_snmp_bcpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    (char *) usm_user_entry.suutCloneFrom,
                    usm_user_entry.suutCloneFromLen * sizeof (oid));
                *var_len = usm_user_entry.suutCloneFromLen;
**/
/** RFC 2574: When this object is read, the ZeroDotZero OID is returned **/
                tm_snmp_memset (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn, 0, 2 * sizeof(oid));
                *var_len = 2;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *) 
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USERAUTHPROTOCOL:
                tm_snmp_bcpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    (char *) usm_user_entry->suutAuthProtocol,
                    usm_user_entry->suutAuthProtocolLen * sizeof (oid));
                *var_len = usm_user_entry->suutAuthProtocolLen;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USERAUTHKEYCHANGE:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    usm_user_entry->suutAuthKeyChange,
                    usm_user_entry->suutAuthKeyChangeLen);
                *var_len = 0/*usm_user_entry->suutAuthKeyChangeLen*/;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *) 
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USEROWNAUTHKEYCHANGE:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    usm_user_entry->suutOwnAuthKeyChange,
                    usm_user_entry->suutOwnAuthKeyChangeLen);
                *var_len = usm_user_entry->suutOwnAuthKeyChangeLen;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USERPRIVPROTOCOL:
                tm_snmp_bcpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    (char *) usm_user_entry->suutPrivProtocol,
                    usm_user_entry->suutPrivProtocolLen * sizeof (oid));
                *var_len = usm_user_entry->suutPrivProtocolLen;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USERPRIVKEYCHANGE:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    usm_user_entry->suutPrivKeyChange,
                    usm_user_entry->suutPrivKeyChangeLen);
                *var_len = usm_user_entry->suutPrivKeyChangeLen;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USEROWNPRIVKEYCHANGE:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    usm_user_entry->suutOwnPrivKeyChange,
                    usm_user_entry->suutOwnPrivKeyChangeLen);
                *var_len = usm_user_entry->suutOwnPrivKeyChangeLen;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USERPUBLIC:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    usm_user_entry->suutUuPublic,
                    usm_user_entry->suutPublicLen);
                *var_len = usm_user_entry->suutPublicLen;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_USERSTORAGETYPE:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = usm_user_entry->suutStorageType;
                *var_len = sizeof (long);
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_USERSTATUS:
/*****
{
int w;
tm_snmp_log_msg1("CLONE FROM LEN = %d\n", usm_user_entry->suutCloneFromLen);
for(w = 0; w < usm_user_entry->suutCloneFromLen; w++)
printf("%.d", usm_user_entry->suutCloneFrom[w]);
printf("\n");
}
*****/
                if(usm_user_entry->suutStatus == TM_SNMP_ROWSTATUS_CREATEANDWAIT &&
                    usm_user_entry->suutCloneFromLen)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_NOTINSERVICE;
                else
                if(usm_user_entry->suutStatus == TM_SNMP_ROWSTATUS_CREATEANDWAIT)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
/*                    = TM_SNMP_ROWSTATUS_NOTINSERVICE; */
                    = TM_SNMP_ROWSTATUS_NOTREADY;
                else if(usm_user_entry->suutStatus == TM_SNMP_ROWSTATUS_CREATEANDGO)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_ACTIVE;
                else
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = usm_user_entry->suutStatus;
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                *var_len = sizeof (long);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            default:
                tm_snmp_free(current);
                tm_snmp_free(usm_user_entry);
                return (unsigned char *) 0;
            }
        }
        if(exact)
        {        
            tm_snmp_free(current);
            tm_snmp_free(usm_user_entry);
            break;
        }

    }
    return (unsigned char *) 0;
}
#endif /* TM_SNMP_AGENT_V3 */



/************************************************************
*
* FUNCTION: tfVarMpdStats 
*
* PURPOSE
*  Obtain mpdStats group variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/


#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarMpdStats (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name, int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    switch (vp->svarMagic)
    {
    case TM_MIB_SNMPUNKNOWNSECURITYMODELS:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpMpdStats.smsUnkSecModels;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_SNMPINVALIDMESSAGES:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpMpdStats.smsInvMessages;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_SNMPUNKNOWNPDUHANDLERS:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpMpdStats.smsUnkPduHandlers;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    default:
        return (unsigned char *) 0;
    }
}
#endif /* TM_SNMP_AGENT_V3 */




/************************************************************
*
* FUNCTION: tfVarUsmStats
*
* PURPOSE
*  Obtain usmStats group variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarUsmStats (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name, int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    switch (vp->svarMagic)
    {
    case TM_MIB_USMUNSUPPORTEDSECLEVELS:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnsuppSecLevels;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_USMNOTINTIMEWINDOWS:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susNotInTimeWin;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_USMUNKNOWNUSERNAMES:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnknUserNames;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_USMUNKNOWNENGINEIDS:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnknEngineIds;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_USMWRONGDIGESTS:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susWrongDigests;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_USMDECRYPTIONERRORS:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susDecryptErrs;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_USMUSERSPINLOCK:
        *var_len = sizeof(long);
        *write_method = tfSetUsrSpinlock;
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUserSpinLock;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    default:
        return (unsigned char *) 0;
    }
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVacmContextTableEntryGet
*
* PURPOSE
*  Fill vacm_context_table struct upon receiving a pointer to 
*  this struct with index specified on input
*
* PARAMETERS:
*  exact(IN)
*    TRUE if exact match is requested
*  y(IN)
*    pointer to vacm_context_table struct
*
* RETURNS
*  1 if vacm_context_table struct is found, 0 otherwise
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfVacmContextTableEntryGet (int exact, struct tsSnmpVacmContextTable *y)
{
    int i;
    struct tsSnmpVacmContextTable *entry;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart;
    entry = entry->svctNext;
/* while(entry->name_length != -1) */
    if(!exact && y->svctNameLen == -1)
    {
        y->svctNameLen = entry->svctNameLen;
        tm_snmp_bcpy ((char *) y->svctName, (char *) entry->svctName, entry->svctNameLen);
        return 1;
    }

    for (i = 0; i < VACM_CONTEXT_ENTRIES; i++)
    {
        if ((exact && entry->svctNameLen == y->svctNameLen &&
             !tm_snmp_memcmp ((char *) y->svctName, (char *) entry->svctName,
                           y->svctNameLen)) ||
            (!exact && y->svctNameLen <= entry->svctNameLen
             && tm_snmp_memcmp ((char *) y->svctName, (char *) entry->svctName,
                             entry->svctNameLen) < 0))
        {
            y->svctNameLen = entry->svctNameLen;
            tm_snmp_bcpy ((char *) y->svctName, (char *) entry->svctName,
                       entry->svctNameLen);
            return 1;
        }
        entry = entry->svctNext;
    }
    return 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVarVacmContext
*
* PURPOSE
*  Obtain vacmContextTable variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarVacmContext (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name,
                          int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
/**
    oid current[TM_SNMP_MAX_NAME_LEN];
**/
    oid *current;
    int i;
/**
    struct tsSnmpVacmContextTable vacm_entry;
**/
    struct tsSnmpVacmContextTable *vacm_entry;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return 0;
    vacm_entry = (struct tsSnmpVacmContextTable *)
        tm_snmp_malloc(sizeof(struct tsSnmpVacmContextTable));
    if(!vacm_entry)
    {
        tm_snmp_free(current);
        return 0;
    }
    tm_snmp_bcpy ((char *) current, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));

    vacm_entry->svctNameLen = exact ? (char) name[11] : 0;
    if (exact)
        for (i = 0; i < (int) name[11]; i++)
            vacm_entry->svctName[i] = (char) name[12 + i];
    else
        *(vacm_entry->svctName) = '\0';

    if(!exact && *length < 13)
        vacm_entry->svctNameLen = -1;

    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    for (;;)
    {
        int length_of_oid;
        if (!tfVacmContextTableEntryGet (exact, vacm_entry))
        {
            tm_snmp_free(current);
            tm_snmp_free(vacm_entry);
            break;
        }
        current[11] = (oid) vacm_entry->svctNameLen;
        for (i = 0; i < vacm_entry->svctNameLen; i++)
            current[12 + i] = (oid) vacm_entry->svctName[i];
        length_of_oid = 11 + 1 + vacm_entry->svctNameLen;
        if ((exact && tfCompare (current, length_of_oid, name, *length)
             == 0) ||
            (!exact && tfCompare (current, length_of_oid, name, *length) > 0))
        {
            *length = length_of_oid;
            for (i = 0; i < length_of_oid; i++)
                name[i] = current[i];
            switch (vp->svarMagic)
            {
            case TM_MIB_VACMCONTEXTNAME:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn, vacm_entry->svctName,
                    vacm_entry->svctNameLen);
                *var_len = vacm_entry->svctNameLen;
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            default:
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *) 0;
            }
        }
        if(exact)
        {
            tm_snmp_free(current);
            tm_snmp_free(vacm_entry);
            break;
        }

    }
    return (unsigned char *) 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVacmSecurityToGroupTableEntryGet
*
* PURPOSE
*  Fill vacm_security2group_table struct upon receiving a pointer to 
*  this struct with index specified on input
*
* PARAMETERS:
*  exact(IN)
*    TRUE if exact match is requested
*  y(IN)
*    pointer to vacm_security2group_table struct
*
* RETURNS
*  1 if vacm_security2group_table struct is found, 0 otherwise
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfVacmSecurityToGroupTableEntryGet (int exact,
                                    struct tsSnmpVacmSec2GroupTable *y)
{
    struct tsSnmpVacmSec2GroupTable *tentry;
/***
    unsigned char tindex[TM_SNMP_USR_MAX_SUBOID_LEN],
        aindex[TM_SNMP_USR_MAX_SUBOID_LEN];
***/
    unsigned char *tindex, *aindex;
    int aindex_len, tindex_len;

    tindex = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_USR_MAX_SUBOID_LEN * sizeof(oid));
    if(!tindex)
        return 0;
    aindex = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_USR_MAX_SUBOID_LEN * sizeof(oid));
    if(!aindex)
    {
        tm_snmp_free(tindex);
        return 0;
    }
    aindex[0] = y->svgtModel;
    aindex[1] = y->svgtNameLen;
    if (aindex[1])
        tm_snmp_bcpy (
            (char *) &aindex[2], (char *) y->svgtName, (int) aindex[1]);
    aindex_len = aindex[1] + 2;

    tentry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart->svgtNext;
    if (!tentry)
    {
        tm_snmp_free(tindex);
        tm_snmp_free(aindex);
        return 0;
    }
    while (tentry)
    {
        tindex[0] = tentry->svgtModel;
        tindex[1] = tentry->svgtNameLen;
        if (tindex[1])
            tm_snmp_bcpy ((char *) &tindex[2], (char *) tentry->svgtName,
                       (int) tindex[1]);
        tindex_len = tindex[1] + 2;
        if ((exact && tindex_len == aindex_len &&
             !tm_snmp_memcmp ((char *) aindex, (char *) tindex, tindex_len)) ||
            (!exact && aindex_len <= tindex_len &&
             tm_snmp_memcmp (
                 (char *) aindex, (char *) tindex, tindex_len) < 0))
        {
            y->svgtModel = tentry->svgtModel;
            y->svgtNameLen = tentry->svgtNameLen;
            tm_snmp_bcpy ((char *) y->svgtName, (char *) tentry->svgtName,
                       tentry->svgtNameLen);
            y->svgtGroupNameLen = tentry->svgtGroupNameLen;
            tm_snmp_bcpy (
                (char *) y->svgtGroupName, (char *) tentry->svgtGroupName,
                tentry->svgtGroupNameLen);
            y->svgtStorageType = tentry->svgtStorageType;
            y->svgtStatus = tentry->svgtStatus;
            tm_snmp_free(tindex);
            tm_snmp_free(aindex);
            return 1;
        }
        tentry = tentry->svgtNext;
    }
    tm_snmp_free(tindex);
    tm_snmp_free(aindex);
    return 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfCreateVacmVtfEntry 
*
* PURPOSE
*  Create a new entry in vacmViewTreefamilyTable
*
* PARAMETERS:
*  index(IN)
*    sub-OID containing the entry index 
*  index_length(IN)
*    length of the sub-OID containing the entry index 
*  status(IN)
*    row status for the new entry
*
* RETURNS
*  1 if on success, 0 otherwise
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3

static int
tfCreateVacmVtfEntry (oid * index, int index_length, oid status)
{
    struct tsSnmpVacmViewTreeFamilyTable *vacm_entry, *entry, *temp;
    int i, k;
/**
    oid entry_index[TM_SNMP_MAX_NAME_LEN];
**/
    oid *entry_index;

    if(index[0] < 1 || index[0] > 32)
        return -1;

    entry_index = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!entry_index)
        return 0;

/***
    tm_snmp_log_msg0 ("in tfCreateVacmVtfEntry: index = ");
    for (i = 0; i < index_length; i++)
        tm_snmp_log_msg1 (".%ld", index[i]);
    tm_snmp_log_msg1 (", status = %d\n", status);
***/
    tm_snmp_memset (entry_index, 0, TM_SNMP_MAX_NAME_LEN * sizeof (oid));
    vacm_entry = (struct tsSnmpVacmViewTreeFamilyTable *)
        tm_snmp_malloc (sizeof (struct tsSnmpVacmViewTreeFamilyTable));
    if (!vacm_entry)
    {
        tm_snmp_log_msg0 ("Can't malloc an entry in tsSnmpVacmViewTreeFamilyTable\n");
        tm_snmp_free(entry_index);
        return 0;
    }
    tm_snmp_memset (vacm_entry, 0, sizeof (struct tsSnmpVacmViewTreeFamilyTable));
    vacm_entry->svvtNameLen = (char) index[0];
    for (i = 0; i < (int) index[0]; i++)
        vacm_entry->svvtName[i] = (char) index[1 + i];
    vacm_entry->svvtSubtreeLen = (char) index[1 + i];
    for (k = 0; k < (int) vacm_entry->svvtSubtreeLen; k++)
        vacm_entry->svvtSubtree[k] = (char) index[2 + i + k];
    vacm_entry->svvtMaskLen = 0;
    vacm_entry->svvtType = 1;
    vacm_entry->svvtStorageType = TM_SNMP_STORAGETYPE_NONVOLATILE;
    vacm_entry->svvtStatus = status;
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
              snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    if (!entry->svvtNext)
    {
        tm_snmp_log_msg0 ("No entries\n");
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmViewTreeFamilyEntryStart->svvtNext = vacm_entry;
        tm_snmp_free(entry_index);
        return 1;
    }
    while (entry)
    {
        if(!entry->svvtNext)
		break;
        entry_index[0] = (oid) entry->svvtNext->svvtNameLen;
        for (i = 0; i < (int) entry_index[0]; i++)
            entry_index[1 + i] = (oid) entry->svvtNext->svvtName[i];
        entry_index[1 + i] = (oid) entry->svvtNext->svvtSubtreeLen;
        for (k = 0; k < (int) entry->svvtNext->svvtSubtreeLen; k++)
            entry_index[2 + i + k] = (oid) entry->svvtNext->svvtSubtree[k];
        if (tfCompare
            (index, index_length, entry_index,
             (int) entry_index[0] + 4 + (int) entry_index[1 + i]) < 0)
        {
            temp = entry->svvtNext;
            entry->svvtNext = vacm_entry;
            vacm_entry->svvtNext = temp;
            tm_snmp_free(entry_index);
            return 1;
        }
        entry = entry->svvtNext;
	  if(!entry->svvtNext)
	  {
    		 entry->svvtNext = vacm_entry;
             tm_snmp_free(entry_index);
             return 1;
        }
    }
    tm_snmp_free(entry_index);
    return 0;
}
#endif /** TM_SNMP_AGENT_V3 **/

/************************************************************
*
* FUNCTION: tfCreateVacmAccessEntry 
*
* PURPOSE
*  Create a new entry in vacmAccessTable
*
* PARAMETERS:
*  index(IN)
*    sub-OID containing the entry index 
*  index_length(IN)
*    length of the sub-OID containing the entry index 
*  status(IN)
*    row status for the new entry
*
* RETURNS
*  1 if on success, 0 otherwise
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3

static int
tfCreateVacmAccessEntry (oid * index, int index_length, oid status)
{
    struct tsSnmpVacmAccessTable *vacm_entry, *entry, *temp;
    int i, k;
/**
    oid entry_index[TM_SNMP_MAX_NAME_LEN];
**/
    oid *entry_index;

    entry_index = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!entry_index)
        return 0;

/***
    tm_snmp_log_msg0 ("in tfCreateVacmAccessEntry: index = ");
    for (i = 0; i < index_length; i++)
        tm_snmp_log_msg1 (".%ld", index[i]);
    tm_snmp_log_msg1 (", status = %d\n", status);
***/

    tm_snmp_memset (entry_index, 0, TM_SNMP_MAX_NAME_LEN * sizeof (oid));
    vacm_entry = (struct tsSnmpVacmAccessTable *)
        tm_snmp_malloc (sizeof (struct tsSnmpVacmAccessTable));
    if (!vacm_entry)
    {
        tm_snmp_log_msg0 ("Can't malloc an entry in vacm_access_table\n");
        tm_snmp_free(entry_index);
        return 0;
    }

    tm_snmp_memset (vacm_entry, 0, sizeof (struct tsSnmpVacmAccessTable));
    vacm_entry->svatGroupNameLen = (char) index[0];
    for (i = 0; i < (int) index[0]; i++)
        vacm_entry->svatGroupName[i] = (char) index[1 + i];
    vacm_entry->svatPrefixLen = (char) index[1 + i];

    if(vacm_entry->svatPrefixLen > 32)
    {
        tm_snmp_log_msg0 ("Prefix length > 32\n");
        tm_snmp_free(entry_index);
        return -1;
    }

    for (k = 0; k < (int) vacm_entry->svatPrefixLen; k++)
        vacm_entry->svatPrefix[k] = (char) index[2 + i + k];
    vacm_entry->svatModel = index[2 + i + k];
    vacm_entry->svatLevel = index[3 + i + k];
    vacm_entry->svatReadNameLen = 0;
    vacm_entry->svatWriteNameLen = 0;
    vacm_entry->svatNotifyNameLen = 0;
    vacm_entry->svatStorageType = TM_SNMP_STORAGETYPE_NONVOLATILE;
    vacm_entry->svatStatus = status;
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
              snmpInitTables.snmpVacmAccessEntryStart;
    if (!entry->svatNext)
    {
        tm_snmp_log_msg0 ("No entries\n");
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmAccessEntryStart->svatNext= vacm_entry;
        tm_snmp_free(entry_index);
        return 1;
    }
    while (entry)
    {
        if(!entry->svatNext)
		break;
        entry_index[0] = (oid) entry->svatNext->svatGroupNameLen;
        for (i = 0; i < (int) entry_index[0]; i++)
            entry_index[1 + i] = (oid) entry->svatNext->svatGroupName[i];
        entry_index[1 + i] = (oid) entry->svatNext->svatPrefixLen;
        for (k = 0; k < (int) entry->svatNext->svatPrefixLen; k++)
            entry_index[2 + i + k] = (oid) entry->svatNext->svatPrefix[k];
        entry_index[2 + i + k] = (oid)entry->svatNext->svatModel;
        entry_index[3 + i + k] = (oid)entry->svatNext->svatLevel;
        if (tfCompare
            (index, index_length, entry_index,
             (int) entry_index[0] + 4 + (int) entry_index[1 + i]) < 0)
        {
            temp = entry->svatNext;
            entry->svatNext= vacm_entry;
            vacm_entry->svatNext= temp;
            tm_snmp_free(entry_index);
            return 1;
        }
        entry = entry->svatNext;
	  if(!entry->svatNext)
	  {
    		entry->svatNext= vacm_entry;
            tm_snmp_free(entry_index);
            return 1;
        }
    }

    tm_snmp_free(entry_index);
    return 0;
}
#endif /** TM_SNMP_AGENT_V3 **/

/************************************************************
*
* FUNCTION: tfCreateUsmEntry 
*
* PURPOSE
*  Create a new entry in usmUserTable
*
* PARAMETERS:
*  index(IN)
*    sub-OID containing the entry index 
*  index_length(IN)
*    length of the sub-OID containing the entry index 
*  status(IN)
*    row status for the new entry
*
* RETURNS
*  1 if on success, 0 otherwise
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3

static int
tfCreateUsmEntry (oid * index, int index_length, oid status)
{
    int i, k;
    struct tsSnmpUsmUserTable *user_entry, *entry, *temp;
/**
    oid entry_index[TM_SNMP_MAX_NAME_LEN];
**/
    oid *entry_index;
/***
    oid auth[] = { TM_SNMP_USM_NOAUTH_PROTOCOL };
    oid priv[] = { TM_SNMP_USM_NOPRIV_PROTOCOL };
***/
    entry_index = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!entry_index)
        return 0;
/**************/
    tm_snmp_log_msg0 ("in tfCreateUsmEntry: index = ");
    for (i = 0; i < index_length; i++)
        tm_snmp_log_msg1 (".%ld", index[i]);
    tm_snmp_log_msg1 (", status = %d\n", status);
/***************/

    tm_snmp_memset (entry_index, 0, TM_SNMP_MAX_NAME_LEN * sizeof (oid));
    user_entry = (struct tsSnmpUsmUserTable *)
        tm_snmp_malloc (sizeof (struct tsSnmpUsmUserTable));
    if (!user_entry)
    {
        tm_snmp_log_msg0 ("Can't malloc an entry in usm_user_table\n");
        tm_snmp_free(entry_index);
        return 0;
    }
    tm_snmp_memset (user_entry, 0, sizeof (struct tsSnmpUsmUserTable));
    user_entry->suutEngineIdLen = (char) index[0];
    for (i = 0; i < (int) index[0]; i++)
        user_entry->suutEngineId[i] = (char) index[1 + i];
    user_entry->suutNameLen = (char) index[1 + i];
    for (k = 0; k < (int) user_entry->suutNameLen; k++)
        user_entry->suutName[k] = (char) index[2 + i + k];

/****LGG051402***
    tm_snmp_strcpy(user_entry->suutSecurityName, "SecurityName");
    user_entry->suutSecurityNameLen = tm_snmp_strlen(user_entry->suutSecurityName);
****LGG051402***/

    user_entry->suutAuthKeyChangeLen = 0;
    user_entry->suutOwnAuthKeyChangeLen = 0;
    user_entry->suutAuthProtocolLen = TM_SNMP_USM_PROTOCOLS_LEN/*** * sizeof (oid)***/;
    tm_snmp_memcpy (
        (char *) user_entry->suutAuthProtocol, (char *) auth,
        user_entry->suutAuthProtocolLen * sizeof(oid));
    user_entry->suutPrivKeyChangeLen = 0;
    user_entry->suutOwnPrivKeyChangeLen = 0;
    user_entry->suutPrivProtocolLen = TM_SNMP_USM_PROTOCOLS_LEN/*** * sizeof (oid)***/;
    tm_snmp_memcpy (user_entry->suutPrivProtocol, (char *) priv,
                 user_entry->suutPrivProtocolLen * sizeof(oid));
    user_entry->suutPublicLen = 0;
    user_entry->suutStorageType = TM_SNMP_STORAGETYPE_NONVOLATILE;
    user_entry->suutStatus = status;

/* entry = usm_user_entry_start; */
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart;
    if (!entry->suutNext)
    {
        tm_snmp_log_msg0 ("No entries\n");
/*    usm_user_entry_start->next = user_entry; */
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpUsmUserEntryStart->suutNext = user_entry;
        tm_snmp_free(entry_index);
tm_snmp_log_msg1("CREATED 1st USER LEN %d", user_entry->suutNameLen);
        return 1;
    }
    while (entry)
    {
        if(!entry->suutNext)
            break;
        entry_index[0] = (oid) entry->suutNext->suutEngineIdLen;
        for (i = 0; i < (int) entry_index[0]; i++)
            entry_index[1 + i] = (oid) entry->suutNext->suutEngineId[i];
        entry_index[1 + i] = (oid) entry->suutNext->suutNameLen;
        for (k = 0; k < (int) entry->suutNext->suutNameLen; k++)
            entry_index[2 + i + k] = (oid) entry->suutNext->suutName[k];
        if (tfCompare
            (index, index_length, entry_index,
             (int) entry_index[0] + 2 + (int) entry_index[1 + i]) < 0)
        {
            temp = entry->suutNext;
            entry->suutNext = user_entry;
            user_entry->suutNext = temp;
            tm_snmp_free(entry_index);
tm_snmp_log_msg1("CREATED middle USER LEN %d", user_entry->suutNameLen);
            return 1;
        }
        entry = entry->suutNext;
        if(!entry->suutNext)
        {
            entry->suutNext = user_entry;
            tm_snmp_free(entry_index);
tm_snmp_log_msg1("CREATED last USER LEN %d", user_entry->suutNameLen);
            return 1;
        }
    }
    tm_snmp_free(entry_index);

tm_snmp_log_msg1("CREATED USER LEN %d", user_entry->suutNameLen);
    return 0;
}
#endif /** TM_SNMP_AGENT_V3 **/

/************************************************************
*
* FUNCTION: tfCreateVacmSecToGroupEntry 
*
* PURPOSE
*  Create a new entry in vacmSecurityToGroupTable
*
* PARAMETERS:
*  index(IN)
*    sub-OID containing the entry index 
*  index_length(IN)
*    length of the sub-OID containing the entry index 
*  status(IN)
*    row status for the new entry
*
* RETURNS
*  1 if on success, 0 otherwise
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3

static int
tfCreateVacmSecToGroupEntry (oid * index, int index_length, oid status)
{
    int i;
    struct tsSnmpVacmSec2GroupTable *vacm_entry, *entry, *temp;
/**
    oid entry_index[TM_SNMP_MAX_NAME_LEN];
**/
    oid *entry_index;

/*  tm_snmp_log_msg2("CreateVacmSecToGroup: index[0,1] = %d %d\n", index[0], index[1]); */

    if(index[0] == 0)
        return -1;
    if(index[1] < 1 || index[1] > 32)
        return -1;

    entry_index = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!entry_index)
        return 0;

/**
    tm_snmp_log_msg0 ("in tfCreateVacmSecToGroupEntry: index = ");
    for (i = 0; i < index_length; i++)
        tm_snmp_log_msg1 (".%ld", index[i]);
    tm_snmp_log_msg1 (", status = %d\n", status);
**/

    tm_snmp_memset (entry_index, 0, TM_SNMP_MAX_NAME_LEN * sizeof (oid));
    vacm_entry = (struct tsSnmpVacmSec2GroupTable *)
        tm_snmp_malloc (sizeof (struct tsSnmpVacmSec2GroupTable));
    if (!vacm_entry)
    {
        tm_snmp_log_msg0 (
            "Can't malloc an entry in vacm_security2group_table\n");
        tm_snmp_free(entry_index);
        return 0;
    }
    tm_snmp_memset (vacm_entry, 0, sizeof (struct tsSnmpVacmSec2GroupTable));
    vacm_entry->svgtModel = (char) index[0];
/*    tm_snmp_log_msg1 ( "entry model = %ld\n", (vacm_entry->svgtModel)); */
    vacm_entry->svgtNameLen = (char) index[1];
    for (i = 0; i < (int) index[1]; i++)
        vacm_entry->svgtName[i] = (char) index[2 + i];
    vacm_entry->svgtStorageType = TM_SNMP_STORAGETYPE_NONVOLATILE;
    vacm_entry->svgtStatus = status;

/* entry = vacm_security2group_entry_start; */
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    if (!entry->svgtNext)
    {
        tm_snmp_log_msg0 ("No entries\n");
/*      vacm_security2group_entry_start->next = vacm_entry; */
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmSec2GroupEntryStart->svgtNext = vacm_entry;
        tm_snmp_free(entry_index);
        return 1;
    }
    while (entry)
    {
        if(!entry->svgtNext)
            break;
        entry_index[0] = (oid) entry->svgtNext->svgtModel;
        entry_index[1] = (oid) entry->svgtNext->svgtNameLen;
        for (i = 0; i < (int) entry_index[1]; i++)
            entry_index[2 + i] = (oid) entry->svgtNext->svgtName[i];
        if (tfCompare
            (index, index_length, entry_index, (int) entry_index[1] + 2) < 0)
        {
            temp = entry->svgtNext;
            entry->svgtNext = vacm_entry;
            vacm_entry->svgtNext = temp;
            tm_snmp_free(entry_index);
            return 1;
        }
        entry = entry->svgtNext;
        if(!entry->svgtNext)
        {
            entry->svgtNext = vacm_entry;
            tm_snmp_free(entry_index);
            return 1;
        }
    }
    tm_snmp_free(entry_index);
    return 0;
}
#endif /** TM_SNMP_AGENT_V3 **/


/************************************************************
*
* FUNCTION: tfDeleteVacmSecToGroupEntry 
*
* PURPOSE
*  Delete an entry in vacmSecurityToGroupTable
*
* PARAMETERS:
*  index(IN)
*    sub-OID containing the entry index 
*  index_length(IN)
*    length of the sub-OID containing the entry index 
*
* RETURNS
*  SNMP_ERR_NOERROR on success, TM_SNMP_ERR_RESOURCEUNAVAILABLE otherwise
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3
static int
tfDeleteVacmSecToGroupEntry (oid *index, int index_length)
{
    int i;
/**
    oid entry_index[MAX_OID_LEN];
**/
    oid *entry_index;
    struct tsSnmpVacmSec2GroupTable *entry, *prior;

    entry_index = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!entry_index)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;


    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart->svgtNext;
    prior = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    if (!entry)
    {
        tm_snmp_free(entry_index);
        return TM_SNMP_ERR_NOERROR;
    }
    while (entry)
    {
        entry_index[0] = (oid) entry->svgtModel;
        entry_index[1] = (oid) entry->svgtNameLen;
        for (i = 0; i < (int) entry_index[1]; i++)
            entry_index[2 + i] = (oid) entry->svgtName[i];
        if (tfCompare
            (index, index_length, entry_index, (int) entry_index[1] + 2) == 0)
        {
            prior->svgtNext = entry->svgtNext;
            tm_snmp_free(entry);
            return TM_SNMP_ERR_NOERROR;
        }
        entry = entry->svgtNext;
        prior = prior->svgtNext;
    }
    tm_snmp_free(entry_index);
    return TM_SNMP_ERR_NOERROR;
}
#endif /** TM_SNMP_AGENT_V3 **/

/************************************************************
*
* FUNCTION: tfDeleteVacmAccessEntry 
*
* PURPOSE
*  Delete an entry in vacmAccessTable
*
* PARAMETERS:
*  index(IN)
*    sub-OID containing the entry index 
*  index_length(IN)
*    length of the sub-OID containing the entry index 
*
* RETURNS
*  SNMP_ERR_NOERROR on success, TM_SNMP_ERR_RESOURCEUNAVAILABLE otherwise
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3
static int
tfDeleteVacmAccessEntry (oid *index, int index_length)
{
    int i, k;
/**
    oid entry_index[MAX_OID_LEN];
**/
    oid *entry_index;
    struct tsSnmpVacmAccessTable *entry, *prior;

    entry_index = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!entry_index)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;


    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart->svatNext;
    prior = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart;
    if (!entry)
    {
        tm_snmp_free(entry_index);
        return TM_SNMP_ERR_NOERROR;
    }
    while (entry)
    {
        entry_index[0] = (oid) entry->svatGroupNameLen;
        for (i = 0; i < (int) entry_index[0]; i++)
            entry_index[1 + i] = (oid) entry->svatGroupName[i];
        entry_index[1 + i] = (oid) entry->svatPrefixLen;
        for (k = 0; k < (int) entry->svatPrefixLen; k++)
            entry_index[2 + i + k] = (oid) entry->svatPrefix[k];
        entry_index[2 + i + k] = (oid)entry->svatModel;
        entry_index[3 + i + k] = (oid)entry->svatLevel;
        if (tfCompare
            (index, index_length, entry_index,
            (int) entry_index[0] + 4 + (int) entry_index[1 + i]) == 0)
        {
            prior->svatNext = entry->svatNext;
            tm_snmp_free(entry);
            tm_snmp_free(entry_index);
            return TM_SNMP_ERR_NOERROR;
        }
        entry = entry->svatNext;
        prior = prior->svatNext;
    }
    tm_snmp_free(entry_index);
    return TM_SNMP_ERR_NOERROR;
}
#endif /** TM_SNMP_AGENT_V3 **/

/************************************************************
*
* FUNCTION: tfDeleteVacmVtfEntry 
*
* PURPOSE
*  Delete an entry in vacmViewTreefamilyTable
*
* PARAMETERS:
*  index(IN)
*    sub-OID containing the entry index 
*  index_length(IN)
*    length of the sub-OID containing the entry index 
*
* RETURNS
*  SNMP_ERR_NOERROR on success, TM_SNMP_ERR_RESOURCEUNAVAILABLE otherwise
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3
static int
tfDeleteVacmVtfEntry (oid *index, int index_length)
{
    int i, k;
/**
    oid entry_index[MAX_OID_LEN];
**/
    oid *entry_index;
    struct tsSnmpVacmViewTreeFamilyTable *entry, *prior;

    entry_index = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!entry_index)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;


    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart->svvtNext;
    prior = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    if (!entry)
    {
        tm_snmp_free(entry_index);
        return TM_SNMP_ERR_NOERROR;
    }
    while (entry)
    {
        entry_index[0] = (oid) entry->svvtNameLen;
        for (i = 0; i < (int) entry_index[0]; i++)
            entry_index[1 + i] = (oid) entry->svvtName[i];
        entry_index[1 + i] = (oid) entry->svvtSubtreeLen;
        for (k = 0; k < (int) entry->svvtSubtreeLen; k++)
            entry_index[2 + i + k] = (oid) entry->svvtSubtree[k];
        if (tfCompare
            (index, index_length, entry_index,
            (int) entry_index[0] + 4 + (int) entry_index[1 + i]) == 0)
        {
            prior->svvtNext = entry->svvtNext;
            tm_snmp_free(entry);
            tm_snmp_free(entry_index);
            return TM_SNMP_ERR_NOERROR;
        }
        entry = entry->svvtNext;
        prior = prior->svvtNext;
    }
    tm_snmp_free(entry_index);
    return TM_SNMP_ERR_NOERROR;
}
#endif /** TM_SNMP_AGENT_V3 **/

/************************************************************
*
* FUNCTION: tfDeleteUsmEntry 
*
* PURPOSE
*  Delete an entry in usmUserTable
*
* PARAMETERS:
*  index(IN)
*    sub-OID containing the entry index 
*  index_length(IN)
*    length of the sub-OID containing the entry index 
*
* RETURNS
*  SNMP_ERR_NOERROR
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3
static int
tfDeleteUsmEntry (oid *index, int index_length)
{
    int i, k;
/**
    oid entry_index[MAX_OID_LEN];
***/
    oid *entry_index;
    struct tsSnmpUsmUserTable *entry, *prior;

    entry_index = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!entry_index)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart->suutNext;
    prior = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart;
    if (!entry)
    {
        tm_snmp_free(entry_index);
        return TM_SNMP_ERR_NOERROR;
    }
    while (entry)
    {
        entry_index[0] = (oid) entry->suutEngineIdLen;
        for (i = 0; i < (int) entry_index[0]; i++)
            entry_index[1 + i] = (oid) entry->suutEngineId[i];
        entry_index[1 + i] = (oid) entry->suutNameLen;
        for (k = 0; k < (int) entry->suutNameLen; k++)
            entry_index[2 + i + k] = (oid) entry->suutName[k];
        if (tfCompare
            (index, index_length, entry_index,
            (int) entry_index[0] + 2 + (int) entry_index[1 + i]) == 0)
            {
                prior->suutNext = entry->suutNext;
                tm_snmp_free(entry);
                tm_snmp_free(entry_index);
                return TM_SNMP_ERR_NOERROR;
            }
        entry = entry->suutNext;
        prior = prior->suutNext;
    }
    tm_snmp_free(entry_index);
    return TM_SNMP_ERR_NOERROR;
}
#endif /** TM_SNMP_AGENT_V3 **/


/************************************************************
*
* FUNCTION: tfVarVacmSecToGroup
*
* PURPOSE
*  Obtain vacmSecurityToGroupTable variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/


#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarVacmSecToGroup (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name,
                          int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
    int i;
/**
    oid current[TM_SNMP_MAX_NAME_LEN];
    struct tsSnmpVacmSec2GroupTable vacm_entry;
**/
    oid *current;
    struct tsSnmpVacmSec2GroupTable *vacm_entry;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return (unsigned char *) 0;
    vacm_entry = (struct tsSnmpVacmSec2GroupTable *)
        tm_snmp_malloc(sizeof(struct tsSnmpVacmSec2GroupTable));
    if(!vacm_entry)
    {
        tm_snmp_free(current);
        return (unsigned char *) 0;
    }

/*    tm_snmp_log_msg0 ("Entering tfVarVacmSecToGroup\n"); */
    tm_snmp_bcpy ((char *) current, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));

/**	NW: getnext will fail if both indices (model and name) = 0	**/

    vacm_entry->svgtModel = exact ? (char) name[11] : 0;
    vacm_entry->svgtNameLen = exact ? (char) name[12] : 0;
    if (exact)
        for (i = 0; i < (int) name[12]; i++)
        {
            vacm_entry->svgtName[i] = (char) name[12 + 1 + i];
/* this is a very weak test */
            if (!tm_snmp_isprint (vacm_entry->svgtName[i]))
            {
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *) 0;
            }
        }
    else
        *vacm_entry->svgtName = '\0';
    *write_method = tfSetVacmS2gEntry;
    *create_method = tfCreateVacmSecToGroupEntry;
    *delete_method = tfDeleteVacmSecToGroupEntry;
    for (;;)
    {

        int length_of_oid;
        if (!tfVacmSecurityToGroupTableEntryGet (exact, vacm_entry))
        {
            tm_snmp_free(current);
            tm_snmp_free(vacm_entry);
            break; 
        }

        current[11] = (oid) vacm_entry->svgtModel;
        current[12] = (oid) vacm_entry->svgtNameLen;
        for (i = 0; i < vacm_entry->svgtNameLen; i++)
            current[13 + i] = (oid) vacm_entry->svgtName[i];
        length_of_oid = 12 + 1 + vacm_entry->svgtNameLen;

        if ((exact && tfCompare (current, length_of_oid, name, *length)
             == 0) ||
            (!exact && tfCompare (current, length_of_oid, name, *length) > 0))
        {
            *length = length_of_oid;
            for (i = 0; i < length_of_oid; i++)
                name[i] = current[i];
/*        *write_method = tfSetVacmS2gEntry; */
            switch (vp->svarMagic)
            {
            case TM_MIB_VACMS2GGROUPNAME:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn, vacm_entry->svgtGroupName,
                    vacm_entry->svgtGroupNameLen);
                *var_len = vacm_entry->svgtGroupNameLen;
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_VACMS2GSTORAGETYPE:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = vacm_entry->svgtStorageType;
                *var_len = sizeof (long);
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_VACMS2GSTATUS:
                if(vacm_entry->svgtStatus == TM_SNMP_ROWSTATUS_CREATEANDWAIT &&
                    vacm_entry->svgtGroupNameLen)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_NOTINSERVICE;
                else


                if(vacm_entry->svgtStatus == TM_SNMP_ROWSTATUS_CREATEANDWAIT)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_NOTREADY;
/**                    = TM_SNMP_ROWSTATUS_NOTINSERVICE;**/
                else if(vacm_entry->svgtStatus == TM_SNMP_ROWSTATUS_CREATEANDGO)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_ACTIVE;
                else
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = vacm_entry->svgtStatus;
/**
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = vacm_entry.svgtStatus;
**/
                *var_len = sizeof (long);
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            default:
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *) 0;
            }
        }
        if(exact)
            {
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *) 0;
            }

    }

    return (unsigned char *) 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVacmAccessTableEntryGet
*
* PURPOSE
*  Fill vacm_access_table struct upon receiving a pointer to 
*  this struct with index specified on input
*
* PARAMETERS:
*  exact(IN)
*    TRUE if exact match is requested
*  y(IN)
*    pointer to vacm_access_table struct
*
* RETURNS
*  1 if vacm_access_table struct is found, 0 otherwise
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfVacmAccessTableEntryGet (int exact, struct tsSnmpVacmAccessTable *y)
{
    struct tsSnmpVacmAccessTable *tentry;
/**
    unsigned char tindex[TM_SNMP_USR_MAX_SUBOID_LEN],
        aindex[TM_SNMP_USR_MAX_SUBOID_LEN];
**/
    unsigned char *tindex, *aindex;
    int aindex_len, tindex_len;

    tindex = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_USR_MAX_SUBOID_LEN * sizeof(char));
    if(!tindex)
        return 0;
    aindex = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_USR_MAX_SUBOID_LEN * sizeof(char));
    if(!aindex)
    {
        tm_snmp_free(tindex);
        return 0;
    }
    aindex[0] = y->svatGroupNameLen;
    if (aindex[0])
        tm_snmp_bcpy ((char *) &aindex[1], (char *) y->svatGroupName,
                   (int) aindex[0]);
    aindex[aindex[0] + 1] = y->svatPrefixLen;
    if (aindex[aindex[0] + 1])
        tm_snmp_bcpy ((char *) &aindex[aindex[0] + 2], (char *) y->svatPrefix,
                   (int) aindex[aindex[0] + 1]);
    aindex[aindex[0] + aindex[aindex[0] + 1] + 2] = y->svatModel;
    aindex[aindex[0] + aindex[aindex[0] + 1] + 3] = y->svatLevel;
    aindex_len = aindex[0] + aindex[aindex[0] + 1] + 4;

/* tentry = vacm_access_entry_start->next; */
    tentry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart->svatNext;
    if (!tentry)
    {
        tm_snmp_free(tindex);
        tm_snmp_free(aindex);
        return 0;
    }

    while (tentry)
    {
        tindex[0] = tentry->svatGroupNameLen;
        if (tindex[0])
            tm_snmp_bcpy ((char *) &tindex[1], (char *) tentry->svatGroupName,
                       (int) tindex[0]);
        tindex[tindex[0] + 1] = tentry->svatPrefixLen;
        if (tindex[tindex[0] + 1])
            tm_snmp_bcpy (
                (char *) &tindex[tindex[0] + 2],
                (char *) tentry->svatPrefix, (int) tindex[tindex[0] + 1]);
        tindex[tindex[0] + tindex[tindex[0] + 1] + 2] = tentry->svatModel;
        tindex[tindex[0] + tindex[tindex[0] + 1] + 3] = tentry->svatLevel;
        tindex_len = tindex[0] + tindex[tindex[0] + 1] + 4;
/**********
{
int s;
tm_snmp_log_msg2(
"model = %d %d\n", (tentry->model),
(y->model));
tm_snmp_log_msg0("aindex = ");
for(s = 0; s < aindex_len; s++)
tm_snmp_log_msg1(".%d", aindex[s]);
tm_snmp_log_msg0("\ntindex = ");
for(s = 0; s < tindex_len; s++)
tm_snmp_log_msg1(".%d", tindex[s]);
tm_snmp_log_msg0("\n");
}
*********/

        if ((exact && tindex_len == aindex_len &&
             !tm_snmp_memcmp ((char *) aindex, (char *) tindex, tindex_len)) ||
            (!exact && aindex_len <= tindex_len &&
             tm_snmp_memcmp (
                 (char *) aindex, (char *) tindex, tindex_len) < 0))
        {
            y->svatGroupNameLen = tentry->svatGroupNameLen;
            tm_snmp_bcpy (
                (char *) y->svatGroupName, (char *) tentry->svatGroupName,
                tentry->svatGroupNameLen);
            y->svatPrefixLen = tentry->svatPrefixLen;
            tm_snmp_bcpy ((char *) y->svatPrefix, (char *) tentry->svatPrefix,
                       tentry->svatPrefixLen);
            y->svatModel = tentry->svatModel;
            y->svatLevel = tentry->svatLevel;
            y->svatMatch = tentry->svatMatch;
            y->svatReadNameLen = tentry->svatReadNameLen;
            tm_snmp_bcpy (
                (char *) y->svatReadName, (char *) tentry->svatReadName,
                tentry->svatReadNameLen);
            y->svatWriteNameLen = tentry->svatWriteNameLen;
            tm_snmp_bcpy (
                (char *) y->svatWriteName, (char *) tentry->svatWriteName,
                tentry->svatWriteNameLen);
            y->svatNotifyNameLen = tentry->svatNotifyNameLen;
            tm_snmp_bcpy (
                (char *) y->svatNotifyName, (char *) tentry->svatNotifyName,
                tentry->svatNotifyNameLen);
            y->svatStorageType = tentry->svatStorageType;
            y->svatStatus = tentry->svatStatus;
            tm_snmp_free(tindex);
            tm_snmp_free(aindex);
            return 1;
        }
        tentry = tentry->svatNext;
    }
    tm_snmp_free(tindex);
    tm_snmp_free(aindex);
    return 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVarVacmAccess
*
* PURPOSE
*  Obtain vacmAccessTable variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/


#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarVacmAccess (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name, int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
    int i;
/**
    oid current[TM_SNMP_MAX_NAME_LEN];
    struct tsSnmpVacmAccessTable vacm_entry;
**/
    oid *current;
    struct tsSnmpVacmAccessTable *vacm_entry;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return (unsigned char *) 0;
    vacm_entry = (struct tsSnmpVacmAccessTable *)
        tm_snmp_malloc(sizeof(struct tsSnmpVacmAccessTable));
    if(!vacm_entry)
    {
        tm_snmp_free(current);
        return (unsigned char *) 0;
    }

    tm_snmp_bcpy ((char *) current, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));

    vacm_entry->svatGroupNameLen = exact ? (char) name[11] : 0;
    if (exact)
        for (i = 0; i < (int) name[11]; i++)
            vacm_entry->svatGroupName[i] = (char) name[11 + 1 + i];
    else
        *vacm_entry->svatGroupName = '\0';
    vacm_entry->svatPrefixLen = exact ? (char) name[11 + 1 + name[11]] : 0;
    if (exact)
        for (i = 0; i < (int) name[11 + 1 + name[11]]; i++)
            vacm_entry->svatPrefix[i] = (char) name[11 + 2 + name[11] + i];
    else
        *vacm_entry->svatPrefix = '\0';
    vacm_entry->svatModel =
        exact ? (char) name[11 + 2 + name[11] + name[11 + 1 + name[11]]] : 0;
    vacm_entry->svatLevel =
        exact ? (char) name[11 + 2 + name[11] + name[11 + 1 + name[11]] +
                            1] : 0;
    *write_method = tfSetVacmAccessEntry;
    *create_method = tfCreateVacmAccessEntry;
    *delete_method = tfDeleteVacmAccessEntry;
    for (;;)
    {
        int length_of_oid;

        if (!tfVacmAccessTableEntryGet (exact, vacm_entry))
        {
            tm_snmp_free(current);
            tm_snmp_free(vacm_entry);
            break;
        }

        current[11] = (oid) vacm_entry->svatGroupNameLen;
        if (current[11])
            for (i = 0; i < (int) current[11]; i++)
                current[11 + 1 + i] = (oid) vacm_entry->svatGroupName[i];
        current[11 + 1 + current[11]] = (oid) vacm_entry->svatPrefixLen;
        if (current[11 + 1 + current[11]])
            for (i = 0; i < (int) current[11 + 1 + current[11]]; i++)
                current[11 + 2 + current[11] + i] = vacm_entry->svatPrefix[i];
        current[11 + 2 + current[11] + current[11 + 1 + current[11]]] =
            vacm_entry->svatModel;
        current[11 + 2 + current[11] + current[11 + 1 + current[11]] + 1] =
            vacm_entry->svatLevel;
        length_of_oid = 11 + 4 + vacm_entry->svatGroupNameLen +
            vacm_entry->svatPrefixLen;
/**********
{
int s;
tm_snmp_log_msg0("name = ");
for(s = 0; s < *length; s++)
tm_snmp_log_msg1(".%d", name[s]);
tm_snmp_log_msg0("\ncurrent = ");
for(s = 0; s < length_of_oid; s++)
tm_snmp_log_msg1(".%d", current[s]);
tm_snmp_log_msg0("\n");
}
*********/
        if ((exact && tfCompare (current, length_of_oid, name, *length)
             == 0) ||
            (!exact && tfCompare (current, length_of_oid, name, *length) > 0))
        {
            *length = length_of_oid;
            for (i = 0; i < length_of_oid; i++)
                name[i] = current[i];
/*        *write_method = tfSetVacmAccessEntry; */
            switch (vp->svarMagic)
            {
            case TM_MIB_VACMACCCONTEXTMATCH:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = vacm_entry->svatMatch;
                *var_len = sizeof (long);
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_VACMACCREADVIEWNAME:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn, vacm_entry->svatReadName,
                    vacm_entry->svatReadNameLen);
                *var_len = vacm_entry->svatReadNameLen;
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_VACMACCWRITEVIEWNAME:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn, vacm_entry->svatWriteName,
                    vacm_entry->svatWriteNameLen);
                *var_len = vacm_entry->svatWriteNameLen;
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_VACMACCNOTFVIEWNAME:
                tm_snmp_strncpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn, vacm_entry->svatNotifyName,
                    vacm_entry->svatNotifyNameLen);
                *var_len = vacm_entry->svatNotifyNameLen;
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_VACMACCSTORAGETYPE:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = vacm_entry->svatStorageType;
                *var_len = sizeof (long);
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_VACMACCSTATUS:
                if(vacm_entry->svatStatus == TM_SNMP_ROWSTATUS_CREATEANDWAIT)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_NOTINSERVICE;
                else if(vacm_entry->svatStatus == TM_SNMP_ROWSTATUS_CREATEANDGO)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_ACTIVE;
                else
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = vacm_entry->svatStatus;
/**
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = vacm_entry.svatStatus;
**/
                *var_len = sizeof (long);
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            default:
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *) 0;
            }
        }
        if(exact)
        {
            tm_snmp_free(current);
            tm_snmp_free(vacm_entry);
            break;
        }

    }

    return (unsigned char *) 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVarVacmLock
*
* PURPOSE
*  Obtain vacmViewSpinLock variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/


#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarVacmLock (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name, int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tfSetVacmSpinlock;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    switch (vp->svarMagic)
    {
    case TM_MIB_VACMVIEWSPINLOCK:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpVacmSpinLock.svslViewSpinLock;
        return (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    default:
        return (unsigned char *) 0;
    }
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfBuildFamilyIndex
*
* PURPOSE
*  Build an index for vacm_viewtreefamily_table
*
* PARAMETERS:
*  index(OUT)
*    index for usm_user_table
*  entry(IN)
*    pointer to usm_user_table struct
*
* RETURNS
*  Index length
*
*************************************************************/


#ifdef TM_SNMP_AGENT_V3
static int
tfBuildFamilyIndex (unsigned char *index,
                    struct tsSnmpVacmViewTreeFamilyTable *entry)
{
    int i;

    index[0] = (unsigned char) entry->svvtNameLen;
    if (index[0])
        tm_snmp_bcpy (
            (char *) &index[1], (char *) entry->svvtName, (int) index[0]);
    index[1 + index[0]] = (unsigned char) entry->svvtSubtreeLen;
    if (index[1 + index[0]])
        for(i = 0; i < (int) index[1 + index[0]]; i++)
            index[2 + index[0] + i] = entry->svvtSubtree[i];
/****
        tm_snmp_bcpy (
            (char *) &index[2 + index[0]], (char *) entry->svvtSubtree,
            (int) index[1 + index[0]]);
****/
    return index[0] + index[1 + index[0]] + 2;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfViewTreefamilyTableEntryGet
*
* PURPOSE
*  Fill vacm_viewtreefamily_table struct upon receiving a pointer to 
*  this struct with index specified on input
*
* PARAMETERS:
*  exact(IN)
*    TRUE if exact match is requested
*  y(IN)
*    pointer to vacm_viewtreefamily_table struct
*
* RETURNS
*  1 if vacm_viewtreefamily_table struct is found, 0 otherwise
*
*************************************************************/


#ifdef TM_SNMP_AGENT_V3
static int
tfViewTreefamilyTableEntryGet (
    int exact, struct tsSnmpVacmViewTreeFamilyTable *y)
{
    struct tsSnmpVacmViewTreeFamilyTable *tentry;
/***
    unsigned char tindex[TM_SNMP_USR_MAX_SUBOID_LEN],
        aindex[TM_SNMP_USR_MAX_SUBOID_LEN];
***/
    unsigned char *tindex, *aindex;
    int aindex_len, tindex_len;

    tindex = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_USR_MAX_SUBOID_LEN * sizeof(char));
    if(!tindex)
        return 0;
    aindex = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_USR_MAX_SUBOID_LEN * sizeof(char));
    if(!aindex)
    {
        tm_snmp_free(tindex);
        return 0;
    }

    aindex_len = tfBuildFamilyIndex (aindex, y);
/* tentry = vacm_viewtreefamily_entry_start->next; */
    tentry =
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart->svvtNext;
    if (!tentry)
    {
        tm_snmp_free(tindex);
        tm_snmp_free(aindex);
        return 0;
    }
    while (tentry)
    {
        tindex_len = tfBuildFamilyIndex (tindex, tentry);
        if ((exact && tindex_len == aindex_len &&
             !tm_snmp_memcmp ((char *) aindex, (char *) tindex, tindex_len)) ||
            (!exact && aindex_len <= tindex_len &&
             tm_snmp_memcmp ((char *) aindex, (char *) tindex, tindex_len)
             < 0))
        {
            y->svvtNameLen = tentry->svvtNameLen;
            tm_snmp_bcpy ((char *) y->svvtName, (char *) tentry->svvtName,
                       tentry->svvtNameLen);
            y->svvtSubtreeLen = tentry->svvtSubtreeLen;
            tm_snmp_bcpy (
                (char *) y->svvtSubtree, (char *) tentry->svvtSubtree,
                tentry->svvtSubtreeLen * sizeof (oid));
            y->svvtMaskLen = tentry->svvtMaskLen;
            tm_snmp_bcpy ((char *) y->svvtMask, (char *) tentry->svvtMask,
                       tentry->svvtMaskLen);
            y->svvtType = tentry->svvtType;
            y->svvtStorageType = tentry->svvtStorageType;
            y->svvtStatus = tentry->svvtStatus;
            tm_snmp_free(tindex);
            tm_snmp_free(aindex);
            return 1;
        }
        tentry = tentry->svvtNext;
    }
    tm_snmp_free(tindex);
    tm_snmp_free(aindex);
    return 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVarVacmViewTreeFamily
*
* PURPOSE
*  Obtain vacmViewTreeFamilyTable variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarVacmViewTreeFamily (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name,
                          int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
    int i;
/**
    oid current[TM_SNMP_MAX_NAME_LEN];
    struct tsSnmpVacmViewTreeFamilyTable vacm_entry;
**/
    oid *current;
    struct tsSnmpVacmViewTreeFamilyTable *vacm_entry;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return 0;
    vacm_entry= (struct tsSnmpVacmViewTreeFamilyTable *)
        tm_snmp_malloc(sizeof(struct tsSnmpVacmViewTreeFamilyTable));
    if(!vacm_entry)
    {
        tm_snmp_free(current);
        return 0;
    }

    tm_snmp_bcpy (
        (char *) current, (char *) vp->svarName,
        (int) vp->svarNameLen * sizeof (oid));

/**	NW: getnext will fail if both indices (engine_id and name) = 0	**/

    vacm_entry->svvtNameLen = exact ? (char) name[12] : 0;
    if (exact)
        for (i = 0; i < (int) name[12]; i++)
            vacm_entry->svvtName[i] = (char) name[13 + i];
    else
        *vacm_entry->svvtName = '\0';
    vacm_entry->svvtSubtreeLen = exact ? name[12 + 1 + (int) name[12]] : 0;
    if (exact)
        for (i = 0; i < (int) name[12 + 1 + (int) name[12]]; i++)
            vacm_entry->svvtSubtree[i] = name[12 + 1 + (int) name[12] + i + 1];
    else
        *vacm_entry->svvtSubtree = '\0';

    *write_method = tfSetVacmVtfEntry;
    *create_method = tfCreateVacmVtfEntry;
    *delete_method = tfDeleteVacmVtfEntry;
    for (;;)
    {
        int length_of_oid;
        if (!tfViewTreefamilyTableEntryGet (exact, vacm_entry))
        {
            tm_snmp_free(current);
            tm_snmp_free(vacm_entry);
            break;
        }
        current[12] = (oid) vacm_entry->svvtNameLen;
        for (i = 0; i < vacm_entry->svvtNameLen; i++)
            current[13 + i] = (oid) vacm_entry->svvtName[i];
        current[12 + 1 + vacm_entry->svvtNameLen] =
            (oid) vacm_entry->svvtSubtreeLen;
        for (i = 0; i < vacm_entry->svvtSubtreeLen; i++)
            current[14 + i + vacm_entry->svvtNameLen] =
                vacm_entry->svvtSubtree[i];
        length_of_oid = 12 + 1 + vacm_entry->svvtNameLen +
            1 + vacm_entry->svvtSubtreeLen;
        if ((exact && tfCompare (current, length_of_oid, name, *length)
             == 0) ||
            (!exact && tfCompare (current, length_of_oid, name, *length) > 0))
        {
            *length = length_of_oid;
            for (i = 0; i < length_of_oid; i++)
                name[i] = current[i];
            switch (vp->svarMagic)
            {
            case TM_MIB_VACMVIEWFAMILYMASK:
                tm_snmp_bcpy (
                    (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    (char *) vacm_entry->svvtMask,
                    vacm_entry->svvtMaskLen);
                *var_len = vacm_entry->svvtMaskLen;
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn;
            case TM_MIB_VACMVIEWFAMILYTYPE:
                *var_len = sizeof(long);
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = vacm_entry->svvtType;
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_VACMVFSTORAGETYPE:
                *var_len = sizeof(long);
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = vacm_entry->svvtStorageType;
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_VACMVFSTATUS:
                *var_len = sizeof(long);
                if(vacm_entry->svvtStatus == TM_SNMP_ROWSTATUS_CREATEANDWAIT)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_NOTINSERVICE;
                else if(vacm_entry->svvtStatus == TM_SNMP_ROWSTATUS_CREATEANDGO)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = TM_SNMP_ROWSTATUS_ACTIVE;
                else
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = vacm_entry->svvtStatus;
/***
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = vacm_entry.svvtStatus;
***/
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            default:
                tm_snmp_free(current);
                tm_snmp_free(vacm_entry);
                return (unsigned char *) 0;
            }
        }
        if(exact)
        {
            tm_snmp_free(current);
            tm_snmp_free(vacm_entry);
            break;
        }

    }

    return (unsigned char *) 0;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfVarEngine
*
* PURPOSE
*  Obtain engine group variables
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in the 'variable' tree
*  name(IN/OUT)
*    input name requested, output name found
*  length(IN/OUT)
*    length of input and output strings
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*  write_method(OUT)
*    pointer to function called to set variable
*  create_method(OUT)
*    pointer to function called to create variable
*  delete_method(OUT)
*    pointer to function called to delete variable
*
* RETURNS
*  Pointer to the variable value if found, 0 otherwise
*
*************************************************************/


#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarEngine (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    switch (vp->svarMagic)
    {
    case TM_MIB_SNMPENGINEID:
        tm_snmp_bcpy (
            (char *)  ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpBufReturn,
            (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedId,
            TM_SNMP_ENGINEID_LEN);
        *var_len = TM_SNMP_ENGINEID_LEN;
        return (unsigned char *)
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpBufReturn;
    case TM_MIB_SNMPENGINEBOOTS:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedBoots;
        return (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_SNMPENGINETIME:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedTime;
        return (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    case TM_MIB_SNMPENGINEMAXMSGSIZE:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedMaxMsgSize;
        return (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    default:
        return (unsigned char *) 0;
    }
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfSetVacmS2gEntry
*
* PURPOSE
*  modify the row instance in vacmSecurityToGroupTable
*
* PARAMETERS:
*  action(IN)
*    pass number flag
*  var_val(IN)
*    pointer to the value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of *var_val
*  name(IN)
*    variable's oid
*  name_len(IN)
*    variable's oid length
*
* RETURNS
*  One of #define'd SNMP errors (including SNMP_ERR_NOERROR)
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfSetVacmS2gEntry (
    int action, unsigned char *var_val,
    unsigned char var_val_type, int var_val_len, oid * name,
    int name_len)
{
    int err;
    int size;
/**
    unsigned char buf[MAX_STRING_LEN];
**/
    unsigned char *buf;
    long intp;

    unsigned char *statP;
    oid *storage;
    int n;
    unsigned char type = 0, isdef = 0;
    int slen = 0, nosuch = 0;
    unsigned short acl = 0;

    int (*write_method)(int action, unsigned char *var_val , unsigned char var_val_type, 
         int var_val_len, oid *name , int length);
    int (*create_method)(oid *index , int ind_len, oid stat);
    int (*delete_method)(oid *index , int ind_len);
    int stortype;

    buf = (unsigned char *)tm_snmp_malloc(MAX_STRING_LEN * sizeof(char));
    if(!buf)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    storage = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!storage)
    {
        tm_snmp_free(buf);
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    }
    tm_snmp_memset(storage, 0, TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    tm_snmp_memcpy(storage, name, name_len * sizeof(oid));

    if (action == TM_SNMP_COMMIT)
    {
        storage[10] = 4;
        statP = tfGetStatPtr(storage, &name_len, &type, &slen, &acl, &isdef, 1, &write_method, 
            &create_method, &delete_method, &nosuch);
        tm_snmp_memcpy(&stortype, statP, sizeof(int));
    }
    switch (name[10])
    {
    case 3:
        size = sizeof (buf);
        err = tfProcessString (var_val, &var_val_len, &var_val_type,
            buf, 32, &size, TM_SNMP_ASCII_STRING);
        if(err != TM_SNMP_ERR_NOERROR)
        {
            tm_snmp_free(buf);
            tm_snmp_free(storage);
           	return err;
	  }
        if(size < 1 || size > 32)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return TM_SNMP_ERR_WRONGLENGTH;
	  }

        if (action == TM_SNMP_COMMIT)
	      if(stortype == 5)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return TM_SNMP_ERR_WRONGVALUE;
	  }
        if(size < 1 || size > 32)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return TM_SNMP_ERR_WRONGVALUE;
	  }
        break;
    case 4:
        if ((err = tfProcessInt (var_val, &var_val_len, &var_val_type,
                                 &intp)) != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(buf);
		tm_snmp_free(storage);
            return err;
	  }
        if (action == TM_SNMP_COMMIT)
	      if((stortype == 5 && intp != 5) || (stortype == 4 && intp != 4))
	  {
            tm_snmp_free(buf);
		tm_snmp_free(storage);
        	return TM_SNMP_ERR_WRONGVALUE;
	  }
        if (action == TM_SNMP_COMMIT)
 	      if((stortype == 1 || stortype == 2 || stortype == 3) && (intp == 4 || intp == 5))
	  {
            tm_snmp_free(buf);
		tm_snmp_free(storage);
        	return TM_SNMP_ERR_WRONGVALUE;
	  }

        if (intp < 1 || intp > 5)
	  {
            tm_snmp_free(buf);
		tm_snmp_free(storage);
            return TM_SNMP_ERR_WRONGVALUE;
	  }
        break;
    case 5:
        if ((err = tfProcessInt (var_val, &var_val_len, &var_val_type,
                                 &intp)) != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(buf);
		tm_snmp_free(storage);
            return err;
	  }
        if (action == TM_SNMP_COMMIT)
	      if((stortype == 4 || stortype == 5) && intp == TM_SNMP_ROWSTATUS_DESTROY)
	  {
            tm_snmp_free(buf);
		tm_snmp_free(storage);
        	return TM_SNMP_ERR_WRONGVALUE;
	  }

        if (intp != TM_SNMP_ROWSTATUS_ACTIVE
            && intp != TM_SNMP_ROWSTATUS_NOTINSERVICE
            && intp != TM_SNMP_ROWSTATUS_CREATEANDGO
            && intp != TM_SNMP_ROWSTATUS_CREATEANDWAIT 
            && intp != TM_SNMP_ROWSTATUS_DESTROY)
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
                return TM_SNMP_ERR_WRONGVALUE;
		}
        break;
    default:
        tm_snmp_log_msg0 ("The variable doesn't belong to usm_entry group\n");
        tm_snmp_free(buf);
	  tm_snmp_free(storage);
        return TM_SNMP_ERR_NOSUCHNAME;
    }

    if (action != TM_SNMP_COMMIT)
    {
        tm_snmp_free(buf);
        tm_snmp_free(storage);
        return TM_SNMP_ERR_NOERROR;
    }

    tm_snmp_free(storage);
    n = tfWriteVacmS2gEntry (size, buf, intp, name);
    tm_snmp_free(buf);
    return n;
}

static int
tfWriteVacmS2gEntry (int size, unsigned char *buf, long intp, oid *name)
{
    int i;
    struct tsSnmpVacmSec2GroupTable *entry, *prior;
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart->svgtNext;
    prior = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    if (!entry)
        return 0;
    while (entry)
    {
        if(entry->svgtModel != (int)name[11])
        {
            entry = entry->svgtNext;
            prior = prior->svgtNext;
            continue;
        }
        if(entry->svgtNameLen != (int)name[12])
        {
            entry = entry->svgtNext;
            prior = prior->svgtNext;
            continue;
        }
        for(i = 0; i < (int)name[12]; i++)
            if(entry->svgtName[i] != (int)(name[13 + i] & 0xff))
                break;
        if(i != (int)name[12])
        {
            entry = entry->svgtNext;
            prior = prior->svgtNext;
            continue;
        }
        switch (name[10])
        {
            case 3:
                entry->svgtGroupNameLen = size;
                tm_snmp_memcpy(entry->svgtGroupName, buf, size);
/**
                entry->svgtStatus = TM_SNMP_ROWSTATUS_NOTINSERVICE;
**/
                return TM_SNMP_ERR_NOERROR;
            case 4:
                entry->svgtStorageType = intp;
                return TM_SNMP_ERR_NOERROR;
            case 5:
                if(intp == TM_SNMP_ROWSTATUS_DESTROY)
                {
                    prior->svgtNext= entry->svgtNext;
                    tm_snmp_free(entry);
                }
                else
                    entry->svgtStatus = intp;
                return TM_SNMP_ERR_NOERROR;
            default:
                return TM_SNMP_ERR_COMMITFAILED;	
        }
    }
    return TM_SNMP_ERR_COMMITFAILED;	
}

#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfSetVacmAccessEntry
*
* PURPOSE
*  modify the row instance in vacmAccessTable
*
* PARAMETERS:
*  action(IN)
*    pass number flag
*  var_val(IN)
*    pointer to the value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of *var_val
*  name(IN)
*    variable's oid
*  name_len(IN)
*    variable's oid length
*
* RETURNS
*  One of #define'd SNMP errors (including SNMP_ERR_NOERROR)
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfSetVacmAccessEntry (
    int action, unsigned char *var_val,
    unsigned char var_val_type, int var_val_len, oid * name,
    int name_len)
{
    int err;
    int size;
/**
    unsigned char buf[MAX_STRING_LEN];
**/
    unsigned char *buf;
    long intp;
    int n;

    unsigned char *statP;
    oid *storage;
    unsigned char type = 0, isdef = 0;
    int slen = 0, nosuch = 0;
    unsigned short acl = 0;
    int (*write_method)(int action, unsigned char *var_val , unsigned char var_val_type, 
         int var_val_len, oid *name , int length);
    int (*create_method)(oid *index , int ind_len, oid stat);
    int (*delete_method)(oid *index , int ind_len);
    int stortype;

    buf = (unsigned char *)tm_snmp_malloc(MAX_STRING_LEN * sizeof(char));
    if(!buf)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    storage = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!storage)
    {
        tm_snmp_free(buf);
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    }

    tm_snmp_memset(storage, 0, TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    tm_snmp_memcpy(storage, name, name_len * sizeof(oid));

    if (action == TM_SNMP_COMMIT)
    {
        storage[10] = 8;
        statP = tfGetStatPtr(storage, &name_len, &type, &slen, &acl, &isdef, 1, &write_method, 
            &create_method, &delete_method, &nosuch);
        tm_snmp_memcpy(&stortype, statP, sizeof(int));
    }

/**
    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetVacmAccessEntry", action);
**/
    switch (name[10])
    {
    case 5:
    case 6:
    case 7:
        size = sizeof (buf);
        if ((err = tfProcessString (
            var_val, &var_val_len, &var_val_type, buf, 32, &size,
            TM_SNMP_ASCII_STRING)) != TM_SNMP_ERR_NOERROR)
        {
            tm_snmp_free(buf);
            tm_snmp_free(storage);
            return err;
	  }
        if (action == TM_SNMP_COMMIT)
	      if(stortype == 5)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return TM_SNMP_ERR_WRONGVALUE;
	  }
        break;
    case 4:
    case 8:
        if ((err = tfProcessInt (
            var_val, &var_val_len, &var_val_type, &intp)) 
            != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return err/*TM_SNMP_ERR_WRONGVALUE*/;
	  }
        if (name[10] == 4)
        {
            if (action == TM_SNMP_COMMIT)
		    if(stortype == 5)
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
            if (intp != 1 && intp != 2)
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
        }
        else
        {
            if (action == TM_SNMP_COMMIT)
	          if((stortype == 5 && intp != 5) || (stortype == 4 && intp != 4))
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
            if (action == TM_SNMP_COMMIT)
	          if((stortype == 1 || stortype == 2 || stortype == 3) && 
                   (intp == 4 || intp == 5))
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
            if (intp < 1 || intp > 5)
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
        }
        break;
    case 9:
        if ((err = tfProcessInt (var_val, &var_val_len, &var_val_type,
                                 &intp)) != TM_SNMP_ERR_NOERROR)
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return err/*TM_SNMP_ERR_WRONGVALUE*/;
		}
        if (action == TM_SNMP_COMMIT)
	      if((stortype == 4 || stortype == 5) && intp == TM_SNMP_ROWSTATUS_DESTROY)
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
        if (intp != TM_SNMP_ROWSTATUS_ACTIVE
            && intp != TM_SNMP_ROWSTATUS_NOTINSERVICE
            && intp != TM_SNMP_ROWSTATUS_CREATEANDGO
            && intp != TM_SNMP_ROWSTATUS_CREATEANDWAIT
            && intp != TM_SNMP_ROWSTATUS_DESTROY)
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
        break;
    default:
        tm_snmp_log_msg0 ("The variable doesn't belong to usm_entry group\n");
        tm_snmp_free(buf);
        tm_snmp_free(storage);
        return TM_SNMP_ERR_NOSUCHNAME;
    }
    if (action != TM_SNMP_COMMIT)
    {
        tm_snmp_free(buf);
        tm_snmp_free(storage);
        return TM_SNMP_ERR_NOERROR;
    }

    tm_snmp_free(storage);
    n = tfWriteVacmAccessEntry (size, buf, intp, name);
    tm_snmp_free(buf);
    return n;
}

static int
tfWriteVacmAccessEntry (int size, unsigned char *buf, long intp, oid *name)
{
    int i;
    struct tsSnmpVacmAccessTable *entry, *prior;
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart->svatNext;
    prior = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart;
    if (!entry)
        return 0;
    while (entry)
    {
        if(entry->svatGroupNameLen != (int)name[11])
        {
            entry = entry->svatNext;
            prior = prior->svatNext;
            continue;
        }
        for(i = 0; i < (int)name[11]; i++)
            if(((int)name[12+i] & 0xff) != entry->svatGroupName[i])
                break;
        if(i != (int)name[11])
        {
            entry = entry->svatNext;
            prior = prior->svatNext;
            continue;
        }
        if(entry->svatPrefixLen != (int)name[11 + name[11] + 1])
        {
            entry = entry->svatNext;
            prior = prior->svatNext;
            continue;
        }
        for(i = 0; i < entry->svatPrefixLen; i++)
            if(entry->svatPrefix[i] != (int)name[11 + name[11] + 2 + i])
                break;
        if(i != entry->svatPrefixLen)
        {
            entry = entry->svatNext;
            prior = prior->svatNext;
            continue;
        }
        if(entry->svatModel != (int)name[11 + name[11] + 2 + i])
        {
            entry = entry->svatNext;
            prior = prior->svatNext;
            continue;
        }
        if(entry->svatLevel != (int)name[11 + name[11] + 3 + i])
        {
            entry = entry->svatNext;
            prior = prior->svatNext;
            continue;
        }
        switch (name[10])
        {
            case 4:
                entry->svatMatch = intp;
                return TM_SNMP_ERR_NOERROR;
            case 5:
                entry->svatReadNameLen = size;
                tm_snmp_memcpy(entry->svatReadName, buf, size);
                return TM_SNMP_ERR_NOERROR;
            case 6:
                entry->svatWriteNameLen= size;
                tm_snmp_memcpy(entry->svatWriteName, buf, size);
                return TM_SNMP_ERR_NOERROR;
            case 7:
                entry->svatNotifyNameLen = size;
                tm_snmp_memcpy(entry->svatNotifyName, buf, size);
                return TM_SNMP_ERR_NOERROR;
            case 8:
                entry->svatStorageType = intp;
                return TM_SNMP_ERR_NOERROR;
            case 9:
                if(intp == TM_SNMP_ROWSTATUS_DESTROY)
                {
                    prior->svatNext= entry->svatNext;
                    tm_snmp_free(entry);
                }
                else
                    entry->svatStatus = intp;
                return TM_SNMP_ERR_NOERROR;
            default:
                return TM_SNMP_ERR_COMMITFAILED;	
        }
    }
    return TM_SNMP_ERR_COMMITFAILED;	
}

#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfSetVacmVtfEntry
*
* PURPOSE
*  modify the row instance in vacmViewTreeFamilyTable
*
* PARAMETERS:
*  action(IN)
*    pass number flag
*  var_val(IN)
*    pointer to the value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of *var_val
*  name(IN)
*    variable's oid
*  name_len(IN)
*    variable's oid length
*
* RETURNS
*  One of #define'd SNMP errors (including SNMP_ERR_NOERROR)
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfSetVacmVtfEntry (int action, unsigned char *var_val,
                   unsigned char var_val_type, int var_val_len, oid * name,
                   int name_len)
{
    int err;
    int size, n;
/***
    unsigned char buf[MAX_STRING_LEN];
***/
    unsigned char *buf;
    long intp;

    unsigned char *statP;
    oid *storage;
    unsigned char type = 0, isdef = 0;
    int slen = 0, nosuch = 0;
    unsigned short acl = 0;
    int (*write_method)(int action, unsigned char *var_val , unsigned char var_val_type, 
         int var_val_len, oid *name , int length);
    int (*create_method)(oid *index , int ind_len, oid stat);
    int (*delete_method)(oid *index , int ind_len);
    int stortype;

    buf = (unsigned char *)tm_snmp_malloc(MAX_STRING_LEN* sizeof(char));
    if(!buf)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    storage = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!storage)
    {
        tm_snmp_free(buf);
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    }
    tm_snmp_memset(storage, 0, TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    tm_snmp_memcpy(storage, name, name_len * sizeof(oid));

    if (action == TM_SNMP_COMMIT)
    {
        storage[11] = 5;
        statP = tfGetStatPtr(storage, &name_len, &type, &slen, &acl, &isdef, 1, &write_method, 
            &create_method, &delete_method, &nosuch);
        tm_snmp_memcpy(&stortype, statP, sizeof(int));
    }

/**
    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetVacmVtfEntry", action);
**/
    switch (name[11])
    {
    case 3:
        size = sizeof (buf);
        if ((err = tfProcessString (
            var_val, &var_val_len, &var_val_type, buf, 16, &size,
            TM_SNMP_HEX_STRING)) != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return err;
	  }

        if(size > 16)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return TM_SNMP_ERR_WRONGLENGTH;
	  }

        if (action == TM_SNMP_COMMIT)
	      if(stortype == 5)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return TM_SNMP_ERR_WRONGVALUE;
	  }

        break;
    case 4:
    case 5:
        if ((err = tfProcessInt (var_val, &var_val_len, &var_val_type,
                                 &intp)) != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return err;
	  }
        if (name[11] == 4)
        {
            if (action == TM_SNMP_COMMIT)
	          if(stortype == 5)
	      {
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
            if (intp != 1 && intp != 2)
	      {
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
        }
        else
        {
            if (action == TM_SNMP_COMMIT)
	          if((stortype == 5 && intp != 5) || (stortype == 4 && intp != 4))
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
            if (action == TM_SNMP_COMMIT)
	          if((stortype == 1 || stortype == 2 || stortype == 3) && 
                   (intp == 4 || intp == 5))
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
        	    return TM_SNMP_ERR_WRONGVALUE;
		}
            if (intp < 1 || intp > 5)
		{
                tm_snmp_free(buf);
		    tm_snmp_free(storage);
                return TM_SNMP_ERR_WRONGVALUE;
            }
        }
        break;
    case 6:
        if ((err = tfProcessInt (var_val, &var_val_len, &var_val_type,
                                 &intp)) != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
            return err/*TM_SNMP_ERR_WRONGVALUE*/;
        }
        if (action == TM_SNMP_COMMIT)
	      if((stortype == 4 || stortype == 5) && intp == TM_SNMP_ROWSTATUS_DESTROY)
	  {
            tm_snmp_free(buf);
		tm_snmp_free(storage);
        	return TM_SNMP_ERR_WRONGVALUE;
	  }

        if (intp != TM_SNMP_ROWSTATUS_ACTIVE
            && intp != TM_SNMP_ROWSTATUS_NOTINSERVICE
            && intp != TM_SNMP_ROWSTATUS_CREATEANDGO
            && intp != TM_SNMP_ROWSTATUS_CREATEANDWAIT
            && intp != TM_SNMP_ROWSTATUS_DESTROY)
	  {
            tm_snmp_free(buf);
		tm_snmp_free(storage);
        	return TM_SNMP_ERR_WRONGVALUE;
	  }
        break;
    default:
        tm_snmp_log_msg0 ("The variable doesn't belong to usm_entry group\n");
        tm_snmp_free(buf);
        tm_snmp_free(storage);
        return TM_SNMP_ERR_NOSUCHNAME;
    }
    if (action != TM_SNMP_COMMIT)
    {
        tm_snmp_free(buf);
	  tm_snmp_free(storage);
        return TM_SNMP_ERR_NOERROR;
    }
    tm_snmp_free(storage);
    n = tfWriteVacmVtfEntry (size, buf, intp, name);
    tm_snmp_free(buf);
    return n;
}

static int
tfWriteVacmVtfEntry (int size, unsigned char *buf, long intp, oid *name)
{
    int i;
    struct tsSnmpVacmViewTreeFamilyTable *entry, *prior;
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart->svvtNext;
    prior = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    if (!entry)
        return 0;
    while (entry)
    {
        if(entry->svvtNameLen != (int)name[12])
        {
            entry = entry->svvtNext;
            prior = prior->svvtNext;
            continue;
        }
        for(i = 0; i < (int)name[12]; i++)
            if(((int)name[13+i] & 0xff) != entry->svvtName[i])
                break;
        if(i != (int)name[12])
        {
            entry = entry->svvtNext;
            prior = prior->svvtNext;
            continue;
        }
        if(entry->svvtSubtreeLen != (int)name[12 + name[12] + 1])
        {
            entry = entry->svvtNext;
            prior = prior->svvtNext;
            continue;
        }
        for(i = 0; i < entry->svvtSubtreeLen; i++)
            if(entry->svvtSubtree[i] != name[12 + name[12] + 2 + i])
                break;
        if(i != entry->svvtSubtreeLen)
        {
            entry = entry->svvtNext;
            prior = prior->svvtNext;
            continue;
        }
        switch (name[11])
        {
            case 3:
                entry->svvtMaskLen = size;
                tm_snmp_memcpy(entry->svvtMask, buf, size);
                return TM_SNMP_ERR_NOERROR;
            case 4:
                entry->svvtType = intp;
                return TM_SNMP_ERR_NOERROR;
            case 5:
                entry->svvtStorageType = intp;
                return TM_SNMP_ERR_NOERROR;
            case 6:
                if(intp == TM_SNMP_ROWSTATUS_DESTROY)
                {
                    prior->svvtNext= entry->svvtNext;
                    tm_snmp_free(entry);
                }
                else
                    entry->svvtStatus = intp;
                return TM_SNMP_ERR_NOERROR;
            default:
                return TM_SNMP_ERR_COMMITFAILED;	
        }
    }
    return TM_SNMP_ERR_COMMITFAILED;	
}

#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfSetUsmEntry
*
* PURPOSE
*  modify the row instance in usmUserTable
*
* PARAMETERS:
*  action(IN)
*    pass number flag
*  var_val(IN)
*    pointer to the value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of *var_val
*  name(IN)
*    variable's oid
*  name_len(IN)
*    variable's oid length
*
* RETURNS
*  One of #define'd SNMP errors (including SNMP_ERR_NOERROR)
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfSetUsmEntry (int action, unsigned char *var_val, unsigned char var_val_type,
               int var_val_len, oid * name, int name_len /*, int dra_index */ )
{
    int err;
    int size, n, m;
/**
    oid obuf[TM_SNMP_MAX_NAME_LEN];
    unsigned char buf[MAX_STRING_LEN];
**/
    oid *obuf;
    unsigned char *buf;
    long intp;

    oid *authprot;
    oid *privprot;
    int auth_len, priv_len;

    unsigned char *statP;
    oid *storage;
    unsigned char type = 0, isdef = 0;
    int slen = 0, nosuch = 0;
    unsigned short acl = 0;
    int (*write_method)(int action, unsigned char *var_val , unsigned char var_val_type, 
        int var_val_len, oid *name , int length);
    int (*create_method)(oid *index , int ind_len, oid stat);
    int (*delete_method)(oid *index , int ind_len);
    int stortype;
    ttSnmpUsmUserTable *entry = 0;
    static int cloneFromInPacket = 0;
    int row_status = 0;
    int lastCloneFrom = 0xffff;
/**
    oid md5p[] = {TM_SNMP_USM_MD5AUTH_PROTOCOL};
    oid shap[] = {TM_SNMP_USM_SHAAUTH_PROTOCOL};
    oid prip[] = {TM_SNMP_USM_DESPRIV_PROTOCOL};
**/
    obuf = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!obuf)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    buf = (unsigned char *)tm_snmp_malloc(MAX_STRING_LEN * sizeof(char));
    if(!buf)
    {
        tm_snmp_free(obuf);
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    }
    storage = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!storage)
    {
        tm_snmp_free(obuf);
        tm_snmp_free(buf);
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    }
    authprot = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!authprot)
    {
        tm_snmp_free(obuf);
        tm_snmp_free(buf);
        tm_snmp_free(storage);
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    }
    privprot = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!privprot)
    {
        tm_snmp_free(obuf);
        tm_snmp_free(buf);
	  tm_snmp_free(storage);
	  tm_snmp_free(authprot);
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
    }
    tm_snmp_memset(storage, 0, TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    tm_snmp_memcpy(storage, name, name_len * sizeof(oid));

/*** next line and {} added for IWL 4.10.1.1 ***/
    if(action == TM_SNMP_COMMIT)
    {
        storage[11] = 12;
        statP = tfGetStatPtr(storage, &name_len, &type, &slen, &acl, &isdef, 1, 
            &write_method, &create_method, &delete_method, &nosuch);
        tm_snmp_memcpy(&stortype, statP, sizeof(int));

        storage[11] = 5;
        statP = tfGetStatPtr(storage, &name_len, &type, &auth_len, &acl, &isdef, 1, 
            &write_method, &create_method, &delete_method, &nosuch);
        tm_snmp_memcpy(authprot, statP, auth_len * sizeof(oid));

        storage[11] = 8;
        statP = tfGetStatPtr(storage, &name_len, &type, &priv_len, &acl, &isdef, 1, 
            &write_method, &create_method, &delete_method, &nosuch);
        tm_snmp_memcpy(privprot, statP, priv_len * sizeof(oid));
    }
/**/
    tm_snmp_log_msg3 (
        "%s: action = %d, name[11] = %d\n", "tfSetUsmEntry", action, name[11]);
/**/
    switch (name[11])
    {
    case 4:
    case 5:
    case 8:
        size = TM_SNMP_MAX_NAME_LEN;
        if ((err = tfProcessObjid (
            var_val, &var_val_len, &var_val_type, obuf, &size))
            != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return err;
	  }

        if(name[11] == 4)
        {
            oid entry_root[] = {TM_SNMP_USM_USERTABLE_ENTRY};

            cloneFromInPacket = 1;
            entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitTables.snmpUsmUserEntryStart;
            if(!entry)
	    {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	        tm_snmp_free(storage);
	        tm_snmp_free(authprot);
	        tm_snmp_free(privprot);
                return TM_SNMP_ERR_INCONSISTENTNAME;
	    }
           while(entry)
           {
               if(!entry)
                   break;
               if(!tfCompare((oid *)obuf, TM_SNMP_USM_USERTABLE_LEN, entry_root, TM_SNMP_USM_USERTABLE_LEN)
                   && (obuf[TM_SNMP_USM_USERTABLE_LEN] == 3 || obuf[TM_SNMP_USM_USERTABLE_LEN] == 4)
                   && (obuf[TM_SNMP_USM_USERTABLE_LEN + 1] == entry->suutEngineIdLen)
                   && (obuf[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1] == entry->suutNameLen))
               {
                   for(m = 0; m < entry->suutEngineIdLen; m++)
                       if(obuf[TM_SNMP_USM_USERTABLE_LEN + 2 + m] != (oid)(entry->suutEngineId[m]))
                           break;
                   if(m == entry->suutEngineIdLen)
                   {
                       for(m = 0; m < entry->suutNameLen; m++)
                           if(obuf[TM_SNMP_USM_USERTABLE_LEN + 3 + entry->suutEngineIdLen + m] != (oid)(entry->suutName[m]))
                               break;
                       if(m == entry->suutNameLen)
                           if(entry->suutStatus == 4 || entry->suutStatus == 1)
                               break;
                   }
               }

/*****
tm_snmp_log_msg3("GOING NEXT, eng id len = %d, usr len = %d, usr name = %s", 
entry->suutEngineIdLen, entry->suutNameLen, entry->suutName);
{
tm_snmp_log_msg4("obuf = .%d.%d.%d.%d", obuf[0],obuf[1],obuf[2],obuf[3]);
tm_snmp_log_msg4(".%d.%d.%d.%d", obuf[4],obuf[5],obuf[6],obuf[7]);
tm_snmp_log_msg3(".%d.%d.%d", obuf[8],obuf[9],obuf[10]);
tm_snmp_log_msg4("root = .%d.%d.%d.%d", entry_root[0],entry_root[1],entry_root[2],entry_root[3]);
tm_snmp_log_msg4(".%d.%d.%d.%d", entry_root[4],entry_root[5],entry_root[6],entry_root[7]);
tm_snmp_log_msg3(".%d.%d.%d", entry_root[8],entry_root[9],entry_root[10]);
tm_snmp_log_msg1("column = %d", obuf[TM_SNMP_USM_USERTABLE_LEN]);
tm_snmp_log_msg4("1st index = %d, eng id len = %d, 2nd ind  = %d, eng id len = %d", 
obuf[TM_SNMP_USM_USERTABLE_LEN+1], entry->suutEngineIdLen,
obuf[TM_SNMP_USM_USERTABLE_LEN+1+entry->suutEngineIdLen], entry->suutNameLen);
}
***/


               entry = entry->suutNext;
           }
           if(!entry)
	   {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	        tm_snmp_free(storage);
	        tm_snmp_free(authprot);
	        tm_snmp_free(privprot);
                return TM_SNMP_ERR_INCONSISTENTNAME;
	   }
        }
        else
            cloneFromInPacket = 0;

        if(name[11] == 5)
        {
            oid entry_root[] = {TM_SNMP_USM_NOAUTH_PROTOCOL};

            if(tfCompare((oid *)obuf, TM_SNMP_USM_PROTOCOLS_LEN, entry_root, TM_SNMP_USM_PROTOCOLS_LEN))
            {
                entry_root[TM_SNMP_USM_PROTOCOLS_LEN - 1] = 2;
                if(tfCompare((oid *)obuf, TM_SNMP_USM_PROTOCOLS_LEN, entry_root, TM_SNMP_USM_PROTOCOLS_LEN))
                {
                    entry_root[TM_SNMP_USM_PROTOCOLS_LEN - 1] = 3;
                    if(tfCompare((oid *)obuf, TM_SNMP_USM_PROTOCOLS_LEN, entry_root, TM_SNMP_USM_PROTOCOLS_LEN))
	            {
                        tm_snmp_free(obuf);
                        tm_snmp_free(buf);
	                tm_snmp_free(storage);
	                tm_snmp_free(authprot);
	                tm_snmp_free(privprot);
                        return TM_SNMP_ERR_WRONGVALUE;
                    }
                }
            }
        }

        if(name[11] == 8)
        {
            oid entry_root[] = {TM_SNMP_USM_NOPRIV_PROTOCOL};

            if(tfCompare((oid *)obuf, TM_SNMP_USM_PROTOCOLS_LEN, entry_root, TM_SNMP_USM_PROTOCOLS_LEN))
            {
                entry_root[TM_SNMP_USM_PROTOCOLS_LEN - 1] = 2;
                if(tfCompare((oid *)obuf, TM_SNMP_USM_PROTOCOLS_LEN, entry_root, TM_SNMP_USM_PROTOCOLS_LEN))
                {
                    tm_snmp_free(obuf);
                    tm_snmp_free(buf);
	            tm_snmp_free(storage);
	            tm_snmp_free(authprot);
	            tm_snmp_free(privprot);
                    return TM_SNMP_ERR_WRONGVALUE;
                }
            }
        }



        if(name[11] == 5)
        {
            oid entry_root[] = {TM_SNMP_USM_DESPRIV_PROTOCOL};

            entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitTables.snmpUsmUserEntryStart;
            if(!entry)
	    {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	        tm_snmp_free(storage);
	        tm_snmp_free(authprot);
	        tm_snmp_free(privprot);
                return TM_SNMP_ERR_INCONSISTENTNAME;
	    }
           while(entry)
           {
               if(!entry)
                   break;
               if((name[TM_SNMP_USM_USERTABLE_LEN + 1] == entry->suutEngineIdLen)
                   && (name[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1] == entry->suutNameLen))
               {
                   for(m = 0; m < entry->suutEngineIdLen; m++)
                       if(name[TM_SNMP_USM_USERTABLE_LEN + 2 + m] != (oid)(entry->suutEngineId[m]))
                           break;
                   if(m == entry->suutEngineIdLen)
                   {
                       for(m = 0; m < entry->suutNameLen; m++)
                           if(name[TM_SNMP_USM_USERTABLE_LEN + 3 + entry->suutEngineIdLen + m] != (oid)(entry->suutName[m]))
                               break;
                       if(m == entry->suutNameLen)
                       {

                           if(!tfCompare(entry_root, TM_SNMP_USM_PROTOCOLS_LEN, entry->suutPrivProtocol, 
                               TM_SNMP_USM_PROTOCOLS_LEN))
                           {
                               entry_root[TM_SNMP_USM_PROTOCOLS_LEN - 2] = 1;
                               entry_root[TM_SNMP_USM_PROTOCOLS_LEN - 1] = 1;
                               if(!tfCompare(entry_root, TM_SNMP_USM_PROTOCOLS_LEN, obuf, 
                                   TM_SNMP_USM_PROTOCOLS_LEN))
	                       {
/*                                 tm_snmp_log_msg0("RETURNING INCONSISTENT VALUE"); */
                                   tm_snmp_free(obuf);
                                   tm_snmp_free(buf);
	                           tm_snmp_free(storage);
	                           tm_snmp_free(authprot);
	                           tm_snmp_free(privprot);
                                   return TM_SNMP_ERR_INCONSISTENTVALUE;
	                       }
                           }

                       }
                   }
               }

               entry = entry->suutNext;
           }

        }



        if(name[11] == 5 && !cloneFromInPacket)
        {
            oid entry_root[] = {TM_SNMP_USM_NOPRIV_PROTOCOL};

            entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitTables.snmpUsmUserEntryStart;
            if(!entry)
	    {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	        tm_snmp_free(storage);
	        tm_snmp_free(authprot);
	        tm_snmp_free(privprot);
                return TM_SNMP_ERR_INCONSISTENTNAME;
	    }
           while(entry)
           {
               if(!entry)
                   break;
               if((name[TM_SNMP_USM_USERTABLE_LEN + 1] == entry->suutEngineIdLen)
                   && (name[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1] == entry->suutNameLen))
               {
                   for(m = 0; m < entry->suutEngineIdLen; m++)
                       if(name[TM_SNMP_USM_USERTABLE_LEN + 2 + m] != (oid)(entry->suutEngineId[m]))
                           break;
                   if(m == entry->suutEngineIdLen)
                   {
                       for(m = 0; m < entry->suutNameLen; m++)
                           if(name[TM_SNMP_USM_USERTABLE_LEN + 3 + entry->suutEngineIdLen + m] != (oid)(entry->suutName[m]))
                               break;
                       if(m == entry->suutNameLen)
                       {

                           if(!tfCompare(entry_root, TM_SNMP_USM_PROTOCOLS_LEN, entry->suutPrivProtocol, 
                               TM_SNMP_USM_PROTOCOLS_LEN))
                           {
                               entry_root[TM_SNMP_USM_PROTOCOLS_LEN - 2] = 1;
                               if(tfCompare(entry_root, TM_SNMP_USM_PROTOCOLS_LEN, obuf, 
                                   TM_SNMP_USM_PROTOCOLS_LEN))
	                       {
/*                                 tm_snmp_log_msg0("RETURNING INCONSISTENT VALUE AGAIN"); */
                                   tm_snmp_free(obuf);
                                   tm_snmp_free(buf);
	                           tm_snmp_free(storage);
	                           tm_snmp_free(authprot);
	                           tm_snmp_free(privprot);
                                   return TM_SNMP_ERR_INCONSISTENTVALUE;
	                       }
                           }

                       }
                   }
               }

               entry = entry->suutNext;
           }

        }






        if(name[11] == 8)
        {
            oid entry_root[] = {TM_SNMP_USM_NOPRIV_PROTOCOL};

            entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitTables.snmpUsmUserEntryStart;
            if(!entry)
	    {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	        tm_snmp_free(storage);
	        tm_snmp_free(authprot);
	        tm_snmp_free(privprot);
                return TM_SNMP_ERR_INCONSISTENTNAME;
	    }
           while(entry)
           {
               if(!entry)
                   break;
               if((name[TM_SNMP_USM_USERTABLE_LEN + 1] == entry->suutEngineIdLen)
                   && (name[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1] == entry->suutNameLen))
               {
                   for(m = 0; m < entry->suutEngineIdLen; m++)
                       if(name[TM_SNMP_USM_USERTABLE_LEN + 2 + m] != (oid)(entry->suutEngineId[m]))
                           break;
                   if(m == entry->suutEngineIdLen)
                   {
                       for(m = 0; m < entry->suutNameLen; m++)
                           if(name[TM_SNMP_USM_USERTABLE_LEN + 3 + entry->suutEngineIdLen + m] != (oid)(entry->suutName[m]))
                               break;
                       if(m == entry->suutNameLen)
                       {
                           if(!tfCompare(entry_root, TM_SNMP_USM_PROTOCOLS_LEN, entry->suutPrivProtocol, 
                               TM_SNMP_USM_PROTOCOLS_LEN))
                           {
                               entry_root[TM_SNMP_USM_PROTOCOLS_LEN - 1] = 2;
                               if(!tfCompare(entry_root, TM_SNMP_USM_PROTOCOLS_LEN, obuf, 
                                   TM_SNMP_USM_PROTOCOLS_LEN))
	                       {
                                   tm_snmp_free(obuf);
                                   tm_snmp_free(buf);
	                           tm_snmp_free(storage);
	                           tm_snmp_free(authprot);
	                           tm_snmp_free(privprot);
                                   return TM_SNMP_ERR_INCONSISTENTVALUE;
	                       }
                           }
                       }
                   }
               }

               entry = entry->suutNext;
           }

        }





        if(stortype == 5 && action == TM_SNMP_COMMIT)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return TM_SNMP_ERR_WRONGVALUE;
	  }

        break;
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
        size = sizeof (buf);
/*** IWL 4.3.2
        if ((err = tfProcessString (
            var_val, &var_val_len, &var_val_type, buf, 
            TM_SNMP_HMACMD5_LEN_MAX, &size, TM_SNMP_HEX_STRING))
            != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return err;
	  }
*** end IWL 4.3.2 (see below) ***/
        if(name[11] != 11)
        {
            if ((err = tfProcessString (
                var_val, &var_val_len, &var_val_type, buf, 
                TM_SNMP_HMACMD5_LEN_MAX, &size, TM_SNMP_HEX_STRING))
                != TM_SNMP_ERR_NOERROR)
	      {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	          tm_snmp_free(storage);
	          tm_snmp_free(authprot);
	          tm_snmp_free(privprot);
                return err;
	      }

              if(size * (size - 32))
	      {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	          tm_snmp_free(storage);
	          tm_snmp_free(authprot);
	          tm_snmp_free(privprot);
                return TM_SNMP_ERR_WRONGLENGTH;
	      }


            if(name[11] == 6 || name[11] == 9)
            {
                entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitTables.snmpUsmUserEntryStart;
                if(!entry)
	        {
                    tm_snmp_free(obuf);
                    tm_snmp_free(buf);
	            tm_snmp_free(storage);
	            tm_snmp_free(authprot);
	            tm_snmp_free(privprot);
                    return TM_SNMP_ERR_INCONSISTENTNAME;
	        }
               while(entry)
               {
                   if(!entry)
                       break;
                   if((name[TM_SNMP_USM_USERTABLE_LEN + 1] == entry->suutEngineIdLen)
                       && (name[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1] == entry->suutNameLen))
                   {
                       for(m = 0; m < entry->suutEngineIdLen; m++)
                           if(name[TM_SNMP_USM_USERTABLE_LEN + 2 + m] != (oid)(entry->suutEngineId[m]))
                               break;
                       if(m == entry->suutEngineIdLen)
                       {
                           for(m = 0; m < entry->suutNameLen; m++)
                               if(name[TM_SNMP_USM_USERTABLE_LEN + 3 + entry->suutEngineIdLen + m] != (oid)(entry->suutName[m]))
                                   break;
                           if(m == entry->suutNameLen)
                           {
                               lastCloneFrom = entry->suutCloneFromLen;
                               if(entry->suutCloneFromLen > 8)
                               {
                                   tm_snmp_free(obuf);
                                   tm_snmp_free(buf);
	                           tm_snmp_free(storage);
	                           tm_snmp_free(authprot);
	                           tm_snmp_free(privprot);
/*break;*/
                                   return TM_SNMP_ERR_NOERROR;
                               }
                           }
                       }
                   }
                   entry = entry->suutNext;
               }
                if(!entry && lastCloneFrom <= 8 && action != 0)
	        {
                    tm_snmp_free(obuf);
                    tm_snmp_free(buf);
	            tm_snmp_free(storage);
	            tm_snmp_free(authprot);
	            tm_snmp_free(privprot);
                    return TM_SNMP_ERR_INCONSISTENTNAME;
	        }

            }

#if 0
            if(!cloneFromInPacket)
            {

            if(name[11] == 9)
            {
                entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitTables.snmpUsmUserEntryStart;
                if(!entry)
	        {
                    tm_snmp_free(obuf);
                    tm_snmp_free(buf);
	            tm_snmp_free(storage);
	            tm_snmp_free(authprot);
	            tm_snmp_free(privprot);
                    return TM_SNMP_ERR_INCONSISTENTNAME;
	        }
               while(entry)
               {
                   if(!entry)
                       break;
                   if((name[TM_SNMP_USM_USERTABLE_LEN + 1] == entry->suutEngineIdLen)
                       && (name[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1] == entry->suutNameLen))
                   {
                       for(m = 0; m < entry->suutEngineIdLen; m++)
                           if(name[TM_SNMP_USM_USERTABLE_LEN + 2 + m] != (oid)(entry->suutEngineId[m]))
                               break;
                       if(m == entry->suutEngineIdLen)
                       {
                           for(m = 0; m < entry->suutNameLen; m++)
                               if(name[TM_SNMP_USM_USERTABLE_LEN + 3 + entry->suutEngineIdLen + m] != (oid)(entry->suutName[m]))
                                   break;
                           if(m == entry->suutNameLen)
                           {
                               if(entry->suutCloneFromLen <= 2)
	                       {
                                   tm_snmp_free(obuf);
                                   tm_snmp_free(buf);
	                           tm_snmp_free(storage);
	                           tm_snmp_free(authprot);
	                           tm_snmp_free(privprot);
                                   return TM_SNMP_ERR_INCONSISTENTNAME;
	                        }
                           }
                       }
                   }
                   entry = entry->suutNext;
               }
            }


            }
#endif
            if(name[11] == 7)
            {
                entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitTables.snmpUsmUserEntryStart;
                if(!entry)
	        {
                    tm_snmp_free(obuf);
                    tm_snmp_free(buf);
	            tm_snmp_free(storage);
	            tm_snmp_free(authprot);
	            tm_snmp_free(privprot);
                    return TM_SNMP_ERR_INCONSISTENTNAME;
	        }
               while(entry)
               {
                   if(!entry)
                       break;
/**
tm_snmp_log_msg4("ENG LEN = %d, in MIB = %d, NAME LEN = %d, in MIB = %d", 
name[TM_SNMP_USM_USERTABLE_LEN + 1], entry->suutEngineIdLen,
name[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1], entry->suutNameLen);
**/

                   if((name[TM_SNMP_USM_USERTABLE_LEN + 1] == entry->suutEngineIdLen)
                       && (name[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1] == entry->suutNameLen))
                   {
                       for(m = 0; m < entry->suutEngineIdLen; m++)
                           if(name[TM_SNMP_USM_USERTABLE_LEN + 2 + m] != (oid)(entry->suutEngineId[m]))
                               break;
                       if(m == entry->suutEngineIdLen)
                       {
                           for(m = 0; m < entry->suutNameLen; m++)
                               if(name[TM_SNMP_USM_USERTABLE_LEN + 3 + entry->suutEngineIdLen + m] != (oid)(entry->suutName[m]))
                                   break;
                           if(m == entry->suutNameLen)
                           {
/***
tm_snmp_log_msg4("Inside Access ENTRY NAME LEN = %d, size = %d, cl.from.len = %d, stor type %d", 
entry->suutNameLen, size, entry->suutCloneFromLen, entry->suutStorageType);
tm_snmp_log_msg2("Usr name len = %d, name %s", entry->suutNameLen, entry->suutName);
***/
                               if((entry->suutAuthProtocolLen == TM_SNMP_USM_PROTOCOLS_LEN) &&
                                  (entry->suutPrivProtocolLen == TM_SNMP_USM_PROTOCOLS_LEN) &&
                                  (entry->suutAuthProtocol[TM_SNMP_USM_PROTOCOLS_LEN - 1] == 2) &&
                                  (entry->suutPrivProtocol[TM_SNMP_USM_PROTOCOLS_LEN - 1] == 2) &&
                                  entry->suutStorageType == 3/*4*/ && entry->suutCloneFromLen > 8)
	                       {
/***
tm_snmp_log_msg4("Inside Access ENTRY NAME LEN = %d, size = %d, cl.from.len = %d, stor type %d", 
entry->suutNameLen, size, entry->suutCloneFromLen, entry->suutStorageType);
tm_snmp_log_msg2("Usr name len = %d, name %s", entry->suutNameLen, entry->suutName);
***/
                                   tm_snmp_free(obuf);
                                   tm_snmp_free(buf);
	                           tm_snmp_free(storage);
	                           tm_snmp_free(authprot);
	                           tm_snmp_free(privprot);
                                   return TM_SNMP_ERR_NOACCESS;
	                        }
                           if(!size && entry->suutCloneFromLen <= 8)
	                       {
/***
tm_snmp_log_msg4("Outside Access ENTRY NAME LEN = %d, size = %d, cl.from.len = %d, stor type %d", 
entry->suutNameLen, size, entry->suutCloneFromLen, entry->suutStorageType);
tm_snmp_log_msg2("Usr name len = %d, name %s", entry->suutNameLen, entry->suutName);
***/
                                   tm_snmp_free(obuf);
                                   tm_snmp_free(buf);
	                           tm_snmp_free(storage);
	                           tm_snmp_free(authprot);
	                           tm_snmp_free(privprot);
                                   return TM_SNMP_ERR_NOERROR;
	                        }

                           }
                       }
                   }
                   entry = entry->suutNext;
               }
/***********
               if(!entry && (size || entry->suutCloneFromLen > 2))
	       {
                   tm_snmp_free(obuf);
                   tm_snmp_free(buf);
	           tm_snmp_free(storage);
	           tm_snmp_free(authprot);
	           tm_snmp_free(privprot);
                   return TM_SNMP_ERR_NOACCESS;
	       }
*****************/
            }
        }
        else
        {
            if ((err = tfProcessString (
                var_val, &var_val_len, &var_val_type, buf, MAX_STRING_LEN, &size,
/*                TM_SNMP_ASCII_STRING)) != TM_SNMP_ERR_NOERROR) */
                TM_SNMP_HEX_STRING)) != TM_SNMP_ERR_NOERROR)
	      {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	          tm_snmp_free(storage);
	          tm_snmp_free(authprot);
	          tm_snmp_free(privprot);
                return err;
	      }
            if(size > 32)
	      {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	          tm_snmp_free(storage);
	          tm_snmp_free(authprot);
	          tm_snmp_free(privprot);
                return TM_SNMP_ERR_WRONGLENGTH;
	      }
        }

        if(stortype == 5 && action == TM_SNMP_COMMIT)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return TM_SNMP_ERR_WRONGVALUE;
	  }

        break;
    case 12:
        if ((err = tfProcessInt (var_val, &var_val_len, &var_val_type,
                                 &intp)) != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return err;
	  }

        entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitTables.snmpUsmUserEntryStart;
        if(!entry)
        {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	    tm_snmp_free(storage);
	    tm_snmp_free(authprot);
	    tm_snmp_free(privprot);
            return TM_SNMP_ERR_INCONSISTENTNAME;
        }
        while(entry)
        {
            if(!entry)
                break;
            if((name[TM_SNMP_USM_USERTABLE_LEN + 1] == entry->suutEngineIdLen)
                && (name[TM_SNMP_USM_USERTABLE_LEN + 1 + entry->suutEngineIdLen + 1] == entry->suutNameLen))
            {
                for(m = 0; m < entry->suutEngineIdLen; m++)
                    if(name[TM_SNMP_USM_USERTABLE_LEN + 2 + m] != (oid)(entry->suutEngineId[m]))
                        break;
                if(m == entry->suutEngineIdLen)
                {
                    for(m = 0; m < entry->suutNameLen; m++)
                        if(name[TM_SNMP_USM_USERTABLE_LEN + 3 + entry->suutEngineIdLen + m] != (oid)(entry->suutName[m]))
                            break;
                    if(m == entry->suutNameLen)
                    {
                        row_status = entry->suutStatus;
                        if((entry->suutStorageType == 4 && intp != 4) ||
                           (entry->suutStorageType == 5 && intp != 5))
                        {
                            tm_snmp_free(obuf);
                            tm_snmp_free(buf);
	                    tm_snmp_free(storage);
	                    tm_snmp_free(authprot);
	                    tm_snmp_free(privprot);
                            return TM_SNMP_ERR_WRONGVALUE;
                        }
                    }
                }
            }
            entry = entry->suutNext;
        }

        if(action == TM_SNMP_COMMIT)
            if(intp == 5 && (!tfCompare(authprot, auth_len, md5p, TM_SNMP_USM_PROTOCOLS_LEN) ||
                !tfCompare(authprot, auth_len, shap, TM_SNMP_USM_PROTOCOLS_LEN)) && 
                (row_status == 2 || row_status == 3 || row_status == 5))
	    {
                tm_snmp_free(obuf);
                tm_snmp_free(buf);
	        tm_snmp_free(storage);
	        tm_snmp_free(authprot);
	        tm_snmp_free(privprot);
                return TM_SNMP_ERR_INCONSISTENTVALUE;
	    }
        if(action == TM_SNMP_COMMIT)
            if(stortype == 5 && intp != 5)
	  {
              tm_snmp_free(obuf);
              tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
              return TM_SNMP_ERR_WRONGVALUE;
	  }
        if(action == TM_SNMP_COMMIT)
            if(stortype == 4 && intp != 4)
	  {
              tm_snmp_free(obuf);
              tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
              return TM_SNMP_ERR_WRONGVALUE;
	  }

        if(action == TM_SNMP_COMMIT)
            if((stortype == 1 || stortype == 2 || stortype == 3) && (intp == 4 || intp == 5))
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return TM_SNMP_ERR_WRONGVALUE;
	  }

        if (intp < 1 || intp > 5)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return TM_SNMP_ERR_WRONGVALUE;
	  }
        break;
    case 13:
        if ((err = tfProcessInt (var_val, &var_val_len, &var_val_type,
                                 &intp)) != TM_SNMP_ERR_NOERROR)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return err;
	  }
        if(action == TM_SNMP_COMMIT)
            if((stortype == 4 || stortype == 5) && intp == TM_SNMP_ROWSTATUS_DESTROY)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return TM_SNMP_ERR_WRONGVALUE;
	  }
        if (intp != TM_SNMP_ROWSTATUS_ACTIVE
            && intp != TM_SNMP_ROWSTATUS_NOTINSERVICE
            && intp != TM_SNMP_ROWSTATUS_CREATEANDGO
            && intp != TM_SNMP_ROWSTATUS_CREATEANDWAIT
            && intp != TM_SNMP_ROWSTATUS_DESTROY)
	  {
            tm_snmp_free(obuf);
            tm_snmp_free(buf);
	      tm_snmp_free(storage);
	      tm_snmp_free(authprot);
	      tm_snmp_free(privprot);
            return TM_SNMP_ERR_WRONGVALUE;
	  }
        break;
    default:
        tm_snmp_log_msg0 ("The variable doesn't belong to usm_entry group\n");
        tm_snmp_free(obuf);
        tm_snmp_free(buf);
	  tm_snmp_free(storage);
	  tm_snmp_free(authprot);
	  tm_snmp_free(privprot);
        return TM_SNMP_ERR_NOSUCHNAME;
    }
    if (action != TM_SNMP_COMMIT)
    {
        tm_snmp_free(obuf);
        tm_snmp_free(buf);
	  tm_snmp_free(storage);
	  tm_snmp_free(authprot);
	  tm_snmp_free(privprot);
        return TM_SNMP_ERR_NOERROR;
    }

    tm_snmp_free(authprot);
    tm_snmp_free(privprot);
    tm_snmp_free(storage);

    n = tfWriteUsmEntry (size, buf, obuf, intp, name, entry);
    tm_snmp_free(obuf);
    tm_snmp_free(buf);
    return n;
}


extern int MDchecksum(unsigned char * , unsigned int , unsigned char * , unsigned int );

static int
tfWriteUsmEntry (int size, unsigned char *buf, oid *obuf, long intp, oid *name, ttSnmpUsmUserTable *usm_entry)
{
    int i;
    struct tsSnmpUsmUserTable *entry, *prior;
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart->suutNext;
    prior = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart;
    if (!entry)
        return 0;
tm_snmp_log_msg1("WRITE USM ENTRY, NAME[11] = %d", name[11]);

    while (entry)
    {
        if(entry->suutEngineIdLen != (int)name[12])
        {
            entry = entry->suutNext;
            prior = prior->suutNext;
            continue;
        }
        for(i = 0; i < (int)name[12]; i++)
            if(((int)name[13+i] & 0xff) != entry->suutEngineId[i])
                break;
        if(i != (int)name[12])
        {
            entry = entry->suutNext;
            prior = prior->suutNext;
            continue;
        }
        if(entry->suutNameLen != (int)name[12 + name[12] + 1])
        {
            entry = entry->suutNext;
            prior = prior->suutNext;
            continue;
        }
        for(i = 0; i < (int)entry->suutNameLen; i++)
            if(entry->suutName[i] != (int)name[12 + name[12] + 2 + i])
                break;
        if(i != (int)entry->suutNameLen)
        {
            entry = entry->suutNext;
            prior = prior->suutNext;
            continue;
        }
        switch (name[11])
        {
            case 4:
                entry->suutCloneFromLen = size;
                tm_snmp_memcpy(entry->suutCloneFrom, obuf, size * sizeof(oid));
                if(usm_entry)
                {
/*                    entry->suutStorageType = usm_entry->suutStorageType; */
                    tm_snmp_memcpy(entry->suutAuthProtocol, usm_entry->suutAuthProtocol, 
                        usm_entry->suutAuthProtocolLen * sizeof(oid));
                    tm_snmp_memcpy(entry->suutPrivProtocol, usm_entry->suutPrivProtocol, 
                        usm_entry->suutPrivProtocolLen * sizeof(oid));
                }
                return TM_SNMP_ERR_NOERROR;
            case 5:
                entry->suutAuthProtocolLen = size;
                tm_snmp_memcpy(entry->suutAuthProtocol, obuf, size * sizeof(oid));
                return TM_SNMP_ERR_NOERROR;
            case 6:
                {
/************************LGG052002
                unsigned char *authkey, *kul;
                unsigned int authkeylen;
                int kulen_md5 = TM_SNMP_HMACMD5_PROPER_LEN;
                int result;
                unsigned int englen = TM_SNMP_ENGINEID_LEN;
                authkey = tm_snmp_malloc(100 * sizeof(char));
                if(!authkey)
                    return TM_SNMP_ERR_COMMITFAILED;	
                kul = tm_snmp_malloc(100 * sizeof(char));
                if(!kul)
                {
                    tm_snmp_free(authkey);
                    return TM_SNMP_ERR_COMMITFAILED;	
                }
                tm_snmp_bcpy((char *)((ttSnmpdPtr)tm_context(tvSnmpdPtr))->
                    snmpInitSecurity.snmpExtraKeyedHashMd5, (char *)buf, (int)kulen_md5);
                tm_snmp_free(authkey);
                tm_snmp_free(kul);
*****************LGG052002********************/
#if 0
unsigned char *tmpbuf;
unsigned char *newtmpbuf;
unsigned char *ptmpbuf;
unsigned int bbblen = 16;
int nbytes = 0;
tmpbuf = tm_snmp_malloc(32);
newtmpbuf = tm_snmp_malloc(32);
tm_snmp_memset(tmpbuf, 0, 32);
tm_snmp_memset(newtmpbuf, 0, 32);
tm_snmp_memcpy(tmpbuf, (char *)((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5, 16);
tm_snmp_memcpy(tmpbuf+16, buf, 16);
/*MDchecksum(tmpbuf, 32, ((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5, bbblen);*/
tm_snmp_memcpy(newtmpbuf, tmpbuf/*((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5*/, 16);
ptmpbuf = buf+16;
while(nbytes++ < 16)
*newtmpbuf++ = *newtmpbuf ^ *ptmpbuf++;
tm_snmp_memcpy(((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5, newtmpbuf, 16);

tm_snmp_log_msg4("CHANGED HASH: %x %x %x %x",
((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5[0],
((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5[1],
((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5[2],
((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5[3]);
#endif
                
                entry->suutAuthKeyChangeLen = size;
                tm_snmp_memcpy(entry->suutAuthKeyChange, buf, size);
                return TM_SNMP_ERR_NOERROR;
                }
            case 7:
                entry->suutOwnAuthKeyChangeLen = size;
                tm_snmp_memcpy(entry->suutOwnAuthKeyChange, buf, size);
                return TM_SNMP_ERR_NOERROR;
            case 8:
                entry->suutPrivProtocolLen = size;
                tm_snmp_memcpy(entry->suutPrivProtocol, obuf, size * sizeof(oid));
                return TM_SNMP_ERR_NOERROR;
            case 9:
                entry->suutPrivKeyChangeLen = size;
                tm_snmp_memcpy(entry->suutPrivKeyChange, buf, size);
                return TM_SNMP_ERR_NOERROR;
            case 10:
                entry->suutOwnPrivKeyChangeLen = size;
                tm_snmp_memcpy(entry->suutOwnPrivKeyChange, buf, size);
                return TM_SNMP_ERR_NOERROR;
            case 11:
                entry->suutPublicLen = size;
                tm_snmp_memcpy(entry->suutUuPublic, buf, size);
                return TM_SNMP_ERR_NOERROR;
            case 12:
                entry->suutStorageType = intp;
                return TM_SNMP_ERR_NOERROR;
            case 13:
                if(intp == TM_SNMP_ROWSTATUS_DESTROY)
                {
                    prior->suutNext = entry->suutNext;
                    tm_snmp_free(entry);
                }
                else
                    entry->suutStatus = intp;
                return TM_SNMP_ERR_NOERROR;
            default:
                return TM_SNMP_ERR_COMMITFAILED;	
        }
    }
    return TM_SNMP_ERR_COMMITFAILED;	
}

#endif /* TM_SNMP_AGENT_V3 */



/************************************************************
*
* FUNCTION: tfSetVacmSpinlock
*
* PURPOSE
*  modify vacmViewSpinlock value
*
* PARAMETERS:
*  action(IN)
*    pass number flag
*  var_val(IN)
*    pointer to the value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of *var_val
*  name(IN)
*    variable's oid
*  name_len(IN)
*    variable's oid length
*
* RETURNS
*  One of #define'd SNMP errors (including SNMP_ERR_NOERROR)
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfSetVacmSpinlock (int action, unsigned char *var_val,
                   unsigned char var_val_type, int var_val_len, oid * name,
                   int name_len)
{
    int length = 1000;
    long intp;
    int err;

/**
    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetVacmSpinLock", action);
**/
    if ((err = tfProcessInt (var_val, &length, &var_val_type, &intp))
        != TM_SNMP_ERR_NOERROR)
        return err;
/*    tm_snmp_log_msg2 ( "%s: value = %ld\n", "tfSetVacmSpinLock", intp); */

    if ((unsigned long) intp
        != ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpVacmSpinLock.svslViewSpinLock)
    {
        tm_snmp_log_msg1 ("%s: wrong value\n", "tfSetVacmSpinLock");
        return TM_SNMP_ERR_INCONSISTENTVALUE;
    }

    if (action != TM_SNMP_COMMIT)
        return TM_SNMP_ERR_NOERROR;
    return tfWriteVacmSpinlock ();
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfWriteVacmSpinlock
*
* PURPOSE
*  Increment vacmViewSpinlock
*
* PARAMETERS:
*  None
*
* RETURNS
*  SNMP_ERR_NOERROR
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfWriteVacmSpinlock (void)
{
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpVacmSpinLock.svslViewSpinLock++;
    return TM_SNMP_ERR_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */


/************************************************************
*
* FUNCTION: tfSetUsrSpinlock
*
* PURPOSE
*  modify usmUserSpinlock value
*
* PARAMETERS:
*  action(IN)
*    pass number flag
*  var_val(IN)
*    pointer to the value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of *var_val
*  name(IN)
*    variable's oid
*  name_len(IN)
*    variable's oid length
*
* RETURNS
*  One of #define'd SNMP errors (including SNMP_ERR_NOERROR)
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfSetUsrSpinlock (int action, unsigned char *var_val,
                  unsigned char var_val_type, int var_val_len, oid * name,
                  int name_len)
{
    int length = 1000;
    long intp;
    int err;

/**
    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetUsrSpinlock", action);
**/
    if ((err = tfProcessInt (var_val, &length, &var_val_type, &intp))
        != TM_SNMP_ERR_NOERROR)
        return err;
/**
    tm_snmp_log_msg2 (
        "%s: value = %ld\n", "tfSetUsrSpinlock", intp);
**/

    if ((unsigned long) intp
        != ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpUsmStats.susUserSpinLock)
    {
        tm_snmp_log_msg3 ("%s: wrong value, was %d, is %d", "tfSetUsrSpinlock",
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpUsmStats.susUserSpinLock, intp);
        return TM_SNMP_ERR_INCONSISTENTVALUE;
    }

    if (action != TM_SNMP_COMMIT)
        return TM_SNMP_ERR_NOERROR;
    return tfWriteUsrSpinlock ();
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfWriteUsrSpinlock
*
* PURPOSE
*  Increment usmUserSpinlock
*
* PARAMETERS:
*  None
*
* RETURNS
*  SNMP_ERR_NOERROR
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static int
tfWriteUsrSpinlock (void)
{
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpUsmStats.susUserSpinLock++;
    return TM_SNMP_ERR_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */



#ifdef TM_SNMP_AGENT_V3
unsigned char *
tfVarSetSerialNo (struct tsSnmpVariable *vp, oid * name, int *length,
               int exact, int *var_len,
               int (**write_method) (int action, unsigned char *var_val,
                                     unsigned char var_val_type,
                                     int var_val_len, oid * name, int length),
               int (**create_method) (oid * index, int index_length,
                                      oid status),
               int (**delete_method) (oid * index, int index_length))
{
    *write_method = tfSetSerialNo;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    switch (vp->svarMagic)
    {
    case TM_MIB_SNMPSETSERIALNO:
        *var_len = sizeof(long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpLongReturn =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpV3Tables.snmpSetSerialNo.snmpSetSerialNo;
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn ;
    default:
        return (unsigned char *) 0;
    }
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
int
tfSetSerialNo (int action, unsigned char *var_val,
                   unsigned char var_val_type, int var_val_len, oid * name,
                   int name_len)
{
    int length = 1000;
    long intp;
    int err;
    char prog[40];

    tm_snmp_strcpy (prog, "tfSetSerialNo");

/*    tm_snmp_log_msg2 ("%s: action = %d\n", prog, action); */

    if ((err = tfProcessInt (var_val, &length, &var_val_type, &intp))
        != TM_SNMP_ERR_NOERROR)
        return err;
/*    tm_snmp_log_msg2 ("%s: value = %ld\n", prog, intp); */

    if ((int) intp != ((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpV3Tables.snmpSetSerialNo.snmpSetSerialNo)
    {
        tm_snmp_log_msg1 ("%s: wrong value\n", prog);
        return TM_SNMP_ERR_INCONSISTENTVALUE;
    }

    if (action != TM_SNMP_COMMIT)
        return TM_SNMP_ERR_NOERROR;
    return tfWriteSerialNo ();
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
int
tfWriteSerialNo (void)
{
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpV3Tables.snmpSetSerialNo.snmpSetSerialNo++;
    return TM_SNMP_ERR_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */


