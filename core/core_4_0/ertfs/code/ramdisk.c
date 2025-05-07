/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren , 1993
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* ramdisk.c - Ram disk device driver.

Summary

 Description
    Provides a configurable ram and pcmcia SRAM drive capability.

    To use this utility you must provide two constants.

    The constants are:

    NUM_RAMDISK_PAGES - Number of pages of memory to allocate
    RAMDISK_PAGE_SIZE - Page size in 512 bytes blocks. On INTEL this may not
                        exceed 128.

    THESE CONSTANTS ARE DEFINED IN PCCONF.H

    If USE_PCMCIA_SRAM in pcconf.h is defined a pcmcia SRAM driver is
    include. This driver is in the second half of this file. The
    SRAM driver is simple, it does not attempt to detect the card size and it
    assumes that the data blocks on the card start at location 512 in common
    memory.

    Change the constant SRAM_CARD_SIZE in this file to use a different
    size ram card.

*/

#ifdef FAT_SUPPORT

#include <mwpcdisk.h>
#include <stdio.h>

#if (USE_RAMDISK)

BLOCK_ALLOC KS_FAR ram_disk_pages[N_RAMDISK_UNITS][NUM_RAMDISK_PAGES][RAMDISK_PAGE_SIZE];

/* BOOLEAN ramdisk_open(driveno)
*
*   Initialize the ramdisk.
*
*   This should be portable
*
*/

#if (!USE_HOSTDISK)
/* Return the size of the ramdisk in blocks */
word ramdisk_size(word driveno)
{
    return((word) (RAMDISK_PAGE_SIZE * NUM_RAMDISK_PAGES));
}

BOOLEAN ramdisk_open(word driveno)                                       /*__fn__*/
{
    byte KS_FAR *p;
    dword block;
    int i;
    byte KS_FAR *pbuffer;

    for (block = 0; block < (NUM_RAMDISK_PAGES * RAMDISK_PAGE_SIZE); block++)
    {
        p = ramdisk_block(driveno, block);
        for (i = 0 ; i < 512; i++)
            *p++ = 0;
    }
    return(TRUE);
}

/* This routine converts a block offset to a memory pointer to the 512 bytes
   that contain the block */


byte KS_FAR *ramdisk_block(word driveno, word block)                                       /*__fn__*/
{
int page_number;
int block_number;
dword ltemp;

    /* Get the page number */
    ltemp = block / RAMDISK_PAGE_SIZE;
    page_number = (word) ltemp;
    /* Check. This shouldn't happen */
    if (page_number >= NUM_RAMDISK_PAGES)
        return(0);
    /* Get the offset */
    block_number = block % RAMDISK_PAGE_SIZE;
    return((byte KS_FAR *) &ram_disk_pages[driveno][page_number][block_number].core[0]);
}

/* BOOLEAN ramdisk_io(BLOCKT block, void *buffer, word count, BOOLEAN reading)
*
*   Perform io to and from the ramdisk.
*
*   If the reading flag is true copy data from the ramdisk (read).
*   else copy to the ramdisk. (write). called by pc_gblock and pc_pblock
*
*   This routine is called by pc_rdblock.
*
*/
BOOLEAN ramdisk_io(word driveno, dword block, void KS_FAR *buffer, word count, BOOLEAN reading) /*__fn__*/
{
    byte KS_FAR *p;
    dword ltemp;
    int i;
    byte KS_FAR *pbuffer;


    pbuffer = (byte KS_FAR *)buffer;

    while (count)
    {
        p = ramdisk_block(driveno, block);

        if (!p)
            return(FALSE);

        if (reading)
        {
            for (i = 0; i < 512; i++)
                *pbuffer++ = *p++;
        }
        else
        {
            for (i = 0; i < 512; i++)
                *p++ = *pbuffer++;
        }
        count--;
        block++;
    }
    return(TRUE);
}
#endif /* USE_HOSTDISK */

#endif


// ===================================

#if (USE_PCMCIA_SRAM)

PFBYTE  pd67xx_map_cis(int socket , dword offset);


/* Set up for a 256K rm disk pcmcia card */
#define SRAM_CARD_SIZE 512


/* BOOLEAN ramdisk_open(driveno)
*
*   Initialize the ramdisk.
*
*   This should be portable
*
*/



/* Return the size of the ramdisk in blocks */
word sram_size(word driveno)
{
    return(SRAM_CARD_SIZE);
}

/* This routine converts a block offset to a memory pointer to the 512 bytes
   that contain the block */
PFBYTE  pd67xx_map_sram(int socket , dword offset);

byte KS_FAR *sram_block(word driveno, word block)                                       /*__fn__*/
{
byte KS_FAR *p;
dword offset;

    offset = block;
    offset <<= 8;   /* Map cis multiplies the address by 2 so here we
                       multiply # blocks by 256 intead of 512 to get the
                       byte offset */
    offset += 256;  /* The SRAM starts at 512 */
    p = pd67xx_map_sram(drno_to_socket(driveno) , offset);
    return(p);
}

BOOLEAN sram_open(word driveno)                                       /*__fn__*/
{
//    byte KS_FAR *p;
//    dword block;
//    int i;
//    byte KS_FAR *pbuffer;

//  for (block = 0; block < (NUM_RAMDISK_PAGES * RAMDISK_PAGE_SIZE); block++)

//  {
//      p = ramdisk_block(driveno, block);
//      for (i = 0 ; i < 512; i++)
//          *p++ = 0;
//  }
    return(TRUE);
}
/* BOOLEAN sram_io(BLOCKT block, void *buffer, word count, BOOLEAN reading)
*
*   Perform io to and from the ramdisk.
*
*   If the reading flag is true copy data from the ramdisk (read).
*   else copy to the ramdisk. (write). called by pc_gblock and pc_pblock
*
*   This routine is called by pc_rdblock.
*
*/
BOOLEAN sram_io(word driveno, dword block, void KS_FAR *buffer, word count, BOOLEAN reading) /*__fn__*/
{
    byte KS_FAR *p;
    dword ltemp;
    int i;
    byte KS_FAR *pbuffer;


    pbuffer = (byte KS_FAR *)buffer;

    while (count)
    {
        p = sram_block(driveno, block);

        if (!p)
            return(FALSE);

        if (reading)
        {
            for (i = 0; i < 512; i++)
                *pbuffer++ = *p++;
        }
        else
        {
            for (i = 0; i < 512; i++)
            {
                *p++ = *pbuffer++;
            }
        }
        count--;
        block++;
    }
    return(TRUE);
}
#endif // (USE_PCMCIA_SRAM)

#if (USE_HOSTDISK)

/* filedisk - Device driver that uses a DOS file as a virtual disk.

 Description
    Provides a "virtual volume" that resides in a (host) DOS file. This
    volumecan be used to prototype applications. It can also be used to build
    the image of a rom disk which can then be accessed through the
    rom disk driver. (see mkrom.c)

    To enable this driver set USE_HOSTDISK to 1 in pcconf.h
*/
#include <stdio.h>
#include <io.h>
#include <fcntl.h>
#include <sys\types.h>
#include <stdlib.h>

int fd_fd = -1;     /* file disk file descriptor */

extern word host_disk_size;
word ramdisk_size(word driveno)
{
    return(host_disk_size);
}
/*
*
*   Open the filedisk.
*
*
*/

BOOLEAN ramdisk_open(word driveno)                                       /*__fn__*/
{
    /* We don't use drive no. You could have multiple drives if wanted */
    driveno = driveno;

    /* If the file disk is not opened do it now */
    if (fd_fd < 0)
    {
        fd_fd = open("FILEDISK.DAT",O_RDWR|O_BINARY|O_CREAT, S_IREAD | S_IWRITE);
        if (fd_fd < 0)
        {
            fd_fd = -1;
            return(FALSE);
        }
    }
    return(TRUE);
}

/*
*
*   Perform io to and from the filedisk.
*
*   If the reading flag is true copy data from the filedisk (read).
*   else copy to the filedisk. (write).
*
*/

BOOLEAN ramdisk_io(word driveno, dword block, void KS_FAR *buffer, word count, BOOLEAN reading) /*__fn__*/
{
    byte KS_FAR *p;
    long ltemp;
    int nbytes;
    int dup_fd;
    int already_retried = 0;


retry:
    //printf ("hello from sram_io \n");

   /* We don't use drive no. You could have multiple drives if wanted */
   driveno = driveno;

    ltemp = (block * 512);
// TONY - This should extend the file if needed. Otherwise we need to add
// code.
    if (lseek(fd_fd, ltemp, SEEK_SET) != ltemp)
    {
        printf ("lseek failed.\n");
        return(FALSE);
    }

    nbytes = (word) (count * 512);
    if (reading)
    {
        if (read(fd_fd,buffer,nbytes) != nbytes)
        {
            ltemp = ((block + count + 1) * 512);
            if (lseek(fd_fd, ltemp, SEEK_SET) != ltemp)
            {
                printf ("lseek failed.\n");
                return(FALSE);
            }

        if (write(fd_fd,"\0",1) != 1)
            {
                printf ("write failed.\n");
                return(FALSE);
            }

            if (already_retried)
            {
                printf ("read failed.\n");
                return(FALSE);
            }

            already_retried = 1;
            goto retry;
        }
    }
    else
    {
        if (write(fd_fd,buffer,nbytes) != nbytes)
        {
            printf ("write failed.\n");
            return(FALSE);
        }
// TONY - Need to make sure this works
        /* Flush the file after each write */
        dup_fd = dup(fd_fd);
        if (dup_fd > 0)
            close(dup_fd);
    }
    return(TRUE);
}

#endif  // USE_HOSTDISK

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
