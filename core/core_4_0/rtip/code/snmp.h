/*                                                                      */
/* SNMP.H - defines for SNMP                                            */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */

/* ********************************************************************   */
/* snmp.h - strequ, oidequ                                                */

#ifndef __SNMP__
#define __SNMP__ 1

#define SUPPORT_GET_BULK 1   /* DO NOT CHANGE */

#define USE_OFFSET 0        /* DO NOT CHANGE */

#define DEBUG_SNMP 0        /* if set, extra info for errors will be */
                            /* display via DEBUG_ERROR   */
#define SNMPV2_DUMP_PACKETS 0

#if(DEBUG_SNMP)
#define SNMP_SAY(A,B,C,D) DEBUG_ERROR(A,B,C,D)
#else
#define SNMP_SAY(A,B,C,D) 
#endif

#if (INCLUDE_SNMPV2)
    #define SNMP_MAX_VERSION    2
#else
    #define SNMP_MAX_VERSION    0
#endif


/* strequ - return TRUE if strings x and y are the same           */
#define strequ(x,y) (tc_strcmp((x), (y)) == 0)  

#if !defined (__OID__)
/*****************************************************************
 This is also defined in RTIP.H, - needed for the definition of
 EDEVTABLE.
 *****************************************************************/
/* ********************************************************************     */
/* internal representation of an ASN.1 object id (a1readoid and l1writeoid */
/* convert from ASN.1 to internal and vice versa)                           */
#define SMAXOBJID   32      /* max # of sub object ids  */
#define OBJSUBIDTYPE word   /* type of sub object ids   */
struct oid              
{
    OBJSUBIDTYPE id[SMAXOBJID]; /* array of sub-identifiers     */
    word         len;           /* length of this object id */
};
typedef struct oid * POID;
#define __OID__
#endif

/* ********************************************************************   */
/* the following is used to aid in declaring OID addresses                */
#if !defined(__MIB_OID__)
#define __MIB_OID__
/*
 * This declaration is needed by xnconf.h, but INCLUDE_SNMP
 * is actually defined in xnconf...
 */
#define MIB_OID             0x2b,6,1,2,1
#define MIB_OID_SIZ         5
#endif
struct asn1_object
{
    byte   type;
    dword  len;
    PFVOID value;
};

#define V2_MIB_OID     0x2b,6,1,6,3
#define V2_MIB_OID_SIZ 5

/* we define this OID since we will use it elsewhere   */
#define SYSUPTIME_OID {{MIB_OID, 1, 3, 0}, MIB_OID_SIZ + 3}

#define SNMPTRAPOID_OID {{V2_MIB_OID,1,1,4,1},V2_MIB_OID_SIZ+4}

#define SNMPTRAP_COLDSTART_OID {{V2_MIB_OID,1,1,5,1},V2_MIB_OID_SIZ+4}
#define SNMPTRAP_WARMSTART_OID {{V2_MIB_OID,1,1,5,2},V2_MIB_OID_SIZ+4}
#define SNMPTRAP_LINKDOWN_OID {{V2_MIB_OID,1,1,5,3},V2_MIB_OID_SIZ+4}
#define SNMPTRAP_LINKUP_OID {{V2_MIB_OID,1,1,5,4},V2_MIB_OID_SIZ+4}
#define SNMPTRAP_AUTHFAIL_OID {{V2_MIB_OID,1,1,5,5},V2_MIB_OID_SIZ+4}
#define SNMPTRAP_EGPLOSS_OID {{V2_MIB_OID,1,1,5,6},V2_MIB_OID_SIZ+4}


#if (INCLUDE_SNMPV2)
/* ********************************************************************   */
/* format of part of SNMPV2u message (in same place as community name     */
/* for V1 and V2)                                                         */
struct snmpv2u_info_hdr
{
    byte  model; /* always 1 for this standard */
    byte  qos;   /* Quality of Service -- low 2 bits determine authentication
                    and privacy.  
                    Bit 0-2
                    0 = no authentication, no privacy
                    1 = authentication, no privacy
                    2 = authentication and privacys
                    Bit 3 specifies whether or not a REPORT PDU is allowed. 
                    0 = REPORT PDU not allowed
                    1 = REPORT PDU allowed
                    Note that REPORT PDUs are not supported. */
    char  agentID[12];   /* An agent's unique identifier.  Is set to the agent's
                                 IP address upon startup. */                                
                         /* These two fields are char arrays because they
                            are not on a mod 4 boundary */
    char agentBoots[4];  /* The number of times an agent has rebooted -- we
                                 always set this to zero. */
    char agentTime[4];   /* The number of seconds since last reboot. */
    dword maxSize;       /* The maximum packet size the agent can receive. */
};

struct snmpv2u_info
{
    struct snmpv2u_info_hdr *hdr;

    byte   userLen;
    PFCHAR userName;
    byte   authLen;
    PFBYTE authDigest;
    PFBYTE contextSelector;
    byte   contextLen;
};

struct snmpv2u_user_entry
{
    char username[CFG_V2_USR_LEN];
    char password[CFG_V2_PASS_LEN];
    byte authkey[16];
};
#endif      /* SNMP V2 */

/* ********************************************************************   */
/* ENTERPRISE_OID is the object id returned as sysObjectOID to identify
 * the system:
 * ..enterprises.nds(1855).ndsProducts(1).ndsBroadcastEquipment(1).stb(99)
 * ENTERPRISE_OID_SIZ is the number of elements in the object id.
 * Note that the first 2 subIds are pre-compacted (it's how they get sent
 * in the BER), so that ENTERPRISE_OID_SIZ is actually one smaller than
 * the number of subIds as displayed/printed.
 */

                          /* 1.3.6.1.4.1.1855.1.1.99 */
#define ENTERPRISE_OID      0x2b,6,1,4,1,1855,1,1,99
#define ENTERPRISE_OID_SIZ  9

/* checks if the lengths of the oid's are the same, then checks   */
/* the contents of the oid's                                      */
#define OIDEQU(x,y) ((x)->len == (y)->len &&    \
                    tc_comparen((PFCBYTE)(x)->id, (PFCBYTE)(y)->id, (y)->len * 2))

/* copy one oid to another   */
#define OIDCPY(x,y) (x).len = (y).len;  \
                    tc_movebytes((PFBYTE)(x).id, (PFBYTE)(y).id, (y).len * 2);

/* ********************************************************************   */
/* Structure that contains the value of an SNMP variable.                 */
struct snval 
{
    byte    sv_type;            /* variable type        */
    union                       /* value of var is one of these */
    {
        long   sv_int;         /* variable is one of: integer, */
                                /* counter, gauge, timeticks      */
                                /* NOTE: could be dword           */
        struct                  /* variable is a (octet) string */
        {
            PFCHAR sv_str;      /* string's contents        */
            dword sv_len;       /* string's length      */
        } sv_str;
        struct  oid sv_oid;     /* variable is an object id */
        byte    sv_ipaddr[4];   /* variable is an IP address    */
    } sv_val;
};
typedef struct snval * PSNVAL;

/* Functions to access parts of the above snval structure         */
#define SVTYPE(bl)      ((bl)->sb_val.sv_type)
#define SVINT(bl)       ((bl)->sb_val.sv_val.sv_int)
#define SVSTR(bl)       ((bl)->sb_val.sv_val.sv_str.sv_str)
#define SVSTRLEN(bl)    ((bl)->sb_val.sv_val.sv_str.sv_len)
#define SVOID(bl)       ((bl)->sb_val.sv_val.sv_oid)
#define SVOID_ID(bl)    ((bl)->sb_val.sv_val.sv_oid.id)
#define SVOIDLEN(bl)    ((bl)->sb_val.sv_val.sv_oid.len)
#define SVIPADDR(bl)    ((bl)->sb_val.sv_val.sv_ipaddr)

#define SVCOUNTER(bl)   *(dword *)(&SVINT(bl))
#define SVGAUGE(bl)     *(dword *)(&SVINT(bl))
#define SVTIMETICKS(bl) *(dword *)(&SVINT(bl))

/*
 * Each snblist node contains an SNMP binding in one of 2 forms: ASN.1
 * encoded form or internal form.  The bindings list is doubly-linked.
 * NOTE: when a message is received, a linked list of all the requests
 *       (bindings) is created.  req_desc->bindlf points to the beginning
 *       of the list and req_desc->bindle points to the end.
 * NOTE: value is extracted in ASN.1 format from input message (by snparse), 
 *       it is converted to internal form by sna2b (for SET), snleaf or xxx_get
 *       for get; then converted to ASN.1 encoded format for snb2a for the
 *       output
 *        
 */
typedef struct snbentry * PSNBENTRY;
struct snbentry 
{
    struct oid   sb_oid;        /* object id in internal form   */
                                /* filled in by sna2b   */
    /* value in internal form                           */
    struct snval sb_val;        /* value of the object      */
                                /* filled in by sna2b (from packet - used for set)   */
                                /* snleaf or xxx_get to resolve table entries)       */
    /* value in ASN.1 encoded format                                                 */
    PFBYTE       sb_a1str;      /* ASN.1 string containing the  */
                                /* object id and its value;                  */
                                /* value filled in by snparse for input then */
                                /* by snb2a for the output;                  */
                                /* points into input packet                  */
    dword        sb_a1slen;     /* length of the ASN.1 string   */
                                /* value filled in by snparse   */
    PSNBENTRY    sb_next;       /* next node in the bind list   */
    PSNBENTRY    sb_prev;       /* previous node in the list    */
};

/* ********************************************************************   */
/* Structure that holds a complete description of an SNMP request         */
struct req_desc 
{
    byte        reqtype;            /* request type         */
    byte        reqid[10];          /* request identifier       */
    dword       reqidlen;           /* length of the identifier */
    byte        err_stat;           /* error status         */
    dword       err_idx;            /* error index          */
    dword       err_stat_pos;       /* position of error status in  */
                                    /* the ASN.1 encoding - saved in case
                                       error response */
    dword       err_idx_pos;        /* position of error index - saved in
                                       case error response */
    dword       pdutype_pos;        /* position of pdu type - saved in case
                                       error response */
    word        comm_name_len;
    char        comm_name[CFG_SNMP_NAME_LEN]; /* community name from */
                                    /* input packet - saved to send in   */
                                    /* response;                         */
                                    /* pointer into input packet         */
    PSNBENTRY   bindlf;             /* front of bindings list   */
    PSNBENTRY   bindle;             /* end of bindings list     */
    POS_LIST    root_dcu;           /* root DCU for dynamic memory - always allocation
                                       from first DCU in the list */
    dword       curr_offset;        /* current offset in dcu memory allocation */
    DCU         msg;                /* dyn mem used for buffer */
    DCU         msg_rqd;            /* dyn mem used for rqd */
#if (USE_PKT_API)
    DCU         msg_pkt_api;        /* DCU returned by pkt API */
    PFBYTE      buffer1_save;       /* socket buffer (buffer1) address
                                       saved while doing pkt API */
#endif
    PFBYTE      buffer1;            /* used to format responses */
    PFBYTE      buffer2;            /* used to format responses */
    word        buf_len;            /* length of buffer1 and buffer2 */

    int         version;
    BOOLEAN     authentication;
    int         privacy;
    char        username[64];
    byte        userlen;
    int         usernum;
};

#define SNMAXHLEN   32  /* length of a "maximum" SNMP header    */

#define SNMPPORT        161     /* SNMP server UDP port     */
#define SNMPTRAPPORT    162     /* SNMP server TCP port for traps */

/* ********************************************************************   */
/* SNMP error types                                                       */
#define SNMP_OK         0       /* no error         */
#define SERR_TOO_BIG    1       /* reply would be too long  */
#define SERR_NO_SUCH    2       /* no such object id exists - or not writeable*/
#define SERR_BAD_VALUE  3       /* bad value in a set operation */
#define SERR_READ_ONLY  4       /* read-only error */
#define SERR_GEN_ERR    5       /* other errors */
#define SERR_ALLOC_FAIL 6       /* alloc of DCU failed - NOTE: same value
                                   as GEN_ERR since SNMP does not define
                                   an error code for this error */
#define SERR_BAD_VERS   7       /* bad version */

/* ********************************************************************   */
#define SVERS_LEN   1       /* SNMP version is 1 byte long  */
#define SVERSION    0       /* current SNMP version     */

/* ********************************************************************   */
/* operations to be applied to an SNMP object                             */
#define SOP_GET     1       /* get operation        */
#define SOP_GETN    2       /* getnext operation    */
#define SOP_GETF    3       /* get first operation  */
#define SOP_SET     4       /* set operation        */
#if (INCLUDE_SNMPV2)
#define SOP_GETBULK 5       /* get bulk operation   */
#endif

/* ********************************************************************   */
/* standard version and community string -- backwards                     */
#define SNVCLEN (CFG_SNMP_COMM_LEN + 6)

/* ********************************************************************   */
/* Table specific constants                                               */
#define SNUMF_AETAB 5   /* 5 fields in an Addr Entry */
#define SNUMF_ATTAB 3   /* 3 fields in an Addr Transl. Entry */
#define SNUMF_NMTAB 4   /* 4 fields in an Net to Media Entry */
#define SNUMF_IFTAB 22  /* 22 fields in an Interface Entry */
#define SNUMF_RTTAB 13  /* 13 fields in a Route Table Entry */
#define SNUMF_TCTAB 5   /* 5 fields in a TCP Connection Entry */
#define SNUMF_UDTAB 2   /* 2 fields in a UDP Entry */
#define SNUMF_RSTAB 8   /* 8 fields in a RS232 Port Entry */
#define SNUMF_RATAB 8   /* 8 fields in a RS232 Async Entry */
#define SNUMF_RITAB 4   /* 6 fields in a RS232 Signal Input Entry */
#define SNUMF_ROTAB 4   /* 2 fields in a RS232 Signal Output Entry */
#define SNUMF_ETTAB 17  /* 17 fields in a Dot3 (Ethernet) Statistics Entry */

#define SAE_OIDLEN  (MIB_OID_SIZ + 3)   /* all sae variables start with 4.20.1 */
#define SAT_OIDLEN  (MIB_OID_SIZ + 3)   /* all sat variables start with 3.1.1  */
#define SIF_OIDLEN  (MIB_OID_SIZ + 3)   /* all sif variables start with 2.2.1 */
#define SRT_OIDLEN  (MIB_OID_SIZ + 3)   /* all srt variables start with 4.21.1 */
#define STC_OIDLEN  (MIB_OID_SIZ + 3)   /* all stc variables start with 6.13.1 */
#define SUD_OIDLEN  (MIB_OID_SIZ + 3)   /* all sud variables start with 7.5.1 */
#define SRS_OIDLEN  (MIB_OID_SIZ + 4)   /* all srs variables start with 10.33.2.1 */
#define SRA_OIDLEN  (MIB_OID_SIZ + 4)   /* all sra variables start with 10.33.3.1 */
#define SRI_OIDLEN  (MIB_OID_SIZ + 4)   /* all sri variables start with 10.33.3.5 */
#define SRO_OIDLEN  (MIB_OID_SIZ + 4)   /* all sro variables start with 10.33.3.6 */
#define SET_OIDLEN  (MIB_OID_SIZ + 4)   /* all set variables start with 10.7.2.1 */

/* ********************************************************************   */
/* HASH TABLE                                                             */
/* ********************************************************************   */

typedef struct mib_info * PMIB;
typedef struct snhnode *PSNHNODE;
struct snhnode          /* hash table node structure    */
{
    PMIB     sh_mip;    /* points to a mib record   */
    PSNHNODE sh_next;   /* next node in this hash bucket*/
};

#define S_HTABSIZ   101     /* hash table size - a prime #  */
#define S_HTRADIX   21      /* hash table radix     */

/* ********************************************************************   */
/* ASN1                                                                   */
/* ********************************************************************   */
/* constants for parsing an SNMP packet, according to ASN.1               */

/* ASN.1 object types                                       */
/* also used to specify types in mib table (see mi_vartype) */
#define ASN1_SEQ        0x30    /* sequence object   */
#define ASN1_INT        0x02    /* integer           */
#define ASN1_OCTSTR     0x04    /* octet string      */
#define ASN1_NULL       0x05    /* null              */
#define ASN1_OBJID      0x06    /* object identifier */
#define ASN1_IPADDR     0x40    /* ip address        */
#define ASN1_COUNTER    0x41    /* counter           */
#define ASN1_GAUGE      0x42    /* gauge             */
#define ASN1_TIMETICKS  0x43    /* time ticks        */
#if (INCLUDE_SNMPV2)
#define ASN1_INT32      ASN1_INT
#define ASN1_COUNTER32  ASN1_COUNTER
#define ASN1_GAUGE32    ASN1_GAUGE 
#define ASN1_COUNTER64  ASN1_COUNTER
#define ASN1_UINT32     ASN1_GAUGE 
#endif

/* Protocol Data Unit types -- SNMP specific           */
/* bits 8-7 = 10 = context-specific                    */
/* bit    6 =  1 = contructed                          */
#define PDU_GET         0xA0    /* get request       */
#define PDU_GETN        0xA1    /* get-next request  */
#define PDU_RESP        0xA2    /* response          */
#define PDU_SET         0xA3    /* set request       */
#define PDU_TRAP        0xA4    /* trap message      */
#if (INCLUDE_SNMPV2)
#define PDU_GETBULK     0xA5    /* get bulk request  */
#endif

/* constants for specific trap field in trap message   */
#define TRAP_COLD_START 0   /* cold start */
#define TRAP_WARM_START 1   /* warm start (not generated by RTIP) */
#define TRAP_LINK_DOWN  2   /* link down (not generated by RTIP) */
#define TRAP_LINK_UP    3   /* link up */
#define TRAP_AUTH_FAIL  4   /* authentication failure */
#define TRAP_EGP        5   /* EGP neighbor lost (not generated by RTIP) */
#define TRAP_ENTERPRISE 6   /* application specific trap */

/* Constants used for conversion of objects to/from ASN.1 notation    */
#define CHAR_BITS   8               /* number of bits per char      */
#define CHAR_HIBIT  0x80            /* octet with the high bit set  */
#define BYTE2_HIBIT 0x8000UL        /* 2 bytes with high bit set    */
#define BYTE3_HIBIT 0x800000UL      /* 3 bytes with high bit set    */
#define BYTE4_HIBIT 0x80000000UL    /* 4 bytes with high bit set    */

#define A1_SIGNED(x)    ((x) == ASN1_INT)

/* ********************************************************************   */
/* MIB TABLE                                                              */
/* ********************************************************************   */

#if (!INCLUDE_SNMPV2)
#define MIB_TABLE_SIZE 135      /* size of mib_info table (mib) */
#else
#define MIB_TABLE_SIZE (135+11)   /* size of v2 mib_info table (mib) */
#endif

#if (USE_OFFSET)
#define STRUCT_OFFSET(S,X) (&(((struct S *)0)->X))
#endif

/* permission types for MIB variables   */
#define MIB_NO_READ     1     /* not readable */
#define MIB_PUB_READ    2     /* readable by anyone */
#if (INCLUDE_SNMPV2_AUTHENTICATE)
#define MIB_AUTH_READ   3     /* readable only thru authenticated SNMPV2u request */
#else
#define MIB_AUTH_READ   MIB_PUB_READ /* auth off so make it readable */
#endif

#define MIB_NO_WRITE    100   /* not writeable */
#define MIB_PUB_WRITE   101   /* writable by anyone */
#if (INCLUDE_SNMPV2_AUTHENTICATE)
#define MIB_AUTH_WRITE  102   /* writeable only thru authenticated SNMPV2u request */
#else
#define MIB_AUTH_WRITE  MIB_PUB_WRITE /* auth off so make it writeable */
#endif

/* mib information structure: 1 per mib entry   */
struct mib_info 
{
#if (INCLUDE_MIB_STRING)
    PFCHAR  mi_name;            /* name of mib variable in English  */
    PFCHAR  mi_prefix;          /* prefix in English (e.g., "tcp.") */
#endif
    struct  oid mi_objid;       /* object identifier */
    int     mi_vartype;         /* type: integer, aggregate, octet str  */
    byte    mi_readtype;        /* read permissions */
    byte    mi_writetype;       /* write permissions */
    int     (*mi_verify)(PSNBENTRY bindl, PMIB mip);
                                /* verify SET request for the entry -
                                   checks range of value or length
                                   for ASN1_OCTSTR for example; set
                                   to NULLP_SFUNC if no special verification
                                   is required */
                                /* NOTE: second parameter is type PMIB   */
    PFCHAR  mi_param;           /* parameter used with function - 
                                   for variable = pointer to RTIP variable
                                   for table = pointer to tabtab entry
                                        which processes table 
                                   for T_VAR = pointer to vartab entry
                                        which processes variable */
#if (USE_OFFSET)
    byte    use_offset;
#endif
    PMIB    mi_next;            /* pointer to next var. in lexi-order*/
};


#if (USE_OFFSET)
#define MI_PARAM(P) (P->use_offset ? &(((PFBYTE)rc)[(dword)(P->mi_param)]) : P->mi_param)
#else
#define MI_PARAM(P) (P->mi_param)
#endif


#define NULLP_SFUNC 0

/* Information about MIB tables.  Contains functions to implement     */
/* operations upon variables in the tables.                           */
struct tab_info 
{       
    /* get operation   */
    int (*ti_get)(struct req_desc *rqdp, PSNBENTRY bindl);          

    /* get first operation   */
    int (*ti_getf)(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);           

    /* getnext operation   */
    int (*ti_getn)(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);           

    /* verify the set request; if the requests do not need to be verified
       for this table, set the routine to NULLP_SFUNC */
    int (*ti_verify)(PSNBENTRY bindl, PMIB mip);            

    /* set operation   */
    int (*ti_set)(PSNBENTRY bindl, PMIB mip);           

    /* pointer to mib information record - set up at initialization time    */
    PMIB ti_mip;                
};

/* Information about MIB routines.  Contains function to implement  
   operations upon a variable. (i.e. for entries in MIB table which 
   are of type T_VAR;
   NOTE: if SET verification is needed for this entry, it should be
         specified in the MIB table entry */
struct var_info 
{       
    /* get operation   */
    int (*var_get)(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op);           

    /* set operation   */
    int (*var_set)(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op);           
};


/* offsets which correlate to entries in tabtab                  */
/* NOTE: tabtab entries are in reverse order of the mib table    */
/* NOTE: these might change if you add new entries to the tabtab */
#define T_RS232OTABLE   0x0     /* var is the RS232 Output Signal table */
#define T_RS232ITABLE   0x1     /* var is the RS232 Input Signal table  */
#define T_RS232ATABLE   0x2     /* var is the RS232 Port Async table    */
#define T_RS232TABLE    0x3     /* var is the RS232 Port table  */
#define T_DOT3STABLE    0x4     /* var is the DOT3 Statistics table */
#define T_UDPTABLE      0x5     /* var is the UDP table */
#define T_TCPTABLE      0x6     /* var is the TCP conn. table   */
#define T_NMTABLE       0x7     /* var is the net to media  */
#define T_RTTABLE       0x8     /* var is the routing table */
#define T_AETABLE       0x9     /* var is the address entry tbl */
#define T_ATTABLE       0xa     /* var is the addr translat tbl */
#define T_IFTABLE       0xb     /* var is the interface table   */
#define T_LAST_ENTRY    0xb     /* last standard tabtab entry; could be used 
                                   to calculate offset of first enterprise
                                   tabtab entry */

/* offsets which correlate to entries in vartab   */
#define V_SYSUPTIME     0x0 /* sysUpTime */
#if (INCLUDE_SNMPV2)
#define V_AGENTTIME     0x1 /* agentTime */
#endif

/* additional types in mib table (see mi_vartype)   */
#define T_AGGREGATE     0x7     /* object is an aggregate, i.e. table or */
                                /* table entry description   */
#define T_TABLE         0x1     /* object is a table */
#define T_VAR           0x8     /* object is a variable which needs to  */
                                /* call a routine to get/retrieve its value   */

/* ********************************************************************   */
/* parameter to rt_add                                                    */
/* ********************************************************************   */
#define SNMP_OTHER      1
#define SNMP_LOCAL      2
#define SNMP_NETMGMT    3
#define SNMP_ICMP       4

/* ********************************************************************   */
/* snmpvars.h                                                             */
/* ********************************************************************   */

/* mib variables which are kept solely for SNMP purposes   */
struct mib_variables
{
    struct oid SysObjectID;

    /* System & Interface MIB   */
    char    SysDescr[CFG_SNMP_VER_LEN+1];
    char    SysContact[CFG_SNMP_CON_LEN+1];
    char    SysName[CFG_SNMP_NAME_LEN+1];
    char    SysLocation[CFG_SNMP_LOC_LEN+1];
    dword   SysUpTime;
    dword   SysServices;
    dword   IfNumber;

    /* IP MIB   */
    dword   IpInReceives;
    dword   IpInHdrErrors;
    dword   IpInAddrErrors;
    dword   IpForwDatagrams;
    dword   IpInUnknownProtos;
    dword   IpInDiscards;
    dword   IpInDelivers;
    dword   IpOutRequests;
    dword   IpOutDiscards;
    dword   IpOutNoRoutes;
    dword   IpReasmTimeout;
    dword   IpReasmReqds;
    dword   IpReasmOKs;
    dword   IpReasmFails;
    dword   IpFragOKs;
    dword   IpFragFails;
    dword   IpFragCreates;
    dword   IpRoutingDiscards;

    /* ICMP MIB   */
    dword   IcmpInMsgs;
    dword   IcmpInErrors;
    dword   IcmpInDestUnreachs;
    dword   IcmpInTimeExcds;
    dword   IcmpInParmProbs;
    dword   IcmpInSrcQuenchs;
    dword   IcmpInRedirects;
    dword   IcmpInEchos;
    dword   IcmpInEchoReps;
    dword   IcmpInTimestamps;
    dword   IcmpInTimestampReps;
    dword   IcmpInAddrMasks;
    dword   IcmpInAddrMaskReps;
    dword   IcmpOutMsgs;
    dword   IcmpOutErrors;
    dword   IcmpOutDestUnreachs;
    dword   IcmpOutTimeExcds;
    dword   IcmpOutParmProbs;
    dword   IcmpOutSrcQuenchs;
    dword   IcmpOutRedirects;
    dword   IcmpOutEchos;
    dword   IcmpOutEchoReps;
    dword   IcmpOutTimestamps;
    dword   IcmpOutTimestampReps;
    dword   IcmpOutAddrMasks;
    dword   IcmpOutAddrMaskReps;

    /* UDP MIB   */
    dword   UdpInDatagrams;
    dword   UdpNoPorts;
    dword   UdpInErrors;
    dword   UdpOutDatagrams;

    /* TCP MIB   */
    dword   TcpRtoAlgorithm;
    dword   TcpRtoMin;
    dword   TcpRtoMax;
    dword   TcpMaxConn;
    dword   TcpActiveOpens;
    dword   TcpPassiveOpens;
    dword   TcpAttemptFails;
    dword   TcpEstabResets;
    dword   TcpCurrEstab;
    dword   TcpInSegs;
    dword   TcpOutSegs;
    dword   TcpRetransSegs;
    dword   TcpInErrs;
    dword   TcpOutRsts;

    /* SNMP MIB   */
    dword   SnmpInPkts;
    dword   SnmpOutPkts;
    dword   SnmpInBadVersions;
    dword   SnmpInBadCommunityNames;
    dword   SnmpInBadCommunityUses;
    dword   SnmpInASNParseErrs;
    dword   SnmpInTooBigs;
    dword   SnmpInNoSuchNames;
    dword   SnmpInBadValues;
    dword   SnmpInReadOnlys;
    dword   SnmpInGenErrs;
    dword   SnmpInTotalReqVars;
    dword   SnmpInTotalSetVars;
    dword   SnmpInGetRequests;
    dword   SnmpInGetNexts;
    dword   SnmpInSetRequests;
    dword   SnmpInGetResponses;
    dword   SnmpInTraps;
    dword   SnmpOutTooBigs;
    dword   SnmpOutNoSuchNames;
    dword   SnmpOutBadValues;
    dword   SnmpOutGenErrs;
    dword   SnmpOutGetRequests;
    dword   SnmpOutGetNexts;
    dword   SnmpOutSetRequests;
    dword   SnmpOutGetResponses;
    dword   SnmpOutTraps;
    dword   SnmpOutEnableAuthTraps;

    /* TRANSMISSION - RS232   */
    dword   Rs232Number;

    /* TRANSMISSION - RS232 - Async Port Table   */

#if (INCLUDE_SNMPV2)
    byte AgentID[13];
    dword AgentBoots;
    dword AgentSize;
    dword UsecStatsUnsupportedQos;
    dword UsecStatsNotInWindows;
    dword UsecStatsUnknownUserNames;
    dword UsecStatsWrongDigestValues;
    dword UsecStatsUnknownContexts;
    dword UsecStatsBadParameters;
    dword UsecStatsUnauthorizedOperations;
#endif
};

#if (USE_OFFSET)
#define MIB_VAR(X)     (rc->mib_vars.X)
#define MIB_VAR_OFF(X) ((PFCHAR)STRUCT_OFFSET(rtip_context,mib_vars.X))
#else
#define MIB_VAR(X)     mib_vars.X
#endif

/* values for SnmpOutEnableAuthTraps   */
#define TRAP_ENABLED    1
#define TRAP_DISABLED   2

/* ********************************************************************   */
/* CONFIGURATION INFORMATION                                              */
/* ********************************************************************   */

/* configuration information passed to xn_snmp_config()   */
typedef struct snmp_config_info
{
    /* Descrtiption of the node.  Should include name and version of hardware,
       OS and networking software */
    char snmp_version[CFG_SNMP_VER_LEN+1];

    /* contact person for this node with information on how to contact
       this person */
    char snmp_contact[CFG_SNMP_CON_LEN+1];

    /* physical location of this node   */
    char snmp_location[CFG_SNMP_LOC_LEN+1];

    /* name of this node - fully qualified domain name   */
    char snmp_sysname[CFG_SNMP_NAME_LEN+1];

    /* number of comminity names in community_get   */
    word num_community_get;

    /* expected community name in input SNMP GET or GETN messages   */
    char community_get[CFG_SNMP_MAX_COMM_GET][CFG_SNMP_COMM_LEN+1];

    /* number of comminity names in community_set   */
    word num_community_set;

    /* expected community name in input SNMP SET   */
    char community_set[CFG_SNMP_MAX_COMM_SET][CFG_SNMP_COMM_LEN+1];

    /* community name set in output SNMP trap messages   */
    char community_out_trap[CFG_SNMP_COMM_LEN+1];

    /* system services - 1 bit is set as follows for each service provided:
         0x40 - applications (e.g., FTP etc)
         0x08 - end-to-end (e.g., IP hosts)
         0x04 - internet (e.g., IP gateways) - NI
         0x02 - datalink/subnetwork (e.g., bridges) - NI
         0x01 - physical (e.g., repeaters) - NI */
    dword snmp_services;

    /* vendors authoritative id; usually allocated within the enterprise    */
    /* subtree, i.e. within {1.3.6.1.4.1} = {0x2b, 0x6, 0x1, 0x4, 0x1}      */
    struct oid snmp_sys_objid;

    /* number of managers in trap_manager   */
    word num_trap_managers;

    /* authorized snmp managers to send trap information to   */
    byte trap_manager[CFG_MAX_TRAP_MGRS][IP_ALEN];
} snmp_config_info;
typedef struct snmp_config_info * PSNMPCONFIG;

/* internal structure to hold community info   */
struct snmp_info
{
    /* number of comminity names in community_in   */
    word num_community_get;

    /* expected community name in GET or GETN SNMP messages   */
    char community_get[CFG_SNMP_MAX_COMM_GET][CFG_SNMP_COMM_LEN+1];

    /* number of comminity names in community_in   */
    word num_community_set;

    /* expected community name in SET SNMP messages   */
    char community_set[CFG_SNMP_MAX_COMM_GET][CFG_SNMP_COMM_LEN+1];

    /* community name set in output SNMP message   */
    char community_out_trap[CFG_SNMP_COMM_LEN+1];

    /* number of managers in trap_manager   */
    word num_trap_managers;

    /* authorized snmp managers to send trap information to   */
    byte trap_manager[CFG_MAX_TRAP_MGRS][IP_ALEN];
};

/* ********************************************************************   */
/* EXTERNAL DATA                                                          */
/* ********************************************************************   */

/* data structure containing all the mib variables   */
extern struct mib_variables mib_vars;

/* intermediate values   */
extern dword sys_up_time;

/* the standard MIB prefix - 1.3.6.1.2.1   */
extern char mib_prefix[MIB_OID_SIZ];

extern struct oid mib_not_avail;

extern struct snmp_info snmp_internal_info;

extern BOOLEAN snmpinitialized;
extern char snvcback_trap[SNVCLEN];
extern word snvclen_trap;

/* ********************************************************************   */
/* FUNCTION PROTOTYPES                                                    */
/* ********************************************************************   */

/* SNMPAPI.C   */
int xn_snmp_config(PSNMPCONFIG snmp_info);
int xn_snmp_config_trap(PFBYTE trap_manager, BOOLEAN add);
int xn_snmp_daemon(PFBYTE buffer1, int buf_len);
int process_one_snmp_request(int udp_socket, struct req_desc *rqdp);
/*int xn_snmp_client(struct req_desc *rqdp, char *fport, int stdout);   */
#if (INCLUDE_TRAPS)
int xn_snmp_send_trap(int sp_trap_no, int gn_trap_no, POID enterprise_oid,
                   struct req_desc *in_rqdp, PFBYTE buffer1, PFBYTE buffer2,
                   int buf_len,BOOLEAN use_v2);
void xn_snmp_rqd_init(struct req_desc *rqd);
int  xn_snmp_add_binding(struct req_desc *rqdp, struct oid *var_oid, 
                         char *param, int var_type);
void xn_snmp_mem_free(struct req_desc *rqd);
#endif

/* SNMPUTIL.C   */
dword   asn1_read(struct asn1_object *obj, PFBYTE buf); 
dword   asn1_write(byte type,dword len,PFVOID value,PFBYTE buf);
dword   asn1_write_ld(byte type,dword len,PFVOID value,PFBYTE buf);
void    asn1_output(struct asn1_object *obj);

int     sna2b(struct req_desc *rqdp);
int     snb2a(struct req_desc *rqdp);
int     snb2a_one(struct req_desc *rqdp, PSNBENTRY bl, PFBYTE snmpbuf);
dword   a1len(dword len, BOOLEAN include_len);
dword   a1len_ld(dword len, BOOLEAN include_len);
dword   a1readlen(PFBYTE pack, dword *lenlen);
dword   a1writelen(PFBYTE pp, dword len);
dword   a1writelen_ld(PFBYTE pp, dword len);
BOOLEAN a1readint(PFBYTE pack, dword len, long *ret_val);
dword   a1writeint(long val, PFBYTE buffp, int a1type);
int     a1readoid(PFBYTE pack, dword objidlen, POID objid);
dword   a1writeoid(PFBYTE packp, POID oidp);
int     a1readval(PSNVAL val, int type, dword vallen, PFBYTE pack);
dword   a1writeval(PSNBENTRY bl, PFBYTE bp);
void    sip2ocpy(PFWORD oidp, PFBYTE pip);
void    so2ipcpy(PFBYTE pip, PFWORD oidp);
BOOLEAN soipequ(PFWORD oidp, PFBYTE pip, int len);
void    snerr(struct req_desc *rqdp);
int     blkcmp(PFBYTE s1, PFBYTE s2, int n); 
PFBYTE  os_snmp_mem_alloc(int size, struct req_desc *rqdp);
void    os_snmp_mem_free(struct req_desc * rqdp);

/* SNMPPROC.C   */
BOOLEAN snmp_fill_in_agentID(void);
void    init_snmp(void);
BOOLEAN sninit(void);
void    tc_strcpy_fl(PFCHAR dest, PFCHAR src);
int     snparse(struct req_desc *rqdp, PFBYTE snmppack, dword len);
int     snverify(struct req_desc *rqdp);
int     snrslv(struct req_desc *rqdp, dword head_size, dword max_data_size);
int     mksnmp(struct req_desc *rqdp, PFBYTE snmppack);
dword   calc_snmp_head_size(struct req_desc *rqdp);
int     check_size_mksnmp(struct req_desc *rqdp, dword max_resp_len);
int     mktrap(PFBYTE snmppack, PFBYTE buffer2, int buf_len, 
               struct req_desc *rqdp, POID enterprise_oid,  
               int sp_trap_no, int gn_trap_no, PFBYTE my_ip);
int     mk_v2trap(PFBYTE snmppack, struct req_desc *rqdp, POID enterprise_oid,  
                  int sp_trap_no, int gn_trap_no);

/* SNMPTBL.C   */
PMIB getmib(struct oid *oip);
PMIB getnextmib(POID oip, int start_doesnt_have_to_match_oid);
int  hashoid(struct oid *oip);
void hashinit(void);
int  do_set(PSNBENTRY bindl, char * param, int var_type);
int  do_get(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op, char * param, int var_type);
int  do_snfunc(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op);

/* SNMPRTIP.C   */
void calc_sys_up_time(void);

#endif
