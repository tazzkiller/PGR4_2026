// Local addition (06/12/2026, issue 43, haptics from scratch): a DualSense's voice coils over USB.
// Over USB the pad is also a 4-channel 48 kHz audio device; its channels 3 and 4 drive its two
// voice coils (left, right). This thread finds that endpoint, opens it in shared mode, keeps 25 ms
// queued and writes the copy of the game's sounds (pgr4_haptics_csp.cpp) there, each family at the
// gain the haptics ask (pgr4_haptics.cpp). Plumbing only: nothing here decides what the pad feels.
// Without that endpoint, a DualSense on Bluetooth gets the same through its report 0x32
// (06/12/2026 21:30).
#include "pgr4_pad_audio.h"

#include "pgr4_haptics_csp.h"

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/input/input.h>  // DualSenseUsbCount
#include <rex/logging.h>

#include <windows.h>
#include <winioctl.h>
#include <bthsdpdef.h>
#include <bluetoothapis.h>
#include <mmreg.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <propsys.h>
#include <SDL3/SDL_hidapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "hid.lib")
#include <cctype>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern std::atomic<bool> g_pgr4_dev;  // pgr4-native draw.cpp: development only (the probe)

// A DualSense linked over USB and Bluetooth at once ignores the USB audio on its coils. Checked
// when one comes over USB, in the menus too (Watch, 20/12/2026, Tazz: « pour le Bluetooth qui
// s'éteint sur la manette DualSense ça ne marche pas »: its audio is opened in a race only), and
// before each opening of its audio; never while the coils play over USB (a HID listing can stall
// their stream).
// Local change (20/12/2026, Tazz: « remettre en place le système qui faisait que quand la DualSense
// se connectait en USB on la retirait du Bluetooth »): back as of 06/12/2026, taken out on
// 07/12/2026 when the coils could play over Bluetooth. A pad left on both links (the switch off, or
// Windows refusing) keeps its coils on its Bluetooth link (report 0x32), its USB endpoint not opened.
REXCVAR_DEFINE_BOOL(pgr4_haptics_native_bt_drop, true, "PGR4",
                    "Haptics: a DualSense on USB also linked over Bluetooth gets its Bluetooth link "
                    "dropped, as a PS5 does when its cable is plugged, and plays all over USB (its "
                    "coils ignore the USB audio otherwise); off: its coils over Bluetooth");

// Local change (06/12/2026 19:55, Tazz: « tu transcris les vibrations BT en son que tu ajoutes pour
// le USB »). Measured on the pad (work/rumblekept_1940.log): while its audio stream runs, a
// DualSense on USB ignores its motor levels (0x01 without 0x02: 10.4 against 10.2 at rest), and
// SDL's 0x03 vibrates but cuts the audio (28.7). So the body's levels are played on the coils as
// the pad's own rumble emulation plays them, measured with its microphone and accelerometer
// (work/rumblespec_1945.log, rumblematch_1950.log, rumblecal_1955.log; tools rumble*.cpp):
// Corrected 06/12/2026 20:30 (Tazz: « à l'arrêt le moteur vibre plus fort en USB qu'en BT »): those
// measurements drove the emulation without SDL's improved rumble bit (bits3 0x04), which
// SDL_RumbleGamepad and the game's trigger packets set (sdl_input_driver.cpp, bytes[38] |= 0x04):
// at the standstill's levels (64, 64) the copy gave 3.08 and 2.63 against the game's mode 1.15 and
// 1.12, as the mode without the bit (2.67) (work/rumblelink_usb_2016.log, SDL's accelerometer, A/B).
// In the game's mode, measured (work/rumblematch2_usb_2019.log, tool rumblematch2.cpp):
// - both sides play 60 Hz (the microphone's peak at 60 Hz for the right side too, none at 120);
// - the left side matches a 60 Hz sine on channel 3, the right side a 60 Hz sine on channel 4,
//   axis by axis (right 64: x 0.189 y 0.402 z 1.310; channel 4 at 0.10: 0.186 0.422 1.304);
// - each level's amplitude (kMotorAmp): the sine's whose accelerometer spread (the mean of the
//   axes) equals the game's mode at that level (levels 1, 4, 16, 64, 128, 255, both runs'
//   mean), linear between them, 0 at 0; the level is the report's byte (value >> 8), as SDL sends;
// - both sines in phase: checked A/B against the game's mode, both sides and each alone
//   (work/rumblecheck_usb_2023.log): 64/64 1.06 and 1.05 against 1.14 and 1.13, 1/1 0.68 against
//   0.71, 255/255 2.60 against 2.88, alone within 10 %; in opposition the x axis triples;
// - over Bluetooth the game's mode answers as over USB within 20 % on x and z (64/64: z 2.21
//   against 2.24; work/rumblelink_bt_2030.log);
// - added to the game's sounds, the sum held to the endpoint's range (counted in the probe).

// Local addition (06/12/2026 21:30, Tazz: « tu mets tout en place direct »): the coils over
// Bluetooth. A DualSense on Bluetooth plays its coils from its output report 0x32 (the layout of
// SAxense, egormanga/SAxense SAxense.c, and of Forza-Horizon-DualSense-Python device.py), measured
// on Windows with this pad (work/btcoils_2107.log, work/btcoils2_2125.log, tools btcoils*.cpp):
// - 142 bytes with its ID (its descriptor: one output value of 8 bits x 141); [1] the sequence in
//   the high nibble; 0x91 7 {FE 0 0 0 0 FF counter}; 0x92 64 then 32 stereo frames, signed 8 bits
//   (left first), 3000 Hz; a CRC-32 seeded with the byte 0xA2 over all before it, little-endian;
//   one report every 32 / 3000 s; all 9,740 writes went through, 0.27 ms each on average;
// - it plays only after an effect report with enable bits 0x01 and motor levels 0 (not after the
//   game's 0x03): while it plays the pad's rumble emulation is off, so the body's levels go to the
//   coils as on USB (pgr4_haptics.cpp sends levels 0 then);
// - its strength: the same amplitude moves the pad as on USB (each level's matched amplitude,
//   Bluetooth over USB: 0.91 to 1.15), so the same mix goes out, as 8 bits the way ffmpeg converts
//   float (audioconvert.c: lrintf(x x 128)), past the range counted;
// - 48 kHz to 3000 Hz as ffmpeg does it, which SAxense's README uses (ffmpeg -ar 3000): its default
//   filter (libswresample options.c: filter_size 32, Kaiser, beta 9; resample.c resample_init:
//   cutoff 0.97, factor = 3000 x 0.97 / 48000, length ceil(32 / factor) rounded up to even = 528;
//   one phase, the ratio being exactly 1/16; build_filter: sinc x I0(beta sqrt(1 - w^2)), normalized
//   to a sum of 1); nothing above 1455 Hz reaches the coils over Bluetooth;
// - delay: a tone felt 55 ms after its first report (four of five runs; the game's rumble path
//   77 ms); after the last report of zeros the pad still moved 170-230 ms, so reports of zeros are
//   sent before the stream stops.

namespace pgr4_pad_audio {
namespace {

// The measured level -> amplitude in the game's mode (rumblematch2_usb_2019.log and
// rumblelink_usb_2016.log, by the accelerometer).
struct MotorPoint {
  int level;
  float amp[2];  // left: 60 Hz on channel 3; right: 60 Hz on channel 4
};
constexpr MotorPoint kMotorAmp[] = {
    {0, {0.0f, 0.0f}},       {1, {0.0954f, 0.0442f}}, {4, {0.1005f, 0.0405f}},
    {16, {0.134f, 0.0493f}}, {64, {0.1936f, 0.102f}}, {128, {0.2206f, 0.1727f}},
    {255, {0.555f, 0.2445f}},
};
// Over Bluetooth: the same matching in report 0x32, 60 Hz on each side's
// channel alone against the rumble emulation at the game's bits, two runs alternated, their mean
// (work/btcoils2_2125.log, tool btcoils2.cpp); 1.0 = the 8-bit full scale.
constexpr MotorPoint kMotorAmpBt[] = {
    {0, {0.0f, 0.0f}},          {1, {0.1081f, 0.0401f}},   {4, {0.1154f, 0.0420f}},
    {16, {0.1407f, 0.0509f}},   {64, {0.2060f, 0.1060f}},  {128, {0.2374f, 0.1805f}},
    {255, {0.6406f, 0.2419f}},
};
template <size_t N>
float TableAmp(const MotorPoint (&table)[N], int side, uint16_t value) {
  const int level = value >> 8;
  if (level <= 0) return 0.0f;
  for (size_t i = 1; i < N; ++i) {
    const MotorPoint& a = table[i - 1];
    const MotorPoint& b = table[i];
    if (level <= b.level) {
      if (a.level == 0) return b.amp[side];  // the emulation starts at its level 1's
      const float t = float(level - a.level) / float(b.level - a.level);
      return a.amp[side] + (b.amp[side] - a.amp[side]) * t;
    }
  }
  return table[N - 1].amp[side];
}
float MotorAmp(int side, uint16_t value, bool bt) {
  return bt ? TableAmp(kMotorAmpBt, side, value) : TableAmp(kMotorAmp, side, value);
}

// ---- Bluetooth ----
// ffmpeg's default 48 kHz -> 3000 Hz filter (see the coils over Bluetooth above): build_filter's phase 0.
constexpr int kBtDecim = 16, kBtTaps = 528, kBtFrames = 32;
constexpr double kBtRate = 3000.0, kBtPeriod = kBtFrames / kBtRate;
double BesselI0(double x) {  // the modified Bessel function of the first kind, order 0 (its series)
  double sum = 1.0, term = 1.0;
  for (int k = 1; k < 200; ++k) {
    term *= (x / (2.0 * k)) * (x / (2.0 * k));
    sum += term;
    if (term < sum * 1e-16) break;
  }
  return sum;
}
const std::vector<float>& BtFilter() {
  static const std::vector<float> h = [] {
    const double factor = kBtRate * 0.97 / 48000.0, beta = 9.0, pi = 3.14159265358979323846;
    const int center = (kBtTaps - 1) / 2;
    std::vector<double> y(kBtTaps);
    double norm = 0.0;
    for (int i = 0; i < kBtTaps; ++i) {
      const double x = pi * double(i - center) * factor;
      double v = x == 0.0 ? 1.0 : std::sin(x) / x;
      const double w = 2.0 * x / (factor * kBtTaps * pi);
      v *= BesselI0(beta * std::sqrt(std::max(1.0 - w * w, 0.0)));
      y[i] = v;
      norm += v;
    }
    std::vector<float> out(kBtTaps);
    for (int i = 0; i < kBtTaps; ++i) out[i] = float(y[i] / norm);
    return out;
  }();
  return h;
}
uint32_t Crc32(uint32_t crc, const uint8_t* p, size_t n) {
  crc = ~crc;
  while (n--) {
    crc ^= *p++;
    for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}
// Report 0x32's bytes with its ID, from the pad's descriptor (its output value and button caps of
// that ID); 0 if unread.
int BtReportSize(const char* path) {
  HANDLE h = CreateFileA(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
  if (h == INVALID_HANDLE_VALUE) return 0;
  PHIDP_PREPARSED_DATA pp = nullptr;
  int bits = 0;
  if (HidD_GetPreparsedData(h, &pp)) {
    HIDP_CAPS caps = {};
    HidP_GetCaps(pp, &caps);
    USHORT nv = caps.NumberOutputValueCaps;
    std::vector<HIDP_VALUE_CAPS> vc(nv);
    if (nv && HidP_GetValueCaps(HidP_Output, vc.data(), &nv, pp) == HIDP_STATUS_SUCCESS)
      for (USHORT i = 0; i < nv; ++i)
        if (vc[i].ReportID == 0x32) {
          const int count = vc[i].IsRange ? vc[i].Range.UsageMax - vc[i].Range.UsageMin + 1 : 1;
          bits += vc[i].BitSize * std::max<int>(vc[i].ReportCount, count);
        }
    USHORT nb = caps.NumberOutputButtonCaps;
    std::vector<HIDP_BUTTON_CAPS> bc(nb);
    if (nb && HidP_GetButtonCaps(HidP_Output, bc.data(), &nb, pp) == HIDP_STATUS_SUCCESS)
      for (USHORT i = 0; i < nb; ++i)
        if (bc[i].ReportID == 0x32) bits += bc[i].IsRange ? bc[i].Range.UsageMax - bc[i].Range.UsageMin + 1 : 1;
    HidD_FreePreparsedData(pp);
  }
  CloseHandle(h);
  return bits ? bits / 8 + 1 : 0;
}

double Now() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
const PROPERTYKEY kFriendlyName = {{0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14};

struct Shared {
  std::mutex m;
  int pad = -1;            // the DualSense served (the first that asks)
  double want_t = -1.0;    // the last tick that asked
  float gain[pgr4_csp::kFams] = {};
  uint16_t motor[2] = {};  // the body's motors on the coils: low (left), high (right)
  std::atomic<bool> ready{false};
  // The endpoint and the probe (under m).
  std::string name, error, seen, both, drop_last;
  uint32_t ch = 0, rate = 0;
  bool flt = false, found = false;
  // both_bt: the Bluetooth openings for a pad on both links (since the start).
  uint32_t both_checks = 0, both_found = 0, both_bt = 0;
  // Bluetooth links dropped, left there all the same, other devices lost with them (since the start).
  uint32_t drops = 0, drop_fails = 0, others_lost = 0;
  uint64_t frames = 0;
  uint32_t blocks = 0, underruns = 0, clipped = 0, opens = 0, losses = 0;
  float peak[2] = {}, pad_min = 1e9f, pad_max = 0.0f;
  double sq[2] = {};
  uint64_t sq_n = 0;
  // The body's motors on the coils: blocks with a motor on, the levels and amplitudes at most, samples
  // past the range while a motor played.
  uint32_t motor_blocks = 0, motor_clipped = 0;
  uint16_t motor_max[2] = {};
  float motor_amp_max[2] = {};
  pgr4_csp::Stats st;
  // The coils over Bluetooth: the link served (Bluetooth), its report's size, the reports written,
  // refused, written 5 ms past their time, the stream's restarts after 100 ms behind, the write
  // times, 8-bit samples past the range, streams lost (3 s without a write going through), the
  // last error.
  bool bt = false;
  int bt_size = 0;
  uint32_t bt_reports = 0, bt_failed = 0, bt_late = 0, bt_resync = 0, bt_clipped = 0;
  double bt_wsum = 0.0, bt_wmax = 0.0;
  std::string bt_error;
} g;
std::atomic<bool> g_started{false};

// The MAC of a DualSense linked over USB and Bluetooth at once (lower-case hex, no colons), empty
// if none. Opens nothing unless a DualSense is over Bluetooth. hidapi kept initialized once
// started (SDL's count of users is not atomic: no SDL_hid_exit while the joysticks may use it).
bool HidReady() {
  static const bool hid = SDL_hid_init() == 0;
  return hid;
}
std::string DualSenseOnBoth() {
  if (!HidReady()) return {};
  std::vector<std::string> bt, usb;
  SDL_hid_device_info* list = SDL_hid_enumerate(0x054C, 0);
  for (SDL_hid_device_info* d = list; d; d = d->next) {
    if (d->product_id != 0x0CE6 && d->product_id != 0x0DF2) continue;  // DualSense, DualSense Edge
    if (d->bus_type == SDL_HID_API_BUS_BLUETOOTH && d->serial_number) {
      std::string mac;
      for (const wchar_t* w = d->serial_number; *w; ++w) {
        const wchar_t c = *w;
        if ((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f')) mac += char(c);
        else if (c >= L'A' && c <= L'F') mac += char(c - L'A' + L'a');
      }
      if (mac.size() == 12) bt.push_back(mac);
    } else if (d->bus_type == SDL_HID_API_BUS_USB && d->path) {
      usb.push_back(d->path);
    }
  }
  SDL_hid_free_enumeration(list);
  if (bt.empty()) return {};
  for (const std::string& path : usb) {
    SDL_hid_device* h = SDL_hid_open_path(path.c_str());
    if (!h) continue;
    unsigned char r[64] = {0x09};
    const int n = SDL_hid_get_feature_report(h, r, sizeof(r));
    SDL_hid_close(h);
    if (n < 7) continue;
    const std::string mac =
        fmt::format("{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}", r[6], r[5], r[4], r[3], r[2], r[1]);
    if (std::find(bt.begin(), bt.end(), mac) != bt.end()) return mac;
  }
  return {};
}

// Windows' Bluetooth API, loaded when first needed: nothing imported at link time, so a system
// without it (or Wine/Proton with a partial one) still starts; there its coils stay on Bluetooth.
struct BtApi {
  decltype(&BluetoothFindFirstRadio) first_radio = nullptr;
  decltype(&BluetoothFindNextRadio) next_radio = nullptr;
  decltype(&BluetoothFindRadioClose) radio_close = nullptr;
  decltype(&BluetoothFindFirstDevice) first_dev = nullptr;
  decltype(&BluetoothFindNextDevice) next_dev = nullptr;
  decltype(&BluetoothFindDeviceClose) dev_close = nullptr;
  bool ok = false;
};
const BtApi& Bt() {
  static const BtApi api = [] {
    BtApi a;
    const HMODULE m = LoadLibraryW(L"bthprops.cpl");
    if (!m) return a;
    a.first_radio = reinterpret_cast<decltype(a.first_radio)>(GetProcAddress(m, "BluetoothFindFirstRadio"));
    a.next_radio = reinterpret_cast<decltype(a.next_radio)>(GetProcAddress(m, "BluetoothFindNextRadio"));
    a.radio_close = reinterpret_cast<decltype(a.radio_close)>(GetProcAddress(m, "BluetoothFindRadioClose"));
    a.first_dev = reinterpret_cast<decltype(a.first_dev)>(GetProcAddress(m, "BluetoothFindFirstDevice"));
    a.next_dev = reinterpret_cast<decltype(a.next_dev)>(GetProcAddress(m, "BluetoothFindNextDevice"));
    a.dev_close = reinterpret_cast<decltype(a.dev_close)>(GetProcAddress(m, "BluetoothFindDeviceClose"));
    a.ok = a.first_radio && a.next_radio && a.radio_close && a.first_dev && a.next_dev && a.dev_close;
    return a;
  }();
  return api;
}
// Every paired Bluetooth device on every radio: its address, connected or not, its name.
struct BtDev {
  uint64_t addr;
  bool connected;
  std::string name;
};
std::vector<BtDev> BtDevices() {
  std::vector<BtDev> out;
  const BtApi& bt = Bt();
  if (!bt.ok) return out;
  BLUETOOTH_DEVICE_SEARCH_PARAMS sp = {};
  sp.dwSize = sizeof(sp);
  sp.fReturnAuthenticated = TRUE;
  sp.fReturnRemembered = TRUE;
  sp.fReturnConnected = TRUE;
  sp.fReturnUnknown = FALSE;
  sp.fIssueInquiry = FALSE;
  sp.hRadio = nullptr;  // all radios
  BLUETOOTH_DEVICE_INFO di = {};
  di.dwSize = sizeof(di);
  HBLUETOOTH_DEVICE_FIND f = bt.first_dev(&sp, &di);
  while (f) {
    std::string n;
    for (const wchar_t* w = di.szName; *w; ++w) n += *w < 0x80 ? char(*w) : '?';
    out.push_back({di.Address.ullLong, di.fConnected != FALSE, n});
    di.dwSize = sizeof(di);
    if (!bt.next_dev(f, &di)) break;
  }
  if (f) bt.dev_close(f);
  return out;
}
// The Bluetooth link of the device at `mac` (12 hex digits) dropped on each radio, as a PS5 does
// with a pad whose cable is plugged: its pairing stays. Says what each radio answered.
std::string DropBluetooth(const std::string& mac) {
  const BtApi& bt = Bt();
  if (!bt.ok) return "no Bluetooth API (bthprops.cpl)";
  uint64_t addr = std::stoull(mac, nullptr, 16);
  constexpr DWORD kDisconnect = CTL_CODE(FILE_DEVICE_BLUETOOTH, 0x03, METHOD_BUFFERED, FILE_ANY_ACCESS);
  BLUETOOTH_FIND_RADIO_PARAMS fp = {};
  fp.dwSize = sizeof(fp);
  HANDLE radio = nullptr;
  HBLUETOOTH_RADIO_FIND f = bt.first_radio(&fp, &radio);
  std::string said;
  int radios = 0;
  while (f && radio) {
    DWORD got = 0;
    const BOOL ok = DeviceIoControl(radio, kDisconnect, &addr, sizeof(addr), nullptr, 0, &got, nullptr);
    said += fmt::format("{}radio {}: {}", radios ? ", " : "", radios + 1,
                        ok ? std::string("dropped") : fmt::format("error {}", GetLastError()));
    ++radios;
    CloseHandle(radio);
    radio = nullptr;
    if (!bt.next_radio(f, &radio)) break;
  }
  if (f) bt.radio_close(f);
  return radios ? said : "no Bluetooth radio";
}

void Main() {
  CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  IMMDeviceEnumerator* en = nullptr;
  CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
                   reinterpret_cast<void**>(&en));
  HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                        TIMER_ALL_ACCESS);
  IAudioClient* client = nullptr;
  IAudioRenderClient* render = nullptr;
  UINT32 buf = 0, chs = 0;
  double fs = 48000.0;
  bool flt = true;
  double fail_t = -10.0;
  std::string both_logged;
  std::vector<float> cl, cr;
  double motor_ph = 0.0;  // the body's motors on the coils: the 60 Hz phase, both coils in phase
  float prev_gain[pgr4_csp::kFams] = {};
  // A DualSense on USB and Bluetooth at once: true while it stays so (its coils then over
  // Bluetooth, its USB endpoint not opened); with pgr4_haptics_native_bt_drop its Bluetooth link
  // dropped first, every other Bluetooth device's state read before and after.
  const auto on_both = [&] {
    std::string mac = DualSenseOnBoth();
    {
      std::lock_guard lock(g.m);
      g.both = mac;
      ++g.both_checks;
      if (!mac.empty()) ++g.both_found;
    }
    if (mac.empty()) {
      both_logged.clear();
      return false;
    }
    if (!REXCVAR_GET(pgr4_haptics_native_bt_drop)) {
      if (mac != both_logged)
        REXLOG_INFO("PGR4 haptics coils: the DualSense {} is linked over USB and Bluetooth at once; "
                    "its voice coils ignore the USB audio then: served over Bluetooth "
                    "(pgr4_haptics_native_bt_drop off)",
                    mac);
      both_logged = mac;
      return true;
    }
    const uint64_t addr = std::stoull(mac, nullptr, 16);
    const std::vector<BtDev> before = BtDevices();
    const std::string said = DropBluetooth(mac);
    Sleep(1500);  // nothing streams meanwhile: checked before opening only
    const std::vector<BtDev> after = BtDevices();
    const std::string still = DualSenseOnBoth();
    int pad_before = -1, pad_after = -1, others_before = 0, others_after = 0, lost = 0;
    for (const BtDev& d : before) {
      if (d.addr == addr) {
        pad_before = d.connected;
        continue;
      }
      others_before += d.connected;
      bool now_on = false;
      for (const BtDev& e : after)
        if (e.addr == d.addr) now_on = e.connected;
      if (d.connected && !now_on) ++lost;
    }
    for (const BtDev& d : after) {
      if (d.addr == addr) pad_after = d.connected;
      else others_after += d.connected;
    }
    {
      std::lock_guard lock(g.m);
      ++g.drops;
      if (!still.empty()) ++g.drop_fails;
      g.others_lost += lost;
      g.drop_last = said;
      g.both = still;
    }
    REXLOG_INFO("PGR4 haptics coils: the DualSense {} was linked over USB and Bluetooth at once: its "
                "Bluetooth link dropped, as a PS5 does when its cable is plugged ({}); its Bluetooth "
                "link {}->{}, its Bluetooth HID {}; other Bluetooth devices connected {} before, {} "
                "after{}",
                mac, said, pad_before, pad_after,
                still.empty() ? "gone" : "still there: its coils over Bluetooth", others_before,
                others_after, lost ? fmt::format(", {} LOST", lost) : "");
    both_logged = still;
    return !still.empty();
  };
  // The coils over Bluetooth: the pad's Bluetooth HID, its report, the sequence, the next report's
  // time, the 48 kHz signal kept for the filter (its last kBtTaps - 1 samples, then the new ones),
  // the last write that went through.
  SDL_hid_device* bt = nullptr;
  std::vector<uint8_t> bt_rep;
  uint32_t bt_seq = 0;
  double bt_next = 0.0, bt_ok_t = 0.0;
  std::vector<float> bt_buf[2];
  uint32_t usb_seen = 0;  // rex::input::DualSenseUsbCount, as last handled
  // One report of 32 stereo frames written; true if it went through.
  const auto bt_write = [&](const int8_t* frames, double late_s) {
    std::fill(bt_rep.begin(), bt_rep.end(), 0);
    bt_rep[0] = 0x32;
    bt_rep[1] = uint8_t((bt_seq & 0x0F) << 4);
    const uint8_t cfg[8] = {0x91, 0x07, 0xFE, 0, 0, 0, 0, 0xFF};
    std::copy(cfg, cfg + 8, bt_rep.begin() + 2);
    bt_rep[10] = uint8_t(bt_seq);
    bt_rep[11] = 0x92;
    bt_rep[12] = 0x40;
    std::memcpy(bt_rep.data() + 13, frames, 2 * kBtFrames);
    const uint8_t a2 = 0xA2;
    const size_t n = bt_rep.size();
    const uint32_t crc = Crc32(Crc32(0, &a2, 1), bt_rep.data(), n - 4);
    for (int k = 0; k < 4; ++k) bt_rep[n - 4 + k] = uint8_t(crc >> (8 * k));
    const double t0 = Now();
    const int r = SDL_hid_write(bt, bt_rep.data(), n);
    const double w = (Now() - t0) * 1000.0;
    ++bt_seq;
    if (r > 0) bt_ok_t = Now();
    std::lock_guard lock(g.m);
    ++g.bt_reports;
    if (r <= 0) {
      ++g.bt_failed;
      const char* e = SDL_GetError();
      g.bt_error = e && *e ? e : "write refused";
    }
    if (late_s > 0.005) ++g.bt_late;
    g.bt_wsum += w;
    g.bt_wmax = std::max(g.bt_wmax, w);
    return r > 0;
  };
  const auto close = [&] {
    if (client) client->Stop();
    if (render) render->Release();
    if (client) client->Release();
    render = nullptr;
    client = nullptr;
    if (bt) {
      // Reports of zeros first, at the stream's pace: the pad keeps moving otherwise
      // (work/btcoils2_2125.log).
      const int8_t zeros[2 * kBtFrames] = {};
      for (int i = 0; i < 3; ++i) {
        bt_write(zeros, 0.0);
        Sleep(11);
      }
      SDL_hid_close(bt);
      bt = nullptr;
      std::lock_guard lock(g.m);
      g.bt = false;
      g.found = false;
    }
    g.ready.store(false);
    pgr4_csp::SetTap(false);
    pgr4_csp::ResetRender();
    std::fill(std::begin(prev_gain), std::end(prev_gain), 0.0f);
  };
  for (;;) {
    if (timer) {
      LARGE_INTEGER due;
      due.QuadPart = bt ? -10000 : -40000;  // 1 ms over Bluetooth (a report every 10.7 ms), else 4 ms
      SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
      WaitForSingleObject(timer, 20);
    } else {
      Sleep(4);
    }
    const double now = Now();
    bool active;
    float gain[pgr4_csp::kFams];
    {
      std::lock_guard lock(g.m);
      active = g.want_t >= 0.0 && now - g.want_t < 0.25;
      std::memcpy(gain, g.gain, sizeof(gain));
    }
    // A DualSense come over USB: its Bluetooth link dropped, the coils playing over it or not.
    if (const uint32_t usb = rex::input::DualSenseUsbCount(); usb != usb_seen) {
      usb_seen = usb;
      if (REXCVAR_GET(pgr4_haptics_native_bt_drop) && !client) {
        const bool playing = bt != nullptr;
        if (bt) close();
        const double t0 = Now();
        const uint32_t drops = g.drops;  // changed on this thread alone
        const bool both = on_both();
        REXLOG_INFO("PGR4 haptics coils: a DualSense came over USB (arrival {}), its coils {}: {} "
                    "({:.0f} ms)",
                    usb, playing ? "playing over Bluetooth" : "not playing",
                    both                  ? "still linked over Bluetooth"
                    : g.drops != drops    ? "its Bluetooth link dropped"
                                          : "not linked over Bluetooth, nothing to drop",
                    (Now() - t0) * 1000.0);
        fail_t = -10.0;  // its USB endpoint looked for at once
        continue;
      }
    }
    if (!active || !en) {
      if (client || bt) close();
      continue;
    }
    if (!client && !bt) {
      if (now - fail_t < 3.0) continue;
      const bool both = on_both();
      // The DualSense's endpoint: its name, four channels or more, 32-bit float or 16-bit (none
      // looked for on a pad also linked over Bluetooth: its coils ignore the USB audio).
      std::string seen, error = both ? "the DualSense also linked over Bluetooth" : "", opened;
      IMMDeviceCollection* col = nullptr;
      UINT count = 0;
      if (!both && SUCCEEDED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &col)))
        col->GetCount(&count);
      for (UINT i = 0; i < count && !client; ++i) {
        IMMDevice* dev = nullptr;
        if (FAILED(col->Item(i, &dev))) continue;
        std::wstring name;
        IPropertyStore* ps = nullptr;
        if (SUCCEEDED(dev->OpenPropertyStore(STGM_READ, &ps))) {
          PROPVARIANT pv;
          PropVariantInit(&pv);
          if (SUCCEEDED(ps->GetValue(kFriendlyName, &pv)) && pv.vt == VT_LPWSTR) name = pv.pwszVal;
          PropVariantClear(&pv);
          ps->Release();
        }
        std::string n8;
        for (wchar_t wc : name) n8 += wc < 0x80 ? char(wc) : '?';
        std::string low = n8;
        for (char& c : low) c = char(std::tolower(uint8_t(c)));
        const bool ds = low.find("wireless controller") != std::string::npos ||
                        low.find("dualsense") != std::string::npos;
        IAudioClient* ac = nullptr;
        WAVEFORMATEX* wf = nullptr;
        if (SUCCEEDED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                                    reinterpret_cast<void**>(&ac))) &&
            SUCCEEDED(ac->GetMixFormat(&wf))) {
          seen += fmt::format("{}\"{}\" {} ch {} Hz", seen.empty() ? "" : ", ", n8, wf->nChannels,
                              wf->nSamplesPerSec);
          bool is_flt = wf->wFormatTag == WAVE_FORMAT_IEEE_FLOAT;
          if (wf->wFormatTag == WAVE_FORMAT_EXTENSIBLE)
            is_flt = reinterpret_cast<WAVEFORMATEXTENSIBLE*>(wf)->SubFormat.Data1 == WAVE_FORMAT_IEEE_FLOAT;
          const bool fmt_ok = (is_flt && wf->wBitsPerSample == 32) || (!is_flt && wf->wBitsPerSample == 16);
          if (ds && wf->nChannels >= 4 && fmt_ok) {
            HRESULT hr = ac->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 500000, 0, wf, nullptr);
            if (SUCCEEDED(hr)) hr = ac->GetBufferSize(&buf);
            if (SUCCEEDED(hr)) hr = ac->GetService(__uuidof(IAudioRenderClient), reinterpret_cast<void**>(&render));
            if (SUCCEEDED(hr)) hr = ac->Start();
            if (SUCCEEDED(hr)) {
              client = ac;
              ac = nullptr;
              chs = wf->nChannels;
              fs = double(wf->nSamplesPerSec);
              flt = is_flt;
              opened = n8;
              std::lock_guard lock(g.m);
              g.name = n8;
              g.ch = chs;
              g.rate = wf->nSamplesPerSec;
              g.flt = flt;
              g.found = true;
              ++g.opens;
            } else {
              error = fmt::format("\"{}\" refused: {:08X}", n8, uint32_t(hr));
              if (render) render->Release();
              render = nullptr;
            }
          } else if (ds) {
            error = fmt::format("\"{}\": {} channels, {} bits{}", n8, wf->nChannels, wf->wBitsPerSample,
                                is_flt ? " float" : "");
          }
        }
        if (wf) CoTaskMemFree(wf);
        if (ac) ac->Release();
        dev->Release();
      }
      if (col) col->Release();
      {
        std::lock_guard lock(g.m);
        g.seen = seen;
        g.error = error;
        if (!client) g.found = false;
      }
      if (g_pgr4_dev.load(std::memory_order_relaxed))
        REXLOG_INFO("PGR4 haptics coils: endpoints {}; the DualSense's: {}", seen.empty() ? "none" : seen,
                    client ? fmt::format("\"{}\" opened, {} channels at {} Hz ({})", opened, chs,
                                         uint32_t(fs), flt ? "float" : "16 bits")
                    : error.empty() ? std::string("none (Bluetooth, or not plugged)")
                                    : "not usable: " + error);
      // No endpoint: the first DualSense on Bluetooth, through its report 0x32.
      if (!client && HidReady()) {
        std::string path, bt_err = "no DualSense on Bluetooth";
        int size = 0;
        SDL_hid_device_info* list = SDL_hid_enumerate(0x054C, 0);
        for (SDL_hid_device_info* d = list; d && path.empty(); d = d->next) {
          if (d->product_id != 0x0CE6 && d->product_id != 0x0DF2) continue;  // DualSense, Edge
          if (d->bus_type != SDL_HID_API_BUS_BLUETOOTH || !d->path) continue;
          size = BtReportSize(d->path);
          if (size < 13 + 2 * kBtFrames + 4) {
            bt_err = fmt::format("its report 0x32 {} in its descriptor", size ? "too small" : "not found");
            continue;
          }
          path = d->path;
        }
        SDL_hid_free_enumeration(list);
        if (!path.empty()) {
          bt = SDL_hid_open_path(path.c_str());
          if (!bt) {
            const char* e = SDL_GetError();
            bt_err = fmt::format("not opened: {}", e && *e ? e : "?");
          }
        }
        if (bt) {
          bt_rep.assign(size_t(size), 0);
          for (auto& b : bt_buf) b.assign(kBtTaps - 1, 0.0f);
          bt_next = 0.0;
          bt_ok_t = now;
          std::lock_guard lock(g.m);
          g.bt = true;
          g.bt_size = size;
          g.found = true;
          g.name = "Bluetooth report 0x32";
          g.ch = 2;
          g.rate = uint32_t(kBtRate);
          g.flt = false;
          g.error.clear();
          ++g.opens;
          g.both_bt += both;
        } else {
          std::lock_guard lock(g.m);
          g.bt_error = bt_err;
        }
        if (g_pgr4_dev.load(std::memory_order_relaxed))
          REXLOG_INFO("PGR4 haptics coils: Bluetooth: {}",
                      bt ? fmt::format("the DualSense's report 0x32 opened ({} bytes)", size) : bt_err);
      }
      if (!client && !bt) {
        fail_t = now;
        continue;
      }
      g.ready.store(true);
    }
    // Over Bluetooth: a report each 32 / 3000 s, at their times (not caught up past 100 ms).
    if (bt) {
      pgr4_csp::SetTap(true);
      pgr4_csp::Stats cst;
      const std::vector<float>& h = BtFilter();
      float peak[2] = {};
      double sq[2] = {};
      uint32_t clipped = 0, motor_clip = 0, frames = 0, motor_reports = 0;
      uint16_t motor_lv[2] = {};
      float motor_a[2] = {};
      for (int sent = 0; sent < 4; ++sent) {
        const double t = Now();
        if (bt_next <= 0.0) bt_next = t;
        if (t < bt_next) break;
        if (t - bt_next > 0.1) {
          bt_next = t;
          std::lock_guard lock(g.m);
          ++g.bt_resync;
        }
        const double late = t - bt_next;
        bt_next += kBtPeriod;
        // The game's sounds at 48 kHz, the families' gains, its stages (as over USB).
        constexpr uint32_t kIn = kBtDecim * kBtFrames;
        cl.resize(kIn);
        cr.resize(kIn);
        pgr4_csp::Render(prev_gain, gain, kIn, 48000.0, cl.data(), cr.data(), cst);
        std::memcpy(prev_gain, gain, sizeof(prev_gain));
        // The body's levels as the pad's emulation, by the Bluetooth table.
        uint16_t mv[2] = {};
        {
          std::lock_guard lock(g.m);
          mv[0] = g.motor[0];
          mv[1] = g.motor[1];
        }
        const float ma[2] = {MotorAmp(0, mv[0], true), MotorAmp(1, mv[1], true)};
        const bool motors = ma[0] > 0.0f || ma[1] > 0.0f;
        for (int c = 0; c < 2; ++c) bt_buf[c].resize(kBtTaps - 1 + kIn);
        for (uint32_t k = 0; k < kIn; ++k) {
          float v[2] = {cl[k], cr[k]};
          if (motors) {
            motor_ph = std::fmod(motor_ph + 60.0 / 48000.0, 1.0);
            const float s = float(std::sin(6.283185307179586 * motor_ph));
            v[0] += ma[0] * s;
            v[1] += ma[1] * s;
          }
          for (int c = 0; c < 2; ++c) bt_buf[c][kBtTaps - 1 + k] = std::isfinite(v[c]) ? v[c] : 0.0f;
        }
        // 48 kHz -> 3000 Hz (ffmpeg's filter), then 8 bits as ffmpeg converts float.
        int8_t out[2 * kBtFrames];
        for (int m = 0; m < kBtFrames; ++m) {
          for (int c = 0; c < 2; ++c) {
            const float* x = bt_buf[c].data() + kBtDecim * (m + 1) - 1;
            float y = 0.0f;
            for (int i = 0; i < kBtTaps; ++i) y += h[i] * x[i];
            const long q = std::lround(double(y) * 128.0);
            if (q > 127 || q < -128) ++clipped, motor_clip += motors;
            out[2 * m + c] = int8_t(std::clamp<long>(q, -128, 127));
            const float a = std::fabs(float(std::clamp<long>(q, -128, 127)) / 128.0f);
            peak[c] = std::max(peak[c], a);
            sq[c] += double(a) * a;
          }
        }
        for (int c = 0; c < 2; ++c)
          std::copy(bt_buf[c].end() - (kBtTaps - 1), bt_buf[c].end(), bt_buf[c].begin());
        bt_write(out, late);
        frames += kBtFrames;
        motor_reports += motors;
        for (int c = 0; c < 2; ++c) {
          motor_lv[c] = std::max(motor_lv[c], mv[c]);
          motor_a[c] = std::max(motor_a[c], ma[c]);
        }
      }
      if (g_pgr4_dev.load(std::memory_order_relaxed) && frames) {
        std::lock_guard lock(g.m);
        pgr4_csp::MergeStats(g.st, cst);
        g.frames += frames;
        g.blocks += frames / kBtFrames;
        g.bt_clipped += clipped;
        g.motor_clipped += motor_clip;
        g.motor_blocks += motor_reports;
        for (int c = 0; c < 2; ++c) {
          g.motor_max[c] = std::max(g.motor_max[c], motor_lv[c]);
          g.motor_amp_max[c] = std::max(g.motor_amp_max[c], motor_a[c]);
          g.peak[c] = std::max(g.peak[c], peak[c]);
          g.sq[c] += sq[c];
        }
        g.sq_n += frames;
      }
      // Lost: no write through for 3 s (the pad gone or switched off).
      if (Now() - bt_ok_t > 3.0) {
        {
          std::lock_guard lock(g.m);
          ++g.losses;
          g.error = "Bluetooth: no report written for 3 s (" + g.bt_error + ")";
        }
        close();
        fail_t = now;
      }
      continue;
    }
    // Keep 25 ms queued.
    UINT32 padding = 0;
    HRESULT hr = client->GetCurrentPadding(&padding);
    if (FAILED(hr)) {
      {
        std::lock_guard lock(g.m);
        ++g.losses;
        g.error = fmt::format("stream lost: {:08X}", uint32_t(hr));
      }
      close();
      fail_t = now;
      continue;
    }
    const UINT32 target = UINT32(fs * 0.025);
    UINT32 n = target > padding ? target - padding : 0;
    n = std::min(n, buf - padding);
    float peak[2] = {};
    double sq[2] = {};
    uint32_t clipped = 0, motor_clip = 0;
    bool motor_on = false;
    uint16_t motor_lv[2] = {};
    float motor_a[2] = {};
    pgr4_csp::SetTap(true);
    pgr4_csp::Stats cst;
    if (n) {
      BYTE* data = nullptr;
      if (SUCCEEDED(render->GetBuffer(n, &data))) {
        cl.resize(n);
        cr.resize(n);
        pgr4_csp::Render(prev_gain, gain, n, fs, cl.data(), cr.data(), cst);
        // The body's levels as the pad's emulation.
        uint16_t mv[2] = {};
        {
          std::lock_guard lock(g.m);
          mv[0] = g.motor[0];
          mv[1] = g.motor[1];
        }
        const float ma[2] = {MotorAmp(0, mv[0], false), MotorAmp(1, mv[1], false)};
        const bool motors = ma[0] > 0.0f || ma[1] > 0.0f;
        for (uint32_t k = 0; k < n; ++k) {
          float v[2] = {cl[k], cr[k]};
          if (motors) {
            motor_ph = std::fmod(motor_ph + 60.0 / fs, 1.0);
            const float s = float(std::sin(6.283185307179586 * motor_ph));
            v[0] += ma[0] * s;
            v[1] += ma[1] * s;
          }
          for (int c = 0; c < 2; ++c) {
            if (!std::isfinite(v[c])) v[c] = 0.0f;
            if (std::fabs(v[c]) > 1.0f) ++clipped, motor_clip += motors;
            v[c] = std::clamp(v[c], -1.0f, 1.0f);  // the endpoint's range
            peak[c] = std::max(peak[c], std::fabs(v[c]));
            sq[c] += double(v[c]) * v[c];
          }
          for (uint32_t c = 0; c < chs; ++c) {
            const float x = c == 2 ? v[0] : c == 3 ? v[1] : 0.0f;
            if (flt) reinterpret_cast<float*>(data)[size_t(k) * chs + c] = x;
            else reinterpret_cast<int16_t*>(data)[size_t(k) * chs + c] = int16_t(std::lround(x * 32767.0f));
          }
        }
        motor_on = motors;
        motor_lv[0] = mv[0];
        motor_lv[1] = mv[1];
        motor_a[0] = ma[0];
        motor_a[1] = ma[1];
        render->ReleaseBuffer(n, 0);
        std::memcpy(prev_gain, gain, sizeof(prev_gain));
      }
    }
    if (g_pgr4_dev.load(std::memory_order_relaxed)) {
      std::lock_guard lock(g.m);
      pgr4_csp::MergeStats(g.st, cst);
      if (padding == 0 && g.frames) ++g.underruns;
      g.frames += n;
      ++g.blocks;
      g.clipped += clipped;
      g.motor_clipped += motor_clip;
      if (motor_on) ++g.motor_blocks;
      for (int c = 0; c < 2; ++c) {
        g.motor_max[c] = std::max(g.motor_max[c], motor_lv[c]);
        g.motor_amp_max[c] = std::max(g.motor_amp_max[c], motor_a[c]);
      }
      const float pms = float(padding / fs * 1000.0);
      g.pad_min = std::min(g.pad_min, pms);
      g.pad_max = std::max(g.pad_max, pms);
      for (int c = 0; c < 2; ++c) {
        g.peak[c] = std::max(g.peak[c], peak[c]);
        g.sq[c] += sq[c];
      }
      g.sq_n += n;
    }
  }
}

}  // namespace

void Want(int pad, const float* gain, double now) {
  {
    std::lock_guard lock(g.m);
    if (g.pad >= 0 && g.pad != pad && now - g.want_t < 0.5) return;  // serving another pad
    g.pad = pad;
    g.want_t = now;
    pgr4_csp::SetCoilPad(pad);  // the coils play this pad's vehicle's sounds (pgr4_haptics_sounds_per_pad)
    std::memcpy(g.gain, gain, sizeof(g.gain));
  }
  bool expected = false;
  if (g_started.compare_exchange_strong(expected, true)) std::thread(Main).detach();
}

void Watch() {
  if (!rex::input::DualSenseUsbCount() || g_started.load(std::memory_order_relaxed)) return;
  bool expected = false;
  if (REXCVAR_GET(pgr4_haptics_native_bt_drop) && g_started.compare_exchange_strong(expected, true))
    std::thread(Main).detach();
}

void Motors(int pad, uint16_t low, uint16_t high) {
  std::lock_guard lock(g.m);
  if (g.pad != pad) return;
  g.motor[0] = low;
  g.motor[1] = high;
}

bool Live(int pad) {
  std::lock_guard lock(g.m);
  return g.pad == pad && g.ready.load();
}

bool Bluetooth(int pad) {
  std::lock_guard lock(g.m);
  return g.pad == pad && g.ready.load() && g.bt;
}

std::string Probe(int pad, std::string& faults) {
  const auto fault = [&](const std::string& w) { faults += (faults.empty() ? "" : "; ") + w; };
  std::string t;
  std::lock_guard lock(g.m);
  if (g.pad != pad) return "; coils: not asked for this pad";
  const std::string both = fmt::format(
      ", USB+Bluetooth checks {} found {}{}, opened over Bluetooth on both links {}, Bluetooth "
      "dropped {} times (left there {}, other devices lost {}{})",
      g.both_checks, g.both_found, g.both.empty() ? "" : " (" + g.both + ")", g.both_bt, g.drops,
      g.drop_fails, g.others_lost, g.drop_last.empty() ? "" : "; last: " + g.drop_last);
  if (g.drop_fails)
    fault(fmt::format("Bluetooth link of the DualSense left there {} times ({})", g.drop_fails,
                      g.drop_last));
  if (g.others_lost) fault(fmt::format("{} other Bluetooth devices disconnected", g.others_lost));
  if (!g.found) {
    t = fmt::format("; coils: no usable endpoint ({}); endpoints: {}{}; Bluetooth: {}",
                    g.error.empty() ? "none named as a DualSense: Bluetooth or not plugged" : g.error,
                    g.seen.empty() ? "none" : g.seen, both,
                    g.bt_error.empty() ? "not tried" : g.bt_error);
  } else if (g.bt) {
    const double n = double(std::max<uint64_t>(g.sq_n, 1));
    t = fmt::format(
        "; coils over Bluetooth (report 0x32, {} bytes): {} reports ({} frames at 3000 Hz), refused "
        "{}{}, written 5 ms late {}, restarted after 100 ms behind {}, write {:.2f} ms mean {:.2f} "
        "max, 8-bit peak L {:.2f} R {:.2f}, RMS L {:.3f} R {:.3f}, past the 8-bit range {}{}",
        g.bt_size, g.bt_reports, g.frames, g.bt_failed,
        g.bt_failed ? " (" + g.bt_error + ")" : "", g.bt_late, g.bt_resync,
        g.bt_reports ? g.bt_wsum / g.bt_reports : 0.0, g.bt_wmax, g.peak[0], g.peak[1],
        std::sqrt(g.sq[0] / n), std::sqrt(g.sq[1] / n), g.bt_clipped, both);
    t += fmt::format(
        "; the body's motors on the coils: {} reports, levels up to left {} right {} (byte {} "
        "{}), amplitudes at 60 Hz (Bluetooth table) up to left {:.3f} right {:.3f}, past the range "
        "with them {} samples",
        g.motor_blocks, g.motor_max[0],
        g.motor_max[1], g.motor_max[0] >> 8, g.motor_max[1] >> 8, g.motor_amp_max[0],
        g.motor_amp_max[1], g.motor_clipped);
    t += pgr4_csp::RenderText(g.st, faults);
    if (g.bt_failed) fault(fmt::format("coils over Bluetooth: {} reports refused ({})", g.bt_failed, g.bt_error));
    if (g.bt_late * 10 > std::max<uint32_t>(g.bt_reports, 1)) fault(fmt::format("coils over Bluetooth: {} of {} reports late", g.bt_late, g.bt_reports));
    if (g.bt_resync) fault(fmt::format("coils over Bluetooth: the stream fell 100 ms behind {} times", g.bt_resync));
    if (g.ready.load() && g.bt_reports == 0) fault("coils over Bluetooth open but no report written");
    if (g.bt_clipped) fault(fmt::format("coils over Bluetooth: {} samples past the 8-bit range", g.bt_clipped));
  } else {
    const double n = double(std::max<uint64_t>(g.sq_n, 1));
    t = fmt::format(
        "; coils: \"{}\" {} ch {} Hz {}{}, {} frames in {} blocks, queued {:.1f}-{:.1f} ms, "
        "underruns {}, written peak L {:.2f} R {:.2f}, RMS L {:.3f} R {:.3f}, past the endpoint's "
        "range {}",
        g.name, g.ch, g.rate, g.flt ? "float" : "16 bits", both, g.frames, g.blocks,
        g.pad_min > g.pad_max ? 0.0f : g.pad_min, g.pad_max, g.underruns, g.peak[0], g.peak[1],
        std::sqrt(g.sq[0] / n), std::sqrt(g.sq[1] / n), g.clipped);
    t += fmt::format(
        "; the body's motors on the coils: {} blocks, levels up to left {} right {} (byte {} "
        "{}), amplitudes at 60 Hz up to left {:.3f} right {:.3f}, past the range with them {} "
        "samples",
        g.motor_blocks, g.motor_max[0],
        g.motor_max[1], g.motor_max[0] >> 8, g.motor_max[1] >> 8, g.motor_amp_max[0],
        g.motor_amp_max[1], g.motor_clipped);
    t += pgr4_csp::RenderText(g.st, faults);
    if (g.underruns > 2) fault(fmt::format("coils starved {} times", g.underruns));
    if (g.ready.load() && g.frames == 0) fault("coils open but nothing written");
    if (!g.both.empty()) fault("coils open on a DualSense also linked over Bluetooth");
    if (g.clipped) fault(fmt::format("coils' signal past the endpoint's range {} samples", g.clipped));
  }
  if (g.losses) fault(fmt::format("coils' stream lost {} times ({})", g.losses, g.error));
  g.bt_reports = g.bt_failed = g.bt_late = g.bt_resync = g.bt_clipped = 0;
  g.bt_wsum = g.bt_wmax = 0.0;
  g.frames = 0;
  g.blocks = g.underruns = g.clipped = g.losses = 0;
  g.motor_blocks = g.motor_clipped = 0;
  g.motor_max[0] = g.motor_max[1] = 0;
  g.motor_amp_max[0] = g.motor_amp_max[1] = 0.0f;
  g.both_checks = g.both_found = 0;
  g.peak[0] = g.peak[1] = 0.0f;
  g.sq[0] = g.sq[1] = 0.0;
  g.sq_n = 0;
  g.pad_min = 1e9f;
  g.pad_max = 0.0f;
  g.st = pgr4_csp::Stats{};
  return t;
}

}  // namespace pgr4_pad_audio
