
#ifndef __TERMINALH__
#define __TERMINALH__ 1

#define TERMINAL_UP_ARROW       1
#define TERMINAL_DOWN_ARROW     2

/* *********************************************************************   */
/* API MACROS                                                              */
/* *********************************************************************   */

/* These calls are optimized for use with consoles.  They are not meant for    */
/* other abstracted stream I/O.  We don't use abstracted stream I/O, and       */
/* won't in the near future.                                                   */
/* All the (file) I/O oriented applications/servers we have                    */
/* Are dedicated to a certain I/O device, i.e. they know at build time what    */
/* they are going to be attached to.  The only thing for which we need this    */
/* kind of I/O device abstraction is the console.                              */

#ifdef __cplusplus
extern "C" {
#endif

void    tm_cputs(PFCCHAR string);
int     tm_getch(void);
int     tm_kbhit(void);
void    tm_putc(char ch);
void    tm_puts(PFCCHAR string);
int     tm_promptstring( PFCHAR string, BOOLEAN handle_arrows);
void    tm_printf(PFCCHAR fmt, ...);
int     tm_gets( PFCHAR string);
#if (CONSOLE_DEVICE==CONDEV_TELNET)
/* Called by the application to tel the telnet server that it can print   */
void    tm_stack_is_up(void);
#endif

#if (CONSOLE_DEVICE==CONDEV_860)      /* - USe 860 serial driver */
   void smc_term_open();
   int  smc_term_send( void *buf, int length );
   char smc_term_getc();
   int  smc_term_kbhit(void);
#endif      

#ifdef __cplusplus
}
#endif

#endif      /* TERMINALH */
