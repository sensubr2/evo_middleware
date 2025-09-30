#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <Windows.h>

extern void PAN_WIN_Init(void);
int main()
{
	PAN_WIN_Init();
	while(1){}
}	

