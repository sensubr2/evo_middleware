/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  SNMP API functions 
 * Filename:     trapi.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:16  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trdefs.h"
#include "trv3def.h"

#ifdef TM_TRECK_OS
#include "trproto.h"
#include "trglobal.h"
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

#include "trregstr.h"
#include "trconcpt.h"
#include "trapi.h"
#include "trintapi.h"

/* constant declarations and enumerations */
#define MAX_STRING_LEN                  256
#define MAX_OBJECTID_LEN                16

/* type definitions */

/* local function prototypes */
static int tfValidateCommunity (int, char *, int *);
static int tfValidateTrapEntry (ttSnmpTrapParms *);

#ifdef TM_SNMP_AGENT_V3
static int tfCompareIndices(unsigned long * , int , unsigned long * , int );
static int tfDeleteAccess(unsigned long * , int );
static int tfDeleteContext(unsigned long * , int );
static int tfDeleteSec2Group(unsigned long * , int );
static int tfDeleteUsm(unsigned long * , int );
static int tfDeleteVtf(unsigned long * , int );
static int tfInsertAccess(ttSnmpVacmAccessTable * , unsigned long * , int );
static int tfInsertContext(ttSnmpVacmContextTable * , unsigned long * , int );
static int tfInsertSec2Group(
    ttSnmpVacmSec2GroupTable * , unsigned long * , int );
static int tfInsertUsm(ttSnmpUsmUserTable * , unsigned long * , int );
static int tfInsertVtf(
    ttSnmpVacmViewTreeFamilyTable * , unsigned long * , int );
static int tfGetAccessIndex(ttSnmpVacmAccessTable * , unsigned long * );
static int tfGetContextIndex(ttSnmpVacmContextTable * , unsigned long * );
static int tfGetSec2GroupIndex(ttSnmpVacmSec2GroupTable * , unsigned long * );
static int tfGetUsmIndex(ttSnmpUsmUserTable * , unsigned long * );
static int tfGetVtfIndex(ttSnmpVacmViewTreeFamilyTable* , unsigned long * );
static int tfValidateAccess(ttSnmpVacmAccessTable * );
static int tfValidateContext(ttSnmpVacmContextTable * );
static int tfValidateS2g(ttSnmpVacmSec2GroupTable *x);
static int tfValidateUsm(ttSnmpUsmUserTable * );
static int tfValidateVtf(ttSnmpVacmViewTreeFamilyTable * );
#endif /* TM_SNMP_AGENT_V3 */

/* static const tables */

/* macro definitions */

/************************************************************
*
* FUNCTION: tfSnmpStop
*
* PURPOSE
*   This function is called to close the SNMP sockets and kill the 
*   SNMP Agent. tfSnmpdStop does the reverse of tfSnmpdMain, i.e.
*   any memory that was allocated for the SNMP Agent during
*   initialization is now freed.
*
* PARAMETERS:
*  None
*
* RETURNS:
*   TM_SNMPAPI_NOERROR:
*       Success.
*
*************************************************************/
int tfSnmpdStop (void)
{
    int i;

    if (tm_context(tvSnmpdPtr) != TM_VOID_NULL_PTR)
    {
        if ((((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
             & TM_SNMP_STATE_BLOCKING_ON) != 0)
        {
/* Synchronize with tfSnmpdMain, since closing the SNMP Agent socket causes
   us to exit the tfSnmpdMain select() loop. We want to make sure that
   tfSnmpdMain doesn't call tfSnmpFreeGlobals until tfSnmpdStop has
   completed processing. */
            tm_call_lock_wait(
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpdStopLockEntry);
        }
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
            |= TM_SNMP_STATE_AGENT_STOPPING;
            
        if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket
            != TM_SOCKET_ERROR)
        {
            tm_snmp_so_close (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpSocket);
        }

        for (i = 0; i < TM_SNMP_MAX_NUM_TRAP_SINKS; i++)
        {
            if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpSocket != TM_SOCKET_ERROR)
            {
                tm_snmp_so_close (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpTrap[i].stpSocket);
            }
        }

/* This is somewhat tricky: if the SNMP Agent is running in blocking mode,
   we want to close sockets (which causes tfSnmpdMain to exit), but we
   don't want to free any memory yet. Then, tfSnmpdMain will later make
   the call to deallocate the memory. */
        if ((((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
             & TM_SNMP_STATE_BLOCKING_ON) == 0)
        {
            tfSnmpFreeGlobals();
        }
        else
        {
/* Allow tfSnmpdMain to call tfSnmpFreeGlobals */
            tm_call_unlock(
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpdStopLockEntry);
        }
    }

    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfSnmpFreeGlobals
*
* PURPOSE
*   Free/deallocate the SNMP Agent vector.
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/
void tfSnmpFreeGlobals(void)
{
#ifdef TM_SNMP_AGENT_V3
    struct tsSnmpUsmUserTable *usm1, *usm2;
    struct tsSnmpVacmContextTable *context1, *context2;
    struct tsSnmpVacmSec2GroupTable *sec2group1, *sec2group2;
    struct tsSnmpVacmAccessTable *access1, *access2;
    struct tsSnmpVacmViewTreeFamilyTable *vtf1, *vtf2;
#endif /* TM_SNMP_AGENT_V3 */

    if (tm_context(tvSnmpdPtr) != TM_VOID_NULL_PTR)
    {
#ifndef TM_TRECK_OS
        if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpLogBuffer)
            tm_snmp_free (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpLogBuffer);
#endif /* !TM_TRECK_OS */

#ifdef TM_SNMP_AGENT_V3
        if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
           snmpInitTables.snmpUsmUserEntryStart)
        {
            usm1 = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpInitTables.snmpUsmUserEntryStart;
            while(usm1)
            {
                usm2 = usm1;
                usm1 = usm1->suutNext;
                tm_snmp_free (usm2);
            }
        }

        if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
           snmpInitTables.snmpVacmContextEntryStart)
        {
            context1 =
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpInitTables.snmpVacmContextEntryStart;
            while(context1)
            {
                context2 = context1 ;
                context1 = context1->svctNext;
                tm_snmp_free (context2);
            }
        }

        if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
           snmpInitTables.snmpVacmSec2GroupEntryStart)
        {
            sec2group1 =
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpInitTables.snmpVacmSec2GroupEntryStart;
            while(sec2group1)
            {
                sec2group2 = sec2group1;
                sec2group1 = sec2group1->svgtNext;
                tm_snmp_free (sec2group2);
            }
        }

        if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
           snmpInitTables.snmpVacmAccessEntryStart)
        {
            access1 = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpInitTables.snmpVacmAccessEntryStart;
            while(access1)
            {
                access2 = access1;
                access1 = access1->svatNext;
                tm_snmp_free (access2);
            }
        }

        if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
           snmpInitTables.snmpVacmViewTreeFamilyEntryStart)
        {
            vtf1 = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
            while(vtf1)
            {
                vtf2 = vtf1;
                vtf1 = vtf1->svvtNext;
                tm_snmp_free (vtf2);
            }
        }
#endif                          /* SNMP_AGENT_V3 */

        tm_snmp_free (tm_context(tvSnmpdPtr));
        tm_context(tvSnmpdPtr) = TM_VOID_NULL_PTR;
    }

    return;
}

/************************************************************
*
* FUNCTION: tfSnmpAllocGlobals
*
* PURPOSE
*   Allocate global data structure ttSnmpd required by SNMP
*   Agent initialization (i.e. tfAgentInitialize). Checks first
*   to make sure that allocation hasn't already been done. After
*   allocation, the global data structure is set to all 0's, to
*   indicate that default values are initially used (can be
*   overridden by the user calling the configuration APIs).
*
* PARAMETERS:
*  None
*
* RETURNS
*   NULL if allocation failed, otherwise a pointer to the
*   allocated memory.
*
*************************************************************/
ttVoidPtr tfSnmpAllocGlobals(void)
{
    ttSnmpdPtr snmpdPtr;
    int i;
    
    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        snmpdPtr = (ttSnmpdPtr)tm_snmp_malloc (sizeof (ttSnmpd));
        if (snmpdPtr)
        {
            tm_snmp_memset (snmpdPtr, 0, sizeof (ttSnmpd));

            snmpdPtr->snmpSocket = TM_SOCKET_ERROR;
            for (i = 0; i < TM_SNMP_MAX_NUM_TRAP_SINKS; i++)
            {
                snmpdPtr->snmpTrap[i].stpSocket = TM_SOCKET_ERROR;
            }
        }
    }
    else
    {
        snmpdPtr = (ttSnmpdPtr) tm_context(tvSnmpdPtr);
    }

    return (ttVoidPtr) snmpdPtr;
}

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfModifyAuthPassword 
*
* PURPOSE
*  Modify the authentication password 
*
* PARAMETERS:
*  password(IN)
*    new authentication password 
*
* RETURNS:
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_PASSWORD_TOOLONG:
*       Failure, password is too long
*   TM_PASSWORD_NOT_PRINTABLE:
*       Failure, password contains unprintable characters
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*   TM_AGENT_RUNNING:
*       Failure, agent is already running.
*
*************************************************************/
int
tfModifyAuthPassword (char *password)
{
    int i;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
       & TM_SNMP_STATE_AGENT_RUNNING)
        return TM_AGENT_RUNNING;

    if (tm_snmp_strlen (password) > TM_SNMP_MAX_USER_AUTH_PSWD_LEN)
        return TM_PASSWORD_TOOLONG;

    for (i = 0; password[i]; i++)
        if (!tm_snmp_isprint (password[i]))
            return TM_PASSWORD_NOT_PRINTABLE;

    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfModifyPrivacyPassword 
*
* PURPOSE
*  Modify the privacy password 
*
* PARAMETERS:
*  password(IN)
*    new privacy password 
*
* RETURNS:
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_PASSWORD_TOOLONG:
*       Failure, password is too long
*   TM_PASSWORD_NOT_PRINTABLE:
*       Failure, password contains unprintable characters
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*   TM_AGENT_RUNNING:
*       Failure, agent is already running.
*
*************************************************************/
int
tfModifyPrivacyPassword (char *password)
{
    int i;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
       & TM_SNMP_STATE_AGENT_RUNNING)
        return TM_AGENT_RUNNING;

    if (tm_snmp_strlen (password) > TM_SNMP_MAX_USER_PRIVACY_PSWD_LEN)
        return TM_PASSWORD_TOOLONG;

    for (i = 0; password[i]; i++)
        if (!tm_snmp_isprint (password[i]))
            return TM_PASSWORD_NOT_PRINTABLE;

    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

/************************************************************
*
* FUNCTION: tfSetSnmpPort 
*
* PURPOSE
*  Set up SNMP port
*
* PARAMETERS:
*  port_number(IN)
*    port nuber to set to
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_PORT_TOOLARGE:
*       Failure, portNumber value is larger than 65535.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*   TM_AGENT_RUNNING:
*       Failure, agent is already running.
*
*************************************************************/
int
tfSetSnmpPort (int port_number)
{
    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpState
       & TM_SNMP_STATE_AGENT_RUNNING)
        return TM_AGENT_RUNNING;

    if ((unsigned long)port_number > TM_UL(65535))
        return TM_PORT_TOOLARGE;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpPort = port_number;
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfAddCommunity 
*
* PURPOSE
*  Add a community string to the list of communities
*
* PARAMETERS:
*  which(IN)
*    community flag, either TM_READ_COMMUNITY_FLAG or
*    TM_WRITE_COMMUNITY_FLAG 
*  community(IN)
*    community string
*
* RETURNS:
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, TM_NOMORE_COMMUNITIES, or
*  TM_UNKNOWN_COMMUNITY_FLAG, or TM_COMMUNITY_TOOLONG, or
*  TM_COMMUNITY_NOT_PRINTABLE on failure
*
*************************************************************/
int
tfAddCommunity (int which, char *community)
{
    int i, max;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateCommunity (which, community, &max);
    if (i != TM_SNMPAPI_NOERROR)
        return i;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock)
        return TM_SNMP_RECORD_LOCKED;
    
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 1;

    for (i = 0; i < max; i++)
    {
        if (which == TM_READ_COMMUNITY_FLAG)
        {
            if (!tm_snmp_strlen (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                                 snmpReadCommunities[i]))
            {
                tm_snmp_strcpy (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                                snmpReadCommunities[i], community);
                break;
            }
        }
        else
        {
            if (!tm_snmp_strlen (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                                 snmpWriteCommunities[i]))
            {
                tm_snmp_strcpy (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpWriteCommunities[i], community);
                break;
            }
        }
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 0;
    if (i == max)
        return TM_NOMORE_COMMUNITIES;
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfModifyCommunity 
*
* PURPOSE
*  Modify a community string in the list of communities
*
* PARAMETERS:
*  which(IN)
*    community flag, either TM_READ_COMMUNITY_FLAG or
*    TM_WRITE_COMMUNITY_FLAG 
*  target(IN)
*    existing community string
*  source(IN)
*    new community string
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, TM_NOMORE_COMMUNITIES, or
*  TM_UNKNOWN_COMMUNITY_FLAG, or TM_COMMUNITY_TOOLONG, or
*  TM_COMMUNITY_NOT_PRINTABLE, or TM_RECORD_LOCKED, or
*  TM_RECORD_NOTFOUND on failure
*
*************************************************************/
int
tfModifyCommunity (int which, char *target, char *source)
{
    int i, max;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateCommunity (which, source, &max);
    if (i != TM_SNMPAPI_NOERROR)
        return i;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock)
        return TM_RECORD_LOCKED;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 1;

    for (i = 0; i < max; i++)
    {
        if (which == TM_READ_COMMUNITY_FLAG)
        {
            if (!tm_snmp_strcmp (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpReadCommunities[i],
                target))
            {
                tm_snmp_strcpy (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpReadCommunities[i], source);
                break;
            }
        }
        else
        {
            if (!tm_snmp_strcmp (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpWriteCommunities[i],
                target))
            {
                tm_snmp_strcpy (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpReadCommunities[i], source);
                break;
            }
        }
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 0;
    if (i == max)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfDeleteCommunity 
*
* PURPOSE
*  Delete a community string from the list of communities
*
* PARAMETERS:
*  which(IN)
*    community flag, either TM_READ_COMMUNITY_FLAG or
*    TM_WRITE_COMMUNITY_FLAG 
*  community(IN)
*    existing community string to be deleted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, TM_NOMORE_COMMUNITIES, or
*  TM_UNKNOWN_COMMUNITY_FLAG, or TM_COMMUNITY_TOOLONG, or
*  TM_COMMUNITY_NOT_PRINTABLE, or TM_RECORD_LOCKED, or
*  TM_RECORD_NOTFOUND, or TM_DEFAULT_NOTDELETED on failure
*
*************************************************************/
int
tfDeleteCommunity (int which, char *community)
{
    int i, max;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateCommunity (which, community, &max);
    if (i != TM_SNMPAPI_NOERROR)
        return i;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock)
        return TM_RECORD_LOCKED;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 1;

    for (i = 0; i < max; i++)
    {
        if (which == TM_READ_COMMUNITY_FLAG)
        {
            if (tm_snmp_strcmp (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpReadCommunities[i], community))
                continue;
            if (!i)
                break;
            else
            {
                tm_snmp_memset (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpReadCommunities[i], 0,
                        TM_SNMP_MAX_COMMUNITY_LEN);
                break;
            }
        }
        else
        {
            if (tm_snmp_strcmp (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpWriteCommunities[i], community))
                continue;
            if (!i)
                break;
            else
            {
                tm_snmp_memset (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpWriteCommunities[i], 0,
                        TM_SNMP_MAX_COMMUNITY_LEN);
                break;
            }
        }
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpRecordLock.snmpCommunityLock = 0;
    if (!i)
        return TM_DEFAULT_NOTDELETED;
    if (i == max)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfValidateCommunity 
*
* PURPOSE
*  Validate a community string
*
* PARAMETERS:
*  which(IN)
*    community flag, either TM_READ_COMMUNITY_FLAG or
*    TM_WRITE_COMMUNITY_FLAG 
*  community(IN)
*    community string to be validated
*  max(OUT)
*    pointer to maximum number of community strings of a
*    given type
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, or
*  TM_UNKNOWN_COMMUNITY_FLAG, or TM_COMMUNITY_TOOLONG, or
*  TM_COMMUNITY_NOT_PRINTABLE, on failure
*
*************************************************************/
static int
tfValidateCommunity (int which, char *community, int *max)
{
    int i;

    if (!(which == TM_READ_COMMUNITY_FLAG || which == TM_WRITE_COMMUNITY_FLAG))
        return TM_UNKNOWN_COMMUNITY_FLAG;

    if (tm_snmp_strlen (community) > TM_SNMP_MAX_COMMUNITY_LEN)
        return TM_COMMUNITY_TOOLONG;

    *max =
        (which ==
         TM_READ_COMMUNITY_FLAG ? TM_SNMP_MAX_NUM_READ_COMMUNITIES :
         TM_SNMP_MAX_NUM_WRITE_COMMUNITIES);

    for (i = 0; community[i]; i++)
        if (!tm_snmp_isprint (community[i]))
            return TM_COMMUNITY_NOT_PRINTABLE;

    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfAddTrapEntry 
*
* PURPOSE
*  Add a new trap entry
*
* PARAMETERS:
*  entry(IN)
*    pointer to ttSnmpTrapParms 
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, or TM_RECORD_LOCKED, or
*  TM_NOMORE_TRAPENTRIES, or TM_COMMUNITY_TOOLONG, or
*  TM_COMMUNITY_NOT_PRINTABLE, or TR_PORT_TOOLARGE or
*  TM_EMFILE, or TM_ENOBUFS on failure
*
*************************************************************/
int
tfAddTrapEntry (ttSnmpTrapParms *entry)
{
    int i;
    unsigned int k;
    int                 errorCode;

    tm_trace_func_entry(tfAddTrapEntry);

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");

            tm_trace_func_exit_rc(tfAddTrapEntry, TM_ALLOCATION_ERROR);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateTrapEntry (entry);
    if (i != TM_SNMPAPI_NOERROR)
    {
        tm_trace_func_exit_rc(tfAddTrapEntry, i);
        return i;
    }

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock)
    {
        tm_trace_func_exit_rc(tfAddTrapEntry, TM_RECORD_LOCKED);
        return TM_RECORD_LOCKED;
    }

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 1;

    for (i = 0; i < TM_SNMP_MAX_NUM_TRAP_SINKS; i++)
    {
        if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpTrap[i].stpCommunityLen)
        {
            tm_snmp_strcpy (
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpCommunity, entry->stpCommunity);
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpCommunityLen = entry->stpCommunityLen;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpRemotePort = entry->stpRemotePort;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpDestIp = entry->stpDestIp;
/*    add the code here to socket(0 and bind() */

            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpSourceIp = entry->stpSourceIp;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterpriseNum = entry->stpEnterpriseNum;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterpriseLen = entry->stpEnterpriseLen;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterprise[0] = 1L;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterprise[1] = 3L;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterprise[2] = 6L;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterprise[3] = 1L;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterprise[4] = 4L;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterprise[5] = 1L;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpEnterprise[6] = entry->stpEnterpriseNum;
            for(k = 7; k < entry->stpEnterpriseLen; k++)
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpTrap[i].stpEnterprise[k] = 
                    entry->stpEnterprise[k];
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[i].stpSocket =
                socket(AF_INET, SOCK_DGRAM, 0);
            if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpSocket == TM_SOCKET_ERROR)
            {
                errorCode = tfGetSocketError(TM_SOCKET_ERROR);
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpRecordLock.snmpTrapLock = 0;

                tm_trace_func_exit_rc(tfAddTrapEntry, errorCode);
                return errorCode;
            }
            break;
        }
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 0;
    if (i == TM_SNMP_MAX_NUM_TRAP_SINKS)
    {
        tm_trace_func_exit_rc(tfAddTrapEntry, TM_NOMORE_TRAPENTRIES);
        return TM_NOMORE_TRAPENTRIES;
    }
    tm_trace_func_exit_rc(tfAddTrapEntry, TM_SNMPAPI_NOERROR);
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfModifyTrapEntry 
*
* PURPOSE
*  Modify a new trap entry
*
* PARAMETERS:
*  target(IN)
*    pointer to existing ttSnmpTrapParms 
*  source(IN)
*    pointer to new ttSnmpTrapParms 
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, or TM_RECORD_LOCKED, or
*  or TM_COMMUNITY_TOOLONG, or
*  TM_COMMUNITY_NOT_PRINTABLE, or TR_PORT_TOOLARGE, or
*  TM_RECORD_NOTFOUND on failure
*
*************************************************************/
/* it is conceivable there might be 2 different entries with 2 out of 3 fields
   identical, e.g {ip_1, community, port} and {ip_2, community, port}
*/
int
tfModifyTrapEntry (
    ttSnmpTrapParms *target, ttSnmpTrapParms *source)
{
    int i;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateTrapEntry (source);
    if (i != TM_SNMPAPI_NOERROR)
        return i;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock)
        return TM_RECORD_LOCKED;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 1;

    for (i = 0; i < TM_SNMP_MAX_NUM_TRAP_SINKS; i++)
    {
        if ((target->stpCommunityLen
             != ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
             snmpTrap[i].stpCommunityLen)
            || tm_snmp_strcmp (
                target->stpCommunity,
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpCommunity)
            || (target->stpRemotePort
                != ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpRemotePort)
            || (target->stpDestIp != ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpDestIp))
            continue;
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[i].stpCommunityLen
            = source->stpCommunityLen;
        tm_snmp_strcpy (
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpTrap[i].stpCommunity, source->stpCommunity);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpTrap[i].stpRemotePort = source->stpRemotePort;
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpTrap[i].stpDestIp = source->stpDestIp;
/*    add the code here to socket() and bind() */
        break;
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 0;
    if (i == TM_SNMP_MAX_NUM_TRAP_SINKS)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfDeleteTrapEntry 
*
* PURPOSE
*  Delete a trap entry
*
* PARAMETERS:
*  entry(IN)
*    pointer to ttSnmpTrapParms to be deleted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, or TM_RECORD_LOCKED, or
*  TM_DEFAULT_NOTDELETED, or TM_COMMUNITY_TOOLONG, or
*  TM_COMMUNITY_NOT_PRINTABLE, or TR_PORT_TOOLARGE, or
*  TM_RECORD_NOTFOUND on failure
*
*************************************************************/
int
tfDeleteTrapEntry (ttSnmpTrapParms *entry)
{
    int i;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateTrapEntry (entry);
    if (i != TM_SNMPAPI_NOERROR)
        return i;

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock)
        return TM_RECORD_LOCKED;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 1;

    for (i = 0; i < TM_SNMP_MAX_NUM_TRAP_SINKS; i++)
    {
        if ((entry->stpCommunityLen
             != ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
             snmpTrap[i].stpCommunityLen)
            || tm_snmp_strcmp (
                entry->stpCommunity, ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpCommunity)
            || (entry->stpRemotePort != ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpRemotePort)
            || (entry->stpDestIp != ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[i].stpDestIp))
            continue;
        if (!i)
            break;
        else
        {
            tm_snmp_memset (
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[i],
                0, sizeof (ttSnmpTrapParms));
            break;
        }
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 0;
    if (!i)
        return TM_DEFAULT_NOTDELETED;
    if (i == TM_SNMP_MAX_NUM_TRAP_SINKS)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfValidateTrapEntry 
*
* PURPOSE
*  Validate a trap entry
*
* PARAMETERS:
*  entry(IN)
*    pointer to ttSnmpTrapParms to be validated
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, or TM_COMMUNITY_TOOLONG, or
*  TM_COMMUNITY_NOT_PRINTABLE, or TR_PORT_TOOLARGE on failure
*
*************************************************************/
static int
tfValidateTrapEntry (ttSnmpTrapParms *entry)
{
    int i;

    if (entry->stpCommunityLen > TM_SNMP_MAX_COMMUNITY_LEN)
        return TM_COMMUNITY_TOOLONG;
    for (i = 0; i < entry->stpCommunityLen; i++)
        if (!tm_snmp_isprint (entry->stpCommunity[i]))
            return TM_COMMUNITY_NOT_PRINTABLE;
/**
    if (entry->remote_port > 65535)
        return TR_PORT_TOOLARGE;
**/
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfDisplayTrapEntry 
*
* PURPOSE
*  Display a trap entry
*
* PARAMETERS:
*  entryPtr(IN/OUT)
*   pointer to found ttSnmpTrapParms, memory allocated by the caller
*   and populated by this function.
*  i(IN)
*    index of ttSnmpTrapParms to be dispayed
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, or TM_RECORD_NOTFOUND on failure
*
*************************************************************/
/* this might be called before adding/modifying/deleting an entry */
int
tfDisplayTrapEntry (ttSnmpTrapParms *entryPtr, unsigned int i)
{
    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    if (i >= TM_SNMP_MAX_NUM_TRAP_SINKS)
    {
        return TM_RECORD_NOTFOUND;
    }
        
    if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[i].stpDestIp)
        return TM_RECORD_NOTFOUND;

    if (entryPtr)
    {
        tm_snmp_memcpy (
            entryPtr, &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[i],
            sizeof(ttSnmpTrapParms));
    }

    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfModifySysDescr 
*
* PURPOSE
*  Modify sysDescr object
*
* PARAMETERS:
*  sysDescr(IN)
*    new sysDescr string
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, or TM_SYSDESCR_TOOLONG, or
*  TM_SYSDESCR_NOT_PRINTABLE on failure
*
*************************************************************/
int
tfModifySysDescr (char *sysDescr)
{
    int i;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    if (tm_snmp_strlen (sysDescr) > MAX_STRING_LEN)
        return TM_SYSDESCR_TOOLONG;

    for (i = 0; sysDescr[i]; i++)
        if (!tm_snmp_isprint (sysDescr[i]))
            return TM_SYSDESCR_NOT_PRINTABLE;

    tm_snmp_strcpy (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    mibSystem.sysVersionDescription, sysDescr);

    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfModifySysObjId 
*
* PURPOSE
*  Modify sysObjectID object
*
* PARAMETERS:
*  sysOid(IN)
*    new sysObjectID
*  oidLen(IN)
*    new sysObjectID
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, or TM_SYSOID_TOOLONG on failure
*
*************************************************************/
int
tfModifySysObjId (unsigned long *sysOid, int oidLen)
{
    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    if (oidLen > MAX_OBJECTID_LEN)
        return TM_SYSOID_TOOLONG;
    tm_snmp_memcpy (
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSystem.sysVersionId,
        sysOid, oidLen * sizeof (long));
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSystem.sysVersionIdLen =
        (unsigned char) oidLen;
    return TM_SNMPAPI_NOERROR;
}

/************************************************************
*
* FUNCTION: tfModifySysServices 
*
* PURPOSE
*  Modify sysServices object
*
* PARAMETERS:
*  sysServices(IN)
*    new sysServices
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR on success, or TM_SYSSERVISES_TOOLARGE on failure
*
*************************************************************/
int
tfModifySysServices (unsigned short sysServices)
{
    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    if (sysServices > 127)
        return TM_SYSSERVICES_TOOLARGE;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSystem.sysServices = sysServices;
    return TM_SNMPAPI_NOERROR;
}


#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfCompareIndices 
*
* PURPOSE
*  Lexicographically compare two arrays of indices
*
* PARAMETERS:
*  name1(IN)
*    first index
*  len1(IN)
*    length of first index
*  name2(IN)
*    second index
*  len2(IN)
*    length of second index
*
* RETURNS
*  -1, 0, or 1 if the 1st OID is lexicographically less, equal, 
*  or larger than the 2nd OID
*
*************************************************************/
static int 
tfCompareIndices(
    unsigned long *name1, int len1, unsigned long *name2, int len2)
{
    int len = (len1 < len2) ? len1 : len2;

    while(len-- > 0)
    {
        if(*name1 < *name2)
            return -1;
        if(*name2++ < *name1++)
            return 1;
    }
    return (len1 < len2) ? -1 : (len2 < len1) ? 1 : 0;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfGetContextIndex
*
* PURPOSE
*  Extract table index value from an entry in ttSnmpVacmContextTable
*
* PARAMETERS:
*  entry(IN)
*    pointer to the ttSnmpVacmContextTable entry
*  index(OUT)
*    extracted index value
*
* RETURNS
*  length of the extracted index
*
*************************************************************/
static int 
tfGetContextIndex(ttSnmpVacmContextTable *entry, unsigned long *index)
{
    int i;

    index[0] = entry->svctNameLen;
    for(i = 0; i < entry->svctNameLen; i++)
        index[i + 1] = entry->svctName[i];
    return i + 1;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfGetSec2GroupIndex
*
* PURPOSE
*  Extract table index value from an entry in ttSnmpVacmSec2GroupTable
*
* PARAMETERS:
*  entry(IN)
*    pointer to the ttSnmpVacmSec2GroupTableentry
*  index(OUT)
*    extracted index value
*
* RETURNS
*  length of the extracted index
*
*************************************************************/
static int 
tfGetSec2GroupIndex(ttSnmpVacmSec2GroupTable *entry, unsigned long *index)
{
    int i;

    index[0] = entry->svgtModel;
    index[1] = entry->svgtNameLen;
    for(i = 0; i < entry->svgtNameLen; i++)
        index[i + 2] = entry->svgtName[i];
    return i + 2;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfGetAccessIndex
*
* PURPOSE
*  Extract table index value from an entry in ttSnmpVacmAccessTable
*
* PARAMETERS:
*  entry(IN)
*    pointer to the ttSnmpVacmAccessTable
*  index(OUT)
*    extracted index value
*
* RETURNS
*  length of the extracted index
*
*************************************************************/
static int 
tfGetAccessIndex(ttSnmpVacmAccessTable *entry, unsigned long *index)
{
    int i, k;

    index[0] = entry->svatGroupNameLen;
    for(i = 0; i < entry->svatGroupNameLen; i++)
        index[i + 1] = entry->svatGroupName[i];
    index[i + 1] = entry->svatPrefixLen;
    k = i + 2;
    for(i = 0; i < entry->svatPrefixLen; i++)
        index[i + k] = entry->svatPrefix[i];
    index[i + k] = entry->svatModel;
    index[i + k + 1] = entry->svatLevel;
    return k + i + 2;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfGetVtfIndex
*
* PURPOSE
*  Extract table index value from an entry in ttSnmpVacmViewTreeFamilyTable
*
* PARAMETERS:
*  entry(IN)
*    pointer to the ttSnmpVacmViewTreeFamilyTable
*  index(OUT)
*    extracted index value
*
* RETURNS
*  length of the extracted index
*
*************************************************************/
static int 
tfGetVtfIndex(ttSnmpVacmViewTreeFamilyTable*entry, unsigned long *index)
{
    int i, k;

    index[0] = entry->svvtNameLen;
    for(i = 0; i < entry->svvtNameLen; i++)
        index[i + 1] = entry->svvtName[i];
    index[i + 1] = entry->svvtSubtreeLen / sizeof(unsigned long);
    k = i + 2;
    for(i = 0; i < (int)(entry->svvtSubtreeLen / sizeof(unsigned long)); i++)
        index[i + k] = entry->svvtSubtree[i];
    return k + i;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfGetUsmIndex
*
* PURPOSE
*  Extract table index value from an entry in ttSnmpUsmUserTable
*
* PARAMETERS:
*  entry(IN)
*    pointer to the ttSnmpUsmUserTable entry
*  index(OUT)
*    extracted index value
*
* RETURNS
*  length of the extracted index
*
*************************************************************/
static int 
tfGetUsmIndex(ttSnmpUsmUserTable *entry, unsigned long *index)
{
    int i, k;

    index[0] = entry->suutEngineIdLen;
    for(i = 0; i < entry->suutEngineIdLen; i++)
        index[i + 1] = entry->suutEngineId[i];
    index[i] = entry->suutNameLen;
    k = i + 1;
    for(i = 0; i < entry->suutNameLen; i++)
        index[k + i] = entry->suutName[i];
    return k + i;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDisplayUsmEntry
*
* PURPOSE
*  Displays an entry from linked list of ttSnmpUsmUserTable's
*
* PARAMETERS:
*  entryPtr(IN/OUT)
*   pointer to found ttSnmpUsmUserTable, memory allocated by the caller
*   and populated by this function.
*  i(IN)
*    sequential entry number of the member to be displayed
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*   TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND on failure
*
*************************************************************/
int 
tfDisplayUsmEntry(ttSnmpUsmUserTable *entryPtr, unsigned int i)
{
    unsigned int k = 0;
    ttSnmpUsmUserTable *tentry;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    tentry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart;
    if(!tentry)
        {
        tm_snmp_log_msg0 ("snmpUsmUserEntryStart not found\n");
        return TM_RECORD_NOTFOUND;
        }
    tentry = tentry->suutNext;
    while(tentry)
    {
        if(k == i)
        {
            if (entryPtr)
            {
                tm_snmp_memcpy (
                    entryPtr, tentry, sizeof(ttSnmpUsmUserTable));
            }

            break;
        }
        tentry = tentry->suutNext;
        k++;
    }
    if(!tentry)
        {
        tm_snmp_log_msg1 ("Walked %d entries, snmpUsmUserEntry not found\n", k);
        return TM_RECORD_NOTFOUND;
        }
    else
        return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDisplayContextEntry
*
* PURPOSE
*  Displays an entry from linked list of ttSnmpVacmContextTable's
*
* PARAMETERS:
*  entryPtr(IN/OUT)
*   pointer to found ttSnmpVacmContextTable, memory allocated by the caller
*   and populated by this function.
*  i(IN)
*    sequential entry number of the member to be displayed
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*   TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND on failure
*
*************************************************************/
int 
tfDisplayContextEntry(ttSnmpVacmContextTable *entryPtr, unsigned int i)
{
    unsigned int k = 0;
    ttSnmpVacmContextTable *tentry;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    tentry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart;
    if(!tentry)
        return TM_RECORD_NOTFOUND;
    tentry = tentry->svctNext;
    while(tentry)
    {
        if(k == i)
        {
            if (entryPtr)
            {
                tm_snmp_memcpy (
                    entryPtr, tentry, sizeof(ttSnmpVacmContextTable));
            }

            break;
        }
        tentry = tentry->svctNext;
        k++;
    }
    if(!tentry)
        return TM_RECORD_NOTFOUND;
    else
        return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDisplaySec2GroupEntry
*
* PURPOSE
*  Displays an entry from linked list of ttSnmpVacmSec2GroupTable's
*
* PARAMETERS:
*  entryPtr(IN/OUT)
*   pointer to found ttSnmpVacmSec2GroupTable, memory allocated by the caller
*   and populated by this function.
*  i(IN)
*    sequential entry number of the member to be displayed
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*   TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND on failure
*
*************************************************************/
int 
tfDisplaySec2GroupEntry(ttSnmpVacmSec2GroupTable *entryPtr, unsigned int i)
{
    unsigned int k = 0;
    ttSnmpVacmSec2GroupTable *tentry;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    tentry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    if(!tentry)
        return TM_RECORD_NOTFOUND;
    tentry = tentry->svgtNext;
    while(tentry)
    {
        if(k == i)
        {
            if (entryPtr)
            {
                tm_snmp_memcpy (
                    entryPtr, tentry, sizeof(ttSnmpVacmSec2GroupTable));
            }
            break;
        }
        tentry = tentry->svgtNext;
        k++;
    }
    if(!tentry)
        return TM_RECORD_NOTFOUND;
    else
        return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDisplayAccessEntry
*
* PURPOSE
*  Displays an entry from linked list of ttSnmpVacmAccessTable's
*
* PARAMETERS:
*  entryPtr(IN/OUT)
*   pointer to found ttSnmpVacmAccessTable, memory allocated by the caller
*   and populated by this function.
*  i(IN)
*    sequential entry number of the member to be displayed
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*   TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND on failure
*
*************************************************************/
int 
tfDisplayAccessEntry(ttSnmpVacmAccessTable *entryPtr, unsigned int i)
{
    unsigned int k = 0;
    ttSnmpVacmAccessTable *tentry;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    tentry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart;
    if(!tentry)
        return TM_RECORD_NOTFOUND;
    tentry = tentry->svatNext;
    while(tentry)
    {
        if(k == i)
        {
            if (entryPtr)
            {
                tm_snmp_memcpy (
                    entryPtr, tentry, sizeof(ttSnmpVacmAccessTable));
            }

            break;
        }
        tentry = tentry->svatNext;
        k++;
    }
    if(!tentry)
        return TM_RECORD_NOTFOUND;
    else
        return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: VtfEntry
*
* PURPOSE
*  Displays an entry from linked list of ttSnmpVacmViewTreeFamilyTable's
*
* PARAMETERS:
*  entryPtr(IN/OUT)
*   pointer to found ttSnmpVacmViewTreeFamilyTable, memory allocated by
*   the caller and populated by this function.
*  i(IN)
*    sequential entry number of the member to be displayed
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*   TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND on failure
*
*************************************************************/
int 
tfDisplayVtfEntry(ttSnmpVacmViewTreeFamilyTable *entryPtr, unsigned int i)
{
    unsigned int k = 0;
    ttSnmpVacmViewTreeFamilyTable *tentry;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            return TM_ALLOCATION_ERROR;
        }
    }

    tentry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    if(!tentry)
        return TM_RECORD_NOTFOUND;
    tentry = tentry->svvtNext;
    while(tentry)
    {
        if(k == i)
        {
            if (entryPtr)
            {
                tm_snmp_memcpy (
                    entryPtr, tentry, sizeof(ttSnmpVacmViewTreeFamilyTable));
            }

            break;
        }
        tentry = tentry->svvtNext;
        k++;
    }
    if(!tentry)
        return TM_RECORD_NOTFOUND;
    else
        return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */


#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertUsm
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpUsmUserTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpUsmUserTable entry to be inserted
*  indexn(IN)
*    compound index value of x
*  ln(IN)
*    compound index length
*
* RETURNS
*   TM_SNMPAPI_NOERROR on success, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfInsertUsm(ttSnmpUsmUserTable *x, unsigned long *indexn, int ln)
{
    ttSnmpUsmUserTable *entry, *temp;
    int l, inserted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart;
    if(!entry)
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpUsmUserEntryStart =
            (ttSnmpUsmUserTable *) tm_snmp_malloc (
            sizeof (ttSnmpUsmUserTable));
        if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpUsmUserEntryStart)
        {
            tm_snmp_free(index);
            return TM_ALLOCATION_ERROR;
        }
    }

    if(!entry->suutNext)
        entry->suutNext = x;
    else
    {
        while(entry->suutNext)
        {
            l = tfGetUsmIndex(entry->suutNext, index);

            l = tfCompareIndices(indexn, ln, index, l);
            if(l == 0)
            {
                x->suutNext = entry->suutNext->suutNext;
                tm_snmp_memcpy(entry->suutNext, x, sizeof(ttSnmpUsmUserTable));
                inserted = 1;
                break;
            }
            if(l < 0)
            {
                temp = entry->suutNext;
                entry->suutNext = x;
                x->suutNext = temp;
                inserted = 1;
                break;
            }
            entry = entry->suutNext;
        }
        if(inserted == 0)/* insert at the end */
            entry->suutNext = x;
    }
    tm_snmp_free(index);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertContext
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpVacmContextTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmContextTable entry to be inserted
*  indexn(IN)
*    compound index value of x
*  ln(IN)
*    compound index length
*
* RETURNS
*   TM_SNMPAPI_NOERROR on success, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfInsertContext(ttSnmpVacmContextTable *x, unsigned long *indexn, int ln)
{
    ttSnmpVacmContextTable *entry, *temp;
    int l, inserted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;


    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart;
    if(!entry)
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmContextEntryStart =
            (ttSnmpVacmContextTable *) tm_snmp_malloc (
            sizeof (ttSnmpVacmContextTable));
        if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmContextEntryStart)
        {
            tm_snmp_free(index);
            return TM_ALLOCATION_ERROR;
        }
    }

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart;
    if(!entry->svctNext)
        entry->svctNext = x;
    else
    {
        while(entry->svctNext)
        {
            l = tfGetContextIndex(entry->svctNext, index);

            l = tfCompareIndices(indexn, ln, index, l);
            if(l == 0)
            {
                x->svctNext = entry->svctNext->svctNext;
                tm_snmp_memcpy(
                    entry->svctNext, x, sizeof(ttSnmpVacmContextTable ));
                inserted = 1;
                break;
            }
            if(l < 0)
            {
                temp = entry->svctNext;
                entry->svctNext = x;
                x->svctNext = temp;
                inserted = 1;
                break;
            }
            entry = entry->svctNext;
        }
        if(inserted == 0)/* insert at the end */
            entry->svctNext = x;
    }
    tm_snmp_free(index);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertSec2Group
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpVacmSec2GroupTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmSec2GroupTable entry to be inserted
*  indexn(IN)
*    compound index value of x
*  ln(IN)
*    compound index length
*
* RETURNS
*   TM_SNMPAPI_NOERROR on success, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfInsertSec2Group(ttSnmpVacmSec2GroupTable *x, unsigned long *indexn, int ln)
{
    ttSnmpVacmSec2GroupTable *entry, *temp;
    int l, inserted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    if(!entry)
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmSec2GroupEntryStart=
            (ttSnmpVacmSec2GroupTable *) tm_snmp_malloc (
            sizeof (ttSnmpVacmSec2GroupTable));
        if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmSec2GroupEntryStart)
        {
            tm_snmp_free(index);
            return TM_ALLOCATION_ERROR;
        }
    }

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    if(!entry->svgtNext)
        entry->svgtNext = x;
    else
    {
        while(entry->svgtNext)
        {
            l = tfGetSec2GroupIndex(entry->svgtNext, index);

            l = tfCompareIndices(indexn, ln, index, l);
            if(l == 0)
            {
                x->svgtNext = entry->svgtNext->svgtNext;
                tm_snmp_memcpy(
                    entry->svgtNext, x, sizeof(ttSnmpVacmSec2GroupTable ));
                inserted = 1;
                break;
            }
            if(l < 0)
            {
                temp = entry->svgtNext;
                entry->svgtNext = x;
                x->svgtNext = temp;
                inserted = 1;
                break;
            }
            entry = entry->svgtNext;
        }
        if(inserted == 0)/* insert at the end */
            entry->svgtNext = x;
    }
    tm_snmp_free(index);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertAccess
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpVacmAccessTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmAccessTable entry to be inserted
*  indexn(IN)
*    compound index value of x
*  ln(IN)
*    compound index length
*
* RETURNS
*   TM_SNMPAPI_NOERROR on success, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfInsertAccess(ttSnmpVacmAccessTable *x, unsigned long *indexn, int ln)
{
    ttSnmpVacmAccessTable *entry, *temp;
    int l, inserted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart;
    if(!entry)
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmAccessEntryStart=
            (ttSnmpVacmAccessTable *) tm_snmp_malloc (
            sizeof (ttSnmpVacmAccessTable));
        if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmAccessEntryStart)
        {
            tm_snmp_free(index);
            return TM_ALLOCATION_ERROR;
        }
    }

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart;
    if(!entry->svatNext)
        entry->svatNext = x;
    else
    {
        while(entry->svatNext)
        {
            l = tfGetAccessIndex(entry->svatNext, index);

            l = tfCompareIndices(indexn, ln, index, l);
            if(l == 0)
            {
                x->svatNext = entry->svatNext->svatNext;
                tm_snmp_memcpy(
                    entry->svatNext, x, sizeof(ttSnmpVacmAccessTable ));
                inserted = 1;
                break;
            }
            if(l < 0)
            {
                temp = entry->svatNext;
                entry->svatNext = x;
                x->svatNext = temp;
                inserted = 1;
                break;
            }
            entry = entry->svatNext;
        }
        if(inserted == 0)/* insert at the end */
            entry->svatNext = x;
    }
    tm_snmp_free(index);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertVtf
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpVacmViewTreeFamilyTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmViewTreeFamilyTable entry to be inserted
*  indexn(IN)
*    compound index value of x
*  ln(IN)
*    compound index length
*
* RETURNS
*   TM_SNMPAPI_NOERROR on success, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfInsertVtf(ttSnmpVacmViewTreeFamilyTable *x, unsigned long *indexn, int ln)
{
    ttSnmpVacmViewTreeFamilyTable *entry, *temp;
    int l, inserted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    if(!entry)
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmViewTreeFamilyEntryStart=
            (ttSnmpVacmViewTreeFamilyTable *) tm_snmp_malloc (
            sizeof (ttSnmpVacmViewTreeFamilyTable));
        if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmViewTreeFamilyEntryStart)
        {
            tm_snmp_free(index);
            return TM_ALLOCATION_ERROR;
        }
    }

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    if(!entry->svvtNext)
        entry->svvtNext = x;
    else
    {
        while(entry->svvtNext)
        {
            l = tfGetVtfIndex(entry->svvtNext, index);

            l = tfCompareIndices(indexn, ln, index, l);
            if(l == 0)
            {
                x->svvtNext = entry->svvtNext->svvtNext;
                tm_snmp_memcpy(
                    entry->svvtNext, x, sizeof(ttSnmpVacmViewTreeFamilyTable));
                inserted = 1;
                break;
            }
            if(l < 0)
            {
                temp = entry->svvtNext;
                entry->svvtNext = x;
                x->svvtNext = temp;
                inserted = 1;
                break;
            }
            entry = entry->svvtNext;
        }
        if(inserted == 0)/* insert at the end */
            entry->svvtNext = x;
    }
    tm_snmp_free(index);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteUsm
*
* PURPOSE
*  Deletes the entry from linked list of ttSnmpUsmUserTable's
*
* PARAMETERS:
*  indexn(IN)
*    compound index value of entry to be deletes
*  ln(IN)
*    compound index length
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND if the
*  entry was not found, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfDeleteUsm(unsigned long *indexn, int ln)
{
    ttSnmpUsmUserTable *entry, *temp;
    int l, deleted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart;
    while(entry->suutNext)
    {
        l = tfGetUsmIndex(entry->suutNext, index);

        l = tfCompareIndices(indexn, ln, index, l);
        if(l == 0)
        {
            temp = entry->suutNext;
            entry->suutNext = entry->suutNext->suutNext;
            deleted = 1;
            tm_snmp_free(temp);
            break;
        }
        entry = entry->suutNext;
    }
    tm_snmp_free(index);
    if(deleted == 0)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteContext
*
* PURPOSE
*  Deletes the entry from linked list of ttSnmpVacmContextTable's
*
* PARAMETERS:
*  indexn(IN)
*    compound index value of entry to be deletes
*  ln(IN)
*    compound index length
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND if the
*  entry was not found, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfDeleteContext(unsigned long *indexn, int ln)
{
    ttSnmpVacmContextTable *entry, *temp;
    int l, deleted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart;
    while(entry->svctNext)
    {
        l = tfGetContextIndex(entry->svctNext, index);

        l = tfCompareIndices(indexn, ln, index, l);
        if(l == 0)
        {
            temp = entry->svctNext;
            entry->svctNext = entry->svctNext->svctNext;
            deleted = 1;
            tm_snmp_free(temp);
            break;
        }
        entry = entry->svctNext;
    }
    tm_snmp_free(index);
    if(deleted == 0)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteSec2Group
*
* PURPOSE
*  Deletes the entry from linked list of ttSnmpVacmSec2GroupTable
*
* PARAMETERS:
*  indexn(IN)
*    compound index value of entry to be deletes
*  ln(IN)
*    compound index length
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND if the
*  entry was not found, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfDeleteSec2Group(unsigned long *indexn, int ln)
{
    ttSnmpVacmSec2GroupTable *entry, *temp;
    int l, deleted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    while(entry->svgtNext)
    {
        l = tfGetSec2GroupIndex(entry->svgtNext, index);

        l = tfCompareIndices(indexn, ln, index, l);
        if(l == 0)
        {
            temp = entry->svgtNext;
            entry->svgtNext = entry->svgtNext->svgtNext;
            deleted = 1;
            tm_snmp_free(temp);
            break;
        }
        entry = entry->svgtNext;
    }
    tm_snmp_free(index);
    if(deleted == 0)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteAccess
*
* PURPOSE
*  Deletes the entry from linked list of ttSnmpVacmAccessTable
*
* PARAMETERS:
*  indexn(IN)
*    compound index value of entry to be deletes
*  ln(IN)
*    compound index length
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND if the
*  entry was not found, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfDeleteAccess(unsigned long *indexn, int ln)
{
    ttSnmpVacmAccessTable *entry, *temp;
    int l, deleted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart;
    while(entry->svatNext)
    {
        l = tfGetAccessIndex(entry->svatNext, index);

        l = tfCompareIndices(indexn, ln, index, l);
        if(l == 0)
        {
            temp = entry->svatNext;
            entry->svatNext = entry->svatNext->svatNext;
            deleted = 1;
            tm_snmp_free(temp);
            break;
        }
        entry = entry->svatNext;
    }
    tm_snmp_free(index);
    if(deleted == 0)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteVtf
*
* PURPOSE
*  Deletes the entry from linked list of ttSnmpVacmViewTreeFamilyTable
*
* PARAMETERS:
*  indexn(IN)
*    compound index value of entry to be deletes
*  ln(IN)
*    compound index length
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, TM_RECORD_NOTFOUND if the
*  entry was not found, TM_ALLOCATION_ERROR on failure
*
*************************************************************/
static int 
tfDeleteVtf(unsigned long *indexn, int ln)
{
    ttSnmpVacmViewTreeFamilyTable *entry, *temp;
    int l, deleted = 0;
/**
    unsigned long index[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *index;

    index = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!index)
        return TM_ALLOCATION_ERROR;

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    while(entry->svvtNext)
    {
        l = tfGetVtfIndex(entry->svvtNext, index);

        l = tfCompareIndices(indexn, ln, index, l);
        if(l == 0)
        {
            temp = entry->svvtNext;
            entry->svvtNext = entry->svvtNext->svvtNext;
            deleted = 1;
            tm_snmp_free(temp);
            break;
        }
        entry = entry->svvtNext;
    }
    tm_snmp_free(index);
    if(deleted == 0)
        return TM_RECORD_NOTFOUND;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfValidateUsm
*
* PURPOSE
*  Checks the validity of the entry of ttSnmpUsmUserTable
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpUsmUserTable entry to check
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, otherwise TM_ZERO_ENGINEID_LENGTH,
*  or TM_WRONG_USERNAME_LENGTH, or TM_USERNAME_NOT_PRINTABLE,
*  or TM_ZERO_SECURITYNAME_LENGTH, or TM_SECURITYNAME_NOT_PRINTABLE,
*  or TM_ZERO_CLONEFROM_LENGTH, or TM_WRONG_PUBLIC_LENGTH,
*  or TM_PUBLIC_NOT_PRINTABLE, or TM_UNKNOWN_STORAGETYPE, or TM_WRONG_STATUS.
*
*************************************************************/
static int 
tfValidateUsm(ttSnmpUsmUserTable *x)
{
    int i;

    if(!x->suutEngineIdLen)
        return TM_ZERO_ENGINEID_LENGTH;
    if(x->suutNameLen < 1 || x->suutNameLen > 32)
        return TM_WRONG_USERNAME_LENGTH;
    for (i = 0; i < x->suutNameLen; i++)
        if (!tm_snmp_isprint (x->suutName[i]))
            return TM_USERNAME_NOT_PRINTABLE;
    if(!x->suutSecurityNameLen)
        return TM_ZERO_SECURITYNAME_LENGTH;
    for (i = 0; i < x->suutSecurityNameLen; i++)
        if (!tm_snmp_isprint (x->suutSecurityName[i]))
            return TM_SECURITYNAME_NOT_PRINTABLE;
    if(!x->suutCloneFromLen)
        return TM_ZERO_CLONEFROM_LENGTH;
    if(!x->suutAuthProtocolLen)
        tm_snmp_memcpy(x->suutAuthProtocol, TM_SNMP_USM_NOAUTH_PROTOCOL, 
            TM_SNMP_USM_PROTOCOLS_LEN * sizeof(unsigned long));
    if(!x->suutPrivProtocolLen)
        tm_snmp_memcpy(x->suutPrivProtocol, TM_SNMP_USM_NOPRIV_PROTOCOL, 
            TM_SNMP_USM_PROTOCOLS_LEN * sizeof(unsigned long));
    if(x->suutPublicLen > 32 || x->suutPublicLen < 0)
        return TM_WRONG_PUBLIC_LENGTH;
    if(x->suutPublicLen)
        for (i = 0; i < x->suutNameLen; i++)
            if (!tm_snmp_isprint (x->suutUuPublic[i]))
                return TM_PUBLIC_NOT_PRINTABLE;
    if(!x->suutStorageType)
        x->suutStorageType = TM_SNMP_STORAGETYPE_NONVOLATILE;
    else if(x->suutStorageType < 1 || x->suutStorageType > 5)
        return TM_UNKNOWN_STORAGETYPE;
    if(x->suutStatus < 1 || x->suutStatus > 3)
        return TM_WRONG_STATUS;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfValidateS2g
*
* PURPOSE
*  Checks the validity of the entry of ttSnmpVacmSec2GroupTable
*
* PARAMETERS:
*  x(IN)
*    pointer to the struct ttSnmpVacmSec2GroupTable entry to check
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, otherwise TM_WRONG_SECURITYMODEL,
*  or TM_WRONG_SECURITYNAME_LENGTH, or TM_SECURITYNAME_NOT_PRINTABLE,
*  or TM_WRONG_GROUPNAME_LENGTH, or TM_GROUPNAME_NOT_PRINTABLE,
*  or TM_WRONG_STATUS
*
*************************************************************/
static int 
tfValidateS2g(ttSnmpVacmSec2GroupTable *x)
{
    int i;

    if(x->svgtModel < 1)
        return TM_WRONG_SECURITYMODEL;
    if(x->svgtNameLen < 1 || x-> svgtNameLen > 32)
        return TM_WRONG_SECURITYNAME_LENGTH;
    for (i = 0; i < x->svgtNameLen; i++)
        if (!tm_snmp_isprint (x->svgtName[i]))
            return TM_SECURITYNAME_NOT_PRINTABLE;
    if(x->svgtGroupNameLen < 1 || x-> svgtGroupNameLen > 32)
        return TM_WRONG_GROUPNAME_LENGTH;
    for (i = 0; i < x->svgtGroupNameLen; i++)
        if (!tm_snmp_isprint (x->svgtGroupName[i]))
            return TM_GROUPNAME_NOT_PRINTABLE;
    if(!x->svgtStorageType)
        x->svgtStorageType = TM_SNMP_STORAGETYPE_NONVOLATILE;
    if(x->svgtStatus < 1 || x->svgtStatus > 3)
        return TM_WRONG_STATUS;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfValidateContext
*
* PURPOSE
*  Checks the validity of the entry of ttSnmpVacmContextTable
*
* PARAMETERS:
*  x(IN)
*    pointer to the struct tsSnmpVacmContextTable entry to check
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, otherwise TM_WRONG_CONTEXTNAME_LENGTH
*  or TM_CONTEXTNAME_NOT_PRINTABLE
*
*************************************************************/
static int 
tfValidateContext(ttSnmpVacmContextTable *x)
{
    int i;

    if(!x->svctNameLen || x->svctNameLen > 32)
        return TM_WRONG_CONTEXTNAME_LENGTH;
    for (i = 0; i < x->svctNameLen; i++)
        if (!tm_snmp_isprint (x->svctName[i]))
            return TM_CONTEXTNAME_NOT_PRINTABLE;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfValidateAccess
*
* PURPOSE
*  Checks the validity of the entry of ttSnmpVacmAccessTable
*
* PARAMETERS:
*  x(IN)
*    pointer to the struct ttSnmpVacmAccessTable entry to check
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, otherwise TM_WRONG_GROUPNAME_LENGTH,
*  or TM_GROUPNAME_NOT_PRINTABLE, or TM_WRONG_PREFIX_LENGTH,
*  or TM_PREFIX_NOT_PRINTABLE, or TM_WRONG_SECURITYMODEL,
*  or TM_WRONG_SECURITYLEVEL, or TM_WRONG_MATCH, 
*  or TM_WRONG_STATUS
*
*************************************************************/
static int 
tfValidateAccess(ttSnmpVacmAccessTable *x)
{
    int i;

    if(x->svatGroupNameLen < 1 || x-> svatGroupNameLen > 32)
        return TM_WRONG_GROUPNAME_LENGTH;
    for (i = 0; i < x->svatGroupNameLen; i++)
        if (!tm_snmp_isprint (x->svatGroupName[i]))
            return TM_GROUPNAME_NOT_PRINTABLE;
    if(x->svatPrefixLen < 1 || x-> svatPrefixLen > 32)
        return TM_WRONG_PREFIX_LENGTH;
    for (i = 0; i < x->svatPrefixLen; i++)
        if (!tm_snmp_isprint (x->svatPrefix[i]))
            return TM_PREFIX_NOT_PRINTABLE;
    if(x->svatModel < 0)
        return TM_WRONG_SECURITYMODEL;
    if(x->svatLevel < 1 || x->svatLevel > 3)
        return TM_WRONG_SECURITYLEVEL;
    if(!x->svatMatch)
        x->svatMatch = 1;
    else if(x->svatMatch != 1 && x->svatMatch != 2)
        return TM_WRONG_MATCH;
    if(!x->svatStorageType)
        x->svatStorageType = TM_SNMP_STORAGETYPE_NONVOLATILE;
    if(x->svatStatus < 1 || x->svatStatus > 3)
        return TM_WRONG_STATUS;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfValidateVtf
*
* PURPOSE
*  Checks the validity of the entry of ttSnmpVacmViewTreeFamilyTable
*
* PARAMETERS:
*  x(IN)
*    pointer to the struct ttSnmpVacmViewTreeFamilyTable entry to check
*
* RETURNS
*  TM_SNMPAPI_NOERROR on success, otherwise TM_WRONG_VTFNAME_LENGTH
*  or TM_VTFNAME_NOT_PRINTABLE, or TM_WRONG_TYPE,
*  or TM_WRONG_STATUS
*
*************************************************************/
static int 
tfValidateVtf(ttSnmpVacmViewTreeFamilyTable *x)
{
    int i;

    if(!x->svvtNameLen || x->svvtNameLen > 32)
        return TM_WRONG_VTFNAME_LENGTH;
    for (i = 0; i < x->svvtNameLen; i++)
        if (!tm_snmp_isprint (x->svvtName[i]))
            return TM_VTFNAME_NOT_PRINTABLE;
    if(!x->svvtType)
        x->svvtType = 1;
    else if(x->svvtType != 1 && x->svvtType != 2)
         return TM_WRONG_TYPE;
   if(!x->svvtStorageType)
        x->svvtStorageType = TM_SNMP_STORAGETYPE_NONVOLATILE;
    if(x->svvtStatus < 1 || x->svvtStatus > 3)
        return TM_WRONG_STATUS;
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertContextEntry
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpVacmContextTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmContextTable entry to be inserted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfInsertContextEntry(ttSnmpVacmContextTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateContext(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetContextIndex(x, indexn);
    i = tfInsertContext(x, indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertUsmEntry
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpUsmUserTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpUsmUserTable entry to be inserted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfInsertUsmEntry(ttSnmpUsmUserTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateUsm(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetUsmIndex(x, indexn);
    i = tfInsertUsm(x, indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertSec2GroupEntry
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpVacmSec2GroupTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmSec2GroupTable entry to be inserted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfInsertSec2GroupEntry(ttSnmpVacmSec2GroupTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateS2g(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetSec2GroupIndex(x, indexn);
    i = tfInsertSec2Group(x, indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertAccessEntry
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpVacmAccessTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmAccessTable entry to be inserted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfInsertAccessEntry(ttSnmpVacmAccessTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateAccess(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetAccessIndex(x, indexn);
    i = tfInsertAccess(x, indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfInsertVtfEntry
*
* PURPOSE
*  Inserts an entry into linked list of ttSnmpVacmViewTreeFamilyTable's;
*  if the identical index found, replaces the entry
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmViewTreeFamilyTable entry to be inserted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfInsertVtfEntry(ttSnmpVacmViewTreeFamilyTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateVtf(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetVtfIndex(x, indexn);
    i = tfInsertVtf(x, indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteContextEntry
*
* PURPOSE
*  Deletes an entry linked linked list of ttSnmpVacmContextTable's;
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmContextTable entry to be deleted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfDeleteContextEntry(ttSnmpVacmContextTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateContext(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetContextIndex(x, indexn);
    i = tfDeleteContext(indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteUsmEntry
*
* PURPOSE
*  Deletes an entry from linked list of ttSnmpUsmUserTable's;
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpUsmUserTable entry to be deleted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfDeleteUsmEntry(ttSnmpUsmUserTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateUsm(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetUsmIndex(x, indexn);
    i = tfDeleteUsm(indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteSec2GroupEntry
*
* PURPOSE
*  Deletes an entry from linked list of ttSnmpVacmSec2GroupTable's;
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmSec2GroupTable entry to be deleted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfDeleteSec2GroupEntry(ttSnmpVacmSec2GroupTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateS2g(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetSec2GroupIndex(x, indexn);
    i = tfDeleteSec2Group(indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteAccessEntry
*
* PURPOSE
*  Deletes an entry from linked list of ttSnmpVacmAccessTable's;
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmAccessTable entry to be deleted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfDeleteAccessEntry(ttSnmpVacmAccessTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;


    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateAccess(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetAccessIndex(x, indexn);
    i = tfDeleteAccess(indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#ifdef TM_SNMP_AGENT_V3
/************************************************************
*
* FUNCTION: tfDeleteVtfEntry
*
* PURPOSE
*  Deletes an entry from linked list of ttSnmpVacmViewTreeFamilyTable's;
*
* PARAMETERS:
*  x(IN)
*    pointer to the ttSnmpVacmViewTreeFamilyTable entry to be deleted
*
* RETURNS
*   TM_SNMPAPI_NOERROR:
*       Success.
*   TM_ALLOCATION_ERROR:
*       Failure to allocate memory for the agent global variables.
*  TM_SNMPAPI_NOERROR or one of validation errors
*
*************************************************************/
int 
tfDeleteVtfEntry(ttSnmpVacmViewTreeFamilyTable *x)
{
    int i, ln;
/**
    unsigned long indexn[TM_SNMP_MAX_NAME_LEN];
**/
    unsigned long *indexn;
    indexn = (unsigned long *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(long));
    if(!indexn)
        return TM_ALLOCATION_ERROR;

    if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
    {
        tm_context(tvSnmpdPtr) = tfSnmpAllocGlobals();
        if (tm_context(tvSnmpdPtr) == TM_VOID_NULL_PTR)
        {
            tm_snmp_log_msg0 ("Can't malloc tm_context(tvSnmpdPtr).\n");
            tm_snmp_free(indexn);
            return TM_ALLOCATION_ERROR;
        }
    }

    i = tfValidateVtf(x);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    ln = tfGetVtfIndex(x, indexn);
    i = tfDeleteVtf(indexn, ln);
    if(i != TM_SNMPAPI_NOERROR)
    {
        tm_snmp_free(indexn);
        return i;
    }
    tm_snmp_free(indexn);
    return TM_SNMPAPI_NOERROR;
}
#endif /* TM_SNMP_AGENT_V3 */

#endif /* TRECK_OS */
