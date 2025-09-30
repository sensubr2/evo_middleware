/*
  THIS FILE HAS BEEN MODIFIED OR ADDED BY STMicroelectronics, Inc. 1999-2003
*/

/* This is file UIO.H */
/*
** Copyright (C) 1991 DJ Delorie
**
** This file is distributed under the terms listed in the document
** "copying.dj".
** A copy of "copying.dj" should accompany this file; if not, a copy
** should be available from where this file was obtained.  This file
** may not be distributed without a verbatim copy of "copying.dj".
**
** This file is distributed WITHOUT ANY WARRANTY; without even the implied
** warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
*/

#ifndef _SYS_UIO_H_
#define _SYS_UIO_H_

#ifdef __cplusplus
extern "C" {
#endif

struct iovec {
  void *iov_base;
  unsigned long iov_len;
};


/* 
 * Read data from file descriptor FD, and put the result in the
 * buffers described by VECTOR, which is a vector of COUNT `struct iovec's.
 * The buffers are filled in the order specified.
 * Operates just like `read' (see <unistd.h>) except that data are
 * put in VECTOR instead of a contiguous buffer.  
 */
extern ssize_t __readv(int fd, struct iovec * vector, int count);
/* 
 * Write data pointed by the buffers described by VECTOR, which
 * is a vector of COUNT `struct iovec's, to file descriptor FD.
 * The data is written in the order specified.
 * Operates just like `write' (see <unistd.h>) except that the data
 * are taken from VECTOR instead of a contiguous buffer.  
 */
extern ssize_t __writev(int fd, struct iovec * vector, int count);

#ifdef __cplusplus
}
#endif

#endif
