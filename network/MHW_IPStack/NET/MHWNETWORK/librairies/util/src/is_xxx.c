/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : util
**
**  COMPOSANT    : is_xxx.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: is_xxx.c,v 1.3 2006/07/03 14:52:03 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 30 Mai 2006 (16:59) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <util/util.h>

#define _isupper(c) (c >= 65 && c <=  90)
#define _islower(c) (c >= 97 && c <= 122)
#define _isalpha(c) (_isupper(c) || _islower(c))
#define _isdigit(c) (c >= 48 && c <=  57)
#define	_isascii(c)	((c & ~0x7F) == 0)

/**
 * isalnum()
 * vérifie si l'on a un caractère alphanumérique. C'est équivalent à (isalpha(c) || isdigit(c)).
 */
int net_isalnum (int c) {
  return (_isalpha(c) || _isdigit(c));
}

/**
 * isalpha()
 * vérifie  si  l'on a un caractère alphabétique. Dans la localisation "C" standard, c'est équivalent à (isupper(c)
 * || islower(c)).
 */
int net_isalpha (int c) {
  return _isalpha(c);
}

/*
 * isascii()
 * vérifie  si  c  est un unsigned char sur 7 bits, entrant dans le jeu de caractères ASCII. Cette fonction est une
 * extension BSD et SVID.
 */
int net_isascii (int c) {
  return _isascii(c);
}

/*
 * isblank()
 * vérifie si le caractère est blanc, c'est à dire un espace ou une tabulation.  C'est une extension GNU.
 */
/*  int isblank (int c) { */
/*  } */

/*
 * net_iscntrl()
 * vérifie si l'on a un caractère de contrôle.
 */
/*  int net_iscntrl (int c) { */
/*  } */

/*
 * net_isdigit()
 * vérifie si l'on a un chiffre (0 a 9).
 */
int net_isdigit (int c) {
  return _isdigit(c);
}

/*
 * net_isgraph()
 * vérifie s'il s'agit d'un caractère imprimable, à l'exception de l'espace.
 */
/*  int net_isgraph (int c) { */
/*  } */

/*
 * net_islower()
 * vérifie si l'on a un caractère minuscule.
 */
int net_islower (int c) {
  return _islower(c);
}

/*
 * net_isprint()
 * vérifie s'il s'agit d'un caractère imprimable, y compris l'espace.
 */
 int net_isprint (int c) {
   if (c >= 32 && c <= 126)
	 return 1;
   return 0;
 }

/*
 * net_ispunct()
 * vérifie s'il s'agit d'un caractère imprimable, qui ne soit ni un espace, ni un caractere alphanumérique.
 */
/*  int net_ispunct (int c) { */
/*  } */

/*
 * net_isspace()
 * vérifie si l'on a un caractère blanc, d'espacement. Dans les localisations "C" et "POSIX" il s'agit de:  espace,
 * saut  de  page (form-feed, '\f'), saut de ligne (newline, '\n'), retour chariot (carriage return, '\r'), tabula­
 * tion horizontale ('\t'), et tabulation verticale ('\v').
 */
int net_isspace (int c) {
  return ((c == 32) || (c >= 9 && c <= 13));
}

/*
 * net_isupper()
 * vérifie si l'on a une lettre majuscule.
 */
int net_isupper (int c) {
  return _isupper(c);
}

/*
 * net_isxdigit()
 * vérifie s'il s'agit d'un chiffre héxadécimal, c'est à dire 0 1 2 3 4 5 6 7 8 9 a b c d e f A B C D E F.
 */
int net_isxdigit (int c) {
  return (_isdigit(c) || (c >= 97 && c <= 102) || (c >=  65 && c <= 70));
}

/*
 * net_tolower()
 * transforme un char en minuscule
 * seulement si c'est un majuscule
 */	
int net_tolower(char c) {
	return(_isupper(c) ? (c)-'A'+'a' : (c));
}

/*
 * net_toupper()
 * transforme un char en majuscule
 * seulement si c'est un miniscule
 */	
int net_toupper(char c) {
	return(_islower(c) ? (c)-'a'+'A' : (c));
}






