#pragma once
#include <filesystem>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;
struct Handle {
  HANDLE h;
  ~Handle() {
    if (h && h != INVALID_HANDLE_VALUE)
      CloseHandle(h);
  }
};
bool writeFile(const fs::path &p, const S &s, bool fresh = false) {
  int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s.data(),
                              int(s.size()), nullptr, 0, nullptr, nullptr);
  if (n <= 0 || n > 16384)
    return false;
  string data(size_t(n), 0);
  if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s.data(),
                           int(s.size()), data.data(), n, nullptr, nullptr))
    return false;
  auto tmp = fresh ? p
                   : fs::path(p.wstring() + L"." +
                              to_wstring(GetCurrentProcessId()) + L".tmp");
  bool ok = false;
  {
    Handle file{CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (file.h == INVALID_HANDLE_VALUE)
      return false;
    DWORD written = 0;
    ok = WriteFile(file.h, data.data(), DWORD(n), &written, nullptr) &&
         written == DWORD(n) && FlushFileBuffers(file.h);
  }
  if (!fresh && ok) {
    if (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES)
      ok = ReplaceFileW(p.c_str(), tmp.c_str(), (p.wstring() + L".bak").c_str(),
                        0, nullptr, nullptr);
    else
      ok = MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_WRITE_THROUGH);
  }
  if (!ok)
    DeleteFileW(tmp.c_str());
  return ok;
}
vector<S> readLines(const fs::path &p) {
  ifstream f(p, ios::binary);
  string buf(16385, 0);
  f.read(buf.data(), 16385);
  int n = int(f.gcount());
  if (!n || n > 16384)
    return {};
  S s(size_t(n), 0);
  int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, buf.data(), n,
                                s.data(), n);
  if (!len)
    return {};
  s.resize(size_t(len));
  if (s.front() == 0xfeff)
    s.erase(0, 1);
  wistringstream stream(s);
  vector<S> lines;
  S v;
  while (getline(stream, v)) {
    if (!v.empty() && v.back() == 13)
      v.pop_back();
    lines.push_back(v);
  }
  return lines;
}
int number(const S &s, int fallback) {
  wchar_t *end = nullptr;
  errno = 0;
  auto n = wcstol(s.c_str(), &end, 10);
  return errno || end == s.c_str() || *end ? fallback : int(n);
}
S exe;
struct Config {
  fs::path path, presets;
  int n = 100, channel = 0;
  S id;
  bool automatic = false, top = false, dock = false, ru = false, after = false;
  vector<pair<int, S>> saved;
  void load(fs::path dir) {
    path = dir / (personal ? L"settings-0.0.7P.txt" : L"settings.txt");
    presets = path;
    presets.replace_extension(L"presets.txt");
    auto loadSafe = [](const fs::path &file) {
      auto data = readLines(file);
      if (data.empty() || number(data.front(), INT_MIN) == INT_MIN)
        data = readLines(file.wstring() + L".bak");
      if (data.empty() || number(data.front(), INT_MIN) == INT_MIN)
        data.clear();
      return data;
    };
    bool migrate =
        personal && !fs::exists(path) && !fs::exists(path.wstring() + L".bak");
    auto v = loadSafe(migrate ? dir / L"settings.txt" : path);
    v.resize(9);
    n = clamp(number(v[0], 100), 1, 100);
    bool fine = v[6] == L"fine-threshold";
    double old = fine ? 1 + clamp(number(v[0], 100), 0, 100) * .24 : n;
    if (migrate)
      n = 1 + int(nearbyint(99 * log(clamp(old / 100, .001, .25) / .001) /
                            log(250.)));
    else if (!personal && fine)
      n = int(nearbyint(old));
    id = v[1];
    channel = max(0, number(v[2], 0));
    automatic = v[3] == L"1";
    top = v[4] == L"1";
    dock = v[5] == L"1";
    ru = v[7] == L"ru";
    after = v[8] == L"after";
    for (auto &line : loadSafe(presets)) {
      auto i = line.find(L'\t');
      if (i == S::npos)
        continue;
      int x = number(line.substr(0, i), 0);
      auto name = line.substr(i + 1);
      if (x > 0 && x <= 100 && !name.empty() && name.size() <= 40)
        saved.emplace_back(x, name);
    }
  }
  bool store(bool list = false) {
    error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec)
      return false;
    wostringstream s;
    if (list) {
      s << 1 << endl;
      for (auto &item : saved)
        s << item.first << L'\t' << item.second << endl;
      return writeFile(presets, s.str());
    }
    s << n << endl
      << id << endl
      << channel << endl
      << automatic << endl
      << top << endl
      << dock << endl
      << (personal ? L"personal-log-threshold" : L"direct-threshold") << endl
      << (ru ? L"ru" : L"en") << endl
      << (after ? L"after" : L"before") << endl;
    return writeFile(path, s.str());
  }
} cfg;
int startup(int change = -1) {
  constexpr auto key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                 name = L"QuietPawNativeTest";
  S cmd = L"\"" + exe + L"\" --tray";
  wchar_t old[32768]{};
  DWORD bytes = sizeof(old);
  auto e = RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_SZ, nullptr,
                        old, &bytes);
  if (e != ERROR_FILE_NOT_FOUND &&
      (e != ERROR_SUCCESS || _wcsicmp(old, cmd.c_str())))
    return -1;
  if (change < 0)
    return e == ERROR_SUCCESS;
  if (change)
    return RegSetKeyValueW(HKEY_CURRENT_USER, key, name, REG_SZ, cmd.c_str(),
                           DWORD((cmd.size() + 1) * 2)) == ERROR_SUCCESS;
  return e == ERROR_SUCCESS && RegDeleteKeyValueW(HKEY_CURRENT_USER, key,
                                                  name) == ERROR_SUCCESS
             ? 0
             : -1;
}
S tr(const S &key) {
  if (!cfg.ru) {
#include "strings.inc"
  }
  return key;
}
