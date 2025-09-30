from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import *
import unittest2
from time import sleep

class KDGTestCase(pan_unittest.PanTestCase):

    def _startToInform(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        else:
            active_pan_wrapper.updateConfigFile([('files','default_storage_dir','/NDS/config/'),
                                                 ('cwmp','suppress_9002',False)])
            active_pan_wrapper.init(self.acs.url)
            attrD=active_pan_wrapper.proxy.get_attributes()
            active_pan_wrapper.proxy.setAttrNotification(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL'], 1)
        test_logger.debug('init sent')
        return self.cpe.waitForInform()

    @classmethod
    def tearDownClass(cls):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sleep(10)
