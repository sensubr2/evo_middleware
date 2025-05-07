/*                                                                         */
/* NETUTIL.H  - RTIP header file                                           */
/*                                                                         */
/*   EBS - RTIP                                                            */
/*                                                                         */
/*   Copyright Peter Van Oudenaren , 1993                                  */
/*   All rights reserved.                                                  */
/*   This code may not be redistributed in source or linkable object form  */
/*   without the consent of its author.                                    */
/*                                                                         */
/*    Module description:                                                  */
/*        This file contains prototypes constants and structure            */
/*        declarations required to build RTIP libraries and applications.  */
/*        There should be no need to change values in this file            */
/*        configuration values are in xnconf.h                             */
/*                                                                         */
#ifndef __NETUTIL__
#define __NETUTIL__ 1


/* used by WEB, FTP, INCLUDE_SMTP, POP3 and TFTP   */

/* parameter type of xn_line_put   */
#define PUT_QUE   1
#define PUT_SEND  2
#define PUT_ALLOC 4

/* parameter type of xn_line_get   */
#define GET_LINE  1     /* return a line of data (where a line is term */
                        /* by CR,LF   */
#define GET_BUF   2     /* return a buffer full of data */
#define GET_MAIL  3

/* parameter type of xn_line_init   */
#define LINE_INPUT       1
#define LINE_OUTPUT_SEND 2
#define LINE_OUTPUT_QUE  4

/*****************************************************************   */
/* IO CONTEXT                                                        */
/*****************************************************************   */
/* io context for reading and sending data on network and            */
/* reading data from a file                                          */
typedef struct io_context
{
    /* the following fields are set up by caller to http_put_line   */
    int    sock;
    PFCHAR buffer_out;  /* data to be queued/sent */
    int    length_out;  /* amount of data to be queued */

    /* the following fields are used internally by http_put_line   */
    DCU    msg_buf_out; /* DCU for buffer_out */
    DCU    msg_pb_out;  /* DCU for pb_out */
    PFCHAR pb_out;
    int    offset_out;  /* length of data queued in pb */
    int    n_left_out;  /* number of bytes left to be queued in pb */
    int    total_out;   /* number of bytes left to be queued in pb */

    /* the following fields are used internally by http_get_line   */
    DCU    msg_in;
    PFBYTE pb_in;
    int    begin_offset_in;
    int    end_offset_in;

    /* file info   */
    int    virtual_fd;

#if (defined(INCLUDE_WEB))  
    /* version's major and minor numbers from HTTP/x.x request; used   */
    /* to format output message                                        */
    int    major_number;        
    int    minor_number;        
#endif

} IO_CONTEXT;
typedef struct io_context *PIO_CONTEXT;

/*****************************************************************   */
/* API                                                               */
/*****************************************************************   */
int          xn_line_get(PIO_CONTEXT io_context, PFCHAR *buffer, long wait, int type);
int          xn_line_put(PIO_CONTEXT io_context, long wait, int type);
BOOLEAN      xn_line_init(PIO_CONTEXT io_context, int type);
void         xn_line_done(PIO_CONTEXT io_context);

#endif          /* NETUTIL */
