/*                                                                      */
/* DEBUG.C - DISPLAY functions                                          */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <stdio.h>
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include <ctype.h>  /* for isigit.c */
#include "rtip.h" 
#if (defined(INCLUDE_SNMP))
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
#include "md5.h"
#endif
#include "snmp.h"
#endif
#include "rtipdbug.h" 
#if (LOG_FILE && DO_FILE)
#include    <stdio.h>
#endif



/* *****************************************************   */
/* YOU MIGHT WANT TO MODIFY THE FOLLOWING:                 */

#if (LOG_FILE && DO_RS232)
  /* Select comm rate                                      */
  /* #define  commRate        1    // 115200 baud divisor  */
  #define  commRate        6    /* 19200 baud divisor  */
  /* #define  commRate        12   // 9600 baud divisor    */
  /* #define  commRate        48   // 2400 baud divisor    */
  /* #define  commRate        96   // 1200 baud divisor    */
#endif

#define SAY_RADIX 16            /* 16 = integers written in hex */
                                /* 10 = integers written in decimal   */

/* file name to write diagnostic and error messages (only used if   */
/* IO_TYPE is set to DO_FILE_IO (see debug.h)                       */
#if (LOG_FILE && DO_FILE)
  #define DEBUG_FILE_NAME "a:debug.out"
#endif

/* *****************************************************   */
/* THE REST OF FILE PROBABLY DOES NOT NEED MODIFICATION:   */

#if (LOG_FILE && DO_RS232)
  #if (!defined(EBSMC860TERM))    
    /* *****************************************************   */
    /* UART register offsets from sayportBase                  */

    #define THR    0
    #define RBR    0
    #define BRDL   0
    #define IER    1
    #define BRDH   1
    #define IIR    2
    #define FCR    2
    #define LCR    3
    #define MCR    4
    #define LSR    5
    #define MSR    6
  #endif
#endif

/*Misc   */
#ifdef __TURBOC__
  #define _asm      asm      
  #ifndef _inp
    #define _inp      inp
  #endif
  #ifndef _outp
    #define _outp     outp
  #endif
#endif


/* *****************************************************   */
/* Protoype functions                                      */
#if (LOG_FILE && DO_RS232)
  static void  commInit(word comm_port);
  static void  ioDLY(void);
  static void send_a_char(unsigned char c);
  static void send_a_string(PFCHAR p);
#endif
/* *****************************************************   */
#if (!USE_DB_L0)        /* matches up with endif near end of file */

extern const char  hmap[17];
extern word     say_port;
#if (LOG_FILE && DO_FILE)
  extern FILE    *say_fp;
#endif
extern int      write_to_file;
extern BOOLEAN  say_init_done;
extern BOOLEAN  print_debug_log;
extern int  in_irq;

#if (defined(INCLUDE_RTIP))
  /* rtip data   */
  #if (INCLUDE_TCP)
    extern POS_LIST root_tcp_lists[NUM_TCP_LISTS];   
  #endif
  #if (INCLUDE_UDP)
    extern POS_LIST root_udp_lists[NUM_UDP_LISTS];   
    #if (INCLUDE_RAW)
      extern POS_LIST root_raw_lists[NUM_UDP_LISTS];   
    #endif
  #endif
  #if (INCLUDE_ARP)
    extern ARPCACHE  tc_arpcache[CFG_ARPCLEN];        /* arp cache */
  #endif /* INCLUDE_ARP */
  #if (INCLUDE_ROUTING_TABLE)
    extern ROUTE  rt_table[CFG_RTSIZE];   /* routing table */
  #endif
#endif /* (defined(INCLUDE_RTIP) */

/* Select COMM portBase and interrupt number   */
#if (LOG_FILE && DO_RS232)
  extern unsigned  sayportBase;   /* I/O address for COM */
  extern word      saycommIRQ;    /* IRQ number for COM */
#endif

#if (defined(IX86))
  extern char  fgcolor;
  extern char  bgcolor;
#endif

/* *****************************************************   */
/* global variables                                        */

char  hex_string[140];    /* must be at least 123 */


/* *****************************************************   */
/* INITIALIZATION and CLOSE                                */
/* *****************************************************   */
/* For debugging                                           */
void say_init(int to_file, word comm_port)
{
  write_to_file = to_file;  /* save info for all calls to say_file */
    
  /* initialize rs232 interface   */
  if (write_to_file == DO_RS232_IO)
  {
#if (LOG_FILE && DO_RS232)
    commInit(comm_port);
#else
    ARGSUSED_INT(comm_port);
#endif
  }
  else if (write_to_file == DO_FILE_IO)
  {
#if (LOG_FILE && DO_FILE)
    say_fp = 0;
    say_fp = fopen(DEBUG_FILE_NAME, "w+");
    say_init_done = TRUE;
    if (say_fp == 0)
      say(SCREEN_TYPE, "open fail");
    else
      say(FILE_TYPE, "** OPEN FILE WORKED\n");
#endif
  }
}

void say_close(void)
{
  if (!print_debug_log)
    return;

#if (LOG_FILE && DO_FILE)
  if (say_fp != 0)
  {
    if (say_init_done)
    {
      fflush(say_fp);
      fclose(say_fp);
    }
  }
#endif
}

/* *****************************************************    */
/* COMM PORT ROUTINES                                       */
/* *****************************************************    */
/* Communication initialization. Call from main application */
/* initialization function.                                 */

#if (LOG_FILE && DO_RS232)
static void commInit(word comm_port)
{
#if (defined(EBSMC860TERM))
    return;
#else
    switch (comm_port)
    {
        case 1 :
            sayportBase = 0x3F8;   /* I/O address for COM1  */
            saycommIRQ  =     4;   /* IRQ for COM1  */
            break;
        case 2 :
            sayportBase = 0x2F8;   /* I/O address for COM2  */
            saycommIRQ  =     3;   /* IRQ for COM2  */
            break;
        case 3 :
            sayportBase = 0x3E8;   /* I/O address for COM3  */
            saycommIRQ  =     4;   /* IRQ for COM3  */
            break;
        case 4 :
            sayportBase = 0x2E8;   /* I/O address for COM4  */
            saycommIRQ  =     3;   /* IRQ for COM4  */
            break;
        default:
            sayportBase = 0x3F8;   /* I/O address for COM1  */
            saycommIRQ  =     4;   /* IRQ for COM1  */
            say(SCREEN_TYPE, "commInit - illegal comm port - set to 1");
            break;
    }

   /*Initialize UART   */
   OS_ENTER_CRITICAL();

   /*Set communication rate and parameters   */
   OUTBYTE(sayportBase + LCR, 0x80);   /*divisor access */
   ioDLY();
   OUTBYTE(sayportBase + BRDL, commRate);
   ioDLY();
   OUTBYTE(sayportBase + BRDH, 0);
   ioDLY();
   OUTBYTE(sayportBase + LCR, 0x03);   /*divisor off, no parity, 1 stop bit, 8 bits */
   ioDLY();

   /*Clear existing interrupts   */
   INBYTE(sayportBase + LSR);
   ioDLY();
   INBYTE(sayportBase + MSR);
   ioDLY();
   INBYTE(sayportBase + RBR);
   ioDLY();

   /* Disable all interrupts    */
   OUTBYTE(sayportBase + IER, 0);
   ioDLY();

   /*Unmask comm interrupt in PIC                        */
/*   OUTBYTE(IMREG, INBYTE(IMREG) & ~(1 << saycommIRQ)); */
   ioDLY();

   /*Enable interrupt signal and DTR   */
/*   OUTBYTE(sayportBase + MCR, 0x0b); */
   ioDLY();

   OS_EXIT_CRITICAL();
#endif
}

#if (!defined(EBSMC860TERM))

static void send_a_char(unsigned char c)
{
unsigned char l;
unsigned char ctl;

    /* Check for ^q   */
    l = (unsigned char)INBYTE(sayportBase + LSR);
    if (l & 0x01)
    {
        ctl = (unsigned char)INBYTE(sayportBase + RBR);
        if (ctl == 19) /* ^s */
        {
            do
            {
                l = (unsigned char)INBYTE(sayportBase + LSR);
                if (l & 0x01)
                {
                    ctl = (unsigned char)INBYTE(sayportBase + RBR);
                }
            } while (ctl != 17);    /* ^q */
        }

    }

    /* Wait for transmitter emplty   */
    do
    {
         l = (unsigned char)INBYTE(sayportBase + LSR);
    }
    while (!(l & 0x40));

   
   OUTBYTE(sayportBase + THR, c);
   ioDLY();
}
#endif /* (!defined(MC68360)) */

static void send_a_string(PFCHAR p)
{
#if (defined(EBSMC860TERM))
    tm_puts(p);
#else
    while (*p)
    {
        send_a_char(*p++);
    }
#endif
}

static void ioDLY(void)
{
}

#endif


/* *****************************************************   */
/* SAY TO SCREEN, RS232, FILE ROUTINES                     */
/* *****************************************************   */
void do_say_screen(PFCHAR string)     /* __fn__ */
{
    /* call back to the application to write the string   */
    aos_wr_screen_string(string, (BOOLEAN)(in_irq > 0));
}

/* *****************************************************   */
void do_say_file(PFCHAR string)
{

    if (write_to_file == DO_FILE_IO)   
    {
#        if (DO_FILE && LOG_FILE)
            if (say_fp == 0)
                return;
            else
            {
                fprintf(say_fp, "%s\n", string);
                fflush(say_fp);
            }
#        endif
    }
 
    /* write over rs232 port   */
    else if (write_to_file == DO_RS232_IO)   
    {
#        if (LOG_FILE && DO_RS232)
            send_a_string(string);
            send_a_string("\r\n");
#        endif

        return;
    }

    /* or write to screen   */
    else if (write_to_file == DO_SCREEN_IO)   
    {
        do_say_screen(string);
    }
}

void say_file(PFCHAR string)     /* __fn__ */
{
    do_say_file(string);
}


/* ********************************************************************   */
/* *****************************************************                  */
/* *****************************************************              */
/* NOTE: all say_xxx call this routine after formatting output string */
/* out_type could be: FILE_TYPE, SCREEN_TYPE                          */
void say_out(int out_type, PFCHAR string)
{
    if (!say_init_done)
    {
        say_init(IO_TYPE, say_port); 
        say_init_done = TRUE;
    }

/*    lock_tsk();   */
    if (out_type == FILE_TYPE)
        say_file(string);
    else if (out_type == SCREEN_TYPE) 
        do_say_screen(string);
    else
        say_file("ERROR:say_out - illegal 1st parameter");
/*    unlock_tsk();   */
}


/* *****************************************************   */
/* FORMAT ROUTINES                                         */
/* *****************************************************   */

/* NDS version */
void say_hex(int out_type, PFCCHAR comment, PFBYTE p, int tot_len)     /* __fn__ */
{
  dword len;
  int s;
  int nWords;
  int rem_len;
  USHORT curr_len;
  char s2[120];

  if (tc_strlen(comment) > 0)
  {
    tc_strcpy(s2, comment);
    say_out(out_type, s2);
  }

  if (!tot_len)
  {
    tc_strcpy(s2, "(No Data)");
    say_out(out_type, s2);
  }
  else
  {
    for (rem_len = tot_len; rem_len;  )
    {
      len = 0;
      s = 0;
      curr_len = (USHORT)(tot_len - rem_len);
      hex_string[len++]= hmap[(curr_len >> 12) & 0x0f];
      hex_string[len++]= hmap[(curr_len >> 8) & 0x0f];
      hex_string[len++]= hmap[(curr_len >> 4) & 0x0f];
      hex_string[len++]= hmap[curr_len & 0x0f];
      hex_string[len++]= '/';

      s2[s++] = ' ';  /* separates ascii dump from hex */
      
      /* write one line's worth of data */
      for (nWords = 16; rem_len && nWords; --nWords)
      {
        /* add to hex dump */
        hex_string[len++] = hmap[(*p) >> 4];
        hex_string[len++] = hmap[(*p) & 0x0f];
        hex_string[len++] = (nWords == 9) ? '-' : ' ';

        /* add to ascii dump */
        if (isprint(*p))
        {
          s2[s++] = (char)(*p);
        }
        else
        {
          s2[s++] = '.';
        }

        ++p;
        --rem_len;
      }

      /* pad all hex dumps to same length (only affects final line) */
      while (nWords)
      {
        hex_string[len++] = ' ';
        hex_string[len++] = ' ';
        hex_string[len++] = ' ';
        --nWords;
      }
      
      s2[s] = '\0';                    /* terminate the ascii dump */
      tc_strcpy(&hex_string[len], s2); /* add on the ascii dump to the unterminated hex dump */
      say_out(out_type, hex_string);   /* output the whole line */
    }
  }
}


void say(int out_type, PFCCHAR comment)
{
char s2[120];

    tc_strcpy(s2, comment);
    say_out(out_type, s2);
}

void say_int(int out_type, PFCCHAR string, int val)
{
char s2[120];
int len;

    for (len=0; len<100; len++)
    {
        s2[len] = string[len];
        if (string[len] == '\0')
            break;
    }

    s2[len] = ' ';
    tc_itoa(val, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);
}


void say_ip_addr(int out_type, PFCCHAR comment, byte  *addr)
{
  char  say_string[120];
  dword len;

  say_string[sizeof(say_string) - 16] = '\0';  /* 'cos when strncpy truncates it omits NULL-terminator */
  len = tc_strlen(tc_strncpy(say_string, comment, sizeof(say_string) - 16)); /* reserve space for IP addr */
  
  len += tc_strlen(tc_itoa(addr[0], say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */

  len += tc_strlen(tc_itoa(addr[1], say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */
  
  len += tc_strlen(tc_itoa(addr[2], say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */
  
  tc_itoa(addr[3], say_string + len, 10);
  
  say_out(out_type, (PFCHAR)say_string);
}

void say_ether_addr(int out_type, PFCCHAR comment, byte  *addr)
{
  char  say_string[120];
  dword len;

  say_string[sizeof(say_string) - 18] = '\0';  /* 'cos when strncpy truncates it omits NULL-terminator */
  len = tc_strlen(tc_strncpy(say_string, comment, sizeof(say_string) - 18)); /* reserve space for Ether addr */

  len += tc_strlen(tc_itoa(addr[0], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */

  len += tc_strlen(tc_itoa(addr[1], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */
  
  len += tc_strlen(tc_itoa(addr[2], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */
  
  len += tc_strlen(tc_itoa(addr[3], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */
  
  len += tc_strlen(tc_itoa(addr[4], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */
  
  len += tc_strlen(tc_itoa(addr[5], say_string + len, 16));

  say_out(out_type, (PFCHAR)say_string);
}


void say_int2(int out_type, PFCCHAR comment, int val1, int val2)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;
    }

    s2[len] = ' ';
    tc_itoa(val1, s2+len+1, SAY_RADIX);

    len = tc_strlen(s2);
    s2[len] = ' ';
    tc_itoa(val2, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

void say_lint(int out_type, PFCCHAR comment, long val1)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;
    }

    s2[len] = ' ';
    tc_ltoa(val1, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

void say_lint2(int out_type, PFCCHAR comment, long val1, long val2)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;
    }

    s2[len] = ' ';
    tc_ltoa(val1, s2+len+1, SAY_RADIX);

    len = tc_strlen(s2);
    s2[len] = ' ';
    tc_ltoa(val2, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

void say_dint(int out_type, PFCCHAR comment, dword val1)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;      
    }

    s2[len] = ' ';
    tc_ultoa(val1, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

void say_dint2(int out_type, PFCCHAR comment, dword val1, dword val2)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;
    }

    s2[len] = ' ';
    tc_ultoa(val1, s2+len+1, SAY_RADIX);

    len = tc_strlen(s2);
    s2[len] = ' ';
    tc_ultoa(val2, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

void say_ptr(int out_type, PFCCHAR comment, PFVOID val1)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;      
    }

    s2[len] = ' ';

    tc_sprintf(s2+len+1, "%p", val1);

    say_out(out_type, s2);

}

void say_ptr2(int out_type, PFCCHAR comment, PFVOID val1, PFVOID val2)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;      
    }

    s2[len] = ' ';

    tc_sprintf(s2+len+1, "%p %p", val1, val2);

    say_out(out_type, s2);

}

void say_str(int out_type, PFCCHAR comment, PFCHAR str1)
{
  char s2[120];
  dword len;
  dword rem;

  s2[sizeof(s2) - 1] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  
  rem = tc_strlen(comment);
  len = tc_strlen(tc_strncpy(s2, comment, sizeof(s2) - 1));

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = tc_strlen(tc_strncpy(s2, comment + len, sizeof(s2) - 1));
  }    

  /* (Last part of) comment is now in s2 buffer */
  if (!str1)
  {
    str1 = "(NULL)";
  }

  rem = tc_strlen(str1);
  s2[sizeof(s2) - 1 - len] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  len = tc_strlen(tc_strncpy(s2 + len, str1, sizeof(s2) - 1 - len)); /* append what we can */

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = tc_strlen(tc_strncpy(s2, str1 + len, sizeof(s2) - 1));
  }    

  /* (Last part of) str1 (and perhaps comment as well) is now in s2 buffer */
  say_out(out_type, s2);
}

void say_str2(int out_type, PFCCHAR comment, PFCHAR str1, PFCHAR str2)
{
  char s2[120];
  dword len;
  dword rem;

  s2[sizeof(s2) - 1] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  
  rem = tc_strlen(comment);
  len = tc_strlen(tc_strncpy(s2, comment, sizeof(s2) - 1));

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = tc_strlen(tc_strncpy(s2, comment + len, sizeof(s2) - 1));
  }    

  /* (Last part of) comment is now in s2 buffer */
  if (!str1)
  {
    str1 = "(NULL)";
  }

  rem = tc_strlen(str1);
  s2[sizeof(s2) - 1 - len] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  len = tc_strlen(tc_strncpy(s2 + len, str1, sizeof(s2) - 1 - len)); /* append what we can */

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = tc_strlen(tc_strncpy(s2, str1 + len, sizeof(s2) - 1));
  }    

  /* (Last part of) str1 (and perhaps comment as well) is now in s2 buffer */
  if (!str2)
  {
    str2 = "(NULL)";
  }

  rem = tc_strlen(str2);
  s2[sizeof(s2) - 1 - len] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  len = tc_strlen(tc_strncpy(s2 + len, str2, sizeof(s2) - 1 - len)); /* append what we can */

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = tc_strlen(tc_strncpy(s2, str2 + len, sizeof(s2) - 1));
  }    

  /* (Last part of) str2 (and perhaps str1 & comment as well) is now in s2 buffer */
  say_out(out_type, s2);
}


/* ********************************************************************   */
/* LOCK AND UNLOCK                                                        */
/* ********************************************************************   */
#if (defined(INCLUDE_RTIP))

/* ********************************************************************   */
/* PORTS LISTS                                                            */
/* ********************************************************************   */
void say_ports_tcp(int out_type, PFCCHAR comment)
{
#if (INCLUDE_TCP)
PTCPPORT port;
#endif
char s2[120];

    tc_strcpy(s2, comment);
    say_out(out_type, s2);

#if (INCLUDE_TCP)
    port = (PTCPPORT)root_tcp_lists[MASTER_LIST];
    while (port)
    {
        say_int2(out_type, "say_ports - master TCP port - state,index = ", 
            port->state, port->ap.ctrl.index);
        say_int2(out_type, "          - master TCP - tcp_port_type, port_flags = ", 
                port->tcp_port_type, port->ap.port_flags);
        if (port->ap.port_flags & PORT_BOUND) 
        {
             DEBUG_ERROR(   "         - master TCP - bound to ", IPADDR,
                 port->out_ip_temp.ip_src, 0);
        }
        say_int2(out_type, "          - master TCP - out.port, in.port = ", 
            port->out.port, port->in.port);
        port = (PTCPPORT)os_list_next_entry_off(root_tcp_lists[MASTER_LIST], 
                                            (POS_LIST)port, ZERO_OFFSET);
    }

    port = (PTCPPORT)root_tcp_lists[LISTEN_LIST];
    while (port)
    {
        say_int2(out_type, "say_ports - listen TCP port - state,index = ", 
            port->state, port->ap.ctrl.index);
        if (port->ap.port_flags & PORT_BOUND) 
        {
             DEBUG_ERROR(   "         - listen TCP - bound to ", IPADDR,
                 port->out_ip_temp.ip_src, 0);
        }
        say_int2(out_type, "          - listen TCP - out.port, in.port = ", 
            port->out.port, port->in.port);
        say_int2(out_type, "          - listen TCP - tcp_port_type, port_flags = ", 
                port->tcp_port_type, port->ap.port_flags);
        say_ip_addr(out_type, "          - listen TCP - src IP addr ",
            port->out_ip_temp.ip_src);
        port = (PTCPPORT)os_list_next_entry_off(root_tcp_lists[LISTEN_LIST], 
                                                (POS_LIST)port, ZERO_OFFSET);
    }

    port = (PTCPPORT)root_tcp_lists[SOCKET_LIST];
    while (port)
    {
        say_int2(out_type, "say_ports - socket TCP port - state,index = ", 
                port->state, port->ap.ctrl.index);
        say_int2(out_type, "          - socket TCP - tcp_port_type, port_flags = ", 
                port->tcp_port_type, port->ap.port_flags);
        if (port->ap.port_flags & PORT_BOUND) 
        {
             DEBUG_ERROR(   "         - socket TCP - bound to ", IPADDR,
                 port->out_ip_temp.ip_src, 0);
        }
        say_int2(out_type, "          - socket TCP - out.port, in.port = ", 
            port->out.port, port->in.port);
        port = (PTCPPORT)os_list_next_entry_off(root_tcp_lists[SOCKET_LIST], 
                                                (POS_LIST)port, ZERO_OFFSET);
    }

    port = (PTCPPORT)root_tcp_lists[ACTIVE_LIST];
    while (port)
    {
        say_int2(out_type, "say_ports - active TCP port - state,index = ", 
                port->state, port->ap.ctrl.index);
        say_int2(out_type, "          - active TCP - out.port, in.port = ", 
            port->out.port, port->in.port);
        say_ip_addr(out_type, "          - active TCP - src IP addr ",
            port->out_ip_temp.ip_src);
        say_ip_addr(out_type, "          - active TCP - dest IP addr ",
            port->out_ip_temp.ip_dest);
        say_int2(out_type, "          - active TCP - port_flags (0x100=API_CLOSE_DONE),options(0x200=REUSE) = ", 
                port->ap.port_flags, port->ap.options);
        say_int2(out_type, "          - active TCP - in.contain, out.contain",
                port->in.contain, port->out.contain);
        port = (PTCPPORT)os_list_next_entry_off(root_tcp_lists[ACTIVE_LIST], 
                                                (POS_LIST)port, ZERO_OFFSET);
    }

#endif      /* end of if INCLUDE_TCP */
}   

void say_ports_udp(int out_type, PFCCHAR comment)
{
#if (INCLUDE_UDP)
PUDPPORT udp_port;
PUDPPKT  udp_pkt;    /* Default UDP packet info in our port structure */
PIPPKT   ip_pkt;     /* Default UDP packet info in our port structure */
#endif
char s2[120];

    tc_strcpy(s2, comment);
    say_out(out_type, s2);

#if (INCLUDE_UDP)
    udp_port = (PUDPPORT)root_udp_lists[ACTIVE_LIST];
    while (udp_port)
    {
        udp_pkt = (PUDPPKT) &(udp_port->udp_connection);
        ip_pkt  = (PIPPKT) &(udp_port->ip_connection);
        say_int(out_type, "say_ports - active UDP port, index =", 
                udp_port->ap.ctrl.index);
        say_dint2(out_type, "          - active UDP - dest port, src port = ", 
                udp_pkt->udp_dest, udp_pkt->udp_source);
        say_ip_addr(out_type, "          - active UDP - src IP addr = ",
                    ip_pkt->ip_src);
        say_ip_addr(out_type, "          - active UDP - dest IP addr = ",
                    ip_pkt->ip_dest);
        udp_port = (PUDPPORT)os_list_next_entry_off(root_udp_lists[ACTIVE_LIST], 
                                                    (POS_LIST)udp_port, ZERO_OFFSET);
    }

    udp_port = (PUDPPORT)root_udp_lists[SOCKET_LIST];
    while (udp_port)
    {
        udp_pkt = (PUDPPKT) &(udp_port->udp_connection);
        ip_pkt  = (PIPPKT) &(udp_port->ip_connection);
        say_int(out_type, "say_ports - socket UDP port, index =", 
                udp_port->ap.ctrl.index);
        say_dint2(out_type, "          - socket UDP - dest port, src port = ", 
                udp_pkt->udp_dest, udp_pkt->udp_source);
        say_ip_addr(out_type, "          - socket UDP - src IP addr = ",
                    ip_pkt->ip_src);
        say_ip_addr(out_type, "          - socket UDP - dest IP addr = ",
                    ip_pkt->ip_dest);
        udp_port = (PUDPPORT)os_list_next_entry_off(root_udp_lists[SOCKET_LIST], 
                                                    (POS_LIST)udp_port, ZERO_OFFSET);
    }
#endif
}   

void say_ports_raw(int out_type, PFCCHAR comment)
{
#if (INCLUDE_RAW)
PUDPPORT raw_port;
PUDPPKT  raw_pkt;    /* Default UDP packet info in our port structure */
PIPPKT   ip_pkt;     /* Default UDP packet info in our port structure */
#endif
char s2[120];

    tc_strcpy(s2, comment);
    say_out(out_type, s2);

#if (INCLUDE_RAW)
    raw_port = (PUDPPORT)root_raw_lists[ACTIVE_LIST];
    while (raw_port)
    {
        raw_pkt = (PUDPPKT) &(raw_port->udp_connection);
        ip_pkt  = (PIPPKT) &(raw_port->ip_connection);
        say_int(out_type, "say_ports - active RAW port, index =", 
                raw_port->ap.ctrl.index);
        say_int2(out_type, "          - active RAW - dest port, src port = ", 
                raw_pkt->udp_dest, raw_pkt->udp_source);
        say_ip_addr(out_type, "          - active RAW - src IP addr = ",
                    ip_pkt->ip_src);
        say_ip_addr(out_type, "          - active RAW - dest IP addr = ",
                    ip_pkt->ip_dest);
        raw_port = (PUDPPORT)os_list_next_entry_off(root_raw_lists[ACTIVE_LIST], 
                                                    (POS_LIST)raw_port, ZERO_OFFSET);
    }

    raw_port = (PUDPPORT)root_raw_lists[SOCKET_LIST];
    while (raw_port)
    {
        raw_pkt = (PUDPPKT) &(raw_port->udp_connection);
        ip_pkt  = (PIPPKT) &(raw_port->ip_connection);
        say_int(out_type, "say_ports - socket RAW port, index =", 
                raw_port->ap.ctrl.index);
        say_int2(out_type, "          - socket RAW - dest port, src port = ", 
                raw_pkt->udp_dest, raw_pkt->udp_source);
        say_ip_addr(out_type, "          - socket RAW - src IP addr = ",
                    ip_pkt->ip_src);
        say_ip_addr(out_type, "          - socket RAW - dest IP addr = ",
                    ip_pkt->ip_dest);
        raw_port = (PUDPPORT)os_list_next_entry_off(root_raw_lists[SOCKET_LIST], 
                                                    (POS_LIST)raw_port, ZERO_OFFSET);
    }
#endif
}   

void say_ports_ping(int out_type, PFCCHAR comment)
{
#if (INCLUDE_PING)
PANYPORT port;
PIFACE pi;
int iface_off;
#endif
char s2[120];

    tc_strcpy(s2, comment);
    say_out(out_type, s2);

#if (INCLUDE_PING)
#if (CFG_NIFACES == 1)
    iface_off = 0;
#else
    for (iface_off = 0; iface_off < CFG_NIFACES; iface_off++)
#endif
    {
        /* get interface   */
        pi = tc_ino2_iface(iface_off, DONT_SET_ERRNO);
        if (pi)
        {

            port = (PANYPORT)(pi->ctrl.root_ping_ports);
            while (port)
            {
                say_int2(out_type, "say_ports - ping - iface, seq = ", 
                    iface_off, port->ping_sequence);
                port = (PANYPORT)os_list_next_entry_off(pi->ctrl.root_ping_ports,
                                                        (POS_LIST)port, ZERO_OFFSET);
            }
        }
    }
#endif      /* end of if INCLUDE_PING */
}   

#if (INCLUDE_ROUTING_TABLE)
/* ********************************************************************   */
/* ROUTING TABLE                                                          */
/* ********************************************************************   */
void say_rt_entry(int out_type, int i, PROUTE prt)
{
    if (i == -1)
        say_out(out_type, "rt entry");
    else
        say_int(out_type, "rt entry ", i);
    say_ip_addr(out_type, "  rt_dest  ", prt->rt_dest);
    say_ip_addr(out_type, "  rt_mask  ", prt->rt_mask);
    say_ip_addr(out_type, "  rt_gw    ", prt->rt_gw);
    say_int(out_type,     "  rt_iface  =", prt->rt_iface);
    say_dint(out_type,    "  rt_metric =", prt->rt_metric);
#if (INCLUDE_RT_TTL)
    say_int(out_type,     "  rt_ttl    =", prt->rt_ttl);
#endif
    say_int(out_type,     "  rt_flags  =", prt->rt_flags);
#if (INCLUDE_RT_LOCK)
    say_int(out_type,     "  rt_usecnt =", prt->rt_usecnt);
#endif
}

extern POS_LIST root_rt_default;
void say_rt(int out_type)
{
int    i;
PROUTE prt;

    say_out(out_type, "ROUTING TABLE");
    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));

        /* if entry is not valid, continue   */
#if (INCLUDE_RT_TTL)
        if (prt->rt_ttl > 0)
#else
        if (prt->rt_flags & RT_INUSE)
#endif
        {
            say_rt_entry(out_type, i, prt);
        }
    }

    say_out(out_type, "DEFAULT GATEWAYS");
    prt = (PROUTE)(root_rt_default);
    while (prt)
    {
        say_rt_entry(out_type, -1, prt);
        prt = (PROUTE)os_list_next_entry_off(root_rt_default,
                                             (POS_LIST)prt, ROUTE_OFFSET);
    }
}
#endif      /* INCLUDE_ROUTING_TABLE */

#if (INCLUDE_ARP)
/*****************************************************************   */
/*ARP CACHE                                                          */
/*****************************************************************   */
void say_arpcache_entry(int out_type, int index)
{
PARPCACHE p;

    p = tc_arpcache;

    switch (p[index].arpc_state)
    {
    case ARPC_STATE_FREE:
        say_int(out_type, "arpcache index, state = FREE", index);
        break;
    case ARPC_STATE_PENDING:
        say_int(out_type, "arpcache index, state = PENDING", index);
        break;
    case ARPC_STATE_RESOLVED:
        say_int(out_type, "arpcache index, state = RESOLVED", index);
        break;
    }

    if (p[index].arpc_state != ARPC_STATE_FREE)
    {
        if (p[index].pi)
        {
            say_int(out_type, "interface = ", p[index].pi->ctrl.index);
        }
        say_dint2(out_type, "arpcache ttl, nretries= ", 
            p[index].arpc_ttl, p[index].arpc_nretries);
        say_ip_addr(out_type, "arpcache IP addr = ", p[index].arpc_ip_addr);
        if (p[index].arpc_state == ARPC_STATE_RESOLVED)
        {
            say_ether_addr(out_type, "arpcache HW addr = ", 
                p[index].arpc_hw_addr); /*added ethernet address  */
        }
    }
}
#endif /* INCLUDE_ARP */
#endif /* (defined(INCLUDE_RTIP) */

/* ********************************************************************   */
/* DEBUG ROUTINES - i.e. DEBUG_ERROR and DEBUG_LOG map to these routines  */
/* ********************************************************************   */
void do_debug_error(int io_type, PFCCHAR string, int type, dword val1, dword val2)
{
#if (INCLUDE_ROUTING_TABLE)
PROUTE prt;
#endif

    switch (type)
    {
    case NOVAR :
        say(io_type, string);
        break;
    case EBS_INT1  :
        say_int(io_type, string, (int)val1);
        break;
    case EBS_INT2  :
        say_int2(io_type, string, (int)val1, (int)val2);
        break;
    case LINT1 :
        say_lint(io_type, string, (long)val1);
        break;
    case LINT2 :
        say_lint2(io_type, string, (long)val1, (long)val2);
        break;
    case DINT1 :
        say_dint(io_type, string, (dword)val1);
        break;
    case DINT2 :
        say_dint2(io_type, string, (dword)val1, (dword)val2);
        break;
    case PTR1 :
        say_ptr(io_type, string, (PFVOID)val1);
        break;
    case PTR2 :
        say_ptr2(io_type, string, (PFVOID)val1, (PFVOID)val2);
        break;
    case STR1 :
        say_str(io_type, string, (PFCHAR)val1);
        break;
    case STR2 :
        say_str2(io_type, string, (PFCHAR)val1, (PFCHAR)val2);
        break;
#if (defined(INCLUDE_RTIP))
    case IPADDR:
        say_ip_addr(io_type, string, (PFBYTE)val1);
        break;
    case ETHERADDR:
        say_ether_addr(io_type, string, (PFBYTE)val1);
        break;
    case PKT:
        say_hex(io_type, string, (PFBYTE)val1, (int)val2);
        break;
#if (INCLUDE_ROUTING_TABLE)
    case RT_ENTRY:
        prt = (PROUTE)(&(rt_table[(int)val1]));
        say_rt_entry(io_type, (int)val1, prt);
        break;
    case RT:
        say_rt(io_type);
        break;
#endif
    case ARPC_ENTRY:
#if (INCLUDE_ARP)
        say_arpcache_entry(io_type, (int)val1);
#endif
        break;
    case PORTS_ALL:
        say_ports_tcp(io_type, string);
        say_ports_udp(io_type, string);
        say_ports_raw(io_type, string);
        say_ports_ping(io_type, string);
        break;
    case PORTS_TCP:
        say_ports_tcp(io_type, string);
        break;
    case PORTS_UDP:
        say_ports_udp(io_type, string);
        break;
    case PORTS_RAW:
        say_ports_raw(io_type, string);
        break;
    case PORTS_PING:
        say_ports_ping(io_type, string);
        break;
#endif /* (defined(INCLUDE_RTIP) */
    default:
        say(io_type, "ERROR: debug_error() - invalid type for :");
        say(io_type, string);
        break;
    }

#if (LOG_FILE && (IO_TYPE != DO_SCREEN_IO))
        /* write to file or RS232 also-level = 1 i.e. always write it   */
        /* NOTE: debug_log not DEBUG_LOG else might get compiled away   */
        /* NB. No need to repeat the message if log is directed at the screen anyway */
        debug_log(string, 1, type, val1, val2);
#endif
}

void debug_error(PFCCHAR string, int type, dword val1, dword val2)
{
    do_debug_error(SCREEN_TYPE, string, type, val1, val2);
}

#if (LOG_FILE)
void debug_log(PFCCHAR string, int level, int type, dword val1, dword val2)
{
int out_type;
#if (INCLUDE_ROUTING_TABLE)
PROUTE prt;
#endif

    if (!print_debug_log)
        return;

    if (level > DEBUG_LEVEL)
        return;

    /* set up type, i.e. print to FILE or RS232; you can change this     */
    /* to SCREEN_TYPE if you want DEBUG_LOG to be printed to the screen; */
    /* NOTE: DEBUG_LOG will print numerous messages                      */
    out_type = FILE_TYPE;
/*  out_type = SCREEN_TYPE;   */

    switch (type)
    {
    case NOVAR :
        say(out_type, string);
        break;
    case EBS_INT1  :
        say_int(out_type, string, (int)val1);
        break;
    case EBS_INT2  :
        say_int2(out_type, string, (int)val1, (int)val2);
        break;
    case LINT1 :
        say_lint(out_type, string, (long)val1);
        break;
    case LINT2 :
        say_lint2(out_type, string, (long)val1, (long)val2);
        break;
    case DINT1 :
        say_dint(out_type, string, (dword)val1);
        break;
    case DINT2 :
        say_dint2(out_type, string, (dword)val1, (dword)val2);
        break;
    case STR1 :
        say_str(out_type, string, (PFCHAR)val1);
        break;
    case STR2 :
        say_str2(out_type, string, (PFCHAR)val1, (PFCHAR)val2);
        break;
#if (defined(INCLUDE_RTIP))
    case IPADDR:
        say_ip_addr(out_type, string, (PFBYTE)val1);
        break;
    case ETHERADDR:
        say_ether_addr(out_type, string, (PFBYTE)val1);
        break;
    case PKT:
        say_hex(out_type, string, (PFBYTE)val1, (int)val2);
        break;
#if (INCLUDE_ROUTING_TABLE)
    case RT_ENTRY:
        prt = (PROUTE)(&(rt_table[(int)val1]));
        say_rt_entry(out_type, (int)val1, prt);
        break;
    case RT:
        say_rt(out_type);
        break;
#endif
    case ARPC_ENTRY:
#if (INCLUDE_ARP)
        say_arpcache_entry(out_type, (int)val1);
#endif
        break;
    case PORTS_ALL:
        say_ports_tcp(out_type, string);
        say_ports_udp(out_type, string);
        say_ports_raw(out_type, string);
        say_ports_ping(out_type, string);
        break;
    case PORTS_TCP:
        say_ports_tcp(out_type, string);
        break;
    case PORTS_UDP:
        say_ports_udp(out_type, string);
        break;
    case PORTS_RAW:
        say_ports_raw(out_type, string);
        break;
    case PORTS_PING:
        say_ports_ping(out_type, string);
        break;
#endif /* (defined(INCLUDE_RTIP) */
    default:
        say(out_type, "ERROR: debug_error() - invalid type for :");
        say(out_type, string);
        break;
    }
}
#endif

#if (defined(INCLUDE_RTIP))

#if (defined(INCLUDE_SNMP))
/* ********************************************************************   */
/* SNMP                                                                   */
/* ********************************************************************   */

void snmpform_objname(char *buf, POID oip);
void snmpform_val(char *buf, PSNVAL val);
void snmpform_objid(char *buf, POID objidp);

void out_oid(struct oid *oip)
{
int n;
char str[100];
char numstr[30];

    str[0]='\0';
    for (n=0; n < oip->len; n++)
    {   
        tc_ltoa(oip->id[n], numstr, 10);
        tc_strcat(str, numstr);
        tc_strcat(str, ".");
    }
    DEBUG_ERROR("oid=", STR1, str, 0);
}

/* outputs the fields of obj using DEBUG_ERROR   */
void asn1_output(struct asn1_object *obj)
{
    DEBUG_ERROR("type = ", DINT1, (dword)obj->type,0);
    DEBUG_ERROR("len = ", DINT1, (dword)obj->len,0);
}

/* --------------------------------------------------------------------
 * snmpprint - print out each binding in the bindings list.
 * --------------------------------------------------------------------
 */
void snmpprint(PSNBENTRY bindl)
{
    /* for each element in bindl, print objid string and value.   */
    for (; bindl != (PSNBENTRY) 0; bindl = bindl->sb_next) 
        snmpprint_one(bindl);
}

void snmpprint_one(PSNBENTRY bindl)
{
char    buf[1024];

    buf[0] = '\0';  /* form routines always append to buf, so set eos */
    snmpform_objname(buf, &bindl->sb_oid);
    tc_strcat(buf, "(");
    snmpform_objid(buf, &bindl->sb_oid);
    tc_strcat(buf, ")");
    tc_strcat(buf, " = ");
    snmpform_val(buf, &bindl->sb_val);
/*  DEBUG_LOG(buf, LEVEL_2, NOVAR, 0, 0);   */
    DEBUG_ERROR(buf, NOVAR, 0, 0);
}

/* --------------------------------------------------------------------
 * snmpprint_val - print out the value in the snval structure.
 * --------------------------------------------------------------------
 */
void snmpprint_val(PSNVAL val)
{
char    buf[1024];

    buf[0] = '\0';  /* form routines always append to buf, so set eos */
    snmpform_val(buf, val);
/*  DEBUG_LOG(buf, LEVEL_2, NOVAR, 0, 0);   */
    DEBUG_ERROR(buf, NOVAR, 0, 0);
}

/* --------------------------------------------------------------------
 * snmpprint_objid - print out the value in the objidp structure.
 * --------------------------------------------------------------------
 */
void snmpprint_objid(POID objidp)
{
char    buf[1024];

    buf[0] = '\0';  /* form routines always append to buf, so set eos */
    snmpform_objid(buf, objidp);
    DEBUG_ERROR(buf, NOVAR, 0, 0);
}

/* --------------------------------------------------------------------
 * snmpform_val - construct the value in the snval structure.
 * --------------------------------------------------------------------
 */
void snmpform_val(char *buf, PSNVAL val)
{
char    buff[1024];
int     i;

    buff[0] = '\0';
    switch(val->sv_type) 
    {
    case ASN1_INT :
        tc_strcat(buf, " (Integer) ");
        break;
    case ASN1_COUNTER :
        tc_strcat(buf, " (Counter) ");
        break;
    case ASN1_GAUGE :
        tc_strcat(buf, " (Gauge) ");
        break;
    case ASN1_TIMETICKS :
        tc_strcat(buf, " (Timeticks) ");
        break;
    case ASN1_OCTSTR :
        tc_strcat(buf, " (Octet Str) ");
        break;
    case ASN1_NULL :
        break;
    case ASN1_OBJID :
        tc_strcat(buf, " (Object ID) ");
        break;
    case ASN1_IPADDR :
        tc_strcat(buf, " (IP Address) ");
        break;
    default:
        break;
    }
        
    switch(val->sv_type) 
    {
    case ASN1_INT :
    case ASN1_COUNTER :
    case ASN1_GAUGE :
    case ASN1_TIMETICKS :
        tc_ltoa(val->sv_val.sv_int, buff, 10);
        tc_strcat(buf, buff);
        break;
    case ASN1_OCTSTR :
        tc_strncpy(buf+tc_strlen(buf), val->sv_val.sv_str.sv_str, 
                   val->sv_val.sv_str.sv_len);
        break;
    case ASN1_NULL :
        tc_strcat(buf, "Null");
        break;
    case ASN1_OBJID :
        snmpform_objid(buf, &(val->sv_val.sv_oid));
        break;
    case ASN1_IPADDR :
        for (i = 0; i < IP_ALEN; i++) 
        {
            tc_itoa((byte) val->sv_val.sv_ipaddr[i], buff, 10);
            if (i != IP_ALEN - 1)
                tc_strcat(buff, ".");
            tc_strcat(buf, buff);
        }
        tc_strcat(buf, buff);
        break;
    default :
        break;
    }
}   
    
/* --------------------------------------------------------------------
 * snmpform_objid - construct an object identifier.
 * --------------------------------------------------------------------
 */
void snmpform_objid(char *buf, POID objidp)
{
int     i;
char    buff[1024];

    buff[0] = '\0';

    for (i = 0; i < objidp->len; i++) 
    {
        tc_itoa(objidp->id[i], buff, 10);
        if ( i != (objidp->len-1) )
            tc_strcat(buff, ".");
        tc_strcat(buf, buff);
    }
}

/* --------------------------------------------------------------------
 * snmpform_objname - construct the name corresponding to an objid.
 * --------------------------------------------------------------------
 */
void snmpform_objname(char *buf, POID oip)
{
PMIB np;
struct  oid tmpobj;
word *tp;
int i;
    
    if ((np = getmib(oip)) == (PMIB)0)
        snmpform_objid(buf, oip);
    else 
    {
#if (INCLUDE_MIB_STRING)
        tc_strcat(buf, np->mi_prefix);
        tc_strcat(buf, np->mi_name);
#endif
        if (np->mi_vartype == T_AGGREGATE || np->mi_vartype == T_TABLE)
        {
            tc_strcat(buf, ".");
            tmpobj.len = oip->len - np->mi_objid.len;
            tp = tmpobj.id;
            for (i = np->mi_objid.len; i < oip->len; i++)
                *tp++ = oip->id[i];
            snmpform_objid(buf, &tmpobj);
        }
    }
}
#endif   /* end of if INCLUDE_SNMP */
#endif /* (defined(INCLUDE_RTIP) */

#endif  /* end of if (!USE_DB_L0) near beginning of file */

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

struct timerecord profile_time_array[PROF_N_RECORDS];
dword tick_every_10000_tenth_micros =0;

struct namerecord profile_name_array[PROF_N_RECORDS] = {
    {PROF_TOKEN_IP_INTERPRET, "IP INTERPRET"},
};

static char *get_name(int token)
{
int i;
    for (i = 0; i < PROF_N_RECORDS; i++)
    {
        if (token == profile_name_array[i].token)
            return(profile_name_array[i].name);  
    }
    return("LOST");
}

void dump_profile(void)
{
int i;
dword duration;

    for (i = 0; i < PROF_N_RECORDS; i++)
    {
        if (profile_time_array[i].start_micro)
        {
            duration = profile_time_array[i].end_micro 
                    - profile_time_array[i].start_micro;
            tm_printf("%20s ---------------- %8l\n", get_name(i), duration/10);
        }
    }
}


#endif


