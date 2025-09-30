/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : pppd
**
**  COMPOSANT    : env.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: env.c,v 1.3 2006/04/26 11:54:17 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 12 Avril 2006 (11:02) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>

void script_setenv (char *, char *);	/* set script env var */
void script_unsetenv (char *);		/* unset script env var */

char **script_env;		/* Environment variable values for scripts */
int s_env_nalloc;		/* # words avail at script_env */
/*
 * PEERNAME
 * IPLOCAL
 * IPREMOTE
 */

void init_env () {
  script_env = NET_NULL;
}
/*
 * script_setenv - set an environment variable value to be used
 * for scripts that we run (e.g. ip-up, auth-up, etc.)
 */
void script_setenv(char *var, char *value) {
  int vl = net_strlen(var);
  int i;
  char *p, *newstring;

  newstring = (char *) NetMalloc(vl + net_strlen(value) + 2, 0);
  if (newstring == 0)
	return;
  net_strcpy(newstring, var);
  newstring[vl] = '=';
  net_strcpy(newstring+vl+1, value);

  /* check if this variable is already set */
  if (script_env != 0) {
	for (i = 0; (p = script_env[i]) != 0; ++i) {
	  if (net_strncmp(p, var, vl) == 0 && p[vl] == '=') {
		NetFree(p);
		script_env[i] = newstring;
		return;
	  }
	}
  } else {
	i = 0;
	script_env = (char **) NetMalloc(16 * sizeof(char *), 0);
	if (script_env == 0)
	  return;
	s_env_nalloc = 16;
  }

  /* reallocate script_env with more space if needed */
  if (i + 1 >= s_env_nalloc) {
	int new_n = i + 17;
	char **newenv = (char **) NetRealloc((void *)script_env, new_n * sizeof(char *));
	if (newenv == 0)
	  return;
	script_env = newenv;
	s_env_nalloc = new_n;
  }

  script_env[i] = newstring;
  script_env[i+1] = 0;
}

/*
 * script_unsetenv - remove a variable from the environment for scripts.
 */
void script_unsetenv(char *var) {
  int i, vl = net_strlen(var);
  char *p;

  if (script_env == 0)
	return;
  for (i = 0; (p = script_env[i]) != 0; ++i) {
	if (net_strncmp(p, var, vl) == 0 && p[vl] == '=') {
	  NetFree(p);
	  while ((script_env[i] = script_env[i+1]) != 0)
		++i;
	  break;
	}
  }
}
