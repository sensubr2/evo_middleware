#pragma once

#ifdef _WIN32

#include <stdio.h>

#endif

namespace xArchiver
{
	class FileUtility
	{

	public:
		static int ReadFile(const char* fileName,char *buff,int bytesToRead,tFileHandle &fileHandler);//open&read or read file		
		static int WriteFile(const char* fileName,char *buff,int bytesToWrite,tFileHandle &fileHandler);
		
		static bool OpenFile(const char *fileName,int &fileHandle);
		static bool CloseFile(int fileHandle);

		static unsigned long FileSize(const char * fileName);		
		
	};

#ifndef _MSC_VER
#define itoa(value,retVal,radix) _itoa(value,retVal)

	void _itoa(int value,char * retVal);
#endif
}

