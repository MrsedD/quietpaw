#define NOMINMAX
#include "audio.hpp"
#include "config.hpp"
#include <commctrl.h>
#include <memory>
#include <shellapi.h>
#include <windowsx.h>
constexpr auto cls = L"QuietPawNativeWindow";
constexpr auto title = personal ? L"QuietPaw 0.1.3P" : L"QuietPaw 0.1.3";
constexpr COLORREF black = RGB(13, 14, 17), dark = RGB(24, 26, 31),
                   blue = RGB(104, 209, 255), white = RGB(255, 255, 255);
HINSTANCE app;
HWND mainWin, modal, hover;
HFONT font, bold, smallFont;
HBRUSH bg, field;
NOTIFYICONDATAW tray{};
Audio audio;
bool active = false, ready = false, editing = false, testing = false;
float peak = 0, gain = 0;
int pixels = 0, row = -1;
S status;
UINT restartMsg;
int attempts = 0;
HWND child(int id) { return GetDlgItem(mainWin, id); }
void text(HWND w, const S &s) { SetWindowTextW(w, s.c_str()); }
S get(HWND w) {
  wchar_t b[256]{};
  GetWindowTextW(w, b, 256);
  return b;
}
void fill(HDC dc, RECT r, COLORREF color) {
  SetDCBrushColor(dc, color);
  FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}
void label(HDC dc, S s, int x, int y, int width, COLORREF color = white,
           UINT align = 0) {
  RECT r{x, y, x + width, y + 21};
  SetTextColor(dc, color);
  DrawTextW(dc, s.c_str(), -1, &r, DT_SINGLELINE | DT_NOPREFIX | align);
}
void message(S s) {
  status = s;
  if (mainWin)
    InvalidateRect(mainWin, nullptr, FALSE);
}
void save() {
  if (!cfg.store())
    message(L"Не удалось сохранить настройки");
}
void meter() {
  int n = int(
      nearbyint(368. * positionOf(cfg.after ? processed(peak, gain) : peak)));
  if (n != pixels) {
    pixels = n;
    RECT r{18, 152, 386, 161};
    InvalidateRect(mainWin, &r, FALSE);
  }
}
void slider(int n) {
  cfg.n = clamp(n, 1, 100);
  SendMessageW(child(4), TBM_SETPOS, TRUE, cfg.n);
  text(child(5), to_wstring(cfg.n) + L"%");
  save();
}
void endEdit(bool accept) {
  if (!editing)
    return;
  editing = false;
  if (accept)
    slider(number(get(child(6)), cfg.n));
  ShowWindow(child(6), SW_HIDE);
  ShowWindow(child(5), SW_SHOW);
}
void setActive(bool on);
void restore() {
  if (!audio.restore())
    message(L"Не удалось вернуть громкость");
}
void stop() {
  KillTimer(mainWin, 1);
  active = false;
  peak = gain = 0;
  meter();
  text(child(3), tr(L"Выкл."));
  message(L"Ограничитель выключен");
  restore();
}
void failed(HRESULT hr) {
  ready = false;
  stop();
  wchar_t b[32];
  swprintf(b, 32, L"%08lX", DWORD(hr));
  S msg = tr(L"Ошибка аудио 0x{0:X8}. Обнови список ↻");
  msg.replace(msg.find(L"{0:X8}"), 6, b);
  message(msg);
}
void tick() {
  try {
    if (!active || !ready || testing)
      return;
    peak = audio.peak(cfg.channel);
    gain = audio.lim.tick(audio, peak, threshold(cfg.n),
                          static_cast<long long>(GetTickCount64()));
    if (IsWindowVisible(mainWin))
      meter();
  } catch (HRESULT h) {
    failed(h);
  }
}
void clear(HWND w) { SendMessageW(w, CB_RESETCONTENT, 0, 0); }
void add(HWND w, const S &s) {
  SendMessageW(w, CB_ADDSTRING, 0, (LPARAM)s.c_str());
}
void selectRow(HWND w, int i) { SendMessageW(w, CB_SETCURSEL, WPARAM(i), 0); }
int selected(HWND w) { return int(SendMessageW(w, CB_GETCURSEL, 0, 0)); }
void choices() {
  HWND out = child(7), ch = child(8);
  clear(out);
  clear(ch);
  int idx = 0;
  for (auto &d : audio.choices) {
    add(out, d.first.empty() ? tr(L"Устройство по умолчанию") : d.second);
    if (d.first == cfg.id)
      idx = int(&d - audio.choices.data());
  }
  selectRow(out, idx);
  add(ch, tr(L"Все каналы · по наибольшему пику"));
  for (size_t i = 0; i < audio.levels.size(); ++i)
    add(ch, tr(L"Канал ") + to_wstring(i + 1));
  cfg.channel = clamp(cfg.channel, 0, int(audio.levels.size()));
  selectRow(ch, cfg.channel);
}
void reload() {
  try {
    if (testing) {
      audio.choices = {{L"", L""}};
      audio.levels.resize(2);
    } else {
      audio.list();
      if (none_of(audio.choices.begin(), audio.choices.end(),
                  [](auto &d) { return d.first == cfg.id; }))
        cfg.id.clear();
      audio.open(cfg.id);
    }
    ready = true;
    choices();
    message(active ? L"Ограничитель включён" : L"Ограничитель выключен");
  } catch (HRESULT hr) {
    failed(hr);
  }
}
void setActive(bool on) {
  if (!on) {
    stop();
    return;
  }
  if (!ready)
    reload();
  if (!ready)
    return;
  active = true;
  text(child(3), tr(L"Вкл."));
  message(L"Ограничитель включён");
  if (!testing && !SetTimer(mainWin, 1, 25, nullptr))
    stop();
}
void presets() {
  HWND w = child(9);
  clear(w);
  add(w, tr(L"Сохранить текущий пресет"));
  for (auto &[n, s] : cfg.saved)
    add(w, s + L"    " + to_wstring(n) + L"%");
  selectRow(w, -1);
  SendMessageW(w, CB_SETCUEBANNER, 0, (LPARAM)tr(L"Выбрать пресет").c_str());
}
void persist(vector<pair<int, S>> next) {
  cfg.saved.swap(next);
  if (!cfg.store(true)) {
    cfg.saved.swap(next);
    message(L"Не удалось сохранить пресет");
  }
  presets();
}
void apply(int i) {
  if (i == 0) {
    auto v = cfg.saved;
    S name;
    int k = 1;
    do {
      name = tr(L"Пресет ") + to_wstring(k++);
    } while (any_of(v.begin(), v.end(), [&](auto &p) {
      return !_wcsicmp(name.c_str(), p.second.c_str());
    }));
    v.emplace_back(cfg.n, name);
    persist(std::move(v));
  } else if (i > 0 && size_t(i) <= cfg.saved.size())
    slider(cfg.saved[size_t(i - 1)].first);
  selectRow(child(9), -1);
}
LRESULT CALLBACK sub(HWND w, UINT m, WPARAM a, LPARAM b, UINT_PTR id,
                     DWORD_PTR) noexcept {
  try {
    if ((m == WM_PAINT || m == WM_PRINTCLIENT || m == WM_PRINT) &&
        ((id >= 20 && id <= 23) || (id >= 7 && id <= 9) || id == 24 ||
         id == 25)) {
      S caption = get(w);
      bool checkBox = id >= 20 && id <= 23;
      if (!checkBox && id == 9 && caption.empty())
        caption = tr(L"Выбрать пресет");
      PAINTSTRUCT ps{};
      HDC dc = m == WM_PAINT ? BeginPaint(w, &ps) : (HDC)a;
      int saved = SaveDC(dc);
      RECT r;
      GetClientRect(w, &r);
      SelectObject(dc, font);
      SetBkMode(dc, TRANSPARENT);
      if (checkBox) {
        fill(dc, r, black);
        RECT box{0, 6, 13, 19};
        DrawFrameControl(dc, &box, DFC_BUTTON,
                         DFCS_BUTTONCHECK |
                             (Button_GetCheck(w) ? DFCS_CHECKED : 0) |
                             DFCS_FLAT);
        label(dc, caption, 20, 4, 352);
        if (GetFocus() == w &&
            !(SendMessageW(w, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS))
          DrawFocusRect(dc, &r);
      } else {
        fill(dc, r, white);
        fill(dc, {1, 1, 377, r.bottom - 1}, dark);
        fill(dc, {360, 1, 377, r.bottom - 1},
             hover == w ? RGB(185, 221, 255) : RGB(239, 239, 239));
        fill(dc, {3, 3, 358, r.bottom - 3},
             GetFocus() == w ? RGB(0, 120, 215) : RGB(225, 225, 225));
        for (int i = 0; i < 3; i++)
          fill(dc, {367 + i, 10 + i, 372 - i, 11 + i}, 0);
        SelectObject(dc, smallFont);
        label(dc, caption, 4, 4, 352,
              GetFocus() == w ? white
              : id == 9       ? RGB(90, 90, 90)
                              : 0);
      }
      RestoreDC(dc, saved);
      if (m == WM_PAINT)
        EndPaint(w, &ps);
      return 0;
    }
    if (id == 99 && (m == WM_RBUTTONDOWN || m == WM_RBUTTONUP)) {
      if (m == WM_RBUTTONDOWN) {
        auto pos = SendMessageW(w, LB_ITEMFROMPOINT, 0, b);
        if (!HIWORD(pos) && LOWORD(pos) > 0) {
          SendMessageW(child(9), CB_SHOWDROPDOWN, 0, 0);
          PostMessageW(mainWin, WM_APP + 2, LOWORD(pos) - 1, 0);
        }
      }
      return 0;
    }
    if (m == WM_MOUSEMOVE && hover != w) {
      hover = w;
      TRACKMOUSEEVENT t{sizeof(t), TME_LEAVE, w, 0};
      TrackMouseEvent(&t);
      InvalidateRect(w, nullptr, FALSE);
    }
    if (m == WM_MOUSELEAVE) {
      if (hover == w)
        hover = nullptr;
      InvalidateRect(w, nullptr, FALSE);
    }
    if (m == WM_NCDESTROY && hover == w)
      hover = nullptr;
    if (m == WM_NCDESTROY)
      RemoveWindowSubclass(w, sub, id);
  } catch (...) {
    return 0;
  }
  return DefSubclassProc(w, m, a, b);
}
HWND make(HWND parent, int id, LPCWSTR type, S value, DWORD style, int x, int y,
          int width, int h) {
  HWND w =
      CreateWindowExW(0, type, value.c_str(), WS_CHILD | WS_VISIBLE | style, x,
                      y, width, h, parent, (HMENU)INT_PTR(id), app, nullptr);
  if (!w)
    throw E_FAIL;
  SendMessageW(w, WM_SETFONT, (WPARAM)font, TRUE);
  if (!SetWindowSubclass(w, sub, UINT_PTR(id), 0))
    throw E_FAIL;
  return w;
}
void button(HWND p, int id, S s, int x, int y, int width) {
  make(p, id, L"BUTTON", tr(s), WS_TABSTOP | BS_OWNERDRAW, x, y, width, 29);
}
HWND combo(HWND p, int id, int y) {
  HWND w = make(p, id, L"COMBOBOX", L"",
                WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_HASSTRINGS, 15,
                y, 378, 250);
  SendMessageW(w, WM_SETFONT, (WPARAM)smallFont, FALSE);
  SendMessageW(w, CB_SETITEMHEIGHT, WPARAM(-1), 17);
  if (id == 9) {
    COMBOBOXINFO ci{};
    ci.cbSize = sizeof(ci);
    if (GetComboBoxInfo(w, &ci))
      SetWindowSubclass(ci.hwndList, sub, 99, 0);
  }
  return w;
}
void lang() {
  text(child(2), tr(L"Настройки"));
  text(child(3), tr(active ? L"Вкл." : L"Выкл."));
  choices();
  presets();
  InvalidateRect(mainWin, nullptr, TRUE);
}
void createPanel() {
  button(mainWin, 1, L"×", 366, 8, 28);
  button(mainWin, 2, L"Настройки", 187, 50, 105);
  button(mainWin, 3, L"Выкл.", 300, 50, 93);
  auto track = make(mainWin, 4, TRACKBAR_CLASSW, tr(L"Порог ограничения"),
                    TBS_NOTICKS | WS_TABSTOP, 10, 116, 384, 31);
  SendMessageW(track, TBM_SETRANGE, TRUE, MAKELPARAM(1, 100));
  SendMessageW(track, TBM_SETPOS, TRUE, cfg.n);
  make(mainWin, 5, L"STATIC", to_wstring(cfg.n) + L"%", SS_NOTIFY | SS_RIGHT,
       333, 94, 57, 21);
  HWND edit = make(mainWin, 6, L"EDIT", L"",
                   WS_BORDER | ES_RIGHT | ES_AUTOHSCROLL, 333, 94, 61, 21);
  SendMessageW(edit, EM_LIMITTEXT, 4, 0);
  ShowWindow(edit, SW_HIDE);
  combo(mainWin, 7, 211);
  combo(mainWin, 8, 269);
  combo(mainWin, 9, 327);
  button(mainWin, 10, L"↻", 365, 181, 28);
  presets();
  SetLayeredWindowAttributes(mainWin, 0, 239, LWA_ALPHA);
  HRGN region = CreateRoundRectRgn(0, 0, 409, 398, 20, 20);
  if (region && !SetWindowRgn(mainWin, region, TRUE))
    DeleteObject(region);
}
void reveal(bool clicked = false) {
  if (!ready)
    reload();
  if (cfg.dock) {
    if (clicked && GetForegroundWindow() == mainWin) {
      ShowWindow(mainWin, SW_HIDE);
      return;
    }
    POINT p{};
    GetCursorPos(&p);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(clicked
                        ? MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST)
                        : MonitorFromWindow(mainWin, MONITOR_DEFAULTTONEAREST),
                    &info);
    RECT b = info.rcMonitor, r = info.rcWork;
    if (!clicked) {
      p = {b.right - 75, b.bottom - 2};
      if (r.top > b.top)
        p.y = b.top + 1;
      else if (r.left > b.left)
        p = {b.left + 1, b.bottom - 75};
      else if (r.right < b.right)
        p = {b.right - 2, b.bottom - 75};
    }
    LONG edge = min({p.x - b.left, b.right - p.x, p.y - b.top, b.bottom - p.y}),
         x = p.x - 204, y = p.y - 198;
    if (edge == p.y - b.top)
      y = p.y + 8;
    else if (edge == b.bottom - p.y)
      y = p.y - 405;
    else if (edge == p.x - b.left)
      x = p.x + 8;
    else
      x = p.x - 416;
    SetWindowPos(mainWin, HWND_TOPMOST, max(r.left, min(x, r.right - 408)),
                 max(r.top, min(y, r.bottom - 397)), 0, 0, SWP_NOSIZE);
  }
  ShowWindow(mainWin, SW_SHOW);
  SetForegroundWindow(mainWin);
  meter();
}
void paint(HWND w, HDC dc, int kind) {
  SetBkMode(dc, TRANSPARENT);
  auto old = SelectObject(dc, font);
  if (!kind) {
    for (int y : {44, 176, 363})
      fill(dc, {0, y, 408, y + 1}, RGB(37, 39, 45));
    SelectObject(dc, bold);
    label(dc, title, 18, 13, 300);
    SelectObject(dc, font);
    label(dc, tr(L"Ограничение"), 18, 56, 150);
    label(dc, tr(L"Порог"), 18, 94, 100);
    label(dc, tr(L"Устройство вывода"), 18, 188, 270);
    label(dc, tr(L"Канал контроля"), 18, 246, 260);
    label(dc, tr(L"Пресет"), 18, 304, 260);
    label(dc, tr(status), 18, 373, 378, RGB(171, 179, 191));
    fill(dc, {18, 152, 386, 161}, RGB(27, 45, 63));
    fill(dc, {18, 152, 18 + pixels, 161}, RGB(52, 164, 255));
  }
  if (kind == 1) {
    label(dc, tr(L"Язык"), 18, 139, 378);
    label(dc, tr(L"Шкала уровня"), 18, 191, 378);
  }
  if (kind == 3) {
    label(dc, tr(L"Вы уверены?"), 15, 12, 286);
    label(dc, tr(L"Пресет будет удалён."), 15, 28, 286);
  }
  SelectObject(dc, old);
  (void)w;
}

void prefs(HWND w) {
  LPCWSTR keys[] = {L"Включать при запуске", L"Запускать вместе с Windows",
                    L"Поверх окон", L"Привязать к панели задач"};
  const bool flags[] = {cfg.automatic, !testing && startup() == 1, cfg.top,
                        cfg.dock};
  text(w, tr(L"Настройки"));
  for (int i = 0; i < 4; i++) {
    HWND c = GetDlgItem(w, 20 + i);
    if (!c)
      c = make(w, 20 + i, L"BUTTON", L"", WS_TABSTOP | BS_AUTOCHECKBOX, 15,
               14 + 30 * i, 378, 24);
    text(c, tr(keys[i]));
    Button_SetCheck(c, flags[i] ? BST_CHECKED : BST_UNCHECKED);
  }
  if (!GetDlgItem(w, 24)) {
    auto langs = combo(w, 24, 162);
    add(langs, L"English");
    add(langs, L"Русский");
    combo(w, 25, 214);
    button(w, 26, L"Закрыть", 298, 245, 95);
  }
  selectRow(GetDlgItem(w, 24), cfg.ru);
  auto mode = GetDlgItem(w, 25);
  clear(mode);
  add(mode, tr(L"Исходящая"));
  add(mode, tr(L"После обработки"));
  selectRow(mode, cfg.after);
  text(GetDlgItem(w, 26), tr(L"Закрыть"));
  InvalidateRect(w, nullptr, TRUE);
}
void dialog(int kind) {
  HWND owner = modal ? modal : mainWin;
  RECT r{};
  GetWindowRect(owner, &r);
  RECT box{0, 0, kind == 1 ? 408 : 310, kind == 1 ? 281 : kind == 2 ? 83 : 113};
  DWORD style = WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_CLIPCHILDREN;
  AdjustWindowRectEx(&box, style, FALSE, WS_EX_DLGMODALFRAME);
  int width = box.right - box.left, height = box.bottom - box.top;
  HWND w = CreateWindowExW(WS_EX_DLGMODALFRAME, cls,
                           tr(kind == 1   ? L"Настройки"
                              : kind == 2 ? L"Переименовать пресет"
                                          : L"Удалить пресет")
                               .c_str(),
                           style, (r.left + r.right - width) / 2,
                           (r.top + r.bottom - height) / 2, width, height,
                           owner, nullptr, app, nullptr);
  if (!w)
    return;
  SetWindowLongPtrW(w, GWLP_USERDATA, kind);
  try {
    if (kind == 1)
      prefs(w);
    if (kind == 2) {
      auto e = make(w, 30, L"EDIT", cfg.saved.at(size_t(row)).second,
                    WS_TABSTOP | ES_AUTOHSCROLL | WS_BORDER, 12, 10, 286, 23);
      SendMessageW(e, EM_LIMITTEXT, 40, 0);
      button(w, 31, L"Удалить", 12, 42, 89);
      button(w, 32, L"Сохранить", 109, 42, 90);
      button(w, 33, L"Отмена", 207, 42, 91);
    }
    if (kind == 3) {
      button(w, 34, L"Да", 109, 70, 90);
      button(w, 35, L"Нет", 207, 70, 91);
    }
  } catch (...) {
    DestroyWindow(w);
    throw;
  }
  modal = w;
  EnableWindow(owner, FALSE);
  ShowWindow(w, SW_SHOW);
  SetFocus(GetDlgItem(w, kind == 1 ? 20 : kind == 2 ? 30 : 35));
  if (kind == 2)
    SendDlgItemMessageW(w, 30, EM_SETSEL, 0, -1);
}
void closeDialog(HWND w) {
  HWND owner = GetWindow(w, GW_OWNER);
  if (!owner)
    return;
  modal = owner == mainWin ? nullptr : owner;
  EnableWindow(owner, TRUE);
  DestroyWindow(w);
  SetActiveWindow(owner);
}
void cmd(HWND w, int id, int event) {
  if (event == CBN_SELCHANGE && id == 7) {
    int i = selected(child(7));
    if (i >= 0) {
      cfg.id = audio.choices.at(size_t(i)).first;
      reload();
      save();
    }
    return;
  }
  if (event == CBN_SELCHANGE && id == 8) {
    cfg.channel = max(0, selected(child(8)));
    save();
    return;
  }
  if (event == CBN_SELENDOK && id == 9) {
    PostMessageW(w, WM_APP + 3, WPARAM(selected(child(9))), 0);
    return;
  }
  if (id == 6 && event == EN_KILLFOCUS) {
    endEdit(true);
    return;
  }
  if (event == CBN_SELENDOK && (id == 24 || id == 25)) {
    if (id == 24) {
      cfg.ru = selected(GetDlgItem(w, 24)) == 1;
      lang();
      prefs(w);
    } else {
      cfg.after = selected(GetDlgItem(w, 25)) == 1;
      meter();
    }
    save();
    return;
  }
  if (event)
    return;
  switch (id) {
  case 1:
    ShowWindow(w, SW_HIDE);
    break;
  case 2:
    dialog(1);
    break;
  case 3:
    setActive(!active);
    break;
  case 5:
    editing = true;
    text(child(6), to_wstring(cfg.n));
    ShowWindow(child(5), SW_HIDE);
    ShowWindow(child(6), SW_SHOW);
    SetFocus(child(6));
    SendMessageW(child(6), EM_SETSEL, 0, -1);
    break;
  case 10:
    reload();
    break;
  case 20:
    cfg.automatic = !cfg.automatic;
    save();
    break;
  case 21:
    if (!testing && w == modal && GetWindowLongPtrW(w, GWLP_USERDATA) == 1) {
      int want = IsDlgButtonChecked(w, 21) == BST_CHECKED;
      if (startup(want) != want) {
        message(L"Не удалось изменить автозапуск");
        prefs(w);
      }
    }
    break;
  case 22:
  case 23:
    if (id == 22)
      cfg.top = !cfg.top;
    else
      cfg.dock = !cfg.dock;
    SetWindowPos(mainWin, cfg.top || cfg.dock ? HWND_TOPMOST : HWND_NOTOPMOST,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    save();
    if (id == 23 && cfg.dock) {
      closeDialog(w);
      ShowWindow(mainWin, SW_HIDE);
      reveal();
    }
    break;
  case 26:
  case 33:
  case 35:
    closeDialog(w);
    break;
  case 31:
    dialog(3);
    break;
  case 32: {
    S name = get(GetDlgItem(w, 30));
    if (name.find_first_not_of(L" ") == S::npos ||
        name.find_first_of(L"\t\r\n") != S::npos)
      return;
    name = name.substr(name.find_first_not_of(L" "),
                       name.find_last_not_of(L" ") -
                           name.find_first_not_of(L" ") + 1);
    auto v = cfg.saved;
    v.at(size_t(row)).second = name;
    persist(std::move(v));
    closeDialog(w);
    break;
  }
  case 34: {
    auto v = cfg.saved;
    if (size_t(row) >= v.size())
      return;
    v.erase(v.begin() + row);
    persist(std::move(v));
    closeDialog(w);
    if (cfg.saved.size() == v.size())
      closeDialog(modal);
    break;
  }
  case 40:
    reveal(true);
    break;
  case 41:
    DestroyWindow(mainWin);
    break;
  }
}
void popup() {
  POINT p;
  GetCursorPos(&p);
  HMENU menu = CreatePopupMenu();
  if (!menu)
    return;
  AppendMenuW(menu, MF_STRING, 40, tr(L"Открыть").c_str());
  AppendMenuW(menu, MF_STRING, 3, tr(L"Вкл. / выкл.").c_str());
  AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(menu, MF_STRING, 41, tr(L"Выход").c_str());
  SetForegroundWindow(mainWin);
  TrackPopupMenu(menu, TPM_RIGHTBUTTON, p.x, p.y, 0, mainWin, nullptr);
  DestroyMenu(menu);
}
LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) noexcept {
  try {
    int kind = int(GetWindowLongPtrW(w, GWLP_USERDATA));
    if (restartMsg && m == restartMsg && w == mainWin && !testing) {
      if (Shell_NotifyIconW(NIM_ADD, &tray))
        KillTimer(w, 2);
    }
    switch (m) {
    case WM_APP + 1:
      if (modal) {
        SetForegroundWindow(modal);
        return 0;
      }
      if (b == WM_LBUTTONUP)
        reveal(true);
      if (b == WM_RBUTTONUP)
        popup();
      return 0;
    case WM_APP + 2:
      if (!modal && a < cfg.saved.size()) {
        row = int(a);
        dialog(2);
      }
      return 0;
    case WM_APP + 3:
      apply(int(a));
      return 0;
    case WM_COMMAND:
      if (LOWORD(a) == 21 && (!b || (HWND)b != GetDlgItem(w, 21)))
        return 0;
      cmd(w, LOWORD(a), HIWORD(a));
      return 0;
    case WM_TIMER:
      if (a == 2 && w == mainWin && !testing) {
        if (Shell_NotifyIconW(NIM_ADD, &tray))
          KillTimer(w, 2);
        else if (++attempts >= 5) {
          KillTimer(w, 2);
          if (!IsWindowVisible(w))
            reveal();
        }
      }
      if (a == 1)
        tick();
      return 0;
    case WM_HSCROLL:
      if ((HWND)b == child(4))
        slider(int(SendMessageW(child(4), TBM_GETPOS, 0, 0)));
      return 0;
    case WM_LBUTTONDOWN:
      if (!kind && !cfg.dock)
        SendMessageW(w, WM_NCLBUTTONDOWN, HTCAPTION, b);
      return 0;
    case WM_PAINT: {
      PAINTSTRUCT ps{};
      HDC dc = BeginPaint(w, &ps);
      fill(dc, ps.rcPaint, black);
      paint(w, dc, kind);
      EndPaint(w, &ps);
      return 0;
    }
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
      HDC dc = (HDC)a;
      bool f = m == WM_CTLCOLOREDIT || m == WM_CTLCOLORLISTBOX;
      SetBkColor(dc, f ? dark : black);
      SetTextColor(dc, white);
      return (LRESULT)(f ? field : bg);
    }
    case WM_DRAWITEM: {
      auto &d = *reinterpret_cast<DRAWITEMSTRUCT *>(b);
      if (d.CtlType != ODT_BUTTON)
        break;
      RECT r = d.rcItem;
      fill(d.hDC, r, kind >= 2 ? white : RGB(47, 52, 61));
      InflateRect(&r, -1, -1);
      fill(d.hDC, r,
           d.itemState & ODS_SELECTED ? RGB(50, 58, 68)
           : hover == d.hwndItem      ? RGB(36, 43, 53)
                                      : dark);
      auto prev = SelectObject(d.hDC, font);
      SetBkMode(d.hDC, TRANSPARENT);
      SetTextColor(d.hDC, d.CtlID == 3 && active ? blue : white);
      DrawTextW(d.hDC, get(d.hwndItem).c_str(), -1, &r,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE);
      SelectObject(d.hDC, prev);
      if (d.itemState & ODS_FOCUS)
        DrawFocusRect(d.hDC, &r);
      return TRUE;
    }
    case WM_CLOSE:
      if (kind)
        closeDialog(w);
      else
        ShowWindow(w, SW_HIDE);
      return 0;
    case WM_ENDSESSION:
      if (a)
        restore();
      break;
    case WM_DESTROY:
      if (w == mainWin) {
        stop();
        if (!testing)
          Shell_NotifyIconW(NIM_DELETE, &tray);
        PostQuitMessage(0);
      }
      return 0;
    }
  } catch (...) {
    if (mainWin && active)
      stop();
    return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
struct VolumeModel {
  float d = 0;
  int writes = 0;
  float db() { return d; }
  float level() { return (d + 80) / 80; }
  void setLevel(float v) {
    d = v * 80 - 80;
    ++writes;
  }
  void setDb(float v) {
    d = v;
    ++writes;
  }
};
bool probeMath() {
  VolumeModel m;
  Limit l;
  if (abs(threshold(1) - (personal ? .001f : .01f)) > 1.e-7f ||
      abs(threshold(100) - (personal ? .25f : 1.f)) > 1.e-7f)
    return false;
  if (l.tick(m, .5f, .5f, 0) != 0 || m.writes != 0)
    return false;
  auto g = l.tick(m, 1, .5f, 25);
  if (abs(g + 6.0206f) > .001f || abs(processed(1, g) - .5f) > 1.e-6f)
    return false;
  if (l.tick(m, 0, .5f, 250) != g)
    return false;
  for (int i = 0; i < 15; i++)
    l.tick(m, 0, .5f, 275 + 25 * i);
  return m.d == 0 && !l.owned;
}
#ifdef LAB
#include "../tests/lab.inc"
#endif
int launch(bool hidden) {
  INITCOMMONCONTROLSEX init{sizeof(init),
                            ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
  if (!InitCommonControlsEx(&init))
    return 1;
  bg = CreateSolidBrush(black);
  field = CreateSolidBrush(dark);
  auto makeFont = [](int weight) {
    return CreateFontW(weight == 401 ? -13 : -14, 0, 0, 0,
                       weight == 401 ? 400 : weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY, 0, L"Consolas");
  };
  font = makeFont(400);
  smallFont = makeFont(401);
  bold = makeFont(700);
  WNDCLASSW wc{};
  wc.hInstance = app;
  wc.lpfnWndProc = proc;
  wc.lpszClassName = cls;
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.hbrBackground = bg;
  wc.hIcon = nullptr;
  if (!RegisterClassW(&wc))
    return 1;
  mainWin = CreateWindowExW(
      WS_EX_LAYERED | (cfg.top || cfg.dock ? WS_EX_TOPMOST : 0), cls, title,
      WS_POPUP | WS_CLIPCHILDREN, (GetSystemMetrics(SM_CXSCREEN) - 408) / 2,
      (GetSystemMetrics(SM_CYSCREEN) - 397) / 2, 408, 397, nullptr, nullptr,
      app, nullptr);
  if (!mainWin)
    return 1;
  createPanel();
  tray.cbSize = sizeof(tray);
  tray.hWnd = mainWin;
  tray.uID = 1;
  tray.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
  tray.uCallbackMessage = WM_APP + 1;
  tray.hIcon = (HICON)LoadImageW(app, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16,
                                 LR_SHARED);
  wcscpy_s(tray.szTip, L"QuietPaw");
  restartMsg = RegisterWindowMessageW(L"TaskbarCreated");
  if (!testing && !Shell_NotifyIconW(NIM_ADD, &tray) &&
      !SetTimer(mainWin, 2, 1000, nullptr))
    hidden = false;
  if (cfg.automatic)
    setActive(true);
  if (!hidden)
    reveal();
#ifdef LAB
  labUI();
#endif
  MSG msg{};
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    if (msg.message == WM_KEYDOWN) {
      if ((msg.wParam == VK_RETURN || msg.wParam == VK_ESCAPE) &&
          SendMessageW(msg.hwnd, CB_GETDROPPEDSTATE, 0, 0) == TRUE &&
          (msg.wParam == VK_RETURN || msg.wParam == VK_ESCAPE)) {
        DispatchMessageW(&msg);
        continue;
      }
      if (msg.wParam == VK_ESCAPE || msg.wParam == VK_RETURN) {
        if (editing) {
          endEdit(msg.wParam == VK_RETURN);
          SetFocus(child(4));
          continue;
        }
        if (msg.wParam == VK_ESCAPE) {
          SendMessageW(modal ? modal : mainWin, WM_CLOSE, 0, 0);
          continue;
        }
        int id = GetDlgCtrlID(GetFocus());
        if (modal && id == 30)
          id = 32;
        if (id == 1 || id == 2 || id == 3 || id == 10 || id == 26 ||
            (id >= 31 && id <= 35)) {
          SendMessageW(GetFocus() == GetDlgItem(modal, 30)
                           ? GetDlgItem(modal, 32)
                           : GetFocus(),
                       BM_CLICK, 0, 0);
          continue;
        }
      }
      if (msg.wParam == VK_TAB &&
          IsDialogMessageW(modal ? modal : mainWin, &msg))
        continue;
    }
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  UnregisterClassW(cls, app);
  DeleteObject(font);
  DeleteObject(smallFont);
  DeleteObject(bold);
  DeleteObject(bg);
  DeleteObject(field);
  return 0;
}
int runApp() {
  int n = 0;
  auto args = CommandLineToArgvW(GetCommandLineW(), &n);
  if (!args)
    return 2;
  unique_ptr<void, decltype(&LocalFree)> guard(args, LocalFree);
  if (n == 3 && S(args[1]) == L"--probe") {
    fs::path file(args[2]);
    if (file.empty() || S(args[2]).starts_with(L"--"))
      return 2;
    audio.list();
    audio.open(L"");
    auto p = audio.peak(0), ch = audio.peak(1);
    if (!probeMath())
      return 1;
    return writeFile(file,
                     L"outputs=" + to_wstring(audio.choices.size() - 1) +
                         L" channels=" + to_wstring(audio.levels.size()) +
                         L" peak=" + to_wstring(p) + L" channel=" +
                         to_wstring(ch) + L" math=ok\n",
                     true)
               ? 0
               : 3;
  }
  if (n != 1 && (n != 2 || S(args[1]) != L"--tray"))
    return 2;
  Handle lock{CreateMutexW(nullptr, FALSE, L"Local\\QuietPawNativeTest")};
  if (!lock.h)
    return 1;
  if (GetLastError() == ERROR_ALREADY_EXISTS)
    return 0;
  wchar_t path[32768];
  auto count = GetModuleFileNameW(nullptr, path, 32768);
  if (!count || count >= 32768)
    return 1;
  exe = path;
  cfg.load(fs::path(exe).parent_path() / L"TestProfile");
#ifdef LAB
  testing = true;
  cfg.automatic = false;
  cfg.after = false;
  cfg.ru = n == 2;
  return launch(false);
#endif
  return launch(n == 2);
}
int WINAPI wWinMain(HINSTANCE h, HINSTANCE, PWSTR, int) {
  app = h;
  if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
    return 1;
  int result = 1;
  try {
    result = runApp();
  } catch (...) {
  }
  audio.restore();
  audio.volume.Reset();
  audio.meter.Reset();
  audio.devices.Reset();
  CoUninitialize();
  return result;
}
