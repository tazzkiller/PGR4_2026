// service.h by Epic Online Services (27/12/2026, docs/plan_en_ligne.md, step 4): a room is a lobby, the
// packets go straight from PC to PC, through Epic's relays where two PCs cannot reach each other. No
// voice, no overlay, no Epic account: who plays is proven by their online account (account.h).
//
// Epic's DLL is loaded by MakeEpicService and by nothing else: a game that never does has nothing of it.
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "service.h"

namespace pgr4::online {

struct EpicSetup {
  std::string product, sandbox, deployment, client, secret;  // never in a log
  PacketHandler packet;
  // A newer proof is wanted: SetAccount once there is one.
  std::function<void()> renew;
  // Never a name, an identifier or an address: the other PCs are "PC 1", "PC 2"...
  std::function<void(const std::string& line, bool error)> log;
  uint32_t protocol = kProtocol;
  // The game chooses its new host itself, on each PC. One that asks for a room whose host goes on with
  // the others does not get it: after 15 s, `kept`. Off: whoever asks gets it.
  bool keep_rooms = true;
  std::function<void(RoomId)> kept;
  // Its owner sent this PC out of that room.
  std::function<void(RoomId)> sent_out;
  // Signed out without having asked, or out of a room with nobody left in reach: every room is lost.
  std::function<void()> gone;
  bool probe = false;  // development: the links and the packets every 5 s, and what should not be
};

class EpicService : public Service {
 public:
  // The account its server has just confirmed, with that server's proof of it (Firebase's id_token); an
  // empty number: none any more. Signs in by itself, and again whenever Epic asks for it.
  virtual void SetAccount(const std::string& number, const std::string& proof) = 0;
  // Self() is nobody until signed in.
};

// One for the whole program: Epic's SDK does not start twice. Null, with the reason in the log, without
// Epic's DLL beside the executable, or when the game was built without its SDK. Its end leaves every room
// first, for 5 s at most.
std::unique_ptr<EpicService> MakeEpicService(EpicSetup setup);

}  // namespace pgr4::online
