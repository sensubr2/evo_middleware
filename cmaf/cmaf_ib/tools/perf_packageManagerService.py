#!/usr/bin/env python

import unittest
import gobject

import dbus
import dbus.service
import dbus.mainloop.glib
import json
import time

dbus_service_method = "cmd.packageManager"
dbus_servicename = "com.cisco.vss.perfService"
dbus_object_path = "/com/cisco/vss/perfService"
cmaf_dbus_servicename = "com.cisco.vss.packageManager"
cmaf_dbus_object_path = "/com/cisco/vss/packageManager"
cmaf_prefix = "com.cisco.vss"
cmaf_type = "type"

package_path = "file:///usr/ouxf/cmaf/resources/testServiceAutostart.zip"
uninstall_package_id = "com.cisco.vss.pServiceAutostart"
checkVersion_package_id = "epgapp"
checkVersion_package_version = "1.0"

start = 0
total_packages = 0
package_counter = 0
test_counter = 0

def run_perftests():
    print "********* Begin performance tests of CMAF::packageManagerService *********"
    cmaf_installPackage(package_path)

def cmaf_packageList():
    global start
    start = time.time()
    proxy_object.receive(cmaf_type, dbus_servicename, dbus_service_method, "{\"what\" : \"list\"}")
    return False

def cmaf_getInfo(message): 
    global start        
    start = time.time()
    proxy_object.receive(cmaf_type, dbus_servicename, dbus_service_method, message)
    return

def cmaf_installPackage(package_path) :
    message = "{ \"what\": \"install\", \"clientContext\" : \"" + package_path + "\", \"params\" : { \"url\" : \"" + package_path + "\" } }"
    global start
    start = time.time()
    proxy_object.receive(cmaf_type, dbus_servicename, dbus_service_method, message)
    return

def cmaf_uninstallPackage(uninstall_package_id) :
    message= "{ \"what\": \"uninstall\", \"params\" : { \"packageId\" : \"" + uninstall_package_id + "\" } }"
    global start
    start = time.time()
    proxy_object.receive(cmaf_type, dbus_servicename, dbus_service_method, message)
    return

def cmaf_checkVersion(package_id, package_version) :
    message = "{ \"what\": \"checkVersion\", \"params\" : { \"packageId\" : \"" + package_id + "\" , \"packageVersion\" : \"" + package_version + "\" } }"
    global start
    start = time.time()
    proxy_object.receive("type", dbus_servicename, dbus_service_method, message)
    return

def processMessage(message): 
    global test_counter
    jsonMessage = json.loads(message)

    if jsonMessage["what"] == "list":        
        responseTime = (time.time() - start) * 1000
        test_counter += 1
        payload_message = jsonMessage["payload"]["message"]
        print ("CMAF::packageManagerService::list::%s::%s" %(payload_message, responseTime))
        packages = jsonMessage["payload"]["packageList"]

        if not packages:
            print ("Totals: %d passed" % (test_counter))
            print "********* Finished performance tests of packageManagerService *********"
            loop.quit()
            sys.exit()

        global total_packages
        total_packages = int((payload_message.split())[0])

        for package in packages:
            message = "{ \"what\": \"getInfo\", \"clientContext\" : \"" + package["packageId"] + "\",  \"params\" : { \"packageId\" : \"" + package["packageId"] + "\" } }" 
            cmaf_getInfo(message)

    elif jsonMessage["what"] == "getInfo":
        responseTime = (time.time() - start) * 1000
        test_counter += 1
        proxy_type_id = ''
        if jsonMessage["payload"]["serviceList"]:
            proxy_type_id = jsonMessage["payload"]["serviceList"][0]["id"]
        elif jsonMessage["payload"]["uiList"]:
            proxy_type_id = jsonMessage["payload"]["uiList"][0]["id"]
        else:
            proxy_type_id = jsonMessage["payload"]["dataSourceList"][0]["id"]
        print ("CMAF::packageManagerService::getInfo::%s/%s::%s" %(jsonMessage["clientContext"],proxy_type_id,responseTime)) 
        
        global package_counter
        package_counter += 1
        if total_packages == package_counter:
            print ( "Totals: %d passed" %test_counter )
            print "********* Finished performance tests of packageManagerService *********"
            loop.quit()
            sys.exit()

    elif jsonMessage["what"] == "install":
        responseTime = (time.time() - start) * 1000
        test_counter += 1
        if(jsonMessage["status"] == "success"):
            print ("CMAF::packageManagerService::install::%s::%s" %(jsonMessage["payload"]["url"], responseTime))
        else:
            print ("CMAF::packageManagerService::install::FAIL - %s, %s::%s" %(jsonMessage["error"]["url"], jsonMessage["error"]["message"], responseTime))
        
        cmaf_uninstallPackage(uninstall_package_id)

    elif jsonMessage["what"] == "uninstall":
        responseTime = (time.time() - start) * 1000
        test_counter += 1
        if(jsonMessage["status"] == "success"):
            print ("CMAF::packageManagerService::uninstall::%s::%s" %(jsonMessage["payload"]["packageId"], responseTime))
        else:
            print ("CMAF::packageManagerService::uninstall::FAIL - %s, %s::%s" %(jsonMessage["error"]["packageId"], jsonMessage["error"]["message"], responseTime))
        
        cmaf_checkVersion(checkVersion_package_id, checkVersion_package_version)

    elif jsonMessage["what"] == "checkVersion":
        responseTime = (time.time() - start) * 1000
        test_counter += 1
        if(jsonMessage["status"] == "success"):
            print ("CMAF::packageManagerService::checkVersion::%s::%s" %(jsonMessage["payload"]["packageId"], responseTime))
        else:
            print ("CMAF::packageManagerService::checkVersion::FAIL - %s, %s::%s" %(jsonMessage["error"]["packageId"], jsonMessage["error"]["message"], responseTime))

        cmaf_packageList()
    return


######## Receiver service is setup to receive and process CMAF dbus service messages
class ReceiverObject(dbus.service.Object):
    def __init__(self, conn, object_path=dbus_object_path):
        dbus.service.Object.__init__(self, conn, object_path)

    @dbus.service.method(cmaf_prefix,
                         in_signature='', out_signature='')
    
    def Exit(self):
        loop.quit()

    # CMAF service dbus messages are received here and processed
    @dbus.service.method(cmaf_prefix,
                         in_signature='', out_signature='')
    def receive(self, strType='a', strSender='b', str1='c', str2='d'):
        #print ("Received from " + strSender + " " + str1 + " and: " + str2)
        processMessage(str2)        
        return
    
    # This method can be used to send messages on DBUS to a specified service
    @dbus.service.method(cmaf_prefix,
                         in_signature='', out_signature='')
    def send(self, strType, strSender, str1, str2):
        print ("Sender is " + strSender )
        return


#### main
if __name__ == '__main__':
    dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)

# Setup the dbus session and receiver service
    session_bus = dbus.SessionBus()
    busname = dbus.service.BusName(dbus_servicename, session_bus)
    object = ReceiverObject(busname)

#### sender
    try:
        proxy_object = session_bus.get_object(cmaf_dbus_servicename, cmaf_dbus_object_path)
    except dbus.DBusException:
        print ("dbus object is not available")   
        proxy_object = None

    #REQUIRED -- Setup the async call. It will get executed after the main loop is setup
    gobject.timeout_add(1000, run_perftests)

    #Setup the dbus event loop
    loop = gobject.MainLoop()
    loop.run()
