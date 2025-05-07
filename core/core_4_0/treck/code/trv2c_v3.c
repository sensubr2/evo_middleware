/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Functions specific to SNMPv2c and SNMPv3
 *
 * Filename: trv2c_v3.c
 * Author: Ed Remmell
 * Date Created:
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:24  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 * Description:
 *
 */ 

/*
 * Include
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

/* local variable definitions */

/* static const tables */

/* macro definitions */

#ifdef TM_SNMP_AGENT_V2C
/****************************************************************************
* FUNCTION: tfSendTrapsV2
*
* PURPOSE: 
*
* PARAMETERS:
*   None
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
int
tfSendTrapsV2 (struct tsSnmpTrapVarBind *varbinds)
{
    int m, n;

/* initialize default values */
    n = -1; /* assume failed */
    
    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock)
        return TM_SNMP_RECORD_LOCKED;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 1;

    for (m = 0; m < TM_SNMP_MAX_NUM_TRAP_SINKS; m++)
    {
        if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[m].stpSocket
            != TM_SOCKET_ERROR)
        {
            n = tfSendTrapV2 (
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[m], varbinds);
            if (n)
            {
                tm_snmp_log_msg3  (
                    "%s: send %d returned %d\n", "tfSendTrapsV2", m, n);
            }
            else
            {
                tm_snmp_log_msg3 (
                    "%s: send %d returned %d\n", "tfSendTrapsV2", m, n);
            }
        }
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 0;
    return n;
}
#endif /* TM_SNMP_AGENT_V2C */

#ifdef TM_SNMP_AGENT_V3
/****************************************************************************
* FUNCTION: tfSendTrapsV3
*
* PURPOSE: 
*
* PARAMETERS:
*   None
*
* RETURNS:
*   Nothing
*
* NOTES:
*
****************************************************************************/
int
tfSendTrapsV3 (struct tsSnmpTrapVarBind *varbinds)
{
    int m, n;

/* initialize to default values */
    n = -1; /* assume failed */
    
    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock)
        return TM_SNMP_RECORD_LOCKED;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 1;

    for (m = 0; m < TM_SNMP_MAX_NUM_TRAP_SINKS; m++)
    {
        if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[m].stpSocket
            != TM_SOCKET_ERROR)
        {
            n = tfSendTrapV3 (
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[m], varbinds);
            if (n)
            {
                tm_snmp_log_msg3 (
                    "%s: send %d returned %d\n", "tfSendTrapsV3", m, n);
            }
            else
            {
                tm_snmp_log_msg3 (
                    "%s: send %d returned %d\n", "tfSendTrapsV3", m, n);
            }
        }
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 0;
    return n;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V2C
/************************************************************
*
* FUNCTION: tfSendTrapV2 
*
* PURPOSE
*  Build and send v2 trap
*
* PARAMETERS:
*  trap_p(IN)
*    pointer to trap_parameters struct
*  varbinds(IN)
*    pointer to trap_var_bind struct
*
* RETURNS
*  0 on success, non-zero on failure
*
*************************************************************/
int
tfSendTrapV2 (
    struct tsSnmpTrapParms *trap_p, struct tsSnmpTrapVarBind *varbinds)
{
    struct tsSnmpPdu *pdu;
    struct tsSnmpVariableList *vars;
    struct tsSnmpTrapVarBind *next_str;

    if (trap_p->stpSocket < 0)
        return 1;

    pdu = tfSnmpPduCreate (TM_SNMP_TRP2_REQ_MSG);
    if (!pdu)
    {
        tm_snmp_log_msg1 ("%s: tfSnmpPduCreate failed.\n", "tfSendTrapV2");
        return (-1);
    }
    pdu->spduReqId = 0;
    pdu->spduErrStat = 0;
    pdu->spduErrIndex = 0;
    next_str = varbinds;
    while (next_str)
    {
        vars = tfSnmpAddTypedVar (
            pdu, next_str->stvbObjId, next_str->stvbOidLen,
            (unsigned char) next_str->stvbType,
            (ttSnmpValue *) & (next_str->stvbSetting), next_str->stvbValLen);
        if (!vars)
        {
            tfSnmpFreePdu (pdu);
            tm_snmp_log_msg1 ("%s: add varbind errno\n", "tfSendTrapV2");
            return (-1);
        }
        next_str = next_str->next;
    }

    if (tfSnmpSend (trap_p, pdu) == 0)
    {
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg1 ("%s: error\n", "tfSendTrapV2");
        return 1;
    }
    tfSnmpFreePdu (pdu);
    return 0;
}
#endif /* TM_SNMP_AGENT_V2C */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfSendTrapV3 
*
* PURPOSE
*  Build and send v3 trap
*
* PARAMETERS:
*  trap_p(IN)
*    pointer to trap_parameters struct
*  varbinds(IN)
*    pointer to trap_var_bind struct
*
* RETURNS
*  0 on success, non-zero on failure
*
*************************************************************/
int
tfSendTrapV3 (
    struct tsSnmpTrapParms *trap_p, struct tsSnmpTrapVarBind *varbinds)
{
#define DEFAULT_TRAP_USER_NAME	"ELMIC"
#define DEFAULT_TRAP_CONTEXT	"ELMIC CONTEXT"

    unsigned char *packet;
    int out_length = TM_SNMP_MAX_PACKET_LEN;
    unsigned char *cp;
    unsigned char *out_data;
    int remaining;
    long version = 3;
    long trap_msg_id = 0;
    long trap_sec_model = 3;
    unsigned char trap_msg_flags = 0;
    long trap_msg_max_size = TM_SNMP_MAX_LEN;
    unsigned char *global_hdr_e;
    unsigned char *global_hdr1;
    unsigned char *p1, *p2, *p3, *p4, *p5, *p6;
    int engine_id_len = TM_SNMP_ENGINEID_LEN;
    char *trap_user_name;
    int trap_user_name_len;
    unsigned char trap_auth_pars[] = { 0 };
    unsigned char trap_priv_pars[] = { 0 };
    char *context_name;
    int context_name_len;

    struct tsSnmpPdu *pdu;
    struct tsSnmpVariableList *vars;
    struct tsSnmpTrapVarBind *next_str;
    struct tsSnmpVariableList *vp;
    struct sockaddr_in iad;

    trap_user_name = (char *)
        tm_snmp_malloc (TM_SNMP_MSG_USERNAME_LEN * sizeof (char));
    if (!trap_user_name)
    {
        tm_snmp_log_msg0 ("Cannot malloc v3 trap user name\n");
        trap_user_name_len = 0;
    }
    else
    {
        tm_snmp_strcpy (trap_user_name, DEFAULT_TRAP_USER_NAME);
        trap_user_name_len = tm_snmp_strlen (trap_user_name);
    }

    context_name = (char *)tm_snmp_malloc (
        TM_SNMP_MSG_CONTEXTNAME_LEN * sizeof (char));
    if (!context_name)
    {
        tm_snmp_log_msg0 ("Cannot malloc v3 trap context name\n");
        context_name_len = 0;
    }
    else
    {
        tm_snmp_strcpy (context_name, DEFAULT_TRAP_CONTEXT);
        context_name_len = tm_snmp_strlen (context_name);
    }

    packet = (unsigned char *)
        tm_snmp_malloc (TM_SNMP_MAX_PACKET_LEN * sizeof (char));
    if (!packet)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_log_msg0 ("Cannot malloc v3 trap buffer\n");
        return 1;
    }
    out_data = packet;

    if (!(pdu = (struct tsSnmpPdu *) tm_snmp_malloc (
        sizeof (struct tsSnmpPdu))))
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tm_snmp_log_msg1 ("%s: malloc error\n", "tfSendTrapV3");
        return 1;
    }

    tm_snmp_bzero ((char *) pdu, sizeof (struct tsSnmpPdu));
    pdu->spduCommand = TM_SNMP_TRP2_REQ_MSG;
/***
if(!pdu)
	{
	if(trap_user_name)
		snmp_free(trap_user_name);
	if(context_name)
		snmp_free(context_name);
	snmp_free(packet);
	tm_snmp_log_msg1("%s: tfSnmpPduCreate failed.\n", "tfSendTrapV3");
	return(-1);
    	}
***/
    pdu->spduReqId = 0;
    pdu->spduErrStat = 0;
    pdu->spduErrIndex = 0;
    next_str = varbinds;
    while (next_str)
    {
        vars = tfSnmpAddTypedVar (pdu, next_str->stvbObjId,
                                  next_str->stvbOidLen,
                                  (unsigned char) next_str->stvbType,
                                  (ttSnmpValue *) & (next_str->stvbSetting),
                                  next_str->stvbValLen);
        if (!vars)
        {
            if (trap_user_name)
                tm_snmp_free (trap_user_name);
            if (context_name)
                tm_snmp_free (context_name);
            tm_snmp_free (packet);
            tfSnmpFreePdu (pdu);
            tm_snmp_log_msg1 ("%s: add varbind errno\n", "tfSendTrapV3");
            return -1;
        }
        next_str = next_str->next;
    }
    tfSetTrapAddrPort (&iad, trap_p);

    tm_snmp_log_msg0 ("after pdu before v3\n");

    cp = asn_build_sequence (out_data, &out_length,
                             (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
                             0);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 trap sequence build error\n");
        return 1;
    }
    global_hdr_e = cp;

    remaining = (int) (cp - out_data);
    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        &version, sizeof (long));
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 trap version build error\n");
        return 1;
    }
    global_hdr1 = cp;
    cp = asn_build_sequence (cp, &out_length,
                             (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
                             0);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 trap global data hdr build error\n");
        return 1;
    }
    p1 = cp;

    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        &trap_msg_id, sizeof (long));
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 msg id build error\n");
        return 1;
    }
    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        &trap_msg_max_size, sizeof (long));
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 msg maxsize build error\n");
        return 1;
    }
    cp = asn_build_string (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        &trap_msg_flags, sizeof (unsigned char));
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 msg flags build error\n");
        return 1;
    }
    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        &trap_sec_model, sizeof (long));
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 msg sec model build error\n");
        return 1;
    }
    if (!asn_build_sequence (
        global_hdr1, &out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), (int) (cp - p1)))
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 globalHdr build error\n");
        return 1;
    }

    p1 = cp;
    cp = asn_build_header (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR), 0);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 sec hdr build error\n");
        return 1;
    }
    p2 = cp;
    cp = asn_build_sequence (
        cp, &out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), 0);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 sec hdr seq build error\n");
        return 1;
    }
    p3 = cp;
    cp = asn_build_string (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedId, engine_id_len);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 auth engine id build error\n");
        return 1;
    }
    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        (long *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedBoots,
        sizeof (long));
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 auth engine boots build error\n");
        return 1;
    }
    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        (long *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedTime,
        sizeof (long));
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 auth engine time build error\n");
        return 1;
    }
    cp = asn_build_string (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        (unsigned char *) trap_user_name, trap_user_name_len);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 use name build error\n");
        return 1;
    }
    cp = asn_build_string (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        trap_auth_pars, 0);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 auth pars build error\n");
        return 1;
    }
    cp = asn_build_string (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        trap_priv_pars, 0);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 priv pars build error\n");
        return 1;
    }
    if (!asn_build_header (p1, &out_length,
                           (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE |
                                            ASN_OCTET_STR), (int) (cp - p2)))
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 sec hdr fill error\n");
        return 1;
    }
    if (!asn_build_sequence (p2, &out_length,
                             (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
                             (int) (cp - p3)))
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 sec hdr seq fill error\n");
        return 1;
    }

    p1 = cp;
    cp = asn_build_sequence (cp, &out_length,
                             (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
                             0);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 scoped hdr length build error\n");
        return 1;
    }
    p2 = cp;
    cp = asn_build_string (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedId, engine_id_len);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 scoped engine id build error\n");
        return 1;
    }
    cp = asn_build_string (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        (unsigned char *) context_name, context_name_len);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 scoped contextname id build error\n");
        return 1;
    }

    p3 = cp;
    cp = asn_build_header (
        cp, &out_length, (unsigned char) pdu->spduCommand, 1200);
    if (cp == NULL)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("pdu hdr build error\n");
        return 1;
    }
    p4 = cp;
    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        (long *) &pdu->spduReqId, sizeof (pdu->spduReqId));
    if (cp == NULL)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg1 ("%s: request id\n", "tfSendTrapV3");
        return 1;
    }
    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        (long *) &pdu->spduErrStat, sizeof (pdu->spduErrStat));
    if (cp == NULL)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg1 ("%s: error status\n", "tfSendTrapV3");
        return 1;
    }
    cp = asn_build_int (
        cp, &out_length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        (long *) &pdu->spduErrIndex, sizeof (pdu->spduErrIndex));
    if (cp == NULL)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg1 ("%s: error index\n", "tfSendTrapV3");
        return 1;
    }
    p5 = cp;
    cp = asn_build_sequence (
        cp, &out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), 0);
    if (!cp)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg0 ("V3 scoped hdr length build error\n");
        return 1;
    }
    p6 = cp;
    for (vp = pdu->spduVariables; vp; vp = vp->next_variable)
    {
        cp = snmp_build_var_op (
            cp, vp->svlName, &vp->svlNameLen,
            vp->svlType, vp->svlValLen,
            (unsigned char *) vp->svlVal.svlString, &out_length);
        if (cp == NULL)
        {
            if (trap_user_name)
                tm_snmp_free (trap_user_name);
            if (context_name)
                tm_snmp_free (context_name);
            tm_snmp_free (packet);
            tfSnmpFreePdu (pdu);
            return -1;
        }
    }
/***********
tm_snmp_log_msg1("len = %x\n", (cp - p4));
************/
    *(p6 - 1) = cp - p6;
    *(p6 - 2) = 0;

    *(p4 - 1) = cp - p4;
    *(p4 - 2) = 0;

    *(p2 - 1) = cp - p2;
    *(p2 - 2) = 0;

    *(global_hdr_e - 1) = cp - global_hdr_e;
    *(global_hdr_e - 2) = 0;

    tm_snmp_log_msg1 ("out_length = %x\n", out_length);
    {
    unsigned long difference = cp - out_data;
    tm_snmp_log_msg1 ("cp - out_data = %x\n", difference);
    }
/**********************
{
int m, p;
int count = cp - out_data;
tm_snmp_log_msg1("MAIN: length = %d\n", cp - out_data);
for(p = 0; p < count/16+1; p++)
	{
	for(m = 0; m < 16; m++)
		{
		if(16*p+m > count)
			goto fend;
		tm_snmp_log_msg1("%02x ", out_data[16*p+m]);
		}
	tm_snmp_log_msg0("\n");
	}
fend:
tm_snmp_log_msg0("\n");
}
**********************/
    if (tm_snmp_sendto
        (trap_p->stpSocket, (char *) out_data, (int) (cp - out_data), 0,
         (struct sockaddr *) &iad, sizeof (struct sockaddr)) < 0)
    {
        if (trap_user_name)
            tm_snmp_free (trap_user_name);
        if (context_name)
            tm_snmp_free (context_name);
        tm_snmp_free (packet);
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg1 ("%s: sendto error\n", "tfSendTrapV3");
        return 1;
    }
    tm_snmp_log_msg0 ("Trap V3 Packet sent\n");
    if (trap_user_name)
        tm_snmp_free (trap_user_name);
    if (context_name)
        tm_snmp_free (context_name);
    tm_snmp_free (packet);
    tfSnmpFreePdu (pdu);
    return 0;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V2C
/************************************************************
*
* FUNCTION: tfBulkVarOpList
*
* PURPOSE
*  Bulk_var_op_list goes through the list of variables and retrieves each one,
*  placing its value in the output packet.  In the case of a set request,
*  if action is RESERVE, the value is just checked for correct type and
*  value, and resources may need to be reserved.  If the action is COMMIT,
*  the variable is set.  If the action is FREE, an error was discovered
*  somewhere in the previous RESERVE pass, so any reserved resources
*  should be FREE'd.
*  If any error occurs, an error code is returned.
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
*  non_repeaters(IN)
*    non-repeaters PDU field
*  max_repetitions(IN)
*    max-repetitions PDU field
*  index(OUT)
*    pointer to error-index
*  pi(OUT)
*    pointer to input PDU
*  wrong_id(IN)
*    for v3, indicator of failure to pass msgSecurityParameters
*  v3packet(IN)
*    for v3 agent, pointer to msgGlobalData, otherwise 0.
*
* RETURNS
*  One of #define'd SNMP errors (including SNMP_ERR_NOERROR).
*
*************************************************************/
#ifdef TM_SNMP_AGENT_V3
int
tfBulkVarOpList (
    unsigned char *data, int length,
    unsigned char *out_data, int out_length, int non_repeaters,
    int max_repetitions, long *index, struct tsSnmpPacketInfo *pi,
    int wrong_id, struct tsSnmpV3Packet *v3_packet)
#endif                          /* TM_SNMP_AGENT_V3 */
#ifndef TM_SNMP_AGENT_V3
int
tfBulkVarOpList (
    unsigned char *data, int length,
    unsigned char *out_data, int out_length,
    int non_repeaters, int max_repetitions, long *index,
    struct tsSnmpPacketInfo *pi, int wrong_id,
    unsigned long *v3_packet)
#endif                          /* TM_SNMP_AGENT_V3 */
{
    unsigned char type;
/**
    oid var_name[TM_SNMP_MAX_NAME_LEN];
**/
    oid *var_name;
    int var_name_len, var_val_len;
    unsigned char var_val_type, *var_val, statType;
    unsigned char *statP;
    int statLen;
    unsigned short acl;
    unsigned char is_defaulted;
    unsigned char *headerP, *var_list_start;
    int dummyLen;
    unsigned char *repeaterStart, *out_data_save;
    int repeatCount, repeaterLength, indexStart, out_length_save;
    int full = FALSE;
    int noSuchObject, useful;
    int repeaterIndex, repeaterCount;
    ttSnmpRepeater *rl;

    var_name = (oid *)tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(oid));
    if(!var_name)
        return TM_SNMP_PARSE_ERROR;

    if (non_repeaters < 0)
        non_repeaters = 0;

    max_repetitions = (int) *index;
    if (max_repetitions < 0)
        max_repetitions = 0;

    data = asn_parse_header (data, &length, &type);
    if (data == 0)
    {
        tm_snmp_log_msg0 ("not enough space for varlist");
        tm_snmp_free(var_name);
        return TM_SNMP_PARSE_ERROR;
    }
    if (type != (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR))
    {
        tm_snmp_log_msg0 ("wrong type");
        tm_snmp_free(var_name);
        return TM_SNMP_PARSE_ERROR;
    }
    headerP = out_data;
    out_data = asn_build_sequence (
        out_data, &out_length,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), 0);
    if (out_data == 0)
    {
        tm_snmp_log_msg0 ("not enough space in output packet");
        tm_snmp_free(var_name);
        return TM_SNMP_BUILD_ERROR;
    }
    var_list_start = out_data;

    if (wrong_id)
    {
        tm_snmp_log_msg0 ("BULK jumping\n");
        goto skip_getvar;
    }

    out_length -= 32;           /* slop factor */
    *index = 1;
    while ((int) length > 0 && non_repeaters > 0)
    {
        /* parse the name, value pair */
        var_name_len = TM_SNMP_MAX_NAME_LEN;
        data = snmp_parse_var_op (
            data, var_name, &var_name_len, &var_val_type,
            &var_val_len, (unsigned char **) &var_val, &length);
        if (data == 0)
        {
            tm_snmp_free(var_name);
            return TM_SNMP_PARSE_ERROR;
        }
        /* now attempt to retrieve the variable on the local entity */
        statP = tfGetStatPtr (
            var_name, &var_name_len, &statType, &statLen,
            &acl, &is_defaulted, (int) FALSE,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpWriteMethod,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpCreateMethod,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpDeleteMethod,
            &noSuchObject);

#ifdef TM_SNMP_AGENT_V3
        if (pi->spiVersion == TM_SNMP_VERSION_3)
        {
            if (tfInView (
                v3_packet, TM_SNMP_READ, var_name, var_name_len)
                == TM_SNMP_ERR_NOACCESS)
            {
                tm_snmp_free(var_name);
                return TM_SNMP_ERR_NOACCESS;
            }
        }
#endif /* TM_SNMP_AGENT_V3 */

        if (statP == 0)
            statType = TM_SNMP_ENDOFMIBVIEW;

        /* save out_data so this varbind can be removed if it goes over
           the limit for this packet */

        /* retrieve the value of the variable and place it into the
         * outgoing packet */
        out_data = snmp_build_var_op (
            out_data, var_name, &var_name_len, statType, statLen, statP,
            &out_length);
        if (out_data == 0)
        {
            tm_snmp_free(var_name);
            return TM_SNMP_ERR_TOOBIG;     /* ??? */
        }

        (*index)++;
        non_repeaters--;
    }

    repeaterStart = out_data;
    indexStart = (int) *index;  /* index on input packet */

    repeaterCount = 0;
    rl = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRepeaterList;
    useful = FALSE;
/*while (length > 0)*/
    while (length > 0 && max_repetitions)
    {
        /* parse the name, value pair */
        rl->length = TM_SNMP_MAX_NAME_LEN;
        data = snmp_parse_var_op (
            data, rl->name, &rl->length, &var_val_type, &var_val_len,
            (unsigned char **) &var_val, &length);
        if (data == 0)
        {
            tm_snmp_free(var_name);
            return TM_SNMP_PARSE_ERROR;
        }
        /* now attempt to retrieve the variable on the local entity */
        statP = tfGetStatPtr (
            rl->name, &rl->length, &statType, &statLen, &acl, &is_defaulted,
            (int) FALSE,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpWriteMethod,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpCreateMethod,
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpDeleteMethod,
            &noSuchObject);

#ifdef TM_SNMP_AGENT_V3
        if (pi->spiVersion == TM_SNMP_VERSION_3)
        {
            if (tfInView (
                v3_packet, TM_SNMP_READ, rl->name/*var_name*/, rl->length/*var_name_len*/)
                == TM_SNMP_ERR_NOACCESS)
            {
                tm_snmp_free(var_name);
                return TM_SNMP_ERR_NOACCESS;
            }
        }
#endif /* TM_SNMP_AGENT_V3 */

        if (statP == 0)
            statType = TM_SNMP_ENDOFMIBVIEW;
        else
            useful = TRUE;

        out_data_save = out_data;
        out_length_save = out_length;
        /* retrieve the value of the variable and place it into the
         * outgoing packet */
        out_data = snmp_build_var_op (
            out_data, rl->name, &rl->length, statType, statLen, statP,
            &out_length);
        if (out_data == 0)
        {
            out_data = out_data_save;
            out_length = out_length_save;
            full = TRUE;
        }
        (*index)++;
        repeaterCount++;
        rl++;
    }
    repeaterLength = (int) (out_data - repeaterStart);
    if (!useful)
        full = TRUE;

    for (repeatCount = 1; repeatCount < max_repetitions; repeatCount++)
    {
        data = repeaterStart;
        length = repeaterLength;
        *index = indexStart;
        repeaterStart = out_data;
        useful = FALSE;
        repeaterIndex = 0;
        rl = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRepeaterList;
        while ((repeaterIndex++ < repeaterCount) > 0 && !full)
        {
            /* parse the name, value pair */
            /* ..and attempt to retrieve the variable on the local entity */
            statP = tfGetStatPtr (
                rl->name, &rl->length, &statType, &statLen, &acl,
                &is_defaulted, (int) FALSE,
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpWriteMethod,
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpCreateMethod,
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpDeleteMethod,
                &noSuchObject);

#ifdef TM_SNMP_AGENT_V3
            if (pi->spiVersion == TM_SNMP_VERSION_3)
            {
                if (tfInView (
                    v3_packet, TM_SNMP_READ, rl->name/*var_name*/, rl->length/*var_name_len*/)
                    == TM_SNMP_ERR_NOACCESS)
                {
                   tm_snmp_free(var_name);
                   return TM_SNMP_ERR_NOACCESS;
                }
            }
#endif /* TM_SNMP_AGENT_V3 */

            if (statP == 0)
                statType = TM_SNMP_ENDOFMIBVIEW;
            else
                useful = TRUE;

            out_data_save = out_data;
            out_length_save = out_length;
            /* retrieve the value of the variable and place it into the
             * Outgoing packet */
            out_data = snmp_build_var_op (
                out_data, rl->name, &rl->length, statType, statLen, statP,
                &out_length);
            if (out_data == 0)
            {
                out_data = out_data_save;
                out_length = out_length_save;
                full = TRUE;
                repeatCount = max_repetitions;
            }
            (*index)++;
            rl++;
        }
        repeaterLength = (int) (out_data - repeaterStart);
        if (!useful)
            full = TRUE;
    }

  skip_getvar:
#ifdef TM_SNMP_AGENT_V3
    if (wrong_id)
    {
        int error;
        out_data = tfWrongIdProcessing (
            var_name, &var_name_len, &statType, &statLen, &out_length,
            out_data, &error, wrong_id);
        if (error)
        {
            tm_snmp_free(var_name);
            return error;
        }
    }
#endif /* TM_SNMP_AGENT_V3 */

    /* save a pointer to the end of the packet */
    pi->spiPacketEnd = out_data;

    /* Now rebuild header with the actual lengths */
    dummyLen = (int) (pi->spiPacketEnd - var_list_start);
    if (asn_build_sequence (
        headerP, &dummyLen,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), dummyLen) == 0)
    {
        tm_snmp_free(var_name);
        return TM_SNMP_ERR_TOOBIG; /* bogus error ???? */
    }
    *index = 0;
    tm_snmp_free(var_name);
    return TM_SNMP_ERR_NOERROR;
}

#endif  /***	 TM_SNMP_AGENT_V2C	***/

/***************** End Of File *****************/
