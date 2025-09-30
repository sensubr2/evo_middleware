/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : test
**
**  COMPOSANT    : tools_tst.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: tools_tst.c,v 1.4 2005/04/26 14:42:23 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 25 Avril 2005 (15:59) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <util/util.h>


int constructAnswer (char* dest, char* src, int size);
int constructBuffer (char* dest, int size);

/*
 * la taille de "dest" doit être inférieur ou égale à "size"
 * ceci est à la charge de l'appelant 
 */
static unsigned int cur_char = 0;
int constructBuffer (char* dest, int size) {
  char c = 'A';
  int i, j, k = 0;
  int len;

/*    do */
/*  	len = net_random () % size; */
/*    while (len == 0); */
  len = size;
  for (i = 0; i < len; i++) {
	j = ((i + cur_char) % 26);
	if (j == 0) k++;
	c = ((k%2) ? 'A' : 'a') + j; 
	dest [i] = c;	  
  }
  dest[i] = 0;
  cur_char += len;
  return i;
}


/*
 * la taille de "dest" doit être inférieur ou égale à "size"
 * ceci est à la charge de l'appelant 
 */
int constructAnswer (char* dest, char* src, int size) {
  int i, j = size - 1;
  for (i = 0; i < size; i++, j--) {
	dest [i] = src [j];
  }
  dest[i] = 0;
  return i;
}
