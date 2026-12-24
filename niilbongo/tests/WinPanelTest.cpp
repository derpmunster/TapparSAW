// What NiilBongo's window opens beside itself on Windows: a message, the window to pick a file, the clipboard, Explorer, and a sound or a groove dragged out.
// MacPanelTest.mm does the same on a Mac. The window lives in a thread of its own, as in a host; the rest of the program is the person in front of it, and the
// program that a sound is dropped on. Under Wine two things are left out: its shell starts no drag, and it has no Explorer. Exit code = number of failed checks.
#include "../ui/DrumPanel.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
#include "../engine/KitSwitch.h"
#include <windows.h>
#include <exdisp.h>
#include <shldisp.h>
#include <shlobj.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>
#include <vector>
using namespace nb;
namespace fs = std::filesystem;

static int bad = 0;
static void check(bool c, const char* s) { std::printf("%s  %s\n", c ? "PASS" : "FAIL", s); std::fflush(stdout); if (!c) ++bad; }
static void pump(int ms) { const DWORD t = GetTickCount(); do { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } Sleep(5); } while (GetTickCount() - t < (DWORD)ms); }
static bool wait(int ms, const std::function<bool()>& till) { for (const DWORD t = GetTickCount(); GetTickCount() - t < (DWORD)ms; pump(20)) if (till()) return true; return till(); }
template <class T> struct Com { T* p = nullptr; ~Com() { if (p) p->Release(); } T* operator->() const { return p; } T** operator&() { return &p; } explicit operator bool() const { return p != nullptr; } };

// A window that takes files dropped on it, as a folder does. Windows drops what is dragged where the pointer is as soon as no button is held, so it is
// enough to put the pointer here and to start the drag with messages.
struct DropHere : IDropTarget {
    HWND window; int drops = 0; std::wstring file; std::string head; // what came, and how the file begins
    DropHere() { WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"NBDropHere"; c.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); RegisterClassW(&c);
        window = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, c.lpszClassName, L"drop here", WS_POPUP, 300, 300, 120, 120, nullptr, nullptr, c.hInstance, nullptr); RegisterDragDrop(window, this); }
    ~DropHere() { RevokeDragDrop(window); DestroyWindow(window); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r, void** p) override { if (r == IID_IUnknown || r == IID_IDropTarget) { *p = this; return S_OK; } *p = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; } ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject*, DWORD, POINTL, DWORD* e) override { *e = DROPEFFECT_COPY; return S_OK; }
    HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL, DWORD* e) override { *e = DROPEFFECT_COPY; return S_OK; } HRESULT STDMETHODCALLTYPE DragLeave() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE Drop(IDataObject* d, DWORD, POINTL, DWORD* e) override {
        FORMATETC f = {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL}; STGMEDIUM m = {}; ++drops; *e = DROPEFFECT_COPY;
        if (SUCCEEDED(d->GetData(&f, &m))) { wchar_t t[MAX_PATH] = L""; DragQueryFileW((HDROP)m.hGlobal, 0, t, MAX_PATH); file = t; ReleaseStgMedium(&m); if (FILE* in = _wfopen(t, L"rb")) { char h[5] = ""; std::fread(h, 1, 4, in); std::fclose(in); head = h; } }
        return S_OK; }
};

enum Setup { Nothing, ComOnly, Ole }; // how the program has set COM up on the window's thread: not at all, as NiilBongo's own app, or as FL Studio and others that take dropped files
struct Host : DrumHost { std::unique_ptr<Drums> d{new Drums}; Drums& drums() override { return *d; } void edit(int p, float n) override { d->set(p, n); } void stateChanged() override {} void resized(int, int) override {} };
struct Opened { // NiilBongo's window in a program's window
    Host h; HWND e = nullptr; DWORD id = 0; std::atomic<bool> up{false}, gone{false}; std::thread thread;
    explicit Opened(Setup how) { h.d->setSampleRate(48000); { std::lock_guard<std::mutex> g(h.d->edit); h.d->kit = factoryKit(0); }
        thread = std::thread([this, how] { if (how == ComOnly) CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); if (how == Ole) OleInitialize(nullptr);
            const HWND parent = CreateWindowExW(0, L"NBProgram", L"a program", WS_POPUP | WS_VISIBLE, 0, 0, DrumPanel::W, DrumPanel::H, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); id = GetCurrentThreadId();
            DrumPanel* p = DrumPanel::create(parent, h); e = (HWND)p->window(); up = true; for (MSG m; GetMessageW(&m, nullptr, 0, 0) > 0;) { TranslateMessage(&m); DispatchMessageW(&m); }
            p->destroy(); DestroyWindow(parent); if (how == Ole) OleUninitialize(); if (how == ComOnly) CoUninitialize(); gone = true; });
        wait(10000, [&] { return (bool)up; }); pump(300); }
    ~Opened() { PostThreadMessageW(id, WM_QUIT, 0, 0); wait(10000, [&] { return (bool)gone; }); thread.join(); }
    std::string kit() { std::lock_guard<std::mutex> g(h.d->edit); return h.d->kit.name; }
    void press(int x, int y) { PostMessageW(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y)); } void move(int x, int y) { PostMessageW(e, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x, y)); } void letGo(int x, int y) { PostMessageW(e, WM_LBUTTONUP, 0, MAKELPARAM(x, y)); }
    void click(int x, int y) { press(x, y); letGo(x, y); pump(60); }
    // The window that the thread has opened beside this one, once it is there: a message or the window to pick a file.
    HWND dialog(int ms) { HWND w = nullptr; wait(ms, [&] { EnumThreadWindows(id, [](HWND t, LPARAM p) -> BOOL { wchar_t c[16]; GetClassNameW(t, c, 16); if (lstrcmpW(c, L"#32770") || !IsWindowVisible(t)) return TRUE; *(HWND*)p = t; return FALSE; }, (LPARAM)&w); return w != nullptr; }); return w; }
    // Opens the menu at this place and picks the item with these words, as a person does with the arrow keys: down until it is the one that is lit.
    bool choose(int x, int y, const wchar_t* words) {
        press(x, y); HWND m = nullptr; const bool open = wait(5000, [&] { m = FindWindowW(L"#32768", nullptr); return m && IsWindowVisible(m); }); const HMENU menu = open ? (HMENU)SendMessageW(m, 0x01E1 /* MN_GETHMENU */, 0, 0) : nullptr; int want = -1;
        const int n = menu ? GetMenuItemCount(menu) : 0; for (int i = 0; i < n; ++i) { wchar_t t[100] = L""; GetMenuStringW(menu, i, t, 100, MF_BYPOSITION); if (!std::wcsncmp(t, words, std::wcslen(words))) want = i; }
        auto lit = [&] { for (int i = 0; i < n; ++i) if (const UINT s = GetMenuState(menu, i, MF_BYPOSITION); s != (UINT)-1 && s & MF_HILITE) return i; return -1; };
        for (int k = 0; want >= 0 && lit() != want && k < 3 * n; ++k) { const int was = lit(); PostMessageW(e, WM_KEYDOWN, VK_DOWN, 0); wait(500, [&] { return lit() != was; }); }
        const bool there = want >= 0 && lit() == want; PostMessageW(e, WM_KEYDOWN, there ? VK_RETURN : VK_ESCAPE, 0); wait(5000, [&] { return !FindWindowW(L"#32768", nullptr); }); letGo(x, y); pump(60); return there; }
    bool kitMenu(const wchar_t* words) { return choose(300, 32, words); }
};

// The windows of Explorer: the folder that each shows, and what is selected in it.
struct Shown { std::wstring folder; std::vector<std::wstring> selected; };
static std::vector<Shown> explorers(bool close = false) {
    std::vector<Shown> all; Com<IShellWindows> windows; long n = 0; if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&windows))) || FAILED(windows->get_Count(&n))) return all;
    auto text = [](FolderItem* f) { std::wstring t; BSTR b = nullptr; if (f && SUCCEEDED(f->get_Path(&b)) && b) t = b; SysFreeString(b); return t; }; auto number = [](long i) { VARIANT v; VariantInit(&v); v.vt = VT_I4; v.lVal = i; return v; };
    for (long i = n; i-- > 0;) { Com<IDispatch> one, page, list; Com<IWebBrowserApp> app; Com<IShellFolderViewDual> view; if (FAILED(windows->Item(number(i), &one)) || !one || FAILED(one->QueryInterface(IID_PPV_ARGS(&app)))) continue;
        if (SUCCEEDED(app->get_Document(&page)) && page && SUCCEEDED(page->QueryInterface(IID_PPV_ARGS(&view)))) { Shown f; Com<Folder> folder; Com<Folder2> known; Com<FolderItem> self; Com<FolderItems> items; long count = 0;
            if (SUCCEEDED(view->get_Folder(&folder)) && folder && SUCCEEDED(folder->QueryInterface(IID_PPV_ARGS(&known))) && SUCCEEDED(known->get_Self(&self))) f.folder = text(self.p);
            if (SUCCEEDED(view->SelectedItems(&items)) && items && SUCCEEDED(items->get_Count(&count))) for (long k = 0; k < count; ++k) { Com<FolderItem> it; if (SUCCEEDED(items->Item(number(k), &it))) f.selected.push_back(text(it.p)); }
            all.push_back(f); }
        if (close) app->Quit(); }
    return all;
}
static std::string plain(const std::wstring& w) { return fs::path(w).u8string(); }
static void tell(const char* what, const std::vector<Shown>& all) { std::printf("      %s:", what); for (const auto& f : all) { std::printf(" \"%s\"", plain(f.folder).c_str()); for (const auto& s : f.selected) std::printf(" with \"%s\" selected", plain(s).c_str()); } std::printf(all.empty() ? " no window of Explorer\n" : "\n"); std::fflush(stdout); }

int main() {
    std::thread([] { Sleep(240000); std::printf("FAIL  something still waits for somebody\n"); std::fflush(stdout); _exit(1); }).detach();
    const bool wine = GetProcAddress(GetModuleHandleW(L"ntdll"), "wine_get_version") != nullptr; std::error_code ec; OleInitialize(nullptr); panelModuleInit(GetModuleHandleW(nullptr)); platform::remember("Scale", 100);
    WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"NBProgram"; RegisterClassW(&c);
    const fs::path kits = fs::u8path(platform::documents()) / "NiilBongo" / "Kits", mine = kits / L"NB J\u00e4\u00e4 \u00e4\u00e4ni.niilbongo"; fs::create_directories(kits, ec); fs::remove(mine, ec);
    Kit own = factoryKit(3); own.kind = UserKit; std::snprintf(own.name, sizeof own.name, "NB J\xC3\xA4\xC3\xA4 \xC3\xA4\xC3\xA4ni"); own.pad[4].layer[0].tune *= 1.5f; // a kit of somebody's own, with letters that a file's name has to bring along
    {
        Opened w(Ole); check(w.e && IsWindow(w.e), "the window opens in a program's thread");
        const std::string before = platform::clipboardText(); platform::copyText("a letter"); bool there = w.kitMenu(L"Paste kit from text"); HWND m = w.dialog(5000); wchar_t t[300] = L""; if (m) { GetDlgItemTextW(m, 0xFFFF, t, 300); PostMessageW(m, WM_COMMAND, IDOK, 0); }
        const bool shut = m && wait(5000, [&] { return !IsWindow(m); }); if (!there || !shut) std::printf("      the item %d, a message %d, \"%s\"\n", there, m != nullptr, plain(t).c_str()); check(there && shut && std::wcsstr(t, L"does not hold a NiilBongo kit") && w.kit() == "House", "a message comes with its words, and its button closes it");
        { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->kit = own; } DWORD copies = GetClipboardSequenceNumber(); there = w.kitMenu(L"Copy kit as text"); const bool copied = wait(3000, [&] { return GetClipboardSequenceNumber() != copies; }) && platform::clipboardText().rfind("NIILBONGO:", 0) == 0; /* only looked at once it is there: a clipboard that somebody reads is closed to everybody else */ { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->kit = factoryKit(1); }
        there &= w.kitMenu(L"Paste kit from text"); const bool back = wait(3000, [&] { return w.kit() == own.name; }); if (!there || !copied || !back) std::printf("      the items %d, copied %d, now \"%s\"\n", there, copied, w.kit().c_str()); { std::lock_guard<std::mutex> g(w.h.d->edit); check(there && copied && back && !std::memcmp(w.h.d->kit.pad[4].layer, own.pad[4].layer, sizeof own.pad[4].layer), "a kit goes through the clipboard and back"); } platform::copyText(before);

        // Open a kit file...: Cancel, then a file typed in, in a folder and under a name with letters of two bytes
        const fs::path sent = fs::temp_directory_path(ec) / L"NB l\u00e4hetetty.niilbongo"; Kit gift = factoryKit(7); gift.kind = UserKit; std::snprintf(gift.name, sizeof gift.name, "NB L\xC3\xA4hja"); saveKitFile(sent.u8string(), gift);
        there = w.kitMenu(L"Open a kit file"); m = w.dialog(30000); if (m) { pump(500); PostMessageW(m, WM_COMMAND, IDCANCEL, 0); } check(there && m && wait(10000, [&] { return !IsWindow(m); }) && w.kit() == own.name, "the window to pick a file comes, and Cancel changes nothing");
        there = w.kitMenu(L"Open a kit file"); m = w.dialog(30000); HWND name = nullptr; if (m) { pump(500); EnumChildWindows(m, [](HWND k, LPARAM p) -> BOOL { wchar_t cl[16]; GetClassNameW(k, cl, 16); if (lstrcmpiW(cl, L"Edit")) return TRUE; for (HWND a = k; a; a = GetParent(a)) if (const int n = GetDlgCtrlID(a); n == 1148 || n == 1152) { *(HWND*)p = k; return FALSE; } return TRUE; }, (LPARAM)&name); }
        bool plays = false; for (int k = 0; name && k < 8 && !plays; ++k) { if (IsWindow(m)) { SendMessageW(name, WM_SETTEXT, 0, (LPARAM)sent.c_str()); pump(300); PostMessageW(m, WM_COMMAND, IDOK, (LPARAM)GetDlgItem(m, IDOK)); } plays = wait(2000, [&] { return w.kit() == gift.name; }); } if (!plays) { std::printf("      the item %d, a window %d, its box for a name %d, now \"%s\"\n", there, m != nullptr, name != nullptr, w.kit().c_str()); if (m && IsWindow(m)) PostMessageW(m, WM_COMMAND, IDCANCEL, 0); }
        check(plays, "and a kit picked there plays"); fs::remove(sent, ec);

        // Share this kit (shows its file), Open the kits folder
        { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->kit = own; } const bool shell = !wine && GetShellWindow(); if (!shell) std::printf("      no Explorer on this machine\n"); const size_t open = shell ? explorers().size() : 0;
        auto shows = [&](bool file) { return wait(20000, [&] { for (const auto& f : explorers()) { if (file) for (const auto& s : f.selected) { if (fs::equivalent(s, mine, ec)) return true; } if (!file && fs::equivalent(f.folder, kits, ec)) return true; } return false; }); };
        if (shell) { there = w.kitMenu(L"Share this kit"); const bool shown = shows(true); tell("Share this kit", explorers()); std::printf("      Share this kit shows its file in Explorer: %s\n", shown ? "yes" : "NO"); check(there && fs::exists(mine, ec) && explorers().size() > open, "Share this kit saves it, and Explorer opens"); explorers(true); pump(1000);
            const std::wstring a = L"/select,\"" + fs::path(mine).make_preferred().wstring() + L"\""; ShellExecuteW(nullptr, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOWNORMAL); const bool other = shows(true); tell("the same with backslashes only", explorers()); std::printf("      shows it: %s\n", other ? "yes" : "NO"); explorers(true); pump(1000);
            there = w.kitMenu(L"Open the kits folder"); check(there && shows(false), "Open the kits folder shows it in Explorer"); tell("Open the kits folder", explorers()); explorers(true); }
        else { there = wine ? true : w.kitMenu(L"Share this kit"); check(there, "Share this kit is in the menu"); }
        fs::remove(mine, ec);
    }
    // A pad's sound and the groove, dragged out of the window into another program
    if (wine) std::printf("      Wine's shell starts no drag: that part is for a real Windows\n");
    else for (const Setup how : {Ole, ComOnly, Nothing}) {
        static const char* const kHow[3] = {"in a program without COM", "in a program with COM alone, as NiilBongo's own app", "in a program that takes dropped files, as FL Studio"}; Opened w(how); DropHere here; ShowWindow(here.window, SW_SHOWNOACTIVATE); pump(200); bool fine[2];
        { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->setGroove(0); }
        for (int i = 0; i < 2; ++i) { const int y = i ? 620 : 124; here.drops = 0; here.file.clear(); here.head.clear(); RECT r; GetWindowRect(here.window, &r); SetCursorPos((r.left + r.right) / 2, (r.top + r.bottom) / 2); w.press(600, y); w.move(640, y + 8); wait(10000, [&] { return here.drops > 0; }); pump(300);
            fine[i] = here.drops == 1 && here.head == (i ? "MThd" : "RIFF"); std::printf("      dragged out %s: %d dropped, \"%s\", begins with \"%s\"\n", kHow[how], here.drops, plain(here.file).c_str(), here.head.c_str()); std::fflush(stdout); w.letGo(640, y + 8); pump(100); }
        if (how == Ole) { check(fine[0], "a pad is dragged out of the window as a sound"); check(fine[1], "and a groove as MIDI"); } }
    OleUninitialize(); std::printf("%d failed\n", bad); return bad;
}
