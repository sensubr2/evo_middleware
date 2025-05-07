/*                                                                        */
/* UART.H  - RTIP header file                                             */
/*                                                                        */
/*   EBS - RTIP                                                           */
/*                                                                        */
/*   Copyright Peter Van Oudenaren , 1993                                 */
/*   All rights reserved.                                                 */
/*   This code may not be redistributed in source or linkable object form */
/*   without the consent of its author.                                   */
/*                                                                        */
/*    Module description:                                                 */
/*        This file contains prototypes constants and structure           */
/*        declarations required to build uart driver for RTIP.            */
/*                                                                        */
#ifndef __UART__
#define __UART__ 1

#if (INCLUDE_MODEM)
  /* Bits in flags - cleared from rtipapi.c (aargh!) */
  #define MODEM_CONNECTED 0x0001
#endif

#define RS_232_PORT          1 /* Also used for External Modem */
#define INTERNAL_MODEM_PORT  2

typedef struct uart_info_struct
{
  int     minor_number;        /* minor number (index into uart_info_arry) */
  int     comm_port;           /* 1 = Int PSTN Modem, 2 = RS-232/Ext PSTN Modem */
  PIFACE  rs232_pi;            /* Pointer to the device driver. */
  BOOLEAN raw_mode;            /* TRUE if ON, FALSE if OFF */
  void    *input_queue;        /* circular buffer */
  void    *output_queue;       /* circular buffer */
  DCU     input_dcu;           /* points to buffer only if allocated in rtipUartInit */
  DCU     output_dcu;          /* points to buffer only if allocated in rtipUartInit */
  UBYTE   modem_tag;           /* non-zero when in control of the internal modem */
#if (INCLUDE_MODEM)
  int     flags;               /* never set; cleared from rtipapi.c */
#endif
} UART_INFO;

typedef UART_INFO *PUART_INFO;

/* ********************************************************************   */
/* Function Prototypes                                                    */
PUART_INFO get_uinfo_struct(int minor_number);

#endif /* __UART__ */

