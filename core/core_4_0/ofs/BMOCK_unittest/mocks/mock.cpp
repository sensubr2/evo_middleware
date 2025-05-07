#include <stdafx.h>
#include "testcases.h"
using namespace bmock;
//STATUS APIOfsObjectOpen(const UBYTE *object_name, UBYTE  *open_mode, ULONG size, OBJ_TAG *object_tag)
//{
//	BMOCK_FUNCTION(int, APIOfsObjectOpen, 4, (IN(const UBYTE *,object_name), IN(const UBYTE *,open_mode), IN(ULONG, size), IN(OBJ_TAG *,object_tag)))
//	BMOCK_FUNCTION(int, APIOfsObjectOpen, 1, (IN(const UBYTE *,object_name)))
//BMOCK_FUNCTION(int, open, 2,(IN(char *, pathname), IN(int, flags)))
//}

void APIOfsObjectOpen123(char* const str) 
{
	MOCK_VOID(1, (IN_OUT(str)));
}

int APIOfsObjectOpen456(int val1, int val2) 
{
	//MOCK_VOID(1, (IN_OUT(str)));
	return(val1 + val2);
}

extern ULONG crc32(ULONG crc, const UBYTE *buf, ULONG len);
   
