// The wheel's window: its texts (src/pgr4_wheel_setup.cpp), in the game's 13 languages, with its own words
// where it has them. Every character is one its fonts have. Made by work/volant/textes_reglage.py.
#pragma once

namespace pgr4::wheel_text {
// In the order of pgr4_menu.cpp's Lang.
constexpr int kLanguages = 13;
enum Text {
  kTitle,  // the window
  kStill,  // before the first question, 5 s
  kWho,  // after the 5 s
  kWhoPad,  // one of them pressed: they lead the menus
  kWhoWheel,  // one of the wheel's: it leads them
  kPads,  // a line of START's menu, on or off
  kPadsOff,  // that one turned off: sure of it
  kPadsOffHow,  // the wheel has its own keys for the menus
  kPadsOffKeys,  // it lacks some: asked for, all of them
  kWelcome,  // over the track, once all is asked
  kWelcomeHow,  // {0}: START
  kDrive,  // all is asked: its heading
  kPlug,  // no wheel to read
  kTurnLeft,  // the steering, one thing at a time
  kTurnRight,
  kCentre,  // both ends seen
  kPressAccelerator,
  kPressBrake,
  kPressKey,  // {0}: a button's icon
  kMenuKeys,  // the first heading
  kDriving,  // the second
  kConfirm,  // what A does in the menus
  kBack,  // B
  kPressFor,  // {0}: what for
  kPress,  // where the one before does not fit
  kTaken,  // {0}: what it is for already
  kNotSaved,
  kOptions,  // after BACK's icon; the window it opens
  kTransmission,  // its lines, from here
  kManual,
  kAutomatic,
  kForce,  // of the force feedback
  kOriginal,  // the game's own
  kEnhanced,  // made from the handling
  kStrength,  // of either
  kGaugeSize,
  kGaugePlace,
  kMiddle,
  kRight,
  kOptionsKey,  // the last line: the button that opens this window in the game itself
  kNoKey,  // it has none
  kChoose,  // after A's icon
  kChange,  // the same, under the lists of the keys
  kCancel,  // after BACK's, a button waited for
  kClose,  // the options, after BACK's icon
  kSkip,  // after START's icon
  kLeave,  // after BACK's
  kEscape,  // no wheel to read: the keyboard alone
  kMenu,  // after START's icon; the window it opens
  kSaveQuit,  // its lines, from here
  kRedo,
  kQuitOnly,
  kResume,
  kGoOn,  // START's menu of lines, from here (then SaveQuit)
  kRebindMenus,
  kRebindRace,
  kSwapped,  // {0}: what has the other one now
  kSteering,  // the lines, from here
  kAccelerator,
  kBrake,
  kGearUp,  // the paddles
  kGearDown,
  kHandbrake,
  kHorn,  // IDS_TAUNT: a bike's stunt, a gesture in a car; no sound
  kCamera,
  kLookBehind,
  kGauge,  // the cockpit's, shown or not
  kCarNames,
  kDPad,
  kDPadUp,
  kDPadDown,
  kDPadLeft,
  kDPadRight,
  kFourWays,  // what a line has, from here
  kButton,
  kAxis,
  kStick,
  kHat,
  kRightPaddle,
  kLeftPaddle,
  kCross,
  kCircle,
  kSquare,
  kTriangle,
  kLeverBack,
  kLeverForward,
  kEffects,  // ENHANCED's own, a page of them
  kSteeringWay,  // the front wheels: ORIGINAL or
  kGamesOwn,  // ... the game's
  kLinear,  // ... as the wheel
  kTurn,  // from one end to the other, in degrees
  kAsTheWheel,  // ... whatever its driver has
  kCarTurn,
  kWholeWheel,
  kBikeTurn,
  kShown,  // the wheel in the car, on the screen
  kYes,
  kNo,
  kHLever,  // what the console's wheel has not, from here
  kClutch,
  kHandbrakeWay,
  kLeverGear,  // {0}: a gear, 1 to 7 or R
  kLeverNeutral,
  kClutchPress,
  kOptionsLine,  // the options' line, in place of IDS_CONTROLLERS
  kOptionsHelp,  // ... and of IDS_CONTROLLERS_HELP
  kAligning,  // the effects, in src/pgr4_wheel_force.cpp's order
  kOversteer,
  kStop,
  kScrub,
  kTexture,
  kImpact,
  kDamping,
  kSpring,
  kEngine,
  kLimiter,
  kShift,
  kAbs,  // the ABS, as every language has it
  kTextCount
};
constexpr const char16_t* kTexts[kTextCount][kLanguages] = {
    // Title
    {u"Volant", u"Lenkrad", u"Steering wheel", u"Volante", u"Volant", u"Kormány", u"Volante", u"ハンドル",
     u"휠", u"Kierownica", u"Руль", u"方向盘", u"方向盤"},
    // Still
    {u"Ničeho se nedotýkejte", u"Nichts berühren", u"Do not touch anything", u"No toques nada",
     u"Ne touchez à rien", u"Ne nyúlj semmihez", u"Non toccare nulla", u"なにも触らないでください", u"아무것도 만지지 마세요",
     u"Niczego nie dotykaj", u"Ничего не трогайте", u"请不要动任何东西", u"請不要動任何東西"},
    // Who
    {u"Ovladač nebo klávesnice pro nabídky?", u"Controller oder Tastatur für die Menüs?",
     u"Controller or keyboard for the menus?", u"¿Mando o teclado para los menús?",
     u"Manette ou clavier pour les menus en jeu ?", u"Kontroller vagy billentyűzet a menükhöz?",
     u"Controller o tastiera per i menu?", u"メニューはコントローラーかキーボードで操作しますか?", u"메뉴를 컨트롤러나 키보드로 조작할까요?",
     u"Kontroler czy klawiatura do menu?", u"Геймпад или клавиатура для меню?", u"用控制器或键盘控制菜单?",
     u"用控制器或鍵盤控制選單?"},
    // WhoPad
    {u"Pokud ano, stiskněte tlačítko ovladače nebo klávesu",
     u"Wenn ja, eine Taste am Controller oder auf der Tastatur drücken",
     u"If so, press a button on the controller or a key",
     u"Si es así, pulsa un botón del mando o una tecla",
     u"Si oui, appuyez sur une touche de la manette ou du clavier",
     u"Ha igen, nyomj meg egy gombot a kontrolleren vagy billentyűzeten",
     u"Se sì, premi un tasto del controller o della tastiera", u"はい: コントローラーかキーボードのボタンを押す",
     u"예: 컨트롤러나 키보드의 키를 누르세요", u"Jeśli tak, naciśnij przycisk kontrolera lub klawisz",
     u"Если да, нажмите кнопку геймпада или клавишу", u"是: 请按控制器或键盘上的任意键", u"是: 請按控制器或鍵盤上的任意鍵"},
    // WhoWheel
    {u"Jinak stiskněte tlačítko na volantu", u"Sonst eine Taste am Lenkrad drücken",
     u"Otherwise, press a button on your wheel", u"Si no, pulsa un botón del volante",
     u"Sinon, appuyez sur une touche de votre volant", u"Ha nem, nyomj meg egy gombot a kormányon",
     u"Altrimenti, premi un tasto del volante", u"いいえ: ハンドルのボタンを押す", u"아니요: 휠의 키를 누르세요",
     u"Jeśli nie, naciśnij przycisk na kierownicy", u"Если нет, нажмите кнопку на руле",
     u"否: 请按方向盘上的任意键", u"否: 請按方向盤上的任意鍵"},
    // Pads
    {u"Ovladač a klávesnice v nabídkách", u"Controller und Tastatur in den Menüs",
     u"Controller and keyboard in the menus", u"Mando y teclado en los menús",
     u"Manette et clavier dans les menus", u"Kontroller és billentyűzet a menükben",
     u"Controller e tastiera nei menu", u"メニューでコントローラーとキーボードを使う", u"메뉴에서 컨트롤러와 키보드 사용",
     u"Kontroler i klawiatura w menu", u"Геймпад и клавиатура в меню", u"在菜单中使用控制器和键盘", u"在選單中使用控制器和鍵盤"},
    // PadsOff
    {u"Vypnout ovladač a klávesnici v nabídkách?", u"Controller und Tastatur in den Menüs abschalten?",
     u"Turn off the controller and keyboard in the menus?",
     u"¿Desactivar el mando y el teclado en los menús?",
     u"Couper la manette et le clavier dans les menus ?",
     u"Kikapcsolod a kontrollert és a billentyűzetet a menükben?",
     u"Disattivare controller e tastiera nei menu?", u"メニューでのコントローラーとキーボードをオフにしますか?",
     u"메뉴에서 컨트롤러와 키보드를 끌까요?", u"Wyłączyć kontroler i klawiaturę w menu?",
     u"Отключить геймпад и клавиатуру в меню?", u"要在菜单中停用控制器和键盘吗?", u"要在選單中停用控制器和鍵盤嗎?"},
    // PadsOffHow
    {u"Nabídky se budou ovládat jen volantem", u"Die Menüs werden nur noch mit dem Lenkrad bedient",
     u"The menus will be used with the wheel only", u"Los menús se manejarán solo con el volante",
     u"Les menus se commanderont au volant seulement",
     u"A menüket csak a kormánnyal lehet majd kezelni", u"I menu si useranno solo con il volante",
     u"メニューはハンドルだけで操作します", u"메뉴는 휠로만 조작합니다", u"Menu będzie obsługiwane tylko kierownicą",
     u"Меню будет управляться только рулём", u"菜单将只能用方向盘操作", u"選單將只能使用方向盤"},
    // PadsOffKeys
    {u"Nejprve se nastaví tlačítka volantu pro nabídky",
     u"Zuerst werden die Menütasten des Lenkrads abgefragt",
     u"The wheel's menu buttons will be asked for first",
     u"Antes se pedirán los botones del volante para los menús",
     u"Les touches de menus du volant seront d'abord demandées",
     u"Előbb meg kell adni a kormány menügombjait",
     u"Prima verranno chiesti i pulsanti del volante per i menu", u"先にハンドルのメニュー用ボタンを設定します",
     u"먼저 휠의 메뉴 키를 설정합니다", u"Najpierw trzeba będzie ustawić przyciski menu na kierownicy",
     u"Сначала нужно будет задать кнопки руля для меню", u"将先设置方向盘的菜单按钮", u"將先設定方向盤的選單按鍵"},
    // Welcome
    {u"Vítejte v nástroji pro nastavení", u"Willkommen im Einrichtungstool",
     u"Welcome to the setup tool", u"Bienvenido a la herramienta de configuración",
     u"Bienvenue sur l'outil de configuration", u"Üdvözlünk a beállítóeszközben",
     u"Benvenuto nello strumento di configurazione", u"設定ツールへようこそ", u"설정 도구에 오신 것을 환영합니다",
     u"Witaj w narzędziu konfiguracji", u"Добро пожаловать в мастер настройки", u"欢迎使用设置工具",
     u"歡迎使用方向盤設定"},
    // WelcomeHow
    {u"Na trati stiskněte {0} a nastavte si volant",
     u"Auf der Strecke {0} drücken, um das Lenkrad einzurichten",
     u"On the track, press {0} to set up your wheel",
     u"En el circuito, pulsa {0} para configurar el volante",
     u"Sur le circuit, appuyez sur {0} pour configurer votre volant",
     u"A pályán nyomd meg a kormány beállításához: {0}",
     u"In pista, premi {0} per configurare il volante", u"コースで {0} を押すとハンドルを設定できます",
     u"코스에서 {0} 키를 누르면 휠을 설정할 수 있습니다", u"Na torze naciśnij {0}, aby ustawić kierownicę",
     u"На трассе нажмите {0}, чтобы настроить руль", u"在赛道上按 {0} 设置方向盘", u"在賽道上按 {0} 設定方向盤"},
    // Drive
    {u"Vyzkoušejte to za jízdy", u"Zum Testen fahren", u"Drive to try it", u"Conduce para probarlo",
     u"Roulez pour essayer", u"Próbáld ki vezetés közben", u"Guida per provarlo", u"走行してお試しください",
     u"주행하며 확인하세요", u"Sprawdź podczas jazdy", u"Проверьте на ходу", u"驾驶试试效果", u"駕駛試試效果"},
    // Plug
    {u"Připojte volant", u"Lenkrad anschließen", u"Connect your steering wheel", u"Conecta el volante",
     u"Branchez votre volant", u"Csatlakoztasd a kormányt", u"Collega il volante", u"ハンドルを接続してください",
     u"휠을 연결하세요", u"Podłącz kierownicę", u"Подключите руль", u"请连接方向盘", u"請連接方向盤"},
    // TurnLeft
    {u"Otočte úplně doleva", u"Ganz nach links drehen", u"Turn fully left",
     u"Gira a tope a la izquierda", u"Tournez à fond à gauche", u"Tekerd teljesen balra",
     u"Gira tutto a sinistra", u"ひだりいっぱいに回してください", u"왼쪽 끝까지 돌리세요", u"Skręć do oporu w lewo",
     u"Поверните до упора влево", u"向左打到底", u"向左轉到底"},
    // TurnRight
    {u"Otočte úplně doprava", u"Ganz nach rechts drehen", u"Turn fully right",
     u"Gira a tope a la derecha", u"Tournez à fond à droite", u"Tekerd teljesen jobbra",
     u"Gira tutto a destra", u"みぎいっぱいに回してください", u"오른쪽 끝까지 돌리세요", u"Skręć do oporu w prawo",
     u"Поверните до упора вправо", u"向右打到底", u"向右轉到底"},
    // Centre
    {u"Vraťte volant do středu", u"Zurück zur Mitte drehen", u"Turn back to the centre",
     u"Vuelve al centro", u"Revenez au centre", u"Állítsd vissza középre", u"Torna al centro",
     u"真ん中に戻してください", u"가운데로 돌리세요", u"Wróć do środka", u"Верните руль в центр", u"回到中间", u"回到中間"},
    // PressAccelerator
    {u"Sešlápněte plyn až na doraz a pusťte ho", u"Gaspedal ganz durchtreten, dann loslassen",
     u"Press the accelerator fully, then let go", u"Pisa el acelerador a fondo y suéltalo",
     u"Enfoncez l'accélérateur à fond, puis relâchez", u"Nyomd le teljesen a gázt, majd engedd fel",
     u"Premi l'acceleratore a fondo, poi rilascia", u"アクセルをいっぱいに押して離してください", u"액셀러레이터를 끝까지 밟았다가 놓으세요",
     u"Wciśnij gaz do oporu i puść", u"Нажмите газ до упора и отпустите", u"将油门踩到底，然后松开", u"將油門踩到底，再放開"},
    // PressBrake
    {u"Sešlápněte brzdu až na doraz a pusťte ji", u"Bremse ganz durchtreten, dann loslassen",
     u"Press the brake fully, then let go", u"Pisa el freno a fondo y suéltalo",
     u"Enfoncez le frein à fond, puis relâchez", u"Nyomd le teljesen a féket, majd engedd fel",
     u"Premi il freno a fondo, poi rilascia", u"ブレーキをいっぱいに押して離してください", u"브레이크를 끝까지 밟았다가 놓으세요",
     u"Wciśnij hamulec do oporu i puść", u"Нажмите тормоз до упора и отпустите", u"将刹车踩到底，然后松开",
     u"將煞車踩到底，再放開"},
    // PressKey
    {u"Stiskněte tlačítko {0}", u"Taste {0} drücken", u"Press {0}", u"Pulsa {0}",
     u"Appuyez sur la touche {0}", u"Nyomd meg: {0}", u"Premi {0}", u"{0} を押してください", u"{0} 키를 누르세요",
     u"Naciśnij {0}", u"Нажмите {0}", u"请按 {0}", u"請按 {0}"},
    // MenuKeys
    {u"Tlačítka v nabídkách", u"Menütasten", u"Menu buttons", u"Botones de los menús",
     u"Touches des menus", u"Menügombok", u"Pulsanti dei menu", u"メニューのボタン", u"메뉴 키", u"Przyciski menu",
     u"Кнопки меню", u"菜单按钮", u"選單按鍵"},
    // Driving
    {u"Řízení vozidla", u"Fahren", u"Driving", u"Conducción", u"Conduite", u"Vezetés", u"Guida", u"走行",
     u"주행", u"Jazda", u"Вождение", u"驾驶", u"駕駛"},
    // Confirm
    {u"Potvrdit", u"Bestätigen", u"Confirm", u"Aceptar", u"Valider", u"Elfogadás", u"Conferma", u"決定",
     u"확인", u"Zatwierdź", u"Выбрать", u"确定", u"確定"},
    // Back
    {u"Zpět", u"Zurück", u"Back", u"Atrás", u"Retour", u"Vissza", u"Indietro", u"戻る", u"뒤로", u"Wróć",
     u"Назад", u"返回", u"返回"},
    // PressFor
    {u"{0}: stiskněte požadované tlačítko", u"{0}: gewünschte Taste drücken",
     u"{0}: press the button you want", u"{0}: pulsa el botón que quieras",
     u"{0} : appuyez sur la touche voulue", u"{0}: nyomd meg a kívánt gombot",
     u"{0}: premi il pulsante desiderato", u"{0}:使うボタンを押してください", u"{0}: 원하는 키를 누르세요",
     u"{0}: naciśnij wybrany przycisk", u"{0}: нажмите нужную кнопку", u"{0}:请按要用的按钮", u"{0}:請按要用的按鍵"},
    // Press
    {u"Stiskněte požadované tlačítko", u"Gewünschte Taste drücken", u"Press the button you want",
     u"Pulsa el botón que quieras", u"Appuyez sur la touche voulue", u"Nyomd meg a kívánt gombot",
     u"Premi il pulsante desiderato", u"使うボタンを押してください", u"원하는 키를 누르세요", u"Naciśnij wybrany przycisk",
     u"Нажмите нужную кнопку", u"请按要用的按钮", u"請按要用的按鍵"},
    // Taken
    {u"Už slouží pro: {0}", u"Schon belegt: {0}", u"Already used: {0}", u"Ya se usa para: {0}",
     u"Touche déjà prise : {0}", u"Már foglalt: {0}", u"Già in uso: {0}", u"すでに使用中:{0}",
     u"이미 사용 중: {0}", u"Już używany: {0}", u"Уже занято: {0}", u"已被使用:{0}", u"已被使用:{0}"},
    // NotSaved
    {u"Uložení se nezdařilo", u"Speichern nicht möglich", u"Could not be saved", u"No se pudo guardar",
     u"Enregistrement impossible", u"A mentés nem sikerült", u"Salvataggio non riuscito", u"保存できませんでした",
     u"저장할 수 없습니다", u"Nie udało się zapisać", u"Не удалось сохранить", u"无法保存", u"無法儲存"},
    // Options
    {u"Možnosti", u"Optionen", u"Options", u"Opciones", u"Options", u"Beállítások", u"Opzioni",
     u"オプション", u"옵션", u"Opcje", u"Параметры", u"选项", u"設定"},
    // Transmission
    {u"Převodovka", u"Getriebe", u"Transmission", u"Transmisión", u"Transmission", u"Sebességváltó",
     u"Cambio", u"トランスミッション", u"기어 종류", u"Przekładnia", u"Коробка передач", u"变速系统", u"排檔"},
    // Manual
    {u"Manuální", u"Manuell", u"Manual", u"Manual", u"Manuelle", u"Kézi", u"Manuale", u"MT", u"수동 변속",
     u"Manualna", u"Ручная", u"手动", u"手排"},
    // Automatic
    {u"Automatická", u"Automatisch", u"Automatic", u"Automática", u"Automatique", u"Automatikus",
     u"Automatico", u"AT", u"자동 변속", u"Automatyczna", u"Автоматическая", u"自动", u"自排"},
    // Force
    {u"Zpětná vazba síly", u"Force Feedback", u"Force feedback", u"Retorno de fuerza",
     u"Retour de force", u"Erővisszacsatolás", u"Ritorno di forza", u"フォースフィードバック", u"포스 피드백",
     u"Siła zwrotna", u"Силовая отдача", u"方向盘力度", u"方向盤力度"},
    // Original
    {u"Původní", u"Original", u"Original", u"Original", u"Original", u"Eredeti", u"Originale", u"オリジナル",
     u"오리지널", u"Oryginalna", u"Оригинальная", u"原版", u"經典"},
    // Enhanced
    {u"Vylepšená", u"Verbessert", u"Enhanced", u"Mejorado", u"Amélioré", u"Javított", u"Migliorato",
     u"エンハンス", u"향상됨", u"Ulepszona", u"Улучшенная", u"增强", u"增強"},
    // Strength
    {u"Síla", u"Stärke", u"Strength", u"Intensidad", u"Puissance", u"Erősség", u"Intensità", u"強さ",
     u"강도", u"Moc", u"Сила", u"强度", u"強度"},
    // GaugeSize
    {u"Velikost tachometru jezdce", u"Tacho-Größe im Cockpit", u"Cockpit tachometer size",
     u"Tamaño del cuentarrevoluciones", u"Taille du tachymètre cockpit", u"Belső nézet: órák mérete",
     u"Dimensioni tachimetro interno", u"コックピット メーター サイズ", u"운전석 속도계 크기", u"Rozmiar zegarów w kokpicie",
     u"Размер приборов в кокпите", u"车手视角转速表大小", u"車內視角轉速表大小"},
    // GaugePlace
    {u"Poloha tachometru jezdce", u"Tacho-Position im Cockpit", u"Cockpit tachometer position",
     u"Posición del cuentarrevoluciones", u"Position du tachymètre cockpit", u"Belső nézet: órák helye",
     u"Posizione tachimetro interno", u"コックピット メーター 位置", u"운전석 속도계 위치", u"Pozycja zegarów w kokpicie",
     u"Место приборов в кокпите", u"车手视角转速表位置", u"車內視角轉速表位置"},
    // Middle
    {u"Uprostřed", u"Mitte", u"Center", u"Centro", u"Centre", u"Középen", u"Centro", u"中心", u"중앙",
     u"Środek", u"По центру", u"居中", u"置中"},
    // Right
    {u"Vpravo", u"Rechts", u"Right", u"Derecha", u"Droite", u"Jobbra", u"Destra", u"みぎ", u"오른쪽",
     u"Po prawej", u"Справа", u"右侧", u"右方"},
    // OptionsKey
    {u"Otevřít nabídku ve hře", u"Dieses Menü im Spiel öffnen", u"Open this menu in game",
     u"Abrir este menú en el juego", u"Ouvrir ce menu en jeu", u"Menü megnyitása játék közben",
     u"Apri questo menu in gioco", u"ゲーム中にこのメニューを開く", u"게임 중 이 메뉴 열기", u"Otwórz to menu w grze",
     u"Открыть это меню в игре", u"游戏中打开此菜单", u"遊戲中開啟此選單"},
    // NoKey
    {u"Žádné", u"Keine", u"None", u"Ninguno", u"Aucune", u"Nincs", u"Nessuno", u"なし", u"없음", u"Brak",
     u"Нет", u"无", u"無"},
    // Choose
    {u"Vybrat", u"Wählen", u"Choose", u"Elegir", u"Choisir", u"Választás", u"Scegli", u"選択", u"선택",
     u"Wybierz", u"Выбрать", u"选择", u"選擇"},
    // Change
    {u"Změnit", u"Ändern", u"Change", u"Cambiar", u"Modifier", u"Módosítás", u"Modifica", u"変更", u"변경",
     u"Zmień", u"Изменить", u"更改", u"變更"},
    // Cancel
    {u"Zrušit", u"Abbrechen", u"Cancel", u"Cancelar", u"Annuler", u"Mégse", u"Annulla", u"キャンセル", u"취소",
     u"Anuluj", u"Отмена", u"取消", u"取消"},
    // Close
    {u"Zavřít", u"Schließen", u"Close", u"Cerrar", u"Fermer", u"Bezárás", u"Chiudi", u"閉じる", u"닫기",
     u"Zamknij", u"Закрыть", u"关闭", u"關閉"},
    // Skip
    {u"Přeskočit", u"Überspringen", u"Skip", u"Omitir", u"Passer", u"Kihagyás", u"Salta", u"スキップ",
     u"건너뛰기", u"Pomiń", u"Пропустить", u"跳过", u"跳過"},
    // Leave
    {u"Odejít", u"Beenden", u"Quit", u"Salir", u"Quitter", u"Kilépés", u"Esci", u"終了", u"나가기", u"Wyjdź",
     u"Выйти", u"退出", u"離開"},
    // Escape
    {u"Esc: odejít bez uložení", u"Esc: ohne Speichern beenden", u"Esc: quit without saving",
     u"Esc: salir sin guardar", u"Échap : quitter sans enregistrer", u"Esc: kilépés mentés nélkül",
     u"Esc: esci senza salvare", u"Esc:保存せずに終了", u"Esc: 저장하지 않고 종료", u"Esc: wyjdź bez zapisywania",
     u"Esc: выйти без сохранения", u"Esc:不保存并退出", u"Esc:不儲存並離開"},
    // Menu
    {u"Nabídka", u"Menü", u"Menu", u"Menú", u"Menu", u"Menü", u"Menu", u"メニュー", u"메뉴", u"Menu", u"Меню",
     u"菜单", u"選單"},
    // SaveQuit
    {u"Uložit a odejít", u"Speichern und beenden", u"Save and quit", u"Guardar y salir",
     u"Enregistrer et quitter", u"Mentés és kilépés", u"Salva ed esci", u"保存して終了", u"저장하고 종료",
     u"Zapisz i wyjdź", u"Сохранить и выйти", u"保存并退出", u"儲存並離開"},
    // Redo
    {u"Nastavit znovu", u"Neu einstellen", u"Set it again", u"Configurar de nuevo",
     u"Refaire le réglage", u"Beállítás újra", u"Ripeti la configurazione", u"もう一度設定", u"다시 설정",
     u"Ustaw od nowa", u"Настроить заново", u"重新设置", u"重新設定"},
    // QuitOnly
    {u"Odejít bez uložení", u"Ohne Speichern beenden", u"Quit without saving", u"Salir sin guardar",
     u"Quitter sans enregistrer", u"Kilépés mentés nélkül", u"Esci senza salvare", u"保存せずに終了",
     u"저장하지 않고 종료", u"Wyjdź bez zapisywania", u"Выйти без сохранения", u"不保存并退出", u"不儲存並離開"},
    // Resume
    {u"Pokračovat v jízdě", u"Weiterfahren", u"Back to the test drive", u"Seguir probando",
     u"Reprendre l'essai", u"Próba folytatása", u"Continua la prova", u"走行を続ける", u"계속 주행",
     u"Kontynuuj jazdę", u"Продолжить проверку", u"继续试驾", u"繼續試駕"},
    // GoOn
    {u"Pokračovat", u"Fortsetzen", u"Continue", u"Continuar", u"Continuer", u"Folytatás", u"Continua",
     u"続ける", u"계속하기", u"Kontynuuj", u"Продолжить", u"继续", u"繼續"},
    // RebindMenus
    {u"Změnit tlačítka v nabídkách", u"Menütasten ändern", u"Change the menu buttons",
     u"Cambiar botones de los menús", u"Modifier les touches des menus", u"Menügombok módosítása",
     u"Modifica pulsanti dei menu", u"メニューのボタンを変更", u"메뉴 키 변경", u"Zmień przyciski menu",
     u"Изменить кнопки меню", u"更改菜单按钮", u"變更選單按鍵"},
    // RebindRace
    {u"Změnit ovládání za jízdy", u"Fahrsteuerung ändern", u"Change the driving controls",
     u"Cambiar controles de conducción", u"Modifier les touches en course",
     u"Vezetés gombjainak módosítása", u"Modifica comandi di guida", u"走行の操作を変更", u"주행 조작 변경",
     u"Zmień sterowanie w jeździe", u"Изменить управление", u"更改驾驶操作", u"變更駕駛按鍵"},
    // Swapped
    {u"Vyměněno s: {0}", u"Getauscht mit: {0}", u"Swapped with: {0}", u"Cambiado con: {0}",
     u"Échangée avec : {0}", u"Felcserélve: {0}", u"Scambiato con: {0}", u"入れ替え:{0}", u"교체됨: {0}",
     u"Zamieniono z: {0}", u"Обмен с: {0}", u"已互换:{0}", u"已交換:{0}"},
    // Steering
    {u"Řízení", u"Lenkung", u"Steering", u"Dirección", u"Direction", u"Kormányzás", u"Sterzo", u"ハンドル",
     u"스티어링", u"Kierowanie", u"Руль", u"驾驶", u"方向控制"},
    // Accelerator
    {u"Plyn", u"Gas", u"Accelerator", u"Acelerador", u"Accélérateur", u"Gáz", u"Acceleratore", u"アクセル",
     u"액셀러레이터", u"Gaz", u"Газ", u"加速", u"加速"},
    // Brake
    {u"Brzda", u"Bremse", u"Brake", u"Freno", u"Frein", u"Fék", u"Freno", u"ブレーキ", u"브레이크", u"Hamulec",
     u"Тормоз", u"刹车", u"煞車"},
    // GearUp
    {u"Pádlo řazení +", u"Schaltwippe +", u"Paddle shifter +", u"Leva de cambio +",
     u"Palette de vitesse +", u"Váltófül +", u"Paletta del cambio +", u"パドルシフター +", u"패들 시프터 +",
     u"Łopatka zmiany biegów +", u"Подрулевой лепесток +", u"换档片 +", u"換檔片 +"},
    // GearDown
    {u"Pádlo řazení - (R)", u"Schaltwippe - (R)", u"Paddle shifter - (R)", u"Leva de cambio - (R)",
     u"Palette de vitesse - (R)", u"Váltófül - (R)", u"Paletta del cambio - (R)", u"パドルシフター - (R)",
     u"패들 시프터 - (R)", u"Łopatka zmiany biegów - (R)", u"Подрулевой лепесток - (R)", u"换档片 - (R)",
     u"換檔片 - (R)"},
    // Handbrake
    {u"Ruční brzda", u"Handbremse", u"Handbrake", u"Freno de mano", u"Frein à main", u"Kézifék",
     u"Freno a mano", u"ハンドブレーキ", u"핸드브레이크", u"Hamulec ręczny", u"Ручной тормоз", u"手刹", u"手煞車"},
    // Horn
    {u"Trik na motorce", u"Motorrad-Stunt", u"Bike stunt", u"Acrobacia en moto", u"Figure à moto",
     u"Motoros mutatvány", u"Acrobazia in moto", u"バイクのアクション", u"바이크 묘기", u"Trik na motocyklu",
     u"Трюк на мотоцикле", u"摩托车特技", u"摩托車特技"},
    // Camera
    {u"Kamera", u"Kamera", u"Camera", u"Cámara", u"Caméra", u"Kamera", u"Visuale", u"カメラ", u"카메라",
     u"Kamera", u"Камера", u"视角", u"視角"},
    // LookBehind
    {u"Pohled dozadu", u"Nach hinten sehen", u"Look behind", u"Mirar atrás", u"Regarder derrière",
     u"Hátranézés", u"Guarda dietro", u"後方視点", u"뒤쪽 보기", u"Widok do tyłu", u"Оглянуться", u"后视", u"向後看"},
    // Gauge
    {u"Tachometr z pohledu jezdce", u"Tacho im Cockpit", u"Cockpit tachometer",
     u"Cuentarrevoluciones interior", u"Tachymètre cockpit", u"Órák belső nézetben",
     u"Tachimetro visuale interna", u"コックピット タコメーター", u"운전석 속도계", u"Zegary w kokpicie",
     u"Приборы в кокпите", u"车手视角转速表", u"車內視角轉速表"},
    // CarNames
    {u"Jména nad vozidly", u"Namen über Fahrzeugen", u"Vehicle names", u"Nombres de vehículos",
     u"Noms des voitures", u"Jármű feletti nevek", u"Nomi sui veicoli", u"マシン上方の名前", u"드라이버 이름 표시",
     u"Nazwy nad pojazdami", u"Имена над машинами", u"车顶显示姓名", u"車頂顯示名稱"},
    // DPad
    {u"Směrový kříž", u"Steuerkreuz", u"D-pad", u"Cruceta", u"Croix directionnelle", u"Iránygombok",
     u"Croce direzionale", u"方向パッド", u"방향 패드", u"Pad kierunkowy", u"Крестовина", u"方向键", u"方向鍵"},
    // DPadUp
    {u"Směrový kříž nahoru", u"Steuerkreuz oben", u"D-pad up", u"Cruceta arriba", u"Croix, haut",
     u"Irány fel", u"Croce su", u"方向パッド 上", u"방향 패드 위", u"Pad kierunkowy w górę", u"Крестовина вверх",
     u"方向键上", u"方向鍵上"},
    // DPadDown
    {u"Směrový kříž dolů", u"Steuerkreuz unten", u"D-pad down", u"Cruceta abajo", u"Croix, bas",
     u"Irány le", u"Croce giù", u"方向パッド 下", u"방향 패드 아래", u"Pad kierunkowy w dół", u"Крестовина вниз",
     u"方向键下", u"方向鍵下"},
    // DPadLeft
    {u"Směrový kříž doleva", u"Steuerkreuz links", u"D-pad left", u"Cruceta izquierda",
     u"Croix, gauche", u"Irány balra", u"Croce sinistra", u"方向パッド ひだり", u"방향 패드 왼쪽",
     u"Pad kierunkowy w lewo", u"Крестовина влево", u"方向键左", u"方向鍵左"},
    // DPadRight
    {u"Směrový kříž doprava", u"Steuerkreuz rechts", u"D-pad right", u"Cruceta derecha",
     u"Croix, droite", u"Irány jobbra", u"Croce destra", u"方向パッド みぎ", u"방향 패드 오른쪽",
     u"Pad kierunkowy w prawo", u"Крестовина вправо", u"方向键右", u"方向鍵右"},
    // FourWays
    {u"4 směry", u"4 Richtungen", u"4 ways", u"4 direcciones", u"4 directions", u"4 irány",
     u"4 direzioni", u"4 方向", u"4방향", u"4 kierunki", u"4 стороны", u"4 个方向", u"4 個方向"},
    // Button
    {u"tlačítko {0}", u"Taste {0}", u"button {0}", u"botón {0}", u"touche {0}", u"{0}. gomb",
     u"pulsante {0}", u"ボタン {0}", u"키 {0}", u"przycisk {0}", u"кнопка {0}", u"按钮 {0}", u"按鍵 {0}"},
    // Axis
    {u"osa {0}", u"Achse {0}", u"axis {0}", u"eje {0}", u"axe {0}", u"{0}. tengely", u"asse {0}",
     u"アクシス {0}", u"축 {0}", u"oś {0}", u"ось {0}", u"轴 {0}", u"類比 {0}"},
    // Stick
    {u"joystick", u"Joystick", u"joystick", u"joystick", u"joystick", u"joystick", u"joystick",
     u"ジョイスティック", u"조이스틱", u"joystick", u"джойстик", u"摇杆", u"搖桿"},
    // Hat
    {u"kříž", u"Kreuz", u"D-pad", u"cruceta", u"croix directionnelle", u"iránygomb", u"croce", u"方向パッド",
     u"방향 패드", u"pad", u"крестовина", u"方向键", u"方向鍵"},
    // RightPaddle
    {u"pravé pádlo", u"rechte Wippe", u"right paddle", u"leva derecha", u"palette droite",
     u"jobb váltófül", u"paletta destra", u"パドル R", u"오른쪽 패들", u"prawa łopatka", u"правый лепесток",
     u"右换档片", u"右換檔片"},
    // LeftPaddle
    {u"levé pádlo", u"linke Wippe", u"left paddle", u"leva izquierda", u"palette gauche",
     u"bal váltófül", u"paletta sinistra", u"パドル L", u"왼쪽 패들", u"lewa łopatka", u"левый лепесток",
     u"左换档片", u"左換檔片"},
    // Cross
    {u"křížek", u"Kreuz", u"cross", u"cruz", u"croix", u"kereszt", u"croce", u"クロス", u"X", u"krzyżyk",
     u"крестик", u"叉", u"X"},
    // Circle
    {u"kolečko", u"Kreis", u"circle", u"círculo", u"rond", u"kör", u"cerchio", u"サークル", u"동그라미",
     u"kółko", u"кружок", u"圆圈", u"圓圈"},
    // Square
    {u"čtverec", u"Quadrat", u"square", u"cuadrado", u"carré", u"négyzet", u"quadrato", u"スクエア", u"네모",
     u"kwadrat", u"квадрат", u"方形", u"方形"},
    // Triangle
    {u"trojúhelník", u"Dreieck", u"triangle", u"triángulo", u"triangle", u"háromszög", u"triangolo",
     u"トライアングル", u"세모", u"trójkąt", u"треугольник", u"三角", u"三角"},
    // LeverBack
    {u"páka dozadu", u"Hebel zurück", u"lever back", u"palanca atrás", u"levier en arrière",
     u"kar hátra", u"leva indietro", u"レバー 後", u"레버 뒤로", u"dźwignia w tył", u"рычаг назад", u"变速杆向后",
     u"排檔桿向後"},
    // LeverForward
    {u"páka dopředu", u"Hebel vor", u"lever forward", u"palanca adelante", u"levier en avant",
     u"kar előre", u"leva avanti", u"レバー 前", u"레버 앞으로", u"dźwignia w przód", u"рычаг вперёд", u"变速杆向前",
     u"排檔桿向前"},
    // Effects
    {u"Efekty zpětné vazby", u"Force-Feedback-Effekte", u"Force feedback effects",
     u"Efectos del retorno de fuerza", u"Effets du retour de force", u"Erővisszacsatolás hatásai",
     u"Effetti del ritorno di forza", u"フォースフィードバック効果", u"포스 피드백 효과", u"Efekty siły zwrotnej",
     u"Эффекты силовой отдачи", u"方向盘力度效果", u"方向盤力度效果"},
    // SteeringWay
    {u"Řízení", u"Lenkung", u"Steering", u"Dirección", u"Direction", u"Kormányzás", u"Sterzata",
     u"ステアリング", u"조향", u"Skręcanie", u"Поворот колёс", u"转向方式", u"轉向方式"},
    // GamesOwn
    {u"Podle hry", u"Wie im Spiel", u"The game's", u"La del juego", u"Celle du jeu", u"A játéké",
     u"Quella del gioco", u"ゲーム標準", u"게임 기본", u"Jak w grze", u"Как в игре", u"游戏默认", u"遊戲預設"},
    // Linear
    {u"Lineární", u"Linear", u"Linear", u"Lineal", u"Linéaire", u"Lineáris", u"Lineare", u"リニア", u"선형",
     u"Liniowe", u"Линейный", u"线性", u"線性"},
    // Turn
    {u"Úhel volantu", u"Lenkradwinkel", u"Wheel rotation", u"Giro del volante", u"Angle du volant",
     u"Kormány elfordulása", u"Rotazione del volante", u"ハンドルの回転角", u"휠 회전 각도",
     u"Kąt obrotu kierownicy", u"Угол поворота руля", u"方向盘转角", u"方向盤轉角"},
    // AsTheWheel
    {u"Podle volantu", u"Wie am Lenkrad", u"As set on the wheel", u"El del volante",
     u"Réglage du volant", u"A kormány szerint", u"Quella del volante", u"ハンドルの設定", u"휠 설정대로",
     u"Jak w kierownicy", u"Как на руле", u"按方向盘设置", u"與方向盤相同"},
    // CarTurn
    {u"Úhel v autě", u"Winkel im Auto", u"Rotation in cars", u"Giro en coche", u"Angle en voiture",
     u"Elfordulás autóban", u"Rotazione in auto", u"車での回転角", u"자동차 회전 각도", u"Kąt w samochodzie",
     u"Угол в машине", u"汽车转角", u"汽車轉角"},
    // WholeWheel
    {u"Celý volant", u"Ganzes Lenkrad", u"Whole wheel", u"Todo el volante", u"Tout le volant",
     u"Teljes kormány", u"Tutto il volante", u"全体", u"전체 범위", u"Cały zakres", u"Весь ход руля", u"全部行程",
     u"全部行程"},
    // BikeTurn
    {u"Úhel na motorce", u"Winkel auf dem Motorrad", u"Rotation on bikes", u"Giro en moto",
     u"Angle à moto", u"Elfordulás motoron", u"Rotazione in moto", u"バイクでの回転角", u"바이크 회전 각도",
     u"Kąt na motocyklu", u"Угол на мотоцикле", u"摩托车转角", u"摩托車轉角"},
    // Shown
    {u"Volant na obrazovce jako váš", u"Lenkrad im Bild wie Ihres", u"On-screen wheel follows yours",
     u"Volante en pantalla como el tuyo", u"Volant à l'écran comme le vôtre",
     u"A képernyőn is a te kormányod", u"Volante a schermo come il tuo", u"画面のハンドルを連動", u"화면 속 휠 연동",
     u"Kierownica na ekranie jak Twoja", u"Руль на экране как ваш", u"屏幕方向盘同步", u"畫面方向盤同步"},
    // Yes
    {u"Ano", u"Ja", u"Yes", u"Sí", u"Oui", u"Igen", u"Sì", u"オン", u"예", u"Tak", u"Да", u"是", u"是"},
    // No
    {u"Ne", u"Nein", u"No", u"No", u"Non", u"Nem", u"No", u"オフ", u"아니요", u"Nie", u"Нет", u"否", u"否"},
    // HLever
    {u"Řadicí páka H", u"H-Schaltung", u"H-pattern shifter", u"Palanca en H", u"Levier en H",
     u"H-váltó", u"Cambio a H", u"Hパターンシフター", u"H패턴 시프터", u"Dźwignia zmiany biegów H",
     u"Рычаг с H-схемой", u"H型变速杆", u"H型排檔桿"},
    // Clutch
    {u"Spojka", u"Kupplung", u"Clutch", u"Embrague", u"Embrayage", u"Kuplung", u"Frizione", u"クラッチ",
     u"클러치", u"Sprzęgło", u"Сцепление", u"离合器", u"離合器"},
    // HandbrakeWay
    {u"Postupná ruční brzda", u"Stufenlose Handbremse", u"Progressive handbrake",
     u"Freno de mano progresivo", u"Frein à main progressif", u"Fokozatos kézifék",
     u"Freno a mano progressivo", u"アナログハンドブレーキ", u"아날로그 핸드브레이크", u"Progresywny hamulec ręczny",
     u"Плавный ручной тормоз", u"线性手刹", u"線性手煞車"},
    // LeverGear
    {u"Zařaďte rychlost {0}", u"Gang {0} einlegen", u"Shift the lever into {0}", u"Mete la marcha {0}",
     u"Engagez le rapport {0}", u"Kapcsolj ide: {0}", u"Inserisci la marcia {0}", u"レバーを{0}に入れてください",
     u"레버를 {0}단에 넣으세요", u"Wrzuć bieg {0}", u"Включите передачу {0}", u"请挂入{0}档", u"請排入{0}檔"},
    // LeverNeutral
    {u"Vyřaďte na neutrál", u"Hebel in den Leerlauf", u"Lever in neutral", u"Palanca en punto muerto",
     u"Levier au point mort", u"Kar üresbe", u"Leva in folle", u"レバーをニュートラルに", u"레버를 중립으로",
     u"Dźwignia na luz", u"Рычаг в нейтраль", u"变速杆置于空档", u"排檔桿排入空檔"},
    // ClutchPress
    {u"Sešlápněte na doraz a pusťte", u"Durchtreten und loslassen", u"Press fully, let go",
     u"Pisa a fondo y suelta", u"Enfoncez à fond puis relâchez", u"Nyomd le teljesen, majd engedd el",
     u"Premi a fondo e rilascia", u"いっぱいに押して離してください", u"끝까지 밟았다 놓으세요", u"Wciśnij do oporu i puść",
     u"Нажмите до упора и отпустите", u"踩到底后松开", u"踩到底後放開"},
    // OptionsLine
    {u"VOLANT", u"LENKRAD", u"STEERING WHEEL", u"VOLANTE", u"VOLANT", u"KORMÁNY", u"VOLANTE", u"ハンドル",
     u"휠", u"KIEROWNICA", u"РУЛЬ", u"方向盘", u"方向盤"},
    // OptionsHelp
    {u"Nastavte si volant na testovací trati", u"Lenkrad auf der Teststrecke einrichten",
     u"Set up your steering wheel on the test track", u"Configura el volante en el circuito de pruebas",
     u"Réglez votre volant sur le circuit d'essai", u"Állítsd be a kormányt a tesztpályán",
     u"Configura il volante sulla pista di prova", u"テストコースでハンドルを設定します", u"테스트 코스에서 휠을 설정합니다",
     u"Ustaw kierownicę na torze testowym", u"Настройте руль на тестовой трассе", u"在测试赛道上设置方向盘",
     u"在測試賽道上設定方向盤"},
    // Aligning
    {u"Tíha řízení", u"Lenkgewicht", u"Steering weight", u"Peso de la dirección",
     u"Poids de la direction", u"Kormány súlya", u"Peso dello sterzo", u"ステアリングの重さ", u"조향 무게",
     u"Ciężar kierownicy", u"Тяжесть руля", u"转向力度", u"轉向力度"},
    // Oversteer
    {u"Přetáčivost", u"Übersteuern", u"Oversteer", u"Sobreviraje", u"Survirage", u"Túlkormányzottság",
     u"Sovrasterzo", u"オーバーステア", u"오버스티어", u"Nadsterowność", u"Избыточная поворачиваемость", u"转向过度",
     u"轉向過度"},
    // Stop
    {u"Doraz", u"Endanschlag", u"Steering stop", u"Tope de giro", u"Butée", u"Ütköző", u"Fine corsa",
     u"ストッパー", u"회전 한계", u"Ogranicznik skrętu", u"Упор руля", u"转向限位", u"轉向限位"},
    // Scrub
    {u"Smyk pneumatik", u"Rutschende Reifen", u"Tyre slip", u"Neumáticos que deslizan",
     u"Pneus qui glissent", u"Csúszó gumik", u"Slittamento gomme", u"タイヤのスリップ", u"타이어 미끄러짐",
     u"Poślizg opon", u"Скольжение шин", u"轮胎打滑", u"輪胎滑動"},
    // Texture
    {u"Obrubníky a hrboly", u"Curbs und Unebenheiten", u"Kerbs and bumps", u"Pianos y baches",
     u"Vibreurs et bosses", u"Rázókövek és bukkanók", u"Cordoli e dossi", u"縁石とバンプ", u"연석과 요철",
     u"Tarki i wyboje", u"Поребрики и неровности", u"路沿与颠簸", u"路面不平"},
    // Impact
    {u"Nárazy", u"Stöße", u"Impacts", u"Golpes", u"Chocs", u"Ütközések", u"Urti", u"インパクト", u"충격",
     u"Uderzenia", u"Удары", u"撞击", u"撞擊"},
    // Damping
    {u"Tlumení", u"Dämpfung", u"Damping", u"Amortiguación", u"Amortissement", u"Csillapítás",
     u"Smorzamento", u"ダンピング", u"저항", u"Tłumienie", u"Демпфирование", u"阻尼", u"阻力"},
    // Spring
    {u"Středění v nízké rychlosti", u"Zentrierung bei wenig Tempo", u"Low-speed centring",
     u"Centrado a baja velocidad", u"Centrage à basse vitesse", u"Középre húzás lassan",
     u"Centraggio a bassa velocità", u"スロー時のセンタリング", u"저속 중앙 복귀", u"Centrowanie przy małej prędkości",
     u"Возврат на малой скорости", u"低速回中", u"慢速回中"},
    // Engine
    {u"Vysoké otáčky", u"Roter Drehzahlbereich", u"Redline", u"Zona roja", u"Zone rouge",
     u"Vörös tartomány", u"Zona rossa", u"レッドゾーン", u"레드존", u"Czerwone pole", u"Красная зона", u"红线区",
     u"紅線區"},
    // Limiter
    {u"Omezovač otáček", u"Drehzahlbegrenzer", u"Rev limiter", u"Limitador", u"Rupteur",
     u"Fordulatszám-korlátozó", u"Limitatore", u"レブリミッター", u"회전수 제한", u"Ogranicznik obrotów",
     u"Отсечка", u"断油", u"斷油"},
    // Shift
    {u"Řazení", u"Gangwechsel", u"Gear changes", u"Cambio de marcha", u"Passage de rapport",
     u"Sebességváltás", u"Cambio marcia", u"シフトチェンジ", u"변속", u"Zmiana biegu", u"Переключение передач",
     u"换档", u"換檔"},
    // Abs
    {u"ABS", u"ABS", u"ABS", u"ABS", u"ABS", u"ABS", u"ABS", u"ABS", u"ABS", u"ABS", u"ABS", u"ABS",
     u"ABS"},
};
}  // namespace pgr4::wheel_text
