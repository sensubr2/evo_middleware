// XExpBaseFS.cpp: implementation of the XExpBaseFS class.
//
//////////////////////////////////////////////////////////////////////

//#include "stdafx.h"
#include <stdio.h>
#include <memory.h>
#include <string.h>


#include "..\INC\XExpBaseFS.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

XExpBaseFS::XExpBaseFS()
{
	for (int i=0;i<X_EXP_MAX_LOGICAL_DRIVE_COUNT;i++)
	{
		memset(m_logicalDrivesName[i],0,X_EXP_MAX_LOGICAL_DRIVE_NAME);
	}
	
	m_logicalDrivesCount = 0;
}

XExpBaseFS::~XExpBaseFS()
{

}

int XExpBaseFS::GetNumOfDrives(void)
{
	return m_logicalDrivesCount;
}


int XExpBaseFS::GetDrives(int iLogicalDrive,char* szDriveName, int length)
{
	strncpy(szDriveName,m_logicalDrivesName[iLogicalDrive],length);
	return 0;	
}