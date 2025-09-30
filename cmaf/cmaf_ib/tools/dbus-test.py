#!/usr/bin/env python

import gobject

import dbus
import dbus.service
import dbus.mainloop.glib

######## sender

class TestObject(dbus.service.Object):
    def __init__(self, conn, object_path='/com/cisco/vss/TestService'):
        dbus.service.Object.__init__(self, conn, object_path)

    @dbus.service.method("com.cisco.vss",
                         in_signature='', out_signature='')
    def Exit(self):
        loop.quit()

    @dbus.service.method("com.cisco.vss",
                         in_signature='', out_signature='')
    def receive(self, strType='a', strSender='b', str1='c', str2='d'):
        print ("Received from " + strSender )
        return
    @dbus.service.method("com.cisco.vss",
                         in_signature='', out_signature='')
    def send(self, strType, strSender, str1, str2):
        print ("Got from " + strSender )
        return
      
#### main
if __name__ == '__main__':
    dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)

    session_bus = dbus.SessionBus()
    name = dbus.service.BusName('com.cisco.vss.TestService', session_bus)
    object = TestObject(session_bus)

#### test
    try:
        send_object= session_bus.get_object("com.cisco.vss.InternalService","/com/cisco/vss/InternalService")
    except dbus.DBusException:
        print ("dbus object is not available")
    
#### test 
    
    loop = gobject.MainLoop()
    
    print "Running example signal emitter service."
   
    send_object.receive("type", "com.cisco.vss.TestService", "c", "d")

    loop.run()
