struct IAudioMeterInformation : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float *) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMeteringChannelCount(UINT *) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetChannelsPeakValues(UINT, float *) = 0;
  virtual HRESULT STDMETHODCALLTYPE QueryHardwareSupport(DWORD *) = 0;
};
constexpr GUID meterId = {0xc02216f6,
                          0x8c67,
                          0x4b5b,
                          {0x9d, 0x00, 0xd0, 0x08, 0xe7, 0x3e, 0x00, 0x64}};
