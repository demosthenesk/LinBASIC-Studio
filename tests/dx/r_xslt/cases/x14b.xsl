<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:msxsl="urn:schemas-microsoft-com:xslt" xmlns:js="urn:js">
<xsl:output method="text"/>
<msxsl:script language="JScript" implements-prefix="js">
function rev(s) { return s.split("").reverse().join(""); }
function add(a, b) { return a + b; }
function first(nl) { return nl.nextNode().text; }
</msxsl:script>
<xsl:template match="/"><xsl:for-each select="//title"><xsl:value-of select="js:rev(string(.))"/>;</xsl:for-each><xsl:value-of select="js:add(2, 3)"/>;<xsl:value-of select="js:add('2', '3')"/>;<xsl:value-of select="js:first(//author)"/></xsl:template>
</xsl:stylesheet>
