from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from time import sleep
from kdgTestCase import KDGTestCase

class KDGDeviceInfoTests(KDGTestCase):
    
    '''
    classdocs
    '''
    
    def testSimpleGetObject(self):
        self._startToInform()
        val = self.cpe.GetParameterValues(['Device.DeviceInfo.'])
        val.sort()
        prefix_len=len('Device.DeviceInfo.')
        recieved_param_names=[]
        test_logger.debug('accepted param list:')
        for p_val in val:
            recieved_param_names.append(p_val[0][prefix_len:])
            if p_val[1] is None:
                p_val=(p_val[0], '<EMPTY>')
            test_logger.debug(p_val[0] + ':' + p_val[1])

        expected_param_names=['AdditionalSoftwareVersion','Description','EnabledOptions',
                      'DeviceStatus','HardwareVersion','Manufacturer','ManufacturerOUI',
                      'ModelName','ProductClass','AdditionalHardwareVersion','SerialNumber',
                      'SoftwareVersion','ProvisioningCode','UpTime']
        expected_param_names.sort()

        self.assertEqual(expected_param_names, recieved_param_names)

    def testUpTime(self):
        self._startToInform()
        intervals=[3,5,7]
        for i in intervals:
            start = int(self.cpe.GetParameterValues(['Device.DeviceInfo.UpTime'])[0][1])
            sleep(i)
            end = int(self.cpe.GetParameterValues(['Device.DeviceInfo.UpTime'])[0][1])
            self.assertAlmostEqual(first=i, second=end-start, delta=1)
            
    def testProvisioningCode(self):
        self._startToInform()
        param='Device.DeviceInfo.ProvisioningCode'
        setVal='BestProvCodeEver!'
        attrD=active_pan_wrapper.proxy.get_attributes()
        active_pan_wrapper.proxy.setAttrNotification(attrD['PANMW_ATTR_CODE_S_PROV_CODE'], 1)
        self.assertEqual(self.cpe.GetParameterValues([param])[0][1], None)
        self.cpe.SetParameterValues([(param, setVal)])
        self.assertEqual(self.cpe.GetParameterValues([param])[0][1], setVal)
        self.cpe.close_conn()
        active_pan_wrapper.reboot()
        self.cpe.waitForInform()
        self.assertEqual(self.cpe.GetParameterValues([param])[0][1], setVal)
        
        
        
        
        
 
        
        
        
        
