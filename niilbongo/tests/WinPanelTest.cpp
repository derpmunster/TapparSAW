// What NiilBongo's window opens beside itself on Windows: a message, the window to pick a file, the clipboard, Explorer, and a sound or a groove dragged out.
// MacPanelTest.mm does the same on a Mac. The window lives in a thread of its own, as in a host; the rest of the program is the person in front of it, and the
// program that a sound is dropped on. Under Wine two things are left out: its shell starts no drag, and it has no Explorer. Exit code = number of failed checks.
#include "../ui/DrumPanel.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
#include "../engine/KitSwitch.h"
#include <windows.h>
#include <algorithm>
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
// What a message says; its button is pressed, and it is gone. With OK alone that button has Cancel's number on Windows and its own under Wine, so it is asked.
static std::wstring answer(HWND m) { wchar_t t[300] = L""; if (!m) return t; GetDlgItemTextW(m, 0xFFFF, t, 300); if (const HWND b = FindWindowExW(m, nullptr, L"Button", nullptr)) PostMessageW(m, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(b), BN_CLICKED), (LPARAM)b); return wait(5000, [&] { return !IsWindow(m); }) ? t : L"it stays open: " + std::wstring(t); }
template <class T> struct Com { T* p = nullptr; ~Com() { if (p) p->Release(); } T* operator->() const { return p; } T** operator&() { return &p; } explicit operator bool() const { return p != nullptr; } };

// A hand on the mouse: Windows itself moves what is dragged, and asks the real button and the real pointer.
static bool mouse(DWORD what, int x = 0, int y = 0) { INPUT i = {}; i.type = INPUT_MOUSE; i.mi.dwFlags = what; if (what & MOUSEEVENTF_MOVE) { i.mi.dwFlags |= MOUSEEVENTF_ABSOLUTE; i.mi.dx = (LONG)((x + .5) * 65536 / GetSystemMetrics(SM_CXSCREEN)); i.mi.dy = (LONG)((y + .5) * 65536 / GetSystemMetrics(SM_CYSCREEN)); } const bool sent = SendInput(1, &i, sizeof i) == 1; pump(60); return sent; }

// A window that takes files dropped on it, as a folder does.
struct DropHere : IDropTarget {
    HWND window; int drops = 0, overs = 0; std::wstring file; std::string head; // what came, and how the file begins
    DropHere() { WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"NBDropHere"; c.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); RegisterClassW(&c);
        window = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, c.lpszClassName, L"drop here", WS_POPUP, 700, 300, 120, 120, nullptr, nullptr, c.hInstance, nullptr); RegisterDragDrop(window, this); }
    ~DropHere() { RevokeDragDrop(window); DestroyWindow(window); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r, void** p) override { if (r == IID_IUnknown || r == IID_IDropTarget) { *p = this; return S_OK; } *p = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; } ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject*, DWORD, POINTL, DWORD* e) override { *e = DROPEFFECT_COPY; return S_OK; }
    HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL, DWORD* e) override { ++overs; *e = DROPEFFECT_COPY; return S_OK; } HRESULT STDMETHODCALLTYPE DragLeave() override { return S_OK; }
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
    ~Opened() { PostThreadMessageW(id, WM_QUIT, 0, 0); if (!wait(10000, [&] { return (bool)gone; })) { check(false, "the window goes when its program ends"); std::printf("%d failed\n", bad); std::fflush(stdout); _exit(1); } thread.join(); }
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
        const std::string before = platform::clipboardText(); platform::copyText("a letter"); bool there = w.kitMenu(L"Paste kit from text"); std::wstring says = answer(w.dialog(5000));
        if (!there || says.rfind(L"The clipboard does not hold a NiilBongo kit", 0)) std::printf("      the item %d, \"%s\"\n", there, plain(says).c_str()); check(there && !says.rfind(L"The clipboard does not hold a NiilBongo kit", 0) && w.kit() == "House", "a message comes with its words, and its button closes it");
        // Copy kit as text, Paste kit from text. 1.0.14: also when another program has the clipboard open at that very moment, as Windows' own clipboard history after each copy: until then a copy was lost without a word, and a paste said that there was no kit
        const HWND other = CreateWindowExW(0, L"NBProgram", L"another program", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, c.hInstance, nullptr); auto busy = [&](const wchar_t* item) { if (!wait(2000, [&] { return OpenClipboard(other) != 0; })) return false; const bool chosen = w.kitMenu(item); pump(60); CloseClipboard(); return chosen; };
        for (const bool taken : {false, true}) { { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->kit = own; } platform::copyText("a letter"); pump(200); const DWORD was = GetClipboardSequenceNumber(); there = taken ? busy(L"Copy kit as text") : w.kitMenu(L"Copy kit as text");
            const bool copied = wait(3000, [&] { return GetClipboardSequenceNumber() != was; }) && platform::clipboardText().rfind("NIILBONGO:", 0) == 0; { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->kit = factoryKit(1); }
            there &= taken ? busy(L"Paste kit from text") : w.kitMenu(L"Paste kit from text"); const bool back = wait(3000, [&] { return w.kit() == own.name; }); if (!there || !copied || !back) std::printf("      the items %d, copied %d, now \"%s\", \"%s\"\n", there, copied, w.kit().c_str(), plain(answer(w.dialog(100))).c_str());
            std::lock_guard<std::mutex> g(w.h.d->edit); check(there && copied && back && !std::memcmp(w.h.d->kit.pad[4].layer, own.pad[4].layer, sizeof own.pad[4].layer), taken ? "also while another program looks into the clipboard" : "a kit goes through the clipboard and back"); }
        const bool held = wait(2000, [&] { return OpenClipboard(other) != 0; }); there = w.kitMenu(L"Copy kit as text"); says = answer(w.dialog(5000)); CloseClipboard();
        check(held && there && !says.rfind(L"The clipboard is in use by another program", 0), "and a clipboard that stays in use is told of"); DestroyWindow(other); platform::copyText(before);

        // Open a kit file...: Cancel, then a file typed in, in a folder and under a name with letters of two bytes
        const fs::path sent = fs::temp_directory_path(ec) / L"NB l\u00e4hetetty.niilbongo"; Kit gift = factoryKit(7); gift.kind = UserKit; std::snprintf(gift.name, sizeof gift.name, "NB L\xC3\xA4hja"); saveKitFile(sent.u8string(), gift);
        { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->kit = own; } there = w.kitMenu(L"Open a kit file"); HWND m = w.dialog(30000); if (m) { pump(500); PostMessageW(m, WM_COMMAND, IDCANCEL, 0); } check(there && m && wait(10000, [&] { return !IsWindow(m); }) && w.kit() == own.name, "the window to pick a file comes, and Cancel changes nothing");
        there = w.kitMenu(L"Open a kit file"); m = w.dialog(30000); HWND name = nullptr; if (m) { pump(500); EnumChildWindows(m, [](HWND k, LPARAM p) -> BOOL { wchar_t cl[16]; GetClassNameW(k, cl, 16); if (lstrcmpiW(cl, L"Edit")) return TRUE; for (HWND a = k; a; a = GetParent(a)) if (const int n = GetDlgCtrlID(a); n == 1148 || n == 1152) { *(HWND*)p = k; return FALSE; } return TRUE; }, (LPARAM)&name); }
        bool plays = false; for (int k = 0; name && k < 8 && !plays; ++k) { if (IsWindow(m)) { SendMessageW(name, WM_SETTEXT, 0, (LPARAM)sent.c_str()); pump(300); PostMessageW(m, WM_COMMAND, IDOK, (LPARAM)GetDlgItem(m, IDOK)); } plays = wait(2000, [&] { return w.kit() == gift.name; }); } if (!plays) { std::printf("      the item %d, a window %d, its box for a name %d, now \"%s\"\n", there, m != nullptr, name != nullptr, w.kit().c_str()); if (m && IsWindow(m)) PostMessageW(m, WM_COMMAND, IDCANCEL, 0); }
        check(plays, "and a kit picked there plays"); fs::remove(sent, ec);

        // Share this kit (shows its file), Open the kits folder, Export every pad as a WAV file (shows its folder)
        { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->kit = own; } const bool shell = !wine && GetShellWindow(); if (!shell) std::printf("      no Explorer on this machine\n");
        auto shows = [&](const fs::path& folder, const fs::path& file) { const bool yes = wait(20000, [&] { for (const auto& f : explorers()) if (fs::equivalent(f.folder, folder, ec) && (file.empty() || std::any_of(f.selected.begin(), f.selected.end(), [&](const std::wstring& s) { return fs::equivalent(s, file, ec); }))) return true; return false; }); if (!yes) tell("Explorer", explorers()); explorers(true); pump(1000); return yes; };
        if (shell) { there = w.kitMenu(L"Share this kit"); check(shows(kits, mine) && there, "Share this kit saves it and shows its file in Explorer"); there = w.kitMenu(L"Open the kits folder"); check(shows(kits, {}) && there, "Open the kits folder shows it");
            const fs::path all = kits.parent_path() / "Exports" / mine.stem(); fs::remove_all(all, ec); there = w.choose(1004, 32, L"Export every pad"); const bool shown = shows(all, {}); size_t files = 0, pads = 0; for (fs::directory_iterator it(all, ec), end; !ec && it != end; it.increment(ec)) files += it->path().extension() == ".wav" && it->file_size() > 44; for (const auto& p : own.pad) pads += p.layers() > 0;
            check(there && shown && files == pads, "Export every pad as a WAV file writes them all and shows their folder"); fs::remove_all(all, ec); }
        fs::remove(mine, ec);
        // FL Studio minimised, or a host that hides the windows of its plugins, while a song plays: nothing is drawn, and the window's clock goes on. A tick has to cost the same after a while as at first
        const HWND program = GetParent(w.e); ShowWindow(program, SW_HIDE); pump(100); LARGE_INTEGER hz, t0, t1; QueryPerformanceFrequency(&hz); auto ticks = [&](int n) { QueryPerformanceCounter(&t0); for (int i = 0; i < n; ++i) { w.h.d->hit[0] = 0xFFFF; SendMessageW(w.e, WM_TIMER, 1, 0); } QueryPerformanceCounter(&t1); return (t1.QuadPart - t0.QuadPart) * 1000. / hz.QuadPart / n; };
        ticks(20); const double early = ticks(20); ticks(400); const double late = ticks(20); ShowWindow(program, SW_SHOWNA); pump(100); std::printf("      a tick of the window's clock while nobody sees it: %.2f ms at first, %.2f ms later\n", early, late); check(late < 3 * early + .5, "a window that nobody sees doesn't slow its program down");
    }
    // A pad's sound and the groove, dragged out of the window into another program. The sound lies where the player finds it, and stays as it is when the pad is dragged once more with another sound: a song may only have noted its place
    if (wine) std::printf("      Wine's shell starts no drag: that part is for a real Windows\n");
    else for (const Setup how : {Ole, ComOnly, Nothing}) {
        static const char* const kHow[3] = {"in a program without COM", "in a program with COM alone, as NiilBongo's own app", "in a program that takes dropped files, as FL Studio"}; Opened w(how); SetWindowPos(GetParent(w.e), HWND_TOPMOST, -500, 0, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE); /* half of it beside the screen, so that it doesn't lie over the other window */ DropHere here; ShowWindow(here.window, SW_SHOWNOACTIVATE); pump(200);
        auto named = [](HWND h) { char c[64] = "nothing"; if (h) GetClassNameA(h, c, sizeof c); return std::string(c); };
        auto drag = [&](int y, bool out = true) { here.drops = here.overs = 0; here.file.clear(); here.head.clear(); RECT r; GetWindowRect(here.window, &r); const int x0 = 100, x1 = out ? (r.left + r.right) / 2 : 200, y1 = out ? (r.top + r.bottom) / 2 : 300; bool real = mouse(MOUSEEVENTF_MOVE, x0, y); const std::string from = named(WindowFromPoint({x0, y}));
            real &= mouse(MOUSEEVENTF_LEFTDOWN); for (int i = 1; i < 9; ++i) mouse(MOUSEEVENTF_MOVE, x0 + (x1 - x0) * i / 8, y + (y1 - y) * i / 8); mouse(MOUSEEVENTF_MOVE, x1 + 3, y1); GUITHREADINFO g = {sizeof g}; GetGUIThreadInfo(w.id, &g); const std::string held = named(g.hwndCapture), over = named(WindowFromPoint({x1 + 3, y1})); // the system's own window holds the mouse during a drag
            mouse(MOUSEEVENTF_LEFTUP); if (!out) return std::string(); wait(5000, [&] { return here.drops > 0; }); pump(300); std::printf("      dragged out %s: %d dropped, \"%s\", begins with \"%s\"\n", kHow[how], here.drops, plain(here.file).c_str(), here.head.c_str());
            if (!here.drops) { POINT p; GetCursorPos(&p); std::printf("      the mouse moves: %d, from %s over %s, held by %s, seen there %d times, now at %ld, %ld\n", real, from.c_str(), over.c_str(), held.c_str(), here.overs, p.x, p.y); } std::fflush(stdout); return here.drops == 1 ? here.head : ""; };
        const fs::path own = fs::u8path(platform::documents()) / "NiilBongo" / "Dragged out"; const bool sound = drag(124) == "RIFF"; const fs::path first = here.file; const auto was = readFile(textOf(first), 1u << 26); { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->setGroove(0); } const bool groove = drag(620) == "MThd";
        if (how == Ole) { drag(124, false); const std::string said = plain(answer(w.dialog(2000))); check(said.empty(), "a drag that is let go over the window itself is no file to open"); if (!said.empty()) std::printf("      it said \"%s\"\n", said.c_str()); }
        if (how == Ole) { check(sound, "a pad is dragged out of the window as a sound"); check(groove, "and a groove as MIDI"); { std::lock_guard<std::mutex> g(w.h.d->edit); w.h.d->kit.pad[0].fx.tune = 5; } pump(300); const bool again = drag(124) == "RIFF"; const fs::path second = here.file;
            check(again && fs::equivalent(first.parent_path(), own, ec) && first != second && fs::equivalent(second.parent_path(), own, ec) && readFile(textOf(first), 1u << 26) == was, "a sound that was dragged out stays as it is when its pad is dragged once more"); fs::remove(second, ec); }
        else check(sound && groove, how == ComOnly ? "both also out of NiilBongo's own app" : "and out of a program that has set up nothing"); // until 1.0.14 nothing could be dragged out of either
        if (!first.empty()) fs::remove(first, ec); }
    OleUninitialize(); std::printf("%d failed\n", bad); return bad;
}
