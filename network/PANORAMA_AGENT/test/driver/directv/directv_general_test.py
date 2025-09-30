from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import *
import urllib2
import unittest2
from time import sleep
from urlparse import urlparse

class DTVGeneralTests(pan_unittest.PanTestCase):
    
    '''
    classdocs
    '''
    
    def _startToInform(self):
        active_pan_wrapper.updateConfigFile(('files','default_storage_dir','/NDS/config/'))
        if active_pan_wrapper.isInit:
            active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        else:
            active_pan_wrapper.init(self.acs.url)
        test_logger.debug('init sent')
        return self.cpe.waitForInform()
        
    def test_1(self):
        self._startToInform()
        active_pan_wrapper.proxy.sampler_put()
        active_pan_wrapper.proxy.sampler_put()
        active_pan_wrapper.proxy.sampler_put()
        active_pan_wrapper.proxy.sampler_put()
        active_pan_wrapper.proxy.sampler_put()
        values =  self.cpe.GetParameterValues(['Device.'])
        self.cpe.close_conn()
        
    @classmethod
    def tearDownClass(cls):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sleep(10)

if __name__ == '__main__':
     unittest2.main(verbosity=2)
        
        
        
 
        
        
        
        
