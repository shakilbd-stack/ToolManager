# Windows Tool Manager

![Tool Manager Cover](cover.png)

A lightweight, blazing-fast, native C++/Win32 application designed to catalog, organize, and launch developer tools, folders, executables, and connections (e.g. `.rdp` files) from a single unified dashboard.

Built entirely with pure C++ and the native Win32 API, Tool Manager runs as a single compiled executable with zero external runtime dependencies.

---

## Key Features

*   🚀 **Native Win32 Performance:** Ultra-low memory footprint (<10MB RAM) with fluid window rendering using double-buffered GDI graphics to prevent screen flickering.
*   📂 **Multi-Target Actions:** Every added tool card or row provides dedicated actions:
    *   **`DIR` / `Explore`:** Instantly open the tool's containing directory in Windows File Explorer.
    *   **`CMD`:** Spawn a command prompt instance pre-initialized in the tool's working directory.
    *   **`PS`:** Spawn a PowerShell instance pre-initialized in the tool's working directory.
    *   **`RUN`:** Launch the tool itself (executables, folders, `.rdp` connections, shell scripts, or documents).
*   🔗 **Smart Shortcut (.lnk) Integration:** Drag and drop `.lnk` files or browse for them directly. The manager uses native COM `IShellLink` interfaces to resolve the target paths (preserving folder/executable properties) while automatically populating appropriate custom names.
*   🕒 **Recently Used Sidebar:** A dynamic 260px right-hand sidebar categorized into **Recent Apps** and **Recent Folders** showing the most frequently and recently accessed items, accompanied by relative time labels (e.g., `Just now`, `5m ago`, `2d ago`).
*   📥 **Drag & Drop Import:** Drag folder or file shortcuts from the Desktop or File Explorer directly into the window to register them instantly.
*   🔍 **Instant Search & Sorting:** Real-time, case-insensitive filter as you type. Sort tools by Name, Date Added, Last Used, Launch Frequency, or Custom Order (via drag-and-drop).
*   🎨 **Premium Aesthetic & Themes:** Features curated Dark and Light mode themes with custom typography, smooth hover micro-animations, custom button styles, and shell-integrated icons.

---

## Project Structure

```
Cprogram_toolManager/
├── ToolManager.exe      # Compiled high-performance executable
├── app.ico              # Main application resource icon
├── compile.bat          # Build script utilizing MSVC compiler flags
├── main.cpp             # Central entry point, Win32 drawing, & event loop
├── manifest.xml         # Modern visual styles enablement manifest
├── resource.rc          # Resource script for embedding icons and manifests
├── resource.h           # Resource identifier headers
└── tools_config.tsv     # Local data store (TSV format) for tools and statistics
```

---

## Build Instructions

The application is compiled using the Microsoft Visual C++ (MSVC) toolset.

### Prerequisites
*   **Visual Studio** (Community, Professional, or Enterprise) with the **Desktop Development with C++** workload installed.

### Compiling from Command Line
1.  Open the **Developer Command Prompt for VS** (64-bit or 32-bit).
2.  Navigate to the `Cprogram_toolManager` directory:
    ```cmd
    cd "G:\dyad-apps\Tool Manager\Cprogram_toolManager"
    ```
3.  Run the compile script:
    ```cmd
    compile.bat
    ```
    This script handles resource compilation (`rc.exe`), file compiling, and links dependencies (`user32.lib`, `gdi32.lib`, `shell32.lib`, `ole32.lib`, `comctl32.lib`, `comdlg32.lib`, `shlwapi.lib`) into a optimized release binary.

---

## Configuration File Structure (`tools_config.tsv`)

Tool Manager maintains configuration values and usage history in a tab-separated values file (`tools_config.tsv`) at the executable's root. The file has a header line denoting layout preferences followed by registered tools:

```tsv
SETTINGS:dark|grid|name|asc
[id]	[name]	[path]	[icon_type]	[date_added]	[last_opened]	[open_count]	[custom_order]
```

### Fields:
1.  `id`: A unique 8-character alphanumeric string generated for each tool.
2.  `name`: Display name shown on cards and lists.
3.  `path`: Target path (executable, folder path, or file path).
4.  `icon_type`: Category identifier (`app` or `folder`).
5.  `date_added`: Unix timestamp of the registration date.
6.  `last_opened`: Unix timestamp of the last execution time.
7.  `open_count`: Accumulative integer of launch frequency.
8.  `custom_order`: Index used for custom drag-reordering layouts.
