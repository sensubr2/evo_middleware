/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 3.1
*  Task/Module Name    :  NDS-CORE-STB-MIB support
*  File Name           :  core_var.c
*  Author              :  Jeremy Samways
*
*  Description         :  Leaf functions for the NDS-CORE-STB-MIB. This file 
*                      :  was generated entirely by TRCG, the treck mib compiler. 
*                      :  Therefore some of the types and generated code may not 
*                      :  match NDS C coding standards. 
*                      :
*                      :  DO NOT CHANGE THIS FILE !
*                           
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   BARNESR  $$Date:   Oct 15 2003 11:21:30  $
*
******************************************************************************/

#include "trdefs.h"
#include "trasn1.h"
#include "trsnmp.h"
#include "trimpl.h"
#include "trmib.h"
#include "trconsts.h"
#include "core_var.h"
#include "coresnmp.h"
#include "trregstr.h"
#define return_buf ((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpBufReturn
#define long_return ((ttSnmpdPtr)tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpLongReturn


#define IP2LONG(name,x)	(ntohl(((name)[(x)]&0x000000ff)<<24))| \
			(ntohl(((name)[(x)+1]&0x000000ff)<<16))| \
			(ntohl(((name)[(x)+2]&0x000000ff)<<8))| \
			 ntohl(((name)[(x)+3]&0x000000ff))

extern int tfProcessObjid(u_char * , int * , u_char * , oid * , int * );
extern int tfProcessString(u_char * , int * , u_char * , u_char * , int , int * , int);
extern int tfProcessInt(u_char * , int * , u_char * , long * );
extern int tfProcessIpAddr(u_char * , int * , u_char * , long * );
extern int tfCompare(oid * , int , oid * , int );



/***	Groups retrieval functions	***/

u_char *tfvar_cstb(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
    oid current[TM_SNMP_MAX_NAME_LEN];
    int i;
    int vlength;
    char *hold_ptr;
    long *long_ptr;
    int result;

    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	    (int)vp->svarNameLen * sizeof(oid));
    current[vp->svarNameLen] = 0;
    result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
    if((exact && (result != 0)) || (!exact && (result >= 0)))
	    return 0;
    tm_snmp_memcpy((char *)name, (char *)current, 
	    ((int)vp->svarNameLen + 1) * sizeof(oid));
    *length = vp->svarNameLen + 1;

    switch(vp->svarMagic)
	    {
	    case CSTBSTBMODELNUMBER:
		    *write_method = NULL;
		    long_ptr = tfcstb_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBSTBSERIALNUMBER:
		    *write_method = NULL;
		    hold_ptr = (char *)tfcstb_group_info_get(vp->svarMagic, &vlength);
		    if(!hold_ptr)
			    return NULL;
		    tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		    *var_len = vlength;
		    return (u_char *)return_buf;
	    case CSTBHARDWAREVERSION:
		    *write_method = NULL;
		    long_ptr = tfcstb_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBFIRMWAREBUILDSTRING:
		    *write_method = NULL;
		    hold_ptr = (char *)tfcstb_group_info_get(vp->svarMagic, &vlength);
		    if(!hold_ptr)
			    return NULL;
		    tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		    *var_len = vlength;
		    return (u_char *)return_buf;
	    default:
		    return (u_char *)0;
	    }
}

u_char *tfvar_cstb1(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
    oid current[TM_SNMP_MAX_NAME_LEN];
    int i;
    int vlength;
    char *hold_ptr;
    long *long_ptr;
    int result;

    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	    (int)vp->svarNameLen * sizeof(oid));
    current[vp->svarNameLen] = 0;
    result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
    if((exact && (result != 0)) || (!exact && (result >= 0)))
	    return 0;
    tm_snmp_memcpy((char *)name, (char *)current, 
	    ((int)vp->svarNameLen + 1) * sizeof(oid));
    *length = vp->svarNameLen + 1;

    switch(vp->svarMagic)
	    {
	    case CSTBBOUQUETID:
		    *write_method = NULL;
		    long_ptr = tfcstb1_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBCASYSTEMID:
		    *write_method = NULL;
		    long_ptr = tfcstb1_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBSMARTCARDID:
		    *write_method = NULL;
		    hold_ptr = (char *)tfcstb1_group_info_get(vp->svarMagic, &vlength);
		    if(!hold_ptr)
			    return NULL;
		    tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		    *var_len = vlength;
		    return (u_char *)return_buf;
	    case CSTBSMARTCARDSTATUS:
		    *write_method = NULL;
		    long_ptr = tfcstb1_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBLASTREPORTBACK:
		    *write_method = NULL;
		    hold_ptr = (char *)tfcstb1_group_info_get(vp->svarMagic, &vlength);
		    if(!hold_ptr)
			    return NULL;
		    tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		    *var_len = vlength;
		    return (u_char *)return_buf;
	    case CSTBLASTREPORTBACKSTATUS:
		    *write_method = NULL;
		    long_ptr = tfcstb1_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    default:
		    return (u_char *)0;
	    }
}

u_char *tfvar_cstb2(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
    oid current[TM_SNMP_MAX_NAME_LEN];
    int i;
    int vlength;
    char *hold_ptr;
    long *long_ptr;
    int result;

    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	    (int)vp->svarNameLen * sizeof(oid));
    current[vp->svarNameLen] = 0;
    result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
    if((exact && (result != 0)) || (!exact && (result >= 0)))
	    return 0;
    tm_snmp_memcpy((char *)name, (char *)current, 
	    ((int)vp->svarNameLen + 1) * sizeof(oid));
    *length = vp->svarNameLen + 1;

    switch(vp->svarMagic)
	    {
	    case CSTBVODNODEGROUPID:
		    *write_method = NULL;
		    hold_ptr = (char *)tfcstb2_group_info_get(vp->svarMagic, &vlength);
		    if(!hold_ptr)
			    return NULL;
		    tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		    *var_len = vlength;
		    return (u_char *)return_buf;
	    case CSTBREGIONID:
		    *write_method = NULL;
		    long_ptr = tfcstb2_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBLEPCODE:
		    *write_method = NULL;
		    long_ptr = tfcstb2_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    default:
		    return (u_char *)0;
	    }
}

u_char *tfvar_cstbfat(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
    oid current[TM_SNMP_MAX_NAME_LEN];
    int i;
    int vlength;
    long *long_ptr;
    int result;

    *create_method = tm_snmp_create_null_method;
    *delete_method = tm_snmp_delete_null_method;
    tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	    (int)vp->svarNameLen * sizeof(oid));
    current[vp->svarNameLen] = 0;
    result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
    if((exact && (result != 0)) || (!exact && (result >= 0)))
	    return 0;
    tm_snmp_memcpy((char *)name, (char *)current, 
	    ((int)vp->svarNameLen + 1) * sizeof(oid));
    *length = vp->svarNameLen + 1;

    switch(vp->svarMagic)
	    {
	    case CSTBFATMODULATIONTYPE:
		    *write_method = NULL;
		    long_ptr = tfcstbfat_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBFATFREQUENCY:
		    *write_method = NULL;
		    long_ptr = tfcstbfat_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBFATSIGNALLEVEL:
		    *write_method = NULL;
		    long_ptr = tfcstbfat_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBFATCARRIERLOCKSTATUS:
		    *write_method = NULL;
		    long_ptr = tfcstbfat_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBFATSNR:
		    *write_method = NULL;
		    long_ptr = tfcstbfat_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBFATPCRLOCKSTATUS:
		    *write_method = NULL;
		    long_ptr = tfcstbfat_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBFATPREFECBER:
		    *write_method = NULL;
		    long_ptr = tfcstbfat_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    case CSTBFATSYMBOLRATE:
		    *write_method = NULL;
		    long_ptr = tfcstbfat_group_info_get(vp->svarMagic, &vlength);
		    if(!long_ptr)
			    return (u_char *)0;
		    long_return = *long_ptr;
		    *var_len = sizeof(long);
		    return (u_char *)&long_return;
	    default:
		    return (u_char *)0;
	    }
}

u_char *tfvar_cstbcc(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
int vlength;
long *long_ptr;
int result;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	(int)vp->svarNameLen * sizeof(oid));
current[vp->svarNameLen] = 0;
result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
if((exact && (result != 0)) || (!exact && (result >= 0)))
	return 0;
tm_snmp_memcpy((char *)name, (char *)current, 
	((int)vp->svarNameLen + 1) * sizeof(oid));
*length = vp->svarNameLen + 1;

switch(vp->svarMagic)
	{
	case CSTBCCCHANNELTYPE:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCAUTHORISATION:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCPURCHASABLE:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCPURCHASED:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCPREVIEW:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCPARENTALCONTROL:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCCHANNEL:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCVIDEOPID:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCAUDIOPID:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCECMPID:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCPMTPID:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCCSERVICEID:
		*write_method = NULL;
		long_ptr = tfcstbcc_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	default:
		return (u_char *)0;
	}
}

u_char *tfvar_cstb5(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
int vlength;
char *hold_ptr;
long *long_ptr;
int result;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	(int)vp->svarNameLen * sizeof(oid));
current[vp->svarNameLen] = 0;
result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
if((exact && (result != 0)) || (!exact && (result >= 0)))
	return 0;
tm_snmp_memcpy((char *)name, (char *)current, 
	((int)vp->svarNameLen + 1) * sizeof(oid));
*length = vp->svarNameLen + 1;

switch(vp->svarMagic)
	{
	case CSTBPRIMARYDNSIPADDRTYPE:
		*write_method = NULL;
		long_ptr = tfcstb5_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBPRIMARYDNSIPADDR:
		*write_method = NULL;
		hold_ptr = (char *)tfcstb5_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case CSTBSECONDARYDNSIPADDRTYPE:
		*write_method = NULL;
		long_ptr = tfcstb5_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBSECONDARYDNSIPADDR:
		*write_method = NULL;
		hold_ptr = (char *)tfcstb5_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case CSTBDHCPSRVIPADDRTYPE:
		*write_method = NULL;
		long_ptr = tfcstb5_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBDHCPSRVIPADDR:
		*write_method = NULL;
		hold_ptr = (char *)tfcstb5_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case CSTBOOBDATACHANNELTYPE:
		*write_method = NULL;
		long_ptr = tfcstb5_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	default:
		return (u_char *)0;
	}
}

u_char *tfvar_cstbcm(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
int vlength;
char *hold_ptr;
long *long_ptr;
int result;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	(int)vp->svarNameLen * sizeof(oid));
current[vp->svarNameLen] = 0;
result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
if((exact && (result != 0)) || (!exact && (result >= 0)))
	return 0;
tm_snmp_memcpy((char *)name, (char *)current, 
	((int)vp->svarNameLen + 1) * sizeof(oid));
*length = vp->svarNameLen + 1;

switch(vp->svarMagic)
	{
	case CSTBCMIPADDRTYPE:
		*write_method = NULL;
		long_ptr = tfcstbcm_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBCMIPADDR:
		*write_method = NULL;
		hold_ptr = (char *)tfcstbcm_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case CSTBCMRFIFMACADDR:
		*write_method = NULL;
		hold_ptr = (char *)tfcstbcm_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	default:
		return (u_char *)0;
	}
}

u_char *tfvar_cstbnumtransportstreams(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
int vlength;
long *long_ptr;
int result;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	(int)vp->svarNameLen * sizeof(oid));
current[vp->svarNameLen] = 0;
result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
if((exact && (result != 0)) || (!exact && (result >= 0)))
	return 0;
tm_snmp_memcpy((char *)name, (char *)current, 
	((int)vp->svarNameLen + 1) * sizeof(oid));
*length = vp->svarNameLen + 1;

switch(vp->svarMagic)
	{
	case CSTBNUMTRANSPORTSTREAMS:
		*write_method = NULL;
		long_ptr = tfcstbnumtransportstreams_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	default:
		return (u_char *)0;
	}
}

u_char *tfvar_cstbhostmacaddr(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
int vlength;
char *hold_ptr;
long *long_ptr;
int result;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	(int)vp->svarNameLen * sizeof(oid));
current[vp->svarNameLen] = 0;
result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
if((exact && (result != 0)) || (!exact && (result >= 0)))
	return 0;
tm_snmp_memcpy((char *)name, (char *)current, 
	((int)vp->svarNameLen + 1) * sizeof(oid));
*length = vp->svarNameLen + 1;

switch(vp->svarMagic)
	{
	case CSTBHOSTMACADDR:
		*write_method = NULL;
		hold_ptr = (char *)tfcstbhostmacaddr_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	default:
		return (u_char *)0;
	}
}

u_char *tfvar_cstbieee1394(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
int vlength;
long *long_ptr;
int result;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	(int)vp->svarNameLen * sizeof(oid));
current[vp->svarNameLen] = 0;
result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
if((exact && (result != 0)) || (!exact && (result >= 0)))
	return 0;
tm_snmp_memcpy((char *)name, (char *)current, 
	((int)vp->svarNameLen + 1) * sizeof(oid));
*length = vp->svarNameLen + 1;

switch(vp->svarMagic)
	{
	case CSTBIEEE1394LOOPSTATUS:
		*write_method = NULL;
		long_ptr = tfcstbieee1394_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBIEEE1394ROOTSTATUS:
		*write_method = NULL;
		long_ptr = tfcstbieee1394_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBIEEE1394CYCLEMASTERSTATUS:
		*write_method = NULL;
		long_ptr = tfcstbieee1394_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBIEEE1394PORT1CONNSTATUS:
		*write_method = NULL;
		long_ptr = tfcstbieee1394_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBIEEE1394PORT2CONNSTATUS:
		*write_method = NULL;
		long_ptr = tfcstbieee1394_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBIEEE1394TOTALNUMNODES:
		*write_method = NULL;
		long_ptr = tfcstbieee1394_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	default:
		return (u_char *)0;
	}
}

u_char *tfvar_cstbdvi(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
int vlength;
long *long_ptr;
int result;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memcpy((char *)current, (char *)vp->svarName, 
	(int)vp->svarNameLen * sizeof(oid));
current[vp->svarNameLen] = 0;
result = tfCompare(name, *length, current, (int)vp->svarNameLen + 1);
if((exact && (result != 0)) || (!exact && (result >= 0)))
	return 0;
tm_snmp_memcpy((char *)name, (char *)current, 
	((int)vp->svarNameLen + 1) * sizeof(oid));
*length = vp->svarNameLen + 1;

switch(vp->svarMagic)
	{
	case CSTBDVICONNSTATUS:
		*write_method = NULL;
		long_ptr = tfcstbdvi_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBDVIHOSTHDCPSTATUS:
		*write_method = NULL;
		long_ptr = tfcstbdvi_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBDVIDEVICEHDCPSTATUS:
		*write_method = NULL;
		long_ptr = tfcstbdvi_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBDVIHORIZLINES:
		*write_method = NULL;
		long_ptr = tfcstbdvi_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBDVIVERTLINES:
		*write_method = NULL;
		long_ptr = tfcstbdvi_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBDVISCANRATE:
		*write_method = NULL;
		long_ptr = tfcstbdvi_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBDVIASPECTRATIO:
		*write_method = NULL;
		long_ptr = tfcstbdvi_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case CSTBDVISCANTYPE:
		*write_method = NULL;
		long_ptr = tfcstbdvi_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	default:
		return (u_char *)0;
	}
}





































/***	Tables retrieval functions	***/

u_char *tfvar_cstbsoftwarevertable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstbsoftwarevertable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstbsoftwarevertable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstbsoftwareverindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstbsoftwarevertable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstbsoftwareverindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBSOFTWAREVERINDEX:
				*write_method = NULL;
				long_return = entry0.cstbsoftwareverindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBSOFTWAREVERNAME:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstbsoftwarevername;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstbsoftwarevername_length);
				*var_len = entry0.cstbsoftwarevername_length;
				return (u_char *)return_buf;
			case CSTBSOFTWAREVERNUMBER:
				*write_method = NULL;
				long_return = entry0.cstbsoftwarevernumber;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBSOFTWAREVERSTATUS:
				*write_method = NULL;
				long_return = entry0.cstbsoftwareverstatus;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBSOFTWAREVERSIGNATURE:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstbsoftwareversignature;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstbsoftwareversignature_length);
				*var_len = entry0.cstbsoftwareversignature_length;
				return (u_char *)return_buf;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstbdvbsiinfotable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstbdvbsiinfotable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstbdvbsiinfotable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstbdvbsiinfotabid = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstbdvbsiinfotable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstbdvbsiinfotabid;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBDVBSIINFOTABID:
				*write_method = NULL;
				long_return = entry0.cstbdvbsiinfotabid;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBODVBSIINFOVERNUM:
				*write_method = NULL;
				long_return = entry0.cstbodvbsiinfovernum;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBDVBSIINFODATETIME:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstbdvbsiinfodatetime;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstbdvbsiinfodatetime_length);
				*var_len = entry0.cstbdvbsiinfodatetime_length;
				return (u_char *)return_buf;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstbmemorytable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
struct cstbmemorytable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstbmemorytable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstbmemoryindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstbmemorytable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstbmemoryindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBMEMORYINDEX:
				*write_method = NULL;
				long_return = entry0.cstbmemoryindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBMEMORYTYPE:
				*write_method = NULL;
				long_return = entry0.cstbmemorytype;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBMEMORYSIZE:
				*write_method = NULL;
				long_return = entry0.cstbmemorysize;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstbfipstable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstbfipstable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstbfipstable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstbfipsindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstbfipstable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstbfipsindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBFIPSINDEX:
				*write_method = NULL;
				long_return = entry0.cstbfipsindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBFIPSCODE:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstbfipscode;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstbfipscode_length);
				*var_len = entry0.cstbfipscode_length;
				return (u_char *)return_buf;
			case CSTBFIPSSUBDIV:
				*write_method = NULL;
				long_return = entry0.cstbfipssubdiv;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstboobaddrtable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstboobaddrtable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstboobaddrtable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstboobaddrindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstboobaddrtable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstboobaddrindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBOOBADDRINDEX:
				*write_method = NULL;
				long_return = entry0.cstboobaddrindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOOBADDROOBTABID:
				*write_method = NULL;
				long_return = entry0.cstboobaddroobtabid;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOOBADDROOBPID:
				*write_method = NULL;
				long_return = entry0.cstboobaddroobpid;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOOBADDRIPADDRTYPE:
				*write_method = NULL;
				long_return = entry0.cstboobaddripaddrtype;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOOBADDRIPADDR:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstboobaddripaddr;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstboobaddripaddr_length);
				*var_len = entry0.cstboobaddripaddr_length;
				return (u_char *)return_buf;
			case CSTBOOBADDRPORT:
				*write_method = NULL;
				long_return = entry0.cstboobaddrport;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOOBDSGTUNNELIDX:
				*write_method = NULL;
				long_return = entry0.cstboobdsgtunnelidx;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstboigtable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstboigtable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstboigtable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstboigindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstboigtable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstboigindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBOIGINDEX:
				*write_method = NULL;
				long_return = entry0.cstboigindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOIGIPADDRTYPE:
				*write_method = NULL;
				long_return = entry0.cstboigipaddrtype;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOIGIPADDR:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstboigipaddr;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstboigipaddr_length);
				*var_len = entry0.cstboigipaddr_length;
				return (u_char *)return_buf;
			case CSTBOIGSTATUS:
				*write_method = NULL;
				long_return = entry0.cstboigstatus;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOIGLASTACCESS:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstboiglastaccess;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstboiglastaccess_length);
				*var_len = entry0.cstboiglastaccess_length;
				return (u_char *)return_buf;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstboobemmtable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstboobemmtable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstboobemmtable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstboobemmindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstboobemmtable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstboobemmindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBOOBEMMINDEX:
				*write_method = NULL;
				long_return = entry0.cstboobemmindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOOBEMMIPADDRTYPE:
				*write_method = NULL;
				long_return = entry0.cstboobemmipaddrtype;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOOBEMMIPADDR:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstboobemmipaddr;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstboobemmipaddr_length);
				*var_len = entry0.cstboobemmipaddr_length;
				return (u_char *)return_buf;
			case CSTBOOBEMMPORT:
				*write_method = NULL;
				long_return = entry0.cstboobemmport;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBOOBEMMDSGTUNNELIDX:
				*write_method = NULL;
				long_return = entry0.cstboobemmdsgtunnelidx;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstbtrapaddrtable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstbtrapaddrtable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstbtrapaddrtable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstbtrapaddrindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstbtrapaddrtable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstbtrapaddrindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBTRAPADDRINDEX:
				*write_method = NULL;
				long_return = entry0.cstbtrapaddrindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBTRAPADDRIPADDRTYPE:
				*write_method = NULL;
				long_return = entry0.cstbtrapaddripaddrtype;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBTRAPADDRIPADDR:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstbtrapaddripaddr;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstbtrapaddripaddr_length);
				*var_len = entry0.cstbtrapaddripaddr_length;
				return (u_char *)return_buf;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstbdsgtunneltable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstbdsgtunneltable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstbdsgtunneltable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstbdsgtunnelindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstbdsgtunneltable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstbdsgtunnelindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBDSGTUNNELINDEX:
				*write_method = NULL;
				long_return = entry0.cstbdsgtunnelindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBDSGTUNNELADDR:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstbdsgtunneladdr;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstbdsgtunneladdr_length);
				*var_len = entry0.cstbdsgtunneladdr_length;
				return (u_char *)return_buf;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}


u_char *tfvar_cstbmulticasttable(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
int i;
char *hold_ptr;
struct cstbmulticasttable_entry entry0;

*create_method = tm_snmp_create_null_method;
*delete_method = tm_snmp_delete_null_method;
tm_snmp_memset(&entry0, 0,  sizeof(struct cstbmulticasttable_entry));

tm_snmp_memcpy((char *)current, (char *)vp->svarName, (int)vp->svarNameLen * sizeof(oid));

entry0.cstbmulticastindex = (exact ? name[14] : 0);
for(;;)
	{
	if(!tfcstbmulticasttable_entry_get(exact, &entry0))
		break;

	current[14] = (oid)entry0.cstbmulticastindex;
	if((exact && tfCompare(current, 15, name, *length) == 0 ) ||
	  (!exact && tfCompare(current, 15, name, *length) > 0 ))
		{
		*length = 15;
		for(i = 0; i < 15; i++)
			name[i] = current[i];
		switch(vp->svarMagic)
			{
			case CSTBMULTICASTINDEX:
				*write_method = NULL;
				long_return = entry0.cstbmulticastindex;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBMULTICASTIPADDRTYPE:
				*write_method = NULL;
				long_return = entry0.cstbmulticastipaddrtype;
				*var_len = sizeof(long);
				return (u_char *)&long_return;
			case CSTBMULTICASTIPADDR:
				*write_method = NULL;
				hold_ptr = (char *)entry0.cstbmulticastipaddr;
				if(!hold_ptr)
					return NULL;
				tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, 
					entry0.cstbmulticastipaddr_length);
				*var_len = entry0.cstbmulticastipaddr_length;
				return (u_char *)return_buf;
			default:
				return (u_char *)0;
			}
		
		}
	if(exact)
		return (u_char *)0;
	}
return (u_char *)0;
}
































