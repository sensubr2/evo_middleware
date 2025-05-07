/*                                                                        */
/* CONSOLE.H  - RTIP header file                                          */
/*                                                                        */
/*   EBS - RTIP                                                           */
/*                                                                        */
/*   Copyright Peter Van Oudenaren , 1993                                 */
/*   All rights reserved.                                                 */
/*   This code may not be redistributed in source or linkable object form */
/*   without the consent of its author.                                   */
/*                                                                        */
/*    Module description:                                                 */
/*                                                                        */
#ifndef _CONSOLE_H
#define _CONSOLE_H


/* Set SUPPORTS_XNWIN 1 for a pc with mem mapped video (pcvideo.c, xnwin.c);   */
/* If set to 0, printf and scanf are used                                      */
#define SUPPORTS_XNWIN          0   /* do not change this (release env) */

/* Set SUPPORTS_CONSOLE_IN to 1 if you can implement aos_promptstring    */
/* and aos_get_string in terminal.c                                      */
/* For the regression test, if this is set to 0, machine 2 will          */
/* automatically be selected                                             */
#define SUPPORTS_CONSOLE_IN     1

/* Set SUPPORTS_CONSOLE_OUT to 1 if you can implement aos_out_string    */
/* in terminal.c                                                        */
/* For the regression test, if this is set to 0, machine 2 will         */
/* automatically be selected                                            */
#define SUPPORTS_CONSOLE_OUT    1

/* set flag specifying embedded target   */
#if (SUPPORTS_CONSOLE_IN && SUPPORTS_CONSOLE_OUT)
#define EMBEDDED_TARGET         0
#else
#define EMBEDDED_TARGET         1
#endif

/* ********************************************************************   */
void display_status(PFCHAR message);
void add_hist_log(PFCHAR str);
PFCHAR get_prev_hist(void);
PFCHAR get_next_hist(void);

void    request_int(char *prompt, int *val);

#endif

