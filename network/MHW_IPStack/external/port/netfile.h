/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : port
**
**  COMPOSANT    : netfile.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: netfile.h,v 1.9 2005/03/30 08:45:21 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 08 Mars 2005 (11:57) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifndef _SOFILE_H_
#define _SOFILE_H_

#include <mhwsys/uio.h>
#include <mhwsys/select.h>

#define MHW_MAXFILES _MHW_MAXFILES /* valeur du nombre max des fichiers (sockets & devices) à ouvrir*/
#define DEFAULT_MAXSOCKETS 32
/* need uio struct definition */
struct net_file {
  char * f_data;     /* vnode or socket */
  short	  f_type;	  /* descriptor type */
  unsigned int	  f_flag;     /* see fcntl.h */
  int	  f_count;	  /* reference count */
  int     f_desc;     /* file descriptor */
  struct net_fileops {
	int	(*fo_read) (struct net_file *fp, struct net_uio *uio, int flags);
	int	(*fo_write)(struct net_file *fp, struct net_uio *uio, int flags);
	int	(*fo_ioctl)(struct net_file *fp, unsigned long com, char * data);
	int (*fo_poll)(struct net_file*, int, struct net_ucred*, unsigned long);
	int	(*fo_close)(struct net_file *fp);
  }*f_ops;
};

struct net_filedesc {
  struct  net_file **fd_ofiles; /* file structures for open files */
  int            fd_nfiles; /* number of open files allocated */
};

/**
 * drapeaux pour manipulations des fichiers
 */
/* open-only flags */
#define	MHW_O_RDONLY	0x0000		/* open for reading only */
#define	MHW_O_WRONLY	0x0001		/* open for writing only */
#define	MHW_O_RDWR		0x0002		/* open for reading and writing */
#define	MHW_O_ACCMODE	0x0003		/* mask for above modes */
#define	MHW_O_APPEND	0x0008		/* set append mode */
#define	MHW_O_CREAT		0x0200		/* create if nonexistent */

#define MHW_FREAD           MHW_O_RDONLY
#define MHW_FWRITE          MHW_O_WRONLY
#define MHW_O_NONBLOCK  0x0004          /* no delay */
#define MHW_FNONBLOCK   MHW_O_NONBLOCK      /* kernel */
#define MHW_O_ASYNC     0x0040          /* signal pgrp when data ready */
#define MHW_FASYNC      MHW_O_ASYNC         /* kernel/compat */

/**
 * type de fichier: 
 */
#define MHW_DTYPE_SOCKET 2 /* communications endpoint */
#define MHW_DTYPE_DEVICE 1 /* network device : serial line, ethernet, ... */

/* initialisation de la partie file système network : table des descripteur, ... */
int  sofileInit (int max_sockets,  int max_dev);
void sofileClean (void);

/* allocate a file decriptor Create a new open file structure and allocate a file decriptor.*/
int            net_falloc(struct net_file **resultfp, int *resultfd);
int            net_fdrop(struct net_file *fp);
struct socket* getObject (int desc);
struct net_file*   getFile   (int desc);

#define net_fhold(f) (f->f_count++)

/**
 * FILE
 */
struct net_file* open_file(char* name, const char* mode);
int          close_file (struct net_file* f);

/**
 * read / write
 */
int NetRead(int fd, char * buf, unsigned int nbyte, int flags);
int NetWrite(int fd, char* buf, unsigned int nbyte, int flags);

int mhw_ioctl(int fd, unsigned long com, char *data);
int mhw_close (int fd);
int mhw_open (const char* name, int flags);

#endif /*_SOFILE_H_*/



