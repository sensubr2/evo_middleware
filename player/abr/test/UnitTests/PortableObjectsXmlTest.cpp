#include "PortableObjectsXmlTest.h"
#include "PortableObjectsXML.h"

namespace abr {
    
    const porting::string  nsScoping =
        "<?xml version=\"1.0\"?>\n"
        "<!-- both namespace prefixes are available throughout -->\n"
        "<bk:book xmlns:bk='urn:loc.gov:books' xmlns:isbn='urn:ISBN:0-395-36341-6'>\n"
        "  <bk:title lang='eng'>Cheaper by the Dozen</bk:title>\n"
        "  <isbn:number>1568491379</isbn:number>\n"
        "</bk:book>";
    const porting::string nsDefaulting =
        "<?xml version=\1.0\"?>\n"
        "<!-- initially, the default namespace is 'books' -->\n"
        "<book xmlns='urn:loc.gov:books' xmlns:isbn='urn:ISBN:0-395-36341-6'>\n"
        "  <title lang='eng'>Cheaper by the Dozen</title>\n"
        "  <isbn:number>1568491379</isbn:number>\n"
        "  <notes>\n"
        "    <!-- make HTML the default namespace for some commentary -->\n"
        "    <p xmlns='http://www.w3.org/1999/xhtml'>\n"
        "        This is a <i>funny</i> book!\n"
        "    </p>\n"
        "  </notes>\n"
        "</book>";
    const porting::string nsConfusing =
        "<?xml version=\1.0\"?>\n"
        "<book xmlns='urn:loc.gov:books' xmlns:isbn='urn:ISBN:0-395-36341-6' xmlns:bk='urn:loc.gov:books'>\n"
        "  <bk:title lang='eng'>Cheaper by the Dozen</bk:title>\n"
        "  <isbn:number>1568491379</isbn:number>\n"
        "  <notes xmlns=''>\n"
        "     <note0 />\n"
        "     <note1 xmlns='urn:loc.gov:books' />\n"
        "     <bk:note2 />\n"
        "     <bk:note3 xmlns:bk='urn:test:xml' />\n"
        "  </notes>\n"
        "</book>";

namespace porting {
// This code could work without pugixml, but we have no way to detect if another XML parser has been provided
#ifdef ABR_USE_PUGI_XML

TEST_F(PortableObjectsXmlTest, findingChildNodesWithNamespace) {
    XMLDocument doc;
    ASSERT_TRUE(doc.load(nsScoping));

    EXPECT_TRUE(doc.findChildIgnoringNamespace("book").empty());
    EXPECT_FALSE(doc.findChildIgnoringNamespace("bk:book").empty());
    XMLNode book = doc.findChild("book", "urn:loc.gov:books");
    ASSERT_FALSE(book.empty());
    
    EXPECT_TRUE(book.findChildIgnoringNamespace("number").empty());
    EXPECT_FALSE(book.findChildIgnoringNamespace("isbn:number").empty());
    EXPECT_FALSE(book.findChild("number", "urn:ISBN:0-395-36341-6").empty());

    XMLNode title = book.findChild("title", "urn:loc.gov:books");
    ASSERT_FALSE(title.empty());
    EXPECT_TRUE(title.findAttribute("lang", "urn:loc.gov:books").empty());
    EXPECT_FALSE(title.findAttribute("lang", "").empty());
}

TEST_F(PortableObjectsXmlTest, findingChildNodesWithDefaultNamespace) {
    XMLDocument doc;
    ASSERT_TRUE(doc.load(nsDefaulting));

    EXPECT_FALSE(doc.findChildIgnoringNamespace("book").empty());
    XMLNode book = doc.findChild("book", "urn:loc.gov:books");
    ASSERT_FALSE(book.empty());
    
    EXPECT_FALSE(book.findChildIgnoringNamespace("title").empty());
    EXPECT_TRUE(book.findChildIgnoringNamespace("number").empty());
    EXPECT_FALSE(book.findChildIgnoringNamespace("isbn:number").empty());
    EXPECT_FALSE(book.findChild("number", "urn:ISBN:0-395-36341-6").empty());
    
    XMLNode notes = book.findChild("notes", "urn:loc.gov:books");
    ASSERT_FALSE(notes.empty());

    EXPECT_FALSE(notes.findChildIgnoringNamespace("p").empty());
    EXPECT_TRUE(notes.findChild("p", "urn:ISBN:0-395-36341-6").empty());
    EXPECT_FALSE(notes.findChild("p", "http://www.w3.org/1999/xhtml").empty());
    
    XMLNode title = book.findChild("title", "urn:loc.gov:books");
    ASSERT_FALSE(title.empty());
    EXPECT_TRUE(title.findAttribute("lang", "urn:loc.gov:books").empty());
    EXPECT_FALSE(title.findAttribute("lang", "").empty());
}

TEST_F(PortableObjectsXmlTest, findingChildNodesWithRedefinition) {
    XMLDocument doc;
    ASSERT_TRUE(doc.load(nsConfusing));

    EXPECT_FALSE(doc.findChildIgnoringNamespace("book").empty());
    XMLNode book = doc.findChild("book", "urn:loc.gov:books");
    ASSERT_FALSE(book.empty());
    
    EXPECT_TRUE(book.findChildIgnoringNamespace("title").empty());
    EXPECT_FALSE(book.findChild("title", "urn:loc.gov:books").empty());
    EXPECT_TRUE(book.findChildIgnoringNamespace("number").empty());
    EXPECT_FALSE(book.findChildIgnoringNamespace("isbn:number").empty());
    EXPECT_FALSE(book.findChild("number", "urn:ISBN:0-395-36341-6").empty());
    
    EXPECT_TRUE(book.findChild("notes", "urn:loc.gov:books").empty());
    XMLNode notes = book.findChild("notes", "");
    ASSERT_FALSE(notes.empty());

    EXPECT_FALSE(notes.findChild("note0", "").empty());
    EXPECT_TRUE(notes.findChild("note1", "").empty());
    EXPECT_FALSE(notes.findChild("note1", "urn:loc.gov:books").empty());
    EXPECT_TRUE(notes.findChild("note2", "").empty());
    EXPECT_FALSE(notes.findChild("note2", "urn:loc.gov:books").empty());
    EXPECT_TRUE(notes.findChild("note3", "").empty());
    EXPECT_TRUE(notes.findChild("note3", "urn:loc.gov:books").empty());
    EXPECT_FALSE(notes.findChild("note3", "urn:test:xml").empty());
}
TEST_F(PortableObjectsXmlTest, getContentAsStringFromNode) {
    XMLDocument doc;
    ASSERT_TRUE(doc.load(nsScoping));

    EXPECT_TRUE(doc.findChildIgnoringNamespace("book").empty());
    EXPECT_FALSE(doc.findChildIgnoringNamespace("bk:book").empty());
    XMLNode book = doc.findChild("book", "urn:loc.gov:books");
    ASSERT_FALSE(book.empty());

    porting::string xmlnode = book.getContentAsString();
    EXPECT_STREQ(xmlnode.c_str(),"<bk:title lang=\"eng\">Cheaper by the Dozen</bk:title><isbn:number>1568491379</isbn:number>");
}
#endif // ABR_USE_PUGI_XML

} // namespace porting

} // namespace abr
