from server import *


class MSCUnit_Tests(MslTestCase):

    def test_MSCUnit_Init(self, group=None, num_loops=1, target_name="GW"):

        group = self.get_parameter("group", group)
        num_loops = self.get_parameter("num_loops", num_loops)
        target_name = self.get_parameter("target_name", target_name)
        self.step("Call MSCUNIT_Init for group: %s" % group, "Test Passes")
        target = MslSystem.Connect(target_name)
        status = target.MSCUNIT_Init(group, num_loops)
        MSL_ASSERT(status == 0, "MSCUNIT_Init failed")

    def test_UTIL_Exit(self, exit_code=0, target_name="GW"):
        exit_code = self.get_parameter("exit_code", exit_code)
        target_name = self.get_parameter("target_name", target_name)
        target = MslSystem.Connect(target_name)
        target.UTIL_Exit(exit_code)
        self.step("Call MSL_SRV_UTIL_Exit with code: %d" % exit_code, "STB Dies")
