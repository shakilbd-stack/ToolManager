#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <ctime>
#include "resource.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shlwapi.lib")

// ---------- Theme Color Palettes ----------
struct Theme {
    COLORREF bgPrimary;
    COLORREF bgSecondary;
    COLORREF bgCard;
    COLORREF bgCardHover;
    COLORREF borderSubtle;
    COLORREF borderMedium;
    COLORREF textPrimary;
    COLORREF textSecondary;
    COLORREF textMuted;
    COLORREF textAccent;
    COLORREF accentPrimary;
    COLORREF danger;
    
    HBRUSH hbrBgPrimary;
    HBRUSH hbrBgSecondary;
    HBRUSH hbrBgCard;
    HBRUSH hbrBgCardHover;
    HPEN hpenBorderSubtle;
    HPEN hpenBorderMedium;
    HPEN hpenAccent;
};

Theme darkTheme = {
    RGB(10, 10, 15),     // bgPrimary
    RGB(17, 17, 24),     // bgSecondary
    RGB(26, 26, 37),     // bgCard
    RGB(38, 38, 54),     // bgCardHover
    RGB(40, 40, 55),     // borderSubtle
    RGB(60, 60, 80),     // borderMedium
    RGB(241, 245, 249),  // textPrimary
    RGB(148, 163, 184),  // textSecondary
    RGB(100, 116, 139),  // textMuted
    RGB(167, 139, 250),  // textAccent
    RGB(124, 58, 237),   // accentPrimary
    RGB(239, 68, 68)     // danger
};

Theme lightTheme = {
    RGB(248, 250, 252),  // bgPrimary
    RGB(241, 245, 249),  // bgSecondary
    RGB(255, 255, 255),  // bgCard
    RGB(235, 240, 248),  // bgCardHover
    RGB(226, 232, 240),  // borderSubtle
    RGB(203, 213, 225),  // borderMedium
    RGB(15, 23, 42),     // textPrimary
    RGB(71, 85, 105),    // textSecondary
    RGB(100, 116, 139),  // textMuted
    RGB(109, 40, 217),   // textAccent
    RGB(109, 40, 217),   // accentPrimary
    RGB(239, 68, 68)     // danger
};

Theme* currentTheme = &darkTheme;

void InitThemeBrushes(Theme& theme) {
    theme.hbrBgPrimary = CreateSolidBrush(theme.bgPrimary);
    theme.hbrBgSecondary = CreateSolidBrush(theme.bgSecondary);
    theme.hbrBgCard = CreateSolidBrush(theme.bgCard);
    theme.hbrBgCardHover = CreateSolidBrush(theme.bgCardHover);
    theme.hpenBorderSubtle = CreatePen(PS_SOLID, 1, theme.borderSubtle);
    theme.hpenBorderMedium = CreatePen(PS_SOLID, 1, theme.borderMedium);
    theme.hpenAccent = CreatePen(PS_SOLID, 2, theme.accentPrimary);
}

// ---------- Data Model ----------
struct ToolEntry {
    std::wstring id;
    std::wstring name;
    std::wstring path;
    std::wstring icon; // "folder" or "app" or explicit path
    long long dateAdded;
    long long lastOpened;
    int openCount;
    int customOrder;
};

std::vector<ToolEntry> g_tools;
std::wstring g_searchQuery = L"";
std::wstring g_themeSetting = L"dark";
bool g_isGridView = true;
std::wstring g_sortMode = L"custom";
std::wstring g_sortDirection = L"asc";
int g_scrollOffset = 0;
int g_hoveredCardIndex = -1;
int g_hoveredButtonIndex = -1; // 0=Folder, 1=CMD, 2=PS, 3=Delete
int g_draggedIndex = -1;
POINT g_dragStartPoint;
int g_hoveredRecentIndex = -1;
int g_hoveredRecentSection = -1; // 0 = App, 1 = Folder

// Modal dialog state
bool g_isModalOpen = false;
std::wstring g_modalName = L"";
std::wstring g_modalPath = L"";
std::wstring g_modalIcon = L"app"; // "app" or "folder"
HWND g_hwndNameEdit = NULL;
HWND g_hwndPathEdit = NULL;

const wchar_t* CONFIG_FILENAME = L"tools_config.tsv";

// ---------- Helpers ----------
std::wstring GetFileName(const std::wstring& path) {
    size_t lastSlash = path.find_last_of(L"\\/");
    if (lastSlash == std::wstring::npos) return path;
    return path.substr(lastSlash + 1);
}

std::wstring GetFileNameWithoutExt(const std::wstring& path) {
    std::wstring filename = GetFileName(path);
    size_t lastDot = filename.find_last_of(L'.');
    if (lastDot == std::wstring::npos) return filename;
    return filename.substr(0, lastDot);
}

std::wstring Trim(const std::wstring& str) {
    size_t first = str.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos) return L"";
    size_t last = str.find_last_not_of(L" \t\r\n");
    return str.substr(first, (last - first + 1));
}

std::vector<std::wstring> Split(const std::wstring& str, wchar_t delim) {
    std::vector<std::wstring> tokens;
    std::wstring token;
    std::wstringstream ss(str);
    while (std::getline(ss, token, delim)) {
        tokens.push_back(token);
    }
    return tokens;
}

std::wstring GenerateId() {
    std::wstring id = L"";
    const wchar_t chars[] = L"0123456789abcdefghijklmnopqrstuvwxyz";
    for (int i = 0; i < 8; ++i) {
        id += chars[rand() % (sizeof(chars) / sizeof(wchar_t) - 1)];
    }
    return id;
}

std::wstring GetExistingDir(const std::wstring& path) {
    wchar_t szPath[MAX_PATH];
    wcscpy_s(szPath, path.c_str());
    
    while (wcslen(szPath) > 0) {
        if (PathFileExists(szPath)) {
            if (PathIsDirectory(szPath)) {
                return std::wstring(szPath);
            } else {
                PathRemoveFileSpec(szPath);
                return std::wstring(szPath);
            }
        }
        if (!PathRemoveFileSpec(szPath)) {
            break;
        }
    }
    return L"C:\\";
}

std::wstring GetRelativeTimeStr(long long timestamp) {
    if (timestamp <= 0) return L"Never";
    time_t now = time(NULL);
    double diff = difftime(now, (time_t)timestamp);
    if (diff < 60) return L"Just now";
    int mins = (int)(diff / 60);
    if (mins < 60) return std::to_wstring(mins) + L"m ago";
    int hours = mins / 60;
    if (hours < 24) return std::to_wstring(hours) + L"h ago";
    int days = hours / 24;
    return std::to_wstring(days) + L"d ago";
}

std::wstring ResolveShortcut(const std::wstring& shortcutPath) {
    // If it doesn't end in .lnk, return it as-is
    if (shortcutPath.size() < 4 || shortcutPath.compare(shortcutPath.size() - 4, 4, L".lnk") != 0) {
        return shortcutPath;
    }
    
    IShellLink* psl = NULL;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLink, (LPVOID*)&psl);
    if (SUCCEEDED(hr)) {
        IPersistFile* ppf = NULL;
        hr = psl->QueryInterface(IID_IPersistFile, (void**)&ppf);
        if (SUCCEEDED(hr)) {
            hr = ppf->Load(shortcutPath.c_str(), STGM_READ);
            if (SUCCEEDED(hr)) {
                hr = psl->Resolve(NULL, SLR_NO_UI | SLR_ANY_MATCH);
                if (SUCCEEDED(hr)) {
                    wchar_t targetPath[MAX_PATH];
                    WIN32_FIND_DATA wfd;
                    hr = psl->GetPath(targetPath, MAX_PATH, &wfd, SLGP_RAWPATH);
                    if (SUCCEEDED(hr) && wcslen(targetPath) > 0) {
                        ppf->Release();
                        psl->Release();
                        return std::wstring(targetPath);
                    }
                }
            }
            ppf->Release();
        }
        psl->Release();
    }
    return shortcutPath;
}

std::vector<ToolEntry> GetRecentApps() {
    std::vector<ToolEntry> recent;
    for (const auto& tool : g_tools) {
        if (tool.lastOpened > 0 && tool.icon == L"app") {
            recent.push_back(tool);
        }
    }
    std::sort(recent.begin(), recent.end(), [](const ToolEntry& a, const ToolEntry& b) {
        return a.lastOpened > b.lastOpened;
    });
    if (recent.size() > 4) {
        recent.resize(4);
    }
    return recent;
}

std::vector<ToolEntry> GetRecentFolders() {
    std::vector<ToolEntry> recent;
    for (const auto& tool : g_tools) {
        if (tool.lastOpened > 0 && tool.icon == L"folder") {
            recent.push_back(tool);
        }
    }
    std::sort(recent.begin(), recent.end(), [](const ToolEntry& a, const ToolEntry& b) {
        return a.lastOpened > b.lastOpened;
    });
    if (recent.size() > 4) {
        recent.resize(4);
    }
    return recent;
}

// ---------- Persistence ----------
void LoadFromConfig() {
    g_tools.clear();
    std::wifstream file(CONFIG_FILENAME);
    if (!file.is_open()) return;
    
    // Support UTF-8 encoding
    file.imbue(std::locale(""));
    
    std::wstring line;
    // Header check or first settings line
    if (std::getline(file, line)) {
        line = Trim(line);
        if (line.rfind(L"SETTINGS:", 0) == 0) {
            std::vector<std::wstring> parts = Split(line.substr(9), L'|');
            if (parts.size() >= 4) {
                g_themeSetting = parts[0];
                currentTheme = (g_themeSetting == L"light") ? &lightTheme : &darkTheme;
                g_isGridView = (parts[1] == L"grid");
                g_sortMode = parts[2];
                g_sortDirection = parts[3];
            }
        } else if (line.rfind(L"THEME:", 0) == 0) {
            g_themeSetting = line.substr(6);
            currentTheme = (g_themeSetting == L"light") ? &lightTheme : &darkTheme;
        } else {
            // Re-parse first line if it's actually data
            file.seekg(0);
        }
    }
    
    while (std::getline(file, line)) {
        line = Trim(line);
        if (line.empty()) continue;
        
        std::vector<std::wstring> fields = Split(line, L'\t');
        if (fields.size() < 8) continue;
        
        ToolEntry tool;
        tool.id = fields[0];
        tool.name = fields[1];
        tool.path = fields[2];
        tool.icon = fields[3];
        try {
            tool.dateAdded = std::stoll(fields[4]);
            tool.lastOpened = std::stoll(fields[5]);
            tool.openCount = std::stoi(fields[6]);
            tool.customOrder = std::stoi(fields[7]);
        } catch (...) {
            continue;
        }
        g_tools.push_back(tool);
    }
    file.close();
    
    // Sort initially by custom order
    std::sort(g_tools.begin(), g_tools.end(), [](const ToolEntry& a, const ToolEntry& b) {
        return a.customOrder < b.customOrder;
    });
}

void SaveToConfig() {
    std::wofstream file(CONFIG_FILENAME);
    if (!file.is_open()) return;
    
    file.imbue(std::locale(""));
    file << L"SETTINGS:" << g_themeSetting << L"|"
         << (g_isGridView ? L"grid" : L"list") << L"|"
         << g_sortMode << L"|"
         << g_sortDirection << L"\n";
    
    for (const auto& tool : g_tools) {
        file << tool.id << L'\t'
             << tool.name << L'\t'
             << tool.path << L'\t'
             << tool.icon << L'\t'
             << tool.dateAdded << L'\t'
             << tool.lastOpened << L'\t'
             << tool.openCount << L'\t'
             << tool.customOrder << L'\n';
    }
    file.close();
}

// ---------- Command Execution ----------
void LaunchTool(const std::wstring& path) {
    ShellExecute(NULL, L"open", path.c_str(), NULL, NULL, SW_SHOWNORMAL);
}

void OpenFolder(const std::wstring& path) {
    std::wstring dir = GetExistingDir(path);
    // Explicitly launch normal windows explorer to bypass any custom registered shell folder handlers/wrappers
    std::wstring args = L"\"" + dir + L"\"";
    ShellExecute(NULL, L"open", L"explorer.exe", args.c_str(), NULL, SW_SHOWNORMAL);
}

void OpenInExplorer(const std::wstring& path) {
    std::wstring args = L"/select,\"" + path + L"\"";
    ShellExecute(NULL, L"open", L"explorer.exe", args.c_str(), NULL, SW_SHOWNORMAL);
}

void RunCmd(const std::wstring& path) {
    std::wstring dir = GetExistingDir(path);
    ShellExecute(NULL, L"open", L"cmd.exe", NULL, dir.c_str(), SW_SHOWNORMAL);
}

void RunPowershell(const std::wstring& path) {
    std::wstring dir = GetExistingDir(path);
    ShellExecute(NULL, L"open", L"powershell.exe", NULL, dir.c_str(), SW_SHOWNORMAL);
}

// ---------- UI Render Logic ----------
void DrawRoundedRect(HDC hdc, RECT rect, int radius, HBRUSH hbr, HPEN hpen) {
    HGDIOBJ oldBrush = SelectObject(hdc, hbr);
    HGDIOBJ oldPen = SelectObject(hdc, hpen);
    RoundRect(hdc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
}

void DrawCustomButton(HDC hdc, RECT rect, const std::wstring& text, bool isHovered, Theme* theme, HFONT font) {
    HBRUSH hbr = isHovered ? theme->hbrBgCardHover : theme->hbrBgCard;
    HPEN hpen = isHovered ? theme->hpenAccent : theme->hpenBorderSubtle;
    DrawRoundedRect(hdc, rect, 8, hbr, hpen);
    
    SetTextColor(hdc, isHovered ? theme->textPrimary : theme->textSecondary);
    SetBkMode(hdc, TRANSPARENT);
    HGDIOBJ oldFont = SelectObject(hdc, font);
    DrawText(hdc, text.c_str(), -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

void DrawShellIcon(HDC hdc, const std::wstring& path, int x, int y, int size) {
    SHFILEINFO sfi = {0};
    UINT flags = SHGFI_ICON | (size > 16 ? SHGFI_LARGEICON : SHGFI_SMALLICON);
    
    // If the path doesn't exist, retrieve a default icon based on attribute
    if (!PathFileExists(path.c_str())) {
        flags |= SHGFI_USEFILEATTRIBUTES;
    }
    
    DWORD_PTR hr = SHGetFileInfo(path.c_str(), 
                                 FILE_ATTRIBUTE_NORMAL, 
                                 &sfi, 
                                 sizeof(sfi), 
                                 flags);
    if (hr && sfi.hIcon) {
        DrawIconEx(hdc, x, y, sfi.hIcon, size, size, 0, NULL, DI_NORMAL);
        DestroyIcon(sfi.hIcon);
    } else {
        // Ultimate fallback: draw a simple box
        RECT rect = {x, y, x + size, y + size};
        FrameRect(hdc, &rect, currentTheme->hbrBgSecondary);
    }
}

inline std::wstring Tolower(const std::wstring& s) {
    std::wstring result = s;
    std::transform(result.begin(), result.end(), result.begin(), ::towlower);
    return result;
}

std::vector<ToolEntry> GetFilteredTools() {
    std::vector<ToolEntry> filtered;
    std::wstring query = g_searchQuery;
    std::transform(query.begin(), query.end(), query.begin(), ::towlower);
    
    for (const auto& tool : g_tools) {
        if (query.empty()) {
            filtered.push_back(tool);
        } else {
            std::wstring name = tool.name;
            std::wstring path = tool.path;
            std::transform(name.begin(), name.end(), name.begin(), ::towlower);
            std::transform(path.begin(), path.end(), path.begin(), ::towlower);
            
            if (name.find(query) != std::wstring::npos || path.find(query) != std::wstring::npos) {
                filtered.push_back(tool);
            }
        }
    }
    
    // Apply Sorting
    int dir = (g_sortDirection == L"asc") ? 1 : -1;
    if (g_sortMode == L"name") {
        std::sort(filtered.begin(), filtered.end(), [dir](const ToolEntry& a, const ToolEntry& b) {
            std::wstring nameA = Tolower(a.name);
            std::wstring nameB = Tolower(b.name);
            return dir * nameA.compare(nameB) < 0;
        });
    } else if (g_sortMode == L"dateAdded") {
        std::sort(filtered.begin(), filtered.end(), [dir](const ToolEntry& a, const ToolEntry& b) {
            return dir * (a.dateAdded - b.dateAdded) < 0;
        });
    } else if (g_sortMode == L"lastUsed") {
        std::sort(filtered.begin(), filtered.end(), [dir](const ToolEntry& a, const ToolEntry& b) {
            return dir * (a.lastOpened - b.lastOpened) < 0;
        });
    } else if (g_sortMode == L"frequency") {
        std::sort(filtered.begin(), filtered.end(), [dir](const ToolEntry& a, const ToolEntry& b) {
            return dir * (a.openCount - b.openCount) < 0;
        });
    } else { // "custom" or default
        std::sort(filtered.begin(), filtered.end(), [](const ToolEntry& a, const ToolEntry& b) {
            return a.customOrder < b.customOrder;
        });
    }
    
    return filtered;
}

RECT GetRecentColumnRect(HWND hWnd) {
    RECT clientRect;
    GetClientRect(hWnd, &clientRect);
    clientRect.top += 70; // Offset for header/toolbar
    clientRect.bottom -= 30; // Offset for status bar
    clientRect.left = clientRect.right - 260; // Right 260px
    return clientRect;
}

RECT GetMainContentRect(HWND hWnd) {
    RECT clientRect;
    GetClientRect(hWnd, &clientRect);
    clientRect.top += 70; // Offset for header/toolbar
    clientRect.bottom -= 30; // Offset for status bar
    clientRect.right -= 260; // Exclude the right 260px
    return clientRect;
}

RECT GetRecentItemRect(int section, int index, RECT columnRect, int numApps) {
    // section: 0 = App, 1 = Folder
    int itemHeight = 44;
    int margin = 6;
    int startY = columnRect.top + 32; // Skip "RECENT APPS" title
    
    if (section == 1) {
        // Positioned after the actual apps
        startY = columnRect.top + 32 + numApps * (itemHeight + margin) + 24 + 32; // Title + apps + spacer + folder title
    }
    
    RECT rect;
    rect.left = columnRect.left + 12;
    rect.right = columnRect.right - 12;
    rect.top = startY + index * (itemHeight + margin);
    rect.bottom = rect.top + itemHeight;
    return rect;
}

RECT GetCardRect(int index, RECT contentRect) {
    int colWidth = 240;
    int rowHeight = 160;
    int margin = 16;
    
    int width = contentRect.right - contentRect.left;
    int cols = (width - margin) / (colWidth + margin);
    if (cols < 1) cols = 1;
    
    int col = index % cols;
    int row = index / cols;
    
    RECT rect;
    rect.left = contentRect.left + margin + col * (colWidth + margin);
    rect.top = contentRect.top + margin + row * (rowHeight + margin) - g_scrollOffset;
    rect.right = rect.left + colWidth;
    rect.bottom = rect.top + rowHeight;
    return rect;
}

RECT GetRowRect(int index, RECT contentRect) {
    int rowHeight = 56;
    int margin = 10;
    
    RECT rect;
    rect.left = contentRect.left + 16;
    rect.top = contentRect.top + 16 + index * (rowHeight + margin) - g_scrollOffset;
    rect.right = contentRect.right - 16;
    rect.bottom = rect.top + rowHeight;
    return rect;
}

// Button layout inside a card
RECT GetCardButtonRect(RECT cardRect, int buttonIndex) {
    // 0=Folder, 1=CMD, 2=PS, 3=Delete, 4=RUN
    int btnWidth = 46;
    int btnHeight = 26;
    int spacing = 6;
    
    RECT rect;
    if (buttonIndex == 3) {
        // Delete button top right
        rect.right = cardRect.right - 8;
        rect.top = cardRect.top + 8;
        rect.left = rect.right - 24;
        rect.bottom = rect.top + 24;
    } else {
        // Action buttons at the bottom: 0, 1, 2, 4
        int idx = (buttonIndex == 4) ? 3 : buttonIndex;
        rect.left = cardRect.left + 12 + idx * (btnWidth + spacing);
        rect.top = cardRect.bottom - 36;
        rect.right = rect.left + btnWidth;
        rect.bottom = rect.top + btnHeight;
    }
    return rect;
}

// Button layout inside a row
RECT GetRowButtonRect(RECT rowRect, int buttonIndex) {
    // 0=Folder, 1=CMD, 2=PS, 3=Delete, 4=RUN
    int btnWidth = 60;
    int btnHeight = 28;
    int spacing = 8;
    
    RECT rect;
    if (buttonIndex == 3) {
        rect.right = rowRect.right - 12;
        rect.top = rowRect.top + (rowRect.bottom - rowRect.top - 24) / 2;
        rect.left = rect.right - 24;
        rect.bottom = rect.top + 24;
    } else {
        // Action buttons at the bottom: 0, 1, 2, 4
        int idx = (buttonIndex == 4) ? 3 : buttonIndex;
        rect.right = rowRect.right - 48 - (3 - idx) * (btnWidth + spacing);
        rect.top = rowRect.top + (rowRect.bottom - rowRect.top - btnHeight) / 2;
        rect.left = rect.right - btnWidth;
        rect.bottom = rect.top + btnHeight;
    }
    return rect;
}

// ---------- Main Window Proc ----------
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    static HFONT hFontTitle = NULL;
    static HFONT hFontRegular = NULL;
    static HFONT hFontMuted = NULL;
    static HFONT hFontSmall = NULL;
    static HWND hwndSearchEdit = NULL;
    
    switch (message) {
        case WM_CREATE: {
            srand((unsigned int)time(NULL));
            InitThemeBrushes(darkTheme);
            InitThemeBrushes(lightTheme);
            LoadFromConfig();
            
            // Fonts
            hFontTitle = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            hFontRegular = CreateFont(16, 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            hFontMuted = CreateFont(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            hFontSmall = CreateFont(12, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            
            // Search edit box
            hwndSearchEdit = CreateWindowEx(0, L"EDIT", L"", 
                                            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 
                                            180, 20, 240, 28, 
                                            hWnd, (HMENU)201, NULL, NULL);
            SendMessage(hwndSearchEdit, WM_SETFONT, (WPARAM)hFontRegular, TRUE);
            SendMessage(hwndSearchEdit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Search tools...");
            
            // Accept drag & drop files
            DragAcceptFiles(hWnd, TRUE);
            break;
        }
        
        case WM_SIZE: {
            // Relocate search box
            MoveWindow(hwndSearchEdit, 180, 20, 240, 28, TRUE);
            InvalidateRect(hWnd, NULL, TRUE);
            break;
        }
        
        case WM_COMMAND: {
            if (HIWORD(wParam) == EN_CHANGE && LOWORD(wParam) == 201) {
                wchar_t buf[256];
                GetWindowText(hwndSearchEdit, buf, 256);
                g_searchQuery = buf;
                g_scrollOffset = 0;
                InvalidateRect(hWnd, NULL, TRUE);
            }
            break;
        }
        
        case WM_CTLCOLOREDIT: {
            HDC hdcEdit = (HDC)wParam;
            HWND hwndEdit = (HWND)lParam;
            SetTextColor(hdcEdit, currentTheme->textPrimary);
            if (hwndEdit == hwndSearchEdit) {
                SetBkColor(hdcEdit, currentTheme->bgPrimary);
                return (INT_PTR)currentTheme->hbrBgPrimary;
            } else {
                SetBkColor(hdcEdit, currentTheme->bgSecondary);
                return (INT_PTR)currentTheme->hbrBgSecondary;
            }
        }
        
        case WM_CTLCOLORSTATIC: {
            HDC hdcStatic = (HDC)wParam;
            SetTextColor(hdcStatic, currentTheme->textSecondary);
            SetBkColor(hdcStatic, currentTheme->bgPrimary);
            return (INT_PTR)currentTheme->hbrBgPrimary;
        }
        
        case WM_DROPFILES: {
            HDROP hDrop = (HDROP)wParam;
            UINT count = DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0);
            
            bool added = false;
            for (UINT i = 0; i < count; ++i) {
                wchar_t filePath[MAX_PATH];
                DragQueryFile(hDrop, i, filePath, MAX_PATH);
                
                ToolEntry tool;
                tool.id = GenerateId();
                std::wstring resolvedPath = ResolveShortcut(filePath);
                tool.path = resolvedPath;
                tool.name = GetFileNameWithoutExt(filePath);
                tool.icon = PathIsDirectory(resolvedPath.c_str()) ? L"folder" : L"app";
                tool.dateAdded = GetTickCount64();
                tool.lastOpened = 0;
                tool.openCount = 0;
                tool.customOrder = (int)g_tools.size();
                
                g_tools.push_back(tool);
                added = true;
            }
            
            if (added) {
                SaveToConfig();
                InvalidateRect(hWnd, NULL, TRUE);
            }
            DragFinish(hDrop);
            break;
        }
        
        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            
            RECT contentRect = GetMainContentRect(hWnd);
            std::vector<ToolEntry> filtered = GetFilteredTools();
            
            int prevHoveredCard = g_hoveredCardIndex;
            int prevHoveredBtn = g_hoveredButtonIndex;
            int prevHoveredRecentSec = g_hoveredRecentSection;
            int prevHoveredRecentIdx = g_hoveredRecentIndex;
            
            g_hoveredCardIndex = -1;
            g_hoveredButtonIndex = -1;
            g_hoveredRecentSection = -1;
            g_hoveredRecentIndex = -1;
            
            // Modal prevents list hover interaction
            if (!g_isModalOpen) {
                if (PtInRect(&contentRect, {x, y})) {
                    for (size_t i = 0; i < filtered.size(); ++i) {
                        RECT itemRect = g_isGridView ? GetCardRect((int)i, contentRect) : GetRowRect((int)i, contentRect);
                        if (PtInRect(&itemRect, {x, y})) {
                            g_hoveredCardIndex = (int)i;
                            
                            // Check buttons hover inside card/row
                            for (int b = 0; b < 5; ++b) {
                                RECT btnRect = g_isGridView ? GetCardButtonRect(itemRect, b) : GetRowButtonRect(itemRect, b);
                                if (PtInRect(&btnRect, {x, y})) {
                                    g_hoveredButtonIndex = b;
                                    break;
                                }
                            }
                            break;
                        }
                    }
                } else {
                    RECT columnRect = GetRecentColumnRect(hWnd);
                    if (PtInRect(&columnRect, {x, y})) {
                        std::vector<ToolEntry> recentApps = GetRecentApps();
                        std::vector<ToolEntry> recentFolders = GetRecentFolders();
                        
                        // Check apps
                        for (size_t i = 0; i < recentApps.size(); ++i) {
                            RECT itemRect = GetRecentItemRect(0, (int)i, columnRect, (int)recentApps.size());
                            if (PtInRect(&itemRect, {x, y})) {
                                g_hoveredRecentSection = 0;
                                g_hoveredRecentIndex = (int)i;
                                break;
                            }
                        }
                        
                        // Check folders if not already hovering an app
                        if (g_hoveredRecentSection == -1) {
                            for (size_t i = 0; i < recentFolders.size(); ++i) {
                                RECT itemRect = GetRecentItemRect(1, (int)i, columnRect, (int)recentApps.size());
                                if (PtInRect(&itemRect, {x, y})) {
                                    g_hoveredRecentSection = 1;
                                    g_hoveredRecentIndex = (int)i;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            
            if (g_hoveredCardIndex != prevHoveredCard || g_hoveredButtonIndex != prevHoveredBtn || g_hoveredRecentSection != prevHoveredRecentSec || g_hoveredRecentIndex != prevHoveredRecentIdx) {
                // Redraw to apply hover styles
                InvalidateRect(hWnd, NULL, FALSE);
            }
            
            // Trigger redrawing of the header area to animate button hovers
            static bool wasInHeader = false;
            bool isInHeader = (y < 64);
            if (isInHeader || wasInHeader) {
                RECT headerRect = {0, 0, contentRect.right + 260, 64};
                InvalidateRect(hWnd, &headerRect, FALSE);
            }
            wasInHeader = isInHeader;
            break;
        }
        
        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            
            // Check click for recently used items
            if (!g_isModalOpen && g_hoveredRecentSection != -1 && g_hoveredRecentIndex != -1) {
                std::vector<ToolEntry> recent;
                if (g_hoveredRecentSection == 0) {
                    recent = GetRecentApps();
                } else {
                    recent = GetRecentFolders();
                }
                
                if (g_hoveredRecentIndex < (int)recent.size()) {
                    ToolEntry& selectedTool = recent[g_hoveredRecentIndex];
                    if (g_hoveredRecentSection == 1) {
                        OpenFolder(selectedTool.path);
                    } else {
                        LaunchTool(selectedTool.path);
                    }
                    
                    // Update stats
                    auto it = std::find_if(g_tools.begin(), g_tools.end(), [&](const ToolEntry& t) {
                        return t.id == selectedTool.id;
                    });
                    if (it != g_tools.end()) {
                        it->openCount++;
                        it->lastOpened = (long long)time(NULL);
                    }
                    SaveToConfig();
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                break;
            }
            
            // Modal dialog close button or dialog clicks
            if (g_isModalOpen) {
                RECT modalRect;
                RECT clientRect;
                GetClientRect(hWnd, &clientRect);
                modalRect.left = clientRect.right / 2 - 200;
                modalRect.top = clientRect.bottom / 2 - 140;
                modalRect.right = modalRect.left + 400;
                modalRect.bottom = modalRect.top + 280;
                
                // Clicking outside modal closes it
                if (!PtInRect(&modalRect, {x, y})) {
                    g_isModalOpen = false;
                    DestroyWindow(g_hwndNameEdit);
                    DestroyWindow(g_hwndPathEdit);
                    InvalidateRect(hWnd, NULL, TRUE);
                    break;
                }
                
                // Add modal button click
                RECT btnAdd = {modalRect.left + 40, modalRect.bottom - 46, modalRect.left + 180, modalRect.bottom - 16};
                RECT btnCancel = {modalRect.right - 180, modalRect.bottom - 46, modalRect.right - 40, modalRect.bottom - 16};
                
                if (PtInRect(&btnAdd, {x, y})) {
                    wchar_t nameBuf[256];
                    wchar_t pathBuf[MAX_PATH];
                    GetWindowText(g_hwndNameEdit, nameBuf, 256);
                    GetWindowText(g_hwndPathEdit, pathBuf, MAX_PATH);
                    
                    std::wstring name = Trim(nameBuf);
                    std::wstring path = Trim(pathBuf);
                    
                    if (!name.empty() && !path.empty()) {
                        std::wstring resolvedPath = ResolveShortcut(path);
                        ToolEntry tool;
                        tool.id = GenerateId();
                        tool.name = name;
                        tool.path = resolvedPath;
                        tool.icon = PathIsDirectory(resolvedPath.c_str()) ? L"folder" : L"app";
                        tool.dateAdded = GetTickCount64();
                        tool.lastOpened = 0;
                        tool.openCount = 0;
                        tool.customOrder = (int)g_tools.size();
                        
                        g_tools.push_back(tool);
                        SaveToConfig();
                        g_isModalOpen = false;
                        DestroyWindow(g_hwndNameEdit);
                        DestroyWindow(g_hwndPathEdit);
                        InvalidateRect(hWnd, NULL, TRUE);
                    } else {
                        MessageBox(hWnd, L"Name and Path cannot be empty!", L"Warning", MB_OK | MB_ICONWARNING);
                    }
                } else if (PtInRect(&btnCancel, {x, y})) {
                    g_isModalOpen = false;
                    DestroyWindow(g_hwndNameEdit);
                    DestroyWindow(g_hwndPathEdit);
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                
                // Browse buttons (File and Folder) repositioned to avoid overlap with path edit control
                RECT btnBrowseFile = {modalRect.left + 240, modalRect.top + 105, modalRect.left + 305, modalRect.top + 133};
                RECT btnBrowseFolder = {modalRect.left + 310, modalRect.top + 105, modalRect.left + 375, modalRect.top + 133};
                
                if (PtInRect(&btnBrowseFile, {x, y})) {
                    IFileOpenDialog *pDlg = NULL;
                    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, (void**)&pDlg);
                    if (SUCCEEDED(hr)) {
                        DWORD dwOptions;
                        hr = pDlg->GetOptions(&dwOptions);
                        if (SUCCEEDED(hr)) {
                            // FOS_NODEREFERENCELINKS allows returning the shortcut file itself rather than its target
                            pDlg->SetOptions(dwOptions | FOS_NODEREFERENCELINKS);
                        }
                        
                        COMDLG_FILTERSPEC fileTypes[] = {
                            { L"All Files (*.*)", L"*.*" },
                            { L"Applications (*.exe)", L"*.exe" },
                            { L"Shortcuts (*.lnk)", L"*.lnk" }
                        };
                        pDlg->SetFileTypes(3, fileTypes);
                        
                        hr = pDlg->Show(hWnd);
                        if (SUCCEEDED(hr)) {
                            IShellItem *pItem = NULL;
                            hr = pDlg->GetResult(&pItem);
                            if (SUCCEEDED(hr)) {
                                wchar_t *pszPath = NULL;
                                hr = pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath);
                                if (SUCCEEDED(hr)) {
                                    SetWindowText(g_hwndPathEdit, pszPath);
                                    wchar_t nameBuf[256] = {0};
                                    GetWindowText(g_hwndNameEdit, nameBuf, 256);
                                    std::wstring nameStr = Trim(nameBuf);
                                    if (nameStr.empty() || nameStr == L"Enter tool name...") {
                                        SetWindowText(g_hwndNameEdit, GetFileNameWithoutExt(pszPath).c_str());
                                    }
                                    CoTaskMemFree(pszPath);
                                }
                                pItem->Release();
                            }
                        }
                        pDlg->Release();
                    }
                } else if (PtInRect(&btnBrowseFolder, {x, y})) {
                    IFileOpenDialog *pDlg = NULL;
                    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, (void**)&pDlg);
                    if (SUCCEEDED(hr)) {
                        DWORD dwOptions;
                        hr = pDlg->GetOptions(&dwOptions);
                        if (SUCCEEDED(hr)) {
                            pDlg->SetOptions(dwOptions | FOS_PICKFOLDERS);
                        }
                        hr = pDlg->Show(hWnd);
                        if (SUCCEEDED(hr)) {
                            IShellItem *pItem = NULL;
                            hr = pDlg->GetResult(&pItem);
                            if (SUCCEEDED(hr)) {
                                wchar_t *pszPath = NULL;
                                hr = pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath);
                                if (SUCCEEDED(hr)) {
                                    SetWindowText(g_hwndPathEdit, pszPath);
                                    wchar_t nameBuf[256] = {0};
                                    GetWindowText(g_hwndNameEdit, nameBuf, 256);
                                    std::wstring nameStr = Trim(nameBuf);
                                    if (nameStr.empty() || nameStr == L"Enter tool name...") {
                                        SetWindowText(g_hwndNameEdit, GetFileName(pszPath).c_str());
                                    }
                                    CoTaskMemFree(pszPath);
                                }
                                pItem->Release();
                            }
                        }
                        pDlg->Release();
                    }
                }
                break;
            }
            
            // Header buttons click
            RECT clientRect;
            GetClientRect(hWnd, &clientRect);
            
            // If empty tools list, check click on center "+ Add Your First Tool" button
            if (g_tools.empty()) {
                RECT btnCenterAdd = {clientRect.right / 2 - 100, clientRect.bottom / 2 - 10, clientRect.right / 2 + 100, clientRect.bottom / 2 + 22};
                if (PtInRect(&btnCenterAdd, {x, y})) {
                    g_isModalOpen = true;
                    
                    RECT modalRect;
                    modalRect.left = clientRect.right / 2 - 200;
                    modalRect.top = clientRect.bottom / 2 - 140;
                    modalRect.right = modalRect.left + 400;
                    modalRect.bottom = modalRect.top + 280;
                    
                    g_hwndNameEdit = CreateWindowEx(0, L"EDIT", L"", 
                                                    WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 
                                                    modalRect.left + 30, modalRect.top + 50, 340, 26, 
                                                    hWnd, NULL, NULL, NULL);
                    SendMessage(g_hwndNameEdit, WM_SETFONT, (WPARAM)hFontRegular, TRUE);
                    SendMessage(g_hwndNameEdit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Enter tool name...");
                    
                    g_hwndPathEdit = CreateWindowEx(0, L"EDIT", L"", 
                                                    WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 
                                                    modalRect.left + 30, modalRect.top + 105, 200, 26, 
                                                    hWnd, NULL, NULL, NULL);
                    SendMessage(g_hwndPathEdit, WM_SETFONT, (WPARAM)hFontRegular, TRUE);
                    SendMessage(g_hwndPathEdit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Enter tool path (file or folder)...");
                    
                    InvalidateRect(hWnd, NULL, TRUE);
                    break;
                }
            }
            
            // Add Tool Button top right
            RECT btnAddRect = {clientRect.right - 120, 16, clientRect.right - 16, 48};
            if (PtInRect(&btnAddRect, {x, y})) {
                g_isModalOpen = true;
                
                RECT modalRect;
                modalRect.left = clientRect.right / 2 - 200;
                modalRect.top = clientRect.bottom / 2 - 140;
                modalRect.right = modalRect.left + 400;
                modalRect.bottom = modalRect.top + 280;
                
                g_hwndNameEdit = CreateWindowEx(0, L"EDIT", L"", 
                                                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 
                                                modalRect.left + 30, modalRect.top + 50, 340, 26, 
                                                hWnd, NULL, NULL, NULL);
                SendMessage(g_hwndNameEdit, WM_SETFONT, (WPARAM)hFontRegular, TRUE);
                SendMessage(g_hwndNameEdit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Enter tool name...");
                
                g_hwndPathEdit = CreateWindowEx(0, L"EDIT", L"", 
                                                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 
                                                modalRect.left + 30, modalRect.top + 105, 200, 26, 
                                                hWnd, NULL, NULL, NULL);
                SendMessage(g_hwndPathEdit, WM_SETFONT, (WPARAM)hFontRegular, TRUE);
                SendMessage(g_hwndPathEdit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Enter tool path (file or folder)...");
                
                InvalidateRect(hWnd, NULL, TRUE);
                break;
            }
            
            // View Layout Toggle
            RECT btnLayoutRect = {clientRect.right - 170, 16, clientRect.right - 130, 48};
            if (PtInRect(&btnLayoutRect, {x, y})) {
                g_isGridView = !g_isGridView;
                g_scrollOffset = 0;
                SaveToConfig();
                InvalidateRect(hWnd, NULL, TRUE);
                break;
            }
            
            // Theme Toggle
            RECT btnThemeRect = {clientRect.right - 215, 16, clientRect.right - 180, 48};
            if (PtInRect(&btnThemeRect, {x, y})) {
                g_themeSetting = (g_themeSetting == L"dark") ? L"light" : L"dark";
                currentTheme = (g_themeSetting == L"light") ? &lightTheme : &darkTheme;
                SaveToConfig();
                
                InvalidateRect(hwndSearchEdit, NULL, TRUE);
                if (g_isModalOpen) {
                    InvalidateRect(g_hwndNameEdit, NULL, TRUE);
                    InvalidateRect(g_hwndPathEdit, NULL, TRUE);
                }
                
                InvalidateRect(hWnd, NULL, TRUE);
                break;
            }
            
            // Sort Mode & Direction Dropdown Menu
            RECT btnSortModeRect = {clientRect.right - 370, 16, clientRect.right - 225, 48};
            if (PtInRect(&btnSortModeRect, {x, y})) {
                HMENU hMenu = CreatePopupMenu();
                AppendMenu(hMenu, g_sortMode == L"custom" ? MF_CHECKED : MF_UNCHECKED, 1, L"Custom Order");
                AppendMenu(hMenu, g_sortMode == L"name" ? MF_CHECKED : MF_UNCHECKED, 2, L"Name");
                AppendMenu(hMenu, g_sortMode == L"dateAdded" ? MF_CHECKED : MF_UNCHECKED, 3, L"Date Added");
                AppendMenu(hMenu, g_sortMode == L"lastUsed" ? MF_CHECKED : MF_UNCHECKED, 4, L"Last Used");
                AppendMenu(hMenu, g_sortMode == L"frequency" ? MF_CHECKED : MF_UNCHECKED, 5, L"Most Used (Frequency)");
                AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
                AppendMenu(hMenu, g_sortDirection == L"asc" ? MF_CHECKED : MF_UNCHECKED, 6, L"Ascending");
                AppendMenu(hMenu, g_sortDirection == L"desc" ? MF_CHECKED : MF_UNCHECKED, 7, L"Descending");
                
                POINT ptMenu = { btnSortModeRect.left, btnSortModeRect.bottom };
                ClientToScreen(hWnd, &ptMenu);
                
                int selection = TrackPopupMenu(hMenu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, 
                                               ptMenu.x, ptMenu.y, 0, hWnd, NULL);
                DestroyMenu(hMenu);
                
                if (selection > 0) {
                    if (selection == 1) g_sortMode = L"custom";
                    else if (selection == 2) g_sortMode = L"name";
                    else if (selection == 3) g_sortMode = L"dateAdded";
                    else if (selection == 4) g_sortMode = L"lastUsed";
                    else if (selection == 5) g_sortMode = L"frequency";
                    else if (selection == 6) g_sortDirection = L"asc";
                    else if (selection == 7) g_sortDirection = L"desc";
                    
                    SaveToConfig();
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                break;
            }
            
            // Tool Item Actions
            if (g_hoveredCardIndex != -1) {
                std::vector<ToolEntry> filtered = GetFilteredTools();
                ToolEntry& selectedTool = filtered[g_hoveredCardIndex];
                
                // Action Buttons
                if (g_hoveredButtonIndex == 0) {
                    OpenFolder(selectedTool.path);
                } else if (g_hoveredButtonIndex == 1) {
                    RunCmd(selectedTool.path);
                } else if (g_hoveredButtonIndex == 2) {
                    RunPowershell(selectedTool.path);
                } else if (g_hoveredButtonIndex == 4) {
                    LaunchTool(selectedTool.path);
                    auto it = std::find_if(g_tools.begin(), g_tools.end(), [&](const ToolEntry& t) {
                        return t.id == selectedTool.id;
                    });
                    if (it != g_tools.end()) {
                        it->openCount++;
                        it->lastOpened = (long long)time(NULL);
                    }
                    SaveToConfig();
                } else if (g_hoveredButtonIndex == 3) {
                    // Delete Tool with Confirmation Popup
                    std::wstring message = L"Are you sure you want to remove '" + selectedTool.name + L"'?";
                    if (MessageBox(hWnd, message.c_str(), L"Confirm Removal", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        auto it = std::find_if(g_tools.begin(), g_tools.end(), [&](const ToolEntry& t) {
                            return t.id == selectedTool.id;
                        });
                        if (it != g_tools.end()) {
                            g_tools.erase(it);
                            // Re-index customOrder
                            for (size_t i = 0; i < g_tools.size(); ++i) {
                                g_tools[i].customOrder = (int)i;
                            }
                            SaveToConfig();
                            g_hoveredCardIndex = -1;
                            g_hoveredButtonIndex = -1;
                            InvalidateRect(hWnd, NULL, TRUE);
                        }
                    }
                } else {
                    // Launch Tool on header/body click and update stats in global list
                    LaunchTool(selectedTool.path);
                    auto it = std::find_if(g_tools.begin(), g_tools.end(), [&](const ToolEntry& t) {
                        return t.id == selectedTool.id;
                    });
                    if (it != g_tools.end()) {
                        it->openCount++;
                        it->lastOpened = (long long)time(NULL);
                    }
                    SaveToConfig();
                }
            }
            break;
        }
        
        case WM_MOUSEWHEEL: {
            int zDelta = GET_WHEEL_DELTA_WPARAM(wParam);
            g_scrollOffset -= zDelta / 2;
            if (g_scrollOffset < 0) g_scrollOffset = 0;
            
            RECT contentRect = GetMainContentRect(hWnd);
            InvalidateRect(hWnd, &contentRect, FALSE);
            break;
        }
        
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            
            // Get window size
            RECT rect;
            GetClientRect(hWnd, &rect);
            int width = rect.right - rect.left;
            int height = rect.bottom - rect.top;
            
            // Double buffering to prevent flickering
            HDC hdcMem = CreateCompatibleDC(hdc);
            HBITMAP hbmMem = CreateCompatibleBitmap(hdc, width, height);
            HGDIOBJ hOldBm = SelectObject(hdcMem, hbmMem);
            
            // Draw Main Background
            FillRect(hdcMem, &rect, currentTheme->hbrBgPrimary);
            
            // Draw Header Area Background
            RECT headerRect = {0, 0, width, 64};
            FillRect(hdcMem, &headerRect, currentTheme->hbrBgSecondary);
            HGDIOBJ oldPen = SelectObject(hdcMem, currentTheme->hpenBorderSubtle);
            MoveToEx(hdcMem, 0, 64, NULL);
            LineTo(hdcMem, width, 64);
            
            // Draw Title Text
            SetTextColor(hdcMem, currentTheme->textPrimary);
            SetBkMode(hdcMem, TRANSPARENT);
            HGDIOBJ oldFont = SelectObject(hdcMem, hFontTitle);
            RECT titleTextRect = {16, 16, 170, 48};
            DrawText(hdcMem, L"TOOL MANAGER", -1, &titleTextRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            
            // Draw Search Box Border for contrast
            RECT rcSearchBorder = {179, 19, 421, 49};
            HGDIOBJ oldPenS = SelectObject(hdcMem, currentTheme->hpenBorderSubtle);
            HGDIOBJ oldBrushS = SelectObject(hdcMem, GetStockObject(NULL_BRUSH));
            Rectangle(hdcMem, rcSearchBorder.left, rcSearchBorder.top, rcSearchBorder.right, rcSearchBorder.bottom);
            SelectObject(hdcMem, oldPenS);
            SelectObject(hdcMem, oldBrushS);
            
            // Draw Header Buttons
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hWnd, &pt);
            
            // Draw View Mode Toggle Button
            RECT btnLayoutRect = {width - 170, 16, width - 130, 48};
            DrawCustomButton(hdcMem, btnLayoutRect, g_isGridView ? L"LIST" : L"GRID", PtInRect(&btnLayoutRect, pt), currentTheme, hFontSmall);
            
            // Draw Theme Toggle Button
            RECT btnThemeRect = {width - 215, 16, width - 180, 48};
            DrawCustomButton(hdcMem, btnThemeRect, g_themeSetting == L"dark" ? L"LIGHT" : L"DARK", PtInRect(&btnThemeRect, pt), currentTheme, hFontSmall);
            
            // Draw Sort Button
            std::wstring sortLabel = L"SORT: ";
            if (g_sortMode == L"name") sortLabel += L"NAME";
            else if (g_sortMode == L"dateAdded") sortLabel += L"ADDED";
            else if (g_sortMode == L"lastUsed") sortLabel += L"USED";
            else if (g_sortMode == L"frequency") sortLabel += L"FREQ";
            else sortLabel += L"CUSTOM";
            
            sortLabel += (g_sortDirection == L"asc") ? L"  \x25B2" : L"  \x25BC";
            
            RECT btnSortModeRect = {width - 370, 16, width - 225, 48};
            DrawCustomButton(hdcMem, btnSortModeRect, sortLabel.c_str(), PtInRect(&btnSortModeRect, pt), currentTheme, hFontSmall);
            
            // Draw Add Tool Button
            RECT btnAddRect = {width - 120, 16, width - 16, 48};
            DrawCustomButton(hdcMem, btnAddRect, L"+ Add Tool", PtInRect(&btnAddRect, pt), currentTheme, hFontSmall);
            
            // Draw Tool list
            RECT contentRect = GetMainContentRect(hWnd);
            std::vector<ToolEntry> filtered = GetFilteredTools();
            
            if (filtered.empty()) {
                if (g_tools.empty()) {
                    // Show "No tools yet" and big center button
                    SetTextColor(hdcMem, currentTheme->textSecondary);
                    SelectObject(hdcMem, hFontRegular);
                    RECT textRect = {width / 2 - 250, height / 2 - 60, width / 2 + 250, height / 2 - 20};
                    DrawText(hdcMem, L"No tools yet. Drag & drop files/folders or click below to get started!", -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    
                    RECT btnCenterAdd = {width / 2 - 100, height / 2 - 10, width / 2 + 100, height / 2 + 22};
                    POINT pt;
                    GetCursorPos(&pt);
                    ScreenToClient(hWnd, &pt);
                    DrawCustomButton(hdcMem, btnCenterAdd, L"+ Add Your First Tool", PtInRect(&btnCenterAdd, pt), currentTheme, hFontSmall);
                } else {
                    // Show "No tools found matching search"
                    SetTextColor(hdcMem, currentTheme->textMuted);
                    SelectObject(hdcMem, hFontRegular);
                    RECT emptyRect = contentRect;
                    DrawText(hdcMem, L"No tools found matching your search query.", -1, &emptyRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }
            } else {
                for (size_t i = 0; i < filtered.size(); ++i) {
                    RECT itemRect = g_isGridView ? GetCardRect((int)i, contentRect) : GetRowRect((int)i, contentRect);
                    
                    // Clip drawing outside client content area
                    if (itemRect.bottom < contentRect.top || itemRect.top > contentRect.bottom) continue;
                    
                    bool isHovered = (g_hoveredCardIndex == (int)i);
                    HBRUSH cardBrush = isHovered ? currentTheme->hbrBgCardHover : currentTheme->hbrBgCard;
                    HPEN cardPen = isHovered ? currentTheme->hpenAccent : currentTheme->hpenBorderSubtle;
                    
                    DrawRoundedRect(hdcMem, itemRect, 12, cardBrush, cardPen);
                    
                    if (g_isGridView) {
                        // Icon
                        DrawShellIcon(hdcMem, filtered[i].path, itemRect.left + 16, itemRect.top + 16, 32);
                        
                        // Delete Button (x)
                        RECT delRect = GetCardButtonRect(itemRect, 3);
                        SetTextColor(hdcMem, (isHovered && g_hoveredButtonIndex == 3) ? currentTheme->danger : currentTheme->textMuted);
                        SelectObject(hdcMem, hFontSmall);
                        DrawText(hdcMem, L"X", -1, &delRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                        
                        // Tool Name
                        SetTextColor(hdcMem, currentTheme->textPrimary);
                        SelectObject(hdcMem, hFontRegular);
                        RECT nameRect = {itemRect.left + 16, itemRect.top + 56, itemRect.right - 16, itemRect.top + 80};
                        DrawText(hdcMem, filtered[i].name.c_str(), -1, &nameRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                        
                        // Tool Path
                        SetTextColor(hdcMem, currentTheme->textMuted);
                        SelectObject(hdcMem, hFontMuted);
                        RECT pathRect = {itemRect.left + 16, itemRect.top + 80, itemRect.right - 16, itemRect.top + 105};
                        DrawText(hdcMem, filtered[i].path.c_str(), -1, &pathRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_PATH_ELLIPSIS);
                        
                        // Control buttons
                        RECT btnFolder = GetCardButtonRect(itemRect, 0);
                        RECT btnCMD = GetCardButtonRect(itemRect, 1);
                        RECT btnPS = GetCardButtonRect(itemRect, 2);
                        RECT btnRun = GetCardButtonRect(itemRect, 4);
                        
                        DrawCustomButton(hdcMem, btnFolder, L"DIR", (isHovered && g_hoveredButtonIndex == 0), currentTheme, hFontSmall);
                        DrawCustomButton(hdcMem, btnCMD, L"CMD", (isHovered && g_hoveredButtonIndex == 1), currentTheme, hFontSmall);
                        DrawCustomButton(hdcMem, btnPS, L"PS", (isHovered && g_hoveredButtonIndex == 2), currentTheme, hFontSmall);
                        DrawCustomButton(hdcMem, btnRun, L"RUN", (isHovered && g_hoveredButtonIndex == 4), currentTheme, hFontSmall);
                    } else {
                        // List View Row
                        DrawShellIcon(hdcMem, filtered[i].path, itemRect.left + 12, itemRect.top + 12, 32);
                        
                        // Name & Path stacked
                        SetTextColor(hdcMem, currentTheme->textPrimary);
                        SelectObject(hdcMem, hFontRegular);
                        RECT nameRect = {itemRect.left + 60, itemRect.top + 6, itemRect.right - 300, itemRect.top + 28};
                        DrawText(hdcMem, filtered[i].name.c_str(), -1, &nameRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                        
                        SetTextColor(hdcMem, currentTheme->textMuted);
                        SelectObject(hdcMem, hFontMuted);
                        RECT pathRect = {itemRect.left + 60, itemRect.top + 28, itemRect.right - 300, itemRect.top + 50};
                        DrawText(hdcMem, filtered[i].path.c_str(), -1, &pathRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_PATH_ELLIPSIS);
                        
                        // Action Buttons
                        RECT btnFolder = GetRowButtonRect(itemRect, 0);
                        RECT btnCMD = GetRowButtonRect(itemRect, 1);
                        RECT btnPS = GetRowButtonRect(itemRect, 2);
                        RECT btnRun = GetRowButtonRect(itemRect, 4);
                        RECT btnDel = GetRowButtonRect(itemRect, 3);
                        
                        DrawCustomButton(hdcMem, btnFolder, L"Explore", (isHovered && g_hoveredButtonIndex == 0), currentTheme, hFontSmall);
                        DrawCustomButton(hdcMem, btnCMD, L"CMD", (isHovered && g_hoveredButtonIndex == 1), currentTheme, hFontSmall);
                        DrawCustomButton(hdcMem, btnPS, L"PS", (isHovered && g_hoveredButtonIndex == 2), currentTheme, hFontSmall);
                        DrawCustomButton(hdcMem, btnRun, L"RUN", (isHovered && g_hoveredButtonIndex == 4), currentTheme, hFontSmall);
                        
                        SetTextColor(hdcMem, (isHovered && g_hoveredButtonIndex == 3) ? currentTheme->danger : currentTheme->textMuted);
                        SelectObject(hdcMem, hFontSmall);
                        DrawText(hdcMem, L"X", -1, &btnDel, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    }
                }
            }
            
            // Draw Recent Column Sidebar
            RECT columnRect = GetRecentColumnRect(hWnd);
            FillRect(hdcMem, &columnRect, currentTheme->hbrBgSecondary);
            
            // Draw Vertical Divider Line
            HGDIOBJ oldDivPen = SelectObject(hdcMem, currentTheme->hpenBorderSubtle);
            MoveToEx(hdcMem, columnRect.left, columnRect.top, NULL);
            LineTo(hdcMem, columnRect.left, columnRect.bottom);
            SelectObject(hdcMem, oldDivPen);
            
            std::vector<ToolEntry> recentApps = GetRecentApps();
            std::vector<ToolEntry> recentFolders = GetRecentFolders();
            
            // Draw RECENT APPS Header
            SetTextColor(hdcMem, currentTheme->textAccent);
            SelectObject(hdcMem, hFontSmall);
            RECT rcAppsTitle = {columnRect.left + 16, columnRect.top + 12, columnRect.right - 16, columnRect.top + 32};
            DrawText(hdcMem, L"RECENT APPS", -1, &rcAppsTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            
            // Draw Recent Apps
            if (recentApps.empty()) {
                RECT itemRect = GetRecentItemRect(0, 0, columnRect, 0);
                SetTextColor(hdcMem, currentTheme->textMuted);
                SelectObject(hdcMem, hFontMuted);
                DrawText(hdcMem, L"No recently used apps", -1, &itemRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else {
                for (size_t i = 0; i < recentApps.size(); ++i) {
                    RECT itemRect = GetRecentItemRect(0, (int)i, columnRect, (int)recentApps.size());
                    bool isHovered = (g_hoveredRecentSection == 0 && g_hoveredRecentIndex == (int)i);
                    
                    HBRUSH itemBrush = isHovered ? currentTheme->hbrBgCardHover : currentTheme->hbrBgCard;
                    HPEN itemPen = isHovered ? currentTheme->hpenAccent : currentTheme->hpenBorderSubtle;
                    DrawRoundedRect(hdcMem, itemRect, 8, itemBrush, itemPen);
                    
                    // Draw Icon
                    DrawShellIcon(hdcMem, recentApps[i].path, itemRect.left + 8, itemRect.top + 8, 28);
                    
                    // Draw Name
                    SetTextColor(hdcMem, currentTheme->textPrimary);
                    SelectObject(hdcMem, hFontRegular);
                    RECT nameRect = {itemRect.left + 44, itemRect.top + 4, itemRect.right - 8, itemRect.top + 24};
                    DrawText(hdcMem, recentApps[i].name.c_str(), -1, &nameRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    
                    // Draw Relative Time
                    SetTextColor(hdcMem, currentTheme->textMuted);
                    SelectObject(hdcMem, hFontMuted);
                    RECT timeRect = {itemRect.left + 44, itemRect.top + 24, itemRect.right - 8, itemRect.top + 40};
                    std::wstring timeStr = GetRelativeTimeStr(recentApps[i].lastOpened);
                    DrawText(hdcMem, timeStr.c_str(), -1, &timeRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                }
            }
            
            // Draw RECENT FOLDERS Header
            int folderTitleY = columnRect.top + 32 + (recentApps.empty() ? 1 : (int)recentApps.size()) * (44 + 6) + 24;
            SetTextColor(hdcMem, currentTheme->textAccent);
            SelectObject(hdcMem, hFontSmall);
            RECT rcFoldersTitle = {columnRect.left + 16, folderTitleY, columnRect.right - 16, folderTitleY + 20};
            DrawText(hdcMem, L"RECENT FOLDERS", -1, &rcFoldersTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            
            // Draw Recent Folders
            if (recentFolders.empty()) {
                RECT itemRect = GetRecentItemRect(1, 0, columnRect, recentApps.empty() ? 1 : (int)recentApps.size());
                SetTextColor(hdcMem, currentTheme->textMuted);
                SelectObject(hdcMem, hFontMuted);
                DrawText(hdcMem, L"No recently used folders", -1, &itemRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else {
                for (size_t i = 0; i < recentFolders.size(); ++i) {
                    RECT itemRect = GetRecentItemRect(1, (int)i, columnRect, recentApps.empty() ? 1 : (int)recentApps.size());
                    bool isHovered = (g_hoveredRecentSection == 1 && g_hoveredRecentIndex == (int)i);
                    
                    HBRUSH itemBrush = isHovered ? currentTheme->hbrBgCardHover : currentTheme->hbrBgCard;
                    HPEN itemPen = isHovered ? currentTheme->hpenAccent : currentTheme->hpenBorderSubtle;
                    DrawRoundedRect(hdcMem, itemRect, 8, itemBrush, itemPen);
                    
                    // Draw Icon
                    DrawShellIcon(hdcMem, recentFolders[i].path, itemRect.left + 8, itemRect.top + 8, 28);
                    
                    // Draw Name
                    SetTextColor(hdcMem, currentTheme->textPrimary);
                    SelectObject(hdcMem, hFontRegular);
                    RECT nameRect = {itemRect.left + 44, itemRect.top + 4, itemRect.right - 8, itemRect.top + 24};
                    DrawText(hdcMem, recentFolders[i].name.c_str(), -1, &nameRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    
                    // Draw Relative Time
                    SetTextColor(hdcMem, currentTheme->textMuted);
                    SelectObject(hdcMem, hFontMuted);
                    RECT timeRect = {itemRect.left + 44, itemRect.top + 24, itemRect.right - 8, itemRect.top + 40};
                    std::wstring timeStr = GetRelativeTimeStr(recentFolders[i].lastOpened);
                    DrawText(hdcMem, timeStr.c_str(), -1, &timeRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                }
            }
            
            // Draw Status Bar
            RECT statusRect = {0, height - 30, width, height};
            FillRect(hdcMem, &statusRect, currentTheme->hbrBgSecondary);
            MoveToEx(hdcMem, 0, height - 30, NULL);
            LineTo(hdcMem, width, height - 30);
            
            SetTextColor(hdcMem, currentTheme->textMuted);
            SelectObject(hdcMem, hFontMuted);
            RECT countRect = {16, height - 30, 200, height};
            std::wstring statusText = std::to_wstring(filtered.size()) + L" tools available";
            DrawText(hdcMem, statusText.c_str(), -1, &countRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            
            // Draw Modal Dialog Overlay if open
            if (g_isModalOpen) {
                // Dim background
                RECT overlayRect = {0, 0, width, height};
                HBRUSH hbrDim = CreateSolidBrush(g_themeSetting == L"dark" ? RGB(5, 5, 8) : RGB(200, 200, 205));
                FillRect(hdcMem, &overlayRect, hbrDim);
                DeleteObject(hbrDim);
                
                // Draw Modal Card
                RECT modalRect = {width / 2 - 200, height / 2 - 140, width / 2 + 200, height / 2 + 140};
                DrawRoundedRect(hdcMem, modalRect, 16, currentTheme->hbrBgPrimary, currentTheme->hpenBorderMedium);
                
                // Title
                SetTextColor(hdcMem, currentTheme->textPrimary);
                SelectObject(hdcMem, hFontTitle);
                RECT modalTitleRect = {modalRect.left + 30, modalRect.top + 16, modalRect.right - 30, modalRect.top + 46};
                DrawText(hdcMem, L"Add New Tool", -1, &modalTitleRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                
                // Labels
                SetTextColor(hdcMem, currentTheme->textSecondary);
                SelectObject(hdcMem, hFontSmall);
                
                RECT lblName = {modalRect.left + 30, modalRect.top + 32, modalRect.right - 30, modalRect.top + 48};
                DrawText(hdcMem, L"Tool Name:", -1, &lblName, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                
                RECT lblPath = {modalRect.left + 30, modalRect.top + 87, modalRect.right - 30, modalRect.top + 103};
                DrawText(hdcMem, L"Tool Path (executable or folder):", -1, &lblPath, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                
                // Draw borders around flat edit controls
                RECT rcNameBorder = {modalRect.left + 30, modalRect.top + 50, modalRect.left + 370, modalRect.top + 76};
                RECT rcPathBorder = {modalRect.left + 30, modalRect.top + 105, modalRect.left + 230, modalRect.top + 131};
                
                HGDIOBJ oldPenM = SelectObject(hdcMem, currentTheme->hpenBorderMedium);
                HGDIOBJ oldBrushM = SelectObject(hdcMem, GetStockObject(NULL_BRUSH));
                
                Rectangle(hdcMem, rcNameBorder.left - 1, rcNameBorder.top - 1, rcNameBorder.right + 1, rcNameBorder.bottom + 1);
                Rectangle(hdcMem, rcPathBorder.left - 1, rcPathBorder.top - 1, rcPathBorder.right + 1, rcPathBorder.bottom + 1);
                
                SelectObject(hdcMem, oldPenM);
                SelectObject(hdcMem, oldBrushM);
                
                // Save & Cancel buttons
                RECT btnAdd = {modalRect.left + 40, modalRect.bottom - 46, modalRect.left + 180, modalRect.bottom - 16};
                RECT btnCancel = {modalRect.right - 180, modalRect.bottom - 46, modalRect.right - 40, modalRect.bottom - 16};
                
                // Check mouse hover for modal buttons
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hWnd, &pt);
                
                DrawCustomButton(hdcMem, btnAdd, L"Save Tool", PtInRect(&btnAdd, pt), currentTheme, hFontSmall);
                DrawCustomButton(hdcMem, btnCancel, L"Cancel", PtInRect(&btnCancel, pt), currentTheme, hFontSmall);
                
                // Browse buttons (File and Folder) repositioned to avoid overlap with path edit control
                RECT btnBrowseFile = {modalRect.left + 240, modalRect.top + 105, modalRect.left + 305, modalRect.top + 133};
                RECT btnBrowseFolder = {modalRect.left + 310, modalRect.top + 105, modalRect.left + 375, modalRect.top + 133};
                
                DrawCustomButton(hdcMem, btnBrowseFile, L"File...", PtInRect(&btnBrowseFile, pt), currentTheme, hFontSmall);
                DrawCustomButton(hdcMem, btnBrowseFolder, L"Folder...", PtInRect(&btnBrowseFolder, pt), currentTheme, hFontSmall);
            }
            
            // Clean up drawing objects
            SelectObject(hdcMem, oldPen);
            SelectObject(hdcMem, oldFont);
            
            // Blit memory context to screen
            BitBlt(hdc, 0, 0, width, height, hdcMem, 0, 0, SRCCOPY);
            SelectObject(hdcMem, hOldBm);
            DeleteObject(hbmMem);
            DeleteDC(hdcMem);
            
            EndPaint(hWnd, &ps);
            break;
        }
        
        case WM_DESTROY: {
            if (hFontTitle) DeleteObject(hFontTitle);
            if (hFontRegular) DeleteObject(hFontRegular);
            if (hFontMuted) DeleteObject(hFontMuted);
            if (hFontSmall) DeleteObject(hFontSmall);
            
            // Clean up brushes
            DeleteObject(darkTheme.hbrBgPrimary);
            DeleteObject(darkTheme.hbrBgSecondary);
            DeleteObject(darkTheme.hbrBgCard);
            DeleteObject(darkTheme.hbrBgCardHover);
            DeleteObject(darkTheme.hpenBorderSubtle);
            DeleteObject(darkTheme.hpenBorderMedium);
            DeleteObject(darkTheme.hpenAccent);
            
            DeleteObject(lightTheme.hbrBgPrimary);
            DeleteObject(lightTheme.hbrBgSecondary);
            DeleteObject(lightTheme.hbrBgCard);
            DeleteObject(lightTheme.hbrBgCardHover);
            DeleteObject(lightTheme.hpenBorderSubtle);
            DeleteObject(lightTheme.hpenBorderMedium);
            DeleteObject(lightTheme.hpenAccent);
            
            PostQuitMessage(0);
            break;
        }
        
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// ---------- Application Entry Point ----------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Enable DPI awareness and Visual Styles (v6 Controls)
    InitCommonControls();
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    
    WNDCLASSEX wcex = {0};
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    wcex.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszClassName = L"ToolManagerWindowClass";
    
    if (!RegisterClassEx(&wcex)) {
        MessageBox(NULL, L"Call to RegisterClassEx failed!", L"Error", MB_OK);
        return 1;
    }
    
    HWND hWnd = CreateWindowEx(
        WS_EX_ACCEPTFILES,
        L"ToolManagerWindowClass",
        L"Tool Manager",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        960, 600,
        NULL,
        NULL,
        hInstance,
        NULL
    );
    
    if (!hWnd) {
        MessageBox(NULL, L"Call to CreateWindow failed!", L"Error", MB_OK);
        return 1;
    }
    
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    
    // Main message loop
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    CoUninitialize();
    return (int)msg.wParam;
}
