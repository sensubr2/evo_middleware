/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Defines the version string global

\*****************************************************************************/

#ifndef MS_VERSION_H
#define MS_VERSION_H


/*****************************************************************************\
  \Definitions MajorV.Projectcode.MinorV.RelV
\*****************************************************************************/

/* Version string which is defined by version.c */
extern char *MS_VersionString;

/* Helper macros to convert values to strings */
#define MS_VERSION__STR2(x) #x
#define MS_VERSION__STR1(x) MS_VERSION__STR2(x)

#ifdef MS_GIT_COMMIT_HASH
#define MS_GIT_COMMIT_HASH_STR MS_VERSION__STR1(MS_GIT_COMMIT_HASH)
#else 
#define MS_GIT_COMMIT_HASH_STR "git commit unknown"
#endif 

#ifdef MS_GIT_SHORT_COMMIT_HASH
#define MS_GIT_SHORT_COMMIT_HASH_STR MS_VERSION__STR1(MS_GIT_SHORT_COMMIT_HASH)
#else 
#define  MS_GIT_SHORT_COMMIT_HASH_STR "git commit unknown"
#endif 

#define MAX_GIT_VERSION_STRING_LENGTH 64 /* 40 characters for git commit hash plus buffer */

#endif /* MS_VERSION_H */

