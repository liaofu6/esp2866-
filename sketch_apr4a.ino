#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

#define I2C_SDA D4
#define I2C_SCL D3
LiquidCrystal_I2C lcd(0x3F, 16, 2);

// ************************* 改这里 *************************
const char* ssid = "2802";
const char* password = "13858690997";
// **********************************************************

ESP8266WebServer server(80);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "ntp.aliyun.com", 8*3600, 60000);

int festivalType = 0;
String festivalName = "无节日";
int addMultiple = 1;
unsigned long lcdTimer = 0;
int lcdPage = 0;

void getCurrentDate(int &year, int &month, int &day) {
  unsigned long epoch = timeClient.getEpochTime();
  struct tm *ptm = gmtime((time_t *)&epoch);
  year = ptm->tm_year + 1900;
  month = ptm->tm_mon + 1;
  day = ptm->tm_mday;
}

void checkFestival() {
  int year, month, day;
  getCurrentDate(year, month, day);

  if ((month == 1 && day == 1) || (month == 2 && day == 10) || 
      (month == 6 && day == 19) || (month == 9 && day == 17) || (month == 10 && day == 1)) {
    festivalType = 2;
    addMultiple = 5;
    festivalName = (month==1)?"元旦":(month==2)?"春节":(month==6)?"端午":(month==9)?"中秋":"国庆";
  } else if ((month == 2 && day == 24) || (month == 4 && day == 4) || 
           (month == 8 && day == 10) || (month == 10 && day == 29)) {
    festivalType = 1;
    addMultiple = 2;
    festivalName = (month==2)?"元宵":(month==4)?"清明":(month==8)?"七夕":"重阳";
  } else {
    festivalType = 0;
    festivalName = "无节日";
    addMultiple = 1;
  }
}

void handleRoot() {
  String html = "<!DOCTYPE html><html lang='zh-CN'><head>";
  html += "<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0, user-scalable=no'>";
  html += "<title>宠物喂食小游戏</title>";
  html += "<style>";
  html += ".top-festival{position:fixed;top:0;left:0;width:100%;z-index:999;padding:12px 0;text-align:center;color:white;font-size:18px;font-weight:bold;}";
  html += ".top-big{background:#ff0043;}";
  html += ".top-small{background:#ff69b4;}";
  html += ".top-normal{background:#ff99cc;}";
  html += "body{background:#ffe6f2;font-family:Arial;padding:70px 20px 20px;margin:0;}";
  html += ".card{background:white;padding:20px;margin:15px auto;border-radius:15px;max-width:400px;text-align:center;}";
  html += ".pet{font-size:60px;margin:10px 0;}";
  html += ".limit-tip{color:#ff69b4;font-weight:bold;margin:8px 0;font-size:14px;}";
  html += ".game-tip{color:#666;font-size:14px;margin:10px 0;}";
  html += ".game-btn{padding:15px;background:#ff69b4;color:white;border:none;border-radius:15px;width:100%;font-size:18px;margin-top:10px;cursor:pointer;}";
  html += ".game-btn:hover{background:#ff4777;}";
  html += ".game-box{background:white;padding:30px;border-radius:20px;max-width:400px;margin:0 auto;text-align:center;display:none;}";
  html += ".game-title{color:#ff69b4;margin-bottom:20px;font-size:22px;}";
  html += "#snake-game{border:2px solid #ff69b4;border-radius:10px;margin:0 auto;}";
  html += ".clip-box{font-size:80px;margin:20px 0;}";
  html += ".catch-box{width:300px;height:200px;border:2px solid #ff69b4;border-radius:10px;margin:20px auto;position:relative;overflow:hidden;}";
  html += ".catch-player{width:50px;height:50px;background:#ff69b4;border-radius:50%;position:absolute;bottom:0;left:125px;}";
  html += ".catch-food{width:30px;height:30px;background:#ffd700;border-radius:50%;position:absolute;top:0;}";
  html += ".hamster-box{width:300px;height:200px;border:2px solid #ff69b4;border-radius:10px;margin:20px auto;display:grid;grid-template-columns:repeat(3,1fr);gap:10px;padding:10px;}";
  html += ".hamster-hole{width:80px;height:60px;background:#f5deb3;border-radius:10px;position:relative;overflow:hidden;}";
  html += ".hamster{width:60px;height:40px;background:#ffc0cb;border-radius:20px;position:absolute;bottom:-40px;text-align:center;line-height:40px;font-size:20px;}";
  html += ".result-btn{margin-top:20px;padding:10px 20px;background:#ff69b4;color:white;border:none;border-radius:10px;cursor:pointer;}";
  html += "</style></head><body>";

  if (festivalType == 2) {
    html += "<div class='top-festival top-big'>🎆" + festivalName + "·大节日 积分×" + String(addMultiple) + "｜每宠物每日可加分3次</div>";
  } else if (festivalType == 1) {
    html += "<div class='top-festival top-small'>🌸" + festivalName + "·小节日 积分×" + String(addMultiple) + "｜每宠物每日可加分3次</div>";
  } else {
    html += "<div class='top-festival top-normal'>🌤️" + festivalName + "｜积分×" + String(addMultiple) + "｜每宠物每日可加分3次</div>";
  }

  html += "<div class='card'><div class='pet'>🐱</div><h3>小猫</h3>";
  html += "<p>当前积分：<span id='score-cat'>0</span></p>";
  html += "<p class='limit-tip'>今日剩余可加分次数：<span id='left-cat'>3</span>次</p></div>";
  
  html += "<div class='card'><div class='pet'>🐶</div><h3>小狗</h3>";
  html += "<p>当前积分：<span id='score-dog'>0</span></p>";
  html += "<p class='limit-tip'>今日剩余可加分次数：<span id='left-dog'>3</span>次</p></div>";
  
  html += "<div class='card'><div class='pet'>🐰</div><h3>小兔</h3>";
  html += "<p>当前积分：<span id='score-rabbit'>0</span></p>";
  html += "<p class='limit-tip'>今日剩余可加分次数：<span id='left-rabbit'>3</span>次</p></div>";

  html += "<div class='card'>";
  html += "<h2>🎮 今日喂食游戏：<span id='today-game'>贪吃蛇</span></h2>";
  html += "<p class='game-tip'>游玩无限制｜通关加分｜超次数仅可体验游戏</p>";
  html += "<button class='game-btn' onclick='startGame(\"cat\")'>给小猫玩游戏喂食</button>";
  html += "<button class='game-btn' onclick='startGame(\"dog\")'>给小狗玩游戏喂食</button>";
  html += "<button class='game-btn' onclick='startGame(\"rabbit\")'>给小兔玩游戏喂食</button>";
  html += "</div>";

  html += "<div id='game-container' class='game-box'>";
  html += "<h2 class='game-title' id='game-title'>🐱 给小猫玩：贪吃蛇</h2>";
  html += "<div id='game-content'></div>";
  html += "<button class='result-btn' onclick='backHome()' id='back-btn'>返回主页</button>";
  html += "</div>";

  html += "<script>";
  html += "const ADD_LIMIT = 3;";
  html += "const SCORE_ADD = 10;";
  html += "const FESTIVAL_MULTIPLE = " + String(addMultiple) + ";";
  html += "let currentPet = ''; let gameInterval = null;";

  html += "let [scoreCat, scoreDog, scoreRabbit] = [localStorage.getItem('petCat')||0, localStorage.getItem('petDog')||0, localStorage.getItem('petRabbit')||0];";
  html += "let [addCat, addDog, addRabbit] = [localStorage.getItem('addCat')||0, localStorage.getItem('addDog')||0, localStorage.getItem('addRabbit')||0];";
  html += "let saveDate = localStorage.getItem('saveDate') || getTodayDate();";
  
  html += "if (saveDate !== getTodayDate()) {";
  html += "  addCat = addDog = addRabbit = 0;";
  html += "  localStorage.setItem('saveDate', getTodayDate());";
  html += "  saveCount();";
  html += "}";
  
  html += "function getTodayDate() { const d = new Date(); return d.getFullYear() + '-' + (d.getMonth()+1) + '-' + d.getDate(); }";
  html += "function saveScore() { localStorage.setItem('petCat', scoreCat); localStorage.setItem('petDog', scoreDog); localStorage.setItem('petRabbit', scoreRabbit); updatePage(); }";
  html += "function saveCount() { localStorage.setItem('addCat', addCat); localStorage.setItem('addDog', addDog); localStorage.setItem('addRabbit', addRabbit); updatePage(); }";
  html += "function updatePage() {";
  html += "  document.getElementById('score-cat').innerText = scoreCat; document.getElementById('left-cat').innerText = ADD_LIMIT - addCat;";
  html += "  document.getElementById('score-dog').innerText = scoreDog; document.getElementById('left-dog').innerText = ADD_LIMIT - addDog;";
  html += "  document.getElementById('score-rabbit').innerText = scoreRabbit; document.getElementById('left-rabbit').innerText = ADD_LIMIT - addRabbit;";
  html += "}";
  html += "updatePage();";

  html += "function getTodayGame() {";
  html += "  const d = new Date(); const num = (d.getFullYear() + (d.getMonth()+1) + d.getDate()) %4;";
  html += "  return num===0?'snake':num===1?'clip':num===2?'catch':'hamster';";
  html += "}";
  html += "function getGameName(type) { return type==='snake'?'贪吃蛇':type==='clip'?'夹食物':type==='catch'?'接小鱼':'打地鼠'; }";
  html += "const todayGame = getTodayGame(); document.getElementById('today-game').innerText = getGameName(todayGame);";

  html += "function startGame(pet) {";
  html += "  currentPet = pet; const left = pet==='cat'?ADD_LIMIT-addCat:pet==='dog'?ADD_LIMIT-addDog:ADD_LIMIT-addRabbit;";
  html += "  document.getElementById('game-title').innerText = (pet==='cat'?'🐱':pet==='dog'?'🐶':'🐰') + ' 给' + (pet==='cat'?'小猫':pet==='dog'?'小狗':'小兔') + '玩：' + getGameName(todayGame);";
  html += "  document.getElementById('game-container').style.display = 'block'; document.getElementById('game-content').innerHTML = '';";
  html += "  if (left <=0) alert('温馨提示：该宠物今日加分次数已用完，可正常玩游戏但无积分奖励～');";
  html += "  if (todayGame === 'snake') initSnake(); else if (todayGame === 'clip') initClip(); else if (todayGame === 'catch') initCatch(); else initHamster();";
  html += "}";
  
  html += "function backHome() {";
  html += "  document.getElementById('game-container').style.display = 'none';";
  html += "  if (gameInterval) { clearInterval(gameInterval); gameInterval = null; }";
  html += "}";

  html += "function initSnake() {";
  html += "  let canvas = document.createElement('canvas'); canvas.id = 'snake-game'; canvas.width = 300; canvas.height = 200;";
  html += "  document.getElementById('game-content').appendChild(canvas); const ctx = canvas.getContext('2d');";
  html += "  let snake = [{x:10,y:10}]; let food = {x:5,y:5}; let dir = {x:1,y:0}; let score = 0;";
  html += "  function draw() {";
  html += "    ctx.clearRect(0,0,300,200); ctx.fillStyle = '#ff69b4';";
  html += "    snake.forEach(p => ctx.fillRect(p.x*10, p.y*10, 8,8)); ctx.fillStyle = '#ffd700';";
  html += "    ctx.fillRect(food.x*10, food.y*10,8,8);";
  html += "    let head = {x:snake[0].x+dir.x, y:snake[0].y+dir.y};";
  html += "    if (head.x<0||head.x>=30||head.y<0||head.y>=20||snake.some(p=>p.x===head.x&&p.y===head.y)) { alert('游戏结束！撞到啦～'); backHome(); return; }";
  html += "    snake.unshift(head);";
  html += "    if (head.x===food.x&&head.y===food.y) {";
  html += "      score++; food = {x:Math.floor(Math.random()*30), y:Math.floor(Math.random()*20)};";
  html += "      if (score >=5) { gameOver(true); return; }";
  html += "    } else snake.pop();";
  html += "  }";
  html += "  document.onkeydown = e => { if (e.keyCode===37&&dir.x!==1) dir={x:-1,y:0}; else if (e.keyCode===38&&dir.y!==1) dir={x:0,y:-1};";
  html += "  else if (e.keyCode===39&&dir.x!==-1) dir={x:1,y:0}; else if (e.keyCode===40&&dir.y!==-1) dir={x:0,y:1}; };";
  html += "  let startX = 0; canvas.ontouchstart = e => startX = e.touches[0].clientX;";
  html += "  canvas.ontouchend = e => { let diff = e.changedTouches[0].clientX - startX;";
  html += "  if (diff>50&&dir.x!==-1) dir={x:1,y:0}; else if (diff<-50&&dir.x!==1) dir={x:-1,y:0}; };";
  html += "  gameInterval = setInterval(draw, 150);";
  html += "  function gameOver(win) {";
  html += "    clearInterval(gameInterval); if (win) { addScore(); alert('通关啦！'+(getLeft()>0?'成功加分～':'仅体验游戏～')); }";
  html += "    backHome();";
  html += "  }";
  html += "}";

  html += "function initClip() {";
  html += "  let div = document.createElement('div'); div.className = 'clip-box'; div.innerHTML = '🐟';";
  html += "  let btn = document.createElement('button'); btn.className = 'result-btn'; btn.innerText = '🧤 夹食物';";
  html += "  document.getElementById('game-content').appendChild(div); document.getElementById('game-content').appendChild(btn);";
  html += "  btn.onclick = () => {";
  html += "    let success = Math.random()>0.5;";
  html += "    if (success) { addScore(); alert('夹到啦！'+(getLeft()>0?'成功加分～':'仅体验游戏～')); }";
  html += "    else alert('没夹到～再来一次吧！');";
  html += "    backHome();";
  html += "  };";
  html += "}";

  html += "function initCatch() {";
  html += "  let div = document.createElement('div'); div.className = 'catch-box';";
  html += "  let player = document.createElement('div'); player.className = 'catch-player';";
  html += "  let food = document.createElement('div'); food.className = 'catch-food'; resetFood(food);";
  html += "  div.appendChild(player); div.appendChild(food); document.getElementById('game-content').appendChild(div);";
  html += "  let score = 0; let speed = 5;";
  html += "  document.onkeydown = e => { let x = player.offsetLeft; if (e.keyCode===37&&x>0) player.style.left = x-20 + 'px';";
  html += "  else if (e.keyCode===39&&x<250) player.style.left = x+20 + 'px'; };";
  html += "  let startX = 0; div.ontouchstart = e => startX = e.touches[0].clientX;";
  html += "  div.ontouchend = e => { let diff = e.changedTouches[0].clientX - startX; let x = player.offsetLeft;";
  html += "  if (diff>30&&x<250) player.style.left = x+30 + 'px'; else if (diff<-30&&x>0) player.style.left = x-30 + 'px'; };";
  html += "  gameInterval = setInterval(() => {";
  html += "    let y = food.offsetTop + speed; food.style.top = y + 'px';";
  html += "    if (y >= 170) {";
  html += "      let pX = player.offsetLeft; let fX = food.offsetLeft;";
  html += "      if (fX >= pX-15 && fX <= pX+35) { score++; resetFood(food); speed += 0.5;";
  html += "        if (score >=5) { addScore(); alert('通关啦！'+(getLeft()>0?'成功加分～':'仅体验游戏～')); backHome(); clearInterval(gameInterval); }";
  html += "      } else { resetFood(food); }";
  html += "    }";
  html += "  }, 50);";
  html += "  function resetFood(f) { f.style.top = '0px'; f.style.left = Math.floor(Math.random()*270) + 'px'; }";
  html += "}";

  html += "function initHamster() {";
  html += "  let div = document.createElement('div'); div.className = 'hamster-box';";
  html += "  for (let i=0;i<6;i++) { let hole = document.createElement('div'); hole.className = 'hamster-hole';";
  html += "  let hamster = document.createElement('div'); hamster.className = 'hamster'; hamster.innerText = '🐹'; hole.appendChild(hamster); div.appendChild(hole); }";
  html += "  document.getElementById('game-content').appendChild(div); let holes = document.querySelectorAll('.hamster-hole'); let score = 0;";
  html += "  gameInterval = setInterval(() => {";
  html += "    holes.forEach(h => h.querySelector('.hamster').style.bottom = '-40px');";
  html += "    let randomHole = holes[Math.floor(Math.random()*6)];";
  html += "    randomHole.querySelector('.hamster').style.bottom = '0px';";
  html += "    randomHole.onclick = () => {";
  html += "      if (randomHole.querySelector('.hamster').style.bottom === '0px') {";
  html += "        score++; randomHole.querySelector('.hamster').style.bottom = '-40px';";
  html += "        if (score >=5) { addScore(); alert('通关啦！'+(getLeft()>0?'成功加分～':'仅体验游戏～')); backHome(); clearInterval(gameInterval); }";
  html += "      }";
  html += "    };";
  html += "  }, 800);";
  html += "}";

  html += "function getLeft() { return currentPet==='cat'?ADD_LIMIT-addCat:currentPet==='dog'?ADD_LIMIT-addDog:ADD_LIMIT-addRabbit; }";
  html += "function addScore() {";
  html += "  let left = getLeft(); if (left <=0) return;";
  html += "  let add = SCORE_ADD * FESTIVAL_MULTIPLE;";
  html += "  if (currentPet === 'cat') { scoreCat = Number(scoreCat) + add; addCat++; }";
  html += "  else if (currentPet === 'dog') { scoreDog = Number(scoreDog) + add; addDog++; }";
  html += "  else { scoreRabbit = Number(scoreRabbit) + add; addRabbit++; }";
  html += "  saveScore(); saveCount();";
  html += "}";
  html += "</script></body></html>";

  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  
  lcd.init();
  lcd.backlight();
  delay(200);
  lcd.clear();
  delay(200);
  lcd.print("WiFi Connect...");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi OK! IP: " + WiFi.localIP().toString());
  lcd.clear();
  lcd.print(WiFi.localIP());

  timeClient.begin();
  timeClient.update();
  checkFestival();
  server.on("/", handleRoot);
  server.begin();
}

void loop() {
  server.handleClient();
  timeClient.update();
  checkFestival();

  if (millis() - lcdTimer > 3000) {
    lcdTimer = millis();
    lcd.clear();
    lcdPage = (lcdPage + 1) % 2;
    if (lcdPage == 0) lcd.print(festivalName + " x" + String(addMultiple));
    else lcd.print("IP: " + WiFi.localIP().toString().substring(8));
  }
}