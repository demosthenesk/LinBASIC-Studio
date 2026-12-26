# Taken from Linpad++ (GPL-3.0) for the LinBASIC Studio IDE.
"""Persistent preferences (the equivalent of Notepad++'s config.xml GUIConfigs)."""
import json
import os

from . import paths

DEFAULTS = {
    # LinBASIC Studio
    "codepage": "",                    # code page of VB6 source files; "" = from the locale (cp1253 for Greek)
    "vb3_dao": "",                     # the DAO 2.5 question of a project of VB3 not shown again: "add" / "dont" (43)
    "msdn_path": "",                   # the user's own MSDN Library (VB6), for Help
    "agent_chars": "",                 # Tools > Options > Environment: the folder of the Microsoft Agent characters (17.7)
    "typelib_folders": [],             # Tools > Options > Environment: folders of type libraries, all projects
                                       # (Phase 15.1; a project's own: <project>.lbproj, References > Folders...)
    "auto_list_members": True,         # Tools > Options > Editor of VB6
    "auto_quick_info": True,
    "code_show_attributes": False,              # Editor > Show member Attribute lines (VB6 hides them; Phase 63c)
    "recent_projects": [],
    "mdi_tabbed": True,                # code windows as tabs (False: MDI windows like VB6)
    "make_target": "linux",            # File > Make: linux | win32 | win64
    "error_trapping": 1,               # Tools > Options > General: 0 Break on All Errors, 1 Break in Class
                                       # Module, 2 Break on Unhandled Errors
    "show_grid": True,                 # Tools > Options > General: Form Grid Settings (VB6: 120 x 120 twips)
    "grid_width": 120,
    "grid_height": 120,
    "align_grid": True,                # Align Controls to Grid
    "layout_guides": True,             # Form Layout: Resolution Guides (VB6: on, DEV-8/fd1 stage 20)
    "data_links": [],                  # the Data Links of the Data View: [{"name", "connect"}] (phase 12.3)
    "dockable": {},                     # Tools > Options > Docking: {"immediate": True, ... "objbrowser": False}
    "layout_dockable": True,           # Form Layout: Dockable (off: a window among the code and form windows)
    "addin_reseditor_startup": False,  # Add-In Manager: VB 6 Resource Editor, Load on Startup
    "addin_pdw_startup": False,  # Add-In Manager: Package and Deployment Wizard, Load on Startup
    "addin_appwiz_startup": False,  # Add-In Manager: VB 6 Application Wizard, Load on Startup (phase 9.2)
    "appwiz_no_created": False,  # Application Wizard: "Don't show this dialog in the future." (Application Created)
    "addin_dfwiz_startup": False,  # Add-In Manager: VB 6 Data Form Wizard, Load on Startup (phase 9.2b)
    "addin_cbuilder_startup": False,  # Add-In Manager: VB 6 Class Builder Utility, Load on Startup (phase 9.2c)
    "cb_debug_code": False,  # Class Builder > View > Options: Include Debug code in Initialize and Terminate events
    "cb_err_raise": False,   # and Include Err.Raise in all generated methods
    "cb_no_foreign_msg": False,  # Class Builder: "Do not show this dialog in the future" (classes it did not make)
    "addin_axwiz_startup": False,  # Add-In Manager: VB 6 ActiveX Ctrl Interface Wizard, Load on Startup (9.2d)
    "axwiz_skip_intro": False,  # ActiveX Control Interface Wizard: "Skip this screen in the future."
    "addin_ppwiz_startup": False,  # Add-In Manager: VB 6 Property Page Wizard, Load on Startup (9.2e)
    "ppwiz_skip_intro": False,  # Property Page Wizard: "Skip this screen in the future."
    "ppwiz_no_created": False,  # Property Page Wizard: "Don't show this dialog in the future." (Property Page Created)
    "addin_axdocwiz_startup": False,  # Add-In Manager: VB 6 ActiveX Doc Migration Wizard, Load on Startup (Phase 56)
    "axdocwiz_skip_intro": False,  # ActiveX Document Migration Wizard: "Skip this screen in the future."
    "axdocwiz_no_created": False,  # ... "Don't show this dialog in the future." (ActiveX Document(s) Created)
    "axdocwiz_comment": False,  # ... "Save current settings as default": Comment out invalid code?
    "axdocwiz_remove": False,  # ... Remove original forms after conversion?
    "axdocwiz_dll": False,  # ... Convert to an ActiveX DLL? (else EXE)
    "axdocwiz_no_summary": False,  # ... the Summary Report: No
    "addin_dowiz_startup": False,  # Add-In Manager: VB 6 Data Object Wizard, Load on Startup (9.2f)
    "dowiz_skip_intro": False,  # Data Object Wizard: "Skip this screen in the future."
    "dowiz_default_uc": False,  # Data Object Wizard: "Save current settings as default": a user control first
    "dowiz_default_uctype": "Single Record",  # and its kind
    "addin_apiviewer_startup": False,  # Add-In Manager: VB 6 API Viewer, Load on Startup (9.4)
    "addin_aitool_startup": False,  # Add-In Manager: VB 6 Add-In Toolbar, Load on Startup (22.1)
    "aitool_items": [],  # Add-In Toolbar: the add-ins that have a button (their names in the Add-In Manager)
    "aitool_deleted": [],  # Add-In Toolbar > Add/Remove Toolbar Items: the add-ins Delete took from its list
    "addin_tempmgr_startup": False,  # Add-In Manager: VB 6 Template Manager, Load on Startup (22.2)
    "addin_wizmgr_startup": False,  # Add-In Manager: VB 6 Wizard Manager, Load on Startup (22.3)
    "addin_vcm_startup": True,  # Add-In Manager: Visual Component Manager 6.0, Load on Startup (Phase 60; VB6's: on)
    "vcm_repositories": [],  # Visual Component Manager: the repositories opened besides the Local Database (paths)
    "vcm_skip_intro": False,  # its Publish Wizard: "Skip this screen in the future."
    "vcm_templates_asked": False,  # "Do you want to Import the VB Templates on your system now?" asked once
    "vcm_mdb_write": False,  # Tools > Options: VCM writes VB6's VCM.MDB (Phase 68); off: it stays read-only
    "addin_vmodeler_startup": False,  # Add-In Manager: Visual Modeler Add-In, Load on Startup (Phase 60)
    "addin_vmmenus_startup": False,  # Add-In Manager: Visual Modeler Menus Add-In, Load on Startup (Phase 60)
    "addin_tsql_startup": False,  # Add-In Manager: VB T-SQL Debugger, Load on Startup (Phase 64)
    "tsql_auto_step": True,  # T-SQL Debugging Options: Automatically step into Stored Procedures (RDO / ADO)
    "tsql_safe": True,  # ... Use Safe Mode (transaction rollback) for Stored Procedure calls
    "tsql_max_rows": 500,  # ... Limit SQL Output to the following number of lines per resultset
    "tsql_login_timeout": 10000,  # ... Login Timeout value for retrieving stored procedure text
    "tsql_breakpoints": {},  # the T-SQL Debugger's breakpoints: procedure name -> lines (VB6: its BreakPoints key)
    "tsql_font": "",  # its Options > Font... (QFont.toString)
    "tsql_colors": {},  # its Options > Colors (keyword, string, number, comment -> #rrggbb)
    "tsql_server_mode": "auto",  # who steps (Phase 64 part 3): auto (the server when it can) | server | client
    "tsql_sdi_where": "server",  # where lbsdicli.exe is registered: server (the SQL Server machine) | client (here)
    "tsql_sdi_port": 47164,  # its TCP port
    "tsql_sdi_machine": "",  # the machine named to sp_sdidebug ("": the server's name, or this computer's)
    "vmodeler_recent": [],  # Visual Modeler: the models opened last (.mdl)
    "vmodeler_re_skip_intro": False,  # Reverse Engineering Wizard: "Don't show this page in the future."
    "vmodeler_cg_skip_intro": False,  # Code Generation Wizard: "Don't show this page in the future."
    "vmodeler_cg_options": [True, True, True, True, True],  # Code Generation Wizard: Save, debug, Err.Raise, comments,
                                                             # collection classes
    "templates_dir": "",  # Tools > Options > Environment: the templates of the Template Manager (empty: our own)
    "temp_dir": "",       # Tools > Options > Environment > Temporary folder (empty: paths.default_temp_dir())
    "user_addins": [],  # the add-ins of the user (phase 12.5): [{"progid", "name", "description", "exe", "vbp",
                        # "startup", "cmdline", "cmdsafe"}], registered by Make of an add-in project
    "addin_toolwindows": {},  # Phase 63b: the place of each tool window of an add-in (Windows.CreateToolWindow) by its
                              # GuidPosition, as VB6 keeps it ("Dock" of its registry key): {guid: {"floating", "area",
                              # "geom": [x, y, w, h]}}
    "apiviewer_last": "",  # API Viewer: the file loaded last (View > Load Last File)
    "apiviewer_load_last": False,  # API Viewer: View > Load Last File (it is loaded when the viewer opens)
    "add_class_nodialog": False,  # Project > Add Class Module: "Don't show this dialog in the future"
    # Phase 25: Tools > Options > Environment > Show Templates For (False here: the dialog of Add ...), and
    # When Visual Basic starts (False: Prompt for project, the New Project dialog)
    "add_form_nodialog": False,
    "add_module_nodialog": False,
    "add_uctl_nodialog": False,
    "add_udoc_nodialog": False,
    "add_ppage_nodialog": False,
    "startup_default_project": False,
    "run_save": 2,                              # Environment > When a program starts: 0 Save, 1 Prompt, 2 Don't Save
    "dhtml_ie": "11",                           # Environment > DHTML Page Designer: the Internet Explorer whose
                                                # MSHTML it is (Phase 61b: "11" Windows 7+, "7" Windows XP)
    "watch_files": True,                        # Environment > Detect files changed outside LinBASIC Studio (MR)
    "dfwiz_no_created": False,  # Data Form Wizard: "Don't show this dialog in the future." (Data Form Created)
    # General / UI
    "localization": "english.xml",
    "toolbar_hidden": False,
    "toolbar_icons": "small",          # small | large
    "statusbar_hidden": False,
    "menubar_hidden": False,
    "tabbar_hidden": False,
    "tab_close_button": True,
    "tab_dblclick_close": False,
    "tab_exit_on_last": False,
    "tab_lock": False,
    "tab_max_len": 0,
    "tab_reduce": False,
    "tab_multiline": False,
    "add_mdi_nodialog": False,         # Project > Add MDI Form: "Don't show this dialog in the future"
    "custom_colors": [],               # View > Color Palette: the last row (Define Colors...), 0xRRGGBB
    "toolbox_tabs": [],                # the Toolbox: the user's tabs [{"name": "MyTab", "tools": ["Timer", ...]}]
    "dark_mode": "system",             # light | dark | system (Tools > Options > Theme; system: as the OS is)
    "theme": "",                       # "" = stylers.xml
    "light_theme": "",                 # theme remembered for light mode
    "dark_theme": "DarkModeDefault.xml",  # theme remembered for dark mode
    # Editing
    "caretline_mode": 1,               # 0 none, 1 background, 2 frame
    "caretline_frame_width": 1,
    "caret_width": 1,
    "caret_blink": 600,
    "wrap_mode": 0,                    # 0 default, 1 aligned, 2 indent
    "virtual_space": False,
    "scroll_beyond_last": False,
    "fold_style": "box",               # simple | arrow | circle | box | none
    "line_numbers": True,
    "line_numbers_dynamic": True,
    "bookmark_margin": True,
    "change_history": True,
    "edge_mode": 0,                    # 0 none, 1 line, 2 background
    "edge_columns": "80",
    "padding_left": 0,
    "padding_right": 0,
    "multi_edit": True,
    "column_to_multi": True,
    "smooth_font": True,
    "border_width": 2,
    "npc_appearance": "abbrev",        # abbrev | codepoint
    # New document
    "new_eol": 2,                      # SC_EOL_CRLF=0, CR=1, LF=2
    "new_encoding": "utf8",
    "new_lang": "normal",
    "apply_utf8_to_ansi": False,
    # Default directory
    "open_dir_mode": "follow",         # follow | remember | custom
    "open_dir_custom": "",
    "last_dir": "",
    # Recent files
    "recent_max": 10,
    "recent_submenu": False,
    "recent_display": "full",          # name | full
    "recent_maxlen": 100,
    "recent_dont_check": False,
    "recent_files": [],
    # Language
    "lang_compact": False,
    "tab_size": 4,
    "use_spaces": False,
    "lang_tabs": {},                   # lang -> [size, use_spaces]
    "backspace_unindent": False,
    "auto_indent": "advanced",         # none | basic | advanced
    "disabled_langs": [],
    # Highlighting
    "token_match_case": False,
    "token_whole_word": True,
    "smart_hl": True,
    "smart_hl_case": False,
    "smart_hl_word": True,
    "smart_hl_use_find": False,
    "smart_hl_other_view": False,
    "tag_match": True,
    "tag_attr": True,
    "tag_comment": False,
    # Print
    "print_linenums": False,
    "print_color": "wysiwyg",          # wysiwyg | invert | bw | nobg
    "print_margins": [5, 5, 5, 5],     # top left right bottom (mm)
    "print_header": "$(FULL_CURRENT_PATH)",
    "print_footer": "",
    # Searching
    "find_fill_selected": True,
    "find_fill_word": True,
    "find_maxchars": 1024,
    "find_in_sel_auto": True,
    "find_in_sel_min": 1024,
    "find_stay_open": False,
    "confirm_replace_all_docs": True,
    "replace_no_move": False,
    "find_mono": False,
    "find_transparency": "lose",       # none | lose | always
    "find_alpha": 150,
    "find_history": [], "replace_history": [], "filter_history": [], "dir_history": [],
    "find_opts": {},
    # Backup / session
    "remember_session": True,
    "snapshot": True,
    "snapshot_interval": 7,
    "backup_mode": "none",             # none | simple | verbose
    "backup_dir": "",
    # Auto-completion
    "ac_enable": True,
    "ac_mode": "both",                 # func | word | both
    "ac_from": 1,
    "ac_ignore_numbers": True,
    "ac_brief": False,
    "param_hint": True,
    "ai_paren": False, "ai_bracket": False, "ai_brace": False,
    "ai_dquote": False, "ai_squote": False, "ai_tag": False,
    # Multi-instance / date
    "multi_instance": "mono",          # mono | multi | session
    "date_format": "yyyy-MM-dd HH:mm:ss",
    "date_reverse": False,
    # Delimiter
    "extra_word_chars": "",
    "delim_open": "(",
    "delim_close": ")",
    "delim_multiline": False,
    # Performance
    "large_file_restrict": True,
    "large_file_mb": 200,
    "large_no_wrap": True,
    "large_ac": False,
    "large_smart": False,
    "large_brace": False,
    "large_links": False,
    # Cloud & link
    "link_enable": True,
    "link_underline": True,
    "link_fullbox": False,
    "uri_schemes": "svn:// cvs:// git:// imap:// irc:// irc6:// ircs:// ldap:// ldaps:// news: telnet:// gopher:// ssh:// sftp:// smb:// skype: snmp:// spotify: steam:// sms: slack:// chrome:// bitcoin:",
    # Search engine
    "search_engine": "https://duckduckgo.com/?q=$(CURRENT_WORD)",
    # MISC
    "file_autodetect": "enabled",      # enabled | silent | disabled
    "autodetect_scroll_end": False,
    "docswitcher_mru": True,
    "minimize_to_tray": False,
    "close_to_tray": False,
    "title_filename_only": False,
    "autodetect_encoding": True,
    "ansi_codepage": "",               # "" = derived from the locale
    "session_ext": "",
    "workspace_ext": "",
    "mute_sounds": True,
    # View toggles
    "always_on_top": False,
    "word_wrap": False,
    "show_ws": False,
    "show_eol": False,
    "show_npc": False,
    "show_cc": False,
    "show_indent": True,
    "show_wrap_symbol": False,
    "sync_v": False,
    "sync_h": False,
    "zoom_sync": False,
    "props_description": True,         # Properties > Description (the right button): the box under the list
    "code_zoom": 0,                    # zoom of the code windows (Ctrl+Mouse Wheel), kept between sessions
    "panels": {},
    "geometry": "",
    "window_state": "",
    "splitter": "",
    "split_orientation": 1,            # Qt.Orientation.Horizontal
    "workspace_roots": [],
    "projects": ["", "", ""],
    "run_last": "",
    "column_editor": {},
    "hash_treat_lines": False,
}


class Settings:
    def __init__(self):
        self.path = paths.cfg("config.json")
        self.data = {}
        self.load()

    def load(self):
        try:
            with open(self.path, encoding="utf-8") as f:
                self.data = json.load(f)
        except (OSError, ValueError):
            self.data = {}

    def save(self):
        tmp = self.path + ".tmp"
        try:
            with open(tmp, "w", encoding="utf-8") as f:
                json.dump(self.data, f, indent=1, ensure_ascii=False)
            os.replace(tmp, self.path)
        except OSError:
            pass

    def __getitem__(self, key):
        if key in self.data:
            return self.data[key]
        v = DEFAULTS.get(key)
        if isinstance(v, (list, dict)):
            v = json.loads(json.dumps(v))
            self.data[key] = v
        return v

    def get(self, key, default=None):
        if key in self.data:
            return self.data[key]
        return DEFAULTS.get(key, default)

    def __setitem__(self, key, value):
        self.data[key] = value


S = None


def init():
    global S
    S = Settings()
    return S
