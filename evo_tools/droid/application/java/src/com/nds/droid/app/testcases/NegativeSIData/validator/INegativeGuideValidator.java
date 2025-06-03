package com.nds.droid.app.testcases.NegativeSIData.validator;


/**
 * The different validation methodology for negative data.
 * 
 * 1. Valid events with in the negative window.
 * 2. Event meta data. (e.g name,synopsys)
 * 
 * @author Subrata Saha
 *
 */
public interface INegativeGuideValidator {
	
  public boolean validateNegativeData(NegativSIDataValidatorPayLoad payload);
  
}
