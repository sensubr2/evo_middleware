/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y         C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details:	Version file
===========================================================================
VSS file:    $Workfile: ctlg_version.h $    $Revision: 241 $
VSS last change:    $Author: mfriedli $    $Date: 24/12/07 17:42 $    $Modtime: 24/12/07 17:42 $

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/* version string definitions */
/* After XCATALOG is implemented over SQLITE, we have 2 implementations for many things like properties, sort, filters, 
	search functions, get and set functions etc. The SQLite implementation is in files that have the file name _msdb.c.
	For example the functions in ctlg.c are also implemented in ctlg_msdb.c. When a change is made in ctlg.c it may have to be made in
	ctlg_msdb.c as well. If, for some reason only the ctlg.c was changed and ctlg_msdb.c was not changed then this version need not be incremented.
	So the version string below indicates the xcatalog version upto which SQLITE implementation is complete.
 */
#define XCATALOG_VERSION "2.4.69zzy"
