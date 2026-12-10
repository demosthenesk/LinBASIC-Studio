<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:msxsl="urn:schemas-microsoft-com:xslt">
<xsl:output method="text"/>
<xsl:template match="/">[xsl:version=<xsl:value-of select="system-property('xsl:version')"/>][xsl:vendor=<xsl:value-of select="system-property('xsl:vendor')"/>][xsl:vendor-url=<xsl:value-of select="system-property('xsl:vendor-url')"/>][msxsl:version=<xsl:value-of select="system-property('msxsl:version')"/>][msxsl:nope=<xsl:value-of select="system-property('msxsl:nope')"/>][xsl:nope=<xsl:value-of select="system-property('xsl:nope')"/>]</xsl:template>
</xsl:stylesheet>
