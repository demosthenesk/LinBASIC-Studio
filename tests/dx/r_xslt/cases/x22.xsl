<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="xml" doctype-system="doc.dtd" doctype-public="-//X//DTD Doc//EN" cdata-section-elements="code" standalone="yes" media-type="text/xml"/>
<xsl:template match="/"><doc><code>a &lt; b &amp;&amp; c</code><t>plain</t><code/></doc></xsl:template>
</xsl:stylesheet>
