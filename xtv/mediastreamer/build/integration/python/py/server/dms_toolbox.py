from server import  MslSystem
import socket

class CI_Callbacks(object):
    #TODO make this noop when not in CI
    WorkingInCI = False
    CI_CALLBACK_config_path = "/NDS/dms_ci_callback.dat"
    #TODO: add the calls to dms_toolbox_automated
    use_dms_c_code = True

    @classmethod
    def _get_ci_callback_params(cls):
        conf = MslSystem.GetConfigFile(cls.CI_CALLBACK_config_path)
        port = conf.get("DMS_CI_CALLBACK", "IP_PORT")
        address = conf.get("DMS_CI_CALLBACK", "IP_ADDRESS")
        return address, port

    @classmethod
    def AutomatedRemovableFeed(cls, feed_name, feed_action):
        msg = "SEND_REMOVABLE_FEED %s %d\n" % ( feed_action, feed_name )
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.sendto(msg, cls._get_ci_callback_params)

        
