// What the friends say in the game's 13 languages (pgr4_online_friends.h; 27/12/2026), with the game's own
// words where it has them. Every character is one the game's texts of that language use: its fonts have
// no other. ~~{A}~~ and the like draw a button.
#include "pgr4_online_friends_text.h"

namespace pgr4::friends {

// In the order of Text, then of the languages (pgr4_menu.cpp's Lang).
const char16_t* const kTexts[kTextCount][kLanguages] = {
    // Title: The window, and its entry in the online page
    {u"PŘÁTELÉ", u"FREUNDE", u"FRIENDS", u"AMIGOS", u"AMIS", u"BARÁTOK", u"AMICI", u"フレンド", u"친구",
     u"PRZYJACIELE", u"ДРУЗЬЯ", u"好友", u"好友"},
    // EntryHelp: Its help there
    {u"Přidejte si přátele, zjistěte, co hrají, a přidejte se k nim",
     u"Freunde hinzufügen, sehen, was sie spielen, und mitspielen",
     u"Add friends, see what they are playing and join them",
     u"Agrega amigos, mira a qué juegan y únete a ellos",
     u"Ajoutez des amis, voyez à quoi ils jouent et rejoignez-les",
     u"Vegyél fel barátokat, nézd meg, mit játszanak, és csatlakozz hozzájuk",
     u"Aggiungi amici, guarda a cosa giocano e unisciti a loro", u"フレンドを追加して、一緒にレースに参加します",
     u"친구를 추가하고 함께 레이스에 참가합니다", u"Dodawaj przyjaciół, sprawdzaj, w co grają, i dołączaj do nich",
     u"Добавляйте друзей, смотрите, во что они играют, и присоединяйтесь", u"添加好友，查看好友的状态并加入比赛",
     u"加入好友，查看好友的狀態並加入比賽"},
    // AsksMe: They asked to be friends
    {u"ŽÁDOST O PŘÁTELSTVÍ", u"ANFRAGE ERHALTEN", u"REQUEST RECEIVED", u"SOLICITUD RECIBIDA",
     u"DEMANDE REÇUE", u"BARÁTKÉRÉS", u"RICHIESTA RICEVUTA", u"フレンド登録のリクエスト", u"친구 요청 받음",
     u"OTRZYMANO PROŚBĘ", u"ЗАПРОС ПОЛУЧЕН", u"收到好友请求", u"收到好友邀請"},
    // Asked: This player asked
    {u"ŽÁDOST ODESLÁNA", u"ANFRAGE GESENDET", u"REQUEST SENT", u"SOLICITUD ENVIADA", u"DEMANDE ENVOYÉE",
     u"KÉRÉS ELKÜLDVE", u"RICHIESTA INVIATA", u"リクエストを送信しました", u"친구 요청 전송됨", u"WYSŁANO PROŚBĘ",
     u"ЗАПРОС ОТПРАВЛЕН", u"已发送请求", u"已送出邀請"},
    // Blocked
    {u"BLOKOVÁN", u"BLOCKIERT", u"BLOCKED", u"BLOQUEADO", u"BLOQUÉ", u"LETILTVA", u"BLOCCATO", u"ブロック中",
     u"차단됨", u"ZABLOKOWANY", u"ЗАБЛОКИРОВАН", u"已阻止", u"已封鎖"},
    // Away
    {u"OFFLINE", u"OFFLINE", u"OFFLINE", u"SIN CONEXIÓN", u"HORS LIGNE", u"NEM ELÉRHETŐ",
     u"NON IN LINEA", u"オフライン", u"오프라인", u"OFFLINE", u"НЕ В СЕТИ", u"离线", u"離線"},
    // InvitesParty
    {u"ZVE VÁS DO SKUPINY", u"LÄDT IN SEINE GRUPPE EIN", u"INVITES YOU TO A PARTY",
     u"TE INVITA A SU GRUPO", u"VOUS INVITE DANS SON GROUPE", u"MEGHÍV A CSAPATÁBA",
     u"TI INVITA NEL GRUPPO", u"パーティーに招待しています", u"파티에 초대함", u"ZAPRASZA DO DRUŻYNY",
     u"ПРИГЛАШАЕТ В КОМАНДУ", u"邀请您加入派对", u"邀請您加入隊伍"},
    // InvitesRace
    {u"ZVE VÁS DO ZÁVODU", u"LÄDT ZUM RENNEN EIN", u"INVITES YOU TO A RACE", u"TE INVITA A UNA CARRERA",
     u"VOUS INVITE À UNE COURSE", u"MEGHÍV EGY VERSENYRE", u"TI INVITA A UNA CORSA", u"レースに招待しています",
     u"레이스에 초대함", u"ZAPRASZA DO WYŚCIGU", u"ПРИГЛАШАЕТ НА ЗАЕЗД", u"邀请您参加比赛", u"邀請您參加比賽"},
    // Invited: By this player
    {u"POZVÁNÍ ODESLÁNO", u"EINLADUNG GESENDET", u"INVITATION SENT", u"INVITACIÓN ENVIADA",
     u"INVITATION ENVOYÉE", u"MEGHÍVÓ ELKÜLDVE", u"INVITO INVIATO", u"招待を送信しました", u"초대 전송됨",
     u"WYSŁANO ZAPROSZENIE", u"ПРИГЛАШЕНИЕ ОТПРАВЛЕНО", u"已发送邀请", u"已送出邀請"},
    // Doing0: In the menus
    {u"V NABÍDCE", u"IM MENÜ", u"IN THE MENUS", u"EN LOS MENÚS", u"DANS LES MENUS", u"A MENÜBEN",
     u"NEI MENU", u"メニュー", u"메뉴", u"W MENU", u"В МЕНЮ", u"主界面", u"選單中"},
    // Doing1: Arcade
    {u"ARKÁDA", u"ARCADE", u"ARCADE", u"MÁQUINA RECREATIVA", u"ARCADE", u"GYORSJÁTÉK", u"ARCADE",
     u"アーケード", u"아케이드", u"ARKADA", u"ARCADE", u"挑战赛", u"ARCADE"},
    // Doing2: Career
    {u"KARIÉRA GOTHAM", u"GOTHAM-KARRIERE", u"GOTHAM CAREER", u"CARRERA GOTHAM", u"CARRIÈRE GOTHAM",
     u"GOTHAM KARRIER", u"CARRIERA GOTHAM", u"Gotham キャリア", u"커리어 모드", u"KARIERA GOTHAM",
     u"КАРЬЕРА GOTHAM", u"街头职业赛", u"Gotham 職業賽"},
    // Doing3: Time attack
    {u"SOUBOJ S ČASEM", u"GEGEN DIE ZEIT", u"TIME ATTACK", u"ATAQUE POR TIEMPOS", u"CONTRE-LA-MONTRE",
     u"IDŐ ELLENI VERSENY", u"SFIDA AL CRONOMETRO", u"タイム アタック", u"타임 어택", u"WYŚCIG Z CZASEM",
     u"ЗАЕЗД НА ВРЕМЯ", u"计时赛", u"計時賽"},
    // Doing4: Ranked race: the game's own words for one (0x8E493CA7)
    {u"VÝBĚR PODLE ÚROVNĚ HRÁČE", u"RANGLISTEN-SPIEL", u"RANKED MATCH", u"PARTIDA IGUALADA",
     u"PARTIE AVEC CLASSEMENT", u"RANGSOROLT JÁTÉK", u"PARTITA CLASSIFICATA", u"ランク マッチ", u"랭킹 매치",
     u"GRA RANKINGOWA", u"РЕЙТИНГОВАЯ ГОНКА", u"等级匹配", u"等級配對"},
    // Doing5: Co-op arcade
    {u"ARKÁDA", u"ARCADE", u"COOP ARCADE", u"MÁQUINA RECREATIVA", u"ARCADE COOP", u"GYORSJÁTÉK",
     u"ARCADE", u"アーケード", u"아케이드", u"ARKADA", u"ARCADE", u"挑战赛", u"ARCADE"},
    // Doing6: A custom race (CREATE CUSTOM MATCH), on this PC or a local network, or FREE TIME alone
    {u"NESTANDARDNÍ HRA", u"BENUTZERDEFINIERTES SPIEL", u"CUSTOM MATCH", u"PARTIDA PERSONALIZADA",
     u"PARTIE PERSONNALISÉE", u"TESTRESZABOTT JÁTÉK", u"PARTITA PERSONALIZZATA", u"カスタム マッチ", u"조건 매치",
     u"GRA NIESTANDARDOWA", u"ПОЛЬЗ. ГОНКА", u"自定义比赛", u"自訂配對"},
    // Doing7: Party
    {u"VE SKUPINĚ", u"IN EINER GRUPPE", u"IN A PARTY", u"EN UN GRUPO", u"DANS UN GROUPE", u"CSAPATBAN",
     u"IN UN GRUPPO", u"パーティー中", u"파티 중", u"W DRUŻYNIE", u"В КОМАНДЕ", u"派对中", u"隊伍中"},
    // Doing8: Tournaments
    {u"TURNAJE", u"TURNIERE", u"TOURNAMENTS", u"TORNEOS", u"TOURNOIS", u"BAJNOKSÁG", u"TORNEI",
     u"トーナメント", u"토너먼트", u"TURNIEJE", u"ТУРНИРЫ", u"锦标赛", u"競賽"},
    // Doing9: Replays
    {u"ZÁZNAM", u"AUFZEICHNUNG", u"REPLAY", u"REPETICIÓN", u"REDIFFUSION", u"VISSZAJÁTSZÁS", u"REPLAY",
     u"リプレイ", u"리플레이", u"POWTÓRKA", u"ПОВТОР", u"回放", u"重播"},
    // Doing10: Photos
    {u"FOTOGRAFIE", u"FOTOS", u"PHOTOS", u"FOTOS", u"PHOTOS", u"FOTÓK", u"FOTO", u"スナップショット", u"사진",
     u"ZDJĘCIA", u"ФОТО", u"照片", u"照片"},
    // Doing11: Another game's name
    {u"GEOMETRY WARS", u"GEOMETRY WARS", u"GEOMETRY WARS", u"GEOMETRY WARS", u"GEOMETRY WARS",
     u"GEOMETRY WARS", u"GEOMETRY WARS", u"GEOMETRY WARS", u"GEOMETRY WARS", u"GEOMETRY WARS",
     u"GEOMETRY WARS", u"GEOMETRY WARS", u"GEOMETRY WARS"},
    // Doing12: World challenge: the game's own words (0x82A40C38)
    {u"SVĚTOVÁ VÝZVA", u"WELTCUP-MODUS", u"WORLD CHALLENGE MODE", u"MODO DE DESAFÍO MUNDIAL",
     u"MODE DÉFI MONDIAL", u"VILÁGVERSENYMÓD", u"MODALITÀ SFIDA MONDIALE", u"ワールド チャレンジ モード",
     u"월드 챌린지 모드", u"WYZWANIA ŚWIATOWE", u"РЕЖИМ МИРОВОЙ ГОНКИ", u"世界挑战赛模式", u"世界挑戰賽模式"},
    // BtAccept
    {u"~~{A}~~ PŘIJMOUT", u"~~{A}~~ ANNEHMEN", u"~~{A}~~ ACCEPT", u"~~{A}~~ ACEPTAR",
     u"~~{A}~~ ACCEPTER", u"~~{A}~~ ELFOGADÁS", u"~~{A}~~ ACCETTA", u"~~{A}~~ 認める", u"~~{A}~~ 수락",
     u"~~{A}~~ AKCEPTUJ", u"~~{A}~~ ПРИНЯТЬ", u"~~{A}~~ 接受", u"~~{A}~~ 接受"},
    // BtRefuse
    {u"~~{X}~~ ODMÍTNOUT", u"~~{X}~~ ABLEHNEN", u"~~{X}~~ REFUSE", u"~~{X}~~ RECHAZAR",
     u"~~{X}~~ REFUSER", u"~~{X}~~ ELUTASÍTÁS", u"~~{X}~~ RIFIUTA", u"~~{X}~~ 断る", u"~~{X}~~ 거절",
     u"~~{X}~~ ODRZUĆ", u"~~{X}~~ ОТКЛОНИТЬ", u"~~{X}~~ 拒绝", u"~~{X}~~ 不接受"},
    // BtInvite
    {u"~~{A}~~ POZVAT", u"~~{A}~~ EINLADEN", u"~~{A}~~ INVITE", u"~~{A}~~ INVITAR", u"~~{A}~~ INVITER",
     u"~~{A}~~ MEGHÍVÁS", u"~~{A}~~ INVITA", u"~~{A}~~ 招待", u"~~{A}~~ 초대", u"~~{A}~~ ZAPROŚ",
     u"~~{A}~~ ПРИГЛАСИТЬ", u"~~{A}~~ 邀请", u"~~{A}~~ 邀請"},
    // BtJoin
    {u"~~{A}~~ PŘIPOJIT SE", u"~~{A}~~ BEITRETEN", u"~~{A}~~ JOIN", u"~~{A}~~ UNIRSE",
     u"~~{A}~~ REJOINDRE", u"~~{A}~~ CSATLAKOZÁS", u"~~{A}~~ UNISCITI", u"~~{A}~~ 参加", u"~~{A}~~ 참가",
     u"~~{A}~~ DOŁĄCZ", u"~~{A}~~ ПРИСОЕДИНИТЬСЯ", u"~~{A}~~ 加入", u"~~{A}~~ 加入"},
    // BtRemove
    {u"~~{X}~~ ODEBRAT", u"~~{X}~~ ENTFERNEN", u"~~{X}~~ REMOVE", u"~~{X}~~ QUITAR", u"~~{X}~~ RETIRER",
     u"~~{X}~~ TÖRLÉS", u"~~{X}~~ RIMUOVI", u"~~{X}~~ 削除", u"~~{X}~~ 삭제", u"~~{X}~~ USUŃ",
     u"~~{X}~~ УДАЛИТЬ", u"~~{X}~~ 删除", u"~~{X}~~ 刪除"},
    // BtCancel: The request sent
    {u"~~{X}~~ ZRUŠIT", u"~~{X}~~ ZURÜCKZIEHEN", u"~~{X}~~ CANCEL", u"~~{X}~~ CANCELAR",
     u"~~{X}~~ ANNULER", u"~~{X}~~ VISSZAVONÁS", u"~~{X}~~ ANNULLA", u"~~{X}~~ キャンセル", u"~~{X}~~ 취소",
     u"~~{X}~~ ANULUJ", u"~~{X}~~ ОТМЕНИТЬ", u"~~{X}~~ 取消", u"~~{X}~~ 取消"},
    // BtUnblock
    {u"~~{X}~~ ODBLOKOVAT", u"~~{X}~~ FREIGEBEN", u"~~{X}~~ UNBLOCK", u"~~{X}~~ DESBLOQUEAR",
     u"~~{X}~~ DÉBLOQUER", u"~~{X}~~ FELOLDÁS", u"~~{X}~~ SBLOCCA", u"~~{X}~~ ブロックをやめる",
     u"~~{X}~~ 차단 해제", u"~~{X}~~ ODBLOKUJ", u"~~{X}~~ РАЗБЛОКИРОВАТЬ", u"~~{X}~~ 解除", u"~~{X}~~ 解除"},
    // BtBlock
    {u"~~{RB}~~ BLOKOVAT", u"~~{RB}~~ BLOCKIEREN", u"~~{RB}~~ BLOCK", u"~~{RB}~~ BLOQUEAR",
     u"~~{RB}~~ BLOQUER", u"~~{RB}~~ LETILTÁS", u"~~{RB}~~ BLOCCA", u"~~{RB}~~ ブロック", u"~~{RB}~~ 차단",
     u"~~{RB}~~ ZABLOKUJ", u"~~{RB}~~ ЗАБЛОКИРОВАТЬ", u"~~{RB}~~ 阻止", u"~~{RB}~~ 封鎖"},
    // BtAdd
    {u"~~{Y}~~ PŘIDAT", u"~~{Y}~~ HINZUFÜGEN", u"~~{Y}~~ ADD", u"~~{Y}~~ AGREGAR", u"~~{Y}~~ AJOUTER",
     u"~~{Y}~~ HOZZÁADÁS", u"~~{Y}~~ AGGIUNGI", u"~~{Y}~~ 追加", u"~~{Y}~~ 추가", u"~~{Y}~~ DODAJ",
     u"~~{Y}~~ ДОБАВИТЬ", u"~~{Y}~~ 添加", u"~~{Y}~~ 新增"},
    // BtBack
    {u"~~{B}~~ ZPĚT", u"~~{B}~~ ZURÜCK", u"~~{B}~~ BACK", u"~~{B}~~ ATRÁS", u"~~{B}~~ RETOUR",
     u"~~{B}~~ VISSZA", u"~~{B}~~ INDIETRO", u"~~{B}~~ 戻る", u"~~{B}~~ 뒤로", u"~~{B}~~ WRÓĆ",
     u"~~{B}~~ НАЗАД", u"~~{B}~~ 返回", u"~~{B}~~ 返回"},
    // BtYes
    {u"~~{A}~~ ANO", u"~~{A}~~ JA", u"~~{A}~~ YES", u"~~{A}~~ SÍ", u"~~{A}~~ OUI", u"~~{A}~~ IGEN",
     u"~~{A}~~ SÌ", u"~~{A}~~ はい", u"~~{A}~~ 예", u"~~{A}~~ TAK", u"~~{A}~~ ДА", u"~~{A}~~ 是",
     u"~~{A}~~ 是"},
    // BtNo
    {u"~~{B}~~ NE", u"~~{B}~~ NEIN", u"~~{B}~~ NO", u"~~{B}~~ NO", u"~~{B}~~ NON", u"~~{B}~~ NEM",
     u"~~{B}~~ NO", u"~~{B}~~ いいえ", u"~~{B}~~ 아니요", u"~~{B}~~ NIE", u"~~{B}~~ НЕТ", u"~~{B}~~ 否",
     u"~~{B}~~ 否"},
    // BtLetter: A letter of the nickname
    {u"~~{A}~~ VYBRAT", u"~~{A}~~ WÄHLEN", u"~~{A}~~ SELECT", u"~~{A}~~ SELECCIONAR",
     u"~~{A}~~ CHOISIR", u"~~{A}~~ KIVÁLASZTÁS", u"~~{A}~~ SELEZIONA", u"~~{A}~~ 選択", u"~~{A}~~ 선택",
     u"~~{A}~~ WYBIERZ", u"~~{A}~~ ВЫБРАТЬ", u"~~{A}~~ 选择", u"~~{A}~~ 選擇"},
    // BtErase
    {u"~~{X}~~ SMAZAT", u"~~{X}~~ LÖSCHEN", u"~~{X}~~ ERASE", u"~~{X}~~ BORRAR", u"~~{X}~~ EFFACER",
     u"~~{X}~~ TÖRLÉS", u"~~{X}~~ CANCELLA", u"~~{X}~~ 削除", u"~~{X}~~ 삭제", u"~~{X}~~ USUŃ",
     u"~~{X}~~ УДАЛИТЬ", u"~~{X}~~ 删除", u"~~{X}~~ 刪除"},
    // BtSend: The request, on Start
    {u"~~{S}~~ ODESLAT ŽÁDOST", u"~~{S}~~ ANFRAGE SENDEN", u"~~{S}~~ SEND REQUEST",
     u"~~{S}~~ ENVIAR SOLICITUD", u"~~{S}~~ ENVOYER LA DEMANDE", u"~~{S}~~ KÉRÉS KÜLDÉSE",
     u"~~{S}~~ INVIA RICHIESTA", u"~~{S}~~ 送信", u"~~{S}~~ 보내기", u"~~{S}~~ WYŚLIJ PROŚBĘ",
     u"~~{S}~~ ОТПРАВИТЬ ЗАПРОС", u"~~{S}~~ 发送", u"~~{S}~~ 送出"},
    // Empty: No friend yet
    {u"Zatím nemáte žádné přátele. Přidejte je pomocí ~~{Y}~~.",
     u"Sie haben noch keine Freunde. Mit ~~{Y}~~ fügen Sie welche hinzu.",
     u"You have no friends yet. Press ~~{Y}~~ to add one.",
     u"Todavía no tienes amigos. Pulsa ~~{Y}~~ para agregar uno.",
     u"Vous n'avez pas encore d'amis. Appuyez sur ~~{Y}~~ pour en ajouter.",
     u"Még nincsenek barátaid. Az ~~{Y}~~ gombbal vehetsz fel.",
     u"Non hai ancora amici. Premi ~~{Y}~~ per aggiungerne uno.", u"フレンドがいません。~~{Y}~~ で追加します。",
     u"친구가 없습니다. ~~{Y}~~ 단추로 추가하십시오.", u"Nie masz jeszcze przyjaciół. Naciśnij ~~{Y}~~, aby dodać.",
     u"У вас пока нет друзей. Нажмите ~~{Y}~~, чтобы добавить.", u"还没有好友。按 ~~{Y}~~ 添加。",
     u"還沒有好友。按 ~~{Y}~~ 新增。"},
    // Opening
    {u"Připojování k seznamu přátel...", u"Freundesliste wird geladen...",
     u"Loading the friends list...", u"Cargando la lista de amigos...",
     u"Chargement de la liste d'amis...", u"A barátlista betöltése...",
     u"Caricamento della lista amici...", u"フレンド リストを読み込んでいます...", u"친구 목록을 불러오는 중입니다...",
     u"Wczytywanie listy przyjaciół...", u"Загрузка списка друзей...", u"正在加载好友列表...", u"正在載入好友名單..."},
    // Unreachable: Asked again by itself
    {u"Seznam přátel není dostupný. Probíhá další pokus...",
     u"Die Freundesliste ist nicht erreichbar. Neuer Versuch...",
     u"The friends list cannot be reached. Trying again...",
     u"No se puede acceder a la lista de amigos. Intentando de nuevo...",
     u"La liste d'amis est injoignable. Nouvel essai en cours...",
     u"A barátlista nem érhető el. Újabb kísérlet...",
     u"La lista amici non è raggiungibile. Nuovo tentativo...", u"フレンド リストに接続できません。もう一度試しています...",
     u"친구 목록에 연결할 수 없습니다. 다시 시도 중입니다...", u"Lista przyjaciół jest niedostępna. Ponawianie próby...",
     u"Список друзей недоступен. Повторная попытка...", u"无法连接好友列表。正在重试...", u"無法連接好友名單。正在重試..."},
    // Refused: By the server: not open yet
    {u"Služba přátel je momentálně nedostupná.", u"Der Freundesdienst ist derzeit nicht verfügbar.",
     u"The friends service is currently unavailable.",
     u"El servicio de amigos no está disponible en este momento.",
     u"Le service des amis est indisponible pour le moment.",
     u"A barátok szolgáltatás jelenleg nem érhető el.",
     u"Il servizio amici non è al momento disponibile.", u"フレンド サービスは現在利用できません。",
     u"현재 친구 서비스를 이용할 수 없습니다.", u"Usługa przyjaciół jest obecnie niedostępna.",
     u"Служба друзей сейчас недоступна.", u"好友服务目前不可用。", u"目前無法使用好友名單。"},
    // SentTo
    {u"Žádost odeslána: %1.", u"Anfrage an %1 gesendet.", u"Request sent to %1.",
     u"Solicitud enviada a %1.", u"Demande envoyée à %1.", u"Kérés elküldve: %1.",
     u"Richiesta inviata a %1.", u"%1 にリクエストを送りました。", u"%1 님에게 친구 요청을 보냈습니다.",
     u"Wysłano prośbę do: %1.", u"Запрос отправлен: %1.", u"已向 %1 发送请求。", u"已向 %1 發出邀請。"},
    // NowFriends: Also a notice
    {u"Nový přítel: %1.", u"%1 ist jetzt Ihr Freund.", u"%1 is now your friend.", u"%1 ya es tu amigo.",
     u"%1 fait maintenant partie de vos amis.", u"Új barátod: %1.", u"%1 è ora tuo amico.",
     u"%1 がフレンドになりました。", u"%1 님과 친구가 되었습니다.", u"Nowy przyjaciel: %1.", u"Новый друг: %1.",
     u"%1 已成为您的好友。", u"%1 已成為您的好友。"},
    // Nobody
    {u"Žádný hráč nemá tuto přezdívku.", u"Kein Spieler hat diesen Namen.",
     u"No player has this nickname.", u"Ningún jugador tiene ese nombre.",
     u"Aucun joueur ne porte ce pseudo.", u"Nincs ilyen nevű játékos.",
     u"Nessun giocatore ha questo nome.", u"この名前のプレイヤーはいません。", u"이 이름의 플레이어가 없습니다.",
     u"Żaden gracz nie ma takiej nazwy.", u"Игрока с таким именем нет.", u"没有使用此名称的玩家。",
     u"沒有使用此名稱的玩家。"},
    // Yourself
    {u"To je vaše vlastní přezdívka.", u"Das ist Ihr eigener Name.", u"This is your own nickname.",
     u"Ese es tu propio nombre.", u"C'est votre propre pseudo.", u"Ez a saját neved.",
     u"Questo è il tuo nome.", u"これはあなたの名前です。", u"자신의 이름입니다.", u"To jest twoja nazwa.",
     u"Это ваше собственное имя.", u"这是您自己的名称。", u"這是您自己的名稱。"},
    // Already
    {u"%1 už je mezi vašimi přáteli.", u"%1 ist bereits Ihr Freund.", u"%1 is already your friend.",
     u"%1 ya es tu amigo.", u"%1 fait déjà partie de vos amis.", u"%1 már a barátod.",
     u"%1 è già tuo amico.", u"%1 はすでにフレンドです。", u"%1 님은 이미 친구입니다.",
     u"%1 już jest na liście przyjaciół.", u"%1 уже в списке друзей.", u"%1 已是您的好友。", u"%1 已是您的好友。"},
    // AlreadyAsked
    {u"Žádost už byla odeslána: %1.", u"Sie haben %1 bereits eine Anfrage gesendet.",
     u"You have already sent a request to %1.", u"Ya enviaste una solicitud a %1.",
     u"Vous avez déjà envoyé une demande à %1.", u"Már küldtél kérést: %1.",
     u"Hai già inviato una richiesta a %1.", u"%1 にはすでにリクエストを送っています。", u"%1 님에게 이미 요청을 보냈습니다.",
     u"Prośba do %1 została już wysłana.", u"Запрос уже отправлен: %1.", u"您已向 %1 发送过请求。",
     u"您已向 %1 發出過邀請。"},
    // BlockedByMe
    {u"Hráče %1 blokujete.", u"Sie haben %1 blockiert.", u"You have blocked %1.",
     u"Has bloqueado a %1.", u"Vous avez bloqué %1.", u"Letiltottad: %1.", u"Hai bloccato %1.",
     u"%1 をブロックしています。", u"%1 님을 차단했습니다.", u"Gracz %1 jest zablokowany.", u"Вы заблокировали игрока %1.",
     u"您已阻止 %1。", u"%1 在您的黑名單中。"},
    // CannotAdd: Why is not said
    {u"Hráče %1 nelze přidat.", u"%1 kann nicht hinzugefügt werden.", u"%1 cannot be added.",
     u"No se puede agregar a %1.", u"%1 ne peut pas être ajouté.", u"Nem adható hozzá: %1.",
     u"Impossibile aggiungere %1.", u"%1 を追加できません。", u"%1 님을 추가할 수 없습니다.",
     u"Nie można dodać gracza %1.", u"Не удалось добавить игрока %1.", u"无法添加 %1。", u"無法新增 %1。"},
    // Full
    {u"Váš seznam přátel je plný.", u"Ihre Freundesliste ist voll.", u"Your friends list is full.",
     u"Tu lista de amigos está llena.", u"Votre liste d'amis est pleine.", u"A barátlistád megtelt.",
     u"La lista amici è piena.", u"フレンド リストがいっぱいです。", u"친구 목록에 자리가 없습니다.", u"Lista przyjaciół jest pełna.",
     u"Список друзей заполнен.", u"好友数量已达上限。", u"好友數量已達上限。"},
    // NoAnswer
    {u"Žádná odpověď. Zkuste to znovu.", u"Keine Antwort. Versuchen Sie es erneut.",
     u"No answer. Please try again.", u"Sin respuesta. Inténtalo de nuevo.",
     u"Pas de réponse. Réessayez.", u"Nincs válasz. Próbáld újra.", u"Nessuna risposta. Riprova.",
     u"回答がありません。もう一度試してください。", u"연결할 수 없습니다. 다시 시도하십시오.", u"Brak odpowiedzi. Spróbuj ponownie.",
     u"Нет ответа. Попробуйте еще раз.", u"没有响应。请重试。", u"沒有回覆。請重試。"},
    // CannotInvite
    {u"Hráče %1 teď nelze pozvat.", u"%1 kann im Moment nicht eingeladen werden.",
     u"%1 cannot be invited right now.", u"No se puede invitar a %1 en este momento.",
     u"%1 ne peut pas être invité pour le moment.", u"Most nem hívható meg: %1.",
     u"Impossibile invitare %1 in questo momento.", u"現在 %1 を招待できません。", u"지금은 %1 님을 초대할 수 없습니다.",
     u"Nie można teraz zaprosić gracza %1.", u"Сейчас нельзя пригласить игрока %1.", u"现在无法邀请 %1。",
     u"現在無法邀請 %1。"},
    // NoRoom: Nothing to invite into
    {u"Nejprve vytvořte skupinu nebo závod.", u"Erstellen Sie zuerst eine Gruppe oder ein Rennen.",
     u"Create a party or a race first.", u"Primero crea un grupo o una carrera.",
     u"Créez d'abord un groupe ou une course.", u"Előbb hozz létre csapatot vagy versenyt.",
     u"Crea prima un gruppo o una corsa.", u"先にパーティーまたはレースを作成してください。", u"먼저 파티나 레이스를 만드십시오.",
     u"Najpierw stwórz drużynę lub wyścig.", u"Сначала создайте команду или заезд.", u"请先创建派对或比赛。",
     u"請先建立隊伍或比賽。"},
    // Gone: The friend's party or race is over
    {u"Tato hra už neexistuje.", u"Dieses Spiel existiert nicht mehr.", u"This game no longer exists.",
     u"Esta partida ya no existe.", u"Cette partie n'existe plus.", u"Ez a játék már nem létezik.",
     u"Questa partita non esiste più.", u"このゲームはもう存在しません。", u"이 게임은 더 이상 존재하지 않습니다.",
     u"Ta gra już nie istnieje.", u"Этой игры больше нет.", u"该游戏已不存在。", u"該遊戲已不存在。"},
    // Same: Already in it
    {u"V této hře už jste.", u"Sie sind bereits in diesem Spiel.", u"You are already in this game.",
     u"Ya estás en esta partida.", u"Vous êtes déjà dans cette partie.", u"Már ebben a játékban vagy.",
     u"Sei già in questa partita.", u"すでにこのゲームに参加しています。", u"이미 이 게임에 참가하고 있습니다.",
     u"Jesteś już w tej grze.", u"Вы уже в этой игре.", u"您已在此游戏中。", u"您已在此遊戲中。"},
    // AskJoinRace: The question before a friend is joined
    {u"Připojit se do hry hráče %1?", u"Dem Spiel von %1 beitreten?", u"Join %1's game?",
     u"¿Unirte a la partida de %1?", u"Rejoindre la partie de %1 ?", u"Csatlakozol a játékához: %1?",
     u"Unirsi alla partita di %1?", u"%1 のゲームに参加しますか?", u"%1 님의 게임에 참가하시겠습니까?",
     u"Dołączyć do gry gracza %1?", u"Присоединиться к игре игрока %1?", u"要加入 %1 的游戏吗?",
     u"要加入 %1 的遊戲嗎？"},
    // AskJoinParty
    {u"Připojit se do skupiny hráče %1?", u"Der Gruppe von %1 beitreten?", u"Join %1's party?",
     u"¿Unirte al grupo de %1?", u"Rejoindre le groupe de %1 ?", u"Csatlakozol a csapatához: %1?",
     u"Unirsi al gruppo di %1?", u"%1 のパーティーに参加しますか?", u"%1 님의 파티에 참가하시겠습니까?",
     u"Dołączyć do drużyny gracza %1?", u"Присоединиться к команде игрока %1?", u"要加入 %1 的派对吗?",
     u"要加入 %1 的隊伍嗎？"},
    // NoPlace: The game's own IDS_NETWORK_JOIN_FAILED_NO_SLOTS
    {u"K připojení ke hře není dostatek volných míst pro hráče.",
     u"Nicht genügend offene Spielerplätze, um diesem Spiel beizutreten.",
     u"Not enough open player slots to join this game.",
     u"No hay suficientes espacios de jugador abiertos para unirse a esta partida.",
     u"Nombre de créneaux insuffisant pour rejoindre cette partie.",
     u"Nincs elég szabad játékoshely a játékhoz való csatlakozáshoz.",
     u"Slot giocatore insufficienti per partecipare alla partita.", u"空きスロットがないため、このゲームに参加できません",
     u"사용 가능한 플레이어 슬롯이 부족하여 이 게임에 참가할 수 없습니다.", u"Brak otwartych miejsc dla graczy by dołączyć do gry.",
     u"Недостаточно открытых мест игроков для соединения с игрой.", u"公共玩家空位不足，无法加入此游戏。",
     u"空位不夠，無法加入遊戲。"},
    // AskRemove
    {u"Odebrat hráče %1 z přátel?", u"%1 aus Ihren Freunden entfernen?",
     u"Remove %1 from your friends?", u"¿Quitar a %1 de tus amigos?", u"Retirer %1 de vos amis ?",
     u"Törlöd a barátaid közül: %1?", u"Rimuovere %1 dagli amici?", u"%1 をフレンドから削除しますか?",
     u"%1 님을 친구에서 삭제하시겠습니까?", u"Usunąć gracza %1 z listy przyjaciół?", u"Удалить игрока %1 из друзей?",
     u"要从好友中删除 %1 吗?", u"要從好友中刪除 %1 嗎？"},
    // AskBlock
    {u"Zablokovat hráče %1? Už vám nebude moci poslat žádost ani pozvání.",
     u"%1 blockieren? Anfragen und Einladungen sind dann nicht mehr möglich.",
     u"Block %1? They will no longer be able to send you requests or invitations.",
     u"¿Bloquear a %1? Ya no podrá enviarte solicitudes ni invitaciones.",
     u"Bloquer %1 ? Ce joueur ne pourra plus vous envoyer de demande ni d'invitation.",
     u"Letiltod: %1? Nem küldhet többé kérést vagy meghívót.",
     u"Bloccare %1? Non potrà più inviarti richieste o inviti.", u"%1 をブロックしますか? リクエストや招待を受け取れなくなります。",
     u"%1 님을 차단하시겠습니까? 더 이상 요청이나 초대를 보낼 수 없습니다.",
     u"Zablokować gracza %1? Nie będzie mógł wysyłać próśb ani zaproszeń.",
     u"Заблокировать игрока %1? Он не сможет отправлять вам запросы и приглашения.",
     u"要阻止 %1 吗? 您将不再收到其请求和邀请。", u"要封鎖 %1 嗎？您將不再收到其邀請。"},
    // EnterName: Above the letters
    {u"Přezdívka hráče:", u"Name des Spielers:", u"Nickname of the player:", u"Nombre del jugador:",
     u"Pseudo du joueur :", u"A játékos neve:", u"Nome del giocatore:", u"プレイヤーの名前:", u"플레이어 이름:",
     u"Nazwa gracza:", u"Имя игрока:", u"玩家名称：", u"玩家名稱："},
    // NoticeRequest
    {u"%1 chce být vaším přítelem", u"%1 möchte Ihr Freund sein", u"%1 wants to be your friend",
     u"%1 quiere ser tu amigo", u"%1 vous demande en ami", u"%1 a barátod szeretne lenni",
     u"%1 vuole essere tuo amico", u"%1 からフレンド リクエストがあります", u"%1 님이 친구 요청을 보냈습니다",
     u"%1 chce dodać cię do przyjaciół", u"%1 хочет добавить вас в друзья", u"%1 想加您为好友", u"%1 想加您為好友"},
    // NoticeRequests: %1: how many
    {u"Žádosti o přátelství: %1", u"Freundesanfragen: %1", u"Friend requests waiting: %1",
     u"Solicitudes de amistad: %1", u"Demandes d'amis en attente : %1", u"Barátkérések: %1",
     u"Richieste di amicizia: %1", u"フレンド リクエスト: %1", u"친구 요청: %1",
     u"Prośby o dodanie do przyjaciół: %1", u"Запросов в друзья: %1", u"好友请求：%1", u"好友邀請：%1"},
    // NoticeWhere: Where to answer a request
    {u"HRÁT ONLINE > PŘÁTELÉ", u"ONLINE SPIELEN > FREUNDE", u"PLAY ONLINE > FRIENDS",
     u"JUGAR EN LÍNEA > AMIGOS", u"JOUER EN LIGNE > AMIS", u"ONLINE JÁTÉK > BARÁTOK",
     u"GIOCA IN LINEA > AMICI", u"オンラインでプレイ > フレンド", u"온라인 플레이 > 친구", u"GRA ONLINE > PRZYJACIELE",
     u"ИГРАТЬ ПО СЕТИ > ДРУЗЬЯ", u"在线游戏 > 好友", u"線上遊戲 > 好友"},
    // NoticeParty
    {u"%1 vás zve do skupiny", u"%1 lädt Sie in eine Gruppe ein", u"%1 invites you to a party",
     u"%1 te invita a su grupo", u"%1 vous invite dans son groupe", u"%1 meghív a csapatába",
     u"%1 ti invita nel suo gruppo", u"%1 がパーティーに招待しています", u"%1 님이 파티에 초대했습니다",
     u"%1 zaprasza cię do drużyny", u"%1 приглашает вас в команду", u"%1 邀请您加入派对", u"%1 邀請您加入隊伍"},
    // NoticeRace
    {u"%1 vás zve do závodu", u"%1 lädt Sie zu einem Rennen ein", u"%1 invites you to a race",
     u"%1 te invita a una carrera", u"%1 vous invite à une course", u"%1 meghív egy versenyre",
     u"%1 ti invita a una corsa", u"%1 がレースに招待しています", u"%1 님이 레이스에 초대했습니다",
     u"%1 zaprasza cię do wyścigu", u"%1 приглашает вас на заезд", u"%1 邀请您参加比赛", u"%1 邀請您參加比賽"},
    // NoticeHold: The controller's own Back button, where the sentence names it (Tazz: after the verb)
    {u"Přijmete podržením ~~{BK}~~", u"~~{BK}~~ gedrückt halten, um anzunehmen",
     u"Hold ~~{BK}~~ to accept", u"Mantén pulsado ~~{BK}~~ para aceptar",
     u"Maintenir ~~{BK}~~ pour accepter", u"Tartsd nyomva a ~~{BK}~~ gombot az elfogadáshoz",
     u"Tieni premuto ~~{BK}~~ per accettare", u"~~{BK}~~ を長押しで決定", u"~~{BK}~~ 단추를 길게 누르면 수락합니다",
     u"Przytrzymaj ~~{BK}~~, aby zaakceptować", u"Удерживайте ~~{BK}~~, чтобы принять",
     u"按住 ~~{BK}~~ 接受", u"長按 ~~{BK}~~ 接受"},
    // Leave: The question before a race is left; its title is the game's IDS_ARE_YOU_SURE
    {u"Opustit závod a připojit se k hráči %1?", u"Das Rennen verlassen und %1 beitreten?",
     u"Leave the race and join %1?", u"¿Abandonar la carrera y unirte a %1?",
     u"Quitter la course et rejoindre %1 ?", u"Kilépsz a versenyből, és csatlakozol hozzá: %1?",
     u"Lasciare la corsa e unirsi a %1?", u"レースをやめて %1 に参加しますか?", u"레이스를 나가고 %1 님에게 참가하시겠습니까?",
     u"Opuścić wyścig i dołączyć do gracza %1?", u"Покинуть заезд и присоединиться к игроку %1?",
     u"要离开比赛并加入 %1 吗?", u"要離開比賽並加入 %1 嗎？"},
    // NotFriend: The card of a player; their nickname is its title
    {u"Tento hráč není mezi vašimi přáteli.", u"Gehört nicht zu Ihren Freunden.",
     u"Not one of your friends.", u"No está entre tus amigos.", u"Ne fait pas partie de vos amis.",
     u"Nem szerepel a barátaid között.", u"Non è tra i tuoi amici.", u"フレンドではありません。", u"친구가 아님",
     u"Nie należy do twoich przyjaciół.", u"Не входит в число ваших друзей.", u"不是您的好友。", u"不是您的好友。"},
    // IsFriend
    {u"Tento hráč patří mezi vaše přátele.", u"Gehört zu Ihren Freunden.", u"One of your friends.",
     u"Está entre tus amigos.", u"Fait partie de vos amis.", u"A barátaid között szerepel.",
     u"È tra i tuoi amici.", u"フレンドです。", u"친구입니다.", u"Należy do twoich przyjaciół.",
     u"Входит в число ваших друзей.", u"是您的好友。", u"是您的好友。"},
    // BtAddFriend: On the card
    {u"~~{A}~~ PŘIDAT DO PŘÁTEL", u"~~{A}~~ ALS FREUND HINZUFÜGEN", u"~~{A}~~ ADD AS A FRIEND",
     u"~~{A}~~ AGREGAR COMO AMIGO", u"~~{A}~~ AJOUTER EN AMI", u"~~{A}~~ FELVÉTEL BARÁTNAK",
     u"~~{A}~~ AGGIUNGI AGLI AMICI", u"~~{A}~~ フレンドに追加", u"~~{A}~~ 친구 추가",
     u"~~{A}~~ DODAJ DO PRZYJACIÓŁ", u"~~{A}~~ ДОБАВИТЬ В ДРУЗЬЯ", u"~~{A}~~ 加为好友", u"~~{A}~~ 加為好友"},
    // NoneToInvite: In a lobby's window, which only invites
    {u"Žádný připojený přítel k pozvání.", u"Kein Freund online, den Sie einladen können.",
     u"No friend online to invite.", u"No hay amigos conectados para invitar.",
     u"Aucun ami connecté à inviter.", u"Nincs meghívható barát online.",
     u"Nessun amico connesso da invitare.", u"招待できるオンラインのフレンドはいません。", u"초대할 온라인 친구가 없습니다.",
     u"Brak przyjaciół online do zaproszenia.", u"Нет друзей в сети для приглашения.", u"没有可邀请的在线好友。",
     u"沒有可邀請的線上好友。"},
    // SentOut: By the party's leader: the game's IDS_BEEN_KICKED, of the party
    {u"Byli jste odebráni ze skupiny.", u"Sie wurden aus der Gruppe entfernt.",
     u"You have been removed from the party.", u"Te han quitado del grupo.",
     u"Vous avez été exclu du groupe.", u"Eltávolítottak a csapatból.",
     u"Sei stato eliminato dal gruppo.", u"あなたはパーティーから外されました", u"파티에서 추방되었습니다.",
     u"Usunięto Cię z drużyny.", u"Вы были удалены из команды.", u"您已经被从派对中移除。", u"您已經從隊伍中移除。"},
    // BtSendOut: On the card, for the party's leader: the game's own IDS_REMOVE_PLAYER
    {u"~~{RB}~~ ODEBRAT HRÁČE", u"~~{RB}~~ SPIELER ENTFERNEN", u"~~{RB}~~ REMOVE PLAYER",
     u"~~{RB}~~ QUITAR JUGADOR", u"~~{RB}~~ EXCLURE JOUEUR", u"~~{RB}~~ JÁTÉKOS ELTÁVOLÍTÁSA",
     u"~~{RB}~~ ELIMINA GIOCATORE", u"~~{RB}~~ プレイヤーを外す", u"~~{RB}~~ 플레이어 추방", u"~~{RB}~~ USUŃ GRACZA",
     u"~~{RB}~~ УДАЛИТЬ ИГРОКА", u"~~{RB}~~ 删除玩家", u"~~{RB}~~ 移除玩家"},
    // SendOutTitle: The question then: the game's own IDS_REMOVE_PLAYER_HDR
    {u"ODEBRAT HRÁČE", u"SPIELER ENTFERNEN", u"REMOVE PLAYER", u"QUITAR JUGADOR", u"EXCLURE JOUEUR",
     u"JÁTÉKOS ELTÁVOLÍTÁSA", u"ELIMINA GIOCATORE", u"プレイヤーを外す", u"플레이어 추방", u"USUŃ GRACZA",
     u"УДАЛИТЬ ИГРОКА", u"删除玩家", u"移除玩家"},
    // AskSendOut: And IDS_REMOVE_PLAYER_BODY, without its buttons: they are on the lines below, as everywhere here
    {u"Opravdu chcete odebrat tohoto hráče ze hry?",
     u"Sind Sie sicher, dass Sie diesen Spieler aus der Sitzung werfen möchten?",
     u"Are you sure you wish to remove this player from the session ?",
     u"¿Seguro que quieres quitar este jugador de la sesión?",
     u"Voulez-vous vraiment exclure ce joueur de la session ?",
     u"Biztos vagy benne, hogy el akarod távolítani ezt a játékost a játékból?",
     u"Vuoi eliminare questo giocatore dalla sessione?", u"セッションからこのプレイヤーを外しますか?",
     u"이 플레이어를 추방하시겠습니까 ~~/s86~~?~~/s114~~", u"Czy chcesz usunąć gracza z bieżącej gry?",
     u"Вы уверены, что хотите удалить этого игрока из сеанса?", u"您确定要从游戏中移除此玩家吗?",
     u"確定要將這位玩家從遊戲階段中移除嗎？"},
    // Achievement: The notice of one unlocked (Tazz, 29/12/2026), in the words of the achievements' screen
    {u"Herní úspěch získán", u"Erfolg freigeschaltet", u"Achievement unlocked", u"Logro conseguido",
     u"Succès débloqué", u"Eredmény megszerezve", u"Obiettivo sbloccato", u"実績を獲得しました", u"도전 과제 달성",
     u"Osiągnięcie zdobyte", u"Достижение получено", u"成就已解锁", u"已獲得成就"},
    // InviteFriends: The line of a lobby that opens its window, and its title
    {u"~~{LB}~~ POZVAT PŘÁTELE", u"~~{LB}~~ FREUNDE EINLADEN", u"~~{LB}~~ INVITE FRIENDS",
     u"~~{LB}~~ INVITAR A AMIGOS", u"~~{LB}~~ INVITER DES AMIS", u"~~{LB}~~ BARÁTOK MEGHÍVÁSA",
     u"~~{LB}~~ INVITA AMICI", u"~~{LB}~~ フレンドを招待", u"~~{LB}~~ 친구 초대", u"~~{LB}~~ ZAPROŚ PRZYJACIÓŁ",
     u"~~{LB}~~ ПРИГЛАСИТЬ ДРУЗЕЙ", u"~~{LB}~~ 邀请好友", u"~~{LB}~~ 邀請好友"},
    // Players: The second tab: everybody online (Tazz, 01/01/2027)
    {u"HRÁČI ONLINE", u"ONLINE", u"ONLINE PLAYERS", u"EN LÍNEA", u"JOUEURS EN LIGNE", u"ONLINE",
     u"GIOCATORI ONLINE", u"オンライン", u"온라인 플레이어", u"ONLINE", u"В СЕТИ", u"在线玩家", u"線上玩家"},
    // Standing0: This player's own status: its button before the words (Tazz)
    {u"~~{LB}~~ STAV: VEŘEJNÝ", u"~~{LB}~~ STATUS: ÖFFENTLICH", u"~~{LB}~~ STATUS: PUBLIC",
     u"~~{LB}~~ ESTADO: PÚBLICO", u"~~{LB}~~ STATUT : PUBLIC", u"~~{LB}~~ ÁLLAPOT: NYILVÁNOS",
     u"~~{LB}~~ STATO: PUBBLICO", u"~~{LB}~~ ステータス: 公開", u"~~{LB}~~ 상태: 공개",
     u"~~{LB}~~ STATUS: PUBLICZNY", u"~~{LB}~~ СТАТУС: ДЛЯ ВСЕХ", u"~~{LB}~~ 状态：公开", u"~~{LB}~~ 狀態：公開"},
    // Standing1
    {u"~~{LB}~~ STAV: PŘÁTELÉ", u"~~{LB}~~ STATUS: FREUNDE", u"~~{LB}~~ STATUS: FRIENDS",
     u"~~{LB}~~ ESTADO: AMIGOS", u"~~{LB}~~ STATUT : AMIS", u"~~{LB}~~ ÁLLAPOT: BARÁTOK",
     u"~~{LB}~~ STATO: AMICI", u"~~{LB}~~ ステータス: フレンド", u"~~{LB}~~ 상태: 친구",
     u"~~{LB}~~ STATUS: PRZYJACIELE", u"~~{LB}~~ СТАТУС: ДРУЗЬЯ", u"~~{LB}~~ 状态：好友", u"~~{LB}~~ 狀態：好友"},
    // Standing2
    {u"~~{LB}~~ STAV: NEVIDITELNÝ", u"~~{LB}~~ STATUS: UNSICHTBAR", u"~~{LB}~~ STATUS: INVISIBLE",
     u"~~{LB}~~ ESTADO: INVISIBLE", u"~~{LB}~~ STATUT : INVISIBLE", u"~~{LB}~~ ÁLLAPOT: LÁTHATATLAN",
     u"~~{LB}~~ STATO: INVISIBILE", u"~~{LB}~~ ステータス: 非公開", u"~~{LB}~~ 상태: 오프라인 표시",
     u"~~{LB}~~ STATUS: NIEWIDOCZNY", u"~~{LB}~~ СТАТУС: НЕВИДИМКА", u"~~{LB}~~ 状态：隐身",
     u"~~{LB}~~ 狀態：隱身"},
    // StandingSays0: What it does, as it changes
    {u"Všichni hráči vás vidí online.", u"Alle Spieler sehen Sie online.",
     u"All players can see you online.", u"Todos los jugadores te ven en línea.",
     u"Tous les joueurs vous voient en ligne.", u"Minden játékos online lát téged.",
     u"Tutti i giocatori ti vedono online.", u"すべてのプレイヤーにオンラインと表示されます。", u"모든 플레이어에게 온라인으로 표시됩니다.",
     u"Wszyscy gracze widzą, że jesteś online.", u"Все игроки видят, что вы в сети.", u"所有玩家都能看到您在线。",
     u"所有玩家都能看到您在線上。"},
    // StandingSays1
    {u"Online vás vidí a mohou vás pozvat jen přátelé.",
     u"Nur Ihre Freunde sehen Sie online und können Sie einladen.",
     u"Only your friends can see you online and invite you.",
     u"Solo tus amigos te ven en línea y pueden invitarte.",
     u"Seuls vos amis vous voient en ligne et peuvent vous inviter.",
     u"Csak a barátaid látnak online, és csak ők hívhatnak meg.",
     u"Solo i tuoi amici ti vedono online e possono invitarti.", u"フレンドだけにオンラインと表示され、招待を受けられます。",
     u"친구에게만 온라인으로 표시되며 친구만 초대할 수 있습니다.",
     u"Tylko przyjaciele widzą, że jesteś online, i mogą cię zaprosić.",
     u"Только друзья видят, что вы в сети, и могут вас пригласить.", u"只有好友能看到您在线并邀请您。",
     u"只有好友能看到您在線上並邀請您。"},
    // StandingSays2
    {u"Všem hráčům se zobrazujete jako offline.", u"Sie erscheinen allen Spielern als offline.",
     u"You appear offline to all players.", u"Apareces sin conexión para todos los jugadores.",
     u"Vous apparaissez hors ligne pour tous les joueurs.",
     u"Minden játékos számára offline-nak látszol.", u"Risulti non in linea per tutti i giocatori.",
     u"すべてのプレイヤーにオフラインと表示されます。", u"모든 플레이어에게 오프라인으로 표시됩니다.", u"Dla wszystkich graczy jesteś offline.",
     u"Для всех игроков вы не в сети.", u"您对所有玩家显示为离线。", u"您對所有玩家顯示為離線。"},
    // PlayersEmpty
    {u"Žádný další hráč není online.", u"Kein anderer Spieler ist online.",
     u"No other player is online.", u"No hay otros jugadores en línea.",
     u"Aucun autre joueur en ligne.", u"Nincs más online játékos.", u"Nessun altro giocatore online.",
     u"オンラインのプレイヤーは他にいません。", u"온라인 상태인 다른 플레이어가 없습니다.", u"Żaden inny gracz nie jest online.",
     u"Других игроков в сети нет.", u"没有其他在线玩家。", u"沒有其他線上玩家。"},
    // PlayersOpening
    {u"Načítání seznamu hráčů...", u"Spielerliste wird geladen...", u"Loading the list of players...",
     u"Cargando la lista de jugadores...", u"Chargement de la liste des joueurs...",
     u"A játékoslista betöltése...", u"Caricamento della lista giocatori...", u"プレイヤー リストを読み込んでいます...",
     u"플레이어 목록을 불러오는 중입니다...", u"Wczytywanie listy graczy...", u"Загрузка списка игроков...",
     u"正在加载玩家列表...", u"正在載入玩家名單..."},
    // PlayersUnreachable: Asked again by itself
    {u"Seznam hráčů není dostupný. Probíhá další pokus...",
     u"Die Spielerliste ist nicht erreichbar. Neuer Versuch...",
     u"The list of players cannot be reached. Trying again...",
     u"No se puede acceder a la lista de jugadores. Intentando de nuevo...",
     u"La liste des joueurs est injoignable. Nouvel essai en cours...",
     u"A játékoslista nem érhető el. Újabb kísérlet...",
     u"La lista giocatori non è raggiungibile. Nuovo tentativo...", u"プレイヤー リストに接続できません。再試行しています...",
     u"플레이어 목록에 연결할 수 없습니다. 다시 시도하는 중입니다...", u"Lista graczy jest nieosiągalna. Ponawianie próby...",
     u"Список игроков недоступен. Повторная попытка...", u"无法连接玩家列表。正在重试...", u"無法連線玩家名單。正在重試..."},
    // PlayersRefused: By the server: its rules are older, or the day's quota is spent
    {u"Seznam hráčů je momentálně nedostupný.", u"Die Spielerliste ist derzeit nicht verfügbar.",
     u"The list of players is currently unavailable.",
     u"La lista de jugadores no está disponible en este momento.",
     u"La liste des joueurs est indisponible pour le moment.",
     u"A játékoslista jelenleg nem érhető el.", u"La lista giocatori non è al momento disponibile.",
     u"プレイヤー リストは現在利用できません。", u"현재 플레이어 목록을 이용할 수 없습니다.", u"Lista graczy jest obecnie niedostępna.",
     u"Список игроков сейчас недоступен.", u"玩家列表目前不可用。", u"目前無法使用玩家名單。"},
    // BtCard
    {u"~~{A}~~ KARTA HRÁČE", u"~~{A}~~ SPIELERKARTE", u"~~{A}~~ PLAYER CARD",
     u"~~{A}~~ FICHA DEL JUGADOR", u"~~{A}~~ CARTE DU JOUEUR", u"~~{A}~~ JÁTÉKOSKÁRTYA",
     u"~~{A}~~ SCHEDA GIOCATORE", u"~~{A}~~ プレイヤー カード", u"~~{A}~~ 플레이어 카드", u"~~{A}~~ KARTA GRACZA",
     u"~~{A}~~ КАРТА ИГРОКА", u"~~{A}~~ 玩家资料", u"~~{A}~~ 玩家資料"},
    // CustomOnline: A custom race of the online mode (Tazz, 01/01/2027); kDoing6 is one of this PC or of a local network
    {u"NESTANDARDNÍ HRA ONLINE", u"BENUTZERDEF. SPIEL ONLINE", u"ONLINE CUSTOM MATCH",
     u"PARTIDA PERSONALIZADA ONLINE", u"PARTIE PERSONNALISÉE EN LIGNE", u"ONLINE TESTRESZABOTT JÁTÉK",
     u"PARTITA PERSONALIZZATA ONLINE", u"オンライン カスタム マッチ", u"온라인 조건 매치", u"GRA NIESTANDARDOWA ONLINE",
     u"ПОЛЬЗ. ГОНКА В СЕТИ", u"在线自定义比赛", u"線上自訂配對"},
    // OnlineMenu: The two lines that open the window: Tazz, 01/01/2027, since it has the online players too
    {u"ONLINE NABÍDKA", u"ONLINE-MENÜ", u"ONLINE MENU", u"MENÚ EN LÍNEA", u"MENU EN LIGNE", u"ONLINE MENÜ",
     u"MENU ONLINE", u"オンライン メニュー", u"온라인 메뉴", u"MENU ONLINE", u"ОНЛАЙН-МЕНЮ", u"在线选单",
     u"線上選單"},
    // NoticeWhereMenu: The same place as NoticeWhere, by that name
    {u"HRÁT ONLINE > ONLINE NABÍDKA", u"ONLINE SPIELEN > ONLINE-MENÜ", u"PLAY ONLINE > ONLINE MENU",
     u"JUGAR EN LÍNEA > MENÚ EN LÍNEA", u"JOUER EN LIGNE > MENU EN LIGNE", u"JÁTÉK ONLINE > ONLINE MENÜ",
     u"GIOCA ONLINE > MENU ONLINE", u"オンラインでプレイ > オンライン メニュー",
     u"온라인 레이스 > 온라인 메뉴", u"GRAJ ONLINE > MENU ONLINE", u"ИГРАТЬ ОНЛАЙН > ОНЛАЙН-МЕНЮ",
     u"在线游戏 > 在线选单", u"線上遊戲 > 線上選單"},
    // StatusTab: The third tab: this player's own status (Tazz, 01/01/2027)
    {u"STAV", u"STATUS", u"STATUS", u"ESTADO", u"STATUT", u"ÁLLAPOT", u"STATO", u"ステータス", u"상태",
     u"STATUS", u"СТАТУС", u"状态", u"狀態"},
    // StandingName0
    {u"VEŘEJNÝ", u"ÖFFENTLICH", u"PUBLIC", u"PÚBLICO", u"PUBLIC", u"NYILVÁNOS", u"PUBBLICO", u"公開", u"공개",
     u"PUBLICZNY", u"ДЛЯ ВСЕХ", u"公开", u"公開"},
    // StandingName1
    {u"PŘÁTELÉ", u"FREUNDE", u"FRIENDS", u"AMIGOS", u"AMIS", u"BARÁTOK", u"AMICI", u"フレンド", u"친구",
     u"PRZYJACIELE", u"ДРУЗЬЯ", u"好友", u"好友"},
    // StandingName2
    {u"NEVIDITELNÝ", u"UNSICHTBAR", u"INVISIBLE", u"INVISIBLE", u"INVISIBLE", u"LÁTHATATLAN", u"INVISIBILE",
     u"非公開", u"오프라인 표시", u"NIEWIDOCZNY", u"НЕВИДИМКА", u"隐身", u"隱身"},
    // Current: The one in force
    {u"AKTUÁLNÍ", u"AKTUELL", u"CURRENT", u"ACTUAL", u"ACTUEL", u"JELENLEGI", u"ATTUALE", u"現在の設定",
     u"현재", u"AKTUALNY", u"ТЕКУЩИЙ", u"当前", u"目前"},
    // AskWhich: X on a friend: A removes, Y blocks
    {u"Odebrat, nebo zablokovat hráče %1? Zablokovaný hráč vám už nebude moci poslat žádost ani pozvání.",
     u"%1 entfernen oder blockieren? Blockierte Spieler können Ihnen keine Anfragen und Einladungen mehr senden.",
     u"Remove or block %1? A blocked player can no longer send you requests or invitations.",
     u"¿Quitar o bloquear a %1? Un jugador bloqueado ya no podrá enviarte solicitudes ni invitaciones.",
     u"Retirer ou bloquer %1 ? Un joueur bloqué ne peut plus vous envoyer de demande ni d'invitation.",
     u"Törlöd vagy letiltod: %1? A letiltott játékos nem küldhet többé kérést vagy meghívót.",
     u"Rimuovere o bloccare %1? Un giocatore bloccato non potrà più inviarti richieste o inviti.",
     u"%1 を削除またはブロックしますか? ブロックすると、リクエストや招待を受け取れなくなります。",
     u"%1 님을 삭제하거나 차단하시겠습니까? 차단하면 더 이상 요청이나 초대를 받지 않습니다.",
     u"Usunąć czy zablokować gracza %1? Zablokowany gracz nie będzie mógł wysyłać ci próśb ani zaproszeń.",
     u"Удалить или заблокировать игрока %1? Заблокированный игрок не сможет отправлять вам запросы и приглашения.",
     u"要删除还是阻止 %1? 被阻止的玩家将无法再向您发送请求或邀请。",
     u"要刪除還是封鎖 %1？被封鎖的玩家將無法再傳送邀請給您。"},
    // AskWhichRequest: X on a request received: A refuses, Y blocks
    {u"Odmítnout, nebo zablokovat hráče %1? Zablokovaný hráč vám už nebude moci poslat žádost ani pozvání.",
     u"%1 ablehnen oder blockieren? Blockierte Spieler können Ihnen keine Anfragen und Einladungen mehr senden.",
     u"Refuse or block %1? A blocked player can no longer send you requests or invitations.",
     u"¿Rechazar o bloquear a %1? Un jugador bloqueado ya no podrá enviarte solicitudes ni invitaciones.",
     u"Refuser ou bloquer %1 ? Un joueur bloqué ne peut plus vous envoyer de demande ni d'invitation.",
     u"Elutasítod vagy letiltod: %1? A letiltott játékos nem küldhet többé kérést vagy meghívót.",
     u"Rifiutare o bloccare %1? Un giocatore bloccato non potrà più inviarti richieste o inviti.",
     u"%1 のリクエストを断る、またはブロックしますか? ブロックすると、リクエストや招待を受け取れなくなります。",
     u"%1 님의 요청을 거절하거나 차단하시겠습니까? 차단하면 더 이상 요청이나 초대를 받지 않습니다.",
     u"Odrzucić czy zablokować gracza %1? Zablokowany gracz nie będzie mógł wysyłać ci próśb ani zaproszeń.",
     u"Отклонить запрос или заблокировать игрока %1? Заблокированный игрок не сможет отправлять вам запросы и приглашения.",
     u"要拒绝还是阻止 %1? 被阻止的玩家将无法再向您发送请求或邀请。",
     u"要拒絕還是封鎖 %1？被封鎖的玩家將無法再傳送邀請給您。"},
    // OnlineMenuHelp: EntryHelp, with the players online
    {u"Přidejte si přátele, zobrazte hráče online a přidejte se k nim",
     u"Freunde hinzufügen, Online-Spieler ansehen und mitspielen",
     u"Add friends, see the players online and join them",
     u"Agrega amigos, mira qué jugadores están en línea y únete a ellos",
     u"Ajoutez des amis, voyez les joueurs en ligne et rejoignez-les",
     u"Vegyél fel barátokat, nézd meg az online játékosokat, és csatlakozz hozzájuk",
     u"Aggiungi amici, guarda i giocatori online e unisciti a loro",
     u"フレンドを追加し、オンラインのプレイヤーを確認して参加します",
     u"친구를 추가하고 온라인 플레이어를 확인하여 참가합니다",
     u"Dodawaj przyjaciół, sprawdzaj, kto jest online, i dołączaj do gry",
     u"Добавляйте друзей, смотрите, кто в сети, и присоединяйтесь", u"添加好友，查看在线玩家并加入比赛",
     u"加入好友，查看線上玩家並加入比賽"},
};

}  // namespace pgr4::friends
