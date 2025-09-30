from framework import pan_unittest
from framework.pan_wrapper import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import CPE
import urllib2
import unittest2

from xml.dom import minidom
doc = minidom.getDOMImplementation().createDocument(None, None, None)

class GeneralTests(pan_unittest.PanTestCase):
    
    '''
    classdocs
    '''
    
    def _startToInform(self):
        active_pan_wrapper.init(self._acs.url)
        test_logger.debug('init sent')
        return self.cpe.waitForInform()
        
    def recurseParameterNames(self, param):
        paramNames=self.cpe.GetParameterNames(param, True)
        #self.assertNotEqual(len(paramNames),0)
        for nextParam in paramNames:
            self.assertNotEqual(param, nextParam[0])
            self.assertEqual(param, nextParam[0][:len(param)])
            if nextParam[0][-1:]=='.':
                self.recurseParameterNames(nextParam[0])
            else:
                self.cpe.GetParameterValues([nextParam[0]])

    def testRecurseParamNames(self):
        self._startToInform()
        self.recurseParameterNames(u"Device.")


if __name__ == '__main__':
     unittest2.main(verbosity=2)
        
        
        
 
        
        
        
        
