/*                                                                            */
/* TERMINAL.C - Terminal input and output functions                           */
/*                                                                            */
/* EBS - RTIP                                                                 */
/*                                                                            */
/* Copyright EBSNet Inc. 1998                                                 */
/* All rights reserved.                                                       */
/* This code may not be redistributed in source or linkable object form       */
/* without the consent of its author.                                         */
/*                                                                            */
/* This file provides a simple terminal package that the RTIP applications    */
/* use to communicate with the user. If you can provide the porting layer     */
/* of this file then you can run the rtip demos interactively. You can        */
/* also provide an output port for diagnostic messages.                       */
/* The functions that must be ported are tm_putc(), tm_getch() and            */
/* tm_kbhit(). The other functions in this file are derived from these        */
/* functions.                                                                 */
/* Note: tm_cputs() is implemented by calling tm_puts() multiple times.       */
/* In the interest of improving performance you can optionally port           */
/* tm_cputs() to send a string directly to your console port.                 */
/*                                                                            */
/* We have provided low level drivers for the following devices:              */
/*                                                                            */
/* CONDEV_VT100C  - The rtip vt100 terminal emulator                          */
/* CONDEV_PCVIDEO - Direct mapped pc video                                    */
/* CONDEV_SMX     - Use the SMX kernels io functions                          */
/* CONDEV_TELNET  - Send over a telnet port                                   */
/* CONDEV_16550_TX - Send over the 16550 port of a Toshiba TX39 eval board    */
/* CONDEV_16550_1 - Send over Com port 1 of a PC                              */
/* CONDEV_16550_2 - Send over Com port 1 of a PC                              */
/* CONDEV_16550_3 - Send over Com port 1 of a PC                              */
/* CONDEV_16550_4 - Send over Com port 1 of a PC                              */
/* CONDEV_NET186_0- Send over Com port 0 of a net 186 board                   */
/* CONDEV_NET186_1- Send over Com port 0 of a net 186 board                   */
/* CONDEV_PC_STDIO- Use PCSTDIO for output. Compiler specific kbhit for input */
/* CONDEV_ECOS  - Use ECOS serial drivers                                     */
/* CONDEV_NODEV - Bit bucket                                                  */

/* 
 * The following low level functions must be modified for your environment.
 * tm_open()  - Make sure the io channel is open
 * tm_putc()  - Output a single character to a terminal.
 * tm_getch() - Receive a single character from a terminal.
 * tm_kbhit() - Check and see if there are any characters waiting.
 *
 * It is not required that you modify the following function but performance
 * will improve if you do so.
 * tm_cputs() - Output a string to a terminal.
 * 
 * The following functions are portable
 * tm_puts() - Output a string to a terminal, with a newline at the end.
 * tm_gets() - Input a string from a terminal.
 * tm_printf() - Output a formatted string to a terminal.
 * tm_promptstring() - Allow the user to edit a string interactively.
 */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#include "terminal.h"


#ifdef _UCOS
#include <debug.h>  /* from ST20 toolset */
#endif

extern BOOLEAN  terminal_is_open;

/* Select the console driver. For some ports we already know the driver to
   use based on the port. We put them in here. The final elseif should
   be where you define the driver you need if it does not fit any of the
   others
   Note: You may choose to override the selected console driver
*/

#if (defined(JMRTX3904))
void init_tx(void);
#endif

/* Include header files and declare functions and constants based on the
   selected driver */

#if (CONSOLE_DEVICE==CONDEV_SMX)       /* - smx screen IO EBS keyboard IO */
#include "xcrt.h"
#include "pcvid.h"
#define IS_PCVID_DEVICE
void smx_putc(char ch);
#endif

#if (CONSOLE_DEVICE==CONDEV_PCVIDEO)    /* - ebs screen IO EBS keyboard IO */
#include "pcvid.h"
#define IS_PCVID_DEVICE
#endif

#if (CONSOLE_DEVICE==CONDEV_VT100C)     /* - ebs vt100 emulator library */
#include "vt100.h"
#include "vt100c.h"
#endif

#if (CONSOLE_DEVICE==CONDEV_PC_STDIO)   /* - stdio. note kbhit is environment */
                                        /* - dependent   */
#include <stdio.h>
#endif

#if (CONSOLE_DEVICE==CONDEV_TELNET)     /* - telnet server */
#include <telnet.h>
 void tnserv_putc(char c);
 char tnserv_getch(void);
 int  tnserv_kbhit();

 extern BOOLEAN  telnet_spawned;
 extern PTELNET_CONTEXT telnet_console_context;
#endif

#if (IS_16550_DEVICE)
/* 16550 uart io package. See implementation at the end of the file   */
void putc_16550(char c);
int kbhit_16550(void);
char getch_16550(void);
void open_16550(void);
#endif

#if (CONSOLE_DEVICE==CONDEV_ECOS)      /* - USe ecos serial driver */
#ifdef CYGPKG_IO_SERIAL
# include <pkgconf/io_serial.h>
#else
# error - IO_SERIAL must be enabled
#endif
#include <cyg/io/io.h>                  /* I/O functions */
#include <cyg/hal/hal_arch.h>           /* CYGNUM_HAL_STACK_SIZE_TYPICAL */
#include <pkgconf/io.h>
#include <cyg/io/devtab.h>
#include <pkgconf/io_serial.h>
#include <cyg/io/serialio.h>


static cyg_io_handle_t cyg_term_handle = 0;
static char cyg_buffered_char = 0;

static void kbhit_prog(CYG_ADDRESS data)
{
    Cyg_ErrNo res;
    cyg_uint32 len;
    char c;
    while (1)
    {
        len = 1;
        res = cyg_io_read(cyg_term_handle, &c, &len);
        if (!cyg_buffered_char)
            cyg_buffered_char = c;
    }
}
     
#endif

#if (CONSOLE_DEVICE==CONDEV_360)      /* - USe 360 serial driver */
#if (EBSSMCTERM)
void    smc_term_open(void);    /* init data structures before using */
int smc_term_send( void *buf, int length ); /* transmit a buffer if UART is available */
char    smc_term_getc(void); /* receive a character if one is available */
int smc_term_kbhit(void);
#else
void    scc_uart_open(void);    /* init data structures before using */
int scc_uart_send( void *buf, int length ); /* transmit a buffer if UART is available */
char    scc_uart_getc(void); /* receive a character if one is available */
int scc_uart_kbhit(void);
void smc_init(void);
static char inbuff_360[80];
static char outbuff_360[120];
#endif
#endif




/*************************************************************************
void  tm_open() - Initialize a terminal for communications.

 void tm_open()
    All of the IO routines call this routine first to make sure the 
    terminal driver level is set up. Put any device specific setup
    in this module.

 Returns:
    Nothing
*************************************************************************/

static void tm_open(void)
{
    if (terminal_is_open)
        return;
    terminal_is_open = TRUE;

/* Do device specific inintialization if needed   */
#if (CONSOLE_DEVICE==CONDEV_VT100C)
    /* Nothing   */

#elif (CONSOLE_DEVICE==CONDEV_PCVIDEO)
    pcvid_init_term(0);

#elif (CONSOLE_DEVICE==CONDEV_SMX)
    /* Nothing   */

#elif (CONSOLE_DEVICE==CONDEV_TELNET)
    /* Nothing   */

#elif (IS_16550_DEVICE)
    open_16550();

#elif (CONSOLE_DEVICE==CONDEV_NET186_0)
    net186_outport(SER0_BDIV, (word)130); /* 19200 baud */
    net186_outport(SER0_CON, SER_TMODE|SER_RMODE|SER_RMODE0);

#elif (CONSOLE_DEVICE==CONDEV_NET186_1)
    net186_outport(SER1_BDIV, (word)130); /* 19200 baud */
    net186_outport(SER1_CON, SER_TMODE|SER_RMODE|SER_RMODE0);

#elif (CONSOLE_DEVICE==CONDEV_PC_STDIO)
    /* Nothing   */

#elif (CONSOLE_DEVICE==CONDEV_ECOS)    /* - USe ecos serial driver */
{
    Cyg_ErrNo res;
    static cyg_handle_t thread;
    static cyg_thread thread_obj;
    static char stack[4096];

    res = cyg_io_lookup(CYG_TERMINAL_DEVICE, &cyg_term_handle);
    if (res == ENOERR)
    {
        cyg_thread_create(4, kbhit_prog, (cyg_addrword_t) 0, "kbhit",
                      (void *)stack, 4096, &thread, &thread_obj);
        cyg_thread_resume(thread);
    }
}
#elif (CONSOLE_DEVICE==CONDEV_NODEV)       /* - USe ecos serial driver */
    /* Nothing   */

#elif (CONSOLE_DEVICE==CONDEV_CMX_0)
    CMX_TM_OPEN_0;

#elif (CONSOLE_DEVICE==CONDEV_CMX_1)
    CMX_TM_OPEN_1;

#elif (CONSOLE_DEVICE==CONDEV_CMX_2)
    CMX_TM_OPEN_2;

#elif (CONSOLE_DEVICE==CONDEV_860)      /* - USe 860 serial driver */
    smc_term_open();    /* in ETH860.c */

#elif (CONSOLE_DEVICE==CONDEV_RPX_860)  /* - USe rpx 860 serial driver */
    /* Nothing     */

#elif (CONSOLE_DEVICE==CONDEV_360)      /* - USe ecos serial driver */
#if(EBSSMCTERM)
    smc_term_open();
#else
{
   smc_init();
   scc_uart_open(); /* smc or scc is already initialized */
}
#endif /* if (EBSSMCTERM) */
#elif (CONSOLE_DEVICE==CONDEV_RTKERNEL) 
/* Nothing to do   */

#elif (CONSOLE_DEVICE==CONDEV_ST20) 
  debugmessage("\n\n------ Console Opened ------\n");

#else
#   error - Implement tm_open in terminal.c
#endif

}

/*************************************************************************
 tm_putc() - Output a single character to a terminal.

 int tm_putc(char ch)
 
    ch       - The character to output.

 Returns:
    -1 on failure
    0  on success

 Note: This function may block. 
*************************************************************************/
 
void tm_putc(char ch)
{
    tm_open();

    /* Do ASCII translation.  Make sure that \n gets translated to \r\n.   */
    if (ch == '\n')
    {
        tm_putc('\r');
    }

/* Do device specific output   */
#if (CONSOLE_DEVICE==CONDEV_VT100C)
    vt100c_update(ch);      /* See vt100c.c */

#elif (CONSOLE_DEVICE==CONDEV_PCVIDEO)
    pcvid_putc(ch);         /* See pcvid.c */

#elif (CONSOLE_DEVICE==CONDEV_SMX)
    smx_putc(ch);           /* See below */

#elif (CONSOLE_DEVICE==CONDEV_TELNET)
    tnserv_putc(ch);        /* see telnets.c */

#elif (IS_16550_DEVICE)
    putc_16550(ch);         /* See below */

#elif (CONSOLE_DEVICE==CONDEV_CMX_0) 
    CMX_TM_PUTC_0;

#elif (CONSOLE_DEVICE==CONDEV_CMX_1) 
    CMX_TM_PUTC_1;

#elif (CONSOLE_DEVICE==CONDEV_CMX_2) 
    CMX_TM_PUTC_2;

#elif (CONSOLE_DEVICE==CONDEV_NET186_0)
    while( !(net186_inport(SER0_STS) & SER_THRE));
    net186_outport( SER0_TDATA , (word) ch );

#elif (CONSOLE_DEVICE==CONDEV_NET186_1)
    while( !(net186_inport(SER1_STS) & SER_THRE));
    net186_outport(SER1_TDATA, (word) ch);

#elif (CONSOLE_DEVICE==CONDEV_PC_STDIO)
    putch(ch);

#elif (CONSOLE_DEVICE==CONDEV_ECOS)    /* - USe ecos serial driver */
    {
        Cyg_ErrNo res;
        cyg_uint32 len;
        len = 1;
        res = cyg_io_write(cyg_term_handle, &ch, &len);
    }

#elif (CONSOLE_DEVICE==CONDEV_860)      /* - USe 860 serial driver */
    {
    int i;
        for (i = 0; i < 10000; i++)
            if (smc_term_send( &ch, 1) == 0)
                break; /* transmit a buffer if UART is available */
    }

#elif (CONSOLE_DEVICE==CONDEV_RPX_860)      /* - USe RPX 860 serial driver */
    smx_putc(ch);          

#elif (CONSOLE_DEVICE==CONDEV_360)       /* - USe 360 serial driver */
  #if (EBSSMCTERM)
    {
    int i;
        for (i = 0; i < 10000; i++)
            if (smc_term_send( &ch, 1) != -1)
                break; /* transmit a buffer if UART is available */
    }
  #else
    {
    int i;
        for (i = 0; i < 10000; i++)
            if (scc_uart_send( &ch, 1) != -1)
                break; /* transmit a buffer if UART is available */
    }
  #endif
#elif (CONSOLE_DEVICE==CONDEV_NODEV)       /* - USe ecos serial driver */
    /* Nothing   */

#elif (CONSOLE_DEVICE==CONDEV_ST20)
    {
        char str[2];
        str[0] = ch;
        str[1] = '\0';
  #ifdef USE_HDI_DEBUG
        {
            extern void hdiDebugMessage(char *msg);

            hdiDebugMessage(str);
        }
  #else
        debugmessage(str);
  #endif
    }
    
#else
    #error - Implement tm_putc in terminal.c
#endif
}

/*************************************************************************
 tm_getch() - Receive a single character from a terminal.

 int tm_getch()

 Returns the character that was read

 This means that if a 0xFF is somehow sent over the connection, there is
 a false error condition.  But this will probably never happen. tm_getch
 should never echo the character back to the other side.
 This function will block if there are no characters available.
*************************************************************************/
#if (CONSOLE_DEVICE==CONDEV_ST20)
static long int pollchar = 0;  /* one char buffered here by tm_kbhit */
#endif

int tm_getch(void)
{
int ch = 0;
    
    /* Wait for a character to be available.   */
    while (!tm_kbhit())
    {
        ks_sleep(2);
    }

/* Do device specific output   */
#if (CONSOLE_DEVICE==CONDEV_VT100C)
    ch = vt100c_getch();

#elif (CONSOLE_DEVICE==CONDEV_PCVIDEO)
    ch = pcvid_getch();

#elif (CONSOLE_DEVICE==CONDEV_SMX)
    ch = pcvid_getch() & 0xff;

#elif (CONSOLE_DEVICE==CONDEV_TELNET)
    ch = tnserv_getch();        /* see telnets.c */

#elif (IS_16550_DEVICE)
    ch = getch_16550();         /* See below */

#elif (CONSOLE_DEVICE==CONDEV_CMX_0)
    CMX_TM_GETCH_0;

#elif (CONSOLE_DEVICE==CONDEV_CMX_1)
    CMX_TM_GETCH_1;

#elif (CONSOLE_DEVICE==CONDEV_CMX_2)
    CMX_TM_GETCH_2;

#elif (CONSOLE_DEVICE==CONDEV_NET186_0)
    ch = net186_inport(SER0_RDATA);

#elif (CONSOLE_DEVICE==CONDEV_NET186_1)
    ch = net186_inport(SER1_RDATA);

#elif (CONSOLE_DEVICE==CONDEV_PC_STDIO)
    ch = getch();

#elif (CONSOLE_DEVICE==CONDEV_ECOS)    /* - USe ecos serial driver */
    ch = cyg_buffered_char;
    cyg_buffered_char = 0;

#elif (CONSOLE_DEVICE==CONDEV_860)      /* - USe 860 serial driver */
    return(smc_term_getc()); /* receive a character if one is available */

#elif (CONSOLE_DEVICE==CONDEV_RPX_860)      /* - USe RPX 860 serial driver */
    ch = pcvid_getch() & 0xff;

#elif (CONSOLE_DEVICE==CONDEV_360)    /* - USe 360 serial driver */
  #if (EBSSMCTERM)
    return(smc_term_getc()); /* receive a character if one is available */
  #else
    return(scc_uart_getc()); /* receive a character if one is available */
  #endif

#elif (CONSOLE_DEVICE==CONDEV_NODEV)       /* - USe ecos serial driver */
    ch = 0;

#elif (CONSOLE_DEVICE==CONDEV_NORTEL) 
    printf("Somebody called getch\n");

#elif (CONSOLE_DEVICE==CONDEV_ST20)
    ch = (int)pollchar;
  
#else
    #error - Implement tm_getch
#endif

    return(ch);
}


/*************************************************************************
 tm_kbhit() - Check and see if there are any characters waiting.

 int tm_kbhit()

 Returns:
    Non-zero if there are characters waiting.
    Zero if there are no characters waiting.
*************************************************************************/

int tm_kbhit(void)
{
/* Do device specific output   */
#if (CONSOLE_DEVICE==CONDEV_VT100C)
    return(pcvid_kbhit());

#elif (CONSOLE_DEVICE==CONDEV_PCVIDEO)
    return(pcvid_kbhit());

#elif (CONSOLE_DEVICE==CONDEV_SMX)
    return(pcvid_kbhit());

#elif (CONSOLE_DEVICE==CONDEV_TELNET)
    return(tnserv_kbhit());     /* see telnets.c */

#elif (IS_16550_DEVICE)
    return(kbhit_16550());          /* See below */

#elif (CONSOLE_DEVICE==CONDEV_NET186_0)
    return(net186_inport(SER0_STS) & SER_RDR);

#elif (CONSOLE_DEVICE==CONDEV_NET186_1)
    return(net186_inport(SER1_STS) & SER_RDR);

#elif (CONSOLE_DEVICE==CONDEV_PC_STDIO)
    return(kbhit());

#elif (CONSOLE_DEVICE==CONDEV_ECOS)    /* - USe ecos serial driver */
    return((int) (cyg_buffered_char));

#elif (CONSOLE_DEVICE==CONDEV_860)      /* - USe 860 serial driver */
    return(smc_term_kbhit());

#elif (CONSOLE_DEVICE==CONDEV_RPX_860)      /* - USe RPX 860 serial driver */
    return(pcvid_kbhit());

#elif (CONSOLE_DEVICE==CONDEV_360)    /* - USe 360 serial driver */
#if (EBSSMCTERM)
    return(smc_term_kbhit());
#else
    return(scc_uart_kbhit());
#endif

#elif (CONSOLE_DEVICE==CONDEV_NODEV)       /* - USe ecos serial driver */
    return(0);

#elif (CONSOLE_DEVICE==CONDEV_CMX_0)  
    CMX_TM_KBHIT_0;

#elif (CONSOLE_DEVICE==CONDEV_CMX_1)  
    CMX_TM_KBHIT_1;

#elif (CONSOLE_DEVICE==CONDEV_CMX_2)  
    CMX_TM_KBHIT_2;

#elif (CONSOLE_DEVICE==CONDEV_ST20)
    return (debugpollkey(&pollchar) != 0);
  
#else
    #error - Implement tm_kbhit in terminal.c
#endif
}

/************************************************************************  */
/****************** TERMINAL API ROUTINES *********************************
 These routines are derived from the above routines.  The above routines
 are the only ones that need porting.  The ones below can be left alone.
 *************************************************************************
 *************************************************************************/

/* This routine cm_puts may be optimized for your terminal environment to
   provide faster throughput, otherwise it calls tm_putc() once
   per character */

/*************************************************************************
 tm_cputs() - Output a string to a terminal.

 void tm_cputs(PFCCHAR string)

    string  - The string to output.

 Returns:

 Note: This function may block. 
*************************************************************************/

void tm_cputs(PFCCHAR string)
{
    tm_open();

#if (CONSOLE_DEVICE==CONDEV_ST20)
  debugmessage(string);
#else
    while (*string)
    {
        tm_putc(*string++);
    }
#endif
}

/*************************************************************************
 tm_puts() - Output a string to a terminal, with a newline at the end.

 int tm_puts(PFCCHAR string)

    string  - The string to output.

 Returns:
    -1 on failure
    0  on success

 Note: This function may block. 
*************************************************************************/

void tm_puts(PFCCHAR string)
{
    tm_open();
    /* Ignore an error condition from the first call.  It will be    */
    /* caught on the second call.                                    */
#if (CONSOLE_DEVICE==CONDEV_NODEV)     /* - USe ecos serial driver */
/*  diag_write_string(string);   */
/*  diag_write_string("\n");     */
#endif
    tm_cputs(string);
    tm_putc('\n');
}

/*************************************************************************
 tm_gets() - Input a string from a terminal.

 int tm_gets( PFCCHAR string)

    string  - The string to received to

 Returns:
    -1 on failure
    0  on success

 Note: This function may block.  It reads a string from the terminal
       device, and stops reading when it encounters a return ('\r')
       from the data stream.  It calls tm_promptstring (a line editing 
       function) with an empty string.  In the future, this may be a
       duplicate implementation of tm_promptstring, because tm_promptstring
       is at a slightly higher layer than tm_gets.  This is because tm_gets
       is a standard ANSI I/O library function, but tm_promptstring is not.
*************************************************************************/

int tm_gets(PFCHAR string)
{
    tm_open();
    *string = 0;
    return(tm_promptstring(string,FALSE));
}

/*************************************************************************
 tm_printf() - Output a formatted string to a terminal.

 void tm_printf(PFCCHAR fmt, ...)
 
    fmt      - The formatted string to output.
    ...      - A variable argument list for output. See the ANSI header
               file "stdarg.h".

 Returns:

 Note: This function may block.  The buffer that it uses is only 100 bytes.
       In future versions, a buffer will be unnecessary, and there will be 
       no limit to the size of the string to output.  For now, it is buggy.
       Use it with care.
*************************************************************************/

/*************************************************************************
 tm_printf() - Output a formatted string to a terminal.

 void tm_printf(PFCCHAR fmt, ...)
 
    fmt      - The formatted string to output.
    ...      - A variable argument list for output. See the ANSI header
               file "stdarg.h".

 Returns:

 Note: This function may block.  The buffer that it uses is only 100 bytes.
       In future versions, a buffer will be unnecessary, and there will be 
       no limit to the size of the string to output.  For now, it is buggy.
       Use it with care.
*************************************************************************/

#if (RTIP_VERSION == 24)
#include "sprintf.h"
void tm_printf(PFCCHAR f, ...)
{
    va_list ap;

    va_start(ap,f);
    tm_open();

#define SPRINTF_PUTC(ch) tm_putc((char)(ch))

#include "sprintf.c"

}
#else
/* See sprintf.c for source code   */
#endif


/****************** TERMINAL UTILITIES *********************************  */
/*************************************************************************
 These functions are part of out terminal API, but they do not correspond
 to standard ANSI I/O library functions.  They are utilities commonly used
 by our applications.  In the future, it is possible that these may be 
 optionally included.
*************************************************************************/

/*************************************************************************
 tm_promptstring() - Allow the user to edit a string interactively.

 int tm_promptstring(PFCHAR string, BOOLEAN handle_arrows)
 
    ch             - The string to edit.
    handle_arrows  - A flag specifying the level of interactivity.  If
                     handle_arrows is TRUE, tm_promptstring will return
                     a code if Up Arrow, Down Arrow, or ESC are pressed.
                     The codes are:
                     VT100_UP_ARROW
                     VT100_DOWN_ARROW
                     VT100_ESC
                     If handle_arrows is false, tm_promptstring will
                     ignore these keys.

 Returns:
    -1 on failure
    0  on success
    if handle_arrows is TRUE:
    VT100_UP_ARROW if the up arrow key was pressed.
    VT100_DOWN_ARROW if the down arrow key was pressed.
    VT100_ESC if the escape key was pressed.

 Note: This function may block.
       The handle_arrows flag is mostly useful in interactive shells
       and other interactive prompts, where an application might have a
       history of commands that have been entered, or a list of possible
       choices for an answer that may be scrolled through with the arrow
       keys.  This function may be moved to the application layer in the
       future.
*************************************************************************/

int tm_promptstring(PFCHAR string, BOOLEAN handle_arrows)
{
/* Endptr always points to null-terminator   */
PFCHAR endptr = &string[tc_strlen(string)];
int ch;
char clbuff[80];

    tc_memset((PFBYTE)clbuff, ' ', 79);
    clbuff[0] = '\r';
    clbuff[78] = '\r';
    clbuff[79] = 0;

#define CLEAR_LINE() tm_cputs(clbuff);

    /* Print out the default answer   */
    tm_cputs(string);

    while ((ch = tm_getch()) != -1)
    {
        switch(ch)
        {
            /* Return   */
#if (CONSOLE_DEVICE==CONDEV_TELNET)
        /* Ignore \n for telnet since we always get \r\n   */
        case '\n':
            continue; /* Go back to the while loop */
#else
        case '\n':
#endif
        case '\r':
            tm_putc('\n');
            return(0);

            /* Backspace   */
#if (CONSOLE_DEVICE==CONDEV_VT100C)     /* - ebs vt100 emulator library */
        case VT100_LEFT_ARROW:
#elif (defined(IS_PCVID_DEVICE))
        case PCVID_LEFT_ARROW:
#endif
        case '\b':
            if(endptr > string)
            {
                tm_cputs("\b \b");
                *(--endptr) = 0;
            }
            continue; /* Go back to the while loop */

#if (CONSOLE_DEVICE==CONDEV_VT100C)     /* - ebs vt100 emulator library */
        case VT100_UP_ARROW:
#elif (defined(IS_PCVID_DEVICE))
        case PCVID_UP_ARROW:
#else
        case '>':
#endif
            if(handle_arrows)
            {
                /* erase the current line   */
                CLEAR_LINE()
                return(TERMINAL_UP_ARROW);
            }
            break;

#if (CONSOLE_DEVICE==CONDEV_VT100C)     /* - ebs vt100 emulator library */
        case VT100_DOWN_ARROW:
#elif (defined(IS_PCVID_DEVICE))
        case PCVID_DOWN_ARROW:
#else
        case '<':
#endif
            if(handle_arrows)
            {
                /* erase the current line   */
                CLEAR_LINE()
                return(TERMINAL_DOWN_ARROW);
            }
            break;
        case 27: /*ESC*/
            if(handle_arrows)
            {
                /* erase the current line   */
                CLEAR_LINE()
                return((int)ch);
            }
            break;

#if (CONSOLE_DEVICE==CONDEV_VT100C)     /* - ebs vt100 emulator library */
    case VT100_RIGHT_ARROW:
            ch = (char)' ';
            break;
#endif
#if (defined(IS_PCVID_DEVICE))
        case PCVID_RIGHT_ARROW:
            ch = (char)' ';
            break;
#endif
        default:
            break;
        }

        /* Display the editing   */
        tm_putc((char)ch);
        *endptr++ = (char)ch;
        *endptr = 0;
    }
    return(-1);
}


#if (IS_16550_DEVICE)

/*                                                                          */
/*  Subroutines to support terminal IO over 16550 uart.                     */
/*                                                                          */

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


/* Select COMM portBase and interrupt number   */
IOADDRESS sayportBase;   /* I/O address for COM */
#define  commRate        6    /* 19200 baud divisor  */

void open_16550()
{
#define ioDLY1()
#if (CONSOLE_DEVICE==CONDEV_16550_TX)
#define TX39_ISA_IO_BASE        0xB1000000 /* 0x11000000 */
    init_tx();
    sayportBase = TX39_ISA_IO_BASE+0x3f8;   /* Com 1 */
#elif (CONSOLE_DEVICE==CONDEV_16550_1)
            sayportBase = 0x3F8;   /* I/O address for COM1  */
#elif (CONSOLE_DEVICE==CONDEV_16550_2)
            sayportBase = 0x2F8;   /* I/O address for COM2  */
#elif (CONSOLE_DEVICE==CONDEV_16550_3)
            sayportBase = 0x3E8;   /* I/O address for COM3  */
#elif (CONSOLE_DEVICE==CONDEV_16550_4)
            sayportBase = 0x2E8;   /* I/O address for COM4  */
#endif

   /*Set communication rate and parameters   */
   OUTBYTE(sayportBase + LCR, 0x80);   /*divisor access */
   ioDLY1();
   OUTBYTE(sayportBase + BRDL, commRate);
   ioDLY1();
   OUTBYTE(sayportBase + BRDH, 0);
   ioDLY1();
   OUTBYTE(sayportBase + LCR, 0x03);   /*divisor off, no parity, 1 stop bit, 8 bits */
   ioDLY1();

   /*Clear existing interrupts   */
   INBYTE(sayportBase + LSR);
   ioDLY1();
   INBYTE(sayportBase + MSR);
   ioDLY1();
   INBYTE(sayportBase + RBR);
   ioDLY1();

   /* Disable all interrupts    */
   OUTBYTE(sayportBase + IER, 0);
   ioDLY1();
}

void putc_16550(char c)
{
unsigned char l;
    /* Wait for holding register empty then put into THR   */
    do {l = (unsigned char)INBYTE(sayportBase + LSR); } while (!(l & 0x40));
    OUTBYTE(sayportBase + THR, c);
}

int kbhit_16550(void)
{
    if (((unsigned char)INBYTE(sayportBase + LSR)) & 0x01)
        return(1);
    else 
        return(0);
}

char getch_16550(void)
{
    for (;;) {
        if ( kbhit_16550() )
            return((char)INBYTE(sayportBase + RBR));
    }
}

#if (CONSOLE_DEVICE==CONDEV_16550_TX)

#define ISA_BUS_CLOCK *(volatile unsigned char *) 0xb2100000
#define TX39_ISA_IO_INDEX       0x0398
#define TX39_ISA_IO_DATA        0x0399
#define INDEXREG                TX39_ISA_IO_BASE + TX39_ISA_IO_INDEX
#define DATAREG                 TX39_ISA_IO_BASE + TX39_ISA_IO_DATA

byte peekbreg(byte *addr){ return(*addr);}
void pokebreg(byte *addr,byte b){*addr = b;}
byte readreg(byte offset){ 
    pokebreg((byte *) INDEXREG, offset);
    return(peekbreg((byte *) DATAREG));
}

void writereg(byte offset, byte v)
{
    /* Enter the register you want to write into the Index reg.   */
    pokebreg((byte *) INDEXREG, offset);
    /* Enter the data you want to write into the register into the data reg.   */
    /* On PC87338 need to do 2 consecutive writes                              */
    pokebreg((byte *) DATAREG, v);
    pokebreg((byte *) DATAREG, v);
}

/* Initialize the TX39 Multi IO chip   */
void init_tx(void)
{
byte fer;
  /* Set to four per JMR manual   */
  ISA_BUS_CLOCK = 4;
  
  /* Enable clock multiplier. Uarts won't work without it   */
  writereg(0x51, 4);
  /* enable UART 1   */
  fer = readreg(0);
  writereg(0, fer | 2);
}
#endif  /* TX39 */

#endif  /* 16550 uart */

#if (CONSOLE_DEVICE==CONDEV_SMX)       /* - smx screen IO EBS keyboard IO */
void smx_putc(char ch)
{
int  was_unlocked;

    was_unlocked = !IS_LOCKED(ct);
    LOCK();                 /* lock prevents a screen swap during
                                    string output */
    if (ch == '\r')
        return;
    else if (ch == '\n')
    {
        opx = 0;
        if(opy == NUM_ROWS - 1)
            scroll_up();
        else
            opy++;
    }
    else if (ch == 8)   /* backspace */
    {
        opx--;
        wc(opx, opy, ' ');
    }
    else
    {   
        wc(opx++, opy, ch);
        if (opx == NUM_COLS - 1)
        {
            opx = 0;
            if (opy == NUM_ROWS - 1)
                scroll_up();
            else
                opy++;
        }
    }

    if (was_unlocked) unlockx();  /* restore lock state */
}
#endif


#if (CONSOLE_DEVICE==CONDEV_TELNET)     /* - telnet server */

/*                                                 */
/*  Subroutines to support terminal IO over TELNET */
/*                                                 */

/* This must be called by applications when the stack is up and the    */
/* interface is up                                                     */

void tm_telnet_server_main(void)
{
    for(;;)
    {
        if (telnet_server_daemon() == -1)
        {
            DEBUG_ERROR("telnet server failed", NOVAR, 0, 0);
        }
        else
        {
            DEBUG_ERROR("telnet server finished", NOVAR, 0, 0);
        }
    }
}

void tm_stack_is_up()
{
    if (!telnet_spawned)
    {
        telnet_spawned = TRUE;
        /* spawn a telnet server task   */
        if (!os_spawn_task(TASKCLASS_TELNET_DAEMON,tm_telnet_server_main, 0,0,0,0))
        {
            telnet_spawned = FALSE;
            return;
        }
    }
}


/* this is putc for telnet note: still need to buffer send if in interrupt   */
/* rtip_inside_interrupt                                                     */
#define PUT_BUFFER_SIZE 1024
char put_buffer[PUT_BUFFER_SIZE];
int put_pointer = 0;

void tnserv_putc(char c)
{
    if (telnet_console_context)
    {
        if (put_pointer < PUT_BUFFER_SIZE)
            put_buffer[put_pointer++] = c;
    }   
}

void tnserv_putc_flush(void)
{
int n;
    if (telnet_console_context)
    {
        if (put_pointer)
        {
/*        send(telnet_console_context->tns_socket, (PFCCHAR)put_buffer,put_pointer, 0); */
          sendto(telnet_console_context->tns_socket,
           (PFCCHAR)put_buffer,put_pointer, 0, 0, 0);
/*    return(sendto(socket, buffer, buf_len, flags, (PSOCKADDR)0, 0)); */
            put_pointer = 0;
        }
    }
}

char tnserv_getch(void)
{
char c = 0;
    if (telnet_console_context)
    {
        if (telnet_console_context->tns_bp)
        {
          telnet_console_context->tns_bp -= 1;
          c = telnet_console_context->tns_buf[telnet_console_context->tns_bp];
        }
    }
    return(c);
}

int  tnserv_kbhit()
{
int x = 0;
    if (telnet_console_context)
        x = telnet_console_context->tns_bp;
    return(x);
}

#endif /* (CONSOLE_DEVICE==CONDEV_TELNET) */







