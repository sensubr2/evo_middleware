#ifndef __GATT_SERVICE__HPP__
#define __GATT_SERVICE__HPP__

class GattService : public org::bluez::GattService1_proxy, public DBus::IntrospectableProxy, public  DBus::ObjectProxy
{
   std::string objPath;
   std::string uuid;
   public:
     GattService(DBus::Connection &connection, const char *path, const char *name);
     ~GattService();
      std::string getObjPath();
      std::string getUUID();
      void parseProperties(std::map< std::string, ::DBus::Variant >& deviceProp);
};


#endif //__GATT_SERVICE__
