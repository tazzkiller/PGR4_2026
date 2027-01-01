// The texts of pgr4_online_friends_text.cpp.
#pragma once

namespace pgr4::friends {

enum Text {
  kTitle,  // The window, and its entry in the online page
  kEntryHelp,  // Its help there
  kAsksMe,  // They asked to be friends
  kAsked,  // This player asked
  kBlocked,
  kAway,
  kInvitesParty,
  kInvitesRace,
  kInvited,  // By this player
  kDoing0,  // In the menus
  kDoing1,  // Arcade
  kDoing2,  // Career
  kDoing3,  // Time attack
  kDoing4,  // Ranked race: the game's own words for one (0x8E493CA7)
  kDoing5,  // Co-op arcade
  kDoing6,  // A custom race (CREATE CUSTOM MATCH), on this PC or a local network, or FREE TIME alone
  kDoing7,  // Party
  kDoing8,  // Tournaments
  kDoing9,  // Replays
  kDoing10,  // Photos
  kDoing11,  // Another game's name
  kDoing12,  // World challenge: the game's own words (0x82A40C38)
  kBtAccept,
  kBtRefuse,
  kBtInvite,
  kBtJoin,
  kBtRemove,
  kBtCancel,  // The request sent
  kBtUnblock,
  kBtBlock,
  kBtAdd,
  kBtBack,
  kBtYes,
  kBtNo,
  kBtLetter,  // A letter of the nickname
  kBtErase,
  kBtSend,  // The request, on Start
  kEmpty,  // No friend yet
  kOpening,
  kUnreachable,  // Asked again by itself
  kRefused,  // By the server: not open yet
  kSentTo,
  kNowFriends,  // Also a notice
  kNobody,
  kYourself,
  kAlready,
  kAlreadyAsked,
  kBlockedByMe,
  kCannotAdd,  // Why is not said
  kFull,
  kNoAnswer,
  kCannotInvite,
  kNoRoom,  // Nothing to invite into
  kGone,  // The friend's party or race is over
  kSame,  // Already in it
  kAskJoinRace,  // The question before a friend is joined
  kAskJoinParty,
  kNoPlace,  // The game's own IDS_NETWORK_JOIN_FAILED_NO_SLOTS
  kAskRemove,
  kAskBlock,
  kEnterName,  // Above the letters
  kNoticeRequest,
  kNoticeRequests,  // %1: how many
  kNoticeWhere,  // Where to answer a request
  kNoticeParty,
  kNoticeRace,
  kNoticeHold,  // The controller's own Back button, where the sentence names it (Tazz: after the verb)
  kLeave,  // The question before a race is left; its title is the game's IDS_ARE_YOU_SURE
  kNotFriend,  // The card of a player; their nickname is its title
  kIsFriend,
  kBtAddFriend,  // On the card
  kNoneToInvite,  // In a lobby's window, which only invites
  kSentOut,  // By the party's leader: the game's IDS_BEEN_KICKED, of the party
  kBtSendOut,  // On the card, for the party's leader: the game's own IDS_REMOVE_PLAYER
  kSendOutTitle,  // The question then: the game's own IDS_REMOVE_PLAYER_HDR
  kAskSendOut,  // And IDS_REMOVE_PLAYER_BODY, without its buttons: they are on the lines below, as everywhere here
  kAchievement,  // The notice of one unlocked (Tazz, 29/12/2026), in the words of the achievements' screen
  kInviteFriends,  // The line of a lobby that opens its window, and its title (Tazz, 29/12/2026: « inviter des amis »)
  kPlayers,  // The second tab: everybody online (Tazz, 01/01/2027)
  kStanding0,  // This player's own status: its button before the words (Tazz)
  kStanding1,
  kStanding2,
  kStandingSays0,  // What it does, as it changes
  kStandingSays1,
  kStandingSays2,
  kPlayersEmpty,
  kPlayersOpening,
  kPlayersUnreachable,  // Asked again by itself
  kPlayersRefused,  // By the server: its rules are older, or the day's quota is spent
  kBtCard,
  kCustomOnline,  // A custom race of the online mode (Tazz, 01/01/2027); kDoing6 is one of this PC or of a local network
  kOnlineMenu,  // The two lines that open the window: Tazz, 01/01/2027, since it has the online players too
  kNoticeWhereMenu,  // The same place as kNoticeWhere, by that name
  kStatusTab,  // The third tab: this player's own status (Tazz, 01/01/2027)
  kStandingName0,
  kStandingName1,
  kStandingName2,
  kCurrent,  // The one in force
  kAskWhich,  // X on a friend: A removes, Y blocks
  kAskWhichRequest,  // X on a request received: A refuses, Y blocks
  kOnlineMenuHelp,  // kEntryHelp, with the players online
  kTextCount
};
constexpr int kLanguages = 13;
extern const char16_t* const kTexts[kTextCount][kLanguages];

}  // namespace pgr4::friends
