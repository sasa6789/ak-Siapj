#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

const char* AP_SSID = "ESP32-Chess";
const byte DNS_PORT = 53;

DNSServer dnsServer;
WebServer server(80);

String boardState = "rnbqkbnrpppppppp................................PPPPPPPPRNBQKBNR";
String currentTurn = "w";
String whitePlayer = "Ожидание...";
String blackPlayer = "Ожидание...";
int lastFrom = -1;
int lastTo = -1;

const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>ESP32 Chess Online</title>
<style>
* { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
body { background: #302e2b; color: #fff; display: flex; flex-direction: column; align-items: center; min-height: 100vh; padding: 12px; }
.header { width: 100%; max-width: 440px; display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; }
.logo { font-size: 21px; font-weight: 800; color: #81b64c; letter-spacing: 0.5px; }
.badge { background: #262421; padding: 6px 12px; border-radius: 6px; font-size: 13px; font-weight: 600; border: 1px solid #3d3b38; color: #bababa; }
.card { background: #262421; width: 100%; max-width: 440px; padding: 22px; border-radius: 12px; box-shadow: 0 8px 24px rgba(0,0,0,0.45); margin-top: 10px; }
.card h2 { margin-bottom: 6px; font-size: 22px; text-align: center; }
.card p { color: #bababa; font-size: 14px; margin-bottom: 18px; text-align: center; }
.name-row { display: flex; gap: 8px; margin-bottom: 16px; }
.name-input { flex: 1; background: #1e1c1a; border: 1px solid #454340; color: #fff; padding: 12px 14px; border-radius: 8px; font-size: 16px; font-weight: 600; outline: none; }
.name-input:focus { border-color: #81b64c; }
.btn-dice { background: #3c3a37; color: #fff; border: none; border-radius: 8px; padding: 0 14px; font-size: 18px; cursor: pointer; }
.btn { display: block; width: 100%; padding: 14px; margin-bottom: 10px; border: none; border-radius: 8px; font-size: 16px; font-weight: 700; cursor: pointer; transition: 0.12s; }
.btn-green { background: #81b64c; color: #fff; box-shadow: 0 4px 0 #5d8c32; }
.btn-dark { background: #3c3a37; color: #fff; box-shadow: 0 4px 0 #262421; }
.btn-small { padding: 7px 12px; font-size: 13px; width: auto; display: inline-block; margin: 0; }
.slot-info { font-size: 13px; font-weight: 400; opacity: 0.85; display: block; margin-top: 2px; }
#game { display: none; width: 100%; max-width: 440px; flex-direction: column; align-items: center; }
.player-bar { width: 100%; background: #262421; padding: 9px 12px; border-radius: 8px; display: flex; justify-content: space-between; align-items: center; border: 2px solid transparent; }
.player-bar.active-turn { border-color: #81b64c; background: #2d2b27; }
.player-left { display: flex; align-items: center; gap: 10px; }
.avatar { width: 32px; height: 32px; border-radius: 6px; display: flex; justify-content: center; align-items: center; font-size: 18px; font-weight: bold; }
.av-w { background: #ebecd0; color: #1f1e1c; }
.av-b { background: #1f1e1c; color: #ebecd0; border: 1px solid #454340; }
.p-name { font-weight: 700; font-size: 15px; }
.p-tag { font-size: 11px; color: #81b64c; font-weight: 700; text-transform: uppercase; }
.board { width: 100%; aspect-ratio: 1 / 1; display: grid; grid-template-columns: repeat(8, 1fr); border-radius: 6px; overflow: hidden; box-shadow: 0 6px 20px rgba(0,0,0,0.5); user-select: none; margin: 8px 0; }
.sq { display: flex; justify-content: center; align-items: center; font-size: clamp(28px, 9vw, 44px); cursor: pointer; }
.light { background: #ebecd0; }
.dark { background: #739552; }
.selected { background: #f5f682 !important; }
.last-move { background: rgba(245, 246, 130, 0.55) !important; }
.piece-w { color: #ffffff; text-shadow: 0 2px 3px rgba(0,0,0,0.65), 0 0 1px #000; }
.piece-b { color: #1f1e1c; text-shadow: 0 1px 1px rgba(255,255,255,0.25); }
</style>
</head>
<body>
<div class="header">
  <div class="logo">♟ ESP32.chess</div>
  <div class="badge" id="statusBadge">● Wi-Fi Онлайн</div>
</div>
<div class="card" id="mainMenu">
  <h2>Шахматы по Wi-Fi</h2>
  <p>Локальный сервер на базе ESP32</p>
  <button class="btn btn-green" onclick="openOnlineLobby()">🌐 Играть онлайн</button>
  <button class="btn btn-dark" onclick="joinAsSpectator()">👁 Смотреть партию</button>
</div>
<div class="card" id="onlineLobby" style="display:none;">
  <h2>Играть онлайн</h2>
  <p>Введите ваше имя и выберите цвет фигур</p>
  <div class="name-row">
    <input type="text" id="playerNameInput" class="name-input" maxlength="16" placeholder="Ваше имя...">
    <button class="btn-dice" onclick="pickRandomName()" title="Случайное имя">🎲</button>
  </div>
  <button class="btn btn-green" onclick="joinSide('w')">
    ♔ Играть за Белых
    <span class="slot-info" id="whiteSlotLabel">Сейчас: Ожидание...</span>
  </button>
  <button class="btn btn-dark" onclick="joinSide('b')">
    ♚ Играть за Чёрных
    <span class="slot-info" id="blackSlotLabel">Сейчас: Ожидание...</span>
  </button>
  <button class="btn btn-dark" style="margin-top: 12px; opacity: 0.8;" onclick="showScreen('mainMenu')">← Назад</button>
</div>
<div id="game">
  <div class="player-bar" id="topBar">
    <div class="player-left">
      <div class="avatar" id="topAvatar">♚</div>
      <div>
        <div class="p-name" id="topName">Соперник</div>
        <div class="p-tag" id="topTag"></div>
      </div>
    </div>
    <button class="btn btn-dark btn-small" onclick="showScreen('mainMenu')">Меню</button>
  </div>
  <div class="board" id="board"></div>
  <div class="player-bar" id="bottomBar">
    <div class="player-left">
      <div class="avatar" id="bottomAvatar">♔</div>
      <div>
        <div class="p-name" id="bottomName">Вы</div>
        <div class="p-tag" id="bottomTag"></div>
      </div>
    </div>
    <button class="btn btn-dark btn-small" onclick="resetMatch()">↻ Заново</button>
  </div>
</div>
<script>
const NAMES = ['Илья', 'Саша', 'Даня', 'Артём', 'Максим', 'Кирилл', 'Егор', 'Дима', 'Матвей', 'Никита', 'Влад', 'Тимур'];
const PIECES = {'K':'♔','Q':'♕','R':'♖','B':'♗','N':'♘','P':'♙','k':'♚','q':'♛','r':'♜','b':'♝','n':'♞','p':'♟'};
let mySide = 'w', myName = '', board = '', turn = 'w', whiteName = 'Ожидание...', blackName = 'Ожидание...', selected = -1, lastFrom = -1, lastTo = -1;
function pickRandomName() { document.getElementById('playerNameInput').value = NAMES[Math.floor(Math.random() * NAMES.length)]; }
function showScreen(id) {
  document.getElementById('mainMenu').style.display = (id === 'mainMenu') ? 'block' : 'none';
  document.getElementById('onlineLobby').style.display = (id === 'onlineLobby') ? 'block' : 'none';
  document.getElementById('game').style.display = (id === 'game') ? 'flex' : 'none';
  fetchState(true);
}
function openOnlineLobby() { if (!document.getElementById('playerNameInput').value) pickRandomName(); showScreen('onlineLobby'); }
async function joinSide(side) {
  let n = document.getElementById('playerNameInput').value.trim();
  if (!n) n = NAMES[Math.floor(Math.random() * NAMES.length)];
  myName = n; mySide = side;
  await fetch('/join?side=' + side + '&name=' + encodeURIComponent(myName));
  showScreen('game');
}
function joinAsSpectator() { mySide = 's'; showScreen('game'); }
function isMyPiece(ch) {
  if (ch === '.') return false;
  if (mySide === 'w') return ch >= 'A' && ch <= 'Z';
  if (mySide === 'b') return ch >= 'a' && ch <= 'z';
  return false;
}
function updatePlayerBars() {
  const flipped = (mySide === 'b');
  const topSide = flipped ? 'w' : 'b';
  const botSide = flipped ? 'b' : 'w';
  document.getElementById('topName').innerText = (topSide === 'w') ? whiteName : blackName;
  document.getElementById('bottomName').innerText = (botSide === 'w') ? whiteName : blackName;
  document.getElementById('topAvatar').innerText = (topSide === 'w') ? '♔' : '♚';
  document.getElementById('topAvatar').className = 'avatar ' + ((topSide === 'w') ? 'av-w' : 'av-b');
  document.getElementById('bottomAvatar').innerText = (botSide === 'w') ? '♔' : '♚';
  document.getElementById('bottomAvatar').className = 'avatar ' + ((botSide === 'w') ? 'av-w' : 'av-b');
  document.getElementById('topBar').classList.toggle('active-turn', turn === topSide);
  document.getElementById('bottomBar').classList.toggle('active-turn', turn === botSide);
  document.getElementById('topTag').innerText = (turn === topSide) ? '● Думает над ходом...' : '';
  document.getElementById('bottomTag').innerText = (turn === botSide) ? '● Ваш ход!' : '';
}
function render() {
  const el = document.getElementById('board');
  el.innerHTML = '';
  const flipped = (mySide === 'b');
  for (let i = 0; i < 64; i++) {
    const idx = flipped ? (63 - i) : i;
    const r = Math.floor(idx / 8), c = idx % 8;
    const sq = document.createElement('div');
    sq.className = 'sq ' + ((r + c) % 2 === 0 ? 'light' : 'dark');
    if (idx === selected) sq.classList.add('selected');
    if (idx === lastFrom || idx === lastTo) sq.classList.add('last-move');
    const ch = board[idx];
    if (ch && ch !== '.') {
      const span = document.createElement('span');
      span.innerText = PIECES[ch];
      span.className = (ch >= 'A' && ch <= 'Z') ? 'piece-w' : 'piece-b';
      sq.appendChild(span);
    }
    sq.onclick = () => onSquareClick(idx);
    el.appendChild(sq);
  }
  updatePlayerBars();
}
function onSquareClick(idx) {
  if (mySide === 's' || turn !== mySide) return;
  const ch = board[idx];
  if (selected === -1) { if (isMyPiece(ch)) { selected = idx; render(); } }
  else {
    if (idx === selected || isMyPiece(ch)) { selected = (idx === selected) ? -1 : idx; render(); }
    else { sendMove(selected, idx); selected = -1; }
  }
}
async function fetchState(force) {
  try {
    const res = await fetch('/state');
    const data = await res.json();
    document.getElementById('whiteSlotLabel').innerText = 'Сейчас: ' + data.white;
    document.getElementById('blackSlotLabel').innerText = 'Сейчас: ' + data.black;
    if (force || data.board !== board || data.turn !== turn || data.white !== whiteName || data.black !== blackName) {
      board = data.board; turn = data.turn; whiteName = data.white; blackName = data.black; lastFrom = data.from; lastTo = data.to;
      render();
    }
  } catch (e) {}
}
async function sendMove(from, to) { await fetch('/move?from=' + from + '&to=' + to); fetchState(true); }
async function resetMatch() { await fetch('/reset'); selected = -1; fetchState(true); }
setInterval(() => fetchState(false), 1000);
</script>
</body>
</html>
)rawliteral";

String escapeJson(String s) {
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  return s;
}
void handleRoot() { server.send_P(200, "text/html", HTML_PAGE); }
void handleJoin() {
  if (server.hasArg("side") && server.hasArg("name")) {
    String side = server.arg("side"), name = server.arg("name");
    if (name.length() > 24) name = name.substring(0, 24);
    if (side == "w") whitePlayer = name;
    if (side == "b") blackPlayer = name;
  }
  server.send(200, "text/plain", "JOINED");
}
void handleState() {
  String json = "{\"board\":\"" + boardState + "\",\"turn\":\"" + currentTurn + "\",\"white\":\"" + escapeJson(whitePlayer) + "\",\"black\":\"" + escapeJson(blackPlayer) + "\",\"from\":" + String(lastFrom) + ",\"to\":" + String(lastTo) + "}";
  server.send(200, "application/json", json);
}
void handleMove() {
  if (server.hasArg("from") && server.hasArg("to")) {
    int from = server.arg("from").toInt(), to = server.arg("to").toInt();
    if (from >= 0 && from < 64 && to >= 0 && to < 64 && boardState[from] != '.') {
      char piece = boardState[from];
      if (piece == 'P' && to < 8) piece = 'Q';
      if (piece == 'p' && to >= 56) piece = 'q';
      boardState[to] = piece; boardState[from] = '.';
      lastFrom = from; lastTo = to;
      currentTurn = (currentTurn == "w") ? "b" : "w";
    }
  }
  server.send(200, "text/plain", "OK");
}
void handleReset() {
  boardState = "rnbqkbnrpppppppp................................PPPPPPPPRNBQKBNR";
  currentTurn = "w"; lastFrom = -1; lastTo = -1;
  server.send(200, "text/plain", "RESET");
}
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID);
  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
  server.on("/", handleRoot);
  server.on("/join", handleJoin);
  server.on("/state", handleState);
  server.on("/move", handleMove);
  server.on("/reset", handleReset);
  server.onNotFound(handleRoot);
  server.begin();
}
void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}
