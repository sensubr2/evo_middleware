/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Core SNMP agent functions 
 * Filename:     tragent.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Aug 20 2003 10:06:02  $
 * Version:  $Revision:   1.2  $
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

/*#define TM_SNMP_SET_ROLLBACK*/

/* constant declarations and enumerations */

/* type definitions */
typedef struct tsConceptualTable
{
    oid concept_root[TM_SNMP_CONCEPT_ROOT_LEN];
    oid status_column;
    int concept_root_length;
    oid concept_index[TM_SNMP_CONCEPT_INDEX_LEN];
    int column_numbers[16];
} ttConceptualTable;

/* local function prototypes */
#ifdef TM_SNMP_AGENT_V3
static int
tfParseVarOpList (
    unsigned char *data, int length, unsigned char *out_data,
    int out_length, long *index, struct tsSnmpPacketInfo *pi,
    int action, int wrong_id, struct tsSnmpV3Packet *v3_packet
#ifdef TM_SNMP_SET_ROLLBACK
    , struct tsSnmpCollectConcept * 
#endif /* TM_SNMP_SET_ROLLBACK */
    );
#else /* ! TM_SNMP_AGENT_V3 */
static int
tfParseVarOpList (
    unsigned char *data, int length,
    unsigned char *out_data, int out_length, long *indx,
    struct tsSnmpPacketInfo *pi, int action, int wrong_id,
    unsigned long *v3_packet
#ifdef TM_SNMP_SET_ROLLBACK
    , struct tsSnmpCollectConcept * 
#endif /* TM_SNMP_SET_ROLLBACK */
    );
#endif /* ! TM_SNMP_AGENT_V3 */

static unsigned char *tfParsePduHeader (unsigned char *, int *, long *);

static int tfErrorXlate (int, long);
static int tfErr2To1 (int);
static void tfUpdateStatistics (unsigned char);

static int tfCreateIdentical (
    unsigned char *snmp_in, unsigned char *snmp_out,
    int snmp_length, long errstat, long errindex,
    struct tsSnmpPacketInfo *pi, int *, int, unsigned char *, int);
static int tfGetCommunity (char *community, int community_len);
static int tfHandleCommunity (struct tsSnmpPacketInfo *);
static unsigned char *tfParseCommunityString (
    unsigned char *, int *, struct tsSnmpPacketInfo *);
static unsigned char *tfParsePduBody (unsigned char *, int *, long *, long *, long *);

static unsigned char *tfParsePduHeaderReturn (unsigned char *);

static int tfCheckPduType (unsigned char , long );

static void tfFreeListStart (void);
static void tfSaveExisting (
    ttSnmpSetHandling *, unsigned char, int,
    unsigned short, unsigned char *);
static int tfSaveIncoming (
    ttSnmpSetHandling *, unsigned char *, unsigned char *,
    oid *, int, int *, int, long);
static void tfPeekLengthType (unsigned char *, int, int *, unsigned char *);
static void tfSetValueIncoming (
    unsigned char *, int *, unsigned char **, void *, int, unsigned char);
static int tfFindSetType (
    unsigned char *, ttSnmpSetHandling *, unsigned char *, int *, int);
static int tfSetStartList (ttSnmpSetHandling **, ttSnmpSetHandling **, int);

static struct tsSnmpCollectConcept *tfGenerateConcept (long *, long *);
static long tfProcessConcept (struct tsSnmpCollectConcept *, long *);

static void aux_print (void);
static void aux_collect (struct tsSnmpCollectConcept *);
static void tfFreeCollectConcept (struct tsSnmpCollectConcept *);
static int tfBuildPduBody (
    unsigned char **, unsigned char *, int *, int,
    unsigned char, long *, unsigned char **);
static int tfParseBuildVaropHdr (
    unsigned char **, int *, unsigned char *,
    unsigned char **, unsigned char **, int *,
    unsigned char **);
#ifdef TM_SNMP_AGENT_V3
static unsigned char *tfParseV3pduOrCommunity (
    unsigned char *, int *,
    struct tsSnmpV3Packet *, unsigned long *,
    unsigned long *, unsigned char *, int,
    int *, int *, struct tsSnmpPacketInfo *);
#else
static unsigned char *tfParseV3pduOrCommunity (
    unsigned char *, int *, unsigned long *,
    unsigned long *, unsigned long *,
    unsigned char *, int, int *, int *,
    struct tsSnmpPacketInfo *);
#endif

#ifdef TM_SNMP_SET_ROLLBACK
static int tfRollback(long * , struct tsSnmpCollectConcept * , int );
#endif /* TM_SNMP_SET_ROLLBACK */

/* static const tables */
const ttConceptualTable tlConceptualTables[] =
{
    {
        { 1, 3, 6, 1, 6, 3, 15, 1, 2, 2, 1}
        , 13, 11,
        { 0}
        ,
        { 0}
    }
    ,
    {
        { 1, 3, 6, 1, 6, 3, 16, 1, 2, 1}
        , 5, 10,
        { 0}
        ,
        { 0}
    }
    ,
    {
        { 1, 3, 6, 1, 6, 3, 16, 1, 4, 1}
        , 9, 10,
        { 0}
        ,
        { 0}
    }
    ,
    {
        { 1, 3, 6, 1, 6, 3, 16, 1, 5, 2, 1}
        , 6, 11,
        { 0}
        ,
        { 0}
    }
};

/* macro definitions */

/************************************************************
*
* FUNCTION: tfParsePduHeader
*
* PURPOSE
*  parses PDU header consisting of msgVersion.
*
* PARAMETERS:		
*  data(IN)
*    pointer to header start
*  length(IN/OUT)
*    on entry, the number of valid bytes following "data", 
*    on exit, the number of valid bytes following 'version'
*  version(OUT)
*    pointer to SNMP version.
*
* RETURNS
*  pointer to the first byte beyond the header on success,
*  NULL on any error.
*
*************************************************************/

static unsigned char *
tfParsePduHeader (unsigned char *data, int *length, long *version)
{
    unsigned char type;
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    data = asn_parse_header (data, length, &type);
    if (!data)
    {
        tm_snmp_log_msg0 ("bad header\n");
        return 0;
    }
    if (type != (ASN_SEQUENCE | ASN_CONSTRUCTOR))
    {
        tm_snmp_log_msg0 ("wrong auth header type\n");
        return 0;
    }

    data = asn_parse_int (data, length, &type, version, sizeof (long));
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of version\n");
        return 0;
    }

    if (*version != TM_SNMP_VERSION_1 &&
        *version != TM_SNMP_VERSION_2c && *version != TM_SNMP_VERSION_3)
    {
/** to satisfy IWL 3.0.2.1, 3.0.2.2
        mib_snmp->snmpInBadVersions++;
**/
        tm_snmp_log_msg1("bad version %ld\n", *version);
        return 0;
    }

    if (*version == TM_SNMP_VERSION_3)
        return tfParsePduHeaderReturn (data);
    return data;
}

/************************************************************
*
* FUNCTION: tfHandleCommunity 
*
* PURPOSE
*  checks 'community' field, sends authFail trap on failure
*
* PARAMETERS:		
*  pi(IN)
*    pointer to the SNMP packet
*
* RETURNS
*  1 on success, 0 on any failure
*
*************************************************************/

static int
tfHandleCommunity (struct tsSnmpPacketInfo *pi)
{
    int n;
    int retCode;
    int err;
#ifdef TM_SNMP_AGENT_V2C
/***
    oid time[] = { 1, 3, 6, 1, 2, 1, 1, 3, 0 };
    oid trap_oid[] = { 1, 3, 6, 1, 6, 3, 1, 1, 4, 1, 0 };
    oid auth_trap[] = { 1, 3, 6, 1, 6, 3, 1, 1, 5, 5, 0 };
***/
    oid *time, *trap_oid, *auth_trap;
    long timev = tfGetMibUptime ();
    struct tsSnmpTrapVarBind *pass;
    int pdu_error;
#endif /*  TM_SNMP_AGENT_V2C */
    struct tsSnmpTrapVarBind *start_pass = NULL;
    struct tsMibSnmp *mib_snmp;

/* initialize to default values */
    retCode = 0;        /* assume failure */
#ifdef TM_SNMP_AGENT_V2C
    time = (oid*) 0;            /* assume malloc failed */
    trap_oid = (oid*) 0;        /* assume malloc failed */
    auth_trap = (oid*) 0;       /* assume malloc failed */
#endif /*  TM_SNMP_AGENT_V2C */

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

#ifdef TM_SNMP_AGENT_V2C
    time = (oid *)tm_snmp_malloc(9 * sizeof(oid));
    if(!time)
    {
        tm_snmp_log_msg0("Cannot allocate time OID\n");
    }
    else
    {
        *time = *(time + 3) = *(time + 5) = *(time + 6) = 1;
        *(time + 1) = *(time + 7) = 3;
        *(time + 2) = 6;
        *(time + 4) = 2;
        *(time + 8) = 0;
        trap_oid = (oid *)tm_snmp_malloc(11 * sizeof(oid));
        if(!trap_oid)
            tm_snmp_log_msg0("Cannot allocate trap_oid OID\n");
        auth_trap = (oid *)tm_snmp_malloc(11 * sizeof(oid));
        if(!auth_trap)
            tm_snmp_log_msg0("Cannot allocate auth_trap OID\n");
        if(trap_oid && auth_trap)
        {
            *trap_oid = *auth_trap = *(trap_oid + 3) = *(auth_trap + 3) =
                *(trap_oid + 6) = *(auth_trap + 6) = *(trap_oid + 7)
                = *(auth_trap + 7) = 1;
            *(trap_oid + 1) = *(auth_trap + 1) = *(trap_oid + 5)
                = *(auth_trap + 5) = 3;
            *(trap_oid + 2) = *(auth_trap + 2) = *(trap_oid + 4)
                = *(auth_trap + 4) = 6;
            *(trap_oid + 8) = 4;
            *(trap_oid + 9) = 1;
            *(trap_oid + 10) = *(auth_trap + 10) = 0;
            *(auth_trap + 8) = *(auth_trap + 9) = 5;
        }
    }
#endif /*  TM_SNMP_AGENT_V2C */
#ifdef TM_SNMP_AGENT_V2C
    if (pi->spiVersion == TM_SNMP_VERSION_1 
        || pi->spiVersion == TM_SNMP_VERSION_2c)
#else /*  TM_SNMP_AGENT_V2C */
    if (pi->spiVersion == TM_SNMP_VERSION_1)
#endif /*  TM_SNMP_AGENT_V2C */
    {
        if (tfGetCommunity ((char *) pi->spiCommunity, pi->spiPduType) ==
            TM_SNMP_RECORD_LOCKED)
        {
/*	allow one retry	*/
            struct timeval timeout;
            timeout.tv_sec = 0L;
            timeout.tv_usec = TM_SNMP_COMMUNITY_LOCK_DELAY * 1000L;
            select (0, (fd_set *) 0, (fd_set *) 0, (fd_set *) 0, &timeout);
        }
/***
        if (tfGetCommunity ((char *) pi->spiCommunity, pi->spiPduType) == -1)
***/
        err = tfGetCommunity ((char *) pi->spiCommunity, pi->spiPduType);
/**
tm_snmp_log_msg1("ERR = %d", err);
**/
        if(err < 0)
        {
            if(err == -1)
                mib_snmp->snmpInBadCommunityNames++;
            if(err == -2)
                mib_snmp->snmpInBadCommunityUses++;
            if (mib_snmp->snmpEnableAuthTraps == 1)
            {
                n = tfSendTrapsV1 (TM_SNMP_TRAP_AUTHFAIL, 0, 0);
                if (n)
                {
                    tm_snmp_log_msg1 (
                        "send SNMP_TRAP_AUTHFAIL returned %d\n", n);
                }
                tfFreeBindings (start_pass);
                mib_snmp->snmpOutTraps++;
#ifdef TM_SNMP_AGENT_V2C
                if(time && trap_oid && auth_trap)
                {
                    pass = start_pass = tfFillTrapVars (
                        time, 9, TM_SNMP_TIMETICKS, &timev, 1, &pdu_error);
                    if (pdu_error)
                    {
                        tm_snmp_log_msg1(
                            "Can't build SPEC_TRAP_RS, err = %x\n", pdu_error);
                        tfFreeBindings (start_pass);
                        goto ExitSnmpdHandleCommunity;
                    }
                    pass->next = tfFillTrapVars (
                        trap_oid, 11, ASN_OBJECT_ID, auth_trap, 11,
                        &pdu_error);
                    if (pdu_error)
                    {
                        tm_snmp_log_msg1 (
                            "Can't build SPEC_TRAP_RS, err = %x\n", pdu_error);
                        tfFreeBindings (start_pass);
                        goto ExitSnmpdHandleCommunity;
                    }
                    n = tfSendTrapsV2 (start_pass);
                    if (n)
                    {
                        tm_snmp_log_msg1 (
                            "send V2 SNMP_TRAP_AUTHFAIL returned %d\n", n);
                    }
                    mib_snmp->snmpOutTraps++;
#ifdef TM_SNMP_AGENT_V3
                    n = tfSendTrapsV3 (start_pass);
                    if (n)
                    {
                        tm_snmp_log_msg1 (
                            "send V3 SNMP_TRAP_AUTHFAIL returned %d\n", n);
                    }
                    mib_snmp->snmpOutTraps++;
#endif /* TM_SNMP_AGENT_V3 */
                    tfFreeBindings (start_pass);
                }
#endif /* TM_SNMP_AGENT_V2C */
            }
            goto ExitSnmpdHandleCommunity;
        }
    }
    else
    {
        mib_snmp->snmpInBadVersions++;
        tm_snmp_log_msg1 (
            "Bad Version %ld\n", (pi->spiVersion));
        goto ExitSnmpdHandleCommunity;
    }

    retCode = 1; /* success */

 ExitSnmpdHandleCommunity:
#ifdef TM_SNMP_AGENT_V2C
/* free memory which we may have allocated for local use */
    if (time)
    {
        tm_snmp_free(time);
    }
    if (trap_oid)
    {
        tm_snmp_free(trap_oid);
    }
    if (auth_trap)
    {
        tm_snmp_free(auth_trap);
    }
#endif /*  TM_SNMP_AGENT_V2C */

    return retCode;
}

/************************************************************
*
* FUNCTION: tfParseCommunityString
*
* PURPOSE
*  parses community string
*
* PARAMETERS:		
*  data(IN)
*    pointer to 'community' field
*  length(IN/OUT)
*    on entry, the number of valid bytes following 'community',
*    on exit the number of valid bytes following next field.
*  pi(IN)
*    pointer to SNMP packet
*
* RETURNS
*  pointer to the first byte beyond community on success,
*  NULL on any error.
*
*************************************************************/

static unsigned char *
tfParseCommunityString (
    unsigned char *data, int *length, struct tsSnmpPacketInfo *pi)
{
    unsigned char type;
    unsigned char *comm_buff;

    comm_buff = (unsigned char *)tm_snmp_malloc(2048 * sizeof(char));
    if(!comm_buff)
    {
        tm_snmp_log_msg0 ("cannot allocate comm_buff\n");
        return 0;
    }
    data = asn_parse_string (
        data, length, &type, comm_buff/*pi->spiCommunity*/, &pi->spiCommunityLen);
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of community\n");
        tm_snmp_free(comm_buff);
        return 0;
    }
    if(pi->spiCommunityLen > TM_SNMP_MAX_COMMUNITY_LEN)
    {
        tm_snmp_log_msg0 ("community too long\n");
        tm_snmp_free(comm_buff);
        return 0;
    }
    tm_snmp_strncpy(pi->spiCommunity, comm_buff, pi->spiCommunityLen);
    pi->spiCommunity[pi->spiCommunityLen] = '\0';
    tm_snmp_free(comm_buff);

    return data;
}

/************************************************************
*
* FUNCTION: tfBuildPduHeader
*
* PURPOSE
*  Builds 'sequence' and 'version' fields of PDU
*
* PARAMETERS:		
*  out_data (IN)
*    pointer to the output PDU
*  out_length(IN/OUT)
*    on entry, the number of valid bytes following 'out_data',
*    on exit the number of valid bytes following 'version'.
*  pi(IN)
*    pointer to SNMP packet
*  remaining(OUT)
*    pointer to sequence length
*  seq_hr_length(OUT)
*    pointer to sequence length
*
* RETURNS
*  pointer to the field following 'version' in the output PDU,
*  NULL on any error.
*
*************************************************************/

unsigned char *
tfBuildPduHeader (
    unsigned char *out_data, int *out_length,
    struct tsSnmpPacketInfo *pi, int *remaining, int *seq_hdr_length)
{
    unsigned char *cp;

    cp = asn_build_sequence (
        out_data, out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), 0);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 sequence build error\n");
        return 0;
    }

    *remaining = (int) (cp - out_data);

    *seq_hdr_length = (int) (cp - out_data);

    cp = asn_build_int (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        &pi->spiVersion, sizeof (long));
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 version build error\n");
        return 0;
    }

    return cp;
}

/************************************************************
*
* FUNCTION: tfParsePduBody
*
* PURPOSE
*  Parses PDU
*
* PARAMETERS:		
*  data (IN)
*    pointer to 'reqid' field
*  length(IN/OUT)
*    on entry, the number of valid bytes following 'reqid',
*    on exit the number of valid bytes following 'errindex'.
*  reqid(IN)
*    pointer to 'reqid'
*  errstat(IN)
*    pointer to 'errstat'
*  errindex(IN)
*    pointer to 'errindex'
*
* RETURNS
*  pointer to 'varbinds' on success, NULL on any error.
*
*************************************************************/

static unsigned char *
tfParsePduBody (
    unsigned char *data, int *length, long *reqid,
    long *errstat, long *errindex)
{
    unsigned char type;

    data = asn_parse_int (data, length, &type, reqid, sizeof (long));
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of reqid\n");
        return 0;
    }

    data = asn_parse_int (data, length, &type, errstat, sizeof (long));
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of errstat\n");
        return 0;
    }

    data = asn_parse_int (data, length, &type, errindex, sizeof (long));
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of errindex\n");
        return 0;
    }
    return data;
}

/************************************************************
*
* FUNCTION: tfUpdateStatistics
*
* PURPOSE
*  Updates MIB-II snmp group variables
*
* PARAMETERS:		
*  type(IN)
*    PDU type
*
* RETURNS
*  None.
*
*************************************************************/


static void
tfUpdateStatistics (unsigned char type)
{
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    switch (type)
    {
    case TM_SNMP_GET_REQ_MSG:
        mib_snmp->snmpInGetRequests++;
        break;
    case TM_SNMP_GETNEXT_REQ_MSG:
        mib_snmp->snmpInGetNexts++;
        break;
    case TM_SNMP_SET_REQ_MSG:
        mib_snmp->snmpInSetRequests++;
        break;
    }
}

/************************************************************
*
* FUNCTION: tfCheckPduType 
*
* PURPOSE
*  Verifies PDU type
*
* PARAMETERS:		
*  type(IN)
*    PDU type
*  version
*    PDU version
*
* RETURNS
*  1 on success, NULL on any error.
*
*************************************************************/

static int
tfCheckPduType (unsigned char type, long version)
{

#ifdef TM_SNMP_AGENT_V2C
    if (type != TM_SNMP_GET_REQ_MSG
        && type != TM_SNMP_GETNEXT_REQ_MSG && type != TM_SNMP_SET_REQ_MSG
        && type != TM_SNMP_BULK_REQ_MSG)
#else /*  TM_SNMP_AGENT_V2C */
    if (type != TM_SNMP_GET_REQ_MSG
        && type != TM_SNMP_GETNEXT_REQ_MSG && type != TM_SNMP_SET_REQ_MSG)
#endif /*  TM_SNMP_AGENT_V2C */
    {
#ifdef TM_SNMP_AGENT_V3
/** IWL 3.5.1.7 **/
        if(version == TM_SNMP_VERSION_3)
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpV3Tables.snmpMpdStats.smsUnkPduHandlers++;
        else
{
tm_snmp_log_msg0("AGT V3 def, PDU type wrong, INCR\n");
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp.snmpInASNParseErrs++;
}
/** end IWL 3.5.1.7 **/
#else /* ! TM_SNMP_AGENT_V3 */
        if(version != TM_SNMP_VERSION_3)
{
tm_snmp_log_msg0("AGT V3 NOT def, PDU type wrong, INCR\n");
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp.snmpInASNParseErrs++;
}
#endif /* ! SNMP_AGENT_V3 */
        return 0;
    }
/*  tm_snmp_log_msg0("CHECK PDU TYPE returning 1");*/
    return 1;
}

/************************************************************
*
* FUNCTION: tfBuildPduBody 
*
* PURPOSE
*  builds header, reqid, errstat, and errindex of RESPONSE PDU
*
* PARAMETERS:		
*  out_reqid(OUT)
*    pointer to the response 'reqid' field
*  out_header(IN)
*    pointer to the response header 
*  out_length(IN/OUT)
*    on entry, the number of valid bytes following 'reqid',
*    on exit the number of valid bytes following 'errindex'.
*  wrong_id(IN)
*    a flag to build either REPORT or RESPONSE PDU
*  type(IN)
*    PDU type
*  reqid(IN)
*    poointer to reqid for RESPONSE PDU type
*  out_data(OUT)
*    pointer to the first byte after 'errindex'
*
* RETURNS
*  1 on success, NULL on any error.
*
*************************************************************/

static int
tfBuildPduBody (
    unsigned char **out_reqid, unsigned char *out_header,
    int *out_length, int wrong_id, unsigned char type, long *reqid,
    unsigned char **out_data)
{
    long zero = 0;

    *out_reqid = asn_build_sequence (
        out_header, out_length,
        (unsigned char) (wrong_id ? TM_SNMP_REPORT_REQ_MSG
                         : TM_SNMP_GET_RSP_MSG), 0);
    if (*out_reqid == 0)
    {
        tm_snmp_log_msg0 ("bad build of REPORT_REQ_MSG/GET_RSP_MSG\n");
        return 0;
    }

    *out_data = asn_build_int (
        *out_reqid, out_length, type,
        /**LGG050902(wrong_id ? &zero : reqid)**LGG050902**/reqid, sizeof (long));
    if (*out_data == 0)
    {
        tm_snmp_log_msg0 ("build reqid failed");
        return 0;
    }
/**	errstat	**/
    *out_data = asn_build_int (
        *out_data, out_length, type, &zero, sizeof (zero));
    if (*out_data == 0)
    {
        tm_snmp_log_msg0 ("build errstat failed");
        return 0;
    }
/**	errindex	**/
    *out_data = asn_build_int (
        *out_data, out_length, type, &zero, sizeof (zero));
    if (*out_data == 0)
    {
        tm_snmp_log_msg0 ("build errindex failed");
        return 0;
    }
    return 1;
}

/************************************************************
*
* FUNCTION: tfParseV3pduOrCommunity 
*
* PURPOSE
*  Parse V3 PDU if the request PDU is v3, otherwise parses
*  community field
*
* PARAMETERS:
*  data(IN)
*    pointer to REQUEST PDU		
*  length(IN/OUT)
*    on entry, the number of valid bytes in REQUEST PDU,
*    on exit the number of valid bytes following 'errindex'
*  v3_packet(IN)
*    pointer to SNMPv3 packet for SNMPv3 request, not used
*    otherwise
*  auth_par_ptr(OUT)
*    pointer to msgAuthenticationParameters field
*  priv_par_ptr(OUT)
*    pointer to msgPrivacyParameters field
*  startData(IN/OUT)
*    on entry, pointer to REQUEST PDU,		
*    on exit, pointer to RESPONSE PDU		
*  startLength(IN/OUT)
*    on entry, the number of valid bytes in REQUEST PDU,
*    on exit the number of valid bytes in RESPONSE PDU
*  wrong_id(OUT)
*    pointer to a flag to build either REPORT or RESPONSE PDU
*  type(IN)
*    PDU type
*  a_prot(OUT)
*    pointer to authentication protocol field
*  pi(IN)
*    pointer to SNMP packet
*
* RETURNS
*  pointer to the byte following 'errindex' on success, NULL on any error.
*
*************************************************************/

#ifdef TM_SNMP_AGENT_V3
static unsigned char *
tfParseV3pduOrCommunity (
    unsigned char *data, int *length, struct tsSnmpV3Packet *v3_packet,
    unsigned long *auth_par_ptr, unsigned long *priv_par_ptr,
    unsigned char *startData, int startLength, int *wrong_id, int *a_prot,
    struct tsSnmpPacketInfo *pi)
#else
static unsigned char *
tfParseV3pduOrCommunity (
    unsigned char *data, int *length, unsigned long *v3_packet,
    unsigned long *auth_par_ptr, unsigned long *priv_par_ptr,
    unsigned char *startData, int startLength, int *wrong_id, int *a_prot,
    struct tsSnmpPacketInfo *pi)
#endif
{
    unsigned char *return_data;
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    if (pi->spiVersion == TM_SNMP_VERSION_3)
    {
#ifdef TM_SNMP_AGENT_V3
        return_data = tfParseV3Pdu (
            data, length, v3_packet, auth_par_ptr, priv_par_ptr, startData,
            startLength, wrong_id, a_prot);
        if (!return_data)
        {
/** IWL 3.0.6.5, 3.0.6.6 **/
/** 052302 **/
            if(/***v3_packet->sv3pGlobalData.smgdMsgFlags &&***/
((v3_packet->sv3pGlobalData.smgdMsgFlags & 0x03) != 0x02))
{
tm_snmp_log_msg0("BAD parse tfParseV3Pdu");
if(v3_packet->sv3pGlobalData.smgdMsgId > 0x7fffffff || v3_packet->sv3pGlobalData.smgdMsgId < 0)
                mib_snmp->snmpInASNParseErrs++;
/** end IWL 3.0.6.5, 3.0.6.6 **/
            tm_snmp_log_msg0 ("bad parse of v3 pdu, INCR\n");
}
            return 0;
        }


/*****LGG051402*****/
if(v3_packet->sv3pSecurityParams.suspMsgUserNameLen > 32)
	{
tm_snmp_log_msg0("USR NAME len > 32");
            mib_snmp->snmpInASNParseErrs++;
            return 0;
        }
/*****LGG051402*****/



if(v3_packet->sv3pGlobalData.smgdMsgFlags  == 0)
	{
          tm_snmp_log_msg0("MSG FLAG = 0, INCR\n");
/**************LGG 052302
            mib_snmp->snmpInASNParseErrs++;
            return 0;
**********************/
        }
 tm_snmp_log_msg1("PARSE V3 PDU returned wrong id = %d", *wrong_id);

if(*wrong_id)
v3_packet->sv3pGlobalData.smgdMsgFlags  == 0;
#if 0

        {
/**
            char c_temp[100];
**/
            char *c_temp;
            c_temp = tm_snmp_malloc(100 * sizeof(char));
            if(!c_temp)
            {
                tm_snmp_log_msg0 ("Cannot allocate c_temp\n");
                return 0;
            }
            tm_snmp_bzero (c_temp, 100);
            tm_snmp_strncpy (
                c_temp, v3_packet->sv3pMsgData.smdContextName,
                v3_packet->sv3pMsgData.smdContextNameLen);
/***
            tm_snmp_log_msg2 (
                "context name = %s, len = %d\n",
                c_temp,
                v3_packet->sv3pMsgData.smdContextNameLen);
***/
            tm_snmp_free(c_temp);
        }
#endif
/**
        tm_snmp_log_msg3 (
            "sec model = %ld, user name = %s, len = %d\n",
            v3_packet->sv3pGlobalData.smgdMsgSecurityModel,
            v3_packet->sv3pSecurityParams.suspMsgUserName,
            v3_packet->sv3pSecurityParams.suspMsgUserNameLen);
**/
#endif /* TM_SNMP_AGENT_V3 */

#ifndef TM_SNMP_AGENT_V3
        tm_snmp_log_msg0 ("Cannot handle SNMPv3 packet\n");
        return 0;
#endif /* TM_SNMP_AGENT_V3 */
    }
    else
    {
        return_data = tfParseCommunityString (data, length, pi);
        if (!return_data)
        {
            mib_snmp->snmpInASNParseErrs++;
            tm_snmp_log_msg0 ("bad parse of community, INCR\n");
            return 0;
        }
    }
    return return_data;
}

/**********************************************************************/

static void
aux_print ()
{
    int g;
    ttSnmpSetHandling *ptr;
    tm_snmp_log_msg0 ("\tAFTER 1st pass:\n");
    ptr = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSetListStart;
    while (ptr->next)
    {
        tm_snmp_log_msg0 ("incoming oid = ");
        for (g = 0; g < ptr->incoming_oid_len; g++)
            tm_snmp_log_msg1 (".%ld", (ptr->incoming_oid[g]));
        tm_snmp_log_msg2 (
            "\nincoming value type = %d, length = %d, value = ",
            (ptr->incoming.type), 
            (ptr->incoming.length));
        switch (ptr->incoming.type)
        {
        case TM_SNMP_INTEGER:
        case TM_SNMP_IPADDRESS:
            tm_snmp_log_msg1 (
                "%d\n", *((int *) ptr->incoming.value));
            break;
        case TM_SNMP_STRING:
            tm_snmp_log_msg1 ("%s\n", ptr->incoming.value);
            break;
        case TM_SNMP_OBJID:
            for (g = 0; g < ptr->incoming.length; g++)
                tm_snmp_log_msg1 (
                    ".%ld",
                    *((oid *) ptr->incoming.value + g));
            tm_snmp_log_msg0 ("\n");
            break;
        default:
            for (g = 0; g < ptr->incoming.length; g++)
                tm_snmp_log_msg1 (
                    "%lx ",
                    *((long *) ptr->incoming.value + g));
            tm_snmp_log_msg0 ("\n");
            break;
        }
        if (ptr->value_exists)
        {
            tm_snmp_log_msg2 (
                "existing value type = %d, existing length = %d, value = ",
                (ptr->existing.type), 
                (ptr->existing.length));
            switch (ptr->existing.type)
            {
            case TM_SNMP_INTEGER:
            case TM_SNMP_IPADDRESS:
                tm_snmp_log_msg1 (
                    "%x\n", *((int *) ptr->existing.value));
                break;
            case TM_SNMP_STRING:
                tm_snmp_log_msg1 (
                    "%s\n", ptr->existing.value);
                break;
            case TM_SNMP_OBJID:
                for (g = 0; g < ptr->existing.length; g++)
                    tm_snmp_log_msg1 (
                        ".%ld",
                        *((oid *) ptr->existing.value + g));
                tm_snmp_log_msg0 ("\n");
                break;
            default:
                for (g = 0; g < ptr->existing.length; g++)
                    tm_snmp_log_msg1 (
                        "%lx ",
                        *((long *) ptr->existing.value + g));
                tm_snmp_log_msg0 ("\n");
                break;
            }
        }
        else
            tm_snmp_log_msg0 ("\n");
        tm_snmp_log_msg2 (
            "value exists = %d, acl = %d\n\n", 
            (ptr->value_exists),
            (ptr->permission));
        ptr = ptr->next;
    }
}


/************************************************************
*
* FUNCTION: tfSnmpAgentParse 
*
* PURPOSE
*  Parse REQUEST PDU and build either RESPONSE PDU or REPORT PDU
*
* PARAMETERS:
*  data(IN)
*    pointer to the incoming PDU		
*  out_data(OUT)
*    pointer to the outgoing PDU		
*  out_length(OUT)
*    pointer to outgoing PDU length
*
* RETURNS
*  1 on success, NULL on any error.
*
*************************************************************/

int
tfSnmpAgentParse (
    unsigned char *data, int length, unsigned char *out_data, int *out_length)
{
    unsigned char type;
    long reqid, errstat, errindex;
    int startLength = length;
    unsigned char *startData;
    struct tsSnmpPacketInfo packet;
    struct tsSnmpPacketInfo *pi;
    unsigned char *out_auth, *out_header, *out_reqid = 0;
    int sc_h_len = 0;
    int a_prot;
    unsigned char *end_data;
    int length2go;
    int wrong_id = 0;
    unsigned long auth_par_ptr, priv_par_ptr;
    struct tsSnmpCollectConcept *cc_start;
    struct tsMibSnmp *mib_snmp;

#ifdef TM_SNMP_AGENT_V3
    int total_hdr_len = 0;
    int seq_hdr_length = 0;
    struct tsSnmpV3Packet v3_packet;
    unsigned char *sh_start;
    int remain;
    unsigned char iv[TM_SNMP_DES_PROPER_LEN];
#endif /* TM_SNMP_AGENT_V3 */

#ifndef TM_SNMP_AGENT_V3
    unsigned long v3_packet = 0;
    unsigned char iv[1];
#endif /* TM_SNMP_AGENT_V3 */
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInTotalReqVars = 0;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    startData = data;
    pi = (struct tsSnmpPacketInfo *) &packet;
    pi->spiCommunityLen = TM_SNMP_COMMUNITY_MAX_LEN;
    pi->spiVersion = TM_SNMP_VERSION_1; /* initialize to a valid version */

    data = tfParsePduHeader (data, &length, &pi->spiVersion);
    if (!data)
    {
        if (pi->spiVersion != TM_SNMP_VERSION_1 &&
            pi->spiVersion != TM_SNMP_VERSION_2c && pi->spiVersion != TM_SNMP_VERSION_3)
{
/***LGG052002** next line added **/
if(pi->spiVersion < 0 || pi->spiVersion > 2147483647)
            mib_snmp->snmpInASNParseErrs++;
else
            mib_snmp->snmpInBadVersions++;
}
        else
{
        tm_snmp_log_msg0 ("bad parse of PDU header, INCR\n");
            mib_snmp->snmpInASNParseErrs++;
}
        tm_snmp_log_msg0 ("bad parse of PDU header\n");
        return 0;
    }

/*  tm_snmp_log_msg0("AFTER PARSE PDU HDR\n");*/


    data = tfParseV3pduOrCommunity (
        data, &length, &v3_packet, &auth_par_ptr, &priv_par_ptr, startData,
        startLength, &wrong_id, &a_prot, pi);
    if (!data)
    {
/*** 030902
        mib_snmp->snmpInASNParseErrs++;
*** end 030902 ***/
        tm_snmp_log_msg0 ("bad parse of v3 pdu or community\n");
        return 0;
    }

  tm_snmp_log_msg0("AFTER PARSE PDU OR COMMUNITY\n");


    data = asn_parse_header (data, &length, &pi->spiPduType);
    if (data == 0)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("bad header, INCR\n");
        return 0;
    }
/*  tm_snmp_log_msg0("AFTER ans_parse_header");*/

/** moved tfCheckPduType() before tfHandleCommunity() to satisfy IWL 1.1.14 **/
if(wrong_id != 5)
    if (!tfCheckPduType (pi->spiPduType, pi->spiVersion ))
{
tm_snmp_log_msg2("CHECK PDUTYPE with type = %d, vers = %d, returned 0",
pi->spiPduType, pi->spiVersion );

        return 0;
}
    if (pi->spiVersion != TM_SNMP_VERSION_3)
        if (!tfHandleCommunity (pi))
            return 0;
/**
    if (!tfCheckPduType (pi->spiPduType))
        return 0;
**/

  tm_snmp_log_msg0("AFTER CHECK PDU TYPE\n");

    /*
     * Now create the auth_header for the output packet
     * The final lengths are not known now, so they will have
     * to be recomputed later.
     */
    out_auth = out_data;


    if (pi->spiVersion == TM_SNMP_VERSION_3)
    {
#ifdef TM_SNMP_AGENT_V3
/*** added 06/20/02 ***/
        if ((v3_packet.sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG) && 
            wrong_id == 4)
        {
            v3_packet.sv3pGlobalData.smgdMsgFlags = 1;
            v3_packet.sv3pSecurityParams.suspMsgPrivParsLen = 0;
        }
/*** added 06/20/02 ***/
        tfGenerateIV (iv, &v3_packet);

/*  tm_snmp_log_msg0("AFTER GENERATE IV\n");*/

        sh_start = tfBuildV3Hdrs (
            out_data, out_length, pi, &v3_packet, &remain, &seq_hdr_length,
            &auth_par_ptr);
        if (!sh_start)
        {
            tm_snmp_log_msg0 ("tfBuildV3Hdrs error\n");
            return 0;
        }

/**********************
        {
            int s;
            tm_snmp_log_msg0 ("after tfBuildV3Hdrs:\n");
            for (s = 0; s < (int) (sh_start - out_data); s++)
                tm_snmp_log_msg1 ("%02x ", out_data[s]);
            tm_snmp_log_msg0 ("\n");
        }
************************/
        out_header =
            tfBuildScopedHdr (sh_start, out_length, &v3_packet, &sc_h_len);
        if (!out_header)
        {
            tm_snmp_log_msg0 ("tfBuildScopedHdr error\n");
            return 0;
        }
        total_hdr_len = (int) (out_header - out_data - remain);
        length2go = *out_length;
#endif /* TM_SNMP_AGENT_V3 */
    }
    else
    {
        out_header = snmp_auth_build (
            out_auth, out_length, pi->spiCommunity, &pi->spiCommunityLen,
            &pi->spiVersion, 0);
        if (!out_header)
        {
            tm_snmp_log_msg0 ("snmp_auth_build error\n");
            return 0;
        }
    }

    data = tfParsePduBody (data, &length, &reqid, &errstat, &errindex);
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of pdu body, INCR\n");
        mib_snmp->snmpInASNParseErrs++;
        return 0;
    }

/* create the requid, errstatus, errindex for the output packet */
    type = (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER);
    if (!tfBuildPduBody (
        &out_reqid, out_header, out_length, wrong_id, type, &reqid, &out_data))
        return 0;

    tfUpdateStatistics (pi->spiPduType);

#ifdef TM_SNMP_AGENT_V2C

    if (pi->spiPduType == TM_SNMP_BULK_REQ_MSG)
        errstat = tfBulkVarOpList (
            data, length, out_data, *out_length, (int) errstat,
            (int) errindex, &errindex, pi, wrong_id, &v3_packet);
    else
        errstat = tfParseVarOpList (
            data, length, out_data, *out_length, &errindex, pi,
            TM_SNMP_RESERVE1, wrong_id, &v3_packet
#ifdef TM_SNMP_SET_ROLLBACK
            , cc_start
#endif /* TM_SNMP_SET_ROLLBACK */
             );

#else /*SNMP_AGENT_V2C */

    errstat = tfParseVarOpList (
        data, length, out_data, *out_length, &errindex, pi, TM_SNMP_RESERVE1,
        wrong_id, 0
#ifdef TM_SNMP_SET_ROLLBACK
        , cc_start
#endif /* TM_SNMP_SET_ROLLBACK */
        );

#endif /*SNMP_AGENT_V2C */

    end_data = pi->spiPacketEnd;

    if (pi->spiPduType == TM_SNMP_SET_REQ_MSG 
        && (errstat != TM_SNMP_ERR_NOERROR || wrong_id))
        tfFreeListStart ();

    if (pi->spiPduType == TM_SNMP_SET_REQ_MSG 
        && errstat == TM_SNMP_ERR_NOERROR && !wrong_id)
    {
/***
        aux_print ();
***/
        cc_start = tfGenerateConcept (&errstat, &errindex);
        if (!cc_start)
        {
            tfFreeCollectConcept (cc_start);
            goto error_processing;
        }
        tfFindDefvals (cc_start);
/**
        aux_collect (cc_start);
**/
        errstat = tfProcessConcept (cc_start, &errindex);
        if (errstat != TM_SNMP_ERR_NOERROR)
            tfFreeCollectConcept (cc_start);

        if (errstat == TM_SNMP_ERR_NOERROR)
        {
            errstat = tfParseVarOpList (
                data, length, out_data, *out_length,
                &errindex, pi, TM_SNMP_COMMIT, wrong_id, &v3_packet
#ifdef TM_SNMP_SET_ROLLBACK
                , cc_start
#endif /* TM_SNMP_SET_ROLLBACK */
                );
            tfFreeCollectConcept (cc_start);

            if (tfCreateIdentical
                (startData, out_auth, startLength, errstat, errindex, pi,
                 &length2go, sc_h_len, iv, a_prot))
            {
                *out_length = (int) (pi->spiPacketEnd - out_auth);
                return 1;
            }
            else
            {
                tm_snmp_log_msg1 (
                    "%s: tfCreateIdentical returned 0\n",
                    "tfSnmpAgentParse");
                return 0;
            }
        }
    }

 error_processing:
    switch ((short) errstat)
    {
    case TM_SNMP_ERR_NOERROR:
        if (pi->spiPduType != TM_SNMP_SET_REQ_MSG)
        {
            mib_snmp->snmpInTotalReqVars +=
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInTotalReqVars;
        }

        if (pi->spiVersion == TM_SNMP_VERSION_3)
        {
#ifdef TM_SNMP_AGENT_V3
            if (!tfAmendV3Hdr (
                out_auth, out_header, &length2go, (unsigned char)
                (wrong_id ? TM_SNMP_REPORT_REQ_MSG : TM_SNMP_GET_RSP_MSG),
                end_data, total_hdr_len, sh_start, sc_h_len))
            {
                tm_snmp_log_msg0 ("tfAmendV3Hdr failed");
                return 0;
            }
/*** amendeded 06/20/02 ***/
/**            if (v3_packet.sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG) **/
               if ((v3_packet.sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG) 
                   && wrong_id != 4)
/*** amendeded 06/20/02 ***/
            {
/***
                unsigned char ciphertext[TM_SNMP_MAX_LEN];
                unsigned char buffer[200];
***/
                unsigned char *ciphertext;
                unsigned char *buffer;

                int ctlen;
                int out_length = TM_SNMP_MAX_LEN;

                ciphertext = (unsigned char *)
                    tm_snmp_malloc(TM_SNMP_MAX_LEN * sizeof(char));
                if(!ciphertext)
                {
                    tm_snmp_log_msg0("Cannot allocate ciphertext. Returning 0\n");
                    return 0;
                }
                buffer = (unsigned char *)tm_snmp_malloc(200 * sizeof(char));
                if(!buffer)
                {
                    tm_snmp_log_msg0("Cannot allocate buffer. Returning 0\n");
                    return 0;
                }
                ctlen = tfEncryptScopedPdu (
                    end_data, sh_start, iv, ciphertext);
                *(out_auth + 3) = ctlen + 2 + sh_start - out_auth - 4;
                end_data += ctlen + 2 - (end_data - sh_start);
                pi->spiPacketEnd = end_data;
                asn_build_string (
                    buffer, &out_length,
                    (unsigned char) (ASN_UNIVERSAL |
                                     ASN_PRIMITIVE |
                                     ASN_OCTET_STR), ciphertext, ctlen);
                tm_snmp_bcpy ((char *) sh_start, (char *) buffer, ctlen + 6);

                tm_snmp_free(ciphertext);
                tm_snmp_free(buffer);
            }

            if (/***LGG050902**!wrong_id &&**LGG050902**/ v3_packet.sv3pSecurityParams.suspMsgAuthParsLen)
            {
                if (a_prot == TM_SNMP_MD5_PROTOCOL)
                {
                    if (tfMDsign (
                        out_auth, pi->spiPacketEnd - out_auth,
                        (unsigned char *) auth_par_ptr,
                        TM_SNMP_HMACMD5_DIGEST_LEN,
                        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                        snmpInitSecurity.snmpKeyedHashMd5,
                        TM_SNMP_HMACMD5_PROPER_LEN))
                    {
                        tm_snmp_log_msg0 ("tfMDsign on building failed\n");
                        return 0;
                    }
                }
            }
#endif /* TM_SNMP_AGENT_V3 */
        }
        else
        {
            /* re-encode the headers with the real lengths */
            *out_length = (int) (pi->spiPacketEnd - out_header);
            out_data = asn_build_sequence (
                out_header, out_length,
                TM_SNMP_GET_RSP_MSG, (int) (pi->spiPacketEnd - out_reqid));
            if (out_data != out_reqid)
            {
                tm_snmp_log_msg0 ("internal error: header");
                return 0;
            }

            *out_length = (int) (pi->spiPacketEnd - out_auth);
            out_data = snmp_auth_build (
                out_auth, out_length, pi->spiCommunity, &pi->spiCommunityLen,
                &pi->spiVersion, (int) (pi->spiPacketEnd - out_header));
            if (out_data != out_header)
            {
                tm_snmp_log_msg0 ("internal error\n");
                return 0;
            }
        }
        break;

/**#ifdef TM_SNMP_AGENT_V2C**/
    case TM_SNMP_ERR_NOACCESS:
    case TM_SNMP_ERR_WRONGTYPE:
    case TM_SNMP_ERR_WRONGLENGTH:
    case TM_SNMP_ERR_WRONGENCODING:
    case TM_SNMP_ERR_WRONGVALUE:
    case TM_SNMP_ERR_NOCREATION:
    case TM_SNMP_ERR_INCONSISTENTVALUE:
    case TM_SNMP_ERR_INCONSISTENTNAME:
    case TM_SNMP_ERR_RESOURCEUNAVAILABLE:
    case TM_SNMP_ERR_COMMITFAILED:
    case TM_SNMP_ERR_UNDOFAILED:
    case TM_SNMP_ERR_AUTHORIZATIONERROR:
    case TM_SNMP_ERR_NOTWRITABLE:
/**#endif**/ /* TM_SNMP_AGENT_V2C */
    case TM_SNMP_ERR_NOSUCHNAME:
    case TM_SNMP_ERR_BADVALUE:
    case TM_SNMP_ERR_GENERR:
    case TM_SNMP_PARSE_ERROR:
        if (errstat == TM_SNMP_ERR_NOACCESS ||
            errstat == TM_SNMP_ERR_NOCREATION ||
            errstat == TM_SNMP_ERR_AUTHORIZATIONERROR ||
            errstat == TM_SNMP_ERR_NOTWRITABLE ||
            errstat == TM_SNMP_ERR_INCONSISTENTNAME ||
            errstat == TM_SNMP_ERR_NOSUCHNAME)
            mib_snmp->snmpOutNoSuchNames++;
        if (errstat == TM_SNMP_ERR_NOACCESS
            || errstat == TM_SNMP_ERR_NOCREATION
            || errstat == TM_SNMP_ERR_NOTWRITABLE
            || errstat == TM_SNMP_ERR_NOSUCHNAME)
            mib_snmp->snmpInBadCommunityUses++;
        if (errstat == TM_SNMP_ERR_WRONGVALUE
            || errstat == TM_SNMP_ERR_BADVALUE)
            mib_snmp->snmpOutBadValues++;
        if (errstat == TM_SNMP_PARSE_ERROR
            || errstat == TM_SNMP_BUILD_ERROR)
        {
            errindex = 0;
/*		mib_snmp->snmpSilentDrops++;*/
            errstat = TM_SNMP_ERR_TOOBIG;
        }
        if (tfCreateIdentical (
            startData, out_auth, startLength, errstat, errindex, pi,
            &length2go, sc_h_len, iv, a_prot))
        {
            *out_length = (int) (pi->spiPacketEnd - out_auth);
            return 1;
        }
        tm_snmp_log_msg0 ("tfCreateIdentical failed on ERR\n");
        return 0;
    case TM_SNMP_ERR_TOOBIG:
        errindex = 0;
        if (tfCreateIdentical (
            startData, out_auth, startLength, errstat, errindex, pi,
            &length2go, sc_h_len, iv, a_prot))
        {
            *out_length = (int) (pi->spiPacketEnd - out_auth);
            return 1;
        }
        return 0;
    default:
        tm_snmp_log_msg1 ("Unknown errstat = %ld\n", errstat);
        return 0;
    }

    *out_length = (int) (pi->spiPacketEnd - out_auth);

    return 1;
}

/******************************************************************/

static void
aux_collect (struct tsSnmpCollectConcept *cc_start)
{
    int i;
    struct tsSnmpCollectConcept *cc_entry;

    tm_snmp_log_msg0 ("COLLECT:\n");
    cc_entry = cc_start;
    while (cc_entry)
    {
        for (i = 0; i < cc_entry->sccConceptRootLen; i++)
            tm_snmp_log_msg1 (
                ".%ld", (cc_entry->sccConceptRoot[i]));
        tm_snmp_log_msg3 (
            "\t%d %d %d ", 
            (cc_entry->sccStatusColInst),
            (cc_entry->sccExistingStatusColInst), 
            (cc_entry->sccRowExists));
        tm_snmp_log_msg3 (
            "%ld; %d %d\t", (cc_entry->sccOrder), 
            (cc_entry->sccConceptRootLen),
            (cc_entry->sccConceptIndexLen));
        for (i = 0; i < cc_entry->sccConceptIndexLen; i++)
            tm_snmp_log_msg1 (
                ".%ld", (cc_entry->sccConceptIndex[i]));
        for (i = 0; cc_entry->sccColNums[i]; i++)
            tm_snmp_log_msg1 (
                "   %d ", (cc_entry->sccColNums[i]));
        tm_snmp_log_msg0 ("  no defaults: ");
        for (i = 0; cc_entry->sccNoDefvalCols[i]; i++)
            tm_snmp_log_msg1 (
                "   %d ", (cc_entry->sccNoDefvalCols[i]));
        tm_snmp_log_msg0 ("\n");
        cc_entry = cc_entry->next;
    }
}

/************************************************************
*
* FUNCTION: tfProcessConcept 
*
* PURPOSE
*  In case of SET REQUEST, and if a conceptual row table is affected,
*  estimate a validity of the request
*
* PARAMETERS:
*  cc_start(IN)
*    pointer to the member in the linked list of requests		
*  errindex(OUT)
*    pointer to the 'errindex'		
*
* RETURNS
*  SNMP_ERR_NOERROR on success, SNMP_ERR_INCONSISTENTVALUE, 
*  or SNMP_ERR_WRONGVALUE, or SNMP_ERR_RESOURCEUNAVAILABLE on error, 
*  per RFC 1903.
*
*************************************************************/

static long
tfProcessConcept (struct tsSnmpCollectConcept *cc_start, long *errindex)
{
    struct tsSnmpCollectConcept *cc_entry;
    int i, k;

    cc_entry = cc_start;
    while (cc_entry)
    {
        if (cc_entry->sccConceptRootLen)
        {
            if (!cc_entry->sccStatusColInst)
            {
                if (!cc_entry->sccRowExists)
                {
                    *errindex = cc_entry->sccOrder;
                    tm_snmp_log_msg1 (
                        "modification of a non-existing row, order = %d."
                        " Error\n", (cc_entry->sccOrder));
                    return TM_SNMP_ERR_INCONSISTENTNAME/*VALUE*/;
                }
                tm_snmp_log_msg1 (
                    "modification of an existing row, order = %d. OK\n",
                    (cc_entry->sccOrder));
            }
            else
            {
                int ii;
                /** put this test inside 'set' function	**/
                if (cc_entry->sccStatusColInst != TM_SNMP_ROWSTATUS_ACTIVE
                    && cc_entry->sccStatusColInst !=
                    TM_SNMP_ROWSTATUS_NOTINSERVICE
                    && cc_entry->sccStatusColInst !=
                    TM_SNMP_ROWSTATUS_CREATEANDGO
                    && cc_entry->sccStatusColInst !=
                    TM_SNMP_ROWSTATUS_CREATEANDWAIT
                    && cc_entry->sccStatusColInst != TM_SNMP_ROWSTATUS_DESTROY)
                {
                    *errindex = cc_entry->sccOrder;
                    tm_snmp_log_msg1 (
                        "Wrong row status, order = %d\n", 
                        (cc_entry->sccOrder));
                    return TM_SNMP_ERR_WRONGVALUE;
                }
                switch (cc_entry->sccExistingStatusColInst)
                {
                case 0:        /* row doesn't exist */
                    if (cc_entry->sccStatusColInst == 
                        TM_SNMP_ROWSTATUS_ACTIVE
                        || cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_NOTINSERVICE)
                    {
                        *errindex = cc_entry->sccOrder;
                        tm_snmp_log_msg1 (
                            "Inconsistent row status for non-existing row,"
                            " order = %d\n",
                             (cc_entry->sccOrder));
                        return TM_SNMP_ERR_INCONSISTENTVALUE;
                    }
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_CREATEANDGO)
                    {
                        if(!tfCompare(cc_entry->sccConceptRoot, cc_entry->sccConceptRootLen,  
                            tlConceptualTables[1].concept_root, cc_entry->sccConceptRootLen) && 
                            (cc_entry->sccConceptIndex[1] < 1 || cc_entry->sccConceptIndex[1] > 32))
                                return TM_SNMP_ERR_NOCREATION;

                        for (i = 0; cc_entry->sccNoDefvalCols[i]; i++)
                        {
                            for (k = 0; cc_entry->sccColNums[k]; k++)
                                if (cc_entry->sccColNums[k] ==
                                    cc_entry->sccNoDefvalCols[i])
                                    break;
                            if (!cc_entry->sccColNums[k])
                            {
                                *errindex = cc_entry->sccOrder;
                                tm_snmp_log_msg1 (
                                    "Inconsistent defval status for"
                                    " non-existing row, order = %d\n",
                                    (cc_entry->sccOrder));
                                return TM_SNMP_ERR_INCONSISTENTVALUE;
                            }
                        }
                    }
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_DESTROY)
                    {
                        tm_snmp_log_msg1 (
                            "do nothing here, order = %d\n",
                            (cc_entry->sccOrder));
                    }
/**	Insert row creation here, order = %d\n", cc_entry->order	**/
                    ii = (*cc_entry->sccCreateMethod) (
                        cc_entry->sccConceptIndex,
                        cc_entry->sccConceptIndexLen,
                        cc_entry->sccStatusColInst);
                    if (ii == -1)
                    {
                        *errindex = cc_entry->sccOrder;
                        tm_snmp_log_msg1 (
                            "Create method returned %d\n",
                            ii);
                        return TM_SNMP_ERR_NOCREATION;
                    }
                    if (ii == 0)
                    {
                        *errindex = cc_entry->sccOrder;
                        tm_snmp_log_msg1 (
                            "Create method returned %d\n",
                            ii);
                        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
                    }
                    break;
                case TM_SNMP_ROWSTATUS_NOTREADY:
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_CREATEANDGO
                        || cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_CREATEANDWAIT)
                    {
                        *errindex = cc_entry->sccOrder;
                        tm_snmp_log_msg0 (
                            "Inconsistent row status for NOTREADY row\n");
                        return TM_SNMP_ERR_INCONSISTENTVALUE;
                    }
                    if (cc_entry->sccStatusColInst == TM_SNMP_ROWSTATUS_ACTIVE
                        || cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_NOTINSERVICE)
                        for (i = 0; cc_entry->sccNoDefvalCols[i]; i++)
                        {
                            for (k = 0; cc_entry->sccColNums[k]; k++)
                                if (cc_entry->sccColNums[k] ==
                                    cc_entry->sccNoDefvalCols[i])
                                    break;
                            if (!cc_entry->sccColNums[k])
                            {
                                *errindex = cc_entry->sccOrder;
                                tm_snmp_log_msg1 (
                                    "Inconsistent defval status for"
                                    " non-existing row, order = %d\n",
                                    (cc_entry->sccOrder));
                                return TM_SNMP_ERR_INCONSISTENTVALUE;
                            }
                        }
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_DESTROY)
                        tm_snmp_log_msg0 ("delete the row\n");
/**	do nothing here		**/
                    break;
                case TM_SNMP_ROWSTATUS_NOTINSERVICE:
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_CREATEANDGO
                        || cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_CREATEANDWAIT)
                    {
                        *errindex = cc_entry->sccOrder;
                        tm_snmp_log_msg0 (
                            "Inconsistent row status for NOTINSERVICE row\n");
                        return TM_SNMP_ERR_INCONSISTENTVALUE;
                    }
                    if (cc_entry->sccStatusColInst == TM_SNMP_ROWSTATUS_ACTIVE)
                        tm_snmp_log_msg0 ("do nothing here\n");
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_NOTINSERVICE)
                        tm_snmp_log_msg0 ("do nothing here\n");
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_DESTROY)
                        tm_snmp_log_msg0 ("delete the row\n");
                    break;
                case TM_SNMP_ROWSTATUS_ACTIVE:
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_CREATEANDGO
                        || cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_CREATEANDWAIT)
                    {
                        *errindex = cc_entry->sccOrder;
                        tm_snmp_log_msg0 (
                            "Inconsistent row status for ACTIVE row\n");
                        return TM_SNMP_ERR_INCONSISTENTVALUE;
                    }
                    if (cc_entry->sccStatusColInst == TM_SNMP_ROWSTATUS_ACTIVE)
                        tm_snmp_log_msg0 ("do nothing here\n");
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_NOTINSERVICE)
                        tm_snmp_log_msg0 ("do nothing here\n");
                    if (cc_entry->sccStatusColInst ==
                        TM_SNMP_ROWSTATUS_DESTROY)
                    {
                        tm_snmp_log_msg0 ("delete the row\n");
                    }
                    break;
                default:
                    *errindex = cc_entry->sccOrder;
                    tm_snmp_log_msg1 (
                        "Wrong existing row status %d\n",
                        (cc_entry->sccExistingStatusColInst));
                    return TM_SNMP_ERR_INCONSISTENTVALUE;
                }
            }
        }
        cc_entry = cc_entry->next;
    }
    *errindex = 0;
    return TM_SNMP_ERR_NOERROR;
}

/************************************************************
*
* FUNCTION: tfGenerateConcept 
*
* PURPOSE
*  Generate a conceptual row entry and insert in the linked list
*
* PARAMETERS:
*  errstat(OUT)
*    pointer to 'errstat'		
*  errindex(OUT)
*    pointer to the 'errindex'		
*
* RETURNS
*  pointer to the new member on success, NULL on error 
*
*************************************************************/

static struct tsSnmpCollectConcept *
tfGenerateConcept (long *errstat, long *errindex)
{
    int i, k;
    ttSnmpSetHandling *set_entry;
    struct tsSnmpCollectConcept *cc_start, *cc_entry;

    cc_start = (struct tsSnmpCollectConcept *)
        tm_snmp_malloc (sizeof (struct tsSnmpCollectConcept));
    if (!cc_start)
    {
        tm_snmp_log_msg0 ("Unable to alloc 'cc_start'\n");
        *errstat = TM_SNMP_ERR_RESOURCEUNAVAILABLE;
        *errindex = 1;          /*can't find anything better now */
        return 0;
    }
    tm_snmp_memset (cc_start, 0, sizeof (struct tsSnmpCollectConcept));
/**
    tm_snmp_log_msg1 ("cc_start @%x\n", cc_start);
**/
    cc_entry = cc_start;

    k = 0;
    set_entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSetListStart;
/**
    tm_snmp_log_msg0 ("generate_concept: before while loop\n");
**/
    while (set_entry)
    {
        if (set_entry->permission == TM_SNMP_RCREATE)
        {
            for (i = 0; TM_SNMP_NUM_CONCEPT_ENTRIES; i++)
            {
                if (tfCompare(
                    set_entry->incoming_oid,
                    tlConceptualTables[i].concept_root_length,
                    tlConceptualTables[i].concept_root,
                    tlConceptualTables[i].concept_root_length) == 0)
                {
                    break;
                }
            }
            if(i == TM_SNMP_NUM_CONCEPT_ENTRIES)
            {
                tm_snmp_log_msg0 ("Unable to find concept entry\n");
                *errstat = TM_SNMP_ERR_RESOURCEUNAVAILABLE;
                *errindex = 1;          /*can't find anything better now */
                return 0;
            }

            while (cc_entry)
            {
                if (!cc_entry->sccConceptRootLen)
                {
                    cc_entry->sccConceptRoot = (oid *)tm_snmp_malloc (
                        tlConceptualTables[i].concept_root_length
                        * sizeof (oid));
                    if (!cc_entry->sccConceptRoot)
                    {
                        tm_snmp_log_msg0 (
                            "Unable to alloc 'cc_entry->concept_root'\n");
                        *errstat = TM_SNMP_ERR_RESOURCEUNAVAILABLE;
                        *errindex = set_entry->order;
                        return 0;
                    }
                    tm_snmp_memset (cc_entry->sccConceptRoot, 0,
                            tlConceptualTables[i].concept_root_length *
                            sizeof (oid));
/***
                    tm_snmp_log_msg1 (
                        "cc_entry->concept_root @%x\n",
                        (cc_entry->sccConceptRoot));
***/
                    tm_snmp_memcpy (
                        cc_entry->sccConceptRoot, set_entry->incoming_oid,
                        tlConceptualTables[i].concept_root_length
                        * sizeof (oid));
                    cc_entry->sccConceptRootLen =
                        tlConceptualTables[i].concept_root_length;

                    cc_entry->sccConceptIndex = (oid *)tm_snmp_malloc (
                        (set_entry->incoming_oid_len
                         - tlConceptualTables[i].concept_root_length
                         - 1) * sizeof (oid));
                    if (!cc_entry->sccConceptIndex)
                    {
                        tm_snmp_log_msg0 (
                            "Unable to alloc 'cc_entry->concept_index'\n");
                        *errstat = TM_SNMP_ERR_RESOURCEUNAVAILABLE;
                        *errindex = set_entry->order;
                        return 0;
                    }
                    cc_entry->sccRowExists = set_entry->value_exists;

                    cc_entry->sccCreateMethod = set_entry->create_method;
                    tm_snmp_log_msg1 (
                        "create method @%x\n",
                        (cc_entry->sccCreateMethod));

                    cc_entry->sccOrder = set_entry->order;
                    tm_snmp_memset (
                        cc_entry->sccConceptIndex, 0,
                        (set_entry->incoming_oid_len
                         - tlConceptualTables[i].concept_root_length - 1)
                        * sizeof (oid));
/***
                    tm_snmp_log_msg1 (
                        "cc_entry->concept_index @%x\n",
                        (cc_entry->sccConceptIndex));
***/
                    tm_snmp_memcpy (
                        cc_entry->sccConceptIndex,
                        &set_entry->incoming_oid[
                            tlConceptualTables[i].concept_root_length + 1],
                        (set_entry->incoming_oid_len
                         - tlConceptualTables[i].concept_root_length - 1)
                        * sizeof (oid));
                    cc_entry->sccConceptIndexLen =
                        set_entry->incoming_oid_len -
                        tlConceptualTables[i].concept_root_length - 1;

                    cc_entry->sccColNums[0] =
                        set_entry->incoming_oid[
                            tlConceptualTables[i].concept_root_length];

                    if (set_entry->incoming_oid[
                        tlConceptualTables[i].concept_root_length] ==
                        tlConceptualTables[i].status_column)
                    {
                        cc_entry->sccStatusColInst =
                            *((int *) set_entry->incoming.value);
                        if (set_entry->value_exists)
                            cc_entry->sccExistingStatusColInst =
                                *((int *) set_entry->existing.value);
                    }

                    break;
                }
                if (tfCompare (
                    set_entry->incoming_oid,
                    tlConceptualTables[i].concept_root_length,
                    cc_entry->sccConceptRoot,
                    tlConceptualTables[i].concept_root_length) == 0
                    && tfCompare (
                        &set_entry->
                        incoming_oid[tlConceptualTables[i].
                                    concept_root_length + 1],
                        set_entry->incoming_oid_len -
                        tlConceptualTables[i].concept_root_length - 1,
                        cc_entry->sccConceptIndex,
                        set_entry->incoming_oid_len -
                        tlConceptualTables[i].concept_root_length -
                        1) == 0)
                {
                    for (k = 0; cc_entry->sccColNums[k]; k++)
                        ;
                    if (k == TM_SNMP_NUM_COLS_IN_CONCEPT_ENTRY)
                    {
                        tm_snmp_log_msg0 ("Can't handle so many columns\n");
                        *errstat = TM_SNMP_ERR_RESOURCEUNAVAILABLE;
                        *errindex = set_entry->order;
                        return 0 /*break */ ;
                    }
                    cc_entry->sccColNums[k] =
                        set_entry->incoming_oid[tlConceptualTables[i].
                                                concept_root_length];
                    break;
                }
                if (!cc_entry->next)
                {
                    cc_entry->next = (struct tsSnmpCollectConcept *)
                        tm_snmp_malloc (
                            sizeof (struct tsSnmpCollectConcept));
                    if (!cc_entry->next)
                    {
                        tm_snmp_log_msg0 (
                            "Unable to alloc 'cc_entry->next'\n");
                        *errstat = TM_SNMP_ERR_RESOURCEUNAVAILABLE;
                        *errindex = set_entry->order;
                        return 0;
                    }
                    tm_snmp_memset (
                        cc_entry->next, 0,
                        sizeof (struct tsSnmpCollectConcept));
                    tm_snmp_log_msg1 (
                        "cc_entry->next @%x\n",
                        (cc_entry->next));
                }
                cc_entry = cc_entry->next;
            }
        }
        set_entry = set_entry->next;
    }
/**
    tm_snmp_log_msg0 ("returning from generate_concept\n");
**/
    *errstat = TM_SNMP_ERR_NOERROR;
    *errindex = 0;
    return cc_start;
}

/************************************************************
*
* FUNCTION: tfFreeCollectConcept 
*
* PURPOSE
*  Deallocate a conceptual row entry 
*
* PARAMETERS:
*  cc_start(IN)
*    pointer to the member in the linked list of requests to be freed
*
* RETURNS
*  None
*
*************************************************************/

static void
tfFreeCollectConcept (struct tsSnmpCollectConcept *cc_start)
{
    struct tsSnmpCollectConcept *cc_entry, *cc_temp;

    if (cc_start)
    {
        cc_entry = cc_start;
        while (cc_entry)
        {
            if(cc_entry->sccConceptRoot)
            {
/**
                tm_snmp_log_msg1 (
                    "freeing %x\n", (cc_entry->sccConceptRoot));
**/
                tm_snmp_free (cc_entry->sccConceptRoot);
            }
            if(cc_entry->sccConceptIndex)
            {
/**
                tm_snmp_log_msg1 (
                    "freeing %x\n", (cc_entry->sccConceptIndex));
**/
                tm_snmp_free (cc_entry->sccConceptIndex);
            }
            cc_temp = cc_entry;
            cc_entry = cc_entry->next;
/**
            tm_snmp_log_msg1 (
                "freeing next D %x\n", cc_temp);
**/
            tm_snmp_free (cc_temp);
        }
    }
}

/************************************************************
*
* FUNCTION: tfSetStartList 
*
* PURPOSE
*  Allocate the sentinel for the linked list of SET varbinds
*
* PARAMETERS:
*  set_list_start(OUT)
*    pointer to the sentinel		
*  list_start(OUT)
*    pointer to the first member of the linked list		
*  rw(IN)
*    flag indicating SET REQUEST PDU		
*
* RETURNS
*  0 on success, 1 on error 
*
*************************************************************/

static int
tfSetStartList (ttSnmpSetHandling **set_list_start,
                ttSnmpSetHandling **list_start, int rw)
{
    if (rw == TM_SNMP_WRITE)
    {
        *set_list_start = (ttSnmpSetHandling *)
            tm_snmp_malloc (sizeof (ttSnmpSetHandling));
        if (!*set_list_start)
            return 1;
        tm_snmp_memset (*set_list_start, 0, sizeof (ttSnmpSetHandling));
        *list_start = *set_list_start;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfFindSetType 
*
* PURPOSE
*  allocate memory for the variable's instance in the incoming SET request 
*  and insert the variable's instance in the linked list of varbinds
*
* PARAMETERS:
*  set_type(IN)
*    pointer to the variable type		
*  list_start(IN)
*    pointer to the linked list member		
*  var_val(IN)
*    pointer to the ASN.1 code variable value		
*  len(IN/OUT)		
*    on entry, pointer to the number of valid bytes following var_val, 
*    on exit pointer to the number of valid bytes following the end of this
*    object
*  set_length(IN)
*    length of the variable value		
*
* RETURNS
*  0 on success, PARSE_ERROR on error 
*
*************************************************************/

static int
tfFindSetType (
    unsigned char *set_type, ttSnmpSetHandling *list_start,
    unsigned char *var_val, int *len, int set_length)
{
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    switch (*set_type)
    {
    case TM_SNMP_INTEGER:
    case TM_SNMP_IPADDRESS:
        list_start->incoming.value = (void *)tm_snmp_malloc (
            sizeof (long) * set_length);
        if (!list_start->incoming.value)
        {
            tm_snmp_log_msg0 ("Can't alloc int or ip\n");
            return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
        }
        if (!asn_parse_int (
            var_val, len, set_type, (long *) list_start->incoming.value,
            sizeof (long)))
        {
/*          tm_snmp_log_msg0("FindSetType, INCR\n"); */
            mib_snmp->snmpInASNParseErrs++;
            return TM_SNMP_PARSE_ERROR;
        }
        break;
    case TM_SNMP_OBJID:
        list_start->incoming.value = (void *)tm_snmp_malloc (
            sizeof (oid) * set_length);
        if (!list_start->incoming.value)
        {
            tm_snmp_log_msg0 ("Cannot alloc inc. oid\n");
            return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
        }
        if (!asn_parse_objid (
            var_val, len, set_type, (oid *) list_start->incoming.value,
            &set_length))
        {
/*          tm_snmp_log_msg0("FindSetType, INCR\n");*/
            mib_snmp->snmpInASNParseErrs++;
            return TM_SNMP_PARSE_ERROR;
        }
        break;
    case TM_SNMP_STRING:
    default:
        list_start->incoming.value = (void *)tm_snmp_malloc (
            sizeof (char) * set_length);
        if (!list_start->incoming.value)
        {
            tm_snmp_log_msg0 ("Cannot alloc inc. string\n");
            return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
        }
        if (!asn_parse_string
            (var_val, len, set_type,
             (unsigned char *) list_start->incoming.value, &set_length))
        {
/*          tm_snmp_log_msg0("FindSetType, INCR\n");*/
            mib_snmp->snmpInASNParseErrs++;
            return TM_SNMP_PARSE_ERROR;
        }
        break;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfSetValueIncoming 
*
* PURPOSE
*  when the variable in the SET REQUEST cannot be found it could mean possible 
*  creation takes place; assign existing variable's value to the incoming
*  variable's value
*
* PARAMETERS:
*  statType(OUT)
*    pointer to the variable type		
*  statLen(OUT)
*    pointer to the variable length		
*  statP (OUT)
*    pointer to the variable value		
*  inc_val(IN)		
*    pointer to the incoming variable value
*  set_length(IN)
*    length of the incoming variable value		
*  set_type(IN)
*    type of the incoming variable 		
*
* RETURNS
*  None
*
*************************************************************/

static void
tfSetValueIncoming (
    unsigned char *statType, int *statLen, unsigned char **statP, 
    void *inc_val, int set_length, unsigned char set_type)
{
    *statType = set_type;
    *statLen = set_length;

    *statP = (unsigned char *) inc_val;

    switch (*statType)
    {
    case TM_SNMP_INTEGER:
    case TM_SNMP_IPADDRESS:
        *statLen *= sizeof (long);
        break;
    case TM_SNMP_OBJID:
        (*statLen)++;
        break;
    case TM_SNMP_STRING:
    default:
        *statLen *= sizeof (char);
        break;
    }
}

/************************************************************
*
* FUNCTION: tfPeekLengthType 
*
* PURPOSE
*  obtain the incoming variable length and type prior to processing
*
* PARAMETERS:
*  data(IN)
*    pointer to ASN.1 coded varbind field		
*  var_val_len(IN)
*    variable length		
*  set_length(OUT)
*    pointer to the variable length		
*  set_type(OUT)		
*    pointer to the variable value
*
* RETURNS
*  None
*
*************************************************************/
static void
tfPeekLengthType (
    unsigned char *data, int var_val_len, int *set_length,
    unsigned char *set_type)
{
    if (*(data - var_val_len + 1) & 0x80)
        *set_length = ((*(data - var_val_len + 2) << 8) & 0xff00)
            | (*(data - var_val_len + 3));
    else
        *set_length = *(data - var_val_len + 1);
    *set_type = *(data - var_val_len);
}

/************************************************************
*
* FUNCTION: tfParseBuildVaropHdr 
*
* PURPOSE
*  parse and build varbind header
*
* PARAMETERS:
*  data(IN/OUT)
*    on entry, pointer to varbind header, on exit pointer to the first
*    byte past varbind header		
*  length(IN/OUT)
*    On entry, pointer to the number of valid bytes following data, 
*    on exit pointer to the number of  valid bytes following varbinds header
*  type(OUT)
*    pointer to the variable type		
*  headerP(OUT)		
*    pointer to the outgoing header
*  out_data(OUT)		
*    pointer to the first byte past outgoing varbind header
*  out_length(OUT)		
*    Pointer to the length of the varbind sequence in the outgoing PDU 
*  var_list_start(OUT)		
*    Pointer to the outgoing varbinds sequence
*
* RETURNS
*  SNMP_ERR_NOERROR on success, PARSE_ERROR or BUILD_ERROR on failure
*
*************************************************************/

static int
tfParseBuildVaropHdr (
    unsigned char **data, int *length, unsigned char *type,
    unsigned char **headerP, unsigned char **out_data,
    int *out_length, unsigned char **var_list_start)
{
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    *data = asn_parse_header (*data, length, type);
    if (*data == 0)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("not enough space for varlist, INCR");
        return TM_SNMP_PARSE_ERROR;
    }
    if (*type != (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR))
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("wrong type, INCR");
        return TM_SNMP_PARSE_ERROR;
    }
    *headerP = *out_data;
    *out_data = asn_build_sequence (
        *out_data, out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), 0);
    if (*out_data == 0)
    {
        tm_snmp_log_msg0 ("not enough space in output packet");
        return TM_SNMP_BUILD_ERROR;
    }
    *var_list_start = *out_data;
    return TM_SNMP_ERR_NOERROR;
}

/************************************************************
*
* FUNCTION: tfParseVarOpList
*
* PURPOSE
*  Go through the list of variables and retrieves each one,
*  placing it's value in the output packet. In the case of a set request, 
*  if action is RESERVE, the value is just checked for correct type and value,
*  and resources may need to be reserved. If the action is COMMIT, the
*  variable is set
*
* PARAMETERS:
*  data(IN)
*    pointer to 'varbinds' list
*  length(IN)
*    length of 'varbinds' list 
*  out_data(OUT)		
*    pointer to built 'varbinds' list
*  out_length(OUT)		
*    length of built 'varbinds' list
*  index(OUT)
*    pointer to error-index;
*  pi(IN)
*    pointer to input PDU;	
*  action(IN)
*    pass number flag;
*  wrong_id(IN)
*    for v3, indicator of failure to pass msgSecurityParameters;
*  v3packet(IN)
*    for v3 agent, pointer to msgGlobalData, otherwise 0.
*
* RETURNS
*  One of #define'd SNMP errors (including SNMP_ERR_NOERROR).
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3
static int tfParseVarOpList (
    unsigned char *data, int length, unsigned char *out_data,
    int out_length, long *indx, struct tsSnmpPacketInfo *pi,
    int action, int wrong_id, struct tsSnmpV3Packet *v3_packet
#ifdef TM_SNMP_SET_ROLLBACK
    , struct tsSnmpCollectConcept *cc_start
#endif /* TM_SNMP_SET_ROLLBACK */
    )
#else /* ! TM_SNMP_AGENT_V3 */
static int tfParseVarOpList (
    unsigned char *data, int length,
    unsigned char *out_data, int out_length, long *indx,
    struct tsSnmpPacketInfo *pi, int action, int wrong_id, unsigned long *v3_packet
#ifdef TM_SNMP_SET_ROLLBACK
    , struct tsSnmpCollectConcept *cc_start
#endif /* TM_SNMP_SET_ROLLBACK */
    )
#endif /* ! TM_SNMP_AGENT_V3 */
{
    unsigned char type;
/**
    oid var_name[TM_SNMP_MAX_NAME_LEN];
**/
    oid *var_name;
    int var_name_len, var_val_len;
    unsigned char var_val_type, *var_val, statType;
    int statLen;
    unsigned short acl;
    unsigned char is_defaulted;
    int rw, exact, err;
    int dummyLen;
    int noSuchObject;

    unsigned char *headerP;
    unsigned char *var_list_start;
    unsigned char *statP = 0;

    int dummy_len = 515/*64*/;
    int set_length;
    unsigned char set_type;

    ttSnmpSetHandling *list_start = 0;
    void *inc_val;
    struct tsMibSnmp *mib_snmp;

    var_name = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!var_name)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    rw = (pi->spiPduType == TM_SNMP_SET_REQ_MSG)
        ? TM_SNMP_WRITE : TM_SNMP_READ;
    exact = (pi->spiPduType == TM_SNMP_GETNEXT_REQ_MSG) ? FALSE : TRUE;

    if (action != TM_SNMP_COMMIT && rw == TM_SNMP_WRITE)
    {
        if (tfSetStartList (&((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                            snmpSetListStart, &list_start, rw))
        {
            tm_snmp_log_msg0(
                "Can't allocate sentinel, continue w/o rollback\n");
        }
    }

    err = tfParseBuildVaropHdr (
        &data, &length, &type, &headerP, &out_data, &out_length,
        &var_list_start);
    if (err == TM_SNMP_PARSE_ERROR || err == TM_SNMP_BUILD_ERROR)
    {
        tm_snmp_free(var_name);
        return err;
    }

    if (wrong_id)
    {
        tm_snmp_log_msg1 ("Action = %d, jumping\n", action);
        goto skip_getvar;
    }

    *indx = 1;
    while ((int) length > 0)
    {
        var_name_len = TM_SNMP_MAX_NAME_LEN;
        data = snmp_parse_var_op (
            data, var_name, &var_name_len, &var_val_type, &var_val_len,
            (unsigned char **) &var_val, &length);
        if (data == 0)
        {
/*          tm_snmp_log_msg0("parse var op err, INCR\n");*/
            mib_snmp->snmpInASNParseErrs++;
            tm_snmp_free(var_name);
            return TM_SNMP_PARSE_ERROR;
        }

        if (action != TM_SNMP_COMMIT && rw == TM_SNMP_WRITE)
        {
            int incoming_return_code;

            tfPeekLengthType (data, var_val_len, &set_length, &set_type);

            if ((incoming_return_code = tfSaveIncoming (
                list_start, &set_type, var_val, var_name, var_name_len,
                &dummy_len, set_length, *indx)) != TM_SNMP_ERR_NOERROR)
            {
                tm_snmp_log_msg0 ("tfSaveIncoming error\n");
                tm_snmp_free(var_name);
                return incoming_return_code/*TM_SNMP_PARSE_ERROR*/;
            }
        }

        statP = tfGetStatPtr (
            var_name, &var_name_len, &statType, &statLen, &acl,
            &is_defaulted, exact,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpWriteMethod,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpCreateMethod,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpDeleteMethod,
            &noSuchObject);
        if (action != TM_SNMP_COMMIT && rw == TM_SNMP_WRITE)
        {
            if (statP)
                tfSaveExisting (list_start, statType, statLen, acl, statP);
            list_start->permission = (unsigned char) acl;
            list_start->create_method =
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpCreateMethod;
            list_start->write_method =
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpWriteMethod;
            list_start->delete_method =
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpDeleteMethod;
            list_start->next = (struct tsSnmpSetHandling *)
                tm_snmp_malloc (sizeof (ttSnmpSetHandling));
            if (!list_start)
                tm_snmp_log_msg0 ("Can't alloc next\n");
            tm_snmp_memset (
                list_start->next, 0, sizeof (ttSnmpSetHandling));
/**
            tm_snmp_log_msg1 (
                "Alloc list_start->next @%x\n",
                (list_start->next));
**/
            inc_val = list_start->incoming.value;
            list_start = list_start->next;
        }

        if (action != TM_SNMP_COMMIT && rw == TM_SNMP_WRITE)
        {
            if (!statP && statType != set_type)
            {
                tm_snmp_log_msg2 (
                    "Wrong type %d %d\n", statType, set_type);
                tm_snmp_free(var_name);
                return TM_SNMP_ERR_WRONGTYPE;
            }
        }
        if (acl == TM_SNMP_RONLY && rw == TM_SNMP_WRITE)
        {
            tm_snmp_free(var_name);
            if (pi->spiVersion == TM_SNMP_VERSION_3 
                || pi->spiVersion == TM_SNMP_VERSION_2c)
                return TM_SNMP_ERR_NOTWRITABLE;
            else
                return TM_SNMP_ERR_NOSUCHNAME;
        }

#ifdef TM_SNMP_AGENT_V3
        if (pi->spiVersion == TM_SNMP_VERSION_3)
        {
            if (tfInView (
                v3_packet, rw, var_name, var_name_len) == TM_SNMP_ERR_NOACCESS)
            {
                tm_snmp_free(var_name);
                return TM_SNMP_ERR_NOACCESS;
            }
        }
#endif /* TM_SNMP_AGENT_V3 */
        if (statP == 0)
        {
            if (rw != TM_SNMP_WRITE || acl != TM_SNMP_RCREATE)
            {
#ifdef TM_SNMP_AGENT_V2C
                if (pi->spiVersion == TM_SNMP_VERSION_2c || pi->spiVersion == TM_SNMP_VERSION_3)
                {
                    statLen = 0;
                    statType = exact
                        ? (noSuchObject == TRUE
                           ? TM_SNMP_NOSUCHOBJECT : TM_SNMP_NOSUCHINSTANCE)
                        : TM_SNMP_ENDOFMIBVIEW;
                }
                else
                {
                    tm_snmp_free(var_name);
                    return TM_SNMP_ERR_NOSUCHNAME;
                }
#else
                tm_snmp_free(var_name);
                return TM_SNMP_ERR_NOSUCHNAME;
#endif
            }
        }


        if (pi->spiPduType == TM_SNMP_SET_REQ_MSG)
        {
/**
            tm_snmp_log_msg1 (
                "Calling write method, indx = %ld\n", *indx);
**/


/******************052302*******
            if ((err = (*((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                        snmpWriteMethod) (
                            action, (unsigned char *) var_val, var_val_type,
                            var_val_len, (oid *) var_name, var_name_len))
                != TM_SNMP_ERR_NOERROR)
******************052302******/

            err = (*((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpWriteMethod) ( action, (unsigned char *) var_val, var_val_type,
                            var_val_len, (oid *) var_name, var_name_len);
            if(err != TM_SNMP_ERR_NOERROR)
            {
/***
                if (pi->spiVersion != TM_SNMP_VERSION_3 && 
                    (err == TM_SNMP_ERR_INCONSISTENTNAME || err == TM_SNMP_ERR_INCONSISTENTVALUE))
***/
                if ((pi->spiVersion != TM_SNMP_VERSION_3 && 
                    (err == TM_SNMP_ERR_INCONSISTENTNAME || err == TM_SNMP_ERR_INCONSISTENTVALUE)) ||
                    (action == 0 &&
                    (err == TM_SNMP_ERR_INCONSISTENTNAME || err == TM_SNMP_ERR_INCONSISTENTVALUE)))
                    err = TM_SNMP_ERR_NOERROR;
                else

                {
#ifdef TM_SNMP_SET_ROLLBACK
                    int new_err;
                    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSetListStart)
                    {
                        new_err = tfRollback(indx, cc_start, action);
                        if(new_err)
                            err = new_err;
                    }
#endif /* TM_SNMP_SET_ROLLBACK */
/***
                tm_snmp_log_msg0 ("After calling write method\n");
***/
                    tm_snmp_free(var_name);
                    return err;
                }
            }
            mib_snmp->snmpInTotalSetVars++;

            if (statP == NULL)
            {
                tfSetValueIncoming (
                    &statType, &statLen, &statP, inc_val, set_length,
                    set_type);
            }
        }
        out_data = snmp_build_var_op (
            out_data, var_name, &var_name_len, statType, statLen, statP,
            &out_length);
        if (out_data == 0)
        {
            tm_snmp_log_msg0 ("out_data = 0\n");
            mib_snmp->snmpOutTooBigs++;
            tm_snmp_free(var_name);
            return TM_SNMP_ERR_TOOBIG;
        }
        if (pi->spiPduType != TM_SNMP_SET_REQ_MSG)
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInTotalReqVars++;
        (*indx)++;
    }

  skip_getvar:
#ifdef TM_SNMP_AGENT_V3
    if (wrong_id)
    {
        int error;
        out_data = tfWrongIdProcessing (
            var_name, &var_name_len, &statType, &statLen, &out_length,
            out_data, &error, wrong_id);
/*       tm_snmp_log_msg1("WRONG ID PROC returned err = %d\n", error);*/
        if (error)
        {
            tfFreeListStart ();
            tm_snmp_free(var_name);
            return error;
        }
    }
#endif /* TM_SNMP_AGENT_V3 */

    if (action == TM_SNMP_COMMIT)
        tfFreeListStart ();

    if (pi->spiPduType != TM_SNMP_SET_REQ_MSG
        || (pi->spiPduType == TM_SNMP_SET_REQ_MSG && wrong_id))
    {
        /* save a pointer to the end of the packet */
        pi->spiPacketEnd = out_data;

        /* Now rebuild header with the actual lengths */
        dummyLen = (int) (pi->spiPacketEnd - var_list_start);
        if (asn_build_sequence (
            headerP, &dummyLen,
            (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), dummyLen) == 0)
        {
            tm_snmp_log_msg0 ("asn_build_sequence failed\n");
            tm_snmp_free(var_name);
            return TM_SNMP_ERR_TOOBIG;     /* bogus error ???? */
        }
    }
    *indx = 0;

    tm_snmp_free(var_name);
    return TM_SNMP_ERR_NOERROR;
}

/************************************************************
*
* FUNCTION: tfRollback
*
* PURPOSE
*  roll back the changes made for variables preceeding one that failed
*  during TM_SNMP_COMMIT stage
*
* PARAMETERS:
*  index(IN)
*    pointer to sequential index of the failed variable 
*  cc_start(IN)
*    pointer to the centinel of tsSnmpCollectConcept structs
*  action(IN)		
*    SET stage
*
* RETURNS
*  0 if action != TM_SNMP_COMMIT, TM_SNMP_ERR_COMMITFAILED or TM_SNMP_ERR_UNDOFAILED
*  otherwise
*
*************************************************************/

#ifdef TM_SNMP_SET_ROLLBACK
static int 
tfRollback(long *index, struct tsSnmpCollectConcept *cc_start, int action)
{
    int err = 0;
    struct tsSnmpSetHandling *walk_list;
/***
    u_char value[MAX_STRING_LEN];
***/
    u_char *value;
    int value_length;
    struct tsSnmpCollectConcept *cc_entry;
    int was_deleted;

    value = tm_snmp_malloc(MAX_STRING_LEN * sizeof(char));
    if(!value)
        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;

    tm_snmp_memset(value, 0, MAX_STRING_LEN);

    if(action == TM_SNMP_COMMIT)
    {
        if(*index == 1)
        {
            err = TM_SNMP_ERR_COMMITFAILED;
            tm_snmp_free(value);
            return err;
        }
        walk_list = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSetListStart;
        while(walk_list->next)
        {
        was_deleted = 0;
        switch(walk_list->existing.type)
        {
            case TM_SNMP_STRING:
                value[0] = TM_SNMP_STRING;
                value[1] = walk_list->existing.length;
                tm_snmp_memcpy(&value[2], walk_list->existing.value, value[1]);
                value_length = 2 + value[1];
                break;
            case TM_SNMP_INTEGER:
                value[0] = TM_SNMP_INTEGER;
                value[1] = walk_list->existing.length / sizeof(int);
                tm_snmp_memcpy(&value[2], walk_list->existing.value, 
                    value[1] * sizeof(int));
                value_length = 2 + value[1];
                break;
            case TM_SNMP_IPADDRESS:
                value[0] = TM_SNMP_IPADDRESS;
                value[1] = 4;
                tm_snmp_memcpy(&value[2], walk_list->existing.value, value[1]);
                value_length = 2 + value[1];
                break;
            case TM_SNMP_OBJID:
                {
                    int clen = 1;
                    int m;
/**
                    oid conv[TM_SNMP_MAX_NAME_LEN];
**/
                    oid *conv;
                    oid *temp = walk_list->existing.value;
                    conv = tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
                    if(!conv)
                    {
                        tm_snmp_free(value);
                        return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
                    }
/*                    oid *temp = walk_list->existing.value; */
                    value[0] = TM_SNMP_OBJID;
                    conv[0] = *temp * 40 + *(temp + 1);
                    for(m = 2; m < (int)(walk_list->existing.length / sizeof(oid)); m++)
                    {
                        if(*(temp + m) < 128)
                            conv[clen++] = *(temp + m);
                        else/** no larger than 32767 **/
                        {
                            conv[clen] = *(temp + m) / 128;
                            if(conv[clen] & 0x80)
                            {
                                conv[clen] = 0x81;
                                conv[clen + 1] = conv[clen] | 0x7f;
                                conv[clen + 2] = *(temp + m) % 128;
                                clen += 3;
                            }
                            else
                            {
                                conv[clen] = conv[clen] | 0x80;
                                conv[clen + 1] = *(temp + m) % 128;
                                clen += 2;
                            }
                        }
                    }
                    value[1] = clen;
                    tm_snmp_memcpy(&value[2], conv, value[1] * sizeof(oid));
                    value_length = 2 + value[1];
                    tm_snmp_free(conv);
                    break;
                }
            }
            if(walk_list->order == *index)
            {
                err = TM_SNMP_ERR_COMMITFAILED;
                break;
            }
            if(walk_list->value_exists)
            {
                cc_entry = cc_start;
                while (cc_entry)
                {
                    if(walk_list->incoming_oid_len == (cc_entry->sccConceptRootLen +
                        cc_entry->sccConceptIndexLen + 1) &&
                        !tm_snmp_memcmp(walk_list->incoming_oid, cc_entry->sccConceptRoot, 
                        cc_entry->sccConceptRootLen  * sizeof(oid)) &&
                        !tm_snmp_memcmp(&walk_list->incoming_oid[cc_entry->sccConceptRootLen + 1], 
                        cc_entry->sccConceptIndex, cc_entry->sccConceptIndexLen * sizeof(oid)))
                        {
                            was_deleted = 1;
                            break;
                        }
                    cc_entry = cc_entry->next;
                }
                if(was_deleted)
                {
                    err = (*walk_list->create_method) (cc_entry->sccConceptIndex, 
                        cc_entry->sccConceptIndexLen, TM_SNMP_ROWSTATUS_CREATEANDWAIT);
                    if(err != 1)
                    {
                        err = TM_SNMP_ERR_UNDOFAILED;
                        *index = 0;
                        tm_snmp_free(value);
                        return err;
                    }
                }
                else	
                {
                    err = (*walk_list->write_method)(action, value, 
                        walk_list->existing.type, value_length,
                        walk_list->incoming_oid, walk_list->incoming_oid_len);
                    if(err != TM_SNMP_ERR_NOERROR)
                    {
                        err = TM_SNMP_ERR_UNDOFAILED;
                        *index = 0;
                        tm_snmp_free(value);
                        return err;
                    }
                }
		}
            else
            {
                cc_entry = cc_start;
                while (cc_entry)
                {
                    if(walk_list->incoming_oid_len == (cc_entry->sccConceptRootLen +
                        cc_entry->sccConceptIndexLen + 1) &&
                        !tm_snmp_memcmp(walk_list->incoming_oid, cc_entry->sccConceptRoot, 
                        cc_entry->sccConceptRootLen * sizeof(oid)) &&
                        !tm_snmp_memcmp(walk_list->incoming_oid + cc_entry->sccConceptRootLen + 1, 
                        cc_entry->sccConceptIndex, cc_entry->sccConceptIndexLen * sizeof(oid)))
                        {
                            err = (*walk_list->delete_method) (cc_entry->sccConceptIndex, 
	                          cc_entry->sccConceptIndexLen);
                            if(err != TM_SNMP_ERR_NOERROR)
	                      {
                                err = TM_SNMP_ERR_UNDOFAILED;
                                *index = 0;
                                tm_snmp_free(value);
                                return err;
                            }
                            break;
                        }
                    cc_entry = cc_entry->next;
                }
            }
            walk_list = walk_list->next;
        }
        err = TM_SNMP_ERR_COMMITFAILED;
    }
    tm_snmp_free(value);
    return err;
}
#endif /* TM_SNMP_SET_ROLLBACK */

/************************************************************
*
* FUNCTION: tfSaveIncoming 
*
* PURPOSE
*  save varbinds in the incoming SET request during the first pass 
*  for possible future rollback
*
* PARAMETERS:
*  list_start(IN)
*    pointer to the linked list member
*  set_type(IN)
*    pointer to the variable type
*  var_val(IN)		
*    pointer to the variable value
*  var_name(IN)		
*    lenght of the variable object ID
*  var_name_len(IN)		
*    pointer to the variable object ID
*  dummy_len(IN/OUT)
*    on entry, pointer to the number of valid bytes following var_val, 
*    on exit pointer to the number of valid bytes following the end of this
*    object
*  set_length(IN)		
*    length of the variable value
*  index(IN)
*    sequential index of the variable in the varbinds list
*
* RETURNS
*  0 on success, PARSE_ERROR on failure
*
*************************************************************/

static int
tfSaveIncoming (
    ttSnmpSetHandling *list_start, unsigned char *set_type,
    unsigned char *var_val, oid * var_name, int var_name_len,
    int *dummy_len, int set_length, long indx)
{
    int n;

    list_start->incoming_oid = (oid *)
        tm_snmp_malloc (sizeof (oid) * var_name_len);
    if (!list_start->incoming_oid)
        {
            tm_snmp_log_msg0 ("Can't allocate inc. oid\n");
/**	insert return here	**/
            return TM_SNMP_ERR_RESOURCEUNAVAILABLE;
        }

    list_start->order = indx;
    list_start->incoming_oid_len = var_name_len;
    list_start->incoming.type = *set_type;
    list_start->incoming.length = set_length;
    tm_snmp_memcpy (
        list_start->incoming_oid, var_name, sizeof (oid) * var_name_len);

    if ((n = tfFindSetType (set_type, list_start, var_val, dummy_len, set_length))
           != TM_SNMP_ERR_NOERROR)
        return n/*TM_SNMP_PARSE_ERROR*/;
    switch (*set_type)
    {
    case TM_SNMP_INTEGER:
    case TM_SNMP_IPADDRESS:
        list_start->incoming.length *= sizeof (long);
        break;
    case TM_SNMP_OBJID:
        list_start->incoming.length *= sizeof (oid);
        break;
    case TM_SNMP_STRING:
    default:
        list_start->incoming.length *= sizeof (char);
        break;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfSaveExisting 
*
* PURPOSE
*  save existing varbinds during the first pass for possible future rollback
*
* PARAMETERS:
*  list_start(IN)
*    pointer to the linked list member
*  statType(IN)
*    variable type
*  statLen(IN)		
*    variable length
*  acl(IN)		
*    variable access control list
*  statP(IN)		
*    pointer to the variable value
*
* RETURNS
*  None
*
*************************************************************/

static void
tfSaveExisting (
    ttSnmpSetHandling *list_start, unsigned char statType,
    int statLen, unsigned short acl, unsigned char *statP)
{
    list_start->value_exists = 1;
    list_start->existing.type = statType;
    list_start->existing.length = statLen;

    if (list_start->value_exists)
    {
        switch (statType)
        {
        case TM_SNMP_INTEGER:
        case TM_SNMP_IPADDRESS:
            list_start->existing.value = (void *)tm_snmp_malloc (
                sizeof (long) * statLen);
            if (!list_start->existing.value)
                tm_snmp_log_msg0 ("Can't alloc exc. int/ip\n");
            tm_snmp_memcpy (list_start->existing.value, statP, statLen);
            break;
        case TM_SNMP_OBJID:
            list_start->existing.value = (void *)tm_snmp_malloc (
                sizeof (oid) * statLen);
            if (!list_start->existing.value)
                tm_snmp_log_msg0 ("Can't alloc exc. oid\n");
            tm_snmp_memcpy (list_start->existing.value, statP, statLen);
            break;
        case TM_SNMP_STRING:
        default:
            list_start->existing.value = (void *)tm_snmp_malloc (
                sizeof (char) * statLen);
            if (!list_start->existing.value)
                tm_snmp_log_msg0 ("Can't alloc exc. string\n");
            tm_snmp_memcpy (list_start->existing.value, statP, statLen);
            break;
        }
    }
}

/************************************************************
*
* FUNCTION: tfFreeListStart 
*
* PURPOSE
*  free memory allocated during the first pass of SET request
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

static void
tfFreeListStart ()
{
    ttSnmpSetHandling *list_start, *list_temp;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSetListStart)
    {
        list_start = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSetListStart;
        while (list_start)
        {
            if (list_start->incoming_oid_len)
            {
                tm_snmp_free (list_start->incoming_oid);
                tm_snmp_free (list_start->incoming.value);
            }
            if (list_start->existing.value)
            {
                tm_snmp_free (list_start->existing.value);
            }
            list_temp = list_start;
            list_start = list_start->next;
            tm_snmp_free (list_temp);
        }
    }
}

/************************************************************
*
* FUNCTION: tfErrorXlate 
*
* PURPOSE
*  Translate an internal error into SNMPv2c error for SNMPv2c agent; 
*  otherwise translates SNMPv2c error into SNMPv1 error
*
* PARAMETERS:
*  err(IN)
*    SNMPv2c error
*  version(IN)
*    SNMP version
*
* RETURNS
*  Translated error
*
*************************************************************/

static int
tfErrorXlate (int err, long version)
{
#ifdef TM_SNMP_AGENT_V2C
    if (version == TM_SNMP_VERSION_2c || version == TM_SNMP_VERSION_3)
    {
        if (err == TM_SNMP_DO_NOT_EXIST_ERR)
            return TM_SNMP_ERR_NOCREATION /*SNMP_ERR_NOTWRITABLE */ ;
        else
            return err;
    }
    else
        return tfErr2To1 (err);
#else /*  TM_SNMP_AGENT_V2C */
    return tfErr2To1 (err);
#endif /*  TM_SNMP_AGENT_V2C */
}

/************************************************************
*
* FUNCTION: tfErr2To1 
*
* PURPOSE
*  Converts v2c error into v1 error
*
* PARAMETERS:
*  err(IN)
*    SNMPv2c error
*
* RETURNS
*  SNMPv1 error
*
*************************************************************/

static int
tfErr2To1 (int err)
{
    switch (err)
    {
    case TM_SNMP_DO_NOT_EXIST_ERR:
    case TM_SNMP_ERR_NOACCESS:
    case TM_SNMP_ERR_NOCREATION:
    case TM_SNMP_ERR_AUTHORIZATIONERROR:
    case TM_SNMP_ERR_NOTWRITABLE:
    case TM_SNMP_ERR_INCONSISTENTNAME:
        return TM_SNMP_ERR_NOSUCHNAME;
    case TM_SNMP_ERR_WRONGTYPE:
    case TM_SNMP_ERR_WRONGLENGTH:
    case TM_SNMP_ERR_WRONGENCODING:
    case TM_SNMP_ERR_WRONGVALUE:
    case TM_SNMP_ERR_INCONSISTENTVALUE:
        return TM_SNMP_ERR_BADVALUE;
    case TM_SNMP_ERR_RESOURCEUNAVAILABLE:
    case TM_SNMP_ERR_COMMITFAILED:
    case TM_SNMP_ERR_UNDOFAILED:
        return TM_SNMP_ERR_GENERR;
    default:
        return err;
    }
}

/************************************************************
*
* FUNCTION: tfCreateIdentical
*
* PURPOSE
*  Creates a packet identical to the input packet, except for 
*  the error status and the error index which are set according 
*  to the input variables
*
* PARAMETERS:
*  snmp_in(IN)
*    pointer to incoming SNMP packet
*  snmp_out(OUT)
*    pointer to outgoing SNMP packet
*  snmp_length(IN)
*    length of the incoming PDU
*  errstat(IN)
*    error status
*  errindex(IN)
*    error index
*  pi(IN)
*    pointer to incoming PDU
*  length2go(IN/OUT)
*    pointer to auxilary v3 variable
*  sc_h_len(IN)
*    SNMPv3 header length
*  iv(IN)
*    encryption vector
*  a_prot(IN)
*    authentication protocol value
*
* RETURNS
*  1 upon success and 0 upon failure
*
*************************************************************/
static int
tfCreateIdentical (
    unsigned char *snmp_in, unsigned char *snmp_out,
    int snmp_length, long errstat, long errindex,
    struct tsSnmpPacketInfo *pi, int *length2go, int sc_h_len,
    unsigned char *iv, int a_prot)
{
    unsigned char *data;
    unsigned char type;
    long dummy = TM_SNMP_MAX_LEN;
    int length, messagelen;
    unsigned char *headerPtr;
    unsigned char *reqidPtr;
    unsigned char *errstatPtr;
    unsigned char *errindexPtr;
    unsigned char *varListPtr;

#ifdef TM_SNMP_AGENT_V3
    struct tsSnmpV3Packet v3_packet;
    int total_hdr_len;
    int seq_hdr_length;
    unsigned char *sh_start;
    unsigned long auth_par_ptr, priv_par_ptr;

    int correction = 1;
#endif /* TM_SNMP_AGENT_V3 */

    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    errstat = tfErrorXlate (errstat, pi->spiVersion);

    length = snmp_length;
    pi->spiCommunityLen = TM_SNMP_COMMUNITY_MAX_LEN;

    headerPtr = tfParsePduHeader (snmp_in, &length, &pi->spiVersion);
    if (!headerPtr)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("bad parse of PDU header, INCR\n");
        return 0;
    }

    if (pi->spiVersion == TM_SNMP_VERSION_3)
    {
#ifdef TM_SNMP_AGENT_V3
        int vlength;

        headerPtr = tfParseV3Header (
            headerPtr, &length, &v3_packet, &auth_par_ptr, &priv_par_ptr);
        if (!headerPtr)
        {
            mib_snmp->snmpInASNParseErrs++;
            tm_snmp_log_msg0 ("bad parse of v3 header, INCR\n");
            return 0;
        }

        v3_packet.sv3pSecurityParams.suspAuthEngineBoots =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedBoots;
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedTime =
            *tfSysGroupInfoGet (TM_MIB_UPTIME, &vlength) / 100;
        v3_packet.sv3pSecurityParams.suspAuthEngineTime =
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedTime;

        if (v3_packet.sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG)
        {
            int remaining = TM_SNMP_MAX_LEN;
            headerPtr = tfParseV3ScopedPdu (headerPtr, &remaining, &v3_packet);
            if (!headerPtr)
            {
                tm_snmp_log_msg1 (
                    "%s: bad parse of scoped pdu\n", "tfCreateIdentical");
                return 0;
            }
        }
#endif /* TM_SNMP_AGENT_V3 */
    }
    else
    {
        headerPtr = tfParseCommunityString (headerPtr, &length, pi);
        if (!headerPtr)
        {
            mib_snmp->snmpInASNParseErrs++;
            tm_snmp_log_msg0 ("bad parse of community, INCR\n");
            return 0;
        }
    }

    messagelen = length;
    reqidPtr = asn_parse_header (headerPtr, &length, (unsigned char *) &dummy);
    if (reqidPtr == 0)
    {
        tm_snmp_log_msg1 ("%s: reqidPtr = 0\n", "tfCreateIdentical");
        return 0;
    }

    dummy = TM_SNMP_MAX_LEN;
    errstatPtr = asn_parse_int (
        reqidPtr, &length, &type, &dummy, sizeof (dummy));
    if (errstatPtr == 0)
    {
        tm_snmp_log_msg1 ("%s: errstatPtr = 0\n", "tfCreateIdentical");
        return 0;
    }

    dummy = TM_SNMP_MAX_LEN;
    errindexPtr =
        asn_parse_int (errstatPtr, &length, &type, &dummy, sizeof dummy);
/* error status */
    if (errindexPtr == 0)
    {
        tm_snmp_log_msg1 ("%s: errindexPtr = 0\n", "tfCreateIdentical");
        return 0;
    }

    dummy = TM_SNMP_MAX_LEN;
    varListPtr =
        asn_parse_int (errindexPtr, &length, &type, &dummy, sizeof dummy);
/* error index */
    if (varListPtr == 0)
    {
        tm_snmp_log_msg1 ("%s: varListPtr = 0\n", "tfCreateIdentical");
        return 0;
    }

    /* quick fix to solve the problem of different length encoding rules.
     * The entire creat_identical routine should probably be excised from
     * this code as a long-term solution (we should re-encode the error/set
     * reply packet).
     */
    *headerPtr = TM_SNMP_GET_RSP_MSG;

    length = snmp_length;
    type = (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER);
    data = asn_build_int (errstatPtr, &length, type, &errstat, sizeof errstat);
    if (data != errindexPtr)
    {
        tm_snmp_log_msg0 ("tfCreateIdentical: build errstatPtr failure\n");
        return 0;
    }

    data = asn_build_int (
        errindexPtr, &length, type, &errindex, sizeof errindex);
    if (data != varListPtr)
    {
        tm_snmp_log_msg0 ("tfCreateIdentical: build errindexPtr failure\n");
        return 0;
    }

    dummy = TM_SNMP_MAXDATA /*snmp_length */ ;

    if (pi->spiVersion == TM_SNMP_VERSION_3)
    {
#ifdef TM_SNMP_AGENT_V3
        int remain;

        sh_start = tfBuildV3Hdrs (
            snmp_out, (int *) &dummy, pi, &v3_packet, &remain,
            &seq_hdr_length, &auth_par_ptr);
        if (!sh_start)
        {
            tm_snmp_log_msg0 ("tfBuildV3Hdrs error\n");
            return 0;
        }

        data =
            tfBuildScopedHdr (sh_start, (int *) &dummy, &v3_packet, &sc_h_len);
        if (!data)
        {
            tm_snmp_log_msg0 ("tfBuildScopedHdr error\n");
            return 0;
        }
        total_hdr_len = (int) (data - snmp_out - remain);
        *length2go = (int) dummy;
#endif /* TM_SNMP_AGENT_V3 */
    }
    else
        data = snmp_auth_build (
            snmp_out, (int *) &dummy, pi->spiCommunity, &pi->spiCommunityLen,
            &pi->spiVersion, messagelen);

    if (!data)
    {
        tm_snmp_log_msg0 ("tfCreateIdentical: snmp_auth_build failure\n");
        return 0;
    }

/***
snmp_bcpy((char *)headerPtr, (char *)data, messagelen);
***/
    tm_snmp_bcpy ((char *) data, (char *) headerPtr, messagelen);
    pi->spiPacketEnd = data + messagelen;

    if (pi->spiVersion == TM_SNMP_VERSION_3)
    {
#ifdef TM_SNMP_AGENT_V3
/**********		LGG 03/24/01	*************/
        if (!(*(data + 1) & 0x80))
        {
/**
            unsigned char bug_buffer[512];
**/
            unsigned char *bug_buffer;
            correction = 0;
            bug_buffer = (unsigned char *)tm_snmp_malloc(512 * sizeof(char));
            if(!bug_buffer)
            {
                tm_snmp_log_msg0("Cannot allocate bug_buffer. Returning 0\n");
                return 0;
            }

            tm_snmp_memset ((char *) bug_buffer, 0, 512);
            *bug_buffer = *data;
            *(bug_buffer + 1) = 0x82;
            tm_snmp_bcpy (
                (char *) (bug_buffer + 3), (char *) (data + 1),
                messagelen - 1);
            pi->spiPacketEnd = data + messagelen + 2;
            tm_snmp_bcpy ((char *) data, (char *) bug_buffer, messagelen + 2);

            tm_snmp_free(bug_buffer);
        }
/**********		LGG 03/24/01	*************/
        if (!tfAmendV3Hdr (
            snmp_out, data, length2go, TM_SNMP_GET_RSP_MSG,
            pi->spiPacketEnd, total_hdr_len, sh_start, sc_h_len))
        {
            tm_snmp_log_msg0 ("tfAmendV3Hdr failed");
            return 0;
        }
/**
        tm_snmp_log_msg4("data = %x %x %x %x", data[0],data[1],data[2],data[3]);
        tm_snmp_log_msg4(" %x %x %x %x", data[4],data[5],data[6],data[7]);
**/
        if(correction && data[2] == 0x00 && data[6] != 0x00)
        {
            data[1] = 0x81;
            data[2] = data[3] + 1;
            data[3] = 0x02;
        }


        if (v3_packet.sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG)
        {
/***
            unsigned char ciphertext[TM_SNMP_MAX_LEN];
            unsigned char buffer[200];
***/
            unsigned char *ciphertext;
            unsigned char *buffer;

            int ctlen;
            int out_length = TM_SNMP_MAX_LEN;
            unsigned char *cp;

            ciphertext = (unsigned char *)
                tm_snmp_malloc(TM_SNMP_MAX_LEN * sizeof(char));
            if(!ciphertext)
            {
                tm_snmp_log_msg0("Cannot allocate ciphertext. Returning 0\n");
                return 0;
            }
            buffer = (unsigned char *)tm_snmp_malloc(200 * sizeof(char));
            if(!buffer)
            {
                tm_snmp_log_msg0("Cannot allocate buffer. Returning 0\n");
                return 0;
            }

            ctlen = tfEncryptScopedPdu (pi->spiPacketEnd,
                                        sh_start, iv, ciphertext);
            *(snmp_out + 3) = ctlen + 2 + sh_start - snmp_out - 4;
            pi->spiPacketEnd += ctlen + 2 - (pi->spiPacketEnd - sh_start);
            cp = asn_build_string (
                buffer, &out_length, (unsigned char)
                (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
                ciphertext, ctlen);

            tm_snmp_bcpy ((char *) sh_start, (char *) buffer, ctlen + 6);

            tm_snmp_free(ciphertext);
            tm_snmp_free(buffer);
        }

        if (v3_packet.sv3pSecurityParams.suspMsgAuthParsLen)
        {
            if (a_prot == TM_SNMP_MD5_PROTOCOL)
            {
                if (tfMDsign (
                    snmp_out, pi->spiPacketEnd - snmp_out,
                    (unsigned char *) auth_par_ptr,
                    TM_SNMP_HMACMD5_DIGEST_LEN,
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpInitSecurity.snmpKeyedHashMd5,
                    TM_SNMP_HMACMD5_PROPER_LEN))
                {
                    tm_snmp_log_msg0 ("tfMDsign on building failed\n");
                    return 0;
                }
            }
        }
#endif /* TM_SNMP_AGENT_V3 */
    }
    return 1;
}

/************************************************************
*
* FUNCTION: tfGetCommunity
*
* PURPOSE
*  Match received community with the predefined one
*
* PARAMETERS:
*  community(IN)
*    received community string
*  msg_type(IN)
*    SNMP PDU type
*
* RETURNS
*  0 upon success and -1 upon failure
*
*************************************************************/
static int
tfGetCommunity (char *community, int msg_type)
{
/****
    int i, max =
        (msg_type !=
         TM_SNMP_SET_REQ_MSG
         ? TM_SNMP_MAX_NUM_READ_COMMUNITIES
         : TM_SNMP_MAX_NUM_WRITE_COMMUNITIES);

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock)
    {
        return TM_SNMP_RECORD_LOCKED;
    }

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 1;
    for (i = 0; i < max; i++)
    {
        if (msg_type == TM_SNMP_SET_REQ_MSG
            && !tm_snmp_strcmp (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpWriteCommunities[0], community))
            break;
        if (msg_type != TM_SNMP_SET_REQ_MSG
            && !tm_snmp_strcmp (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpReadCommunities[0], community))
            break;
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 0;
    if (i == max)
        return -1;
    return 0;
****/
    int i;
    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock)
    {
        return TM_SNMP_RECORD_LOCKED;
    }

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 1;
    if (msg_type != TM_SNMP_SET_REQ_MSG)
    {
        for (i = 0; i < TM_SNMP_MAX_NUM_READ_COMMUNITIES; i++)
        {
            if(!tm_snmp_strlen(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpReadCommunities[i]))
                continue;
/**
tm_snmp_log_msg3("ReadCommunity = %s, community = %s, i = %d",
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpReadCommunities[i], community, i);
**/
            if(!tm_snmp_strcmp (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpReadCommunities[i], community))
                    break;
        }
        if(i != TM_SNMP_MAX_NUM_READ_COMMUNITIES)
        {
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpRecordLock.snmpCommunityLock = 0;
            return 0;
        }
        for (i = 0; i < TM_SNMP_MAX_NUM_WRITE_COMMUNITIES; i++)
{
/*****************052502**/
            if(!tm_snmp_strlen(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpWriteCommunities[i]))
                continue;
/***************/
            if(!tm_snmp_strcmp (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpWriteCommunities[i], community))
                    break;
}
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpRecordLock.snmpCommunityLock = 0;
        if(i == TM_SNMP_MAX_NUM_WRITE_COMMUNITIES)
            return -1;
        else
            return -2;
    }
    if (msg_type == TM_SNMP_SET_REQ_MSG)
    {
        for (i = 0; i < TM_SNMP_MAX_NUM_WRITE_COMMUNITIES; i++)
        {
            if(!tm_snmp_strlen(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpWriteCommunities[i]))
                continue;
            if(!tm_snmp_strcmp (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpWriteCommunities[i], community))
                    break;
        }
        if(i != TM_SNMP_MAX_NUM_WRITE_COMMUNITIES)
        {
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpRecordLock.snmpCommunityLock = 0;
            return 0;
        }
        for (i = 0; i < TM_SNMP_MAX_NUM_READ_COMMUNITIES; i++)
{
/*****************052502**/
            if(!tm_snmp_strlen(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpReadCommunities[i]))
                continue;
/***************/
            if(!tm_snmp_strcmp (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpReadCommunities[i], community))
                    break;
}
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpRecordLock.snmpCommunityLock = 0;
        if(i == TM_SNMP_MAX_NUM_READ_COMMUNITIES)
            return -1;
        else
            return -2;
    }
#ifdef ENABLE_LP64_SUPPORT
		return 0;
#endif /* ENABLE_LP64_SUPPORT */
}


/******************************************************************/
/*
 ** parse_pdu_header_return
 *
 *  PARAMETERS:		data	- pointer to PDU header.
 *
 *  DESCRIPTION:	Auxilary function to hide v3 dependency.
 *
 *  RETURNS:		pointer to PDU header for v3, 0 otherwise.
 *
 */

static unsigned char *
tfParsePduHeaderReturn (unsigned char *data)
{
#ifdef TM_SNMP_AGENT_V3
    return data;
#endif /* TM_SNMP_AGENT_V3 */
#ifndef TM_SNMP_AGENT_V3
    return 0;
#endif /* TM_SNMP_AGENT_V3 */
}

/******************************************************************/

/************************************************************
*
* FUNCTION: tfFillTrapVars
*
* PURPOSE
*  Build a member of the linked list of varbinds
*
* PARAMETERS:
*  obj_id(IN)
*    pointer to OID
*  oid_len(IN)
*    OID length
*  type(IN)
*    variable type
*  value(IN)
*    pointer to the variable's value
*  val_length(IN)
*    variable's length
*  error(OUT)
*    pointer to error value
*
* RETURNS
*  Pointer to trap_var_bind struct
*
*************************************************************/
struct tsSnmpTrapVarBind *
tfFillTrapVars (oid * obj_id, int oid_len, int type,
                void *value, int val_length, int *error)
{
    struct tsSnmpTrapVarBind *pass;
    int size;

    *error = 0;

    pass = (struct tsSnmpTrapVarBind *) tm_snmp_malloc (
        sizeof (struct tsSnmpTrapVarBind));
    if (!pass)
    {
        tm_snmp_log_msg1 (
            "%s: Can't alloc memory for pass\n", "tfFillTrapVars");
        *error = 1;
        return pass;
    }

/**     zero out the allocated struct and fill in oid length    **/

    tm_snmp_bzero ((char *) pass, sizeof (struct tsSnmpTrapVarBind));
    pass->stvbOidLen = oid_len;

    pass->stvbObjId = (oid *) tm_snmp_malloc (sizeof (oid) * oid_len);
    if (!pass->stvbObjId)
    {
        tm_snmp_log_msg1 (
            "%s: Can't alloc memory for obj_id\n", "tfFillTrapVars");
        *error = 1;
        return pass;
    }

/**     fill in object id       **/

    tm_snmp_bcpy (
        (char *) pass->stvbObjId, (char *) obj_id, oid_len * sizeof (oid));

/**     fill in type and value length   **/

    pass->stvbType = type;
    pass->stvbValLen = val_length;

/**     the size is dependent on the type       **/

    switch (type)
    {
    case ASN_INTEGER:
    case TM_SNMP_COUNTER:
    case TM_SNMP_GAUGE:
    case TM_SNMP_TIMETICKS:
    case TM_SNMP_IPADDRESS:
        size = sizeof (long);
        break;

    case ASN_OCTET_STR:
    case TM_SNMP_OPAQUE:
	case TM_SNMP_BITSTRING:
        size = sizeof (unsigned char);
        break;

    case ASN_OBJECT_ID:
        size = sizeof (oid);
        break;

    case ASN_NULL:
    default:
        size = 0;
        break;
    }

/**     allocate memory for the variable        **/

    if (size)
    {
        pass->stvbSetting = (void *) tm_snmp_malloc (val_length * size);
        if (!pass->stvbSetting)
        {
            tm_snmp_log_msg1 (
                "%s: Can't alloc memory for setting\n", "tfFillTrapVars");
            *error = 1;
            return pass;
        }

/**     and fill in the variable        **/

        tm_snmp_bcpy (
            (char *) pass->stvbSetting, (char *) value, val_length * size);
    }
    return pass;
}

/******************************************************************/
