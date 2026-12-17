// Atmos Room Panner - AtmosPanner.cpp
// Copyright (c) 2026 CSOCSO (https://www.youtube.com/@CSOCSO) and azzy_mazzy. MIT License: keep this notice and the credits in the page.
// Panning rules measured and modelled by azzy_mazzy (AudioScienceReview forum), who also made the original panning room.
//
// Plays ONE looping sound as a real Atmos dynamic object (Windows spatial audio API,
// ISpatialAudioClient) and serves the room page (built into this program) on http://localhost:8765
// so dragging the object in the page moves the sound in your receiver.
//
// Build: Visual Studio, Console App (C++), x64, Release, C++17 or later. Windows 10/11.
//        Keep page_data.h in the same folder as this file (it holds the page; see README).
//        Linker > System > SubSystem: Windows (no console window). C/C++ > Code Generation > Runtime Library: /MT.
// Run:   start the .exe; a browser opens. Everything the program does is written to its log
//        (%AppData%\Atmos Room Panner\log.txt); the page has a Log button for it.
// Needs: Sound settings > your HDMI device > Spatial sound = "Dolby Atmos for home theater".

#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <objbase.h>
#include <propidl.h>
#include <shellapi.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <SpatialAudioClient.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <vector>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")

using Microsoft::WRL::ComPtr;

#include "page_data.h"   // const unsigned char kPage[]; const size_t kPageLen;  (the web page, built in)

// ---- settings you may want to change ------------------------------------------------
static const int   PORT  = 8765;
static const float GAIN  = 0.20f;   // keep low at first; raise receiver volume slowly
static const float SCALE = 1.0f;    // page units -> Windows metres. Tune this by ear.
// Page: x -1 left..+1 right, y -1 back..+1 front, z 0 ear level..1 top.
// Windows: +x right, +y up, +z toward the BACK (listener faces -z), metres from listener.
// If front and back sound swapped, flip the sign on winZ below.
// --------------------------------------------------------------------------------------

static std::atomic<float> gX{0.f}, gY{0.f}, gZ{0.f}, gCY{0.f};   // gCY: front-back position of the ceiling layer (the page's faux panner changes it; otherwise it equals gY)
static std::atomic<bool>  gPlay{false};
static std::atomic<int>   gSound{0};   // 0 bursts, 1 helicopter, 2 steady noise, 3+ = WAV files
static std::atomic<float> gGainA{GAIN}, gScaleA{SCALE};   // changed live from the page
static std::atomic<int>   gState{0};   // 0 starting, 1 running, 2 spatial sound off, 3 error
static std::atomic<int>   gDyn{0};
static std::atomic<long>  gHr{0};

// ---------------- log (file + the page's Log button) -----------------------------------
// level 0 = info, 1 = warning, 2 = error. Warnings and errors light the red dot in the page until the log is opened.
static std::mutex gLogMu;
static std::string gLogText, gLogPath, gDataDir;
static std::atomic<int> gIssues{0}, gSeen{0};
static void Log(int lvl, const char* fmt, ...) {
    char msg[1024]; va_list ap; va_start(ap, fmt); vsnprintf(msg, sizeof(msg), fmt, ap); va_end(ap);
    time_t t = time(nullptr); tm lt = {}; localtime_s(&lt, &t);
    char ts[32]; strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", &lt);
    std::string line = std::string(ts) + (lvl >= 2 ? "  ERROR  " : lvl == 1 ? "  WARN   " : "  info   ") + msg + "\n";
    std::lock_guard<std::mutex> lk(gLogMu);
    if (lvl > 0) ++gIssues;
    gLogText += line;
    if (gLogText.size() > 200000) gLogText.erase(0, gLogText.size() - 150000);
    if (!gLogPath.empty()) { std::ofstream f(gLogPath, std::ios::app | std::ios::binary); f << line; }
}
static std::string JsonEsc(const std::string& in) {
    std::string o; o.reserve(in.size() + 16);
    for (unsigned char c : in) {
        if (c == '"') o += "\\\""; else if (c == '\\') o += "\\\\"; else if (c == '\n') o += "\\n";
        else if (c == '\r') {} else if (c == '\t') o += "\\t"; else if (c < 0x20) o += ' '; else o += (char)c;
    }
    return o;
}
static void InitLog() {
    namespace fs = std::filesystem;
    char ad[MAX_PATH]; DWORD n = GetEnvironmentVariableA("APPDATA", ad, MAX_PATH);
    gDataDir = (n && n < MAX_PATH ? std::string(ad) : std::string(".")) + "\\Atmos Room Panner\\";
    std::error_code ec;
    fs::create_directories(gDataDir + "sounds", ec);
    const std::string cur = gDataDir + "log.txt", old = gDataDir + "log-previous.txt";
    fs::remove(old, ec); fs::rename(cur, old, ec);   // keep the last run's log too
    gLogPath = cur;
    { std::ofstream f(cur, std::ios::trunc | std::ios::binary); }
}

// ---------------- audio ---------------------------------------------------------------
static uint32_t rngState = 22222u;
static float White() {
    rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5;
    return (rngState / 2147483648.0f) - 1.0f;
}
static float b0, b1, b2, b3, b4, b5, b6;
static float Pink() {  // Paul Kellett pink noise filter
    float w = White();
    b0 = 0.99886f * b0 + w * 0.0555179f;  b1 = 0.99332f * b1 + w * 0.0750759f;
    b2 = 0.96900f * b2 + w * 0.1538520f;  b3 = 0.86650f * b3 + w * 0.3104856f;
    b4 = 0.55000f * b4 + w * 0.5329522f;  b5 = -0.7616f * b5 - w * 0.0168980f;
    float p = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362f;
    b6 = w * 0.115926f;
    return p * 0.11f;
}

// ---------------- sounds ---------------------------------------------------------------
struct Wav { std::string name; std::vector<float> s; };
static std::vector<Wav> gWavs;

// Reads PCM 16/24/32-bit or 32-bit float WAV, mixes to mono, resamples to 48 kHz. Level is left exactly as in the file.
static bool LoadWav(const std::string& path, std::vector<float>& out) {
    std::ifstream in(path, std::ios::binary);
    std::vector<unsigned char> d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (d.size() < 44 || memcmp(&d[0], "RIFF", 4) || memcmp(&d[8], "WAVE", 4)) return false;
    auto u16 = [&](size_t o) { return (unsigned)(d[o] | (d[o + 1] << 8)); };
    auto u32 = [&](size_t o) { return (uint32_t)d[o] | ((uint32_t)d[o + 1] << 8) | ((uint32_t)d[o + 2] << 16) | ((uint32_t)d[o + 3] << 24); };
    unsigned tag = 0, ch = 0, bits = 0; uint32_t rate = 0; size_t dOff = 0, dLen = 0;
    for (size_t o = 12; o + 8 <= d.size();) {
        uint32_t len = u32(o + 4);
        if (!memcmp(&d[o], "fmt ", 4) && o + 8 + 16 <= d.size()) {
            tag = u16(o + 8); ch = u16(o + 10); rate = u32(o + 12); bits = u16(o + 22);
            if (tag == 0xFFFE && o + 8 + 26 <= d.size()) tag = u16(o + 8 + 24);
        } else if (!memcmp(&d[o], "data", 4)) { dOff = o + 8; dLen = std::min<size_t>(len, d.size() - dOff); break; }
        o += 8 + (size_t)len + (len & 1);
    }
    size_t bpS = bits / 8;
    if (!ch || !rate || !dOff || !bpS) return false;
    size_t frames = dLen / (bpS * ch);
    if (!frames) return false;
    std::vector<float> m(frames);
    for (size_t f = 0; f < frames; ++f) {
        float sum = 0;
        for (unsigned c = 0; c < ch; ++c) {
            const unsigned char* q = &d[dOff + (f * ch + c) * bpS];
            float v;
            if (tag == 3 && bits == 32) { float x; memcpy(&x, q, 4); v = x; }
            else if (tag == 1 && bits == 16) v = (int16_t)(q[0] | (q[1] << 8)) / 32768.f;
            else if (tag == 1 && bits == 24) v = (int32_t)(((uint32_t)q[0] << 8) | ((uint32_t)q[1] << 16) | ((uint32_t)q[2] << 24)) / 2147483648.f;
            else if (tag == 1 && bits == 32) v = (int32_t)((uint32_t)q[0] | ((uint32_t)q[1] << 8) | ((uint32_t)q[2] << 16) | ((uint32_t)q[3] << 24)) / 2147483648.f;
            else return false;
            sum += v;
        }
        m[f] = sum / ch;
    }
    if (rate != 48000) {
        size_t n = (size_t)((double)m.size() * 48000.0 / rate);
        std::vector<float> r(n);
        for (size_t i = 0; i < n; ++i) {
            double pos = (double)i * rate / 48000.0; size_t i0 = (size_t)pos; double fr = pos - (double)i0;
            float a = m[std::min(i0, m.size() - 1)], b = m[std::min(i0 + 1, m.size() - 1)];
            r[i] = a + (b - a) * (float)fr;
        }
        m.swap(r);
    }
    float pk = 0; for (float v : m) pk = std::max(pk, std::fabs(v));
    if (pk < 1e-6f) return false;
    out.swap(m);
    return !out.empty();
}

static float hPh, hLp, hT; static size_t filePos; static int lastSound = -1;
static float NextSample(int snd, uint64_t n) {
    if (snd != lastSound) { lastSound = snd; filePos = 0; }
    if (snd == 0) {   // 0.3 s noise, 0.2 s silence, 5 ms fades
        uint32_t ph = (uint32_t)(n % 24000);
        float env = ph < 14400 ? std::min(1.f, std::min(ph, 14400 - ph) / 240.f) : 0.f;
        return Pink() * env;
    }
    if (snd == 2) return Pink();
    if (snd == 1) {   // helicopter: pulsing low-passed noise + low thump + engine whine
        hPh += 11.f / 48000.f; if (hPh >= 1.f) hPh -= 1.f;
        float e = 0.5f + 0.5f * sinf(6.2831853f * hPh); e = e * e * e;
        hLp += 0.08f * (White() - hLp);
        hT += 55.f / 48000.f; if (hT >= 1.f) hT -= 1.f;
        float whine = sinf(6.2831853f * 380.f * (float)(n % 48000) / 48000.f);
        return hLp * e * 3.0f + sinf(6.2831853f * hT) * e * 0.6f + whine * 0.04f;
    }
    size_t k = (size_t)(snd - 3);
    if (k < gWavs.size()) {
        const std::vector<float>& w = gWavs[k].s;
        float v = w[filePos]; if (++filePos >= w.size()) filePos = 0;
        return v;   // WAV plays at the file's own level (no scaling)
    }
    return 0.f;
}

// ---------------- fixed 7.1.4 bed channels (diagnostic: no moving object, no position) ----
// Two-layer mode: the sound is split between a floor-layer object (height 0) and a ceiling-layer object (height 1)
// whose horizontal reach is shrunk to UPPER, because bleed into the surrounds started outside that zone.
static std::atomic<int>   gLayers{1};
static const float UPPER = 0.52f;   // fixed: where the top speakers sit; smaller spreads the sound over all heights, larger bleeds into the surrounds
static std::atomic<int> gBed{-1};       // -1 = normal moving object; 0..10 = play noise bursts on this one fixed channel only
static std::atomic<int> gBedMask{0};    // bit i set when bed channel i could be opened on this device
static const int NBED = 11;
static const AudioObjectType BEDT[NBED] = {
    AudioObjectType_FrontLeft, AudioObjectType_FrontRight, AudioObjectType_FrontCenter,
    AudioObjectType_SideLeft, AudioObjectType_SideRight, AudioObjectType_BackLeft, AudioObjectType_BackRight,
    AudioObjectType_TopFrontLeft, AudioObjectType_TopFrontRight, AudioObjectType_TopBackLeft, AudioObjectType_TopBackRight};

static int AudioMain() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ComPtr<IMMDeviceEnumerator> en;
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en));
    if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "%s failed (HRESULT 0x%08lX)", "Creating the audio device list", (unsigned long)hr); return 1; }
    ComPtr<IMMDevice> dev;
    hr = en->GetDefaultAudioEndpoint(eRender, eConsole, &dev);
    if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "%s failed (HRESULT 0x%08lX)", "Finding the default audio device", (unsigned long)hr); return 1; }

    ComPtr<ISpatialAudioClient> sac;
    hr = dev->Activate(__uuidof(ISpatialAudioClient), CLSCTX_INPROC_SERVER, nullptr,
                       reinterpret_cast<void**>(sac.GetAddressOf()));
    if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "%s failed (HRESULT 0x%08lX)", "Opening spatial audio on the default device", (unsigned long)hr); return 1; }

    WAVEFORMATEX fmt = {};
    fmt.wFormatTag = WAVE_FORMAT_IEEE_FLOAT; fmt.nChannels = 1; fmt.nSamplesPerSec = 48000;
    fmt.wBitsPerSample = 32; fmt.nBlockAlign = 4; fmt.nAvgBytesPerSec = 48000 * 4; fmt.cbSize = 0;
    hr = sac->IsAudioObjectFormatSupported(&fmt);
    if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "%s failed (HRESULT 0x%08lX)", "Checking the sound format", (unsigned long)hr); return 1; }

    UINT32 maxDyn = 0;
    sac->GetMaxDynamicObjectCount(&maxDyn);
    gDyn = (int)maxDyn;
    if (maxDyn == 0) {   // spatial sound not enabled on the default device
        gState = 2;
        Log(2, "Spatial sound is off for the default output device. Open Windows Sound settings, pick your HDMI device, set Spatial sound to Dolby Atmos for home theater, then quit and start this app again.");
        return 1;
    }

    HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    SpatialAudioObjectRenderStreamActivationParams p = {};
    p.ObjectFormat = &fmt;
    AudioObjectType nativeMask = AudioObjectType_None;
    sac->GetNativeStaticObjectTypeMask(&nativeMask);
    UINT32 want = 0;
    for (int i = 0; i < NBED; ++i) if ((UINT32)nativeMask & (UINT32)BEDT[i]) want |= (UINT32)BEDT[i];
    p.StaticObjectTypeMask = (AudioObjectType)want;   // the fixed channels this device offers (for the channel test)
    p.MinDynamicObjectCount = 0;
    p.MaxDynamicObjectCount = 2;
    p.Category = AudioCategory_GameEffects;
    p.EventHandle = ev;
    p.NotifyObject = nullptr;

    PROPVARIANT pv; PropVariantInit(&pv);
    pv.vt = VT_BLOB; pv.blob.cbSize = sizeof(p); pv.blob.pBlobData = reinterpret_cast<BYTE*>(&p);

    ComPtr<ISpatialAudioObjectRenderStream> stream;
    hr = sac->ActivateSpatialAudioStream(&pv, __uuidof(ISpatialAudioObjectRenderStream),
                                         reinterpret_cast<void**>(stream.GetAddressOf()));
    if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "%s failed (HRESULT 0x%08lX)", "Starting the spatial audio stream", (unsigned long)hr); return 1; }
    hr = stream->Start();
    if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "%s failed (HRESULT 0x%08lX)", "Starting playback", (unsigned long)hr); return 1; }
    gState = 1;
    Log(0, "Connected: spatial audio is running, %u dynamic objects available.", (unsigned)maxDyn);

    ComPtr<ISpatialAudioObject> obj, obj2;   // obj: floor layer (or the single object), obj2: ceiling layer
    ComPtr<ISpatialAudioObject> bedObj[NBED];
    bool bedInit = false;
    uint64_t n = 0;  // sample counter for the on/off burst pattern
    while (true) {
        if (WaitForSingleObject(ev, 1000) != WAIT_OBJECT_0) continue;
        UINT32 avail = 0, frames = 0;
        hr = stream->BeginUpdatingAudioObjects(&avail, &frames);
        if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "Audio update failed (HRESULT 0x%08lX). The audio device may have changed or been unplugged. Quit and start the app again.", (unsigned long)hr); break; }

        if (!obj && avail > 0) {
            hr = stream->ActivateSpatialAudioObject(AudioObjectType_Dynamic, &obj);
            if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "Could not create the sound object (HRESULT 0x%08lX).", (unsigned long)hr); stream->EndUpdatingAudioObjects(); break; }
            --avail;
        }
        if (obj && !obj2 && avail > 0) {
            if (SUCCEEDED(stream->ActivateSpatialAudioObject(AudioObjectType_Dynamic, &obj2))) --avail;
        }
        if (!bedInit) {   // open the fixed channels once; they stay silent unless the channel test picks one
            int mask = 0;
            for (int i = 0; i < NBED; ++i)
                if (((UINT32)p.StaticObjectTypeMask & (UINT32)BEDT[i]) && SUCCEEDED(stream->ActivateSpatialAudioObject(BEDT[i], &bedObj[i]))) mask |= 1 << i;
            gBedMask = mask; bedInit = true;
            { int cnt = 0; for (int q = 0; q < NBED; ++q) cnt += (mask >> q) & 1; Log(0, "Fixed channels available for the channel test: %d of %d.", cnt, NBED); }
        }
        const int bed = gBed.load();
        const bool on = gPlay.load(); const int snd = gSound.load();
        const float gain = std::clamp(gGainA.load(), 0.f, 0.6f);
        const float g = snd >= 3 ? 1.f : gain;   // WAV files bypass the overall gain; other sounds keep it
        {
            std::vector<float> src(frames, 0.f);   // one copy of the sound, sent to both layers with different gains
            if (on && bed < 0) for (UINT32 i = 0; i < frames; ++i) src[i] = NextSample(snd, n + i) * g;
            const float x = std::clamp(gX.load(), -1.f, 1.f);
            const float y = std::clamp(gY.load(), -1.f, 1.f);
            const float z = std::clamp(gZ.load(), 0.f, 1.f);
            const float cy = std::clamp(gCY.load(), -1.f, 1.f);
            const float sc = std::clamp(gScaleA.load(), 0.1f, 5.f);
            const bool two = gLayers.load() != 0 && obj2;
            const float U = UPPER;
            const float gUp = two ? std::sin(z * 1.5707963f) : 0.f, gDn = two ? std::cos(z * 1.5707963f) : 1.f;   // equal-power split
            auto fill = [&](ComPtr<ISpatialAudioObject>& ob, float mul, float px, float py, float pz) {
                if (!ob) return;
                BYTE* bf = nullptr; UINT32 by = 0;
                if (FAILED(ob->GetBuffer(&bf, &by)) || !bf) return;
                float* o = reinterpret_cast<float*>(bf);
                UINT32 c = std::min<UINT32>(frames, by / 4);
                for (UINT32 i = 0; i < c; ++i) o[i] = src[i] * mul;
                ob->SetPosition(px, py, pz);   // winX, winY (up), winZ (towards the back)
                ob->SetVolume(1.0f);
            };
            if (two) {
                fill(obj,  gDn, x * sc,     0.f,  -y * sc);        // floor layer: full width, ear level
                fill(obj2, gUp, x * U * sc, 1.f * sc, -cy * U * sc);   // ceiling layer: kept inside the clean zone
            } else {
                fill(obj, 1.f, x * sc, z * sc, -y * sc);            // one object, as before
                fill(obj2, 0.f, 0.f, 0.f, 0.f);
            }
        }
        for (int k = 0; k < NBED; ++k) {
            if (!bedObj[k]) continue;
            BYTE* b2 = nullptr; UINT32 by2 = 0;
            if (SUCCEEDED(bedObj[k]->GetBuffer(&b2, &by2)) && b2) {
                float* o2 = reinterpret_cast<float*>(b2);
                UINT32 c2 = std::min<UINT32>(frames, by2 / 4);
                for (UINT32 i = 0; i < c2; ++i) o2[i] = (on && bed == k) ? NextSample(0, n + i) * gain : 0.f;   // noise bursts on the chosen channel
                bedObj[k]->SetVolume(1.0f);
            }
        }
        n += frames;
        hr = stream->EndUpdatingAudioObjects();
        if (FAILED(hr)) { gHr = hr; gState = 3; Log(2, "Audio update failed (HRESULT 0x%08lX).", (unsigned long)hr); break; }
    }
    stream->Stop();
    return 1;
}

// ---------------- tiny local web server ----------------------------------------------
static std::string ExeDir() {
    char path[MAX_PATH]; GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string s(path); return s.substr(0, s.find_last_of("\\/") + 1);
}
// The folder the Sounds folder button opens: the sounds folder next to the exe when it can be written to (the unzipped download),
// otherwise the one in %AppData% (for example when the app is installed in Program Files).
static std::string SoundsFolderToOpen() {
    namespace fs = std::filesystem; std::error_code ec;
    const std::string d = ExeDir() + "sounds";
    fs::create_directories(d, ec);
    const std::string t = d + "\\.write-test";
    { std::ofstream o(t, std::ios::binary); if (o) { o.close(); fs::remove(t, ec); return d; } }
    return gDataDir + "sounds";
}
static std::string ReadFile(const std::string& f) {
    std::ifstream in(f, std::ios::binary); std::stringstream ss; ss << in.rdbuf(); return ss.str();
}
static void LoadSoundsFrom(const std::string& folder) {
    namespace fs = std::filesystem;
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        std::string ext = it->path().extension().string();
        for (char& c : ext) c = (char)tolower((unsigned char)c);
        if (ext != ".wav") continue;
        Wav w; w.name = it->path().filename().string();
        if (w.name.rfind("._", 0) == 0) continue;   // macOS leftovers, not real sounds
        {   // the same file name in both sounds folders is listed once (the AppData folder is read first)
            std::string lo = w.name; for (char& c : lo) c = (char)tolower((unsigned char)c);
            bool dup = false;
            for (const Wav& o : gWavs) { std::string on = o.name; for (char& c : on) c = (char)tolower((unsigned char)c); if (on == lo) { dup = true; break; } }
            if (dup) { Log(0, "Skipped duplicate: %s (already loaded from another sounds folder)", w.name.c_str()); continue; }
        }
        if (LoadWav(it->path().string(), w.s)) { Log(0, "Loaded sound: %s", w.name.c_str()); gWavs.push_back(std::move(w)); }
        else Log(1, "Skipped (unsupported WAV): %s. Use 16, 24 or 32-bit PCM or 32-bit float.", w.name.c_str());
    }
}
static void LoadSounds() {
    Log(0, "Sounds folder: %ssounds  (WAV files you put there are loaded when the app starts)", gDataDir.c_str());
    LoadSoundsFrom(gDataDir + "sounds");
    LoadSoundsFrom(ExeDir() + "sounds");
}
static std::string QueryVal(const std::string& q, const std::string& key) {
    size_t p = 0;
    while (p < q.size()) {
        size_t e = q.find('&', p); if (e == std::string::npos) e = q.size();
        std::string kv = q.substr(p, e - p); size_t eq = kv.find('=');
        if (eq != std::string::npos && kv.substr(0, eq) == key) return kv.substr(eq + 1);
        p = e + 1;
    }
    return "";
}
static void Reply(SOCKET c, const char* status, const char* type, const std::string& body) {
    std::string h = std::string("HTTP/1.1 ") + status + "\r\nContent-Type: " + type +
        "\r\nContent-Length: " + std::to_string(body.size()) +
        "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
    send(c, h.data(), (int)h.size(), 0);
    if (!body.empty()) send(c, body.data(), (int)body.size(), 0);
}
static std::atomic<ULONGLONG> gByeAt{0};   // set when the page says it was closed; any later request cancels it (page reload)

static void HttpServer() {
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
    SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    int one = 1; setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);   // this PC only
    if (bind(ls, (sockaddr*)&a, sizeof(a)) != 0 || listen(ls, 16) != 0) {
        Log(2, "Could not listen on port %d. Another program is using it. Quit that program and start this app again.", PORT); return;
    }
    while (true) {
        SOCKET c = accept(ls, nullptr, nullptr);
        if (c == INVALID_SOCKET) continue;
        char buf[4096]; int r = recv(c, buf, sizeof(buf) - 1, 0);
        if (r <= 0) { closesocket(c); continue; }
        buf[r] = 0;
        std::string req(buf), target;
        if (req.rfind("GET ", 0) == 0) target = req.substr(4, req.find(' ', 4) - 4);
        std::string path = target, query;
        size_t qm = target.find('?');
        if (qm != std::string::npos) { path = target.substr(0, qm); query = target.substr(qm + 1); }

        if (path != "/bye") gByeAt = 0;   // the page is still there (or came back after a reload)
        if (path == "/bye") {   // the page was closed: stop the sound now, quit unless the page comes back within a few seconds
            gPlay = false; gByeAt = GetTickCount64();
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/" || path == "/index.html") {
            Reply(c, "200 OK", "text/html; charset=utf-8", std::string((const char*)kPage, kPageLen));
        } else if (path == "/pos") {
            gX = (float)atof(QueryVal(query, "x").c_str());
            gY = (float)atof(QueryVal(query, "y").c_str());
            gZ = (float)atof(QueryVal(query, "z").c_str());
            { std::string c = QueryVal(query, "cy"); gCY = c.empty() ? gY.load() : (float)atof(c.c_str()); }
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/play") {
            gPlay = QueryVal(query, "on") == "1";
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/sounds") {
            std::string j = "[\"Noise bursts\",\"Helicopter\",\"Steady noise\"";
            for (const Wav& w : gWavs) j += ",\"" + w.name + "\"";
            Reply(c, "200 OK", "application/json", j + "]");
        } else if (path == "/sound") {
            gSound = atoi(QueryVal(query, "i").c_str());
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/vol") {
            gGainA = (float)atof(QueryVal(query, "v").c_str());
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/scale") {
            gScaleA = (float)atof(QueryVal(query, "v").c_str());
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/layers") {
            gLayers = atoi(QueryVal(query, "v").c_str()) != 0 ? 1 : 0;
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/bed") {
            int v = atoi(QueryVal(query, "i").c_str());
            gBed = v < 0 ? -1 : (v >= NBED ? NBED - 1 : v);
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/log") {
            std::string t; { std::lock_guard<std::mutex> lk(gLogMu); t = gLogText; }
            gSeen = gIssues.load();   // opening the log clears the red dot
            Reply(c, "200 OK", "application/json", "{\"path\":\"" + JsonEsc(gLogPath) + "\",\"text\":\"" + JsonEsc(t) + "\"}");
        } else if (path == "/openlog") {
            ShellExecuteA(nullptr, "open", gLogPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/opensounds") {
            ShellExecuteA(nullptr, "open", SoundsFolderToOpen().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            Reply(c, "200 OK", "text/plain", "ok");
        } else if (path == "/quit") {
            Reply(c, "200 OK", "text/plain", "ok"); closesocket(c);
            Log(0, "Quit from the page.");
            ExitProcess(0);
        } else if (path == "/status") {
            std::string j = "{\"state\":" + std::to_string(gState.load()) +
                ",\"dynamic\":" + std::to_string(gDyn.load()) +
                ",\"hr\":" + std::to_string(gHr.load()) +
                ",\"bedmask\":" + std::to_string(gBedMask.load()) +
                ",\"issues\":" + std::to_string(gIssues.load()) +
                ",\"seen\":" + std::to_string(gSeen.load()) +
                ",\"play\":" + (gPlay.load() ? "true" : "false") + "}";
            Reply(c, "200 OK", "application/json", j);
        } else {
            Reply(c, "404 Not Found", "text/plain", "not found");
        }
        closesocket(c);
    }
}

int main() {
    FreeConsole();   // no console window (the log is in the page and in %AppData%\\Atmos Room Panner)
    HANDLE once = CreateMutexA(nullptr, TRUE, "AtmosRoomPanner_single_instance");
    const std::string url = "http://localhost:" + std::to_string(PORT);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {   // already running: just show its page
        ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return 0;
    }
    (void)once;
    InitLog();
    Log(0, "Atmos Room Panner started. Log file: %s", gLogPath.c_str());
    LoadSounds();
    std::thread(HttpServer).detach();
    std::thread([]() {   // quit when the page has been closed and did not come back
        while (true) {
            Sleep(500);
            ULONGLONG t = gByeAt.load();
            if (t && GetTickCount64() - t > 4000) { Log(0, "Page closed: sound stopped, app quit."); ExitProcess(0); }
        }
    }).detach();
    Log(0, "Page: %s", url.c_str());
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    AudioMain();
    Log(1, "Audio is not running (state %d). Read the message above, fix it, then quit and start the app again.", gState.load());
    while (true) Sleep(1000);   // keep the page and log reachable; quit with the page's Quit button
    return 0;
}
