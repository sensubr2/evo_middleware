/*                                                                      */
/* tools.c - Small subroutines used by other parts of the package       */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */

/*  Functions in this module                                                    */
/*     tc_ip_chksum      -  Perform check sum on an IP packet                   */
/*     tc_udp_chksum     -  Perform checksum on a UDP packet                    */
/*     tc_tcp_chksum     -  Perform checksum on a TCP packet                    */
/*     ipf_icmp_chksum   -  Perform checksum on a fragmented ICMP packet        */
/*     net2hs            -  Convert word from net to host order                 */
/*     hs2net            -  Convert word from host to net order                 */
/*     net2hl            -  Convert long from net to host order                 */
/*     hl2net            -  Convert long from host to net order                 */
/*     tc_memset         -  memset(). args                                */
/*     tc_comparen       -  compare N bytes. Return true if equal.              */
/*     tc_movebytes      -  copy n bytes. Args                            */
/*     tc_memmove        -  copy n bytes, guaranteeing safe copy even w/overlap */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "osport.h"  /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#if (defined(INCLUDE_RTIP))
#include "socket.h"
#endif
#include "inlines.h"


/* ********************************************************************   */

#ifndef USE_ASM_CHKSUM
#define USE_ASM_CHKSUM 0
#endif

#if (defined(IX86) && USE_ASM_CHKSUM) 
#define BORLAND_31 0    /* set if using Borland 3.1 compiler */
#endif

/* ********************************************************************   */
/* SOCKET TO PORT                                                         */
/* ********************************************************************   */

/* ********************************************************************   */
/* sock_to_port() - convert socket number to port structure               */
/*                                                                        */
/*   Convert a socket number (returned by socket) to a port structure.    */
/*   Used for TCP, UDP and RAW sockets.                                   */
/*                                                                        */
/*   Returns port structure                                               */
/*                                                                        */

PANYPORT sock_to_port(int socket_index)
{
    if ( (socket_index < 0) || 
         (socket_index >= (CFG_NUDPPORTS+CFG_NTCPPORTS)) )
        return((PANYPORT)0);

    /* internal, map a socket number to a socket structure   */
    return(alloced_ports[socket_index]);
}

#if (INCLUDE_ERROR_CHECKING)
/* ********************************************************************   */
/* api_sock_to_port() - convert socket number to port structure           */
/*                                                                        */
/*   Checks if RTIP has been initialized and converts a socket            */
/*   number (returned by socket) to a port structure.                     */
/*   Used for TCP, UDP and RAW sockets.                                   */
/*   Sets errno if detects an error.                                      */
/*                                                                        */
/*   NOTE: if INCLUDE_ERROR_CHECKING is off, this is a macro defined      */
/*         in rtip.h                                                      */
/*                                                                        */
/*   Returns port structure                                               */
/*                                                                        */
PANYPORT api_sock_to_port(int socket_index)
{
int err = 0;

    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        err = ENOTINITIALIZED;


    if ( (socket_index < 0) || 
         (socket_index >= (CFG_NUDPPORTS+CFG_NTCPPORTS)) )
        err = ENOTSOCK;

    if (err)
    {
        set_errno(err);
        return((PANYPORT)0);
    }

    /* internal, map a socket number to a socket structure   */
    return(alloced_ports[socket_index]);
}
#endif  /* INCLUDE_ERROR_CHECKING */


#if (defined(IX86) && USE_ASM_CHKSUM) 
/* ********************************************************************   */
/* CHECKSUM routines                                                      */
/* ********************************************************************   */
word asm_tc_ip_chksum(PFWORD pw, word len)
{
word answer;
word len_resid;

    len_resid = len & 7;    /* residual count not divisible by 8 */
    len >>= 3;              /* Count of words divided by 8 */
_asm {
    push es
    push si                    
    push bx
    push cx

    les si, pw               /* ES:SI is the source of the data */

    sub ax, ax               /* Clear checksum */

    mov cx, len              /* loop counter of 8 word chunks */
    cmp cx, 0
    jz  doresid
#if (BORLAND_31)
}                            /* needed for Borland 3.1 compiler only */
#endif
loopto:                      /* add up the check sums. add 8 words per */
                             /* loop to reduce looping   */
#if (BORLAND_31)
_asm {                   /* needed for Borland 3.1 compiler only */
#endif
    mov bx,WORD PTR es:[si]  /* get the word to add */
    add ax, bx               /* add the low word    */
    adc ax, 0                /* add in the carry bit */
    add si, 2                /* point to the next word */
    mov bx,WORD PTR es:[si]  /* checksum word 1 */
    add ax, bx
    adc ax, 0
    add si, 2
    mov bx,WORD PTR es:[si]  /* checksum word 2 */
    add ax, bx
    adc ax, 0
    add si, 2
    mov bx,WORD PTR es:[si]  /* checksum word 3 */
    add ax, bx
    adc ax, 0
    add si, 2
    mov bx,WORD PTR es:[si]  /* checksum word 4 */
    add ax, bx
    adc ax, 0
    add si, 2
    mov bx,WORD PTR es:[si]  /* checksum word 5 */
    add ax, bx
    adc ax, 0
    add si, 2
    mov bx,WORD PTR es:[si]  /* checksum word 6 */
    add ax, bx
    adc ax, 0
    add si, 2
    mov bx,WORD PTR es:[si]  /* checksum word 7  */
    add ax, bx
    adc ax, 0
    add si, 2
    /* do this word_len/8 times   */
    loop loopto
#if (BORLAND_31)
}                            /* needed for Borland 3.1 compiler only */
#endif

    /* Now checksum the rest one word at a time   */
doresid:
#if (BORLAND_31)
_asm {                   /* needed for Borland 3.1 compiler only */
#endif
    mov cx, len_resid        /* word_len % 8 */
    cmp cx, 0                /* make sure there are some to do */
    jz  done           
#if (BORLAND_31)
}                            /* needed for Borland 3.1 compiler only */
#endif

loopto_2:
#if (BORLAND_31)
_asm {                   /* needed for Borland 3.1 compiler only */
#endif
    mov bx,WORD PTR es:[si] 
    add ax, bx
    adc ax, 0
    add si, 2
    /*  do this len_resid times    */
    loop loopto_2
#if (BORLAND_31)
}                            /* needed for Borland 3.1 compiler only */
#endif
done:
#if (BORLAND_31)
_asm {                   /* needed for Borland 3.1 compiler only */
#endif
    pop cx
    pop bx
    pop si
    pop es
    mov answer, ax
    }
    return(answer);
}

#endif /* USE_ASM_CHKSUM */

/* ********************************************************************   */
/* Mostly From Comer & Stevens. Thank you                                 */
/* Ip chksum routine                                                      */
/* len: number of words                                                   */
word tc_ip_chksum(PFWORD pw, int len)          /*__fn__*/
{
#if (USE_ASM_CHKSUM)
    return (word)~asm_tc_ip_chksum(pw,(word)len);
#else
/* Slow version, should be done in assembly   */
dword sum = 0;

    while (len--)
        sum += *pw++;
    sum = (sum>>16)+(sum&0xffff);
    sum +=(sum>>16);
    return (word) (~sum & 0xffff);
#endif
}


word ipf_icmp_chksum(DCU msg, int byte_len)          /*__fn__*/
{
dword sum = 0;
PICMPPKT pic;
PIPPKT   pip;
PFWORD   pw;
int      curr_byte_len;
int      word_len;
int      curr_word_len;

    word_len = (byte_len+1)/2;

    /* NOTE: all fragments except possibly the last have an even number   */
    /*       of bytes                                                     */
    /* NOTE: ICMP checksum includes the ICMP header (in 1st frag)         */
#if (INCLUDE_FRAG)
    while (msg && word_len)
    {
#endif

        pic = DCUTOICMPPKT(msg);
        pip = DCUTOIPPKT(msg);
        pw = (PFWORD)pic;  /* pw = (PFWORD)(&(pic->icmp_type)); */
        curr_byte_len = net2hs(pip->ip_len) - IP_HLEN(pip);
        curr_word_len = (curr_byte_len+1)/2;

        /* if len is odd, pad with 0                                  */
        /* NOTE: only the last fragment can be odd                    */
        /* NOTE: will never overwrite data area of packet since there */
        /*       is a dword (see fence) is in the DCU after the data  */
        /*       area                                                 */
        if (curr_byte_len & 0x01)
        {
            ((PFCHAR)pw)[curr_byte_len] = 0;
        }

        while (curr_word_len-- && word_len)
        {
            sum += *pw++;
            word_len--;
        }

#if (INCLUDE_FRAG)
        msg = DCUTOPACKET(msg)->frag_next;
    }
#endif

    sum = (sum>>16) + (sum&0xffff);
    sum += (sum>>16);
    return (word) (~sum & 0xffff);
}

#if (INCLUDE_FRAG)
/* ********************************************************************   */
/* Mostly From Comer & Stevens. Thank you                                 */
/* Udp chksum routine                                                     */
word    tc_udp_chksum(DCU msg)               /*__fn__*/
{
dword sum;
word tot_len;
word len;
word word_len;
word t;
PFWORD pw;
PUDPPKT pu;
PIPPKT pip;

    pu  = DCUTOUDPPKT(msg);
    pip = DCUTOIPPKT(msg);

    sum = 0;

    /* Calulate pseudo header values.   */
    /* ip_src & dest                    */
    pw = (PFWORD)pip->ip_src;
    sum += *pw++; sum += *pw;
    pw = (PFWORD)pip->ip_dest;
    sum += *pw++;  sum += *pw;    
           
    /* udp length + ip protocol                                            */
    /* NOTE: NCSA puts a zero byte in the pseudo header just before the ip */
    /* protocol which is a byte. This emulates that                        */
    t = hs2net((word) pip->ip_proto);
    sum += t;
    sum += pu->udp_len; /* tbd - assumes in 1st frag */

    /* Add up the udp header and the data fields;                      */
    /* point to the beginning of the UDP packet                        */
    /* NOTE: for fragments length can only be odd on the last fragment */
    /* NOTE: starting from beginning of UDP header so will still work  */
    /*       even if UDP header is fragmented                          */
    tot_len = net2hs(pu->udp_len);
    while (msg && tot_len)
    {
        pu = DCUTOUDPPKT(msg);
        pip = DCUTOIPPKT(msg);

        /* point just after IP header; for first fragment this is      */
        /* udp source|udp dest|len|checksum|... data but for all other */
        /* fragments it is data                                        */
        pw = (PFWORD)pu;       /* pw = (PFWORD) &pu->udp_source; */
        len = (word) (net2hs(pip->ip_len) - IP_HLEN(pip));

        /* convert len to words; if len is odd pad with zero   */
        word_len = len;
        if (len & 0x01)
            ((PFCHAR ) pw)[word_len++] = 0;
        word_len >>= 1;          

        /* for faster performance add in 32 word chunks instead of 1      */
        /* word chunk in the loop                                         */
        /* NOTE: a lot of CPU time is spent processing checksums; if      */
        /*       performance is an issue, you should look at the assembly */
        /*       code generated here and possibly rewrite in assembly     */
#if (USE_ASM_CHKSUM)
        sum = sum + asm_tc_ip_chksum(pw,word_len);
        pw += word_len;
#else
        while (word_len >= 32)
        {
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            word_len -= (word) 32;
        }
        /* add the remainder (<32 words) in a loop   */
        while (word_len--)
            sum += *pw++;
#endif /* (USE_ASM_CHKSUM) */
        tot_len = (word)(tot_len - len);
        msg = DCUTOPACKET(msg)->frag_next;
    }

    sum = (sum>>16)+(sum&0xffff);
    sum +=(sum>>16);
    return (word) (~sum & 0xffff);
}

#else
word    tc_udp_chksum(DCU msg)               /*__fn__*/
{
dword sum;
word len;
word t;
PFWORD pw;
PUDPPKT pu;
PIPPKT pip;

    pu = DCUTOUDPPKT(msg);
    pip = DCUTOIPPKT(msg);

    sum = 0;

    /* Calulate pseudo header values.   */
    /* ip_src & dest                    */
    pw = (PFWORD ) pip->ip_src;
    sum += *pw++; sum += *pw++;   sum += *pw++;  sum += *pw++;    
                /* udp length + ip protocol       */

    /* NCSA puts a zero byte in the pseudo header just before the ip   */
    /* protocol which is a byte. This emulates that                    */
    t = hs2net((word) pip->ip_proto);
    sum += t;
    sum += pu->udp_len;

    /* Add up the udp header and the data fields. If len is odd   */
    /* pad with zero                                              */
    pw = (PFWORD ) &pu->udp_source;  /* source|dest|len|checksum|... data */
    len = net2hs(pu->udp_len);

    if (len&0x01)
        ((PFCHAR ) pw)[len++] = 0;
    len >>= 1;          /* convert len to words */

#if (USE_ASM_CHKSUM)
    sum = sum + asm_tc_ip_chksum(pw,len);
#else
    /* NOTE: a lot of CPU time is spent processing checksums; if      */
    /*       performance is an issue, you should look at the assembly */
    /*       code generated here and possibly rewrite in assembly     */
    while (len >= 32)
    {
        sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
        sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
        sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
        sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
        sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
        sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
        sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
        sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
        len -= 32;
    }
    while (len--)
        sum += *pw++;
#endif /*  (USE_ASM_CHKSUM) */
    sum = (sum>>16)+(sum&0xffff);
    sum +=(sum>>16);
    return (word) (~sum & 0xffff);
}
#endif


#if (INCLUDE_TCP)
/* ********************************************************************   */
/* Mostly From Comer & Stevens. Thank you                                 */
/* TCP chksum routine                                                     */
/* NOTE: frag_next field in msg must be set up                            */
word tc_tcp_chksum(DCU msg)               /*__fn__*/
{
dword   sum;
word    len;
PFWORD  pw;
PTCPPKT pt;
PIPPKT  pip;
byte    save_pad;
PFBYTE  save_pw;
word    save_len;
#if (INCLUDE_FRAG)
    word total_len;
#endif

    sum = 0;

    pip = DCUTOIPPKT(msg);  

    /* Get total tcp packet length excluding IP section    */
    /* i.e. TCP header and data length                     */
#if (INCLUDE_FRAG)
    if (DCUTOPACKET(msg)->frag_next)        /* if packet is fragmented */
        len = ipf_tcp_tlen(msg, -1);
    else
    {
#endif
        len = (word) (net2hs(pip->ip_len) - (word) ((pip->ip_verlen&0x0f)<<2));
#if (INCLUDE_FRAG)
    }
#endif

    /* **************************************************   */
    /* Calulate pseudo header values.                       */
    /* ip_src & dest                                        */
    pw = (PFWORD) pip->ip_src;
    sum += *pw++; sum += *pw;
    pw = (PFWORD) pip->ip_dest;
    sum += *pw++;  sum += *pw;
    
    /* length + ip protocol       */

    /* NCSA puts a zero byte in the pseudo header just before the ip   */
    /* protocol which is a byte. This emulates that                    */
    sum += hs2net((word) pip->ip_proto);

    /* add in the length   */
    sum += hs2net(len);

    /* **************************************************   */
#if (INCLUDE_FRAG)
    total_len = len;
    while (msg && total_len)
    {
        len = (word) (net2hs(pip->ip_len) - (word) ((pip->ip_verlen&0x0f)<<2));
#endif
        pt = DCUTOTCPPKT(msg);  

        /* Add up the TCP header and the data fields.    */
        pw = (PFWORD)pt; /* pw = (PFWORD)&pt->tcp_source; ** src|dst|seq|ack|flg|win|chk|urg|len|chk|... data */

        /* If len is odd, pad with zero   */
        save_len = len;

        /* if no copy mode, packet is part of window so must restore it   */
        /* when done                                                      */
        save_pw = ((PFBYTE)pw) + len;
        save_pad = *save_pw;
        if (len & 0x01)
        {
            ((PFCHAR)pw)[len++] = 0;
        }

        len >>= 1;          /* convert len to words */
#if (USE_ASM_CHKSUM)
        sum = sum + asm_tc_ip_chksum(pw,len);
        pw += len;
#else
        /* NOTE: a lot of CPU time is spent processing checksums; if      */
        /*       performance is an issue, you should look at the assembly */
        /*       code generated here and possibly rewrite in assembly     */
        while (len >= 32)
        {
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            sum += *pw++;  sum += *pw++;  sum += *pw++;   sum += *pw++;
            len -= (word) 32;
        }
        while (len--)
            sum += *pw++;
#endif /* (USE_ASM_CHKSUM) */

        /* restore any padding which was done above   */
        if (save_len & 0x01)
            *save_pw = save_pad;

#if (INCLUDE_FRAG)
        /* total_len = (word)(total_len - len); */
        total_len = (word)(total_len - save_len); /* WHF 31Jul00: can't use len here */
        msg = DCUTOPACKET(msg)->frag_next;
    }
#endif

    /* **************************************************   */
    sum =  (sum>>16)+(sum&0xffff);
    sum += (sum>>16);
    return (word) (~sum & 0xffff);
}
#endif      /* INCLUDE_TCP */


#if (!INLINE_SUPPORT) 

typedef union
{
  word  wd;
  byte  by[2];
} UN_WORD;

/* ********************************************************************
 * Converts word in network order (big-endian) 
 * to host order (either-endian).
 * ********************************************************************/
word net2hs(word w)          /*__fn__*/
{
  return (((UN_WORD *)(&w))->by[0] << 8) | ((UN_WORD *)(&w))->by[1];
}

/* ********************************************************************
 * Converts word in host order (either-endian) 
 * to network order (big-endian).
 * ********************************************************************/
word hs2net(word w)          /*__fn__*/
{
  return (((UN_WORD *)(&w))->by[0] << 8) | ((UN_WORD *)(&w))->by[1];
}
#endif /* !INCLUDE_SUPPORT */


typedef union
{
  dword  dwd;
  byte   by[4];
} UN_DWORD;

/* ********************************************************************
 * Converts dword in network order (big-endian) 
 * to host order (either-endian).
 * ********************************************************************/
dword net2hl(dword d)          /*__fn__*/
{
  return ((dword)((UN_DWORD *)(&d))->by[0] << 24) |
         ((dword)((UN_DWORD *)(&d))->by[1] << 16) |
         ((dword)((UN_DWORD *)(&d))->by[2] <<  8) |
          (dword)((UN_DWORD *)(&d))->by[3];
}

/* ********************************************************************
 * Converts dword in host order (either-endian) 
 * to network order (big-endian).
 * ********************************************************************/
dword hl2net(dword d)          /*__fn__*/
{
  return ((dword)((UN_DWORD *)(&d))->by[0] << 24) |
         ((dword)((UN_DWORD *)(&d))->by[1] << 16) |
         ((dword)((UN_DWORD *)(&d))->by[2] <<  8) |
          (dword)((UN_DWORD *)(&d))->by[3];
}



/* ********************************************************************   */
/* Memory set,compare routines                                            */
/* ********************************************************************   */

/* ********************************************************************   */
/* memset function that takes far pointers regardless of model            */
#ifndef tc_memset
void tc_memset(PFBYTE p, byte b, int n)                      /*__fn__*/
{ while(n--) {*p++=b;} }
#endif

/* ********************************************************************   */
/* compare function that takes far pointers regardless of model           */
#ifndef tc_comparen
BOOLEAN tc_comparen(PFBYTE a, PFBYTE b, int n)            /*__fn__*/
{ while(n--) {if (*a++ != *b++) return(FALSE);} return(TRUE); }
#endif

/* ********************************************************************   */
/* copy function that takes far pointers regardless of model              */
#ifndef tc_movebytes
void tc_movebytes(PFBYTE to, PFBYTE fr, int n)            /*__fn__*/
{ while(n--) {*to++=*fr++;} }
#endif

#ifndef tc_memmove
void tc_memmove(PFVOID to, PFCVOID fr, int n)
{
PFBYTE cfr;
PFBYTE cto;

    cfr = (PFBYTE)fr;
    cto = (PFBYTE)to;
    if (fr > to)
        tc_movebytes(cto, cfr, n);
    else
    {
    int i;
        cfr += n;
        cto += n;
        for (i=0; i<n; i++)
        {
            *(--cto) =* (--cfr);
        }
    }
}
#endif

#if (defined(INCLUDE_RTIP))
/* ********************************************************************   */
/* CLOSE PORT routines                                                    */
/* ********************************************************************   */

/* ********************************************************************     */
/* int display_error_report() - display ERROR_REPORTs                       */
/*                                                                          */
/*    Displays ERROR_REPORTS; ERROR_REPORTS are callback macros to the      */
/*    application to allow the application to perform recovery for certain  */
/*    events;  It is is defined in rtip.h to call this routine.  The events */
/*    for which this routine is called is also defined in rtip.h and in     */
/*    the RTIP Reference Manual.                                            */
/*                                                                          */
/*    YOU MIGHT WANT TO CHANGE THE DEFINITION OF ERROR_REPORT TO CALL YOUR  */
/*    OWN RECOVERY ROUTINE!!!!!!!!!!                                        */
/*                                                                          */
void display_error_report(int socket_no, int reason, int subreason)  /*__fn__*/
{
    ARGSUSED_INT(socket_no);
    ARGSUSED_INT(subreason);

    switch (reason)
    {
        case TCP_RETRANS :
            DEBUG_ERROR("ERROR REPORT: TCP RETRY, socket = ", EBS_INT1, socket_no, 0);    
            break;
        case TCP_CONNECTION_CLOSING :
            DEBUG_ERROR("ERROR REPORT: TCP CONNECTION CLOSING, socket = ", EBS_INT1, socket_no, 0);   
            break;
        case ICMP_QUENCH :
            DEBUG_ERROR("ERROR REPORT: ICMP QUENCH RCVD, socket, subreason = ", EBS_INT2, socket, subreason);    
            break;
        case ICMP_UNREACH :
            DEBUG_ERROR("ERROR REPORT: ICMP UNREACHABLE RCVD, socket, subreason = ", EBS_INT2, socket, subreason);   
            break;
        case ICMP_TIME_EXCEEDED :
            DEBUG_ERROR("ERROR REPORT: ICMP TIME EXCEEDED RCVD, socket, subreason = ", EBS_INT2, socket, subreason); 
            break;
        case ICMP_PARAM_PROBLEM :
            DEBUG_ERROR("ERROR REPORT: ICMP PARAMETER PROBLEM RCVD, socket, subreason = ", EBS_INT2, socket, subreason); 
            break;
        default :
            DEBUG_ERROR("ERROR REPORT: socket number = ", EBS_INT1, socket_no, 0);  
            DEBUG_ERROR("ERROR REPORT: unknown reason, subreason = ", EBS_INT2, 
                reason, subreason); 
            break;
    }
}
#endif      /* INCLUDE_RTIP */

/* ********************************************************************   */
/* ERRNO routines                                                         */
/* ********************************************************************   */


/* ********************************************************************   */
/* int set_errno() - set errno for the calling task                       */
/*                                                                        */
/*    Saves errno for the calling task in array based on callers taskid.  */
/*                                                                        */
/*    Returns -1                                                          */
/*                                                                        */
int set_errno(int error)    /*__fn__*/
{
  task_errno[ks_get_task_index()] = error;
  return(-1);
}
    
/* ********************************************************************   */
/* KEEP COMPILER HAPPY ROUTINES                                           */
/* ********************************************************************   */

#if (KS_ARGSUSED == ARGSUSED_FUNC)       /* defined in osenv.h */
/* Used to keep the compiler happy    */
void argsused_pvoid(PFVOID p)  /*__fn__*/
{
    p = p;  
}

/* Used to keep the compiler happy    */
void argsused_int(int i)       /*__fn__*/
{
    i = i;
}
#endif

/* ********************************************************************   */
/* STRING and CHAR UTILITIES                                              */
/* ********************************************************************   */

#ifndef tc_strlen
int tc_strlen(PFCCHAR string)   /*__fn__*/
{
int len=0;

   while (string[len] != 0)
    len++;
   return len;
}
#endif

#ifndef tc_strcpy
PFCHAR tc_strcpy(PFCHAR targ, PFCCHAR src)    /*__fn__*/
{
int loop_cnt=0;

    do
    {
        targ[loop_cnt] = src[loop_cnt];
    } while(src[loop_cnt++]);
    return targ;
}
#endif

#ifndef tc_strcat
PFCHAR tc_strcat(PFCHAR targ, PFCCHAR src)    /*__fn__*/
{
int ret_val;

    ret_val = tc_strlen(targ);
    tc_strcpy(targ + ret_val, src);
    return targ;
}
#endif

/* concatonate at most n char from src to end of targ;   */
/* targ is null terminated                               */
#ifndef tc_strncat
PFCHAR tc_strncat(PFCHAR targ, PFCCHAR src, const int n)    /*__fn__*/
{
int len_targ;

    len_targ = tc_strlen(targ);
    tc_strncpy(targ+len_targ, src, n);
    targ[len_targ+n] = '\0';
    return(targ);
}
#endif

/* copy at most n chars from src to targ    */
/* NOTE: targ might not be null-terminalted */
#ifndef tc_strncpy
int tc_strncpy(PFCHAR targ, PFCCHAR src, const int n)    /*__fn__*/
{
int loop_cnt;

    for (loop_cnt=0; loop_cnt < n; loop_cnt++)
    {
        targ[loop_cnt] = src[loop_cnt];
        if (!src[loop_cnt])
            break;
    } 
                                            
    return loop_cnt;
}
#endif

/* compares 2 strings; returns 0 if they match   */
#ifndef tc_strcmp
int tc_strcmp(PFCCHAR s1, PFCCHAR s2)        /*__fn__*/
{
int index=0;

    while (s1[index] == s2[index] && s1[index] && s2[index])
    {
        index++;
    }

    if (!s1[index] && !s2[index])
        return 0;
    if (s1[index] < s2[index])
        return -1;
    else
        return 1;

}
#endif

/* compares 2 strings doing a case insensitive compare; returns 0 if they match   */
#ifndef tc_stricmp
int tc_stricmp(PFCCHAR s1, PFCCHAR s2)       /*__fn__*/
{
int index=0;
char c1, c2;

    do
    {
        c1 = s1[index];
        c2 = s2[index];

        /* convert chars to lower case if they are letters   */
        if ( (c1 >= 'A') && (c1 <= 'Z') )
            c1 = (char)('a' + (c1 - 'A'));
        if ( (c2 >= 'A') && (c2 <= 'Z') )
            c2 = (char)('a' + (c2 - 'A'));

        index++;
    } while (c1 == c2 && c1 && c2);

    if (!c1 && !c2)
        return 0;
    if (c1 < c2)
        return -1;
    else
        return 1;

}
#endif

/* compares the first n chars in 2 strings, returns 0 if they match   */
#ifndef tc_strncmp
int tc_strncmp(PFCCHAR s1, PFCCHAR s2, const int n)    /*__fn__*/
{
int index;

    for (index=0; index < n; index++)
    {
        if ( (s1[index] != s2[index]) || !s1[index] || !s2[index] )
            return(1);
    } 
    return(0);
}
#endif

/* compares n chars of 2 strings doing a case insensitive compare;   */
/* returns 0 if they match                                           */
#ifndef tc_strnicmp
int tc_strnicmp(PFCCHAR s1, PFCCHAR s2, const int n)    /*__fn__*/
{
int index;
char c1, c2;

    for (index=0; index < n; index++)
    {
        c1 = s1[index];
        c2 = s2[index];

        /* convert chars to lower case if they are letters   */
        if ( (c1 >= 'A') && (c1 <= 'Z') )
            c1 = (char)('a' + (c1 - 'A'));
        if ( (c2 >= 'A') && (c2 <= 'Z') )
            c2 = (char)('a' + (c2 - 'A'));

        if ( (c1 != c2) || !c1 || !c2 )
            return(1);
    } 
    return(0);
}
#endif

/* search string str for the string find_str   */
#ifndef tc_strstr
PFCHAR tc_strstr(PFCCHAR str, PFCCHAR find_str)   /*__fn__*/
{
PFCHAR ptr_str;
int find_len;

    ptr_str = (char *)0;
    find_len = tc_strlen(find_str);

    while (*str)    /* loop until end of string */
    {
        if (!tc_strncmp(str, find_str, find_len))
        {
            ptr_str = (PFCHAR)str;
            break;
        }
        str++;
    }
    return(ptr_str);
}
#endif

/* find character 'find_chr' in string 'str'                       */
/* For this function, find_chr == 0 means find the null-terminator */
#ifndef tc_strchr
PFCHAR tc_strchr(PFCCHAR str, const char find_chr)   /*__fn__*/
{
    do
    {
        if (*str == find_chr)
        {
            return((PFCHAR)str);
        }
    } while (*str++);

    return(0);
}
#endif

#ifndef tc_strrchr
/* find character 'find_chr' in string 'str' starting at the end of 'str'   */
PFCHAR tc_strrchr(PFCCHAR str, int find_chr)   /*__fn__*/
{
int i = tc_strlen(str);

    /* loop from eos to beginning of string;   */
    /* must start with \0                      */
    do
    {
        if (str[i] == find_chr)
        {
            return((PFCHAR)(str + i));
        }
    } while(i--);

    return(0);
}
#endif

#if (defined(INCLUDE_POP3) || INCLUDE_MODEM || defined(INCLUDE_WEB_BROWSER) || BUILD_BINARY)
/* return first occurrence of find_str in str disregarding case   */
PFCHAR tc_stristr(PFCHAR str, PFCCHAR find_str)   /*__fn__*/
{
PFCHAR ptr_str;
dword  find_len;

    ptr_str = (char *)0;
    find_len = tc_strlen(find_str);

    while (*str)    /* loop until end of string */
    {
        if (!tc_strnicmp(str, find_str, (int)find_len))
        {
            ptr_str = str;
            break;
        }
        str++;
    }
    return(ptr_str);
}
#endif

#if (defined(INCLUDE_RTIP))
/* converts a 4-byte IP address to a string   */
BOOLEAN ip_bin_to_str(PFCHAR string, PFCBYTE n)               /*__fn__*/
{
PFCHAR p;

    p = string;

    tc_itoa(n[0], p, 10);
    tc_strcat(p, ".");
    p = string+tc_strlen(string);
    tc_itoa(n[1], p, 10);
    tc_strcat(p, ".");
    p = string+tc_strlen(string);
    tc_itoa(n[2], p, 10);
    tc_strcat(p, ".");
    p = string+tc_strlen(string);
    tc_itoa(n[3], p, 10);
    return(TRUE);
}

/* converts a IP address in string format to a four byte array;      */
/* Returns TRUE if the string is an IP address or FALSE if it is not */
BOOLEAN ip_str_to_bin(PFBYTE address, PFCCHAR string)     /*__fn__*/
{
byte adbuf[IP_ALEN];
char strbuf[IP_ALEN];
int i;
int j;
int temp_val;

    for (i = 0; i < IP_ALEN; i++)
    {
        adbuf[i] = 0;
        strbuf[0] = '\0';
        for (j = 0; j < 3; j++)
        {
            if (*string == '\0' || *string == '.' || *string == ' ' )
            {
                strbuf[j] = '\0';
                break;
            }
            else if (*string < '0' || *string > '9')
                return(FALSE);
            strbuf[j] = *string++;
        }
        /* Make sure the buffer is terminated   */
        strbuf[3] = '\0';

        /* Check for too many digits eg: .xxxx.    */
        if (*string != '\0' && *string != '.')
            return(FALSE);

        /* Check for too few digits eg: ..    */
        if (j == 0)
            return(FALSE);

        /* check for < for digits in the address   */
        if (*string == '\0' && i != 3)
            return(FALSE);
        if (*string == '.')
            string++;

        /* Strip leading 0s   */
        for (j = 0; j < 3; j++)
        {
            if (strbuf[j] != '0')
            {
                /* convert the string to digit; store in int so can check   */
                /* range                                                    */
                temp_val = tc_atoi(&strbuf[j]);
                if (temp_val > 0xff)
                    return(FALSE);
                adbuf[i] = (unsigned char)temp_val;
                break;
            }
        }
    }
    tc_mv4(address, adbuf, IP_ALEN);
    return(TRUE);
}

#if (INCLUDE_TCP_TIMESTAMP || defined(INCLUDE_SNMP) || defined(INCLUDE_NFS_CLI) || defined(INCLUDE_NFS_SRV) || INCLUDE_RIP || BUILD_BINARY) 
/* ********************************************************************   */
/* DWORD ALIGNMENT ROUTINES                                               */
/* ********************************************************************   */
union lbu 
{
    byte  as_bytes[4];
    dword as_long;
};

/* return dword which is stored in memory at pd   */
/* byte array to long                             */
dword byte_to_long(PFDWORD pd)
{
union lbu l;
PFBYTE p;
    p = (PFBYTE) pd;
    l.as_bytes[0] = *(p+0);
    l.as_bytes[1] = *(p+1);
    l.as_bytes[2] = *(p+2);
    l.as_bytes[3] = *(p+3);
    return(l.as_long);
}

/* store d at pd in memory     */
/* long to byte array          */
void long_to_bytes(PFDWORD pd, dword d)
{
union lbu l;
PFBYTE p;
    p = (PFBYTE) pd;
    l.as_long = d;
    *(p+0) = l.as_bytes[0];
    *(p+1) = l.as_bytes[1];
    *(p+2) = l.as_bytes[2];
    *(p+3) = l.as_bytes[3];
}

#endif


#if (defined(INCLUDE_FTP) || defined(INCLUDE_TFTP) || defined(INCLUDE_NFS_CLI) || defined(INCLUDE_NFS_SRV) || BUILD_BINARY) 
#ifndef tc_toupper
char tc_toupper(char c)
{
    if (c >= 'a' && c <= 'z') 
        c = (char) ('A' + (char) (c - 'a'));
    return(c);
}
#endif
#endif

#if (INCLUDE_TFTP_SRV || BUILD_BINARY)
#ifndef tc_isupper
BOOLEAN tc_isupper(char c)
{
    if (c >= 'A' && c <= 'Z')   
        return(TRUE);
    return(FALSE);
}
#endif

#ifndef tc_tolower
char tc_tolower(char c)
{
char cout;

    cout = c;           
    if (c >= 'A' && c <= 'Z')   
        cout = ((char) ((c-'A')+'a'));  
    return(cout);
}
#endif  /* tc_tolower */
#endif  /* TFTP SRV || BUILD_BINARY */
#endif  /* (defined(INCLUDE_RTIP)) */

#ifndef tc_atoi
int tc_atoi(PFCHAR s)
{
    return((int)tc_atol(s));
}
#endif

#ifndef tc_atol
long tc_atol(PFCHAR s)
{
long n;
BOOLEAN neg;

    /* skip over tabs and spaces   */
    while ( (*s == ' ') || (*s == '\t') )
        s++;

    n = 0;
    neg = FALSE;

    if (*s == '-')
    {
        neg = TRUE;
        s++;
    }

    while (*s && (*s >= '0' && *s <= '9'))
    {
        n = n * 10;
        n += ((long)*s - '0');  
        s++;
    }

    if (neg)
        n = 0 - n;

    return(n);
}
#endif

/* *****************************************************   */
/* Int to HEX or Decimal converter                         */
#ifndef tc_itoa
PFCHAR tc_itoa(int  num, PFCHAR dest, int  base)                       /*__fn__*/
{
    return (tc_ltoa( (long int) num, dest, base));
}
#endif

/* Long to HEX or Decimal converter     */
#ifndef tc_ltoa
PFCHAR tc_ltoa(long num, PFCHAR dest, int base)                      /*__fn__*/
{
    if (num < 0)
    {
        num = -num;
        *dest = '-';
        tc_ultoa((unsigned long) num, dest+1, base); 
    }
    else
    {
        tc_ultoa((unsigned long) num, dest, base); 
    }
    return dest;
}
#endif

#ifndef tc_ultoa
PFCHAR tc_ultoa(unsigned long num, PFCHAR dest, int base)      /*__fn__*/
{
char buffer[33]; /* MAXINT can have 32 digits max, base 2 */
register int digit;
PFCHAR olddest = dest;
PFCHAR p;

    p = &(buffer[32]);  

    *p = '\0';

    /* Convert num to a string going from dest[31] backwards    */
    /* Nasty little ItoA algorithm                              */
    do
    {
        digit = (int) (num % (word)base);

#if (1)
        *(--p) =
          (char)(digit<10 ? (char)(digit + '0') : (char)((digit-10) + 'a'));
#else
        *(--p) =
          (char)(digit<10 ? (char)(digit + '0') : (char)((digit-10) + 'A'));
#endif
        num /= (word)base;
    }
    while (num);

    /* Now put the converted string at the beginning of the buffer   */
    while((*dest++=*p++)!='\0')
    {
        /* do nothing */
    }

    return (olddest);
}
#endif

#ifndef tc_isdigit
/* return TRUE is ch is a digit   */
int tc_isdigit(char ch)
{
    return(ch >= '0' && ch <= '9');
}
#endif

/* ********************************************************************   */
/* SELECT UTILITIES                                                       */
/* used by xn_line utilities, SNMP, TELNET SERVER and BOOTP               */
/* ********************************************************************   */

#if (defined(INCLUDE_RTIP) || defined(WEBC_WINSOCK))

/* ********************************************************************   */
/* check if socket is ready for read/accept - wait                        */
/* returns the following:                                                 */
/*      FALSE if neither is ready                                         */
/*      TRUE if socket is ready                                           */
BOOLEAN do_read_select(int socket_no, long wait)       /*__fn__*/
{
fd_set fd_read;
struct timeval to;
int ret_val;
#ifdef USE_NORTEL_SELECT
int nfds = socket_no + 1;
#endif

    FD_ZERO(&fd_read);
    FD_SET(socket_no, &fd_read);
    if (wait == RTIP_INF)
    {
#ifdef USE_NORTEL_SELECT
        ret_val = select(nfds, (PFDSET)&fd_read, (PFDSET)0, 
                         (PFDSET)0, (PTIMEVAL)0);
#else
        ret_val = select(1, (PFDSET)&fd_read, (PFDSET)0, 
                         (PFDSET)0, (PTIMEVAL)0);
#endif
    }
    else
    {
        to.tv_sec = wait;
        to.tv_usec = 0;
#ifdef USE_NORTEL_SELECT
        ret_val = select(nfds, (PFDSET)&fd_read, (PFDSET)0, 
                         (PFDSET)0, (PTIMEVAL)&to);
#else
        ret_val = select(1, (PFDSET)&fd_read, (PFDSET)0, 
                         (PFDSET)0, (PTIMEVAL)&to);
#endif
    }
    if (ret_val < 1)
        return(FALSE);

    if (FD_ISSET(socket_no, &fd_read))
        return(TRUE);

    DEBUG_ERROR("do_read_select() - oops!", NOVAR, 0, 0);   /* tbd */
    return(FALSE);
}


/* ********************************************************************   */
/* check if socket is ready for write/connect;                            */
/* returns TRUE if it is ready or FALSE if a timeout occurs               */
BOOLEAN do_write_select(int socket_no, long wait)       /*__fn__*/
{
fd_set fd_write;
struct timeval to;

    FD_ZERO(&fd_write);
    FD_SET(socket_no, &fd_write);
    to.tv_sec = wait;
    to.tv_usec = 0;

#ifdef USE_NORTEL_SELECT
    if (select(socket_no+1, (PFDSET)0, (PFDSET)&fd_write, (PFDSET)0, 
               (PTIMEVAL)&to) < 0)
#else
    if (select(1, (PFDSET)0, (PFDSET)&fd_write, (PFDSET)0, 
               (PTIMEVAL)&to) < 0)
#endif
    {
        return(FALSE);
    }

    if (FD_ISSET(socket_no, &fd_write))
        return(TRUE);

    DEBUG_ERROR("do_write_select() - timed out", NOVAR, 0, 0);  
    return(FALSE);
}

#ifdef NDS_UNUSED_CODE
/* ********************************************************************   */
/* set_blocking_mode - put socket in blocking mode                        */
/*                                                                        */
/* Returns TRUE if successful, FALSE if error                             */
BOOLEAN set_blocking_mode(int sock)
{
unsigned long arg;

    /* turn blocking off so receive will return an error if request   */
    /* has not arrived; select should be used to ensure receive only  */
    /* called if request has arrived                                  */
    arg = 0;   /* disable non-blocking mode (enable blocking) */
    if (ioctlsocket(sock, FIONBIO, 
                    (unsigned long  *)&arg) != 0) 
    {
        return(FALSE);
    }
    return(TRUE);
}
#endif /* NDS_UNUSED_CODE */

/* ********************************************************************   */
/* set_non_blocking_mode - put socket in non-blocking mode                */
/*                                                                        */
/* Returns TRUE if successful, FALSE if error                             */
BOOLEAN set_non_blocking_mode(int sock)
{
unsigned long arg;

    /* turn blocking off so receive will return an error if request   */
    /* has not arrived; select should be used to ensure receive only  */
    /* called if request has arrived                                  */
    arg = 1;   /* enable non-blocking mode */
    if (ioctlsocket(sock, FIONBIO, 
                    (unsigned long  *)&arg) != 0) 
    {
        return(FALSE);
    }
    return(TRUE);
}

#endif /* INCLUDE_RTIP */

