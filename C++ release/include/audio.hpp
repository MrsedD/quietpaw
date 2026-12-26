#pragma once
#include <algorithm>
#include <cmath>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <mmdeviceapi.h>
#include <string>
#include <vector>
#include <windows.h>
#include <wrl/client.h>
using namespace std;
using Microsoft::WRL::ComPtr;
using S = wstring;
constexpr bool personal = PERSONAL;
float threshold(int n) {
  return personal ? .001f * float(pow(250., (n - 1) / 99.)) : float(n) / 100;
}
float positionOf(float v) {
  if (!personal)
    return clamp(v, 0.f, 1.f);
  double lo = threshold(1), hi = threshold(100);
  return v <= lo ? 0.f : v >= hi ? 1.f : float(log(v / lo) / log(hi / lo));
}
float processed(float p, float g) {
  return g < 0 ? p * float(pow(10., g / 20.)) : p;
}
void check(HRESULT h) {
  if (FAILED(h))
    throw h;
}
struct Limit {
  float low = -80, high = 0, step = .1f, base = 0, scalar = 1, last = 1,
        actual = 0, request = 0;
  bool owned = false, pending = false;
  long long reduced = -1000;
  float tolerance() const { return max(.06f, .51f * step); }
  void confirm(float db, float s) {
    pending = false;
    owned = abs(db - request) <= tolerance() && s < scalar - .0001f;
    last = s;
    actual = db;
  }
  bool match(float s) const {
    double r = nearbyint(last * 100.) / 100;
    return abs(last - s) <= .0001f || (r > 0 && abs(s - r) <= .0001);
  }
  template <class V> void restore(V &v) {
    if (!owned && !pending)
      return;
    float s = v.level();
    if (pending)
      confirm(v.db(), s);
    if (owned && match(s))
      v.setLevel(scalar);
    owned = false;
  }
  template <class V> float tick(V &v, float peak, float t, long long now) {
    if (!owned && !pending && peak <= t)
      return 0;
    float c = v.db(), s = v.level();
    if (pending)
      confirm(c, s);
    if (!owned || !match(s)) {
      base = c;
      scalar = s;
      owned = false;
    }
    bool echo = owned && abs(s - last) > .0001f;
    float goal =
        peak <= t ? base : max(low, base + float(20 * log10(double(t / peak))));
    float delta = max(.65f, step), eps = tolerance();
    auto gain = [&](float d) { return owned ? min(0.f, d - base) : 0.f; };
    if (goal > c || (owned && goal == base)) {
      if (now - reduced < 240)
        return gain(c);
      if (owned && goal == base && base - c <= delta + eps) {
        v.setLevel(scalar);
        owned = false;
        return 0;
      }
      goal = min(goal, c + delta);
    }
    if (abs(c - goal) < eps || (echo && abs(actual - goal) < eps))
      return gain(c);
    request = min(high, goal);
    v.setDb(request);
    pending = true;
    if (request < c - eps)
      reduced = now;
    float d = v.db();
    confirm(d, v.level());
    return gain(d);
  }
};
#include "meter.hpp"
struct Audio {
  ComPtr<IMMDeviceEnumerator> devices;
  ComPtr<IAudioMeterInformation> meter;
  ComPtr<IAudioEndpointVolume> volume;
  vector<float> levels;
  vector<pair<S, S>> choices;
  Limit lim;
  float db() {
    float d;
    check(volume->GetMasterVolumeLevel(&d));
    if (!isfinite(d))
      throw E_FAIL;
    return d;
  }
  float level() {
    float d;
    check(volume->GetMasterVolumeLevelScalar(&d));
    if (!(d >= 0 && d <= 1))
      throw E_FAIL;
    return d;
  }
  void setDb(float d) { check(volume->SetMasterVolumeLevel(d, nullptr)); }
  void setLevel(float d) {
    check(volume->SetMasterVolumeLevelScalar(d, nullptr));
  }
  bool restore() noexcept {
    try {
      if (volume)
        lim.restore(*this);
      return true;
    } catch (...) {
      return false;
    }
  }
  ~Audio() { restore(); }
  void list() {
    if (!devices)
      check(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                             IID_PPV_ARGS(&devices)));
    ComPtr<IMMDeviceCollection> all;
    check(devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &all));
    UINT n;
    check(all->GetCount(&n));
    choices.clear();
    choices.emplace_back(L"", L"");
    for (UINT i = 0; i < n; ++i) {
      ComPtr<IMMDevice> d;
      check(all->Item(i, &d));
      LPWSTR ptr = nullptr;
      check(d->GetId(&ptr));
      unique_ptr<wchar_t, decltype(&CoTaskMemFree)> id(ptr, CoTaskMemFree);
      ComPtr<IPropertyStore> props;
      S label = ptr;
      if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &props))) {
        struct Value : PROPVARIANT {
          Value() { PropVariantInit(this); }
          ~Value() { PropVariantClear(this); }
        } v;
        constexpr PROPERTYKEY key = {
            {0xa45c254e,
             0xdf1c,
             0x4efd,
             {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}},
            14};
        if (SUCCEEDED(props->GetValue(key, &v)) && v.vt == VT_LPWSTR &&
            v.pwszVal)
          label = v.pwszVal;
      }
      choices.emplace_back(ptr, label);
    }
  }
  void open(const S &id) {
    if (!restore())
      throw E_FAIL;
    volume.Reset();
    meter.Reset();
    lim = {};
    levels.clear();
    ComPtr<IMMDevice> d;
    check(id.empty()
              ? devices->GetDefaultAudioEndpoint(eRender, eMultimedia, &d)
              : devices->GetDevice(id.c_str(), &d));
    check(d->Activate(meterId, CLSCTX_ALL, nullptr,
                      reinterpret_cast<void **>(meter.GetAddressOf())));
    check(d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                      reinterpret_cast<void **>(volume.GetAddressOf())));
    UINT n;
    check(meter->GetMeteringChannelCount(&n));
    if (n > 1024)
      throw E_FAIL;
    levels.resize(n);
    check(volume->GetVolumeRange(&lim.low, &lim.high, &lim.step));
    if (!(lim.low < lim.high && lim.step >= 0))
      throw E_FAIL;
  }
  float peak(int channel) {
    float p = 0;
    if (channel > 0 && size_t(channel) <= levels.size()) {
      check(meter->GetChannelsPeakValues(UINT(levels.size()), levels.data()));
      p = levels[size_t(channel - 1)];
    } else
      check(meter->GetPeakValue(&p));
    if (!(p >= 0 && p <= 1))
      throw E_FAIL;
    return p;
  }
};
