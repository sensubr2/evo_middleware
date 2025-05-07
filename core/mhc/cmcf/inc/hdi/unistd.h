#ifndef _UNISTD_H
#define _UNISTD_H

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "stdint.h"
#include "stdbool.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "rtc.h"

#define CURRENTLY_NOT_SUPPORTED                (0xFF)
#define TICKS_PER_SECOND                       (100U)
#define MSEC_PER_TICK                          (RTC_TIMER_UNITS_MS)
#define CONVERT_USEC_TO_TICKS(usec)            ((usec)/(1000 * MSEC_PER_TICK))

/*===========================================================================*/
/**
 * \brief  Make the task sleep for time_in_sec seconds
 *
 * \param[in] time_in_sec.
 * \return Zero if the requested time has elapsed,
 *         or the number of seconds left to sleep.
 *
 */
/*===========================================================================*/
unsigned int sleep(unsigned int time_in_sec);


/*===========================================================================*/
/**
 * \brief  Make the task sleep for useconds micro seconds
 *
 * \param[in] useconds.
 * \return 0 on success, -1 on error.
 */
/*===========================================================================*/
int usleep(unsigned int useconds);

#ifdef SUPPORT_POSIX
/*===========================================================================*/
/**
 * \brief     convert a pathname into a file descriptor
 *
 *
 * \param[in] pathname.
 * \param[in] flags one of O_RDONLY, O_WRONLY or O_RDWR.
 * \return    the new file descriptor, or -1 if an error occurred
 */
/*===========================================================================*/
int  open(const char *pathname, int flags);

/*===========================================================================*/
/**
 * \brief     closes a file descriptor
 *
 *
 * \param[in] fd.
 * \return    returns zero on success, or -1 if an error occurred
 */
/*===========================================================================*/
int close(int fd);


/*===========================================================================*/
/**
 * \brief      repositions the offset of the file descriptor fd
 *             to the argument offset according to the directive whence
 *
 *
 * \param[in] fd.
 * \param[in] offset.
 * \param[in] whence - SEEK_SET The offset is set to offset bytes.
 *                     SEEK_CUR The offset is set to its current location plus offset bytes.
 *                     SEEK_END The offset is set to the size of the file plus offset bytes.
 * \return    the resulting offset location as measured in bytes from
 *            the beginning of the file.
 *            Otherwise, a value of -1 is returned.
 */
/*===========================================================================*/
unsigned int lseek (int fd, unsigned int offset, int whence);

/*===========================================================================*/
/**
 * \brief    attempts to read up to count bytes from file descriptor fd
 *           into the buffer starting at buf.
 *
 * \param[in] fd.
 * \param[in] buf.
 * \param[in] count
 *
 * \return On success, the number of bytes read is returned
 *        (zero indicates end of file),
 *         and the file position is advanced by this number.
 */
/*===========================================================================*/
unsigned int read(int fd, void *buf, unsigned int count);

/*===========================================================================*/
/**
 * \brief    attempts to write count bytes to file descriptor fd
 *           from the buffer buf.
 *
 * \param[in] fd.
 * \param[in] buf.
 * \param[in] count
 *
 * \return  zero, On success
 */
/*===========================================================================*/
unsigned int write(int fd, const void *buf, unsigned int count);
#endif /* SUPPORT_POSIX */

#endif /* _UNISTD_H */

