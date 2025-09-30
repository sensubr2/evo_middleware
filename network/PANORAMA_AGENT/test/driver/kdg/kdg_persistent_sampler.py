from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import *
from kdgTestCase import KDGTestCase
from time import sleep

class KDGPersistentSampler(KDGTestCase):

    def setUp(self):
        super(KDGPersistentSampler, self).setUp()
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.proxy.setDefaultValues({'num_instances':3})
        self.cfgRecovery = active_pan_wrapper.updateConfigFile([('sampler','interval',1),
                                                                ('sampler','capacity',20),
                                                                ('sampler','flush_interval',5),
                                                                ('qoe_sampler','logging_interval',1)])
        self._startToInform()

    def tearDown(self):
        active_pan_wrapper.updateConfigFile(revert=self.cfgRecovery)
        super(KDGPersistentSampler, self).tearDown()

    def testTermBeforeFull(self):
        '''Sanity test - just follow log'''
        active_pan_wrapper.proxy.setDefaultValues({'int':1,'string':'TEST1'})
        self.cpe.close_conn()
        sleep(7)
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.waitForInform()
        test_logger.debug('before boot')
        self.cpe.GetParameterValues([('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.Log.')])
        self.cpe.close_conn()
        active_pan_wrapper.term()
        active_pan_wrapper.proxy.setDefaultValues({'int':2,'string':'TEST2'})
        self._startToInform()
        test_logger.debug('after boot')
        self.cpe.GetParameterValues([('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.Log.')])
        self.cpe.close_conn()
        sleep(3)
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.waitForInform()
        test_logger.debug('continue logging')
        self.cpe.GetParameterValues([('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.Log.')])
        
        
        
