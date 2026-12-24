/* lbaddinhost_tab.inc - made by mkaddinhost.py from data/vb6/typelibs/VBIDE.json and its Office description:
   do not edit */

static const AMember M_IAccessible[21] = {
    {"accParent", -5000L, 'g', "rpO:"},
    {"accChildCount", -5001L, 'g', "rpL"},
    {"accChild", -5002L, 'g', "V,rpO:"},
    {"accName", -5003L, 'g', "oV,rpS"},
    {"accValue", -5004L, 'g', "oV,rpS"},
    {"accDescription", -5005L, 'g', "oV,rpS"},
    {"accRole", -5006L, 'g', "oV,rpV"},
    {"accState", -5007L, 'g', "oV,rpV"},
    {"accHelp", -5008L, 'g', "oV,rpS"},
    {"accHelpTopic", -5009L, 'g', "pS,oV,rpL"},
    {"accKeyboardShortcut", -5010L, 'g', "oV,rpS"},
    {"accFocus", -5011L, 'g', "rpV"},
    {"accSelection", -5012L, 'g', "rpV"},
    {"accDefaultAction", -5013L, 'g', "oV,rpS"},
    {"accSelect", -5014L, 'f', "L,oV"},
    {"accLocation", -5015L, 'f', "pL,pL,pL,pL,oV"},
    {"accNavigate", -5016L, 'f', "L,oV,rpV"},
    {"accHitTest", -5017L, 'f', "L,L,rpV"},
    {"accDoDefaultAction", -5018L, 'f', "oV"},
    {"accName", -5003L, 'l', "oV,S"},
    {"accValue", -5004L, 'l', "oV,S"},
};
static const AMember M_U_IMsoDispObj[2] = {
    {"Application", 1610743808L, 'g', "rpO:"},
    {"Creator", 1610743809L, 'g', "rpL"},
};
static const AMember M_U_IMsoOleAccDispObj[2] = {
    {"Application", 1610809344L, 'g', "rpO:"},
    {"Creator", 1610809345L, 'g', "rpL"},
};
static const AMember M_CommandBars[17] = {
    {"ActionControl", 1610809344L, 'g', "rpO:CommandBarControl"},
    {"ActiveMenuBar", 1610809345L, 'g', "rpO:CommandBar"},
    {"Add", 1610809346L, 'f', "oV,oV,oV,oV,rpO:CommandBar"},
    {"Count", 1610809347L, 'g', "rpL"},
    {"DisplayTooltips", 1610809348L, 'g', "rpB"},
    {"DisplayTooltips", 1610809348L, 'l', "B"},
    {"DisplayKeysInTooltips", 1610809350L, 'g', "rpB"},
    {"DisplayKeysInTooltips", 1610809350L, 'l', "B"},
    {"FindControl", 1610809352L, 'f', "oV,oV,oV,oV,rpO:CommandBarControl"},
    {"Item", 0L, 'g', "V,rpO:CommandBar"},
    {"LargeButtons", 1610809354L, 'g', "rpB"},
    {"LargeButtons", 1610809354L, 'l', "B"},
    {"MenuAnimationStyle", 1610809356L, 'g', "rpL"},
    {"MenuAnimationStyle", 1610809356L, 'l', "L"},
    {"_NewEnum", -4L, 'g', "rpU"},
    {"Parent", 1610809359L, 'g', "rpO:"},
    {"ReleaseFocus", 1610809360L, 'f', ""},
};
static const AMember M_CommandBar[34] = {
    {"BuiltIn", 1610874880L, 'g', "rpB"},
    {"Context", 1610874881L, 'g', "rpS"},
    {"Context", 1610874881L, 'l', "S"},
    {"Controls", 1610874883L, 'g', "rpO:CommandBarControls"},
    {"Delete", 1610874884L, 'f', ""},
    {"Enabled", 1610874885L, 'g', "rpB"},
    {"Enabled", 1610874885L, 'l', "B"},
    {"FindControl", 1610874887L, 'f', "oV,oV,oV,oV,oV,rpO:CommandBarControl"},
    {"Height", 1610874888L, 'g', "rpL"},
    {"Height", 1610874888L, 'l', "L"},
    {"Index", 1610874890L, 'g', "rpL"},
    {"InstanceId", 1610874891L, 'g', "rpL"},
    {"Left", 1610874892L, 'g', "rpL"},
    {"Left", 1610874892L, 'l', "L"},
    {"Name", 1610874894L, 'g', "rpS"},
    {"Name", 1610874894L, 'l', "S"},
    {"NameLocal", 1610874896L, 'g', "rpS"},
    {"NameLocal", 1610874896L, 'l', "S"},
    {"Parent", 1610874898L, 'g', "rpO:"},
    {"Position", 1610874899L, 'g', "rpL"},
    {"Position", 1610874899L, 'l', "L"},
    {"RowIndex", 1610874901L, 'g', "rpL"},
    {"RowIndex", 1610874901L, 'l', "L"},
    {"Protection", 1610874903L, 'g', "rpL"},
    {"Protection", 1610874903L, 'l', "L"},
    {"Reset", 1610874905L, 'f', ""},
    {"ShowPopup", 1610874906L, 'f', "oV,oV"},
    {"Top", 1610874907L, 'g', "rpL"},
    {"Top", 1610874907L, 'l', "L"},
    {"Type", 1610874909L, 'g', "rpL"},
    {"Visible", 1610874910L, 'g', "rpB"},
    {"Visible", 1610874910L, 'l', "B"},
    {"Width", 1610874912L, 'g', "rpL"},
    {"Width", 1610874912L, 'l', "L"},
};
static const AMember M_CommandBarControls[5] = {
    {"Add", 1610809344L, 'f', "oV,oV,oV,oV,oV,rpO:CommandBarControl"},
    {"Count", 1610809345L, 'g', "rpL"},
    {"Item", 0L, 'g', "V,rpO:CommandBarControl"},
    {"_NewEnum", -4L, 'g', "rpU"},
    {"Parent", 1610809348L, 'g', "rpO:CommandBar"},
};
static const AMember M_CommandBarControl[53] = {
    {"BeginGroup", 1610874880L, 'g', "rpB"},
    {"BeginGroup", 1610874880L, 'l', "B"},
    {"BuiltIn", 1610874882L, 'g', "rpB"},
    {"Caption", 1610874883L, 'g', "rpS"},
    {"Caption", 1610874883L, 'l', "S"},
    {"Control", 1610874885L, 'g', "rpO:"},
    {"Copy", 1610874886L, 'f', "oV,oV,rpO:CommandBarControl"},
    {"Delete", 1610874887L, 'f', "oV"},
    {"DescriptionText", 1610874888L, 'g', "rpS"},
    {"DescriptionText", 1610874888L, 'l', "S"},
    {"Enabled", 1610874890L, 'g', "rpB"},
    {"Enabled", 1610874890L, 'l', "B"},
    {"Execute", 1610874892L, 'f', ""},
    {"Height", 1610874893L, 'g', "rpL"},
    {"Height", 1610874893L, 'l', "L"},
    {"HelpContextId", 1610874895L, 'g', "rpL"},
    {"HelpContextId", 1610874895L, 'l', "L"},
    {"HelpFile", 1610874897L, 'g', "rpS"},
    {"HelpFile", 1610874897L, 'l', "S"},
    {"Id", 1610874899L, 'g', "rpL"},
    {"Index", 1610874900L, 'g', "rpL"},
    {"InstanceId", 1610874901L, 'g', "rpL"},
    {"Move", 1610874902L, 'f', "oV,oV,rpO:CommandBarControl"},
    {"Left", 1610874903L, 'g', "rpL"},
    {"OLEUsage", 1610874904L, 'g', "rpL"},
    {"OLEUsage", 1610874904L, 'l', "L"},
    {"OnAction", 1610874906L, 'g', "rpS"},
    {"OnAction", 1610874906L, 'l', "S"},
    {"Parent", 1610874908L, 'g', "rpO:CommandBar"},
    {"Parameter", 1610874909L, 'g', "rpS"},
    {"Parameter", 1610874909L, 'l', "S"},
    {"Priority", 1610874911L, 'g', "rpL"},
    {"Priority", 1610874911L, 'l', "L"},
    {"Reset", 1610874913L, 'f', ""},
    {"SetFocus", 1610874914L, 'f', ""},
    {"Tag", 1610874915L, 'g', "rpS"},
    {"Tag", 1610874915L, 'l', "S"},
    {"TooltipText", 1610874917L, 'g', "rpS"},
    {"TooltipText", 1610874917L, 'l', "S"},
    {"Top", 1610874919L, 'g', "rpL"},
    {"Type", 1610874920L, 'g', "rpL"},
    {"Visible", 1610874921L, 'g', "rpB"},
    {"Visible", 1610874921L, 'l', "B"},
    {"Width", 1610874923L, 'g', "rpL"},
    {"Width", 1610874923L, 'l', "L"},
    {"Reserved1", 1610874925L, 'f', ""},
    {"Reserved2", 1610874926L, 'f', ""},
    {"Reserved3", 1610874927L, 'f', ""},
    {"Reserved4", 1610874928L, 'f', ""},
    {"Reserved5", 1610874929L, 'f', ""},
    {"Reserved6", 1610874930L, 'f', ""},
    {"Reserved7", 1610874931L, 'f', ""},
    {"Reserved8", 1610874932L, 'f', ""},
};
static const AMember M_CommandBarButton[12] = {
    {"BuiltInFace", 1610940416L, 'g', "rpB"},
    {"BuiltInFace", 1610940416L, 'l', "B"},
    {"CopyFace", 1610940418L, 'f', ""},
    {"FaceId", 1610940419L, 'g', "rpL"},
    {"FaceId", 1610940419L, 'l', "L"},
    {"PasteFace", 1610940421L, 'f', ""},
    {"ShortcutText", 1610940422L, 'g', "rpS"},
    {"ShortcutText", 1610940422L, 'l', "S"},
    {"State", 1610940424L, 'g', "rpL"},
    {"State", 1610940424L, 'l', "L"},
    {"Style", 1610940426L, 'g', "rpL"},
    {"Style", 1610940426L, 'l', "L"},
};
static const AMember M_CommandBarPopup[4] = {
    {"CommandBar", 1610940416L, 'g', "rpO:CommandBar"},
    {"Controls", 1610940417L, 'g', "rpO:CommandBarControls"},
    {"OLEMenuGroup", 1610940418L, 'g', "rpL"},
    {"OLEMenuGroup", 1610940418L, 'l', "L"},
};
static const AMember M_CommandBarComboBox[18] = {
    {"AddItem", 1610940416L, 'f', "S,oV"},
    {"Clear", 1610940417L, 'f', ""},
    {"DropDownLines", 1610940418L, 'g', "rpL"},
    {"DropDownLines", 1610940418L, 'l', "L"},
    {"DropDownWidth", 1610940420L, 'g', "rpL"},
    {"DropDownWidth", 1610940420L, 'l', "L"},
    {"List", 1610940422L, 'g', "L,rpS"},
    {"List", 1610940422L, 'l', "L,S"},
    {"ListCount", 1610940424L, 'g', "rpL"},
    {"ListHeaderCount", 1610940425L, 'g', "rpL"},
    {"ListHeaderCount", 1610940425L, 'l', "L"},
    {"ListIndex", 1610940427L, 'g', "rpL"},
    {"ListIndex", 1610940427L, 'l', "L"},
    {"RemoveItem", 1610940429L, 'f', "L"},
    {"Style", 1610940430L, 'g', "rpL"},
    {"Style", 1610940430L, 'l', "L"},
    {"Text", 1610940432L, 'g', "rpS"},
    {"Text", 1610940432L, 'l', "S"},
};
static const AMember M_Application[13] = {
    {"Name", 0L, 'g', "rpS"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:Application"},
    {"FullName", 10L, 'g', "rpS"},
    {"LastUsedPath", 11L, 'g', "rpS"},
    {"LastUsedPath", 11L, 'l', "S"},
    {"Version", 100L, 'g', "rpS"},
    {"ActiveProject", 101L, 'g', "rpO:_ProjectTemplate"},
    {"FileControl", 103L, 'g', "rpO:_FileControl"},
    {"AddInMenu", 104L, 'g', "rpO:SubMenu"},
    {"LoadProject", 105L, 'f', "S,B,rpO:_ProjectTemplate"},
    {"ReadOnlyMode", 106L, 'g', "rpI"},
    {"ReadOnlyMode", 106L, 'l', "I"},
};
static const AMember M_VBE[25] = {
    {"Name", 0L, 'g', "rpS"},
    {"FullName", 10L, 'g', "rpS"},
    {"LastUsedPath", 11L, 'g', "rpS"},
    {"LastUsedPath", 11L, 'l', "S"},
    {"Version", 100L, 'g', "rpS"},
    {"ReadOnlyMode", 106L, 'g', "rpI"},
    {"ReadOnlyMode", 106L, 'l', "I"},
    {"VBProjects", 107L, 'g', "rpO:_VBProjects"},
    {"CommandBars", 108L, 'g', "rpO:CommandBars"},
    {"CodePanes", 109L, 'g', "rpO:_CodePanes"},
    {"Windows", 110L, 'g', "rpO:_Windows"},
    {"Events", 111L, 'g', "rpO:Events"},
    {"Addins", 200L, 'g', "rpO:_AddIns"},
    {"ActiveVBProject", 201L, 'g', "rpO:_VBProject"},
    {"ActiveVBProject", 201L, 's', "O:_VBProject"},
    {"SelectedVBComponent", 202L, 'g', "rpO:_VBComponent"},
    {"TemplatePath", 203L, 'g', "rpS"},
    {"MainWindow", 204L, 'g', "rpO:Window"},
    {"ActiveWindow", 205L, 'g', "rpO:Window"},
    {"ActiveCodePane", 206L, 'g', "rpO:_CodePane"},
    {"ActiveCodePane", 206L, 's', "O:_CodePane"},
    {"Quit", 207L, 'f', ""},
    {"DisplayModel", 208L, 'g', "rpL"},
    {"DisplayModel", 208L, 'l', "L"},
    {"Reserved0", 209L, 'g', "rpO:_AddIns"},
};
static const AMember M_U_FileControl[4] = {
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:Application"},
    {"ConnectEvents", 100L, 'f', "O:,rpL"},
    {"DisconnectEvents", 101L, 'f', "L"},
};
static const AMember M_U_FileControlEvents[12] = {
    {"AfterAddFile", 1L, 'f', "S"},
    {"AfterChangeFileName", 2L, 'f', "I,S,S"},
    {"AfterCloseFile", 3L, 'f', "A"},
    {"AfterWriteFile", 4L, 'f', "S,I"},
    {"AfterRemoveFile", 5L, 'f', "S"},
    {"BeforeLoadFile", 6L, 'f', "A"},
    {"DoGetAddFileName", 7L, 'f', "A,pB"},
    {"DoGetNewFileName", 8L, 'f', "I,pS,S,pB"},
    {"DoGetOpenProjectName", 9L, 'f', "pS,pB"},
    {"RequestChangeFileName", 10L, 'f', "I,S,S,pB"},
    {"RequestWriteFile", 11L, 'f', "S,pB"},
    {"AfterNewProject", 12L, 'f', "S"},
};
static const AMember M_MenuItems[8] = {
    {"Item", 0L, 'f', "S,rpO:"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"Count", 10L, 'g', "rpL"},
    {"Add", 100L, 'f', "S,rpO:_MenuLine"},
    {"AddMenu", 101L, 'f', "S,rpO:SubMenu"},
    {"Remove", 102L, 'f', "O:,rpL"},
};
static const AMember M_SubMenu[7] = {
    {"MenuItems", 0L, 'g', "rpO:MenuItems"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:MenuItems"},
    {"Caption", 100L, 'g', "rpS"},
    {"Caption", 100L, 'l', "S"},
    {"Enabled", 101L, 'g', "rpB"},
    {"Enabled", 101L, 'l', "B"},
};
static const AMember M_U_MenuLine[14] = {
    {"Caption", 0L, 'g', "rpS"},
    {"Caption", 0L, 'l', "S"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:MenuItems"},
    {"Enabled", 100L, 'g', "rpB"},
    {"Enabled", 100L, 'l', "B"},
    {"Checked", 101L, 'g', "rpB"},
    {"Checked", 101L, 'l', "B"},
    {"HelpContextID", 102L, 'g', "rpL"},
    {"HelpContextID", 102L, 'l', "L"},
    {"HelpFile", 103L, 'g', "rpS"},
    {"HelpFile", 103L, 'l', "S"},
    {"ConnectEvents", 104L, 'f', "O:,rpL"},
    {"DisconnectEvents", 105L, 'f', "L"},
};
static const AMember M_MenuLineEvents[1] = {
    {"AfterClick", 1L, 'f', ""},
};
static const AMember M_Window[24] = {
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Collection", 2L, 'g', "rpO:_Windows"},
    {"Close", 99L, 'f', ""},
    {"Caption", 100L, 'g', "rpS"},
    {"Visible", 106L, 'g', "rpB"},
    {"Visible", 106L, 'l', "B"},
    {"Left", 101L, 'g', "rpL"},
    {"Left", 101L, 'l', "L"},
    {"Top", 103L, 'g', "rpL"},
    {"Top", 103L, 'l', "L"},
    {"Width", 105L, 'g', "rpL"},
    {"Width", 105L, 'l', "L"},
    {"Height", 107L, 'g', "rpL"},
    {"Height", 107L, 'l', "L"},
    {"WindowState", 109L, 'g', "rpL"},
    {"WindowState", 109L, 'l', "L"},
    {"SetFocus", 111L, 'f', ""},
    {"Type", 112L, 'g', "rpL"},
    {"SetKind", 113L, 'f', "L"},
    {"LinkedWindows", 116L, 'g', "rpO:_LinkedWindows"},
    {"LinkedWindowFrame", 117L, 'g', "rpO:Window"},
    {"Detach", 118L, 'f', ""},
    {"Attach", 119L, 'f', "L"},
    {"HWnd", 120L, 'g', "rpL"},
};
static const AMember M_U_Windows[6] = {
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Parent", 2L, 'g', "rpO:VBE"},
    {"Item", 0L, 'f', "V,rpO:Window"},
    {"Count", 201L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"CreateToolWindow", 300L, 'f', "O:AddIn,S,S,S,pO:,rpO:Window"},
};
static const AMember M_U_LinkedWindows[7] = {
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Parent", 2L, 'g', "rpO:Window"},
    {"Item", 0L, 'f', "V,rpO:Window"},
    {"Count", 201L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"Remove", 202L, 'f', "O:Window"},
    {"Add", 203L, 'f', "O:Window"},
};
static const AMember M_Events[7] = {
    {"VBProjectsEvents", 200L, 'g', "rpO:_VBProjectsEvents"},
    {"VBComponentsEvents", 201L, 'g', "O:_VBProject,rpO:_VBComponentsEvents"},
    {"ReferencesEvents", 202L, 'g', "O:_VBProject,rpO:_ReferencesEvents"},
    {"VBControlsEvents", 203L, 'g', "O:_VBProject,O:VBForm,rpO:_ContainedVBControlsEvents"},
    {"SelectedVBControlsEvents", 204L, 'g', "O:_VBProject,O:VBForm,rpO:_SelectedVBControlsEvents"},
    {"CommandBarEvents", 205L, 'g', "O:,rpO:_CommandBarControlEvents"},
    {"FileControlEvents", 206L, 'g', "O:_VBProject,rpO:_VBFileControlEvents"},
};
static const AMember M_U_VBProjectsEvents[1] = {{0, 0, 0, 0}};
static const AMember M_U_dispVBProjectsEvents[4] = {
    {"ItemAdded", 1L, 'f', "O:_VBProject"},
    {"ItemRemoved", 2L, 'f', "O:_VBProject"},
    {"ItemRenamed", 3L, 'f', "O:_VBProject,S"},
    {"ItemActivated", 4L, 'f', "O:_VBProject"},
};
static const AMember M_U_VBComponentsEvents[1] = {{0, 0, 0, 0}};
static const AMember M_U_dispVBComponentsEvents[6] = {
    {"ItemAdded", 1L, 'f', "O:_VBComponent"},
    {"ItemRemoved", 2L, 'f', "O:_VBComponent"},
    {"ItemRenamed", 3L, 'f', "O:_VBComponent,S"},
    {"ItemSelected", 4L, 'f', "O:_VBComponent"},
    {"ItemActivated", 5L, 'f', "O:_VBComponent"},
    {"ItemReloaded", 6L, 'f', "O:_VBComponent"},
};
static const AMember M_U_ReferencesEvents[1] = {{0, 0, 0, 0}};
static const AMember M_U_dispReferencesEvents[2] = {
    {"ItemAdded", 1L, 'f', "O:Reference"},
    {"ItemRemoved", 2L, 'f', "O:Reference"},
};
static const AMember M_U_ContainedVBControlsEvents[1] = {{0, 0, 0, 0}};
static const AMember M_U_dispContainedVBControlsEvents[3] = {
    {"ItemAdded", 1L, 'f', "O:VBControl"},
    {"ItemRemoved", 2L, 'f', "O:VBControl"},
    {"ItemRenamed", 3L, 'f', "O:VBControl,S,L"},
};
static const AMember M_U_SelectedVBControlsEvents[1] = {{0, 0, 0, 0}};
static const AMember M_U_dispSelectedVBControlsEvents[2] = {
    {"ItemAdded", 1L, 'f', "O:VBControl"},
    {"ItemRemoved", 2L, 'f', "O:VBControl"},
};
static const AMember M_U_CommandBarControlEvents[1] = {{0, 0, 0, 0}};
static const AMember M_U_dispCommandBarControlEvents[1] = {
    {"Click", 1L, 'f', "O:,pB,pB"},
};
static const AMember M_U_VBFileControlEvents[1] = {{0, 0, 0, 0}};
static const AMember M_U_dispVBFileControlEvents[9] = {
    {"AfterAddFile", 1L, 'f', "O:_VBProject,L,S"},
    {"AfterChangeFileName", 2L, 'f', "O:_VBProject,L,S,S"},
    {"AfterCloseFile", 3L, 'f', "O:_VBProject,L,S,B"},
    {"AfterWriteFile", 4L, 'f', "O:_VBProject,L,S,I"},
    {"AfterRemoveFile", 5L, 'f', "O:_VBProject,L,S"},
    {"BeforeLoadFile", 6L, 'f', "O:_VBProject,pA"},
    {"DoGetNewFileName", 8L, 'f', "O:_VBProject,L,pS,S,pB"},
    {"RequestChangeFileName", 10L, 'f', "O:_VBProject,L,S,S,pB"},
    {"RequestWriteFile", 11L, 'f', "O:_VBProject,S,pB"},
};
static const AMember M_U_ProjectTemplate[20] = {
    {"ActiveForm", 0L, 'g', "rpO:FormTemplate"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:Application"},
    {"SelectedComponents", 100L, 'g', "rpO:SelectedComponents"},
    {"AddFile", 101L, 'f', "S,rpS"},
    {"RemoveComponent", 102L, 'f', "O:_Component,B,rpB"},
    {"AddReference", 103L, 'f', "oV,oV,oV,oV"},
    {"AddToolboxTypelib", 104L, 'f', "S,I,I,oV"},
    {"AddToolboxProgID", 105L, 'f', "S,oV"},
    {"AddToolboxVBX", 106L, 'f', "S"},
    {"AddFormTemplate", 107L, 'f', "rpO:FormTemplate"},
    {"AddMDIFormTemplate", 108L, 'f', "rpO:FormTemplate"},
    {"FileName", 109L, 'g', "rpS"},
    {"IsDirty", 110L, 'g', "rpB"},
    {"IsDirty", 110L, 'l', "B"},
    {"WriteProperty", 111L, 'f', "S,S,S"},
    {"ReadProperty", 112L, 'f', "S,S,rpS"},
    {"ConnectEvents", 113L, 'f', "O:,rpL"},
    {"DisconnectEvents", 114L, 'f', "L"},
    {"Components", 115L, 'g', "rpO:_Components"},
};
static const AMember M_ProjectTemplateEvents[4] = {
    {"CheckIn", 1L, 'f', ""},
    {"CheckOut", 2L, 'f', ""},
    {"Fetch", 3L, 'f', ""},
    {"UncheckOut", 4L, 'f', ""},
};
static const AMember M_U_VBProject[31] = {
    {"Name", 0L, 'g', "rpS"},
    {"Name", 0L, 'l', "S"},
    {"AddToolboxProgID", 105L, 'f', "S,oV"},
    {"FileName", 109L, 'g', "rpS"},
    {"IsDirty", 110L, 'g', "rpB"},
    {"IsDirty", 110L, 'l', "B"},
    {"WriteProperty", 111L, 'f', "S,S,S"},
    {"ReadProperty", 112L, 'f', "S,S,rpS"},
    {"HelpFile", 116L, 'g', "rpS"},
    {"HelpFile", 116L, 'l', "S"},
    {"HelpContextID", 117L, 'g', "rpL"},
    {"HelpContextID", 117L, 'l', "L"},
    {"Description", 118L, 'g', "rpS"},
    {"Description", 118L, 'l', "S"},
    {"References", 120L, 'g', "rpO:_References"},
    {"VBE", 122L, 'g', "rpO:VBE"},
    {"Collection", 123L, 'g', "rpO:_VBProjects"},
    {"StartMode", 125L, 'g', "rpL"},
    {"StartMode", 125L, 'l', "L"},
    {"CompatibleOleServer", 126L, 'g', "rpS"},
    {"CompatibleOleServer", 126L, 'l', "S"},
    {"SaveAs", 127L, 'f', "S"},
    {"MakeCompiledFile", 128L, 'f', ""},
    {"Type", 129L, 'g', "rpL"},
    {"Type", 129L, 'l', "L"},
    {"IconState", 130L, 'g', "rpL"},
    {"IconState", 130L, 'l', "L"},
    {"Saved", 133L, 'g', "rpB"},
    {"VBComponents", 135L, 'g', "rpO:_VBComponents"},
    {"BuildFileName", 136L, 'g', "rpS"},
    {"BuildFileName", 136L, 'l', "S"},
};
static const AMember M_VBNewProjects[4] = {
    {"Item", 0L, 'f', "V,rpO:_VBProject"},
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Count", 2L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
};
static const AMember M_U_VBProjects[15] = {
    {"Item", 0L, 'f', "V,rpO:_VBProject"},
    {"VBE", 20L, 'g', "rpO:VBE"},
    {"Parent", 2L, 'g', "rpO:VBE"},
    {"Count", 10L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"Add", 128L, 'f', "L,oB,rpO:_VBProject"},
    {"AddFromTemplate", 129L, 'f', "S,oB,rpO:VBNewProjects"},
    {"AddFromFile", 130L, 'f', "S,oB,rpO:VBNewProjects"},
    {"Remove", 131L, 'f', "O:_VBProject"},
    {"StartProject", 132L, 'g', "rpO:_VBProject"},
    {"StartProject", 132L, 'l', "O:_VBProject"},
    {"FileName", 133L, 'f', "rpS"},
    {"IconState", 134L, 'g', "rpL"},
    {"IconState", 134L, 'l', "L"},
    {"SaveAs", 135L, 'f', "S"},
};
static const AMember M_SelectedComponents[5] = {
    {"Item", 0L, 'f', "L,rpO:_Component"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:_VBProject"},
    {"Count", 10L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
};
static const AMember M_U_Components[5] = {
    {"Item", 0L, 'f', "V,rpO:_Component"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:_ProjectTemplate"},
    {"Count", 10L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
};
static const AMember M_U_VBComponents[12] = {
    {"Item", 0L, 'f', "V,rpO:_VBComponent"},
    {"Parent", 2L, 'g', "rpO:_VBProject"},
    {"Count", 10L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"Remove", 11L, 'f', "O:_VBComponent"},
    {"Add", 12L, 'f', "L,rpO:_VBComponent"},
    {"VBE", 20L, 'g', "rpO:VBE"},
    {"StartUpObject", 21L, 'g', "rpV"},
    {"StartUpObject", 21L, 'l', "V"},
    {"AddFile", 22L, 'f', "S,oB,rpO:_VBComponent"},
    {"AddFromTemplate", 23L, 'f', "S,rpO:_VBComponent"},
    {"AddCustom", 24L, 'f', "S,rpO:_VBComponent"},
};
static const AMember M_U_Component[13] = {
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:_Components"},
    {"IsDirty", 10L, 'g', "rpB"},
    {"IsDirty", 10L, 'l', "B"},
    {"FileNames", 11L, 'g', "I,rpS"},
    {"SaveAs", 12L, 'f', "S,rpB"},
    {"FileCount", 13L, 'g', "rpI"},
    {"IconState", 14L, 'g', "rpL"},
    {"IconState", 14L, 'l', "L"},
    {"InsertFile", 46L, 'f', "S"},
    {"Reload", 47L, 'f', ""},
    {"Name", 48L, 'g', "rpS"},
    {"Name", 48L, 'l', "S"},
};
static const AMember M_U_VBComponent[27] = {
    {"IsDirty", 10L, 'g', "rpB"},
    {"IsDirty", 10L, 'l', "B"},
    {"FileNames", 11L, 'g', "I,rpS"},
    {"SaveAs", 12L, 'f', "S,rpB"},
    {"FileCount", 13L, 'g', "rpI"},
    {"IconState", 14L, 'g', "rpL"},
    {"IconState", 14L, 'l', "L"},
    {"InsertFile", 46L, 'f', "S"},
    {"Reload", 47L, 'f', ""},
    {"Name", 48L, 'g', "rpS"},
    {"Name", 48L, 'l', "S"},
    {"Designer", 49L, 'g', "rpO:"},
    {"CodeModule", 50L, 'g', "rpO:_CodeModule"},
    {"Type", 51L, 'g', "rpL"},
    {"VBE", 53L, 'g', "rpO:VBE"},
    {"Collection", 54L, 'g', "rpO:_VBComponents"},
    {"HasOpenDesigner", 55L, 'g', "rpB"},
    {"Properties", 56L, 'g', "rpO:_Properties"},
    {"DesignerWindow", 57L, 'f', "rpO:Window"},
    {"ReadProperty", 58L, 'f', "S,rpS"},
    {"WriteProperty", 59L, 'f', "S,S"},
    {"Activate", 60L, 'f', ""},
    {"HelpContextID", 61L, 'g', "rpL"},
    {"HelpContextID", 61L, 'l', "L"},
    {"Description", 62L, 'g', "rpS"},
    {"Description", 62L, 'l', "S"},
    {"DesignerID", 63L, 'g', "rpS"},
};
static const AMember M_FormTemplate[7] = {
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:_ProjectTemplate"},
    {"SelectedControlTemplates", 42L, 'g', "rpO:SelectedControlTemplates"},
    {"ControlTemplates", 43L, 'g', "rpO:ControlTemplates"},
    {"Properties", 44L, 'g', "rpO:_Properties"},
    {"AddMenuTemplate", 45L, 'f', "S,O:ControlTemplate,rpO:ControlTemplate"},
    {"InsertFile", 46L, 'f', "S"},
};
static const AMember M_VBForm[8] = {
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Parent", 2L, 'g', "rpO:_VBComponent"},
    {"ContainedVBControls", 42L, 'g', "rpO:_ContainedVBControls"},
    {"SelectedVBControls", 43L, 'g', "rpO:_SelectedControls"},
    {"CanPaste", 44L, 'g', "rpB"},
    {"Paste", 45L, 'f', ""},
    {"SelectAll", 46L, 'f', "rpL"},
    {"VBControls", 47L, 'g', "rpO:_VBControls"},
};
static const AMember M_ControlTemplate[7] = {
    {"ClassName", 0L, 'g', "rpS"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:ControlTemplates"},
    {"Container", 41L, 'g', "rpO:"},
    {"Container", 41L, 's', "O:"},
    {"Properties", 42L, 'g', "rpO:_Properties"},
    {"ZOrder", 43L, 'f', "L,rpO:ControlTemplate"},
};
static const AMember M_VBControl[14] = {
    {"ClassName", 0L, 'g', "rpS"},
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Collection", 2L, 'g', "rpO:_VBControls"},
    {"Container", 41L, 'g', "rpO:"},
    {"Container", 41L, 's', "O:"},
    {"Properties", 42L, 'g', "rpO:_Properties"},
    {"ContainedVBControls", 43L, 'g', "rpO:_ContainedVBControls"},
    {"InSelection", 44L, 'g', "rpB"},
    {"InSelection", 44L, 'l', "B"},
    {"ControlObject", 45L, 'g', "rpO:"},
    {"ControlType", 46L, 'g', "rpL"},
    {"ZOrder", 47L, 'f', "L,rpO:VBControl"},
    {"ProgId", 48L, 'g', "rpS"},
    {"WizardHook", 49L, 'g', "rpU"},
};
static const AMember M_Property[12] = {
    {"Value", 0L, 'g', "rpV"},
    {"Value", 0L, 'l', "V"},
    {"IndexedValue", 3L, 'g', "V,oV,oV,oV,rpV"},
    {"IndexedValue", 3L, 'l', "V,oV,oV,oV,V"},
    {"NumIndices", 4L, 'g', "rpI"},
    {"Application", 1L, 'g', "rpO:"},
    {"Parent", 2L, 'g', "rpO:_Properties"},
    {"Name", 40L, 'g', "rpS"},
    {"VBE", 41L, 'g', "rpO:VBE"},
    {"Collection", 42L, 'g', "rpO:_Properties"},
    {"Object", 45L, 'g', "rpU"},
    {"Object", 45L, 's', "U"},
};
static const AMember M_U_Properties[6] = {
    {"Item", 0L, 'f', "V,rpO:Property"},
    {"Application", 1L, 'g', "rpO:"},
    {"Parent", 2L, 'g', "rpO:"},
    {"Count", 40L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"VBE", 10L, 'g', "rpO:VBE"},
};
static const AMember M_ControlTemplates[6] = {
    {"Item", 0L, 'f', "V,oV,rpO:ControlTemplate"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:FormTemplate"},
    {"Count", 40L, 'g', "rpL"},
    {"Add", 42L, 'f', "S,oV,rpO:ControlTemplate"},
    {"_NewEnum", -4L, 'f', "rpU"},
};
static const AMember M_U_ContainedVBControls[7] = {
    {"Item", 0L, 'f', "V,oV,rpO:VBControl"},
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Parent", 2L, 'g', "rpO:"},
    {"Count", 40L, 'g', "rpL"},
    {"Add", 42L, 'f', "S,oO:VBControl,oB,rpO:VBControl"},
    {"Remove", 43L, 'f', "O:VBControl"},
    {"_NewEnum", -4L, 'f', "rpU"},
};
static const AMember M_U_VBControls[1] = {{0, 0, 0, 0}};
static const AMember M_SelectedControlTemplates[5] = {
    {"Item", 0L, 'f', "L,rpO:ControlTemplate"},
    {"Application", 1L, 'g', "rpO:Application"},
    {"Parent", 2L, 'g', "rpO:FormTemplate"},
    {"Count", 40L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
};
static const AMember M_U_SelectedControls[8] = {
    {"Item", 0L, 'f', "V,oV,rpO:VBControl"},
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Parent", 2L, 'g', "rpO:VBForm"},
    {"Count", 40L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"Clear", 43L, 'f', "rpL"},
    {"Cut", 44L, 'f', ""},
    {"Copy", 45L, 'f', ""},
};
static const AMember M_U_AddIns[6] = {
    {"Item", 0L, 'f', "V,rpO:AddIn"},
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Parent", 2L, 'g', "rpO:VBE"},
    {"Count", 40L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"Update", 41L, 'f', ""},
};
static const AMember M_AddIn[10] = {
    {"Description", 0L, 'g', "rpS"},
    {"Description", 0L, 'l', "S"},
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Collection", 2L, 'g', "rpO:_AddIns"},
    {"ProgId", 3L, 'g', "rpS"},
    {"Guid", 4L, 'g', "rpS"},
    {"Connect", 6L, 'g', "rpB"},
    {"Connect", 6L, 'l', "B"},
    {"Object", 7L, 'g', "rpO:"},
    {"Object", 7L, 'l', "O:"},
};
static const AMember M_IDTExtensibility[4] = {
    {"OnConnection", 1L, 'f', "O:,L,O:AddIn,pA"},
    {"OnDisconnection", 2L, 'f', "L,pA"},
    {"OnAddInsUpdate", 3L, 'f', "pA"},
    {"OnStartupComplete", 4L, 'f', "pA"},
};
static const AMember M_U_CodeModule[20] = {
    {"Parent", 1610743808L, 'g', "rpO:_VBComponent"},
    {"VBE", 1610743809L, 'g', "rpO:VBE"},
    {"Name", 0L, 'g', "rpS"},
    {"Name", 0L, 'l', "S"},
    {"AddFromString", 1610743812L, 'f', "S"},
    {"AddFromFile", 1610743813L, 'f', "S"},
    {"Lines", 1610743814L, 'g', "L,L,rpS"},
    {"CountOfLines", 1610743815L, 'g', "rpL"},
    {"InsertLines", 1610743816L, 'f', "L,S"},
    {"DeleteLines", 1610743817L, 'f', "L,oL"},
    {"ReplaceLine", 1610743818L, 'f', "L,S"},
    {"ProcStartLine", 1610743819L, 'g', "S,L,rpL"},
    {"ProcCountLines", 1610743820L, 'g', "S,L,rpL"},
    {"ProcBodyLine", 1610743821L, 'g', "S,L,rpL"},
    {"ProcOfLine", 1610743822L, 'g', "L,pL,rpS"},
    {"CountOfDeclarationLines", 1610743823L, 'g', "rpL"},
    {"CreateEventProc", 1610743824L, 'f', "S,S,rpL"},
    {"Find", 1610743825L, 'f', "S,pL,pL,pL,pL,oB,oB,oB,rpB"},
    {"CodePane", 1610743826L, 'g', "rpO:_CodePane"},
    {"Members", 1610743827L, 'g', "rpO:_Members"},
};
static const AMember M_U_CodePanes[7] = {
    {"Parent", 1610743808L, 'g', "rpO:VBE"},
    {"VBE", 1610743809L, 'g', "rpO:VBE"},
    {"Item", 0L, 'f', "V,rpO:_CodePane"},
    {"Count", 1610743811L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"Current", 1610743813L, 'g', "rpO:_CodePane"},
    {"Current", 1610743813L, 'l', "O:_CodePane"},
};
static const AMember M_U_CodePane[11] = {
    {"Collection", 1610743808L, 'g', "rpO:_CodePanes"},
    {"VBE", 1610743809L, 'g', "rpO:VBE"},
    {"Window", 1610743810L, 'g', "rpO:Window"},
    {"GetSelection", 1610743811L, 'f', "pL,pL,pL,pL"},
    {"SetSelection", 1610743812L, 'f', "L,L,L,L"},
    {"TopLine", 1610743813L, 'g', "rpL"},
    {"TopLine", 1610743813L, 'l', "L"},
    {"CountOfVisibleLines", 1610743815L, 'g', "rpL"},
    {"CodeModule", 1610743816L, 'g', "rpO:_CodeModule"},
    {"Show", 1610743817L, 'f', ""},
    {"CodePaneView", 1610743818L, 'g', "rpL"},
};
static const AMember M_U_References[8] = {
    {"Parent", 1610743808L, 'g', "rpO:_VBProject"},
    {"VBE", 1610743809L, 'g', "rpO:VBE"},
    {"Item", 0L, 'f', "V,rpO:Reference"},
    {"Count", 1610743811L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
    {"AddFromGuid", 1610743813L, 'f', "S,L,L,rpO:Reference"},
    {"AddFromFile", 1610743814L, 'f', "S,rpO:Reference"},
    {"Remove", 1610743815L, 'f', "O:Reference"},
};
static const AMember M_Reference[11] = {
    {"Collection", 1610743808L, 'g', "rpO:_References"},
    {"VBE", 1610743809L, 'g', "rpO:VBE"},
    {"Name", 1610743810L, 'g', "rpS"},
    {"Guid", 1610743811L, 'g', "rpS"},
    {"Major", 1610743812L, 'g', "rpL"},
    {"Minor", 1610743813L, 'g', "rpL"},
    {"FullPath", 1610743814L, 'g', "rpS"},
    {"BuiltIn", 1610743815L, 'g', "rpB"},
    {"IsBroken", 1610743816L, 'g', "rpB"},
    {"Type", 1610743817L, 'g', "rpL"},
    {"Description", 1610743818L, 'g', "rpS"},
};
static const AMember M_U_dispReferencesU_Events[2] = {
    {"ItemAdded", 0L, 'f', "O:Reference"},
    {"ItemRemoved", 1L, 'f', "O:Reference"},
};
static const AMember M_U_Members[5] = {
    {"Parent", 1610743808L, 'g', "rpO:_CodeModule"},
    {"VBE", 1610743809L, 'g', "rpO:VBE"},
    {"Item", 0L, 'f', "V,rpO:Member"},
    {"Count", 1610743811L, 'g', "rpL"},
    {"_NewEnum", -4L, 'f', "rpU"},
};
static const AMember M_Member[31] = {
    {"Collection", 0L, 'g', "rpO:_Members"},
    {"VBE", 1L, 'g', "rpO:VBE"},
    {"Name", 2L, 'g', "rpS"},
    {"Type", 3L, 'g', "rpL"},
    {"Scope", 4L, 'g', "rpL"},
    {"Static", 5L, 'g', "rpB"},
    {"CodeLocation", 6L, 'g', "rpL"},
    {"Description", 7L, 'g', "rpS"},
    {"Description", 7L, 'l', "S"},
    {"HelpContextID", 8L, 'g', "rpL"},
    {"HelpContextID", 8L, 'l', "L"},
    {"Hidden", 9L, 'g', "rpB"},
    {"Hidden", 9L, 'l', "B"},
    {"Browsable", 10L, 'g', "rpB"},
    {"Browsable", 10L, 'l', "B"},
    {"UIDefault", 11L, 'g', "rpB"},
    {"UIDefault", 11L, 'l', "B"},
    {"StandardMethod", 12L, 'g', "rpL"},
    {"StandardMethod", 12L, 'l', "L"},
    {"Bindable", 13L, 'g', "rpB"},
    {"Bindable", 13L, 'l', "B"},
    {"DefaultBind", 14L, 'g', "rpB"},
    {"DefaultBind", 14L, 'l', "B"},
    {"DisplayBind", 15L, 'g', "rpB"},
    {"DisplayBind", 15L, 'l', "B"},
    {"RequestEdit", 16L, 'g', "rpB"},
    {"RequestEdit", 16L, 'l', "B"},
    {"Category", 17L, 'g', "rpS"},
    {"Category", 17L, 'l', "S"},
    {"PropertyPage", 18L, 'g', "rpS"},
    {"PropertyPage", 18L, 'l', "S"},
};
static const AMember M_U_VBBuildEvents[1] = {{0, 0, 0, 0}};
static const AMember M_U_dispVBBuildEvents[3] = {
    {"BeginCompile", 1L, 'f', "O:_VBProject"},
    {"EnterRunMode", 2L, 'f', ""},
    {"EnterDesignMode", 3L, 'f', ""},
};
static const AMember M_Events2[1] = {
    {"VBBuildEvents", 1000L, 'g', "rpO:_VBBuildEvents"},
};

static HRESULT STDMETHODCALLTYPE T_IAccessible_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_IAccessible[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_1(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_IAccessible[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_2(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_3(void *t, VARIANT a0, BSTR * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[3], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_4(void *t, VARIANT a0, BSTR * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[4], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_5(void *t, VARIANT a0, BSTR * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[5], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_6(void *t, VARIANT a0, VARIANT * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[6], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_7(void *t, VARIANT a0, VARIANT * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[7], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_8(void *t, VARIANT a0, BSTR * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[8], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_9(void *t, BSTR * a0, VARIANT a1, LONG * r)
{
    VARIANT v[2];
    ah_ref(&v[0], VT_BYREF|VT_BSTR, (void *)a0);
    v[1] = a1;
    return ah_call(t, &M_IAccessible[9], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_10(void *t, VARIANT a0, BSTR * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[10], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_11(void *t, VARIANT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_IAccessible[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_12(void *t, VARIANT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_IAccessible[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_13(void *t, VARIANT a0, BSTR * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[13], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_14(void *t, LONG a0, VARIANT a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    v[1] = a1;
    return ah_call(t, &M_IAccessible[14], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_15(void *t, LONG * a0, LONG * a1, LONG * a2, LONG * a3, VARIANT a4)
{
    VARIANT v[5];
    ah_ref(&v[0], VT_BYREF|VT_I4, (void *)a0);
    ah_ref(&v[1], VT_BYREF|VT_I4, (void *)a1);
    ah_ref(&v[2], VT_BYREF|VT_I4, (void *)a2);
    ah_ref(&v[3], VT_BYREF|VT_I4, (void *)a3);
    v[4] = a4;
    return ah_call(t, &M_IAccessible[15], v, 5, 0);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_16(void *t, LONG a0, VARIANT a1, VARIANT * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    v[1] = a1;
    return ah_call(t, &M_IAccessible[16], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_17(void *t, LONG a0, LONG a1, VARIANT * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    return ah_call(t, &M_IAccessible[17], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_18(void *t, VARIANT a0)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_IAccessible[18], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_19(void *t, VARIANT a0, BSTR a1)
{
    VARIANT v[2];
    v[0] = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_IAccessible[19], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_IAccessible_20(void *t, VARIANT a0, BSTR a1)
{
    VARIANT v[2];
    v[0] = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_IAccessible[20], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_IMsoDispObj_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_IMsoDispObj[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_IMsoDispObj_1(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_IMsoDispObj[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_IMsoOleAccDispObj_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_IMsoOleAccDispObj[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_IMsoOleAccDispObj_1(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_IMsoOleAccDispObj[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_2(void *t, VARIANT a0, VARIANT a1, VARIANT a2, VARIANT a3, IDispatch * * r)
{
    VARIANT v[4];
    v[0] = a0;
    v[1] = a1;
    v[2] = a2;
    v[3] = a3;
    return ah_call(t, &M_CommandBars[2], v, 4, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_4(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_5(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBars[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_6(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_7(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBars[7], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_8(void *t, VARIANT a0, VARIANT a1, VARIANT a2, VARIANT a3, IDispatch * * r)
{
    VARIANT v[4];
    v[0] = a0;
    v[1] = a1;
    v[2] = a2;
    v[3] = a3;
    return ah_call(t, &M_CommandBars[8], v, 4, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_9(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_CommandBars[9], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_10(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_11(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBars[11], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_12(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_13(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBars[13], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_14(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[14], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_15(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[15], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBars_16(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBars[16], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_0(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_1(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_2(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBar[2], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_3(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_4(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[4], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_5(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_6(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBar[6], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_7(void *t, VARIANT a0, VARIANT a1, VARIANT a2, VARIANT a3, VARIANT a4, IDispatch * * r)
{
    VARIANT v[5];
    v[0] = a0;
    v[1] = a1;
    v[2] = a2;
    v[3] = a3;
    v[4] = a4;
    return ah_call(t, &M_CommandBar[7], v, 5, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_8(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_9(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBar[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_10(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_11(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_12(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_13(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBar[13], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_14(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[14], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_15(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBar[15], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_16(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[16], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_17(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBar[17], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_18(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[18], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_19(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[19], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_20(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBar[20], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_21(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[21], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_22(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBar[22], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_23(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[23], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_24(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBar[24], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_25(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[25], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_26(void *t, VARIANT a0, VARIANT a1)
{
    VARIANT v[2];
    v[0] = a0;
    v[1] = a1;
    return ah_call(t, &M_CommandBar[26], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_27(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[27], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_28(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBar[28], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_29(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[29], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_30(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[30], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_31(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBar[31], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_32(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBar[32], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBar_33(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBar[33], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControls_0(void *t, VARIANT a0, VARIANT a1, VARIANT a2, VARIANT a3, VARIANT a4, IDispatch * * r)
{
    VARIANT v[5];
    v[0] = a0;
    v[1] = a1;
    v[2] = a2;
    v[3] = a3;
    v[4] = a4;
    return ah_call(t, &M_CommandBarControls[0], v, 5, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControls_1(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControls[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControls_2(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_CommandBarControls[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControls_3(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControls[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControls_4(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControls[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_0(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_1(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBarControl[1], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_2(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_3(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_4(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarControl[4], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_5(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_6(void *t, VARIANT a0, VARIANT a1, IDispatch * * r)
{
    VARIANT v[2];
    v[0] = a0;
    v[1] = a1;
    return ah_call(t, &M_CommandBarControl[6], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_7(void *t, VARIANT a0)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_CommandBarControl[7], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_8(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_9(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarControl[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_10(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_11(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBarControl[11], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_12(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[12], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_13(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[13], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_14(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarControl[14], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_15(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[15], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_16(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarControl[16], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_17(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[17], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_18(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarControl[18], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_19(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[19], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_20(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[20], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_21(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[21], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_22(void *t, VARIANT a0, VARIANT a1, IDispatch * * r)
{
    VARIANT v[2];
    v[0] = a0;
    v[1] = a1;
    return ah_call(t, &M_CommandBarControl[22], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_23(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[23], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_24(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[24], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_25(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarControl[25], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_26(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[26], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_27(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarControl[27], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_28(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[28], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_29(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[29], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_30(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarControl[30], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_31(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[31], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_32(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarControl[32], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_33(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[33], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_34(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[34], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_35(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[35], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_36(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarControl[36], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_37(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[37], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_38(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarControl[38], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_39(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[39], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_40(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[40], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_41(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[41], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_42(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBarControl[42], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_43(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[43], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_44(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarControl[44], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_45(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[45], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_46(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[46], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_47(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[47], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_48(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[48], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_49(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[49], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_50(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[50], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_51(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[51], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarControl_52(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarControl[52], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_0(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarButton[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_1(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_CommandBarButton[1], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_2(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarButton[2], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarButton[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_4(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarButton[4], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_5(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarButton[5], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_6(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarButton[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_7(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarButton[7], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_8(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarButton[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_9(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarButton[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_10(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarButton[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarButton_11(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarButton[11], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarPopup_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarPopup[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarPopup_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarPopup[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarPopup_2(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarPopup[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarPopup_3(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarPopup[3], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_0(void *t, BSTR a0, VARIANT a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    v[1] = a1;
    return ah_call(t, &M_CommandBarComboBox[0], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_1(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarComboBox[1], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_2(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarComboBox[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_3(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarComboBox[3], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_4(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarComboBox[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_5(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarComboBox[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_6(void *t, LONG a0, BSTR * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarComboBox[6], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_7(void *t, LONG a0, BSTR a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_CommandBarComboBox[7], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_8(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarComboBox[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_9(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarComboBox[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_10(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarComboBox[10], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_11(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarComboBox[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_12(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarComboBox[12], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_13(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarComboBox[13], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_14(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarComboBox[14], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_15(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_CommandBarComboBox[15], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_16(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_CommandBarComboBox[16], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_CommandBarComboBox_17(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_CommandBarComboBox[17], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Application_0(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_3(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_4(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_5(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_Application[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Application_6(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_7(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_8(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_9(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_10(void *t, BSTR a0, VARIANT_BOOL a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BOOL; v[1].boolVal = a1;
    return ah_call(t, &M_Application[10], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_11(void *t, SHORT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Application[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Application_12(void *t, SHORT a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I2; v[0].iVal = a0;
    return ah_call(t, &M_Application[12], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBE_0(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_1(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_2(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_3(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_VBE[3], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBE_4(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_5(void *t, SHORT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_6(void *t, SHORT a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I2; v[0].iVal = a0;
    return ah_call(t, &M_VBE[6], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBE_7(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_8(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_9(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_10(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_11(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_12(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_13(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[13], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_14(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_VBE[14], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBE_15(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[15], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_16(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[16], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_17(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[17], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_18(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[18], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_19(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[19], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_20(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_VBE[20], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBE_21(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[21], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBE_22(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[22], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBE_23(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_VBE[23], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBE_24(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBE[24], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_FileControl_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_FileControl[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_FileControl_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_FileControl[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_FileControl_2(void *t, IDispatch * a0, LONG * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_FileControl[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_FileControl_3(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_FileControl[3], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_MenuItems_0(void *t, BSTR a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_MenuItems[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_MenuItems_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_MenuItems[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_MenuItems_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_MenuItems[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_MenuItems_3(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_MenuItems[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_MenuItems_4(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_MenuItems[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_MenuItems_5(void *t, BSTR a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_MenuItems[5], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_MenuItems_6(void *t, BSTR a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_MenuItems[6], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_MenuItems_7(void *t, IDispatch * a0, LONG * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_MenuItems[7], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_SubMenu_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SubMenu[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SubMenu_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SubMenu[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SubMenu_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SubMenu[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SubMenu_3(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SubMenu[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SubMenu_4(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_SubMenu[4], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_SubMenu_5(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SubMenu[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SubMenu_6(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_SubMenu[6], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_0(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_MenuLine[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_1(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_MenuLine[1], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_MenuLine[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_3(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_MenuLine[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_4(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_MenuLine[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_5(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_U_MenuLine[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_6(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_MenuLine[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_7(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_U_MenuLine[7], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_8(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_MenuLine[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_9(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_MenuLine[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_10(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_MenuLine[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_11(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_MenuLine[11], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_12(void *t, IDispatch * a0, LONG * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_MenuLine[12], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_MenuLine_13(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_MenuLine[13], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_2(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[2], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_3(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_4(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_5(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_Window[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_6(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_7(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Window[7], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_8(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_9(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Window[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_10(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_11(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Window[11], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_12(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_13(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Window[13], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_14(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[14], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_15(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Window[15], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_16(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[16], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_17(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[17], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_18(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Window[18], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_19(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[19], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_20(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[20], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Window_21(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[21], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_22(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Window[22], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Window_23(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Window[23], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Windows_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Windows[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Windows_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Windows[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Windows_2(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_Windows[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Windows_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Windows[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Windows_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Windows[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Windows_5(void *t, IDispatch * a0, BSTR a1, BSTR a2, BSTR a3, IDispatch * * a4, IDispatch * * r)
{
    VARIANT v[5];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    V_VT(&v[2]) = VT_BSTR; v[2].bstrVal = a2;
    V_VT(&v[3]) = VT_BSTR; v[3].bstrVal = a3;
    ah_ref(&v[4], VT_BYREF|VT_DISPATCH, (void *)a4);
    return ah_call(t, &M_U_Windows[5], v, 5, r);
}
static HRESULT STDMETHODCALLTYPE T_U_LinkedWindows_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_LinkedWindows[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_LinkedWindows_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_LinkedWindows[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_LinkedWindows_2(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_LinkedWindows[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_LinkedWindows_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_LinkedWindows[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_LinkedWindows_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_LinkedWindows[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_LinkedWindows_5(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_LinkedWindows[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_LinkedWindows_6(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_LinkedWindows[6], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Events_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Events[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Events_1(void *t, IDispatch * a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_Events[1], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_Events_2(void *t, IDispatch * a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_Events[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_Events_3(void *t, IDispatch * a0, IDispatch * a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    V_VT(&v[1]) = VT_DISPATCH; v[1].pdispVal = a1;
    return ah_call(t, &M_Events[3], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_Events_4(void *t, IDispatch * a0, IDispatch * a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    V_VT(&v[1]) = VT_DISPATCH; v[1].pdispVal = a1;
    return ah_call(t, &M_Events[4], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_Events_5(void *t, IDispatch * a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_Events[5], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_Events_6(void *t, IDispatch * a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_Events[6], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_3(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_4(void *t, BSTR a0, BSTR * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_ProjectTemplate[4], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_5(void *t, IDispatch * a0, VARIANT_BOOL a1, VARIANT_BOOL * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    V_VT(&v[1]) = VT_BOOL; v[1].boolVal = a1;
    return ah_call(t, &M_U_ProjectTemplate[5], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_6(void *t, VARIANT a0, VARIANT a1, VARIANT a2, VARIANT a3)
{
    VARIANT v[4];
    v[0] = a0;
    v[1] = a1;
    v[2] = a2;
    v[3] = a3;
    return ah_call(t, &M_U_ProjectTemplate[6], v, 4, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_7(void *t, BSTR a0, SHORT a1, SHORT a2, VARIANT a3)
{
    VARIANT v[4];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_I2; v[1].iVal = a1;
    V_VT(&v[2]) = VT_I2; v[2].iVal = a2;
    v[3] = a3;
    return ah_call(t, &M_U_ProjectTemplate[7], v, 4, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_8(void *t, BSTR a0, VARIANT a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    v[1] = a1;
    return ah_call(t, &M_U_ProjectTemplate[8], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_9(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_ProjectTemplate[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_10(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_11(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_12(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_13(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[13], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_14(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_U_ProjectTemplate[14], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_15(void *t, BSTR a0, BSTR a1, BSTR a2)
{
    VARIANT v[3];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    V_VT(&v[2]) = VT_BSTR; v[2].bstrVal = a2;
    return ah_call(t, &M_U_ProjectTemplate[15], v, 3, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_16(void *t, BSTR a0, BSTR a1, BSTR * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_U_ProjectTemplate[16], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_17(void *t, IDispatch * a0, LONG * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_ProjectTemplate[17], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_18(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_ProjectTemplate[18], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_ProjectTemplate_19(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ProjectTemplate[19], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_0(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_1(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBProject[1], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_2(void *t, BSTR a0, VARIANT a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    v[1] = a1;
    return ah_call(t, &M_U_VBProject[2], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_3(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_4(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_5(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_U_VBProject[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_6(void *t, BSTR a0, BSTR a1, BSTR a2)
{
    VARIANT v[3];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    V_VT(&v[2]) = VT_BSTR; v[2].bstrVal = a2;
    return ah_call(t, &M_U_VBProject[6], v, 3, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_7(void *t, BSTR a0, BSTR a1, BSTR * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_U_VBProject[7], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_8(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_9(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBProject[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_10(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_11(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_VBProject[11], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_12(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_13(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBProject[13], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_14(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[14], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_15(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[15], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_16(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[16], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_17(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[17], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_18(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_VBProject[18], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_19(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[19], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_20(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBProject[20], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_21(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBProject[21], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_22(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[22], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_23(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[23], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_24(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_VBProject[24], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_25(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[25], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_26(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_VBProject[26], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_27(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[27], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_28(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[28], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_29(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProject[29], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProject_30(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBProject[30], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBNewProjects_0(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_VBNewProjects[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_VBNewProjects_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBNewProjects[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBNewProjects_2(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBNewProjects[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBNewProjects_3(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBNewProjects[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_0(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_VBProjects[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProjects[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProjects[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProjects[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProjects[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_5(void *t, LONG a0, VARIANT_BOOL a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    V_VT(&v[1]) = VT_BOOL; v[1].boolVal = a1;
    return ah_call(t, &M_U_VBProjects[5], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_6(void *t, BSTR a0, VARIANT_BOOL a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BOOL; v[1].boolVal = a1;
    return ah_call(t, &M_U_VBProjects[6], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_7(void *t, BSTR a0, VARIANT_BOOL a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BOOL; v[1].boolVal = a1;
    return ah_call(t, &M_U_VBProjects[7], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_8(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_VBProjects[8], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_9(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProjects[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_10(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_VBProjects[10], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_11(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProjects[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_12(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBProjects[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_13(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_VBProjects[13], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBProjects_14(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBProjects[14], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_SelectedComponents_0(void *t, LONG a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_SelectedComponents[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedComponents_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SelectedComponents[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedComponents_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SelectedComponents[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedComponents_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SelectedComponents[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedComponents_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SelectedComponents[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Components_0(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_Components[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Components_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Components[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Components_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Components[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Components_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Components[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Components_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Components[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_0(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_VBComponents[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponents[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_2(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponents[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_3(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponents[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_4(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_VBComponents[4], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_5(void *t, LONG a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_VBComponents[5], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_6(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponents[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_7(void *t, VARIANT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponents[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_8(void *t, VARIANT a0)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_VBComponents[8], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_9(void *t, BSTR a0, VARIANT_BOOL a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BOOL; v[1].boolVal = a1;
    return ah_call(t, &M_U_VBComponents[9], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_10(void *t, BSTR a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBComponents[10], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponents_11(void *t, BSTR a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBComponents[11], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Component[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Component[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_2(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Component[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_3(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_U_Component[3], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_4(void *t, SHORT a0, BSTR * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I2; v[0].iVal = a0;
    return ah_call(t, &M_U_Component[4], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_5(void *t, BSTR a0, VARIANT_BOOL * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_Component[5], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_6(void *t, SHORT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Component[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_7(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Component[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_8(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_Component[8], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_9(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_Component[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_10(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Component[10], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_11(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Component[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Component_12(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_Component[12], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_0(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_1(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_U_VBComponent[1], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_2(void *t, SHORT a0, BSTR * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I2; v[0].iVal = a0;
    return ah_call(t, &M_U_VBComponent[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_3(void *t, BSTR a0, VARIANT_BOOL * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBComponent[3], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_4(void *t, SHORT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_5(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_6(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_VBComponent[6], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_7(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBComponent[7], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_8(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[8], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_9(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_10(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBComponent[10], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_11(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_12(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_13(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[13], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_14(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[14], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_15(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[15], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_16(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[16], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_17(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[17], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_18(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[18], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_19(void *t, BSTR a0, BSTR * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBComponent[19], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_20(void *t, BSTR a0, BSTR a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_U_VBComponent[20], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_21(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[21], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_22(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[22], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_23(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_VBComponent[23], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_24(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[24], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_25(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_VBComponent[25], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_VBComponent_26(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_VBComponent[26], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_FormTemplate_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_FormTemplate[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_FormTemplate_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_FormTemplate[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_FormTemplate_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_FormTemplate[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_FormTemplate_3(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_FormTemplate[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_FormTemplate_4(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_FormTemplate[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_FormTemplate_5(void *t, BSTR a0, IDispatch * a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_DISPATCH; v[1].pdispVal = a1;
    return ah_call(t, &M_FormTemplate[5], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_FormTemplate_6(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_FormTemplate[6], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBForm_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBForm[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBForm_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBForm[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBForm_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBForm[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBForm_3(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBForm[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBForm_4(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBForm[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBForm_5(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_VBForm[5], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBForm_6(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBForm[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBForm_7(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBForm[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplate_0(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplate[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplate_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplate[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplate_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplate[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplate_3(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplate[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplate_4(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_ControlTemplate[4], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplate_5(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplate[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplate_6(void *t, LONG a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_ControlTemplate[6], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_0(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_3(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_4(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_VBControl[4], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_5(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_6(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_7(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_8(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_VBControl[8], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_9(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_10(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_11(void *t, LONG a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_VBControl[11], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_12(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[12], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_VBControl_13(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_VBControl[13], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_0(void *t, VARIANT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Property[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_1(void *t, VARIANT a0)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_Property[1], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Property_2(void *t, VARIANT a0, VARIANT a1, VARIANT a2, VARIANT a3, VARIANT * r)
{
    VARIANT v[4];
    v[0] = a0;
    v[1] = a1;
    v[2] = a2;
    v[3] = a3;
    return ah_call(t, &M_Property[2], v, 4, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_3(void *t, VARIANT a0, VARIANT a1, VARIANT a2, VARIANT a3, VARIANT a4)
{
    VARIANT v[5];
    v[0] = a0;
    v[1] = a1;
    v[2] = a2;
    v[3] = a3;
    v[4] = a4;
    return ah_call(t, &M_Property[3], v, 5, 0);
}
static HRESULT STDMETHODCALLTYPE T_Property_4(void *t, SHORT * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Property[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_5(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Property[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_6(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Property[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_7(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Property[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_8(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Property[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_9(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Property[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_10(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Property[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Property_11(void *t, IUnknown * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_UNKNOWN; v[0].punkVal = a0;
    return ah_call(t, &M_Property[11], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_Properties_0(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_Properties[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Properties_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Properties[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Properties_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Properties[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Properties_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Properties[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Properties_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Properties[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Properties_5(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Properties[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplates_0(void *t, VARIANT a0, VARIANT a1, IDispatch * * r)
{
    VARIANT v[2];
    v[0] = a0;
    v[1] = a1;
    return ah_call(t, &M_ControlTemplates[0], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplates_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplates[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplates_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplates[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplates_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplates[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplates_4(void *t, BSTR a0, VARIANT a1, IDispatch * * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    v[1] = a1;
    return ah_call(t, &M_ControlTemplates[4], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_ControlTemplates_5(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_ControlTemplates[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ContainedVBControls_0(void *t, VARIANT a0, VARIANT a1, IDispatch * * r)
{
    VARIANT v[2];
    v[0] = a0;
    v[1] = a1;
    return ah_call(t, &M_U_ContainedVBControls[0], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ContainedVBControls_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ContainedVBControls[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ContainedVBControls_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ContainedVBControls[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ContainedVBControls_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ContainedVBControls[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ContainedVBControls_4(void *t, BSTR a0, IDispatch * a1, VARIANT_BOOL a2, IDispatch * * r)
{
    VARIANT v[3];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_DISPATCH; v[1].pdispVal = a1;
    V_VT(&v[2]) = VT_BOOL; v[2].boolVal = a2;
    return ah_call(t, &M_U_ContainedVBControls[4], v, 3, r);
}
static HRESULT STDMETHODCALLTYPE T_U_ContainedVBControls_5(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_ContainedVBControls[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_ContainedVBControls_6(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_ContainedVBControls[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedControlTemplates_0(void *t, LONG a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_SelectedControlTemplates[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedControlTemplates_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SelectedControlTemplates[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedControlTemplates_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SelectedControlTemplates[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedControlTemplates_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SelectedControlTemplates[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_SelectedControlTemplates_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_SelectedControlTemplates[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_SelectedControls_0(void *t, VARIANT a0, VARIANT a1, IDispatch * * r)
{
    VARIANT v[2];
    v[0] = a0;
    v[1] = a1;
    return ah_call(t, &M_U_SelectedControls[0], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_SelectedControls_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_SelectedControls[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_SelectedControls_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_SelectedControls[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_SelectedControls_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_SelectedControls[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_SelectedControls_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_SelectedControls[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_SelectedControls_5(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_SelectedControls[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_SelectedControls_6(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_U_SelectedControls[6], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_SelectedControls_7(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_U_SelectedControls[7], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_AddIns_0(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_AddIns[0], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_AddIns_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_AddIns[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_AddIns_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_AddIns[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_AddIns_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_AddIns[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_AddIns_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_AddIns[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_AddIns_5(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_U_AddIns[5], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_0(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_AddIn[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_1(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_AddIn[1], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_AddIn[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_3(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_AddIn[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_4(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_AddIn[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_5(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_AddIn[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_6(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_AddIn[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_7(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_AddIn[7], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_8(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_AddIn[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_AddIn_9(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_AddIn[9], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_IDTExtensibility_0(void *t, IDispatch * a0, LONG a1, IDispatch * a2, SAFEARRAY * * a3)
{
    VARIANT v[4];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    V_VT(&v[2]) = VT_DISPATCH; v[2].pdispVal = a2;
    ah_ref(&v[3], VT_BYREF|VT_ARRAY|VT_VARIANT, (void *)a3);
    return ah_call(t, &M_IDTExtensibility[0], v, 4, 0);
}
static HRESULT STDMETHODCALLTYPE T_IDTExtensibility_1(void *t, LONG a0, SAFEARRAY * * a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    ah_ref(&v[1], VT_BYREF|VT_ARRAY|VT_VARIANT, (void *)a1);
    return ah_call(t, &M_IDTExtensibility[1], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_IDTExtensibility_2(void *t, SAFEARRAY * * a0)
{
    VARIANT v[1];
    ah_ref(&v[0], VT_BYREF|VT_ARRAY|VT_VARIANT, (void *)a0);
    return ah_call(t, &M_IDTExtensibility[2], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_IDTExtensibility_3(void *t, SAFEARRAY * * a0)
{
    VARIANT v[1];
    ah_ref(&v[0], VT_BYREF|VT_ARRAY|VT_VARIANT, (void *)a0);
    return ah_call(t, &M_IDTExtensibility[3], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodeModule[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodeModule[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_2(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodeModule[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_3(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_CodeModule[3], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_4(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_CodeModule[4], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_5(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_CodeModule[5], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_6(void *t, LONG a0, LONG a1, BSTR * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    return ah_call(t, &M_U_CodeModule[6], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_7(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodeModule[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_8(void *t, LONG a0, BSTR a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_U_CodeModule[8], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_9(void *t, LONG a0, LONG a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    return ah_call(t, &M_U_CodeModule[9], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_10(void *t, LONG a0, BSTR a1)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_U_CodeModule[10], v, 2, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_11(void *t, BSTR a0, LONG a1, LONG * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    return ah_call(t, &M_U_CodeModule[11], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_12(void *t, BSTR a0, LONG a1, LONG * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    return ah_call(t, &M_U_CodeModule[12], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_13(void *t, BSTR a0, LONG a1, LONG * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    return ah_call(t, &M_U_CodeModule[13], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_14(void *t, LONG a0, LONG * a1, BSTR * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    ah_ref(&v[1], VT_BYREF|VT_I4, (void *)a1);
    return ah_call(t, &M_U_CodeModule[14], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_15(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodeModule[15], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_16(void *t, BSTR a0, BSTR a1, LONG * r)
{
    VARIANT v[2];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_BSTR; v[1].bstrVal = a1;
    return ah_call(t, &M_U_CodeModule[16], v, 2, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_17(void *t, BSTR a0, LONG * a1, LONG * a2, LONG * a3, LONG * a4, VARIANT_BOOL a5, VARIANT_BOOL a6, VARIANT_BOOL a7, VARIANT_BOOL * r)
{
    VARIANT v[8];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    ah_ref(&v[1], VT_BYREF|VT_I4, (void *)a1);
    ah_ref(&v[2], VT_BYREF|VT_I4, (void *)a2);
    ah_ref(&v[3], VT_BYREF|VT_I4, (void *)a3);
    ah_ref(&v[4], VT_BYREF|VT_I4, (void *)a4);
    V_VT(&v[5]) = VT_BOOL; v[5].boolVal = a5;
    V_VT(&v[6]) = VT_BOOL; v[6].boolVal = a6;
    V_VT(&v[7]) = VT_BOOL; v[7].boolVal = a7;
    return ah_call(t, &M_U_CodeModule[17], v, 8, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_18(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodeModule[18], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodeModule_19(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodeModule[19], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePanes_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePanes[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePanes_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePanes[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePanes_2(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_CodePanes[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePanes_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePanes[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePanes_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePanes[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePanes_5(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePanes[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePanes_6(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_CodePanes[6], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePane[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePane[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_2(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePane[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_3(void *t, LONG * a0, LONG * a1, LONG * a2, LONG * a3)
{
    VARIANT v[4];
    ah_ref(&v[0], VT_BYREF|VT_I4, (void *)a0);
    ah_ref(&v[1], VT_BYREF|VT_I4, (void *)a1);
    ah_ref(&v[2], VT_BYREF|VT_I4, (void *)a2);
    ah_ref(&v[3], VT_BYREF|VT_I4, (void *)a3);
    return ah_call(t, &M_U_CodePane[3], v, 4, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_4(void *t, LONG a0, LONG a1, LONG a2, LONG a3)
{
    VARIANT v[4];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    V_VT(&v[2]) = VT_I4; v[2].lVal = a2;
    V_VT(&v[3]) = VT_I4; v[3].lVal = a3;
    return ah_call(t, &M_U_CodePane[4], v, 4, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_5(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePane[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_6(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_U_CodePane[6], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_7(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePane[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_8(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePane[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_9(void *t)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePane[9], v, 0, 0);
}
static HRESULT STDMETHODCALLTYPE T_U_CodePane_10(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_CodePane[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_References_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_References[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_References_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_References[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_References_2(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_References[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_References_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_References[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_References_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_References[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_References_5(void *t, BSTR a0, LONG a1, LONG a2, IDispatch * * r)
{
    VARIANT v[3];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    V_VT(&v[1]) = VT_I4; v[1].lVal = a1;
    V_VT(&v[2]) = VT_I4; v[2].lVal = a2;
    return ah_call(t, &M_U_References[5], v, 3, r);
}
static HRESULT STDMETHODCALLTYPE T_U_References_6(void *t, BSTR a0, IDispatch * * r)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_U_References[6], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_References_7(void *t, IDispatch * a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_DISPATCH; v[0].pdispVal = a0;
    return ah_call(t, &M_U_References[7], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Reference_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_2(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_3(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_4(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_5(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_6(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_7(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_8(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[8], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_9(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Reference_10(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Reference[10], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Members_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Members[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Members_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Members[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Members_2(void *t, VARIANT a0, IDispatch * * r)
{
    VARIANT v[1];
    v[0] = a0;
    return ah_call(t, &M_U_Members[2], v, 1, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Members_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Members[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_U_Members_4(void *t, IUnknown * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_U_Members[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[0], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_1(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[1], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_2(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[2], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_3(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[3], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_4(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[4], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_5(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[5], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_6(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[6], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_7(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[7], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_8(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_Member[8], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_9(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[9], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_10(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Member[10], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_11(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[11], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_12(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_Member[12], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_13(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[13], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_14(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_Member[14], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_15(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[15], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_16(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_Member[16], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_17(void *t, LONG * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[17], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_18(void *t, LONG a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_I4; v[0].lVal = a0;
    return ah_call(t, &M_Member[18], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_19(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[19], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_20(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_Member[20], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_21(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[21], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_22(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_Member[22], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_23(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[23], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_24(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_Member[24], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_25(void *t, VARIANT_BOOL * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[25], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_26(void *t, VARIANT_BOOL a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BOOL; v[0].boolVal = a0;
    return ah_call(t, &M_Member[26], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_27(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[27], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_28(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_Member[28], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Member_29(void *t, BSTR * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Member[29], v, 0, r);
}
static HRESULT STDMETHODCALLTYPE T_Member_30(void *t, BSTR a0)
{
    VARIANT v[1];
    V_VT(&v[0]) = VT_BSTR; v[0].bstrVal = a0;
    return ah_call(t, &M_Member[30], v, 1, 0);
}
static HRESULT STDMETHODCALLTYPE T_Events2_0(void *t, IDispatch * * r)
{
    VARIANT v[1];
    return ah_call(t, &M_Events2[0], v, 0, r);
}

static void *const V_IAccessible[28] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_IAccessible_0,
    (void *)T_IAccessible_1,
    (void *)T_IAccessible_2,
    (void *)T_IAccessible_3,
    (void *)T_IAccessible_4,
    (void *)T_IAccessible_5,
    (void *)T_IAccessible_6,
    (void *)T_IAccessible_7,
    (void *)T_IAccessible_8,
    (void *)T_IAccessible_9,
    (void *)T_IAccessible_10,
    (void *)T_IAccessible_11,
    (void *)T_IAccessible_12,
    (void *)T_IAccessible_13,
    (void *)T_IAccessible_14,
    (void *)T_IAccessible_15,
    (void *)T_IAccessible_16,
    (void *)T_IAccessible_17,
    (void *)T_IAccessible_18,
    (void *)T_IAccessible_19,
    (void *)T_IAccessible_20,
};
static const AIface I_IAccessible = {"IAccessible", {0x618736E0,0x3C3D,0x11CF,{0x81,0x0C,0x00,0xAA,0x00,0x38,0x9B,0x71}}, 0, M_IAccessible, 21, V_IAccessible};
static void *const V_U_IMsoDispObj[9] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_IMsoDispObj_0,
    (void *)T_U_IMsoDispObj_1,
};
static const AIface I_U_IMsoDispObj = {"_IMsoDispObj", {0x000C0300,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_IMsoDispObj, 2, V_U_IMsoDispObj};
static void *const V_U_IMsoOleAccDispObj[30] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_IAccessible_0,
    (void *)T_IAccessible_1,
    (void *)T_IAccessible_2,
    (void *)T_IAccessible_3,
    (void *)T_IAccessible_4,
    (void *)T_IAccessible_5,
    (void *)T_IAccessible_6,
    (void *)T_IAccessible_7,
    (void *)T_IAccessible_8,
    (void *)T_IAccessible_9,
    (void *)T_IAccessible_10,
    (void *)T_IAccessible_11,
    (void *)T_IAccessible_12,
    (void *)T_IAccessible_13,
    (void *)T_IAccessible_14,
    (void *)T_IAccessible_15,
    (void *)T_IAccessible_16,
    (void *)T_IAccessible_17,
    (void *)T_IAccessible_18,
    (void *)T_IAccessible_19,
    (void *)T_IAccessible_20,
    (void *)T_U_IMsoOleAccDispObj_0,
    (void *)T_U_IMsoOleAccDispObj_1,
};
static const AIface I_U_IMsoOleAccDispObj = {"_IMsoOleAccDispObj", {0x000C0301,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_IAccessible, M_U_IMsoOleAccDispObj, 2, V_U_IMsoOleAccDispObj};
static void *const V_CommandBars[26] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_IMsoDispObj_0,
    (void *)T_U_IMsoDispObj_1,
    (void *)T_CommandBars_0,
    (void *)T_CommandBars_1,
    (void *)T_CommandBars_2,
    (void *)T_CommandBars_3,
    (void *)T_CommandBars_4,
    (void *)T_CommandBars_5,
    (void *)T_CommandBars_6,
    (void *)T_CommandBars_7,
    (void *)T_CommandBars_8,
    (void *)T_CommandBars_9,
    (void *)T_CommandBars_10,
    (void *)T_CommandBars_11,
    (void *)T_CommandBars_12,
    (void *)T_CommandBars_13,
    (void *)T_CommandBars_14,
    (void *)T_CommandBars_15,
    (void *)T_CommandBars_16,
};
static const AIface I_CommandBars = {"CommandBars", {0x000C0302,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_U_IMsoDispObj, M_CommandBars, 17, V_CommandBars};
static void *const V_CommandBar[64] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_IAccessible_0,
    (void *)T_IAccessible_1,
    (void *)T_IAccessible_2,
    (void *)T_IAccessible_3,
    (void *)T_IAccessible_4,
    (void *)T_IAccessible_5,
    (void *)T_IAccessible_6,
    (void *)T_IAccessible_7,
    (void *)T_IAccessible_8,
    (void *)T_IAccessible_9,
    (void *)T_IAccessible_10,
    (void *)T_IAccessible_11,
    (void *)T_IAccessible_12,
    (void *)T_IAccessible_13,
    (void *)T_IAccessible_14,
    (void *)T_IAccessible_15,
    (void *)T_IAccessible_16,
    (void *)T_IAccessible_17,
    (void *)T_IAccessible_18,
    (void *)T_IAccessible_19,
    (void *)T_IAccessible_20,
    (void *)T_U_IMsoOleAccDispObj_0,
    (void *)T_U_IMsoOleAccDispObj_1,
    (void *)T_CommandBar_0,
    (void *)T_CommandBar_1,
    (void *)T_CommandBar_2,
    (void *)T_CommandBar_3,
    (void *)T_CommandBar_4,
    (void *)T_CommandBar_5,
    (void *)T_CommandBar_6,
    (void *)T_CommandBar_7,
    (void *)T_CommandBar_8,
    (void *)T_CommandBar_9,
    (void *)T_CommandBar_10,
    (void *)T_CommandBar_11,
    (void *)T_CommandBar_12,
    (void *)T_CommandBar_13,
    (void *)T_CommandBar_14,
    (void *)T_CommandBar_15,
    (void *)T_CommandBar_16,
    (void *)T_CommandBar_17,
    (void *)T_CommandBar_18,
    (void *)T_CommandBar_19,
    (void *)T_CommandBar_20,
    (void *)T_CommandBar_21,
    (void *)T_CommandBar_22,
    (void *)T_CommandBar_23,
    (void *)T_CommandBar_24,
    (void *)T_CommandBar_25,
    (void *)T_CommandBar_26,
    (void *)T_CommandBar_27,
    (void *)T_CommandBar_28,
    (void *)T_CommandBar_29,
    (void *)T_CommandBar_30,
    (void *)T_CommandBar_31,
    (void *)T_CommandBar_32,
    (void *)T_CommandBar_33,
};
static const AIface I_CommandBar = {"CommandBar", {0x000C0304,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_U_IMsoOleAccDispObj, M_CommandBar, 34, V_CommandBar};
static void *const V_CommandBarControls[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_IMsoDispObj_0,
    (void *)T_U_IMsoDispObj_1,
    (void *)T_CommandBarControls_0,
    (void *)T_CommandBarControls_1,
    (void *)T_CommandBarControls_2,
    (void *)T_CommandBarControls_3,
    (void *)T_CommandBarControls_4,
};
static const AIface I_CommandBarControls = {"CommandBarControls", {0x000C0306,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_U_IMsoDispObj, M_CommandBarControls, 5, V_CommandBarControls};
static void *const V_CommandBarControl[83] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_IAccessible_0,
    (void *)T_IAccessible_1,
    (void *)T_IAccessible_2,
    (void *)T_IAccessible_3,
    (void *)T_IAccessible_4,
    (void *)T_IAccessible_5,
    (void *)T_IAccessible_6,
    (void *)T_IAccessible_7,
    (void *)T_IAccessible_8,
    (void *)T_IAccessible_9,
    (void *)T_IAccessible_10,
    (void *)T_IAccessible_11,
    (void *)T_IAccessible_12,
    (void *)T_IAccessible_13,
    (void *)T_IAccessible_14,
    (void *)T_IAccessible_15,
    (void *)T_IAccessible_16,
    (void *)T_IAccessible_17,
    (void *)T_IAccessible_18,
    (void *)T_IAccessible_19,
    (void *)T_IAccessible_20,
    (void *)T_U_IMsoOleAccDispObj_0,
    (void *)T_U_IMsoOleAccDispObj_1,
    (void *)T_CommandBarControl_0,
    (void *)T_CommandBarControl_1,
    (void *)T_CommandBarControl_2,
    (void *)T_CommandBarControl_3,
    (void *)T_CommandBarControl_4,
    (void *)T_CommandBarControl_5,
    (void *)T_CommandBarControl_6,
    (void *)T_CommandBarControl_7,
    (void *)T_CommandBarControl_8,
    (void *)T_CommandBarControl_9,
    (void *)T_CommandBarControl_10,
    (void *)T_CommandBarControl_11,
    (void *)T_CommandBarControl_12,
    (void *)T_CommandBarControl_13,
    (void *)T_CommandBarControl_14,
    (void *)T_CommandBarControl_15,
    (void *)T_CommandBarControl_16,
    (void *)T_CommandBarControl_17,
    (void *)T_CommandBarControl_18,
    (void *)T_CommandBarControl_19,
    (void *)T_CommandBarControl_20,
    (void *)T_CommandBarControl_21,
    (void *)T_CommandBarControl_22,
    (void *)T_CommandBarControl_23,
    (void *)T_CommandBarControl_24,
    (void *)T_CommandBarControl_25,
    (void *)T_CommandBarControl_26,
    (void *)T_CommandBarControl_27,
    (void *)T_CommandBarControl_28,
    (void *)T_CommandBarControl_29,
    (void *)T_CommandBarControl_30,
    (void *)T_CommandBarControl_31,
    (void *)T_CommandBarControl_32,
    (void *)T_CommandBarControl_33,
    (void *)T_CommandBarControl_34,
    (void *)T_CommandBarControl_35,
    (void *)T_CommandBarControl_36,
    (void *)T_CommandBarControl_37,
    (void *)T_CommandBarControl_38,
    (void *)T_CommandBarControl_39,
    (void *)T_CommandBarControl_40,
    (void *)T_CommandBarControl_41,
    (void *)T_CommandBarControl_42,
    (void *)T_CommandBarControl_43,
    (void *)T_CommandBarControl_44,
    (void *)T_CommandBarControl_45,
    (void *)T_CommandBarControl_46,
    (void *)T_CommandBarControl_47,
    (void *)T_CommandBarControl_48,
    (void *)T_CommandBarControl_49,
    (void *)T_CommandBarControl_50,
    (void *)T_CommandBarControl_51,
    (void *)T_CommandBarControl_52,
};
static const AIface I_CommandBarControl = {"CommandBarControl", {0x000C0308,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_U_IMsoOleAccDispObj, M_CommandBarControl, 53, V_CommandBarControl};
static void *const V_CommandBarButton[95] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_IAccessible_0,
    (void *)T_IAccessible_1,
    (void *)T_IAccessible_2,
    (void *)T_IAccessible_3,
    (void *)T_IAccessible_4,
    (void *)T_IAccessible_5,
    (void *)T_IAccessible_6,
    (void *)T_IAccessible_7,
    (void *)T_IAccessible_8,
    (void *)T_IAccessible_9,
    (void *)T_IAccessible_10,
    (void *)T_IAccessible_11,
    (void *)T_IAccessible_12,
    (void *)T_IAccessible_13,
    (void *)T_IAccessible_14,
    (void *)T_IAccessible_15,
    (void *)T_IAccessible_16,
    (void *)T_IAccessible_17,
    (void *)T_IAccessible_18,
    (void *)T_IAccessible_19,
    (void *)T_IAccessible_20,
    (void *)T_U_IMsoOleAccDispObj_0,
    (void *)T_U_IMsoOleAccDispObj_1,
    (void *)T_CommandBarControl_0,
    (void *)T_CommandBarControl_1,
    (void *)T_CommandBarControl_2,
    (void *)T_CommandBarControl_3,
    (void *)T_CommandBarControl_4,
    (void *)T_CommandBarControl_5,
    (void *)T_CommandBarControl_6,
    (void *)T_CommandBarControl_7,
    (void *)T_CommandBarControl_8,
    (void *)T_CommandBarControl_9,
    (void *)T_CommandBarControl_10,
    (void *)T_CommandBarControl_11,
    (void *)T_CommandBarControl_12,
    (void *)T_CommandBarControl_13,
    (void *)T_CommandBarControl_14,
    (void *)T_CommandBarControl_15,
    (void *)T_CommandBarControl_16,
    (void *)T_CommandBarControl_17,
    (void *)T_CommandBarControl_18,
    (void *)T_CommandBarControl_19,
    (void *)T_CommandBarControl_20,
    (void *)T_CommandBarControl_21,
    (void *)T_CommandBarControl_22,
    (void *)T_CommandBarControl_23,
    (void *)T_CommandBarControl_24,
    (void *)T_CommandBarControl_25,
    (void *)T_CommandBarControl_26,
    (void *)T_CommandBarControl_27,
    (void *)T_CommandBarControl_28,
    (void *)T_CommandBarControl_29,
    (void *)T_CommandBarControl_30,
    (void *)T_CommandBarControl_31,
    (void *)T_CommandBarControl_32,
    (void *)T_CommandBarControl_33,
    (void *)T_CommandBarControl_34,
    (void *)T_CommandBarControl_35,
    (void *)T_CommandBarControl_36,
    (void *)T_CommandBarControl_37,
    (void *)T_CommandBarControl_38,
    (void *)T_CommandBarControl_39,
    (void *)T_CommandBarControl_40,
    (void *)T_CommandBarControl_41,
    (void *)T_CommandBarControl_42,
    (void *)T_CommandBarControl_43,
    (void *)T_CommandBarControl_44,
    (void *)T_CommandBarControl_45,
    (void *)T_CommandBarControl_46,
    (void *)T_CommandBarControl_47,
    (void *)T_CommandBarControl_48,
    (void *)T_CommandBarControl_49,
    (void *)T_CommandBarControl_50,
    (void *)T_CommandBarControl_51,
    (void *)T_CommandBarControl_52,
    (void *)T_CommandBarButton_0,
    (void *)T_CommandBarButton_1,
    (void *)T_CommandBarButton_2,
    (void *)T_CommandBarButton_3,
    (void *)T_CommandBarButton_4,
    (void *)T_CommandBarButton_5,
    (void *)T_CommandBarButton_6,
    (void *)T_CommandBarButton_7,
    (void *)T_CommandBarButton_8,
    (void *)T_CommandBarButton_9,
    (void *)T_CommandBarButton_10,
    (void *)T_CommandBarButton_11,
};
static const AIface I_CommandBarButton = {"CommandBarButton", {0x000C030E,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_CommandBarControl, M_CommandBarButton, 12, V_CommandBarButton};
static void *const V_CommandBarPopup[87] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_IAccessible_0,
    (void *)T_IAccessible_1,
    (void *)T_IAccessible_2,
    (void *)T_IAccessible_3,
    (void *)T_IAccessible_4,
    (void *)T_IAccessible_5,
    (void *)T_IAccessible_6,
    (void *)T_IAccessible_7,
    (void *)T_IAccessible_8,
    (void *)T_IAccessible_9,
    (void *)T_IAccessible_10,
    (void *)T_IAccessible_11,
    (void *)T_IAccessible_12,
    (void *)T_IAccessible_13,
    (void *)T_IAccessible_14,
    (void *)T_IAccessible_15,
    (void *)T_IAccessible_16,
    (void *)T_IAccessible_17,
    (void *)T_IAccessible_18,
    (void *)T_IAccessible_19,
    (void *)T_IAccessible_20,
    (void *)T_U_IMsoOleAccDispObj_0,
    (void *)T_U_IMsoOleAccDispObj_1,
    (void *)T_CommandBarControl_0,
    (void *)T_CommandBarControl_1,
    (void *)T_CommandBarControl_2,
    (void *)T_CommandBarControl_3,
    (void *)T_CommandBarControl_4,
    (void *)T_CommandBarControl_5,
    (void *)T_CommandBarControl_6,
    (void *)T_CommandBarControl_7,
    (void *)T_CommandBarControl_8,
    (void *)T_CommandBarControl_9,
    (void *)T_CommandBarControl_10,
    (void *)T_CommandBarControl_11,
    (void *)T_CommandBarControl_12,
    (void *)T_CommandBarControl_13,
    (void *)T_CommandBarControl_14,
    (void *)T_CommandBarControl_15,
    (void *)T_CommandBarControl_16,
    (void *)T_CommandBarControl_17,
    (void *)T_CommandBarControl_18,
    (void *)T_CommandBarControl_19,
    (void *)T_CommandBarControl_20,
    (void *)T_CommandBarControl_21,
    (void *)T_CommandBarControl_22,
    (void *)T_CommandBarControl_23,
    (void *)T_CommandBarControl_24,
    (void *)T_CommandBarControl_25,
    (void *)T_CommandBarControl_26,
    (void *)T_CommandBarControl_27,
    (void *)T_CommandBarControl_28,
    (void *)T_CommandBarControl_29,
    (void *)T_CommandBarControl_30,
    (void *)T_CommandBarControl_31,
    (void *)T_CommandBarControl_32,
    (void *)T_CommandBarControl_33,
    (void *)T_CommandBarControl_34,
    (void *)T_CommandBarControl_35,
    (void *)T_CommandBarControl_36,
    (void *)T_CommandBarControl_37,
    (void *)T_CommandBarControl_38,
    (void *)T_CommandBarControl_39,
    (void *)T_CommandBarControl_40,
    (void *)T_CommandBarControl_41,
    (void *)T_CommandBarControl_42,
    (void *)T_CommandBarControl_43,
    (void *)T_CommandBarControl_44,
    (void *)T_CommandBarControl_45,
    (void *)T_CommandBarControl_46,
    (void *)T_CommandBarControl_47,
    (void *)T_CommandBarControl_48,
    (void *)T_CommandBarControl_49,
    (void *)T_CommandBarControl_50,
    (void *)T_CommandBarControl_51,
    (void *)T_CommandBarControl_52,
    (void *)T_CommandBarPopup_0,
    (void *)T_CommandBarPopup_1,
    (void *)T_CommandBarPopup_2,
    (void *)T_CommandBarPopup_3,
};
static const AIface I_CommandBarPopup = {"CommandBarPopup", {0x000C030A,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_CommandBarControl, M_CommandBarPopup, 4, V_CommandBarPopup};
static void *const V_CommandBarComboBox[101] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_IAccessible_0,
    (void *)T_IAccessible_1,
    (void *)T_IAccessible_2,
    (void *)T_IAccessible_3,
    (void *)T_IAccessible_4,
    (void *)T_IAccessible_5,
    (void *)T_IAccessible_6,
    (void *)T_IAccessible_7,
    (void *)T_IAccessible_8,
    (void *)T_IAccessible_9,
    (void *)T_IAccessible_10,
    (void *)T_IAccessible_11,
    (void *)T_IAccessible_12,
    (void *)T_IAccessible_13,
    (void *)T_IAccessible_14,
    (void *)T_IAccessible_15,
    (void *)T_IAccessible_16,
    (void *)T_IAccessible_17,
    (void *)T_IAccessible_18,
    (void *)T_IAccessible_19,
    (void *)T_IAccessible_20,
    (void *)T_U_IMsoOleAccDispObj_0,
    (void *)T_U_IMsoOleAccDispObj_1,
    (void *)T_CommandBarControl_0,
    (void *)T_CommandBarControl_1,
    (void *)T_CommandBarControl_2,
    (void *)T_CommandBarControl_3,
    (void *)T_CommandBarControl_4,
    (void *)T_CommandBarControl_5,
    (void *)T_CommandBarControl_6,
    (void *)T_CommandBarControl_7,
    (void *)T_CommandBarControl_8,
    (void *)T_CommandBarControl_9,
    (void *)T_CommandBarControl_10,
    (void *)T_CommandBarControl_11,
    (void *)T_CommandBarControl_12,
    (void *)T_CommandBarControl_13,
    (void *)T_CommandBarControl_14,
    (void *)T_CommandBarControl_15,
    (void *)T_CommandBarControl_16,
    (void *)T_CommandBarControl_17,
    (void *)T_CommandBarControl_18,
    (void *)T_CommandBarControl_19,
    (void *)T_CommandBarControl_20,
    (void *)T_CommandBarControl_21,
    (void *)T_CommandBarControl_22,
    (void *)T_CommandBarControl_23,
    (void *)T_CommandBarControl_24,
    (void *)T_CommandBarControl_25,
    (void *)T_CommandBarControl_26,
    (void *)T_CommandBarControl_27,
    (void *)T_CommandBarControl_28,
    (void *)T_CommandBarControl_29,
    (void *)T_CommandBarControl_30,
    (void *)T_CommandBarControl_31,
    (void *)T_CommandBarControl_32,
    (void *)T_CommandBarControl_33,
    (void *)T_CommandBarControl_34,
    (void *)T_CommandBarControl_35,
    (void *)T_CommandBarControl_36,
    (void *)T_CommandBarControl_37,
    (void *)T_CommandBarControl_38,
    (void *)T_CommandBarControl_39,
    (void *)T_CommandBarControl_40,
    (void *)T_CommandBarControl_41,
    (void *)T_CommandBarControl_42,
    (void *)T_CommandBarControl_43,
    (void *)T_CommandBarControl_44,
    (void *)T_CommandBarControl_45,
    (void *)T_CommandBarControl_46,
    (void *)T_CommandBarControl_47,
    (void *)T_CommandBarControl_48,
    (void *)T_CommandBarControl_49,
    (void *)T_CommandBarControl_50,
    (void *)T_CommandBarControl_51,
    (void *)T_CommandBarControl_52,
    (void *)T_CommandBarComboBox_0,
    (void *)T_CommandBarComboBox_1,
    (void *)T_CommandBarComboBox_2,
    (void *)T_CommandBarComboBox_3,
    (void *)T_CommandBarComboBox_4,
    (void *)T_CommandBarComboBox_5,
    (void *)T_CommandBarComboBox_6,
    (void *)T_CommandBarComboBox_7,
    (void *)T_CommandBarComboBox_8,
    (void *)T_CommandBarComboBox_9,
    (void *)T_CommandBarComboBox_10,
    (void *)T_CommandBarComboBox_11,
    (void *)T_CommandBarComboBox_12,
    (void *)T_CommandBarComboBox_13,
    (void *)T_CommandBarComboBox_14,
    (void *)T_CommandBarComboBox_15,
    (void *)T_CommandBarComboBox_16,
    (void *)T_CommandBarComboBox_17,
};
static const AIface I_CommandBarComboBox = {"CommandBarComboBox", {0x000C030C,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_CommandBarControl, M_CommandBarComboBox, 18, V_CommandBarComboBox};
static void *const V_Application[20] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_Application_0,
    (void *)T_Application_1,
    (void *)T_Application_2,
    (void *)T_Application_3,
    (void *)T_Application_4,
    (void *)T_Application_5,
    (void *)T_Application_6,
    (void *)T_Application_7,
    (void *)T_Application_8,
    (void *)T_Application_9,
    (void *)T_Application_10,
    (void *)T_Application_11,
    (void *)T_Application_12,
};
static const AIface I_Application = {"Application", {0xEF404E01,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_Application, 13, V_Application};
static void *const V_VBE[32] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_VBE_0,
    (void *)T_VBE_1,
    (void *)T_VBE_2,
    (void *)T_VBE_3,
    (void *)T_VBE_4,
    (void *)T_VBE_5,
    (void *)T_VBE_6,
    (void *)T_VBE_7,
    (void *)T_VBE_8,
    (void *)T_VBE_9,
    (void *)T_VBE_10,
    (void *)T_VBE_11,
    (void *)T_VBE_12,
    (void *)T_VBE_13,
    (void *)T_VBE_14,
    (void *)T_VBE_15,
    (void *)T_VBE_16,
    (void *)T_VBE_17,
    (void *)T_VBE_18,
    (void *)T_VBE_19,
    (void *)T_VBE_20,
    (void *)T_VBE_21,
    (void *)T_VBE_22,
    (void *)T_VBE_23,
    (void *)T_VBE_24,
};
static const AIface I_VBE = {"VBE", {0x0002E100,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_VBE, 25, V_VBE};
static void *const V_U_FileControl[11] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_FileControl_0,
    (void *)T_U_FileControl_1,
    (void *)T_U_FileControl_2,
    (void *)T_U_FileControl_3,
};
static const AIface I_U_FileControl = {"_FileControl", {0xEF404E08,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_U_FileControl, 4, V_U_FileControl};
static const AIface I_U_FileControlEvents = {"_FileControlEvents", {0xEF404E0A,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_U_FileControlEvents, 12, 0};
static void *const V_MenuItems[15] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_MenuItems_0,
    (void *)T_MenuItems_1,
    (void *)T_MenuItems_2,
    (void *)T_MenuItems_3,
    (void *)T_MenuItems_4,
    (void *)T_MenuItems_5,
    (void *)T_MenuItems_6,
    (void *)T_MenuItems_7,
};
static const AIface I_MenuItems = {"MenuItems", {0xEF404E12,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_MenuItems, 8, V_MenuItems};
static void *const V_SubMenu[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_SubMenu_0,
    (void *)T_SubMenu_1,
    (void *)T_SubMenu_2,
    (void *)T_SubMenu_3,
    (void *)T_SubMenu_4,
    (void *)T_SubMenu_5,
    (void *)T_SubMenu_6,
};
static const AIface I_SubMenu = {"SubMenu", {0xEF404E15,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_SubMenu, 7, V_SubMenu};
static void *const V_U_MenuLine[21] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_MenuLine_0,
    (void *)T_U_MenuLine_1,
    (void *)T_U_MenuLine_2,
    (void *)T_U_MenuLine_3,
    (void *)T_U_MenuLine_4,
    (void *)T_U_MenuLine_5,
    (void *)T_U_MenuLine_6,
    (void *)T_U_MenuLine_7,
    (void *)T_U_MenuLine_8,
    (void *)T_U_MenuLine_9,
    (void *)T_U_MenuLine_10,
    (void *)T_U_MenuLine_11,
    (void *)T_U_MenuLine_12,
    (void *)T_U_MenuLine_13,
};
static const AIface I_U_MenuLine = {"_MenuLine", {0xEF404E18,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_U_MenuLine, 14, V_U_MenuLine};
static const AIface I_MenuLineEvents = {"MenuLineEvents", {0xEF404E1A,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_MenuLineEvents, 1, 0};
static void *const V_Window[31] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_Window_0,
    (void *)T_Window_1,
    (void *)T_Window_2,
    (void *)T_Window_3,
    (void *)T_Window_4,
    (void *)T_Window_5,
    (void *)T_Window_6,
    (void *)T_Window_7,
    (void *)T_Window_8,
    (void *)T_Window_9,
    (void *)T_Window_10,
    (void *)T_Window_11,
    (void *)T_Window_12,
    (void *)T_Window_13,
    (void *)T_Window_14,
    (void *)T_Window_15,
    (void *)T_Window_16,
    (void *)T_Window_17,
    (void *)T_Window_18,
    (void *)T_Window_19,
    (void *)T_Window_20,
    (void *)T_Window_21,
    (void *)T_Window_22,
    (void *)T_Window_23,
};
static const AIface I_Window = {"Window", {0x0002E10E,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_Window, 24, V_Window};
static void *const V_U_Windows[13] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_Windows_0,
    (void *)T_U_Windows_1,
    (void *)T_U_Windows_2,
    (void *)T_U_Windows_3,
    (void *)T_U_Windows_4,
    (void *)T_U_Windows_5,
};
static const AIface I_U_Windows = {"_Windows", {0x0002E10D,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_Windows, 6, V_U_Windows};
static void *const V_U_LinkedWindows[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_LinkedWindows_0,
    (void *)T_U_LinkedWindows_1,
    (void *)T_U_LinkedWindows_2,
    (void *)T_U_LinkedWindows_3,
    (void *)T_U_LinkedWindows_4,
    (void *)T_U_LinkedWindows_5,
    (void *)T_U_LinkedWindows_6,
};
static const AIface I_U_LinkedWindows = {"_LinkedWindows", {0x0002E10F,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_LinkedWindows, 7, V_U_LinkedWindows};
static void *const V_Events[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_Events_0,
    (void *)T_Events_1,
    (void *)T_Events_2,
    (void *)T_Events_3,
    (void *)T_Events_4,
    (void *)T_Events_5,
    (void *)T_Events_6,
};
static const AIface I_Events = {"Events", {0x0002E112,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_Events, 7, V_Events};
static void *const V_U_VBProjectsEvents[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_U_VBProjectsEvents = {"_VBProjectsEvents", {0x0002E191,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_VBProjectsEvents, 0, V_U_VBProjectsEvents};
static const AIface I_U_dispVBProjectsEvents = {"_dispVBProjectsEvents", {0x0002E190,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_dispVBProjectsEvents, 4, 0};
static void *const V_U_VBComponentsEvents[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_U_VBComponentsEvents = {"_VBComponentsEvents", {0x0002E192,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_VBComponentsEvents, 0, V_U_VBComponentsEvents};
static const AIface I_U_dispVBComponentsEvents = {"_dispVBComponentsEvents", {0x0002E193,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_dispVBComponentsEvents, 6, 0};
static void *const V_U_ReferencesEvents[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_U_ReferencesEvents = {"_ReferencesEvents", {0x0002E195,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_ReferencesEvents, 0, V_U_ReferencesEvents};
static const AIface I_U_dispReferencesEvents = {"_dispReferencesEvents", {0x0002E194,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_dispReferencesEvents, 2, 0};
static void *const V_U_ContainedVBControlsEvents[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_U_ContainedVBControlsEvents = {"_ContainedVBControlsEvents", {0x0002E12A,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_ContainedVBControlsEvents, 0, V_U_ContainedVBControlsEvents};
static const AIface I_U_dispContainedVBControlsEvents = {"_dispContainedVBControlsEvents", {0x0002E122,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_dispContainedVBControlsEvents, 3, 0};
static void *const V_U_SelectedVBControlsEvents[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_U_SelectedVBControlsEvents = {"_SelectedVBControlsEvents", {0x0002E12C,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_SelectedVBControlsEvents, 0, V_U_SelectedVBControlsEvents};
static const AIface I_U_dispSelectedVBControlsEvents = {"_dispSelectedVBControlsEvents", {0x0002E125,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_dispSelectedVBControlsEvents, 2, 0};
static void *const V_U_CommandBarControlEvents[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_U_CommandBarControlEvents = {"_CommandBarControlEvents", {0x0002E197,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_CommandBarControlEvents, 0, V_U_CommandBarControlEvents};
static const AIface I_U_dispCommandBarControlEvents = {"_dispCommandBarControlEvents", {0x0002E198,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_dispCommandBarControlEvents, 1, 0};
static void *const V_U_VBFileControlEvents[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_U_VBFileControlEvents = {"_VBFileControlEvents", {0x0002E142,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_VBFileControlEvents, 0, V_U_VBFileControlEvents};
static const AIface I_U_dispVBFileControlEvents = {"_dispVBFileControlEvents", {0x0002E141,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_dispVBFileControlEvents, 9, 0};
static void *const V_U_ProjectTemplate[27] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_ProjectTemplate_0,
    (void *)T_U_ProjectTemplate_1,
    (void *)T_U_ProjectTemplate_2,
    (void *)T_U_ProjectTemplate_3,
    (void *)T_U_ProjectTemplate_4,
    (void *)T_U_ProjectTemplate_5,
    (void *)T_U_ProjectTemplate_6,
    (void *)T_U_ProjectTemplate_7,
    (void *)T_U_ProjectTemplate_8,
    (void *)T_U_ProjectTemplate_9,
    (void *)T_U_ProjectTemplate_10,
    (void *)T_U_ProjectTemplate_11,
    (void *)T_U_ProjectTemplate_12,
    (void *)T_U_ProjectTemplate_13,
    (void *)T_U_ProjectTemplate_14,
    (void *)T_U_ProjectTemplate_15,
    (void *)T_U_ProjectTemplate_16,
    (void *)T_U_ProjectTemplate_17,
    (void *)T_U_ProjectTemplate_18,
    (void *)T_U_ProjectTemplate_19,
};
static const AIface I_U_ProjectTemplate = {"_ProjectTemplate", {0xEF404E22,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_U_ProjectTemplate, 20, V_U_ProjectTemplate};
static const AIface I_ProjectTemplateEvents = {"ProjectTemplateEvents", {0x31DE1170,0x1602,0x11CE,{0xBF,0xDC,0x08,0x00,0x2B,0x2B,0x8C,0xDA}}, 0, M_ProjectTemplateEvents, 4, 0};
static void *const V_U_VBProject[38] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_VBProject_0,
    (void *)T_U_VBProject_1,
    (void *)T_U_VBProject_2,
    (void *)T_U_VBProject_3,
    (void *)T_U_VBProject_4,
    (void *)T_U_VBProject_5,
    (void *)T_U_VBProject_6,
    (void *)T_U_VBProject_7,
    (void *)T_U_VBProject_8,
    (void *)T_U_VBProject_9,
    (void *)T_U_VBProject_10,
    (void *)T_U_VBProject_11,
    (void *)T_U_VBProject_12,
    (void *)T_U_VBProject_13,
    (void *)T_U_VBProject_14,
    (void *)T_U_VBProject_15,
    (void *)T_U_VBProject_16,
    (void *)T_U_VBProject_17,
    (void *)T_U_VBProject_18,
    (void *)T_U_VBProject_19,
    (void *)T_U_VBProject_20,
    (void *)T_U_VBProject_21,
    (void *)T_U_VBProject_22,
    (void *)T_U_VBProject_23,
    (void *)T_U_VBProject_24,
    (void *)T_U_VBProject_25,
    (void *)T_U_VBProject_26,
    (void *)T_U_VBProject_27,
    (void *)T_U_VBProject_28,
    (void *)T_U_VBProject_29,
    (void *)T_U_VBProject_30,
};
static const AIface I_U_VBProject = {"_VBProject", {0x0002E106,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_VBProject, 31, V_U_VBProject};
static void *const V_VBNewProjects[11] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_VBNewProjects_0,
    (void *)T_VBNewProjects_1,
    (void *)T_VBNewProjects_2,
    (void *)T_VBNewProjects_3,
};
static const AIface I_VBNewProjects = {"VBNewProjects", {0x0002E133,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_VBNewProjects, 4, V_VBNewProjects};
static void *const V_U_VBProjects[22] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_VBProjects_0,
    (void *)T_U_VBProjects_1,
    (void *)T_U_VBProjects_2,
    (void *)T_U_VBProjects_3,
    (void *)T_U_VBProjects_4,
    (void *)T_U_VBProjects_5,
    (void *)T_U_VBProjects_6,
    (void *)T_U_VBProjects_7,
    (void *)T_U_VBProjects_8,
    (void *)T_U_VBProjects_9,
    (void *)T_U_VBProjects_10,
    (void *)T_U_VBProjects_11,
    (void *)T_U_VBProjects_12,
    (void *)T_U_VBProjects_13,
    (void *)T_U_VBProjects_14,
};
static const AIface I_U_VBProjects = {"_VBProjects", {0x0002E102,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_VBProjects, 15, V_U_VBProjects};
static void *const V_SelectedComponents[12] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_SelectedComponents_0,
    (void *)T_SelectedComponents_1,
    (void *)T_SelectedComponents_2,
    (void *)T_SelectedComponents_3,
    (void *)T_SelectedComponents_4,
};
static const AIface I_SelectedComponents = {"SelectedComponents", {0xEF404E1C,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_SelectedComponents, 5, V_SelectedComponents};
static void *const V_U_Components[12] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_Components_0,
    (void *)T_U_Components_1,
    (void *)T_U_Components_2,
    (void *)T_U_Components_3,
    (void *)T_U_Components_4,
};
static const AIface I_U_Components = {"_Components", {0x2F3304A0,0x1602,0x11CE,{0xBF,0xDC,0x08,0x00,0x2B,0x2B,0x8C,0xDA}}, 0, M_U_Components, 5, V_U_Components};
static void *const V_U_VBComponents[19] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_VBComponents_0,
    (void *)T_U_VBComponents_1,
    (void *)T_U_VBComponents_2,
    (void *)T_U_VBComponents_3,
    (void *)T_U_VBComponents_4,
    (void *)T_U_VBComponents_5,
    (void *)T_U_VBComponents_6,
    (void *)T_U_VBComponents_7,
    (void *)T_U_VBComponents_8,
    (void *)T_U_VBComponents_9,
    (void *)T_U_VBComponents_10,
    (void *)T_U_VBComponents_11,
};
static const AIface I_U_VBComponents = {"_VBComponents", {0x0002E147,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_VBComponents, 12, V_U_VBComponents};
static void *const V_U_Component[20] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_Component_0,
    (void *)T_U_Component_1,
    (void *)T_U_Component_2,
    (void *)T_U_Component_3,
    (void *)T_U_Component_4,
    (void *)T_U_Component_5,
    (void *)T_U_Component_6,
    (void *)T_U_Component_7,
    (void *)T_U_Component_8,
    (void *)T_U_Component_9,
    (void *)T_U_Component_10,
    (void *)T_U_Component_11,
    (void *)T_U_Component_12,
};
static const AIface I_U_Component = {"_Component", {0xEF404E1F,0xEDA6,0x101A,{0x8D,0xAF,0x00,0xDD,0x01,0x0F,0x7E,0xBB}}, 0, M_U_Component, 13, V_U_Component};
static void *const V_U_VBComponent[34] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_VBComponent_0,
    (void *)T_U_VBComponent_1,
    (void *)T_U_VBComponent_2,
    (void *)T_U_VBComponent_3,
    (void *)T_U_VBComponent_4,
    (void *)T_U_VBComponent_5,
    (void *)T_U_VBComponent_6,
    (void *)T_U_VBComponent_7,
    (void *)T_U_VBComponent_8,
    (void *)T_U_VBComponent_9,
    (void *)T_U_VBComponent_10,
    (void *)T_U_VBComponent_11,
    (void *)T_U_VBComponent_12,
    (void *)T_U_VBComponent_13,
    (void *)T_U_VBComponent_14,
    (void *)T_U_VBComponent_15,
    (void *)T_U_VBComponent_16,
    (void *)T_U_VBComponent_17,
    (void *)T_U_VBComponent_18,
    (void *)T_U_VBComponent_19,
    (void *)T_U_VBComponent_20,
    (void *)T_U_VBComponent_21,
    (void *)T_U_VBComponent_22,
    (void *)T_U_VBComponent_23,
    (void *)T_U_VBComponent_24,
    (void *)T_U_VBComponent_25,
    (void *)T_U_VBComponent_26,
};
static const AIface I_U_VBComponent = {"_VBComponent", {0x0002E148,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_VBComponent, 27, V_U_VBComponent};
static void *const V_FormTemplate[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_FormTemplate_0,
    (void *)T_FormTemplate_1,
    (void *)T_FormTemplate_2,
    (void *)T_FormTemplate_3,
    (void *)T_FormTemplate_4,
    (void *)T_FormTemplate_5,
    (void *)T_FormTemplate_6,
};
static const AIface I_FormTemplate = {"FormTemplate", {0x79B1F921,0xEC2C,0x101A,{0xB1,0xF9,0x08,0x00,0x2B,0x2B,0x8C,0xDA}}, 0, M_FormTemplate, 7, V_FormTemplate};
static void *const V_VBForm[15] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_VBForm_0,
    (void *)T_VBForm_1,
    (void *)T_VBForm_2,
    (void *)T_VBForm_3,
    (void *)T_VBForm_4,
    (void *)T_VBForm_5,
    (void *)T_VBForm_6,
    (void *)T_VBForm_7,
};
static const AIface I_VBForm = {"VBForm", {0x0002E11B,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_VBForm, 8, V_VBForm};
static void *const V_ControlTemplate[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_ControlTemplate_0,
    (void *)T_ControlTemplate_1,
    (void *)T_ControlTemplate_2,
    (void *)T_ControlTemplate_3,
    (void *)T_ControlTemplate_4,
    (void *)T_ControlTemplate_5,
    (void *)T_ControlTemplate_6,
};
static const AIface I_ControlTemplate = {"ControlTemplate", {0x79B1F922,0xEC2C,0x101A,{0xB1,0xF9,0x08,0x00,0x2B,0x2B,0x8C,0xDA}}, 0, M_ControlTemplate, 7, V_ControlTemplate};
static void *const V_VBControl[21] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_VBControl_0,
    (void *)T_VBControl_1,
    (void *)T_VBControl_2,
    (void *)T_VBControl_3,
    (void *)T_VBControl_4,
    (void *)T_VBControl_5,
    (void *)T_VBControl_6,
    (void *)T_VBControl_7,
    (void *)T_VBControl_8,
    (void *)T_VBControl_9,
    (void *)T_VBControl_10,
    (void *)T_VBControl_11,
    (void *)T_VBControl_12,
    (void *)T_VBControl_13,
};
static const AIface I_VBControl = {"VBControl", {0x0002E11D,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_VBControl, 14, V_VBControl};
static void *const V_Property[19] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_Property_0,
    (void *)T_Property_1,
    (void *)T_Property_2,
    (void *)T_Property_3,
    (void *)T_Property_4,
    (void *)T_Property_5,
    (void *)T_Property_6,
    (void *)T_Property_7,
    (void *)T_Property_8,
    (void *)T_Property_9,
    (void *)T_Property_10,
    (void *)T_Property_11,
};
static const AIface I_Property = {"Property", {0x0002E18D,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_Property, 12, V_Property};
static void *const V_U_Properties[13] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_Properties_0,
    (void *)T_U_Properties_1,
    (void *)T_U_Properties_2,
    (void *)T_U_Properties_3,
    (void *)T_U_Properties_4,
    (void *)T_U_Properties_5,
};
static const AIface I_U_Properties = {"_Properties", {0x0002E189,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_Properties, 6, V_U_Properties};
static void *const V_ControlTemplates[13] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_ControlTemplates_0,
    (void *)T_ControlTemplates_1,
    (void *)T_ControlTemplates_2,
    (void *)T_ControlTemplates_3,
    (void *)T_ControlTemplates_4,
    (void *)T_ControlTemplates_5,
};
static const AIface I_ControlTemplates = {"ControlTemplates", {0x79B1F924,0xEC2C,0x101A,{0xB1,0xF9,0x08,0x00,0x2B,0x2B,0x8C,0xDA}}, 0, M_ControlTemplates, 6, V_ControlTemplates};
static void *const V_U_ContainedVBControls[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_ContainedVBControls_0,
    (void *)T_U_ContainedVBControls_1,
    (void *)T_U_ContainedVBControls_2,
    (void *)T_U_ContainedVBControls_3,
    (void *)T_U_ContainedVBControls_4,
    (void *)T_U_ContainedVBControls_5,
    (void *)T_U_ContainedVBControls_6,
};
static const AIface I_U_ContainedVBControls = {"_ContainedVBControls", {0x0002E11E,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_ContainedVBControls, 7, V_U_ContainedVBControls};
static void *const V_U_VBControls[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_ContainedVBControls_0,
    (void *)T_U_ContainedVBControls_1,
    (void *)T_U_ContainedVBControls_2,
    (void *)T_U_ContainedVBControls_3,
    (void *)T_U_ContainedVBControls_4,
    (void *)T_U_ContainedVBControls_5,
    (void *)T_U_ContainedVBControls_6,
};
static const AIface I_U_VBControls = {"_VBControls", {0x0002E121,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, &I_U_ContainedVBControls, M_U_VBControls, 0, V_U_VBControls};
static void *const V_SelectedControlTemplates[12] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_SelectedControlTemplates_0,
    (void *)T_SelectedControlTemplates_1,
    (void *)T_SelectedControlTemplates_2,
    (void *)T_SelectedControlTemplates_3,
    (void *)T_SelectedControlTemplates_4,
};
static const AIface I_SelectedControlTemplates = {"SelectedControlTemplates", {0x79B1F926,0xEC2C,0x101A,{0xB1,0xF9,0x08,0x00,0x2B,0x2B,0x8C,0xDA}}, 0, M_SelectedControlTemplates, 5, V_SelectedControlTemplates};
static void *const V_U_SelectedControls[15] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_SelectedControls_0,
    (void *)T_U_SelectedControls_1,
    (void *)T_U_SelectedControls_2,
    (void *)T_U_SelectedControls_3,
    (void *)T_U_SelectedControls_4,
    (void *)T_U_SelectedControls_5,
    (void *)T_U_SelectedControls_6,
    (void *)T_U_SelectedControls_7,
};
static const AIface I_U_SelectedControls = {"_SelectedControls", {0x0002E124,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_SelectedControls, 8, V_U_SelectedControls};
static void *const V_U_AddIns[13] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_AddIns_0,
    (void *)T_U_AddIns_1,
    (void *)T_U_AddIns_2,
    (void *)T_U_AddIns_3,
    (void *)T_U_AddIns_4,
    (void *)T_U_AddIns_5,
};
static const AIface I_U_AddIns = {"_AddIns", {0x0002E109,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_AddIns, 6, V_U_AddIns};
static void *const V_AddIn[17] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_AddIn_0,
    (void *)T_AddIn_1,
    (void *)T_AddIn_2,
    (void *)T_AddIn_3,
    (void *)T_AddIn_4,
    (void *)T_AddIn_5,
    (void *)T_AddIn_6,
    (void *)T_AddIn_7,
    (void *)T_AddIn_8,
    (void *)T_AddIn_9,
};
static const AIface I_AddIn = {"AddIn", {0x0002E10B,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_AddIn, 10, V_AddIn};
static void *const V_IDTExtensibility[11] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_IDTExtensibility_0,
    (void *)T_IDTExtensibility_1,
    (void *)T_IDTExtensibility_2,
    (void *)T_IDTExtensibility_3,
};
static const AIface I_IDTExtensibility = {"IDTExtensibility", {0x0002E151,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_IDTExtensibility, 4, V_IDTExtensibility};
static void *const V_U_CodeModule[27] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_CodeModule_0,
    (void *)T_U_CodeModule_1,
    (void *)T_U_CodeModule_2,
    (void *)T_U_CodeModule_3,
    (void *)T_U_CodeModule_4,
    (void *)T_U_CodeModule_5,
    (void *)T_U_CodeModule_6,
    (void *)T_U_CodeModule_7,
    (void *)T_U_CodeModule_8,
    (void *)T_U_CodeModule_9,
    (void *)T_U_CodeModule_10,
    (void *)T_U_CodeModule_11,
    (void *)T_U_CodeModule_12,
    (void *)T_U_CodeModule_13,
    (void *)T_U_CodeModule_14,
    (void *)T_U_CodeModule_15,
    (void *)T_U_CodeModule_16,
    (void *)T_U_CodeModule_17,
    (void *)T_U_CodeModule_18,
    (void *)T_U_CodeModule_19,
};
static const AIface I_U_CodeModule = {"_CodeModule", {0x0002E16D,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_CodeModule, 20, V_U_CodeModule};
static void *const V_U_CodePanes[14] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_CodePanes_0,
    (void *)T_U_CodePanes_1,
    (void *)T_U_CodePanes_2,
    (void *)T_U_CodePanes_3,
    (void *)T_U_CodePanes_4,
    (void *)T_U_CodePanes_5,
    (void *)T_U_CodePanes_6,
};
static const AIface I_U_CodePanes = {"_CodePanes", {0x0002E171,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_CodePanes, 7, V_U_CodePanes};
static void *const V_U_CodePane[18] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_CodePane_0,
    (void *)T_U_CodePane_1,
    (void *)T_U_CodePane_2,
    (void *)T_U_CodePane_3,
    (void *)T_U_CodePane_4,
    (void *)T_U_CodePane_5,
    (void *)T_U_CodePane_6,
    (void *)T_U_CodePane_7,
    (void *)T_U_CodePane_8,
    (void *)T_U_CodePane_9,
    (void *)T_U_CodePane_10,
};
static const AIface I_U_CodePane = {"_CodePane", {0x0002E175,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_CodePane, 11, V_U_CodePane};
static void *const V_U_References[15] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_References_0,
    (void *)T_U_References_1,
    (void *)T_U_References_2,
    (void *)T_U_References_3,
    (void *)T_U_References_4,
    (void *)T_U_References_5,
    (void *)T_U_References_6,
    (void *)T_U_References_7,
};
static const AIface I_U_References = {"_References", {0x0002E179,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_References, 8, V_U_References};
static void *const V_Reference[18] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_Reference_0,
    (void *)T_Reference_1,
    (void *)T_Reference_2,
    (void *)T_Reference_3,
    (void *)T_Reference_4,
    (void *)T_Reference_5,
    (void *)T_Reference_6,
    (void *)T_Reference_7,
    (void *)T_Reference_8,
    (void *)T_Reference_9,
    (void *)T_Reference_10,
};
static const AIface I_Reference = {"Reference", {0x0002E17D,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_Reference, 11, V_Reference};
static const AIface I_U_dispReferencesU_Events = {"_dispReferences_Events", {0x0002E19A,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_dispReferencesU_Events, 2, 0};
static void *const V_U_Members[12] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_U_Members_0,
    (void *)T_U_Members_1,
    (void *)T_U_Members_2,
    (void *)T_U_Members_3,
    (void *)T_U_Members_4,
};
static const AIface I_U_Members = {"_Members", {0x0002E180,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_U_Members, 5, V_U_Members};
static void *const V_Member[38] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_Member_0,
    (void *)T_Member_1,
    (void *)T_Member_2,
    (void *)T_Member_3,
    (void *)T_Member_4,
    (void *)T_Member_5,
    (void *)T_Member_6,
    (void *)T_Member_7,
    (void *)T_Member_8,
    (void *)T_Member_9,
    (void *)T_Member_10,
    (void *)T_Member_11,
    (void *)T_Member_12,
    (void *)T_Member_13,
    (void *)T_Member_14,
    (void *)T_Member_15,
    (void *)T_Member_16,
    (void *)T_Member_17,
    (void *)T_Member_18,
    (void *)T_Member_19,
    (void *)T_Member_20,
    (void *)T_Member_21,
    (void *)T_Member_22,
    (void *)T_Member_23,
    (void *)T_Member_24,
    (void *)T_Member_25,
    (void *)T_Member_26,
    (void *)T_Member_27,
    (void *)T_Member_28,
    (void *)T_Member_29,
    (void *)T_Member_30,
};
static const AIface I_Member = {"Member", {0x0002E182,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}}, 0, M_Member, 31, V_Member};
static void *const V_U_VBBuildEvents[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_U_VBBuildEvents = {"_VBBuildEvents", {0xCC62AD81,0x99EE,0x11D1,{0xB6,0xE0,0x00,0xA0,0xC9,0x0F,0x27,0x44}}, 0, M_U_VBBuildEvents, 0, V_U_VBBuildEvents};
static const AIface I_U_dispVBBuildEvents = {"_dispVBBuildEvents", {0xCC62AD82,0x99EE,0x11D1,{0xB6,0xE0,0x00,0xA0,0xC9,0x0F,0x27,0x44}}, 0, M_U_dispVBBuildEvents, 3, 0};
static void *const V_Events2[15] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
    (void *)T_Events_0,
    (void *)T_Events_1,
    (void *)T_Events_2,
    (void *)T_Events_3,
    (void *)T_Events_4,
    (void *)T_Events_5,
    (void *)T_Events_6,
    (void *)T_Events2_0,
};
static const AIface I_Events2 = {"Events2", {0xCC62AD84,0x99EE,0x11D1,{0xB6,0xE0,0x00,0xA0,0xC9,0x0F,0x27,0x44}}, &I_Events, M_Events2, 1, V_Events2};

static const ATypeMap TYPEMAP[] = {
    {"VBE", &I_VBE, 0},
    {"Application", &I_Application, 0},
    {"VBProjects", &I_U_VBProjects, 0},
    {"VBProject", &I_U_VBProject, 0},
    {"References", &I_U_References, 0},
    {"Reference", &I_Reference, 0},
    {"VBComponents", &I_U_VBComponents, 0},
    {"VBComponent", &I_U_VBComponent, 0},
    {"CodeModule", &I_U_CodeModule, 0},
    {"CodePanes", &I_U_CodePanes, 0},
    {"CodePane", &I_U_CodePane, 0},
    {"Windows", &I_U_Windows, 0},
    {"Window", &I_Window, 0},
    {"LinkedWindows", &I_U_LinkedWindows, 0},
    {"CommandBars", &I_CommandBars, 0},
    {"CommandBar", &I_CommandBar, 0},
    {"CommandBarControls", &I_CommandBarControls, 0},
    {"CommandBarControl", &I_CommandBarControl, 0},
    {"CommandBarButton", &I_CommandBarButton, 0},
    {"CommandBarPopup", &I_CommandBarPopup, 0},
    {"CommandBarComboBox", &I_CommandBarComboBox, 0},
    {"Events", &I_Events2, 0},
    {"Addins", &I_U_AddIns, 0},
    {"AddIn", &I_AddIn, 0},
    {"Properties", &I_U_Properties, 0},
    {"Property", &I_Property, 0},
    {"VBForm", &I_VBForm, 0},
    {"VBControls", &I_U_VBControls, 0},
    {"ContainedVBControls", &I_U_ContainedVBControls, 0},
    {"SelectedVBControls", &I_U_SelectedControls, 0},
    {"VBControl", &I_VBControl, 0},
    {"Members", &I_U_Members, 0},
    {"Member", &I_Member, 0},
    {"VBNewProjects", &I_VBNewProjects, 0},
    {"CommandBarEvents", &I_U_CommandBarControlEvents, &I_U_dispCommandBarControlEvents},
    {"VBProjectsEvents", &I_U_VBProjectsEvents, &I_U_dispVBProjectsEvents},
    {"VBComponentsEvents", &I_U_VBComponentsEvents, &I_U_dispVBComponentsEvents},
    {"ReferencesEvents", &I_U_ReferencesEvents, &I_U_dispReferencesEvents},
    {"VBControlsEvents", &I_U_ContainedVBControlsEvents, &I_U_dispContainedVBControlsEvents},
    {"SelectedVBControlsEvents", &I_U_SelectedVBControlsEvents, &I_U_dispSelectedVBControlsEvents},
    {"FileControlEvents", &I_U_VBFileControlEvents, &I_U_dispVBFileControlEvents},
    {"VBBuildEvents", &I_U_VBBuildEvents, &I_U_dispVBBuildEvents},
    {"SubMenu", &I_SubMenu, 0},
    {"MenuItems", &I_MenuItems, 0},
    {"MenuLine", &I_U_MenuLine, &I_MenuLineEvents},
    {"ProjectTemplate", &I_U_ProjectTemplate, &I_ProjectTemplateEvents},
    {"FileControl", &I_U_FileControl, &I_U_FileControlEvents},
    {"Components", &I_U_Components, 0},
    {"Component", &I_U_Component, 0},
    {"SelectedComponents", &I_SelectedComponents, 0},
    {"FormTemplate", &I_FormTemplate, 0},
    {"ControlTemplates", &I_ControlTemplates, 0},
    {"ControlTemplate", &I_ControlTemplate, 0},
    {"SelectedControlTemplates", &I_SelectedControlTemplates, 0},
    {0, 0, 0}
};
static const AIface *const ALL_IFACES[] = {
    &I_IAccessible,
    &I_U_IMsoDispObj,
    &I_U_IMsoOleAccDispObj,
    &I_CommandBars,
    &I_CommandBar,
    &I_CommandBarControls,
    &I_CommandBarControl,
    &I_CommandBarButton,
    &I_CommandBarPopup,
    &I_CommandBarComboBox,
    &I_Application,
    &I_VBE,
    &I_U_FileControl,
    &I_U_FileControlEvents,
    &I_MenuItems,
    &I_SubMenu,
    &I_U_MenuLine,
    &I_MenuLineEvents,
    &I_Window,
    &I_U_Windows,
    &I_U_LinkedWindows,
    &I_Events,
    &I_U_VBProjectsEvents,
    &I_U_dispVBProjectsEvents,
    &I_U_VBComponentsEvents,
    &I_U_dispVBComponentsEvents,
    &I_U_ReferencesEvents,
    &I_U_dispReferencesEvents,
    &I_U_ContainedVBControlsEvents,
    &I_U_dispContainedVBControlsEvents,
    &I_U_SelectedVBControlsEvents,
    &I_U_dispSelectedVBControlsEvents,
    &I_U_CommandBarControlEvents,
    &I_U_dispCommandBarControlEvents,
    &I_U_VBFileControlEvents,
    &I_U_dispVBFileControlEvents,
    &I_U_ProjectTemplate,
    &I_ProjectTemplateEvents,
    &I_U_VBProject,
    &I_VBNewProjects,
    &I_U_VBProjects,
    &I_SelectedComponents,
    &I_U_Components,
    &I_U_VBComponents,
    &I_U_Component,
    &I_U_VBComponent,
    &I_FormTemplate,
    &I_VBForm,
    &I_ControlTemplate,
    &I_VBControl,
    &I_Property,
    &I_U_Properties,
    &I_ControlTemplates,
    &I_U_ContainedVBControls,
    &I_U_VBControls,
    &I_SelectedControlTemplates,
    &I_U_SelectedControls,
    &I_U_AddIns,
    &I_AddIn,
    &I_IDTExtensibility,
    &I_U_CodeModule,
    &I_U_CodePanes,
    &I_U_CodePane,
    &I_U_References,
    &I_Reference,
    &I_U_dispReferencesU_Events,
    &I_U_Members,
    &I_Member,
    &I_U_VBBuildEvents,
    &I_U_dispVBBuildEvents,
    &I_Events2,
    0
};
