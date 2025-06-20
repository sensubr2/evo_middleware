#ifndef __THIRDPARTYAPPDATA_SERVER_H
#define __THIRDPARTYAPPDATA_SERVER_H

#include <dbus-c++/dbus.h>
#include "thirdpartyserverstub.h"

class ThirdPartyAppDataServer
  : public cisco::evo::ThirdPartyAppData::MWService_adaptor,
  public DBus::ObjectAdaptor
{
public:

  ThirdPartyAppDataServer(DBus::Connection &connection);
   std::vector< uint8_t > GetEDIDData();
   std::vector< uint8_t > GetLanguage();
//Notify : To be implemented 
   void NotifyEDIDUpdate(std::vector< uint8_t > &EDIDData);
};

#endif//__THIRDPARTYAPPDATA_SERVER_H
