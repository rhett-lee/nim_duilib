English | [简体中文](MultiLang.md)

> Last synced: 2026-12-30

# Multi-Language (UI Text and Language Switching)

This document describes the complete multi-language workflow in nim_duilib: where language files live, how to write them, how XML and C++ reference text, how to switch languages, and how to add a new language. For a runnable sample, see `examples/MultiLang`; the bundled language resources are in `bin/resources/lang/`.

## Contents

- [0. Quick Start](#0-quick-start)
- [1. Language File Organization and Format](#1-language-file-organization-and-format)
- [2. Using text_id in XML](#2-using-text_id-in-xml)
- [3. Reading Text in C++ and Reacting to Language Changes](#3-reading-text-in-c-and-reacting-to-language-changes)
- [4. Switching Languages](#4-switching-languages)
- [5. Adding a New Language](#5-adding-a-new-language)
- [6. Default Language Selection at Startup](#6-default-language-selection-at-startup)
- [7. Troubleshooting](#7-troubleshooting)

---

## 0. Quick Start

Using `MyDuilibApp` from [Quick Start](Getting-Started.en.md) as an example, enable multi-language in three steps:

1. **Use `text_id` instead of `text` in the UI XML**:

```xml
<Button class="btn_global_primary" name="btn_add" text_id="STRID_MY_TODO_ADD_BTN" width="88" height="100%"/>
```

2. **Add key/value pairs to language files**. The repository ships two main files, `bin/resources/lang/zh_CN.txt` and `en_US.txt`, each including several part files. Add your own part file, for example `zh_CN-app.txt` and `en_US-app.txt`:

```text
# zh_CN-app.txt
STRID_MY_TODO_ADD_BTN = 添加

# en_US-app.txt
STRID_MY_TODO_ADD_BTN = Add
```

Then append the two files to `INCLUDE_LANGUAGE_FILES` in both main files:

```text
# zh_CN.txt
INCLUDE_LANGUAGE_FILES = zh_CN-public.txt ; zh_CN-examples.txt ; zh_CN-app.txt

# en_US.txt
INCLUDE_LANGUAGE_FILES = en_US-public.txt ; en_US-examples.txt ; en_US-app.txt
```

3. **Run the program**: the language file is chosen from the system language at startup. Add `<Button class="btn_switch_language" margin="0,2,0,2"/>` to the title bar and clicking it switches between the available languages; all text set through `text_id` refreshes automatically.

Note: `zh_CN-examples.txt` / `en_US-examples.txt` already contain the text for the `examples` programs. Use a separate file for your own application (such as `zh_CN-app.txt` above) so that changing sample text does not interfere.

---

## 1. Language File Organization and Format

### 1.1 Directory and File Roles

The language directory is configured by `ResourceParam::languagePath` and defaults to `lang/` under the resource root (`bin/resources/lang/`).

| File | Purpose | Shown in the language switch menu |
| :--- | :--- | :--- |
| `zh_CN.txt`, `en_US.txt` | One **main language file** per language; records the language name, display name and included part files | Yes (must define `LANGUAGE_DISPLAY_NAME`) |
| `zh_CN-public.txt`, `zh_CN-examples.txt`, etc. | Part files holding `key = value` by module | No (excluded from the menu automatically once referenced by `INCLUDE_LANGUAGE_FILES`) |

The bundled language files are organized as follows:

- `zh_CN.txt` includes `zh_CN-public.txt` (shared control text) and `zh_CN-examples.txt` (sample text);
- `en_US.txt` includes `en_US-public.txt` and `en_US-examples.txt`.

### 1.2 Main Language File Format

```text
# Comment lines start with "#" or ";"
LANGUAGE_NAME = zh_CN
LANGUAGE_DISPLAY_NAME = Chinese Simplified(简体中文)

# Included language files, separated by semicolons ";"
INCLUDE_LANGUAGE_FILES = zh_CN-public.txt ; zh_CN-examples.txt
```

| Key | Description |
| :--- | :--- |
| `LANGUAGE_NAME` | Language identifier (informational; loading uses the file name) |
| `LANGUAGE_DISPLAY_NAME` | Name shown in the language switch menu; the main file will not appear in the menu without it |
| `INCLUDE_LANGUAGE_FILES` | Part files to load as well, relative to the language directory, separated by semicolons; only one level is expanded, nested includes are not supported |

### 1.3 Key/Value Syntax

```text
# Comment lines start with "#" or ";"; blank lines are ignored
STRID_MY_TODO_ADD_BTN     = Add
STRID_MY_TODO_TITLE       = My Tasks
STRID_MY_TODO_HELLO       = First line\nSecond line
STRID_MY_TODO_PATH        = C:\\Users\\demo
STRID_MY_TODO_SPACE       = A\sB
```

- One `key = value` per line; spaces around the equals sign are trimmed; the value may be empty;
- Supported escapes: `\n` newline, `\r` carriage return, `\s` space, `\\` backslash; other escape sequences (such as `\t`) are kept as-is;
- Files are UTF-8; with or without BOM both work. Keep Chinese and English files structurally identical;
- Load order: the main file is loaded first, then the part files in `INCLUDE_LANGUAGE_FILES` order; **a later file overrides the same key from an earlier file**.

### 1.4 Naming Convention

Existing text uses the `STRID_` prefix grouped by module/page (for example `STRID_BASIC_TITLE`, `STRID_LISTBOX_TASK_FMT`). Follow the same prefix with your own module name to avoid collisions with shared text.

---

## 2. Using text_id in XML

Multi-language attributes of common text controls (for the full list, see the control attribute tables in [Control.md](Control.en.md) and [Window.md](Window.en.md)):

| Control | Attribute | Description |
| :--- | :--- | :--- |
| `Window` | `text_id` | Window title |
| `Label`, `Button`, `CheckBox`, `Option`, `RadioButton`, etc. | `text_id` | Control text |
| `RichEdit` | `text_id`, `prompt_text_id` | Edit content, placeholder prompt (placeholder also requires `prompt_mode="true"`) |
| `Control` (all controls) | `tooltip_text_id` | Mouse hover tooltip |
| `PanelHBox` / `PanelVBox` / `Panel` | `title_id` | Panel title |
| `MenuBarItem` (top-level item of `MenuBar`) | `text_id` | Top-level menu item text (used when `text` is empty) |
| Other controls | `title_id`, `item_text_id`, `empty_text_id`, etc. | See the attribute table of each control |

Example:

```xml
<Window size="720,520" text_id="STRID_MY_TODO_TITLE" ...>
    <Label text_id="STRID_MY_TODO_HEADLINE" width="stretch" height="auto"/>
    <RichEdit class="rich_edit_simple_border" name="edit_task" width="stretch" height="32"
              prompt_mode="true" prompt_text_id="STRID_MY_TODO_EDIT_PROMPT"/>
</Window>
```

Notes:

- **Do not set both `text` and `text_id`**: for `Label` and controls reusing the same text implementation (`Button`, `CheckBox`, etc.), `text` takes precedence over `text_id`; setting both makes `text_id` ineffective and the text will not change when switching languages;
- **The `text_id` must exist in the language file**: a missing key resolves to an empty string, leaving the control blank (and triggering an assertion in Debug builds). Run `python docs/Tools/lint_xml.py` to verify that all `text_id` values exist (rule 5, severity error);
- The text of `text_id` is re-resolved and refreshed automatically by the framework after a language switch; no code is required.

---

## 3. Reading Text in C++ and Reacting to Language Changes

### 3.1 Reading Text from Language Files

```cpp
//Read the text for an ID (returns an empty string when missing; asserts in Debug builds)
DString text = ui::GlobalManager::Instance().Lang().GetStringByID(_T("STRID_MY_TODO_ADD_BTN"));

//Set text by multi-language ID in code: refreshes automatically after a language switch
pLabel->SetTextId(_T("STRID_MY_TODO_ADD_BTN"));
```

### 3.2 Dynamically Generated Text: Override OnLanguageChanged

Text produced with `SetText` or `Printf` will not change automatically; re-assign it in the window's `OnLanguageChanged()` (see `examples/MultiLang/MainForm.cpp`):

```cpp
bool MainForm::OnLanguageChanged()
{
    bool bRet = BaseClass::OnLanguageChanged();
    //The language has been switched; refill text set from code
    UpdateLanguageInfo();
    return bRet;
}
```

When `GlobalManager::ReloadLanguage()` switches the language, it calls `Window::NotifyLanguageChanged()` on every window: `text_id`/`title_id` and similar attributes are re-resolved, `OnLanguageChanged()` runs on windows and controls, and `kWindowLanguageChangedMsg` is sent to the window.

---

## 4. Switching Languages

### 4.1 Using the Built-in Button (Simplest)

Add a button to the right side of the title bar:

```xml
<Button class="btn_switch_language" margin="0,2,0,2"/>
```

The built-in class `btn_switch_language` sets `control_name` to `btn_window_language`. `WindowImplBase` attaches a click handler for it, opens a language selection menu (items come from `GlobalManager::GetLanguageList()`), and on selection calls `ReloadLanguage()` to refresh all windows. See `bin/resources/themes/default/basic/basic.xml`.

### 4.2 Calling the API Directly

```cpp
ui::GlobalManager& gm = ui::GlobalManager::Instance();

//Switch to English immediately and refresh all windows
gm.ReloadLanguage(ui::FilePath(), _T("en_US.txt"), true);
```

| Parameter | Description |
| :--- | :--- |
| `languagePath` | Language directory; empty means the directory from `ResourceParam::languagePath` at startup |
| `languageFileName` | Main language file name (no path), such as `zh_CN.txt`, `en_US.txt` |
| `bInvalidate` | `true`: broadcast the language change and refresh all windows after loading; `false`: update the string table only (for startup or batched switching followed by a manual refresh) |

- If loading fails (missing file or parse error), the previous string table is kept, so the UI never ends up half-translated;
- Calling it again with the currently active file name reloads that file (useful for hot reload after editing a language file).

To refresh only one window:

```cpp
gm.ReloadLanguage(ui::FilePath(), _T("en_US.txt"), false); //update the string table only
pWindow->NotifyLanguageChanged();                         //refresh this window only
```

Get the list of available languages (also useful for custom language menus):

```cpp
std::vector<std::pair<DString, DString>> languageList; //first: language file name; second: display name
ui::GlobalManager::Instance().GetLanguageList(languageList);
```

---

## 5. Adding a New Language

Adding Japanese requires no C++ code changes:

1. Create the main file `bin/resources/lang/ja_JP.txt`:

```text
LANGUAGE_NAME = ja_JP
LANGUAGE_DISPLAY_NAME = Japanese(日本語)
INCLUDE_LANGUAGE_FILES = ja_JP-public.txt ; ja_JP-examples.txt ; ja_JP-app.txt
```

2. Provide at least the shared text file `ja_JP-public.txt` (copy `zh_CN-public.txt` and translate, keeping all key names identical). If you only care about your own application, you may create just `ja_JP-app.txt` and include only that file.
3. Run the program: the language switch menu automatically gains a "Japanese(日本語)" entry; clicking it switches all `text_id` text to Japanese immediately.

Notes:

- If a key is missing in the new language file, the corresponding UI text is blank; copying an existing language file and translating item by item keeps the key sets identical;
- If the system font lacks glyphs for the new language (Japanese kana, Arabic, etc.), extend the font fallback list, see section 2 "Default Font Names and Fallback Fonts" in [Global.en.md](Global.en.md);
- A language file without a display name (missing `LANGUAGE_DISPLAY_NAME`) does not appear in the switch menu.

---

## 6. Default Language Selection at Startup

When resources are initialized in `MainThread::OnInit()`, `ResourceParam::languageFileName` defaults to an empty string. The framework then selects the default language in this order:

1. The system/environment language (Windows uses `GetUserDefaultLocaleName`, so `zh-CN` is normalized to `zh_CN`; Linux/macOS/FreeBSD read `LC_ALL`, `LC_MESSAGES`, `LANG` in order) and looks for `<system language>.txt`;
2. If not found, fall back by code page/platform: Chinese Windows (code page 936) tries `zh_CN.txt` then `en_US.txt`; other systems try `en_US.txt` then `zh_CN.txt`;
3. If none exists, the default file name is `zh_CN.txt` on Chinese systems and `en_US.txt` on other systems.

To force the startup language, set `ResourceParam::languageFileName` before calling `Startup()`:

```cpp
ui::FilePath resourcePath = ui::GlobalManager::GetResourceRootPath();
ui::LocalFilesResParam param(resourcePath);
param.languageFileName = _T("en_US.txt"); //force English at startup
if (!ui::GlobalManager::Instance().Startup(param)) {
    return false;
}
```

---

## 7. Troubleshooting

| Symptom | Likely cause and fix |
| :--- | :--- |
| A control's text is blank | The `text_id` is missing from the current language file or spelled differently; run `python docs/Tools/lint_xml.py` (rule 5) and make sure the key exists in both Chinese and English files |
| A control has a multi-language attribute but its text does not change | Both `text` and `text_id` are set; `text` wins. Remove `text` |
| Some text does not change after switching languages | Those texts are assigned with `SetText()` in code; use `SetTextId()` instead, or re-assign them in `OnLanguageChanged()` |
| The target language is missing from the switch menu | The main language file lacks `LANGUAGE_DISPLAY_NAME`, or an included part file is mistaken for a main file (part files should not and do not appear in the menu) |
| The UI shows mixed Chinese and English after switching | The active language file is missing some keys (the framework resolves them to empty), check that the key sets of the Chinese and English files match |
| Editing a language file has no effect | The string table is cached in memory; call `ReloadLanguage()` again with the current language file name to reload it |
| The startup language is not what you expect | Check the system locale, or set `ResourceParam::languageFileName` explicitly as shown in section 6 |

## Related Documents

- [Global Styles (Global.md)](Global.en.md): fonts, colors, `Class`, and variables
- [Control Reference (Control.md)](Control.en.md): multi-language attributes of each control
- [Window (Window.md)](Window.en.md): window title `text_id` and language change notifications
- [Events (Events.md)](Events.en.md): `kEvent*` and window messages
- [XML Editing Helper Tools (XmlTools.md)](XmlTools.en.md): the `text_id` check in `lint_xml.py`
- Samples: `examples/MultiLang`, `examples/basic`
