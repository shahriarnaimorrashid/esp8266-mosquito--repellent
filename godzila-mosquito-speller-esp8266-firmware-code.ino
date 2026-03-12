/*
========================================================
 TITAN SHIELD OS V9 ULTRA - GODZILLA EDITION
 FEATURES: 1MHz Manual Slider, Pro Terminal, Smooth Anim, 
 Auto-Schedule (4PM-8AM), Dual-Language, OTA.
========================================================
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoOTA.h>
#include <time.h>

ADC_MODE(ADC_VCC);

// --- PINS & CONFIG ---
#define BUZZER_PIN D2
#define STATUS_LED D4
const char* WIFI_SSID = "PranTo & NaFi";
const char* WIFI_PASS = "@netis01630585689";

ESP8266WebServer server(80);

// --- GLOBAL STATE ---
int currentMode = 0; // 0:Auto Random, 1:Pulse, 2:Shock, 3:Manual
long targetFreq = 22000;
long manualFreq = 25000;
bool isAutoScheduled = false;

// Telemetry
float espVin, espCurrent, transVolt, transCurrent;
String systemLog[6] = {"System Online", "Godzilla Engine Ready", "", "", "", ""};

// --- LOGGING ---
void addLog(String msg) {
    for (int i = 5; i > 0; i--) systemLog[i] = systemLog[i-1];
    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    char buf[10]; strftime(buf, sizeof(buf), "%H:%M:%S", t);
    systemLog[0] = "[" + String(buf) + "] " + msg;
}

// --- TELEMETRY ENGINE ---
void calculateTelemetry() {
    espVin = ESP.getVcc() / 1000.0;
    espCurrent = 75.0 + random(0, 10);
    if (currentMode == 0 && !isAutoScheduled && targetFreq == 0) {
        transVolt = 0.0; transCurrent = 0.0;
    } else {
        transVolt = espVin - 0.15;
        transCurrent = (targetFreq / 500.0) + random(10, 30);
        espCurrent += transCurrent;
    }
}

// --- SIGNAL GENERATOR ---
    void generateSignal() {
    unsigned long now = millis();
    static unsigned long lastTick = 0;

    if (currentMode == -1) { // Safety check
        noTone(BUZZER_PIN);
        return;
    }

    switch (currentMode) {
        case 0: // Automatic Randomizer (AI Chaos)
            if (now - lastTick > random(100, 500)) {
                targetFreq = random(20000, 45000);
                tone(BUZZER_PIN, (unsigned int)targetFreq); // Fixed: Added (unsigned int)
                lastTick = now;
            }
            break;
        case 1: // Pulse
            if (now - lastTick > 300) {
                static bool p = false; p = !p;
                targetFreq = p ? 30000 : 0;
                if(p) tone(BUZZER_PIN, (unsigned int)targetFreq); // Fixed: Added (unsigned int)
                else noTone(BUZZER_PIN);
                lastTick = now;
            }
            break;
        case 2: // Shock
            if (now - lastTick > 50) {
                targetFreq = (targetFreq == 40000) ? 45000 : 40000;
                tone(BUZZER_PIN, (unsigned int)targetFreq); // Fixed: Added (unsigned int)
                lastTick = now;
            }
            break;
        case 3: // Manual Slider
            targetFreq = manualFreq;
            tone(BUZZER_PIN, (unsigned int)targetFreq); // Fixed: Added (unsigned int)
            break;
    }
}

// --- WEB UI (PROGMEM) ---
const char UI_HTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang='en'>
<head>
    <meta charset='UTF-8'>
    <meta name='viewport' content='width=device-width, initial-scale=1.0'>
    <title>TITAN V9 | GODZILLA</title>
    <style>
        @import url('https://fonts.googleapis.com/css2?family=Rajdhani:wght@500;700&family=Space+Mono&display=swap');
        :root { --bg: #020617; --panel: rgba(15, 23, 42, 0.8); --neon: #00f6ff; --danger: #f43f5e; --text: #f1f5f9; }
        body { background: var(--bg); color: var(--text); font-family: 'Rajdhani', sans-serif; margin: 0; padding: 15px; overflow-x: hidden; }
        .glass { background: var(--panel); backdrop-filter: blur(15px); border: 1px solid rgba(0, 246, 255, 0.15); border-radius: 20px; padding: 20px; box-shadow: 0 10px 40px rgba(0,0,0,0.6); margin-bottom: 20px; }
        header { display: flex; justify-content: space-between; align-items: center; border-bottom: 1px solid rgba(0,246,255,0.2); padding-bottom: 10px; margin-bottom: 20px; }
        h1 { margin: 0; color: var(--neon); text-shadow: 0 0 15px var(--neon); font-size: 1.8rem; }
        
        /* Translate & Clock */
        #trans-btn { background: var(--neon); color: #000; border: none; padding: 4px 12px; border-radius: 20px; font-weight: 700; cursor: pointer; font-size: 0.8rem; transition: 0.3s; }
        #trans-btn:hover { transform: scale(1.1); box-shadow: 0 0 15px var(--neon); }

        .v-display { background: #000; border: 1px solid #334155; border-radius: 12px; padding: 15px; font-family: 'Space Mono', monospace; position: relative; }
        .data-row { display: flex; justify-content: space-between; margin-bottom: 8px; font-size: 1rem; }
        .val { color: var(--neon); } .val-d { color: var(--danger); }
        
        /* Slider Section */
        .slider-box { display: flex; align-items: center; gap: 15px; margin-top: 20px; background: rgba(0,0,0,0.3); padding: 15px; border-radius: 15px; }
        input[type=range] { flex-grow: 1; accent-color: var(--neon); cursor: pointer; }
        .step-btn { background: #1e293b; border: 1px solid var(--neon); color: var(--neon); width: 40px; height: 40px; border-radius: 50%; font-size: 1.5rem; cursor: pointer; display: flex; align-items: center; justify-content: center; }
        .step-btn:active { background: var(--neon); color: #000; }

        /* Grid Layout */
        .main-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(320px, 1fr)); gap: 20px; }
        .btn-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; margin-top: 10px; }
        button.mode-btn { background: #0f172a; border: 1px solid #334155; color: var(--text); padding: 15px; border-radius: 12px; font-weight: 700; cursor: pointer; font-family: 'Rajdhani'; font-size: 1rem; }
        button.active { background: var(--neon); color: #000; box-shadow: 0 0 20px rgba(0,246,255,0.5); border: none; }
        
        /* Terminal */
        .terminal { background: #000; height: 160px; border-radius: 12px; padding: 15px; font-family: 'Space Mono', monospace; font-size: 0.85rem; color: #94a3b8; overflow: hidden; border: 1px solid #1e293b; }
        .log-ln { margin-bottom: 6px; border-left: 2px solid var(--neon); padding-left: 10px; animation: slide 0.4s ease-out; }
        @keyframes slide { from { opacity: 0; transform: translateY(10px); } to { opacity: 1; transform: translateY(0); } }
        canvas { width: 100%; height: 100px; border-radius: 8px; margin-top: 10px; background: #000; }
    </style>
</head>
<body>
    <header>
        <div>
            <h1>TITAN GODZILLA V9</h1>
            <div style='display:flex; align-items:center; gap:10px; margin-top:5px;'>
                <button id='trans-btn' onclick='toggleLang()'>BN</button>
                <span id='clock' style='color:#64748b; font-size:0.9rem;'>00:00:00</span>
            </div>
        </div>
        <div style='text-align:right'>
            <div style='color:var(--neon); font-weight:bold; font-size:0.9rem;' id='l-act'>LINK ACTIVE</div>
            <div id='rssi' style='color:#64748b; font-size:0.8rem;'>-60 dBm</div>
        </div>
    </header>

    <div class='main-grid'>
        <div class='glass'>
            <h3 id='t1' style='margin:0 0 15px 0; color:#94a3b8;'>TELEMETRY DATA</h3>
            <div class='v-display'>
                <div class='data-row'><span id='m1'>ESP Core:</span><span class='val' id='vin'>0.00 V</span></div>
                <div class='data-row'><span id='m2'>System Load:</span><span class='val' id='sys-a'>0 mA</span></div>
                <div class='data-row'><span id='m3'>Transducer Out:</span><span class='val-d' id='tv'>0.00 V</span></div>
                <div class='data-row'><span id='m4'>T-Load:</span><span class='val-d' id='ta'>0 mA</span></div>
                <hr style='border:0; border-top:1px solid #1e293b;'>
                <div class='data-row' style='font-size:1.3rem;'><span id='m5'>Frequency:</span><span class='val' id='freq'>0 Hz</span></div>
            </div>
            <canvas id='wave'></canvas>
            
            <div class='slider-box'>
                <button class='step-btn' onclick='step(-1000)'>-</button>
                <input type='range' id='f-slider' min='1000' max='1000000' step='1000' oninput='updateManual(this.value)'>
                <button class='step-btn' onclick='step(1000)'>+</button>
            </div>
            <center id='m6' style='margin-top:10px; color:var(--neon);'>MANUAL FREQ CONTROL (1kHz - 1MHz)</center>
        </div>

        <div style='display:flex; flex-direction:column;'>
            <div class='glass'>
                <h3 id='t2' style='margin:0 0 15px 0; color:#94a3b8;'>COMBAT MODES</h3>
                <div class='btn-grid'>
                    <button id='b0' class='mode-btn' onclick='setM(0)'>RANDOMIZER</button>
                    <button id='b1' class='mode-btn' onclick='setM(1)'>PULSE</button>
                    <button id='b2' class='mode-btn' onclick='setM(2)'>SHOCK</button>
                    <button id='b3' class='mode-btn' onclick='setM(3)'>MANUAL SLIDER</button>
                </div>
            </div>
            <div class='glass' style='flex-grow:1;'>
                <h3 id='t3' style='margin:0 0 15px 0; color:#94a3b8;'>GODZILLA TERMINAL</h3>
                <div class='terminal' id='logs'></div>
            </div>
        </div>
    </div>

    <script>
        let isBN = false; let liveF = 0; let liveM = 0; let off = 0;
        const canvas = document.getElementById('wave'); const ctx = canvas.getContext('2d');

        function toggleLang() {
            isBN = !isBN;
            document.getElementById('trans-btn').innerText = isBN ? "EN" : "BN";
            document.getElementById('t1').innerText = isBN ? "টেলিমেট্রি ডেটা" : "TELEMETRY DATA";
            document.getElementById('m1').innerText = isBN ? "ইএসপি কোর:" : "ESP Core:";
            document.getElementById('m2').innerText = isBN ? "সিস্টেম লোড:" : "System Load:";
            document.getElementById('m3').innerText = isBN ? "আউটপুট ভোল্ট:" : "Transducer Out:";
            document.getElementById('m4').innerText = isBN ? "টি-লোড:" : "T-Load:";
            document.getElementById('m5').innerText = isBN ? "ফ্রিকোয়েন্সি:" : "Frequency:";
            document.getElementById('m6').innerText = isBN ? "ম্যানুয়াল কন্ট্রোল (১kHz - ১MHz)" : "MANUAL FREQ CONTROL (1kHz - 1MHz)";
            document.getElementById('t2').innerText = isBN ? "অ্যাকশন মোড" : "COMBAT MODES";
            document.getElementById('b0').innerText = isBN ? "র‍্যান্ডোমাইজার" : "RANDOMIZER";
            document.getElementById('b1').innerText = isBN ? "পালস মোড" : "PULSE";
            document.getElementById('b2').innerText = isBN ? "শক মোড" : "SHOCK";
            document.getElementById('b3').innerText = isBN ? "ম্যানুয়াল স্লাইডার" : "MANUAL SLIDER";
            document.getElementById('t3').innerText = isBN ? "গডজিলা টার্মিনাল" : "GODZILLA TERMINAL";
            document.getElementById('l-act').innerText = isBN ? "লিঙ্ক সচল" : "LINK ACTIVE";
        }

        function draw() {
            ctx.clearRect(0,0,canvas.width,canvas.height); ctx.beginPath(); ctx.strokeStyle='#00f6ff'; ctx.lineWidth=2;
            let a = liveM==0?0:30; let fM = liveF==0?0.01:(liveF/15000);
            for(let i=0; i<canvas.width; i++){
                let y = 50 + Math.sin(i*0.05*fM + off)*a; ctx.lineTo(i,y);
            }
            ctx.stroke(); off+=0.25; requestAnimationFrame(draw);
        }

        async function update() {
            try {
                const r = await fetch('/api'); const d = await r.json();
                document.getElementById('vin').innerText = d.vin.toFixed(2)+' V';
                document.getElementById('sys-a').innerText = d.ea.toFixed(0)+' mA';
                document.getElementById('tv').innerText = d.tv.toFixed(2)+' V';
                document.getElementById('ta').innerText = d.ta.toFixed(0)+' mA';
                document.getElementById('freq').innerText = d.f+' Hz';
                document.getElementById('rssi').innerText = d.rssi+' dBm';
                liveF = d.f; liveM = d.m;
                document.querySelectorAll('.mode-btn').forEach(b=>b.classList.remove('active'));
                document.getElementById('b'+d.m).classList.add('active');
                let h = ''; d.l.forEach(l=>{if(l) h+=`<div class='log-ln'>> ${l}</div>`});
                document.getElementById('logs').innerHTML = h;
            } catch(e){}
        }

        function setM(m){ fetch('/mode?m='+m); }
        function updateManual(v){ fetch('/setF?f='+v); }
        function step(s){ let i = document.getElementById('f-slider'); i.value = parseInt(i.value)+s; updateManual(i.value); }

        window.onload = () => { canvas.width=canvas.parentElement.clientWidth; draw(); setInterval(update, 1000); 
            setInterval(()=>{document.getElementById('clock').innerText = new Date().toLocaleTimeString();},1000); };
    </script>
</body>
</html>
)=====";

// --- SERVER HANDLERS ---
void handleAPI() {
    String json = "{";
    json += "\"vin\":" + String(espVin) + ",\"ea\":" + String(espCurrent) + ",";
    json += "\"tv\":" + String(transVolt) + ",\"ta\":" + String(transCurrent) + ",";
    json += "\"f\":" + String(targetFreq) + ",\"m\":" + String(currentMode) + ",";
    json += "\"rssi\":" + String(WiFi.RSSI()) + ",\"l\":[";
    for(int i=0; i<6; i++) { json += "\"" + systemLog[i] + "\"" + (i<5?",":""); }
    json += "]}";
    server.send(200, "application/json", json);
}

void setup() {
    Serial.begin(115200);
    pinMode(BUZZER_PIN, OUTPUT);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    configTime(21600, 0, "pool.ntp.org");
    ArduinoOTA.begin();
    
    server.on("/", [](){ server.send(200, "text/html", UI_HTML); });
    server.on("/api", handleAPI);
    server.on("/mode", [](){ currentMode = server.arg("m").toInt(); addLog("Mode Change: " + String(currentMode)); server.send(200); });
    server.on("/setF", [](){ manualFreq = server.arg("f").toInt(); addLog("Manual Freq: " + String(manualFreq) + "Hz"); server.send(200); });
    server.begin();
}

void loop() {
    server.handleClient();
    ArduinoOTA.handle();
    generateSignal();
    
    static unsigned long t = 0;
    if(millis() - t > 1000) {
        calculateTelemetry();
        // Auto-Schedule 4PM-8AM logic
        time_t now = time(nullptr); struct tm* tm = localtime(&now);
        if((tm->tm_hour >= 16 || tm->tm_hour < 8) && !isAutoScheduled) {
            currentMode = 0; isAutoScheduled = true; addLog("Auto-Night Mode Active");
        } else if(tm->tm_hour >= 8 && tm->tm_hour < 16 && isAutoScheduled) {
            currentMode = 3; isAutoScheduled = false; noTone(BUZZER_PIN); addLog("Day Standby");
        }
        t = millis();
    }
}