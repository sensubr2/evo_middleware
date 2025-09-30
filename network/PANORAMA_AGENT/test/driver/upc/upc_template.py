from framework import pan_unittest
from framework import active_pan_wrapper
from framework import fw_common
from framework.fw_common import test_logger
from framework.CPE import CPE
from framework.pan_const import *

import os
import re
import time
import urllib2
import unittest2
import inspect
import upc_decision_rules

from xml.dom import minidom
from fusion.status import *
from stubs.default_values import *
from stubs.utils import *

doc = minidom.getDOMImplementation().createDocument(None, None, None)

class __TESTCLASSNAME__(pan_unittest.PanTestCase):

    def __init__(self, methodName='runTest'):
        super(__TESTCLASSNAME__, self).__init__(methodName)
        if os.environ.get('TRANSPORT'):
            from framework.fw_common import active_pan_wrapper
        self.cfg_dict = getDefaultCfg()

    def _startToInform(self, SetTime=True):
        if active_pan_wrapper.runLevel==6:
            active_pan_wrapper.configureStubs()
            active_pan_wrapper.updateConfigFile(('generic','dm_file_name','/NDS/config/Fusion_DM.csv'))
            active_pan_wrapper.updateConfigFile(('cwmp_acs','default_url',self.getAcsURL()))
            test_logger.debug('trying to move  INIT ring level')
            status = active_pan_wrapper.setRunLevelRequest(SYSINIT_INITIALIZE)
            self.assertEqual(status, SYSINIT_STATUS_OK)
            test_logger.debug('moved to INIT ring level')
            active_pan_wrapper.setTime()
            time.sleep(2)
            status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PREPARE)
            self.assertEqual(status, SYSINIT_STATUS_OK)
            test_logger.debug('moved to PREPARE ring level')
            status = active_pan_wrapper.setRunLevelRequest(SYSINIT_ACTIVE)
            self.assertEqual(status, SYSINIT_STATUS_OK)
            active_pan_wrapper.proxy.call_cb(4, PREFS_API_TERMINAL_HDMI_STATE_UNDEF)
            active_pan_wrapper.proxy.call_cb(6, PREFS_API_SYSTEM_STATE_NOTIFICATION_ACTIVE)
            test_logger.debug('moved to ACTIVE ring level')
            status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PVR)
            self.assertEqual(status, SYSINIT_STATUS_OK)
            test_logger.debug('moved to PVR ring level')
            self.cpe.waitForInform()

        
    @classmethod
    def setUpClass(cls):
        pan_unittest.PanTestCase._acs.start_serving()
        #pan_unittest.PanTestCase._cpe = CPE(pan_unittest.PanTestCase._acs)
   
    @classmethod
    def tearDownClass(cls):
        #if pan_unittest.PanTestCase._cpe is not None:
            #try:
                #pan_unittest.PanTestCase._cpe.close_conn()
            #except BaseException, e:
                #pass
            #pan_unittest.PanTestCase._cpe = None
        pan_unittest.PanTestCase._acs.stop_serving()
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.echo("~~~~DONE_TESTING")
        active_pan_wrapper.configureStubs()
    
    def setUp(self):
        fw_common.setLogFile(self.id())
        active_pan_wrapper.echo('~~~~START_'+ self.id())
        self.cpe = pan_unittest.PanTestCase._cpe
        self.acs=pan_unittest.PanTestCase._acs
        
    def tearDown(self):
        active_pan_wrapper.echo('~~~~END_'+ self.id())
        fw_common.closeLogFile()
    
    def configureStubs(self, testMethod, methodName):
    	shouldPass = True
        if testMethod.__dict__.has_key('stubs_values'):
              #At this stage, we set the values of the stubs this test is depending on
              #for stub_spec in thisMethod.__dict__['stubs_values']:
              #    returnStat = stub_spec
              stubs_dic =  testMethod.__dict__['stubs_values']
              #Set the result of the test to be 'Ok' by default
              #If a stub is configured so that the test should fail, override the value
              for symbol in stubs_dic.keys():
                  for param_dic in stubs_dic[symbol]['PARAMS']:
                        if param_dic['PARAM_NAME'] == 'RETURN':
                            active_pan_wrapper.proxy.set_stub_return_param(symbol, param_dic['TYPE'],str(param_dic['VALUE']))
                            test_logger.debug('Return value of stub %s set to %#x' %(symbol, param_dic['VALUE']))
                        else :
                            serializedParam = SerializeParamList(param_dic['VALUE'])
                            active_pan_wrapper.proxy.set_stub_out_param(symbol, 
                                                                        param_dic['TYPE'],
                                                                           param_dic['PARAM_NAME'],
                                                                        serializedParam,
                                                                        len(param_dic['VALUE']),
                                                                        isinstance(param_dic['VALUE'][0], dict))
                            test_logger.debug('Parameter %s of stub %s set to %s' %(param_dic['PARAM_NAME'], symbol, serializedParam))
                            
              o = re.search('test_.*_GetVal_(.*)_.*', methodName)
              decision_rule_func_name = o.group(1) + '_Get_Decision_Rule'
              test_logger.debug('Decision rule function : %s' %(decision_rule_func_name))
              try:
              	decision_rule = getattr(upc_decision_rules, decision_rule_func_name)
              	shouldPass = decision_rule(stubs_dic)
              except AttributeError:
              	shouldPass = upc_decision_rules.Default_Get_Decision_Rule(stubs_dic)
              	
        return shouldPass
    
    def dummy(self):
        pass

