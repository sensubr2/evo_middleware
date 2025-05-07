/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  SNMP v3 utility functions 
 * Filename:     trv3util.c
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


#ifdef TM_SNMP_AGENT_V3 /***	to the end	***/

/* constant declarations and enumerations */
#define WRONG_SECURITY_LEVEL	6
#define WRONG_ENCRYPTION        5
#define WRONG_TIMELINESS        4
#define WRONG_DIGEST            3
#define WRONG_ENGINE_ID         2
#define WRONG_USER_NAME         1

#define UNKNOWN_PDU_HDLRS       11
/* type definitions */

/* local function prototypes */
static void debug_parse (struct tsSnmpV3Packet *);

static unsigned char *tfParseV3GlobalData (
    unsigned char *, int *, struct tsSnmpV3Packet *);
static unsigned char *tfParseV3SecurityParams (
    unsigned char *, int *, struct tsSnmpV3Packet *, unsigned long *,
    unsigned long *);
static unsigned char *tfBuildGlobalData (
    unsigned char *, int *, struct tsSnmpV3Packet *);
static unsigned char *tfBuildSecurityParams (
    unsigned char *, int *, struct tsSnmpV3Packet *, unsigned long *);

static unsigned char *tfDecryptScopedPdu (
    unsigned char *, struct tsSnmpV3Packet *, int *);
static int tfCheckUuEntry (int, struct tsSnmpV3Packet *, int *);
static int tfCheckV3Flags (struct tsSnmpV3Packet *);
static int tfCheckV3Timeliness (struct tsSnmpV3Packet *);
static int tfCheckV3EngineId (struct tsSnmpV3Packet *, int *);
static int tfCheckV3Auth (
    unsigned long, unsigned char *, int, struct tsSnmpV3Packet *, int);

static int tfVerifyContext (struct tsSnmpV3Packet *);
static int tfVerifyGroup (struct tsSnmpV3Packet *, char *, int *);
static int tfVerifyAccess (
    struct tsSnmpV3Packet *, char *, int *, char *, int, int);
static int tfVerifySubtree (char *, int, oid *, int);

static int tfVtfIsMatch( struct tsSnmpVacmViewTreeFamilyTable * , oid * );
static void tfGetVtfCombination( struct tsSnmpVacmViewTreeFamilyTable * );

/* static const tables */
const oid noauthprotocol[] = { TM_SNMP_USM_NOAUTH_PROTOCOL };
const oid md5protocol[] = { TM_SNMP_USM_MD5AUTH_PROTOCOL };
const oid sha1protocol[] = { TM_SNMP_USM_SHAAUTH_PROTOCOL };
const oid noprivprotocol[] = { TM_SNMP_USM_NOPRIV_PROTOCOL };
const oid desprotocol[] = { TM_SNMP_USM_DESPRIV_PROTOCOL };
const oid erroid[] = { TM_SNMP_USM_STATS_GROUP, 0, 0 };
const oid mpd_group[] = {TM_SNMP_SNMP_MPD_GROUP, 0, 0};

/* macro definitions */

/************************************************************
*
* FUNCTION: tfParseV3ScopedPdu 
*
* PURPOSE
*  Parse contextEngineID and contextName from ScopedPDU
*
* PARAMETERS:
*  data(IN/OUT)
*    pointer to start of v3 message on input, on the output points 
*    to the field in PDU following contextName
*  length(IN/OUT)
*    pointer to length of the buffer on input, pointer to number of 
*    valid bytes left on output
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*
* RETURNS
*  Pointer to the first byte following contextName on success,
*  0 on failure
*
*************************************************************/
unsigned char *
tfParseV3ScopedPdu (unsigned char *data, int *length,
                    struct tsSnmpV3Packet *v3_packet)
{
    unsigned char type;
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    data = asn_parse_header (data, length, &type);
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3ScopedPdu bad PDU header, INCR\n");
        return 0;
    }
/**
    tm_snmp_log_msg1("scoped pdu length = %d\n", *length);
**/
    if (type != (ASN_SEQUENCE | ASN_CONSTRUCTOR))
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3ScopedPdu wrong PDU header type, INCR\n");
        return 0;
    }
    data = asn_parse_string (data, length, &type,
                             v3_packet->sv3pMsgData.smdContextEngineId,
                             &v3_packet->sv3pMsgData.smdContextEngineIdLen);
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3ScopedPdu bad PDU engine id, INCR");
        return 0;
    }
    data = asn_parse_string (data, length, &type,
                             v3_packet->sv3pMsgData.smdContextName,
                             &v3_packet->sv3pMsgData.smdContextNameLen);
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3ScopedPdu bad PDU context name, INCR");
        return 0;
    }

    return data;
}

/************************************************************
*
* FUNCTION: tfParseV3SecurityParams
*
* PURPOSE
*  Parse msgSecurityParameters
*
* PARAMETERS:
*  data(IN/OUT)
*    pointer to start of v3 message on input, on the output points 
*    to the contextEngineID
*  length(IN/OUT)
*    pointer to length of the buffer on input, pointer to number of 
*    valid bytes left on output
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  auth_par_ptr(OUT)
*    pointer to msgAuthenticationParameters
*  priv_par_ptr(OUT)
*    pointer to msgPrivacyParameters
*
* RETURNS
*  Pointer to the contextEngineID on success, 0 on failure
*
*************************************************************/
static unsigned char *
tfParseV3SecurityParams (unsigned char *data, int *length,
                         struct tsSnmpV3Packet *v3_packet,
                         unsigned long *auth_par_ptr,
                         unsigned long *priv_par_ptr)
{
    unsigned char type;
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    data = asn_parse_header (data, length, &type);
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams bad securityParams header, INCR");
        return 0;
    }
    if (type != (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR))
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams wrong securityParams header type, INCR");
        return 0;
    }
    data = asn_parse_header (data, length, &type);
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams bad sec header, INCR");
        return 0;
    }
    if (type != (ASN_SEQUENCE | ASN_CONSTRUCTOR))
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams wrong sec header type, INCR");
        return 0;
    }
    data = asn_parse_string (
        data, length, &type,
        v3_packet->sv3pSecurityParams.suspAuthEngineId,
        &v3_packet->sv3pSecurityParams.suspAuthEngineIdLen);
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams bad engine id, INCR");
        return 0;
    }

    data = asn_parse_int (data, length, &type,
                          (long *) &v3_packet->sv3pSecurityParams.
                          suspAuthEngineBoots, sizeof (long));
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams bad engine boots, INCR");
        return 0;
    }
    data = asn_parse_int (
        data, length, &type,
        (long *) &v3_packet->sv3pSecurityParams.suspAuthEngineTime,
        sizeof (long));
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams bad engine time, INCR");
        return 0;
    }
    data = asn_parse_string (
        data, length, &type,
        v3_packet->sv3pSecurityParams.suspMsgUserName,
        &v3_packet->sv3pSecurityParams.suspMsgUserNameLen);
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams bad user name, INCR\n");
        return 0;
    }
    v3_packet->sv3pSecurityParams.suspMsgUserName
        [v3_packet->sv3pSecurityParams.suspMsgUserNameLen] = '\0';

    data = asn_parse_string (
        data, length, &type,
        v3_packet->sv3pSecurityParams.suspMsgAuthPars,
        &v3_packet->sv3pSecurityParams.suspMsgAuthParsLen);
/**
tm_snmp_log_msg1("parsed security params: len = %d\n",
(v3_packet->sv3pSecurityParams.suspMsgAuthParsLen));
{
int s;
for(s = 0; s < v3_packet->sv3pSecurityParams.suspMsgAuthParsLen; s++)
tm_snmp_log_msg1("%02x ", (v3_packet->sv3pSecurityParams.suspMsgAuthPars[s]));
tm_snmp_log_msg0("\n");
for(s = 0; s < v3_packet->sv3pSecurityParams.suspMsgAuthParsLen; s++)
tm_snmp_log_msg1("%02x ", *(data - v3_packet->
sv3pSecurityParams.suspMsgAuthParsLen + s));
tm_snmp_log_msg0("\n");
}
**/
    *auth_par_ptr =
        (unsigned long) data
        - v3_packet->sv3pSecurityParams.suspMsgAuthParsLen;
/**
tm_snmp_log_msg1("auth_par_ptr @ %08lx\n", *auth_par_ptr);
**/
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams bad auth parameters, INCR\n");
        return 0;
    }
    data = asn_parse_string (
        data, length, &type,
        v3_packet->sv3pSecurityParams.suspMsgPrivPars,
        &v3_packet->sv3pSecurityParams.suspMsgPrivParsLen);
/**
tm_snmp_log_msg1("parsed security params: len = %d\n",
(v3_packet->sv3pSecurityParams.suspMsgPrivParsLen));
{
int s;
for(s = 0; s < v3_packet->sv3pSecurityParams.suspMsgPrivParsLen; s++)
tm_snmp_log_msg1(
"%02x ", (v3_packet->sv3pSecurityParams.msg_priv_pars[s]));
tm_snmp_log_msg0("\n");
for(s = 0; s < v3_packet->sv3pSecurityParams.suspMsgPrivParsLen; s++)
tm_snmp_log_msg1("%02x ", *(data 
- v3_packet->sv3pSecurityParams.suspMsgPrivParsLen + s));
tm_snmp_log_msg0("\n");
}
**/
    if ((v3_packet->sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG) &
        (v3_packet->sv3pSecurityParams.suspMsgPrivParsLen
         != TM_SNMP_DES_PROPER_LEN))
    {
        tm_snmp_log_msg0 ("bad priv parameters length (salt length)\n");
        return 0;
    }
    if (!data)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3SecurityParams bad priv parameters, INCR\n");
        return 0;
    }
    *priv_par_ptr =
        (unsigned long) data
        - v3_packet->sv3pSecurityParams.suspMsgPrivParsLen;

    return data;
}

/************************************************************
*
* FUNCTION: tfParseV3GlobalData
*
* PURPOSE
*  Parse msgGlobalData
*
* PARAMETERS:
*  data(IN/OUT)
*    pointer to start of v3 message on input, on the output points 
*    to the msgAuthoritativeEngineID
*  length(IN/OUT)
*    pointer to length of the buffer on input, pointer to number of 
*    valid bytes left on output
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*
* RETURNS
*  Pointer to the msgAuthoritativeEngineID on success, 0 on failure
*
*************************************************************/
static unsigned char *
tfParseV3GlobalData (unsigned char *data, int *length,
                     struct tsSnmpV3Packet *v3_packet)
{
    unsigned char type;
    int msg_flags_size;
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    data = asn_parse_header (data, length, &type);
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of msgGlobalData header\n");
        return 0;
    }
    if (type != (ASN_SEQUENCE | ASN_CONSTRUCTOR))
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("wrong msgGlobalData header type");
        return 0;
    }

    data = asn_parse_int (
        data, length, &type,
        &v3_packet->sv3pGlobalData.smgdMsgId, sizeof (long));
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of msgGlobalData msgID\n");
        mib_snmp->snmpInASNParseErrs++;
        return 0;
    }
    if(v3_packet->sv3pGlobalData.smgdMsgId > 0x7fffffff ||
       v3_packet->sv3pGlobalData.smgdMsgId < 0)
        return 0;

    data = asn_parse_int (
        data, length, &type,
        &v3_packet->sv3pGlobalData.smgdMsgMaxSize, sizeof (long));
    if (!data)
    {
/***052302***/
        mib_snmp->snmpInASNParseErrs++;
/***052302***/
        tm_snmp_log_msg0 ("bad parse of msgGlobalData maxSize\n");
        return 0;
    }

/*tm_snmp_log_msg4("Before parse flags: %x %x %x %x", data[0], data[1], data[2], data[3]);*/
    data = asn_parse_string (data, length, &type,
                             &v3_packet->sv3pGlobalData.smgdMsgFlags,
                             &msg_flags_size);
/*tm_snmp_log_msg3("After parse flags: data@%x, type = %d, flags = %x", data, type, v3_packet->sv3pGlobalData.smgdMsgFlags);*/
    if (!data || msg_flags_size != 1 || type != TM_SNMP_STRING)
    {
        mib_snmp->snmpInASNParseErrs++;


        tm_snmp_log_msg0 ("bad parse of msgGlobalData msgFlags\n");
        return 0;
    }


    if((v3_packet->sv3pGlobalData.smgdMsgFlags & 0x03) == 0x02)
    {
/*      tm_snmp_log_msg1("FLAGS = %d, inc InvMsgs\n", v3_packet->sv3pGlobalData.smgdMsgFlags);*/
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpV3Tables.snmpMpdStats.smsInvMessages++;
        return 0;
    }



    data = asn_parse_int (data, (int *) &length, &type,
                          &v3_packet->sv3pGlobalData.smgdMsgSecurityModel,
                          sizeof (long));
    if (!data || v3_packet->sv3pGlobalData.smgdMsgSecurityModel < 0)
    {
        tm_snmp_log_msg0 ("bad parse of msgGlobalData securityModel\n");



        mib_snmp->snmpInASNParseErrs++;



        return 0;
    }
/** IWL 3.0.7.3 **/
    if(v3_packet->sv3pGlobalData.smgdMsgSecurityModel < 0)
        return 0;
/** end IWL 3.0.7.3 **/

/*** IWL 3.0.7.7 030902
    if(v3_packet->sv3pGlobalData.smgdMsgSecurityModel < 1 ||
       v3_packet->sv3pGlobalData.smgdMsgSecurityModel > 3)
*** end IWL 3.0.7.7 030902 ***/
    if(v3_packet->sv3pGlobalData.smgdMsgSecurityModel != 3)
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpV3Tables.snmpMpdStats.smsUnkSecModels++;
            return 0;
    }

    return data;
}

/************************************************************
*
* FUNCTION: tfParseV3Header
*
* PURPOSE
*  Parse msgGlobalData and msgSecurityParameters
*
* PARAMETERS:
*  data(IN/OUT)
*    pointer to start of v3 message on input, on the output points 
*    to the msgAuthoritativeEngineID
*  length(IN/OUT)
*    pointer to length of the buffer on input, pointer to number of 
*    valid bytes left on output
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  auth_par_ptr(OUT)
*    pointer to msgAuthenticationParameters
*  priv_par_ptr(OUT)
*    pointer to msgPrivacyParameters
*
* RETURNS
*  Pointer to the contextEngineID on success, 0 on failure
*
*************************************************************/
unsigned char *
tfParseV3Header (unsigned char *data, int *length,
                 struct tsSnmpV3Packet *v3_packet, unsigned long *auth_par_ptr,
                 unsigned long *priv_par_ptr)
{
    int remaining, len;
    unsigned char *startData;
/**
tm_snmp_log_msg0("In tfParseV3Header\n");
**/
    startData = data;
    len = *length;

    data = tfParseV3GlobalData (data, length, v3_packet);
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of msgGlobalData\n");
        return 0;
    }
    remaining = (int) (len - (data - startData));
    data = tfParseV3SecurityParams (data, &remaining, v3_packet,
                                    auth_par_ptr, priv_par_ptr);
    if (!data)
    {
        tm_snmp_log_msg0 ("bad parse of ttSnmpUsmSecurityParams\n");
        return 0;
    }
    remaining = (int) (len - (data - startData));

/*****************
if(v3_packet->global_data.msg_flags & V3_PRIV_FLAG)
	{
	unsigned char rbuffer[TM_SNMP_MAX_LEN];
	int m;

	snmp_bzero(rbuffer, TM_SNMP_MAX_LEN);
	}
****************/
    if (!(v3_packet->sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG))
    {
        data = tfParseV3ScopedPdu (data, &remaining, v3_packet);
        if (!data)
        {
            tm_snmp_log_msg0 ("NOT ENCRYPTED: bad parse of scoped pdu\n");
            return 0;
        }
    }
/*
    debug_parse(v3_packet);
*/
    *length = remaining;
    return data;
}

/*****************************************************/
/*
 ** debug_parse
 *
 *  PARAMETERS: 	v3_packet(IN)   - pointer to snmpv3_packet struct;
 *
 *  DESCRIPTION:	Prints debugging info.
 *
 *  RETURNS:	None.
 *
 */
static void
debug_parse (struct tsSnmpV3Packet *v3_packet)
{
    int kk;

    tm_snmp_log_msg1 (
        "v3 msgid = %08lx, ",
        (v3_packet->sv3pGlobalData.smgdMsgId));
    tm_snmp_log_msg1 (
        "msgmaxsize = %08lx, ",
        (v3_packet->sv3pGlobalData.smgdMsgMaxSize));
    tm_snmp_log_msg1 (
        "msgflags = %x, ",
        (v3_packet->sv3pGlobalData.smgdMsgFlags));
    tm_snmp_log_msg1 (
        "secmodel = %lx\n",
        (v3_packet->sv3pGlobalData.smgdMsgSecurityModel));
    tm_snmp_log_msg1 (
        "engine id len = %d, engine id = ",
        (v3_packet->sv3pSecurityParams.suspAuthEngineIdLen));

    for (kk = 0; kk < v3_packet->sv3pSecurityParams.suspAuthEngineIdLen; kk++)
        tm_snmp_log_msg1 (
            "%02x ", (v3_packet->sv3pSecurityParams.
                                        suspAuthEngineId[kk]));

    tm_snmp_log_msg1 (
        "boots = %ld ",
        (v3_packet->sv3pSecurityParams.suspAuthEngineBoots));
    tm_snmp_log_msg1 (
        "time = %ld ",
        (v3_packet->sv3pSecurityParams.suspAuthEngineTime));
    tm_snmp_log_msg1 (
        "name len = %d, ",
        (v3_packet->sv3pSecurityParams.suspMsgUserNameLen));
    tm_snmp_log_msg1 (
        "user = %s\n",
        (v3_packet->sv3pSecurityParams.suspMsgUserName));
    tm_snmp_log_msg1 (
        "auth pars len = %d ",
        (v3_packet->sv3pSecurityParams.suspMsgAuthParsLen));
    tm_snmp_log_msg1 (
        "priv pars len = %d\n",
        (v3_packet->sv3pSecurityParams.suspMsgPrivParsLen));
    tm_snmp_log_msg1 (
        "engine id len = %d, engine id = ",
        (v3_packet->sv3pMsgData.smdContextEngineIdLen));

    for (kk = 0; kk < v3_packet->sv3pMsgData.smdContextEngineIdLen; kk++)
        tm_snmp_log_msg1 (
            "%02x ",
            (v3_packet->sv3pMsgData.smdContextEngineId[kk]));
    tm_snmp_log_msg1 (
        "\nname len = %d, named = ",
        (v3_packet->sv3pMsgData.smdContextNameLen));

    for (kk = 0; kk < v3_packet->sv3pMsgData.smdContextNameLen; kk++)
        tm_snmp_log_msg1 (
            "%c",
            (v3_packet->sv3pMsgData.smdContextName[kk]));
    tm_snmp_log_msg0 ("\n");
}

/************************************************************
*
* FUNCTION: tfBuildGlobalData
*
* PURPOSE
*  Build msgGlobalData
*
* PARAMETERS:
*  cp(IN/OUT)
*    pointer to start of msgGlobalData on input, on the output 
*    points to msgAuthoritativeEngineID
*  out_length(IN/OUT)
*    pointer to length of the buffer on input, pointer to number of 
*    valid bytes left on output
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  auth_par_ptr(OUT)
*    pointer to msgAuthenticationParameters
*  priv_par_ptr(OUT)
*    pointer to msgPrivacyParameters
*
* RETURNS
*  Pointer to the msgAuthoritativeEngineID on success, 0 on failure
*
*************************************************************/
static unsigned char *
tfBuildGlobalData (unsigned char *cp, int *out_length,
                   struct tsSnmpV3Packet *v3_packet)
{
    unsigned char *global_hdr_e;
    unsigned char *global_hdr;
    unsigned char ret_flags = v3_packet->sv3pGlobalData.smgdMsgFlags &
        (TM_SNMP_V3_AUTH_FLAG | TM_SNMP_V3_PRIV_FLAG | ~TM_SNMP_V3_REPT_FLAG);

    global_hdr = cp;
    cp = asn_build_sequence (cp, out_length,
                             (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
                             0);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 global data build error\n");
        return 0;
    }
    global_hdr_e = cp;

    cp = asn_build_int (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        &v3_packet->sv3pGlobalData.smgdMsgId, sizeof (long));
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 msg id build error\n");
        return 0;
    }

    cp = asn_build_int (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        &v3_packet->sv3pGlobalData.smgdMsgMaxSize, sizeof (long));
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 msg maxsize build error\n");
        return 0;
    }

    cp = asn_build_string (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        &ret_flags, sizeof (unsigned char));
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 msg flags build error\n");
        return 0;
    }

    cp = asn_build_int (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        &v3_packet->sv3pGlobalData.smgdMsgSecurityModel, sizeof (long));
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 msg sec model build error\n");
        return 0;
    }

    if (!asn_build_sequence (
        global_hdr, out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
        (int) (cp - global_hdr_e)))
    {
        tm_snmp_log_msg0 ("V3 globalHdr build error\n");
        return 0;
    }
    return cp;
}

/************************************************************
*
* FUNCTION: tfBuildSecurityParams
*
* PURPOSE
*  Build msgSecurityParameters
*
* PARAMETERS:
*  cp(IN/OUT)
*    pointer to start of msgSecurityParameters on input, on the output 
*    points to contextEngineID
*  out_length(IN/OUT)
*    pointer to length of the buffer on input, pointer to number of 
*    valid bytes left on output
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  auth_par_ptr(OUT)
*    pointer to msgAuthenticationParameters
*
* RETURNS
*  Pointer to the contextEngineID on success, 0 on failure
*
*************************************************************/
static unsigned char *
tfBuildSecurityParams (unsigned char *cp, int *out_length,
                       struct tsSnmpV3Packet *v3_packet,
                       unsigned long *auth_par_ptr)
{
    unsigned char *p1, *p2, *p3;

    p1 = cp;
    cp = asn_build_header (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR), 0);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 sec hdr build error\n");
        return 0;
    }
    p2 = cp;
    cp = asn_build_sequence (
        cp, out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), 0);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 sec hdr seq build error\n");
        return 0;
    }
    p3 = cp;
    cp = asn_build_string (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        v3_packet->sv3pSecurityParams.suspAuthEngineId,
        v3_packet->sv3pSecurityParams.suspAuthEngineIdLen);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 auth engine id build error\n");
        return 0;
    }
/**
tm_snmp_log_msg2("tfBuildSecurityParams: eng.boots = %08lx, eng.time = %08lx\n",
(v3_packet->sv3pSecurityParams.auth_engine_boots),
(v3_packet->sv3pSecurityParams.auth_engine_time));
**/
/****LGG050902************/
    v3_packet->sv3pSecurityParams.suspAuthEngineBoots =
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpEngine.sedBoots;
    v3_packet->sv3pSecurityParams.suspAuthEngineTime = tfGetMibUptime() / 100;
/****LGG050902************/

    cp = asn_build_int (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        (long *) &v3_packet->sv3pSecurityParams.suspAuthEngineBoots,
        sizeof (long));
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 auth engine boots build error\n");
        return 0;
    }
    cp = asn_build_int (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        (long *) &v3_packet->sv3pSecurityParams.suspAuthEngineTime,
        sizeof (long));
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 auth engine time build error\n");
        return 0;
    }
    cp = asn_build_string (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        v3_packet->sv3pSecurityParams.suspMsgUserName,
        v3_packet->sv3pSecurityParams.suspMsgUserNameLen);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 use name build error\n");
        return 0;
    }

/*****
cp = asn_build_header(cp, out_length,
	(unsigned char)(ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR), 
	v3_packet->sv3pSecurityParams.suspMsgAuthParsLen);
if(!cp)
	{
	tm_snmp_log_msg0("V3 auth pars len build error\n");
	return 0;
	}
*****/

    tm_snmp_memset (
        (char *) v3_packet->sv3pSecurityParams.suspMsgAuthPars, 0,
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen);

    cp = asn_build_string (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        v3_packet->sv3pSecurityParams.suspMsgAuthPars,
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 auth pars build error\n");
        return 0;
    }
    *auth_par_ptr =
        (unsigned long)
        (cp - v3_packet->sv3pSecurityParams.suspMsgAuthParsLen);


/**
cp = asn_build_header(cp, out_length,
	(unsigned char)(ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR), 
	v3_packet->sv3pSecurityParams.suspMsgPrivParsLen);
if(!cp)
	{
	tm_snmp_log_msg0("V3 priv pars len build error\n");
	return 0;
	}
**/

    cp = asn_build_string (
        cp, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        v3_packet->sv3pSecurityParams.suspMsgPrivPars,
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 priv pars build error\n");
        return 0;
    }


    if (!asn_build_header (
        p1, out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        (int) (cp - p2)))
    {
        tm_snmp_log_msg0 ("V3 sec hdr fill error\n");
        return 0;
    }
    if (!asn_build_sequence (
        p2, out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
        (int) (cp - p3)))
    {
        tm_snmp_log_msg0 ("V3 sec hdr seq fill error\n");
        return 0;
    }
    return cp;
}

/************************************************************
*
* FUNCTION: tfBuildScopedHdr
*
* PURPOSE
*  Build msgSecurityParameters
*
* PARAMETERS:
*  cp(IN/OUT)
*    pointer to start of v3 message on input, on the output 
*    points to the field in PDU following contextName
*  length(IN/OUT)
*    pointer to length of the buffer on input, pointer to number of 
*    valid bytes left on output
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  sc_h_len(OUT)
*    pointer to scoped header length
*
* RETURNS
*  Pointer to the first byte following contextName on success, 0 on failure
*
*************************************************************/
unsigned char *
tfBuildScopedHdr (unsigned char *cp, int *out_length,
                  struct tsSnmpV3Packet *v3_packet, int *sc_h_len)
{
    unsigned char *p1;

    p1 = cp;
    cp = asn_build_sequence (
        cp, out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), 0);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 scoped hdr length build error\n");
        return 0;
    }

    *sc_h_len = (int) (cp - p1);

    cp = asn_build_string (cp, out_length,
                           (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE |
                                            ASN_OCTET_STR),
                           v3_packet->sv3pMsgData.smdContextEngineId,
                           v3_packet->sv3pMsgData.smdContextEngineIdLen);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 scoped engine id build error\n");
        return 0;
    }

    cp = asn_build_string (cp, out_length,
                           (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE |
                                            ASN_OCTET_STR),
                           v3_packet->sv3pMsgData.smdContextName,
                           v3_packet->sv3pMsgData.smdContextNameLen);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 scoped contextname id build error\n");
        return 0;
    }

    return cp;
}

/************************************************************
*
* FUNCTION: tfBuildV3Hdrs
*
* PURPOSE
*  Build msgGlobalData and msgSecurityParameters
*
* PARAMETERS:
*  out_data(IN)
*    pointer to start of v3 message 
*  out_length(IN/OUT)
*    pointer to length of the buffer on input, pointer to number of 
*    valid bytes left on output
*  pi(IN)
*    pointer to packet_info struct
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  remain(IN)
*    pointer to number of valid bytes in the buffer
*  seq_hdr_length(IN)
*    pointer to pdu header length
*  auth_par_ptr(OUT)
*    pointer to msgAuthenticationParameters
*
* RETURNS
*  Pointer to contextEngineID on success, 0 on failure
*
*************************************************************/
unsigned char *
tfBuildV3Hdrs (unsigned char *out_data, int *out_length,
               struct tsSnmpPacketInfo *pi, struct tsSnmpV3Packet *v3_packet,
               int *remain, int *seq_hdr_length, unsigned long *auth_par_ptr)
{
    unsigned char *cp;

    cp = tfBuildPduHeader (out_data, out_length, pi, remain, seq_hdr_length);
    if (!cp)
    {
        tm_snmp_log_msg0 ("build_pdu_header error\n");
        return 0;
    }

    cp = tfBuildGlobalData (cp, out_length, v3_packet);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 global data build error\n");
        return 0;
    }

    cp = tfBuildSecurityParams (cp, out_length, v3_packet, auth_par_ptr);
    if (!cp)
    {
        tm_snmp_log_msg0 ("V3 security params build error\n");
        return 0;
    }

    return cp;
}

/************************************************************
*
* FUNCTION: tfAmendV3Hdr
*
* PURPOSE
*  Correct length of v3 header taking into account
*  authentication and privacy parameters lengths
*
* PARAMETERS:
*  global_start(IN)
*    pointer to start of v3 message 
*  out_header(IN)
*    pointer to start of ScopedPDU
*  length2go(IN)
*    pointer to ScopedPDU length
*  command(IN)
*    REPORT_REQ_MSG or GET_RSP_MSG
*  end_data(IN)
*    pointer to the packet end
*  total_hdr_len(IN)
*    v3 header length
*  sh_start(IN)
*    pointer to contextEngineID
*  sc_h_len(IN)
*    scoped header length
*
* RETURNS
*  Pointer to contextEngineID on success, 0 on failure
*
*************************************************************/
int
tfAmendV3Hdr (unsigned char *global_start, unsigned char *out_header,
              int *length2go, unsigned char command, unsigned char *end_data,
              int total_hdr_len, unsigned char *sh_start, int sc_h_len)
{
    unsigned char *ccp;

    ccp = asn_build_sequence (out_header, length2go, command, 0);
    if (!ccp)
    {
        tm_snmp_log_msg0 ("build seq failed");
        return 0;
    }
    ccp = asn_build_sequence (out_header, length2go, command,
                              (int) (end_data - ccp));
    if (!ccp)
    {
        tm_snmp_log_msg0 ("build 2 seq failed");
        return 0;
    }
    if (!asn_build_sequence (global_start, length2go,
                             (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
                             (int) (end_data - out_header + total_hdr_len)))
    {
        tm_snmp_log_msg0 ("build seq failed");
        return 0;
    }
/**
tm_snmp_log_msg1("before amend len = %d\n", (end_data
- sh_start - sc_h_len));
**/
    if (!asn_build_sequence (
        sh_start, length2go,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
        (int) (end_data - sh_start - sc_h_len)))
    {
        tm_snmp_log_msg0 ("build sh seq failed");
        return 0;
    }
/**
{
int difference = end_data - out_header;
tm_snmp_log_msg1("length = %02x, ", difference );
difference = end_data - out_header + total_hdr_len;
tm_snmp_log_msg1("total = %02x, ", difference);
tm_snmp_log_msg4("%02x %02x %02x %02x\n", 
              global_start[0],
              global_start[1],
		  global_start[2],
          global_start[3]);
}
{
int w, y;
for(y = 0; y < 10; y++)
	{
	for(w = 0; w < 16; w++)
		{
		tm_snmp_log_msg1("%02x ", global_start[w + 16 * y]);
		if(w % 4 == 3)
			tm_snmp_log_msg0(" ");
		}
	tm_snmp_log_msg0("\n");
	}
}
**/
    return 1;
}

/************************************************************
*
* FUNCTION: tfGenerateIV 
*
* PURPOSE
*  Generate initialization vector and insert it into the PDU
*
* PARAMETERS:
*  iv(OUT)
*    initialization vector
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*
* RETURNS
*  None
*
*************************************************************/
void
tfGenerateIV (unsigned char *iv, struct tsSnmpV3Packet *v3_packet)
{
    int i;
    unsigned int boots, sint;

    boots = htonl (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                   snmpInitSecurity.snmpEngine.sedBoots);
/* sint = htonl(salt_integer); */
    sint = htonl (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                  snmpInitSecurity.snmpSaltInteger);

    if (!(v3_packet->sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG))
        return;

    v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = TM_SNMP_DES_PROPER_LEN;
    tm_snmp_bcpy ((char *) iv, (char *) &boots, TM_SNMP_DES_PROPER_LEN / 2);
    tm_snmp_bcpy ((char *) (iv + TM_SNMP_DES_PROPER_LEN / 2), (char *) &sint,
               TM_SNMP_DES_PROPER_LEN / 2);
/***LGG
    for (i = 0; i < TM_SNMP_DES_PROPER_LEN; i++)
        iv[i] ^=
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpPrivateKeyedHash[
                TM_SNMP_DES_PROPER_LEN + i];
***LGG***/
    tm_snmp_bcpy (
        (char *) v3_packet->sv3pSecurityParams.suspMsgPrivPars, (char *) iv,
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen);

    for (i = 0; i < TM_SNMP_DES_PROPER_LEN; i++)
        iv[i] ^=
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpPrivateKeyedHash[TM_SNMP_DES_PROPER_LEN + i];


/* salt_integer++; */
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpSaltInteger++;
}

/************************************************************
*
* FUNCTION: tfDecryptScopedPdu
*
* PURPOSE
*  Decrypt ScopedPdu
*
* PARAMETERS:
*  data(IN)
*    initialization vector
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  wrong_id(OUT)
*    pointer to flag valued as 0 or WRONG_ENCRYPTION
*
* RETURNS
*  Pointer to the first byte following contextName on success,
*  0 on failure
*
*************************************************************/
static unsigned char *tfDecryptScopedPdu(unsigned char *data, struct tsSnmpV3Packet *v3_packet, 
	int *wrong_id)
{
    unsigned char *rbuffer;
    unsigned int remaining = TM_SNMP_MAX_LEN;
    unsigned char *vptr;
    unsigned char *retptr;
    unsigned char type_value;
    int m;
    unsigned char iv[TM_SNMP_DES_PROPER_LEN];
    des_key_schedule key_sch;
    des_cblock key_struct;
    struct tsMibSnmp *mib_snmp;
    unsigned char data_buffer[200];

    rbuffer = (unsigned char *)tm_snmp_malloc(TM_SNMP_MAX_LEN * sizeof(char));
    if(!rbuffer)
        return 0;
    tm_snmp_memset ((char *) rbuffer, 0, TM_SNMP_MAX_LEN * sizeof(char));

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    vptr = asn_parse_header(data, (int *)&remaining, &type_value);
    if(!vptr)
    {
        mib_snmp->snmpInASNParseErrs++;
  	tm_snmp_log_msg0("bad scoped PDU header");
        tm_snmp_free(rbuffer);
	return 0;
    }
    if((remaining % TM_SNMP_DES_PROPER_LEN) ||
       (type_value != (ASN_UNIVERSAL | ASN_PRIMITIVE |
           ASN_OCTET_STR)))
    {
	tm_snmp_log_msg0("wrong encryption\n");
  	*wrong_id = WRONG_ENCRYPTION;
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
        tm_snmp_free(rbuffer);
/***********************
	v3_packet->security_params.msg_auth_pars_len = 0;
	v3_packet->security_params.msg_priv_pars_len = 0;
	v3_packet->global_data.msg_flags = 0;
	v3_packet->m_data.context_name_len = 0;
********************/
	return vptr;
    }
    remaining = TM_SNMP_MAX_LEN;
    for(m = 0; m < TM_SNMP_DES_PROPER_LEN; m++)
        iv[m] = v3_packet->sv3pSecurityParams.suspMsgPrivPars[m]
            ^ ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpPrivateKeyedHash[
                TM_SNMP_DES_PROPER_LEN + m];
    tm_snmp_bcpy ((char *) key_struct,
               (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                  snmpInitSecurity.snmpPrivateKeyedHash,
               sizeof (key_struct));
    tfDesKeySched(&key_struct, key_sch);
    tfDesNcbcEncrypt(vptr, rbuffer, remaining, key_sch,
        (des_cblock *) &iv, DES_DECRYPT);
    tm_snmp_log_msg1("BEFORE CALLING ASN_PARSE_HEADER, REMAINING = %d", remaining);
    tm_snmp_log_msg4("data = %x %x %x %x", rbuffer[0], rbuffer[1], rbuffer[2], rbuffer[3]);
    tm_snmp_log_msg4("       %x %x %x %x", rbuffer[4], rbuffer[5], rbuffer[6], rbuffer[7]);
    vptr = asn_parse_header(rbuffer, (int *)&remaining, &type_value);
    if(!vptr)
    {
        mib_snmp->snmpInASNParseErrs++;
  	  tm_snmp_log_msg0("bad scoped PDU header - 1");
        tm_snmp_free(rbuffer);
	  return 0;
    }
    tm_snmp_log_msg2("AFTER, REMAINING = %d, REMAINING LEN = %d", remaining, remaining + (int) (vptr - rbuffer));
    tm_snmp_bcpy((char *)data_buffer, (char *)rbuffer, remaining + (int)(vptr - rbuffer));
    remaining = TM_SNMP_MAX_LEN;
    retptr = tfParseV3ScopedPdu(data_buffer, (int *)&remaining, v3_packet);
    if(!retptr)
    {
  	tm_snmp_log_msg0("bad parse of scoped pdu\n");
  	*wrong_id = WRONG_ENCRYPTION;
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
        tm_snmp_free(rbuffer);
/****************
	v3_packet->security_params.msg_auth_pars_len = 0;
	v3_packet->security_params.msg_priv_pars_len = 0;
	v3_packet->global_data.msg_flags = 0;
	v3_packet->m_data.context_name_len = 0;
*******************/
	return retptr;
    }
    tm_snmp_free(rbuffer);
    return retptr;
}

#if 0
static unsigned char *
tfDecryptScopedPdu (unsigned char *data, struct tsSnmpV3Packet *v3_packet,
                    int *wrong_id)
{
/**
    unsigned char rbuffer[TM_SNMP_MAX_LEN];
**/
    unsigned char *rbuffer;
    unsigned int remaining = TM_SNMP_MAX_LEN;
    unsigned char *vptr;
    unsigned char *retptr;
    unsigned char type_value;
    int m;
/**
    unsigned char iv[TM_SNMP_DES_PROPER_LEN];
**/
    unsigned char *iv;
    des_key_schedule key_sch;
    des_cblock key_struct;
    struct tsMibSnmp *mib_snmp;

    unsigned char data_buffer[200];

    rbuffer = tm_snmp_malloc(TM_SNMP_MAX_LEN * sizeof(char));
    if(!rbuffer)
        return 0;
    iv = tm_snmp_malloc(TM_SNMP_DES_PROPER_LEN * sizeof(char));
    if(!iv)
    {
        tm_snmp_free(rbuffer);
        return 0;
    }
    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    vptr = asn_parse_header (data, (int *) &remaining, &type_value);
    if (!vptr)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("bad scoped PDU header");
        tm_snmp_free(rbuffer);
        tm_snmp_free(iv);
        return 0;
    }
    if ((remaining % TM_SNMP_DES_PROPER_LEN) ||
        (type_value != (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR)))
    {
        tm_snmp_log_msg0 ("wrong encryption\n");
        *wrong_id = WRONG_ENCRYPTION;
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
        tm_snmp_free(rbuffer);
        tm_snmp_free(iv);
        return vptr;
    }
    remaining = TM_SNMP_MAX_LEN;
    for (m = 0; m < TM_SNMP_DES_PROPER_LEN; m++)
        iv[m] = v3_packet->sv3pSecurityParams.suspMsgPrivPars[m]
            ^ ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpPrivateKeyedHash[
                TM_SNMP_DES_PROPER_LEN + m];
    tm_snmp_bcpy ((char *) key_struct,
               (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                  snmpInitSecurity.snmpPrivateKeyedHash,
               sizeof (key_struct));
    (void) tfDesKeySched (&key_struct, key_sch);
    tfDesNcbcEncrypt (vptr, rbuffer, remaining, key_sch,
                      (des_cblock *) & iv, DES_DECRYPT);

tm_snmp_log_msg1("BEFORE CALLING ASN_PARSE_HEADER, REMAINING = %d", remaining);
tm_snmp_log_msg4("data = %x %x %x %x", rbuffer[0], rbuffer[1], rbuffer[2], rbuffer[3]);
tm_snmp_log_msg4("       %x %x %x %x", rbuffer[4], rbuffer[5], rbuffer[6], rbuffer[7]);
    vptr = asn_parse_header (rbuffer, (int *) &remaining, &type_value);

tm_snmp_log_msg2("AFTER, REMAINING = %d, REMAINING LEN = %d", remaining, remaining + (int) (vptr - rbuffer));

    tm_snmp_bcpy ((char *) data_buffer, (char *) rbuffer,
               remaining + (int) (vptr - rbuffer));
/***
    tm_snmp_bcpy ((char *) data, (char *) rbuffer,
               remaining + (int) (vptr - rbuffer));
***/
    remaining = TM_SNMP_MAX_LEN;
    retptr = tfParseV3ScopedPdu (data_buffer, (int *) &remaining, v3_packet);
    if (!retptr)
    {
        tm_snmp_log_msg0 ("bad parse of scoped pdu\n");
        *wrong_id = WRONG_ENCRYPTION;
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
        tm_snmp_free(rbuffer);
        tm_snmp_free(iv);
        return retptr;
    }
    tm_snmp_free(rbuffer);
    tm_snmp_free(iv);
    return retptr;
}
#endif

/************************************************************
*
* FUNCTION: tfCheckUuEntry
*
* PURPOSE
*  Check received packet vs. usmUserTable values
*
* PARAMETERS:
*  flag(IN)
*    indicator to check one of: username, authentication, privacy
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  a_prot(OUT)
*    pointer to authentication protocol field (MD5 or SHA1)
*
* RETURNS
*  0 on success, one of usmStats variables on failure
*
*************************************************************/
static int
tfCheckUuEntry (int flag, struct tsSnmpV3Packet *v3_packet, int *a_prot)
{
    struct tsSnmpUsmUserTable *uu_entry;
/***
    oid noauthprotocol[] = { TM_SNMP_USM_NOAUTH_PROTOCOL };
    oid md5protocol[] = { TM_SNMP_USM_MD5AUTH_PROTOCOL };
    oid sha1protocol[] = { TM_SNMP_USM_SHAAUTH_PROTOCOL };
    oid noprivprotocol[] = { TM_SNMP_USM_NOPRIV_PROTOCOL };
    oid desprotocol[] = { TM_SNMP_USM_DESPRIV_PROTOCOL };
***/
/***
tm_snmp_log_msg2("ENTERING CHECK UU ENTRY, len %d, name = %s\n",
                 v3_packet->sv3pSecurityParams.suspMsgUserNameLen,
                 v3_packet->sv3pSecurityParams.suspMsgUserName);
***/
    uu_entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart;
    uu_entry = uu_entry->suutNext;
    while (uu_entry)
    {
        switch (flag)
        {
        case TM_SNMP_UU_ENTRY_USERNAME_FLAG:
            if ((uu_entry->suutNameLen ==
                 v3_packet->sv3pSecurityParams.suspMsgUserNameLen) &&
                !tm_snmp_memcmp (uu_entry->suutName,
                              (char *) &v3_packet->sv3pSecurityParams.
                              suspMsgUserName, uu_entry->suutNameLen))
                return 0;
            break;

        case TM_SNMP_UU_ENTRY_AUTHPROT_FLAG:
/**
tm_snmp_log_msg4("CHECKING NAME %s, len = %d, input %s(%d)", 
uu_entry->suutName, uu_entry->suutNameLen,
v3_packet->sv3pSecurityParams.suspMsgUserName,
v3_packet->sv3pSecurityParams.suspMsgUserNameLen);
**/
            if ((uu_entry->suutNameLen ==
                 v3_packet->sv3pSecurityParams.suspMsgUserNameLen) &&
                !tm_snmp_memcmp (uu_entry->suutName,
                              (char *) &v3_packet->sv3pSecurityParams.
                              suspMsgUserName, uu_entry->suutNameLen))
            {
                if (v3_packet->sv3pSecurityParams.suspMsgAuthParsLen ==
                    TM_SNMP_HMACMD5_DIGEST_LEN &&
                    !tm_snmp_memcmp (
                        (char *) uu_entry->suutAuthProtocol,
                        (char *) md5protocol, TM_SNMP_USM_PROTOCOLS_LEN * sizeof(oid)))
                {
/***
tm_snmp_log_msg4("ENTRY has MD5 protocol, %d.%d, MD5 = %d.%d", 
uu_entry->suutAuthProtocol[8], uu_entry->suutAuthProtocol[9], md5protocol[8], md5protocol[9]);
***/
                    *a_prot = TM_SNMP_MD5_PROTOCOL;
                    return 0;
                }
                else if (v3_packet->sv3pSecurityParams.suspMsgAuthParsLen ==
                    TM_SNMP_HMACSHA1_DIGEST_LEN &&
                    !tm_snmp_memcmp (
                        (char *) uu_entry->suutAuthProtocol,
                        (char *) sha1protocol, TM_SNMP_USM_PROTOCOLS_LEN * sizeof(oid)))
                {
                    *a_prot = TM_SNMP_SHA1_PROTOCOL;
                    return 0;
                }
            }
/******************************LGG052002*************/
            else if (!v3_packet->sv3pSecurityParams.suspMsgAuthParsLen &&
                !tm_snmp_memcmp (
                    (char *) uu_entry->suutAuthProtocol,
                    (char *) noauthprotocol, TM_SNMP_HMACMD5_DIGEST_LEN))
            {
                *a_prot = 0;
                return 0;
            }
/*****************************LGG052002**************/
            break;

        case TM_SNMP_UU_ENTRY_PRIVPROT_FLAG:
            if (v3_packet->sv3pSecurityParams.suspMsgPrivParsLen ==
                TM_SNMP_DES_PROPER_LEN &&
                !tm_snmp_memcmp (
                    (char *) uu_entry->suutPrivProtocol,
                    (char *) desprotocol, TM_SNMP_DES_PROPER_LEN))
                return 0;
            if (!v3_packet->sv3pSecurityParams.suspMsgPrivParsLen &&
                !tm_snmp_memcmp (
                    (char *) uu_entry->suutPrivProtocol,
                    (char *) noprivprotocol, TM_SNMP_DES_PROPER_LEN))
                return 0;
            break;
        }
        uu_entry = uu_entry->suutNext;
    }
    if (!uu_entry)
    {
/*****LGG051402*****
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
*****LGG051402*****/
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
/*****LGG051402*****
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
*****LGG051402*****/
/*****LGG050902*****
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
*****LGG050902*****/
        switch (flag)
        {
        case TM_SNMP_UU_ENTRY_USERNAME_FLAG:
            tm_snmp_log_msg0 ("wrong user name\n");
            return WRONG_USER_NAME;
        case TM_SNMP_UU_ENTRY_AUTHPROT_FLAG:
            tm_snmp_log_msg0 ("wrong auth protocol\n");
            return WRONG_SECURITY_LEVEL;
        case TM_SNMP_UU_ENTRY_PRIVPROT_FLAG:
            tm_snmp_log_msg0 ("wrong priv protocol\n");
            return WRONG_ENCRYPTION/*WRONG_SECURITY_LEVEL*/;
        default:
            tm_snmp_log_msg0 ("unknown flag\n");
            return WRONG_SECURITY_LEVEL;
        }
    }
    return WRONG_SECURITY_LEVEL;
}

/************************************************************
*
* FUNCTION: tfCheckV3Flags
*
* PURPOSE
*  Verify noAuthPriv is not used
*
* PARAMETERS:
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*
* RETURNS
*  0 on success, WRONG_SECURITY_LEVEL on failure
*
*************************************************************/
static int
tfCheckV3Flags (struct tsSnmpV3Packet *v3_packet)
{
    if ((v3_packet->sv3pGlobalData.smgdMsgFlags 
         & (TM_SNMP_V3_AUTH_FLAG + TM_SNMP_V3_PRIV_FLAG))
        == TM_SNMP_V3_PRIV_FLAG)
    {
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
        tm_snmp_log_msg0 ("wrong security level\n");
        return WRONG_SECURITY_LEVEL;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfCheckV3Timeliness 
*
* PURPOSE
*  Verify message timing is within limits
*
* PARAMETERS:
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*
* RETURNS
*  0 on success, WRONG_TIMELISSNESS on failure
*
*************************************************************/
static int
tfCheckV3Timeliness (struct tsSnmpV3Packet *v3_packet)
{
    int vlength;

/*************************************
    v3_packet->sv3pSecurityParams.suspAuthEngineBoots =
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedBoots;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedTime =
        *tfSysGroupInfoGet (TM_MIB_UPTIME, &vlength) / 100;
    v3_packet->sv3pSecurityParams.suspAuthEngineTime =
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedTime;
*******************************/
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpEngine.sedTime = 
        tfGetMibUptime() / 100;
/**
tm_snmp_log_msg1("MY TIME = %d\n",
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpInitSecurity.snmpEngine.sedTime);
**/
    if (TM_SNMP_USM_ABSOLUTE (
        (long) (v3_packet->sv3pSecurityParams.suspAuthEngineTime
                - ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpInitSecurity.snmpEngine.sedTime))
        > TM_SNMP_USM_TIME_WINDOW)
    {
/*****LGG050902*****
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
*****LGG050902*****/
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
/***
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
***/
/*****LGG050902*****
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
*****LGG050902*****/
        tm_snmp_log_msg0 ("wrong timeliness\n");
        return WRONG_TIMELINESS;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfCheckV3EngineId
*
* PURPOSE
*  Verify the message EngineID field
*
* PARAMETERS:
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  a_prot(IN)
*    pointer to authentication protocol field (MD5 or SHA1)
*
* RETURNS
*  0 on success, WRONG_ENGINE_ID on failure
*
*************************************************************/
static int
tfCheckV3EngineId (struct tsSnmpV3Packet *v3_packet, int *a_prot)
{

    if ((v3_packet->sv3pSecurityParams.suspAuthEngineIdLen !=
         TM_SNMP_ENGINEID_LEN)
        || tm_snmp_memcmp (
            (char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedId,
            (char *) &v3_packet->sv3pSecurityParams.suspAuthEngineId,
            TM_SNMP_ENGINEID_LEN))
    {
        tm_snmp_bcpy (
            (char *) &v3_packet->sv3pSecurityParams.suspAuthEngineId,
            (char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedId,
            TM_SNMP_ENGINEID_LEN);
        v3_packet->sv3pSecurityParams.suspAuthEngineIdLen =
            TM_SNMP_ENGINEID_LEN;
/***LGG
        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
***LGG**/
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
/**
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
**/
        tm_snmp_bcpy (
            (char *) &v3_packet->sv3pMsgData.smdContextEngineId,
            (char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedId,
            TM_SNMP_ENGINEID_LEN);
        v3_packet->sv3pMsgData.smdContextEngineIdLen = TM_SNMP_ENGINEID_LEN;
        tm_snmp_log_msg0 ("wrong engine_id\n");
/*** IWL 3.0.9.1 (??) **
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpV3Tables.snmpMpdStats.smsUnkSecModels++;
*** end IWL 3.0.9.1 **/

/*      tm_snmp_log_msg0("RETURNING WRONG ENGINE ID\n");*/

        return WRONG_ENGINE_ID;
    }
    else
        return tfCheckUuEntry (
            TM_SNMP_UU_ENTRY_USERNAME_FLAG, v3_packet, a_prot);
}

/************************************************************
*
* FUNCTION: tfCheckV3Auth
*
* PURPOSE
*  Verify the msgAuthenticationParameters field
*
* PARAMETERS:
*  auth_par_ptr(IN)
*    pointer to msgAuthenticationParameters
*  startData(IN)
*    pointer to start of SNMPv3 message
*  startLength(IN)
*    length of SNMPv3 message
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  a_prot(IN)
*    MD5 or SHA1
*
* RETURNS
*  0 on success, WRONG_DIGEST on failure
*
*************************************************************/
static int
tfCheckV3Auth (unsigned long auth_par_ptr, unsigned char *startData,
               int startLength, struct tsSnmpV3Packet *v3_packet, int a_prot)
{
/****
    unsigned char macbuf[TM_SNMP_HMACMD5_DIGEST_LEN];
****/
    unsigned char *macbuf;
    int maclen = TM_SNMP_HMACMD5_DIGEST_LEN;

    macbuf = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_HMACMD5_DIGEST_LEN * sizeof(char));
    if(!macbuf)
        return -1;
    tm_snmp_memset ((char *) macbuf, 0, TM_SNMP_HMACMD5_DIGEST_LEN);
    tm_snmp_memset ((char *) auth_par_ptr, 0,
                 v3_packet->sv3pSecurityParams.suspMsgAuthParsLen);
    if (!a_prot)
    {
        tm_snmp_free(macbuf);
        return 0;
    }


tm_snmp_log_msg4("KEYED HASH = %x %x %x %x",
((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5[0],
((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5[1],
((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5[2],
((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpKeyedHashMd5[3]);

    if (a_prot == TM_SNMP_MD5_PROTOCOL)
        if (tfMDsign (startData, startLength, macbuf,
                    TM_SNMP_HMACMD5_DIGEST_LEN,
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                      snmpInitSecurity.snmpKeyedHashMd5,
                    TM_SNMP_HMACMD5_PROPER_LEN))
        {
            tm_snmp_log_msg0 ("tfMDsign on parsing failed\n");
            tm_snmp_free(macbuf);
            return -1;
        }

/****
{
int s, xlength = HMACMD5_DIGEST_LENGTH;
tm_snmp_log_msg2("auth pars len = %d, HMACMD5_DIGEST_LENGTH = %d\n",
(v3_packet->sv3pSecurityParams.suspMsgAuthParsLen),
xlength );
for(s = 0; s < v3_packet->sv3pSecurityParams.suspMsgAuthParsLen; s++)
tm_snmp_log_msg1("%02x ",
(v3_packet->sv3pSecurityParams.suspMsgAuthPars[s]));
tm_snmp_log_msg0("\n");
for(s = 0; s < HMACMD5_DIGEST_LENGTH; s++)
tm_snmp_log_msg1("%02x ", macbuf[s]);
tm_snmp_log_msg0("\n");
for(s = 0; s < 16; s++)
tm_snmp_log_msg1("%02x",
(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->initSecurity.keyed_hash_md5[s]));
tm_snmp_log_msg0(" - keyed hash\n");
}
****/
    if (v3_packet->sv3pSecurityParams.suspMsgAuthParsLen
        != TM_SNMP_HMACMD5_DIGEST_LEN
        || tm_snmp_memcmp ((char *) macbuf,
                           (char *) v3_packet->
                           sv3pSecurityParams.suspMsgAuthPars,
                           TM_SNMP_HMACMD5_DIGEST_LEN))
    {
/**************************************LGG052002
tm_snmp_log_msg0("FIRST FAILED, CHECKING SECOND");

        if (tfMDsign (startData, startLength, macbuf, TM_SNMP_HMACMD5_DIGEST_LEN,
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpInitSecurity.snmpExtraKeyedHashMd5,
                    TM_SNMP_HMACMD5_PROPER_LEN))
        {
            tm_snmp_log_msg0 ("tfMDsign on parsing failed\n");
            tm_snmp_free(macbuf);
            return -1;
        }
        if (v3_packet->sv3pSecurityParams.suspMsgAuthParsLen != TM_SNMP_HMACMD5_DIGEST_LEN
            || tm_snmp_memcmp ((char *) macbuf, (char *) v3_packet-> sv3pSecurityParams.suspMsgAuthPars,
            TM_SNMP_HMACMD5_DIGEST_LEN))
            {

tm_snmp_log_msg0("SECOND FAILED");
********************LGG052002*****************/



        v3_packet->sv3pSecurityParams.suspMsgAuthParsLen = 0;
        v3_packet->sv3pSecurityParams.suspMsgPrivParsLen = 0;
        v3_packet->sv3pGlobalData.smgdMsgFlags = 0;
        v3_packet->sv3pMsgData.smdContextNameLen = 0;
        tm_snmp_log_msg0 ("wrong digest\n");
        tm_snmp_free(macbuf);
        return WRONG_DIGEST;


/*******************LGG052002*****************
           }
********************LGG052002*****************/
    }
    tm_snmp_free(macbuf);
    return 0;
}

/************************************************************
*
* FUNCTION: tfParseV3Pdu
*
* PURPOSE
*  Parse, verify and decrypt the entire PDU
*
* PARAMETERS:
*  data(IN)
*    pointer to msgID
*  length(IN/OUT)
*    pointer to message length on input, pointer to 
*    number of valid bytes left on output
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  auth_par_ptr(OUT)
*    pointer to msgAuthenticationParameters
*  priv_par_ptr(OUT)
*    pointer to msgPrivacyParameters
*  startData(IN)
*    pointer to start of SNMPv3 message
*  startLength(IN)
*    length of SNMPv3 message
*  wrong_id(OUT)
*    pointer to one of defined usmStats values
*  a_prot(IN)
*    pointer to authentication protocol field(MD5 or SHA1)
*
* RETURNS
*  Pointer to the field following contextName on success, 
*  0 on failure
*
*************************************************************/
unsigned char *
tfParseV3Pdu (unsigned char *data, int *length,
              struct tsSnmpV3Packet *v3_packet, unsigned long *auth_par_ptr,
              unsigned long *priv_par_ptr, unsigned char *startData,
              int startLength, int *wrong_id, int *a_prot)
{
    unsigned char *ret_ptr;
    struct tsMibSnmp *mib_snmp;
    int fixed_length = *length;
 /** added 06/20/02 **/
    int priv_wrong_id = 0;
 /** end added 06/20/02 **/

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

/*****LGG050902*****/
*a_prot = TM_SNMP_MD5_PROTOCOL;
/*****LGG050902*****/

/*    data = */ret_ptr =
        tfParseV3Header (data, length, v3_packet, auth_par_ptr, priv_par_ptr);

    if (!ret_ptr)
    {
/*** IWL 3.0.6.5, 3.0.6.6
        mib_snmp->snmpInASNParseErrs++;
end IWL 3.0.6.5, 3.0.6.6 ***/
        tm_snmp_log_msg0 ("ParseV3Pdu bad parse of v3 header\n");
        return 0;
    }

    if (v3_packet->sv3pGlobalData.smgdMsgMaxSize < 484 ||
        v3_packet->sv3pGlobalData.smgdMsgMaxSize > 2147483647)
    {
        mib_snmp->snmpInASNParseErrs++;
        tm_snmp_log_msg0 ("ParseV3Pdu bad msg max size, INCR\n");
        return 0;
    }
/*** IWL 3.0.9.1 ***
    if(!v3_packet->sv3pMsgData.smdContextEngineIdLen)
    {
        *wrong_id = UNKNOWN_PDU_HDLRS;
        return ret_ptr;
    }
*** end IWL 3.0.9.1 ***/


/*****LGG050902*****
    *a_prot = TM_SNMP_MD5_PROTOCOL;
*****LGG050902*****/

    *wrong_id = tfCheckV3Flags (v3_packet);
    if (*wrong_id)
        return ret_ptr;
/***LGG050902***/
    if (v3_packet->sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_AUTH_FLAG)
    {
        *wrong_id = tfCheckV3Timeliness (v3_packet);
        if (*wrong_id)
 /**          return ret_ptr; **/
 /** 06/20/02 the preceeding line changed to: **/
        {
            if (!(v3_packet->sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG))
                return ret_ptr;
            else
                priv_wrong_id = *wrong_id;
        }
/** end changes 06/20/02 **/
    }
/***LGG050902***/

    *wrong_id = tfCheckV3EngineId (v3_packet, a_prot);
/**
tm_snmp_log_msg2("CHECK ENG ID RET %d, ret ptr @%x\n", *wrong_id, ret_ptr);
**/
    if (*wrong_id)
        return ret_ptr;
    *wrong_id = tfCheckUuEntry (
        TM_SNMP_UU_ENTRY_AUTHPROT_FLAG, v3_packet, a_prot);
    if (*wrong_id)
        return ret_ptr;
    *wrong_id =
        tfCheckV3Auth (*auth_par_ptr, startData, startLength,
                       v3_packet, *a_prot);
    if (*wrong_id == -1)
        return 0;
    if (*wrong_id)
        return ret_ptr;
/******************** commented out for testing ONLY *************/
    *wrong_id = tfCheckUuEntry (
        TM_SNMP_UU_ENTRY_PRIVPROT_FLAG, v3_packet, a_prot);
    if (*wrong_id)
{

        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susDecryptErrs++;


        v3_packet->sv3pMsgData.smdContextNameLen = 0;
tm_snmp_log_msg1("CHECK UU ENTRY with priv returns wrong id %d", *wrong_id);
        return ret_ptr;
}
/****************/
    if (v3_packet->sv3pGlobalData.smgdMsgFlags & TM_SNMP_V3_PRIV_FLAG)
    {
        if (!(ret_ptr = tfDecryptScopedPdu (/*new_ret_ptr*/ret_ptr, v3_packet, wrong_id)))
            return 0;
        if (*wrong_id == WRONG_ENCRYPTION)
            return ret_ptr;
    }
/******************************
{
int s;
for(s = 0; s < 174; s++)
	{
	tm_snmp_log_msg1("%02x ", startData[s]);
	if(!(s % 16))
		tm_snmp_log_msg0("\n");
	}
tm_snmp_log_msg0("\n");
}
**************************/
/*** IWL 3.0.9.1 ***/
    if(!v3_packet->sv3pMsgData.smdContextEngineIdLen)
    {
        *wrong_id = UNKNOWN_PDU_HDLRS;
        return ret_ptr;
    }
/*** end IWL 3.0.9.1 ***/
 /** added 06/20/02 **/
    if(priv_wrong_id)
        *wrong_id = priv_wrong_id;
 /** end added 06/20/02 **/
    return ret_ptr;
}

/************************************************************
*
* FUNCTION: tfEncryptScopedPdu 
*
* PURPOSE
*  Encrypt plaintext PDU
*
* PARAMETERS:
*  end_data(IN)
*    pointer to last PDU byte
*  sh_start(IN)
*    pointer to contextEngineID
*  iv(IN)
*    initialization vector
*  ciphertext(OUT)
*    pointer to Encrypts plaintext PDU
*
* RETURNS
*  Length of encrypted PDU
*
*************************************************************/
int
tfEncryptScopedPdu (unsigned char *end_data, unsigned char *sh_start,
                    unsigned char *iv, unsigned char *ciphertext)
{
    unsigned char pad_block[32];
    unsigned char my_iv[32];

/**
    unsigned char *pad_block;
    unsigned char *my_iv;
**/
    int pad, plast, pad_size;
    des_key_schedule key_sch;
    des_cblock key_struct;

/***
    pad_block = tm_snmp_malloc(32 * sizeof(char));
    if(!pad_block)
        return 0;
    my_iv = tm_snmp_malloc(32 * sizeof(char));
    if(!my_iv)
    {
        tm_snmp_free(pad_block);
        return 0;
    }
***/
    pad_size = TM_SNMP_DES_PROPER_LEN;
    pad = pad_size - ((int) (end_data - sh_start) % pad_size);
    tm_snmp_memset ((char *) pad_block, 0, 32/*sizeof (pad_block)*/);
    plast = (int) (end_data - sh_start) - (pad_size - pad);
    if (pad > 0)
        tm_snmp_bcpy ((char *) pad_block, (char *) sh_start + plast,
                   pad_size - pad);
    tm_snmp_memset ((char *) &pad_block[pad_size - pad], pad, pad);
    tm_snmp_memset ((char *) my_iv, 0, sizeof (my_iv));

    tm_snmp_bcpy ((char *) key_struct,
               (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                  snmpInitSecurity.snmpPrivateKeyedHash,
               sizeof (key_struct));

    (void) tfDesKeySched (&key_struct, key_sch);

    tm_snmp_bcpy ((char *) my_iv, (char *) iv, TM_SNMP_DES_PROPER_LEN);
/* encrypt the data */
    tfDesNcbcEncrypt (sh_start, ciphertext, plast, key_sch,
                      (des_cblock *) & my_iv, DES_ENCRYPT);
/* then encrypt the pad block */
    tfDesNcbcEncrypt (pad_block, ciphertext + plast, pad_size,
                      key_sch, (des_cblock *) & my_iv, DES_ENCRYPT);

/**
    tm_snmp_free(pad_block);
    tm_snmp_free(my_iv);
**/
    return (plast + pad_size);
}

/************************************************************
*
* FUNCTION: tfVerifyContext
*
* PURPOSE
*  Search vacmContextTable and match contextName
*
* PARAMETERS:
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*
* RETURNS
*  SNMP_ERR_NOERROR on success, SNMP_ERR_NOACCESS on failure
*
*************************************************************/
static int
tfVerifyContext (struct tsSnmpV3Packet *v3_packet)
{
    int found = 0;
    struct tsSnmpVacmContextTable *entry;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart;
    while (entry)
    {
        entry = entry->svctNext;
        if (!entry)
            break;
        if (!entry->svctNameLen)
        {
            found = 1;
            break;
        }
        if (!tm_snmp_memcmp
            (entry->svctName, (char *) v3_packet->sv3pMsgData.smdContextName,
             entry->svctNameLen))
        {
            found = 1;
            break;
        }
    }
    if (!found)
        return TM_SNMP_ERR_NOACCESS;
    return TM_SNMP_ERR_NOERROR;
}

/************************************************************
*
* FUNCTION: tfVerifyAccess
*
* PURPOSE
*  Search vacmAccessTable to find access control policy
*
* PARAMETERS:
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  view(OUT)
*    viewName
*  length(OUT)
*    pointer to viewName length
*  group_name(IN)
*    groupName
*  group_name_length(IN)
*    groupName length
*  rw(IN)
*    a flag indicating READ or WRITE
*
* RETURNS
*  SNMP_ERR_NOERROR on success, SNMP_ERR_NOACCESS on failure
*
*************************************************************/
static int
tfVerifyAccess (struct tsSnmpV3Packet *v3_packet, char *view, int *length,
                char *group_name, int group_name_length, int rw)
{
    struct tsSnmpVacmAccessTable *a_entry;

    a_entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart;
    while (a_entry)
    {
        a_entry = a_entry->svatNext;
        if (!a_entry)
            break;
/***
SNMP_LOG("access: group = %s, len = %d, prefix = %s, len = %d, model = %d,
level = %d\n",
a_entry->group_name, a_entry->group_name_length,
a_entry->prefix, a_entry->svatPrefixLen,
a_entry->model, a_entry->level);
SNMP_LOG("match = %d, read name = %s, len = %d, write name = %s, len = %d\n",
a_entry->match,
a_entry->svatReadName, a_entry->svatReadNameLen,
a_entry->svatWriteName, a_entry->svatWriteNameLen);
SNMP_LOG("input: group = %s, len = %d, context = %s, len = %d, model = %d,
flags %x\n",
group_name, group_name_length, v3_packet->sv3pMsgData.smdContextName,
v3_packet->sv3pMsgData.smdContextNameLen,
v3_packet->global_data.msg_security_model,
v3_packet->global_data.msg_flags);
**/
        if (a_entry->svatGroupNameLen != group_name_length)
        {
            tm_snmp_log_msg0 ("group name length wrong\n");
            continue;
        }
        if (tm_snmp_memcmp (
            a_entry->svatGroupName, group_name, group_name_length))
        {
            tm_snmp_log_msg0 ("group name wrong\n");
            continue;
        }
        if (a_entry->svatMatch == 1)
        {
            if (a_entry->svatPrefixLen
                != v3_packet->sv3pMsgData.smdContextNameLen)
            {
                tm_snmp_log_msg0 ("exact match length wrong\n");
                continue;
            }
            if (tm_snmp_memcmp(
                a_entry->svatPrefix,
                (char *) v3_packet->sv3pMsgData.smdContextName,
                a_entry->svatPrefixLen))
            {
                tm_snmp_log_msg0 ("exact match wrong\n");
                continue;
            }
        }
        else
        {
            if (a_entry->svatPrefixLen
                > v3_packet->sv3pMsgData.smdContextNameLen)
            {
                tm_snmp_log_msg0 ("nonexact match length wrong\n");
                continue;
            }
            if (tm_snmp_memcmp(
                a_entry->svatPrefix,
                (char *) v3_packet->sv3pMsgData.smdContextName,
                a_entry->svatPrefixLen))
            {
                tm_snmp_log_msg0 ("nonexact match wrong\n");
                continue;
            }
        }
        if (a_entry->svatModel
            != v3_packet->sv3pGlobalData.smgdMsgSecurityModel)
        {
            tm_snmp_log_msg0 ("model wrong\n");
            continue;
        }
        if (!((a_entry->svatLevel == 1) || 
              (a_entry->svatLevel == 2 && (v3_packet->sv3pGlobalData.smgdMsgFlags & 0x01)) ||
		  (a_entry->svatLevel == 3 && (v3_packet->sv3pGlobalData.smgdMsgFlags & 0x02))))
/**
        if (a_entry->svatLevel
            != (v3_packet->sv3pGlobalData.smgdMsgFlags & 0x03))
**/
        {
            int difference = v3_packet->sv3pGlobalData.smgdMsgFlags & 0x03;
            tm_snmp_log_msg2 ("level wrong: %x vs, %x\n",
                           a_entry->svatLevel,
                           difference );
            continue;
        }
        if (rw == TM_SNMP_READ)
        {
            *length = a_entry->svatReadNameLen;
            tm_snmp_bcpy (
                view, a_entry->svatReadName, a_entry->svatReadNameLen);
        }
        else
        {
            *length = a_entry->svatWriteNameLen;
            tm_snmp_bcpy (
                view, a_entry->svatWriteName, a_entry->svatWriteNameLen);
        }
        break;
    }
    if (!*length)
        return TM_SNMP_ERR_NOACCESS;
    return TM_SNMP_ERR_NOERROR;
}

/************************************************************
*
* FUNCTION: tfVerifyGroup
*
* PURPOSE
*  Search vacmSecurityToGroupTable to find groupName
*
* PARAMETERS:
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  group(OUT)
*    groupName
*  length(OUT)
*    groupName length
*
* RETURNS
*  SNMP_ERR_NOERROR on success, SNMP_ERR_NOACCESS on failure
*
*************************************************************/
static int
tfVerifyGroup (struct tsSnmpV3Packet *v3_packet, char *group, int *length)
{
    struct tsSnmpVacmSec2GroupTable *s2g_entry;

/* s2g_entry = vacm_security2group_entry_start; */
    s2g_entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    while (s2g_entry)
    {
        s2g_entry = s2g_entry->svgtNext;
/*****************
	tm_snmp_log_msg3("entry: model = %d, name = %s, namelen = %d\n",
		        (s2g_entry->model), 
                    (s2g_entry->name), 
                    (s2g_entry->name_length));
	tm_snmp_log_msg3(
    "input: model = %d, name = %s, namelen = %d\n",
    (v3_packet->global_data.msg_security_model),
    (v3_packet->sv3pSecurityParams.suspMsgUserName),
    (v3_packet->sv3pSecurityParams.suspMsgUserName_len));
***********/
        if (!s2g_entry)
            break;
        if (s2g_entry->svgtModel
            != v3_packet->sv3pGlobalData.smgdMsgSecurityModel)
            continue;

        if ((s2g_entry->svgtNameLen !=
             v3_packet->sv3pSecurityParams.suspMsgUserNameLen) ||
            tm_snmp_memcmp (
                (char *) v3_packet->sv3pSecurityParams.suspMsgUserName,
                s2g_entry->svgtName, s2g_entry->svgtNameLen))
            continue;

        *length = s2g_entry->svgtGroupNameLen;
        tm_snmp_bcpy (group, s2g_entry->svgtGroupName, *length);
/*************
	tm_snmp_log_msg2(
    "group = %s, len = %d\n", group,
    length);
************/
        break;
    }
    if (!*length)
        return TM_SNMP_ERR_NOACCESS;
    return TM_SNMP_ERR_NOERROR;
}

/************************************************************
*
* FUNCTION: tfGetVtfCombination
*
* PURPOSE
*  Builds a field combining svvtSubtree and svvtMask 
*
* PARAMETERS:
*  v_entry(IN)
*    pointer to struct tsSnmpVacmViewTreeFamilyTable 
*
* RETURNS
*  None
*
*************************************************************/

static void 
tfGetVtfCombination( struct tsSnmpVacmViewTreeFamilyTable *v_entry)
{
    int s, t;

    if(v_entry->svvtMaskLen == 0)
    {
        for (s = 0; s < v_entry->svvtSubtreeLen; s++)
            v_entry->svvtCombination[s] = v_entry->svvtSubtree[s];
    }
    else
    {
        for (s = 0; s < TM_SNMP_MIN (v_entry->svvtSubtreeLen, v_entry->svvtMaskLen * 8); 
             s++)
        {
            t = s / 8;
            if((v_entry->svvtMask[t] >> (7 - s % 8)) & 1)
                v_entry->svvtCombination[s] = v_entry->svvtSubtree[s];
            else
                v_entry->svvtCombination[s] = -1;
        }
        if(v_entry->svvtSubtreeLen > v_entry->svvtMaskLen * 8)
            for(s = v_entry->svvtMaskLen * 8; s < v_entry->svvtSubtreeLen; s++)
                v_entry->svvtCombination[s] = v_entry->svvtSubtree[s];
    }
}

/************************************************************
*
* FUNCTION: tfVtfIsMatch
*
* PURPOSE
*  Matches a given oid with svvtSubtree
*
* PARAMETERS:
*  v_entry(IN)
*    pointer to struct tsSnmpVacmViewTreeFamilyTable 
*  var_name(IN)
*    variable's OID
*
* RETURNS
*  svvtType on success, 0 on failure
*
*************************************************************/

static int 
tfVtfIsMatch( struct tsSnmpVacmViewTreeFamilyTable *v_entry, oid *var_name)
{
    int l, type;

    for(l = 0; l < v_entry->svvtSubtreeLen ; l++)
    {
        if(v_entry->svvtCombination[l] != (long)var_name[l] && 
           v_entry->svvtCombination[l] != -1)
            return 0;
        else
            type = v_entry->svvtType;
    }
    return type;
}

/************************************************************
*
* FUNCTION: tfVerifySubtree
*
* PURPOSE
*  Search vacmViewTreeFamilyTable to match a view
*
* PARAMETERS:
*  view_name(IN)
*    viewName
*  view_name_length(IN)
*    viewName length
*  var_name(IN)
*    variable's OID
*  var_name_len(IN)
*    OID length
*
* RETURNS
*  SNMP_ERR_NOERROR on success, SNMP_ERR_NOACCESS on failure
*
*************************************************************/
static int
tfVerifySubtree (char *view_name, int view_name_length, oid * var_name,
                 int var_name_len)
{
    struct tsSnmpVacmViewTreeFamilyTable *v_entry;
    int type, i = 0, l;
    long *match_comb;
    int max_len = 0;

    match_comb = (long *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!match_comb)
        return TM_SNMP_ERR_NOACCESS;
    tm_snmp_memset(match_comb, 0, TM_SNMP_MAX_NAME_LEN * sizeof(long));
    v_entry = ((ttSnmpdPtr) 
                tm_context(tvSnmpdPtr))->snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    while (v_entry)
    {
        v_entry = v_entry->svvtNext;
        if (!v_entry)
            break;
        if (view_name_length != v_entry->svvtNameLen)
            continue;
        if (tm_snmp_memcmp (view_name, v_entry->svvtName, view_name_length))
            continue;
        if(var_name_len < v_entry->svvtSubtreeLen)
            continue;
        tfGetVtfCombination(v_entry);

        if(!(type = tfVtfIsMatch(v_entry, var_name)))
            continue;
        i++;
    }
    if(!i)
    {
        tm_snmp_free(match_comb);
        return TM_SNMP_ERR_NOACCESS;
    }
    if (i == 1)
    {
        tm_snmp_free(match_comb);
        return (type == 1) ?  TM_SNMP_ERR_NOERROR : TM_SNMP_ERR_NOACCESS;
    }
    i = 0;
    v_entry = ((ttSnmpdPtr) 
                tm_context(tvSnmpdPtr))->snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    while (v_entry)
    {
        v_entry = v_entry->svvtNext;
        if (!v_entry)
            break;
        if(v_entry->svvtCombination[0] == 0)
            continue;
        if(!(type = tfVtfIsMatch(v_entry, var_name)))
            continue;
        if(v_entry->svvtSubtreeLen >= max_len)
        {
            type = v_entry->svvtType;      
            max_len = v_entry->svvtSubtreeLen ;
            i++;
        }
    }
    if (i == 1)
    {
        tm_snmp_free(match_comb);
        return (type == 1) ?  TM_SNMP_ERR_NOERROR : TM_SNMP_ERR_NOACCESS;
    }
    v_entry = ((ttSnmpdPtr) 
                tm_context(tvSnmpdPtr))->snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    while (v_entry)
    {
        v_entry = v_entry->svvtNext;
        if (!v_entry)
            break;
        if(v_entry->svvtCombination[0] == 0)
            continue;
        if(!(type = tfVtfIsMatch(v_entry, var_name)))
            continue;
        if(v_entry->svvtSubtreeLen < max_len)
        {
            for(l = 0; l < max_len; l++)
                if(v_entry->svvtCombination[l] > match_comb[l])
                {
                    type = v_entry->svvtType;
                    tm_snmp_memcpy(match_comb, v_entry->svvtCombination, 
                                   max_len * sizeof(long));
                    break;
                }
        }
    }
    tm_snmp_free(match_comb);
    return (type == 1) ?  TM_SNMP_ERR_NOERROR : TM_SNMP_ERR_NOACCESS;

#if 0	/** old function */
    int i = 0, s;
    int found_subtree_length = 0;
    oid found_subtree[128];
    int found_type;
    struct collection
    {
        int type;
        oid subtree[128];
        int subtree_length;
    }
    collection[20];             /* No. of rows in viewtreefamilytable */
    struct tsSnmpVacmViewTreeFamilyTable *v_entry;

    tm_snmp_bzero ((char *) collection, 20 * sizeof (struct collection));
/* v_entry = vacm_viewtreefamily_entry_start; */
    v_entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    while (v_entry)
    {
        int comb[8 * 32];
        int t, contained;

        v_entry = v_entry->svvtNext;
        if (!v_entry)
            break;
/***
	tm_snmp_log_msg4("name = %s, len = %d, mask = %x %x, \n",
		(v_entry->name),
        (v_entry->name_length),
		(v_entry->mask[0]),
        (v_entry->mask[1])); 
      tm_snmp_log_msg1("len = %d\n", (v_entry->mask_length));
tm_snmp_log_msg0("subtree = ");
	for(s = 0; s < v_entry->subtree_length; s++)
		tm_snmp_log_msg1(".%d", (v_entry->subtree[s]));
	tm_snmp_log_msg0("\n");
***/
        if (view_name_length != v_entry->svvtNameLen)
        {
            tm_snmp_log_msg0 ("match name length wrong\n");
            v_entry = v_entry->svvtNext;
            continue;
        }
        if (tm_snmp_memcmp (view_name, v_entry->svvtName, view_name_length))
        {
            tm_snmp_log_msg0 ("match name wrong\n");
            v_entry = v_entry->svvtNext;
            continue;
        }

        for (s = 0; s < TM_SNMP_MIN (v_entry->svvtSubtreeLen,
                                  v_entry->svvtMaskLen * 8); s++)
        {
            t = s / 8;
            comb[s] = v_entry->svvtMaskLen == 0 ?
                comb[s] = v_entry->svvtSubtree[s] :
                (((v_entry->svvtMask[t] >> (7 - s % 8)) & 1) ?
                 comb[s] = v_entry->svvtSubtree[s] : -1);
        }
        for (s = TM_SNMP_MIN (
            v_entry->svvtSubtreeLen, v_entry->svvtMaskLen * 8);
             s < v_entry->svvtSubtreeLen; s++)
            comb[s] = v_entry->svvtSubtree[s];
/**
	tm_snmp_log_msg2("var_name_len = %d, s = %d\n",
    var_name_len, s);
**/
        if (var_name_len >= s)
        {
            contained = 1;
            for (t = 0; t < s; t++)
            {
                if (comb[t] == -1)
                    continue;
                if (var_name[t] != (unsigned int)comb[t])
                {
                                /**
				tm_snmp_log_msg1("mismatch at t = %d\n", t);
				**/
                    contained = 0;
                    break;
                }
            }
        }
        else
            contained = 0;

        if (contained && v_entry->svvtType == 2)
            tm_snmp_log_msg0 ("EXCLUDED\n");

        if (contained)
        {
            collection[i].type = v_entry->svvtType;
            collection[i].subtree_length = v_entry->svvtSubtreeLen;
            tm_snmp_bcpy ((char *) collection[i].subtree,
                       (char *) v_entry->svvtSubtree,
                       v_entry->svvtSubtreeLen * sizeof (oid));
            i++;
        }
/**
	tm_snmp_log_msg0("Overlap: ");
	for(s = 0; s < v_entry->subtree_length; s++)
		tm_snmp_log_msg1("%d ", comb[s]);
	tm_snmp_log_msg1("\nContained = %d\n", contained);

	tm_snmp_log_msg0("var name = ");
	for(s = 0; s < var_name_len; s++)
	tm_snmp_log_msg0(".%d", var_name[s]);
	tm_snmp_log_msg0("\n");
**/
    }
    if (!i)
        return TM_SNMP_ERR_NOACCESS;
    for (s = 0; s < i; s++)
    {
        if (collection[i].subtree_length > found_subtree_length)
        {
            found_type = collection[i].type;
            found_subtree_length = collection[i].subtree_length;
            tm_snmp_bcpy (
                (char *) found_subtree, (char *) collection[i].subtree,
                collection[i].subtree_length * 8);
        }
        else if (collection[i].subtree_length == found_subtree_length)
        {
            if (tfCompare (collection[i].subtree, collection[i].subtree_length,
                           found_subtree, found_subtree_length) > 0)
            {
                found_type = collection[i].type;
                tm_snmp_bcpy ((char *) found_subtree,
                           (char *) collection[i].subtree,
                           collection[i].subtree_length * 8);
            }
        }
    }
    if (found_type == 2)
        return TM_SNMP_ERR_NOACCESS;

    return TM_SNMP_ERR_NOERROR;
#endif	/** old function */

}

/************************************************************
*
* FUNCTION: tfInView
*
* PURPOSE
*  Go through vacmContextTable, vacmAccessTable, 
*  vacmSecurityToGroupTable and vacmTreeFamilyTable
*  to find whether var_name is in view
*
* PARAMETERS:
*  v3_packet(IN)
*    pointer to snmpv3_packet struct
*  rw(IN)
*    a flag indicating READ or WRITE
*  var_name(IN)
*    variable's OID
*  var_name_len(IN)
*    OID length
*
* RETURNS
*  SNMP_ERR_NOERROR on success, SNMP_ERR_NOACCESS on failure
*
*************************************************************/
int
tfInView (struct tsSnmpV3Packet *v3_packet, int rw, oid * var_name,
          int var_name_len)
{
/***
    char group_name[32];
***/
    char *group_name;
    int group_name_length = 0;
/**
    char view_name[32];
**/
    char *view_name;
    int view_name_length = 0;

    group_name = (char *)tm_snmp_malloc(32 * sizeof(char));
    if(!group_name)
        return TM_SNMP_ERR_NOACCESS;
    view_name = (char *)tm_snmp_malloc(32 * sizeof(char));
    if(!view_name)
    {
        tm_snmp_free(group_name);
        return TM_SNMP_ERR_NOACCESS;
    }

    if (tfVerifyContext (v3_packet) == TM_SNMP_ERR_NOACCESS)
    {
        tm_snmp_free(group_name);
        tm_snmp_free(view_name);
        return TM_SNMP_ERR_NOACCESS;
    }
    tm_snmp_bzero (group_name, 32);
    if (tfVerifyGroup (v3_packet, group_name, &group_name_length) ==
        TM_SNMP_ERR_NOACCESS)
    {
        tm_snmp_free(group_name);
        tm_snmp_free(view_name);
        return TM_SNMP_ERR_NOACCESS;
    }
/**
tm_snmp_log_msg2("MAIN:group = %s, len = %d\n", group_name, 
              group_name_length);
**/
    tm_snmp_bzero (view_name, 32);
    if (tfVerifyAccess (
        v3_packet, view_name, &view_name_length,
        group_name, group_name_length, rw) == TM_SNMP_ERR_NOACCESS)
    {
        tm_snmp_free(group_name);
        tm_snmp_free(view_name);
        return TM_SNMP_ERR_NOACCESS;
    }
/**
tm_snmp_log_msg2("MAIN:view = %s, len = %d\n", view_name, 
              view_name_length);
**/

    if (tfVerifySubtree (view_name, view_name_length, var_name,
                         var_name_len) == TM_SNMP_ERR_NOACCESS)
    {
        tm_snmp_free(group_name);
        tm_snmp_free(view_name);
        return TM_SNMP_ERR_NOACCESS;
    }
    tm_snmp_free(group_name);
    tm_snmp_free(view_name);
    return TM_SNMP_ERR_NOERROR;
}


/************************************************************
*
* FUNCTION: tfWrongIdProcessing
*
* PURPOSE
*  Build 'wrong id' variable option
*
* PARAMETERS:
*  var_name(IN)
*    variable's OID
*  var_name_len(IN)
*    OID length
*  statType(IN)
*    pointer to variable type 
*  statLen(IN)
*    pointer to variable length
*  out_length(IN)
*    length of varbinds list
*  out_data(IN)
*    pointer to start of varbinds list
*  err(OUT)
*    pointer to SNMP error
*  wrong_id(IN)
*    indicator from usmStats
*
* RETURNS
*  Pointer to the first byte past the end of varbind
*  on success or NULL on failure
*
*************************************************************/
unsigned char *
tfWrongIdProcessing (oid * var_name, int *var_name_len,
                     unsigned char *statType, int *statLen, int *out_length,
                     unsigned char *out_data, int *err, int wrong_id)
{
    unsigned char *statP = 0;
/**
    oid erroid[] = { TM_SNMP_USM_STATS_GROUP, 0, 0 };
**/
    struct tsMibSnmp *mib_snmp;

    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

    *err = 0;
    tm_snmp_bcpy ((char *) var_name, (char *) erroid,
               (TM_SNMP_USM_STATS_GROUP_LEN + 2) * sizeof (oid));
    *var_name_len = TM_SNMP_USM_STATS_GROUP_LEN + 2;
    *statType = TM_SNMP_COUNTER;
    *statLen = sizeof (long);

    switch (wrong_id)
    {
/*** IWL 3.0.9.1 ***/
    case UNKNOWN_PDU_HDLRS:
        tm_snmp_log_msg0("UNKNOWN_PDU_HDLRS\n");
        tm_snmp_bcpy ((char *) var_name, (char *) mpd_group, 
            (TM_SNMP_SNMP_MPD_GROUP_LENGTH  + 2) * sizeof (oid));
        *var_name_len = TM_SNMP_SNMP_MPD_GROUP_LENGTH  + 2;
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpMpdStats.smsUnkPduHandlers++;
        var_name[9] = 3;
        statP = (unsigned char *) 
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpMpdStats.smsUnkPduHandlers;
        break;
/*** end  IWL 3.0.9.1 ***/
    case WRONG_ENGINE_ID:
        tm_snmp_log_msg0 ("WRONG_ENGINE_ID\n");
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnknEngineIds++;
        var_name[9] = 4;
        statP = (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnknEngineIds;
        break;
    case WRONG_USER_NAME:
        tm_snmp_log_msg0 ("WRONG_USER_NAME\n");
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnknUserNames++;
        var_name[9] = 3;
        statP = (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnknUserNames;
        break;
    case WRONG_DIGEST:
        tm_snmp_log_msg0 ("WRONG_DIGEST\n");
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susWrongDigests++;
        var_name[9] = 5;
        statP = (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susWrongDigests;
        break;
    case WRONG_TIMELINESS:
        tm_snmp_log_msg0 ("WRONG_TIMELINESS\n");
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susNotInTimeWin++;
        var_name[9] = 2;
        statP = (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susNotInTimeWin;
        break;
    case WRONG_SECURITY_LEVEL:
        tm_snmp_log_msg0 ("WRONG_SECURITY_LEVEL\n");
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnsuppSecLevels++;
        var_name[9] = 1;
        statP = (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnsuppSecLevels;
        break;
    case WRONG_ENCRYPTION:
        tm_snmp_log_msg0 ("WRONG_ENCRYPTION\n");
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susDecryptErrs++;
        var_name[9] = 6;
        statP = (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susDecryptErrs;
        break;
    default:
        tm_snmp_log_msg0 ("Unknown wrong_id\n");
/********************/
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnsuppSecLevels++;
        var_name[9] = 1;
        statP = (unsigned char *)
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpV3Tables.snmpUsmStats.susUnsuppSecLevels;
        break;
    }

    statP = snmp_build_var_op (out_data, var_name,
                               var_name_len, *statType, *statLen, statP,
                               out_length);
    if (statP == 0)
    {
        mib_snmp->snmpOutTooBigs++;
        *err = TM_SNMP_ERR_TOOBIG;
    }
    return statP;
}

/**********************************************************************/


#endif /***	SNMP_AGENT_V3	***/
