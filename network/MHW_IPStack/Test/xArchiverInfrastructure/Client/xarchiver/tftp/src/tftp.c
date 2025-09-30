/*
 * Copyright (c) 1983 Regents of the University of California.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms are permitted
 * provided that the above copyright notice and this paragraph are
 * duplicated in all such forms and that any documentation,
 * advertising materials, and other materials related to such
 * distribution and use acknowledge that the software was developed
 * by the University of California, Berkeley.  The name of the
 * University may not be used to endorse or promote products derived
 * from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 */

/*This TFTP client is sensitive to the diffence between between DFS and VFS files !!!*/
#include "stdafx.h"

#ifndef lint
static char sccsid[] = "@(#)tftp.c  5.7 (Berkeley) 6/29/88";
#endif /* not lint */

/* Many bug fixes are from Jim Guyton <guyton@rand-unix> */

/*
 * TFTP User Program -- Protocol Machines
 */

#define TIMEOUT     1


XI64 current_position ;

static  struct sockaddr_in tftpServerSocket;
static  int     tftp_sock;
extern struct sockaddr_in from_send;

static int     trace = 1;
int rexmtval = TIMEOUT;
int maxtimeout = 5*TIMEOUT;
int segsize = SEGSIZE;
unsigned long recvfile_amount = 0;
unsigned long sendfile_amount = 0;
static unsigned long time_stamp = 0;
static unsigned long time_stamp_former = 0;
static void nak(int error);
static void tpacket(char *s, struct tftphdr *tp, int n);
static void startclock( void);
static void stopclock( void);
void printstats(char *direction, unsigned long amount);

char    ackbuf[PKTSIZE];
char *ackbuf_ptr ;
int timeout;
jmp_buf toplevel;
jmp_buf timeoutbuf;
//extern volatile XBOOL task_fro_receive_process;

#ifdef _MSC_VER

inline int wouldBlock(int len) {
	int err = WSAGetLastError();
	return (WSAEWOULDBLOCK == err);
}

#else

inline int wouldBlock(int len) {
	return (NET_EWOULDBLOCK == len);
}
#endif


#ifndef OACK
#define OACK    6
#endif

int makerequest(int request, const char *name, struct tftphdr *tp, const char *mode);

void timer(int sig)
{

    /* signal(SIGALRM, timer); */
    timeout += rexmtval;
    if (timeout >= maxtimeout) {
        TFTP_printf("TFTP-Transfer timed out.\n");
        /*longjmp(toplevel, -1);*/
    }
    /*longjmp(timeoutbuf, 1);*/
}

int strnlen(char *s, int n)
{
    int i = 0;

    while (n-- > 0 && *s++) i++;
    return(i);
}

/*
 * Parse an OACK package and set blocksize accordingly
 */
void parseoack(char *cp, int sz)
{
    int n;

    segsize = SEGSIZE;
    while (sz > 0 && *cp) {
        n = strnlen(cp, sz);
        if (n == 7 && !net_strncmp("blksize", cp, 7)) {
            cp += 8;
            sz -= 8;
            if (sz <= 0)
                break;
            for (segsize = 0, n = strnlen(cp, sz); n > 0;
                 n--, cp++, sz--) {
                if (*cp < '0' || *cp > '9')
                    break;
                segsize = 10*segsize + *cp - '0'; }
        }
        cp += n + 1;
        sz -= n + 1;
    }
    if (segsize < 8 || segsize > PKTSIZE) {
        TFTP_printf("TFTP-Remote host negotiated illegal blocksize %d\n",
               segsize);
        segsize = SEGSIZE;
        /*longjmp(timeoutbuf, -1);*/
    }
}

/*
 * set socket for communication
 */
void set_socket(const int sock) {
    tftp_sock = sock;
}

/*
 * set TFTP server address and port
 */

void set_tftp_server(const char* addr, const int port) {
    memset((char*)&tftpServerSocket, 0, sizeof(struct sockaddr_in));
    tftpServerSocket.sin_family = AF_INET;
    tftpServerSocket.sin_port = htons((unsigned short)port);
    tftpServerSocket.sin_addr.s_addr = (unsigned long)inet_addr(addr);
}


/*
 * Send the requested file.
 */
void sendfile(const xtvfsFile filehandle, const char *name, 
			  const char *mode, const XBOOL vfs)
{
    register struct tftphdr *ap;       /* data and ack packets */
    struct tftphdr *r_init();
    struct tftphdr *dp;
    register int size, n;
    unsigned short block = 0;
    int convert;            /* true if doing nl->crlf conversion */

    /*init the current_position in the file */
    XI64SetLong(&current_position, 0 ,0);
    /*init global varibles to support multiple calls*/
    //Dmitry: moved to TFTPAdapter
    //tftpServerSocket.sin_port = htons((unsigned short)69);
    sendfile_amount = 0;
    init_progress_notification();
    check_and_notify(sendfile_amount);

    O_memset(ackbuf, 0 , PKTSIZE);
    ackbuf_ptr = &(ackbuf[0]);
    while((unsigned int)ackbuf_ptr%8)
           ackbuf_ptr++;
    segsize = 8192 ; /*SEGSIZE*/ /*for put we use default!*/

    /*startclock();*/           /* start stat's clock */
    dp = r_init();          /* reset fillbuf/read-ahead code */
    ap = (struct tftphdr *)ackbuf_ptr;
 /* file = fdopen(fd, "r");*/
    convert = !net_strcmp(mode, "netascii");

    /* signal(SIGALRM, timer); */
    do {
        if (block == 0)
            size = makerequest(WRQ, name, dp, mode) - 4;
        else {
              /*size = read(fd, dp->th_data, SEGSIZE);   */
            size = readit(filehandle, &dp, convert , vfs);
            /*size = 8192;*/
            if (size < 0) {
                nak(errno + 100);
                break;
            }
            dp->th_opcode = htons((unsigned short)DATA);
            dp->th_block = htons(block);
        }
        timeout = 0;
        /*(void) setjmp(timeoutbuf);*/
send_data:
            do {
                n = mhw_sendto(tftp_sock, (const char*)dp, size + 4, 0, (struct sockaddr *)&tftpServerSocket,
                   sizeof (tftpServerSocket));
                if (n != size + 4)
                {
                    static int failure_counter = 0;
                    TFTP_printf("tftp: mhw_sendto_error closing%d\n", n);
                    mhw_close(tftp_sock);
                    failure_counter++;
                    X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/100);
                    tftp_sock = mhw_socket(AF_INET, SOCK_DGRAM, 0);
                    TFTP_printf ("Mp3 downloader open socet %i failure_counter=%d \n", tftp_sock, failure_counter);
                }
            } while (n != size + 4);
            time_stamp = X_NDS_OS_Get_Time_In_Ticks();
            time_stamp_former = time_stamp;
        if (block) /* do not start reading until the blocksize
                  has been negotiated */
            read_ahead(filehandle, convert , vfs);
            /*This delay cause send not to stuck after a while but still require investigation and improvments*/

        for ( ; ; ) {
            int counter = 0 ;
            do {
                int fromlen;

                if(counter == 10)
                {
                    ap->th_opcode = ACK ;
                    ap->th_block = block-1 ;
                    break;
                }

                X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/300);

                fromlen = sizeof (from_send);
				n = mhw_recvfrom(tftp_sock, ackbuf_ptr, sizeof (ackbuf)-8, 0,
                         (struct sockaddr *)&from_send,
                         (int*)&fromlen);
                TFTP_printf("the recvfrom result = %d\n",n );

                if (!wouldBlock(n)) break;

                counter++;
            } while (1);

            if (n < 0 && !wouldBlock(n)) {
                TFTP_printf("tftp: mhw_recvfrom");
                goto abort;
            }

            tftpServerSocket.sin_port = from_send.sin_port;   /* added */
            if (trace)
                tpacket("received", ap, n);
            /* should verify packet came from server */
            ap->th_opcode = ntohs(ap->th_opcode);
            if (ap->th_opcode == ERROR) {
                TFTP_printf("Error code %d: %s\n", ap->th_code,
                    ap->th_msg);
                goto abort;
            }
            if (ap->th_opcode == ACK) {
                int j;

                ap->th_block = ntohs(ap->th_block);
                if (block == 0) {
                    if (trace)
                        TFTP_printf("server does not know "
                               "about RFC1782; reset"
                               "ting blocksize\n");
                    segsize = 512; /*for put we use default!*/
                }
                if (ap->th_block == block) {

                    break;
                }
                /* On an error, try to synchronize
                 * both sides.
                 */
                TFTP_printf("compare block id  %d %d\n", ap->th_block , block);
                /* j = synchnet(tftp_sock);*/
                if (j && trace) {
                    TFTP_printf("discarded %d packets\n", j);
                }
                if (ap->th_block == (block-1)) {
                    TFTP_printf("sending data again");
                    goto send_data;
                }
            }
            else if (ap->th_opcode == OACK) {
                if (block) {
                    TFTP_printf("protocol violation\n");
                    /*longjmp(toplevel, -1);*/
                }
                parseoack((char*)&ap->th_stuff, n - 2);
                break;
            }
        }
        if (block > 0) {
            sendfile_amount += size;
            check_and_notify(sendfile_amount);
        } else {
            read_ahead(filehandle, convert , vfs);
        }
        block++;
    } while (size == segsize || block == 1 );
abort:
    /*fclose(file);*/
    /*stopclock();*/
    if (sendfile_amount > 0)
        printstats("Sent", sendfile_amount);
}

/*
 * Receive a file.
 */
void recvfile(const xtvfsFile filehandle, const char *name, 
			  const char *mode, const int with_pauses, const XBOOL vfs)
{
    register struct tftphdr *ap;
    struct tftphdr *dp, *w_init();
    register int n, size;
    unsigned short block = 1;
    struct sockaddr_in from;
    int fromlen, firsttrip = 1;
    int convert;                    /* true if converting crlf -> lf */
    int waitforoack = 1;
    int ret_size;

    TFTP_printf("TFTP-1recvfile started0 %d\n", with_pauses);
         /*XDEBUG_TRACE1_1("TFTP-3recvfile started0 %d \n", 3 ); */

    /*For supporting multi-call to recvfile, we have to re-init the port to the UDP port
     * at the begining of each call  */
    //Dmitry: moved to TFTPAdapter
    //tftpServerSocket.sin_port = htons((unsigned short)69);
    recvfile_amount = 0;
    init_progress_notification();
    check_and_notify(recvfile_amount);

    startclock();
    dp = w_init();
    O_memset(ackbuf, 0 , PKTSIZE);
    ackbuf_ptr = &(ackbuf[0]);
    segsize = SEGSIZE;
    while((unsigned int)ackbuf_ptr%8)
           ackbuf_ptr++;
    ap = (struct tftphdr *)ackbuf_ptr;
    //status = XFS_Open(src, XFS_MODE_WRITE|XFS_MODE_RDWR|XFS_MODE_DFS, &XI64SrcFileSize, &file);

    /*file = fdopen(fd, "w");*/
    convert = !net_strcmp(mode, "netascii");

    /* signal(SIGALRM, timer); */
    do {
        if (firsttrip) {
            size = makerequest(RRQ, name, ap, mode);
            TFTP_printf("TFTP-make request %d \n", size);
            firsttrip = 0;
        } else {
            ap->th_opcode = htons((unsigned short)ACK);
            ap->th_block = htons(block);
            size = 4;
            block++;
        }
        timeout = 0;
        /*(void) setjmp(timeoutbuf);*/
send_ack:
        if (trace)
            tpacket("sent", ap, size);

        if (ret_size = mhw_sendto(tftp_sock, (char *)ackbuf_ptr, size, 0, (struct sockaddr *)&tftpServerSocket,
            sizeof (tftpServerSocket)) != size) {
            /*alarm(0);*/
            TFTP_printf("TFTP-tftp: mhw_sendto error %d %d \n", ret_size, size);
            goto abort;
        }
            /*allowing the EPG to update the download size*/
            if  (with_pauses)
                X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/100);

        if (!waitforoack)
        {
            write_behind(filehandle, convert, vfs);
        }
        for ( ; ; ) {
            /*alarm(rexmtval);*/
            do  {
                fromlen = sizeof (from);

                n = mhw_recvfrom(tftp_sock, (char*)dp, PKTSIZE, 0,
                    (struct sockaddr *)&from, (int*)&fromlen);
            } while (n <= 0);

            /*alarm(0);*/
            if (n < 0) {
                TFTP_printf("tftp: mhw_recvfrom %d", n);
                goto abort;
            }
            tftpServerSocket.sin_port = from.sin_port;   /* added */

            if (trace)
                tpacket("received", dp, n);
            /* should verify client address */
            dp->th_opcode = ntohs(dp->th_opcode);

            if (dp->th_opcode == ERROR) {
                TFTP_printf("TFTP-Error code %d: %s\n", dp->th_code,
                    dp->th_msg);
                goto abort;
            }
            if (dp->th_opcode == DATA) {
                int j;

                if (waitforoack) {
                    if (trace)
                        TFTP_printf("TFTP-server does not know "
                               "about RFC1782; reset"
                               "ting blocksize\n");
                    waitforoack = 0;
                    segsize = SEGSIZE;
                }
                dp->th_block = ntohs(dp->th_block);
                if (dp->th_block == block) {
                    break;          /* have next packet */
                }
                /* On an error, try to synchronize
                 * both sides.
                 */
                TFTP_printf("Before sync!!");
                TFTP_printf("compare block id  %d %d\n", dp->th_block , block);
                /* j = synchnet(tftp_sock);*/

                if (j && trace) {
                    TFTP_printf("TFTP-discarded %d packets\n", j);
                }
                if (dp->th_block == (block-1)) {
                    goto send_ack;  /* resend ack */
                }
            }
            else if (dp->th_opcode == OACK) {
                if (block != 1 || !waitforoack) {
                    TFTP_printf("TFTP-protocol violation\n");
                    /*longjmp(toplevel, -1);*/
                }
                waitforoack = 0;
                parseoack((char*)&dp->th_stuff, n - 2);
                ap->th_opcode = htons((u_short)ACK);
                ap->th_block = htons(0);
                size = 4;

                goto send_ack;
            }
        }
        /* size = write(fd, dp->th_data, n - 4); */
        size = writeit(filehandle, &dp, n - 4, convert, vfs);
        /*XTVFS_Write(filehandle, &dp, n - 4, &size );*/
        if (size < 0) {
            nak(errno + 100);
            break;
        }
        recvfile_amount += size;
        check_and_notify(recvfile_amount);
    } while (size == segsize);
abort:                                          /* ok to ack, since user */
    TFTP_printf("TFTP : we reached the abort, %d %d \n", size ,segsize);
    ap->th_opcode = htons((unsigned short)ACK);    /* has seen err msg */
    ap->th_block = htons(block);
    (void) mhw_sendto(tftp_sock, ackbuf_ptr, 4, 0, (struct sockaddr *)&tftpServerSocket, sizeof (tftpServerSocket));
    write_behind(filehandle, convert , vfs);            /* flush last buffer */
    /*set size*/
    {
        XI64 total_size;

        XI64SetLong(&total_size, 0, recvfile_amount);
        TFTP_printf("last packet - set size %d", recvfile_amount);
        XTVFS_SetSize(filehandle, &total_size);
    }

    /*write_buf_to_file(filehandle, '9', 1);*/
    /*fclose(file);*/
    stopclock();
    if (recvfile_amount > 0)
        printstats("Received", recvfile_amount);
}

int makerequest(int request, const char *name, struct tftphdr *tp, const char *mode)
{
    register char *cp;

    tp->th_opcode = htons((unsigned short)request);
    cp = tp->th_stuff;
    net_strcpy(cp, name);
    cp += net_strlen(name);
    *cp++ = '\0';
    net_strcpy(cp, mode);
    cp += net_strlen(mode);
    *cp++ = '\0';
    net_strcpy(cp, "blksize");
    cp += 7;
    *cp++ = '\0';
    sprintf(cp, "%d", segsize);
    cp += net_strlen(cp) + 1;
    return (cp - (char *)tp);
}

struct errmsg {
    int e_code;
    const char  *e_msg;
} errmsgs[] = {
    { EUNDEF,   "Undefined error code" },
    { ENOTFOUND,"File not found" },
    { EACCESS,  "Access violation" },
    { ENOSPACE, "Disk full or allocation exceeded" },
    { EBADOP,   "Illegal TFTP operation" },
    { EBADID,   "Unknown transfer ID" },
    { EEXISTS,  "File already exists" },
    { ENOUSER,  "No such user" },
    { -1,       0 }
};

/*
 * Send a nak packet (error message).
 * Error code passed in is one of the
 * standard TFTP codes, or a UNIX errno
 * offset by 100.
 */
static void nak(int error)
{
    register struct tftphdr *tp;
    int length;
    register struct errmsg *pe;
/*  extern char *sys_errlist[]; */
    ackbuf_ptr = &(ackbuf[0]);

    TFTP_printf("ackbuf_before= %d\,\n",ackbuf_ptr );
    while((unsigned int)ackbuf_ptr%8)
           ackbuf_ptr++;
    TFTP_printf("ackbuf_after= %d\,\n",ackbuf_ptr );

    tp = (struct tftphdr *)ackbuf_ptr;
    tp->th_opcode = htons((unsigned short)ERROR);
    tp->th_code = htons((unsigned short)error);
    for (pe = errmsgs; pe->e_code >= 0; pe++)
        if (pe->e_code == error)
            break;
    if (pe->e_code < 0) {
        /*pe->e_msg = sys_errlist[error - 100]; TODO : check that */
        tp->th_code = EUNDEF;
    }
    net_strcpy(tp->th_msg, pe->e_msg);
    length = net_strlen(pe->e_msg) + 4;
    if (trace)
        tpacket("sent", tp, length);
    if (mhw_sendto(tftp_sock, ackbuf_ptr, length, 0, (struct sockaddr *)&tftpServerSocket, sizeof (tftpServerSocket))
        != length)
        perror("nak");
}

void topts(char *cp, int sz)
{
    int n, i = 0;

    while (sz > 0 && *cp) {
        n = strnlen(cp, sz);
        if (n > 0) {
            TFTP_printf("TFTP-%s%s=", i++ ? ", " : "", cp);
            cp += n + 1;
            sz -= n + 1;
            if (sz <= 0)
                break;
            n = strnlen(cp, sz);
            if (n > 0)
                TFTP_printf("TFTP-%s", cp);
        }
        cp += n + 1;
        sz -= n + 1;
    }
}

void tpacket(char *s, struct tftphdr *tp, int n)
{
    static char *opcodes[] =
       { "#0", "RRQ", "WRQ", "DATA", "ACK", "ERROR", "OACK" };
    register char *cp, *file;
    unsigned short op = ntohs(tp->th_opcode);
    //char *index(char*, char);

    if (op < RRQ || op > OACK)
        TFTP_printf("TFTP-%s opcode=%x ", s, op);
    else
        TFTP_printf("TFTP-%s %s ", s, opcodes[op]);
    switch (op) {

    case RRQ:
    case WRQ:
        n -= 2;
        file = cp = tp->th_stuff;
        cp = strchr(cp, '\0');
        TFTP_printf("TFTP-<file=%s, mode=%s, opts: ", file, cp + 1);
        topts(strchr(cp + 1, '\000') + 1, n - net_strlen(file)
              - net_strlen(cp + 1) - 2);
        TFTP_printf("TFTP->\n");
        break;

    case DATA:
        TFTP_printf("TFTP-<block=%d, %d bytes>\n", ntohs(tp->th_block), n - 4);
        break;

    case ACK:
        TFTP_printf("TFTP-<block=%d>\n", ntohs(tp->th_block));
        break;

    case ERROR:
        TFTP_printf("TFTP-<code=%d, msg=%s>\n", ntohs(tp->th_code), tp->th_msg);
        break;
    case OACK:
        TFTP_printf("TFTP-<");
        topts(tp->th_stuff, n - 2);
        TFTP_printf("TFTP->\n");
        break;
    }
}

struct net_timespec tstart;
struct net_timespec tstop;
//struct timezone zone;

void startclock( void) {
#if 0
    MhwGetTimeOfDay(&tstart/*, &zone*/);
#endif
}

void stopclock( void) {
#if 0
    MhwGetTimeOfDay(&tstop/*, &zone*/);
#endif
}

void printstats(char *direction, unsigned long amount)
{
    double delta;
            /* compute delta in 1/10's second units */
    delta = ((tstop.tv_sec*10.)+(tstop.tv_usec/100000)) -
        ((tstart.tv_sec*10.)+(tstart.tv_usec/100000));
    delta = delta/10.;      /* back to seconds */
    TFTP_printf("TFTP-%s %ld bytes in %.1f seconds", direction, amount, delta);
    if (delta >= 0.1)
            TFTP_printf("TFTP- [%.0f bits/sec]", (amount*8.)/delta);
    putchar('\n');
}

