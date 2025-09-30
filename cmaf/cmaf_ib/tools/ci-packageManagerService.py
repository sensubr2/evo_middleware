#!/usr/bin/env python

import unittest
import gobject

import dbus
import dbus.service
import dbus.mainloop.glib
import json
import time
import commands
import subprocess
import os

#dbus_res_number = 0
test_package_id = "TN Advanced dev EPG"
test_package_path = "file:///usr/ouxf/cmaf/resources/basic-channelList.crx"
#test_package_path = "file:///home/ramya/openux/cmaf/_output/basic-channelList.crx"
test_dbus_service_method = "cmd.packageManager"
test_dbus_servicename = "com.cisco.vss.TestService"
test_dbus_object_path = "/com/cisco/vss/TestService"
cmaf_dbus_servicename = "com.cisco.vss.packageManager"
cmaf_dbus_object_path = "/com/cisco/vss/packageManager"

test_sdlm_servicename = "com.cisco.vss.SDLM_Service"
test_nonsdlm_servicename = "com.cisco.vss.NonSDLMService"

cmaf_dbus_uimgr_name = "com.cisco.cmaf.appproxymanager"
cmaf_dbus_uimgr_object_path = "/appproxymanager"
cmaf_dbus_servicemgr_name = "com.cisco.cmaf.serviceproxymanager"
cmaf_dbus_servicemgr_object_path = "/serviceproxymanager"

test_systemd_serviceId = "SampleLibPid/SampleLibSid"
test_onstopstuck_serviceId= "TestServiceOnStopStuck/TestServiceOnStopStuck"

test_package_id_appseq  = "TestAppSeqInstalledService"
test_package_id_appseq2 = "TestAppSeqInstalledService-2.0"
test_service_id_appseq  = "\"TestAppSeqInstalledService/TestAppSeqInstalledService\""
test_service_id_appseq2 = "\"TestAppSeqInstalledService-2.0/TestAppSeqInstalledService\""
test_package_path_appseq  = "file:///usr/ouxf/cmaf/resources/testAppSeqInstalledService.zip"
test_package_path_appseq2 = "file:///usr/ouxf/cmaf/resources/testAppSeqInstalledService2.zip"
test_package_path_appseq2_fail = "file:///usr/ouxf/cmaf/resources/testAppSeqInstallServiceNoStartNoStop.zip"
#test_package_path_appseq = "file:///home/ramya/openux/cmaf/_output/testAppSeqInstalledService.zip"
test_packagepath_onstopstuck = "file:///usr/ouxf/cmaf/resources/testServiceOnStopStuck.zip"

app_seq_template_file ="/mnt/flash/cmaf/appseqtemplate.json"
#app_seq_template_file ="/tmp/cmaf/appseqtemplate.json"
service_found = "Service Found"
service_not_found = "Service Not Found"
ui_relaunched = "UI relaunched after crash"
ui_not_relaunched = "UI not relaunched after crash"

# Request for package list from CMAF using the proxy object. This will retrieve all installed packages
def run_tests():
    # uiMgr dbus api test does not expect any message back
    test_destroy_qmlApp_diffPackage()
    test_destroy_qmlApp_samePackage()
    test_start_qmlApp()

    cmaf_installPackage(test_dbus_servicename, test_package_path)

    cmaf_packageList()

    cmaf_packageInfo(test_package_id)

    cmaf_checkVersion(test_package_id, "1")

    cmaf_uninstallPackage(test_dbus_servicename, test_package_id)

    cmaf_packageList()

    cmaf_installPackage(test_dbus_servicename, test_package_path_appseq)


def cmaf_packageList():
    print "Requesting package list from packageManager service...\n"
    cmaf_pkmgr_object.receive("type", test_dbus_servicename, test_dbus_service_method, "{\"what\" : \"list\"}")
    return False
def cmaf_packageInfo(pk_id) :
    print ("get package info for " + pk_id + '\n')
    message= "{ \"what\": \"getInfo\", \"params\" : { \"packageId\" : \"" + pk_id + "\" } }"
    cmaf_pkmgr_object.receive("type", test_dbus_servicename, test_dbus_service_method, message)
    return
def cmaf_checkVersion(pk_id, pk_ver) :
    print ("check package version " + pk_ver + " for " + pk_id + '\n')
    message= "{ \"what\": \"checkVersion\", \"params\" : { \"packageId\" : \"" + pk_id + "\", \"packageVersion\" : \"" + pk_ver + "\" } }"
    cmaf_pkmgr_object.receive("type", test_dbus_servicename, test_dbus_service_method, message)
    return
def cmaf_installPackage(serv_name, pk_path) :
    print ("install package" + pk_path + '\n')
    message= "{ \"what\": \"install\", \"params\" : { \"url\" : \"" + pk_path + "\" } }"
    cmaf_pkmgr_object.receive("type", serv_name, test_dbus_service_method, message)
    return
def cmaf_uninstallPackage(serv_name, pk_id) :
    print ("uninstall package" + pk_id + '\n')
    message= "{ \"what\": \"uninstall\", \"params\" : { \"packageId\" : \"" + pk_id + "\" } }"
    cmaf_pkmgr_object.receive("type", serv_name, test_dbus_service_method, message)
    return

# Check syslog for the specified string
def check_syslog(logLine) :
    ret = False
    print "Checking syslog.. please wait.."
    p = subprocess.Popen("cat /var/log/messages | grep '%s'" % logLine, shell=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    for line in p.stdout.readlines():
        #print line
        if (line != ''):
            ret = True
            break
    p.wait()
    #if (ret == False):
    #    raise Exception ("Expected AppSeq to report: %s" % logLine)
    return ret

# Patch the UI manifest file (epgapp/manifest.json)
def patch_ui_manifest(subString):
    print "Patching '%s'.." % subString
    os.system("sed -i -e '%s' /NDS/cmaf/packages/epgapp/manifest.json" % subString)

# Record the result of the UI restart test
def appseq_report_ui_result(appseq_res_number, ret):
    if (ret):
        result = ui_relaunched
    else:
        result = ui_not_relaunched
    test_result_appseq_hash[str(appseq_res_number)] = result

def cmaf_checkAppSeqFile(appseq_res_number, test_service_id):
    global test_result_appseq_hash

    print "going to read " + app_seq_template_file
    astempfilecontent = json.loads(open(app_seq_template_file).read())
    result = service_not_found
    if (astempfilecontent.get("services")):
        for service in  astempfilecontent["services"]:
            id = json.dumps(service["id"])

            if (id == test_service_id):
                result=service_found
                print "service found " + id
            #else:
                #print "service not found " + id

    test_result_appseq_hash[str(appseq_res_number)] = result
    print "\n"
    return

def test_destroy_qmlApp_diffPackage() :
    global cmaf_servObj
    if not cmaf_servObj.start_ui("epgapp/EpgAppProxy"):
        test_result_uimanager_hash["1"] = "Fail! Generic UI App did not start" 
        return       
    else:
        test_result_uimanager_hash["1"] = "Success! Generic UI App started"

    cmaf_servObj.destroy_service("Generic/GenericService")
    cmaf_servObj.destroy_ui("Generic/GenericService", "epgapp/EpgAppProxy")

    if not cmaf_servObj.isProcessRunning("epgapp"):
        test_result_uimanager_hash["1"] = "Fail! App from diff package destroyed"               
    else:
        test_result_uimanager_hash["1"] = "Success! App from diff package not destroyed" 

    return

def test_destroy_qmlApp_samePackage() : 
    global cmaf_servObj
    if not cmaf_servObj.start_ui("Generic/BpaUi"):
        test_result_uimanager_hash["2"] = "Fail! Generic UI App did not start" 
        return       
    else:
        test_result_uimanager_hash["2"] = "Success! Generic UI App started"

    cmaf_servObj.destroy_ui("Generic/GenericService", "Generic/BpaUi")

    if not cmaf_servObj.isProcessRunning("Generic"):
        test_result_uimanager_hash["2"] = "Success! App from same package destroyed"        
    else:
        test_result_uimanager_hash["2"] = "Fail! App from same package destroyed" 
    return
   
def test_start_qmlApp() :
    global cmaf_servObj
    if not cmaf_servObj.isProcessRunning("epgapp"):
        if not cmaf_servObj.start_ui("epgapp/EpgAppProxy"):
            test_result_uimanager_hash["3"] = "Start ui Failed"
            return

    test_result_uimanager_hash["3"] = "Start ui successfully"
    return

def processMessage(message):
    global dbus_res_number
    global test_result_hash
    global appseqtests
    dbus_res_number +=1

    jsonMessage = json.loads(message)
    if jsonMessage["what"] == "list":
        print "[DEBUG] get list DBUS response # " + str(dbus_res_number)
        print json.dumps(jsonMessage["payload"],sort_keys=False,indent=4)
        # packages = jsonMessage["payload"]["packageList"]
        #for package in packages:
        test_result_hash[str(dbus_res_number)] = jsonMessage["payload"]["count"]
        print test_result_hash[str(dbus_res_number)]
        print "\n"

    elif jsonMessage["what"] == "getInfo":
        print "[DEBUG] get Info DBUS response #" + str(dbus_res_number)
        print json.dumps(jsonMessage["payload"],sort_keys=False,indent=4)
        test_result_hash[str(dbus_res_number)] = jsonMessage["payload"]["uiList"][0]["status"]
        print test_result_hash[str(dbus_res_number)]
        print "\n"

    elif jsonMessage["what"] == "checkVersion":
        print "[DEBUG] Check Version DBUS response # " + str(dbus_res_number)
        #print json.dumps(jsonMessage["payload"],sort_keys=False,indent=4)
        if jsonMessage.get("payload"):
            print json.dumps(jsonMessage["payload"])
            test_result_hash[str(dbus_res_number)] = jsonMessage["payload"]["result"]
        else:
            print json.dumps(jsonMessage["error"])
            test_result_hash[str(dbus_res_number)] = jsonMessage["error"]["message"]
        print test_result_hash[str(dbus_res_number)]
        print "\n"
    elif jsonMessage["what"] == "install":
        print "[DEBUG] install package DBUS response #" + str(dbus_res_number)
        if jsonMessage.get("payload"):
            print json.dumps(jsonMessage["payload"])
            test_result_hash[str(dbus_res_number)] = jsonMessage["payload"]["message"]
        else:
            print json.dumps(jsonMessage["error"])
            test_result_hash[str(dbus_res_number)] = jsonMessage["error"]["message"]
        print test_result_hash[str(dbus_res_number)]
        print "\n"
    elif jsonMessage["what"] == "uninstall":
        print "[DEBUG] uninstall package DBUS response #" + str(dbus_res_number)
        if jsonMessage.get("payload"):
            print json.dumps(jsonMessage["payload"],sort_keys=False,indent=4)
            test_result_hash[str(dbus_res_number)] = jsonMessage["payload"]["message"]
        else:
            test_result_hash[str(dbus_res_number)] = jsonMessage["error"]
        #print json.dumps(jsonMessage["error"])
        print test_result_hash[str(dbus_res_number)]
        print "\n"

    if (appseqtests.hasMoreTests()):
        appseqtests.doNextTest(dbus_res_number)
    else:
        ft_test_complete()


    return

def ft_test_complete():
    print "Quiting ... "

    loop.quit()

    for res in test_result_hash:
        # print res
        print test_result_hash[res]
        #print (res + " : " + test_result_hash[res])
        # 1:Package installed successfully
        # 2:20
        # 3:NOT_EXISTING
        # 4:true
        # 5:Package uninstalled successfully
        # 6:19
        # 7:Package installed successfully
        # 8:Package not installed
        # 9:true
        # 10:Package installed successfully
        # 11:true
        # 12:Package uninstalled successfully

    for res in test_result_appseq_hash:
        print test_result_appseq_hash[res]
        # 1:Service Found
        # 2:Service Found
        # 3:Service Not Found
        # 4:Service Found
        # 5:Service Not Found
        # 6:Service Found
        # 7:Service Found
        # 8:Service Not Found
        # 9:Service Not Found


    unittest.main()
    return

class cmafService:
    cmaf_servicemgr_object = None
    cmaf_uimgr_object = None
    buse_systemd = None

    def __init__(self):
        try:
            self.cmaf_servicemgr_object = dbus.SessionBus().get_object(cmaf_dbus_servicemgr_name, cmaf_dbus_servicemgr_object_path)
        except dbus.DBusException:
            print ("cmaf service manager object is not available, pls check cmaf running")
            self.cmaf_servicemgr_object = None

        try:
            self.cmaf_uimgr_object = dbus.SessionBus().get_object(cmaf_dbus_uimgr_name, cmaf_dbus_uimgr_object_path)
        except dbus.DBusException:
            print ("cmaf uimgr object is not available, pls check cmaf running")
            self.cmaf_uimgr_object = None

    # Restart CMAF and wait for the launcher processes to resume
    def restart_cmaf(self) :
        os.system("systemctl restart cmaf")
        time.sleep(70)

    # Stop CMAF and wait for the launcher processes to stop
    def stop_cmaf(self) :
        print "stopping cmaf"
        os.system("systemctl stop cmaf")
        time.sleep(20)

    # Start CMAF and wait for the launcher processes to start
    def start_cmaf(self) :
        print "starting cmaf"
        os.system("systemctl start cmaf")
        time.sleep(50)

    # Crash the UI or service
    def crash_process(self, name) :
        print "crash process %s" % name
        os.system("kill -9 $(ps aux | grep '[l]auncher %s' | awk '{print $2}')" % name)
        time.sleep(10)

    def isProcessRunning(self, appName):
        procesName = appName.split('/')
        output = commands.getoutput('ps -ef | grep %s' %procesName[0])
        if '/usr/bin/launcher %s' %procesName[0] in output:
            print("%s process is running!" %procesName[0])
            return True
        else:
            return False

    def start_ui(self, canonicalId):
        if (not (self.cmaf_uimgr_object is None)):
            self.cmaf_uimgr_object.start(canonicalId)
            time.sleep(3)
            if self.isProcessRunning(canonicalId):
                return True
            else:
                return False
        else:
            return False

    def destroy_ui(self, sender_canonicalId, dest_canonicalId):
        if (not (self.cmaf_uimgr_object is None)):
            self.cmaf_uimgr_object.destroy(sender_canonicalId, dest_canonicalId)
            time.sleep(2)
        return

    def start_service(self, canonicalId):
        if (not (self.cmaf_servicemgr_object is None)):
            print( "start_service for  %s" % canonicalId)
            self.cmaf_servicemgr_object.start(canonicalId)
            time.sleep(2)
        return

    def destroy_service(self, canonicalId):
        if (not (self.cmaf_servicemgr_object is None)):
            print( "destroy_service for  %s" % canonicalId)
            self.cmaf_servicemgr_object.destroy(canonicalId)
            time.sleep(2)
        return

    def isSystemdUsed(self):
        if (self.buse_systemd is None):
            config_json = open('/mnt/flash/cmaf/config.json').read()
            config = json.loads(config_json)
            if config.get("systemd_useSystemd"):
                if config["systemd_useSystemd"] == "true":
                    self.buse_systemd = True
            else:
                 self.buse_systemd = False
        return self.buse_systemd

    def getSystemdConfiguration(self, servId, config):
        value = None
        procesName = servId.split('/')
        if (self.isSystemdUsed()):
            property = "systemctl show %s --property=\"%s\"" %(procesName[0],config)
            value = os.popen(property).read()
        return value

class AppSeqTests:
    #All appSequencer tests require requests to packageManagerService, which needs to be waiting for
    #the result from processMessage() call in order to continue to next test.
    #The test will be started after dbus_res_number >=7 and in sequential
    #The last test case needs to call ft_test_complete() if there is no need to get result from processMessage()
    nexttest = None

    def __init__(self):
        self.nexttest = self.cmaf_test_AppSeq_Install_1

    def hasMoreTests(self):
        return (not (self.nexttest is None))

    def doNextTest(self, testnum):
        if ((testnum >=7) and  (not (self.nexttest is None))):
            try:
                self.nexttest()
            except Exception, e:
                print ("AppSeqTests nexttest got exception " + str(e))
            return

    #test case 8
    def cmaf_test_AppSeq_Install_1(self):
        self.nexttest = self.cmaf_test_AppSeq_Install_fail
        print "cmaf_test_AppSeq_Install_1 test case 8 "
        print "sleep 5 secs"
        time.sleep(5)
        cmaf_checkAppSeqFile(1,test_service_id_appseq)
        print "sleep 1 sec"
        time.sleep(1)
        print "after sleep 1 sec"
        cmaf_installPackage(test_dbus_servicename, test_package_path_appseq2_fail)
        return

    #test case 9
    def cmaf_test_AppSeq_Install_fail(self):
        self.nexttest = self.cmaf_test_AppSeq_Install_Version2
        print "cmaf_test_AppSeq_Install_fail test case 9 "
        print "sleep 5 secs"
        time.sleep(5)
        cmaf_checkAppSeqFile(2,test_service_id_appseq)
        cmaf_checkAppSeqFile(3,test_service_id_appseq2)
        cmaf_checkVersion(test_package_id_appseq, "1.0")

        return

    #test case 10
    def cmaf_test_AppSeq_Install_Version2(self):
        self.nexttest = self.cmaf_test_AppSeq_Check_Version2
        print "cmaf_test_AppSeq_Install_Version2 test case 10"
        print "sleep 1 sec"
        time.sleep(1)
        cmaf_installPackage(test_dbus_servicename, test_package_path_appseq2)

        return

    #test case 11
    def cmaf_test_AppSeq_Check_Version2(self):
        self.nexttest = self.cmaf_test_AppSeq_Uninstall_1
        print "cmaf_test_AppSeq_Check_Version2 test case 11"
        print "sleep 5 secs"
        time.sleep(5)
        cmaf_checkAppSeqFile(4,test_service_id_appseq)
        cmaf_checkVersion(test_package_id_appseq, "2.0")
        print "sleep 1 sec"
        time.sleep(1)
        return

    #test case 12
    def cmaf_test_AppSeq_Uninstall_1(self):
        self.nexttest = self.cmaf_test_AppSeq_CheckFile_1
        print "cmaf_test_AppSeq_Uninstall_1 test case 12"
        cmaf_uninstallPackage(test_dbus_servicename, test_package_id_appseq)
        return

    #test case 13
    def cmaf_test_AppSeq_CheckFile_1(self):
        print "cmaf_test_AppSeq_CheckFile_1 test case 13"
        self.nexttest = self.cmaf_test_US15678_Install_BySDLM
        print "sleep 3 secs"
        time.sleep(3)
        cmaf_checkAppSeqFile(5, test_service_id_appseq)

        print "sleep 1 secs"
        time.sleep(1)
        self.nexttest()

        return

    #### following are tests for US15678 for SDLM as authorized packaging manager
    #test case 14 should succeed, service found
    #since this is for sdlm service, response will not come from processMessage
    #will check the appseqtemplate.json entry to verify
    def cmaf_test_US15678_Install_BySDLM(self):
        self.nexttest = self.cmaf_test_US15678_Uninstall_ByNonSDLM
        print "cmaf_test_US15678_Install_BySDLM test case 14"
        cmaf_installPackage(test_sdlm_servicename, test_package_path_appseq)
        print "sleep 6 secs"
        time.sleep(6)
        cmaf_checkAppSeqFile(6, test_service_id_appseq)
        self.nexttest()
        return

   #test case 15 should fail
    def cmaf_test_US15678_Uninstall_ByNonSDLM(self):
        self.nexttest = self.cmaf_test_US15678_Uninstall_BySDLM
        print "cmaf_test_US15678_Uninstall_ByNonSDLM test case 15"
        cmaf_uninstallPackage(test_nonsdlm_servicename, test_package_id_appseq)
        print "sleep 3 secs"
        time.sleep(3)
        cmaf_checkAppSeqFile(7, test_service_id_appseq)
        self.nexttest()
        return

    #test case 16 should succeed
    def cmaf_test_US15678_Uninstall_BySDLM(self):
        self.nexttest = self.cmaf_test_US15678_Install_ByNonSDLM
        print "cmaf_test_US15678_Uninstall_BySDLM test case 16"
        cmaf_uninstallPackage(test_sdlm_servicename, test_package_id_appseq)
        print "sleep 6 secs"
        time.sleep(6)
        cmaf_checkAppSeqFile(8, test_service_id_appseq)
        self.nexttest()
        return

    #test case 17 should fail
    def cmaf_test_US15678_Install_ByNonSDLM(self):
        self.nexttest = None
        print "cmaf_test_US15678_Install_ByNonSDLM test case 17"
        cmaf_installPackage(test_nonsdlm_servicename, test_package_path_appseq)
        print "sleep 3 secs"
        time.sleep(3)
        cmaf_checkAppSeqFile(9, test_service_id_appseq)
        time.sleep(1)

        ft_test_complete()

        return


######## Receiver service is setup to receive and process CMAF dbus service messages
class ReceiverObject(dbus.service.Object):
    def __init__(self, conn, object_path=test_dbus_object_path):
        dbus.service.Object.__init__(self, conn, object_path)

    @dbus.service.method("com.cisco.vss",
                         in_signature='', out_signature='')

    def Exit(self):
        loop.quit()

    # CMAF service dbus messages are received here and processed
    @dbus.service.method("com.cisco.vss",
                         in_signature='', out_signature='')
    def receive(self, strType='a', strSender='b', str1='c', str2='d'):
        print ("receive " + strType + "sender: " + strSender + " str1: "+ str1 )
        processMessage(str2)
        return

    # This method can be used to send messages on DBUS to a specified service
    @dbus.service.method("com.cisco.vss",
                         in_signature='', out_signature='')
    def send(self, strType, strSender, str1, str2):
        print ("Sent from " + strSender )
        return

class PkmgTestCase(unittest.TestCase):
    ut_result_pass = 0
    ut_result_fail = 0

    @classmethod
    def setUpClass(cls):
        print "***Start testing of cmaf_ft::packagemanager"
    @classmethod
    def tearDownClass(cls):
        print ("Totals: %d passed, %d failed, 0 skipped, 0 blacklisted" % (cls.ut_result_pass,cls.ut_result_fail))

    def setUp(self):
        print "setup"

    def test_pkmg_install(self):
        if(test_result_hash["1"] == "Package installed successfully") :
            print "PASS   : cmaf_ft::packagemanager::install"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::packagemanager::install"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["1"],"Package installed successfully")

    def test_pkmg_getinfo(self):
        if(test_result_hash["3"] == "NOT_EXISTING") :
            print "PASS   : cmaf_ft::packagemanager::getinfo"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::packagemanager::getinfo"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["3"],"NOT_EXISTING")

    def test_pkmg_checkversion(self):
        if(test_result_hash["4"] == "true") :
            print "PASS   : cmaf_ft::packagemanager::checkversion"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::packagemanager::checkversion"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["4"],"true")

    def test_pkmg_uninstall(self):
        if(test_result_hash["5"] == "Package uninstalled successfully") :
            print "PASS   : cmaf_ft::packagemanager::uninstall"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::packagemanager::uninstall"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["5"],"Package uninstalled successfully")

    def test_pkmg_getlist2(self):
        if((test_result_hash["2"]-test_result_hash["6"]) == 1) :
            print "PASS   : cmaf_ft::packagemanager::getlist"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::packagemanager::getlist"
            self.ut_result_fail += 1
        self.assertEqual((test_result_hash["2"]-test_result_hash["6"]),1)

    def tearDown(self):
        print "tearDown"
        # if(self.__class__.ut_result_pass + self.ut_result_fail == 5) :
            # print ("Totals: %d passed, %d failed, 0 skipped, 0 blacklisted" % (self.__class__.ut_result_pass,self.__class__.ut_result_fail))

class ApssTestCase(unittest.TestCase):
    ut_result_pass = 0
    ut_result_fail = 0
    @classmethod
    def setUpClass(cls):
        print "***Start testing of cmaf_ft::AppSequencer"
    @classmethod
    def tearDownClass(cls):
        print ("Totals: %d passed, %d failed, 0 skipped, 0 blacklisted" % (cls.ut_result_pass,cls.ut_result_fail))

    def setUp(self):
        print "setup"

    def test_appseq_install(self):
        if(test_result_hash["7"] == "Package installed successfully") :
            print "PASS   : cmaf_ft::AppSequencer::install"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::install"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["7"],"Package installed successfully")

    def test_appseq_install2(self):
        if(test_result_hash["8"] == "Package not installed") :
            print "PASS   : cmaf_ft::AppSequencer::install2"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::install2"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["8"],"Package not installed")

    def test_pkmg_checkversion2(self):
        if(test_result_hash["9"] == "true") :
            print "PASS   : cmaf_ft::AppSequencer::checkversion2"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::checkversion2"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["9"],"true")

    def test_appseq_install3(self):
        if(test_result_hash["10"]== "Package installed successfully") :
            print "PASS   : cmaf_ft::AppSequencer::install3"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::install3"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["10"],"Package installed successfully")

    def test_pkmg_checkversion3(self):
        if(test_result_hash["11"] == "true") :
            print "PASS   : cmaf_ft::AppSequencer::checkversion3"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::checkversion3"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["11"],"true")

    def test_pkmg_uninstall2(self):
        if(test_result_hash["12"] == "Package uninstalled successfully") :
            print "PASS   : cmaf_ft::AppSequencer::uninstall2"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::uninstall2"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_hash["12"],"Package uninstalled successfully")

    def test_appseq_install_checkfile(self):
        if(test_result_appseq_hash["1"] == service_found) :
            print "PASS   : cmaf_ft::AppSequencer::check_template_file"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSquencer::check_template_file"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["1"],service_found)

    def test_appseq_install_checkfile2(self):
        if(test_result_appseq_hash["2"] == service_found) :
            print "PASS   : cmaf_ft::AppSequencer::check_template_file2"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSquencer::check_template_file2"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["2"],service_found)

    def test_appseq_uninstall_checkfile(self):
        if(test_result_appseq_hash["3"] == service_not_found) :
            print "PASS   : cmaf_ft::AppSequencer::uninstall_check_template_file"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::uninstall_check_template_file"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["3"],service_not_found)

    def test_appseq_uninstall_checkfile2(self):
        if(test_result_appseq_hash["4"] == service_found) :
            print "PASS   : cmaf_ft::AppSequencer::uninstall_check_template_file2"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::uninstall_check_template_file2"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["4"],service_found)

    def test_appseq_uninstall_checkfile3(self):
        if(test_result_appseq_hash["5"] == service_not_found) :
            print "PASS   : cmaf_ft::AppSequencer::uninstall_check_template_file3"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::uninstall_check_template_file3"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["5"],service_not_found)

    def test_sdlm_install(self):
        if(test_result_appseq_hash["6"] == service_found) :
            print "PASS   : cmaf_ft::AppSequencer::US15678_sdlm_install"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::US15678_sdlm_install"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["6"],service_found)

    def test_nonsdlm_uninstall(self):
        if(test_result_appseq_hash["7"] == service_found) :
            print "PASS   : cmaf_ft::AppSequencer::US15678_nonsdlm_uninstall"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::US15678_nonsdlm_uninstall"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["7"],service_found)

    def test_sdlm_uninstall(self):
        if(test_result_appseq_hash["8"] == service_not_found) :
            print "PASS   : cmaf_ft::AppSequencer::US15678_sdlm_uninstall"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::US15678_sdlm_uninstall"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["8"],service_not_found)

    def test_nonsdlm_install(self):
        if(test_result_appseq_hash["9"] == service_not_found) :
            print "PASS   : cmaf_ft::AppSequencer::US15678_nonsdlm_install"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::US15678_nonsdlm_install"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_appseq_hash["9"],service_not_found)

    # US13507 AppSeq: Restart UI after it crashes
    def test_appseq_relaunch_ui1(self):
        global cmaf_servObj
        if (not cmaf_servObj.isSystemdUsed()) :
            print ("Crashing the UI for the first time..")
            cmaf_servObj.crash_process("epgapp")
            ret =  cmaf_servObj.isProcessRunning("epgapp")
        else:
            ret = True
        if (ret) :
            print "PASS   : cmaf_ft::AppSequencer::relaunch_ui1"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::relaunch_ui1"
            self.__class__.ut_result_fail += 1
        self.assertEqual(ret, True)

    # Do NOT relaunch a CORE UI App after it crashed 3 times
    # Only need to test this in non systemd mode
    def test_appseq_relaunch_ui2(self):
        global cmaf_servObj
        if (not cmaf_servObj.isSystemdUsed()) :
            print ("Crashing the UI two more times..")
            cmaf_servObj.crash_process("epgapp")
            cmaf_servObj.crash_process("epgapp")
            print ("Crashing the UI again, which should not restart it..")
            cmaf_servObj.crash_process("epgapp")
            ret =  cmaf_servObj.isProcessRunning("epgapp")
        else:
            ret = False 
        if (not ret) :
            print "PASS   : cmaf_ft::AppSequencer::relaunch_ui2"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::relaunch_ui2"
            self.__class__.ut_result_fail += 1
        self.assertEqual(ret, False)

    # Do NOT relaunch a non-CORE UI App
    # Only need to test this in non systemd mode
    def test_appseq_relaunch_ui3(self):
        global cmaf_servObj
        if (not cmaf_servObj.isSystemdUsed()) :
            patch_ui_manifest('s%"application-type": "CORE"%"application-type": ""%g')
            cmaf_servObj.restart_cmaf()
            print "Crashing a non-CORE UI, which should not restart"
            cmaf_servObj.crash_process("epgapp")
            ret =  cmaf_servObj.isProcessRunning("epgapp")
            patch_ui_manifest('s%"application-type": ""%"application-type": "CORE"%g')
            cmaf_servObj.restart_cmaf()
            # initialize cmaf_servObj again after restarting cmaf
            cmaf_servObj = cmafService()
        else:
            ret = False
        if (not ret) :
            print "PASS   : cmaf_ft::AppSequencer::relaunch_ui3"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::AppSequencer::relaunch_ui3"
            self.__class__.ut_result_fail += 1
        self.assertEqual(ret, False)

    def tearDown(self):
        print "tearDown"
        # if(self.__class__.ut_result_pass + self.ut_result_fail == 12) :
            # print ("Totals: %d passed, %d failed, 0 skipped, 0 blacklisted" % (self.__class__.ut_result_pass,self.__class__.ut_result_fail))

class SystemdTestCases(unittest.TestCase):
    sd_result_pass = 0
    sd_result_fail = 0
    global cmaf_servObj

    @classmethod
    def setUpClass(cls):
        print "***Start testing of cmaf_ft::SystemdTest"
        try:
            pkmgr_object = session_bus.get_object(cmaf_dbus_servicename,cmaf_dbus_object_path)
            print ("cmaf_ft::systemdtest install package" + test_packagepath_onstopstuck + '\n')
            message= "{ \"what\": \"install\", \"params\" : { \"url\" : \"" + test_packagepath_onstopstuck + "\" } }"
            pkmgr_object.receive("type", test_dbus_servicename, test_dbus_service_method, message)
            time.sleep(6)
        except dbus.DBusException:
            print ("cmaf package mgr object is not available pls check cmaf running")
            pkmgr_object = None

    @classmethod
    def tearDownClass(cls):
        print ("Totals: %d passed, %d failed, 0 skipped, 0 blacklisted" % (cls.sd_result_pass,cls.sd_result_fail))

    @classmethod
    def uninstall_test_package(cls):
        try:
            pkmgr_object = session_bus.get_object(cmaf_dbus_servicename,cmaf_dbus_object_path)
            pkgId = test_onstopstuck_serviceId.split('/')
            print ("cmaf_ft::systemdtest uninstall package" + pkgId[0] + '\n')
            message= "{ \"what\": \"uninstall\", \"params\" : { \"packageId\" : \"" + pkgId[0] + "\" } }"
            pkmgr_object.receive("type", test_dbus_servicename, test_dbus_service_method, message)
            time.sleep(2)
        except dbus.DBusException:
            print ("cmaf package mgr object is not available pls check cmaf running")
            pkmgr_object = None

    def setUp(self):
        print "setup"

    def test_systemd_1_startService(self):
        if (cmaf_servObj.isSystemdUsed()) :
            if (cmaf_servObj.isProcessRunning(test_systemd_serviceId)):
                cmaf_servObj.destroy_service(test_systemd_serviceId)
            cmaf_servObj.start_service(test_systemd_serviceId)
            ret =  cmaf_servObj.isProcessRunning(test_systemd_serviceId)
        else:
            ret = True
        if (ret):
            print "PASS   : cmaf_ft::SystemdTest::startService"
            self.__class__.sd_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::SystemdTest::startService"
            self.__class__.sd_result_fail += 1
        self.assertEqual(ret, True)

    def test_systemd_2_restartServiceOnFailure(self):
        if (cmaf_servObj.isSystemdUsed()) :
            if (not cmaf_servObj.isProcessRunning(test_systemd_serviceId)):
                cmaf_servObj.start_service(test_systemd_serviceId)
            cmaf_servObj.crash_process("SampleLibPid")
            ret =  cmaf_servObj.isProcessRunning(test_systemd_serviceId)
        else:
            ret = True
        if (ret):
            print "PASS   : cmaf_ft::SystemdTest::restartService"
            self.__class__.sd_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::SystemdTest::restartService"
            self.__class__.sd_result_fail += 1
        self.assertEqual(ret, True)


    def test_systemd_3_stopService(self):
        if (cmaf_servObj.isSystemdUsed()) :
            if (not cmaf_servObj.isProcessRunning(test_systemd_serviceId)):
                cmaf_servObj.start_service(test_systemd_serviceId)
            cmaf_servObj.destroy_service(test_systemd_serviceId)
            ret = not cmaf_servObj.isProcessRunning(test_systemd_serviceId)
        else:
            ret = True
        if (ret):
            print "PASS   : cmaf_ft::SystemdTest::stopService"
            self.__class__.sd_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::SystemdTest::stopService"
            self.__class__.sd_result_fail += 1
        self.assertEqual(ret, True)

    def test_systemd_3a_getServiceConfigWantsAfter(self):
        if (cmaf_servObj.isSystemdUsed()) :
            # Service does not need to be running when doing the following tests
            self.assertEqual(os.popen("systemctl show TestServiceOnStopStuck --property=Wants").read().split('=', 1)[1].split(" ", 1)[0], "AppSeqService.service")
            self.assertEqual(os.popen("systemctl show TestServiceOnStopStuck --property=After").read().split('=', 1)[1].split(" ", 1)[0], "AppSeqService.service")

        print "PASS   : cmaf_ft::SystemdTest::getServiceConfigWantsAfter"
        self.__class__.sd_result_pass += 1

    def test_systemd_3b_getServiceConfigExternal(self):
        if (cmaf_servObj.isSystemdUsed()) :
            # TestServiceOnStopStuck application-type is EXTERNAL, User/Group cannot be overwritten
            self.assertEqual(os.popen("systemctl show TestServiceOnStopStuck --property=User").read().split('=', 1)[1].split("\n", 1)[0], "")
            self.assertEqual(os.popen("systemctl show TestServiceOnStopStuck --property=Group").read().split('=', 1)[1].split("\n", 1)[0], "")

        print "PASS   : cmaf_ft::SystemdTest::getServiceConfigExternal"
        self.__class__.sd_result_pass += 1


    def test_systemd_3c_getServiceConfigCore(self):
        if (cmaf_servObj.isSystemdUsed()) :
            # SampleLibPid application-type is CORE, User/Group can be overwritten
            self.assertEqual(os.popen("systemctl show SampleLibPid --property=User").read().split('=', 1)[1].split("\n", 1)[0], "cmafsvc")
            self.assertEqual(os.popen("systemctl show SampleLibPid --property=Group").read().split('=', 1)[1].split("\n", 1)[0], "cmaf")

        print "PASS   : cmaf_ft::SystemdTest::getServiceConfigCore"
        self.__class__.sd_result_pass += 1

    def test_systemd_3d_stop_Bad_Service(self):
        if (cmaf_servObj.isSystemdUsed()) :
            if ((not cmaf_servObj.isProcessRunning(test_onstopstuck_serviceId)) ):
                cmaf_servObj.start_service(test_onstopstuck_serviceId)
                if (not cmaf_servObj.isProcessRunning(test_onstopstuck_serviceId)):
                    print "TestServiceOnStopStuck is not running"
                    ret = False
                else:
                    cmaf_servObj.destroy_service(test_onstopstuck_serviceId)
                    time.sleep(15)
                    ret = not cmaf_servObj.isProcessRunning(test_onstopstuck_serviceId)
            else:
                cmaf_servObj.destroy_service(test_onstopstuck_serviceId)
                time.sleep(15)
                ret = not cmaf_servObj.isProcessRunning(test_onstopstuck_serviceId)
        else:
            ret = True
        if (ret):
            print "PASS   : cmaf_ft::SystemdTest::stopBadService"
            self.__class__.sd_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::SystemdTest::stopBadService"
            self.__class__.sd_result_fail += 1
        self.assertEqual(ret, True)

    def test_systemd_4_allServicesStoppedOnCmafExit(self):
        global cmaf_servObj

        if (not cmaf_servObj.isProcessRunning(test_onstopstuck_serviceId)):
            cmaf_servObj.start_service(test_onstopstuck_serviceId)

        cmaf_servObj.stop_cmaf()
        launchers = os.popen("ps -ef | grep launcher ").read().count("/usr/bin/launcher")
        print (" number of launcher processes still alive %d " % launchers)
        if (launchers > 0):
            ret = False
        else:
            ret = True
        cmaf_servObj.start_cmaf()
        # initialize cmaf_servObj again after restarting cmaf
        cmaf_servObj = cmafService()

        self.__class__.uninstall_test_package()

        if (ret):
            print "PASS   : cmaf_ft::SystemdTest::checkServicesStopped"
            self.__class__.sd_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::SystemdTest::checkServicesStopped"
            self.__class__.sd_result_fail += 1
        self.assertEqual(ret, True)


    def tearDown(self):
        print "tearDown"

class UiMgrTestCase(unittest.TestCase):
    ut_result_pass = 0
    ut_result_fail = 0

    @classmethod
    def setUpClass(cls):
        print "***Start testing of cmaf_ft::uimanager"
    @classmethod
    def tearDownClass(cls):
        print ("Totals: %d passed, %d failed, 0 skipped, 0 blacklisted" % (cls.ut_result_pass,cls.ut_result_fail))

    def setUp(self):
        print "setup"

    def test_uimgr_destroy_diffPackage(self):
        if(test_result_uimanager_hash["1"] == "Success! App from diff package not destroyed") :
            print "PASS   : cmaf_ft::uimanager::destroy_diffPackage"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::uimanager::destroy_diffPackage"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_uimanager_hash["1"],"Success! App from diff package not destroyed")

    def test_uimgr_destroy_samePackage(self):
        if(test_result_uimanager_hash["2"] == "Success! App from same package destroyed") :
            print "PASS   : cmaf_ft::uimanager::destroy_samePackage"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::uimanager::destroy_samePackage"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_uimanager_hash["2"],"Success! App from same package destroyed")

    def test_uimgr_start(self):
        if(test_result_uimanager_hash["3"] == "Start ui successfully") :
            print "PASS   : cmaf_ft::uimanager::start"
            self.__class__.ut_result_pass += 1
        else:
            print "FAIL!   : cmaf_ft::uimanager::start"
            self.__class__.ut_result_fail += 1
        self.assertEqual(test_result_uimanager_hash["3"],"Start ui successfully")

    def tearDown(self):
        print "tearDown"

#### main
if __name__ == '__main__':
    dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)

    # Setup the dbus session and receiver service
    session_bus = dbus.SessionBus()
    busname = dbus.service.BusName(test_dbus_servicename, session_bus)
    object = ReceiverObject(busname)
    try:
        # newbus = dbus.SessionBus()
        cmaf_pkmgr_object = session_bus.get_object(cmaf_dbus_servicename,cmaf_dbus_object_path)
    except dbus.DBusException:
        print ("cmaf package mgr object is not available pls check cmaf running")
        cmaf_pkmgr_object = None
    #global var
    dbus_res_number = 0
    test_result_hash = {}
    test_result_appseq_hash = {}
    test_result_uimanager_hash = {}
    appseqtests = AppSeqTests()
    cmaf_servObj = cmafService()


    gobject.timeout_add(1000, run_tests)
    #gobject.timeout_add(1000,unittest.main)

    #Setup the dbus event loop
    loop = gobject.MainLoop()
    loop.run()
