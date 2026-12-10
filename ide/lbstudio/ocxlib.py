"""The ActiveX control libraries (.ocx) that the forms runtime has (runtime/forms/ocx*.inc): what the
Components dialog lists, what the Toolbox adds for each, and how the designer writes a new one.

Each library is named in the .vbp and at the top of a .frm by its type library:
    Object={831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.2#0; MSCOMCTL.OCX          (.vbp)
    Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.2#0"; "MSCOMCTL.OCX"     (.frm)
"""


class OcxControl:
    """one control of a library: its class, the base of new names, the default size (twips), the
    _Version VB6 writes, and the properties a new one gets"""

    def __init__(self, cls, base, w, h, version=393216, invisible=False, container=False, extra=None, bag=None,
                 streamid=None, extent="_", stock=None, font_always=False):
        self.cls, self.base, self.w, self.h = cls, base, w, h
        # the old controls of MFC (phase 30): _Version before _ExtentX / _ExtentY, then _StockProps (the mask of
        # the stock properties); a Boolean True is always written; the colours are numbers; font_always: the Font
        # is written even when it is the default one
        self.stock, self.font_always = stock, font_always
        self.extent = extent                     # "_ExtentX" ...; the WebBrowser writes "ExtentX" (no _Version)
        self.streamid = streamid                 # _StreamID before _Version (the DataRepeater)
        self.version, self.invisible, self.container = version, invisible, container
        self.extra = extra or []
        # the properties the control writes itself, after _Version, in its own order and without the
        # names of enum values (VB6 oracle d_dev); None: in the alphabetical order of the extender
        self.bag = bag


class OcxLib:
    def __init__(self, key, guid, version, file, title, controls):
        self.key, self.guid, self.version, self.file, self.title = key, guid, version, file, title
        self.controls = controls

    @property
    def vbp_line(self):
        return f"{self.guid}#{self.version}#0; {self.file}"

    @property
    def frm_line(self):
        return f'Object = "{self.guid}#{self.version}#0"; "{self.file}"'


LIBS = [
    OcxLib("MSComDlg", "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}", "1.2", "COMDLG32.OCX",
           "Microsoft Common Dialog Control 6.0 (SP6)",
           [OcxControl("CommonDialog", "CommonDialog", 480, 480, invisible=True)]),
    OcxLib("MSComctlLib", "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}", "2.2", "MSCOMCTL.OCX",
           "Microsoft Windows Common Controls 6.0 (SP6)",
           [OcxControl("TabStrip", "TabStrip", 2895, 1815),
            OcxControl("Toolbar", "Toolbar", 4800, 420, extra=[("Align", 1), ("Appearance", 1)]),
            OcxControl("StatusBar", "StatusBar", 4800, 375, extra=[("Align", 2)]),
            OcxControl("ProgressBar", "ProgressBar", 2415, 255, extra=[("Appearance", 1)]),
            OcxControl("TreeView", "TreeView", 2295, 1695, version=393217, extra=[("Style", 7), ("Appearance", 1)]),
            OcxControl("ListView", "ListView", 2535, 1695, version=393217,
                       extra=[("LabelWrap", True), ("HideSelection", True), ("ForeColor", -2147483640),
                              ("BackColor", -2147483643), ("BorderStyle", 1), ("Appearance", 1), ("NumItems", 0)]),
            OcxControl("ImageList", "ImageList", 480, 480, invisible=True,
                       extra=[("BackColor", -2147483643), ("MaskColor", 12632256)]),
            OcxControl("Slider", "Slider", 2415, 615),
            OcxControl("ImageCombo", "ImageCombo", 2055, 330, extra=[("ForeColor", -2147483640),
                                                                     ("BackColor", -2147483643)])]),
    OcxLib("MSComCtl2", "{86CF1D34-0C5F-11D2-A9FC-0000F8754DA1}", "2.0", "MSCOMCT2.OCX",
           "Microsoft Windows Common Controls-2 6.0 (SP6)",
           [OcxControl("Animation", "Animation", 1215, 735, extra=[("FullWidth", 81), ("FullHeight", 49)]),
            OcxControl("UpDown", "UpDown", 255, 495),
            OcxControl("MonthView", "MonthView", 2700, 2370, extra=[("Appearance", 1)]),
            OcxControl("DTPicker", "DTPicker", 1695, 315, extra=[("Format", 1)]),
            OcxControl("FlatScrollBar", "FlatScrollBar", 2415, 255, extra=[("Arrows", 65536),
                                                                            ("Orientation", 1376257)])]),
    OcxLib("TabDlg", "{BDC217C8-ED16-11CD-956C-0000C04E4C0A}", "1.1", "TABCTL32.OCX",
           "Microsoft Tabbed Dialog Control 6.0 (SP6)",
           [OcxControl("SSTab", "SSTab", 3615, 2175, container=True,
                       extra=[("Tabs", 3), ("TabsPerRow", 3), ("TabHeight", 520),
                              ("TabCaption(0)", "Tab 0"), ("TabCaption(1)", "Tab 1"), ("TabCaption(2)", "Tab 2")])]),
    OcxLib("MSFlexGridLib", "{5E9E78A0-531B-11CF-91F6-C2863C385E30}", "1.0", "MSFLXGRD.OCX",
           "Microsoft FlexGrid Control 6.0 (SP6)",
           [OcxControl("MSFlexGrid", "MSFlexGrid", 2775, 1455)]),
    # the grid of the Data Form Wizard's "MS HFlexGrid" layout (phase 9.2b): the runtime's flex grid, bound
    OcxLib("MSHierarchicalFlexGridLib", "{0ECD9B60-23AA-11D0-B351-00A0C9055D8E}", "6.0", "MSHFLXGD.OCX",
           "Microsoft Hierarchical FlexGrid Control 6.0 (SP4) (OLEDB)",
           [OcxControl("MSHFlexGrid", "MSHFlexGrid", 2775, 1455,
                       extra=[("_NumberOfBands", 1), ("_Band(0).Cols", 2)])]),
    OcxLib("RichTextLib", "{3B7C8863-D78F-101B-B9B5-04021C009402}", "1.2", "RICHTX32.OCX",
           "Microsoft Rich Textbox Control 6.0 (SP6)",
           [OcxControl("RichTextBox", "RichTextBox", 2055, 1215, version=393217, extra=[("Enabled", True)])]),
    OcxLib("MSChart20Lib", "{65E121D4-0C60-11D2-A9FC-0000F8754DA1}", "2.0", "MSCHRT20.OCX",
           "Microsoft Chart Control 6.0 (SP4) (OLEDB)",
           [OcxControl("MSChart", "MSChart", 4095, 3015)]),
    OcxLib("MSAdodcLib", "{67397AA1-7FB1-11D0-B148-00A0C922E820}", "6.0", "MSADODC.OCX",
           "Microsoft ADO Data Control 6.0 (SP6) (OLEDB)",
           [OcxControl("Adodc", "Adodc", 2415, 330,
                       extra=[("ConnectMode", 0), ("CursorLocation", 3), ("IsolationLevel", -1),
                              ("ConnectionTimeout", 15), ("CommandTimeout", 30), ("CursorType", 3), ("LockType", 3),
                              ("CommandType", 8), ("CursorOptions", 0), ("CacheSize", 50), ("MaxRecords", 0),
                              ("BOFAction", 0), ("EOFAction", 0), ("ConnectStringType", 1), ("Appearance", 1),
                              ("BackColor", -2147483643), ("ForeColor", -2147483640), ("Orientation", 0),
                              ("Enabled", -1), ("Connect", ""), ("OLEDBString", ""), ("OLEDBFile", ""),
                              ("DataSourceName", ""), ("OtherAttributes", ""), ("UserName", ""), ("Password", ""),
                              ("RecordSource", ""), ("Caption", "$NAME")])]),
    OcxLib("MSDataGridLib", "{CDE57A40-8B86-11D0-B3C6-00A0C90AEA82}", "1.0", "MSDATGRD.OCX",
           "Microsoft DataGrid Control 6.0 (SP6) (OLEDB)",
           [OcxControl("DataGrid", "DataGrid", 6495, 3015, extra=[("HeadLines", 1), ("RowHeight", 15)])]),
    OcxLib("MSDataListLib", "{F0D2F211-CCB0-11D0-A316-00AA00688B10}", "1.0", "MSDATLST.OCX",
           "Microsoft DataList Controls 6.0 (SP6) (OLEDB)",
           [OcxControl("DataList", "DataList", 1935, 1425),
            OcxControl("DataCombo", "DataCombo", 1935, 315, extra=[("Text", "$NAME")])]),
    OcxLib("MCI", "{C1A8AF28-1257-101B-8FB0-0020AF039CA3}", "1.1", "mci32.Ocx",
           "Microsoft Multimedia Control 6.0",
           [OcxControl("MMControl", "MMControl", 3540, 495, extra=[("DeviceType", ""), ("FileName", "")],
                       bag=["Frames", "MousePointer", "OLEDropMode", "Orientation", "BorderStyle", "RecordMode",
                            "UpdateInterval",
                            "PrevEnabled", "NextEnabled", "PlayEnabled", "PauseEnabled", "BackEnabled",
                            "StepEnabled", "StopEnabled", "RecordEnabled", "EjectEnabled", "AutoEnable", "Silent",
                            "PrevVisible", "NextVisible", "PlayVisible", "PauseVisible", "BackVisible",
                            "StepVisible", "StopVisible", "RecordVisible", "EjectVisible",
                            "Shareable", "Enabled", "DeviceType", "FileName"])]),
    OcxLib("MSCommLib", "{648A5603-2C6E-101B-82B6-000000000014}", "1.1", "MSComm32.Ocx",
           "Microsoft Comm Control 6.0",
           [OcxControl("MSComm", "MSComm", 570, 570, invisible=True, extra=[("DTREnable", True)],
                       bag=["CommPort", "DTREnable", "Handshaking", "InBufferSize", "InputLen", "NullDiscard",
                            "OutBufferSize", "ParityReplace", "RThreshold", "RTSEnable", "BaudRate",
                            "ParitySetting", "DataBits", "StopBits", "SThreshold", "EOFEnable", "InputMode"])]),
    OcxLib("MSWinsockLib", "{248DD890-BB45-11CF-9ABC-0080C7E7B78D}", "1.0", "MSWINSCK.OCX",
           "Microsoft Winsock Control 6.0 (SP6)",
           [OcxControl("Winsock", "Winsock", 420, 420, invisible=True,
                       bag=["Protocol", "RemoteHost", "RemotePort", "LocalPort"])]),
    OcxLib("InetCtlsObjects", "{48E59290-9880-11CF-9754-00AA00C00908}", "1.0", "MSINET.OCX",
           "Microsoft Internet Transfer Control 6.0 (SP6)",
           [OcxControl("Inet", "Inet", 570, 570, invisible=True,
                       bag=["AccessType", "Protocol", "RemoteHost", "RemotePort", "URL", "Document", "UserName",
                            "Password", "Proxy", "RequestTimeout"])]),
    OcxLib("MSMAPI", "{20C62CAE-15DA-101B-B9A8-444553540000}", "1.1", "msmapi32.Ocx",
           "Microsoft MAPI Controls 6.0",
           # as the VB6 IDE writes them (VB6 oracle f_mapi5): the numbers and Booleans first, then the strings
           [OcxControl("MAPISession", "MAPISession", 570, 570, invisible=True,
                       bag=["DownloadMail", "LogonUI", "NewSession", "Password", "UserName"]),
            OcxControl("MAPIMessages", "MAPIMessages", 570, 570, invisible=True,
                       bag=["AddressEditFieldCount", "AddressModifiable", "AddressResolveUI", "FetchSorted",
                            "FetchUnreadOnly", "AddressCaption", "AddressLabel", "FetchMsgType"])]),
    OcxLib("MSMask", "{C932BA88-4374-101B-A56C-00AA003668DC}", "1.1", "MSMASK32.OCX",
           "Microsoft Masked Edit Control 6.0 (SP6)",
           [OcxControl("MaskEdBox", "MaskEdBox", 1095, 375, extra=[("PromptChar", "_")],
                       bag=["ClipMode", "Appearance", "BorderStyle", "BackColor", "ForeColor", "HideSelection",
                            "PromptInclude", "AllowPrompt", "AutoTab", "Enabled", "MousePointer", "OLEDragMode",
                            "OLEDropMode", "MaxLength", "Font", "Format", "Mask", "PromptChar"])]),
    OcxLib("MSDBGrid", "{00028C01-0000-0000-0000-000000000046}", "1.0", "DBGRID32.OCX",
           "Microsoft Data Bound Grid Control 5.0 (SP3)",
           # its design-time properties are in the OleObjectBlob of the .frx (lbvc/project/oleblob.py)
           [OcxControl("DBGrid", "DBGrid", 6495, 3015, version=None)]),
    OcxLib("MSDBCtls", "{FAEEE763-117E-101B-8933-08002B2F4F5A}", "1.1", "DBLIST32.OCX",
           "Microsoft Data Bound List Controls 6.0",
           [OcxControl("DBList", "DBList", 1935, 1035, bag=["ListField", "BoundColumn"]),
            OcxControl("DBCombo", "DBCombo", 1935, 315, extra=[("Text", "$NAME")],
                       bag=["ListField", "BoundColumn", "Style", "Text"])]),
    OcxLib("ComCtl3", "{38911DA0-E448-11D0-84A3-00DD01104159}", "1.1", "COMCT332.OCX",
           "Microsoft Windows Common Controls-3 6.0 (SP5)",
           # its bands: flat properties of the band number (vbprops.cool_bands); _Version is a string
           [OcxControl("CoolBar", "CoolBar", 4800, 420, version="6.7.9839", container=True,
                       extra=[("Align", 1), ("BandCount", 3), ("_CBWidth", "$W"), ("_CBHeight", "$H"),
                              ("MinHeight1", 360), ("NewRow1", False), ("MinHeight2", 360), ("NewRow2", False),
                              ("MinHeight3", 360), ("NewRow3", False)])]),
    OcxLib("MSRDC", "{F6125AB1-8AB1-11CE-A77F-08002B2F4E98}", "2.0", "MSRDC20.OCX",
           "Microsoft RemoteData Control 6.0 (SP6)",
           # as the VB6 IDE writes it (VB6 oracle f_rdo3): ResultsetType as RecordsetType, SQL as RecordSource,
           # Appearance twice
           [OcxControl("MSRDC", "MSRDC", 2415, 330,
                       extra=[("Options", 0), ("CursorDriver", 0), ("BOFAction", 0), ("EOFAction", 0),
                              ("RecordsetType", 1), ("LockType", 3), ("QueryType", 0), ("Prompt", 0),
                              ("Appearance", 1), ("QueryTimeout", 30), ("RowsetSize", 100), ("LoginTimeout", 15),
                              ("KeysetSize", 0), ("MaxRows", 0), ("ErrorThreshold", -1), ("BatchSize", 15),
                              ("BackColor", -2147483643), ("ForeColor", -2147483640), ("Enabled", -1),
                              ("ReadOnly", 0), ("Appearance", -1), ("DataSourceName", ""), ("RecordSource", ""),
                              ("UserName", ""), ("Password", ""), ("Connect", ""), ("LogMessages", ""),
                              ("Caption", "$NAME")])]),
    OcxLib("MSDataRepeaterLib", "{5C8CED40-8909-11D0-9483-00A0C91110ED}", "1.0", "MSDatRep.Ocx",
           "Microsoft DataRepeater Control 6.0 (OLEDB)",
           # as the VB6 IDE writes it (VB6 oracle f_drep3): _StreamID before _Version, the properties that are not
           # the defaults in this order, then RepeatedControlName and the RepeaterBinding(i) blocks (vbprops.set_drep)
           [OcxControl("DataRepeater", "DataRepeater", 3615, 2895, streamid=-1412567295, extra=[("Caption", "$NAME")],
                       bag=["RowIndicator", "Enabled", "Appearance", "BackColor", "ForeColor", "BorderStyle",
                            "MousePointer", "RightToLeft", "ScrollBars", "RowDividerStyle", "CaptionStyle", "Caption",
                            "Font", "IntegralHeight"])]),
    OcxLib("SysInfoLib", "{6FBA474E-43AC-11CE-9A0E-00AA0062BB4C}", "1.0", "SysInfo.Ocx",
           "Microsoft SysInfo Control 6.0",
           [OcxControl("SysInfo", "SysInfo", 570, 570, invisible=True)]),
    # phase 9.2: the WebBrowser of the Application Wizard (runtime/forms/ocx_web.inc, on QTextBrowser); as the VB6 IDE
    # writes it (VB6 oracle DEV-9/aw3 frmBrowser): ExtentX / ExtentY without "_", no _Version, these properties
    OcxLib("SHDocVwCtl", "{EAB22AC0-30C1-11CF-A7EB-0000C05BAE0B}", "1.1", "ieframe.dll",
           "Microsoft Internet Controls",
           [OcxControl("WebBrowser", "WebBrowser", 3735, 2535, version=None, extent="",
                       extra=[("ViewMode", 0), ("Offline", 0), ("Silent", 0), ("RegisterAsBrowser", 0),
                              ("RegisterAsDropTarget", 1), ("AutoArrange", False), ("NoClientEdge", False),
                              ("AlignLeft", False), ("NoWebView", False), ("HideFileNames", False),
                              ("SingleClick", False), ("SingleSelection", False), ("NoFolders", False),
                              ("Transparent", False), ("ViewID", "{0057D0E0-3573-11CF-AE69-08002B2E1262}"),
                              ("Location", "")],
                       bag=["ExtentX", "ExtentY", "ViewMode", "Offline", "Silent", "RegisterAsBrowser",
                            "RegisterAsDropTarget", "AutoArrange", "NoClientEdge", "AlignLeft", "NoWebView",
                            "HideFileNames", "SingleClick", "SingleSelection", "NoFolders", "Transparent", "ViewID",
                            "Location"])]),
    # phase 17: Microsoft Agent (runtime/forms/ocx_agent.inc): an icon of 32 x 32 pixels on the form; VB6 writes only
    # Left and Top (no size, no _Version: VB6 oracle DEV-17/ide1) and names the file "agentctl.dll"
    OcxLib("AgentObjectsCtl", "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}", "2.0", "agentctl.dll",
           "Microsoft Agent Control 2.0",
           [OcxControl("Agent", "Agent", 480, 480, version=None, invisible=True, extent=None)]),
    OcxLib("PicClip", "{27395F88-0C0C-101B-A3C9-08002B2F49FB}", "1.1", "PICCLP32.OCX",
           "Microsoft PictureClip Control 6.0 (SP6)",
           [OcxControl("PictureClip", "PictureClip", 1215, 1215, extra=[("_StockProps", 0)])]),
    # phase 29: the Windowless Controls (runtime/forms/wless.inc: the intrinsic controls); as the VB6 IDE writes them
    # (VB6 oracle DEV-29 w0: the defaults of a double click in the Toolbox; w0b: the order of each control's own
    # properties); the WLCombo writes a ListCount VB6 does not set (a random number): a new one here writes 0
    OcxLib("MSWLess", "{CFC13920-9EF4-11D0-B72F-0000C04D4C0A}", "6.0", "MSWLESS.OCX",
           "Microsoft Windowless Controls 6.0",
           [OcxControl("WLText", "WLText", 1575, 735,
                       extra=[("Text", "$NAME"), ("ForeColor", -2147483640), ("BackColor", -2147483643),
                              ("BorderStyle", 1), ("Appearance", 1)],
                       bag=["MaxLength", "Alignment", "ScrollBars", "HideSelection", "Locked", "MultiLine",
                            "RightToLeft", "PasswordChar", "Text", "ForeColor", "BackColor", "BorderStyle",
                            "Appearance", "MousePointer", "Enabled", "Font", "MouseIcon", "OLEDragMode",
                            "OLEDropMode"]),
            OcxControl("WLFrame", "WLFrame", 1575, 735,
                       extra=[("Caption", "$NAME"), ("BorderStyle", 1), ("Appearance", 1)],
                       bag=["Caption", "ForeColor", "BackColor", "BorderStyle", "Appearance", "MousePointer",
                            "Enabled", "Font", "MouseIcon", "OLEDropMode"]),
            OcxControl("WLCommand", "WLCommand", 1575, 735,
                       extra=[("Caption", "$NAME"), ("Appearance", 1)],
                       bag=["Caption", "BackColor", "Appearance", "MousePointer", "Enabled", "Font", "MouseIcon",
                            "OLEDropMode", "Style", "Picture", "DownPicture", "DisabledPicture", "MaskColor",
                            "UseMaskColor"]),
            OcxControl("WLCheck", "WLCheck", 1575, 735,
                       extra=[("Caption", "$NAME"), ("Appearance", 1)],
                       bag=["Caption", "ForeColor", "BackColor", "Appearance", "MousePointer", "Enabled", "Font",
                            "MouseIcon", "OLEDropMode", "Alignment", "Value", "Style", "Picture", "DownPicture",
                            "DisabledPicture", "MaskColor", "UseMaskColor"]),
            OcxControl("WLOption", "WLOption", 1575, 735,
                       extra=[("Caption", "$NAME"), ("Appearance", 1)],
                       bag=["Style", "Alignment", "Picture", "DownPicture", "DisabledPicture", "MaskColor", "Value",
                            "UseMaskColor", "Group", "Caption", "ForeColor", "BackColor", "Appearance",
                            "MousePointer", "Enabled", "Font", "MouseIcon", "OLEDropMode"]),
            OcxControl("WLCombo", "WLCombo", 1575, 315,
                       extra=[("ListCount", 0), ("Text", "$NAME"), ("ForeColor", -2147483640),
                              ("BackColor", -2147483643), ("Appearance", 1), ("List", "$WLLIST")],
                       bag=["Style", "ListCount", "IntegralHeight", "Locked", "Sorted", "Text", "ForeColor",
                            "BackColor", "Appearance", "MousePointer", "Enabled", "Font", "MouseIcon",
                            "OLEDragMode", "OLEDropMode", "List"]),
            OcxControl("WLList", "WLList", 1575, 645,
                       extra=[("IntegralHeight", True), ("ForeColor", -2147483640), ("BackColor", -2147483643),
                              ("Appearance", 1), ("List", "$WLLIST")],
                       bag=["Sorted", "ListCount", "IntegralHeight", "MultiSelect", "Style", "Columns", "ForeColor",
                            "BackColor", "Appearance", "MousePointer", "Enabled", "Font", "MouseIcon",
                            "OLEDragMode", "OLEDropMode", "List"]),
            OcxControl("WLHScroll", "WLHScroll", 1575, 735,
                       bag=["LargeChange", "SmallChange", "Min", "Max", "Value", "RightToLeft", "MousePointer",
                            "MouseIcon", "Enabled"]),
            OcxControl("WLVScroll", "WLVScroll", 1575, 735,
                       bag=["LargeChange", "SmallChange", "Min", "Max", "Value", "RightToLeft", "MousePointer",
                            "MouseIcon", "Enabled"])]),
] + [
    # phase 30: the old controls of the VB6 CD (Common\Tools\VB\Controls: MFC controls of VB4 / VB5); as the VB6 IDE
    # writes them (VB6 oracles DEV-30 d0: a double click in the Toolbox; d1 / d2 / d3: the order of each control's
    # properties, their defaults, pictures and fonts)
    OcxLib(key, guid, "1.0", file, title, ctls) for key, guid, file, title, ctls in (
        ("Threed", "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}", "THREED32.OCX", "Sheridan 3D Controls", [
            OcxControl("SSCheck", "SSCheck", 1575, 735, version=65536, stock=78, font_always=True,
                       extra=[("Caption", "$NAME"), ("Font", "$FONT")],
                       bag=["Caption", "ForeColor", "Font", "Enabled", "Alignment", "Value", "Font3D", "MousePointer",
                            "MouseIcon"]),
            OcxControl("SSFrame", "SSFrame", 1575, 735, version=65536, stock=14, font_always=True, container=True,
                       extra=[("Caption", "$NAME"), ("Font", "$FONT")],
                       bag=["Caption", "ForeColor", "Font", "Alignment", "ShadowColor", "Font3D", "ShadowStyle",
                            "MousePointer", "MouseIcon", "Enabled"]),
            OcxControl("SSCommand", "SSCommand", 1575, 735, version=65536, stock=78, extra=[("Caption", "$NAME")],
                       bag=["Caption", "ForeColor", "Font", "Enabled", "BevelWidth", "Value", "Font3D", "RoundedCorners",
                            "Outline", "AutoSize", "Picture", "MousePointer", "MouseIcon"]),
            OcxControl("SSPanel", "SSPanel", 1575, 735, version=65536, stock=15, font_always=True, container=True,
                       extra=[("Caption", "$NAME"), ("BackColor", 15790320), ("Font", "$FONT")],
                       bag=["Caption", "ForeColor", "BackColor", "Font", "BevelWidth", "BorderWidth", "BevelOuter",
                            "BevelInner", "RoundedCorners", "Outline", "FloodType", "FloodColor", "FloodPercent",
                            "FloodShowPct", "ShadowColor", "Font3D", "Alignment", "Autosize", "MousePointer",
                            "MouseIcon", "Enabled"]),
            OcxControl("SSOption", "SSOption", 1575, 735, version=65536, stock=78, font_always=True,
                       extra=[("Caption", "$NAME"), ("Font", "$FONT")],
                       bag=["Caption", "ForeColor", "Font", "Enabled", "Alignment", "Value", "Font3D", "MousePointer",
                            "MouseIcon"]),
            OcxControl("SSRibbon", "SSRibbon", 1575, 735, version=65536, stock=65, extra=[("BackColor", 15790320)],
                       bag=["BackColor", "Enabled", "Value", "GroupNumber", "GroupAllowAllUp", "PictureDnChange",
                            "Autosize", "RoundedCorners", "BevelWidth", "Outline", "PictureUp", "PictureDn",
                            "PictureDisabled", "MousePointer", "MouseIcon"])]),
        ("GaugeLib", "{7A080CC8-26E2-101B-AEBD-04021C009402}", "GAUGE32.OCX", "MicroHelp Gauge Control", [
            OcxControl("Gauge", "Gauge", 1575, 735, version=65536, stock=73, extra=[("NeedleWidth", 1)],
                       bag=["ForeColor", "BackColor", "Enabled", "InnerTop", "InnerLeft", "InnerRight", "InnerBottom",
                            "Max", "Min", "Value", "Style", "Autosize", "Picture", "NeedleWidth", "MousePointer",
                            "MouseIcon"])]),
        ("GraphLib", "{0842D103-1E19-101B-9AAF-1A1626551E7C}", "GRAPH32.OCX", "Pinnacle-BPS Graph Control", [
            OcxControl("Graph", "Graph", 1575, 1575, version=65536, stock=96,
                       extra=[("BorderStyle", 1), ("RandomData", 1), ("ColorData", 0), ("ExtraData", 0),
                              ("ExtraData[]", 0), ("FontFamily", 4), ("FontSize", 4), ("FontSize[0]", 200),
                              ("FontSize[1]", 150), ("FontSize[2]", 100), ("FontSize[3]", 100), ("FontStyle", 4),
                              ("GraphData", 0), ("GraphData[]", 0), ("LabelText", 0), ("LegendText", 0),
                              ("PatternData", 0), ("SymbolData", 0), ("XPosData", 0), ("XPosData[]", 0)],
                       bag=["BorderStyle", "Enabled", "Background", "BottomTitle", "Foreground", "GraphCaption",
                            "GraphStyle", "GraphTitle", "GraphType", "GridStyle", "IndexStyle", "LabelEvery", "Labels",
                            "LeftTitle", "LegendStyle", "LineStats", "NumPoints", "NumSets", "Palette",
                            "PatternedLines", "PrintStyle", "RandomData", "TickEvery", "Ticks", "YAxisMax", "YAxisMin",
                            "YAxisPos", "YAxisStyle", "YAxisTicks", "ColorData", "ExtraData", "ExtraData[]",
                            "FontFamily", "FontSize", "FontSize[0]", "FontSize[1]", "FontSize[2]", "FontSize[3]",
                            "FontStyle", "GraphData", "GraphData[]", "LabelText", "LegendText", "PatternData",
                            "SymbolData", "XPosData", "XPosData[]"])]),
        ("MSGrid", "{A8B3B723-0B5A-101B-B22E-00AA0037B2FC}", "GRID32.OCX", "Microsoft Grid Control", [
            OcxControl("Grid", "Grid", 1575, 735, version=65536, stock=77, font_always=True,
                       extra=[("BackColor", 16777215), ("Font", "$FONT")],
                       bag=["ForeColor", "BackColor", "Font", "BorderStyle", "Enabled", "Rows", "Cols", "FixedRows",
                            "FixedCols", "ScrollBars", "GridLines", "GridLineWidth", "FillStyle", "HighLight",
                            "MousePointer", "MouseIcon"])]),
        ("MSOutl", "{BE4F3AC8-AEC9-101A-947B-00DD010F7B46}", "MSOUTL32.OCX", "Microsoft Outline Control", [
            OcxControl("Outline", "Outline", 1575, 735, version=65536, stock=77, font_always=True,
                       extra=[("Font", "$FONT")],
                       bag=["ForeColor", "BackColor", "Font", "BorderStyle", "Enabled", "MousePointer", "MouseIcon",
                            "PathSeparator", "Style", "PicturePlus", "PictureMinus", "PictureLeaf", "PictureOpen",
                            "PictureClosed"])]),
        ("Spin", "{B16553C3-06DB-101B-85B2-0000C009BE81}", "SPIN32.OCX", "Outrider SpinButton Control", [
            OcxControl("SpinButton", "SpinButton", 1575, 735, version=65536, stock=73,
                       bag=["ForeColor", "BackColor", "Enabled", "BorderColor", "BorderThickness", "Delay",
                            "LightColor", "MouseIcon", "MousePointer", "ShadeColor", "ShadowBackColor",
                            "ShadowForeColor", "ShadowThickness", "SpinOrientation", "TdThickness"])]),
        ("AniBtn", "{F72CC888-5ADC-101B-A56C-00AA003668DC}", "ANIBTN32.OCX", "Desaware Animated Button Control", [
            OcxControl("AniPushButton", "AniPushButton", 1575, 735, version=65536, stock=111,
                       extra=[("Caption", "$NAME"), ("Picture", "$ANIFRAMES"), ("ButtonVersion", 1024)],
                       bag=["Caption", "ForeColor", "BackColor", "Font", "BorderStyle", "Enabled", "Picture", "Cycle",
                            "Value", "TextXpos", "TextYpos", "TextPosition", "PictureXpos", "PictureYpos",
                            "PictDrawMode", "Speed", "ClickFilter", "ClearFirst", "HideFocusBox", "ButtonVersion",
                            "MousePointer", "MouseIcon"])]),
        ("KeyStatLib", "{B9D22273-0C24-101B-AEBD-04021C009402}", "KEYSTA32.OCX", "MicroHelp Key State Control", [
            OcxControl("MhState", "MhState", 1575, 735, version=65536, stock=65, extra=[("MouseIcon", "$NOICON")],
                       bag=["BackColor", "Enabled", "Style", "Autosize", "TimerInterval", "MousePointer",
                            "MouseIcon"])]))
]
# the frames of a new AniPushButton (none) and the empty MouseIcon of a new MhState, as VB6 writes them (DEV-30 d0)
# (the records of the .frx, their length first)
ANI_NOFRAMES = bytes.fromhex("16000000808c2eb55c611b10a56c00aa003668dcffffe14f0010")
NO_ICON = bytes.fromhex("180000000452e30b918fce119de300aa004bb851") + b"lt\0\0" + b"\0\0\0\0"


def is_mfc(cls):
    """an old control of MFC (phase 30): its .frm layout"""
    lc = control_of(cls)
    return bool(lc and lc[1].stock is not None)


LIB_BY_KEY = {l.key.lower(): l for l in LIBS}
LIB_BY_GUID = {l.guid.upper(): l for l in LIBS}
# the class of a control (Lib.Cls) -> (library, control)
CONTROL = {f"{l.key}.{c.cls}": (l, c) for l in LIBS for c in l.controls}
CONTROL_LOW = {k.lower(): v for k, v in CONTROL.items()}


def lib_of_object_line(value):
    """'{GUID}#2.2#0; MSCOMCTL.OCX' (.vbp) or the .frm line -> the library, or None"""
    import re
    m = re.search(r"\{[0-9A-Fa-f-]{36}\}", value or "")
    return LIB_BY_GUID.get(m.group(0).upper()) if m else None


def control_of(cls):
    """'MSComctlLib.TreeView' -> (library, control) or None"""
    return CONTROL_LOW.get((cls or "").lower())


def extent_names(oc):
    """the names of the size in HIMETRIC a control writes: _ExtentX / _ExtentY, ExtentX / ExtentY (WebBrowser);
    None: none (Agent)"""
    px = getattr(oc, "extent", "_")
    return None if px is None else (px + "ExtentX", px + "ExtentY")


def extent(twips):
    """_ExtentX / _ExtentY: HIMETRIC (0.01 mm)"""
    return int(round(twips * 2540 / 1440))


def is_invisible(cls):
    lc = control_of(cls)
    return bool(lc and lc[1].invisible)


def is_container(cls):
    lc = control_of(cls)
    return bool(lc and lc[1].container)


# ---------------------------------------------------------------- the .ocx of COM (Phase 15.4)
# A library the forms runtime does not have: found by its type library (the registry, the Wine prefix, the folder of
# the project, the folders of Tools > Options / of the project: compiler/lbvc/reflibs.py); its controls are the
# coclasses of the type library marked as controls. VB6 names them Lib.Class, or LibCtl.Class when the library is
# not only of controls (no LIBFLAG_FCONTROL: MSScriptControlCtl, WMPLibCtl, SHDocVwCtl). On Windows the program has
# the control itself (com.c, AtlAxWin); the designer shows a box with its name.
import os
from types import SimpleNamespace

EXT = {}                                        # GUID (upper) -> OcxLib, or None (not found)
EXT_DOCS = {}                                   # key of an OcxLib of COM -> its type library document
SEARCH = {"vbp": None, "folders": None}


def set_search(vbp, folders=None):
    """where the type libraries of a project are looked for (its .vbp, the folders of Tools > Options)"""
    SEARCH["vbp"], SEARCH["folders"] = vbp, folders


def parse_object_line(value):
    """'{GUID}#7.0#0; MSCAL.OCX' (.vbp) or the .frm line -> (guid, version, lcid, file), or None"""
    import re
    m = re.search(r"(\{[0-9A-Fa-f-]{36}\})#([^#\"]*)#([^;\"]*)\"?\s*;\s*\"?([^\"]*)", value or "")
    if not m:
        return None
    return m.group(1).upper(), m.group(2).strip(), m.group(3).strip() or "0", m.group(4).strip()


def is_ext(cls_or_lib):
    """a control (Lib.Class) or a library (OcxLib) of COM, not one of the forms runtime"""
    if isinstance(cls_or_lib, OcxLib):
        return cls_or_lib.key in EXT_DOCS
    lc = control_of(cls_or_lib)
    return bool(lc and lc[0].key in EXT_DOCS)


def lib_from_doc(doc, file, version=None):
    """the OcxLib of a type library document (reflibs.lib_doc): its controls, the name VB6 gives them"""
    key = doc["library"] if doc.get("libflags", 2) & 2 else doc["library"] + "Ctl"
    controls = []
    for t in doc.get("types", []):
        fl = t.get("flags", [])
        if t.get("kind") == "coclass" and "control" in fl and "hidden" not in fl and "restricted" not in fl:
            oc = OcxControl(t["name"], t["name"], 2400, 1800, version=None)
            oc.clsid = (t.get("guid") or "").upper()
            controls.append(oc)
    if not controls:
        return None
    title = doc.get("helpstring") or doc.get("description") or doc["library"]
    lib = OcxLib(key, doc["guid"].upper(), version or doc.get("version", "1.0"), file, title, controls)
    return lib


def register(lib, doc):
    """an OcxLib of COM among the libraries the IDE knows (Components, Toolbox, the designer, Properties)"""
    if lib.key.lower() in LIB_BY_KEY:
        return LIB_BY_KEY[lib.key.lower()]
    LIBS.append(lib)
    LIB_BY_KEY[lib.key.lower()] = lib
    LIB_BY_GUID[lib.guid.upper()] = lib
    for c in lib.controls:
        CONTROL[f"{lib.key}.{c.cls}"] = (lib, c)
        CONTROL_LOW[f"{lib.key}.{c.cls}".lower()] = (lib, c)
    EXT_DOCS[lib.key] = doc
    try:
        from . import vbprops
        for c in lib.controls:
            vbprops.AX_PROPS[c.cls.lower()] = vbprops.ax_props(doc, c.cls)
    except Exception:                           # noqa: BLE001 - the Properties window then shows (Name) only
        import traceback
        if os.environ.get("LBSTUDIO_DEBUG"):
            traceback.print_exc()
    return lib


def ext_lib(guid, version="", lcid="0", file="", path=None):
    """the OcxLib of an .ocx of COM by its Object= line (or a file chosen with Browse: path), or None"""
    key = (guid or "").upper()
    if key in LIB_BY_GUID and LIB_BY_GUID[key].key not in EXT_DOCS:
        return LIB_BY_GUID[key]                 # one of the forms runtime
    if key in EXT and path is None:
        return EXT[key]
    lib = None
    try:
        from lbvc.reflibs import load_reference
        vbp = SEARCH["vbp"]
        ref = SimpleNamespace(kind="G", guid=key, version=version, lcid=lcid or "0", path=path or file,
                              description=file)
        doc = load_reference(ref, os.path.dirname(vbp) if vbp else None, vbp, SEARCH["folders"])
        if doc is not None:
            lib = lib_from_doc(doc, file or os.path.basename(path or ""), version or None)
            if lib is not None:
                lib = register(lib, doc)
    except Exception:                           # noqa: BLE001 - not a type library we can read: a box, as before
        lib = None
    EXT[key] = lib
    return lib


def ext_of_object_line(value):
    """lib_of_object_line, and an .ocx of COM when the forms runtime does not have it"""
    lib = lib_of_object_line(value)
    if lib is not None:
        return lib
    p = parse_object_line(value)
    return ext_lib(*p) if p else None
