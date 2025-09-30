import unittest2
import fw_common
import os

from acs_http import acs_http
from CPE import CPE
from framework import active_pan_wrapper
from time import sleep

TEST_LEVEL_NONE=0
TEST_LEVEL_ACS_INIT=1
TEST_LEVEL_ACS_READY=2
TEST_LEVEL_PAN_CONFIGURED=3
TEST_LEVEL_PAN_STUBBED=4
TEST_LEVEL_PAN_RUN=5
TEST_LEVEL_PAN_CONNECTED=6
 

class PanTestCase(unittest2.TestCase):
    #Singleton
    _acs = acs_http()
    _cpe = CPE(_acs)
    _testLevel = TEST_LEVEL_ACS_INIT
    _dirty = 0
    _dirtyId = 0
    _initedACS = 0 #right now, for evolution only
    lastInformResponse = None
      
    def getAcsURL(self):
        return PanTestCase._acs.url
#####################
# Class methods
#####################

    @classmethod
    def resetAcs(cls, urlString = "",port = -1):
        if port>0 :
            PanTestCase._acs = acs_http((urlString,port),False)
        else:
            PanTestCase._acs = acs_http()
        PanTestCase._cpe = CPE(PanTestCase._acs)
##########################
# Defaul setUp & teaDown
##########################
    def setUp(self):
        fw_common.setLogFile(self.id())
        active_pan_wrapper.echo('~~~~START_'+ self.id())
        active_pan_wrapper.updateConfigFile(('cwmp_acs','default_url',self.getAcsURL()))
        PanTestCase._acs.start_serving()
        self.cpe = PanTestCase._cpe
        self.acs=PanTestCase._acs

    def tearDown(self):
        active_pan_wrapper.echo('~~~~END_'+ self.id())
        if self.cpe is not None:
            try:
                self.cpe.close_conn()
            except BaseException, e:
                pass
            self.cpe = None
        PanTestCase._acs.stop_serving()
        fw_common.closeLogFile()


    def init_TEST(self):
        fw_common.setLogFile(self.id())
        active_pan_wrapper.echo('~~~~START_'+ self.id())
        self.cpe = PanTestCase._cpe
        self.acs = PanTestCase._acs
        
    def term_TEST(self):
        fw_common.setLogFile(self.id())
        active_pan_wrapper.echo('~~~~END_'+ self.id())
    
#######################################
# Initators & Terminators #
#######################################
# Notes:
# 1. This functions doesn't check & change the state, they are assuming
# they are called in the right time, and the state is changed by
# someone else.

    @classmethod
    def _init_ACS_CPE_DEFAULT(cls):
        _acs = acs_http()
        _cpe = CPE(_acs)
    @classmethod
    def _term_ACS_CPE_DEFAULT(cls):
        _acs = none
        _cpe = none
    @classmethod
    def _init_ACS_SERVING(cls):
        PanTestCase._acs.start_serving()
    @classmethod
    def _term_ACS_SERVING(cls):
        PanTestCase._acs.stop_serving()
    @classmethod
    def _init_CONFIG_FILE(cls):
        active_pan_wrapper.updateConfigFile(('cwmp_acs','default_url',self.getAcsURL()))
    @classmethod
    def _term_CONFIG_FILE(cls):
        active_pan_wrapper.removeLiveFiles()
        pass
    @classmethod
    def _init_CONFIG_STUBS(cls):
        active_pan_wrapper.configureStubs()
    @classmethod
    def _term_CONFIG_STUBS(cls):
        pass
    @classmethod
    def _init_PAN(cls):
        raise Exception("Not supported, need to be implemented by MW specific code")
    @classmethod
    def _term_PAN(cls):
        raise Exception("Not supported, need to be implemented by MW specific code")
    @classmethod
    def _init_CONNECTION(cls):
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        lastInformResponse = self.cpe.waitForInform()
    @classmethod
    def _term_CONNECTION(cls):
        self.cpe.close_conn()
    @classmethod    
    def _moveTestLevel(cls,isUp):
        x=_testLevel
        if isUp:
            if x == TEST_LEVEL_NONE :
                _init_ACS_CPE_DEFAULT()
                _testLevel = TEST_LEVEL_ACS_INIT 
            elif x == TEST_LEVEL_ACS_INIT :
                _init_ACS_SERVING()
                _testLevel = TEST_LEVEL_ACS_READY
            elif x == TEST_LEVEL_ACS_READY:
                _init_CONFIG_FILE()
                _testLevel = TEST_LEVEL_PAN_CONFIGURED
            elif x == TEST_LEVEL_PAN_CONFIGURED:
                _init_CONFIG_STUBS()
                _testLevel = TEST_LEVEL_PAN_STUBBED
            elif x == TEST_LEVEL_PAN_STUBBED:
                _init_PAN()
                _cpe.waitForInform()
                _testLevel = TEST_LEVEL_PAN_CONNECTED
            elif x == TEST_LEVEL_PAN_RUN:
                _init_CONNECTION()
                _testLevel = TEST_LEVEL_PAN_CONNECTED
        else: # not isUp
            if x == TEST_LEVEL_ACS_INIT:
                _term_ACS_CPE_DEFAULT()
                _testLevel = TEST_LEVEL_NONE
            elif x == TEST_LEVEL_ACS_READY :
                _term_ACS_SERVING()
                _testLevel = TEST_LEVEL_ACS_INIT
            elif x == TEST_LEVEL_PAN_CONFIGURED:
                _term_CONFIG_FILE()
                _testLevel = TEST_LEVEL_ACS_READY
            elif x == TEST_LEVEL_PAN_STUBBED:
                _term_CONFIG_STUBS()
                _testLevel = TEST_LEVEL_PAN_CONFIGURED
            elif x == TEST_LEVEL_PAN_RUN:
                _term_PAN()
                _testLevel = TEST_LEVEL_PAN_STUBBED
            elif x == TEST_LEVEL_PAN_CONNECTED:
                _term_CONNECTION()
                _term_ACS_SERVING() # cleaning ACS queue 1/2
                _init_ACS_SERVING() # cleaning ACS queue 2/2
                _testLevel = TEST_LEVEL_PAN_RUN
            elif x == TEST_LEVEL_NONE:
                raise Exception('Dirty flag cannot be handled')
    @classmethod
    def changeTestLevelCls(cls, newLevel, ignoreDirties = 0, dirtyId = 0):
        lastInformResponse = None
        ## there is dirty, and either the ignoreDirties don't cover it, or the dirtyId doesn't help.
        ## note: dirtyId can be anything, not just a number
        #while (_dirty and ((ignoreDirties | _dirty != ignoreDirties) or (dirtyId != _dirtyId and dirtyId))):
        #    self._moveTestLevel(false)
        while(newLevel!=_testLevel):
            if _testLevel<newLevel:
                self._moveTestLevel(true)
            else:
                self._moveTestLevel(false)
        return lastInformResponse
    @classmethod
    def reportTestLevelCls(cls, nowLevel, reportDirties = 0, reportDiryId = 0):
        _testLevel = nowLevel
        _dirty = reportDirties
        _dirtyId = reportDiryId
                
    def changeTestLevel(self, newLevel):
        self.changeTestLevelCls(newLevel)
        
    def reportTestLevel(self, newLevel):
        self.reportTestLevelCls(newLevel)
        
#########################
# Common test functions #
#########################

    def _verifyInformEvents(self, expected, informEnv):
        tmpExpected = expected[:]
        tmpExpected.sort()
        actual = [x['EventCode'] for x in informEnv['cwmp:Inform']['Event']['EventStruct']]
        actual.sort()
        self.assertEqual(tmpExpected, actual)
