import random
import framework
import os
import subprocess
import time
import socket
import xmlrpclib, httplib

from framework.pan_const import *
from time import sleep

from driver import Driver
from xmlrpclib import ServerProxy


class ConnectionClosedTransport(xmlrpclib.Transport):
    def send_host(self, connection, host):
        connection.putheader('Connection', 'close')

class DriverXMLRPC(Driver):
    runLevel=6
    isInit=False
    
    def __init__(self, **kwargs):
        self.debug = None
        if kwargs.has_key('verbose'):
            self.debug = 1
        self.server_port = random.randint(1025, 10000)
        self.localIp = "127.0.0.1"
        self.url = 'http://'+self.localIp+':' + str(self.server_port)
        if kwargs.has_key('url'):
            self.url = kwargs['url']
        if self.debug:
            print 'XMLRPC url is:',self.url
        
        self.proxy = None
        self.runLevel = SYSINIT_SHUTDOWN
        self.isLocal = self.url.find(self.localIp) > -1
            
        try:
            connection_closed_transport = ConnectionClosedTransport()
            self.proxy = ServerProxy(self.url, transport = connection_closed_transport)
            self.__methodsDict = {'TERM':self.proxy.pan_term,
                                'INIT':self.proxy.pan_init,
                                'CONN_REQUEST':self.proxy.cnr,
                                'SLEEP':self.proxy.sleep,
                                'VAL_CHANGE':None,
                                'EXIT':None}
        except IOError, err:
            self.logger.debug('Exception caught when trying to open server proxy at URI' + self.uri)
            self.logger.debug(err)
        
        try:
            os.mkdir('test_logs')
        except:
            pass
        
        run_path =  os.environ.get('run_path')
        if run_path is not None :
            self.log_file=open('test_logs/panorama_log', 'w')
            
            isInit=False
            if os.environ.get('LOCAL') is not None:
                cmd = 'run.sh -l %s' %(str(self.server_port))
            else :
                cmd = 'run.sh %s' %(str(self.server_port))
            if self.debug:
                print 'cmd is ' + cmd
            self.pan_process=subprocess.Popen(cmd, shell=True, cwd=run_path, stdin=subprocess.PIPE, stdout=self.log_file)
            time.sleep(2)
        else:
            connected=False
            remaining_attempts=6
            sleep_time=30
            while not connected:
                try:
                    self.echo("starting tests")
                    connected=True
                except:
                    remaining_attempts=remaining_attempts-1
                    if remaining_attempts<0:
                        raise Exception()
                    sleep(sleep_time)
                    sleep_time=sleep_time*2
        
        self.cfg_dict = getDefaultCfg()

        if self.isLocalTest():            
            #pick a random port to be used by CNR
            s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            s.bind((self.localIp,0))
            self.updateConfigFile(('cwmp','conn_req_port',s.getsockname()[1]))
            s.close()

    def init(self, acs_url = None):
        assert self.proxy is not None, 'proxy not initialized'
        self.isInit=True
        attrCodes=self.proxy.get_attributes()
        for pair in attrCodes.items():
            attrCodes[pair[0]] = str(pair[1])
        attrD = {attrCodes['PANMW_ATTR_CODE_S_CFG_FILE']:'pan.cfg'}
        
        if acs_url is not None:
            self.updateConfigFile(('cwmp_acs','default_url',acs_url))
        
        self.proxy.pan_init(attrD)
    
    def removeLiveFiles(self):
        assert self.proxy is not None, 'proxy not initialized'
        self.proxy.remove_files()

    def removeDMFile(self):
        assert self.proxy is not None, 'proxy not initialized'
        self.proxy.remove_dmFile()

    def restoreDMFile(self):
        assert self.proxy is not None, 'proxy not initialized'
        self.proxy.restore_dmFile()

            
    def configureStubs(self):
        assert self.proxy is not None, 'proxy not initialized'
        self.proxy.configure_stubs()
    def isLocalTest(self):
        return self.isLocal

    class RevertCfgUpdateObj:
        def __init__(self):
            self.newSections = []
            self.newKeywords = []
            self.prevValues = []

    def updateConfigFile(self, val=[], revert=None):
        '''updates the local config dictionary and syncs it with PAN config file
        val - tuple(section,keyword,value) or list of such tuples
        revertObj - reverting the effects of a previous update action
        '''

        if revert is not None:            
            for s,k in revert.newKeywords:
                self.cfg_dict[s].pop(k)
            for s,k,v in revert.prevValues:
                self.cfg_dict[s][k] = v
            for s in revert.newSections:
                self.cfg_dict.pop(s)
                
        revertObj=self.RevertCfgUpdateObj()
                
        if type(val) != list:
            val = [val]
        for t in val:
            try:
                sectionD = self.cfg_dict[t[0]]
            except:
                sectionD = {}
                revertObj.newSections.append(t[0])

            try:
                prevVal = sectionD[t[1]]
                revertObj.prevValues.append((t[0],t[1],prevVal))
            except:
                revertObj.newKeywords.append((t[0],t[1]))

            sectionD[t[1]] = t[2]
            self.cfg_dict[t[0]] = sectionD

        string_flow=''
        for item in self.cfg_dict.items():
            string_flow += '['+item[0] + ']\n'
            for t in item[1].items():
                if type(t[1]) == str:
                    t=(t[0],'"'+t[1]+'"')
                string_flow +=  t[0] + '=' + str(t[1]) + '\n'
        self.proxy.update_config(string_flow)
        return revertObj

    def panMwInit(self): #for projects when adapter's code is part of panorama, but have no runlevel
        assert self.proxy is not None, 'proxy not initialized'
        self.isInit = True
        return self.proxy.pan_mw_init()
        
    def panMwTerm(self): #for projects when adapter's code is part of panorama, but have no runlevel
        assert self.proxy is not None, 'proxy not initialized'
        self.isInit = False
        return self.proxy.pan_mw_term()
        
    def panApiInit(self):
        assert self.proxy is not None, 'proxy not initialized'
        return self.proxy.api_init()
        
    def panApiTerm(self):
        assert self.proxy is not None, 'proxy not initialized'
        return self.proxy.api_term()

    def panApiReportEPGVersion(self, ver):
        assert self.proxy is not None, 'proxy not initialized'
        return self.proxy.api_report_epg_version(ver)

    def panApiReportOSD(self, osdID):
        assert self.proxy is not None, 'proxy not initialized'
        return self.proxy.api_report_osd(osdID)
        
    def setRunLevelRequest(self, runLevel):
        assert self.proxy is not None, 'proxy not initialized'
        if self.runLevel != runLevel:
            self.runLevel = runLevel
            self.runLevelStatus = self.proxy.set_run_level(runLevel)
        return self.runLevelStatus
    
    def setTime(self):
        assert self.proxy is not None, 'proxy not initialized'
        tmp = self.proxy.set_time()
        time.sleep(0.5)
        return tmp

    def term(self):
        assert self.proxy is not None, 'proxy not initialized'
        rv=None
        try:
            rv = self.setRunLevelRequest(6)
            self.removeLiveFiles() 
        except:
            self.isInit=False
            rv = self.proxy.pan_term()
        return rv
        
    def kill(self):
        assert self.proxy is not None, 'proxy not initialized'
        try:
            self.proxy.kill()
        except:
            pass
        
    
    def getRemoteXMLRPCMethods(self):
        assert self.proxy is not None, 'proxy not initialized'
        try :
            return self.proxy.system.listMethods()
        except:
            self.logger.debug('Cannot get list of methods exposed by RPC server')
            return None
        
    def sendDict(self,d):
        assert self.proxy is not None, 'proxy not initialized'
        key_list = d.keys()
        assert len(key_list) == 1, 'Error'
        if self.debug:
            print 'key:', key_list[0]
        method = self.__methodsDict.get(key_list[0])
        method(d[key_list[0]])
    
    def echo(self, m):
        assert self.proxy is not None, 'proxy not initialized'
        self.proxy.echo(m)
    
    def reboot(self, msg=None, auto_init=True):
        assert self.proxy is not None, 'proxy not initialized'
        self.term()
        if auto_init:
            self.init()
        
    def notifyValueChanged(self, param, newvalue):
        assert self.proxy is not None, 'proxy not initialized'
        d = {}
        d[param] = newvalue
        return self.proxy.value_changed(d)


