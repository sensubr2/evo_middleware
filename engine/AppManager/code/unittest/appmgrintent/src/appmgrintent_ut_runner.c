#include <stdio.h>
extern void CUNIT_Test_AppMgrIntent( void );
int main()
{
	printf("\nC unit entry point.\n");
	CUNIT_Test_AppMgrIntent();
	printf("\ncunit excecution complete.\n");
	return 0;
}
