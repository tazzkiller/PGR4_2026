// pgr4_online_friends.h.
#include "pgr4_online_friends.h"

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string_view>
#include <vector>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

#include <rex/input/input_system.h>

#include "online/account.h"
#include "online/friends.h"
#include "online/letters.h"
#include "online/levels.h"
#include "pgr4_achievement_notice.h"
#include "pgr4_device_signs.h"
#include "pgr4_notice_sound.h"
#include "pgr4_online.h"
#include "pgr4_online_friends_text.h"
#include "pgr4_online_sessions.h"
#include "pgr4_wheel.h"
#include "pgr4_wheel_setup.h"  // its test track from the options

REX_EXTERN(sub_82505EE0);  // (Lua state, index): the number there
REX_EXTERN(sub_82309188);  // (a text, its name): its identifier
REX_EXTERN(sub_82881208);  // (a text): its letters
REX_EXTERN(sub_825BC9A0);  // (f1 line, info lines, a text, 0, -, side): one of the lines at the bottom
REX_EXTERN(sub_8260EA80);  // (the race's lobby): the selected player can be thrown out
REX_EXTERN(sub_8265AE58);  // (the race's players, a byte): that byte, whether its host is here

REXCVAR_DEFINE_BOOL(pgr4_online_notice_once, true, "PGR4",
                    "A notice of the friends does not come back once their window was opened");
REXCVAR_DEFINE_BOOL(pgr4_online_notice_accept, true, "PGR4",
                    "BACK held accepts the friend request a notice tells of, as it does an invitation");
REXCVAR_DEFINE_BOOL(pgr4_online_notice_top, true, "PGR4",
                    "The friends' notices at the top of the screen; off: at the bottom");
REXCVAR_DEFINE_BOOL(pgr4_online_notice_race_top, true, "PGR4",
                    "The notices at the same place in a race as in the menus, over the rear-view mirror; off: "
                    "racing alone, always under where it is");
REXCVAR_DEFINE_BOOL(pgr4_online_notice_window, true, "PGR4",
                    "The friends' notices are small windows of the game's own, with its sticker; off: a plain "
                    "black box (read when the game starts)");
// Tazz, 29/12/2026: « devrait simplement pas y avoir de condition pour les notifs, elles devraient toujours
// s'afficher, sauf en chargement ».
REXCVAR_DEFINE_BOOL(pgr4_online_notice_always, true, "PGR4",
                    "The notices are shown over whatever is on the screen, the game's windows, its saves, the "
                    "photo mode and the title screen too: only a loading hides them (off: they wait)");
REXCVAR_DEFINE_BOOL(pgr4_online_notice_missed, true, "PGR4",
                    "A friend request accepted while the game was closed or its connection was down is told "
                    "too (read when the game starts)");
// The console showed its own notices for a time of its own, which no file of the game says: Windows' "short"
// length for a toast. Its "long" one, 25 s, was the invitations' until 27/12/2026 (Tazz: "far too long").
REXCVAR_DEFINE_DOUBLE(pgr4_online_notice_seconds, 7, "PGR4",
                      "How long each of the friends' notices stays, an invitation too, in seconds (1 at least)");
REXCVAR_DEFINE_BOOL(pgr4_online_friends_join, true, "PGR4",
                    "A friend's party or custom race can be entered from the friends' list, uninvited, as the "
                    "game's sessions allow");
REXCVAR_DEFINE_BOOL(pgr4_online_friends_main_menu, true, "PGR4",
                    "Y opens the FRIENDS window in the main menu too, with an account connected (read as that "
                    "menu opens)");
// Tazz, 01/01/2027: « tu vas aussi mapper la touche guide qui permet d'ouvrir ce menu partout ».
// Tazz, 01/01/2027: « il faut toujours la bloquer en chargement », the wheel's, the controllers' and the keyboard's.
REXCVAR_DEFINE_BOOL(pgr4_guide_not_loading, true, "PGR4",
                    "The Guide button does nothing while the game is loading: nothing opens then, nor once it is over");
REXCVAR_DEFINE_BOOL(pgr4_online_guide_friends, true, "PGR4",
                    "Player 1's Xbox or PS button opens the FRIENDS window on any screen, with an account connected; "
                    "in a race, over its pause menu");
REXCVAR_DEFINE_BOOL(pgr4_online_friends, true, "PGR4",
                    "The online mode's friends: the FRIENDS window, notices, invitations and presence");
// Tazz, 29/12/2026: « cette touche déjà doit être inviter des amis ».
REXCVAR_DEFINE_BOOL(pgr4_online_invite_words, true, "PGR4",
                    "The line of a lobby that opens the list of friends says INVITE FRIENDS (off: the game's own "
                    "words, SEND AN INVITE)");
// Tazz, 29/12/2026: « si je n'étais pas sur mon nom la touche disparaissait ».
// He then asked for it « toujours à droite, au-dessus de changer les options ».
REXCVAR_DEFINE_BOOL(pgr4_online_invite_right, true, "PGR4",
                    "In a race's lobby, the line that invites is always there, at the right above the race's "
                    "options (off: at the left, hidden while the host is on another player)");
REXCVAR_DEFINE_BOOL(pgr4_online_invite_anywhere, true, "PGR4",
                    "An invitation accepted while offline, at the main menu or in a race alone, is still player "
                    "1's once the game is online");
REXCVAR_DEFINE_BOOL(pgr4_online_hide_player_review, true, "PGR4",
                    "The results of an online race no longer offer to submit a player review: that window was "
                    "the console's");
// Tazz, 01/01/2027: « il faudrait un autre onglet qui affiche tous les joueurs en ligne avec leur statut », « à droite
// ajouter mon statut : public / amis / invisible ».
REXCVAR_DEFINE_BOOL(pgr4_online_players, true, "PGR4",
                    "Everybody online in the friends' window, in its second tab, with each player's card, the "
                    "invitations of those who are not friends, and this player's own status; off: the friends alone, as "
                    "before (read when the game starts)");
REXCVAR_DEFINE_STRING(pgr4_online_status, "public", "PGR4",
                      "To whom this player is shown online: public, friends or invisible (its tab in the friends' window)");
// Tazz: « ajouter une icône pour dire si les joueurs jouent manette, volant, clavier ».
REXCVAR_DEFINE_BOOL(pgr4_online_device_signs, true, "PGR4",
                    "A sign before each player's nickname, in the friends' window and the online lobbies: a controller, "
                    "a wheel or a keyboard");
// Tazz: « je crois que ça écrit partie personnalisée quand on crée dans le online ou dans le 1 joueur ».
REXCVAR_DEFINE_BOOL(pgr4_online_custom_words, true, "PGR4",
                    "A custom race of the online mode is told as one, apart from those of a PC or a local network");
// Tazz: « Y amis au menu principal doit maintenant s'appeler online menu, et pareil pour le amis de jeu en ligne ».
REXCVAR_DEFINE_BOOL(pgr4_online_menu_name, true, "PGR4",
                    "The lines that open the friends' window, in the main menu and the online page, say ONLINE MENU "
                    "(off: FRIENDS)");
// Tazz: « on va devoir utiliser petite gâchette gauche/droite du coup, faut revoir les inputs pour ce menu ».
REXCVAR_DEFINE_BOOL(pgr4_online_shoulder_tabs, true, "PGR4",
                    "LB and RB turn the tabs of the friends' window, this player's status is the third, and X asks "
                    "whether to remove or to block (off: the d-pad turns two tabs, LB is the status and RB blocks; "
                    "read as the game starts)");
bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, pgr4_native_capture_dir set
void Pgr4SaveMenuSetting(const char* key, const std::string& value);  // src/pgr4_hooks.cpp: in pgr4.toml

namespace {

using namespace pgr4::online;
namespace text = pgr4::friends;
using Clock = std::chrono::steady_clock;

constexpr double kHoldTime = 1;  // the button that accepts, held
constexpr double kAskAgain = 1, kAskAgainMore = 1.5, kAskAgainMost = 60;  // friends.h's own

// The invitation accepted at the console's Guide, as XInviteGetAcceptedInfo gave it to the game: a byte
// that says it is there, then XINVITE_INFO (the invited, who invites, the title, the session: its
// identifier, its address and its key, and whether from a game).
constexpr uint32_t kInvite = 0x82C88E5F, kInviteBytes = 0x55, kInviteRoom = 0x15;
constexpr uint32_t kFirstUser = 0x82BFE2C0;    // player 1's copy of its user's entry: the identifier
// The race's players (sub_8265B2E8): +0 made, +1 joined, +0xC 1 once its host has sent this PC out.
constexpr uint32_t kRaceSession = 0x82A42AF8;
constexpr uint32_t kScreenState = 0x82CA6EB8;  // sub_82882AC8: 2 while a screen lives
constexpr uint32_t kPopupThere = 0x82CAA7A8;   // UIScreen.IsPopupActive's byte (sub_82892EE8)

constexpr int kRows = 8, kColumns = 10, kLines = 4;
enum Slot : uint32_t {
  kTitle,
  kName,
  kState = kName + kRows,
  kMessage = kState + kRows,
  kHelp,
  kCell = kHelp + 2,
  kEntry = kCell + kColumns * kLines,
  kEntryHelp,
  kInviteLine,
  kNote,
  kLeave = kNote + 2,
  kCardTitle,
  kCardMessage,
  kCardNext,  // above "back": what this player can do with that friend, or send them out of the party...
  kCardBack,
  kCardFirst,  // ...and then the friend's above it
  kOut,
  kMenuLine,  // the main menu's, at its right
  kTeamLine,  // a race's lobby: the game's own line that changes the team, at the left
  kTab,       // the second tab's name
  kCross,     // what turns them: LB before the first, or the d-pad between two
  kStatus,    // this player's own
  kCount,     // the row chosen, of how many
  kPlayerName,  // the card of a player of that tab: who,
  kPlayerDoing,  // what they are doing,
  kPlayerSays,   // what they are to this player, or what became of what was asked,
  kPlayerLine,   // and what can be done: two lines over "back"
  kThird = kPlayerLine + 3,  // the third tab's name
  kTurnRight,                // RB after the last
  kSlots
};
constexpr size_t kSlotChars = 224;

// Pgr4FriendsCall's `what`, and the buttons of kButton.
enum What {
  kOpen = 1, kPoll, kButton, kClosed, kNotice, kLeaveAnswer, kNoticePlace, kOutRead, kMenuLineOn,
  kView,   // the window as it is: the tab shown, how they turn, kViewSigns
  kSigns,  // the rows' signs: four values a row, 0 none, 1 + Device
  kLobbySigns,  // the same, of the lobby's lines
  kLoading,     // the game is loading, or no more
};
enum Button { kA = 1, kB, kX, kY, kRb, kStart, kUp, kDown, kLeft, kRight, kLb };
// Beside the tab shown: two with the d-pad between them, or two or three between LB and RB; the rows' signs.
enum : int { kViewCross = 4, kViewTwo = 8, kViewThree = 12, kViewSigns = 16 };
enum : int { kFriendsTab, kPlayersTab, kStatusTab };
// kButton's answer.
enum Sound { kSilent, kMove, kNext, kBack };
// kNotice's `a`, and its answer: 0 nothing, 1 a notice, 2 to 3 an invitation and how long the button has
// been held, or these.
enum : uint32_t { kInRace = 1, kPopup = 2, kIdle = 4, kLoaded = 8 };
constexpr double kPause = -1, kAskLeave = -2, kShowCard = -3, kLeaveParty = -4, kSayOut = -5, kPhotoBack = -6,
                 kOpenWindow = -7;

enum Page { kOnlinePage, kPartyLobby, kRaceLobby, kCardPage };
enum class Mode { kList, kConfirm, kLetters, kCard, kPlayer };  // kCard: the game's own screens'; kPlayer: the second tab's

std::mutex g_mutex;  // everything below
std::shared_ptr<Friends> g_friends;
bool g_everybody = false;  // pgr4_online_players as the game started
bool g_shoulders = false;  // pgr4_online_shoulder_tabs, with everybody's tab, as the game started
int g_doing = 0;           // what the game says this player is doing
int g_device = -1;         // what they play with, as last told
bool g_status_kept = true;  // in pgr4.toml
std::chrono::steady_clock::time_point g_status_at;  // when it changed
bool g_stopped = false;
std::string g_number, g_screen;
int g_language = 2;
std::u16string g_slots[kSlots];
uint32_t g_guest = 0;  // kSlots buffers of kSlotChars letters
std::vector<Pgr4Room> g_rooms;
uint64_t g_ticket = 1;  // of the questions to the service of the rooms

struct Window {
  bool open = false, closing = false;
  Page page = kOnlinePage;
  Mode mode = Mode::kList;
  std::string selected;  // its number
  size_t row = 0, top = 0;
  int tab = kFriendsTab;
  struct Place {
    std::string selected;
    size_t row = 0, top = 0;
  } places[3];    // where each tab was left
  bool watches = false;  // everybody online is being read
  Friend player;  // Mode::kPlayer: as last seen
  bool player_gone = false;
  FriendAsk confirm = FriendAsk::kRemove;
  bool confirm_join = false;  // into their game, instead of `confirm`
  bool confirm_which = false;  // A for `confirm`, or Y to block them
  std::string confirm_number, confirm_name;
  std::string typed;
  size_t line = 1, column = 0;
  std::u16string message;
  std::string card;  // kCard: whose
  bool own = false;  // this player's
  uint64_t card_id = 0;  // the game's own of that player
  bool can_send_out = false, asking_out = false;  // of the party this player leads; being asked whether to
  int card_tie = 0;  // 0 none, 1 + Tie
  std::vector<std::string> with;  // in a lobby: the players there
} g_window;
// The card the game just asked for (sub_826B0818), for the global update to open.
struct Card {
  bool asked = false, own = false;
  uint64_t id = 0;
  std::string name;
} g_card;
// The leader of this player's party sent them out of it: the party closed, then said once the game can.
struct SentOut {
  enum Step { kNone, kClosing, kToSay, kSaid } step = kNone;
  bool seen = false;  // kSaid: the popup
  double waited = 0;
  bool fault = false;
} g_out;
bool g_in_race = false;  // the last frame: nobody is sent out from a race
std::vector<RoomId> g_out_of;  // those parties: not entered again from the friends' list, uninvited
std::vector<Friend> g_list;  // as the window shows it

struct Notice {
  FriendNews news;
  uint32_t achievement = 0;  // one unlocked: no news of a friend
  std::u16string said;      // what became of a request accepted from its notice
  bool looked = false;      // an invitation: its room is there
  uint64_t ticket = 0;      // being asked
  Clock::time_point again;  // not before
  double wait = kAskAgain;
};
std::deque<Notice> g_notices;
std::optional<Notice> g_shown;
double g_shown_for = 0;
uint32_t g_shown_as = 0;               // another each time a notice comes
std::vector<std::string> g_accepting;  // nicknames of requests accepted from their notice, not answered yet
Clock::time_point g_tick;
bool g_visible = false;
double g_draw = 0;  // what the script draws: kNotice's answer from 0 on
int g_popup_was = -1;  // a notice being made: the game's byte before; -1: none

struct Hold {
  bool down = false, ours = false, done = false;
  uint32_t of = 0;  // the notice it began on: never another that came under the finger
  Clock::time_point since;
} g_hold;

// The invitation accepted, on its way to the game.
struct Join {
  enum Step { kNone, kLooking, kPausing, kAsking, kReady, kGiven } step = kNone;
  std::string number, name;
  RoomId room = 0;
  bool invited = false;  // the invitation ends with it
  bool stranger = false;  // not a friend, and uninvited: the places open to all only
  uint64_t ticket = 0;
  bool asked = false;  // kAsking: the popup seen
  double waited = 0;   // kGiven; in the photo mode, until the next B
  bool fault = false;
} g_join;

double Since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }

// ---- Texts.

// The players of the party and those of the race's lobby: sub_82674328 and sub_8266C458, the first and how
// many, +4 the next one. In each, its identifier and, after it, its nickname.
struct PlayerList {
  uint32_t all, first, count;
  const char* what;
};
constexpr PlayerList kPartyPlayers{0x82A42C40, 0x1EB60, 0x1EB68, "the party"};
constexpr PlayerList kLobbyPlayers{0x82A42B28, 0x21920, 0x21928, "the lobby"};

// Their identifiers' places.
std::vector<uint32_t> PlayersOf(const uint8_t* base, const PlayerList& list) {
  const auto u32 = [&](uint32_t at) { return rex::memory::load_and_swap<uint32_t>(base + at); };
  std::vector<uint32_t> players;
  const uint32_t all = u32(list.all);
  if (!all) return players;
  uint32_t left = std::min(u32(all + list.count), 64u);
  for (uint32_t one = u32(all + list.first); one && left; one = u32(one + 4), --left)
    players.push_back(one + 0xE0);
  return players;
}

// The nickname after an identifier, or nothing: a guest's has more than letters.
std::string NicknameAt(const uint8_t* base, uint32_t at) {
  std::string s;
  for (uint32_t i = at + 8; s.size() <= kLongestName; i += 2) {
    const uint16_t c = rex::memory::load_and_swap<uint16_t>(base + i);
    if (!c) break;
    s += c < 0x80 ? char(c) : '?';
  }
  return ValidName(s) ? s : std::string();
}

bool EndsWith(const std::string& s, std::string_view end);
// A nickname is one player's, whatever its capitals.
bool SameName(const std::string& a, const std::string& b) { return a.size() == b.size() && EndsWith(a, b); }

// In a lobby the window only invites: the friends who are connected and not there yet (Tazz, 27/12/2026).
// Everything else about friends is in the online page's.
bool Inviting() { return g_window.page == kPartyLobby || g_window.page == kRaceLobby; }

std::u16string Wide(std::string_view name) { return {name.begin(), name.end()}; }  // ASCII (ValidName)
std::u16string Say(text::Text what, std::string_view name = {}) {
  std::u16string s = text::kTexts[what][g_language];
  if (const size_t at = s.find(u"%1"); at != std::u16string::npos) s.replace(at, 2, Wide(name));
  return s;
}

// The buffer is the game's text from its first use on: only the letters change.
void Write(uint8_t* base, uint32_t slot) {
  if (!g_guest) return;
  const std::u16string& s = g_slots[slot];
  uint8_t* at = base + g_guest + slot * kSlotChars * 2;
  const size_t count = std::min(s.size(), kSlotChars - 1);
  for (size_t i = 0; i <= count; ++i) {
    const char16_t c = i < count ? s[i] : u'\0';
    at[2 * i] = uint8_t(c >> 8);
    at[2 * i + 1] = uint8_t(c);
  }
}
void Set(uint8_t* base, uint32_t slot, std::u16string s) {
  if (s.empty()) s = u" ";
  if (g_slots[slot] == s) return;
  g_slots[slot] = std::move(s);
  Write(base, slot);
}

std::u16string AtRight(std::initializer_list<text::Text> which);

void ComposeFixed(uint8_t* base) {
  Set(base, kCardBack, AtRight({text::kBtBack}));
  Set(base, kOut, Say(text::kSentOut));
  const bool menu = REXCVAR_GET(pgr4_online_menu_name);
  const std::u16string name = Say(menu ? text::kOnlineMenu : text::kTitle);
  Set(base, kEntry, name);
  Set(base, kEntryHelp, Say(menu && g_everybody ? text::kOnlineMenuHelp : text::kEntryHelp));
  Set(base, kMenuLine, name + u" ~~{Y}~~");  // as the game's own IDS_CHANGE_USERS there
  Set(base, kTab, Say(text::kPlayers));
  Set(base, kThird, Say(text::kStatusTab));
  Set(base, kTurnRight, u"~~{RB}~~");
}

const Friend* Selected() {
  return g_window.row < g_list.size() ? &g_list[g_window.row] : nullptr;
}

const Pgr4Room* RoomToInvite() {
  if (g_window.page == kOnlinePage) return nullptr;
  for (const Pgr4Room& room : g_rooms)
    if (room.party == (g_window.page == kPartyLobby)) return &room;
  return nullptr;
}

// A player's game this one can enter, from the online page: the one they invite to, or the one they are in when
// the game itself leaves it open: to its players' friends, or to everybody for who is not one (friends.h).
RoomId GameOf(const Friend& one, bool& party) {
  if (one.tie == Tie::kBlocked || (one.tie != Tie::kFriend && !g_everybody)) return 0;
  party = one.room ? one.party : one.playing_party;
  if (one.room) return one.room;
  if (std::find(g_out_of.begin(), g_out_of.end(), one.playing) != g_out_of.end()) return 0;
  return REXCVAR_GET(pgr4_online_friends_join) ? one.playing : 0;
}

constexpr int kCustom = 6;  // UIEnums.Presence.CUSTOM: the same one for FREE TIME, a local network and online
std::u16string DoingOf(const Friend& one) {
  if (!one.here) return Say(text::kAway);
  if (one.doing == kCustom && one.net && REXCVAR_GET(pgr4_online_custom_words)) return Say(text::kCustomOnline);
  return Say(text::Text(text::kDoing0 + std::clamp(one.doing, 0, kDoingMost)));
}

std::u16string StateOf(const Friend& one) {
  if (!g_window.tab) switch (one.tie) {  // everybody's tab says what each one is doing, whatever they are
    case Tie::kAsksMe:
      return Say(text::kAsksMe);
    case Tie::kAsked:
      return Say(text::kAsked);
    case Tie::kBlocked:
      return Say(text::kBlocked);
    case Tie::kFriend:
    case Tie::kStranger:
      break;
  }
  if (one.room) return Say(one.party ? text::kInvitesParty : text::kInvitesRace);
  if (one.invited_by_me) return Say(text::kInvited);
  return DoingOf(one);
}

std::u16string Buttons(std::initializer_list<text::Text> which) {
  std::u16string s;
  for (const text::Text one : which) {
    if (!s.empty()) s += u"    ";
    s += Say(one);
  }
  return s;
}

// The game's lines have the button before its words at the left of the screen and in its middle, after them
// at its right (its SetupInfoText and what it is given). Ours are written for the middle, the window's; the
// card's, a CustomPopup's, are at its right.
// A line's words with its button after them, as at the right of the game's screens, or before, as at the left.
std::u16string ButtonAt(std::u16string line, bool last) {
  const size_t from = line.find(u"~~{"), to = line.find(u"}~~");
  if (from == std::u16string::npos || to == std::u16string::npos || to < from) return line;
  const std::u16string button = line.substr(from, to + 3 - from);
  line.erase(from, to + 3 - from);
  while (!line.empty() && line.front() == u' ') line.erase(0, 1);
  while (!line.empty() && line.back() == u' ') line.pop_back();
  return last ? line + u" " + button : button + u" " + line;
}
// The same line on another button.
std::u16string On(std::u16string line, std::u16string_view button) {
  const size_t from = line.find(u"~~{"), to = line.find(u"}~~");
  if (from != std::u16string::npos && to != std::u16string::npos && from < to)
    line.replace(from + 3, to - from - 3, button);
  return line;
}
std::u16string AtRight(std::initializer_list<text::Text> which) {
  std::u16string s;
  for (const text::Text one : which) {
    std::u16string words = Say(one);
    if (words.starts_with(u"~~{")) words = ButtonAt(std::move(words), true);
    s += (s.empty() ? u"" : u"    ") + words;
  }
  return s;
}

std::vector<std::wstring> Letters() {
  std::vector<std::wstring> lines = LetterRows();
  lines.insert(lines.begin(), L"1234567890");
  return lines;
}

// The card's player as the list has them.
const Friend* OnCard() {
  for (const Friend& one : g_list)
    if (SameName(one.name, g_window.card)) return &one;
  return nullptr;
}

// This player's own: the nickname alone (Tazz, 27/12/2026).
void ComposeCard(uint8_t* base) {
  const Window& w = g_window;
  std::u16string message, next;
  const FriendsState state = g_friends ? g_friends->state() : FriendsState::kOff;
  if (w.own) {
  } else if (state != FriendsState::kThere) {
    message = Say(state == FriendsState::kOpening   ? text::kOpening
                  : state == FriendsState::kRefused ? text::kRefused
                                                    : text::kUnreachable);
  } else if (const Friend* one = OnCard()) {
    switch (one->tie) {
      case Tie::kAsksMe:
        message = Say(text::kNoticeRequest, w.card);
        next = AtRight({text::kBtAccept, text::kBtRefuse});
        break;
      case Tie::kFriend:
        message = Say(text::kIsFriend);
        break;
      case Tie::kAsked:
        message = Say(text::kSentTo, w.card);
        next = AtRight({text::kBtCancel});
        break;
      case Tie::kBlocked:
        message = Say(text::kBlockedByMe, w.card);
        next = AtRight({text::kBtUnblock});
        break;
      case Tie::kStranger:  // not in the friends' list
        break;
    }
  } else {
    message = Say(text::kNotFriend);
    next = AtRight({text::kBtAddFriend});
  }
  if (g_friends && g_friends->Asking()) next.clear();  // no button is taken until the answer (CardButton)
  if (w.asking_out) {  // the game's own question before it sends a player out of a race's lobby
    Set(base, kCardTitle, Say(text::kSendOutTitle));
    Set(base, kCardMessage, Say(text::kAskSendOut));
  } else {
    Set(base, kCardTitle, Wide(w.card));
    Set(base, kCardMessage, w.message.empty() ? message : w.message);
  }
  const std::u16string none;
  Set(base, kCardFirst, w.can_send_out && !w.asking_out ? next : none);
  Set(base, kCardNext, w.asking_out ? AtRight({text::kBtYes}) : w.can_send_out ? AtRight({text::kBtSendOut}) : next);
  Set(base, kCardBack, AtRight({w.asking_out ? text::kBtNo : text::kBtBack}));
}

// The card of a player of everybody's tab. A line's button is A for their game, or the invitation to this player's,
// Y and X for what they are to this player.
struct PlayerCan {
  bool add = false, answer = false, cancel = false, join = false, invite = false;
};
PlayerCan CanWith(const Friend& one) {
  PlayerCan can;
  if (!g_friends) return can;
  const bool waits = g_friends->Asking();  // no button is taken until the answer
  if (g_friends->state() == FriendsState::kThere && !waits) {
    can.add = one.tie == Tie::kStranger;
    can.answer = one.tie == Tie::kAsksMe;
    can.cancel = one.tie == Tie::kAsked;
  }
  if (Inviting()) {
    const std::vector<std::string>& with = g_window.with;
    const bool there = std::any_of(with.begin(), with.end(), [&](const std::string& n) { return SameName(n, one.name); });
    can.invite = one.here && !there && !waits && RoomToInvite();
  } else {
    bool party;
    can.join = g_join.step == Join::kNone && GameOf(one, party);
  }
  return can;
}

void ComposePlayer(uint8_t* base) {
  const Window& w = g_window;
  const Friend& one = w.player;
  std::u16string says = w.message;
  if (says.empty()) switch (one.tie) {
    case Tie::kAsksMe:
      says = Say(text::kNoticeRequest, one.name);
      break;
    case Tie::kFriend:
      says = Say(text::kIsFriend);
      break;
    case Tie::kAsked:
      says = Say(text::kSentTo, one.name);
      break;
    case Tie::kBlocked:
    case Tie::kStranger:
      says = Say(text::kNotFriend);
      break;
  }
  const PlayerCan can = CanWith(one);
  const auto by_y = [](text::Text what) { return On(ButtonAt(Say(what), true), u"Y"); };  // A is their game's
  std::u16string what, game;
  if (can.add) what = by_y(text::kBtAddFriend);
  if (can.answer) what = by_y(text::kBtAccept) + u"    " + AtRight({text::kBtRefuse});
  if (can.cancel) what = AtRight({text::kBtCancel});
  if (can.join) game = AtRight({text::kBtJoin});
  if (can.invite) game = AtRight({text::kBtInvite});
  Set(base, kPlayerName, Wide(one.name));
  Set(base, kPlayerDoing, one.room ? StateOf(one) : one.invited_by_me ? Say(text::kInvited) : DoingOf(one));
  Set(base, kPlayerSays, says);
  // "Back" always last (Tazz, 27/12/2026), the others right above it.
  const bool both = !what.empty() && !game.empty();
  Set(base, kPlayerLine, both ? what : u"");
  Set(base, kPlayerLine + 1, both ? game : what + game);
  Set(base, kPlayerLine + 2, AtRight({text::kBtBack}));
}

bool AsksMe(const std::string& number) {
  return std::any_of(g_list.begin(), g_list.end(),
                     [&](const Friend& one) { return one.number == number && one.tie == Tie::kAsksMe; });
}

void ComposeWindow(uint8_t* base) {
  if (g_window.mode == Mode::kCard) return ComposeCard(base);
  Window& w = g_window;
  if (w.mode == Mode::kPlayer) ComposePlayer(base);
  const bool letters = w.mode == Mode::kLetters;
  std::u16string title = Say(text::kTitle);
  if (Inviting()) {  // the words of the line that opened it, without its button: "INVITE FRIENDS"
    std::u16string line = g_slots[kInviteLine];
    if (const size_t from = line.find(u"~~{"), to = line.find(u"}~~"); from < to && to != std::u16string::npos)
      line.erase(from, to + 3 - from);
    while (!line.empty() && line.front() == u' ') line.erase(0, 1);
    while (!line.empty() && line.back() == u' ') line.pop_back();
    if (!line.empty()) title = line;
  }
  std::u16string count;
  if (!letters && g_list.size() > kRows)
    count = Wide(std::to_string(w.row + 1) + "/" + std::to_string(g_list.size()));
  if (!g_everybody && !count.empty()) title += u"  " + std::exchange(count, {});
  Set(base, kTitle, title);
  Set(base, kCount, count);
  Set(base, kCross, g_shoulders ? u"~~{LB}~~" : u"~~{DP}~~");
  const bool status = g_everybody && !g_shoulders && g_friends && !Inviting();  // without a tab of its own
  Set(base, kStatus, status ? Say(text::Text(text::kStanding0 + int(g_friends->standing()))) : u"");
  for (int i = 0; i < kRows; ++i) {
    const size_t at = w.top + size_t(i);
    const bool there = !letters && at < g_list.size();
    Set(base, kName + i, there ? Wide(g_list[at].name) : u"");
    Set(base, kState + i, there ? StateOf(g_list[at]) : u"");
  }
  if (w.tab == kStatusTab && g_friends)
    for (int i = 0; i < 3; ++i) {
      Set(base, kName + i, Say(text::Text(text::kStandingName0 + i)));
      if (i == int(g_friends->standing())) Set(base, kState + i, Say(text::kCurrent));
    }
  const std::vector<std::wstring> lines = Letters();
  for (int line = 0; line < kLines; ++line)
    for (int column = 0; column < kColumns; ++column) {
      const std::wstring& all = lines[size_t(line)];
      Set(base, kCell + line * kColumns + column,
          letters && size_t(column) < all.size() ? std::u16string(1, char16_t(all[size_t(column)])) : u"");
    }
  std::u16string message = w.message;
  if (letters) {
    Set(base, kName, Say(text::kEnterName) + u" " + Wide(w.typed) + u"_");
  } else if (w.mode == Mode::kConfirm && w.confirm_which) {
    message = Say(AsksMe(w.confirm_number) ? text::kAskWhichRequest : text::kAskWhich, w.confirm_name);
  } else if (w.mode == Mode::kConfirm) {
    bool party = false;
    const auto one = std::find_if(g_list.begin(), g_list.end(),
                                  [&](const Friend& f) { return f.number == w.confirm_number; });
    if (w.confirm_join && one != g_list.end()) GameOf(*one, party);
    message = Say(w.confirm_join                   ? party ? text::kAskJoinParty : text::kAskJoinRace
                  : w.confirm == FriendAsk::kBlock ? text::kAskBlock
                                                   : text::kAskRemove,
                  w.confirm_name);
  } else if (w.mode == Mode::kPlayer) {
    message.clear();  // on the card
  } else if (message.empty() && w.tab == kStatusTab) {
    message = Say(text::Text(text::kStandingSays0 + int(w.row)));
  } else if (message.empty() && w.tab) {
    switch (g_friends ? g_friends->players_state() : FriendsState::kOff) {
      case FriendsState::kOpening:
        message = Say(text::kPlayersOpening);
        break;
      case FriendsState::kThere:
        if (g_list.empty()) message = Say(text::kPlayersEmpty);
        break;
      case FriendsState::kOff:
      case FriendsState::kUnreachable:
        message = Say(text::kPlayersUnreachable);
        break;
      case FriendsState::kRefused:
        message = Say(text::kPlayersRefused);
        break;
    }
  } else if (message.empty()) {
    switch (g_friends ? g_friends->state() : FriendsState::kOff) {
      case FriendsState::kOpening:
        message = Say(text::kOpening);
        break;
      case FriendsState::kThere:
        if (g_list.empty()) message = Say(Inviting() ? text::kNoneToInvite : text::kEmpty);
        break;
      case FriendsState::kOff:
      case FriendsState::kUnreachable:
        message = Say(text::kUnreachable);
        break;
      case FriendsState::kRefused:
        message = Say(text::kRefused);
        break;
    }
  }
  Set(base, kMessage, message);
  std::u16string first, second = Buttons({text::kBtAdd, text::kBtBack});
  if (letters) {
    first = Buttons({text::kBtLetter, text::kBtErase});
    second = Buttons({text::kBtSend, text::kBtBack});
  } else if (w.mode == Mode::kConfirm && w.confirm_which) {
    first = On(Say(AsksMe(w.confirm_number) ? text::kBtRefuse : text::kBtRemove), u"A") + u"    " +
            On(Say(text::kBtBlock), u"Y");
    second = Say(text::kBtBack);
  } else if (w.mode == Mode::kConfirm) {
    first = Buttons({text::kBtYes, text::kBtNo});
    second.clear();
  } else if (w.tab == kStatusTab) {
    const bool other = g_friends && int(w.row) != int(g_friends->standing());
    second = other ? Buttons({text::kBtLetter, text::kBtBack}) : Say(text::kBtBack);
  } else if (w.tab) {
    second = Selected() ? Buttons({text::kBtCard, text::kBtBack}) : Say(text::kBtBack);
  } else if (Inviting()) {
    second = Selected() && RoomToInvite() ? Buttons({text::kBtInvite, text::kBtBack}) : Say(text::kBtBack);
  } else if (const Friend* one = Selected()) {
    bool party;
    std::u16string block = Say(text::kBtBlock);  // on its own button, or asked after X: "REMOVE / BLOCK"
    if (const size_t at = block.find(u"}~~"); g_shoulders && at != std::u16string::npos)
      block = u" /" + block.substr(at + 3);
    else
      block = u"    " + block;
    switch (one->tie) {
      case Tie::kAsksMe:
        first = Buttons({text::kBtAccept, text::kBtRefuse}) + block;
        break;
      case Tie::kFriend:
        if (GameOf(*one, party))
          first = Buttons({text::kBtJoin, text::kBtRemove}) + block;
        else
          first = Say(text::kBtRemove) + block;
        break;
      case Tie::kAsked:
        first = Buttons({text::kBtCancel});
        break;
      case Tie::kBlocked:
        first = Buttons({text::kBtUnblock});
        break;
      case Tie::kStranger:  // everybody's tab alone
        break;
    }
  }
  Set(base, kHelp, first);
  Set(base, kHelp + 1, second);
}

// ---- The list, the same player kept selected when it changes.

size_t Rows() { return g_window.tab == kStatusTab ? 3 : g_list.size(); }

void Select(size_t row) {
  Window& w = g_window;
  const size_t count = Rows();
  w.row = count ? std::min(row, count - 1) : 0;
  w.selected = w.row < g_list.size() ? g_list[w.row].number : "";
  if (w.row < w.top) w.top = w.row;
  if (w.row >= w.top + kRows) w.top = w.row - kRows + 1;
  if (w.top + kRows > count) w.top = count > kRows ? count - kRows : 0;
}

void ReadList() {
  const bool everybody = g_window.tab == kPlayersTab;
  g_list.clear();
  if (g_friends && g_window.tab != kStatusTab) g_list = everybody ? g_friends->Players() : g_friends->List();
  if (Inviting()) {
    const std::vector<std::string>& with = g_window.with;
    const size_t left_out = std::erase_if(g_list, [&](const Friend& one) {
      const auto there = [&](const std::string& name) { return SameName(name, one.name); };
      return (!everybody && one.tie != Tie::kFriend) || !one.here || std::any_of(with.begin(), with.end(), there);
    });
    static size_t last = ~size_t(0);
    if (const size_t now = g_list.size() * 1000 + left_out; std::exchange(last, now) != now && Pgr4P2Probe())
      REXLOG_INFO("PGR4 online friends probe: to invite: {} listed, {} left out, {} players there, room {}",
                  g_list.size(), left_out, with.size(), RoomToInvite() != nullptr);
  }
  size_t row = g_window.row;
  for (size_t i = 0; i < g_list.size(); ++i)
    if (g_list[i].number == g_window.selected) row = i;
  Select(row);
}

// As they are known best: who is online, with the invitations of those who are not friends, then the friends' list.
std::optional<Friend> Find(const std::string& number) {
  if (!g_friends) return {};
  if (g_everybody)
    for (Friend& one : g_friends->Players())
      if (one.number == number) return std::move(one);
  for (Friend& one : g_friends->List())
    if (one.number == number) return std::move(one);
  return {};
}

// The question of the window is about somebody no longer in the list: their account deleted, or the friendship
// ended by them, under it.
bool QuestionOver() {
  return g_window.mode == Mode::kConfirm && g_friends && g_friends->state() == FriendsState::kThere &&
         !Find(g_window.confirm_number);
}

// ---- The room of an invitation.

// The question's answer, whatever became of who asked. `open`: of the places left, those for anybody.
void Looked(uint64_t ticket, bool there, bool answered, int places, int open) {
  std::lock_guard lock(g_mutex);
  if (g_join.step == Join::kLooking && g_join.ticket == ticket) {
    if (Pgr4P2Probe())
      REXLOG_INFO("PGR4 online friends probe: their game: answered {}, there {}, {} places left ({} for anybody), "
                  "invited {}, a stranger's {}",
                  answered, there, places, open, g_join.invited, g_join.stranger);
    if (!answered) {
      g_window.message = Say(text::kNoAnswer);
      g_join = {};
    } else if (!there) {
      g_window.message = Say(text::kGone);
      if (g_friends && g_join.invited) g_friends->Ask(FriendAsk::kAnswerInvite, g_join.number);
      g_join = {};
    } else if (places == 0 || (g_join.stranger && open <= 0)) {
      g_window.message = Say(text::kNoPlace);
      g_join = {};
    } else {
      g_window.closing = true;
      g_join.step = Join::kPausing;
    }
    return;
  }
  for (auto it = g_notices.begin(); it != g_notices.end(); ++it) {
    if (it->ticket != ticket) continue;
    it->ticket = 0;
    if (Pgr4P2Probe())
      REXLOG_INFO("PGR4 online friends probe: the invitation's room: answered {}, there {}", answered, there);
    if (!answered) {
      it->again = Clock::now() + std::chrono::duration_cast<Clock::duration>(
                                     std::chrono::duration<double>(it->wait));
      it->wait = std::min(it->wait * kAskAgainMore, kAskAgainMost);
    } else if (there) {
      it->looked = true;
    } else {
      REXLOG_INFO("PGR4 online: an invitation to a room that is no more: left out");
      if (g_friends) g_friends->Ask(FriendAsk::kAnswerInvite, it->news.number);
      g_notices.erase(it);
    }
    return;
  }
}

// The ticket, or 0: nobody to ask yet.
uint64_t Look(RoomId room) {
  const uint64_t ticket = g_ticket++;
  return Pgr4OnlineFindRoom(room, [ticket](bool there, bool answered, int places, int open) {
    Looked(ticket, there, answered, places, open);
  })
             ? ticket
             : 0;
}

bool InRoom(RoomId room) {
  return std::any_of(g_rooms.begin(), g_rooms.end(), [&](const Pgr4Room& one) { return one.id == room; });
}

// ---- The window's buttons.

void Ask(FriendAsk ask, const std::string& who, RoomId room = 0, bool party = false) {
  if (g_friends) g_friends->Ask(ask, who, room, party);
}

void Confirm(FriendAsk ask, const Friend& one) {
  g_window.mode = Mode::kConfirm;
  g_window.confirm = ask;
  g_window.confirm_join = g_window.confirm_which = false;
  g_window.confirm_number = one.number;
  g_window.confirm_name = one.name;
}

// Into that friend's game, the player having said yes: whether it is there still is asked first.
void StartJoin(const std::string& number) {
  Window& w = g_window;
  if (g_join.step != Join::kNone) return;  // one at a time
  const std::optional<Friend> one = Find(number);
  bool party = false;
  const RoomId room = one ? GameOf(*one, party) : 0;
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 online friends probe: join from the list: a game {}, party {}, invited {}, doing {}",
                room != 0, party, one && one->room, one ? one->doing : -1);
  if (!room) {
    w.message = Say(text::kGone);  // left while the question was asked
    return;
  }
  const bool invited = one->room != 0;
  if (InRoom(room)) {
    w.message = Say(text::kSame);
    if (invited) Ask(FriendAsk::kAnswerInvite, one->number);
    return;
  }
  g_join = {};
  g_join.step = Join::kLooking;
  g_join.number = one->number;
  g_join.name = one->name;
  g_join.room = room;
  g_join.invited = invited;
  g_join.stranger = !invited && one->tie != Tie::kFriend;
  g_join.ticket = Look(room);
  if (!g_join.ticket) {
    g_join = {};
    w.message = Say(text::kNoAnswer);
  }
}

constexpr const char* kStandings[] = {"public", "friends", "invisible"};  // pgr4_online_status
Standing StandingKept() {
  for (int i = 0; i < 3; ++i)
    if (REXCVAR_GET(pgr4_online_status) == kStandings[i]) return Standing(i);
  return Standing::kEverybody;
}
// Once the button rests: each press would write the file again.
void KeepStatus(bool now) {
  if (g_status_kept || (!now && Since(g_status_at) < 1)) return;
  g_status_kept = true;
  Pgr4SaveMenuSetting("pgr4_online_status", "\"" + REXCVAR_GET(pgr4_online_status) + "\"");
  REXLOG_INFO("PGR4 online: this player's status: {}, written to pgr4.toml", REXCVAR_GET(pgr4_online_status));
}

// Another tab: each one's own row kept, and everybody's read once it is on the screen.
Sound Turn(int tab) {
  Window& w = g_window;
  if (!g_everybody || w.tab == tab) return kSilent;
  w.places[w.tab] = {w.selected, w.row, w.top};
  w.tab = tab;
  w.selected = w.places[tab].selected;
  w.row = tab == kStatusTab && g_friends ? size_t(g_friends->standing()) : w.places[tab].row;  // the one in force
  w.top = w.places[tab].top;
  if (tab == kPlayersTab && g_friends && !std::exchange(w.watches, true))
    g_friends->Watch(true);  // until the window closes
  ReadList();
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 online friends probe: tab {}: {} listed, state {}", tab, g_list.size(),
                g_friends ? int(g_friends->players_state()) : -1);
  return kMove;
}

// Around, as the game's own leaderboards turn their three lists with the same two buttons (HallOfFame.lua).
Sound TurnBy(int by) {
  const int tabs = Inviting() ? 2 : 3;  // in a lobby the window only invites: no status there
  return Turn((g_window.tab + by + tabs) % tabs);
}

void TakeStanding(int which) {
  g_friends->SetStanding(Standing(which));
  REXCVAR_SET(pgr4_online_status, kStandings[which]);
  g_status_kept = false;
  g_status_at = Clock::now();
}
Sound NextStanding() {
  if (!g_everybody || !g_friends || Inviting()) return kSilent;
  const int next = (int(g_friends->standing()) + 1) % 3;
  TakeStanding(next);
  g_window.message = Say(text::Text(text::kStandingSays0 + next));
  return kNext;
}

Sound PlayerButton(int button) {
  Window& w = g_window;
  if (button == kB) {
    w.mode = Mode::kList;
    return kBack;
  }
  const Friend one = w.player;
  const PlayerCan can = CanWith(one);
  if (button == kA && can.join) {
    StartJoin(one.number);
    return kNext;
  }
  if (button == kA && can.invite) {
    const Pgr4Room* room = RoomToInvite();
    Pgr4OnlineLetBack(one.name);
    Ask(FriendAsk::kInvite, one.number, room->id, room->party);
    return kNext;
  }
  if (button == kY && (can.add || can.answer)) {
    if (can.add)
      Ask(FriendAsk::kAdd, one.name);
    else
      Ask(FriendAsk::kAccept, one.number);
    return kNext;
  }
  if (button == kX && (can.answer || can.cancel)) {
    Ask(FriendAsk::kRemove, one.number);  // refused or withdrawn
    return kNext;
  }
  return kSilent;
}

// The card's player, as known now. Gone: as they were, but away, with nothing more to enter nor to invite them to.
void ReadPlayer() {
  Window& w = g_window;
  if (w.mode != Mode::kPlayer) return;
  const std::optional<Friend> now = Find(w.player.number);
  const bool gone = !now || (!now->here && !now->room);
  if (std::exchange(w.player_gone, gone) != gone && Pgr4P2Probe())
    REXLOG_INFO("PGR4 online friends probe: the card's player {}", gone ? "gone" : "there again");
  if (now) {
    if (now->tie != w.player.tie) w.message.clear();  // the answer said how it was before
    w.player = *now;
  } else {
    w.player.here = w.player.invited_by_me = false;
    w.player.room = w.player.playing = 0;
    if (w.player.tie == Tie::kFriend || w.player.tie == Tie::kAsksMe || w.player.tie == Tie::kAsked)
      w.player.tie = Tie::kStranger;  // in no list any more
  }
}

Sound ListButton(int button) {
  Window& w = g_window;
  const size_t count = Rows();
  // The d-pad too, for a wheel without the two others.
  if (g_shoulders && (button == kLb || button == kLeft)) return TurnBy(-1);
  if (g_shoulders && (button == kRb || button == kRight)) return TurnBy(1);
  if (button == kLeft || button == kRight) return Turn(button == kRight);
  if (button == kLb) return NextStanding();
  if (button == kUp || button == kDown) {
    if (count < 2) return kSilent;
    Select(button == kUp ? (w.row + count - 1) % count : (w.row + 1) % count);
    return kMove;
  }
  if (button == kB) {
    w.closing = true;
    return kBack;
  }
  if (w.tab == kStatusTab) {
    if (button != kA || !g_friends || int(w.row) == int(g_friends->standing())) return kSilent;
    TakeStanding(int(w.row));
    return kNext;
  }
  if (w.tab) {
    const Friend* one = Selected();
    if (button != kA || !one) return kSilent;
    w.player = *one;
    w.player_gone = false;
    w.mode = Mode::kPlayer;
    return kNext;
  }
  if (Inviting() && button != kA) return kSilent;
  if (button == kY) {
    w.mode = Mode::kLetters;
    w.typed.clear();
    w.line = 1;
    w.column = 0;
    return kNext;
  }
  const Friend* one = Selected();
  if (!one) return kSilent;
  if (button == kRb && (one->tie == Tie::kAsksMe || one->tie == Tie::kFriend)) {
    Confirm(FriendAsk::kBlock, *one);
    return kNext;
  }
  if (button == kX) {
    if (one->tie == Tie::kFriend || (g_shoulders && one->tie == Tie::kAsksMe)) {
      Confirm(FriendAsk::kRemove, *one);
      w.confirm_which = g_shoulders;
      return kNext;
    }
    Ask(FriendAsk::kRemove, one->number);  // refused, withdrawn or no longer blocked
    return kNext;
  }
  if (button != kA) return kSilent;
  if (one->tie == Tie::kAsksMe) {
    Ask(FriendAsk::kAccept, one->number);
    return kNext;
  }
  if (one->tie != Tie::kFriend) return kSilent;
  if (!Inviting()) {  // the question first (Tazz, 27/12/2026)
    bool party;
    if (g_join.step != Join::kNone || !GameOf(*one, party)) return kSilent;  // its button is not shown
    Confirm(FriendAsk::kRemove, *one);
    w.confirm_join = true;
    return kNext;
  }
  const Pgr4Room* room = RoomToInvite();
  if (room) {
    Pgr4OnlineLetBack(one->name);
    Ask(FriendAsk::kInvite, one->number, room->id, room->party);
  } else {
    w.message = Say(text::kNoRoom);
  }
  return kNext;
}

Sound LettersButton(int button) {
  Window& w = g_window;
  const std::vector<std::wstring> lines = Letters();
  const size_t wide = lines[w.line].size();
  switch (button) {
    case kUp:
    case kDown:
      w.line = (w.line + (button == kUp ? kLines - 1 : 1)) % kLines;
      w.column = std::min(w.column, lines[w.line].size() - 1);
      return kMove;
    case kLeft:
    case kRight:
      w.column = (w.column + (button == kLeft ? wide - 1 : 1)) % wide;
      return kMove;
    case kA: {
      const std::string more = w.typed + char(lines[w.line][w.column]);
      if (!ValidName(more)) return kSilent;  // too long, or a digit first
      w.typed = more;
      return kNext;
    }
    case kX:
      if (w.typed.empty()) return kSilent;
      w.typed.pop_back();
      return kBack;
    case kStart:
      if (w.typed.empty()) return kSilent;
      Ask(FriendAsk::kAdd, w.typed);
      w.mode = Mode::kList;
      return kNext;
    case kB:
      w.mode = Mode::kList;
      return kBack;
    default:
      return kSilent;
  }
}

// B is the popup's own, but for the question's no.
Sound CardButton(uint8_t* base, int button) {
  Window& w = g_window;
  if (w.asking_out) {
    if (button != kA && button != kB) return kSilent;
    w.asking_out = false;
    if (button == kB) return kBack;
    const bool out = Pgr4OnlineSendOut(base, w.card_id, w.card);
    if (Pgr4P2Probe()) REXLOG_INFO("PGR4 online friends probe: card: sent out {}", out);
    w.closing = true;  // gone meanwhile: the card has nothing more to say either
    return kNext;
  }
  if (button == kRb) {
    if (!w.can_send_out) return kSilent;
    w.asking_out = true;
    return kNext;
  }
  if (w.own || !g_friends || g_friends->state() != FriendsState::kThere || g_friends->Asking()) return kSilent;
  const Friend* one = OnCard();
  if (!one) {
    if (button != kA) return kSilent;
    Ask(FriendAsk::kAdd, w.card);
    return kNext;
  }
  if (button == kA && one->tie == Tie::kAsksMe) {
    Ask(FriendAsk::kAccept, one->number);
    return kNext;
  }
  if (button != kX || one->tie == Tie::kFriend) return kSilent;
  Ask(FriendAsk::kRemove, one->number);  // refused, withdrawn or no longer blocked
  return kNext;
}

Sound ButtonPressed(uint8_t* base, int button) {
  Window& w = g_window;
  if (!w.open || w.closing) return kSilent;
  ReadList();
  w.message.clear();
  if (QuestionOver()) {
    w.mode = Mode::kList;
    return kSilent;
  }
  switch (w.mode) {
    case Mode::kList:
      return ListButton(button);
    case Mode::kLetters:
      return LettersButton(button);
    case Mode::kCard:
      return CardButton(base, button);
    case Mode::kPlayer:
      ReadPlayer();
      return PlayerButton(button);
    case Mode::kConfirm: {
      // Never the button that asked: pressed twice, it blocks nobody.
      const bool block = button == kY && w.confirm_which;
      if (button != kA && button != kB && !block) return kSilent;
      w.mode = Mode::kList;
      if (button == kB) return kBack;
      if (w.confirm_join)
        StartJoin(w.confirm_number);
      else
        Ask(block ? FriendAsk::kBlock : w.confirm, w.confirm_number);
      return kNext;
    }
  }
  return kSilent;
}

std::u16string AnswerSays(const FriendAnswer& answer) {
  const std::string& name = answer.name;
  std::u16string s;
  switch (answer.outcome) {
    case FriendOutcome::kDone:
      if (answer.ask == FriendAsk::kAdd) s = Say(text::kSentTo, name);
      if (answer.ask == FriendAsk::kAccept) s = Say(text::kNowFriends, name);
      break;  // the list says the rest
    case FriendOutcome::kAccepted:
      s = Say(text::kNowFriends, name);
      break;
    case FriendOutcome::kNobody:
      s = Say(text::kNobody);
      break;
    case FriendOutcome::kYourself:
      s = Say(text::kYourself);
      break;
    case FriendOutcome::kAlready:
      s = Say(text::kAlready, name);
      break;
    case FriendOutcome::kAlreadyAsked:
      s = Say(text::kAlreadyAsked, name);
      break;
    case FriendOutcome::kBlockedByMe:
      s = Say(text::kBlockedByMe, name);
      break;
    case FriendOutcome::kCannot:
      if (name.empty()) break;  // gone from the list meanwhile, which shows it
      s = Say(answer.ask == FriendAsk::kInvite ? text::kCannotInvite : text::kCannotAdd, name);
      break;
    case FriendOutcome::kFull:
      s = Say(text::kFull);
      break;
    case FriendOutcome::kUnreachable:
      s = Say(text::kNoAnswer);
      break;
  }
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 online friends probe: ask {} answered {}", int(answer.ask), int(answer.outcome));
  return s;
}

bool Always() { return REXCVAR_GET(pgr4_online_notice_always); }

// The answer to a request accepted from its notice, told by another. False: it is of something else.
bool TellAccepted(const FriendAnswer& answer) {
  if (answer.ask != FriendAsk::kAccept ||
      !std::erase_if(g_accepting, [&](const std::string& name) { return SameName(name, answer.name); }))
    return false;
  Notice notice;
  notice.news.kind = FriendNews::kAccepted;
  notice.news.name = answer.name;
  notice.said = AnswerSays(answer);
  if (!notice.said.empty()) g_notices.push_front(std::move(notice));
  return true;
}

// What the script draws: -1 to close, else where the bar is: a row, 100 none, 200 on a letter; 300 more with the
// card of a player over it.
double Poll(uint8_t* base) {
  Window& w = g_window;
  if (!w.open) return -1;
  if (Inviting()) {
    w.with.clear();
    for (const uint32_t at : PlayersOf(base, w.page == kPartyLobby ? kPartyPlayers : kLobbyPlayers))
      if (std::string name = NicknameAt(base, at); !name.empty()) w.with.push_back(std::move(name));
  }
  ReadList();
  if (QuestionOver()) {
    w.mode = Mode::kList;
    if (Pgr4P2Probe()) REXLOG_INFO("PGR4 online friends probe: the question over, its friend gone");
  }
  if (g_friends)
    while (const auto answer = g_friends->Answer())
      if (!Always() || !TellAccepted(*answer)) w.message = AnswerSays(*answer);
  ReadPlayer();
  if (w.mode == Mode::kCard) {
    const bool can = !w.own && !g_in_race && Pgr4OnlineCanSendOut(base, w.card_id);
    if (std::exchange(w.can_send_out, can) != can && Pgr4P2Probe())
      REXLOG_INFO("PGR4 online friends probe: card: can be sent out {}, being asked {}", can, w.asking_out);
    if (!can) w.asking_out = false;  // gone, or this player no longer leads, under the question
    const Friend* one = OnCard();
    const int tie = one ? 1 + int(one->tie) : 0;
    if (std::exchange(w.card_tie, tie) != tie) {
      w.message.clear();  // the answer said how it was before
      if (Pgr4P2Probe())
        REXLOG_INFO("PGR4 online friends probe: card: own {}, tie {}, state {}", w.own, tie,
                    g_friends ? int(g_friends->state()) : -1);
    }
  }
  ComposeWindow(base);
  if (w.closing) return -1;
  if (w.mode == Mode::kCard) return 0;
  if (w.mode == Mode::kLetters) return double(200 + w.line * kColumns + w.column);
  const double bar = Rows() ? double(w.row - w.top) : 100;
  return w.mode == Mode::kPlayer ? 300 + bar : bar;
}

// The signs before the nicknames on the screen (kSigns).
double Signs() {
  double all = 0;
  const Window& w = g_window;
  if (!REXCVAR_GET(pgr4_online_device_signs) || w.mode == Mode::kLetters || w.mode == Mode::kCard) return 0;
  for (int i = kRows - 1; i >= 0; --i) {
    const size_t at = w.top + size_t(i);
    const bool there = at < g_list.size() && g_list[at].here;
    all = all * 4 + (there ? std::clamp(g_list[at].device, -1, int(kKeyboard)) + 1 : 0);
  }
  return all;
}

void CloseWindow() {
  if (!g_window.open) return;
  if (g_window.watches && g_friends) g_friends->Watch(false);
  g_window = {};
  KeepStatus(true);
  if (g_join.step == Join::kLooking) g_join = {};  // closed before the answer: no longer wanted
  if (Pgr4P2Probe()) REXLOG_INFO("PGR4 online friends probe: window closed");
}

// ---- The notices, once a frame, whatever the screen.

bool EndsWith(const std::string& s, std::string_view end) {
  if (s.size() < end.size()) return false;
  for (size_t i = 0; i < end.size(); ++i)
    if (std::tolower(static_cast<unsigned char>(s[s.size() - end.size() + i])) !=
        std::tolower(static_cast<unsigned char>(end[i])))
      return false;
  return true;
}
// The race's screens that take the console's Guide for a pause (GUIDE_ENABLED): the race itself at once, the
// countdown once it is over. A rolling start does not in a network race: asked again until it is paused.
bool PausesItself() {
  for (const char* one : {"InGame\\HUD.lua", "InGame\\321Go.lua", "InGame\\RollingStart.lua"})
    if (EndsWith(g_screen, one)) return true;
  return false;
}
// A photo being framed or kept, where the notices waited (pgr4_online_notice_always off). Not the lists of the
// photos already taken. The photo itself never has a notice on it: its shutter draws the scene again for it,
// without anything of the screens (sub_824B86F8).
bool PhotoScreen() {
  if (g_screen.find("PhotoMode\\") == std::string::npos) return false;
  if (!REXCVAR_GET(pgr4_online_invite_anywhere)) return true;
  for (const char* list : {"UIShowYourPhotos.lua", "UIShowPhotoFullScreen.lua", "UploadPhoto.lua"})
    if (EndsWith(g_screen, list)) return false;
  return true;
}

void EndJoin() {
  if (g_join.invited) Ask(FriendAsk::kAnswerInvite, g_join.number);
  g_join = {};
}

void GiveInvite(uint8_t* base) {
  using rex::memory::store_and_swap;
  uint8_t* at = base + kInvite;
  std::memset(at, 0, kInviteBytes);
  std::memcpy(at + 1, base + kFirstUser, 8);
  const rex::Runtime* runtime = rex::Runtime::instance();
  const auto* kernel = runtime ? runtime->kernel_state() : nullptr;
  store_and_swap<uint32_t>(at + 0x11, kernel ? kernel->title_id() : 0);
  store_and_swap<uint64_t>(at + kInviteRoom, g_join.room);
  at[0] = 1;
  std::erase(g_out_of, g_join.room);  // invited again: as any friend's from here
}

// Sent out of the party: the scripts close it at once, as they do when they leave it; in a race with the
// others, its end comes first. The game says so then, as it does to a player its host sent out of a race.
double StepOut(uint8_t* base, uint32_t flags, double since) {
  if (const RoomId party = Pgr4OnlineSentOut(base)) {
    REXLOG_INFO("PGR4 online: sent out of the party by its leader, at {}", g_screen);
    if (g_out_of.size() >= 16) g_out_of.erase(g_out_of.begin());
    g_out_of.push_back(party);
    g_out = {};
    g_out.step = SentOut::kClosing;
    if (g_window.open) g_window.closing = true;
    return kLeaveParty;
  }
  SentOut& o = g_out;
  g_in_race = flags & kInRace;
  if (o.step == SentOut::kNone) return std::nan("");
  if (g_join.step > Join::kLooking) {  // on their way to another game: it says enough
    o = {};
    return std::nan("");
  }
  const bool idle = (flags & kIdle) && !(flags & kPopup) && !(flags & kInRace) && !g_window.open;
  switch (o.step) {
    case SentOut::kNone:
      break;
    case SentOut::kClosing: {
      const bool closed = !base[0x82A42C31];  // the party's own "active"
      if (!closed && Pgr4P2Probe()) REXLOG_WARN("PGR4 online friends probe: FAULT: the party not closed");
      o.step = SentOut::kToSay;
      [[fallthrough]];
    }
    case SentOut::kToSay:
      if (idle) {
        o.step = SentOut::kSaid;
        o.seen = false;
        o.waited = 0;
        return kSayOut;
      }
      break;
    case SentOut::kSaid:
      if (flags & kPopup) {
        o.seen = true;
      } else if (idle) {
        if (o.seen) o.step = SentOut::kToSay;  // another screen came under it, unread
        o.waited += since;
        if (o.waited > 3 && !std::exchange(o.fault, true) && Pgr4P2Probe())
          REXLOG_WARN("PGR4 online friends probe: FAULT: sent out, and not said at {}", g_screen);
      }
      break;
  }
  return std::nan("");
}

// The photo mode's two pages where a photo is being framed. Not those of a photo taken: theirs to keep first.
bool FramesPhoto() {
  return EndsWith(g_screen, "PhotoMode\\PhotoMode.lua") || EndsWith(g_screen, "PhotoMode\\PhotoEffects.lua");
}

// The invitation accepted: a race paused and the question asked, then given to the game. NaN: nothing
// for the script to do. A message of the game on the screen is theirs to answer first.
double StepJoin(uint8_t* base, uint32_t flags, double since) {
  Join& j = g_join;
  const bool idle = (flags & kIdle) && !(flags & kPopup) && !g_window.open;
  switch (j.step) {
    case Join::kNone:
    case Join::kLooking:
      break;
    case Join::kPausing:
      if (!idle) break;
      if (PhotoScreen()) {  // out of it first, by B as they would
        if (!FramesPhoto() || (j.waited -= since) > 0) break;
        j.waited = 0.5;
        return kPhotoBack;
      }
      if (!(flags & kInRace)) {
        j.step = Join::kReady;
        break;
      }
      if (PausesItself()) return kPause;
      Set(base, kLeave, Say(text::kLeave, j.name));
      j.step = Join::kAsking;
      j.asked = false;
      return kAskLeave;
    case Join::kAsking:
      if (flags & kPopup)
        j.asked = true;
      else if (j.asked && (flags & kIdle))
        j.step = Join::kPausing;  // the race went on to another screen under the question
      break;
    case Join::kReady:
      if (!idle) break;
      if (InRoom(j.room)) {
        EndJoin();
        break;
      }
      GiveInvite(base);
      REXLOG_INFO("PGR4 online: an invitation accepted, at {}", g_screen);
      j.step = Join::kGiven;
      j.waited = 0;
      break;
    case Join::kGiven:
      if (!base[kInvite]) {  // XboxLive.StartSearchForInviteSesion took it, or ClearInvite
        REXLOG_INFO("PGR4 online: the invitation taken by the game");
        EndJoin();
        break;
      }
      if (idle) j.waited += since;
      if (j.waited > 10 && !std::exchange(j.fault, true) && Pgr4P2Probe())
        REXLOG_WARN("PGR4 online friends probe: FAULT: an invitation not taken by the game in 10 s at {}",
                    g_screen);
      break;
  }
  return std::nan("");
}

// The Guide button, pressed: the window over the screen there is, where the console's own list of friends came; and
// away when pressed again, as that one went. In a race its pause comes first, which the button makes by itself
// (GUIDE_ENABLED, src/pgr4_hooks.cpp), then its menu, for the race not to go on under the window. A question of the
// game's, a photo being framed: theirs first, the press is left.
struct Guide {
  bool asked = false;
  double waited = 0;
};
Guide g_guide;
std::atomic<bool> g_loading{false};  // as the game's scripts have it (UIGlobals.IsLoading)
constexpr double kGuideMost = 3;  // s: no pause by then, and there will be none (a race just finished)

double StepGuide(uint32_t flags, double since) {
  if (!g_guide.asked) return std::nan("");
  const auto over = [](const char* how) {
    if (Pgr4P2Probe()) REXLOG_INFO("PGR4 online friends probe: the Guide button: {}, at {}", how, g_screen);
    g_guide = {};
  };
  if (Pgr4GuideWaitsForLoading()) {  // pressed just before it
    over("left, a loading");
  } else if (g_window.open) {
    g_window.closing = true;
    over("the window away");
  } else if ((flags & kPopup) || PhotoScreen() || g_join.step > Join::kLooking || g_out.step != SentOut::kNone) {
    over("left, something else first");
  } else if (!(flags & kIdle) || PausesItself()) {
    // The countdown pauses once it is over.
    if (!EndsWith(g_screen, "InGame\\321Go.lua") && (g_guide.waited += since) > kGuideMost) over("left, no pause");
  } else {
    over("the window opens");
    return kOpenWindow;
  }
  return std::nan("");
}

bool StillInvites(const FriendNews& news) {
  const std::optional<Friend> one = Find(news.number);
  return one && (one->tie == Tie::kFriend || (g_everybody && one->tie != Tie::kBlocked)) && one->room == news.room;
}

// One request, told by its notice; several together have no name (friends.cpp).
bool OneRequest(const FriendNews& news) {
  return news.kind == FriendNews::kRequests && !news.number.empty();
}

bool StillAsks(const FriendNews& news) {
  const std::optional<Friend> one = Find(news.number);
  return one && one->tie == Tie::kAsksMe;
}

// BACK held says yes to it.
bool CanHold(const Notice& one) {
  return one.news.kind == FriendNews::kInvite ||
         (OneRequest(one.news) && REXCVAR_GET(pgr4_online_notice_accept));
}

bool Holding() { return g_hold.ours && g_hold.of == g_shown_as; }

// Those unlocked since the last frame, before the friends' notices and in their order.
void TakeAchievements() {
  if (!Pgr4AchievementNotices()) return;
  for (const uint32_t id : Pgr4UnlockedAchievements()) {
    Notice notice;
    notice.news.kind = FriendNews::kAccepted;  // one that only tells
    notice.achievement = id;
    const auto after = std::find_if(g_notices.begin(), g_notices.end(),
                                    [](const Notice& one) { return !one.achievement; });
    g_notices.insert(after, std::move(notice));
    if (Pgr4P2Probe()) REXLOG_INFO("PGR4 achievements probe: {} unlocked, at {}", id, g_screen);
  }
}

// The window open says it already: the online page's lists everybody, a card is of one player.
bool OnScreen(const FriendNews& news) {
  if (Always()) return false;  // told all the same
  if (!g_window.open || news.kind == FriendNews::kInvite || Inviting()) return false;
  return g_window.page == kOnlinePage || SameName(news.name, g_window.card);
}

bool OnScreen(const Notice& one) { return !one.achievement && OnScreen(one.news); }

void TakeNews() {
  if (!g_friends) return;
  for (FriendNews& news : g_friends->News()) {
    if (Pgr4P2Probe())
      REXLOG_INFO("PGR4 online friends probe: news {} ({})", int(news.kind), news.count);
    if (OnScreen(news)) continue;
    std::erase_if(g_notices, [&](const Notice& one) {
      return !one.achievement && one.news.kind == news.kind &&
             (news.kind == FriendNews::kRequests || one.news.number == news.number);
    });
    Notice notice;
    notice.news = std::move(news);
    g_notices.push_back(std::move(notice));
  }
  for (Notice& one : g_notices)
    if (one.news.kind == FriendNews::kInvite && !one.looked && !one.ticket && Clock::now() >= one.again) {
      one.ticket = Look(one.news.room);
      if (!one.ticket) {
        one.again = Clock::now() + std::chrono::duration_cast<Clock::duration>(
                                       std::chrono::duration<double>(one.wait));
        one.wait = std::min(one.wait * kAskAgainMore, kAskAgainMost);
      }
    }
  std::erase_if(g_notices, [](const Notice& one) {
    if (OneRequest(one.news)) return !StillAsks(one.news);  // withdrawn, or answered elsewhere
    if (one.news.kind != FriendNews::kInvite) return false;
    const bool here = InRoom(one.news.room);  // there already: the friend's own list says so again
    if (here) Ask(FriendAsk::kAnswerInvite, one.news.number);
    return here || !StillInvites(one.news);
  });
}

// The window empties the answers as it opens, and shows those that come after: it tells those of the notices.
void TakeAccepted() {
  if (g_accepting.empty() || !g_friends) return;
  if (g_window.open) {
    if (!Always()) g_accepting.clear();
    return;
  }
  while (const auto answer = g_friends->Answer()) TellAccepted(*answer);
}

// Where the top of a notice goes, of 480: above the game's own windows, which start at 51 in the lobbies (the
// plain box: on the line of its titles, UIGlobals.screen.safe_top). In a race too (Tazz, 29/12/2026: « mets les
// notifs partout comme dans les menus »): over the rear-view mirror, from 32 to 96, which the game shows in two
// of its views only (sub_824CF060). They were under its place until then, whatever the view.
double NoticePlace(uint8_t* base) {
  if (!REXCVAR_GET(pgr4_online_notice_top)) return 372;
  constexpr uint32_t kViews = 0x82B5EDD4;  // NumViewports
  if (!REXCVAR_GET(pgr4_online_notice_race_top) && rex::memory::load_and_swap<uint32_t>(base + kViews) < 2)
    for (const char* one : {"InGame\\HUD.lua", "InGame\\321Go.lua", "InGame\\RollingStart.lua"})
      if (EndsWith(g_screen, one)) return 100;
  return REXCVAR_GET(pgr4_online_notice_window) ? 3 : 28.8;
}

void ComposeNotice(uint8_t* base) {
  const FriendNews& news = g_shown->news;
  const text::Text where = REXCVAR_GET(pgr4_online_menu_name) ? text::kNoticeWhereMenu : text::kNoticeWhere;
  std::u16string first, second;
  if (g_shown->achievement) {
    uint32_t image = 0;
    if (!Pgr4AchievementOf(g_shown->achievement, g_language, second, image))
      REXLOG_WARN("PGR4 achievements: {} has no name", g_shown->achievement);
    Set(base, kNote, Say(text::kAchievement));
    Set(base, kNote + 1, second);
    return;
  }
  // A notice of one line would leave half the window empty: it says where the friends are, as the requests' does.
  if (REXCVAR_GET(pgr4_online_notice_window)) second = Say(where);
  if (!g_shown->said.empty()) {
    Set(base, kNote, g_shown->said);
    Set(base, kNote + 1, second);
    return;
  }
  switch (news.kind) {
    case FriendNews::kRequests:
      first = news.count == 1 ? Say(text::kNoticeRequest, news.name)
                              : Say(text::kNoticeRequests, std::to_string(news.count));
      second = Say(CanHold(*g_shown) ? text::kNoticeHold : where);
      break;
    case FriendNews::kAccepted:
      first = Say(text::kNowFriends, news.name);
      break;
    case FriendNews::kInvite:
      first = Say(news.party ? text::kNoticeParty : text::kNoticeRace, news.name);
      second = Say(text::kNoticeHold);
      break;
  }
  Set(base, kNote, first);
  Set(base, kNote + 1, second);
}

double Tick(uint8_t* base, uint32_t flags) {
  const Clock::time_point now = Clock::now();
  const bool card = std::exchange(g_card.asked, false);
  const double since = std::chrono::duration<double>(now - std::exchange(g_tick, now)).count();
  if (g_popup_was >= 0) {  // the script did not come to its end
    REXLOG_WARN("PGR4 online: FAULT: a notice not made to its end, at {}", g_screen);
    base[kPopupThere] = uint8_t(std::exchange(g_popup_was, -1));
  }
  if (rex::memory::load_and_swap<uint32_t>(base + kScreenState) != 2) {
    g_visible = false;
    return 0;
  }
  // A screen that changes closes the window over it, whose end is not always asked for.
  if (g_window.open && !(flags & kPopup)) CloseWindow();
  // Sent out of the race by its host: the game says it once no popup is there (sub_8260E6B0), and for it the
  // console's Guide was none. So ours goes away.
  if (g_window.open && !g_window.closing && base[kRaceSession] && base[kRaceSession + 1] &&
      rex::memory::load_and_swap<uint32_t>(base + kRaceSession + 0xC) == 1) {
    REXLOG_INFO("PGR4 online: sent out of the race by its host, a window open: closed for the game to say it");
    g_window.closing = true;
  }
  if (g_friends) {
    g_rooms = Pgr4OnlineRooms(base);
    std::vector<RoomId> rooms;
    // The race before the party, which its players have left meanwhile (sub_8266E700).
    const Pgr4Room* playing = nullptr;
    for (const Pgr4Room& one : g_rooms) {
      rooms.push_back(one.id);
      if (!playing || playing->party) playing = &one;
    }
    g_friends->SetRooms(rooms);
    const bool enter = playing && playing->friends_enter && REXCVAR_GET(pgr4_online_friends_join);
    g_friends->SetPlaying(enter ? playing->id : 0, enter && playing->party, enter && playing->open);
    // The game goes online before it says the custom race, or after: as it is now.
    g_friends->SetDoing(g_doing, g_doing == kCustom && Pgr4Online());
    KeepStatus(false);
  }
  TakeNews();
  TakeAccepted();
  TakeAchievements();
  // The list open says what a notice said: not again once it is closed, the request answered.
  if (g_window.open && REXCVAR_GET(pgr4_online_notice_once)) {
    std::erase_if(g_notices, [](const Notice& one) { return OnScreen(one); });
    if (g_shown && OnScreen(*g_shown)) g_shown.reset();
  }
  double step = 0;  // something for the script to do
  if (g_friends) {
    step = StepOut(base, flags, since);
    if (std::isnan(step)) step = StepJoin(base, flags, since);
    if (std::isnan(step)) step = StepGuide(flags, since);
    if (std::isnan(step)) step = 0;
    if (step && !Always()) {
      g_visible = false;
      return step;
    }
  }
  // The wheel's test track from the options (01/01/2027): its keys are its own, none accepts an invitation. They wait, as for a
  // loading.
  const bool track = Pgr4WheelTrack();
  if (track) flags &= ~(kIdle | kLoaded);
  const bool can = (flags & kIdle) && !(flags & kPopup) && !g_window.open && !PhotoScreen() &&
                   g_join.step == Join::kNone && g_out.step == SentOut::kNone;
  const bool show = Always() ? (flags & kLoaded) != 0 : can;
  if (Pgr4P2Probe() && (!g_notices.empty() || g_shown)) {  // why a notice waits, each time it changes
    static uint32_t last = ~0u;
    const uint32_t now_is = flags | uint32_t(g_window.open) << 4 | uint32_t(PhotoScreen()) << 5 |
                            uint32_t(g_join.step) << 6 | uint32_t(can) << 10 | uint32_t(show) << 11;
    if (std::exchange(last, now_is) != now_is)
      REXLOG_INFO("PGR4 online friends probe: {} waiting, shown {}, can {}, show {}: flags {}, window {}, join {}, "
                  "at {}",
                  g_notices.size(), g_shown.has_value(), can, show, flags, g_window.open, int(g_join.step), g_screen);
    static double hidden = 0;  // no loading is that long
    if (show || track || !Always()) {
      hidden = 0;
    } else if (hidden < 60 && (hidden += since) >= 60) {
      REXLOG_WARN("PGR4 online friends probe: FAULT: a notice waits for a loading of 60 s, at {}", g_screen);
    }
  }
  if (card) {
    if (Pgr4P2Probe())
      REXLOG_INFO("PGR4 online friends probe: card {}: flags {}, window {}, join {}, at {}",
                  can ? "opens" : "left out", flags, g_window.open, int(g_join.step), g_screen);
    if (can && !step) {
      if (!Always()) {
        g_visible = false;
        return kShowCard;
      }
      step = kShowCard;
    }
  }
  const bool held = std::exchange(g_hold.done, false) && g_hold.of == g_shown_as;
  if (g_shown && OneRequest(g_shown->news)) {
    if (!StillAsks(g_shown->news)) {
      g_shown.reset();
    } else if (held) {
      g_accepting.push_back(g_shown->news.name);
      Ask(FriendAsk::kAccept, g_shown->news.number);
      REXLOG_INFO("PGR4 online: a friend request accepted from its notice, at {}", g_screen);
      g_shown.reset();
    }
  }
  if (g_shown && g_shown->news.kind == FriendNews::kInvite) {
    if (held) {
      if (g_window.open) g_window.closing = true;  // the friends' window, for them to leave
      g_join = {};
      g_join.step = Join::kPausing;
      g_join.number = g_shown->news.number;
      g_join.name = g_shown->news.name;
      g_join.room = g_shown->news.room;
      g_join.invited = true;
      g_shown.reset();
    } else if (InRoom(g_shown->news.room)) {
      Ask(FriendAsk::kAnswerInvite, g_shown->news.number);
      g_shown.reset();
    } else if (!StillInvites(g_shown->news)) {
      g_shown.reset();
    }
  }
  if (g_shown) {
    if (g_visible && show) g_shown_for += since;
    const double most = g_shown->achievement ? Pgr4AchievementNoticeSeconds()
                                             : std::max(1.0, REXCVAR_GET(pgr4_online_notice_seconds));
    if (g_shown_for >= most && !Holding()) {  // never taken from under the finger
      if (Pgr4P2Probe())
        REXLOG_INFO("PGR4 online friends probe: notice {} (achievement {}) shown {:.1f} s",
                    int(g_shown->news.kind), g_shown->achievement, g_shown_for);
      g_shown.reset();
    }
  }
  if (!g_shown && show) {
    const auto next = std::find_if(g_notices.begin(), g_notices.end(), [](const Notice& one) {
      if (one.achievement || one.news.kind != FriendNews::kInvite) return true;
      // Not while the player is on their way to another game.
      return one.looked && g_join.step == Join::kNone && g_out.step == SentOut::kNone;
    });
    if (next != g_notices.end()) {
      g_shown = std::move(*next);
      g_notices.erase(next);
      g_shown_for = 0;
      ++g_shown_as;
      if (g_shown->achievement) Pgr4WantAchievementPicture(g_shown->achievement);
      ComposeNotice(base);
      Pgr4NoticeSound();
      REXLOG_INFO("PGR4: a notice, of {}, at {}{}",
                  g_shown->achievement                             ? "an achievement"
                  : g_shown->news.kind == FriendNews::kRequests ? "friend requests"
                  : g_shown->news.kind == FriendNews::kAccepted ? "a new friend"
                                                                   : "an invitation",
                  g_screen, flags & kPopup ? ", over a window" : "");
      if (Pgr4P2Probe())
        REXLOG_INFO("PGR4 online friends probe: notice {} (achievement {}) at {}, its top at {:.1f} of 480",
                    int(g_shown->news.kind), g_shown->achievement, g_screen, NoticePlace(base));
    }
  }
  g_visible = g_shown && show;
  g_draw = 0;
  if (g_visible) g_draw = CanHold(*g_shown) ? 2 + (Holding() ? std::min(Since(g_hold.since) / kHoldTime, 1.0) : 0.0) : 1;
  return step ? step : g_draw;
}

// The notice's pieces are the screen's, never the popup's over it. UIButtons.AddButton gives a popup what is
// made while there is one (sub_82896ED8): it then slides in and out with it and goes away with it (sub_828899E8,
// sub_82885790). The screen's are found and moved all the same meanwhile (sub_828857F8 looks there first).
void MakeNotice(uint8_t* base, bool begins) {
  if (begins && g_popup_was < 0)
    g_popup_was = std::exchange(base[kPopupThere], uint8_t(0));
  else if (!begins && g_popup_was >= 0)
    base[kPopupThere] = uint8_t(std::exchange(g_popup_was, -1));
}

std::string Id(uint32_t slot) { return std::to_string(kFriendsText + slot); }

// The main menu's line, each frame: 1 while the online mode can be entered, as for PLAY ONLINE (the account
// connected). `drawn`: what its script shows, 0 or 1; -1: it waits for the popup over it to go; 2: the game's
// own line of that place is there instead.
double MenuLine(uint8_t* base, double drawn) {
  static double said = 0;  // the answer before
  static Clock::time_point asked, followed;
  if (drawn == 2) {
    REXLOG_WARN("PGR4 online: the main menu has the game's own line on Y: without FRIENDS");
    return 0;
  }
  const bool ready = Pgr4OnlineReady(base), friends = Pgr4FriendsOn();
  const double on = ready && friends ? 1 : 0;
  if (on != said)
    REXLOG_INFO("PGR4 online: FRIENDS on Y in the main menu {} (ready {}, friends {}, address {}, cable {})",
                on ? "shown" : "left out", ready, friends, base[0x82A7E7D9], base[0x82A7E7DA]);
  if (drawn == on || drawn == -1 || Since(asked) > 0.5) followed = Clock::now();  // another visit there
  asked = Clock::now();
  if (Pgr4P2Probe() && Since(followed) > 2) {
    REXLOG_WARN("PGR4 online friends probe: FAULT: the main menu's line drawn {}, wanted {}", drawn, on);
    followed = Clock::now();
  }
  said = on;
  return on;
}

}  // namespace

void Pgr4FriendsStart(const StoreServer& server, std::function<void()> renew, double haste) {
  if (!REXCVAR_GET(pgr4_online_friends)) {
    REXLOG_INFO("PGR4 online: without the friends (pgr4_online_friends)");
    return;
  }
  if (server.project.empty()) return;
  FriendsSetup setup;
  setup.server = server;
  setup.renew = std::move(renew);
  setup.haste = haste;
  setup.accepted_away = REXCVAR_GET(pgr4_online_notice_missed);
  setup.everybody = REXCVAR_GET(pgr4_online_players);
  setup.standing = StandingKept();
  REXLOG_INFO("PGR4 online: everybody online {}, this player's status {}", setup.everybody ? "listed" : "left out",
              kStandings[int(setup.standing)]);
  setup.log = [](const std::string& line, bool error) {
    if (error)
      REXLOG_WARN("PGR4 online: {}", line);
    else
      REXLOG_INFO("PGR4 online: {}", line);
  };
  const bool everybody = setup.everybody;
  auto friends = std::make_shared<Friends>(std::move(setup));
  std::lock_guard lock(g_mutex);
  g_friends = std::move(friends);
  g_everybody = everybody;
  g_shoulders = everybody && REXCVAR_GET(pgr4_online_shoulder_tabs);
}

void Pgr4FriendsAccount(const std::string& number, const std::string& name, const std::string& proof) {
  std::shared_ptr<Friends> friends;
  {
    std::lock_guard lock(g_mutex);
    if (g_stopped || !g_friends) return;
    friends = g_friends;
    if (g_number != number) {
      g_number = number;
      // Those of the account before; an achievement is of the player of this PC.
      std::erase_if(g_notices, [](const Notice& one) { return !one.achievement; });
      if (g_shown && !g_shown->achievement) g_shown.reset();
      g_accepting.clear();
      g_hold = {};
      if (g_join.step != Join::kGiven) g_join = {};
    }
  }
  friends->SetAccount(number, name, proof);
}

void Pgr4FriendsStop() {
  Pgr4NoticeSoundStop();
  std::shared_ptr<Friends> friends;
  {
    std::lock_guard lock(g_mutex);
    g_stopped = true;
    friends = std::move(g_friends);
    // The new friends whose notice was never on the screen: the next session tells them.
    KeepStatus(true);
    const auto not_told = [&](const Notice& one) {
      if (friends && !one.achievement && one.news.kind == FriendNews::kAccepted && !one.news.number.empty())
        friends->NotTold(one.news.number);
    };
    for (const Notice& one : g_notices) not_told(one);
    if (g_shown && !g_shown_for) not_told(*g_shown);
  }
}  // it says goodbye here, outside the lock

void Pgr4FriendsDoing(int doing) {
  std::lock_guard lock(g_mutex);
  g_doing = doing;
  if (g_friends) g_friends->SetDoing(doing, doing == kCustom && Pgr4Online());
}

bool Pgr4FriendsOn() {
  std::lock_guard lock(g_mutex);
  return g_friends != nullptr;
}

std::vector<std::string> Pgr4FriendsNumbers() {
  std::lock_guard lock(g_mutex);
  std::vector<std::string> numbers;
  if (g_friends)
    for (const Friend& one : g_friends->List())
      if (one.tie == Tie::kFriend) numbers.push_back(one.number);
  return numbers;
}

std::string Pgr4FriendsNickname(uint64_t player) {
  std::lock_guard lock(g_mutex);
  if (g_friends)
    for (const Friend& one : g_friends->List())
      if (one.tie == Tie::kFriend && pgr4::online::PlayerBits(one.number) == player) return one.name;
  return {};
}

void Pgr4FriendsScreen(const std::string& name) {
  // Those loaded over a screen, which stays.
  if (name.find("Popups\\") != std::string::npos || name.find("PopUps\\") != std::string::npos ||
      EndsWith(name, kFriendsScript))
    return;
  std::lock_guard lock(g_mutex);
  g_screen = name;
}

bool Pgr4GuideWaitsForLoading() {
  return g_loading.load(std::memory_order_relaxed) && REXCVAR_GET(pgr4_guide_not_loading);
}

bool Pgr4FriendsGuide(const uint8_t* base) {
  if (!REXCVAR_GET(pgr4_online_guide_friends) || !Pgr4OnlineReady(base)) return false;  // before the lock: see MenuLine
  std::lock_guard lock(g_mutex);
  if (!g_friends) return false;
  g_guide = {true, 0};
  return true;
}

bool Pgr4FriendsJoining(const uint8_t* base) {
  if (!base[kInvite]) return false;
  std::lock_guard lock(g_mutex);
  return g_join.step == Join::kGiven;
}

void Pgr4FriendsJoinLost(uint8_t* base) {
  std::lock_guard lock(g_mutex);
  if (g_join.step != Join::kGiven) return;
  REXLOG_WARN("PGR4 online: the invitation given up: the game cannot go online");
  std::memset(base + kInvite, 0, kInviteBytes);
  EndJoin();
}

// The game empties at each frame an invitation whose reader is none of the players signed in
// (sub_826559A0). On the console a player has one identifier; here going online changes it.
void Pgr4FriendsJoinReader(uint8_t* base) {
  if (!base[kInvite] || !REXCVAR_GET(pgr4_online_invite_anywhere)) return;
  std::lock_guard lock(g_mutex);
  if (g_join.step != Join::kGiven) return;
  std::memcpy(base + kInvite + 1, base + kFirstUser, 8);
  if (Pgr4P2Probe()) REXLOG_INFO("PGR4 online friends probe: the invitation follows player 1's identifier");
}

bool Pgr4FriendsHasText(uint32_t id) { return id >= kFriendsText && id < kFriendsText + kSlots; }

uint32_t Pgr4FriendsText(uint8_t* base, uint32_t id, int language) {
  std::lock_guard lock(g_mutex);
  const bool first = !g_guest;
  if (first) g_guest = rex::system::kernel_memory()->SystemHeapAlloc(kSlots * kSlotChars * 2);
  if (!g_guest) return 0;
  if (first || g_language != language) {
    g_language = std::clamp(language, 0, text::kLanguages - 1);
    ComposeFixed(base);
    if (g_window.open) ComposeWindow(base);
    if (g_shown) ComposeNotice(base);
    if (g_join.step == Join::kAsking) Set(base, kLeave, Say(text::kLeave, g_join.name));
    for (uint32_t i = 0; i < kSlots; ++i) {
      if (g_slots[i].empty()) g_slots[i] = u" ";
      Write(base, i);
    }
  }
  return g_guest + (id - kFriendsText) * kSlotChars * 2;
}

double Pgr4FriendsCall(uint8_t* base, double what, double a) {
  if (what == double(kMenuLineOn)) return MenuLine(base, a);  // before the lock: it asks the account's
  if (what == double(kLoading)) {
    g_loading.store(a == 1, std::memory_order_relaxed);
    if (Pgr4P2Probe()) REXLOG_INFO("PGR4 online friends probe: {}", a == 1 ? "the game is loading" : "the loading is over");
    return 0;
  }
  std::lock_guard lock(g_mutex);
  const int asked = std::isnan(what) ? 0 : int(what), with = std::isnan(a) ? 0 : int(a);
  // Without the friends, the notices of the achievements only.
  if (!g_friends && (!Pgr4AchievementNotices() || (asked != kNotice && asked != kNoticePlace)))
    return asked == kPoll ? -1 : 0;
  switch (asked) {
    case kOpen:
      g_window = {};
      g_window.open = true;
      g_window.page = Page(std::clamp(with, int(kOnlinePage), int(kCardPage)));
      if (g_window.page == kCardPage) {
        g_window.mode = Mode::kCard;
        g_window.card = g_card.name;
        g_window.own = g_card.own;
        g_window.card_id = g_card.id;
        g_window.card_tie = -1;
      }
      g_list.clear();
      if (REXCVAR_GET(pgr4_online_device_signs)) Pgr4WantDeviceSigns();
      while (const auto answer = g_friends->Answer())
        if (Always()) TellAccepted(*answer);
      if (Pgr4P2Probe())
        REXLOG_INFO("PGR4 online friends probe: window {} open, {} listed, state {}, to invite {}",
                    int(g_window.page), g_friends->List().size(), int(g_friends->state()),
                    RoomToInvite() != nullptr);
      return Poll(base);
    case kPoll:
      return Poll(base);
    case kButton: {
      const Sound sound = ButtonPressed(base, with);
      if (Pgr4P2Probe())
        REXLOG_INFO("PGR4 online friends probe: button {}: {}, mode {}, row {}/{}", with, int(sound),
                    int(g_window.mode), g_window.row, g_list.size());
      ComposeWindow(base);
      return sound;
    }
    case kView:
      return g_window.tab | (!g_everybody ? 0 : !g_shoulders ? kViewCross : Inviting() ? kViewTwo : kViewThree) |
             (REXCVAR_GET(pgr4_online_device_signs) && Pgr4DeviceSignsReady() ? kViewSigns : 0);
    case kSigns:
      return Signs();
    case kLobbySigns:
      return Pgr4LobbySigns();
    case kClosed:
      CloseWindow();
      return 0;
    case kNotice:
      return Tick(base, uint32_t(with));
    case kNoticePlace:  // 1: which notice this is, and at its last bit whether a race or a party is offered
      if (with == 3) return g_visible ? g_draw : 0;  // what is drawn while the script does something else
      if (with == 4 || with == 5) {
        MakeNotice(base, with == 4);
        return 0;
      }
      if (with == 2)  // whether it is an achievement's, its picture ready
        return g_shown && Pgr4AchievementPictureReady(g_shown->achievement) ? 1 : 0;
      if (with != 1) return NoticePlace(base);
      return g_shown ? g_shown_as * 2.0 + (g_shown->news.kind == FriendNews::kInvite) : 0;
    case kLeaveAnswer:
      if (g_join.step != Join::kAsking) return 0;
      if (Pgr4P2Probe()) REXLOG_INFO("PGR4 online friends probe: leave the race: {}", with);
      if (with == 1)
        g_join.step = Join::kReady;
      else
        EndJoin();
      return 0;
    case kOutRead:
      if (Pgr4P2Probe()) REXLOG_INFO("PGR4 online friends probe: sent out: read");
      g_out = {};
      return 0;
    default:
      return 0;
  }
}

// BACK held on controller 1 while a notice waits for a yes. It is hidden from the game from the moment it is
// pressed then until it is let go; with START it is the players' sign-in (src/pgr4_profile.cpp).
void Pgr4FriendsPad(uint8_t* base, uint32_t state) {
  std::lock_guard lock(g_mutex);
  if (!g_friends) return;
  if (const int device = Pgr4PlayerDevice(0); device >= 0 && std::exchange(g_device, device) != device)
    g_friends->SetDevice(device);
  const uint16_t buttons = uint16_t(base[state + 4] << 8 | base[state + 5]);
  constexpr uint16_t kStartBit = 0x0010, kBackBit = 0x0020;
  const bool down = (buttons & kBackBit) && !(buttons & kStartBit);
  const bool asked = g_visible && g_shown && CanHold(*g_shown);
  if (down && !g_hold.down && asked) {
    g_hold.ours = true;
    g_hold.of = g_shown_as;
    g_hold.since = Clock::now();
  }
  if (!down) g_hold.ours = false;
  g_hold.down = down;
  if (!g_hold.ours) return;
  if (asked && Holding() && !g_hold.done && Since(g_hold.since) >= kHoldTime) g_hold.done = true;
  base[state + 5] &= uint8_t(~kBackBit);
}

// XboxLive.SetPresence(what): what the player is doing, given to the users who are online. The friends
// have it too, online or not.
REX_EXTERN(__imp__sub_825ED698);
REX_HOOK_RAW(sub_825ED698) {
  const PPCContext saved = ctx;
  __imp__sub_825ED698(ctx, base);
  const PPCContext after = ctx;
  ctx = saved;
  ctx.r4.s64 = 1;
  sub_82505EE0(ctx, base);
  const double what = ctx.f1.f64;
  ctx = after;
  if (what >= 0 && what <= kDoingMost) Pgr4FriendsDoing(int(what));
}

// (players): whether the invitation accepted (the record at kInvite) is for a user who is online, which
// XboxLive.InviteAccepted asks each frame. Ours is for player 1, who is online once it is taken: the
// page that takes it goes online first (src/pgr4_online.cpp).
// The players' accounts, each frame: the invitation is emptied there when it has no reader, or when who
// invites is already in the same party or race.
REX_EXTERN(__imp__sub_826559A0);
REX_HOOK_RAW(sub_826559A0) {
  const bool given = base[kInvite] != 0;
  __imp__sub_826559A0(ctx, base);
  if (given && !base[kInvite])
    REXLOG_WARN("PGR4 online: FAULT: an invitation dropped by the game: its reader is no longer signed in, or "
                "who invites is already there");
}

REX_EXTERN(__imp__sub_82650FD0);
REX_HOOK_RAW(sub_82650FD0) {
  __imp__sub_82650FD0(ctx, base);
  if (!ctx.r3.u32 && Pgr4FriendsJoining(base)) ctx.r3.u64 = 1;
}

// (f1 line, info lines, a text's name, side): one of the lines at the bottom of a lobby. The party's has the
// game's own to invite ("(Y) SEND AN INVITE", left, line 2), the race's none, where Y is the race's options:
// LB, which both leave alone, invites in the two of them, as "(LB) INVITE FRIENDS" (pgr4_online_invite_words;
// before, by that same text of the game's with its button changed). In the race's lobby (sub_82610650) the lines
// are, at the right: 1 "LEAVE CUSTOM MATCH", 2 its host's "CHANGE RACE OPTIONS", 3 its host's "CHANGE TEAM" in a
// race of teams; at the left: 1 and 2 what the row chosen allows (nothing on 2 for another player's), 3 "(RB)
// REMOVE PLAYER" for its host on another player's (sub_8260EA80). Ours is the next one up at the right: 3, or 2
// for a guest. With teams, "CHANGE TEAM" goes to the left's third line, and "REMOVE PLAYER" to the second, which
// is empty then. pgr4_online_invite_right off: ours on the left's third, unless "REMOVE PLAYER" is there.
// "(RB) SUBMIT PLAYER REVIEW", at the bottom of the results, opened a window of the console's which is nowhere
// now (XamShowPlayerReviewUI): it is left out. Three places draw it, online races only: the results of a custom
// race (sub_82624E60, if +2613 of the race, false in System Link), of an event (sub_8261D258), of a championship
// (sub_8261CAE8). Each text drawn puts the drawer back as it was (sub_82879B28): the next one misses nothing.
constexpr uint32_t kInviteName = 0x821E9BB4, kLeaveRaceName = 0x821E91DC, kRaceLobbyLines = 0x9138;
constexpr uint32_t kRemoveName = 0x821E9208, kTeamName = 0x821E91A4;  // IDS_REMOVE_PLAYER, IDS_CUSTOM_RACE_CHANGE_TEAM
constexpr uint32_t kRaceTeams = 0x82B5DD80;    // 0 none, as that lobby reads it
constexpr uint32_t kLobbyIsNetwork = 0x90EF;   // of the lobby; 0: whoever is there is its host
constexpr uint32_t kReviewName = 0x821E9934;
REX_EXTERN(__imp__sub_825BCB88);
REX_HOOK_RAW(sub_825BCB88) {
  const uint32_t name = ctx.r4.u32;
  if (name == kReviewName && REXCVAR_GET(pgr4_online_hide_player_review)) {
    static uint32_t last = 0;
    if (std::exchange(last, ctx.r3.u32) != ctx.r3.u32 && Pgr4P2Probe())
      REXLOG_INFO("PGR4 online friends probe: the line to submit a player review left out of the results ({:08X})",
                  ctx.r3.u32);
    return;
  }
  const bool right = REXCVAR_GET(pgr4_online_invite_right);
  const bool teams = right && rex::memory::load_and_swap<uint32_t>(base + kRaceTeams) != 0;
  if ((name != kInviteName && name != kLeaveRaceName && !(teams && (name == kRemoveName || name == kTeamName))) ||
      !Pgr4Online() || !Pgr4FriendsOn())
    return __imp__sub_825BCB88(ctx, base);
  if (name == kRemoveName) {
    ctx.f1.f64 = 2.0;
    return __imp__sub_825BCB88(ctx, base);
  }
  const PPCContext saved = ctx;
  const uint32_t stack = saved.r1.u32 - 0x100;
  const auto restore = [&] { ctx = saved; };
  const auto call = [&](PPCFunc* f) {
    ctx.r1.u64 = stack;
    f(ctx, base);
  };
  const auto words_of = [&](uint32_t which) {  // of a text of the game's
    // A text is two words: its letters once looked for, its identifier.
    const uint32_t text = stack + 0x50;
    rex::memory::store_and_swap<uint32_t>(base + text, 0);
    ctx.r3.u64 = text;
    ctx.r4.u64 = which;
    call(sub_82309188);
    rex::memory::store_and_swap<uint32_t>(base + text + 4, ctx.r3.u32);
    restore();
    ctx.r3.u64 = text;
    call(sub_82881208);
    const uint32_t letters = ctx.r3.u32;
    restore();
    std::u16string s;
    for (uint32_t at = letters; letters && s.size() + 1 < kSlotChars; at += 2) {
      const char16_t c = char16_t(base[at] << 8 | base[at + 1]);
      if (!c) break;
      s += c;
    }
    return s;
  };
  const auto draw = [&](Slot slot, const std::u16string& words, double line, uint64_t side) {  // 0 left, 2 right
    {
      std::lock_guard lock(g_mutex);
      Set(base, slot, words);
    }
    ctx.f1.f64 = line;
    ctx.r4.u64 = kFriendsText + slot;
    ctx.r5.u64 = 0;
    ctx.r7.u64 = side;
    call(sub_825BC9A0);
    restore();
  };
  if (name == kTeamName) {
    const std::u16string words = words_of(kTeamName);
    if (words.empty()) return __imp__sub_825BCB88(ctx, base);
    return draw(kTeamLine, ButtonAt(words, false), 3, 0);
  }
  bool shown = true;
  double line = saved.f1.f64;
  if (name == kLeaveRaceName) {
    const uint32_t lobby = saved.r3.u32 - kRaceLobbyLines;
    line = 3;
    if (right) {
      const uint32_t host = stack + 0x50;
      base[host] = 0;
      ctx.r3.u64 = kRaceSession;
      ctx.r4.u64 = host;
      call(sub_8265AE58);
      restore();
      if (base[lobby + kLobbyIsNetwork] && !base[host]) line = 2;
    } else {
      ctx.r3.u64 = lobby;
      call(sub_8260EA80);
      shown = !(ctx.r3.u32 & 0xFF);
      restore();
    }
  }
  if (shown) {
    std::u16string words;
    if (REXCVAR_GET(pgr4_online_invite_words)) {
      std::lock_guard lock(g_mutex);
      words = Say(text::kInviteFriends);
    } else {
      words = words_of(kInviteName);
      if (const size_t at = words.find(u"{Y}"); at != std::u16string::npos)
        words.replace(at, 3, u"{LB}");
      else
        shown = false;
    }
    const bool at_right = name == kLeaveRaceName && right;
    if (shown)
      draw(kInviteLine, at_right ? ButtonAt(words, true) : words, line,
           at_right ? 2 : name == kInviteName ? saved.r6.u64 : 0);
  }
  static int last = -1;
  if (const int now = (name == kInviteName) * 32 + shown * 16 + int(line) * 2 + teams; now != last) {
    last = now;
    if (Pgr4P2Probe())
      REXLOG_INFO("PGR4 online friends probe: the line to invite {} in the {}'s lobby, line {} at the {}, teams {}",
                  shown ? "shown" : "left out", name == kInviteName ? "party" : "race", line,
                  name == kLeaveRaceName && right ? "right" : "left", teams);
  }
  if (name == kLeaveRaceName || !shown) __imp__sub_825BCB88(ctx, base);
}

namespace {

// The nickname that goes with an identifier, where the game keeps the two side by side: the players of the
// party and those of the race's lobby (an object each: the identifier at +0xE0), then those of the race
// (tables: its players, then the leaderboard shown). Empty: nobody, or no nickname (a guest's has more than
// letters).
std::string NicknameOf(const uint8_t* base, uint64_t id, const char*& where) {
  const auto u32 = [&](uint32_t at) { return rex::memory::load_and_swap<uint32_t>(base + at); };
  const auto name = [&](uint32_t at) {
    return rex::memory::load_and_swap<uint64_t>(base + at) == id ? NicknameAt(base, at) : std::string();
  };
  const bool solo = Pgr4OnlineBoards();  // this player has another name in the race there
  for (const PlayerList& list : {kPartyPlayers, kLobbyPlayers})
    for (const uint32_t at : solo ? std::vector<uint32_t>{} : PlayersOf(base, list))
      if (std::string s = name(at); !s.empty()) {
        where = list.what;
        return s;
      }
  for (uint32_t i = 0; !solo && i < std::min(u32(0x82B5E398), 8u); ++i)  // the race's players
    if (std::string s = name(0x82B5E3A0 + i * 0x140); !s.empty()) {
      where = "the race";
      return s;
    }
  for (uint32_t i = 0; i < std::min(u32(0x82BFC6BC), 101u); ++i) {  // the rows, in their order
    const uint32_t row = u32(0x82BFC510 + i * 4);
    if (row >= 101) continue;
    if (std::string s = name(0x82BE17D0 + row * 0x440); !s.empty()) {
      where = "the leaderboard";
      return s;
    }
  }
  return {};
}

}  // namespace

// (user, a player's identifier): the console's card of that player (XamShowGamerCardUIForXUID), which every
// screen with "(X) VIEW GAMER CARD" opens and the engine does not have. Online, for player 1, ours: the
// global update opens it over the screen, in the game's own popup.
REX_EXTERN(__imp__sub_826B0818);
REX_HOOK_RAW(sub_826B0818) {
  if ((!Pgr4Online() && !Pgr4OnlineBoards()) || !Pgr4FriendsOn() || ctx.r3.u32)
    return __imp__sub_826B0818(ctx, base);
  const uint64_t id = ctx.r4.u64;
  const char* where = "nowhere";
  // 0x0009: an account; the others are guests, for whom the game shows no such line (sub_82650180).
  const bool account = id >> 48 == 0x0009;
  std::string name = account ? NicknameOf(base, id, where) : std::string();
  std::lock_guard lock(g_mutex);
  g_card.asked = !name.empty();
  g_card.own = id == rex::memory::load_and_swap<uint64_t>(base + kFirstUser);
  g_card.id = id;
  g_card.name = std::move(name);
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 online friends probe: card asked at {}: kind {:04X}, own {}, name from {}{}", g_screen,
                id >> 48, g_card.own, where, g_card.asked || !account ? "" : ": FAULT, no nickname");
  ctx.r3.u64 = 0;
}

// The game's own popup (Popups\TheCustomPopup.lua: its frame, its layers, its texts) and its lists'
// red bar (GUIBank's SetupBackingBar).
std::string Pgr4FriendsWindowLua() {
  return "local pgr4_text, pgr4_kind = " + Id(0) + ", " + std::to_string(int(kFriendsKind)) + R"lua(
local pgr4_rows, pgr4_state, pgr4_line, pgr4_help, pgr4_cells = )lua" +
         std::to_string(kName) + ", " + std::to_string(kState) + ", " + std::to_string(kMessage) + ", " +
         std::to_string(kHelp) + ", " + std::to_string(kCell) + R"lua(
local pgr4_tab, pgr4_cross, pgr4_status, pgr4_count, pgr4_player, pgr4_signs_name, pgr4_third, pgr4_turn_right = )lua" +
         std::to_string(kTab) + ", " + std::to_string(kCross) + ", " + std::to_string(kStatus) + ", " +
         std::to_string(kCount) + ", " + std::to_string(kPlayerName) + ", " + std::to_string(kDeviceSigns) + ", " +
         std::to_string(kThird) + ", " + std::to_string(kTurnRight) + R"lua(
local pgr4_buttons = { BUTTON_NEXT = 1, BUTTON_BACK = 2, BUTTON_MENU2 = 3, BUTTON_MENU1 = 4,
  BUTTON_SB_RIGHT = 5, BUTTON_START = 6, BUTTON_UP = 7, BUTTON_DOWN = 8, BUTTON_LEFT = 9, BUTTON_RIGHT = 10,
  BUTTON_SB_LEFT = 11 }
local pgr4_bar, pgr4_small, pgr4_shown, pgr4_closing = {}, {}, nil, false
local pgr4_left, pgr4_top, pgr4_row = 116, 110, 26
local pgr4_cell_left, pgr4_cell_top, pgr4_cell_wide, pgr4_cell_row = 140, 162, 36, 32
local function pgr4_ask(what, a) return PhotoMode.EnumeratePhotos(what, pgr4_kind, a or 0, 0) end
-- A red bar of the game's: each of its pieces with its place from the left, to be moved.
local function pgr4_make_bar(pieces, wide)
  local bar = GUIBank.backing_bar
  local parts = { bar.left_gfx, bar.centre_gfx, bar.right_gfx }
  local layers = {}
  for i = 1, 3 do layers[i] = parts[i].layer parts[i].layer = UIEnums.Layer.LAYER_4 end
  local add = UIButtons.AddButton
  UIButtons.AddButton = function(button, ...)
    local id = add(button, ...)
    pieces[table.getn(pieces) + 1] = { id, button.x }
    return id
  end
  SetupBackingBar(0, 1000, wide, bar.red, false)
  UIButtons.AddButton = add
  for i = 1, 3 do parts[i].layer = layers[i] end
end
local function pgr4_put_bar(pieces, x, y)
  for i = 1, table.getn(pieces) do UIButtons.ChangePosition(pieces[i][1], pieces[i][2] + x, y) end
end
local function pgr4_add_text(slot, x, y, width, justify, layer, style)
  return UIButtons.AddButton({
    type = UIEnums.ButtonTypes.TEXT,
    layer = layer or UIEnums.Layer.LAYER_4,
    x = x, y = y, width = width, height = UIGlobals.font_size.info_text,
    colour = UIEnums.colour.bright_white,
    justify = justify,
    style = style or UIGlobals.font_style.blob_black_and_grey,
    text = pgr4_text + slot,
  })
end
local function pgr4_box(x, y, width, height, colour, layer)
  return UIButtons.AddButton({
    type = UIEnums.ButtonTypes.GRAPHIC,
    layer = layer, x = x, y = y, width = width, height = height, colour = colour,
    textures = { { name = UITexture.Textures.null, u = 0, v = 0, usize = 1, vsize = 1 } },
  })
end
-- What is off the screen waits a screen and more under it.
local pgr4_off = 1000
-- A nickname of any length (15 W beside "PARTIE PERSONNALISÉE EN LIGNE"): narrower when it does not fit, its start in place.
-- Measured each frame by the font alone: a whole style (sub_82891FB0) stays set for the next text the game draws.
local function pgr4_fit(one, text, style, high, room)
  local wide = UISystem.GetStringLength(text, style.font, high)
  local scale = wide > room and room / wide or 1
  if one.scale ~= scale then
    one.scale = scale
    UIButtons.ChangeScalePivots(one.id, 0, 0)  -- from the text's own start; its place on the screen by default
    UIButtons.ChangeScale(one.id, scale, 1)
  end
end
local pgr4_names, pgr4_card_name = {}, {}
-- The heading's tabs: the one shown as the game's own title, the others as a line of text. LB and RB at its two ends
-- and the tabs in the middle between them (Tazz, 01/01/2027), or the d-pad between two of them.
local pgr4_tabs, pgr4_turn, pgr4_tab_left, pgr4_tab_right, pgr4_tab_top, pgr4_tab_low = nil, nil, 110, 522, 70, 75
local function pgr4_make_tabs(count, ends)
  pgr4_tabs = {}
  local left, slots = UIEnums.Justify.JUSTIFY_LEFT, { 0, pgr4_tab, pgr4_third }
  for i = 1, count do
    local slot = slots[i]
    pgr4_tabs[i] = { pgr4_text + slot,
      SetupFrameTitle(pgr4_tab_left - 12, pgr4_tab_top - 10 + pgr4_off, left, pgr4_text + slot, UIEnums.Layer.LAYER_4),
      pgr4_add_text(slot, pgr4_tab_left, pgr4_off, 300, left) }
  end
  if ends then
    pgr4_add_text(pgr4_cross, pgr4_tab_left, pgr4_tab_low, 40, left)
    pgr4_add_text(pgr4_turn_right, pgr4_tab_right, pgr4_tab_low, 40, UIEnums.Justify.JUSTIFY_RIGHT)
  else
    pgr4_turn = pgr4_add_text(pgr4_cross, 0, pgr4_off, 40, left)
  end
end
local function pgr4_put_tabs(tab)
  local move, long = UIButtons.ChangePosition, UISystem.GetStringLength
  local small, high = UIGlobals.font_style.blob_black_and_grey.font, UIGlobals.font_size.info_text
  local count, wide, all = table.getn(pgr4_tabs), {}, 0
  for i = 1, count do
    wide[i] = tab == i - 1 and long(pgr4_tabs[i][1], GUIBank.frame_title_text.style.font, 28) or
              long(pgr4_tabs[i][1], small, high)
    all = all + wide[i]
  end
  local x, sign = pgr4_tab_left, long(pgr4_text + pgr4_cross, small, high)
  local gap = 9 + sign
  if pgr4_turn == nil then
    local room = pgr4_tab_right - pgr4_tab_left - sign - long(pgr4_text + pgr4_turn_right, small, high)
    gap = math.min(17, (room - all) / (count + 1))
    x = x + sign + (room - all - gap * (count - 1)) * 0.5
  end
  for i = 1, count do
    local one, on = pgr4_tabs[i], tab == i - 1
    move(one[2], x, on and pgr4_tab_top or pgr4_off)
    move(one[3], x, on and pgr4_off or pgr4_tab_low)
    x = x + wide[i]
    if pgr4_turn ~= nil and i == 1 then move(pgr4_turn, x + 5, pgr4_tab_low) end
    x = x + gap
  end
end
-- The card of a player, over the list: the size of the game's own popup (Popups\\TheCustomPopup.lua, 280 x 170).
local pgr4_card, pgr4_card_there = {}, false
local function pgr4_make_card()
  local layer, left, right = UIEnums.Layer.TOP, UIEnums.Justify.JUSTIFY_LEFT, UIEnums.Justify.JUSTIFY_RIGHT
  local function add(id, x, y) pgr4_card[table.getn(pgr4_card) + 1] = { id, x, y } end
  local function box(x, y, width, height, colour) add(pgr4_box(x, y + pgr4_off, width, height, colour, layer), x, y) end
  local make = UIButtons.AddButton
  UIButtons.AddButton = function(button, ...)
    local id = make(button, ...)
    add(id, button.x or 0, button.y or 0)
    return id
  end
  local fade = SetupFadedBackground(layer)
  UIButtons.AddButton = make
  local x, y = 170, 109
  -- Behind the frame's mesh, as the notices have it: its heading red, the rest black.
  box(x + 10, y + 4, 280, 7, "255 104 16 10")
  box(x + 4, y + 11, 292, 33, "255 104 16 10")
  box(x + 4, y + 44, 292, 131, "255 0 0 0")
  box(x + 10, y + 175, 280, 7, "255 0 0 0")
  local frame = GetDefaultFrame(x, y + pgr4_off, 312, 202, GUIBank.df_alternate_style_pu)
  frame.foreground_shader = UIEnums.ShaderIndex.FrameForeground_Muck
  frame.background_layer = layer
  frame.layer = layer
  frame.foreground_layer = layer
  add(UIButtons.AddButton(frame), x, y)
  pgr4_card_name.id = SetupFrameTitle(x, y + pgr4_off, left, pgr4_text + pgr4_player, layer)
  add(pgr4_card_name.id, x + 12, y + 10)
  add(pgr4_add_text(pgr4_player + 1, 320, pgr4_off, 280, UIEnums.Justify.JUSTIFY_CENTRE, layer,
                    UIGlobals.font_style.blob_black_and_white), 320, 163)
  add(UIButtons.AddButton({
    type = UIEnums.ButtonTypes.TEXT,
    layer = layer,
    x = 320, y = pgr4_off, width = 268, height = UIGlobals.font_size.info_text,
    colour = UIEnums.colour.bright_white,
    justify = UIEnums.Justify.MIDDLE_CENTRE,
    do_wrapping = true,
    style = GUIBank.popup_message_text.style,
    text = pgr4_text + pgr4_player + 2,
  }), 320, 206)
  local high = UIGlobals.font_size.info_text
  for i = 0, 2 do
    add(pgr4_add_text(pgr4_player + 3 + i, 448, pgr4_off, 290, right, layer), 448, 295 - high - high * 0.9 * (2.5 - i))
  end
end
local function pgr4_put_card(there)
  for i = 1, table.getn(pgr4_card) do
    local one = pgr4_card[i]
    UIButtons.ChangePosition(one[1], one[2], one[3] + (there and 0 or pgr4_off))
  end
end
-- What each player plays with, before their nickname.
local pgr4_sign, pgr4_signs, pgr4_sign_side = nil, 0, 17
local function pgr4_make_signs()
  pgr4_sign = {}
  for i = 1, 8 do
    local quarter = { name = pgr4_signs_name, u = 0, v = 0, usize = 0.5, vsize = 0.5 }
    pgr4_sign[i] = { UIButtons.AddButton({
      type = UIEnums.ButtonTypes.GRAPHIC,
      layer = UIEnums.Layer.LAYER_4,
      x = pgr4_left + 4.5, y = pgr4_off, width = pgr4_sign_side, height = pgr4_sign_side,
      colour = UIEnums.colour.bright_white,
      textures = { quarter },
    }), quarter }
  end
end
local function pgr4_put_signs(signs)
  for i = 1, 8 do
    local rest = math.floor(signs / 4)
    local which, one = signs - 4 * rest, pgr4_sign[i]
    signs = rest
    if which > 0 then
      one[2].u, one[2].v = which == 2 and 0.5 or 0, which == 3 and 0.5 or 0
      UIButtons.ChangeTexture(one[2], 0, one[1])
    end
    UIButtons.ChangePosition(one[1], pgr4_left + 4.5, which > 0 and pgr4_top + pgr4_row * (i - 1) + 4 or pgr4_off)
  end
end
function PopupInit()
  UIScreen.SetPopupTimers(0, 0)
  pgr4_shown = pgr4_ask(1, pgr4_friends_page)
  SetupFadedBackground(UIEnums.Layer.LAYER_4)
  -- A frame ends 16 above y + height: TheCustomPopup's sizes (the texts' width + 32 from 6 past its half,
  -- its last line's top 1.45 lines above that end).
  local wide, last = 424, 387
  local bottom = last + UIGlobals.font_size.info_text * 1.45
  local frame = GetDefaultFrame(320 - (wide + 32) * 0.5 + 6, 60, wide + 32, bottom + 16 - 60,
                                GUIBank.df_alternate_style_pu)
  -- Behind its mesh, under its heading: black, for what is behind the window not to show through the letters.
  UIButtons.AddButton({
    type = UIEnums.ButtonTypes.GRAPHIC,
    layer = UIEnums.Layer.LAYER_4,
    x = frame.x + 4, y = 104, width = wide + 10, height = bottom - 4 - 104, colour = "200 0 0 0",
    textures = { { name = UITexture.Textures.null, u = 0, v = 0, usize = 1, vsize = 1 } },
  })
  frame.foreground_shader = UIEnums.ShaderIndex.FrameForeground_Muck
  frame.background_layer = UIEnums.Layer.LAYER_4
  frame.layer = UIEnums.Layer.TOP
  frame.foreground_layer = UIEnums.Layer.TOP
  UIButtons.AddButton(frame)
  local view = pgr4_ask(10)
  local signs, tabs = view >= 16, math.floor(view / 4) - 4 * math.floor(view / 16)
  if tabs > 0 then
    pgr4_make_tabs(tabs == 3 and 3 or 2, tabs > 1)
  else
    SetupFrameTitle(frame.x, frame.y, UIEnums.Justify.JUSTIFY_LEFT, pgr4_text, UIEnums.Layer.LAYER_4)
  end
  pgr4_make_bar(pgr4_bar, 408)
  pgr4_make_bar(pgr4_small, 30)
  local left, right = UIEnums.Justify.JUSTIFY_LEFT, UIEnums.Justify.JUSTIFY_RIGHT
  local centre = UIEnums.Justify.JUSTIFY_CENTRE
  for i = 0, 7 do
    local y = pgr4_top + pgr4_row * i + 4
    pgr4_names[i + 1] = { id = pgr4_add_text(pgr4_rows + i, pgr4_left + (signs and 25.5 or 8), y, 408, left) }
    -- As far from the bar's slanted end as the nickname from its start (Tazz, 27/12/2026: against its edge).
    pgr4_add_text(pgr4_state + i, pgr4_left + 392, y, 408, right)
  end
  for i = 0, 39 do
    local line = math.floor(i / 10)
    pgr4_add_text(pgr4_cells + i, pgr4_cell_left + pgr4_cell_wide * (i - 10 * line) + 18,
                  pgr4_cell_top + pgr4_cell_row * line + 4, pgr4_cell_wide, centre)
  end
  UIButtons.AddButton({
    type = UIEnums.ButtonTypes.TEXT,
    layer = UIEnums.Layer.LAYER_4,
    x = 320, y = 341, width = 400, height = UIGlobals.font_size.info_text,
    colour = UIEnums.colour.bright_white,
    justify = UIEnums.Justify.MIDDLE_CENTRE,
    do_wrapping = true,
    style = GUIBank.popup_message_text.style,
    text = pgr4_text + pgr4_line,
  })
  pgr4_add_text(pgr4_help, 320, 366, wide, centre)
  pgr4_add_text(pgr4_help + 1, 320, last, wide, centre)
  if signs then pgr4_make_signs() end
  if tabs > 0 then
    pgr4_add_text(pgr4_status, 522, pgr4_tab_low, 300, right, nil, UIGlobals.font_style.blob_black_and_white)
    pgr4_add_text(pgr4_count, pgr4_left + 8, last, 100, left)
    pgr4_make_card()
  end
end
function PopupStartLoop() return true end
function PopupMessageUpdate(message, pad)
  local button = pgr4_buttons[message]
  if button == nil or pad ~= 0 or pgr4_closing then return end
  local sound = pgr4_ask(3, button)
  if sound == 1 then PlayMenuMove() elseif sound == 2 then PlayMenuNext() elseif sound == 3 then PlayMenuBack() end
end
local pgr4_placed, pgr4_tab_shown = nil, nil
function PopupFrameUpdate()
  if pgr4_closing then return end
  local shown = pgr4_ask(2)
  if shown < 0 then
    pgr4_closing = true
    UIScreen.CancelPopup()
    return
  end
  if pgr4_tabs ~= nil then
    local view = pgr4_ask(10)
    local tab = view - 4 * math.floor(view / 4)
    if tab ~= pgr4_tab_shown then
      pgr4_tab_shown = tab
      pgr4_put_tabs(tab)
      for i = 1, 8 do  -- no sign before a status
        UIButtons.ChangePosition(pgr4_names[i].id, pgr4_left + (pgr4_sign and tab < 2 and 25.5 or 8),
                                 pgr4_top + pgr4_row * (i - 1) + 4)
      end
    end
  end
  if pgr4_sign ~= nil then
    local signs = pgr4_ask(11)
    if signs ~= pgr4_signs then
      pgr4_signs = signs
      pgr4_put_signs(signs)
    end
  end
  local small, high = UIGlobals.font_style.blob_black_and_grey, UIGlobals.font_size.info_text
  for i = 1, 8 do  -- 8 from the state, as from the bar's start
    pgr4_fit(pgr4_names[i], pgr4_text + pgr4_rows + i - 1, small, high, 392 - (pgr4_sign and 25.5 or 8) - 8 -
             UISystem.GetStringLength(pgr4_text + pgr4_state + i - 1, small.font, high))
  end
  local over = shown >= 300
  if over then
    shown = shown - 300
    pgr4_fit(pgr4_card_name, pgr4_text + pgr4_player, GUIBank.frame_title_text.style, 28, 276)  -- 8 from each edge
  end
  if over ~= pgr4_card_there then
    pgr4_card_there = over
    pgr4_put_card(over)
  end
  if shown == pgr4_placed then return end
  pgr4_placed = shown
  if shown < 100 then
    pgr4_put_bar(pgr4_bar, pgr4_left, pgr4_top + pgr4_row * shown)
  else
    pgr4_put_bar(pgr4_bar, 0, 1000)
  end
  if shown >= 200 then
    local line = math.floor((shown - 200) / 10)
    pgr4_put_bar(pgr4_small, pgr4_cell_left + pgr4_cell_wide * (shown - 200 - 10 * line) + 7.5,
                 pgr4_cell_top + pgr4_cell_row * line)
  else
    pgr4_put_bar(pgr4_small, 0, 1000)
  end
end
function PopupRender() end
function PopupEnd() pgr4_ask(4) end
function PopupEndLoop() return true end
)lua";
}

namespace {
// Opens the window over the screen that has these scripts.
std::string OpenLua(Page page) {
  return "local function pgr4_friends_open()\n  pgr4_friends_page = " + std::to_string(int(page)) +
         "\n  PlayMenuNext()\n  UIScreen.AddPopup(\"" + kFriendsScript + "\")\nend\n";
}
}  // namespace

std::string Pgr4FriendsPageLua() {
  if (!Pgr4FriendsOn()) return {};
  return OpenLua(kOnlinePage) + "local pgr4_entry, pgr4_entry_help = " + Id(kEntry) + ", " +
         Id(kEntryHelp) + R"lua(
local pgr4_friends_init, pgr4_friends_message, pgr4_friends_update = Init, MessageUpdate, FrameUpdate
function Init()
  pgr4_friends_init()
  UIButtons.AddItem(GUI.menu_ID, 3, pgr4_entry, false)
  UIButtons.AddItemHelp(GUI.menu_ID, pgr4_entry_help)
end
function MessageUpdate(message, ...)
  if GUI.finished ~= true and message == "BUTTON_NEXT" and UIButtons.GetSelection(GUI.menu_ID) == 3 then
    pgr4_friends_open()
    return false
  end
  return pgr4_friends_message(message, ...)
end
function FrameUpdate(...)
  pgr4_friends_update(...)
  UIButtons.SetMenuItemActive(GUI.menu_ID, 3, true)
end
)lua";
}

// Local change (28/12/2026, Tazz: Y in the main menu). Its script gives Y (BUTTON_MENU1) one use, the guest's
// sign-in (IDS_CHANGE_USERS, SetupInfoText(text, 2, false)), for a player who is online (sub_825E4398: state 2):
// never here, where the game is put offline before this screen's Init (src/pgr4_online.cpp). The line takes that
// place, there only while the account is connected. Not made over a popup, whose own it would be.
std::string Pgr4FriendsMainMenuLua() {
  if (!Pgr4FriendsOn() || !REXCVAR_GET(pgr4_online_friends_main_menu)) return {};
  return OpenLua(kOnlinePage) + "local pgr4_kind, pgr4_line_text = " + std::to_string(int(kFriendsKind)) + ", " +
         Id(kMenuLine) + R"lua(
local pgr4_friends_init, pgr4_friends_message, pgr4_friends_update = Init, MessageUpdate, FrameUpdate
local pgr4_line, pgr4_line_on, pgr4_line_out = nil, 0, false
local function pgr4_line_follow()
  if pgr4_line_out then return end
  local covered = pgr4_line == nil and UIScreen.IsPopupActive()
  local on = PhotoMode.EnumeratePhotos(9, pgr4_kind, covered and -1 or pgr4_line_on, 0)
  if on == pgr4_line_on or covered then return end
  if pgr4_line == nil then
    pgr4_line = SetupInfoText(pgr4_line_text, 2, false)
  else
    UIButtons.SetActive(pgr4_line, on == 1)
  end
  pgr4_line_on = on
end
function Init()
  pgr4_friends_init()
  if Profile.CanAllowGuestSignIn() == true then
    pgr4_line_out = true
    PhotoMode.EnumeratePhotos(9, pgr4_kind, 2, 0)
  end
  pgr4_line_follow()
end
function MessageUpdate(message, pad, ...)
  if GUI.finished ~= true and message == "BUTTON_MENU1" and pgr4_line_on == 1 then
    if pad == 0 then pgr4_friends_open() end
    return false
  end
  return pgr4_friends_message(message, pad, ...)
end
function FrameUpdate(...)
  pgr4_friends_update(...)
  pgr4_line_follow()
end
)lua";
}

// LB, as in the race's lobby, and the original's Y, where the console's own list of friends opened
// (NetParty.ShowInviteHUD).
std::string Pgr4FriendsPartyLua() {
  if (!Pgr4FriendsOn()) return {};
  return OpenLua(kPartyLobby) + R"lua(
local pgr4_friends_message = MessageUpdate
function MessageUpdate(message, pad, ...)
  if GUI.finished == false and (message == "BUTTON_SB_LEFT" or message == "BUTTON_MENU1") and
     NetParty.InvitesEnabled() == true then
    if pad == 0 then pgr4_friends_open() end
    return false
  end
  return pgr4_friends_message(message, pad, ...)
end
)lua";
}

// LB: the game gives it nothing here.
std::string Pgr4FriendsLobbyLua() {
  if (!Pgr4FriendsOn()) return {};
  return OpenLua(kRaceLobby) + R"lua(
local pgr4_friends_message = MessageUpdate
function MessageUpdate(message, pad, ...)
  if message == "BUTTON_SB_LEFT" and pad == 0 and GUI.finished ~= true and GUI.show_vs ~= true then
    pgr4_friends_open()
    return false
  end
  return pgr4_friends_message(message, pad, ...)
end
)lua";
}

// With or without the friends: the pause the Guide button makes of a race is to wait too. The game says it is loading from its
// loading screens' start to their end, and already as a race is started again (PauseMenu.lua, RaceLoad.lua, UILoad.lua...).
std::string Pgr4LoadingLua() {
  return "local pgr4_kind, pgr4_ask = " + std::to_string(int(kFriendsKind)) + ", " + std::to_string(int(kLoading)) + R"lua(
local pgr4_loading_update, pgr4_loading = GlobalUpdate, nil
function GlobalUpdate(...)
  local now = UIGlobals.IsLoading == true
  if now ~= pgr4_loading then
    pgr4_loading = now
    PhotoMode.EnumeratePhotos(pgr4_ask, pgr4_kind, now and 1 or 0, 0)
  end
  return pgr4_loading_update(...)
end
)lua";
}

std::string Pgr4FriendsNoticeLua() {
  if (!Pgr4FriendsOn() && !Pgr4AchievementNotices()) return {};
  return "local pgr4_note, pgr4_leave, pgr4_card, pgr4_out_text, pgr4_kind = " + Id(kNote) + ", " + Id(kLeave) +
         ", " + Id(kCardTitle) + ", " + Id(kOut) + ", " + std::to_string(int(kFriendsKind)) + "\nlocal pgr4_windowed = " +
         (REXCVAR_GET(pgr4_online_notice_window) ? "true" : "false") + "\nlocal pgr4_picture = " +
         std::to_string(kAchievementPicture) + "\nlocal pgr4_guide_page, pgr4_guide_script = " +
         std::to_string(int(kOnlinePage)) + ", \"" + kFriendsScript + "\"" + R"lua(
local pgr4_friends_update = GlobalUpdate
local pgr4_items, pgr4_screen, pgr4_out, pgr4_held = nil, nil, false, 0
local pgr4_x, pgr4_y, pgr4_wide, pgr4_which = 120, 0, 400, nil
local function pgr4_box(x, y, width, height, colour)
  return { UIButtons.AddButton({
    type = UIEnums.ButtonTypes.GRAPHIC,
    layer = UIEnums.Layer.TOP,
    x = x, y = pgr4_y + y, width = width, height = height, colour = colour,
    textures = { { name = UITexture.Textures.null, u = 0, v = 0, usize = 1, vsize = 1 } },
  }), x, y }
end
local function pgr4_words(text, x, y, height, style)
  return { UIButtons.AddButton({
    type = UIEnums.ButtonTypes.TEXT,
    layer = UIEnums.Layer.TOP,
    x = x, y = pgr4_y + y, width = pgr4_wide, height = height,
    colour = UIEnums.colour.bright_white,
    justify = UIEnums.Justify.JUSTIFY_CENTRE,
    style = style or UIGlobals.font_style.blob_black_and_grey,
    text = text,
  }), x, y }
end
-- The window: the game's own frame (GetDefaultFrame, as its popups), every piece of it at 0.6 of its size: at 57.6
-- high its corners meet. What shows ends 10.2 above that and 8.4 before its right side; its heading is 24.3 high.
local pgr4_left, pgr4_frame_wide, pgr4_frame_high = 152, 356, 57.6
local pgr4_bar_wide, pgr4_room = pgr4_frame_wide - 13, 317
local function pgr4_pieces(pieces)
  local small = {}
  for name, piece in pairs(pieces) do
    small[name] = {}
    for key, value in pairs(piece) do small[name][key] = value end
    small[name].size_x, small[name].size_y = piece.size_x * 0.6, piece.size_y * 0.6
  end
  return small
end
-- One of the game's stickers, over the frame's left side, turned as it turns its city badges.
local function pgr4_sticker(name, u, v, usize, vsize)
  local size = 50
  local x, y = pgr4_left + 3 - size * 0.5, 24 - size * 0.5
  return { UIButtons.AddButton({
    type = UIEnums.ButtonTypes.GRAPHIC,
    layer = UIEnums.Layer.TOP,
    x = x, y = pgr4_y + y, width = size, height = size,
    pivotx = size * 0.5, pivoty = size * 0.5, rotz = 8,
    colour = UIEnums.colour.bright_white,
    textures = { { name = name, u = u, v = v, usize = usize, vsize = vsize } },
  }), x, y }
end
local function pgr4_window()
  local left, wide = pgr4_left, pgr4_frame_wide
  -- Behind the frame's mesh and inside its round corners, for what is behind not to come through the words.
  local red, black = "225 104 16 10", "225 0 0 0"
  local items = {
    pgr4_box(left + 6, 2.5, wide - 20, 4, red),
    pgr4_box(left + 2.5, 6.5, wide - 13, 19.5, red),
    pgr4_box(left + 2.5, 26, wide - 13, 14.5, black),
    pgr4_box(left + 6, 40.5, wide - 20, 5.5, black),
  }
  -- An achievement's picture has a black place of its own at the left, inside the frame: behind its mesh, and
  -- over the line under the heading.
  local cell, prize = "255 0 0 0", {}
  prize[1] = pgr4_box(left + 6, 2.5, 39.6, 4, cell)
  prize[2] = pgr4_box(left + 2.5, 6.5, 43.1, 19.5, cell)
  local frame = GetDefaultFrame(left, pgr4_y, wide, pgr4_frame_high, GUIBank.df_alternate_style_pu)
  local corners = pgr4_pieces(GUIBank.frame.corners)
  frame.corner_tl, frame.corner_tr = corners.tab_tl, corners.tab_tr
  frame.corner_bl, frame.corner_br = corners.tab_bl, corners.tab_br
  frame.bits = pgr4_pieces(GUIBank.frame.bits)
  frame.foreground_shader = UIEnums.ShaderIndex.FrameForeground_Muck
  frame.background_layer = UIEnums.Layer.TOP
  frame.layer = UIEnums.Layer.TOP
  frame.foreground_layer = UIEnums.Layer.TOP
  items[5] = { UIButtons.AddButton(frame), left, 0 }
  prize[3] = pgr4_box(left + 2.6, 22.5, 43, 8, cell)
  prize[4] = pgr4_box(left + 45.6, 2.6, 0.9, 41.4, "255 120 24 18")
  prize[5] = { UIButtons.AddButton({
    type = UIEnums.ButtonTypes.GRAPHIC,
    layer = UIEnums.Layer.TOP,
    x = left + 5, y = pgr4_y + 4.6, width = 38, height = 38,
    colour = UIEnums.colour.bright_white,
    textures = { { name = pgr4_picture, u = 0, v = 0, usize = 1, vsize = 1 } },
  }), left + 5, 4.6 }
  -- Over the red line under the heading: how long the button has been held.
  items[6] = pgr4_box(left + 2.5, 24.3, pgr4_bar_wide, 2.3, "255 255 40 24")
  local centre, white = left + 187, UIGlobals.font_style.blob_black_and_white
  items[7] = pgr4_words(pgr4_note, centre, 6.1, 16, white)
  items[8] = pgr4_words(pgr4_note, centre, 7.75, 12.5, white)  -- for a sentence the first does not hold
  items[9] = pgr4_words(pgr4_note + 1, centre, 31.4, 13)
  -- The menus' stickers and the race's are never loaded together (ui_frontend, ui_game).
  local all = UITexture.Textures
  if all.stickers3 ~= nil then
    items[10] = pgr4_sticker(all.stickers3, 0, 0, 0.5, 1)
  elseif all.stickers ~= nil then
    items[10] = pgr4_sticker(all.stickers, 0.25, 0, 0.25, 0.25)
    items[11] = pgr4_sticker(all.stickers, 0.25, 0.25, 0.25, 0.25)
  end
  items.bar, items.prize = items[6], prize
  return items
end
local function pgr4_place(top)
  for i = 1, table.getn(pgr4_items) do
    UIButtons.ChangePosition(pgr4_items[i][1], pgr4_items[i][2], top + pgr4_items[i][3])
  end
  for i = 1, table.getn(pgr4_items.prize or {}) do
    local one = pgr4_items.prize[i]
    UIButtons.ChangePosition(one[1], one[2], top + one[3])
  end
end
-- What changes from a notice to the next: the first line's size, and the sticker (two helmets, or a wheel) or
-- the achievement's picture, the words then between it and the right side.
local function pgr4_dress(which)
  if not pgr4_windowed or which == pgr4_which then return end
  pgr4_which = which
  local offer = which - 2 * math.floor(which / 2) == 1
  local long = UISystem.GetStringLength(pgr4_note, UIGlobals.font_style.blob_black_and_white, 16) > pgr4_room
  UIButtons.SetActive(pgr4_items[7][1], not long)
  UIButtons.SetActive(pgr4_items[8][1], long)
  local picture = PhotoMode.EnumeratePhotos(7, pgr4_kind, 2, 0) == 1
  if pgr4_items[11] ~= nil then
    UIButtons.SetActive(pgr4_items[10][1], not offer and not picture)
    UIButtons.SetActive(pgr4_items[11][1], offer)
  elseif pgr4_items[10] ~= nil then
    UIButtons.SetActive(pgr4_items[10][1], not picture)
  end
  for i = 1, table.getn(pgr4_items.prize) do UIButtons.SetActive(pgr4_items.prize[i][1], picture) end
  for i = 7, 9 do pgr4_items[i][2] = pgr4_left + (picture and 194 or 187) end
  pgr4_place(pgr4_y)
end
local function pgr4_friends_ask()
  CustomPopup.Data["PGR4_LEAVE_RACE"] = {
    darken = true,
    -- As the pause menu's own questions: IDS_LEAVE_SESSION is one of the menus' texts, none in a race.
    title_text_ID = UIText.IDS_ARE_YOU_SURE,
    message_text_ID = pgr4_leave,
    next_text_ID = UIText.IDS_NO_B,  -- last, as on the card
    back_text_ID = UIText.IDS_YES_A,
    next_CB = function() PhotoMode.EnumeratePhotos(6, pgr4_kind, 1, 0) end,
    back_CB = function() PhotoMode.EnumeratePhotos(6, pgr4_kind, 0, 0) end,
  }
  SetupCustomPopup("PGR4_LEAVE_RACE")
end
-- The Guide button. A screen on its way out takes its popups with it.
local function pgr4_friends_guide()
  if GUI ~= nil and GUI.finished == true then return end
  pgr4_friends_page = pgr4_guide_page
  PlayMenuNext()
  UIScreen.AddPopup(pgr4_guide_script)
end
-- The card of a player: the game's popup as it is, whose texts change under it.
local function pgr4_friends_card()
  local function ask(what, a) return PhotoMode.EnumeratePhotos(what, pgr4_kind, a or 0, 0) end
  CustomPopup.Data["PGR4_PLAYER_CARD"] = {
    darken = true,
    title_text_ID = pgr4_card,
    message_text_ID = pgr4_card + 1,
    -- "Back" always last, at the bottom right (Tazz, 27/12/2026): in the place of the popup's "next", the
    -- others above it.
    next_text_ID = pgr4_card + 3,
    back_text_ID = pgr4_card + 2,
    info_text_ID = pgr4_card + 4,
    init_CB = function()
      ask(1, 3)
      -- Behind the frame's mesh, as in the friends' window; the popup's frame is 312 x 202 at 170, 109.
      UIButtons.AddButton({
        type = UIEnums.ButtonTypes.GRAPHIC,
        layer = UIEnums.Layer.LAYER_4,
        x = 174, y = 153, width = 290, height = 138, colour = "200 0 0 0",
        textures = { { name = UITexture.Textures.null, u = 0, v = 0, usize = 1, vsize = 1 } },
      })
    end,
    message_CB = function(message, pad)
      if pad ~= 0 then return true end
      if message == "BUTTON_BACK" then  -- the popup's own, but for the question's no
        if ask(3, 2) ~= 3 then return false end
        PlayMenuBack()
        return true
      end
      local button = message == "BUTTON_NEXT" and 1 or message == "BUTTON_MENU2" and 3 or
                     message == "BUTTON_SB_RIGHT" and 5 or nil
      if button ~= nil and ask(3, button) == 2 then PlayMenuNext() end
      return true
    end,
    update_CB = function()
      if ask(2) < 0 and PopupGUI.finished ~= true then
        PopupGUI.finished = true
        UIScreen.CancelPopup()
      end
    end,
    do_end = true,
    end_CB = function() ask(4) end,
  }
  PlayMenuNext()
  SetupCustomPopup("PGR4_PLAYER_CARD")
end
-- As the game's own BEEN_KICKED (Popups\\CustomPopupData.lua), of the party; only A reads it.
local function pgr4_friends_out()
  CustomPopup.Data["PGR4_SENT_OUT"] = {
    darken = true,
    message_text_ID = pgr4_out_text,
    no_back = true,
    next_text_ID = UIText.IDS_CONTINUE_A,
    next_screen = "Intro\\MultiPlayerMenu.lua",
    next_CB = function()
      PhotoMode.EnumeratePhotos(8, pgr4_kind, 0, 0)
      GUI.finished = true
      NetRaceCore.Close()
      NetParty.Close()
    end,
  }
  SetupCustomPopup("PGR4_SENT_OUT")
end
local function pgr4_friends_notice()
  if CustomPopup == nil or SetupCustomPopup == nil or UIScreen.IsPopupActive == nil then return end
  if GetDefaultFrame == nil or GUIBank == nil or UITexture == nil then return end
  local flags = 0
  if UIGlobals.IsInGame == true then flags = flags + 1 end
  if UIScreen.IsPopupActive() then flags = flags + 2 end
  if UIGlobals.IsLoading == false and UIGlobals.CriticalUISection == false and
     UIGlobals.ProfilesLoaded == true and UIGlobals.ProcessingGameInvite == false then
    flags = flags + 4
  end
  if UIGlobals.IsLoading == false then flags = flags + 8 end
  local now = PhotoMode.EnumeratePhotos(5, pgr4_kind, flags, 0)
  -- Another screen: what was drawn went with the one before.
  if pgr4_screen ~= Init then
    pgr4_screen, pgr4_items, pgr4_out, pgr4_which = Init, nil, false, nil
  end
  if now == -1 then UIScreen.AddMessage("GUIDE_ENABLED", 0, 0, 0, 0) end
  if now == -2 then pgr4_friends_ask() end
  if now == -3 then pgr4_friends_card() end
  if now == -4 then
    if UIGlobals.IsInGame ~= true then NetRaceCore.Close() end
    NetParty.Close()
  end
  if now == -6 then  -- B: one of the photo mode's pages hears it by one name, one by the other
    UIScreen.AddMessage("BUTTON_B", 0, 0, 0, 0)
    UIScreen.AddMessage("BUTTON_BACK", 0, 0, 0, 0)
  end
  if now == -5 then pgr4_friends_out() end
  if now == -7 then pgr4_friends_guide() end
  if now < 0 then now = PhotoMode.EnumeratePhotos(7, pgr4_kind, 3, 0) end
  if now <= 0 then
    if pgr4_out then pgr4_out = false pgr4_place(1000) end
    return
  end
  if not pgr4_out then pgr4_y = PhotoMode.EnumeratePhotos(7, pgr4_kind, 0, 0) end
  if pgr4_items == nil then
    PhotoMode.EnumeratePhotos(7, pgr4_kind, 4, 0)
    if pgr4_windowed then
      pgr4_items = pgr4_window()
    else
      pgr4_bar_wide = pgr4_wide
      pgr4_items = {
        pgr4_box(pgr4_x, 0, pgr4_wide, 52, "200 0 0 0"),
        pgr4_box(pgr4_x, 49, pgr4_wide, 3, UIGlobals.pgr4_red),
        pgr4_words(pgr4_note, 320, 6, 16),
        pgr4_words(pgr4_note + 1, 320, 27, 16),
      }
      pgr4_items.bar = pgr4_items[2]
    end
    PhotoMode.EnumeratePhotos(7, pgr4_kind, 5, 0)
    pgr4_out, pgr4_held = true, -1
  elseif not pgr4_out then
    pgr4_out = true
    pgr4_place(pgr4_y)
  end
  pgr4_dress(PhotoMode.EnumeratePhotos(7, pgr4_kind, 1, 0))
  local held = now >= 2 and now - 2 or 0
  if held ~= pgr4_held then
    pgr4_held = held
    UIButtons.ChangeSize(pgr4_items.bar[1], pgr4_bar_wide * held, pgr4_windowed and 2.3 or 3)
  end
end
function GlobalUpdate(...)
  pgr4_friends_notice()
  return pgr4_friends_update(...)
end
)lua";
}
