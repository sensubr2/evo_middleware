/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Main agent and trap specific functions 
 * Filename:     trmain.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:22  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

/* ANSI includes */
#include <string.h>

/* General includes */
#include "ucos.h"

/* HDI includes */
#include "type.h"

/* Intermodule includes */
#include "coretask.h"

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
static int tfSnmpMsgProc (int);
static int tfSnmpBuild (
    char *, int, struct tsSnmpPdu *, unsigned char *, int *);

#ifdef TM_TRECK_OS
static void
tfSnmpdSignal (int sd, int flags);
#endif	


/* static const tables */

/* macro definitions */

/************************************************************
*
* FUNCTION: tfSnmpdSignal 
*
* PURPOSE
*  callback function for the non-blocking mode
*
* PARAMETERS:
*  sd(IN)
*    socket descriptor
*  flags(IN)
*    TM_CB_RECV | TM_CB_SOCKET_ERROR
*
* RETURNS
*  None
*
*************************************************************/
#ifdef TM_TRECK_OS
static void
tfSnmpdSignal (int sd, int flags)
{
    int errorCode;

    if (flags == TM_CB_SOCKET_ERROR)
        errorCode = tfGetSocketError (sd);
    else
        errorCode = tfSnmpMsgProc (sd);
}
#endif /* TRECK_OS */

/************************************************************
*
* FUNCTION: tfSnmpdMain
*
* PURPOSE
*  initialize the agent, issues Coldstart traps, enter 'select' 
*  loop and stay there indefinitely
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

#ifdef TM_TRECK_OS
int
tfSnmpdMain (int blockingState, unsigned long timerInterval)
#else
int
SNMP_MAIN ()
#endif /* TRECK_OS */
{
    int count;
    sal_fd_set fdset;
    int numfds = 0;
    UBYTE err;


#ifdef TM_TRECK_OS
    int retCode = TM_ENOERROR;
    timerInterval = timerInterval; /* avoid compiler warning */
#endif /* TRECK_OS */

    tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr). exiting.\n");
        return 1;
    }

    /* wait until IP task signals for SNMP task to start */
    OSSemPend(g_snmp_start_sem, 0, &err);
    
    if (blockingState != TM_BLOCKING_OFF)
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
            |= TM_SNMP_STATE_BLOCKING_ON;
    }

/** open snmp_socket, bind, open trap socket, bind,
    get all communities, trap remote port, initialize MIB-II objects,
    set up timer (for sysUptime), initialize .1.3.6.1.6.3 branch tables
    (if TM_SNMP_AGENT_V3 is defined), send coldStart traps - v1 if only
    TM_SNMP_AGENT_V1 is defined, v1 and v2 if also TM_SNMP_AGENT_V2C is
    defined, and all 3 if TM_SNMP_AGENT_V3 is defined
**/
#ifdef TM_TRECK_OS
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket =
        tfAgentInitialize (
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status);
    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket == TM_SOCKET_ERROR)
#endif /* TRECK_OS */
    {
        tm_snmp_log_msg1 (
            "%s: Can't initialize, exiting\n", "tfSnmpdMain");

/* failed to initialize, free the global SNMP Agent vector */
        tfSnmpFreeGlobals();
        return 2;
    }

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
        |= TM_SNMP_STATE_AGENT_RUNNING;

    tm_snmp_log_msg1 (
        "agent_initialize() returned %d\n",
        (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket));
    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status)
    {
        char group_name[7];

        tm_snmp_memset (group_name, 0, 7);
        switch (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpMib2Status)
        {
        case TM_SNMP_NO_MIB2_SYSTEM_GROUP:
            tm_snmp_strcpy (group_name, "system");
            break;
        case TM_SNMP_NO_MIB2_IP_GROUP:
            tm_snmp_strcpy (group_name, "ip");
            break;
        case TM_SNMP_NO_MIB2_ICMP_GROUP:
            tm_snmp_strcpy (group_name, "icmp");
            break;
        case TM_SNMP_NO_MIB2_TCP_GROUP:
            tm_snmp_strcpy (group_name, "tcp");
            break;
        case TM_SNMP_NO_MIB2_UDP_GROUP:
            tm_snmp_strcpy (group_name, "udp");
            break;
        case TM_SNMP_NO_MIB2_SNMP_GROUP:
            tm_snmp_strcpy (group_name, "snmp");
            break;
        case TM_SNMP_NO_MIB2_GROUPS:
        default:
            tm_snmp_strcpy (group_name, "all");
            break;
        }
        tm_snmp_log_msg1 (
            "Group %s is not present. Continue without it\n",
            group_name);
    }
#ifdef TM_TRECK_OS
    if (blockingState == TM_BLOCKING_OFF)
    {
        retCode = tfRegisterSocketCB (
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket,
            tfSnmpdSignal,
            TM_CB_RECV | TM_CB_SOCKET_ERROR);
        if (retCode != TM_ENOERROR)
        {
            retCode = tfGetSocketError (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket);
            tm_snmp_so_close (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket);
            if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[0].stpSocket != TM_SOCKET_ERROR)
            {
                tm_snmp_so_close (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpTrap[0].stpSocket);
            }
        }
        return retCode;
    }
#endif /* TRECK_OS */

    numfds = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket + 1;

    while (1)
    {
#ifdef TM_SNMP_AGENT_V3
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedTime = 0;
#endif /* TM_SNMP_AGENT_V3 */

        sal_fdzero (&fdset);
        sal_fdset (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket, &fdset);
        count = sal_select (numfds, &fdset, 0, 0, 0);

/* check to see if we exited the select because we were shutdown */
        if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpState & TM_SNMP_STATE_AGENT_STOPPING)
        {
            break;
        }

/**
tm_snmp_log_msg1("Packet received. Count = %d\n", count);
**/
        if (count <= 0)
        {
            tm_snmp_log_msg1 ("count = %d", count);
            break;
        }
        if (sal_fdisset(
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket, &fdset))
            tfSnmpMsgProc (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket);
    }

    tm_snmp_log_msg1 ("%s EXITED\n", "tfSnmpdMain");
    
    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
        & TM_SNMP_STATE_AGENT_STOPPING)
    {
/* wait for tfSnmpdStop to complete processing */
        tm_call_lock_wait(
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpdStopLockEntry);
        tm_call_unlock(
            &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpdStopLockEntry);

/* We were shutdown in blocking mode, so free the global SNMP Agent vector */
        tfSnmpFreeGlobals();
    }

    return 0;
}

/************************************************************
*
* FUNCTION: tfSnmpMsgProc 
*
* PURPOSE
*  Receive the packet via recvfrom(), parses it by calling 
*  tfSnmpAgentParse(), and responds by sendto().
*
* PARAMETERS:
*  snmp_socket(IN)
*    socket file descriptor
*
* RETURNS
*  TRUE on success, FALSE on failure
*
*************************************************************/

static int
tfSnmpMsgProc (int socket_info)
{
    char *outbuff, *buf;
    struct sockaddr_in address;
    int out_length;
    int count, n;
    int errorCode;
    int fromlen = sizeof (struct sockaddr);

#ifdef TM_TRECK_OS
    struct sockaddr from;
#endif /* TRECK_OS */
    int flags = 0;

    buf = (char *)tm_snmp_malloc (TM_SNMP_MAX_LEN * sizeof (char));
    if (!buf)
    {
        tm_snmp_log_msg0 ("No memory for receive buffer\n");
        return FALSE;
    }
    tm_snmp_bzero (buf, TM_SNMP_MAX_LEN);

    outbuff = (char *)tm_snmp_malloc (TM_SNMP_MAXDATA * sizeof (char));
    if (!outbuff)
    {
        tm_snmp_log_msg0 ("No memory for send buffer\n");
        tm_snmp_free (buf);
        return FALSE;
    }
    out_length = TM_SNMP_MAXDATA;
    tm_snmp_bzero (outbuff, TM_SNMP_MAXDATA);

    count = tm_snmp_recvfrom (
        socket_info, (char *) buf, TM_SNMP_MAX_LEN, flags, (SAL_PSOCKADDR)&from, &fromlen);
    if (count < 0)
    {
        errorCode = tfGetSocketError(socket_info);
/* CERT case #13 fix */
        if (errorCode == TM_EMSGSIZE)
        {
            tfFlushRecvQ(socket_info);
        }
        tm_snmp_free (buf);
        tm_snmp_free (outbuff);
        return FALSE;
    }
/**
tm_snmp_log_msg1("received length %d\n", count);
{
int m, p;
for(p = 0; p < count/16+1; p++)
	{
	for(m = 0; m < 16; m++)
		{
		if(16*p+m >= count)
			goto fend;
		tm_snmp_log_msg1("%02x ", buf[16*p+m]);
		}
	tm_snmp_log_msg0("\n");
	}
fend:
tm_snmp_log_msg0("\n");
}
**/
    tfSetAddrPort (&address, (struct sockaddr_in *) &from);
/**
tm_snmp_log_msg0("after set addr port\n");
**/

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp.snmpInPkts++;

    if (!tfSnmpAgentParse (
        (unsigned char *) buf, count, (unsigned char *) outbuff, &out_length))
    {
        tm_snmp_free (buf);
        tm_snmp_free (outbuff);
        tm_snmp_log_msg0 ("parse returned 0\n");
        return FALSE;
    }

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp.snmpOutGetResponses++;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp.snmpOutPkts++;
/**
tm_snmp_log_msg1("sending length %d\n", out_length);
{
int m, p;
for(p = 0; p < out_length/16+1; p++)
	{
	for(m = 0; m < 16; m++)
		{
		if(16*p+m >= out_length)
			goto fend;
		tm_snmp_log_msg1("%02x ", outbuff[16*p+m] & 0xff);
		}
	tm_snmp_log_msg0("\n");
	}
fend:
tm_snmp_log_msg0("\n");
}
**/
    if ((n = tm_snmp_sendto (
        socket_info, outbuff, out_length, 0, (SAL_PCSOCKADDR)&address,
        sizeof (address))) < 0)
    {
        tm_snmp_free (buf);
        tm_snmp_free (outbuff);
        tm_snmp_log_msg0 ("can't send");
        return FALSE;
    }

    tm_snmp_free (outbuff);
    tm_snmp_free (buf);
    return TRUE;
}

/************************************************************
*
* FUNCTION: tfSendTrapV1 
*
* PURPOSE
*  Build and send v1 trap
*
* PARAMETERS:
*  trap_p(IN)
*    pointer to trap_parameters struct
*  generic_trap(IN)
*    generic trap number
*  specific_trap(IN)
*    specific trap number
*  varbinds(IN)
*    pointer to trap_var_bind struct
*
* RETURNS
*  0 on success, non-zero on failure
*
*************************************************************/
int
tfSendTrapV1 (
    struct tsSnmpTrapParms *trap_p, int generic_trap, int specific_trap,
    struct tsSnmpTrapVarBind *varbinds)
{
/* #define DEFAULT_ENTERPRISE_LENGTH	8 */
    struct tsSnmpPdu *pdu;
    struct tsSnmpVariableList *vars;
    struct tsSnmpTrapVarBind *next_str;
    unsigned long i;

    if (trap_p->stpSocket < 0)
    {
        tm_snmp_log_msg2 (
            "%s: trap socket = %d\n", 
            "tfSendTrapV1", trap_p->stpSocket);
        return 1;
    }

    pdu = tfSnmpPduCreate (TM_SNMP_TRP_REQ_MSG);
    if (!pdu)
    {
        tm_snmp_log_msg1 ("%s: tfSnmpPduCreate failed.\n", "tfSendTrapV1");
        return -1;
    }

    pdu->spduAgentAddr = trap_p->stpSourceIp;
    pdu->spduEnterprise =
/**
       (oid *) tm_snmp_malloc (DEFAULT_ENTERPRISE_LENGTH * sizeof (oid));
**/
       (oid *) tm_snmp_malloc (trap_p->stpEnterpriseLen * sizeof (oid));
    if (!pdu->spduEnterprise)
    {
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg1 (
            "%s: Can't malloc space for enterprise.\n", "tfSendTrapV1");
        return 1;
    }

    pdu->spduEnterprise[0] = 1L;
    pdu->spduEnterprise[1] = 3L;
    pdu->spduEnterprise[2] = 6L;
    pdu->spduEnterprise[3] = 1L;
    pdu->spduEnterprise[4] = 4L;
    pdu->spduEnterprise[5] = 1L;

/* TM_DEFAULT_ENTERPRISE_NUMBER */
    pdu->spduEnterprise[6] = trap_p->stpEnterpriseNum;

    if(trap_p->stpEnterpriseLen == TM_DEFAULT_ENTERPRISE_LENGTH)
        pdu->spduEnterprise[7] = 1L;
    else
        for(i = 7; i < trap_p->stpEnterpriseLen; i++)
            pdu->spduEnterprise[i] = trap_p->stpEnterprise[i];
    {
        unsigned long g;
        for (g = 0; g < trap_p->stpEnterpriseLen; g++)
            tm_snmp_log_msg1 (".%d", (pdu->spduEnterprise[g]));
        tm_snmp_log_msg0 ("\n");
    }

/* TM_DEFAULT_ENTERPRISE_LENGTH */
    pdu->spduEnterpriseLen = trap_p->stpEnterpriseLen;

    pdu->spduTrapType = generic_trap;
    pdu->spduSpecificType = specific_trap;
    pdu->spduTime = tfGetMibUptime ();
    next_str = varbinds;
    tm_snmp_log_msg1 ("next str = %x\n", next_str);
    while (next_str)
    {
        vars = tfSnmpAddTypedVar (pdu, next_str->stvbObjId,
                                  next_str->stvbOidLen,
                                  (unsigned char) next_str->stvbType,
                                  (ttSnmpValue *) & (next_str->stvbSetting),
                                  next_str->stvbValLen);
        if (!vars)
        {
            tfSnmpFreePdu (pdu);
            tm_snmp_log_msg1 ("%s: add varbind errno\n", "tfSendTrapV1");
            return -1;
        }
        next_str = next_str->next;
    }

    if (tfSnmpSend (trap_p, pdu) == 0)
    {
        tfSnmpFreePdu (pdu);
        tm_snmp_log_msg1 ("%s: error\n", "tfSendTrapV1");
        return 1;
    }

    tfSnmpFreePdu (pdu);
    return 0;
}

/************************************************************
*
* FUNCTION: tfSnmpFreePdu
*
* PURPOSE
*  Free the memory associated with the PDU
*
* PARAMETERS:
*  pdu(IN)
*    pointer to snmp_pdu struct
*
* RETURNS
*  None
*
*************************************************************/
void
tfSnmpFreePdu (struct tsSnmpPdu *pdu)
{
    struct tsSnmpVariableList *vp, *ovp;

    vp = pdu->spduVariables;
    while (vp)
    {
        if (vp->svlName)
        {
            tm_snmp_free ( /*(char *) */ vp->svlName);
        }

        if (vp->svlVal.svlString)
        {
            tm_snmp_free ( /*(char *) */ vp->svlVal.svlString);
        }

        ovp = vp;
        vp = vp->next_variable;

        tm_snmp_free ( /*(char *) */ ovp);
    }

    if (pdu->spduCommand == TM_SNMP_TRP_REQ_MSG && pdu->spduEnterprise)
    {
        tm_snmp_free ( /*(char *) */ pdu->spduEnterprise);
    }

    tm_snmp_free ( /*(char *) */ pdu);
}

/************************************************************
*
* FUNCTION: tfSnmpPduCreate
*
* PURPOSE
*  Generate a PDU of a given type
*
* PARAMETERS:
*  command(IN)
*    PDU type
*
* RETURNS
*  Pointer to snmp_pdu struct on success, NULL on failure
*
*************************************************************/
struct tsSnmpPdu *
tfSnmpPduCreate (int command)
{
    struct tsSnmpPdu *pdu;

    pdu = (struct tsSnmpPdu *) tm_snmp_malloc (sizeof (struct tsSnmpPdu));
    if (!pdu)
    {
        tm_snmp_log_msg1 ("%s: malloc error\n", "tfSnmpPduCreate");
        return NULL;
    }

    tm_snmp_bzero ((char *) pdu, sizeof (struct tsSnmpPdu));
    pdu->spduCommand = command;
    return pdu;
}

/************************************************************
*
* FUNCTION: tfSnmpAddTypedVar 
*
* PURPOSE
*  Add non-null type variable to the varbinds list
*
* PARAMETERS:
*  pdu(IN)
*    pointer to the PDU
*  name(IN)
*    OID of variable
*  name_length(IN)
*    length of OID
*  type(IN)
*    variable type
*  value(IN)
*    pointer to the variable value
*  val_len(IN)
*    variable value length
*
* RETURNS
*  Pointer to variable_list struct on success, NULL on failure
*
*************************************************************/
struct tsSnmpVariableList *
tfSnmpAddTypedVar (
    struct tsSnmpPdu *pdu, oid * name, int name_length,
    unsigned char type, ttSnmpValue * value, unsigned int val_len)
{
    struct tsSnmpVariableList *vars;

    if (pdu->spduVariables == NULL)
    {
        pdu->spduVariables = vars =
            (struct tsSnmpVariableList *)
            tm_snmp_malloc (sizeof (struct tsSnmpVariableList));
        if (!pdu)
        {
            tm_snmp_log_msg1 ("%s: malloc error\n", "tfSnmpAddTypedVar");
            return NULL;
        }
/**
    if(!vars)
	return NULL;
**/
    }

    else
    {
        for (vars = pdu->spduVariables; vars->next_variable;
             vars = vars->next_variable)
            ;

        vars->next_variable = (struct tsSnmpVariableList *)
            tm_snmp_malloc (sizeof (struct tsSnmpVariableList));
        if (!(vars->next_variable))
        {
            tm_snmp_log_msg1 ("%s: malloc error\n", "tfSnmpAddTypedVar");
            return NULL;
        }
/**
    if(!vars->next_variable)
	return NULL;
**/
        vars = vars->next_variable;
    }

    vars->next_variable = NULL;

    vars->svlName = (oid *) tm_snmp_malloc (name_length * sizeof (oid));
    if (!(vars->svlName))
    {
        tm_snmp_log_msg1 ("%s: malloc error\n", "tfSnmpAddTypedVar");
        return NULL;
    }
/**
if(!vars->name)
	return NULL;
**/
    tm_snmp_bcpy (
        (char *) vars->svlName, (char *) name, name_length * sizeof (oid));
    vars->svlNameLen = name_length;
    vars->svlType = type;

    switch (type)
    {
    case ASN_INTEGER:
    case TM_SNMP_COUNTER:
    case TM_SNMP_GAUGE:
    case TM_SNMP_TIMETICKS:
    case TM_SNMP_IPADDRESS:
        vars->svlVal.svlInteger =
            (long *) tm_snmp_malloc (val_len * sizeof (long));
        if (!(vars->svlVal.svlInteger))
        {
            tm_snmp_log_msg1 ("%s: malloc error\n", "tfSnmpAddTypedVar");
            return NULL;
        }
/**
	if(!vars->val.integer)
		return NULL;
**/
        tm_snmp_bcpy (
            (char *) vars->svlVal.svlInteger, (char *) value->integer,
            (int) (val_len * sizeof (long)));

        vars->svlValLen = (int) (val_len * sizeof (long));
        break;

    case ASN_OCTET_STR:
    case TM_SNMP_OPAQUE:
        vars->svlVal.svlString = (unsigned char *) tm_snmp_malloc (
            val_len * sizeof (unsigned char));
        if (!(vars->svlVal.svlString))
        {
            tm_snmp_log_msg1 ("%s: malloc error\n", "tfSnmpAddTypedVar");
            return NULL;
        }
/**
	if(!vars->val.string)
		return NULL;
***/
        tm_snmp_bcpy ((char *) vars->svlVal.svlString, (char *) value->string,
                      (int) (val_len * sizeof (unsigned char)));

        vars->svlValLen = (int) (val_len * sizeof (unsigned char));
        break;

    case ASN_OBJECT_ID:
        vars->svlVal.svlObjid = 
            (oid *) tm_snmp_malloc (val_len * sizeof (oid));
        if (!(vars->svlVal.svlObjid))
        {
            tm_snmp_log_msg1 ("%s: malloc error\n", "tfSnmpAddTypedVar");
            return NULL;
        }
/**
	if(!vars->val.objid)
		return NULL;
**/
        tm_snmp_bcpy ((char *) vars->svlVal.svlObjid, (char *) value->objid,
                      (int) (val_len * sizeof (oid)));

        vars->svlValLen = (int) (val_len /*** * sizeof(oid)***/ );
        break;

    case ASN_NULL:
    default:
        break;
    }
    return vars;
}

/************************************************************
*
* FUNCTION: tfFreeBindings
*
* PURPOSE
*  Free the memory associated with a member of trap_var_bind list
*
* PARAMETERS:
*  pass(IN)
*    pointer to trap_var_bind struct
*
* RETURNS
*  None
*
*************************************************************/

void
tfFreeBindings (struct tsSnmpTrapVarBind *pass)
{
    struct tsSnmpTrapVarBind *next_str;

    if (!pass)
        return;

    next_str = pass;
    while (next_str)
    {
        pass = next_str;
        next_str = next_str->next;

        tm_snmp_free (pass->stvbObjId);

        if (pass->stvbSetting)
        {
            tm_snmp_free (pass->stvbSetting);
        }

        tm_snmp_free (pass);
    }
}

/************************************************************
*
* FUNCTION: tfSnmpSend 
*
* PURPOSE
*  Send the input pdu after calling snmp_build() to create a serialized packet
*
* PARAMETERS:
*  trap_p(IN)
*    pointer to trap_parameters struct
*  pdu(IN)
*    pointer to snmp_pdu struct
*
* RETURNS
*  1 on success, 0 on failure
*
*************************************************************/
int
tfSnmpSend (struct tsSnmpTrapParms *trap_p, struct tsSnmpPdu *pdu)
{
    unsigned char *packet;
    int length = TM_SNMP_MAX_PACKET_LEN;
    struct sockaddr_in iad;
    int n;

    tfSetTrapAddrPort (&iad, trap_p);

    tm_snmp_log_msg2 (
        "SNMP_SEND: to %x:%d\n", (trap_p->stpDestIp),
        (trap_p->stpRemotePort));

    packet = (unsigned char *)
        tm_snmp_malloc (TM_SNMP_MAX_PACKET_LEN * sizeof (char));
    if (!packet)
    {
        tm_snmp_log_msg0 ("Cannot malloc packet for trap\n");
        return 0;
    }
    if (tfSnmpBuild ((char *) trap_p->stpCommunity, trap_p->stpCommunityLen,
                     pdu, packet, &length) < 0)
    {
        tm_snmp_free (packet);
        tm_snmp_log_msg1 ("%s: snmp_build error\n", "tfSnmpSend");
        return 0;
    }

/*******************/
    tm_snmp_log_msg1 ("sending trap, length = %d\n", length);
/*******************
{
int s;
for(s = 0; s < 128; s++)
	{
 	tm_snmp_log_msg1("%02x ", packet[s]);
	if(!((s + 1) % 16))
		tm_snmp_log_msg0("\n");
	}
tm_snmp_log_msg0("\n");
}
*********************/
    if ((n = tm_snmp_sendto (
        trap_p->stpSocket, (char *) packet, length, 0,
        (SAL_PCSOCKADDR) &iad, sizeof (struct sockaddr))) < 0)
    {
        tm_snmp_free (packet);
        return 0;
    }
/*******************
tm_snmp_log_msg2("sent %d, length = %d\n", n,
length);
{
int s;
for(s = 0; s < n; s++)
	{
 	tm_snmp_log_msg1("%02x ", packet[s]);
	if(!((s + 1) % 16))
		tm_snmp_log_msg0("\n");
	}
tm_snmp_log_msg0("\n");
}
*********************/
    tm_snmp_free (packet);
    return 1;
}

/************************************************************
*
* FUNCTION: tfSnmpBuild 
*
* PURPOSE
*  Serializes the ASN PDU into the area pointed to by packet
*
* PARAMETERS:
*  community(IN)
*    community string
*  community_len(IN)
*    community string length
*  pdu(IN)
*    pointer to snmp_pdu struct
*  packet(IN)
*    pointer to the packet start
*  out_length(IN/OUT)
*    maximum packet length on input, actual packet length on output
*
* RETURNS
*  0 on success, -1 on failure
*
*************************************************************/

static int
tfSnmpBuild (
    char *community, int community_len, struct tsSnmpPdu *pdu,
    register unsigned char *packet, int *out_length)
{
/* unsigned char  buf[TM_SNMP_MAX_PACKET_LEN]; */
    unsigned char *buf;
    register unsigned char *cp;
    struct tsSnmpVariableList *vp;
    int length;
    long snmp_version;
    int totallength;

    buf = (unsigned char *)
        tm_snmp_malloc (TM_SNMP_MAX_PACKET_LEN * sizeof (char));
    if (!buf)
    {
        tm_snmp_log_msg1 (
            "Cannot malloc buf for trap in %s\n", "tfSnmpBuild");
        return -1;
    }

    length = *out_length;
    cp = packet;
    for (vp = pdu->spduVariables; vp; vp = vp->next_variable)
    {
        cp = snmp_build_var_op (
            cp, vp->svlName, &vp->svlNameLen,
            vp->svlType, vp->svlValLen,
            (unsigned char *) vp->svlVal.svlString, &length);
        if (cp == NULL)
        {
            tm_snmp_free (buf);
            return -1;
        }
    }

    totallength = (int) (cp - packet);

    tm_snmp_log_msg1 ("totallength = %d\n", totallength);

    length = TM_SNMP_MAX_PACKET_LEN;
    cp = asn_build_header (buf, &length,
                           (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
                           totallength);
    if (cp == NULL)
    {
        tm_snmp_free (buf);
        return -1;
    }

    tm_snmp_bcpy ((char *) cp, (char *) packet, totallength);

    totallength += (int) (cp - buf);
    length = *out_length;

    tm_snmp_log_msg1 ("totallength = %d\n", totallength);


    if (pdu->spduCommand == TM_SNMP_TRP2_REQ_MSG /*!= TRP_REQ_MSG */ )
    {
        snmp_version = TM_SNMP_VERSION_2c;
        /* request id */
/********************************
        cp = asn_build_int (
            packet, &length,
            (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
            (long *) &pdu->spduReqId, sizeof (pdu->spduReqId));
        if (cp == NULL)
        {
            tm_snmp_log_msg1 ("%s: request id\n", "tfSnmpBuild");
            tm_snmp_free (buf);
            return -1;
        }
**********************/
        packet[0] = 0x02;
        packet[1] = 0x01;
        packet[2] = 0x00;
        cp = &packet[3];


        /* error status */
        cp = asn_build_int (
            cp, &length,
            (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
            (long *) &pdu->spduErrStat, sizeof (pdu->spduErrStat));
        if (cp == NULL)
        {
            tm_snmp_log_msg1 ("%s: error status\n", "tfSnmpBuild");
            tm_snmp_free (buf);
            return -1;
        }
        /* error index */
        cp = asn_build_int (
            cp, &length,
            (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
            (long *) &pdu->spduErrIndex, sizeof (pdu->spduErrIndex));
        if (cp == NULL)
        {
            tm_snmp_log_msg1 ("%s: error index\n", "tfSnmpBuild");
            tm_snmp_free (buf);
            return -1;
        }
    }
    else if (pdu->spduCommand == TM_SNMP_TRP_REQ_MSG)
    {
        snmp_version = TM_SNMP_VERSION_1;
        /* this is a trap message */
        /* enterprise */
        cp = asn_build_objid (
            packet, &length,
            (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OBJECT_ID),
            (oid *) pdu->spduEnterprise, pdu->spduEnterpriseLen);
        if (cp == NULL)
        {
            tm_snmp_free (buf);
            return -1;
        }

        /* agent-addr */
        cp = asn_build_string (
            cp, &length,
            (unsigned char) TM_SNMP_IPADDRESS
/*(ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR) */
            ,
            (unsigned char *) &pdu->
            spduAgentAddr /*.sin_addr.s_addr */ ,
            sizeof (pdu->spduAgentAddr /*.sin_addr.s_addr */ ));
        if (cp == NULL)
        {
            tm_snmp_free (buf);
            return -1;
        }

        /* generic trap */
        cp = asn_build_int (
            cp, &length,
            (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
            (long *) &pdu->spduTrapType, sizeof (pdu->spduTrapType));
        if (cp == NULL)
        {
            tm_snmp_free (buf);
            return -1;
        }

        /* specific trap */
        cp = asn_build_int (
            cp, &length,
            (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
            (long *) &pdu->spduSpecificType, sizeof (pdu->spduSpecificType));
        if (cp == NULL)
        {
            tm_snmp_free (buf);
            return -1;
        }

        /* timestamp  */
        cp = asn_build_int (
            cp, &length,
            (unsigned char) TM_SNMP_TIMETICKS
/*(ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER) */ ,
            (long *) &pdu->spduTime, sizeof (pdu->spduTime));
        if (cp == NULL)
        {
            tm_snmp_free (buf);
            return -1;
        }
    }
    else
    {
        /** trap v3 goes here	**/
    }


    if (length < totallength)
    {
        tm_snmp_free (buf);
        return -1;
    }

    tm_snmp_bcpy ((char *) cp, (char *) buf, totallength);
    totallength += (int) (cp - packet);

    length = TM_SNMP_MAX_PACKET_LEN;
    cp = asn_build_header (buf, &length, (unsigned char) pdu->spduCommand,
                           totallength);
    if (cp == NULL)
    {
        tm_snmp_free (buf);
        return -1;
    }

    if (length < totallength)
    {
        tm_snmp_free (buf);
        return -1;
    }

    tm_snmp_bcpy ((char *) cp, (char *) packet, totallength);
    totallength += (int) (cp - buf);

    length = *out_length;
    cp = snmp_auth_build (packet, &length, (unsigned char *) community,
                          &community_len, &snmp_version /*zero */ ,
                          totallength);

    if (cp == NULL)
    {
        tm_snmp_free (buf);
        return -1;
    }
    if ((*out_length - (cp - packet)) < totallength)
    {
        tm_snmp_free (buf);
        return -1;
    }

    tm_snmp_bcpy ((char *) cp, (char *) buf, totallength);
    totallength += (int) (cp - packet);
    *out_length = totallength;
    tm_snmp_free (buf);
    return 0;
}

/**********************************************************/
