// What the online mode asks of whoever carries it (27/12/2026, docs/plan_en_ligne.md, step 3): rooms
// that PCs enter and leave, a search among them, and packets between the PCs of a same room. The
// game's own code keeps everything else (parties, lobby, race, loss of the host): see
// src/pgr4_online_sessions.cpp. test_service.h carries it between games on one PC.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace pgr4::online {

// A PC, the same for as long as its account is.
struct PeerId {
  std::array<uint8_t, 16> bytes{};
  bool operator==(const PeerId&) const = default;
  auto operator<=>(const PeerId&) const = default;
  explicit operator bool() const { return *this != PeerId{}; }
};

// The session's key identifier (XNKID) as the game stores it. Its top bit is the mark of an online
// session: the SDK never sets it for a system link one.
using RoomId = uint64_t;
constexpr RoomId kOnlineRoom = 1ull << 63;

// What the games say to one another. Another number once they no longer understand each other: those of
// another one are found, to be told so, and never met.
// 2: the host's level in the ranked races (27/12/2026, step 7); 3: achievements 64 and 65 with each packet.
constexpr uint32_t kProtocol = 3;

// The room's owner alone writes them.
struct RoomSettings {
  uint32_t protocol = kProtocol;
  std::map<uint32_t, uint64_t> keys;  // searched on
  std::vector<uint8_t> data;          // kRoomDataMax at most
  uint32_t open = 0;                  // the public places left: none, and no search finds it
  bool listed = false;                // whether it answers those who found it
  bool operator==(const RoomSettings&) const = default;
};
constexpr size_t kRoomDataMax = 512;
constexpr size_t kRoomPeersMax = 8;

struct Room {
  RoomId id = 0;
  PeerId owner;
  std::vector<PeerId> peers;
  RoomSettings settings;
};

// The largest packet carried (EOS_P2P_MAX_PACKET_SIZE).
constexpr size_t kPacketMax = 1170;

// A packet from a PC that is near, on a thread of the service.
using PacketHandler = std::function<void(const PeerId& from, const uint8_t* data, size_t size)>;

// `answered`: false when the service itself did not answer.
using Looked = std::function<void(std::vector<Room> rooms, bool answered)>;

// Every answer comes from the service's own thread, once, whatever happens.
class Service {
 public:
  virtual ~Service() = default;

  virtual PeerId Self() const = 0;

  virtual void Create(RoomId id, const RoomSettings& settings, std::function<void(bool)> done) = 0;
  virtual void Join(RoomId id, std::function<void(bool)> done) = 0;
  virtual void Leave(RoomId id, std::function<void()> done) = 0;
  // Nothing where this PC is not the owner.
  virtual void Update(RoomId id, const RoomSettings& settings) = 0;
  // Makes this PC the owner: the game chooses its new host itself. Gives the room as the owner before
  // left it, or nothing.
  virtual void Claim(RoomId id, std::function<void(std::vector<Room>)> done) = 0;
  // Out of the room, by its owner: that PC is told (its setup's `sent_out`). It may come back.
  virtual void SendOut(RoomId id, const PeerId& peer) = 0;

  // The rooms with these keys and `open` public places left, this PC's own left out. When none has this
  // game's protocol, one that has another may be given.
  virtual void Search(const std::map<uint32_t, uint64_t>& keys, uint32_t open, size_t most,
                      Looked done) = 0;
  virtual void Find(RoomId id, Looked done) = 0;
  // The time to each PC and back in ms, -1 without an answer.
  virtual void Measure(const std::vector<PeerId>& peers, std::function<void(std::vector<int>)> done) = 0;

  // In a room with this PC, or was moments ago (a game says goodbye as it leaves).
  virtual bool Near(const PeerId& peer) const = 0;
  // May be lost, repeated or late. Only to a PC that is near.
  virtual void Send(const PeerId& peer, const uint8_t* data, size_t size) = 0;
};

}  // namespace pgr4::online
