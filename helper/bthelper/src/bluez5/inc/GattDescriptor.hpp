#ifndef __GATT_DESCRIPTOR__HPP__
#define __GATT_DESCRIPTOR__HPP__

class GattDescriptorProperties  : public org::freedesktop::DBus::Properties_proxy, public  DBus::IntrospectableProxy ,
    public  DBus::ObjectProxy
{
private:
    void *descriptor;
    std::string objPath;

public:
    GattDescriptorProperties(DBus::Connection &connection, const char *path, const char *name, void *descr);
    ~GattDescriptorProperties();
    void PropertiesChanged(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties, const std::vector< std::string >& invalidated_properties);
    std::string getObjPath();
};

class GattDescriptor : public org::bluez::GattDescriptor1_proxy, public DBus::IntrospectableProxy, public  DBus::ObjectProxy
{
   std::string objPath;
   std::string uuid;
   uint32_t propFlag;
   GattDescriptorProperties *desProp;
   void *device;
   public:
     GattDescriptor(DBus::Connection &connection, const char *path, const char *name, void *dev);
     ~GattDescriptor();
      std::string getObjPath();
      std::string getUUID();
      void * getDeviceHandle();
      uint32_t getFlagValue();
      int32_t write_attribute(char *val_str, uint16_t offset);
      void parseProperties(std::map< std::string, ::DBus::Variant >& deviceProp);
      void updateProperties(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties);
};


#endif //__GATT_DESCRIPTOR__
