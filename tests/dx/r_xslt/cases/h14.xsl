<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="html"/>
<xsl:template match="/"><html><body><xsl:processing-instruction name="php">echo 1</xsl:processing-instruction><xsl:comment> c </xsl:comment><textarea>a &lt; b &amp; c</textarea><title>x &lt; y</title><xmp>&lt;b&gt;</xmp></body></html></xsl:template>
</xsl:stylesheet>
