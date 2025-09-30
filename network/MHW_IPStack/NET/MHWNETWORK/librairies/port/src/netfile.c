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
**  COMPOSANT    : netfile.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: netfile.c,v 1.17 2006/12/14 17:02:26 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 14 Decembre 2006 (17:58) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#if !defined (WIN32)

#include <port/types.h>
#include <mhwsys/uio.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/MhwNetMemory.h>
#include <mhwsys/filio.h>
#include <port/MhwMath.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <port/rt_api.h>
#include <util/util.h>

extern struct net_fileops  badfileops;
/* tableau contenant les adresses de tous les fichiers ouverts */
struct net_file            *_ofile [MHW_MAXFILES] = {(struct net_file*)-1,};
static struct net_filedesc fdp_table = {_ofile, 0};  /* table des descripteur des fichiers (sockets) */
struct net_filedesc        *fdp = &fdp_table;
int                    maxfiles = MHW_MAXFILES;           /* kernel limit on number of open files */
int	maxsockets;
int maxdevices;
unsigned int file_lock = -1;
int sofile_init_done = 0;
/**
 * local methods
 */
static void net_fdfree  (int desc);
static int  net_fdalloc (void);
static void net_ffree(register struct net_file *fp);

void sofileClean () {
  int i;
  if (!sofile_init_done)
	return;
  for (i = 0; i < MHW_MAXFILES; i++)
	_ofile [i] = (struct net_file*)-1; /* free descriptor */

  if (file_lock != -1 && file_lock != NET_NULL) { 
	net_mutex_destroy (file_lock);
	file_lock = -1;
  }
  file_lock = -1; /* au cas ou il est NET_NULL */
  sofile_init_done = 0;
}

/**
 * socket file initialisation
 */
int sofileInit (int max_sock,  int max_dev) {
  int i;

  if (sofile_init_done) {
	MhwTraces (1, "\nfile system already done\n");
	return -1;
  }

  /* MHW_MAXFILES : C'est le nombre max des descripteurs de fichier.
   * Est ce que le nombre de sockets (fichier) doit être patchable ou fixe à la compilation ?
   * Il est plus sûr de dimentionner le system dès le départ. 
   * et allouer la table des descriteurs des sockets dans la memoire static du contexte 
   * d'execution du noyau réseau.
   * Dans la première version, le nombre max de socket est fixé 
   * en static à la compilation : -DMHW_MAXFILES=XX
   *
   * Si le nombre max des descripteurs de fichier n'est pas strictement superieur au nombre par 
   * defautl des socket une exception est levée.
   * 
   * L'utilisateur (celui qui lance le démarage de la stack) peut renseigner le nombre max 
   * de socket et le nombre max des devices réseaux souhaités.
   *
   * les contraintes sont : 
   *        1) nombre_max_socket + nombre_max_devices <= nombre_max_file
   *        2) le nombre max de fichiers (socket et réseau)ne peut pas dépasser MHW_MAXFILES
   *
   * en fonction de ces contraintes, les arguments de cette fonction peuvent être modifiés
   */
  /*
   * le nombre max de socket & de réseaux physiques supportées
   */
  if (MHW_MAXFILES <= DEFAULT_MAXSOCKETS)
	net_panic ("\nproblème de dimensionnement concernat le nombre maximum des descripteurs de fichier\n");

  maxfiles = MHW_MAXFILES;
  if (max_sock > 0 && max_sock < maxfiles)
	maxsockets = max_sock;
  else
	maxsockets = DEFAULT_MAXSOCKETS;
  maxdevices = min (max_dev, maxfiles - maxsockets);

  /*
   * init file descriptor system
   */
  fdp_table.fd_ofiles = _ofile;
  fdp_table.fd_nfiles = 0; /* actual number of open files */
  fdp = &fdp_table;

  for (i = 0; i < maxfiles; i++)
	_ofile [i] = (struct net_file*)-1; /* free descriptor */
  file_lock = net_mutex_create ();
  if (file_lock == 0) {
	MhwTraces (1, "\nfile lock creation failed \n");
	file_lock = -1;
	return -1;
  }
  sofile_init_done = 1;
  return 0;
}

/**
 * return l'objet pointé par le fichier dont le descriptor est passé en argument.
 * IN Param : file descriptor (socket ou device réseau).
 * OUT Param : l'adresse de la structure de :
 *             la socket(DTYPE_SOCKET) 
 *             ou du driver réseau (DTYPE_DEVICE)
 */
struct socket* getObject(int desc) {
  if (desc >= 0 && desc < maxfiles) { /*descriptor must be positif */
	struct net_file* f = fdp->fd_ofiles [desc];
	if ((f != (struct net_file*)-1) && (f->f_desc == desc))
		return (struct socket*)f->f_data;
  }
  return NET_NULL;
}

/**
 * return the file structure adresse associated to this socket.
 * IN Param : socket descriptor (file descriptor)
 * OUT Param : file structure address
 */
struct net_file* getFile (int desc) {
	if (desc >= 0 && desc < maxfiles) {
	  struct net_file* f = fdp->fd_ofiles [desc];
	  if ((f != (struct net_file*)-1) && (f->f_desc == desc))
		return f;
	}
	return NET_NULL;
}

/*
 * Create a new open file structure and allocate
 * a file decriptor.
 * must be an atomic operation.
 */
int net_falloc(struct net_file **resultfp, int *resultfd) {
	register struct net_file *fp;
	int i;

	if (fdp->fd_nfiles >= maxfiles) {
		MhwTraces (2, "file's table is full");
		return (NET_ENFILE);
	}
	/*
	 * Allocate a new file structure.
	 */
 	MALLOC(fp, struct net_file *, sizeof(struct net_file)/*  , M_FILE*/, M_WAITOK);
	if (fp == NET_NULL)
	  return NET_ENOMEM;
#ifdef NET_DEBUG
	net_bzero(fp, sizeof(struct net_file));
#endif
	/*
	 * allocate a new file descriptor
	 */
	if ((i = net_fdalloc()) < 0) {
		FREE(fp/*, M_FILE*/);
		return (i);
	}

	fp->f_count = 1;
	fp->f_desc  = i; /* file descriptor*/
	fp->f_ops   = &badfileops;
	fp->f_data = NET_NULL;
	fp->f_flag = 0;
	fp->f_type = -1;

	fdp->fd_ofiles[i] = fp;
	if (resultfp)
		*resultfp = fp;
	if (resultfd)
		*resultfd = i;
	return (0);
}

/*
 * Free a file descriptor.
 */
void net_ffree(register struct net_file *fp) {
  if ((fp == NET_NULL) || (fp->f_desc == -1) || (fp->f_count < 0)) {
	if (fp == NET_NULL)
	  MhwTraces (1, "net_ffree : file reference == NET_NULL !\n");
	else
	  MhwTraces (1, "net_ffree : bad file (desc:%d / ref count:%d)\n", fp->f_desc, fp->f_count);
	return;
  }

/*   MhwTraces (1, "### net_ffree <desc=%d / count=%d> ###\n", fp->f_desc, fp->f_count); */
  if (fp->f_count == 0) {
	if (fdp->fd_ofiles [fp->f_desc] == (void*)-1 || fdp->fd_ofiles [fp->f_desc] == NET_NULL)
	  fdp->fd_ofiles [fp->f_desc] = fp; /*!!!*/
	net_fdfree(fp->f_desc);
	FREE (fp/*  , M_FILE */);
  } else {
	fp->f_count--; /* decrease file reference count */
	if (fp->f_count < 0)
	  net_panic ("net_ffree: invalid file reference count\n");
	MhwTraces (0, "\n\n### net_ffree: file reference count not equal to 0 !###\n### this file is still used by another thread !!!###\n\n");
	return;
  }
}

/*
 * Allocate a file descriptor for the system (should be for thread or for process).
 */
int net_fdalloc() {
	int i, result = NET_ENFILE;
	struct net_file** o_file;

	if (file_lock == -1) {
	  MhwTraces (1, "net_fdalloc : the net file system is not yet initialized\n");
	  return -1;
	}
	/*
	 * Search for a free descriptor.
	 * return (-1) if fails
	 */
	net_mutex_lock (file_lock);
	o_file = fdp->fd_ofiles;
	for (i = 0; i < maxfiles; i++) {
	  if (o_file [i] == (struct net_file*)-1) { /* free descripteur */
		o_file [i] = (struct net_file*)0xAAAAAAAA; /* pour reserver ce descripteur !! on ne sait jamais (prehenption !!)*/
		fdp->fd_nfiles++;  /* increase number of open files */
		result = i;
		break;
	  }
	}
	net_mutex_unlock (file_lock);
/* 	MhwTraces (1, "### net_fdalloc <ret=%d> ###\n", result); */
	return result;
}

/*
 * Release a filedesc structure.
 * must be an atomic operation.
 */
void net_fdfree(int desc) {
/*   MhwTraces (1, "### net_fdfree : desc=%d ###\n", desc); */
  if ((desc < 0) && (desc >= maxfiles)) {
	MhwTraces (1, "net_fdfree: BAD file descriptor");
	return;
  }
  if (fdp->fd_ofiles [desc] == (void*)-1 || fdp->fd_ofiles [desc] == NET_NULL) {
	MhwTraces (1, "net_fdfree: file do not exist <desc:%d>\n", desc);
	return;
  }
  net_mutex_lock (file_lock);
  fdp->fd_nfiles--;  /* decrease number of open files */	
  (fdp->fd_ofiles [desc])->f_desc = -1;
  (fdp->fd_ofiles [desc])->f_ops  = &badfileops;
  (fdp->fd_ofiles [desc])->f_data = (char *)-1;
  fdp->fd_ofiles [desc] = (struct net_file*)-1;
  net_mutex_unlock (file_lock);
  return;
}

int net_fdrop(struct net_file *fp) {
	int error;

	int s = splnet ();

	if (fp == NET_NULL) {
	  MhwTraces (1, "net_fdrop: BAD file descriptor");
	  splx (s);
	  return (NET_EBADF);
	}

	if (fp->f_count <= 0) {
		MhwTraces (0, "net_fdrop: reference count <= 0 / maybe the socket is already closed <desc=%d>", fp->f_desc);
		splx (s);
		return (NET_EBADF);
	}

	if (--fp->f_count > 0) {
	  splx (s);
	  return (0);
	}

	if (fp->f_ops != &badfileops)
		error = (*fp->f_ops->fo_close) (fp);
	else
		error = 0;

	net_ffree(fp);
	splx (s);
	return (error);
}

#ifndef NO_AUTH_FILES
/**
 * dans le cas ou le démon pppd veut utiliser des fichiers pour lire/ecrir les infos de config et d'authentification
 * a partir/dans de fichiers, il faut mapper les deux méthodes suivantes sur le open du File System
 */
struct net_file* open_file(char* name, const char* mode) {
  net_panic ("open file !!!");
  return NET_NULL;
}

int   close_file (struct net_file* f) {
  net_panic ("close file !!!");
  return -1;
}
#endif

int mhw_close (int fd) {
  int error = -1;
  register struct net_file *fp;

  int s = splnet ();

/*    MhwTraces (1, "#NDS.FR# mhw_close : desc = %d\n", fd); */
  if (fd < 0) {
	MhwTraces (1, "BAD file descriptor (>0)\n");
	splx (s);
	return (NET_EBADF);
  }
  if ((fp = getFile (fd)) == NET_NULL) {
	splx (s);
	return (NET_EBADF);
  }
  error = (*fp->f_ops->fo_close)(fp);

  fp->f_ops = &badfileops;
  fp->f_count--; /* decrease file reference count */
  net_ffree (fp);

  splx (s);

  return (error);
}


/*
 * Ioctl Call
 */
int mhw_ioctl(int fd, unsigned long com, char * data) {
	register struct net_file *fp;
	register int error;
	int tmp = 0;

	if ((fd < 0) || (fp = getFile (fd)) == NET_NULL)
		return (NET_EBADF);

	if ((fp->f_flag & (MHW_FREAD | MHW_FWRITE)) == 0)
		return (NET_EBADF);

	switch (com) {

	case MHW_FIONBIO:
	  if ((tmp = *(int *)data) != 0)
			fp->f_flag |= MHW_FNONBLOCK;
		else
			fp->f_flag &= ~MHW_FNONBLOCK;
		error = (*fp->f_ops->fo_ioctl)(fp, MHW_FIONBIO, (char *)&tmp/*  , p */);
		break;

	case MHW_FIOASYNC:
	  if ((tmp = *(int *)data) != 0)
			fp->f_flag |= MHW_FASYNC;
		else
			fp->f_flag &= ~MHW_FASYNC;
		error = (*fp->f_ops->fo_ioctl)(fp, MHW_FIOASYNC, (char *)&tmp/*  , p */);
		break;

	default:
		error = (*fp->f_ops->fo_ioctl)(fp, com, data/*  , p */);
		break;
	}
	return (error);
}

extern struct	net_fileops deviceops;
extern struct MhwSerialDev*  dev_open (const char *name);

/**
 * specifique pour les devices de com
 */
int mhw_open (const char* name, int flags) {
  struct MhwSerialDev  *dev;
  struct net_file *fp;
  int         fd, error = -1;

/*   MhwTraces (1, "port.netfile.mhw_open : opening the device <%s> with %x flags\n", name, flags); */

	error = net_falloc(&fp, &fd);
	if (error)
		return (error);
	net_fhold(fp);

/* 	MhwTraces (1, "port.netfile.mhw_open : \"dev_open\" method call (specific open method for <%s> device)\n", name); */
	dev = dev_open (name);
	if (dev == NET_NULL) {
		if (getFile(fd) == fp) {
			fdp->fd_ofiles [fd] = NET_NULL;
			net_fdrop(fp);
		}
		error = -1;
	} else {
		fp->f_data = (char *)dev;
		fp->f_flag = MHW_FREAD | MHW_FWRITE;
		fp->f_ops = &deviceops;
		fp->f_type = MHW_DTYPE_DEVICE;

		error = fd;
	}
	net_fdrop(fp);
	return (error);
}

#endif /* WIN32 */
