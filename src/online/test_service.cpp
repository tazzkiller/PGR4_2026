// test_service.h.
#include "test_service.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>

#include <mswsock.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <queue>
#include <random>
#include <thread>
#include <utility>

namespace pgr4::online {

namespace {

using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

constexpr uint32_t kVersion = 2;
constexpr size_t kPeersMost = 16, kRoomsMost = 32, kKeysMost = 16;
// A game writes that it is there this often; without a word for so long, it is taken out of its rooms.
constexpr milliseconds kHeartbeat{500};
constexpr uint64_t kGone = 5000;
// Packets still pass this long after a PC has left: the longest the game itself waits for one it had heard
// from (6 s, sub_82669FE8).
constexpr uint64_t kGoodbye = 6000;
constexpr milliseconds kNoAnswer{2000};  // Measure
constexpr int kMeasures = 4;             // packets for each, the best kept

struct SharedPeer {
  PeerId id;
  uint64_t seen;  // GetTickCount64, the same clock for every program
  RoomId sent_out;  // of that room, by its owner: read and emptied by this peer's own beat
  uint16_t port;
};
struct SharedRoom {
  RoomId id;
  PeerId owner;
  PeerId peers[kRoomPeersMax];
  uint32_t peer_count;
  uint32_t open;
  uint32_t listed;
  uint32_t protocol;
  uint32_t key_count;
  uint32_t key[kKeysMost];
  uint64_t value[kKeysMost];
  uint32_t data_size;
  uint8_t data[kRoomDataMax];
};
struct Shared {
  uint32_t version;  // 0: just made
  SharedPeer peers[kPeersMost];
  SharedRoom rooms[kRoomsMost];
};

enum Kind : uint8_t { kData, kAsk, kAnswer };
struct Header {
  PeerId from;
  Kind kind;
  uint8_t unused[3];
  uint32_t number;  // of a measure
};

class TestService final : public Service {
 public:
  explicit TestService(TestServiceSetup setup)
      : setup_(std::move(setup)), random_(std::random_device{}()) {}

  bool Start() {
    const std::string name = "Local\\" + setup_.shared;
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return Fail("WSAStartup");
    started_ = true;
    lock_ = CreateMutexA(nullptr, FALSE, (name + "_lock").c_str());
    if (!lock_) return Fail("the lock");
    mapping_ = CreateFileMappingA(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Shared),
                                  (name + "_v2").c_str());
    if (!mapping_) return Fail("the shared memory");
    shared_ = static_cast<Shared*>(MapViewOfFile(mapping_, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Shared)));
    if (!shared_) return Fail("the shared memory's view");

    socket_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == INVALID_SOCKET) return Fail("the socket");
    // Without this, a packet to a game that has closed makes the next recvfrom fail.
    BOOL off = FALSE;
    DWORD out = 0;
    WSAIoctl(socket_, SIO_UDP_CONNRESET, &off, sizeof(off), nullptr, 0, &out, nullptr, nullptr);
    sockaddr_in address = Loopback(0);
    int size = sizeof(address);
    if (bind(socket_, reinterpret_cast<sockaddr*>(&address), size) != 0 ||
        getsockname(socket_, reinterpret_cast<sockaddr*>(&address), &size) != 0)
      return Fail("the port");
    port_ = ntohs(address.sin_port);
    {
      Guard guard(*this);
      if (shared_->version != kVersion) {
        std::memset(shared_, 0, sizeof(*shared_));
        shared_->version = kVersion;
      }
      Forget(setup_.self);  // left by a game that did not end well
      if (!Beat()) return Fail("a place among the games");
    }
    Say("test service: ready on port " + std::to_string(port_) + ", network: " +
        std::to_string(setup_.network.delay) + " ms and up to " + std::to_string(setup_.network.jitter) +
        " more, " + std::to_string(setup_.network.lost) + " in 100 lost, " +
        std::to_string(setup_.network.repeated) + " in 100 repeated");
    worker_ = std::thread([this] { Work(); });
    receiver_ = std::thread([this] { Receive(); });
    return true;
  }

  ~TestService() override {
    {
      std::lock_guard lock(mutex_);
      stop_ = true;
    }
    wake_.notify_all();
    if (worker_.joinable()) worker_.join();
    if (socket_ != INVALID_SOCKET) closesocket(socket_);
    if (receiver_.joinable()) receiver_.join();
    if (shared_) {
      if (lock_) {
        Guard guard(*this);
        Forget(setup_.self);
      }
      UnmapViewOfFile(shared_);
    }
    if (mapping_) CloseHandle(mapping_);
    if (lock_) CloseHandle(lock_);
    if (started_) WSACleanup();
  }

  PeerId Self() const override { return setup_.self; }

  void Create(RoomId id, const RoomSettings& settings, std::function<void(bool)> done) override {
    Later([this, id, settings, done] {
      bool made = false;
      if (Fits(settings)) {
        Guard guard(*this);
        if (SharedRoom* room = RoomOf(id) ? nullptr : RoomOf(0)) {
          std::memset(room, 0, sizeof(*room));
          room->id = id;
          room->owner = room->peers[0] = setup_.self;
          room->peer_count = 1;
          Write(*room, settings);
          made = true;
        }
      }
      done(made);
    });
  }

  void Join(RoomId id, std::function<void(bool)> done) override {
    Later([this, id, done] {
      bool in = false;
      {
        Guard guard(*this);
        SharedRoom* room = id ? RoomOf(id) : nullptr;
        if (room && Has(*room, setup_.self)) {
          in = true;
        } else if (room && room->peer_count < kRoomPeersMax) {
          room->peers[room->peer_count++] = setup_.self;
          in = true;
        }
        if (in) Remember(*room);
      }
      done(in);
    });
  }

  void Leave(RoomId id, std::function<void()> done) override {
    Later([this, id, done] {
      {
        Guard guard(*this);
        SharedRoom* room = id ? RoomOf(id) : nullptr;
        if (room && Has(*room, setup_.self)) {
          Remember(*room);
          Remove(*room, setup_.self);
        }
      }
      done();
    });
  }

  void Update(RoomId id, const RoomSettings& settings) override {
    Later([this, id, settings] {
      if (!Fits(settings)) return;
      Guard guard(*this);
      SharedRoom* room = id ? RoomOf(id) : nullptr;
      if (room && room->owner == setup_.self) Write(*room, settings);
    });
  }

  void Claim(RoomId id, std::function<void(std::vector<Room>)> done) override {
    Later([this, id, done] {
      std::vector<Room> mine;
      {
        Guard guard(*this);
        SharedRoom* room = id ? RoomOf(id) : nullptr;
        if (room && Has(*room, setup_.self)) {
          room->owner = setup_.self;
          mine.push_back(Read(*room));
        }
      }
      done(std::move(mine));
    });
  }

  void SendOut(RoomId id, const PeerId& peer) override {
    Later([this, id, peer] {
      Guard guard(*this);
      SharedRoom* room = id ? RoomOf(id) : nullptr;
      if (!room || !(room->owner == setup_.self) || peer == setup_.self || !Has(*room, peer)) return;
      Remember(*room);
      Remove(*room, peer);
      if (SharedPeer* out = PeerOf(peer)) out->sent_out = id;
    });
  }

  void Search(const std::map<uint32_t, uint64_t>& keys, uint32_t open, size_t most,
              Looked done) override {
    Later([this, keys, open, most, done] {
      std::vector<Room> found, others;
      {
        Guard guard(*this);
        for (const SharedRoom& room : shared_->rooms) {
          if (found.size() >= most) break;
          if (!room.id || !room.open || room.open < open || Has(room, setup_.self)) continue;
          Room copy = Read(room);
          const bool same = std::all_of(keys.begin(), keys.end(), [&](const auto& key) {
            const auto it = copy.settings.keys.find(key.first);
            return it != copy.settings.keys.end() && it->second == key.second;
          });
          if (same) (copy.settings.protocol == setup_.protocol ? found : others).push_back(std::move(copy));
        }
      }
      done(std::move(found.empty() ? others : found), true);
    });
  }

  void Find(RoomId id, Looked done) override {
    Later([this, id, done] {
      std::vector<Room> found;
      {
        Guard guard(*this);
        if (const SharedRoom* room = id ? RoomOf(id) : nullptr) found.push_back(Read(*room));
      }
      done(std::move(found), true);
    });
  }

  void Measure(const std::vector<PeerId>& peers, std::function<void(std::vector<int>)> done) override {
    if (peers.empty()) {
      Later([done] { done({}); });
      return;
    }
    std::vector<std::pair<uint16_t, uint32_t>> asked;
    {
      Guard guard(*this);  // before mutex_, always
      std::lock_guard lock(mutex_);
      Measured& measured = measures_.emplace_back();
      measured.done = done;
      measured.until = Clock::now() + kNoAnswer;
      measured.best.assign(peers.size(), -1);
      measured.first = next_number_;
      next_number_ += uint32_t(peers.size());
      measured.sent = Clock::now();
      for (size_t i = 0; i < peers.size(); ++i)
        if (const SharedPeer* peer = PeerOf(peers[i]))
          asked.emplace_back(peer->port, measured.first + uint32_t(i));
      measured.left = asked.size() * kMeasures;
    }
    for (const auto& [port, number] : asked)
      for (int i = 0; i < kMeasures; ++i) Post(port, kAsk, number, nullptr, 0);
    wake_.notify_all();
  }

  bool Near(const PeerId& peer) const override { return PortNear(peer) != 0; }

  void Send(const PeerId& peer, const uint8_t* data, size_t size) override {
    if (size > kPacketMax) return;
    if (const uint16_t port = PortNear(peer)) Post(port, kData, 0, data, size);
  }

 private:
  // The games' shared memory. A game that died holding it leaves it whole enough: every room and every
  // peer is checked again by the next heartbeat.
  class Guard {
   public:
    explicit Guard(const TestService& service) : lock_(service.lock_) {
      WaitForSingleObject(lock_, INFINITE);
    }
    ~Guard() { ReleaseMutex(lock_); }
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;

   private:
    HANDLE lock_;
  };

  struct Measured {
    std::function<void(std::vector<int>)> done;
    Clock::time_point sent, until;
    std::vector<int> best;
    uint32_t first = 0;
    size_t left = 0;  // answers
  };
  struct Task {
    Clock::time_point when;
    uint64_t order;
    std::function<void()> run;
    bool operator>(const Task& other) const {
      return when != other.when ? when > other.when : order > other.order;
    }
  };

  bool Fail(const char* what) {
    if (setup_.log)
      setup_.log(std::string("test service: ") + what + " cannot be made (error " +
                     std::to_string(GetLastError()) + ")",
                 true);
    return false;
  }
  void Say(const std::string& line) const {
    if (setup_.log) setup_.log(line, false);
  }

  static sockaddr_in Loopback(uint16_t port) {
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return address;
  }

  // ---- The shared memory: everything below under Guard.

  SharedPeer* PeerOf(const PeerId& id) const {
    for (SharedPeer& peer : shared_->peers)
      if (peer.port && peer.id == id) return &peer;
    return nullptr;
  }
  SharedRoom* RoomOf(RoomId id) const {  // 0: a free place
    for (SharedRoom& room : shared_->rooms)
      if (room.id == id) return &room;
    return nullptr;
  }
  static bool Has(const SharedRoom& room, const PeerId& id) {
    return std::find(room.peers, room.peers + room.peer_count, id) != room.peers + room.peer_count;
  }
  static void Remove(SharedRoom& room, const PeerId& id) {
    PeerId* end = std::remove(room.peers, room.peers + room.peer_count, id);
    room.peer_count = uint32_t(end - room.peers);
    if (!room.peer_count) {
      room.id = 0;
    } else if (room.owner == id) {
      room.owner = room.peers[0];  // as Epic's lobbies do: one of those who stay
    }
  }
  void Forget(const PeerId& id) {
    for (SharedRoom& room : shared_->rooms)
      if (room.id) Remove(room, id);
    if (SharedPeer* peer = PeerOf(id)) *peer = {};
  }
  bool Beat() {
    const uint64_t now = GetTickCount64();
    for (const SharedPeer& peer : shared_->peers)
      if (peer.port && !(peer.id == setup_.self) && now - peer.seen > kGone) {
        Say("test service: a game says nothing any more: out of its rooms");
        Forget(PeerId(peer.id));
      }
    SharedPeer* self = PeerOf(setup_.self);
    if (!self) {
      for (SharedPeer& peer : shared_->peers)
        if (!peer.port) {
          self = &peer;
          break;
        }
      if (!self) return false;
      self->id = setup_.self;
    }
    self->port = port_;
    self->seen = now;
    // Whoever is with this PC may still say goodbye once gone, even without a word before.
    for (const SharedRoom& room : shared_->rooms)
      if (room.id && Has(room, setup_.self)) Remember(room);
    return true;
  }
  static bool Fits(const RoomSettings& settings) {
    return settings.keys.size() <= kKeysMost && settings.data.size() <= kRoomDataMax;
  }
  static void Write(SharedRoom& room, const RoomSettings& settings) {
    room.open = settings.open;
    room.listed = settings.listed;
    room.protocol = settings.protocol;
    room.key_count = 0;
    for (const auto& [key, value] : settings.keys) {
      room.key[room.key_count] = key;
      room.value[room.key_count++] = value;
    }
    room.data_size = uint32_t(settings.data.size());
    std::copy(settings.data.begin(), settings.data.end(), room.data);
  }
  static Room Read(const SharedRoom& room) {
    Room copy;
    copy.id = room.id;
    copy.owner = room.owner;
    copy.peers.assign(room.peers, room.peers + room.peer_count);
    for (uint32_t i = 0; i < room.key_count; ++i) copy.settings.keys[room.key[i]] = room.value[i];
    copy.settings.data.assign(room.data, room.data + room.data_size);
    copy.settings.open = room.open;
    copy.settings.listed = room.listed != 0;
    copy.settings.protocol = room.protocol;
    return copy;
  }
  void Remember(const SharedRoom& room) {
    std::lock_guard lock(mutex_);
    for (uint32_t i = 0; i < room.peer_count; ++i) left_[room.peers[i]] = GetTickCount64();
  }

  uint16_t PortNear(const PeerId& id) const {
    Guard guard(*this);
    const SharedPeer* peer = PeerOf(id);
    if (!peer || id == setup_.self) return 0;
    for (const SharedRoom& room : shared_->rooms)
      if (room.id && Has(room, id) && Has(room, setup_.self)) {
        std::lock_guard lock(mutex_);
        left_[id] = GetTickCount64();
        return peer->port;
      }
    std::lock_guard lock(mutex_);
    const auto it = left_.find(id);
    return it != left_.end() && GetTickCount64() - it->second < kGoodbye ? peer->port : 0;
  }

  // ---- The threads.

  void At(Clock::time_point when, std::function<void()> run) {
    {
      std::lock_guard lock(mutex_);
      tasks_.push({when, order_++, std::move(run)});
    }
    wake_.notify_all();
  }
  void Later(std::function<void()> run) {
    At(Clock::now() + milliseconds(2 * setup_.network.delay), std::move(run));
  }

  void Post(uint16_t port, Kind kind, uint32_t number, const uint8_t* data, size_t size) {
    std::vector<uint8_t> packet(sizeof(Header) + size);
    Header header = {};
    header.from = setup_.self;
    header.kind = kind;
    header.number = number;
    std::memcpy(packet.data(), &header, sizeof(header));
    if (size) std::memcpy(packet.data() + sizeof(header), data, size);
    const TestNetwork& network = setup_.network;
    const auto roll = [&](int most) {
      std::lock_guard lock(mutex_);
      return most > 0 ? int(random_() % uint32_t(most)) : 0;
    };
    const int copies = roll(100) < network.repeated ? 2 : 1;
    for (int i = 0; i < copies; ++i) {
      if (network.lost && roll(100) < network.lost) continue;
      const int wait = network.delay + roll(network.jitter + 1);
      if (!wait) {
        Put(port, packet);
      } else {
        At(Clock::now() + milliseconds(wait), [this, port, packet] { Put(port, packet); });
      }
    }
  }
  void Put(uint16_t port, const std::vector<uint8_t>& packet) const {
    const sockaddr_in to = Loopback(port);
    sendto(socket_, reinterpret_cast<const char*>(packet.data()), int(packet.size()), 0,
           reinterpret_cast<const sockaddr*>(&to), sizeof(to));
  }

  void Work() {
    Clock::time_point beat = Clock::now() + kHeartbeat;
    std::unique_lock lock(mutex_);
    while (!stop_) {
      Clock::time_point next = beat;
      if (!tasks_.empty()) next = std::min(next, tasks_.top().when);
      for (const Measured& measured : measures_)
        next = std::min(next, measured.left ? measured.until : Clock::now());
      if (next > Clock::now()) {
        wake_.wait_until(lock, next);
        continue;
      }
      if (!tasks_.empty() && tasks_.top().when <= Clock::now()) {
        const std::function<void()> run = std::move(const_cast<Task&>(tasks_.top()).run);
        tasks_.pop();
        lock.unlock();
        run();
        lock.lock();
        continue;
      }
      if (Clock::now() >= beat) {
        beat = Clock::now() + kHeartbeat;
        lock.unlock();
        RoomId sent_out = 0;
        {
          Guard guard(*this);
          Beat();
          if (SharedPeer* self = PeerOf(setup_.self)) sent_out = std::exchange(self->sent_out, 0);
        }
        if (sent_out && setup_.sent_out) setup_.sent_out(sent_out);
        lock.lock();
        continue;
      }
      for (size_t i = 0; i < measures_.size(); ++i) {
        if (measures_[i].left && Clock::now() < measures_[i].until) continue;
        Measured measured = std::move(measures_[i]);
        measures_.erase(measures_.begin() + ptrdiff_t(i));
        lock.unlock();
        measured.done(std::move(measured.best));
        lock.lock();
        break;
      }
    }
  }

  void Receive() {
    std::vector<uint8_t> packet(sizeof(Header) + kPacketMax + 1);
    for (;;) {
      sockaddr_in from = {};
      int from_size = sizeof(from);
      const int size = recvfrom(socket_, reinterpret_cast<char*>(packet.data()), int(packet.size()), 0,
                                reinterpret_cast<sockaddr*>(&from), &from_size);
      if (size == SOCKET_ERROR) {
        std::lock_guard lock(mutex_);
        if (stop_) return;
        continue;
      }
      if (size < int(sizeof(Header)) || size > int(sizeof(Header) + kPacketMax)) continue;
      Header header;
      std::memcpy(&header, packet.data(), sizeof(header));
      const uint16_t port = ntohs(from.sin_port);
      {
        Guard guard(*this);
        const SharedPeer* peer = PeerOf(header.from);
        if (!peer || peer->port != port) continue;  // not who it says
      }
      switch (header.kind) {
        case kData:
          if (setup_.packet && Near(header.from))
            setup_.packet(header.from, packet.data() + sizeof(Header), size_t(size) - sizeof(Header));
          break;
        case kAsk:
          Post(port, kAnswer, header.number, nullptr, 0);
          break;
        case kAnswer: {
          std::lock_guard lock(mutex_);
          for (Measured& measured : measures_) {
            const uint32_t i = header.number - measured.first;
            if (i >= measured.best.size() || !measured.left) continue;
            const int ms = int(
                std::chrono::duration_cast<milliseconds>(Clock::now() - measured.sent).count());
            if (measured.best[i] < 0 || ms < measured.best[i]) measured.best[i] = ms;
            --measured.left;
            break;
          }
          wake_.notify_all();
          break;
        }
      }
    }
  }

  TestServiceSetup setup_;
  bool started_ = false;
  HANDLE lock_ = nullptr, mapping_ = nullptr;
  Shared* shared_ = nullptr;
  SOCKET socket_ = INVALID_SOCKET;
  uint16_t port_ = 0;

  mutable std::mutex mutex_;  // what follows; never held while waiting for Guard
  std::condition_variable wake_;
  bool stop_ = false;
  std::priority_queue<Task, std::vector<Task>, std::greater<>> tasks_;
  uint64_t order_ = 0;
  std::vector<Measured> measures_;
  uint32_t next_number_ = 1;
  mutable std::map<PeerId, uint64_t> left_;  // when each was last in a room with this PC
  std::mt19937 random_;

  std::thread worker_, receiver_;
};

}  // namespace

TestNetwork ReadTestNetwork(const std::string& text) {
  TestNetwork network;
  std::sscanf(text.c_str(), "%d,%d,%d,%d", &network.delay, &network.jitter, &network.lost,
              &network.repeated);
  for (int* value : {&network.delay, &network.jitter}) *value = std::clamp(*value, 0, 10000);
  for (int* value : {&network.lost, &network.repeated}) *value = std::clamp(*value, 0, 100);
  return network;
}

std::unique_ptr<Service> MakeTestService(TestServiceSetup setup) {
  auto service = std::make_unique<TestService>(std::move(setup));
  if (!service->Start()) return nullptr;
  return service;
}

}  // namespace pgr4::online
