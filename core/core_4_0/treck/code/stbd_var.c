/* ANSI includes */
#include <string.h>

/* Intra module includes */
#include "trdefs.h"
#include "trasn1.h"
#include "trsnmp.h"
#include "trimpl.h"
#include "trmib.h"
#include "trconsts.h"
#include "stbd_var.h"
#include "stbdsnmp.h"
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

u_char *tfvar_diag(struct tsSnmpVariable *vp, oid *name,
	int *length, int exact, int *var_len,
	int (**write_method)(int action, u_char *var_val,
		u_char var_val_type, int var_val_len, oid *name, int length),
	int (**create_method)(oid *index, int index_length, oid status),
	int (**delete_method)(oid *index, int index_length))
{
oid current[TM_SNMP_MAX_NAME_LEN];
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
	case DIAGSTBMODELNUMBER:
		*write_method = NULL;
		long_ptr = tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case DIAGSTBSERIALNUMBER:
		*write_method = NULL;
		long_ptr = tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case DIAGSMARTCARDID:
		*write_method = NULL;
		long_ptr = tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case DIAGSOFTWAREVERSION:
		*write_method = NULL;
		hold_ptr = (char *)tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case DIAGHARDWAREVERSION:
		*write_method = NULL;
		long_ptr = tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case DIAGDOWNLOADSTATUS:
		*write_method = NULL;
		long_ptr = tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case DIAGBOUQUETID:
		*write_method = NULL;
		long_ptr = tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case DIAGDOCSISMAC:
		*write_method = NULL;
		hold_ptr = (char *)tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case DIAGMOTHERBOARDMAC:
		*write_method = NULL;
		hold_ptr = (char *)tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case DIAGUSBEXTERNALMAC:
		*write_method = NULL;
		hold_ptr = (char *)tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case DIAGVODNODEGROUPID:
		*write_method = NULL;
		long_ptr = tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	case DIAGCURRENTDATEANDTIME:
		*write_method = NULL;
		hold_ptr = (char *)tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!hold_ptr)
			return NULL;
		tm_snmp_memcpy((char *)return_buf, (char *)hold_ptr, (int)vlength);
		*var_len = vlength;
		return (u_char *)return_buf;
	case DIAGTUNESTATUS:
		*write_method = NULL;
		long_ptr = tfdiag_group_info_get(vp->svarMagic, &vlength);
		if(!long_ptr)
			return (u_char *)0;
		long_return = *long_ptr;
		*var_len = sizeof(long);
		return (u_char *)&long_return;
	default:
		return (u_char *)0;
	}
}







