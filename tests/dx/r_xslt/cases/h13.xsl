<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="html"/>
<xsl:template match="/"><html><body><a href="a b/é?q=&lt;x&gt;&amp;r=&quot;" name="n&amp;m é" title="&lt;&gt;&amp;{{}}"/><img src="x y.png" alt="é&quot;"/><form action="go to.asp"/><p x="&#10;&#9;line">t &#13; &#10; u</p></body></html></xsl:template>
</xsl:stylesheet>
