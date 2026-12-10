<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:msxsl="urn:schemas-microsoft-com:xslt" xmlns:user="urn:user">
<xsl:output method="text"/>
<msxsl:script language="VBScript" implements-prefix="user"><![CDATA[
Function Up(s)
  Up = UCase(s) & "!" & Len(s)
End Function
Function Total(nl)
  Dim n, t
  t = 0
  For Each n In nl
    t = t + CDbl(n.text)
  Next
  Total = t
End Function
]]></msxsl:script>
<xsl:template match="/"><xsl:for-each select="//title"><xsl:value-of select="user:Up(string(.))"/>;</xsl:for-each><xsl:value-of select="user:Total(//price)"/></xsl:template>
</xsl:stylesheet>
