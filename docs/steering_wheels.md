# Steering wheels

How a racing wheel works in this version of *Project Gotham Racing 4*: how to set it up, what each option does,
and what the force feedback is made of.

- [In short](#in-short)
- [Which wheels work](#which-wheels-work)
- [Setting up your wheel](#setting-up-your-wheel)
- [Changing things later](#changing-things-later)
- [The options](#the-options)
- [Rotation: which angle to choose](#rotation-which-angle-to-choose)
- [Force feedback](#force-feedback)
- [Wheel, controller and keyboard together](#wheel-controller-and-keyboard-together)
- [Shifter, clutch and handbrake](#shifter-clutch-and-handbrake)
- [Files and settings](#files-and-settings)
- [If something goes wrong](#if-something-goes-wrong)
- [Credits and sources](#credits-and-sources)

## In short

1. Plug the wheel in and install its maker's driver.
2. Start `PGR4Launcher.exe` and open **STEERING WHEEL**. This line is there only while a wheel is plugged in.
3. Answer the questions on the test track, then drive to try it.
4. Press START, then choose **Save and quit**.

If the wheel turns further than 270°, also set [**Wheel rotation**](#rotation-which-angle-to-choose): it is the one
option that depends on your wheel.

## Which wheels work

Any wheel that Windows shows as a game controller through DirectInput. The game does not need to know your model:
you show it each control once, and it keeps them for that model.

- **Separate devices** work too: pedals, a shifter or a handbrake with a USB plug of their own. Answer the question with
  them.
- **Wheels Windows shows as an Xbox controller** (XInput) are treated as a controller. They have none of what this page
  describes.
- **If nothing says a device is a wheel**, the launcher still shows its line, so that you can set it up. PLAY does not
  ask about it.

### Wheels recognised by their model

The launcher and the game know these as wheels as soon as they are plugged in. They still need the setup below, once.

| Maker | Wheels and wheel bases |
|---|---|
| Logitech | G25, G27, G29, G920, G923 (PlayStation and Xbox), PRO Racing Wheel (PlayStation and Xbox), Driving Force GT, Driving Force Pro, MOMO Force, MOMO Racing, and older wheels Windows shows as a generic Logitech wheel |
| Thrustmaster | T150, TMX, T248, T248R, T300RS, T500RS, TX, TS-XW, TS-PC Racer, FGT Rumble 3-in-1 |
| Fanatec | CSL DD, GT DD Pro, CSL Elite, ClubSport V1, V2 and V2.5, Podium DD1 and DD2, CSR and CSR Elite, Porsche wheels (Turbo, Turbo S, GT2, GT3 RS, GT3 V2) |
| Moza | R3, R5, R9, R12, R16, R21 |
| Simagic | M10, Alpha Mini, Alpha, Alpha U |
| Simucube | Simucube 1, Simucube 2 Sport, Pro and Ultimate |
| Asetek SimSports | La Prima, Forte, Invicta, Tony Kanaan |
| Cammus | C5, C12 |
| PXN | V900 (also sold as Superdrive SV-750 and Genesis Seaborg 400), VD6 |
| VRS | DirectForce Pro |
| OpenFFBoard | any wheel built on it |
| Padix | its USB and wireless wheels, among them the TW6 |

**Your wheel is not in the list?** It should work too: the list only saves a guess. Some wheels have several modes, by a
switch or a button: if yours shows up as an Xbox controller, try another mode.

Being in the list means recognised, not tried. What has been tried: a real Logitech Driving Force GT. The rest (other
button layouts, separate devices, H-pattern shifters, clutches, analog handbrakes, two wheels) has only been tried with
simulated devices. Reports are welcome.

## Setting up your wheel

It happens on a track of the game, in a Ferrari Enzo, in two places:

- **in the launcher**: the **STEERING WHEEL** line. If your wheel is not set up yet, PLAY offers it first;
- **in the game**: **OPTIONS > STEERING WHEEL**, in place of CONTROLLERS when the game was started with a wheel.

| In the launcher | In the game |
|---|---|
| ![The launcher's STEERING WHEEL line](images/wheel_launcher.png) | ![STEERING WHEEL in the game's options](images/wheel_game_options.jpg) |

The steps, in order:

1. **Do not touch anything**, for 5 seconds. The game notes where the wheel and the pedals rest. Touching one starts the
   count again.
2. **Controller or keyboard for the menus?** Press a button on a controller, or a key, to use them in the menus.
   Otherwise press a button on your wheel.
3. **Menu buttons** (only if you chose the wheel): confirm, back, X, Y, START, BACK, LB, RB and the d-pad. A joystick
   can be the d-pad.
4. **Driving**: fully left, fully right, accelerator, brake, then the paddles, the handbrake, the bike stunt, the
   camera, look behind and the cockpit tachometer.
5. **Welcome**: press A, and drive to try it. The window shows the steering, the pedals and the last button pressed.

START skips a question when it can be skipped. BACK leaves without keeping anything.

The same button can be used once in the menus and once in driving: they are two separate lists.

| | |
|---|---|
| ![Controller or keyboard for the menus?](images/wheel_question.jpg) | ![The menu buttons, asked one by one](images/wheel_menu_buttons.jpg) |
| ![The steering: turn fully left, then right](images/wheel_steering.jpg) | ![The driving buttons, asked one by one](images/wheel_driving_buttons.jpg) |

Then you drive, with the steering and the pedals shown in the corner:

![The test track](images/wheel_test_track.jpg)

These pictures were made with a wheel whose buttons have PlayStation names, so they show PlayStation icons: cross is A,
circle is B, square is X and triangle is Y. Other wheels show the Xbox icons.

## Changing things later

On the test track:

- **START** opens the menu: continue, change the menu buttons, change the driving controls, controller and keyboard in
  the menus, save and quit.
- **BACK** opens the options.

| START: the menu | The driving controls |
|---|---|
| ![START's menu](images/wheel_start_menu.jpg) | ![The list of the driving controls](images/wheel_driving_list.jpg) |

In a list, pick a line and press A to change only that one. If the button is already used in that list, the two
controls are swapped.

**During a race**: give a free button to **Open this menu in game**, the last line of the options. It opens the
options over the race, with the two lists of buttons at the top. No button is set for it at first. Transmission is there
only in the races where the game lets you change it.

![The options over a race](images/wheel_race_options.jpg)

Options take effect at once and are saved as you change them. The buttons are saved by **Save and quit** on the test
track, and at once during a race.

## The options

![The options](images/wheel_options.jpg)

| Option | At first | What it does |
|---|---|---|
| Transmission | the one of your profile | Manual or automatic |
| H-pattern shifter | Yes | Shown in manual, only if your wheel is known to have one |
| Clutch | Yes | Shown in manual, only if your wheel is known to have one |
| Progressive handbrake | Yes | Shown only for a handbrake that is an axis: it brakes as far as you pull it |
| Force feedback | Enhanced | [Original or Enhanced](#force-feedback) |
| Strength | 70% Enhanced, 100% Original | Each of the two keeps its own |
| Force feedback effects | | The list of Enhanced's effects, one by one |
| Wheel rotation | As set on the wheel | [How far your wheel turns](#rotation-which-angle-to-choose) |
| Rotation in cars | Whole wheel | How far you turn it for a car's full steering (Enhanced) |
| Rotation on bikes | 270° | The same on a bike. "Whole wheel" until Wheel rotation is set |
| On-screen wheel follows yours | Yes | In the cockpit, the steering wheel and the hands move as yours do |
| Cockpit tachometer size | 65% | From 50 to 100% |
| Cockpit tachometer position | Center | Center or right |
| Open this menu in game | None | The button that opens these options in a race |

## Rotation: which angle to choose

The Xbox 360's wheel turned 270° from one end to the other, and the game was made for it. Most wheels turn further, so
the game needs to know yours.

1. Look at the angle set in your wheel's own software, 900° for example.
2. Set **Wheel rotation** to the same value. It does not change your wheel: it tells the game how far it turns.
3. Choose how far you want to turn it for the full steering, in cars and on bikes.

| You want | Wheel rotation | Rotation in cars |
|---|---|---|
| The whole wheel for the whole steering | your wheel's angle | Whole wheel |
| A quicker steering, as on the console | your wheel's angle | 270° |
| Something between the two | your wheel's angle | 360° to 720° |

**Rotation in cars** is for Enhanced. With Original, a car always uses the console's 270°, and Wheel rotation is the only
setting needed.

When the wheel can turn past the end of the steering, the **Steering stop** effect makes that end felt.

## Force feedback

**Original** is the game's own force feedback, made for the Xbox 360's wheel, with the game's own steering: a curve,
softer around the centre.

**Enhanced** is made from the physics of your car or bike, 60 times a second whatever the frame rate. Its steering is
linear: the front wheels turn exactly as your wheel does.

What you feel with Enhanced:

- the front tyres pull the wheel in a bend, and the wheel gets lighter as they start to slide;
- in a slide of the rear, the wheel turns into the slide by itself;
- kerbs, grass, gravel, cobbles, puddles and bumps;
- walls, other vehicles and landings, with a push from the side that was hit;
- the wheel is heavier at a standstill, and lighter as you start to move.

Each effect has its own line, from 0 to 200%. 100% is the effect as it was made, 0% turns it off. The ABS is on or off.

![The force feedback effects](images/wheel_effects.jpg)

| Effect | At first | What it is |
|---|---|---|
| Steering weight | 100% | The front tyres' pull in a bend (cars) |
| Oversteer | 50% | The pull into the slide when the rear goes (cars) |
| Steering stop | 100% | The end of the steering, on a wheel that turns further |
| Tyre slip | 75% | The vibration of tyres near their limit and past it |
| ABS | No | The brake's pulses when the ABS works (cars) |
| Kerbs and bumps | 100% | Kerbs, grass, gravel, cobbles and bumps |
| Impacts | 100% | Knocks, landings, rubbing against a wall or a vehicle |
| Damping | 50% | Holds the wheel's own movement back, and its weight at a standstill |
| Low-speed centring | 100% | The pull to the centre under 36 km/h |
| Redline | 0% | The engine's hum near its limit |
| Rev limiter | 0% | The jolts of the engine at its limit |
| Gear changes | 0% | The kick of a gear change |

Where to start:

- **Too strong or too weak**: change **Strength** first. The balance between the effects stays the same.
- **The wheel swings from side to side on a straight**: raise **Damping**.
- **Too much vibration**: lower **Kerbs and bumps** or **Tyre slip**, not Strength.
- **You want to feel the engine**: raise **Redline**, **Rev limiter** and **Gear changes**, which are off at first.

There is no force while the game is paused or during a replay.

## Wheel, controller and keyboard together

If you chose a controller or the keyboard for the menus, both are player 1's, beside the wheel:

- in the menus and while the race is paused, they do everything;
- during the race, only their buttons work: steering, accelerator and brake are the wheel's;
- the controller does not vibrate.

The wheel's own menu buttons work at the same time, if you gave it some.

**Controller and keyboard in the menus**, in the test track's menu, turns this on or off. Before it is turned off, the
game makes sure your wheel has the menu buttons it needs. On the test track itself, a controller and the keyboard always
work, so you cannot get stuck there.

**A second player** joins with BACK + START on their controller.

**If the wheel is unplugged during the game**, the controller and the keyboard stay player 1's, as long as the game was
started with the wheel. Plug it back in and it is used again.

## Shifter, clutch and handbrake

The console's wheel had none of these, so the game never supported them. They were added:

- **H-pattern shifter**: the car goes to the gear the lever is in. The paddles still work, and the last one you touch
  wins. Between two gears, the clutch is open.
- **Clutch**: opens as far as you press the pedal.
- **Progressive handbrake**: brakes as far as you pull it. A handbrake that is a simple button stays all or nothing.

The shifter and the clutch need the manual transmission. Choose their line in the options and press A: the game asks for
each gear, or for the pedal.

A replay keeps the clutch of a car, but not the one of a bike.

## Files and settings

- **`wheels.toml`**, beside `pgr4.exe`: the controls of each wheel model, written as you set them.
- **`pgr4.toml`**: the options, in lines that begin with `pgr4_wheel_`.

Some settings are only in `pgr4.toml`. Close the game before you edit it.

| Setting | At first | What it does |
|---|---|---|
| `pgr4_wheel` | `true` | `false`: wheels are not read at all |
| `pgr4_wheel_ffb` | `true` | `false`: no force feedback |
| `pgr4_wheel_lever_back_up` | `true` | A back-and-forth lever: pulled back shifts up. `false`: the other way round |
| `pgr4_wheel_feel_rough` | `1.25` | Grass and gravel, times the game's own (0 to 2) |
| `pgr4_wheel_feel_cobbles` | `0.309` | Cobbles (0 to 2) |
| `pgr4_wheel_feel_puddles` | `1.0` | Puddles (0 to 2) |
| `pgr4_wheel_feel_springs` | `1.0` | The road's small bumps, in cars (0 to 2) |
| `pgr4_wheel_feel_road` | `0.0` | The road's constant rolling (0 to 2) |
| `pgr4_wheel_feel_abs_level` | `4.0` | How strong the ABS is once turned on (0 to 8) |

## If something goes wrong

**STEERING WHEEL is not in the launcher.** Check that Windows lists the wheel (`joy.cpl`, from the Start menu). If your
wheel has several modes, try another one: a wheel in Xbox controller mode is treated as a controller.

**You have to turn much too far.** Set **Wheel rotation** to your wheel's angle, then a smaller **Rotation in cars**.

**There is no force feedback.** Keep the game's window in front, and close any other program that uses the wheel's force
feedback. Then check that **Strength** is not at 0%.

**A pedal or a button does the wrong thing.** Open **Change the driving controls** and give it again.

**You want to start over.** Close the game and delete `wheels.toml`: every wheel is then to be set up again.

**Reporting a problem.** In `pgr4.toml`, uncomment the line `log_file = "run.log"`, play until the problem happens, then
attach `run.log` with your wheel's model. The lines about wheels begin with `PGR4 wheel`.

## Credits and sources

- [SDL](https://github.com/libsdl-org/SDL) (zlib): the list of known wheels, and the way a moved control is recognised.
- J. Bergström, D. Jansson, *Development and Implementation of Torque Feedback for Steer-by-wire systems*, Chalmers
  University of Technology, 2023.
- Laws, Gadda, Kohn, Yih, Gerdes, Milroy, *Steer-by-wire suspension and steering design for controllability and
  observability*, IFAC, 2005.
- Y. Hsu, *Estimation and control of lateral tire forces using steering torque*, Stanford University, 2009.
- Linux, `drivers/input/ff-core.c`: how a controller's vibration is played on a device that only has waves.
- BMW, training document ST056, *ABS Fundamentals*: how fast an ABS pulses.
