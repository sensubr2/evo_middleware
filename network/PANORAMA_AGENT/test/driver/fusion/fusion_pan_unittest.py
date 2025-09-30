from framework import pan_unittest
from framework import active_pan_wrapper
from framework import fw_common
from framework.fw_common import test_logger
from framework.CPE import CPE
from framework.pan_const import *
from framework.pan_unittest import *

from fusion.status import *

class FusionPanTestCase(pan_unittest.PanTestCase):   
    '''
    classdocs
    '''
    @classmethod
    def _init_PAN(cls):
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
        
 
    @classmethod
    def _term_PAN(cls):
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()


    #temporarly here, should be move to pan_unittest when done with transition
    def setUp(self):
        fw_common.setLogFile(self.id())
        active_pan_wrapper.echo('~~~~START_'+ self.id())
        self.cpe = pan_unittest.PanTestCase._cpe
        self.acs = pan_unittest.PanTestCase._acs

    #temporarly here, should be move to pan_unittest when done with transition
    def tearDown(self):
        active_pan_wrapper.echo('~~~~END_'+ self.id())
        fw_common.closeLogFile()

if __name__ == '__main__':
     unittest2.main(verbosity=2)
        
        
