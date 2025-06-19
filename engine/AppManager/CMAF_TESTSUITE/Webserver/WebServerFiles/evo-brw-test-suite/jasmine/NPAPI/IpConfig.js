describe("IpConfig - JSPA Test Case", function() {
    beforeEach(function() {
    });
    afterEach(function() {
    });

    it("validates IpConfig object existence", function() {
        expect(IpConfig).toBeDefined();
    });
    
    it("validates SERVER_TYPE_SRM to be defined", function() {
		expect(IpConfig.SERVER_TYPE_SRM).toBeDefined();
    });
	
	it("validates LINK_NOT_CONNECTED to be defined", function() {
		expect(IpConfig.LINK_NOT_CONNECTED).toBeDefined();
    });
	
	it("validates LINK_CONNECTED to be defined", function() {
		expect(IpConfig.LINK_CONNECTED).toBeDefined();
    });
	
	it("validates LINK_ERROR to be defined", function() {
		expect(IpConfig.LINK_ERROR).toBeDefined();
    });
	
	it("validates IP_UNKNOWN to be defined", function() {
		expect(IpConfig.IP_UNKNOWN).toBeDefined();
    });
	
	it("validates IP_ACQUIRING to be defined", function() {
		expect(IpConfig.IP_ACQUIRING).toBeDefined();
    });
	
	it("validates IP_SUCCESS to be defined", function() {
		expect(IpConfig.IP_SUCCESS).toBeDefined();
    });
	
	it("validates IP_FAILED to be defined", function() {
		expect(IpConfig.IP_FAILED).toBeDefined();
    });

	it("validates IP_FAILED to be defined", function() {
		expect(IpConfig.IP_FAILED).toBeDefined();
    });
	
	it("validates IP_ERROR to be defined", function() {
		expect(IpConfig.IP_ERROR).toBeDefined();
    });
	
	it("validates Ip status IP_ACQUIRING", function() {
		expect(IpConfig.getNetworkStatus()).toEqual(IpConfig.LINK_CONNECTED);
    });
	
	it("validates Ip status IP_SUCCESS", function() {
		expect(IpConfig.getIPStatus()).toEqual(IpConfig.IP_SUCCESS);
    });
	
	it("validates Ip status LINK_CONNECTED", function() {
		expect(IpConfig.getNetworkStatus()).toEqual(IpConfig.LINK_CONNECTED);
    });
	
	it("validates ping status", function() {
		expect(IpConfig.ping("webscape.in.nds.com", 3, 10)).toBeNumber();
    });

	it("validates IPStatus status", function() {
		expect(IpConfig.getIPStatus()).toBeNumber();
    });
	
	it("validates STBIPAddress status", function() {
		expect(IpConfig.getSTBIPAddress()).toBeString();
    });
	
	it("validates DNSIPAddress status", function() {
		expect(IpConfig.getDNSIPAddress()).toBeString();
    });
	
	it("validates DHCPEnable status", function() {
		expect(IpConfig.isDHCPEnable()).toBeBoolean();
    });
	
});