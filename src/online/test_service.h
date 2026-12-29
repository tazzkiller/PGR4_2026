// service.h between games on one PC (27/12/2026, docs/plan_en_ligne.md, step 3): the rooms are in
// memory the games share, the packets go through 127.0.0.1. Nothing leaves the PC, no account is needed.
// It can also do what the Internet does to packets, to try the game against it. Development only.
#pragma once

#include <memory>
#include <string>

#include "service.h"

namespace pgr4::online {

// What happens to every packet, each way. The answers of the service itself take `delay` there and back.
struct TestNetwork {
  int delay = 0;       // ms
  int jitter = 0;      // up to this many ms more, each its own: packets pass one another
  int lost = 0;        // in 100
  int repeated = 0;    // in 100
};
// "delay,jitter,lost,repeated"; what is missing is 0.
TestNetwork ReadTestNetwork(const std::string& text);

struct TestServiceSetup {
  PeerId self;
  TestNetwork network;
  PacketHandler packet;
  std::function<void(const std::string& line, bool error)> log;
  std::function<void(RoomId)> sent_out;  // its owner sent this PC out of that room
  // The games that use the same name see one another.
  std::string shared = "pgr4_online_test";
  uint32_t protocol = kProtocol;
};

// Null, with the reason in the log, when the shared memory or the socket cannot be made.
std::unique_ptr<Service> MakeTestService(TestServiceSetup setup);

}  // namespace pgr4::online
