import re

def SerializeParamList(param_list):
    theString = ''
    if isinstance(param_list[0], dict):
        for dic in param_list:
            #suppress the "{","}","'" characters 
            #for instance: {'1': 'one', '2': 'two'}
            theString += (re.subn("({|})|(')", '', str(dic)))[0] + ';'
            theString = (re.subn(':\s', ':', theString))[0]
    else:
            theString += (re.subn("(\[|\])|(')",'',str(param_list)))[0]
             
    theString = (re.subn(',\s', ',', theString))[0]
    return theString.rstrip(';')

if __name__ == '__main__':
       aList_of_dic = [{'vendorId':2,'uProduct':'A','protocol':2,'uManufacturer':'B'},
                        {'vendorId':3,'uProduct':'C','protocol':3,'uManufacturer':'D'}]
       
       print SerializeParamList(aList_of_dic)
       aList_of_primitive = range(1,10)
       print SerializeParamList(aList_of_primitive)
                        
    
        
        

        