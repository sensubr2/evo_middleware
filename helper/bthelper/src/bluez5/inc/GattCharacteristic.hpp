#ifndef __GATT_CHARACTERISTIC__HPP__
#define __GATT_CHARACTERISTIC__HPP__

class GattCharacteristicProperties  : public org::freedesktop::DBus::Properties_proxy, public  DBus::IntrospectableProxy ,
    public  DBus::ObjectProxy
{
private:
    void *charactarestic;
    std::string objPath;

public:
    GattCharacteristicProperties(DBus::Connection &connection, const char *path, const char *name, void *charact);
    ~GattCharacteristicProperties();
    void PropertiesChanged(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties, const std::vector< std::string >& invalidated_properties);
    std::string getObjPath();
};

class GattCharacteristic : public org::bluez::GattCharacteristic1_proxy, public DBus::IntrospectableProxy, public  DBus::ObjectProxy
{
   std::string objPath;
   std::string uuid;
   uint8_t notify_acq;
   uint8_t notifying;
   uint8_t write_acq;
   uint32_t write_fd;
   uint32_t notify_fd;
   uint32_t propFlag;
   GattCharacteristicProperties *charProp;
   void *device;
   public:
     GattCharacteristic(DBus::Connection &connection, const char *path, const char *name,void* dev);
     ~GattCharacteristic();
      std::string getObjPath();
      std::string getUUID();
      void * getDeviceHandle();
      uint32_t getFlagValue();
      int32_t acquireNotify(const char* device_path, int32_t* acquired_fd, uint16_t* acquired_mtu);
      int32_t acquireWrite(const char* device_path, int32_t* acquired_fd, uint16_t* acquired_mtu);
      int32_t write_attribute(char *val_str, uint16_t offset);
      int32_t stopNotify();
      int32_t startNotify();
      void parseProperties(std::map< std::string, ::DBus::Variant >& deviceProp);
      void updateProperties(const std::string& interface, const std::map< std::string, ::DBus::Variant >& changed_properties);
   private:
      void handleAcquiredCompleted(const XBT_GATT_UUID_STATE state, const uint32_t uuid_fd);
};


#endif //__GATT_CHARACTERISTIC__
