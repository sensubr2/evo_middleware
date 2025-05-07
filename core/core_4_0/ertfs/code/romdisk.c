/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren , 1993
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* romdisk.c - Rom disk device driver.

Summary

 Description
    Provides a configurable ram drive capability.

    To use this utility you must provide two constants.

    The constants are:

    NUM_RAMDISK_PAGES - Number of pages of memory to allocate
    RAMDISK_PAGE_SIZE - Page size in 512 bytes blocks. On INTEL this may not
                        exceed 128.

    THESE CONSTANTS ARE DEFINED IN PCCONF.H

*/

#ifdef FAT_SUPPORT

#include <mwpcdisk.h>

/* Set this to one to use a disk based file ROMDISK.DAT. This is
   needed to generate the rom disk image using mkrom.
   Set it to zero to use a true rom disk.
*/
#define USE_FILEDISK 0

#if (USE_ROMDISK)
#if (USE_FILEDISK)
#include <fcntl.h>
#endif

/* BOOLEAN romdisk_open(driveno)
*
*   Initialize the ramdisk.
*
*   This should be portable
*
*/

/* This routine converts a block offset to a memory pointer to the 512 bytes
   that contain the block */

#if (USE_FILEDISK)
static int fd = -1;
byte filedisk_data[512];

/* BOOLEAN pc_fd_format(driveno, nblocks)
*
*   Opens a disk file and fills it with nblocks blocks of zeroes.
*   performs the equivalent of a low level format on a floppy or
*   hard disk.
*
*
*/

BOOLEAN romdisk_format(word driveno,word nblock)          /*__fn__*/
{
word i;

    fd = open("ROMDISK.DAT",O_RDWR|O_BINARY|O_CREAT|O_TRUNC, S_IREAD | S_IWRITE);
    if (fd <= 0)
    {
        return(FALSE);
    }
    for (i = 0; i < 512; i++) filedisk_data[i] = 0;
    printf("\n");

    i = 0;
    for (i = 0; i < nblock; i++)
    {
        printf("Formatting %10.10d of %10.10d \r", i, nblock);

        if (write(fd,filedisk_data,512) != 512)
        {
            close(fd);
            fd = -1;
            return(FALSE);
        }
    }
    printf("\r                                                     ");
    printf("\n");

    close(fd);
    fd = -1;
    /* Re open */
    romdisk_open(0);
    return(TRUE);
}

#else

/* Include the rom disk data */
#include "romdisk.h"
/* extern byte KS_FAR romdisk_data[];
*/

byte KS_FAR *romdisk_block(word driveno, word block)                                       /*__fn__*/
{
word byte_number;

    /* Get the page number */
    byte_number = (word) (block * 512);
    return((byte KS_FAR *)&romdisk_data[byte_number]);
}
#endif

void romdisk_close(word driveno)                                       /*__fn__*/
{
#if (USE_FILEDISK)
    close(fd);
#endif
}


BOOLEAN romdisk_open(word driveno)                                       /*__fn__*/
{
#if (USE_FILEDISK)
    fd = open("ROMDISK.DAT",O_RDWR|O_BINARY, 0);
    if (fd < 0)
    {
        return(FALSE);
    }
#endif
    return(TRUE);
}

/* BOOLEAN romdisk_io(BLOCKT block, void *buffer, word count, BOOLEAN reading)
*
*   Perform io from the romdisk.
*
*   If the reading flag is true copy data from the romdisk (read).
*
*
*/

BOOLEAN romdisk_io(word driveno, dword block, void KS_FAR *buffer, word count, BOOLEAN reading) /*__fn__*/
{
    byte KS_FAR *p;
    int i;
    byte KS_FAR *pbuffer;

    pbuffer = (byte KS_FAR *)buffer;

    while (count)
    {
#if (USE_FILEDISK)
        lseek(fd, (long)(block*512), SEEK_SET);
        if (reading)
        {
            if (read(fd,filedisk_data,512) != 512)
                return(FALSE);

            for (i = 0; i < 512; i++)
                *pbuffer++ = filedisk_data[i];
        }
        else
        {
            for (i = 0; i < 512; i++)
                filedisk_data[i] = *pbuffer++;
            if (write(fd,filedisk_data,512) != 512)
                return(FALSE);
        }
#else
        if (!reading)
            return(FALSE);
        p = romdisk_block(driveno, block);
        if (!p)
            return(FALSE);
        for (i = 0; i < 512; i++)
            *pbuffer++ = *p++;
#endif
        count--;
        block++;
    }
    return(TRUE);
}

#endif

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
