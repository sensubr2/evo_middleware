var EvoMatchers = {
    notToCall: function() {
        return {
            compare: function(actual, message) {
                return {
                    pass: false,
                    message: 'UnExpected ' + actual + ' ' + message
                };
            }
        };
    },

    toBeNumber: function() {
        return {
            compare: function(actual) {
                return {
                    pass: (typeof actual === 'number'),
                    message: "Expected " + actual + " to be number"
                }
            }
        };
    },

    toBeString: function() {
        return {
            compare: function(actual) {
                return {
                    pass: (typeof actual === 'string'),
                    message: "Expected " + actual + "to be string"
                }
            }
        };
    },

    toBeFunction: function() {
        return {
            compare: function(actual) {
                return {
                    pass: (typeof actual === 'function'),
                    message: "Expected "+ actual + "to be function"
                }
            }
        };
    },

    toBeObject: function() {
        return {
            compare: function(actual) {
                return {
                    pass: (typeof actual === 'object'),
                    message: "Expected "+ actual + "to be object"
                }
            }
        };
    },
    
    toBeBoolean: function() {
        return {
            compare: function(actual) {
                return {
                    pass: (typeof actual === 'boolean'),
                    message: "Expected "+ actual + "to be boolean"
                }
            }
        };
    },	

    toBeInRange: function() {
        return {
            compare: function(actual, floor, ceiling) {
                if (floor > ceiling) {
                    var temp = floor;
                    floor = ceiling;
                    ceiling = temp;
                }
                return {
                    pass: (actual > floor && actual < ceiling),
                    message: "Expected "+ actual +" to be within range["+ floor +"-" + ceiling +"]"
                }   
            }
        };
    }, 

    toBeGreaterThanEqualTo: function(actual, expected) {
        return {
            compare: function(actual, expected) {
                return {
                    pass: (actual >= expected),
                    message: "Expected " + actual + " to be greater than or equal to " + expected
                }
            }
        }
    },

    toBeLesserThanEqualTo: function(actual, expected) {
        return {
            compare: function(actual, expected) {
                return {
                    pass: (actual <= expected),
                    message: "Expected " + actual + " to be lesser than or equal to " + expected
                }
            }
        }
    }
};

beforeEach(function() {
    jasmine.addMatchers(EvoMatchers);
});
