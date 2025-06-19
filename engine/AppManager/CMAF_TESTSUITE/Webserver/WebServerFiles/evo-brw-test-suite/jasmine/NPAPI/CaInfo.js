describe("CaInfo - JSPA Test Case", function() {
    beforeEach(function() {
    });
    afterEach(function() {
    });

    it("validates cainfo object existence", function() {
        expect(CaInfo).toBeDefined();
    });
    
    it("validates CARD_REMOVED to be defined", function() {
		expect(CaInfo.CARD_REMOVED).toBeDefined();
    });
	
	it("validates CARD_READY to be defined", function() {
		expect(CaInfo.CARD_READY).toBeDefined();
    });
	
	it("validates CARD_FAILURE to be defined", function() {
		expect(CaInfo.CARD_FAILURE).toBeDefined();
    });
	
	it("validates CARD_INVALID to be defined", function() {
		expect(CaInfo.CARD_INVALID).toBeDefined();
    });
	
	it("validates CARD_CLOSED to be defined", function() {
		expect(CaInfo.CARD_CLOSED).toBeDefined();
    });
	
	it("validates CARD_IN_TRANSITION to be defined", function() {
		expect(CaInfo.CARD_IN_TRANSITION).toBeDefined();
    });
	
	it("validates CARD_INSERTED to be defined", function() {
		expect(CaInfo.CARD_INSERTED).toBeDefined();
    });
	
	it("validates CARD_ERROR_UNKNOWN to be defined", function() {
		expect(CaInfo.CARD_ERROR_UNKNOWN).toBeDefined();
    });
	
	it("validate CARD_REMOVED property to be number", function() {
		expect(CaInfo.CARD_REMOVED).toBeNumber();
    });
	 
	 it("validate CARD_READY property to be number", function() {
		expect(CaInfo.CARD_READY).toBeNumber();
    });
	
	it("validate CARD_FAILURE property to be number", function() {
		expect(CaInfo.CARD_FAILURE).toBeNumber();
    });
	
	it("validate CARD_INVALID property to be number", function() {
		expect(CaInfo.CARD_INVALID).toBeNumber();
    });
	
	it("validate CARD_CLOSED property to be number", function() {
		expect(CaInfo.CARD_CLOSED).toBeNumber();
    });
	
	it("validate CARD_IN_TRANSITION property to be number", function() {
		expect(CaInfo.CARD_IN_TRANSITION).toBeNumber();
    });
	
	it("validate CARD_INSERTED property to be number", function() {
		expect(CaInfo.CARD_INSERTED).toBeNumber();
    });
	
	it("validates card status getCardStatus", function() {
		expect(CaInfo.getCardStatus()).toEqual(CaInfo.CARD_READY);
    });
			
	it("validate CARD_INSERTED property to be number", function() {
		expect(CaInfo.getCardStatus()).toBeNumber();
    });
	
	it("validate CAStatus property to be number", function() {
		expect(CaInfo.getCurrentCAStatus()).toBeString();
    });
	
	it("validate SmartCardID property to be number", function() {
		expect(CaInfo.getSmartCardID()).toBeString();
    });
	
	it("validate CaStbId property to be number", function() {
		expect(CaInfo.getCaStbId()).toBeString();
    });
	
	it("validate CardCheckDigit property to be number", function() {
		expect(CaInfo.getCardCheckDigit()).toBeNumber();
    })
	
	it("validate ParentalRating property to be number", function() {
		expect(CaInfo.getParentalRating()).toBeNumber();
    })
	
	it("validate RegionBitStatus property to be number", function() {
		expect(CaInfo.getRegionBitStatus()).toBeNumber();
    })
});