<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:axsl="urn:alias">
<xsl:namespace-alias stylesheet-prefix="axsl" result-prefix="xsl"/>
<xsl:attribute-set name="base"><xsl:attribute name="class">b</xsl:attribute><xsl:attribute name="n">1</xsl:attribute></xsl:attribute-set>
<xsl:attribute-set name="more" use-attribute-sets="base"><xsl:attribute name="n">2</xsl:attribute></xsl:attribute-set>
<xsl:template match="/"><out><x xsl:use-attribute-sets="more" n="0"/><xsl:element name="y" use-attribute-sets="base"/><axsl:stylesheet version="1.0"><axsl:template match="/"/></axsl:stylesheet></out></xsl:template>
</xsl:stylesheet>
