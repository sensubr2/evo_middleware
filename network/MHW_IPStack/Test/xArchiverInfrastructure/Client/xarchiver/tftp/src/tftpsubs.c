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
#include "stdafx.h"

#ifndef lint
static char sccsid[] = "@(#)tftpsubs.c  5.4 (Berkeley) 6/29/88";
#endif /* not lint */

/*Disk buffer management*/
#define DISK_BUF_SIZE SEGSIZE /*16384*/
static unsigned long ALLOCATION_SIZE  = 6016 * 512;
static char disk_buf[DISK_BUF_SIZE];
static int disk_buf_location = 0 ;
static int read_buf_location = 0 ;
static int read_buf_end = 0;
/* Simple minded read-ahead/write-behind subroutines for tftp user and
   server.  Written originally with multiple buffers in mind, but current
   implementation has two buffer logic wired in.

   Todo:  add some sort of final error check so when the write-buffer
   is finally flushed, the caller can detect if the disk filled up
   (or had an i/o error) and return a nak to the other side.

            Jim Guyton 10/85
 */

//#define PKTSIZE (SEGSIZE+4) /* SEGSIZE+4 */      /* should be moved to tftp.h */

struct bf {
    int counter;            /* size of data in buffer, or flag */
    char buf[PKTSIZE];      /* room for data packet */
} bfs[2];

                /* Values for bf.counter  */
#define BF_ALLOC -3             /* alloc'd but not yet filled */
#define BF_FREE  -2             /* free */
/* [-1 .. SEGSIZE] = size of data in the data buffer */

extern int segsize;
extern unsigned long recvfile_amount ;
extern XI64 current_position ;

static int nextone;     /* index of next buffer to use */
static int current;     /* index of buffer in use */

            /* control flags for crlf conversions */
int newline = 0;        /* fillbuf: in middle of newline expansion */
int prevchar = -1;      /* putbuf: previous char (cr check) */

struct tftphdr *rw_init(int);
static int read_fromo_buf_file(xtvfsFile filehandle , char *c);

struct tftphdr *w_init() { return rw_init(0); }         /* write-behind */
struct tftphdr *r_init() { return rw_init(1); }         /* read-ahead */

struct tftphdr *rw_init(int x)  /* init for either read-ahead or write-behind */
                                /* zero for write-behind, one for read-head  */
{
    newline = 0;            /* init crlf flag */
    prevchar = -1;
    bfs[0].counter =  BF_ALLOC;     /* pass out the first buffer */
    current = 0;
    bfs[1].counter = BF_FREE;
    nextone = x;                    /* ahead or behind? */
    return (struct tftphdr *)bfs[0].buf;
}


static int write_vfs(xtvfsFile filehandle, char *buf,int size  );
static int read_vfs(xtvfsFile filehandle, char *buf,int size );

void set_allocation_size(unsigned long new_size) {
	ALLOCATION_SIZE = new_size;
}

/* Have emptied current buffer by sending to net and getting ack.
   Free it and return next buffer filled with data.
 */
int readit(xtvfsFile filehandle, struct tftphdr **dpp, int convert , XBOOL vfs)
                    /* file opened for read */
                    /* if convert = true, convert to ascii */
{
    struct bf *b;

    bfs[current].counter = BF_FREE; /* free old one */
    current = !current;             /* "incr" current */

    b = &bfs[current];              /* look at new buffer */
    if (b->counter == BF_FREE)      /* if it's empty */
        read_ahead(filehandle, convert , vfs);      /* fill it */
/*      assert(b->counter != BF_FREE);  /* check */
    *dpp = (struct tftphdr *)b->buf;        /* set caller's ptr */
    return b->counter;
}

/*
 * fill the input buffer, doing ascii conversions if requested
 * conversions are  lf -> cr,lf  and cr -> cr, nul
 */
void read_ahead(xtvfsFile filehandle,                     /* file opened for read */
                int convert , XBOOL vfs )                   /* if true, convert to ascii */
{
    register int i;
    register char *p;
    register char c;
    struct bf *b;
    struct tftphdr *dp;

    b = &bfs[nextone];              /* look at "next" buffer */
    if (b->counter != BF_FREE)      /* nop if not free */
        return;
    nextone = !nextone;             /* "incr" next buffer ptr */

    dp = (struct tftphdr *)b->buf;

    if (convert == 0) {
        int i;
        b->counter = 0;
        do {
            if(vfs)
                i = read_vfs(filehandle, dp->th_data + b->counter,  segsize - b->counter  );
            else
                i = XTVFS_Read(filehandle , dp->th_data + b->counter,  segsize - b->counter);
            /*i = read(fileno(file), dp->th_data + b->counter,
                 segsize - b->counter);                         */
            if (i > 0)
                b->counter += i;
        } while (i != 0 && !(i < 0 && errno != EINTR) &&
             b->counter < segsize);
        return;
    }

    p = dp->th_data;
    for (i = 0 ; i < segsize; i++) {
        if (newline) {
            if (prevchar == '\n')
                c = '\n';       /* lf to cr,lf */
            else    c = '\0';       /* cr to cr,nul */
            newline = 0;
        }
        else {
            int size_written ;

            size_written = read_fromo_buf_file(filehandle , &c);
            /*size_written = XTVFS_Read(filehandle , &c,  1);*/
            /*c = getc(file);*/
            if (size_written < 1)
                     break;
            if (c == '\n' || c == '\r') {
                prevchar = c;
                c = '\r';
                newline = 1;
            }
        }
           *p++ = c;
    }
    b->counter = (int)(p - dp->th_data);
}

/* Update count associated with the buffer, get new buffer
   from the queue.  Calls write_behind only if next buffer not
   available.
 */
int writeit(xtvfsFile filehandle, struct tftphdr **dpp, int ct, int convert , XBOOL vfs)
{
    bfs[current].counter = ct;      /* set size of data to write */
    current = !current;             /* switch to other buffer */
    if (bfs[current].counter != BF_FREE)     /* if not free */
        write_behind(filehandle, convert, vfs);     /* flush it */
    bfs[current].counter = BF_ALLOC;        /* mark as alloc'd */
    *dpp =  (struct tftphdr *)bfs[current].buf;
    return ct;                      /* this is a lie of course */
}

/*
 * Output a buffer to a file, converting from netascii if requested.
 * CR,NUL -> CR  and CR,LF => LF.
 * Note spec is undefined if we get CR as last byte of file or a
 * CR followed by anything else.  In this case we leave it alone.
 */
int write_behind(xtvfsFile filehandle, int convert, XBOOL vfs)
{
    char *buf;
    int count;
    register int ct;
    register char *p;
    register int c;                 /* current character */
    struct bf *b;
    struct tftphdr *dp;
    int size_written ;

    b = &bfs[nextone];
    if (b->counter < -1)            /* anything to flush? */
        return 0;               /* just nop if nothing to do */

    count = b->counter;             /* remember byte count */
    b->counter = BF_FREE;           /* reset flag */
    dp = (struct tftphdr *)b->buf;
    nextone = !nextone;             /* incr for next time */
    buf = dp->th_data;

    if (count <= 0) return -1;      /* nak logic? */

    if (convert == 0)
    {
        if(vfs)
            size_written = write_vfs(filehandle, buf,count  );
        else
            size_written = XTVFS_Write(filehandle , buf,  count, (XTVFS_Trans) (-1));
        TFTP_printf("writing to file2    %d\n", size_written );
        /*XDEBUG_TRACE1_1("writing success 1 %d  ",size_written) ;*/
        return size_written ;
    }

    p = buf;
    ct = count;
    while (ct--) {                  /* loop over the buffer */
        XI64 offset, new_offset ,the_0, the_1;
        /*create -1*/
        XI64SetLong(&the_0 , 0,0);
        XI64SetLong(&the_1 , 0,1);
        XI64Sub(&offset, &the_0 , &the_1);
        c = *p++;                   /* pick up a character */
        if (prevchar == '\r') {     /* if prev char was cr */
        if (c == '\n')          /* if have cr,lf then just */
           XTVFS_Seek(filehandle, &offset, (XFS_SEEK_MODE)SEEK_CUR, &new_offset);  /* smash lf on top of the cr */
        else
           if (c == '\0')       /* if have cr,nul then */
            goto skipit;    /* just skip over the putc */
        /* else just fall through and allow it */
        }
        /*putc(c, file);*/
        /*size_written = XTVFS_Write(filehandle , &c,  1, (XTVFS_Trans) (-1));*/
        /*XDEBUG_TRACE1_1("writing success 2 %d  ",size_written) ;*/
        write_buf_to_file(filehandle , c , 0);

skipit:
        prevchar = c;
    }
    return count;
}


/* When an error has occurred, it is possible that the two sides
 * are out of synch.  Ie: that what I think is the other side's
 * response to packet N is really their response to packet N-1.
 *
 * So, to try to prevent that, we flush all the input queued up
 * for us on the network connection on our host.
 *
 * We return the number of packets we flushed (mostly for reporting
 * when trace is active).
 */

int synchnet(int f) /* socket to flush */
{
    int i, j = 0;
    char rbuf[PKTSIZE];
    struct sockaddr_in from;
    int fromlen;

    while (1) {
        (void) mhw_ioctl(f, MHW_FIONREAD, (char*)&i);
        if (i) {
            j++;
            fromlen = sizeof from;
            (void) mhw_recvfrom(f, rbuf, sizeof (rbuf), 0,
                (struct sockaddr *)&from, (int*)&fromlen);
        } else {
            return(j);
        }
    }
}


void write_buf_to_file(xtvfsFile filehandle, char c , int force )
{
    int size_written ;

    if(force == 0 )
    {
        disk_buf[disk_buf_location] = c;
        disk_buf_location ++ ;
    }
    if (disk_buf_location == DISK_BUF_SIZE || force == 1)
    {
        size_written = XTVFS_Write(filehandle , disk_buf,disk_buf_location  , (XTVFS_Trans) (-1));
        disk_buf_location = 0 ;
    }
}

static int read_fromo_buf_file(xtvfsFile filehandle , char *c)
{
    int size_read;

    if(read_buf_location == 0)
    {
        size_read = XTVFS_Read(filehandle ,disk_buf ,DISK_BUF_SIZE );
        if (size_read <= 0)
        {
           read_buf_end = 0 ;
           return size_read;
        }
        else
           read_buf_end = size_read - 1 ;
    }
    *c= disk_buf[read_buf_location];
    if(read_buf_location > read_buf_end)
    {
            read_buf_location = 0;
            read_buf_end = 0;
            return -1;
    }
    read_buf_location++ ;
    if(read_buf_location >= DISK_BUF_SIZE)
        read_buf_location = 0 ;
    return 1;

}


inline XTVFSSTATUS TRACE_GetFreeContiguousBlocks(
	xtvfsFile		handle,
	XI64*			pnumbytes,
	LBA*			lba,
	XTVFSDMACB	pdmacompletecb
	) {
		char chNumbytes[22];
		XTVFSSTATUS stat;

		strcpy(chNumbytes, XI64ToChar(pnumbytes));
		stat = XTVFS_GetFreeContiguousBlocks(handle, pnumbytes, lba, pdmacompletecb);
		TFTP_printf("%d = XTVFS_GetFreeContiguousBlocks(%d, %s, %ld)\n", 
			stat, handle, chNumbytes, *lba);
		return stat;
}	

static int write_vfs(xtvfsFile filehandle, char *buf,int size )
{
    int stat;
    XI64 allocation_size;
    static LBA lba;
    static unsigned long bytes_already_written = 0 ;

    if(bytes_already_written == 0 )
    {
        XI64SetLong(&allocation_size, 0, ALLOCATION_SIZE);
        TFTP_printf("allocating a blcok");
        stat = TRACE_GetFreeContiguousBlocks( filehandle, &allocation_size, &lba,0);
        if(stat)
        {
            TFTP_printf("error1 %d", stat);
            return 0;
        }
    } /*if*/
    stat = XHddLowWrite(0, lba, buf,  (XUSHORT)((size + 511) / 512));
    lba += (size + 511) / 512;
    bytes_already_written += size ;
    if (bytes_already_written >= ALLOCATION_SIZE )
    {
        bytes_already_written = 0 ;
    }
    if(stat)
    {
        TFTP_printf("error2 %d", stat);
        return 0;
    }
    /*if ( size < SEGSIZE) {
        XI64SetLong(&total_size, 0, recvfile_amount);
        TFTP_printf("last packet - set size %d", recvfile_amount);
        XTVFS_SetSize(filehandle, &total_size);
    } */
    return size;
}

inline XTVFSSTATUS TRACE_GetContiguousAllocatedBlocks(
													  xtvfsFile		handle,
													  XI64*			offset,
													  XI64*			pnumbytes,
													  LBA*			lba,
													  XTVFSDMACB	pdmacompletecb
													  ) {
	char chINumbytes[22];
	char chONumbytes[22];
	char chOffset[22];
	XTVFSSTATUS stat;

	strcpy(chINumbytes, XI64ToChar(pnumbytes));
	strcpy(chOffset, XI64ToChar(offset));
	stat = XTVFS_GetContiguousAllocatedBlocks ( handle, offset, pnumbytes, lba, pdmacompletecb);
	strcpy(chONumbytes, XI64ToChar(pnumbytes));
	TFTP_printf("%d = XTVFS_GetContiguousAllocatedBlocks(%d, %s, (>%s, %s>), %ld)\n", 
		stat, handle, chOffset, chINumbytes, chONumbytes, *lba);
	return stat;
}	



static int read_vfs(xtvfsFile filehandle, char *buf,int size )
{
    int stat;
    XI64 allocation_size, temp_result ,psize;
    static LBA lba;
    static unsigned long bytes_already_red = 0 ;

    if(bytes_already_red == 0 )
    {
        XI64SetLong(&allocation_size, 0, ALLOCATION_SIZE);

        stat = TRACE_GetContiguousAllocatedBlocks ( filehandle, &current_position, &allocation_size, &lba,0);
        /*if we exceeded the file size stop sending */
        /*wARNING - TO IMPROVE - THIS IS NOT RELIABLE ENOUGH IT ASSUMES THAT THE FILE IS IN 2 CLUSTER ROUNDED SIZE*/
        XTVFS_GetSize(filehandle , &psize);
        if (XI64GE(&current_position, &psize))
            return 0;
        /*progress the position*/
        XI64Add(&temp_result , &current_position , &allocation_size);
        XI64Set(&current_position,&temp_result );
        if(stat)
        {
            TFTP_printf("error1 %d", stat);
            return 0;
        }
    } /*if*/
    stat = XHddLowRead(0, lba, buf, (XUSHORT)((size + 511) / 512));
    lba += (size + 511) / 512;
    bytes_already_red += size ;
    if (bytes_already_red == ALLOCATION_SIZE)
        bytes_already_red = 0 ;
    TFTP_printf("the size that we already red is %d\n", bytes_already_red );
    if(stat)
    {
        TFTP_printf("error2 %d", stat);
        return 0;
    }
    return size;
}
