/*                                                                      */
/* RTIPDBUG.H formerly DEBUG.H - DISPLAY functions                                          */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */

/*  Licensed for redistribution to MicroDigital Inc. as smxNet   */

#ifndef __DEBUG__
#define __DEBUG__ 1


/* types passed to say_init (do not change these)   */
#define DO_RS232_IO   1     /* DEBUG_LOG info written to rs232 */
#define DO_FILE_IO    2     /* DEBUG_LOG info written to disk */
#define DO_SCREEN_IO  3     /* DEBUG_LOG info written to screen */

/* ********************************************************************   */
/* YOU MIGHT WANT TO CHANGE THE FOLLOWING                                 */
/* ********************************************************************   */

/* ERROR LOGGING:                                                              */
/* Three macros DEBUG_ERROR, DEBUG_ERROR_IN and DEBUG_LOG are used throughout  */
/* the code to log error and diagnostic messages.                              */
/* NOTE: ERROR LOGGING (DEBUG_ERROR) goes to the screen                        */
/*       and possiby out thru the RS232;  (it is also logged to RS232/FILE if  */
/*       diagnostic messages are being logged or LOG_ERRS is set to 1).        */
/*       Diagnostic messages (DEBUG_LOG) are either sent out on RS232 or       */
/*       written to a FILE (a:debug.out) depending upon what                   */
/*       IO_TYPE is set to                                                     */

/* Set error logging level such that:                                          */
/*   Level 0 = neither error messages or debug messages                        */
/*             i.e. set none of the calls to the DEBUG_ERROR                   */
/*             or DEBUG_LOG will be compiled in                                */
/*   Level 1 = error messages only (DEBUG_ERROR and DEBUG_ERROR_LOG),          */
/*             i.e. none of the calls to DEBUG_LOG will be compiled in         */
/*   Level 2 = error messages + application messages (DEBUG and DEBUG_LOG)     */
/*             NOTE: DEBUG_LOG calls in application are set to level 2         */
/*             NOTE: this level is very verbose and can change the timing      */
/*                   of RTIP                                                   */
/*   Level 3 = error messages + application messages + general flow of program */
/*             (DEBUG_ERROR and DEBUG_LOG)                                     */
/*             NOTE: DEBUG_LOG calls in application are set to level 2 and     */
/*                   DEBUG_LOG calls in RTIP are set to level 3                */
/*             NOTE: this level is very verbose and can change the timing      */
/*                   of RTIP                                                   */
/*   Level 4 = error messages + general flow of program +                      */
/*             more specific debug information (DEBUG and DEBUG_LOG)           */
/*             NOTE: DEBUG_LOG calls in application are set to level 2 and     */
/*                   DEBUG_LOG calls in RTIP are set to level 3                */
/*             NOTE: this level is very verbose and can change the timing      */
/*                   of RTIP                                                   */
#define DEBUG_LEVEL 3

/* used if DEBUG_LEVEL=1; if set DEBUG_ERROR will              */
/* be logged via RS232 or FILE in addition to logging error to */
/* the screen                                                  */
#if (IS_16550_DEVICE)
#define LOG_ERRS  0             /* DO NOT CHANGE */
#else
#define LOG_ERRS  1             /* You might want to change this */
#endif

#if (defined(ECOS))
#define DO_FILE 0               /* set if want to compile in code to write */
                                /* to a file   */
#define DO_RS232 0              /* set if want to compile in code to write */
                                /* over RS232   */
#else
#define DO_FILE 0               /* set if want to compile in code to write */
                                /* to a file                             */
                                /* NOTE: makes calls to fopen, fprintf,  */
                                /*       fflush and fclose; if this is   */
                                /*       unaceptable and you want to     */
                                /*       to debug information to a       */
                                /*       file, modify these calls in     */
                                /*       debug.c                         */
#define DO_RS232 0              /* set if want to compile in code to write */
                                /* over RS232   */
#endif

/* DEBUG_LOG: type of device to output messages to (screen, file or rs232)     */
/* only one of the following should be uncommented                             */
/* NOTE: you only need to worry about this if DEBUG_LEVEL > 1                  */
#define IO_TYPE DO_SCREEN_IO      /* DEBUG_LOG will be written to the screen */
/*#define IO_TYPE DO_FILE_IO        // DEBUG_LOG will be written to a file     */
/*#define IO_TYPE DO_RS232_IO       // DEBUG_LOG will be sent out over RS232   */

#define SAY_COMM_PORT 3 /* comm port used to dump debug info */
                        /* MAKE SURE THIS DOES NOT CONFLICT WITH        */
                        /* COMM PORT USED BY SLIP AND PPP!!!!!!!!!!!!   */
                        /* NOTE: you may modify the port by setting the */
                        /*       variable say_port before any calls     */
                        /*       to DEBUG_ERROR or DEBUG_LOG            */

/* *****************************************************                 */
/* set internal define which are used to determine which code to include */
/* or exclude                                                            */
#if (DEBUG_LEVEL == 0)
#define USE_DB_L0 1 
#define USE_DB_L1 0 
#elif (DEBUG_LEVEL == 1)
#define USE_DB_L0 0 
#define USE_DB_L1 1 
#else
#define USE_DB_L0 0 
#define USE_DB_L1 0 
#endif
                    
/* DETERMINE IF SHOULD SET UP FOR FILE OR RS232 OUTPUT              */
/* first check if level 1 and still want to send over RS232 or file */
#if (USE_DB_L1 &&  LOG_ERRS)
#define L1_LOG 1
#else
#define L1_LOG 0
#endif

/* if (level 2 or above) or (log level 1 errors)   */
#if (!USE_DB_L0)
#    if (!USE_DB_L1 || L1_LOG)
        #define LOG_FILE 1
#    else
        #define LOG_FILE 0
#    endif
#else
    #define LOG_FILE 0
#endif

/* ********************************************************************   */
/* definitions for TYPE parameter                                         */
#define NOVAR       0       /* write string only, i.e.val1 and val2 are invalid */
#define EBS_INT1    1       /* val1 is an integer */
#define EBS_INT2    2       /* val1 and val 2 are an integers */
#define LINT1       3       /* val1 is a long signed integer */
#define LINT2       4       /* val1 and val 2 are long signed integers */
#define DINT1       5       /* val1 is a long unsigned integer */
#define DINT2       6       /* val1 and val 2 are long unsigned integers */
#define STR1        7       /* val1 is a string */
#define STR2        8       /* val1 and val 2 are strings */
#define PTR1        9       /* val1 is a pointer */
#define PTR2        10      /* val1 & val2 are pointers */
#define IPADDR      11      /* val1 is an IP address of type PFBYTE */
#define ARPC_ENTRY  12      /* val1 is an arp cache entry */
#define ETHERADDR   13      /* val1 is an ethernet address */
#define RT_ENTRY    14      /* val1 is a routing table entry */
#define RT          15      /* val1, val2 not used (ROUTING TABLE) */
#define PKT         16      /* val1 is an ethernet packet of type PFBYTE */
#define PORTS_TCP   17      /* write port lists; val1 and val2 are invalid */
#define PORTS_UDP   18      /* write port lists; val1 and val2 are invalid */
#define PORTS_RAW   19      /* write port lists; val1 and val2 are invalid */
#define PORTS_PING  20      /* write port lists; val1 and val2 are invalid */
#define PORTS_ALL   21      /* write port lists; val1 and val2 are invalid */

#define LEVEL_2  2
#define LEVEL_3  3
#define LEVEL_4  4

/* out_type parameter to say routines   */
#define FILE_TYPE         -1
#define SCREEN_TYPE       -2


/* ********************************************************************   */
/* NOTE: if 1 than can call says directly and always will be displayed;   */
/*       if 0 then direct calls will be compiled out                      */
/*       NOTE: this controls whether output from special keys in demo     */
/*             display results                                            */

#ifdef __cplusplus
extern "C" {
#endif

#if (!USE_DB_L0)
    void say_close(void);
    void say(int out_type, PFCCHAR comment);
    void say_hex(int out_type, PFCCHAR comment, PFBYTE p, int len);
    void say_ip_addr(int out_type, PFCCHAR comment, byte  *addr);
    void say_ether_addr(int out_type, PFCCHAR comment, byte  *addr);
    void say_int(int out_type, PFCCHAR comment, int val);
    void say_int2(int out_type, PFCCHAR comment, int val1, int val2);
    void say_lint(int out_type, PFCCHAR comment, long val1);
    void say_lint2(int out_type, PFCCHAR comment, long val1, long val2);
    void say_dint(int out_type, PFCCHAR comment, dword val1);
    void say_dint2(int out_type, PFCCHAR comment, dword val1, dword val2);
    void say_str(int out_type, PFCCHAR comment, PFCHAR val1);
    void say_str2(int out_type, PFCCHAR comment, PFCHAR val1, PFCHAR val2);
    void say_ports(int out_type, PFCCHAR comment);
    void say_ports_tcp(int out_type, PFCCHAR comment);
    void say_ports_udp(int out_type, PFCCHAR comment);
    void say_ports_raw(int out_type, PFCCHAR comment);
    void say_rt_entry(int out_type, int i, PROUTE prt);
    void say_rt(int out_type);
#if (INCLUDE_ARP)
    void say_arpcache_entry(int out_type, int index);
#endif /* INCLUDE_ARP */

#else
    #define say_init(X,Y,Z)
    #define say_close()
    #define say_1(string)
    #define say_2(string)
    #define say_3(string)
    #define say_4(string)
    #define say_5(string)
    #define db_say(string)
    #define db_say_n(n)
    #define db_say_2_n(n)
    #define db_say_3_n(n)
    #define db_say_4_n(n)
    #define db_say_5_n(n)
    #define say_rt(n)
#endif

/* ********************************************************************   */
void debug_error(PFCCHAR string, int type, dword val1, dword val2);
void debug_log(PFCCHAR string, int level, int type, dword val1, dword val2);
#if (defined(INCLUDE_RTIP))
#if (defined(INCLUDE_SNMP))
void snmpprint(PSNBENTRY bindl);
void snmpprint_one(PSNBENTRY bindl);
void snmpprint_val(PSNVAL val);
void snmpprint_objid(POID objidp);
#endif
#endif /* (defined(INCLUDE_RTIP) */

#if (USE_DB_L0)
    #define DEBUG_ERROR(STR, TYPE, X1, X2)          
    #define DEBUG_LOG(STR, LEVEL, TYPE, X1, X2)   
    #define DEBUG_ASSERT(MUST_BE_TRUE,STR,TYPE,X1,X2)
    #define DEBUG_ASSERT_LOG(MUST_BE_TRUE,STR,LEVEL,TYPE,X1,X2)
    #define snmpprint(bindl)
    #define snmpprint_one(bindl)
    #define snmpprint_val(val)
    #define snmpprint_objid(objidp)
#elif (USE_DB_L1)
    #define DEBUG_ERROR(STR, TYPE, X1, X2)          \
        debug_error((PFCCHAR)(STR), TYPE, (dword)(X1), (dword)(X2))
    #define DEBUG_LOG(STR, LEVEL, TYPE, X1, X2)     
    #define DEBUG_ASSERT(MUST_BE_TRUE,STR,TYPE,X1,X2) \
        if (!(MUST_BE_TRUE)) DEBUG_ERROR(STR,TYPE,X1,X2)
    #define DEBUG_ASSERT_LOG(MUST_BE_TRUE,STR,LEVEL,TYPE,X1,X2) 
#else
    #define DEBUG_ERROR(STR, TYPE, X1, X2)          \
        debug_error((PFCCHAR)(STR), TYPE, (dword)(X1), (dword)(X2))
    #define DEBUG_LOG(STR, LEVEL, TYPE, X1, X2)     \
        debug_log((PFCCHAR)(STR), LEVEL, TYPE, (dword)(X1), (dword)(X2))
    #define DEBUG_ASSERT(MUST_BE_TRUE,STR,TYPE,X1,X2) \
        if (!(MUST_BE_TRUE)) DEBUG_ERROR(STR,TYPE,X1,X2)
    #define DEBUG_ASSERT_LOG(MUST_BE_TRUE,STR,LEVEL,TYPE,X1,X2) \
        if (!(MUST_BE_TRUE)) DEBUG_LOG(STR,LEVEL,TYPE,X1,X2)
#endif

#ifdef __cplusplus
}
#endif


#if (INCLUDE_PROFILING)
/* Profiling package -
   This is an execution profiling package. It is used internally to 
   profile code sections. 
   Two macros: PROFILE_ENTER(TOKEN) and PROFILE_EXIT(TOKEN) are defined. If 
   profiling is turned off they do nothing. If they are on they note the
   start time and end time for the section being profiled. The routine
   dump_profile() dumps the duration for each call. This profiling package
   does not do histogram analysis. It only logs the duretion of the last
   pass through the code being profiled.. so it must be used carefully.
  
   Currently the only platform that supports profiling is the NET186 board.
*/

struct timerecord 
{
    dword start_micro;  /* Value of the 0 to 1000 clock at start */
    dword end_micro;  /* Value of the interrupt clock at start */
};

struct namerecord 
{
    int token;
    char *name;
};


extern dword tick_every_10000_tenth_micros;

#define PROF_NOW (dword) (tick_every_10000_tenth_micros +  (dword) (INWORD((TMR2_COUNT))))
    
#define PROFILE_ENTER(TOKEN) profile_time_array[TOKEN].start_micro = PROF_NOW;
#define PROFILE_EXIT(TOKEN) profile_time_array[TOKEN].end_micro = PROF_NOW;

void dump_profile(void);

#else

#define PROFILE_ENTER(TOKEN)
#define PROFILE_EXIT(TOKEN)


#endif

/* Define ID's for regions baing profiled. Each token maps to an entry in 
   the profile_time_array[] (see debug.c). Each token must also have an
   entry in the profile_name_array[] (see debug.c) 
*/
#define PROF_TOKEN_IP_INTERPRET 0
#define PROF_N_RECORDS 1

#if (INCLUDE_PROFILING)

extern struct timerecord profile_time_array[PROF_N_RECORDS];

#endif


#endif  /* DEBUG */
