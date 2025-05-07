/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  MIB-II specific functions 
 * Filename:     trm2vars.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:20  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

/* ANSI includes */
#include <string.h> 

/* Intramodule includes */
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
static int tfWriteSystem (
    int, unsigned char *, unsigned char, int, oid *, int);

static int tfSetIp (int, unsigned char *, unsigned char, int, oid *, int);
static int tfSnmpEnableAuth (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfSetIfEntry (int, unsigned char *, unsigned char, int, oid *, int);
static int tfSetN2mEntry (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfSetTcpState (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfSetRouteEntry (
    int, unsigned char *, unsigned char, int, oid *, int);
static int tfSnmpSetAuth (int);
static long *tfSnmpGroupInfoGet (unsigned char);
static int wdebug (char *what, oid * name, int length);



/* static const tables */

/* macro definitions */
/***
#define IP2LONG(name,x)    ((ntohl((name)[(x)])&0x000000ff)<<24)| \
             ((ntohl((name)[(x)+1])&0x000000ff)<<16)| \
             ((ntohl((name)[(x)+2])&0x000000ff)<<8)| \
              (ntohl((name)[(x)+3])&0x000000ff)
***/

#define IP2LONG(name,x)    (ntohl(((name)[(x)]&0x000000ff)<<24))| \
             (ntohl(((name)[(x)+1]&0x000000ff)<<16))| \
             (ntohl(((name)[(x)+2]&0x000000ff)<<8))| \
              ntohl(((name)[(x)+3]&0x000000ff))

unsigned char *
tfVarSysOr (struct tsSnmpVariable *vp, oid * name, int *length,
             int exact, int *var_len,
             int (**write_method) (int action, unsigned char *var_val,
                                   unsigned char var_val_type, int var_val_len,
                                   oid * name, int length),
             int (**create_method) (oid * index, int index_length, oid status),
             int (**delete_method) (oid * index, int index_length))
{
/***
    oid newname[TM_SNMP_MAX_NAME_LEN];
***/
    oid *newname;
    int i;
    int result;

    newname = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!newname)
      return NULL;

    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    tm_snmp_memcpy((char *)newname, (char *)vp->svarName, 
        (int)vp->svarNameLen * sizeof(oid));
    for(i = 1; i <= NUM_SYSORENTRIES; i++)
    {
      newname[10] = (oid)i;
      result = tfCompare(name, *length, newname, (int)vp->svarNameLen + 1);
      if((exact && (result == 0)) || (!exact && (result < 0)))
        break;
    }
    if(i > NUM_SYSORENTRIES)
    {
        tm_snmp_free(newname);
      return NULL;
    }
    tm_snmp_memcpy((char *)name, (char *)newname, 
        ((int)vp->svarNameLen + 1) * sizeof(oid));
    *length = vp->svarNameLen + 1;
    *var_len = sizeof(long);
    if(vp->svarMagic == TM_MIB_SYSORID)
    {
      *var_len = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i-1].sysOridLen;
      tm_snmp_memcpy((char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpBufReturn,
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i-1].sysOrid,
            *var_len * sizeof(oid));
        tm_snmp_free(newname);
        return (unsigned char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpBufReturn  ;
    }
    else if(vp->svarMagic == TM_MIB_SYSORDESCR)
    {
      *var_len = tm_snmp_strlen(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            my_mib_sysor[i-1].sysOrdescription);
      tm_snmp_memcpy((char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpBufReturn,
          ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i-1].sysOrdescription, 
            *var_len); 
        tm_snmp_free(newname);
        return (unsigned char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpBufReturn  ;
    }
    else
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i-1].sysOruptime;
        tm_snmp_free(newname);
        return (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    }
}


/************************************************************
*
* FUNCTION: tfVarSystem
*
* PURPOSE
*  Obtain system group variables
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

unsigned char *
tfVarSystem (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
    int vlength;

    *write_method = tfWriteSystem;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_SYSTEM_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return (unsigned char *) 0;

    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;
    switch (vp->svarMagic)
    {
    case TM_MIB_VERSION_DESCR:
    case TM_MIB_SYSCONTACT:
    case TM_MIB_SYSNAME:
    case TM_MIB_SYSLOCATION:
    case TM_MIB_VERSION_ID:
        {
            char *hold_ptr;

            hold_ptr = (char *) tfSysGroupInfoGet (vp->svarMagic, &vlength);
            tm_snmp_bcpy ((char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                          snmpGlobalReturnU.snmpBufReturn,
                          (char *) hold_ptr, (int) vlength);
            *var_len = vlength
                / (vp->svarMagic == TM_MIB_VERSION_ID ? sizeof (oid) : 1);
            return (unsigned char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpGlobalReturnU.snmpBufReturn  ;
        }
    case TM_MIB_SYSORLASTCHANGE:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   = 0;
        return (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;

    case TM_MIB_UPTIME:
    case TM_MIB_IFNUMBER:
    case TM_MIB_SYSSERVICES:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            *tfSysGroupInfoGet (vp->svarMagic, &vlength);
        return (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    default:
        return (unsigned char *) 0;
    }
}

/************************************************************
*
* FUNCTION: tfWriteSystem
*
* PURPOSE
*  Set system group variables
*
* PARAMETERS:
*  action(IN)
*    pass number
*  var_val(IN)
*    value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of the variable
*  name(IN)
*    variable's OID
*  length(IN)
*    variable's OID length
*
* RETURNS
*  SNMP error (including SNMP_ERR_NOERROR)
*
*************************************************************/

static int
tfWriteSystem (
    int action, unsigned char *var_val,
    unsigned char var_val_type, int var_val_len, oid * name, int length)
{
/***
    unsigned char buf[MAX_STRING_LEN];
***/
    unsigned char *buf;
    int size;
    int err;
    struct tsMibSystem *mib_system;

    buf = (unsigned char *)tm_snmp_malloc(MAX_STRING_LEN * sizeof(char));
    if(!buf)
        return 0;

    mib_system = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSystem;

    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfWriteSystem", action);

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_SYSTEM_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
    {
        tm_snmp_free(buf);
        return 0;
    }
/**
    if (var_val_len > MAX_STRING_LEN + 2)
    {
        tm_snmp_free(buf);
        return TM_SNMP_ERR_WRONGLENGTH;
    }
**/
    size = /*MAX_STRING_LEN*/sizeof (buf);
    if ((err = tfProcessString (
        var_val, &var_val_len, &var_val_type, buf, MAX_STRING_LEN, &size,
        TM_SNMP_ASCII_STRING)) != TM_SNMP_ERR_NOERROR)
    {
        tm_snmp_free(buf);
        return err;
    }
/***
    if(size > 255)
    {
        tm_snmp_free(buf);
        return TM_SNMP_ERR_WRONGLENGTH;
    }
***/
    if (action != TM_SNMP_COMMIT)
    {
        tm_snmp_free(buf);
        return TM_SNMP_ERR_NOERROR;
    }
    buf[size] = 0;
/*    tm_snmp_log_msg2 ("%s: %s\n", "tfWriteSystem", buf); */

    switch ((char) name[7])
    {
    case 4:
        tm_snmp_strcpy (mib_system->sysContact, (const char *) buf);
        break;
    case 5:
        tm_snmp_strcpy (mib_system->sysName, (const char *) buf);
        break;
    case 6:
        tm_snmp_strcpy (mib_system->sysLocation, (const char *) buf);
        break;
    }
    tm_snmp_free(buf);
    return TM_SNMP_ERR_NOERROR;
}


/************************************************************
*
* FUNCTION: tfVarIfEntry
*
* PURPOSE
*  Obtain interfaces group variables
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
unsigned char *
tfVarIfEntry (
    struct tsSnmpVariable *vp, oid * name, int *length,
    int exact, int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
/***
    oid newname[TM_SNMP_MAX_NAME_LEN];
***/
    oid *newname;
    int interface;
    int result, if_number, vlength;

    newname = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!newname)
        return NULL;

    tm_snmp_bcpy ((char *) newname, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));
    if_number = tfGetNumberIfs ();
    for (interface = 1; interface <= if_number; interface++)
    {
        newname[10] = (oid) interface;
        result = tfCompare (name, *length, newname, (int) vp->svarNameLen + 1);
        if ((exact && (result == 0)) || (!exact && (result < 0)))
            break;
    }
    if (interface > if_number)
    {
        tm_snmp_free(newname);
        return NULL;
    }

    tm_snmp_bcpy ((char *) name, (char *) newname,
               ((int) vp->svarNameLen + 1) * sizeof (oid));
    *length = vp->svarNameLen + 1;
    *write_method = tfSetIfEntry;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    *var_len = sizeof (long);

    if (vp->svarMagic == TM_MIB_IFDESCR || vp->svarMagic == TM_MIB_IFPHYSADDR
        || vp->svarMagic == TM_MIB_IFSPECIFIC)
    {
        char *hold_ptr;
/** this is a kludge. Normally, since we send *varlen along,
    we should not zero out return_buf, but for some reason MG-SOFT
    puts a garbage in bytes following 1st two
    **/
/***
    if(vp->magic == IFSPECIFIC)
        snmp_bzero((char *)return_buf, sizeof(return_buf));
***/
        hold_ptr = (char *) tfIfGroupInfoGet (
            interface, vp->svarMagic, &vlength);
/*      snmp_bcpy((char *)return_buf, (char *)hold_ptr, (int)vlength); */
        if (vp->svarMagic == TM_MIB_IFSPECIFIC)
            tm_snmp_bcpy ((char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                          snmpGlobalReturnU.snmpBufReturn,
                       (char *) hold_ptr, (int) vlength * 4);
        else
            tm_snmp_bcpy ((char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                          snmpGlobalReturnU.snmpBufReturn,
                       (char *) hold_ptr, (int) vlength);
        *var_len = vlength;
        tm_snmp_free(newname);
        return (unsigned char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpBufReturn;
    }
    else
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn =
            *tfIfGroupInfoGet (interface, vp->svarMagic, &vlength);
        tm_snmp_free(newname);
        return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn  ;
    }
}

/************************************************************
*
* FUNCTION: tfVarIpNetToMediaTable
*
* PURPOSE
*  Obtain atTable and ipNetToMediaTable variables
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
unsigned char *
tfVarIpNetToMediaTable (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
    int (**write_method) (int action,
                          unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name,
                          int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
    int i;
    int at_shift;
/**
    oid current[TM_SNMP_MAX_NAME_LEN];
    struct tsMib2IpNetToMediaEntry n2m_table;
**/
    oid *current;
    struct tsMib2IpNetToMediaEntry *n2m_table;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return (unsigned char *) 0;
    n2m_table = (struct tsMib2IpNetToMediaEntry *)
        tm_snmp_malloc(sizeof(struct tsMib2IpNetToMediaEntry));
    if(!n2m_table)
    {
        tm_snmp_free(current);
        return (unsigned char *) 0;
    }
    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_IP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
    {
        tm_snmp_free(current);
        tm_snmp_free(n2m_table);
        return (unsigned char *) 0;
    }
    tm_snmp_bcpy ((char *) current, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));

    n2m_table->n2mIfIndex = (exact ? name[10] : 0);
    if(name[6] != 4)
    {
        at_shift = 1;
        n2m_table->n2mNetAddr = (exact ? IP2LONG (name, 12) : 0);
    }
    else
    {
        at_shift = 0;
        n2m_table->n2mNetAddr = (exact ? IP2LONG (name, 11) : 0);
    }
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    *write_method = tfSetN2mEntry;

    for (;;)
    {
       unsigned char local_a[4];

       if (!tfN2mTableEntryGet (exact, n2m_table))
        {
            tm_snmp_free(current);
            tm_snmp_free(n2m_table);
            break;
        }
        tm_snmp_memcpy(local_a, &(n2m_table->n2mNetAddr), sizeof(ttIpAddress));
        *(current + 10) = n2m_table->n2mIfIndex;
        if(at_shift)
            *(current + 11) = 1;
        *(current + 11 + at_shift) = (oid)local_a[0];
        *(current + 12 + at_shift) = (oid)local_a[1];
        *(current + 13 + at_shift) = (oid)local_a[2];
        *(current + 14 + at_shift) = (oid)local_a[3];
/**
        current[10] = n2m_table.n2mIfIndex;
        if(at_shift)
            current[11] = 1;
        current[11 + at_shift] = (0xff000000L & n2m_table.n2mNetAddr) >> 24;
        current[12 + at_shift] = (0x00ff0000L & n2m_table.n2mNetAddr) >> 16;
        current[13 + at_shift] = (0x0000ff00L & n2m_table.n2mNetAddr) >> 8;
        current[14 + at_shift] = 0x000000ffL & n2m_table.n2mNetAddr;
**/
        if ((exact && tfCompare (current, 15 + at_shift, name, *length) == 0)
            || (!exact && tfCompare (current, 15 + at_shift, name, *length) > 0))
        {
            *length = 15 + at_shift;
            for (i = 0; i < 15 + at_shift; i++)
                name[i] = *(current + i);
/**************** 032302
            *write_method = tfSetN2mEntry;
*********************/
            *var_len = sizeof (long);
            switch (vp->svarMagic)
            {
            case TM_MIB_IPNETTOMEDIAIFINDEX:
            case TM_MIB_ATIFINDEX:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = n2m_table->n2mIfIndex;
                tm_snmp_free(current);
                tm_snmp_free(n2m_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;

            case TM_MIB_IPNETTOMEDIAPHYSADDR:
            case TM_MIB_ATPHYSADDR:
                *var_len = 6;
                tm_snmp_bcpy (
                    (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn,
                    (char *) n2m_table->n2mPhysAddr, 6);
                tm_snmp_free(current);
                tm_snmp_free(n2m_table);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn  ;

            case TM_MIB_IPNETTOMEDIAIPADDR:
            case TM_MIB_ATNETADDR:
                tm_snmp_memcpy(
                    (char*) (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), local_a, sizeof(ttIpAddress));
/**
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = n2m_table.n2mNetAddr;
**/
                tm_snmp_free(current);
                tm_snmp_free(n2m_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;

            case TM_MIB_IPNETTOMEDIATYPE:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = n2m_table->n2mType;
                tm_snmp_free(current);
                tm_snmp_free(n2m_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;

            default:
                tm_snmp_free(current);
                tm_snmp_free(n2m_table);
                return (unsigned char *) 0;
            }
        }
        if (exact)
        {
            tm_snmp_free(current);
            tm_snmp_free(n2m_table);
            return (unsigned char *) 0;
        }
    }
    return (unsigned char *) 0;
}

/************************************************************
*
* FUNCTION: tfVarIp
*
* PURPOSE
*  Obtain ip group variables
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
unsigned char *
tfVarIp (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tfSetIp;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_IP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return (unsigned char *) 0;

    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpLongReturn   =
        *tfIpGroupInfoGet (vp->svarMagic);
    return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn  ;
}

/************************************************************
*
* FUNCTION: tfVarIpRouteEntry
*
* PURPOSE
*  Obtain ipRouteTable variables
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
unsigned char *
tfVarIpRouteEntry (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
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
    struct tsMib2IpRouteEntry ip_route_table;
**/

    oid *current;
    struct tsMib2IpRouteEntry *ip_route_table;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return (unsigned char *) 0;
    ip_route_table = (struct tsMib2IpRouteEntry *)
        tm_snmp_malloc(sizeof(struct tsMib2IpRouteEntry));
    if(!ip_route_table)
    {
        tm_snmp_free(current);
        return (unsigned char *) 0;
    }

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_IP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
    {
        tm_snmp_free(current);
        tm_snmp_free(ip_route_table);
        return (unsigned char *) 0;
    }
    tm_snmp_bcpy ((char *) current, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));

    ip_route_table->ipRouteDest = (exact ? IP2LONG (name, 10) : 0xffffffff/*0*/);
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    *write_method = tfSetRouteEntry;

    for (;;)
    {
        unsigned char local_a[4];
        if (!tfIpRouteTableEntryGet (exact, ip_route_table))
        {
            tm_snmp_free(current);
            tm_snmp_free(ip_route_table);
            break;
        }
        tm_snmp_memcpy(local_a, &(ip_route_table->ipRouteDest), sizeof(ttIpAddress));
        *(current + 10) = (oid)local_a[0];
        *(current + 11) = (oid)local_a[1];
        *(current + 12) = (oid)local_a[2];
        *(current + 13) = (oid)local_a[3];
/**

        current[10] = (oid) ((0xff000000L & ip_route_table.ipRouteDest) >> 24);
        current[11] = (oid) ((0x00ff0000L & ip_route_table.ipRouteDest) >> 16);
        current[12] = (oid) ((0x0000ff00L & ip_route_table.ipRouteDest) >> 8);
        current[13] = (oid) (0x000000ffL & ip_route_table.ipRouteDest);
**/
        if ((exact && tfCompare (current, 14, name, *length) == 0) ||
            (!exact && tfCompare (current, 14, name, *length) > 0))
        {
            *length = 14;
            for (i = 0; i < 14; i++)
                name[i] = current[i];
/***************** 032302
            *write_method = tfSetRouteEntry;
***********************/
            *var_len = sizeof (long);
            i = 0;
            switch (vp->svarMagic)
            {
            case TM_MIB_IPROUTEDEST:
                tm_snmp_memcpy(
                    (char*) (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), local_a, sizeof(ttIpAddress));
/**
               ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn
                    = ip_route_table.ipRouteDest;
**/
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPROUTEIFINDEX:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = ip_route_table->ipRouteIfIndex;
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPROUTEMETRIC5:
                i++;
            case TM_MIB_IPROUTEMETRIC4:
                i++;
            case TM_MIB_IPROUTEMETRIC3:
                i++;
            case TM_MIB_IPROUTEMETRIC2:
                i++;
            case TM_MIB_IPROUTEMETRIC1:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn
                    = ip_route_table->ipRouteMetric[i];
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPROUTENEXTHOP:
                tm_snmp_memcpy(
                    (char *)(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), &(ip_route_table->ipRouteNextHop),
                    sizeof(ttIpAddress));
/***
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = ip_route_table.ipRouteNextHop;
***/
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPROUTETYPE:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = ip_route_table->ipRouteType;
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPROUTEPROTO:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = ip_route_table->ipRouteProto;
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPROUTEAGE:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = ip_route_table->ipRouteAge;
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPROUTEMASK:
                 tm_snmp_memcpy(
                    (char *)(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), &(ip_route_table->ipRouteMask),
                    sizeof(ttIpAddress));
/***
               ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = ip_route_table.ipRouteMask;
***/
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPROUTEINFO:
                *var_len = (int) ip_route_table->ipRouteInfoLen;
                tm_snmp_bcpy (
                    (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn  ,
                    (char *) ip_route_table->ipRouteInfo,
                    (int) ip_route_table->ipRouteInfoLen * sizeof (oid));
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *)
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn  ;
            default:
                tm_snmp_free(current);
                tm_snmp_free(ip_route_table);
                return (unsigned char *) 0;
            }
        }
        if(exact)
        {
            tm_snmp_free(current);
            tm_snmp_free(ip_route_table);
            break;
        }

    }
    return (unsigned char *) 0;
}

/************************************************************
*
* FUNCTION: tfVarSnmp
*
* PURPOSE
*  Obtain snmp group variables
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

unsigned char *
tfVarSnmp (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tfSnmpEnableAuth;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_SNMP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return (unsigned char *) 0;

    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpLongReturn   =
        *tfSnmpGroupInfoGet (vp->svarMagic);
    return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn  ;
}

/************************************************************
*
* FUNCTION: tfVarUdpListener
*
* PURPOSE
*  Obtain udpListener table variables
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
unsigned char *
tfVarUdpListener (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name,
                          int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
    int i;
/***
    oid current[TM_SNMP_MAX_NAME_LEN];
    struct tsMib2UdpListener udp_table;
***/
    oid *current;
    struct tsMib2UdpListener *udp_table;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return (unsigned char *) 0;
    udp_table = (struct tsMib2UdpListener *)
        tm_snmp_malloc(sizeof(struct tsMib2UdpListener));
    if(!udp_table)
    {
        tm_snmp_free(current);
        return (unsigned char *) 0;
    }


    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_UDP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
    {
        tm_snmp_free(current);
        tm_snmp_free(udp_table);
        return (unsigned char *) 0;
    }
    tm_snmp_bcpy ((char *) current, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));

    udp_table->udpLocalAddr = (exact ? IP2LONG (name, 10) : 0);
    udp_table->udpLocalPort = (exact ? ntohs(name[14]) : 0);
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    *write_method = tm_snmp_write_null_method;

    for (;;)
    {
        unsigned char local_a[4];

        if (!tfUdpTableEntryGet (exact, udp_table))
        {
            tm_snmp_free(current);
            tm_snmp_free(udp_table);
            break;
        }
        tm_snmp_memcpy(local_a, &(udp_table->udpLocalAddr), sizeof(ttIpAddress));
        *(current + 10) = (oid)local_a[0];
        *(current + 11) = (oid)local_a[1];
        *(current + 12) = (oid)local_a[2];
        *(current + 13) = (oid)local_a[3];
        *(current + 14) = (oid)(ntohs(udp_table->udpLocalPort));
/**
        current[13] = (0xff000000L & udp_table.udpLocalAddr) >> 24;
        current[12] = (0x00ff0000L & udp_table.udpLocalAddr) >> 16;
        current[11] = (0x0000ff00L & udp_table.udpLocalAddr) >> 8;
        current[10] = 0x000000ffL & udp_table.udpLocalAddr;
        current[14] = udp_table.udpLocalPort;
**/
        if ((exact && tfCompare (current, 15, name, *length) == 0) ||
            (!exact && tfCompare (current, 15, name, *length) > 0))
        {
            *length = 15;
            for (i = 0; i < 15; i++)
                name[i] = current[i];
/******************* 032302
            *write_method = tm_snmp_write_null_method;
*************************/
            *var_len = sizeof (long);
            switch (vp->svarMagic)
            {
            case TM_MIB_UDPLOCALADDR:
                tm_snmp_memcpy(
                    (char*) (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), local_a, sizeof(ttIpAddress));
/**
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn
                    = udp_table.udpLocalAddr;
**/
                tm_snmp_free(current);
                tm_snmp_free(udp_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_UDPLOCALPORT:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn 
                    = *(current + 14)/*udp_table.udpLocalPort*/;
                tm_snmp_free(current);
                tm_snmp_free(udp_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            default:
                tm_snmp_free(current);
                tm_snmp_free(udp_table);
                return (unsigned char *) 0;
            }
        }
        if(exact)
        {
            tm_snmp_free(current);
            tm_snmp_free(udp_table);
            break;
        }

    }
    return (unsigned char *) 0;
}

/************************************************************
*
* FUNCTION: tfVarTcpConnState
*
* PURPOSE
*  Obtain tcpConnState table variables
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

unsigned char *
tfVarTcpConnState (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type,
                          int var_val_len, oid * name,
                          int length),
    int (**create_method) (oid * index, int index_length,
                           oid status),
    int (**delete_method) (oid * index, int index_length))
{
/***
    oid current[TM_SNMP_MAX_NAME_LEN];
    struct tsMib2TcpConnection tcp_table;
***/
    int i;
    oid *current;
    struct tsMib2TcpConnection *tcp_table;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return (unsigned char *) 0;
    tcp_table = (struct tsMib2TcpConnection *)
        tm_snmp_malloc(sizeof(struct tsMib2TcpConnection));
    if(!tcp_table)
    {
        tm_snmp_free(current);
        return (unsigned char *) 0;
    }


    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_TCP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
    {
        tm_snmp_free(current);
        tm_snmp_free(tcp_table);
        return (unsigned char *) 0;
    }

    tm_snmp_bcpy (
        (char *) current, (char *) vp->svarName,
        (int) vp->svarNameLen * sizeof (oid));

    tcp_table->tcpConnLocalAddr = (exact ? IP2LONG (name, 10) : 0);
    tcp_table->tcpConnLocalPort = (exact ? ntohs(name[14]) : 0);
    tcp_table->tcpConnRemoteAddr = (exact ? IP2LONG (name, 15) : 0);
    tcp_table->tcpConnRemotePort = (exact ? ntohs(name[19]) : 0);
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    *write_method = tfSetTcpState;

    for (;;)
    {
        unsigned char local_a[4];
        unsigned char remote_a[4];

        if (!tfTcpTableEntryGet (exact, tcp_table))
        {
            tm_snmp_free(current);
            tm_snmp_free(tcp_table);
            break;
        }

        tm_snmp_memcpy(local_a, &(tcp_table->tcpConnLocalAddr), sizeof(ttIpAddress));
        tm_snmp_memcpy(remote_a, &(tcp_table->tcpConnRemoteAddr), sizeof(ttIpAddress));
        *(current + 10) = (oid)local_a[0];
        *(current + 11) = (oid)local_a[1];
        *(current + 12) = (oid)local_a[2];
        *(current + 13) = (oid)local_a[3];
        *(current + 15) = (oid)remote_a[0];
        *(current + 16) = (oid)remote_a[1];
        *(current + 17) = (oid)remote_a[2];
        *(current + 18) = (oid)remote_a[3];
        *(current + 14) = (oid)(ntohs(tcp_table->tcpConnLocalPort));
        *(current + 19) = (oid)(ntohs(tcp_table->tcpConnRemotePort));
/***
        current[10] = (oid) ((0xff000000L & tcp_table.tcpConnLocalAddr) >> 24);
        current[11] = (oid) ((0x00ff0000L & tcp_table.tcpConnLocalAddr) >> 16);
        current[12] = (oid) ((0x0000ff00L & tcp_table.tcpConnLocalAddr) >> 8);
        current[13] = (oid) (0x000000ffL & tcp_table.tcpConnLocalAddr);
        current[14] = (oid) tcp_table.tcpConnLocalPort;
        current[15] = (oid) ((0xff000000L 
                              & tcp_table.tcpConnRemoteAddr) >> 24);
        current[16] = (oid) ((0x00ff0000L 
                              & tcp_table.tcpConnRemoteAddr) >> 16);
        current[17] = (oid) ((0x0000ff00L & tcp_table.tcpConnRemoteAddr) >> 8);
        current[18] = (oid) (0x000000ffL & tcp_table.tcpConnRemoteAddr);
        current[19] = (oid) tcp_table.tcpConnRemotePort;
***/
        if ((exact && tfCompare (current, 20, name, *length) == 0) ||
            (!exact && tfCompare (current, 20, name, *length) > 0))
        {
            *length = 20;
            for (i = 0; i < 20; i++)
                name[i] = current[i];
/***************** 032302
            *write_method = tfSetTcpState;
*************************/
            *var_len = sizeof (long);
            switch (vp->svarMagic)
            {
            case TM_MIB_TCPCONNSTATE:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = tcp_table->tcpConnState;
                tm_snmp_free(current);
                tm_snmp_free(tcp_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_TCPCONNLOCALADDR:
                tm_snmp_memcpy(
                    (char*) (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), local_a, sizeof(ttIpAddress));
/**
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn =
                    tcp_table.tcpConnLocalAddr;
**/
                tm_snmp_free(current);
                tm_snmp_free(tcp_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_TCPCONNLOCALPORT:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = *(current + 14)
/**                 tcp_table.tcpConnLocalPort*/;
                tm_snmp_free(current);
                tm_snmp_free(tcp_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_TCPCONNREMADDR:
                tm_snmp_memcpy(
                    (char*) (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), remote_a, sizeof(ttIpAddress));
/**
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn =
                    tcp_table.tcpConnRemoteAddr;
**/
                tm_snmp_free(current);
                tm_snmp_free(tcp_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_TCPCONNREMPORT:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn = *(current + 19)
/**                 tcp_table.tcpConnRemotePort*/;
                tm_snmp_free(current);
                tm_snmp_free(tcp_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            default:
                tm_snmp_free(current);
                tm_snmp_free(tcp_table);
                return NULL;
            }
        }
        if(exact)
        {
            tm_snmp_free(current);
            tm_snmp_free(tcp_table);
            break;
        }

    }
    return (unsigned char *) 0;
}

/************************************************************
*
* FUNCTION: tfVarIpAddrEntry
*
* PURPOSE
*  Obtain ipAddrEntry  table variables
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
unsigned char *
tfVarIpAddrEntry (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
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
    struct tsMib2IpAddrEntry ip_addr_table;
**/
    oid *current;
    struct tsMib2IpAddrEntry *ip_addr_table;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return (unsigned char *) 0;
    ip_addr_table = (struct tsMib2IpAddrEntry *)
        tm_snmp_malloc(sizeof(struct tsMib2IpAddrEntry));
    if(!ip_addr_table)
    {
        tm_snmp_free(current);
        return (unsigned char *) 0;
    }


    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_IP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
    {
        tm_snmp_free(current);
        tm_snmp_free(ip_addr_table);
        return (unsigned char *) 0;
    }

    tm_snmp_bcpy ((char *) current, (char *) vp->svarName,
               (int) vp->svarNameLen * sizeof (oid));
    ip_addr_table->ipAdEntAddr = (exact ? IP2LONG (name, 10) : 0);

    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    *write_method = tm_snmp_write_null_method;

    for (;;)
    {
       unsigned char local_a[4];

       if (!tfIpAddrTableEntryGet (exact, ip_addr_table))
       {
           tm_snmp_free(current);
           tm_snmp_free(ip_addr_table);
           break;
       }
        tm_snmp_memcpy(local_a, &(ip_addr_table->ipAdEntAddr), sizeof(ttIpAddress));
        *(current + 10) = (oid)local_a[0];
        *(current + 11) = (oid)local_a[1];
        *(current + 12) = (oid)local_a[2];
        *(current + 13) = (oid)local_a[3];
/**
        current[10] = (oid) ((0xff000000L & ip_addr_table.ipAdEntAddr) >> 24);
        current[11] = (oid) ((0x00ff0000L & ip_addr_table.ipAdEntAddr) >> 16);
        current[12] = (oid) ((0x0000ff00L & ip_addr_table.ipAdEntAddr) >> 8);
        current[13] = (oid) (0x000000ffL & ip_addr_table.ipAdEntAddr);
**/
        if ((exact && tfCompare (current, 14, (oid *) name, *length) == 0) ||
            (!exact && tfCompare (current, 14, name, *length) > 0))
        {
            *length = 14;
            for (i = 0; i < 14; i++)
                name[i] = current[i];
/****************** 032302
            *write_method = tm_snmp_write_null_method;
************************/
            *var_len = sizeof (long);
            switch (vp->svarMagic)
            {
            case TM_MIB_IPADADDR:
                tm_snmp_memcpy(
                    (char*) (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), local_a, sizeof(ttIpAddress));
/**
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn =
                    htonl (ip_addr_table.ipAdEntAddr);
**/
                tm_snmp_free(current);
                tm_snmp_free(ip_addr_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPADIFINDEX:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn =
                    ip_addr_table->ipAdEntIfIndex;
                tm_snmp_free(current);
                tm_snmp_free(ip_addr_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPADNETMASK:
                tm_snmp_memcpy(
                    (char *)(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpBufReturn), &(ip_addr_table->ipAdEntNetMask),
                    sizeof(ttIpAddress));
/***
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn =
                    htonl (ip_addr_table->ipAdEntNetMask);
***/
                tm_snmp_free(current);
                tm_snmp_free(ip_addr_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPADBCASTADDR:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn =
                    ip_addr_table->ipAdEntBcastAddr;
                tm_snmp_free(current);
                tm_snmp_free(ip_addr_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            case TM_MIB_IPADREASMMAXSIZE:
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn =
                    ip_addr_table->ipAdEntReasmMaxSize;
                tm_snmp_log_msg1(
                    "reasm max siz = %d\n",
                    (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                     snmpGlobalReturnU.snmpLongReturn ));
                tm_snmp_free(current);
                tm_snmp_free(ip_addr_table);
                return (unsigned char *)
                    &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpGlobalReturnU.snmpLongReturn  ;
            default:
                tm_snmp_free(current);
                tm_snmp_free(ip_addr_table);
                return (unsigned char *) 0;
            }
        }
        if(exact)
        {
            tm_snmp_free(current);
            tm_snmp_free(ip_addr_table);
            break;
        }

    }
    return (unsigned char *) 0;
}

/************************************************************
*
* FUNCTION: tfVarIcmp
*
* PURPOSE
*  Obtain icmp group variables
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
unsigned char *
tfVarIcmp (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_ICMP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return (unsigned char *) 0;

    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpLongReturn   =
        *tfIcmpGroupInfoGet (vp->svarMagic);
    return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn  ;
}

/************************************************************
*
* FUNCTION: tfVarTcp
*
* PURPOSE
*  Obtain tcp group variables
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
unsigned char *
tfVarTcp (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_TCP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return (unsigned char *) 0;

    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpLongReturn   =
        *tfTcpGroupInfoGet (vp->svarMagic);
    return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn  ;
}

/************************************************************
*
* FUNCTION: tfVarUdp
*
* PURPOSE
*  Obtain udp group variables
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
unsigned char *
tfVarUdp (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len,
    int (**write_method) (int action, unsigned char *var_val,
                          unsigned char var_val_type, int var_val_len,
                          oid * name, int length),
    int (**create_method) (oid * index, int index_length, oid status),
    int (**delete_method) (oid * index, int index_length))
{
    *write_method = tm_snmp_write_null_method;
    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_UDP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return (unsigned char *) 0;

    if (!tfScalarHandler (vp, name, length, exact, var_len))
        return (unsigned char *) 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpLongReturn   =
        *tfUdpGroupInfoGet (vp->svarMagic);
    return (unsigned char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn  ;
}

/**********************************************************************/
#define IP_FORWARDING        1
#define IP_NOT_FORWARDING    2

/************************************************************
*
* FUNCTION: tfSetIp
*
* PURPOSE
*  Set ipForwarding variable
*
* PARAMETERS:
*  action(IN)
*    pass number
*  var_val(IN)
*    value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of the variable
*  name(IN)
*    variable's OID
*  length(IN)
*    variable's OID length
*
* RETURNS
*  SNMP error (including SNMP_ERR_NOERROR)
*
*************************************************************/
static int
tfSetIp (
    int action, unsigned char *var_val, unsigned char var_val_type,
    int var_val_len, oid * name, int length)
{
    long intp;

    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetIp", action);

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_IP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return 0;

    if (var_val_type != TM_SNMP_INTEGER)
    {
        tm_snmp_log_msg0 ("wrong type ipaddr\n");
        return TM_SNMP_ERR_WRONGTYPE;
    }
    if (!asn_parse_int (var_val, &length, &var_val_type, &intp, sizeof (int)))
    {
        tm_snmp_log_msg0 ("can't parse\n");
        return TM_SNMP_ERR_TOOBIG;
    }

    if (name[7] == 1)
        if ((int) intp != IP_FORWARDING && (int) intp != IP_NOT_FORWARDING)
        {
            tm_snmp_log_msg0 ("wrong value\n");
            return TM_SNMP_ERR_WRONGVALUE;
        }
    tm_snmp_log_msg2 (
        "%s: value = %ld\n", "tfSetIp", intp);
    if (name[7] == 2 && (((int) intp > 255) || ((int) intp < 1)))
    {
        tm_snmp_log_msg0 ("wrong value\n");
        return TM_SNMP_ERR_WRONGVALUE;
    }

    if (action != TM_SNMP_COMMIT)
        return TM_SNMP_ERR_NOERROR;

    return tfWriteIp ((int) name[7], intp);
}

/************************************************************
*
* FUNCTION: tfSetRouteEntry
*
* PURPOSE
*  Set routing table variables
*
* PARAMETERS:
*  action(IN)
*    pass number
*  var_val(IN)
*    value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of the variable
*  name(IN)
*    variable's OID
*  length(IN)
*    variable's OID length
*
* RETURNS
*  SNMP error (including SNMP_ERR_NOERROR)
*
*************************************************************/
static int
tfSetRouteEntry (
    int action, unsigned char *var_val, unsigned char var_val_type,
    int var_val_len, oid * name, int length)
{
    long intp;
    int size;

    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetRouteEntry", action);

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_IP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return 0;

    switch (name[9])
    {
    case 1:                    /* ipRouteDest          */
    case 7:                    /* ipRouteNextHop       */
    case 11:                   /* ipRouteMask          */
        if (var_val_type != TM_SNMP_IPADDRESS)
        {
            tm_snmp_log_msg0 ("wrong type ipaddr\n");
            return TM_SNMP_ERR_WRONGTYPE /*SNMP_ERR_BADVALUE */ ;
        }
        size = sizeof (long);
        break;
    default:
        if (var_val_type != TM_SNMP_INTEGER)
        {
            tm_snmp_log_msg0 ("wrong type int\n");
            return TM_SNMP_ERR_WRONGTYPE /*SNMP_ERR_BADVALUE */ ;
        }
        size = sizeof (int);
        break;
    }
    if (!asn_parse_int (var_val, &length, &var_val_type, &intp, size))
    {
        tm_snmp_log_msg0 ("can't parse\n");
        return TM_SNMP_ERR_TOOBIG;
    }
    if (name[9] == 8 /* ipRouteType */ )
    {
        if ((int) intp != TM_SNMP_RTE_TYPE_OTHER
            && (int) intp != TM_SNMP_RTE_TYPE_INVALID
            && (int) intp != TM_SNMP_RTE_TYPE_DIRECT
            && (int) intp != TM_SNMP_RTE_TYPE_INDIRECT)
        {
            tm_snmp_log_msg0 ("wrong value\n");
            return TM_SNMP_ERR_WRONGVALUE /*SNMP_ERR_BADVALUE */ ;
        }
    }

    if (action != TM_SNMP_COMMIT)
        return TM_SNMP_ERR_NOERROR;

/** 
The function  tfWriteIpRouteEntry() should handle correctly
not only an ordirary object change, but lso a routing table index
change ipRouteDest, i.e. when 1st argument == 2nd argument
**/
    return tfWriteIpRouteEntry (IP2LONG (name, 10), (int) name[9], intp);
}


/****************************************************/
#define TRAPS_ENABLED    1
#define TRAPS_DISABLED    2
/************************************************************
*
* FUNCTION: tfSnmpEnableAuth
*
* PURPOSE
*  Set snmpEnableAuthenTraps variable
*
* PARAMETERS:
*  action(IN)
*    pass number
*  var_val(IN)
*    value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of the variable
*  name(IN)
*    variable's OID
*  length(IN)
*    variable's OID length
*
* RETURNS
*  SNMP error (including SNMP_ERR_NOERROR)
*
*************************************************************/
static int
tfSnmpEnableAuth (
    int action, unsigned char *var_val,
    unsigned char var_val_type, int var_val_len, oid * name, int length)
{
    long intp;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_SNMP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
        return 0;

    if (var_val_type != TM_SNMP_INTEGER)
    {
        tm_snmp_log_msg1 ("%s: not integer\n", "tfSnmpEnableAuth");
        return TM_SNMP_ERR_WRONGTYPE;
    }

    if (!asn_parse_int (var_val, &length, &var_val_type, &intp, sizeof (int)))
    {
        tm_snmp_log_msg0 ("can't parse\n");
        return TM_SNMP_ERR_TOOBIG;
    }


    if ((int) intp != TRAPS_ENABLED && (int) intp != TRAPS_DISABLED)
    {
        tm_snmp_log_msg1 ("%s: wrong value\n", "tfSnmpEnableAuth");
        return TM_SNMP_ERR_WRONGVALUE;
    }

    if (action != TM_SNMP_COMMIT)
        return TM_SNMP_ERR_NOERROR;

    return tfSnmpSetAuth ((int) intp);
}

/************************************************************
*
* FUNCTION: tfSetTcpState
*
* PURPOSE
*  Set deleteTCB variable
*
* PARAMETERS:
*  action(IN)
*    pass number
*  var_val(IN)
*    value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of the variable
*  name(IN)
*    variable's OID
*  length(IN)
*    variable's OID length
*
* RETURNS
*  SNMP error (including SNMP_ERR_NOERROR)
*
*************************************************************/
static int
tfSetTcpState (
    int action, unsigned char *var_val, unsigned char var_val_type,
    int var_val_len, oid * name, int length)
{
    long intp;
    int n;
/**
    struct tsMib2TcpConnection tcp_conn_entry;
**/
    struct tsMib2TcpConnection *tcp_conn_entry;

    tcp_conn_entry = (struct tsMib2TcpConnection *)
        tm_snmp_malloc(sizeof(struct tsMib2TcpConnection));
    if(!tcp_conn_entry)
        return 0;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_TCP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
    {
        tm_snmp_free(tcp_conn_entry);
        return 0;
    }

    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetTcpState", action);
    tm_snmp_bzero (
        (char *) tcp_conn_entry, sizeof (struct tsMib2TcpConnection));
    tcp_conn_entry->tcpConnLocalAddr = IP2LONG (name, 10);
    tcp_conn_entry->tcpConnLocalPort = name[14];
    tcp_conn_entry->tcpConnRemoteAddr = IP2LONG (name, 15);
    tcp_conn_entry->tcpConnRemotePort = name[19];
    if (var_val_type != TM_SNMP_INTEGER)
    {
        tm_snmp_log_msg1 ("%s: not integer\n", "tfSetTcpState");
        tm_snmp_free(tcp_conn_entry);
        return TM_SNMP_ERR_WRONGTYPE;
    }

    if (!asn_parse_int (var_val, &length, &var_val_type, &intp, sizeof (int)))
    {
        tm_snmp_log_msg0 ("can't parse\n");
        tm_snmp_free(tcp_conn_entry);
        return TM_SNMP_ERR_TOOBIG;
    }

    tm_snmp_log_msg2 (
        "%s: value = %ld\n", "tfSetTcpState", intp);

    if ((int) intp != TM_SNMP_TCP_DELETE_TCB)
    {
        tm_snmp_log_msg1 ("%s: wrong value\n", "tfSetTcpState");
        tm_snmp_free(tcp_conn_entry);
        return TM_SNMP_ERR_WRONGVALUE;
    }

    if (action != TM_SNMP_COMMIT)
    {
        tm_snmp_free(tcp_conn_entry);
        return TM_SNMP_ERR_NOERROR;
    }
    tcp_conn_entry->tcpConnState = intp;
    n = tfWriteTcpState (tcp_conn_entry);
    tm_snmp_free(tcp_conn_entry);
    return n;
}

/****************************************************/
#define IF_ADMIN_STATUS_UP            1
#define IF_ADMIN_STATUS_DOWN        2
#define IF_ADMIN_STATUS_TESTING        3
/************************************************************
*
* FUNCTION: tfSetIfEntry
*
* PURPOSE
*  Set ifAdminStatus variable
*
* PARAMETERS:
*  action(IN)
*    pass number
*  var_val(IN)
*    value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of the variable
*  name(IN)
*    variable's OID
*  length(IN)
*    variable's OID length
*
* RETURNS
*  SNMP error (including SNMP_ERR_NOERROR)
*
*************************************************************/
static int
tfSetIfEntry (
    int action, unsigned char *var_val, unsigned char var_val_type,
    int var_val_len, oid * name, int length)
{
    long intp;

    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetIfEntry", action);

    if (var_val_type != TM_SNMP_INTEGER)
    {
        tm_snmp_log_msg1 (
            "%s: not INTEGER in IF group\n", "tfSetIfEntry");
        return TM_SNMP_ERR_WRONGTYPE;
    }

    if (!asn_parse_int (var_val, &length, &var_val_type, &intp, sizeof (int)))
    {
        tm_snmp_log_msg0 ("can't parse\n");
        return TM_SNMP_ERR_TOOBIG;
    }

    if ((int) intp != IF_ADMIN_STATUS_UP && (int) intp != IF_ADMIN_STATUS_DOWN
        && (int) intp != IF_ADMIN_STATUS_TESTING)
    {
        tm_snmp_log_msg1 ("%s: wrong value\n", "tfSetIfEntry");
        return TM_SNMP_ERR_WRONGVALUE;
    }

    tm_snmp_log_msg3 (
        "%s: row = %d, value = %ld\n", "tfSetIfEntry", 
        name[10], intp);

    if (action != TM_SNMP_COMMIT)
        return TM_SNMP_ERR_NOERROR;

    return tfWriteAdminStat (name[10] /*row */ , intp);
}

/************************************************************
*
* FUNCTION: tfSetN2mEntry
*
* PURPOSE
*  Set atTable and netToMediaTable variables
*
* PARAMETERS:
*  action(IN)
*    pass number
*  var_val(IN)
*    value to set
*  var_val_type(IN)
*    variable type
*  var_val_len(IN)
*    length of the variable
*  name(IN)
*    variable's OID
*  length(IN)
*    variable's OID length
*
* RETURNS
*  SNMP error (including SNMP_ERR_NOERROR)
*
*************************************************************/
static int
tfSetN2mEntry (
    int action, unsigned char *var_val, unsigned char var_val_type,
    int var_val_len, oid * name, int length)
{
/**
    unsigned char buf[MAX_STRING_LEN];
**/
    unsigned char *buf;
    long intp;
    int n;
    int size = MAX_STRING_LEN/*sizeof (buf)*/;
/**
    struct tsMib2IpNetToMediaEntry n2m_old_table, n2m_new_table;
**/
    struct tsMib2IpNetToMediaEntry *n2m_old_table, *n2m_new_table;

    buf = (unsigned char *)tm_snmp_malloc(MAX_STRING_LEN * sizeof(char));
    if(!buf)
        return 0;
    n2m_old_table = (struct tsMib2IpNetToMediaEntry *)
        tm_snmp_malloc(sizeof(struct tsMib2IpNetToMediaEntry));
    if(!n2m_old_table)
    {
        tm_snmp_free(buf);
        return 0;
    }
    n2m_new_table = (struct tsMib2IpNetToMediaEntry *)
        tm_snmp_malloc(sizeof(struct tsMib2IpNetToMediaEntry));
    if(!n2m_new_table)
    {
        tm_snmp_free(buf);
        tm_snmp_free(n2m_old_table);
        return 0;
    }

    tm_snmp_log_msg2 (
        "%s: action = %d\n", "tfSetN2mEntry", action);

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_IP_GROUP
        || ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status
        == TM_SNMP_NO_MIB2_GROUPS)
    {
        tm_snmp_free(buf);
        tm_snmp_free(n2m_old_table);
        tm_snmp_free(n2m_new_table);
        return 0;
    }

    tm_snmp_bzero (
        (char *) n2m_new_table, sizeof (struct tsMib2IpNetToMediaEntry));
    n2m_old_table->n2mIfIndex = name[10];
    n2m_old_table->n2mNetAddr = IP2LONG (name, 11);

    if(name[6] != 4)
        n2m_old_table->n2mNetAddr = IP2LONG (name, 12);

    switch (name[9])
    {
    case 1:    /** atIfIndex, ipNetToMediaIfIndex         **/
        if (var_val_type != TM_SNMP_INTEGER)
        {
            tm_snmp_log_msg0 ("not string\n");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_WRONGTYPE;
        }
        if (!asn_parse_int (var_val, &length, &var_val_type,
                            &intp, sizeof (int)))
        {
            tm_snmp_log_msg0 ("can't parse\n");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_TOOBIG;
        }
        if (intp <= 0)
        {
            tm_snmp_log_msg0 ("wrong value\n");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_WRONGVALUE;
        }
        n2m_new_table->n2mIfIndex = intp;
        break;
    case 2:    /** atPhysAddress, ipNetToMediaPhysAddress     **/
        if (var_val_type != TM_SNMP_STRING)
        {
            tm_snmp_log_msg0 ("not string\n");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_WRONGTYPE;
        }
/**************
        if(var_val_len != 6)
            {
            tm_snmp_log_msg1("invalid length %d\n",
            var_val_len);
            return SNMP_ERR_WRONGLENGTH;
            }
*****************/
        if (!(asn_parse_string (
            var_val, (int *) &var_val_len, (unsigned char *) &var_val_type,
            buf, (int *) &size)))
        {
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_TOOBIG;
        }
        tm_snmp_bcpy (
            (char *) n2m_new_table->n2mPhysAddr, (char *) buf, size/*var_val_len*/);
        break;
    case 3:    /** atNetAddress, ipNetToMediaNetAddress     **/
        if (var_val_type != TM_SNMP_IPADDRESS)
        {
            tm_snmp_log_msg0 ("not IP address\n");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return /*SNMP_ERR_BADVALUE */ TM_SNMP_ERR_WRONGTYPE;
        }
        if (!asn_parse_int (var_val, &length, &var_val_type,
                            &intp, sizeof (long)))
        {
            tm_snmp_log_msg0 ("can't parse\n");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_TOOBIG;
        }
        n2m_new_table->n2mNetAddr = intp;
        break;
    case 4:    /** ipNetToMediaType         **/
        if (var_val_type != TM_SNMP_INTEGER)
        {
            tm_snmp_log_msg0 ("not string\n");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_WRONGTYPE;
        }
        if (!asn_parse_int (var_val, &length, &var_val_type,
                            &intp, sizeof (int)))
        {
            tm_snmp_log_msg0 ("can't parse\n");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_TOOBIG;
        }
        if ((int) intp != TM_SNMP_N2M_TYPE_OTHER
            && (int) intp != TM_SNMP_N2M_TYPE_INVALID
            && (int) intp != TM_SNMP_N2M_TYPE_DYNAMIC
            && (int) intp != TM_SNMP_N2M_TYPE_STATIC)
        {
            tm_snmp_log_msg1 ("%s: wrong value\n", "tfSetN2mEntry");
            tm_snmp_free(buf);
            tm_snmp_free(n2m_old_table);
            tm_snmp_free(n2m_new_table);
            return TM_SNMP_ERR_WRONGVALUE;
        }
        n2m_new_table->n2mType = intp;
        break;
    }
    if (action != TM_SNMP_COMMIT)
    {
        tm_snmp_free(buf);
        tm_snmp_free(n2m_old_table);
        tm_snmp_free(n2m_new_table);
        return TM_SNMP_ERR_NOERROR;
    }

/** 
The function  tfWriteN2mEntry() should handle correctly
not only an ordirary object change, but lso a n2mtable table index
change {atIfIndex, atNetAddress}, or {ipNetToMediaIfIndex,
ipNetToMediaNetAddress}, i.e. when when one of or both index and
net_addr in n2m_old_table equal to those in n2m_new_table
**/
    n = tfWriteN2mEntry (n2m_old_table, n2m_new_table);
    tm_snmp_free(buf);
    tm_snmp_free(n2m_old_table);
    tm_snmp_free(n2m_new_table);
    return n;
}

/************************************************************
*
* FUNCTION: tfScalarHandler
*
* PURPOSE
*  unify handling of scalars
*
* PARAMETERS:
*  vp(IN)
*    pointer to variable entry in 'variable' tree
*  name(IN)
*    input OID requested
*  length(IN/OUT)
*    length of input and output OIDs
*  exact(IN)
*    TRUE if an exact match was requested
*  var_len(OUT)
*    length of variable
*
* RETURNS
*  Pointer to the variable value if it is found, 0 otherwise
*
*************************************************************/


int
tfScalarHandler (
    struct tsSnmpVariable *vp, oid * name, int *length, int exact,
    int *var_len)
{
    int result;
/**
    oid current[TM_SNMP_MAX_NAME_LEN];
**/
    oid *current;

    current = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!current)
        return 0;

    tm_snmp_bcpy (
        (char *) current, (char *) vp->svarName,
        (int) vp->svarNameLen * sizeof (oid));
    current[vp->svarNameLen] = 0;
    result = tfCompare (name, *length, current, (int) vp->svarNameLen + 1);
    if ((exact && (result != 0)) || (!exact && (result >= 0)))
    {
        tm_snmp_free(current);
        return 0;
    }

    tm_snmp_bcpy (
        (char *) name, (char *) current,
        ((int) vp->svarNameLen + 1) * sizeof (oid));

    if (vp->svarName[4] == 2)       /* MIB-II */
    {
        switch (vp->svarName[6])
        {
        case 1:                /* system group */
        case 2:                /* IF group             */
        case 4:                /* IP group     */
        case 5:                /* ICMP group   */
        case 6:                /* TCP group    */
        case 7:                /* UDP group    */
        case 11:               /* SNMP group   */
            *length = vp->svarNameLen + 1;
            break;
        default:
            tm_snmp_free(current);
            return 0;
        }
    }
    else if (vp->svarName[4] == 6)  /* SNMPV2 */
    {
        switch (vp->svarName[6])
        {

        case 1:               /* snmpSetSerialNo     */
            *length = vp->svarNameLen + 1;
            break;

        case 10:               /* snmpFrameworkMIB     */
            *length = vp->svarNameLen + 1;
            break;

        case 11:               /* snmpMpdMIB     */
            *length = vp->svarNameLen + 1;
            break;

        case 15:               /* snmpUsmMIB   */
            *length = vp->svarNameLen + 1;
            break;
        case 16:               /* snmpVacmMIB  */
            *length = vp->svarNameLen + 1;
            break;
        default:
            tm_snmp_free(current);
            return 0;
        }
    }
    else
    {
        tm_snmp_free(current);
        return 0;
    }
    *var_len = sizeof (long);
    tm_snmp_free(current);

    return 1;
}



/********************************************

Auxillary functions are beyond this point

********************************************/

/*****************************************************/

static int
wdebug (char *what, oid * name, int length)
{
    int m = 0;
    tm_snmp_log_msg1 ("%s  = ", what);
    for (m = 0; m < length; m++)
        tm_snmp_log_msg1 (".%ld", name[m]);
    tm_snmp_log_msg0 ("\n");
    return 0;
}

/************************************************************
*
* FUNCTION: tfProcessString
*
* PURPOSE
*  unify handling of octet strings
*
* PARAMETERS:
*  var_val(IN)
*    pointer to variable's value
*  var_val_len(IN/OUT)
*    pointer to variable's length
*  var_val_type(IN/OUT)
*    pointer to variable's type
*  buf(OUT)
*    string variable returned here
*  len(IN)
*    maximum allowed var_val_len
*  size(OUT)
*    variable's length found
*  ascii(IN)
*    a flag specifying DisplayString (printable) or HEX string
*
* RETURNS
*  One of SNMP errors (including SNMP_ERR_NOERROR).
*
*************************************************************/
int
tfProcessString (
    unsigned char *var_val, int *var_val_len,
    unsigned char *var_val_type, unsigned char *buf, int len,
    int *size, int ascii)
{
    int i;

    if (*var_val_type != TM_SNMP_STRING)
    {
        tm_snmp_log_msg1 ("%s: not string\n", "tfProcessString");
        return TM_SNMP_ERR_WRONGTYPE;
    }

    if (ascii == TM_SNMP_ASCII_STRING && *var_val_len > len + 2)
    {
        tm_snmp_log_msg1 ("%s; bad length\n", "tfProcessString");
        return TM_SNMP_ERR_WRONGLENGTH;
    }
/***
    if (ascii == TM_SNMP_HEX_STRING && *var_val_len != len + 2)
    {
        tm_snmp_log_msg1 ("%s; bad length\n", "tfProcessString");
        return TM_SNMP_ERR_WRONGLENGTH;
    }
***/
    if (!asn_parse_string (var_val, var_val_len, var_val_type, buf, size))
        return TM_SNMP_ERR_TOOBIG;

    if (ascii == TM_SNMP_ASCII_STRING)
    {
        for (i = 0; i < *size; i++)
        {
/**     if (!ismyprint(buf[i])) **/
            if (!tm_snmp_isprint (buf[i]))
            {
                tm_snmp_log_msg2 ("%s: not print %x\n", "tfProcessString", 
                                  buf[i]);
                return TM_SNMP_ERR_WRONGVALUE;
            }
        }
        buf[*size] = '\0';
    }
    return TM_SNMP_ERR_NOERROR;
}


/************************************************************
*
* FUNCTION: tfProcessInt
*
* PURPOSE
*  unify handling of integer
*
* PARAMETERS:
*  var_val(IN)
*    pointer to variable's value
*  var_val_len(IN/OUT)
*    pointer to variable's length
*  var_val_type(IN/OUT)
*    pointer to variable's type
*  intp(OUT)
*    pointer to int variable
*
* RETURNS
*  One of SNMP errors (including SNMP_ERR_NOERROR).
*
*************************************************************/
int
tfProcessInt (
    unsigned char *var_val, int *var_val_len, unsigned char *var_val_type,
    long *intp)
{
    if (*var_val_type != TM_SNMP_INTEGER)
    {
        tm_snmp_log_msg0 ("wrong type int\n");
        return TM_SNMP_ERR_WRONGTYPE;
    }
    if (!asn_parse_int (
        var_val, var_val_len, var_val_type, intp, sizeof (long)))
    {
        tm_snmp_log_msg0 ("can't parse\n");
        return TM_SNMP_ERR_TOOBIG;
    }
    return TM_SNMP_ERR_NOERROR;
}

/************************************************************
*
* FUNCTION: tfProcessIpAddr
*
* PURPOSE
*  unify handling of IP address
*
* PARAMETERS:
*  var_val(IN)
*    pointer to variable's value
*  var_val_len(IN/OUT)
*    pointer to variable's length
*  var_val_type(IN/OUT)
*    pointer to variable's type
*  intp(OUT)
*    pointer to int variable
*
* RETURNS
*  One of SNMP errors (including SNMP_ERR_NOERROR).
*
*************************************************************/
int
tfProcessIpAddr (
    unsigned char *var_val, int *var_val_len, unsigned char *var_val_type,
    long *intp)
{
    if (*var_val_type != TM_SNMP_IPADDRESS)
    {
        tm_snmp_log_msg0 ("wrong type int\n");
        return TM_SNMP_ERR_WRONGTYPE;
    }
    if (!asn_parse_int (
        var_val, var_val_len, var_val_type, intp, sizeof (long)))
    {
        tm_snmp_log_msg0 ("can't parse\n");
        return TM_SNMP_ERR_TOOBIG;
    }
    return TM_SNMP_ERR_NOERROR;
}

/************************************************************
*
* FUNCTION: tfProcessObjid
*
* PURPOSE
*  unify handling of OIDs
*
* PARAMETERS:
*  var_val(IN)
*    pointer to variable's value
*  var_val_len(IN/OUT)
*    pointer to variable's length
*  var_val_type(IN/OUT)
*    pointer to variable's type
*  obuf(OUT)
*    OID variable returned here
*  size(OUT)
*    OID length found
*
* RETURNS
*  One of SNMP errors (including SNMP_ERR_NOERROR).
*
*************************************************************/
int
tfProcessObjid (
    unsigned char *var_val, int *var_val_len,
    unsigned char *var_val_type, oid * obuf, int *size)
{
    if (*var_val_type != TM_SNMP_OBJID)
    {
        tm_snmp_log_msg0 ("not objid\n");
        return TM_SNMP_ERR_WRONGTYPE;
    }
    if (*var_val_len > TM_SNMP_MAX_NAME_LEN)
    {
        tm_snmp_log_msg0 ("too long\n");
        return TM_SNMP_ERR_WRONGLENGTH;
    }
    if (!(asn_parse_objid (var_val, var_val_len, var_val_type, obuf, size)))
        return TM_SNMP_ERR_TOOBIG;

    return TM_SNMP_ERR_NOERROR;
}

static long *
tfSnmpGroupInfoGet (unsigned char what)
{
    struct tsMibSnmp *mib_snmp;
    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;
    return (long *) ((unsigned char *) mib_snmp + what);
}

static int
tfSnmpSetAuth (int value)
{
    struct tsMibSnmp *mib_snmp;
    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;
    mib_snmp->snmpEnableAuthTraps = value;
    return TM_SNMP_ERR_NOERROR;
}

long *
tfSysGroupInfoGet (unsigned char what, int *length)
{
    struct tsMibSystem *mib_system;
    long    *           retPtr;
    long                elapsedTime;

    mib_system = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSystem;

    switch (what)
    {
    case TM_MIB_VERSION_DESCR:
        *length = tm_snmp_strlen (mib_system->sysVersionDescription);
        retPtr = (long *) mib_system->sysVersionDescription;
        break;
    case TM_MIB_VERSION_ID:
        *length = mib_system->sysVersionIdLen;
        retPtr =  (long *) mib_system->sysVersionId;
        break;
    case TM_MIB_UPTIME:

    case TM_MIB_SYSORLASTCHANGE:

        elapsedTime = tfGetMibUptime();
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn 
            = elapsedTime;
        retPtr =  &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn;
        break;
    case TM_MIB_IFNUMBER:
        *length = sizeof (long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn = tfGetNumberIfs ();
        retPtr =  &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn;
        break;
    case TM_MIB_SYSCONTACT:
        *length = tm_snmp_strlen (mib_system->sysContact);
        retPtr =  (long *) mib_system->sysContact;
        break;
    case TM_MIB_SYSNAME:
        *length = tm_snmp_strlen (mib_system->sysName);
        retPtr =  (long *) mib_system->sysName;
        break;
    case TM_MIB_SYSLOCATION:
        *length = tm_snmp_strlen (mib_system->sysLocation);
        retPtr =  (long *) mib_system->sysLocation;
        break;
    case TM_MIB_SYSSERVICES:
        *length = sizeof (long);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   
            = (long)mib_system->sysServices/*72L*/;
/*that's questionable - LAYER7_SVCS | LAYER4_HOST*/
        retPtr =  (long *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn;
        break;
    default:
        tm_snmp_log_msg0 ("unknown OID");
        retPtr = (long *)0;
    }
    return retPtr;
}

/***************************************************************/
