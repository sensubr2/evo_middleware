/*****************************************************************************
*  Copyright (c) 2006-2007  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  OIG Client
*  Task/Module Name    :  OQTP Engine
*  File Name           :  IPAddress.cpp
*  Author              :  ibriskma
*  Originated          :  2006/09/26 00:00:00 GMT
*
******************************************************************************/
#include "OpenTVext.h"
#include "IPAddress.hpp"


#ifdef WIN32
int tIPAddress::Init(const in_addr& address)
#elif defined _OPEN_TV
int tIPAddress::Init(unsigned long address)
#endif
{
  ipAddress_ = address;
  return SUCCESS;
}//Init

//---------------------------------------------------------------------------
// Class: tIPAddress
// Method: Init
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
int tIPAddress::Init(const char* address)
{
  if (!address)
    return FAILURE;

  if ((address[0]>=0x30) && (address[0]<=0x39))
  {
    SetFromNumeric(address);
  }
  else
  {
    SetFromSymbolic(address);
  }
  return SUCCESS;
}//Init

//---------------------------------------------------------------------------
// Class: tIPAddress
// Method: SetFromNumeric
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tIPAddress::SetFromNumeric(const char* address)
{

  ipAddress_ = inet_addr(address);
}//SetFromNumeric

//---------------------------------------------------------------------------
// Class: tIPAddress
// Method: SetFromSymbolic
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tIPAddress::SetFromSymbolic(const char* hostName)
{
#ifdef WIN32
  hostent* hp;
  hp =  gethostbyname(hostName);
#ifdef WIN32
  ipAddress_.S_un.S_addr
#elif defined _OPEN_TV
  ipAddress_
#endif
   = inet_addr(inet_ntoa( *( struct in_addr*)( hp -> h_addr_list[0])));
#endif   
}//SetFromSymbolic

//---------------------------------------------------------------------------
// Class: tIPAddress
// Method: SetFromLong
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tIPAddress::SetFromLong(unsigned long code)
{
#ifdef WIN32
  ipAddress_.S_un.S_addr
#elif defined _OPEN_TV
  ipAddress_ 
#endif
  = htonl(code);
}//SetFromLong


