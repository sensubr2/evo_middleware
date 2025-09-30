/*
 * Copyright (c) NDS France  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS France.
 */

/*
**  PROJET       : MEDIAHIGHWAY
**  PACKAGE      : util
**
**  COMPOSANT    : hash.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: hash.h,v 1.3 2006/10/18 16:58:31 lelalem Exp $
**
**  MODIFICATION : 11 Octobre 2006 (09:00) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifndef _MHW_NET_HASH_H_
#define _MHW_NET_HASH_H_

/* 
 * la longueur des entrées  de la table de hash est obligatoirement un nombre premier.
 * il parait qu'avec un nombre premier il y a moins de collisions donc plus rapide. et c'est vrai.
 * je le sens, je le comprends  main je ne peux le démontrer trop balaise ces nombres premiers :-)).
 * il y a surement une démonstration qq part sur le net !!
 * une liste de nombre premiers par exemple (pour des listes d'éléments c'est largement suffuisant) :
 * 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 93, 89, 97, 101
 */

#ifndef NET_NULL
#define NET_NULL 0
#endif

struct HashElement {
  unsigned long       key;      /* clé d'insertion et de recherche */
  void               *data;    /* donnée */
  struct HashElement *next     /* la liste des collision */;
};

struct HashEntry {
  struct HashElement* element; /* la liste des entrées */
};

struct HashTable {
  int               size;     /* nombre des entrées da la table de hash */
  struct HashEntry* entry;    /* liste des entrées*/
  unsigned int      count;    /* le nombre total des éléments*/
  unsigned int      hashlock; /* mutex pour la gestion des accès simultanés */
};

struct HashTable *createHashTable (int n);
void             *getElement      (struct HashTable* list, unsigned long key);
void             *getUniqElement  (struct HashTable* plist, unsigned long key, unsigned long tag);
void             *getData         (struct HashTable* plist, unsigned long key);
int              putElement       (struct HashTable* list, unsigned long key, void *value);
unsigned int     getElementCount  (struct HashTable* list);
void             removeList       (struct HashTable* list);

#endif /* _MHW_NET_HASH_H_ */

