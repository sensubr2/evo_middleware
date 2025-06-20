describe("StbInfo - JSPA Test Case", function() {
    beforeEach(function() {
    });
    afterEach(function() {
    });

    it("validates ActiveResolution to be string", function() {
        expect(StbInfo.getActiveResolution()).toBeString();
    });   
	
	it("validates StbIdentity to be string", function() {
        expect(StbInfo.getStbIdentity()).toBeString();
    }); 
	
	it("validates STBLang to be string", function() {
        expect(StbInfo.getStbLang()).toBeString();
    }); 
	
	it("validates HdBox to be string", function() {
        expect(StbInfo.isHdBox()).toBeNumber();
    });
	
});