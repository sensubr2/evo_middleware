/*
 * Copyright (c) NDS France  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS France.
 */

/*
**  PROJET       : MEDIAHIGHWAY
**  PACKAGE      : hash
**
**  COMPOSANT    : hash.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: hash.c,v 1.6 2006/12/14 15:58:06 lelalem Exp $
**
**  MODIFICATION : 14 Decembre 2006 (16:50) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/MhwNetMemory.h>
#include <port/internal.h>
#include <port/rt_api.h>
#include <util/util.h>
#include <util/hash.h>

#define HASH_MALLOC(size) NetMalloc (size, 0)
#define HASH_FREE(p)      NetFree (p)
#ifdef DBG_HASH
#define HASH_DEBUG 0
#define HASH_TRACES(msg)  MhwTraces msg;
#else
#define HASH_DEBUG 1
#define HASH_TRACES(msg)
#endif

#define HASH_LOCK(list)   net_mutex_lock_0 (list->hashlock)
#define HASH_UNLOCK(list) net_mutex_unlock_0 (list->hashlock)
/*
 * Calcul de la 'hash value'
 */
#define CALCUL_HASH(list,key) ((key) % ((list)->size))

struct HashTable *createHashTable (int n) {
  struct HashEntry* pentry;
  struct HashTable *plist = (struct HashTable*) HASH_MALLOC (sizeof(struct HashTable));

  if (plist == NET_NULL) {
	HASH_TRACES ((HASH_DEBUG, "list : no memory\n"));
	return 0;
  }

  pentry = (struct HashEntry*) HASH_MALLOC (sizeof (struct HashEntry) * n);
  if (pentry == NET_NULL) {
	HASH_FREE (plist);
	HASH_TRACES ((HASH_DEBUG, "entry : no memory\n"));
	return 0;
  }
  net_memset (plist, 0, sizeof(struct HashTable));
  net_memset (pentry, 0, sizeof (struct HashEntry) * n);

  plist->hashlock = net_mutex_create_0 ();
  plist->size = n;
  plist->entry = pentry;
  plist->count = 0;
  net_memset (pentry, 0, sizeof (struct HashEntry) * n); /* list vide */
  HASH_TRACES ((HASH_DEBUG, "createHashTable => table : 0x%8x / nbre entrées : %5d\n", (int)plist, n));
  return plist;
}

int putElement (struct HashTable* plist, unsigned long key, void *value) {
  struct HashElement *new;
  unsigned long   hash = CALCUL_HASH(plist, key);

  new = (struct HashElement*) HASH_MALLOC (sizeof (struct HashElement));
  if (new == NET_NULL) {
	HASH_TRACES ((HASH_DEBUG, "element : no memory\n"));
	return 0;
  }

  new->key  = key;
  new->data = value;
  new->next = NET_NULL;

  HASH_TRACES ((HASH_DEBUG, "putElement => [data : 0x%8x / key 0x%8x / hash %5d", (int)value, key, hash));

  HASH_LOCK(plist);
  if (plist->entry [hash].element == NET_NULL) /* first element in this entry */
	plist->entry [hash].element = new;
  else { /* collision */
	new->next = plist->entry [hash].element;
	HASH_TRACES ((HASH_DEBUG, " : {COLLISION}"));
  }
  plist->entry [hash].element = new;
  plist->count++;
  HASH_UNLOCK(plist);
  HASH_TRACES ((HASH_DEBUG, "] / count : %5d\n", plist->count));
  return 1;
}

void *getElement (struct HashTable* plist, unsigned long key) {
  unsigned long hash = CALCUL_HASH (plist, key);
  struct HashElement *prev, *pelement;
  void *data = NET_NULL;

  HASH_LOCK(plist);
  prev = pelement = plist->entry [hash].element;
  while ((pelement != NET_NULL) && (pelement->key != key)) {prev = pelement; pelement = pelement->next;}

  if (pelement != NET_NULL) {
	if (prev == pelement)
	  plist->entry [hash].element = pelement->next;
	else
	  prev->next = pelement->next;
	plist->count--;
	data = pelement->data;
  }
  HASH_UNLOCK(plist);
  if (pelement != NET_NULL) HASH_FREE (pelement);

  HASH_TRACES ((HASH_DEBUG, "getElement => [data : 0x%8x / key 0x%8x / hash %5d] / count : %5d\n",
				(int)data, key, hash, plist->count));
  return data;
}

void *getUniqElement (struct HashTable* plist, unsigned long key, unsigned long tag) {
  unsigned long hash = CALCUL_HASH (plist, key);
  struct HashElement *prev, *pelement;
  void *data = NET_NULL;

  HASH_LOCK(plist);
  prev = pelement = plist->entry [hash].element;

  while (pelement != NET_NULL) {
	if (pelement->key != key) {
	  prev = pelement;
	  pelement = pelement->next;
	} else {
	  if (*(unsigned long*)pelement->data == tag)
		break;
	  MhwTraces (0, "\n### getUniqElement: several threads listen on the same resource ! it is really what you want to do ?? ###\n\n");
 	  pelement = pelement->next; /* several threads listen on the same resource.*/
	}
  }

  if (pelement != NET_NULL) {
	if (prev == pelement)
	  plist->entry [hash].element = pelement->next;
	else
	  prev->next = pelement->next;
	plist->count--;
	data = pelement->data;
  }
  HASH_UNLOCK(plist);
  if (pelement != NET_NULL) HASH_FREE (pelement);

  HASH_TRACES ((HASH_DEBUG, "getElement => [data : 0x%8x / key 0x%8x / hash %5d] / count : %5d\n",
				(int)data, key, hash, plist->count));
  return data;
}

void *getData (struct HashTable* plist, unsigned long key) {
  unsigned long hash = CALCUL_HASH (plist, key);
  struct HashElement *pelement;
  void *data = NET_NULL;

  HASH_LOCK(plist);
  pelement = plist->entry [hash].element;
  while ((pelement != NET_NULL) && (pelement->key != key)) {pelement = pelement->next;}
  if (pelement != NET_NULL) data = pelement->data;
  HASH_UNLOCK(plist);

  HASH_TRACES ((HASH_DEBUG, "getData    => [data : 0x%8x / key 0x%8x / hash %5d] / count : %5d\n",
				(int)data, key, hash, plist->count));
  return data;
}

unsigned int getElementCount  (struct HashTable* list) {
  return list->count;
}

void removeList (struct HashTable* plist) {
  int i;
  struct HashEntry   *pentry = plist->entry;
  struct HashElement *pelement, *next;

  if (plist == 0)
	return;
  HASH_LOCK(plist);
  for (i = 0; ((i < plist->size) && (plist->count > 0)); i++) {
	if (pentry[i].element != NET_NULL) pelement = pentry[i].element;
	else continue;
	for (; (plist->count != 0);) {
	  if (pelement != NET_NULL) next = pelement->next;
	  else break;
	  pelement->next = NET_NULL;
	  HASH_FREE(pelement);
	  pelement = next;
	  plist->count--;
	}
	pentry[i].element = 0;
  }
  HASH_TRACES ((HASH_DEBUG, "removeList => [Table : 0x%8x / count : %5d]\n", 
				(int)plist, plist->count));
  HASH_FREE (pentry);
  plist->entry = 0;
  plist->count = 0;
  plist->size  = 0;
  HASH_UNLOCK(plist);

  net_mutex_destroy_0 (plist->hashlock);
  plist->hashlock = 0;

  HASH_FREE (plist);
}

/* E N D */
