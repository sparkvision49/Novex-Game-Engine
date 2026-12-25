
#define UNICODE
#define _UNICODE

#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>

#include <filesystem>
#include <vector>
#include <string>
#include <fstream>
#include <thread>
#include <atomic>
#include <algorithm>
#include <iostream>

namespace fs = std::filesystem;

// ==========================================
// CONFIG
// ==========================================

#define IDI_NOVEX 1

const wchar_t* APP_NAME = L"NOVEX ENGINE";

const fs::path BASE_DIR = fs::current_path();

const fs::path ENGINE_DIR = BASE_DIR / L"SVE";
const fs::path PROJECT_DIR = BASE_DIR / L"game" / L"NOVEX_Project";
const fs::path SOURCE_DIR = PROJECT_DIR / L"src";
const fs::path BUILD_DIR = PROJECT_DIR / L"build";

const fs::path RESOURCE_FILE = BASE_DIR / L"novex.rc";

const wchar_t* SDL3_PATH = L"C:/SDL3-install";

enum
{
    ID_IMPORT = 101,
    ID_REMOVE,
    ID_BUILD,
    ID_FILE_LIST,
    ID_OUTPUT
};

constexpr UINT WM_NOVEX_LOG = WM_APP + 1;
constexpr UINT WM_NOVEX_FINISHED = WM_APP + 2;

// ==========================================
// GLOBALS
// ==========================================

HWND fileList = nullptr;
HWND outputBox = nullptr;

HWND importButton = nullptr;
HWND removeButton = nullptr;
HWND buildButton = nullptr;

std::vector<fs::path> importedFiles;

std::atomic<bool> isBuilding = false;

// ==========================================
// LOG
// ==========================================

void Log(const std::wstring& message)
{
    if (!outputBox)
        return;

    int length = GetWindowTextLengthW(outputBox);

    SendMessageW(
        outputBox,
        EM_SETSEL,
        length,
        length
    );

    std::wstring line = message + L"\r\n";

    SendMessageW(
        outputBox,
        EM_REPLACESEL,
        FALSE,
        (LPARAM)line.c_str()
    );
}

void ThreadLog(HWND hwnd, const std::wstring& message)
{
    auto* text = new std::wstring(message);

    if (!PostMessageW(
        hwnd,
        WM_NOVEX_LOG,
        0,
        (LPARAM)text
    ))
    {
        delete text;
    }
}

// ==========================================
// PROJECT
// ==========================================

void InitializeProject()
{
    fs::create_directories(SOURCE_DIR);
    fs::create_directories(BUILD_DIR);
}

// Load files from an existing project

void LoadExistingProjectFiles()
{
    try
    {
        InitializeProject();

        for (const auto& entry : fs::directory_iterator(SOURCE_DIR))
        {
            if (!entry.is_regular_file())
                continue;

            fs::path file = entry.path();
            std::wstring ext = file.extension().wstring();

            if (ext != L".cpp" &&
                ext != L".h" &&
                ext != L".hpp")
                continue;

            importedFiles.push_back(file);

            SendMessageW(
                fileList,
                LB_ADDSTRING,
                0,
                (LPARAM)file.filename().c_str()
            );
        }
    }
    catch (...)
    {
        Log(L"Could not load existing project files.");
    }
}

// ==========================================
// IMPORT
// ==========================================

void ImportFiles(HWND hwnd)
{
    wchar_t buffer[32768] = {};

    OPENFILENAMEW dialog{};

    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = hwnd;

    dialog.lpstrFilter =
        L"C++ Files (*.cpp;*.h;*.hpp)\0*.cpp;*.h;*.hpp\0"
        L"All Files (*.*)\0*.*\0";

    dialog.lpstrFile = buffer;
    dialog.nMaxFile = 32768;

    dialog.Flags =
        OFN_EXPLORER |
        OFN_ALLOWMULTISELECT |
        OFN_FILEMUSTEXIST;

    if (!GetOpenFileNameW(&dialog))
        return;

    std::vector<fs::path> selected;

    wchar_t* current = buffer;

    fs::path directory = current;

    current += wcslen(current) + 1;

    if (*current == L'\0')
    {
        selected.push_back(directory);
    }
    else
    {
        while (*current)
        {
            selected.push_back(directory / current);
            current += wcslen(current) + 1;
        }
    }

    try
    {
        InitializeProject();

        for (const auto& source : selected)
        {
            if (!fs::is_regular_file(source))
                continue;

            bool exists = false;

            for (auto& file : importedFiles)
            {
                if (_wcsicmp(
                    file.filename().c_str(),
                    source.filename().c_str()
                ) == 0)
                {
                    file = source;
                    exists = true;

                    Log(
                        L"Source updated: " +
                        source.filename().wstring()
                    );

                    break;
                }
            }

            if (exists)
                continue;

            importedFiles.push_back(source);

            SendMessageW(
                fileList,
                LB_ADDSTRING,
                0,
                (LPARAM)source.filename().c_str()
            );

            Log(
                L"Imported: " +
                source.filename().wstring()
            );
        }
    }
    catch (...)
    {
        Log(L"Import failed.");
    }
}

// ==========================================
// REMOVE
// ==========================================

void RemoveFile()
{
    int index = (int)SendMessageW(
        fileList,
        LB_GETCURSEL,
        0,
        0
    );

    if (index == LB_ERR)
    {
        Log(L"Select a file first.");
        return;
    }

    try
    {
        fs::path source = importedFiles[index];

        fs::path destination =
            SOURCE_DIR / source.filename();

        if (fs::exists(destination))
            fs::remove(destination);

        Log(
            L"Removed: " +
            source.filename().wstring()
        );

        importedFiles.erase(
            importedFiles.begin() + index
        );

        SendMessageW(
            fileList,
            LB_DELETESTRING,
            index,
            0
        );
    }
    catch (...)
    {
        Log(L"Remove failed.");
    }
}

// ==========================================
// SYNC FILES
// ==========================================

bool SyncImportedFiles(HWND hwnd)
{
    try
    {
        InitializeProject();

        for (const auto& source : importedFiles)
        {
            if (!fs::is_regular_file(source))
            {
                ThreadLog(
                    hwnd,
                    L"Source file not found: " +
                    source.filename().wstring()
                );

                return false;
            }

            fs::path destination =
                SOURCE_DIR / source.filename();

            if (fs::exists(destination))
            {
                std::error_code ec;

                if (fs::equivalent(source, destination, ec)
                    && !ec)
                    continue;
            }

            fs::copy_file(
                source,
                destination,
                fs::copy_options::overwrite_existing
            );

            ThreadLog(
                hwnd,
                L"Synced: " +
                source.filename().wstring()
            );
        }

        return true;
    }
    catch (...)
    {
        ThreadLog(hwnd, L"File synchronization failed.");
        return false;
    }
}

// ==========================================
// CMAKE
// ==========================================


bool CreateCMakeLists()
{
    std::ofstream file(PROJECT_DIR / "CMakeLists.txt");

    if (!file)
        return false;

    auto ToCMakePath = [](const fs::path& path)
    {
        std::string result = fs::absolute(path).string();

        std::replace(
            result.begin(),
            result.end(),
            '\\',
            '/'
        );

        return result;
    };

    const std::string enginePath = ToCMakePath(ENGINE_DIR);
    const std::string resourcePath = ToCMakePath(RESOURCE_FILE);
    const std::string resourceDirectory = ToCMakePath(BASE_DIR);

    file << R"(cmake_minimum_required(VERSION 3.20)

project(NOVEX_Game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 CONFIG REQUIRED)

)";

    file << "set(NOVEX_ENGINE_DIR \"" << enginePath << "\")\n";
    file << "set(NOVEX_RESOURCE_DIR \"" << resourceDirectory << "\")\n\n";

    file << R"(file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    "${NOVEX_ENGINE_DIR}/*.cpp"
)

)";

    // Compile the Windows resource separately with windres.
    // The resource file is processed from BASE_DIR so "novex.ico"
    // can be resolved when the RC file uses a relative icon path.
    if (fs::exists(RESOURCE_FILE))
    {
        file << "set(NOVEX_RESOURCE \"" << resourcePath << "\")\n\n";

        file << R"(find_program(WINDRES_EXECUTABLE windres REQUIRED)

set(NOVEX_RESOURCE_OBJ
    "${CMAKE_CURRENT_BINARY_DIR}/novex_res.o"
)

add_custom_command(
    OUTPUT "${NOVEX_RESOURCE_OBJ}"

    COMMAND "${WINDRES_EXECUTABLE}"
        "${NOVEX_RESOURCE}"
        -O coff
        -o "${NOVEX_RESOURCE_OBJ}"

    DEPENDS "${NOVEX_RESOURCE}"

    WORKING_DIRECTORY "${NOVEX_RESOURCE_DIR}"

    VERBATIM
)

)";
    }

    file << R"(add_executable(NOVEX_Game
    ${GAME_SOURCES}
    ${ENGINE_SOURCES}
)

)";

    if (fs::exists(RESOURCE_FILE))
    {
        file << R"(target_sources(NOVEX_Game PRIVATE
    "${NOVEX_RESOURCE_OBJ}"
)

)";
    }

    file << R"(target_include_directories(NOVEX_Game PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${NOVEX_ENGINE_DIR}"
)

target_link_libraries(NOVEX_Game PRIVATE
    SDL3::SDL3-shared
    SDL3::Headers
)
)";

    file.close();
    return !file.fail();
}


// ==========================================
// PROCESS
// ==========================================

bool RunProcess(
    const std::wstring& command,
    const fs::path& workingDirectory,
    DWORD& exitCode
)
{
    SECURITY_ATTRIBUTES security{};

    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    HANDLE readPipe = nullptr;
    HANDLE writePipe = nullptr;

    if (!CreatePipe(
        &readPipe,
        &writePipe,
        &security,
        0
    ))
        return false;

    SetHandleInformation(
        readPipe,
        HANDLE_FLAG_INHERIT,
        0
    );

    STARTUPINFOW startup{};

    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = writePipe;
    startup.hStdError = writePipe;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION process{};

    std::vector<wchar_t> commandBuffer(
        command.begin(),
        command.end()
    );

    commandBuffer.push_back(L'\0');

    BOOL created = CreateProcessW(
        nullptr,
        commandBuffer.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        workingDirectory.c_str(),
        &startup,
        &process
    );

    CloseHandle(writePipe);

    if (!created)
    {
        CloseHandle(readPipe);
        return false;
    }

    char buffer[4096];
    DWORD bytesRead;

    while (ReadFile(
        readPipe,
        buffer,
        sizeof(buffer),
        &bytesRead,
        nullptr
    ) && bytesRead > 0)
    {
        int wideSize = MultiByteToWideChar(
            CP_UTF8,
            0,
            buffer,
            (int)bytesRead,
            nullptr,
            0
        );

        if (wideSize > 0)
        {
            std::wstring output(wideSize, L'\0');

            MultiByteToWideChar(
                CP_UTF8,
                0,
                buffer,
                (int)bytesRead,
                output.data(),
                wideSize
            );

            ThreadLog(
                GetParent(fileList),
                output
            );
        }
        else
        {
            std::wstring output;

            for (DWORD i = 0; i < bytesRead; ++i)
                output += (wchar_t)(unsigned char)buffer[i];

            ThreadLog(
                GetParent(fileList),
                output
            );
        }
    }

    WaitForSingleObject(
        process.hProcess,
        INFINITE
    );

    GetExitCodeProcess(
        process.hProcess,
        &exitCode
    );

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    CloseHandle(readPipe);

    return true;
}

// ==========================================
// BUILD & RUN
// ==========================================

void BuildAndRun(HWND hwnd)
{
    if (isBuilding.exchange(true))
        return;

    EnableWindow(importButton, FALSE);
    EnableWindow(removeButton, FALSE);
    EnableWindow(buildButton, FALSE);

    Log(L"Starting NOVEX build...");

    std::thread([hwnd]()
    {
        DWORD exitCode = 0;
        bool success = false;

        try
        {
            InitializeProject();

            ThreadLog(
                hwnd,
                L"Synchronizing source files..."
            );

            if (!SyncImportedFiles(hwnd))
                goto finished;

            if (!fs::exists(SOURCE_DIR / L"main.cpp"))
            {
                ThreadLog(
                    hwnd,
                    L"ERROR: main.cpp not found."
                );

                goto finished;
            }

            if (!fs::exists(ENGINE_DIR / L"Engine.h"))
            {
                ThreadLog(
                    hwnd,
                    L"ERROR: Engine.h not found."
                );

                goto finished;
            }

            ThreadLog(
                hwnd,
                L"Generating CMakeLists.txt..."
            );

            if (!CreateCMakeLists())
            {
                ThreadLog(
                    hwnd,
                    L"Could not create CMakeLists.txt."
                );

                goto finished;
            }

            // CONFIGURE

            ThreadLog(
                hwnd,
                L"Configuring project..."
            );

            {
                std::wstring configure =
                    L"cmake -S \"" +
                    fs::absolute(PROJECT_DIR).wstring() +
                    L"\" -B \"" +
                    fs::absolute(BUILD_DIR).wstring() +
                    L"\" -G \"MinGW Makefiles\" -DCMAKE_PREFIX_PATH=\"" +
                    SDL3_PATH +
                    L"\"";

                if (!RunProcess(
                    configure,
                    BASE_DIR,
                    exitCode
                ) || exitCode != 0)
                {
                    ThreadLog(
                        hwnd,
                        L"CMake configuration failed."
                    );

                    goto finished;
                }
            }

            // BUILD

            ThreadLog(
                hwnd,
                L"Compiling project..."
            );

            {
                std::wstring build =
                    L"cmake --build \"" +
                    fs::absolute(BUILD_DIR).wstring() +
                    L"\"";

                if (!RunProcess(
                    build,
                    BASE_DIR,
                    exitCode
                ) || exitCode != 0)
                {
                    ThreadLog(
                        hwnd,
                        L"Compilation failed."
                    );

                    goto finished;
                }
            }

            ThreadLog(
                hwnd,
                L"Build successful!"
            );

            // SDL DLL

            {
                fs::path exe =
                    BUILD_DIR / L"NOVEX_Game.exe";

                fs::path dll =
                    fs::path(SDL3_PATH) /
                    L"bin" /
                    L"SDL3.dll";

                if (fs::exists(dll))
                {
                    fs::copy_file(
                        dll,
                        BUILD_DIR / L"SDL3.dll",
                        fs::copy_options::overwrite_existing
                    );
                }

                // RUN GAME

                ThreadLog(
                    hwnd,
                    L"Launching game..."
                );

                SHELLEXECUTEINFOW info{};

                info.cbSize = sizeof(info);
                info.fMask = SEE_MASK_NOCLOSEPROCESS;
                info.lpVerb = L"open";
                info.lpFile = exe.c_str();
                info.lpDirectory = BUILD_DIR.c_str();
                info.nShow = SW_SHOWNORMAL;

                if (ShellExecuteExW(&info))
                {
                    CloseHandle(info.hProcess);

                    ThreadLog(
                        hwnd,
                        L"Game launched."
                    );

                    success = true;
                }
                else
                {
                    ThreadLog(
                        hwnd,
                        L"Could not launch game."
                    );
                }
            }
        }
        catch (...)
        {
            ThreadLog(
                hwnd,
                L"Unexpected build error."
            );
        }

    finished:

        PostMessageW(
            hwnd,
            WM_NOVEX_FINISHED,
            success ? 0 : 1,
            0
        );

    }).detach();
}

// ==========================================
// GUI
// ==========================================

void CreateGUI(HWND hwnd)
{
    HFONT font =
        (HFONT)GetStockObject(DEFAULT_GUI_FONT);

    auto setup = [&](HWND control)
    {
        SendMessageW(
            control,
            WM_SETFONT,
            (WPARAM)font,
            TRUE
        );
    };

    HWND title = CreateWindowW(
        L"STATIC",
        L"NOVEX ENGINE | Game Development",
        WS_VISIBLE | WS_CHILD,
        20, 15, 400, 30,
        hwnd, nullptr, nullptr, nullptr
    );

    setup(title);

    importButton = CreateWindowW(
        L"BUTTON",
        L"+ Import Files",
        WS_VISIBLE | WS_CHILD,
        20, 55, 125, 35,
        hwnd, (HMENU)ID_IMPORT, nullptr, nullptr
    );

    setup(importButton);

    removeButton = CreateWindowW(
        L"BUTTON",
        L"Remove File",
        WS_VISIBLE | WS_CHILD,
        155, 55, 125, 35,
        hwnd, (HMENU)ID_REMOVE, nullptr, nullptr
    );

    setup(removeButton);

    buildButton = CreateWindowW(
        L"BUTTON",
        L"Build & Run",
        WS_VISIBLE | WS_CHILD,
        290, 55, 125, 35,
        hwnd, (HMENU)ID_BUILD, nullptr, nullptr
    );

    setup(buildButton);

    fileList = CreateWindowW(
        L"LISTBOX",
        nullptr,
        WS_VISIBLE | WS_CHILD |
        WS_BORDER | WS_VSCROLL |
        LBS_NOTIFY,
        20, 110, 395, 260,
        hwnd, (HMENU)ID_FILE_LIST, nullptr, nullptr
    );

    setup(fileList);

    HWND outputTitle = CreateWindowW(
        L"STATIC",
        L"Build Output",
        WS_VISIBLE | WS_CHILD,
        20, 380, 200, 20,
        hwnd, nullptr, nullptr, nullptr
    );

    setup(outputTitle);

    outputBox = CreateWindowW(
        L"EDIT",
        nullptr,
        WS_VISIBLE | WS_CHILD |
        WS_BORDER |
        ES_MULTILINE |
        ES_READONLY |
        ES_AUTOVSCROLL |
        WS_VSCROLL,
        20, 405, 395, 125,
        hwnd, (HMENU)ID_OUTPUT, nullptr, nullptr
    );

    setup(outputBox);

    LoadExistingProjectFiles();
}

// ==========================================
// WINDOW
// ==========================================

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (message)
    {
        case WM_CREATE:
        {
            CreateGUI(hwnd);

            Log(L"Welcome to NOVEX ENGINE!");

            Log(
                L"Engine path: " +
                ENGINE_DIR.wstring()
            );

            Log(L"Project loaded.");

            return 0;
        }

        case WM_COMMAND:
        {
            switch (LOWORD(wParam))
            {
                case ID_IMPORT:
                    ImportFiles(hwnd);
                    return 0;

                case ID_REMOVE:
                    RemoveFile();
                    return 0;

                case ID_BUILD:
                    BuildAndRun(hwnd);
                    return 0;
            }

            break;
        }

        case WM_NOVEX_LOG:
        {
            auto* text = (std::wstring*)lParam;

            if (text)
            {
                Log(*text);
                delete text;
            }

            return 0;
        }

        case WM_NOVEX_FINISHED:
        {
            isBuilding = false;

            EnableWindow(importButton, TRUE);
            EnableWindow(removeButton, TRUE);
            EnableWindow(buildButton, TRUE);

            if (wParam == 0)
                Log(L"Build and launch completed.");
            else
                Log(L"Build process failed.");

            return 0;
        }

        case WM_DESTROY:
        {
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProcW(
        hwnd,
        message,
        wParam,
        lParam
    );
}

// ==========================================
// ENTRY
// ==========================================

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE,
    LPSTR,
    int show
)
{
    const wchar_t CLASS_NAME[] =
        L"NOVEX_MAIN_WINDOW";

    WNDCLASSEXW wc{};

    wc.cbSize = sizeof(WNDCLASSEXW);

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = CLASS_NAME;

    wc.hCursor = LoadCursorW(
        nullptr,
        IDC_ARROW
    );

    wc.hIcon = LoadIconW(
        instance,
        MAKEINTRESOURCEW(IDI_NOVEX)
    );

    wc.hIconSm = wc.hIcon;

    wc.hbrBackground =
        (HBRUSH)(COLOR_WINDOW + 1);

    if (!RegisterClassExW(&wc))
        return 1;

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        APP_NAME,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        455,
        590,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!hwnd)
        return 1;

    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG message{};

    while (GetMessageW(
        &message,
        nullptr,
        0,
        0
    ) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return 0;
}