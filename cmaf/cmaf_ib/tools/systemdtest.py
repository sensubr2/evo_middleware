import unittest
import os

configPath = "/tmp/cmaf_systemd_services/"
symlinkPath = "/run/systemd/system/"

def isWritable(directory):
    try:
        tmp_prefix = "write_tester";
        count = 0
        filename = os.path.join(directory, tmp_prefix)
        while (os.path.exists(filename)):
            filename = "{}.{}".format(os.path.join(directory, tmp_prefix), count)
            count = count + 1
        f = open(filename, "w")
        f.close()
        os.remove(filename)
        return True
    except:
        return False

class TestEnvironment(unittest.TestCase):
    def test_dir_exist(self):
        self.assertEqual(os.path.exists(configPath), True)
        self.assertEqual(os.path.exists(symlinkPath), True)

    def test_dir_permissions(self):
        self.assertEqual(isWritable(symlinkPath), True)
        self.assertEqual(isWritable(configPath), True)

class TestSystemdServicesConfig(unittest.TestCase):
    def test_systemd_services(self):
        self.assertEqual(os.popen("systemctl is-enabled RemoteShell_Service.service").read(), "linked-runtime\n")
        self.assertEqual(os.popen("systemctl is-enabled DVRMA_Service.service").read(), "linked-runtime\n")
        self.assertEqual(os.popen("systemctl is-enabled XMPPService.service").read(), "linked-runtime\n")
        self.assertEqual(os.popen("systemctl is-enabled epgapp.service").read(), "linked-runtime\n")
        self.assertEqual(os.popen("systemctl is-enabled AppSeqService.service").read(), "linked-runtime\n")
        self.assertEqual(os.popen("systemctl is-enabled SDLM_Service.service").read(), "linked-runtime\n")
        self.assertEqual(os.popen("systemctl is-enabled Aggregator_Service.service").read(), "linked-runtime\n")
    def test_systemd_services(self):
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=Type").read().split('=', 1)[1], "notify\n")
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=User").read().split('=', 1)[1], "root\n")
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=MemoryLimit").read().split('=', 1)[1], "134217728\n")
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=CPUShares").read().split('=', 1)[1], "1024\n")
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=BlockIOWeight").read().split('=', 1)[1], "1000\n")
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=Restart").read().split('=', 1)[1], "on-failure\n")
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=StartLimitInterval").read().split('=', 1)[1], "30000000\n")
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=StartLimitBurst").read().split('=', 1)[1], "3\n")
        self.assertEqual(os.popen("systemctl show youtubetvapp --property=TimeoutStopUSec").read().split('=', 1)[1], "10s\n")

class TestSystemdServicesRunning(unittest.TestCase):
    def test_systemd_services(self):
        self.assertEquals(os.popen("systemctl show cmaf --property=\"MainPID\"").read().split('=', 1) > 0, True)
        self.assertEquals(os.popen("systemctl show RemoteShell_Service --property=\"MainPID\"").read().split('=', 1) > 0, True)
        self.assertEquals(os.popen("systemctl show DVRMA_Service --property=\"MainPID\"").read().split('=', 1) > 0, True)
        self.assertEquals(os.popen("systemctl show XMPPService --property=\"MainPID\"").read().split('=', 1) > 0, True)
        self.assertEquals(os.popen("systemctl show epgapp --property=\"MainPID\"").read().split('=', 1) > 0, True)
        self.assertEquals(os.popen("systemctl show AppSeqService --property=\"MainPID\"").read().split('=', 1) > 0, True)
        self.assertEquals(os.popen("systemctl show SDLM_Service --property=\"MainPID\"").read().split('=', 1) > 0, True)
        self.assertEquals(os.popen("systemctl show Aggregator_Service --property=\"MainPID\"").read().split('=', 1) > 0, True)

if __name__ == '__main__':
    unittest.main()
