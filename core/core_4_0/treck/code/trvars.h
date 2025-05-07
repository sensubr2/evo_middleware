/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Variable tree structs and retrieval function prototypes
 * Filename:     trvars.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Oct 15 2003 11:23:32  $
 * Version:  $Revision:   1.3  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

#ifndef _TRVARS_H_
#define _TRVARS_H_

#ifdef __cplusplus
extern "C" {
#endif



/* int tfWriteSystem(int , unsigned char * , unsigned char , int , oid * );*/

#ifdef TM_SNMP_AGENT_V3
extern unsigned char *tfVarMpdStats (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

extern unsigned char *tfVarEngine (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));
extern unsigned char *tfVarUsmStats (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned char
                                 *,
                                 unsigned char,
                                 int, oid *,
                                 int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));
extern unsigned char *tfVarUsmUser (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));
extern unsigned char *tfVarVacmContext (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned
                                 char *,
                                 unsigned
                                 char, int,
                                 oid *,
                                 int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));
extern unsigned char *tfVarVacmSecToGroup (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned
                                 char *,
                                 unsigned
                                 char,
                                 int,
                                 oid *,
                                 int),
    int (**create_method) (oid *, int,
                           oid),
    int (**delete_method) (oid *, int));
extern unsigned char *tfVarVacmAccess (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned
                                 char *,
                                 unsigned
                                 char, int,
                                 oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));
extern unsigned char *tfVarVacmLock (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned char
                                 *,
                                 unsigned char,
                                 int, oid *,
                                 int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

extern unsigned char *tfVarSetSerialNo (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned char
                                 *,
                                 unsigned char,
                                 int, oid *,
                                 int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

extern unsigned char *tfVarVacmViewTreeFamily (
    struct tsSnmpVariable *, oid *, int *,
    int, int *,
    int (**write_method) (int,
                          unsigned
                          char *,
                          unsigned
                          char, int,
                          oid *,
                          int),
    int (**create_method) (oid *,
                           int, oid),
    int (**delete_method) (oid *,
                           int));
#endif /* SNMP_AGENT_V3 */

/*
 *      Each variable name is placed in the variable table, without the
 * terminating substring that determines the instance of the variable.  When
 * a string is found that is lexicographicly preceded by the input string,
 * the function for that entry is called to find the method of access of the
 * instance of the named variable.  If that variable is not found, NULL is
 * returned, and the search through the table continues (it will probably
 * stop at the next entry).  If it is found, the function returns a character
 * pointer and a length or a function pointer.  The former is the address
 * of the operand, the latter is a write routine for the variable.
 *
 * unsigned char *
 * findVar(name, length, exact, var_len, write_method)
 * oid      *name;          IN/OUT - input name requested, output name found
 * int      length;         IN/OUT - number of sub-ids in the in and out oid's
 * int      exact;          IN - TRUE if an exact match was requested.
 * int      len;            OUT - length of variable or 0 if function returned.
 * int      write_method;   OUT - pointer to function to set variable,
 *                                otherwise 0
 *
 *     The writeVar function is returned to handle row addition or complex
 * writes that require boundary checking or executing an action.
 * This routine will be called three times for each varbind in the packet.
 * The first time for each varbind, action is set to RESERVE1.  The type
 * and value should be checked during this pass.  If any other variables
 * in the MIB depend on this variable, this variable will be stored away
 * (but *not* committed!) in a place where it can be found by a call to
 * writeVar for a dependent variable, even in the same PDU.  During
 * the second pass, action is set to RESERVE2.  If this variable is dependent
 * on any other variables, it will check them now.  It must check to see
 * if any non-committed values have been stored for variables in the same
 * PDU that it depends on.  Sometimes resources will need to be reserved
 * in the first two passes to guarantee that the operation can proceed
 * during the third pass.  During the third pass, if there were no errors
 * in the first two passes, writeVar is called for every varbind with action
 * set to COMMIT.  It is now that the values should be written.  If there
 * were errors during the first two passes, writeVar is called in the third
 * pass once for each varbind, with the action set to FREE.  An opportunity
 * is thus provided to free those resources reserved in the first two passes.
 * 
 * writeVar(action, var_val, var_val_type, var_val_len, name, name_len)
 * int      action;         IN - RESERVE1, RESERVE2, COMMIT, or FREE
 * unsigned char   *var_val;       IN - input or output buffer space
 * unsigned char   var_val_type;   IN - type of input buffer
 * int      var_val_len;    IN - input and output buffer len
 * oid      *name           IN - pointer to name requested
 * int      name_len        IN - number of sub-ids in the name
 */


/*
 * The subtree structure contains a subtree prefix which applies to
 * all variables in the associated variable list.
 * No subtree may be a subtree of another subtree in this list.  i.e.:
 * 1.2
 * 1.2.0
 */
typedef struct tsSnmpSubtree
{
    struct tsSnmpVariable *variables; /* pointer to variables array */
    oid name[32/*16*/];               /* objid prefix of subtree */
    int variables_len;          /* number of entries in above array */
    int variables_width;        /* sizeof each variable entry */
    unsigned char namelen;      /* number of subid's in name above */
    char sstPad[3];             /* pad to 32-bit address boundary */
} ttSnmpSubtree;

/*
 * This is a new variable structure that doesn't have as much memory
 * tied up in the object identifier.  It's elements have also been re-arranged
 * so that the name field can be variable length.  Any number of these
 * structures can be created with lengths tailor made to a particular
 * application.  The first 5 elements of the structure must remain constant.
 */
typedef struct tsSnmpVariable2
{
    unsigned char *(*findVar) (
        struct tsSnmpVariable * vp, oid * name,
        int *length, int exact, int *var_len,
        int (**write_method) (int action,
                              unsigned char *var_val,
                              unsigned char var_val_type,
                              int var_val_len,
                              oid * name, int length),
        int (**create_method) (oid * index,
                               int index_length,
                               oid status),
        int (**delete_method) (oid * index,
                               int index_length));
    unsigned short acl;         /* access control list for variable */
    short sv2Pad;               /* pad to 32-bit address boundary */
    unsigned char namelen;      /* length of name */
    unsigned char magic;        /* passed to function as a hint */
    char type;                  /* type of variable */
    unsigned char is_defaulted;

/* the following field must be last in this structure, since this structure
   is mapped by ttSnmpVariable */
    oid name[2];                /* object identifier of variable */
} ttSnmpVariable2;

typedef struct tsSnmpVariable4
{
    unsigned char *(*findVar) (
        struct tsSnmpVariable * vp, oid * name,
        int *length, int exact, int *var_len,
        int (**write_method) (int action,
                              unsigned char *var_val,
                              unsigned char var_val_type,
                              int var_val_len,
                              oid * name, int length),
        int (**create_method) (oid * index,
                               int index_length,
                               oid status),
        int (**delete_method) (oid * index,
                               int index_length));
    unsigned short acl;         /* access control list for variable */
    short sv4Pad;               /* pad to 32-bit address boundary */
    unsigned char namelen;      /* length of name */
    unsigned char magic;        /* passed to function as a hint */
    char type;                  /* type of variable */
    unsigned char is_defaulted;

/* the following field must be last in this structure, since this structure
   is mapped by ttSnmpVariable */
    oid name[4];                /* object identifier of variable */
} ttSnmpVariable4;

typedef struct tsSnmpVariable7
{
    unsigned char *(*findVar) (
        struct tsSnmpVariable * vp, oid * name,
        int *length, int exact, int *var_len,
        int (**write_method) (int action,
                              unsigned char *var_val,
                              unsigned char var_val_type,
                              int var_val_len,
                              oid * name, int length),
        int (**create_method) (oid * index,
                               int index_length,
                               oid status),
        int (**delete_method) (oid * index,
                               int index_length));
    unsigned short acl;         /* access control list for variable */
    short sv7Pad;               /* pad to 32-bit address boundary */
    unsigned char namelen;      /* length of name */
    unsigned char magic;        /* passed to function as a hint */
    char type;                  /* type of variable */
    unsigned char is_defaulted;

/* the following field must be last in this structure, since this structure
   is mapped by ttSnmpVariable */
    oid name[7];                /* object identifier of variable */
} ttSnmpVariable7;

typedef struct tsSnmpVariable13
{
    unsigned char *(*findVar) (
        struct tsSnmpVariable * vp, oid * name,
        int *length, int exact, int *var_len,
        int (**write_method) (int action,
                              unsigned char *var_val,
                              unsigned char var_val_type,
                              int var_val_len,
                              oid * name, int length),
        int (**create_method) (oid * index,
                               int index_length,
                               oid status),
        int (**delete_method) (oid * index,
                               int index_length));
    unsigned short acl;         /* access control list for variable */
    short sv13Pad;              /* pad to 32-bit address boundary */
    unsigned char namelen;      /* length of name */
    unsigned char magic;        /* passed to function as a hint */
    char type;                  /* type of variable */
    unsigned char is_defaulted;

/* the following field must be last in this structure, since this structure
   is mapped by ttSnmpVariable */
    oid name[13];               /* object identifier of variable */
} ttSnmpVariable13;

typedef struct tsSnmpVariableMax
{
    unsigned char *(*findVar) (
        struct tsSnmpVariable * vp, oid * name,
        int *length, int exact, int *var_len,
        int (**write_method) (int action,
                              unsigned char *var_val,
                              unsigned char var_val_type,
                              int var_val_len,
                              oid * name, int length),
        int (**create_method) (oid * index,
                               int index_length,
                               oid status),
        int (**delete_method) (oid * index,
                               int index_length));
    unsigned short acl;         /* access control list for variable */
    short svmPad;               /* pad to 32-bit address boundary */
    unsigned char namelen;      /* length of name */
    unsigned char magic;        /* passed to function as a hint */
    char type;                  /* type of variable */
    unsigned char is_defaulted;

/* the following field must be last in this structure, since this structure
   is mapped by ttSnmpVariable */
    oid name[TM_SNMP_USR_MAX_SUBOID_LEN];  /* object identifier of variable */
} ttSnmpVariableMax;
/*
 * ##############################################################
 * IMPORTANT NOTE:
 * ##############################################################
 *
 * The format of the acl word in these entries has changed.  It is still
 * 2 bits per community, offset from the right by the index of the community.
 * The leftmost two bits denotes read access, and the rightmost denotes
 * write access.
 * The change is that the rightmost two bits are now reserved for the object's
 * max-access.  This is the minimum of what makes "protocol sense" for the
 * object and whether set support was implemented for that object.
 * These two bits will not map to any community.  The first community
 * entry will map to the 3rd and 4th bits.
 */

const struct tsSnmpVariable4 tvSnmpIfaceVars[] = {
    {tfVarSystem, TM_SNMP_RONLY, 0, 1, TM_MIB_IFNUMBER,
     TM_SNMP_INTEGER, 0, {1}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFINDEX,
     TM_SNMP_INTEGER, 0, {2, 1, 1}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFDESCR,
     TM_SNMP_STRING, 0, {2, 1, 2}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFTYPE,
     TM_SNMP_INTEGER, 0, {2, 1, 3}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFMTU,
     TM_SNMP_INTEGER, 0, {2, 1, 4}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFSPEED,
     TM_SNMP_GAUGE, 0, {2, 1, 5}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFPHYSADDR,
     TM_SNMP_STRING, 0, {2, 1, 6}},
    {tfVarIfEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IFADMINSTATUS,
     TM_SNMP_INTEGER, 0, {2, 1, 7}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFOPERSTATUS,
     TM_SNMP_INTEGER, 0, {2, 1, 8}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFLASTCHANGE,
     TM_SNMP_TIMETICKS, 0, {2, 1, 9}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFINOCTETS,
     TM_SNMP_COUNTER, 0, {2, 1, 10}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFINUCASTPKTS,
     TM_SNMP_COUNTER, 0, {2, 1, 11}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFINNUCASTPKTS,
     TM_SNMP_COUNTER, 0, {2, 1, 12}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFINDISCARDS,
     TM_SNMP_COUNTER, 0, {2, 1, 13}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFINERRORS,
     TM_SNMP_COUNTER, 0, {2, 1, 14}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFINUNKNOWNPROTOS,
     TM_SNMP_COUNTER, 0, {2, 1, 15}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFOUTOCTETS,
     TM_SNMP_COUNTER, 0, {2, 1, 16}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFOUTUCASTPKTS,
     TM_SNMP_COUNTER, 0, {2, 1, 17}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFOUTNUCASTPKTS,
     TM_SNMP_COUNTER, 0, {2, 1, 18}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFOUTDISCARDS,
     TM_SNMP_COUNTER, 0, {2, 1, 19}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFOUTERRORS,
     TM_SNMP_COUNTER, 0, {2, 1, 20}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFOUTQLEN,
     TM_SNMP_GAUGE, 0, {2, 1, 21}},
    {tfVarIfEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IFSPECIFIC,
     TM_SNMP_OBJID, 0, {2, 1, 22}}
};

const struct tsSnmpVariable2 tvSnmpSysVars[] = {
    {tfVarSystem, TM_SNMP_RONLY, 0, 1, TM_MIB_VERSION_DESCR,
     TM_SNMP_STRING, 0, {1 /*, 0 */ }},
    {tfVarSystem, TM_SNMP_RONLY, 0, 1, TM_MIB_VERSION_ID,
     TM_SNMP_OBJID, 0, {2 /*, 0 */ }},
    {tfVarSystem, TM_SNMP_RONLY, 0, 1, TM_MIB_UPTIME,
     TM_SNMP_TIMETICKS, 0, {3 /*, 0 */ }},
    {tfVarSystem, TM_SNMP_RWRITE, 0, 1, TM_MIB_SYSCONTACT,
     TM_SNMP_STRING, 0, {4 /*, 0 */ }},
    {tfVarSystem, TM_SNMP_RWRITE, 0, 1, TM_MIB_SYSNAME,
     TM_SNMP_STRING, 0, {5 /*, 0 */ }},
    {tfVarSystem, TM_SNMP_RWRITE, 0, 1, TM_MIB_SYSLOCATION,
     TM_SNMP_STRING, 0, {6 /*, 0 */ }},
    {tfVarSystem, TM_SNMP_RONLY, 0, 1, TM_MIB_SYSSERVICES,
     TM_SNMP_INTEGER, 0, {7 /*, 0 */ }},

    {tfVarSystem, TM_SNMP_RONLY, 0, 1, TM_MIB_SYSORLASTCHANGE,
     TM_SNMP_TIMETICKS, 0, {8}}
};

const struct tsSnmpVariable2 tvSnmpSysOrVars[] = {
    {tfVarSysOr, TM_SNMP_RONLY, 0, 1, TM_MIB_SYSORID,
     TM_SNMP_OBJID, 0, {2}},
    {tfVarSysOr, TM_SNMP_RONLY, 0, 1, TM_MIB_SYSORDESCR,
     TM_SNMP_STRING, 0, {3}},
    {tfVarSysOr, TM_SNMP_RONLY, 0, 1, TM_MIB_SYSORUPTIME,
     TM_SNMP_TIMETICKS, 0, {4}}
};

const struct tsSnmpVariable2 tvSnmpAtVars[] = {
    {tfVarIpNetToMediaTable, TM_SNMP_RWRITE, 0, 1, TM_MIB_ATIFINDEX,
     TM_SNMP_INTEGER, 0, {1}},
    {tfVarIpNetToMediaTable, TM_SNMP_RWRITE, 0, 1, TM_MIB_ATPHYSADDR,
     TM_SNMP_STRING, 0, {2}},
    {tfVarIpNetToMediaTable, TM_SNMP_RWRITE, 0, 1, TM_MIB_ATNETADDR,
     TM_SNMP_IPADDRESS, 0, {3}}
};

const struct tsSnmpVariable4 tvSnmpIpVars[] = {
    {tfVarIp, TM_SNMP_RWRITE, 0, 1, TM_MIB_IPFORWARDING,
     TM_SNMP_INTEGER, 0, {1}},
    {tfVarIp, TM_SNMP_RWRITE, 0, 1, TM_MIB_IPDEFAULTTTL,
     TM_SNMP_INTEGER, 0, {2}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPINRECEIVES,
     TM_SNMP_COUNTER, 0, {3}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPINHDRERRORS,
     TM_SNMP_COUNTER, 0, {4}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPINADDRERRORS,
     TM_SNMP_COUNTER, 0, {5}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPFORWDATAGRAMS,
     TM_SNMP_COUNTER, 0, {6}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPINUNKNOWNPROTOS,
     TM_SNMP_COUNTER, 0, {7}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPINDISCARDS,
     TM_SNMP_COUNTER, 0, {8}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPINDELIVERS,
     TM_SNMP_COUNTER, 0, {9}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPOUTREQUESTS,
     TM_SNMP_COUNTER, 0, {10}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPOUTDISCARDS,
     TM_SNMP_COUNTER, 0, {11}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPOUTNOROUTES,
     TM_SNMP_COUNTER, 0, {12}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPREASMTIMEOUT,
     TM_SNMP_INTEGER, 0, {13}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPREASMREQDS,
     TM_SNMP_COUNTER, 0, {14}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPREASMOKS,
     TM_SNMP_COUNTER, 0, {15}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPREASMFAILS,
     TM_SNMP_COUNTER, 0, {16}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPFRAGOKS,
     TM_SNMP_COUNTER, 0, {17}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPFRAGFAILS,
     TM_SNMP_COUNTER, 0, {18}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPFRAGCREATES,
     TM_SNMP_COUNTER, 0, {19}},
    {tfVarIpAddrEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IPADADDR,
     TM_SNMP_IPADDRESS, 0, {20, 1, 1}},
    {tfVarIpAddrEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IPADIFINDEX,
     TM_SNMP_INTEGER, 0, {20, 1, 2}},
    {tfVarIpAddrEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IPADNETMASK,
     TM_SNMP_IPADDRESS, 0, {20, 1, 3}},
    {tfVarIpAddrEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IPADBCASTADDR,
     TM_SNMP_INTEGER, 0, {20, 1, 4}},
    {tfVarIpAddrEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IPADREASMMAXSIZE,
     TM_SNMP_INTEGER, 0, {20, 1, 5}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEDEST,
     TM_SNMP_IPADDRESS, 0, {21, 1, 1}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEIFINDEX,
     TM_SNMP_INTEGER, 0, {21, 1, 2}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEMETRIC1,
     TM_SNMP_INTEGER, 0, {21, 1, 3}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEMETRIC2,
     TM_SNMP_INTEGER, 0, {21, 1, 4}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEMETRIC3,
     TM_SNMP_INTEGER, 0, {21, 1, 5}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEMETRIC4,
     TM_SNMP_INTEGER, 0, {21, 1, 6}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTENEXTHOP,
     TM_SNMP_IPADDRESS, 0, {21, 1, 7}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTETYPE,
     TM_SNMP_INTEGER, 0, {21, 1, 8}},
    {tfVarIpRouteEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IPROUTEPROTO,
     TM_SNMP_INTEGER, 0, {21, 1, 9}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEAGE,
     TM_SNMP_INTEGER, 0, {21, 1, 10}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEMASK,
     TM_SNMP_IPADDRESS, 0, {21, 1, 11}},
    {tfVarIpRouteEntry, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPROUTEMETRIC5,
     TM_SNMP_INTEGER, 0, {21, 1, 12}},
    {tfVarIpRouteEntry, TM_SNMP_RONLY, 0, 3, TM_MIB_IPROUTEINFO,
     TM_SNMP_OBJID, 0, {21, 1, 13}},
    {tfVarIpNetToMediaTable, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPNETTOMEDIAIFINDEX,
     TM_SNMP_INTEGER, 0, {22, 1, 1}},
    {tfVarIpNetToMediaTable, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPNETTOMEDIAPHYSADDR,
     TM_SNMP_STRING, 0, {22, 1, 2}},
    {tfVarIpNetToMediaTable, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPNETTOMEDIAIPADDR,
     TM_SNMP_IPADDRESS, 0, {22, 1, 3}},
    {tfVarIpNetToMediaTable, TM_SNMP_RWRITE, 0, 3, TM_MIB_IPNETTOMEDIATYPE,
     TM_SNMP_INTEGER, 0, {22, 1, 4}},
    {tfVarIp, TM_SNMP_RONLY, 0, 1, TM_MIB_IPROUTINGDISCARDS,
     TM_SNMP_COUNTER, 0, {23}}
};

const struct tsSnmpVariable2 tvSnmpIcmpVars[] = {
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINMSGS,
     TM_SNMP_COUNTER, 0, {1}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINERRORS,
     TM_SNMP_COUNTER, 0, {2}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINDESTUNREACHS,
     TM_SNMP_COUNTER, 0, {3}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINTIMEEXCDS,
     TM_SNMP_COUNTER, 0, {4}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINPARMPROBS,
     TM_SNMP_COUNTER, 0, {5}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINSRCQUENCHS,
     TM_SNMP_COUNTER, 0, {6}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINREDIRECTS,
     TM_SNMP_COUNTER, 0, {7}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINECHOS,
     TM_SNMP_COUNTER, 0, {8}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINECHOREPS,
     TM_SNMP_COUNTER, 0, {9}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINTIMESTAMPS,
     TM_SNMP_COUNTER, 0, {10}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINTIMESTAMPREPS,
     TM_SNMP_COUNTER, 0, {11}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINADDRMASKS,
     TM_SNMP_COUNTER, 0, {12}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPINADDRMASKREPS,
     TM_SNMP_COUNTER, 0, {13}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTMSGS,
     TM_SNMP_COUNTER, 0, {14}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTERRORS,
     TM_SNMP_COUNTER, 0, {15}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTDESTUNREACHS,
     TM_SNMP_COUNTER, 0, {16}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTTIMEEXCDS,
     TM_SNMP_COUNTER, 0, {17}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTPARMPROBS,
     TM_SNMP_COUNTER, 0, {18}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTSRCQUENCHS,
     TM_SNMP_COUNTER, 0, {19}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTREDIRECTS,
     TM_SNMP_COUNTER, 0, {20}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTECHOS,
     TM_SNMP_COUNTER, 0, {21}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTECHOREPS,
     TM_SNMP_COUNTER, 0, {22}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTTIMESTAMPS,
     TM_SNMP_COUNTER, 0, {23}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTTIMESTAMPREPS,
     TM_SNMP_COUNTER, 0, {24}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTADDRMASKS,
     TM_SNMP_COUNTER, 0, {25}},
    {tfVarIcmp, TM_SNMP_RONLY, 0, 1, TM_MIB_ICMPOUTADDRMASKREPS,
     TM_SNMP_COUNTER, 0, {26}}
};

const struct tsSnmpVariable13 tvSnmpTcpVars[] = {
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPRTOALGORITHM,
     TM_SNMP_INTEGER, 0, {1}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPRTOMIN,
     TM_SNMP_INTEGER, 0, {2}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPRTOMAX,
     TM_SNMP_INTEGER, 0, {3}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPMAXCONN,
     TM_SNMP_INTEGER, 0, {4}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPACTIVEOPENS,
     TM_SNMP_COUNTER, 0, {5}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPPASSIVEOPENS,
     TM_SNMP_COUNTER, 0, {6}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPATTEMPTFAILS,
     TM_SNMP_COUNTER, 0, {7}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPESTABRESETS,
     TM_SNMP_COUNTER, 0, {8}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPCURRESTAB,
     TM_SNMP_GAUGE, 0, {9}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPINSEGS,
     TM_SNMP_COUNTER, 0, {10}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPOUTSEGS,
     TM_SNMP_COUNTER, 0, {11}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPRETRANSSEGS,
     TM_SNMP_COUNTER, 0, {12}},

    {tfVarTcpConnState, TM_SNMP_RWRITE, 0, 3, TM_MIB_TCPCONNSTATE,
     TM_SNMP_INTEGER, 0, {13, 1, 1}},
    {tfVarTcpConnState, TM_SNMP_RONLY, 0, 3, TM_MIB_TCPCONNLOCALADDR,
     TM_SNMP_IPADDRESS, 0, {13, 1, 2}},
    {tfVarTcpConnState, TM_SNMP_RONLY, 0, 3, TM_MIB_TCPCONNLOCALPORT,
     TM_SNMP_INTEGER, 0, {13, 1, 3}},
    {tfVarTcpConnState, TM_SNMP_RONLY, 0, 3, TM_MIB_TCPCONNREMADDR,
     TM_SNMP_IPADDRESS, 0, {13, 1, 4}},
    {tfVarTcpConnState, TM_SNMP_RONLY, 0, 3, TM_MIB_TCPCONNREMPORT,
     TM_SNMP_INTEGER, 0, {13, 1, 5}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPINERRS,
     TM_SNMP_COUNTER, 0, {14}},
    {tfVarTcp, TM_SNMP_RONLY, 0, 1, TM_MIB_TCPOUTRSTS,
     TM_SNMP_COUNTER, 0, {15}}
};

const struct tsSnmpVariable2 tvSnmpUdpVars[] = {
    {tfVarUdp, TM_SNMP_RONLY, 0, 1, TM_MIB_UDPINDATAGRAMS,
     TM_SNMP_COUNTER, 0, {1}},
    {tfVarUdp, TM_SNMP_RONLY, 0, 1, TM_MIB_UDPNOPORTS,
     TM_SNMP_COUNTER, 0, {2}},
    {tfVarUdp, TM_SNMP_RONLY, 0, 1, TM_MIB_UDPINERRORS,
     TM_SNMP_COUNTER, 0, {3}},
    {tfVarUdp, TM_SNMP_RONLY, 0, 1, TM_MIB_UDPOUTDATAGRAMS,
     TM_SNMP_COUNTER, 0, {4}}
};

const struct tsSnmpVariable2 tvSnmpUdpListenerVars[] = {
    {tfVarUdpListener, TM_SNMP_RONLY, 0, 1, TM_MIB_UDPLOCALADDR,
     TM_SNMP_IPADDRESS, 0, {1}},
    {tfVarUdpListener, TM_SNMP_RONLY, 0, 1, TM_MIB_UDPLOCALPORT,
     TM_SNMP_INTEGER, 0, {2}}
};

const struct tsSnmpVariable2 tvSnmpVars[] = {
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINPKTS,
     TM_SNMP_COUNTER, 0, {1}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTPKTS,
     TM_SNMP_COUNTER, 0, {2}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINBADVERSIONS,
     TM_SNMP_COUNTER, 0, {3}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINBADCOMMUNITYNAMES,
     TM_SNMP_COUNTER, 0, {4}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINBADCOMMUNITYUSES,
     TM_SNMP_COUNTER, 0, {5}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINASNPARSEERRS,
     TM_SNMP_COUNTER, 0, {6}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINTOOBIGS,
     TM_SNMP_COUNTER, 0, {8}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINNOSUCHNAMES,
     TM_SNMP_COUNTER, 0, {9}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINBADVALUES,
     TM_SNMP_COUNTER, 0, {10}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINREADONLYS,
     TM_SNMP_COUNTER, 0, {11}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINGENERRS,
     TM_SNMP_COUNTER, 0, {12}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINTOTALREQVARS,
     TM_SNMP_COUNTER, 0, {13}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINTOTALSETVARS,
     TM_SNMP_COUNTER, 0, {14}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINGETREQUESTS,
     TM_SNMP_COUNTER, 0, {15}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINGETNEXTS,
     TM_SNMP_COUNTER, 0, {16}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINSETREQUESTS,
     TM_SNMP_COUNTER, 0, {17}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINGETRESPONSES,
     TM_SNMP_COUNTER, 0, {18}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINTRAPS,
     TM_SNMP_COUNTER, 0, {19}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTTOOBIGS,
     TM_SNMP_COUNTER, 0, {20}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTNOSUCHNAMES,
     TM_SNMP_COUNTER, 0, {21}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTBADVALUES,
     TM_SNMP_COUNTER, 0, {22}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTGENERRS,
     TM_SNMP_COUNTER, 0, {24}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTGETREQUESTS,
     TM_SNMP_COUNTER, 0, {25}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTGETNEXTS,
     TM_SNMP_COUNTER, 0, {26}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTSETREQUESTS,
     TM_SNMP_COUNTER, 0, {27}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTGETRESPONSES,
     TM_SNMP_COUNTER, 0, {28}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPOUTTRAPS,
     TM_SNMP_COUNTER, 0, {29}},
    {tfVarSnmp, TM_SNMP_RWRITE, 0, 1, TM_MIB_SNMPENABLEAUTHTRAPS,
     TM_SNMP_INTEGER, 0, {30}},

    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPSILENTDROPS,
     TM_SNMP_COUNTER, 0, {31}},
    {tfVarSnmp, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPPROXYDROPS,
     TM_SNMP_COUNTER, 0, {32}},
};
/*
 * Note that the name field must be larger than any name that might
 * match that object.  For these variable length (objid) indexes
 * this might seem to be hard, but placing MAXINT in the first
 * subid of the index denotes an obscenely long objid, thereby ensuring that
 * none slips through.
 */

#ifdef TM_SNMP_AGENT_V3

const struct tsSnmpVariable2 tvSnmpMpdStatsVars[] = {
    {tfVarMpdStats, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPUNKNOWNSECURITYMODELS,
     TM_SNMP_COUNTER, 0, {1}},
    {tfVarMpdStats, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPINVALIDMESSAGES,
     TM_SNMP_COUNTER, 0, {2}},
    {tfVarMpdStats, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPUNKNOWNPDUHANDLERS,
     TM_SNMP_COUNTER, 0, {3}}
};


const struct tsSnmpVariable2 tvSnmpEngineVars[] = {
    {tfVarEngine, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPENGINEID,
     TM_SNMP_STRING, 0, {1, 0}},
    {tfVarEngine, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPENGINEBOOTS,
     TM_SNMP_INTEGER, 0, {2, 0}},
    {tfVarEngine, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPENGINETIME,
     TM_SNMP_INTEGER, 0, {3, 0}},
    {tfVarEngine, TM_SNMP_RONLY, 0, 1, TM_MIB_SNMPENGINEMAXMSGSIZE,
     TM_SNMP_INTEGER, 0, {4, 0}}
};
const struct tsSnmpVariable2 tvSnmpUsmStatsVars[] = {
    {tfVarUsmStats, TM_SNMP_RONLY, 0, 1, TM_MIB_USMUNSUPPORTEDSECLEVELS,
     TM_SNMP_COUNTER, 0, {1 /*, 0 */ }},
    {tfVarUsmStats, TM_SNMP_RONLY, 0, 1, TM_MIB_USMNOTINTIMEWINDOWS,
     TM_SNMP_COUNTER, 0, {2 /*, 0 */ }},
    {tfVarUsmStats, TM_SNMP_RONLY, 0, 1, TM_MIB_USMUNKNOWNUSERNAMES,
     TM_SNMP_COUNTER, 0, {3 /*, 0 */ }},
    {tfVarUsmStats, TM_SNMP_RONLY, 0, 1, TM_MIB_USMUNKNOWNENGINEIDS,
     TM_SNMP_COUNTER, 0, {4 /*, 0 */ }},
    {tfVarUsmStats, TM_SNMP_RONLY, 0, 1, TM_MIB_USMWRONGDIGESTS,
     TM_SNMP_COUNTER, 0, {5 /*, 0 */ }},
    {tfVarUsmStats, TM_SNMP_RONLY, 0, 1, TM_MIB_USMDECRYPTIONERRORS,
     TM_SNMP_COUNTER, 0, {6 /*, 0 */ }}
};
const struct tsSnmpVariable2 tvSnmpUsmUserVars[] = {
    {tfVarUsmStats, TM_SNMP_RWRITE, 0, 1, TM_MIB_USMUSERSPINLOCK,
     TM_SNMP_INTEGER, 0, {1, 0}}
};

const struct tsSnmpVariableMax tvSnmpUsmUserTableVars[] = {
    {tfVarUsmUser, TM_SNMP_RONLY, 0, 1, TM_MIB_USERSECURITYNAME,
     TM_SNMP_STRING, 1, {3}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USERCLONEFROM,
     TM_SNMP_OBJID, 0, {4}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USERAUTHPROTOCOL,
     TM_SNMP_OBJID, 1, {5}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USERAUTHKEYCHANGE,
     TM_SNMP_STRING, 1, {6}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USEROWNAUTHKEYCHANGE,
     TM_SNMP_STRING, 1, {7}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USERPRIVPROTOCOL,
     TM_SNMP_OBJID, 1, {8}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USERPRIVKEYCHANGE,
     TM_SNMP_STRING, 1, {9}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USEROWNPRIVKEYCHANGE,
     TM_SNMP_STRING, 1, {10}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USERPUBLIC,
     TM_SNMP_STRING, 1, {11}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USERSTORAGETYPE,
     TM_SNMP_INTEGER, 1, {12}},
    {tfVarUsmUser, TM_SNMP_RCREATE, 0, 1, TM_MIB_USERSTATUS,
     TM_SNMP_INTEGER, 0, {13}}
};

const struct tsSnmpVariableMax tvSnmpVacmContextTableVars[] = {
    {tfVarVacmContext, TM_SNMP_RONLY, 0, 1, TM_MIB_VACMCONTEXTNAME,
     TM_SNMP_STRING, 0, {1}}
};

const struct tsSnmpVariableMax tvSnmpVacmSec2GroupTableVars[] = {
    {tfVarVacmSecToGroup, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMS2GGROUPNAME,
     TM_SNMP_STRING, 0, {3}},
    {tfVarVacmSecToGroup, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMS2GSTORAGETYPE,
     TM_SNMP_INTEGER, 1, {4}},
    {tfVarVacmSecToGroup, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMS2GSTATUS,
     TM_SNMP_INTEGER, 0, {5}}
};

const struct tsSnmpVariableMax tvSnmpVacmAccessTableVars[] = {
    {tfVarVacmAccess, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMACCCONTEXTMATCH,
     TM_SNMP_INTEGER, 1, {4}},
    {tfVarVacmAccess, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMACCREADVIEWNAME,
     TM_SNMP_STRING, 1, {5}},
    {tfVarVacmAccess, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMACCWRITEVIEWNAME,
     TM_SNMP_STRING, 1, {6}},
    {tfVarVacmAccess, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMACCNOTFVIEWNAME,
     TM_SNMP_STRING, 1, {7}},
    {tfVarVacmAccess, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMACCSTORAGETYPE,
     TM_SNMP_INTEGER, 1, {8}},
    {tfVarVacmAccess, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMACCSTATUS,
     TM_SNMP_INTEGER, 0, {9}}
};

const struct tsSnmpVariable2 tvSnmpVacmMibViewsVars[] = {
    {tfVarVacmLock, TM_SNMP_RWRITE, 0, 1, TM_MIB_VACMVIEWSPINLOCK,
     TM_SNMP_INTEGER, 0, {1, 0}}
};

const struct tsSnmpVariable2 tvSnmpSerialNoVars[] = {
    {tfVarSetSerialNo, TM_SNMP_RWRITE, 0, 1, TM_MIB_SNMPSETSERIALNO,
     TM_SNMP_INTEGER, 0, {1, 0}}
};


const struct tsSnmpVariableMax tvSnmpVacmViewFamilyTableVars[] = {
    {tfVarVacmViewTreeFamily, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMVIEWFAMILYMASK,
     TM_SNMP_STRING, 1, {3}},
    {tfVarVacmViewTreeFamily, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMVIEWFAMILYTYPE,
     TM_SNMP_INTEGER, 1, {4}},
    {tfVarVacmViewTreeFamily, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMVFSTORAGETYPE,
     TM_SNMP_INTEGER, 1, {5}},
    {tfVarVacmViewTreeFamily, TM_SNMP_RCREATE, 0, 1, TM_MIB_VACMVFSTATUS,
     TM_SNMP_INTEGER, 0, {6}}
};
#endif /* SNMP_AGENT_V3 */

const struct tsSnmpVariable2 tvSnmpDiagVars[] = {
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGSTBMODELNUMBER, TM_SNMP_INTEGER, 0, {1}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGSTBSERIALNUMBER, TM_SNMP_INTEGER, 0, {2}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGSMARTCARDID, TM_SNMP_INTEGER, 0, {3}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGSOFTWAREVERSION, TM_SNMP_STRING, 0, {4}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGHARDWAREVERSION, TM_SNMP_INTEGER, 0, {5}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGDOWNLOADSTATUS, TM_SNMP_INTEGER, 0, {6}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGBOUQUETID, TM_SNMP_INTEGER, 0, {7}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGDOCSISMAC, TM_SNMP_STRING, 0, {8}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGMOTHERBOARDMAC, TM_SNMP_STRING, 0, {9}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGUSBEXTERNALMAC, TM_SNMP_STRING, 0, {10}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGVODNODEGROUPID, TM_SNMP_INTEGER, 0, {11}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGCURRENTDATEANDTIME, TM_SNMP_STRING, 0, {12}},
{tfvar_diag, TM_SNMP_RONLY, 0, 1, DIAGTUNESTATUS, TM_SNMP_INTEGER, 0, {13}}
};

#ifdef NORTH_AMERICAN_CABLE
const struct tsSnmpVariable13 tvSnmpCstbVars[] = {
{tfvar_cstb, TM_SNMP_RONLY, 0, 1, CSTBSTBMODELNUMBER, TM_SNMP_INTEGER, 0, {1}},
{tfvar_cstb, TM_SNMP_RONLY, 0, 1, CSTBSTBSERIALNUMBER, TM_SNMP_STRING, 0, {2}},
{tfvar_cstb, TM_SNMP_RONLY, 0, 1, CSTBHARDWAREVERSION, TM_SNMP_INTEGER, 0, {3}},

{tfvar_cstbsoftwarevertable, TM_SNMP_RONLY, 0, 3, CSTBSOFTWAREVERNAME, TM_SNMP_STRING, 0, {4,1,2}},
{tfvar_cstbsoftwarevertable, TM_SNMP_RONLY, 0, 3, CSTBSOFTWAREVERNUMBER, TM_SNMP_INTEGER, 0, {4,1,3}},
{tfvar_cstbsoftwarevertable, TM_SNMP_RONLY, 0, 3, CSTBSOFTWAREVERSTATUS, TM_SNMP_INTEGER, 0, {4,1,4}},
{tfvar_cstbsoftwarevertable, TM_SNMP_RONLY, 0, 3, CSTBSOFTWAREVERSIGNATURE, TM_SNMP_STRING, 0, {4,1,5}},

{tfvar_cstb, TM_SNMP_RONLY, 0, 1, CSTBFIRMWAREBUILDSTRING, TM_SNMP_STRING, 0, {8}}
};

const struct tsSnmpVariable2 tvSnmpCstb1Vars[] = {
{tfvar_cstb1, TM_SNMP_RONLY, 0, 1, CSTBBOUQUETID, TM_SNMP_INTEGER, 0, {1}},
{tfvar_cstb1, TM_SNMP_RONLY, 0, 1, CSTBCASYSTEMID, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstb1, TM_SNMP_RONLY, 0, 1, CSTBSMARTCARDID, TM_SNMP_STRING, 0, {3}},
{tfvar_cstb1, TM_SNMP_RONLY, 0, 1, CSTBSMARTCARDSTATUS, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstb1, TM_SNMP_RONLY, 0, 1, CSTBLASTREPORTBACK, TM_SNMP_STRING, 0, {5}},
{tfvar_cstb1, TM_SNMP_RONLY, 0, 1, CSTBLASTREPORTBACKSTATUS, TM_SNMP_INTEGER, 0, {6}}
};

const struct tsSnmpVariable2 tvSnmpCstb2Vars[] = {
{tfvar_cstb2, TM_SNMP_RONLY, 0, 1, CSTBVODNODEGROUPID, TM_SNMP_STRING, 0, {1}},
{tfvar_cstb2, TM_SNMP_RONLY, 0, 1, CSTBREGIONID, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstb2, TM_SNMP_RONLY, 0, 1, CSTBLEPCODE, TM_SNMP_INTEGER, 0, {3}}
};

const struct tsSnmpVariable2 tvSnmpCstbfatVars[] = {
{tfvar_cstbfat, TM_SNMP_RONLY, 0, 1, CSTBFATMODULATIONTYPE, TM_SNMP_INTEGER, 0, {1}},
{tfvar_cstbfat, TM_SNMP_RONLY, 0, 1, CSTBFATFREQUENCY, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstbfat, TM_SNMP_RONLY, 0, 1, CSTBFATSIGNALLEVEL, TM_SNMP_INTEGER, 0, {3}},
{tfvar_cstbfat, TM_SNMP_RONLY, 0, 1, CSTBFATCARRIERLOCKSTATUS, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstbfat, TM_SNMP_RONLY, 0, 1, CSTBFATSNR, TM_SNMP_INTEGER, 0, {5}},
{tfvar_cstbfat, TM_SNMP_RONLY, 0, 1, CSTBFATPCRLOCKSTATUS, TM_SNMP_INTEGER, 0, {6}},
{tfvar_cstbfat, TM_SNMP_RONLY, 0, 1, CSTBFATPREFECBER, TM_SNMP_INTEGER, 0, {7}},
{tfvar_cstbfat, TM_SNMP_RONLY, 0, 1, CSTBFATSYMBOLRATE, TM_SNMP_INTEGER, 0, {8}}
};

const struct tsSnmpVariable2 tvSnmpCstbccVars[] = {
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCCHANNELTYPE, TM_SNMP_INTEGER, 0, {1}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCAUTHORISATION, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCPURCHASABLE, TM_SNMP_INTEGER, 0, {3}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCPURCHASED, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCPREVIEW, TM_SNMP_INTEGER, 0, {5}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCPARENTALCONTROL, TM_SNMP_INTEGER, 0, {6}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCCHANNEL, TM_SNMP_INTEGER, 0, {7}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCVIDEOPID, TM_SNMP_INTEGER, 0, {8}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCAUDIOPID, TM_SNMP_INTEGER, 0, {9}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCECMPID, TM_SNMP_INTEGER, 0, {10}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCPMTPID, TM_SNMP_INTEGER, 0, {11}},
{tfvar_cstbcc, TM_SNMP_RONLY, 0, 1, CSTBCCSERVICEID, TM_SNMP_INTEGER, 0, {12}}
};

const struct tsSnmpVariable2 tvSnmpCstb5Vars[] = {
{tfvar_cstb5, TM_SNMP_RONLY, 0, 1, CSTBPRIMARYDNSIPADDRTYPE, TM_SNMP_INTEGER, 0, {1}},
{tfvar_cstb5, TM_SNMP_RONLY, 0, 1, CSTBPRIMARYDNSIPADDR, TM_SNMP_STRING, 0, {2}},
{tfvar_cstb5, TM_SNMP_RONLY, 0, 1, CSTBSECONDARYDNSIPADDRTYPE, TM_SNMP_INTEGER, 0, {3}},
{tfvar_cstb5, TM_SNMP_RONLY, 0, 1, CSTBSECONDARYDNSIPADDR, TM_SNMP_STRING, 0, {4}},
{tfvar_cstb5, TM_SNMP_RONLY, 0, 1, CSTBDHCPSRVIPADDRTYPE, TM_SNMP_INTEGER, 0, {6}},
{tfvar_cstb5, TM_SNMP_RONLY, 0, 1, CSTBDHCPSRVIPADDR, TM_SNMP_STRING, 0, {7}},
{tfvar_cstb5, TM_SNMP_RONLY, 0, 1, CSTBOOBDATACHANNELTYPE, TM_SNMP_INTEGER, 0, {9}}
};

const struct tsSnmpVariable2 tvSnmpCstbcmVars[] = {
{tfvar_cstbcm, TM_SNMP_RONLY, 0, 1, CSTBCMIPADDRTYPE, TM_SNMP_INTEGER, 0, {1}},
{tfvar_cstbcm, TM_SNMP_RONLY, 0, 1, CSTBCMIPADDR, TM_SNMP_STRING, 0, {2}},
{tfvar_cstbcm, TM_SNMP_RONLY, 0, 1, CSTBCMRFIFMACADDR, TM_SNMP_STRING, 0, {3}}
};

const struct tsSnmpVariable2 tvSnmpCstbnumtransportstreamsVars[] = {
{tfvar_cstbnumtransportstreams, TM_SNMP_RONLY, 0, 1, CSTBNUMTRANSPORTSTREAMS, TM_SNMP_GAUGE, 0, {2}}
};

const struct tsSnmpVariable2 tvSnmpCstbhostmacaddrVars[] = {
{tfvar_cstbhostmacaddr, TM_SNMP_RONLY, 0, 1, CSTBHOSTMACADDR, TM_SNMP_STRING, 0, {2}}
};

const struct tsSnmpVariable2 tvSnmpCstbieee1394Vars[] = {
{tfvar_cstbieee1394, TM_SNMP_RONLY, 0, 1, CSTBIEEE1394LOOPSTATUS, TM_SNMP_INTEGER, 0, {1}},
{tfvar_cstbieee1394, TM_SNMP_RONLY, 0, 1, CSTBIEEE1394ROOTSTATUS, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstbieee1394, TM_SNMP_RONLY, 0, 1, CSTBIEEE1394CYCLEMASTERSTATUS, TM_SNMP_INTEGER, 0, {3}},
{tfvar_cstbieee1394, TM_SNMP_RONLY, 0, 1, CSTBIEEE1394PORT1CONNSTATUS, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstbieee1394, TM_SNMP_RONLY, 0, 1, CSTBIEEE1394PORT2CONNSTATUS, TM_SNMP_INTEGER, 0, {5}},
{tfvar_cstbieee1394, TM_SNMP_RONLY, 0, 1, CSTBIEEE1394TOTALNUMNODES, TM_SNMP_INTEGER, 0, {6}}
};

const struct tsSnmpVariable2 tvSnmpCstbdviVars[] = {
{tfvar_cstbdvi, TM_SNMP_RONLY, 0, 1, CSTBDVICONNSTATUS, TM_SNMP_INTEGER, 0, {1}},
{tfvar_cstbdvi, TM_SNMP_RONLY, 0, 1, CSTBDVIHOSTHDCPSTATUS, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstbdvi, TM_SNMP_RONLY, 0, 1, CSTBDVIDEVICEHDCPSTATUS, TM_SNMP_INTEGER, 0, {3}},
{tfvar_cstbdvi, TM_SNMP_RONLY, 0, 1, CSTBDVIHORIZLINES, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstbdvi, TM_SNMP_RONLY, 0, 1, CSTBDVIVERTLINES, TM_SNMP_INTEGER, 0, {5}},
{tfvar_cstbdvi, TM_SNMP_RONLY, 0, 1, CSTBDVISCANRATE, TM_SNMP_INTEGER, 0, {6}},
{tfvar_cstbdvi, TM_SNMP_RONLY, 0, 1, CSTBDVIASPECTRATIO, TM_SNMP_INTEGER, 0, {7}},
{tfvar_cstbdvi, TM_SNMP_RONLY, 0, 1, CSTBDVISCANTYPE, TM_SNMP_INTEGER, 0, {8}}
};

const struct tsSnmpVariable2 tvSnmpCstbsoftwarevertableVars[] = {
{tfvar_cstbsoftwarevertable, TM_SNMP_RONLY, 0, 1, CSTBSOFTWAREVERNAME, TM_SNMP_STRING, 0, {2}},
{tfvar_cstbsoftwarevertable, TM_SNMP_RONLY, 0, 1, CSTBSOFTWAREVERNUMBER, TM_SNMP_INTEGER, 0, {3}},
{tfvar_cstbsoftwarevertable, TM_SNMP_RONLY, 0, 1, CSTBSOFTWAREVERSTATUS, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstbsoftwarevertable, TM_SNMP_RONLY, 0, 1, CSTBSOFTWAREVERSIGNATURE, TM_SNMP_STRING, 0, {5}}
};

const struct tsSnmpVariable2 tvSnmpCstbdvbsiinfotableVars[] = {
{tfvar_cstbdvbsiinfotable, TM_SNMP_RONLY, 0, 1, CSTBODVBSIINFOVERNUM, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstbdvbsiinfotable, TM_SNMP_RONLY, 0, 1, CSTBDVBSIINFODATETIME, TM_SNMP_STRING, 0, {3}}
};

const struct tsSnmpVariable2 tvSnmpCstbmemorytableVars[] = {
{tfvar_cstbmemorytable, TM_SNMP_RONLY, 0, 1, CSTBMEMORYTYPE, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstbmemorytable, TM_SNMP_RONLY, 0, 1, CSTBMEMORYSIZE, TM_SNMP_INTEGER, 0, {3}}
};

const struct tsSnmpVariable2 tvSnmpCstbfipstableVars[] = {
{tfvar_cstbfipstable, TM_SNMP_RONLY, 0, 1, CSTBFIPSCODE, TM_SNMP_STRING, 0, {2}},
{tfvar_cstbfipstable, TM_SNMP_RONLY, 0, 1, CSTBFIPSSUBDIV, TM_SNMP_INTEGER, 0, {3}}
};

const struct tsSnmpVariable2 tvSnmpCstboobaddrtableVars[] = {
{tfvar_cstboobaddrtable, TM_SNMP_RONLY, 0, 1, CSTBOOBADDROOBTABID, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstboobaddrtable, TM_SNMP_RONLY, 0, 1, CSTBOOBADDROOBPID, TM_SNMP_INTEGER, 0, {3}},
{tfvar_cstboobaddrtable, TM_SNMP_RONLY, 0, 1, CSTBOOBADDRIPADDRTYPE, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstboobaddrtable, TM_SNMP_RONLY, 0, 1, CSTBOOBADDRIPADDR, TM_SNMP_STRING, 0, {5}},
{tfvar_cstboobaddrtable, TM_SNMP_RONLY, 0, 1, CSTBOOBADDRPORT, TM_SNMP_INTEGER, 0, {6}},
{tfvar_cstboobaddrtable, TM_SNMP_RONLY, 0, 1, CSTBOOBDSGTUNNELIDX, TM_SNMP_INTEGER, 0, {7}}
};

const struct tsSnmpVariable2 tvSnmpCstboigtableVars[] = {
{tfvar_cstboigtable, TM_SNMP_RONLY, 0, 1, CSTBOIGIPADDRTYPE, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstboigtable, TM_SNMP_RONLY, 0, 1, CSTBOIGIPADDR, TM_SNMP_STRING, 0, {3}},
{tfvar_cstboigtable, TM_SNMP_RONLY, 0, 1, CSTBOIGSTATUS, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstboigtable, TM_SNMP_RONLY, 0, 1, CSTBOIGLASTACCESS, TM_SNMP_STRING, 0, {5}}
};

const struct tsSnmpVariable2 tvSnmpCstboobemmtableVars[] = {
{tfvar_cstboobemmtable, TM_SNMP_RONLY, 0, 1, CSTBOOBEMMIPADDRTYPE, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstboobemmtable, TM_SNMP_RONLY, 0, 1, CSTBOOBEMMIPADDR, TM_SNMP_STRING, 0, {3}},
{tfvar_cstboobemmtable, TM_SNMP_RONLY, 0, 1, CSTBOOBEMMPORT, TM_SNMP_INTEGER, 0, {4}},
{tfvar_cstboobemmtable, TM_SNMP_RONLY, 0, 1, CSTBOOBEMMDSGTUNNELIDX, TM_SNMP_INTEGER, 0, {5}}
};

const struct tsSnmpVariable2 tvSnmpCstbtrapaddrtableVars[] = {
{tfvar_cstbtrapaddrtable, TM_SNMP_RONLY, 0, 1, CSTBTRAPADDRIPADDRTYPE, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstbtrapaddrtable, TM_SNMP_RONLY, 0, 1, CSTBTRAPADDRIPADDR, TM_SNMP_STRING, 0, {3}}
};

const struct tsSnmpVariable2 tvSnmpCstbdsgtunneltableVars[] = {
{tfvar_cstbdsgtunneltable, TM_SNMP_RONLY, 0, 1, CSTBDSGTUNNELADDR, TM_SNMP_STRING, 0, {2}}
};

const struct tsSnmpVariable2 tvSnmpCstbmulticasttableVars[] = {
{tfvar_cstbmulticasttable, TM_SNMP_RONLY, 0, 1, CSTBMULTICASTIPADDRTYPE, TM_SNMP_INTEGER, 0, {2}},
{tfvar_cstbmulticasttable, TM_SNMP_RONLY, 0, 1, CSTBMULTICASTIPADDR, TM_SNMP_STRING, 0, {3}}
};

#endif

#ifdef SNMP_USED
const struct tsSnmpVariable tvSnmpMorstbmibVars[] = {
    {tfvar_mstbversioninfo, TM_SNMP_RONLY, 0, 2, MSTBSTBMODELNUMBER, TM_SNMP_INTEGER, 0, {1,1}},
    {tfvar_mstbversioninfo, TM_SNMP_RONLY, 0, 2, MSTBSTBSERIALNUMBER, TM_SNMP_STRING, 0, {1,2}},
    {tfvar_mstbversioninfo, TM_SNMP_RONLY, 0, 2, MSTBHARDWAREVERSION, TM_SNMP_INTEGER, 0, {1,3}},
    {tfvar_mstbsoftwarevertable, TM_SNMP_RONLY, 0, 4, MSTBSOFTWAREVERNAME, TM_SNMP_STRING, 0, {1,4,1,2}},
    {tfvar_mstbsoftwarevertable, TM_SNMP_RONLY, 0, 4, MSTBSOFTWAREVERNUMBER, TM_SNMP_INTEGER, 0, {1,4,1,3}},
    {tfvar_mstbsoftwarevertable, TM_SNMP_RONLY, 0, 4, MSTBSOFTWAREVERSTATUS, TM_SNMP_INTEGER, 0, {1,4,1,4}},
    {tfvar_mstbsoftwarevertable, TM_SNMP_RONLY, 0, 4, MSTBSOFTWAREVERSIGNATURE, TM_SNMP_STRING, 0, {1,4,1,5}},
    {tfvar_mstbversioninfo, TM_SNMP_RONLY, 0, 2, MSTBFIRMWAREBUILDSTRING, TM_SNMP_STRING, 0, {1,5}},
    {tfvar_mstbcainfo, TM_SNMP_RONLY, 0, 2, MSTBBOUQUETID, TM_SNMP_INTEGER, 0, {2,1}},
    {tfvar_mstbcainfo, TM_SNMP_RONLY, 0, 2, MSTBCASYSTEMID, TM_SNMP_INTEGER, 0, {2,2}},
    {tfvar_mstbcainfo, TM_SNMP_RONLY, 0, 2, MSTBSMARTCARDID, TM_SNMP_STRING, 0, {2,3}},
    {tfvar_mstbcainfo, TM_SNMP_RONLY, 0, 2, MSTBSMARTCARDSTATUS, TM_SNMP_INTEGER, 0, {2,4}},
    {tfvar_mstbcainfo, TM_SNMP_RONLY, 0, 2, MSTBLASTREPORTBACK, TM_SNMP_STRING, 0, {2,5}},
    {tfvar_mstbcainfo, TM_SNMP_RONLY, 0, 2, MSTBLASTREPORTBACKSTATUS, TM_SNMP_INTEGER, 0, {2,6}},
    {tfvar_mstbcainfo, TM_SNMP_RONLY, 0, 2, MSTBCAPERSONALBITS, TM_SNMP_STRING, 0, {2,7}},
    {tfvar_mstbmemorytable, TM_SNMP_RONLY, 0, 4, MSTBMEMORYTYPE, TM_SNMP_INTEGER, 0, {3,1,1,2}},
    {tfvar_mstbmemorytable, TM_SNMP_RONLY, 0, 4, MSTBMEMORYSIZE, TM_SNMP_INTEGER, 0, {3,1,1,3}},
    {tfvar_mstblocalinfo, TM_SNMP_RONLY, 0, 2, MSTBREGIONID, TM_SNMP_INTEGER, 0, {4,1}},
    {tfvar_mstboobaddrtable, TM_SNMP_RONLY, 0, 4, MSTBOOBADDROOBTABID, TM_SNMP_INTEGER, 0, {4,2,1,2}},
    {tfvar_mstboobaddrtable, TM_SNMP_RONLY, 0, 4, MSTBOOBADDROOBPID, TM_SNMP_INTEGER, 0, {4,2,1,3}},
    {tfvar_mstboobaddrtable, TM_SNMP_RONLY, 0, 4, MSTBOOBADDRIPADDRTYPE, TM_SNMP_INTEGER, 0, {4,2,1,4}},
    {tfvar_mstboobaddrtable, TM_SNMP_RONLY, 0, 4, MSTBOOBADDRIPADDR, TM_SNMP_STRING, 0, {4,2,1,5}},
    {tfvar_mstboobaddrtable, TM_SNMP_RONLY, 0, 4, MSTBOOBADDRPORT, TM_SNMP_INTEGER, 0, {4,2,1,6}},
    {tfvar_mstboobemmtable, TM_SNMP_RONLY, 0, 4, MSTBOOBEMMIPADDRTYPE, TM_SNMP_INTEGER, 0, {4,3,1,2}},
    {tfvar_mstboobemmtable, TM_SNMP_RONLY, 0, 4, MSTBOOBEMMIPADDR, TM_SNMP_STRING, 0, {4,3,1,3}},
    {tfvar_mstboobemmtable, TM_SNMP_RONLY, 0, 4, MSTBOOBEMMPORT, TM_SNMP_INTEGER, 0, {4,3,1,4}},
    {tfvar_mstbservertable, TM_SNMP_RONLY, 0, 4, MSTBSERVERTYPE, TM_SNMP_INTEGER, 0, {4,4,1,2}},
    {tfvar_mstbservertable, TM_SNMP_RONLY, 0, 4, MSTBSERVERIPADDRTYPE, TM_SNMP_INTEGER, 0, {4,4,1,3}},
    {tfvar_mstbservertable, TM_SNMP_RONLY, 0, 4, MSTBSERVERIPADDR, TM_SNMP_STRING, 0, {4,4,1,4}},
    {tfvar_mstbservertable, TM_SNMP_RONLY, 0, 4, MSTBSERVERSTATUS, TM_SNMP_INTEGER, 0, {4,4,1,5}},
    {tfvar_mstbservertable, TM_SNMP_RONLY, 0, 4, MSTBSERVERLASTACCESS, TM_SNMP_STRING, 0, {4,4,1,6}},
    {tfvar_mstbfattable, TM_SNMP_RONLY, 0, 4, MSTBFATMODULATIONTYPE, TM_SNMP_INTEGER, 0, {5,1,1,2}},
    {tfvar_mstbfattable, TM_SNMP_RONLY, 0, 4, MSTBFATFREQUENCY, TM_SNMP_INTEGER, 0, {5,1,1,3}},
    {tfvar_mstbfattable, TM_SNMP_RONLY, 0, 4, MSTBFATSIGNALLEVEL, TM_SNMP_INTEGER, 0, {5,1,1,4}},
    {tfvar_mstbfattable, TM_SNMP_RONLY, 0, 4, MSTBFATCARRIERLOCKSTATUS, TM_SNMP_INTEGER, 0, {5,1,1,5}},
    {tfvar_mstbfattable, TM_SNMP_RONLY, 0, 4, MSTBFATSNR, TM_SNMP_INTEGER, 0, {5,1,1,6}},
    {tfvar_mstbfattable, TM_SNMP_RONLY, 0, 4, MSTBFATPREFECBER, TM_SNMP_INTEGER, 0, {5,1,1,7}},
    {tfvar_mstbfattable, TM_SNMP_RONLY, 0, 4, MSTBFATSYMBOLRATE, TM_SNMP_INTEGER, 0, {5,1,1,8}},
    {tfvar_mstbstbnetworkinfotable, TM_SNMP_RONLY, 0, 4, MSTBPRIMARYDNSIPADDRTYPE, TM_SNMP_INTEGER, 0, {6,1,1,2}},
    {tfvar_mstbstbnetworkinfotable, TM_SNMP_RONLY, 0, 4, MSTBPRIMARYDNSIPADDR, TM_SNMP_STRING, 0, {6,1,1,3}},
    {tfvar_mstbstbnetworkinfotable, TM_SNMP_RONLY, 0, 4, MSTBSECONDARYDNSIPADDRTYPE, TM_SNMP_INTEGER, 0, {6,1,1,4}},
    {tfvar_mstbstbnetworkinfotable, TM_SNMP_RONLY, 0, 4, MSTBSECONDARYDNSIPADDR, TM_SNMP_STRING, 0, {6,1,1,5}},
    {tfvar_mstbstbnetworkinfotable, TM_SNMP_RONLY, 0, 4, MSTBDHCPSRVIPADDRTYPE, TM_SNMP_INTEGER, 0, {6,1,1,6}},
    {tfvar_mstbstbnetworkinfotable, TM_SNMP_RONLY, 0, 4, MSTBDHCPSRVIPADDR, TM_SNMP_STRING, 0, {6,1,1,7}},
    {tfvar_mstbmulticasttable, TM_SNMP_RONLY, 0, 4, MSTBMULTICASTIPADDRTYPE, TM_SNMP_INTEGER, 0, {6,2,1,2}},
    {tfvar_mstbmulticasttable, TM_SNMP_RONLY, 0, 4, MSTBMULTICASTIPADDR, TM_SNMP_STRING, 0, {6,2,1,3}},
    {tfvar_mstbtrapaddrtable, TM_SNMP_RONLY, 0, 4, MSTBTRAPADDRIPADDRTYPE, TM_SNMP_INTEGER, 0, {6,3,1,2}},
    {tfvar_mstbtrapaddrtable, TM_SNMP_RONLY, 0, 4, MSTBTRAPADDRIPADDR, TM_SNMP_STRING, 0, {6,3,1,3}},
    {tfvar_mstbdvbsiinfotable, TM_SNMP_RONLY, 0, 4, MSTBODVBSIINFOVERNUM, TM_SNMP_INTEGER, 0, {7,1,1,2}},
    {tfvar_mstbdvbsiinfotable, TM_SNMP_RONLY, 0, 4, MSTBDVBSIINFODATETIME, TM_SNMP_STRING, 0, {7,1,1,3}},
    {tfvar_mstbdvbsiinfo, TM_SNMP_RONLY, 0, 2, MSTBNUMBATTRANSPORTSTREAMS, TM_SNMP_GAUGE, 0, {7,2}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBCATALOGUEID, TM_SNMP_INTEGER, 0, {8,1}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODSERVICEGROUPID, TM_SNMP_INTEGER, 0, {8,2}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODSRMLASTSESSIONSTATUS, TM_SNMP_INTEGER, 0, {8,3}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODSRMLASTSESSIONID, TM_SNMP_STRING, 0, {8,4}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODCONTROLLASTSESSIONSTATUS, TM_SNMP_INTEGER, 0, {8,5}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODCONTROLLASTSESSIONID, TM_SNMP_STRING, 0, {8,6}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODSTARTOFLASTSESSIONDATETIME, TM_SNMP_STRING, 0, {8,7}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODENDOFLASTSESSIONDATETIME, TM_SNMP_STRING, 0, {8,8}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODBARKERTSID, TM_SNMP_INTEGER, 0, {8,9}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODSESSIONFAILURESCOUNT, TM_SNMP_COUNTER, 0, {8,20}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODLASTMODULATIONTYPE, TM_SNMP_INTEGER, 0, {8,21}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODLASTFREQUENCY, TM_SNMP_INTEGER, 0, {8,22}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODLASTSYMBOLRATE, TM_SNMP_INTEGER, 0, {8,23}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODLASTTSID, TM_SNMP_INTEGER, 0, {8,24}},
    {tfvar_mstbvodinfo, TM_SNMP_RONLY, 0, 2, MSTBVODLASTSERVICEID, TM_SNMP_INTEGER, 0, {8,25}},
    {tfvar_mstbhdmistatus, TM_SNMP_RONLY, 0, 2, MSTBHDMICONNSTATUS, TM_SNMP_INTEGER, 0, {10,1}},
    {tfvar_mstbhdmistatus, TM_SNMP_RONLY, 0, 2, MSTBHDMIHOSTHDCPSTATUS, TM_SNMP_INTEGER, 0, {10,2}},
    {tfvar_mstbhdmistatus, TM_SNMP_RONLY, 0, 2, MSTBHDMIDEVICEHDCPSTATUS, TM_SNMP_INTEGER, 0, {10,3}},
    {tfvar_mstbhdmistatus, TM_SNMP_RONLY, 0, 2, MSTBHDMIHORIZLINES, TM_SNMP_INTEGER, 0, {10,4}},
    {tfvar_mstbhdmistatus, TM_SNMP_RONLY, 0, 2, MSTBHDMIVERTLINES, TM_SNMP_INTEGER, 0, {10,5}},
    {tfvar_mstbhdmistatus, TM_SNMP_RONLY, 0, 2, MSTBHDMISCANRATE, TM_SNMP_INTEGER, 0, {10,6}},
    {tfvar_mstbhdmistatus, TM_SNMP_RONLY, 0, 2, MSTBHDMIASPECTRATIO, TM_SNMP_INTEGER, 0, {10,7}},
    {tfvar_mstbhdmistatus, TM_SNMP_RONLY, 0, 2, MSTBHDMISCANTYPE, TM_SNMP_INTEGER, 0, {10,8}}
};
#endif /* SNMP_USED */

const struct tsSnmpSubtree tvSnmpSubtrees[] = {

#ifdef SNMP_USED
    {(struct tsSnmpVariable *)tvSnmpMorstbmibVars,
     {1,3,6,1,4,1,1855,2,64,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
     sizeof(tvSnmpMorstbmibVars)/sizeof(*tvSnmpMorstbmibVars),
     sizeof(*tvSnmpMorstbmibVars), 10, {'\0'}}
     ,
#endif /* SNMP_USED */

    {(struct tsSnmpVariable *) tvSnmpSysVars, {TM_MIB, 1}, sizeof (tvSnmpSysVars) / sizeof (*tvSnmpSysVars),
     sizeof (*tvSnmpSysVars),
     7, {'\0'}}
    ,

    {(struct tsSnmpVariable *) tvSnmpSysOrVars, {TM_MIB, 1, 9, 1}, sizeof (tvSnmpSysOrVars) / sizeof (*tvSnmpSysOrVars),
     sizeof (*tvSnmpSysOrVars),
     9, {'\0'}}
    ,


    {(struct tsSnmpVariable *) tvSnmpIfaceVars, {TM_MIB, 2}, sizeof (tvSnmpIfaceVars) / sizeof (*tvSnmpIfaceVars),
     sizeof (*tvSnmpIfaceVars),
     7, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpAtVars, {TM_MIB, 3, 1, 1}, sizeof (tvSnmpAtVars) / sizeof (*tvSnmpAtVars),
     sizeof (*tvSnmpAtVars),
     9, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpIpVars, {TM_MIB, 4}, sizeof (tvSnmpIpVars) / sizeof (*tvSnmpIpVars),
     sizeof (*tvSnmpIpVars),
     7, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpIcmpVars, {TM_MIB, 5}, sizeof (tvSnmpIcmpVars) / sizeof (*tvSnmpIcmpVars),
     sizeof (*tvSnmpIcmpVars),
     7, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpTcpVars, {TM_MIB, 6}, sizeof (tvSnmpTcpVars) / sizeof (*tvSnmpTcpVars),
     sizeof (*tvSnmpTcpVars),
     7, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpUdpVars, {TM_MIB, 7}, sizeof (tvSnmpUdpVars) / sizeof (*tvSnmpUdpVars),
     sizeof (*tvSnmpUdpVars),
     7, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpUdpListenerVars, {TM_MIB, 7, 5, 1}, sizeof (tvSnmpUdpListenerVars) / sizeof (*tvSnmpUdpListenerVars),
     sizeof (*tvSnmpUdpListenerVars),
     9, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpVars, {TM_MIB, 11}, sizeof (tvSnmpVars) / sizeof (*tvSnmpVars),
     sizeof (*tvSnmpVars),
     7, {'\0'}}
#ifdef NORTH_AMERICAN_CABLE
	,
    {(struct tsSnmpVariable *)tvSnmpDiagVars, {1,3,6,1,4,1,1855,2,64,1,1}, 
	sizeof(tvSnmpDiagVars)/sizeof(*tvSnmpDiagVars),
	sizeof(*tvSnmpDiagVars),11, {'\0'}}
	,
    {(struct tsSnmpVariable *)tvSnmpCstbVars, {1,3,6,1,4,1,1855,2,64,2,1}, 
	sizeof(tvSnmpCstbVars)/sizeof(*tvSnmpCstbVars),
	sizeof(*tvSnmpCstbVars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbsoftwarevertableVars, {1,3,6,1,4,1,1855,2,64,2,1,4,1}, 
	sizeof(tvSnmpCstbsoftwarevertableVars)/sizeof(*tvSnmpCstbsoftwarevertableVars),
	sizeof(*tvSnmpCstbsoftwarevertableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstb1Vars, {1,3,6,1,4,1,1855,2,64,2,2}, 
	sizeof(tvSnmpCstb1Vars)/sizeof(*tvSnmpCstb1Vars),
	sizeof(*tvSnmpCstb1Vars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbhostmacaddrVars, {1,3,6,1,4,1,1855,2,64,2,3}, 
	sizeof(tvSnmpCstbhostmacaddrVars)/sizeof(*tvSnmpCstbhostmacaddrVars),
	sizeof(*tvSnmpCstbhostmacaddrVars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbmemorytableVars, {1,3,6,1,4,1,1855,2,64,2,3,1,1}, 
	sizeof(tvSnmpCstbmemorytableVars)/sizeof(*tvSnmpCstbmemorytableVars),
	sizeof(*tvSnmpCstbmemorytableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstb2Vars, {1,3,6,1,4,1,1855,2,64,2,4}, 
	sizeof(tvSnmpCstb2Vars)/sizeof(*tvSnmpCstb2Vars),
	sizeof(*tvSnmpCstb2Vars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbfipstableVars, {1,3,6,1,4,1,1855,2,64,2,4,4,1}, 
	sizeof(tvSnmpCstbfipstableVars)/sizeof(*tvSnmpCstbfipstableVars),
	sizeof(*tvSnmpCstbfipstableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstboobaddrtableVars, {1,3,6,1,4,1,1855,2,64,2,4,5,1}, 
	sizeof(tvSnmpCstboobaddrtableVars)/sizeof(*tvSnmpCstboobaddrtableVars),
	sizeof(*tvSnmpCstboobaddrtableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstboigtableVars, {1,3,6,1,4,1,1855,2,64,2,4,6,1}, 
	sizeof(tvSnmpCstboigtableVars)/sizeof(*tvSnmpCstboigtableVars),
	sizeof(*tvSnmpCstboigtableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstboobemmtableVars, {1,3,6,1,4,1,1855,2,64,2,4,7,1}, 
	sizeof(tvSnmpCstboobemmtableVars)/sizeof(*tvSnmpCstboobemmtableVars),
	sizeof(*tvSnmpCstboobemmtableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbtrapaddrtableVars, {1,3,6,1,4,1,1855,2,64,2,4,8,1}, 
	sizeof(tvSnmpCstbtrapaddrtableVars)/sizeof(*tvSnmpCstbtrapaddrtableVars),
	sizeof(*tvSnmpCstbtrapaddrtableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbfatVars, {1,3,6,1,4,1,1855,2,64,2,5}, 
	sizeof(tvSnmpCstbfatVars)/sizeof(*tvSnmpCstbfatVars),
	sizeof(*tvSnmpCstbfatVars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbccVars, {1,3,6,1,4,1,1855,2,64,2,6}, 
	sizeof(tvSnmpCstbccVars)/sizeof(*tvSnmpCstbccVars),
	sizeof(*tvSnmpCstbccVars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstb5Vars, {1,3,6,1,4,1,1855,2,64,2,7}, 
	sizeof(tvSnmpCstb5Vars)/sizeof(*tvSnmpCstb5Vars),
	sizeof(*tvSnmpCstb5Vars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbmulticasttableVars, {1,3,6,1,4,1,1855,2,64,2,7,8,1}, 
	sizeof(tvSnmpCstbmulticasttableVars)/sizeof(*tvSnmpCstbmulticasttableVars),
	sizeof(*tvSnmpCstbmulticasttableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbdsgtunneltableVars, {1,3,6,1,4,1,1855,2,64,2,7,10,1}, 
	sizeof(tvSnmpCstbdsgtunneltableVars)/sizeof(*tvSnmpCstbdsgtunneltableVars),
	sizeof(*tvSnmpCstbdsgtunneltableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbcmVars, {1,3,6,1,4,1,1855,2,64,2,8}, 
	sizeof(tvSnmpCstbcmVars)/sizeof(*tvSnmpCstbcmVars),
	sizeof(*tvSnmpCstbcmVars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbnumtransportstreamsVars, {1,3,6,1,4,1,1855,2,64,2,10}, 
	sizeof(tvSnmpCstbnumtransportstreamsVars)/sizeof(*tvSnmpCstbnumtransportstreamsVars),
	sizeof(*tvSnmpCstbnumtransportstreamsVars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbdvbsiinfotableVars, {1,3,6,1,4,1,1855,2,64,2,10,1,1}, 
	sizeof(tvSnmpCstbdvbsiinfotableVars)/sizeof(*tvSnmpCstbdvbsiinfotableVars),
	sizeof(*tvSnmpCstbdvbsiinfotableVars),13, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbieee1394Vars, {1,3,6,1,4,1,1855,2,64,2,11}, 
	sizeof(tvSnmpCstbieee1394Vars)/sizeof(*tvSnmpCstbieee1394Vars),
	sizeof(*tvSnmpCstbieee1394Vars),11, {'\0'}},
    {(struct tsSnmpVariable *)tvSnmpCstbdviVars, {1,3,6,1,4,1,1855,2,64,2,12}, 
	sizeof(tvSnmpCstbdviVars)/sizeof(*tvSnmpCstbdviVars),
	sizeof(*tvSnmpCstbdviVars),11, {'\0'}}
#endif /* NORTH_AMERICAN_CABLE */
#ifdef TM_SNMP_AGENT_V3
    ,
    {(struct tsSnmpVariable *) tvSnmpSerialNoVars, {TM_SNMP_SNMP_SET_SERIALNO}, sizeof (tvSnmpSerialNoVars) / sizeof (*tvSnmpSerialNoVars),
     sizeof (*tvSnmpSerialNoVars),
     9/*TM_SNMP_VACM_TABLES_LEN - 1*/, {'\0'}}
    ,

    {(struct tsSnmpVariable *) tvSnmpEngineVars, {TM_SNMP_ENGINE_GROUP}, sizeof (tvSnmpEngineVars) / sizeof (*tvSnmpEngineVars),
     sizeof (*tvSnmpEngineVars),
     TM_SNMP_ENGINE_GROUP_LEN, {'\0'}}
    ,


    {(struct tsSnmpVariable *) tvSnmpMpdStatsVars, {TM_SNMP_SNMP_MPD_GROUP}, sizeof (tvSnmpMpdStatsVars) / sizeof (*tvSnmpMpdStatsVars),
     sizeof (*tvSnmpMpdStatsVars),
     TM_SNMP_SNMP_MPD_GROUP_LENGTH, {'\0'}}
    ,


    {(struct tsSnmpVariable *) tvSnmpUsmStatsVars, {TM_SNMP_USM_STATS_GROUP}, sizeof (tvSnmpUsmStatsVars) / sizeof (*tvSnmpUsmStatsVars),
     sizeof (*tvSnmpUsmStatsVars),
     TM_SNMP_USM_STATS_GROUP_LEN, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpUsmUserVars, {TM_SNMP_USM_USER, 1}, sizeof (tvSnmpUsmUserVars) / sizeof (*tvSnmpUsmUserVars),
     sizeof (*tvSnmpUsmUserVars),
     TM_SNMP_USM_STATS_GROUP_LEN, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpUsmUserTableVars, {TM_SNMP_USM_USERTABLE_ENTRY}, sizeof (tvSnmpUsmUserTableVars) / sizeof (*tvSnmpUsmUserTableVars),
     sizeof (*tvSnmpUsmUserTableVars),
     TM_SNMP_USM_USERTABLE_LEN, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpVacmContextTableVars, {TM_SNMP_VACM_CONTEXT_ENTRY}, sizeof (tvSnmpVacmContextTableVars) / sizeof (*tvSnmpVacmContextTableVars),
     sizeof (*tvSnmpVacmContextTableVars),
     TM_SNMP_VACM_TABLES_LEN, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpVacmSec2GroupTableVars, {TM_SNMP_VACM_SEC2GROUP_ENTRY}, sizeof (tvSnmpVacmSec2GroupTableVars) / sizeof (*tvSnmpVacmSec2GroupTableVars),
     sizeof (*tvSnmpVacmSec2GroupTableVars),
     TM_SNMP_VACM_TABLES_LEN, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpVacmAccessTableVars, {TM_SNMP_VACM_ACCESS_ENTRY}, sizeof (tvSnmpVacmAccessTableVars) / sizeof (*tvSnmpVacmAccessTableVars),
     sizeof (*tvSnmpVacmAccessTableVars),
     TM_SNMP_VACM_TABLES_LEN, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpVacmMibViewsVars, {TM_SNMP_VACM_MIB_VIEWS, 1}, sizeof (tvSnmpVacmMibViewsVars) / sizeof (*tvSnmpVacmMibViewsVars),
     sizeof (*tvSnmpVacmMibViewsVars),
     TM_SNMP_VACM_TABLES_LEN - 1, {'\0'}}
    ,
    {(struct tsSnmpVariable *) tvSnmpVacmViewFamilyTableVars, {TM_SNMP_VACM_MIB_VIEW_FAM_ENTRY}, sizeof (tvSnmpVacmViewFamilyTableVars) / sizeof (*tvSnmpVacmViewFamilyTableVars),
     sizeof (*tvSnmpVacmViewFamilyTableVars),
     TM_SNMP_VACM_FAMILYTABLE_LEN, {'\0'}}

#endif /* SNMP_AGENT_V3 */
};


#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRVARS_H_ */
