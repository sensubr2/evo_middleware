#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <util/hash.h>


#define ELEMENTS_COUNT 32
unsigned int element_count;
int main (int argc, char *argv[]) {
  char *data [ELEMENTS_COUNT];
  int i, error;

  struct HashTable *plist = createHashTable (67/*nombre premier*/);
  if (plist == NET_NULL) {
	printf ("error memoire\n");
	return 0;
  }

  memset (data, 0, sizeof (data));

  for (i = 0; i < ELEMENTS_COUNT; i++) {
	data [i] = (char*) malloc (8);
	if (data == NET_NULL) {
	  printf ("no memory (element : %d)\n", i);
	  break;
	}

	error = putElement (plist, (unsigned int) data [i], (void*) data [i]);
	if (error == 0) {
	  free (data [i]);
	  data [i] = 0;
	  printf ("can't put element %d\n", i);
	  break;
	}
	printf ("insert => key : %x <%d> - (count : %d)\n", (int)data [i], i, getElementCount(plist));
  }

  for (i = 0; i < ELEMENTS_COUNT; i++) {
	char *p = (char*) getElement (plist, (unsigned int) data[i]);
	if (p) {
	  free (p);
	  removeElement (plist, (unsigned int) data[i]);
	  printf ("remove => key : %x <%d>- (count : %d)\n", (unsigned int) data[i], i, getElementCount(plist));
	} else {
	  printf ("no object <%d>\n", i);
	}
  }
  return 0;
}
