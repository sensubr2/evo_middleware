#!/usr/bin/env python
import dbus
import time

as_dbus_servicename = "com.cisco.vss.AppSeqService"
as_dbus_object_path = "/com/cisco/vss/AppSeqService"

class AppSeqServiceTest(object):
    def __init__(self,bus):
        try:
            self.proxy = bus.get_object(as_dbus_servicename,as_dbus_object_path)
        except dbus.DBusException:
            print ("AppSeqService object is not available pls check cmaf running")
            self.proxy = None

    def testCloudOnline(self):
        print ("testCloudOnline \n")
        message= "{ \"what\": \"CloudConnectivity\", \"status\" : \"online\" }"
        self.proxy.receive("type", "com.cisco.vss.VWS", "type",message)

    def testCloudOffline(self):
        print ("testCloudOffline \n")
        message= "{ \"what\": \"CloudConnectivity\", \"status\" : \"offline\" }"
        self.proxy.receive("type", "com.cisco.vss.VWS","test", message)

if __name__ == '__main__':
    bus = dbus.SessionBus()	
    iasst = AppSeqServiceTest(bus)
    iasst.testCloudOnline()
    print "sleep 1 sec"
    time.sleep(1)
    iasst.testCloudOffline()
