import lxml.etree as ET

class xslt:
    def transform(self, xml_file, xsl_file, target_file):
        dom = ET.parse(xml_file)
        xslt = ET.parse(xsl_file)
        transform = ET.XSLT(xslt)
        newdom = transform(dom)
        #print(ET.tostring(newdom, pretty_print=True))
        
        html_file = open(target_file, "w")
        html_file.write(ET.tostring(newdom, pretty_print=False))
        html_file.close()
