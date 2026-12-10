<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="html"/>
<xsl:template match="/"><html><body><a href="my page.htm?x=1&amp;y=Ω">link</a><p>a&#160;b &lt; &gt; &amp; "q" é</p><script>if (a &lt; b &amp;&amp; c) x = "&lt;/p&gt;";</script><style>p &gt; b {}</style><select><option selected="selected" value="1">One</option></select><input type="checkbox" checked="checked" disabled="disabled"/><img src="x.png"/><p title="a&lt;b&quot;c">t</p></body></html></xsl:template>
</xsl:stylesheet>
