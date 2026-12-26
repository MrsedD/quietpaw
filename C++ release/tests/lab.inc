void snap(HWND w, const char *name) {
  RedrawWindow(w, nullptr, nullptr,
               RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
  RECT r;
  GetWindowRect(w, &r);
  int x = r.right - r.left, y = r.bottom - r.top;
  auto dc = GetDC(w), buf = CreateCompatibleDC(dc);
  BITMAPINFO bi{};
  bi.bmiHeader = {
      sizeof(BITMAPINFOHEADER), x, -y, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
  void *px = nullptr;
  auto bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &px, nullptr, 0);
  auto old = SelectObject(buf, bmp);
  PrintWindow(w, buf, 0);
  GdiFlush();
  ofstream file(string(name) + ".raw", ios::binary);
  file << x << " " << y << "\n";
  file.write((char *)px, x * y * 4);
  SelectObject(buf, old);
  DeleteObject(bmp);
  DeleteDC(buf);
  ReleaseDC(w, dc);
}
void labUI() {
  ofstream out("trace.csv");
  out.precision(10);
  out << "n,ms,peak,threshold,db,gain,output,position,writes\n";
  int errors = 0;
  for (int n = 1; n <= 100; n++) {
    Limit l;
    VolumeModel v;
    float t = threshold(n);
    for (float p : {nextafterf(t, 0), t, nextafterf(t, 2), 1.f}) {
      Limit test;
      VolumeModel model;
      auto g = test.tick(model, p, t, 0);
      double expected = p <= t ? 0 : 20 * log10(double(t) / p);
      if (abs(g - (abs(expected) < .06 ? 0 : expected)) > .00002)
        errors++;
    }
    for (int ms = 0; ms <= 2400; ms += 25) {
      float p = ms < 100 ? 0.f : ms < 300 ? 1.f : ms < 500 ? .75f : 0.f;
      float g = l.tick(v, p, t, ms);
      out << n << "," << ms << "," << p << "," << t << "," << v.d << "," << g
          << "," << processed(p, g) << "," << positionOf(processed(p, g)) << ","
          << v.writes << "\n";
    }
  }
  Limit l;
  VolumeModel vol;
  l.tick(vol, .5, .25, 0);
  vol.d = float(nearbyint(vol.level() * 100.) * .8 - 80);
  for (int i = 1; i <= 8; i++)
    l.tick(vol, .5, .25, 25 * i);
  l.restore(vol);
  if (vol.d != 0 || vol.writes != 2)
    ++errors;
  l.tick(vol, .5, .25, 500);
  vol.d = -80;
  l.restore(vol);
  if (vol.d != -80)
    ++errors;
  slider(50);
  snap(mainWin, "main");
  dialog(1);
  snap(modal, "prefs");
  closeDialog(modal);
  setActive(true);
  peak = .19f;
  gain = -12;
  meter();
  snap(mainWin, "on");
  cfg.after = true;
  meter();
  snap(mainWin, "after");
  stop();
  cmd(mainWin, 5, 0);
  text(child(6), L"34");
  endEdit(true);
  if (cfg.n != 34)
    errors++;
  cfg.saved.clear();
  apply(0);
  slider(21);
  apply(1);
  if (cfg.n != 34)
    errors++;
  row = 0;
  dialog(2);
  snap(modal, "rename");
  dialog(3);
  snap(modal, "delete");
  if (GetFocus() != GetDlgItem(modal, 35))
    errors++;
  cmd(modal, 35, 0);
  if (cfg.saved.size() != 1)
    errors++;
  cmd(modal, 31, 0);
  cmd(modal, 34, 0);
  if (modal || !cfg.saved.empty())
    errors++;

  ofstream extra("checks.txt");
  auto expect = [&](const char *test, bool pass) {
    extra << test << " " << (pass ? "PASS" : "FAIL") << endl;
    if (!pass)
      errors++;
  };
  struct Fault : VolumeModel {
    bool badRead = false, badWrite = false;
    float db() {
      if (badRead)
        throw E_FAIL;
      return d;
    }
    void setDb(float x) {
      if (badWrite)
        throw E_FAIL;
      VolumeModel::setDb(x);
      badRead = true;
    }
  } faulty;
  Limit checkState;
  bool caught = false;
  try {
    checkState.tick(faulty, 1, .25, 0);
  } catch (HRESULT) {
    caught = true;
  }
  expect("pending", caught && checkState.pending && faulty.d < 0);
  faulty.badRead = false;
  checkState.restore(faulty);
  expect("recover", faulty.d == 0 && !checkState.owned);
  faulty.badWrite = true;
  caught = false;
  try {
    checkState.tick(faulty, 1, .25, 400);
  } catch (HRESULT) {
    caught = true;
  }
  expect("write_failure", caught && faulty.d == 0);
  VolumeModel user;
  Limit limiter;
  limiter.tick(user, 1, .25, 0);
  user.d = -17;
  limiter.restore(user);
  expect("manual", user.d == -17);
  bool ru = cfg.ru;
  dialog(1);
  selectRow(GetDlgItem(modal, 24), !ru);
  cmd(modal, 24, CBN_SELENDOK);
  expect("language", cfg.ru != ru && get(child(2)) == tr(L"Настройки"));
  selectRow(GetDlgItem(modal, 24), ru);
  cmd(modal, 24, CBN_SELENDOK);
  selectRow(GetDlgItem(modal, 25), 0);
  cmd(modal, 25, CBN_SELENDOK);
  expect("before", !cfg.after);
  closeDialog(modal);
  selectRow(child(8), 2);
  cmd(mainWin, 8, CBN_SELCHANGE);
  Config reread;
  reread.load(cfg.path.parent_path());
  expect("reload", reread.channel == 2 && reread.n == 34 && reread.ru == ru &&
                       !reread.after);
  slider(51);
  writeFile(cfg.path, L"invalid");
  Config recovered;
  recovered.load(cfg.path.parent_path());
  expect("backup", recovered.n == 51);
  cfg.channel = 0;
  slider(50);
  apply(0);
  row = 0;
  dialog(2);
  text(GetDlgItem(modal, 30), L"Ночь");
  cmd(modal, 32, 0);
  Config saved;
  saved.load(cfg.path.parent_path());
  expect("rename", saved.saved.size() == 1 &&
                       saved.saved[0].second == L"Ночь" &&
                       saved.saved[0].first == 50);
  cfg.saved.clear();
  cfg.store(true);
  for (int n = 1; n <= 100; ++n) {
    float ref =
        personal ? float(.001 * pow(250., (n - 1) / 99.)) : float(n / 100.);
    float pos = personal ? float(n - 1) / 99.f : float(n) / 100.f;
    if (abs(ref - threshold(n)) > 1.e-7 ||
        abs(positionOf(threshold(n)) - pos) > 1.e-6)
      ++errors;
  }
  ofstream("result.txt") << errors;
  DestroyWindow(mainWin);
}
