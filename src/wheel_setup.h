// A wheel set by its player (30/12/2026, Tazz: « creer un overlay pour configurer les touches et le volant
// [...] comme ca tout les volants pourrais faire leur config sans mauvais mapping »): what each of its
// controls is for, asked one after the other, then tried on the track, then kept for this model
// (src/wheel_input.h, wheels.toml). Nothing here knows the game: its window is src/pgr4_wheel_setup.cpp's.
//
// The menus' keys come first, so that the rest is done with them, not with the keyboard (Tazz, the same day: « il
// commence par demander les touches qui servent au menu [...] ensuite il passe à la config du volant [...] pas avec
// des touches du clavier »): START passes a question from then on, BACK leaves without keeping anything; while it is
// tried, START opens a menu and closes it (Tazz, the same evening: « continuer / rebind menu / rebind in race /
// enregistrer et quitter (avec le bouton A pour valider) [...] tu affiches la liste des touches associées, et si une touche
// est déjà utilisée tu les inverses »): on, the menus' keys, the driving's, keep it and leave (Line). In a list, A asks for
// the one picked alone; a control that another one has goes to this one, which gives it its own (Exchange). BACK opens the game's choices (Tazz, the same day: « à gauche tu vas ajouter back options qui ouvrira un menu pour choisir
// la transmission et la taille du tachymètre ») and closes them: the d-pad picks one and changes it, kept at once (« tu
// enregistres en temps réel, et tu mets la touche BACK pour ouvrir / fermer le menu »). A, B, X, Y and START are not
// passed: nothing else would do that. The menus' and the driving's are two sets, a control may be in both. A wheel whose
// setting has all of it already is tried at once, or asked for the only key it was not asked for then, the cockpit's
// gauge's.
//
// Before the first question, 5 s without touching anything (Tazz, 01/01/2027: « il faudrait un compte à rebours de 5 sec qui
// demande au joueur de ne pas utiliser le volant »): where each axis rests is taken as they end, and nothing counts until
// then. A control that moves, as a wheel plugged just now does by itself, begins them again.
//
// Then what leads the menus (Tazz, the same day: « après les 5 sec on posera la question : si vous voulez utiliser une manette ou
// le clavier pour contrôler les menus en jeu, appuyez sur une touche de la manette ou du clavier, autrement appuyez sur une
// touche de votre volant »): a button of the wheel's, and its keys are asked for as before; one of a controller's or of the
// keyboard's, and the menus' keys are not (« dans ce cas on skip la partie menu et on arrive directement sur la config du
// volant »): START, BACK, A, B and the ways are then theirs here too, never the answer to a question of the wheel's. Kept with
// the rest (Setting::menus). Asked once of a wheel set before this was, and again by the menu's line for the menus' keys.
//
// The two lists are also opened over a race of the game's, from its options (« ce menu, quand on est en jeu, doit comporter en
// haut ces deux choix aussi »): the same questions, on the game's own wheels (Edit), written as each one ends. And all of this
// from the game's options (Tazz, the same day: « quand on valide, il charge notre circuit d'essai (sans quitter le jeu) »), on
// its wheels as well, every other device read meanwhile (Begins): what is not kept is as if it had not been.
//
// All asked, or known since another day, the track is reached with a welcome over it, the race paused (Tazz, the same day: « le
// jeu est en pause avec un message qui dit bienvenue [...] en bas A pour continuer »): once, and A alone closes it.
//
// The last of the options is a key that opens them over a race of the game's (Tazz, the same day: « mapper une touche qui
// permettra de pouvoir ouvrir ce menu dans le jeu (il faut bien vérifier que la touche du volant n'est pas utilisée
// ailleurs) »): a button that nothing has, neither the race nor the menus. Options and Pick are both windows' own.
//
// A menus' key is a button or a hat, never an axis: which one is the steering or a pedal is not known yet.
//
// How a control is told is SDL's published way (its test/testcontroller.c, which makes the gamepads'
// mappings), over the same values (-32768..32767):
// - an axis is the one that went at least 16000 from where it was, and has come back within 10000 of it;
//   where it was is its rest, the farthest it went its end. Several move together on some wheels (a pedal
//   and "Combined Pedals"): the one that went the farthest. It rests where it was at first, before any
//   question, not where the next one finds it (still on its way back, or held down);
// - a button counts as it is let go, a hat too; one held since before the question does not, nor an axis;
// - an axis for a button is pressed past its middle (SDL_gamepad.c).
// The steering is asked both ways, the left first: the first side it goes to is the left. Its ends are its values'
// own, not where the player stopped (StandardizeAxisValue: past the half of a side, its end): turned less far one
// way (Tazz, 30/12/2026: -25508 to 32767), that side would be the quicker one. A control that rests
// at an end of its values and never goes further out is a pedal, not the steering; but for a wheel's own X axis
// (HID's X, or its Steering), left turned when the question begins: it is asked back to the centre first.
#pragma once

#include "wheel_input.h"

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>

namespace pgr4::wheel {
// A device since a question began.
struct Track {
  std::vector<bool> started;  // of each axis: its first value is known (Wheel::Sent)
  std::vector<LONG> start, now, low, high;
  std::vector<bool> held;  // away from its rest when the question began: no answer until let go
  std::vector<int> side;  // which side of its centre each went to first, the steering's question (-1, 1)
  std::vector<bool> down, pressed, moving;  // moving: an axis goes with this button
  std::vector<LONG> still_low, still_high;  // the axes since a button was refused for one of them
  std::vector<LONG> press_low, press_high;  // ... since a button went down
  bool refused = false;
  std::vector<uint32_t> hat, way;
};

// A button that the player presses and lets go, on any of these devices.
class Pick {
 public:
  // `setting`: of the wheel `main`: where its axes are let go. Takes the devices' mutexes, one at a time.
  void Begin(const std::vector<WheelPtr>& devices, uint32_t main, const Setting& setting);
  // At each change of a device, its mutex held or on the thread that reads it.
  const Control* Follow(const Wheel& w, const Wheels::Log& log);

 private:
  std::map<uint64_t, Track> tracks_;
};

// A lever's gears, one after the other, or a clutch: moved by the player so that they are known (Tazz, 30/12/2026: « si on est
// capable de savoir si le volant a ces fonctions, tu affiches et permets leur configuration »), on any of these devices.
//
// A gear is a button that stays down while the lever is in it: taken as it goes down. What is down as this begins is a gear
// as well, or a switch that stays so: the lever is to be out of gear first, or the player says it is, and then those are
// left out. A button that goes down as an axis moves is a pedal's own. A clutch is a pedal, known as the others are
// (Setup::Follow): it goes at least 16000 from where it rests, and comes back within 10000 of it.
class Teach {
 public:
  enum Kind : uint8_t { kLever, kPedal };
  // `main`: the wheel's model; `gears`: the lever's, but for the reverse.
  void Begin(Kind kind, const std::vector<WheelPtr>& devices, uint32_t main, const Setting& setting, int gears, bool lever_back_up);
  // At each change of a device, its mutex held. True: all is known (Found).
  bool Follow(const Wheel& w, const Wheels::Log& log);
  bool Pass();    // there is no such gear; as Follow
  void Accept();  // the lever is in none of its gears
  bool Neutral() const;                  // it is to be, first
  int Role() const { return role_; }     // the one asked for
  int TakenBy() const { return by_; }    // what the last control moved is for already; -1: nothing
  // The roles asked for, each with its control or none.
  const std::map<int, Source>& Found() const { return found_; }

 private:
  struct Seen {
    std::vector<bool> down, held;     // held: since before, and nothing else's
    std::vector<bool> known;
    std::vector<LONG> last, rest, farthest;
    Clock::time_point moved{};        // one of its axes, the steering apart
  };
  Seen SeenNow(const Wheel& w, bool all) const;
  Source From(const Wheel& w, Source::Kind kind, const Control& c, LONG from, LONG to) const;
  int UsedFor(const Source& s, const Control& c) const;
  bool Next();

  Kind kind_ = kLever;
  uint32_t main_ = 0;
  Setting setting_;  // without what is asked for
  bool lever_back_up_ = true;
  int role_ = kClutch, by_ = -1, last_ = 0;
  std::map<uint64_t, Seen> seen_;
  std::map<int, Source> found_;
};

// The game's choices, one a line, on two pages, each kept as it changes; the button of the key that opens them in a race;
// the line that leads to the second page. Some are there only if the wheel has what they are about, and need its controls.
struct Options {
  enum Kind : uint8_t { kValue, kKey, kMore, kList };  // kList: one of the lists of keys, for who shows these to open
  enum Extra : uint8_t { kNoExtra, kHLever, kClutchPedal, kHandbrakeWay };
  struct Choice {
    int value = 0, count = 0;  // from 0 to count - 1
    int of = -1, when = 0;     // there only while the choice `of` is at `when`
    bool there = true;         // not in this race
    Kind kind = kValue;
    int page = 0;
    Extra extra = kNoExtra;
    bool set = true;           // its controls are known; else it is off whatever its value, and asks for them
    int Now() const { return set ? value : 0; }
    bool Asks() const { return kind == kKey || extra == kHLever || extra == kClutchPedal; }
  };
  enum class Did { kNothing, kClosed, kAsks, kPasses, kAccepts, kOpens };
  std::vector<Choice> all;
  int page = 0;          // the one shown
  int at = 0;            // the one picked
  bool asking = false;   // a button is waited for, or a lever's gears, a clutch
  int taken_by = -1;     // the last one pressed is for this already
  bool saved = true;     // what was given is in the file, or will be with the rest
  int gears = 7;         // the lever's
  int asked = -1;        // of these, the gear asked for (a role); neutral: the lever is to be out of gear first
  bool neutral = false;

  bool There(int i) const {
    const Choice& c = all[size_t(i)];
    return c.page == page && c.there && (c.of < 0 || all[size_t(c.of)].value == c.when);
  }
  void Open();
  // What the wheel has, as often as wanted: its lines come and go.
  void Know(const Extras& has);
  Extra Asking() const { return asking ? all[size_t(at)].extra : kNoExtra; }
  // As the lever or the clutch are asked for: what is shown. `known`: all of it is, the choice is on.
  void Teaches(const Teach& teach, bool known);
  // The menus' keys that went down, all those held. BACK and the key itself close them; A asks for the key's button, and
  // BACK then only ends that; A leads to the second page, B back from it.
  Did Keys(uint32_t pressed, uint32_t down, Clock::time_point now);
  // A value's way held, as often as wanted: a step as it went down, then more and more often (Tazz, 30/12/2026: « plus on
  // maintient, plus ça accélère (sans abuser non plus) »), between the two paces the game has for a key held in its own
  // menus, 0.2 s then 0.05 s (sub_8230F758). By the time, a step at most each time.
  static constexpr double kSlowest = 1 / 0.2, kQuickest = 1 / 0.05, kQuicker = 1.5;  // steps a second; in how long
  void Hold(uint32_t down, Clock::time_point now);
  bool Holding() const { return way != 0; }

  int way = 0;           // the one held: -1, 1
  int from = 0;          // the first page's line that led to the second
  Clock::time_point since{}, next{};

 private:
  void To(int page_now, int line);
  void Step(int by);
};
// What a button is for already, by the player's setting or by its driver's name for it, `but` apart; -1: nothing. The
// control's device's mutex held.
int UsedBy(const Setting& setting, const Source& s, const Control& c, bool lever_back_up, int but = kOptionsKey);
int UsedBy(const Setting& setting, const Source& s, int but = kOptionsKey);  // ... by the setting alone
// These roles' controls into the file, for a wheel that is set there. False: not there, or one of them is for something
// else there (a setting begun again, not kept yet: it goes with the rest); or `problem`.
bool KeepRoles(const std::filesystem::path& file, uint32_t main, const std::map<int, Source>& roles, std::string* problem);
// A setting's control, and the device it is on; null when that one is not there.
const Control* ControlOf(const std::vector<WheelPtr>& devices, uint32_t main, const Source& s, WheelPtr* device);

// The two lists of the menu, in the order asked; the d-pad is one line.
constexpr int kMenusList[] = {kMenuA, kMenuB, kMenuX, kMenuY, kPause, kCarNames, kMenuLeft, kMenuRight, kPadUp};
constexpr int kRaceList[] = {kSteering, kAccelerator, kBrake, kGearUp, kGearDown, kHandbrake, kHorn, kCamera, kLookBack, kGauge};

// Whether a stick may be the d-pad (the game's pgr4_wheel_stick_pad).
inline std::atomic<bool> g_stick_pad{true};
// Whether what leads the menus is asked for (the game's pgr4_wheel_menus_pad).
inline std::atomic<bool> g_asks_who{false};
// Whether a controller and the keyboard lead its windows on the test track whatever its player chose (the game's
// pgr4_wheel_track_pads).
inline std::atomic<bool> g_track_pads{true};

class Setup {
 public:
  enum class Step { kMenus, kSteering, kAccelerator, kBrake, kButtons, kTry, kMenu, kList, kOptions, kWelcome, kWait, kWho, kSure };
  enum class Note { kNone, kTaken, kSwapped, kNotSaved };
  enum class Line { kGoOn, kMenusKeys, kRaceKeys, kPads, kKeep };  // the menu's
  static std::span<const Line> Menu() {  // as shown: a controller and the keyboard in the menus, where they may be
    static constexpr Line kAll[] = {Line::kGoOn, Line::kMenusKeys, Line::kRaceKeys, Line::kPads, Line::kKeep};
    static constexpr Line kOwn[] = {Line::kGoOn, Line::kMenusKeys, Line::kRaceKeys, Line::kKeep};
    return g_asks_who.load(std::memory_order_relaxed) ? std::span<const Line>(kAll) : std::span<const Line>(kOwn);
  }
  struct View {
    Step step = Step::kMenus;
    int role = kMenuA;        // the one asked for
    bool plugged = false;     // there is a wheel to read
    int seconds = 0;          // without touching anything: those left
    bool can_pass = false;    // START leaves the question as it is
    bool can_leave = false;   // BACK leaves
    bool left = false, right = false;  // the steering's ends seen
    bool centre = false;      // the wheel is to come back to the centre first
    double steering = 0.0;    // -1 (left) to 1
    double pedals[2] = {};    // 0 to 1
    uint32_t pressed = 0;     // a bit for each role
    int detected = -1;        // the driving's last key to go down while it is tried (-1: none), and whether it is held
    bool held = false;
    Note note = Note::kNone;
    int note_role = -1;       // kTaken: what it is for already; kSwapped: what has the other one now
    std::vector<int> also;    // kSwapped: the others that changed with it (one of both the menus and the driving)
    bool lists = false;       // the menu is of lines (Lists), else of a key for each
    int line = 0;             // the one picked, of the menu or of the list
    bool race = false;        // the list is the driving's
    bool again = false;       // one of the list is asked for: `step` is its question's
    bool by_pad = false;      // a controller and the keyboard lead the menus
    bool pads_too = false;    // ... or these windows at least (Setup::Hears)
    bool menus_known = false; // the wheel has all the menus need: without them, they are asked for
    bool menus_only = false;  // the menus' keys asked for from the menu: nothing after them
    Options options;          // while it is tried
  };

  // `file`: where the settings are read and written. `theirs`: wheels in use already, for Edit or Begins.
  Setup(Wheels::Log log, std::filesystem::path file, Wheels* theirs = nullptr);
  ~Setup();
  Setup(const Setup&) = delete;
  void Offer(std::vector<Options::Choice> options) { options_.all = std::move(options); }  // before Start: the game's
  void Lists(bool on) { lists_ = on; }  // before Start: false for the menu there was first (a key for each)
  void Waits(bool on) { waits_ = on, step_ = on ? Step::kWait : Step::kMenus; }  // before Start: nothing touched, first
  void Welcomes(bool on) { welcomes_ = on; }  // before Start: a welcome, as the trial is reached
  void Asks(bool on) { asks_ = on; }          // before Start: what leads the menus
  bool Start(uint32_t wait_ms);
  // On wheels in use: this one's list of the driving's keys, or of the menus'. Done: Left().
  void Edit(const WheelPtr& wheel, bool race);
  // ... or everything, as Start. `first`: the wheel's model that is looked for first, 0 none. Who owns them has every device
  // read before this, and the file's settings back after.
  void Begins(uint32_t first);
  void Leave();                          // nothing more kept
  bool Keeps() const { return keeps_; }  // the wheel's setting was written, all of it

  View Look(bool lever_back_up);
  Source Has(int role) const;  // what a role has now; kNone: not asked yet, or nothing
  std::wstring NamedAs(const Source& source) const;  // its driver's name for it; nothing unplugged
  bool PlayStation() const;    // the wheel's buttons have the PlayStation's names (the one being set, else any)
  // What the game is given: the race's keys while it is tried, nothing else.
  Pad Read(bool lever_back_up);
  WheelPtr Driven() const;  // the one being set, once its steering is known (src/wheel_setup.cpp, Use); null before
  HWND Window() const { return wheels_.Window(); }
  void Ask() { wheels_.Ask(); }
  void KeepFromSdl() const { wheels_.KeepFromSdl(); }
  uint32_t MainModel() const {  // the one being set, 0 not said yet
    std::lock_guard lock(mutex_);
    return main_;
  }
  bool LedByPad() const {  // the buttons shown are a controller's and the keyboard's
    std::lock_guard lock(mutex_);
    return Theirs();
  }
  // The controllers' and the keyboard's buttons held, together, and whether one of theirs, whichever, was pressed since the last
  // time; each frame. `models`: the controllers, which DirectInput shows as well: no answer comes from them.
  void Led(uint32_t down, bool any, const std::set<uint32_t>& models);
  void InFront(bool now) { in_front_ = now; }  // the game's window: the menu's keys count only then
  void Shown(bool now) { shown_ = now; }       // its window, over the race: the 5 s and the welcome count only then
  bool Left() const { return left_; }          // the player is done, kept or not

 private:
  // The axis that went the farthest.
  struct Moving {
    const Wheel* device = nullptr;
    size_t axis = 0;
    LONG start = 0, now = 0, low = 0, high = 0;
    int side = 0;
    LONG Travel() const { return std::max(high - start, start - low); }
  };

  void Report(const Wheel& w);  // on the thread that reads the devices
  // All of these with mutex_ held.
  bool Tried() const {  // all asked
    return step_ == Step::kTry || step_ == Step::kMenu || step_ == Step::kList || step_ == Step::kOptions ||
           step_ == Step::kWelcome || step_ == Step::kSure;
  }
  Step Arrived() { return std::exchange(welcomes_, false) ? Step::kWelcome : Step::kTry; }  // at the trial
  bool ByPad() const { return set_.menus == Setting::kByPad; }
  // Whether theirs count in these windows. On the test track always (Tazz, 01/01/2027: « sur le circuit test pour le volant,
  // manette et clavier doivent toujours être fonctionnels même si l'option est sur non », else who turns them off without the
  // menus' keys on the wheel « ne pourra plus rien configurer »); over a race, as in the menus.
  bool Hears() const { return ByPad() || (!edits_ && g_track_pads.load(std::memory_order_relaxed)); }
  // ... and whether the buttons shown are theirs: they lead the menus, or the wheel has not all that leads these windows. Not
  // while the wheel's own are asked for first: what is pressed on it then is an answer.
  bool Theirs() const;
  bool Something() const;        // there is a device that may be a wheel: not one of the controllers
  void Who(Setting::Menus by);   // the answer to what leads the menus
  void Said();                   // ... and what comes next
  void Question();               // the one at at_, or the trial when none is left
  void MenusAsked();             // the menus' keys, asked for from the menu alone: done
  void LeaveMenus();             // ... or given up
  void Kept();                   // over a race: written at once
  void Wait();                   // each frame, before the first question
  void Touched(const Wheel& w);  // ... at each change of a device
  void StillFrom(Clock::time_point now);
  void MenuKeys();
  void Leads(uint32_t pressed);  // the menu of lines and its lists
  void Pads(bool lead);          // a controller and the keyboard lead the menus from here on, or no more
  std::span<const int> List() const { return race_ ? std::span<const int>(kRaceList) : std::span<const int>(kMenusList); }
  void AskAgain(int role);
  void SetAgain(const Source& s);
  int Exchange();  // what had it is given what this one had. Its role; -1: nothing had it; -2: it cannot be (note_role_)
  void EndAgain(bool changed);
  static Step StepOf(int role);
  void Moved();  // the question's axes: no answer to a later one
  // Asked again: whether the steering or a pedal has moved since the question began.
  bool PedalMoved(const Wheel& w, const Track& t) const;
  uint32_t KeysHeld(bool driving) const;
  void Pass();   // the question left as it is
  void Again();  // from the first one
  bool Save();
  bool CanPass() const;
  bool Resume();  // a wheel whose setting is whole: tried at once, but for the gauge's key it does not have
  void MainIs(const Wheel& w);
  void KeyIs(const Wheel& w, const Control& c);  // the options' key's button
  void Taught(bool known);                       // the lever's gears or the clutch: as asked for now, all known
  void KnowExtras();
  void Rest(const Wheel& w, Track& t, size_t axis);  // the question begins for this axis
  static bool LeftTurned(const Wheel& w, const Track& t, size_t axis);  // the wheel, since the question began
  std::optional<Source> Follow(const Wheel& w, Track& t);  // what was just let go
  std::optional<Moving> Farthest(const Wheel& w, const Track& t) const;
  bool Drives(const Wheel& w, size_t axis) const;  // known to be its steering or a pedal
  bool Unpaired(const Source& s) const;            // no stick: the other way of the same line is not on the same axis
  std::optional<Source> Stick(const Wheel& w, Track& t);  // one pushed one way, then let go
  void Set(const Source& s);
  void Next();
  void Begin();
  int TakenBy(const Source& s) const;  // -1: nothing
  Setting SettingOf(uint32_t model) const;  // the player's, as in use; empty without
  WheelPtr Main() const;
  WheelPtr Default() const;  // a wheel whose steering is known already
  Source From(const Wheel& w, Source::Kind kind, const Control& c, int32_t from, int32_t to) const;
  const Control* Find(const Source& s, WheelPtr& device) const;
  double Level(const Source& s) const;

  const Wheels::Log log_;
  const std::filesystem::path file_;
  mutable std::mutex mutex_;  // before the wheels' own
  Step step_ = Step::kMenus;
  size_t at_ = 0;      // in the order asked
  int role_ = kMenuA;  // ... the one there
  bool untouched_ = true;  // nothing answered nor asked again
  bool lists_ = true;
  bool waits_ = false, welcomes_ = false, asks_ = false;  // not done yet
  bool theirs_ = false;         // the game's wheels (Edit, Begins)
  bool edits_ = false;          // over a race (Edit)
  uint32_t first_ = 0;
  bool menus_only_ = false;     // ... and then their keys, alone
  uint32_t pad_ = 0;            // the controllers' and the keyboard's buttons
  bool heard_ = false;          // ... said once in the log, where they lead these windows alone
  std::set<uint32_t> pads_;     // ... the controllers' models
  static constexpr std::chrono::seconds kStill{5};
  Clock::time_point still_{};  // since when nothing has been touched
  int line_ = 0, at_line_ = 0;  // picked: of the menu, of the list
  bool race_ = false;           // the list is the driving's
  bool again_ = false;          // role_ alone is asked for, from its list
  Setting before_;              // as it was then
  uint32_t keys_ = 0;      // the menus' keys held, once all is asked
  uint32_t drive_ = 0;     // the driving's
  int detected_ = -1;      // the last of these to go down
  int gear_ = 0;           // the lever's
  bool clutch_ = false;    // pressed past its middle
  Options options_;
  Pick pick_;
  Teach teach_;
  std::atomic<bool> lever_back_up_{true};  // as last said
  Turn turn_;
  std::atomic<bool> in_front_{true}, left_{false}, shown_{false}, keeps_{false};
  Note note_ = Note::kNone;
  int note_role_ = -1;
  std::vector<int> also_;
  uint32_t main_ = 0;  // the wheel's model, once it has been turned
  Setting base_;       // what it had: kept by Pass
  Setting set_;
  std::map<uint64_t, Track> tracks_;
  std::map<std::pair<uint32_t, uint16_t>, LONG> rests_;  // of each axis (model, number): plugged again, the same
  std::set<std::pair<uint32_t, uint16_t>> silent_;  // ... those the first reports of their device did not bring
  std::set<std::pair<uint32_t, uint16_t>> moved_;  // axes (model, number) seen with the steering or a pedal: no button
  std::unique_ptr<Wheels> own_;  // last: its threads end first
  Wheels& wheels_;
};
}  // namespace pgr4::wheel
