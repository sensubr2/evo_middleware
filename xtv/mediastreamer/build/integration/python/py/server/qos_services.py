import telnetlib

class QosDevice(object):
    
    def __init__(self, host, port, user=None, password=None):
        self.tn = telnetlib.Telnet(host, port)
        self.tn.set_option_negotiation_callback(self.handle_option)
        self.welcome = self.tn.read_until("#", timeout=1)
        
        self.params = dict(WAN_IF="eth1", LAN_IF="eth0",
            class_id=10, mark=10)
    
    def handle_option(self, socket, command, option):
        '''
        handle NAWS to pass screen size of 200x24 instead default of 80x24
        '''
        from telnetlib import IAC, DO, DONT, WILL, WONT, NAWS, SB, SE

        if command == DO and option == NAWS:
            socket.sendall(IAC + SB + NAWS + chr(0) + chr(200) + chr(0) + chr(24) + SE)
        # ignore all other command
        elif command in (DO, DONT):
            socket.sendall(IAC + WONT + option)
        elif command in (WILL, WONT):
            socket.sendall(IAC + DONT + option)
    
    def commands(self, commands):
        """ send a list of commands to the server one by one """
        commands = commands.splitlines()
        res = ""
        for cmd in commands:
            res += self.command(cmd)
        return res
        
    def command(self, command):
        """ send one command to the server """
        self.tn.write(command)
        self.tn.write("\n")
        res = self.tn.read_until("#")
        return res

    def _next_marker(self):
        self.params['class_id'] += 1
        self.params['mark'] += 1

    def _create_filter(self, params):
        """
        add the filter of source and destination ip and ports
        """
        ip_src = params['ip_src']
        ip_dst = params['ip_dst']
        port_dst = params['port_dst']
        
        set_msg = "tc filter add dev {LAN_IF} parent 1:0 protocol ip prio 0 u32 match ip protocol 6 0xff".format(**params)
        del_msg = "tc filter del dev {LAN_IF} parent 1:0 protocol ip prio 0 u32 match ip protocol 6 0xff".format(**params)
        
        if port_dst: 
            set_msg+=" match ip dport {port_dst} 0xffff".format(**params)
            
        if ip_src:
            set_msg+=" match ip src {ip_src}".format(**params)
            del_msg+=" match ip src {ip_src}".format(**params)

        if ip_dst: 
            set_msg+=" match ip dst {ip_dst}".format(**params)
            del_msg+=" match ip dst {ip_dst}".format(**params)
            
        set_msg+=" flowid 1:{class_id}".format(**params)
        return set_msg, del_msg
        
    def _default_htb_qdisc(self, params):
        return self.commands('''
        tc qdisc add dev {LAN_IF} root handle 1:0 htb
        tc class add dev {LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit
        tc class add dev {LAN_IF} parent 1:1 classid 1:{class_id} htb rate 1000Mbit
        '''.format(**params))

    def set_default(self):
        """ remove all restrictions """

        # set class_id and maker back to default
        self.params['class_id'] = 10
        self.params['mark'] = 10

        return self.commands('''
        tc qdisc del dev {WAN_IF} root
        tc qdisc del dev {LAN_IF} root
        '''.format(**self.params) )

    def apply_tcp_limit(self, limit, ip_src="", ip_dst="", port_dst=""):
        """
        limit the TCP bandwidth between ip_src to ip_dst:port_dst
        """
        params = dict(limit=limit, ip_src=ip_src, ip_dst=ip_dst, port_dst=port_dst)
        params.update(self.params)
        
        ret = self.commands('''
        tc qdisc add dev {LAN_IF} root handle 1:0 htb
        tc class add dev {LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit
        tc class add dev {LAN_IF} parent 1:1 classid 1:{class_id} htb rate {limit}Kbit ceil {limit}Kbit burst 6k
        tc qdisc add dev {LAN_IF} parent 1:{class_id} handle {class_id}: sfq perturb 10
        tc filter del dev {LAN_IF} parent 1:0 protocol ip prio 0 u32 match ip protocol 6 0xff match ip src {ip_src} match ip dst {ip_dst}
        tc filter add dev {LAN_IF} parent 1:0 protocol ip prio 0 handle {mark} fw classid 1:{class_id}
        '''.format(**params) )
        
        set_msg, del_msg = self._create_filter(params)
        ret += self.commands(del_msg)
        ret += self.commands(set_msg)
        self._next_marker()

        return ret

    def apply_disconnect(self, ip_src="", ip_dst="", port_dst=""):
        """
        100% packet loss between ip_src and ip_dst:port_dst
        """
        params = dict(ip_src=ip_src, ip_dst=ip_dst, port_dst=port_dst)
        params.update(self.params)
        
        ret = self._default_htb_qdisc(params)
        set_msg, del_msg = self._create_filter(params)
        ret += self.commands(set_msg)

        ret += self.commands('''
        tc qdisc add dev {LAN_IF} parent 1:{class_id} handle {mark}: netem loss 100%
        '''.format(**params))

        self._next_marker()

        return ret

    def apply_delay(self, delay, ip_src="", ip_dst="", port_dst=""):
        """
        delay the packets between ip_src to ip_dst:port_dst
        """
        params = dict(delay=delay, ip_src=ip_src, ip_dst=ip_dst, port_dst=port_dst)
        params.update(self.params)

        ret = self._default_htb_qdisc(params)
        set_msg, del_msg = self._create_filter(params)
        ret += self.commands(set_msg)
        ret += self.commands('''
        tc qdisc add dev {LAN_IF} parent 1:{class_id} handle {mark}: netem delay {delay}ms
        '''.format(**params))
        self._next_marker()

        return ret

    def apply_loss(self, loss, ip_src="", ip_dst="", port_dst=""):
        """
        drop packets in percentage (loss%) between ip_src to ip_dst:port_dst
        """
        params = dict(loss=loss, ip_src=ip_src, ip_dst=ip_dst, port_dst=port_dst)
        params.update(self.params)

        ret = self._default_htb_qdisc(params)
        set_msg, del_msg = self._create_filter(params)
        ret += self.commands(set_msg)
        ret += self.commands('''
        tc qdisc add dev {LAN_IF} parent 1:{class_id} handle {mark}: netem loss {loss}%
        '''.format(**params))
        self._next_marker()

        return ret

    def apply_corruption(self, corruption, ip_src="", ip_dst="", port_dst=""):
        """
        corruption of packets in percentage (loss%) between ip_src to ip_dst:port_dst
        """
        params = dict(corruption=corruption, ip_src=ip_src, ip_dst=ip_dst, port_dst=port_dst)
        params.update(self.params)

        ret = self._default_htb_qdisc(params)
        set_msg, del_msg = self._create_filter(params)
        ret += self.commands(set_msg)
        ret += self.commands('''
        tc qdisc add dev {LAN_IF} parent 1:{class_id} handle {mark}: netem corrupt ${corruption}%
        '''.format(**params))
        self._next_marker()

        return ret

    def apply_reordering(self, reorder, ip_src="", ip_dst="", port_dst=""):
        """
        corruption of packets in percentage (loss%) between ip_src to ip_dst:port_dst
        """
        params = dict(reorder=reorder, ip_src=ip_src, ip_dst=ip_dst, port_dst=port_dst)
        params.update(self.params)

        ret = self._default_htb_qdisc(params)
        set_msg, del_msg = self._create_filter(params)
        ret += self.commands(set_msg)
        ret += self.commands('''
        tc qdisc add dev {LAN_IF} parent 1:{class_id} handle {mark}: netem delay 10ms reorder {reorder}% 50%
        '''.format(**params))
        self._next_marker()

        return ret

import unittest

class TestQOS(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        HOST = ("10.63.110.105", 52)
        cls.q = QosDevice(*HOST)

    def setUp(self):
        self.q.set_default()

    def tearDown(self):
        self.q.set_default()

    def test_01_tcp_limit(self):
        # limit the bandwidth to 1000kpbs
        print self.q.apply_tcp_limit("1000", "192.168.1.10", "192.168.1.11")

    def test_02_disconnect(self):
        print self.q.apply_disconnect("192.168.1.10", "192.168.1.11")

    def test_03_delay(self):
        # delay packets in 100ms
        print self.q.apply_delay("100", "192.168.1.10", "192.168.1.11")

    def test_04_loss(self):
        # drop %2 of the packets
        print self.q.apply_loss("2", "192.168.1.10", "192.168.1.11")

    def test_05_corruption(self):
        # corrupt 2% of the packets
        print self.q.apply_corruption("2", "192.168.1.10", "192.168.1.11")

    def test_06_reordering(self):
        # reorder 2% of the packets
        print self.q.apply_reordering("2", "192.168.1.10", "192.168.1.11")

if __name__ == "__main__":
    unittest.main()
