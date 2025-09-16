
/**************************************************************************
							hdrProps.h

This class represent properties of header file. 
***************************************************************************/

#if !defined(AFX_HDRPROPS_H__FA2DCC11_FA60_4D77_BC19_C45205577F79__INCLUDED_)
#define AFX_HDRPROPS_H__FA2DCC11_FA60_4D77_BC19_C45205577F79__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#if (defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD)&& !defined (PROJECT_WITHOUT_XPUSH)

extern "C" {
#include "xsignup.h"
}

#include "props_parser.h"

//=============================================================================
// type defines
//=============================================================================

#define MAX_PROPS 50
#define X_UNINITIALIZED 10
#define MAX_STRING_SIZE  256

typedef struct prop
{
	XPROP_TYPE propType;   // type of property
	char *propName[100];    //property name (as defined by enum)
	char *propDispName;    //property display name
	bool init;             //is current value of property initialize
	union currVal          //current value of property (as defined by readVal function)
	{
		XBOOL bVal;
		unsigned char sVal[MAX_STRING_SIZE]; 
		unsigned long nVal;
	}currVal;

	prop()  //ctor
	{
		propDispName = NULL;
		init = false;
	}
	
}prop;


//=============================================================================
//class headerProps defenition
//=============================================================================

class hdrProps  
{

public:

	hdrProps();

	hdrProps(char *headrFileName);
    int getPropsNum();
	void setPropsNum (int propsNum);
	char *getPropName(int propNum);
    void setPropName(int propNum, char *pName);
    char *getPropDispName(int propNum);
	void setPropDispName(int propNum, char *pDName);
	XPROP_TYPE getPropType(int propNum);
	XSTATUS readCurrVal(XSIGNUP_HANDLE signupHndl, int propNum);
	XSTATUS setCurrProp(XSIGNUP_HANDLE signupHndl,int propNum,char *propVal);
	bool isInit(int propNum);
	void *getCurrVal(int propNum);

	~hdrProps();

private:
	int propsNum;            //enum property No.
	prop props[MAX_PROPS];  //props[i] contain property i information

	char *getDisplayName(int propNum);
	XPROP_TYPE getType(XULONG propNum);

};

#endif 
#endif
 


