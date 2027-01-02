#include "webdiag.h"
#include "config.h"
#include "net.h"
#include <Arduino.h>
#include <string.h>
#if WIFI_ENABLE
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoOTA.h>
#include <DNSServer.h>
#include <Update.h>
#include "bandtest.h"
#include "bands.h"
#include "pa.h"
#endif

#if WIFI_ENABLE
static WebServer s_srv(80);
static DNSServer s_dns;
static bool      s_dnsOn = false;
static bool      s_otaStarted = false;
static bool      s_wdBegun = false;
static uint32_t  s_hits = 0;
static float     s_tempC = 0.0f;
static bool      s_tempOk = false;
static float     s_hsC = 0.0f;              /* radiator (NTC) */
static bool      s_hsOk = false;
static bool      s_otaWwwOk = false;

uint32_t wd_hits() { return s_hits; }

void wd_setTemp(float t, bool ok)  { s_tempC = t; s_tempOk = ok; }
void wd_setTemp2(float t, bool ok) { s_hsC = t;   s_hsOk = ok; }

static char s_log[WEB_LOG_LINES][WEB_LOG_LEN];
static int  s_logHead  = 0;
static int  s_logCount = 0;

void wd_log(const char* fmt, ...) {
    char line[WEB_LOG_LEN];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
#if SERIAL_DEBUG
    Serial.printf("L: %s\r\n", line);
#endif
    if (s_logCount < WEB_LOG_LINES) s_logCount++;
    strlcpy(s_log[s_logHead], line, WEB_LOG_LEN);
    s_logHead = (s_logHead + 1) % WEB_LOG_LINES;
}

static String logDump() {
    String out;
    int start = (s_logHead - s_logCount + WEB_LOG_LINES) % WEB_LOG_LINES;
    for (int i = 0; i < s_logCount; ++i)
        out += String(s_log[(start + i) % WEB_LOG_LINES]) + "\n";
    return out;
}

/* ---------------------------- strony WWW ------------------------------- */
static const char PAGE_DASH[] = R"HTML(<!DOCTYPE html><html lang=pl><head><meta charset=utf-8>
<meta name=viewport content='width=device-width,initial-scale=1'>
<title>HF-PA 70 W &mdash; panel</title>
<style>
:root{--card:#0e1c2e;--card2:#142840;--edge:#1d3c58;--acc:#2dd4e8;--txt:#eaf4ff;--mut:#8fa9c4;--ok:#2ee06a;--warn:#ffb020;--bad:#ff4d5e}
*{box-sizing:border-box}
body{margin:0;min-height:100vh;background:#070d16;background-image:radial-gradient(900px 520px at 15% -10%,#0e2c44 0,#070d16 62%);color:var(--txt);font:15px/1.45 system-ui,-apple-system,Segoe UI,Roboto,Arial,sans-serif}
.wrap{max-width:1020px;margin:0 auto;padding:18px 16px 40px}
header{display:flex;align-items:center;gap:14px;flex-wrap:wrap;margin-bottom:16px}
h1{margin:0;font-size:19px;font-weight:700}
h1 em{display:block;font-style:normal;font-size:11.5px;letter-spacing:.12em;text-transform:uppercase;color:var(--mut);font-weight:600;margin-top:3px}
.hdr-r{margin-left:auto;display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.pill{font-size:12.5px;font-weight:700;letter-spacing:.04em;padding:6px 12px;border-radius:999px;border:1px solid var(--edge);color:var(--mut);white-space:nowrap}
.pill.red{color:#ff5e6e;border-color:#5c1d27;background:#1b0a10}
.pill.acc{color:var(--acc);border-color:#1d4a5c;background:#0a1e28}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:14px}
.card{background:linear-gradient(180deg,var(--card2) 0,var(--card) 46%);border:1px solid var(--edge);border-radius:16px;padding:14px 16px 16px;box-shadow:0 8px 22px rgba(0,0,0,.28)}
.card h2{margin:0 0 10px;font-size:11.5px;letter-spacing:.14em;text-transform:uppercase;color:var(--mut);font-weight:700;display:flex;align-items:center;gap:8px}
.card h2:before{content:"";width:3px;height:13px;border-radius:2px;background:var(--acc)}
.big{font-size:34px;font-weight:700;letter-spacing:-.5px;line-height:1.1}
.big small{font-size:15px;font-weight:600;color:var(--mut);margin-left:4px}
.big.sm{font-size:25px}
.trow{display:flex;align-items:baseline;justify-content:space-between;gap:10px}
.tl{font-size:11.5px;letter-spacing:.09em;text-transform:uppercase;color:var(--mut);font-weight:700}
.tl small{font-size:10.5px;color:#5b7691;letter-spacing:.06em}
.sub{font-size:12.5px;color:var(--mut);margin-top:6px}
.row{display:flex;justify-content:space-between;gap:10px;padding:5px 0;font-size:14px;border-bottom:1px solid rgba(29,60,88,.55)}
.row:last-child{border-bottom:0}
.row span:first-child{color:var(--mut)}
.row span:last-child{font-weight:600;text-align:right;word-break:break-all}
.btns{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}
button,a.btn{font:inherit;font-size:13.5px;font-weight:600;padding:8px 12px;border-radius:10px;border:1px solid var(--edge);background:#12283c;color:var(--txt);cursor:pointer;text-decoration:none;transition:.15s}
button:hover,a.btn:hover{background:#1a3a56;border-color:#2a5c80}
button.p{border-color:#1f6a7c;background:#0e3a48;color:#8ceaf6}
button.p:hover{background:#124e60}
button.w{border-color:#6b4a12;background:#2a1d06;color:#ffc65c}
button.d{border-color:#5c1d27;background:#25101a;color:#ff8a97}
.note{font-size:12px;color:var(--mut);line-height:1.5;margin-top:10px}
.warn{font-size:12px;color:var(--warn);line-height:1.5;margin-top:10px}
.bar{height:9px;border-radius:999px;background:#08192a;border:1px solid #17324a;margin-top:14px;overflow:hidden}
.bar i{display:block;height:100%;width:0;border-radius:999px;background:var(--ok);transition:width .4s,background .4s}
label{display:block;font-size:11.5px;letter-spacing:.09em;text-transform:uppercase;color:var(--mut);font-weight:600;margin:12px 0 5px}
input{width:100%;padding:10px 12px;border-radius:10px;border:1px solid var(--edge);background:#0a1725;color:var(--txt);font:inherit;font-size:14px}
input::placeholder{color:#5b7691}
input:focus{outline:0;border-color:var(--acc);box-shadow:0 0 0 3px rgba(45,212,232,.14)}
.f2{display:grid;grid-template-columns:1fr 1fr;gap:0 14px}
@media(max-width:520px){.f2{grid-template-columns:1fr}}
.fa{display:flex;gap:12px;align-items:center;flex-wrap:wrap;margin-top:16px}
.fa .note{margin:0}
pre#log{scrollbar-width:thin;scrollbar-color:#21465f #081220;margin:0;font:12.5px/1.5 ui-monospace,Consolas,monospace;color:#a6e8a6;background:#081220;border:1px solid #14283c;border-radius:10px;padding:10px;height:180px;overflow:auto;white-space:pre-wrap;word-break:break-all}
</style></head><body><div class=wrap>
<header>
 <h1>Wzmacniacz liniowy KF 70 W<em>hf_pa_controller &middot; panel sterowania</em></h1>
 <div class=hdr-r>
  <span class="pill red">WYST. 1&ndash;5 W</span>
  <span class="pill acc" id=p_net>&mdash;</span>
 </div>
</header>

<div class=grid>
 <div class=card>
  <h2>Temperatury</h2>
  <div class=trow><div class=tl>Radiator <small>NTC</small></div>
   <div class="big sm"><span id=h_num style="color:var(--mut)">--</span><small>&deg;C</small></div></div>
  <div class=bar><i id=h_bar></i></div>
  <div class=trow style="margin-top:14px"><div class=tl>Wnętrze <small>DS3231</small></div>
   <div class="big sm"><span id=t_num style="color:var(--mut)">--</span><small>&deg;C</small></div></div>
  <div class=bar><i id=t_bar></i></div>
  <div class=sub id=t_sub>progi: radiator 65/80 °C &middot; wnętrze 45/60 °C</div>
 </div>

 <div class=card>
  <h2>Filtr LPF</h2>
  <div class="big sm" id=f_val>&mdash;</div>
  <div class=sub id=f_sub>&mdash;</div>
  <div class=btns>
   <button onclick="cmd('filt&i=0')">F0 80m</button>
   <button onclick="cmd('filt&i=1')">F1 40m</button>
   <button onclick="cmd('filt&i=2')">F2 20/17m</button>
   <button onclick="cmd('filt&i=3')">F3 15/10m</button>
   <button class=p onclick="cmd('filt&i=auto')">AUTO</button>
   <button class=w onclick="cmd('filt&i=off')">OFF</button>
  </div>
 </div>

 <div class=card>
  <h2>System</h2>
  <div class=row><span>IP</span><span id=s_ip>&mdash;</span></div>
  <div class=row><span>Sieć WiFi</span><span id=s_ssid>&mdash;</span></div>
  <div class=row><span>Uptime</span><span id=s_up>&mdash;</span></div>
  <div class=row><span>Firmware</span><span>v@@FW@@</span></div>
  <div class=btns>
   <a class=btn href="/ota">Firmware (OTA)</a>
   <a class=btn href="/config">Konfiguracja</a>
   <button class=d onclick="if(confirm('Restart urzadzenia?'))cmd('reboot')">Restart</button>
  </div>
 </div>


 <div class=card style="grid-column:1/-1">
  <h2>WiFi &mdash; konfiguracja</h2>
  <form method=post action=/save>
   <div class=f2>
    <div><label>SSID 1 &middot; sieć główna</label><input name=ssid value="@@SSID1@@" maxlength=32 placeholder="nazwa sieci"></div>
    <div><label>Hasło 1</label><input name=pass type=password maxlength=64 placeholder="••••••••"></div>
    <div><label>SSID 2 &middot; zapasowa (opcjonalnie)</label><input name=ssid2 value="@@SSID2@@" maxlength=32 placeholder="nazwa sieci"></div>
    <div><label>Hasło 2</label><input name=pass2 type=password maxlength=64 placeholder="••••••••"></div>
   </div>
   <div class=fa>
    <button class=p type=submit>Zapisz i połącz</button>
    <span class=note>Hasło zostaw puste tylko dla sieci otwartej. Po zapisie moduł przełączy się na nową sieć &mdash; strona odświeży się za 5 s.</span>
   </div>
  </form>
 </div>
 <div class=card>
  <h2>Testy</h2>
  <div class=sub id=ts>brak aktywnego testu</div>
  <div class=btns>
   <button class=w onclick="if(confirm('UWAGA!\n\nTest przełącza przekaźniki filtrów LPF co 1,5 s.\nWykonuj TYLKO z anteną lub sztucznym obciążeniem (dummy load)!\n\nUruchomić?'))cmd('bandtest')">Test pasm (AUTO)</button>
   <button class=w onclick="if(confirm('UWAGA!\n\nTest klika kolejno przekaźnikami K1..K4 (0,6 s ON / 0,3 s OFF).\nTylko z anteną lub dummy load!\n\nUruchomić?'))cmd('filttest')">Test przekaźników</button>
   <button class=d onclick="cmd('bandtest_stop');cmd('filttest_stop')">STOP</button>
  </div>
  <div class=warn>Testy przełączają obciążenie wzmacniacza &mdash; tylko z anteną lub sztucznym obciążeniem.</div>
 </div>

 <div class=card>
  <h2>Logika filtrów</h2>
  <div class=row><span>Poziom aktywny</span><span id=i_val>&mdash;</span></div>
  <div class=note>Płytka XF-LPF-HF ściąga cewkę do masy (LOW). Z driverem BC547: GPIO HIGH = przekaźnik ON.</div>
  <div class=btns><button onclick="toggleInv()">Odwróć logikę</button></div>
 </div>

 <div class=card style="grid-column:1/-1">
  <h2>Log</h2>
  <pre id=log></pre>
 </div>
</div>
</div>
<script>
var S={inv:0},FL=['F0 80m','F1 40m','F2 20/17m','F3 15/10m'];
function $(i){return document.getElementById(i)}
function cmd(a){fetch('/cmd?action='+a).then(function(){poll()})}
function toggleInv(){cmd('filtinv&v='+(S.inv?0:1))}
function tv(k,bar,t,ok,warn,alarm,span){
 var n=$(k+'_num'),b=$(bar);
 if(!ok){n.textContent='--';n.style.color='var(--mut)';b.style.width='0';return;}
 n.textContent=t.toFixed(1).replace('.',',');
 var c=(t>=alarm)?'var(--bad)':((t>=warn)?'var(--warn)':'var(--ok)');
 n.style.color=c;
 b.style.width=Math.max(0,Math.min(100,t/span*100))+'%';b.style.background=c;
}
function fmtUp(s){var h=Math.floor(s/3600),m=Math.floor(s/60)%60;return (h?h+' h ':'')+m+' min'}
function poll(){
 fetch('/status').then(function(r){return r.json()}).then(function(s){
  S=s;
  $('p_net').textContent=(s.ap?'AP ':'')+s.ip;
  $('s_ip').textContent=s.ip||'--';
  $('s_ssid').textContent=s.ssid||'--';
  $('s_up').textContent=fmtUp(s.up);
  tv('t','t_bar',s.t,s.tok,45,60,80);
  tv('h','h_bar',s.hs,s.hsok,65,80,100);
  if(s.filt>=0){$('f_val').textContent=FL[s.filt];$('f_sub').textContent=s.fhold?'HOLD z panelu — kliknij AUTO':'wg pasma';}
  else{$('f_val').textContent='OFF';$('f_sub').textContent=s.fhold?'OFF z panelu — kliknij AUTO':'--';}
  $('f_sub').style.color=s.fhold?'var(--warn)':'var(--mut)';
  var t=[];if(s.test)t.push('TEST PASM '+(s.band!='-'?s.band:''));if(s.ftest)t.push('TEST PRZEKAŹNIKÓW');
  $('ts').textContent=t.length?t.join(' · '):'brak aktywnego testu';
  $('ts').style.color=t.length?'var(--warn)':'var(--mut)';
  $('i_val').textContent=s.inv?'LOW (aktywny 0)':'HIGH (aktywny 1)';
 }).catch(function(){});
 fetch('/log').then(function(r){return r.text()}).then(function(t){
  var l=$('log');if(l.textContent!==t){l.textContent=t;l.scrollTop=l.scrollHeight;}}).catch(function(){});
}
poll();setInterval(poll,2000);
</script></body></html>)HTML";

static void htmlEsc(String &dst, const char* src) {
    for (const char* p = src; p && *p; ++p) {
        switch (*p) {
            case '<':  dst += "&lt;"; break;
            case '>':  dst += "&gt;"; break;
            case '&':  dst += "&amp;"; break;
            case '"':  dst += "&quot;"; break;
            default:   dst += *p; break;
        }
    }
}

static String pageCfg() {
    String s;
    s.reserve(2400);
    s += F("<!DOCTYPE html><html><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>");
    s += F("<title>Wzmacniacz Liniowy KF 70W</title><style>");
    s += F("body{background:#0c1420;color:#eaf4ff;font-family:Segoe UI,Arial,sans-serif;margin:0}");
    s += F("header{background:#0f2438;border-bottom:2px solid #145666;padding:12px 16px;font-size:17px;font-weight:bold}");
    s += F(".wrap{max-width:520px;margin:0 auto;padding:16px}");
    s += F(".card{background:#0c1c2e;border:1px solid #1b3b58;border-radius:12px;padding:16px;margin-bottom:14px}");
    s += F("label{display:block;margin:12px 0 4px;color:#bad0e6;font-size:13px}");
    s += F("input{width:100%;box-sizing:border-box;padding:10px;border-radius:8px;border:1px solid #3a4f6a;background:#101a26;color:#eaf4ff;font-size:15px}");
    s += F("button{margin-top:16px;width:100%;padding:12px;border-radius:8px;border:0;background:#2dd4e8;color:#05202a;font-size:16px;font-weight:bold}");
    s += F(".note{font-size:12px;color:#8fa3b8;line-height:1.55;margin-top:12px}code{background:#1b2b3c;padding:1px 5px;border-radius:4px}");
    s += F("a.btn,button.btn{display:inline-block;width:auto;padding:9px 14px;border-radius:8px;border:0;background:#2dd4e8;color:#05202a;text-decoration:none;font-weight:bold;font-size:14px;margin:8px 8px 0 0;cursor:pointer}");
    s += F(".warn{color:#ffb400;font-size:13px;line-height:1.5;margin-top:8px}a{color:#2dd4e8}</style></head><body>");
    s += F("<header>Wzmacniacz Liniowy KF 70W &mdash; konfiguracja</header><div class=wrap>");

    s += F("<div class=card><b>Stan:</b> "); s += net_status();
    s += F(" &nbsp; <b>IP:</b> "); s += net_ip(); s += F("</div>");

    s += F("<div class=card><form method=post action=/save>");
    s += F("<b>Siec 1 (glowna)</b>");
    s += F("<label>Nazwa Twojej sieci WiFi (SSID)</label>");
    s += F("<input name=ssid value=\""); htmlEsc(s, net_ssid()); s += F("\" maxlength=32>");
    s += F("<label>Haslo WiFi</label><input name=pass type=password maxlength=64>");
    s += F("<div style='border:0;border-top:1px solid #1b3b58;margin:16px 0'></div>");
    s += F("<b>Siec 2 (zapasowa &mdash; opcjonalna)</b>");
    s += F("<label>Nazwa drugiej sieci WiFi (SSID)</label>");
    s += F("<input name=ssid2 value=\""); htmlEsc(s, net_ssid2()); s += F("\" maxlength=32>");
    s += F("<label>Haslo drugiej sieci WiFi</label><input name=pass2 type=password maxlength=64>");
    s += F("<button type=submit>Zapisz i polacz</button></form>");
    s += F("<div class=note>Urzadzenie probuje sieci 1, a gdy jej nie znajdzie &mdash; sieci 2 ");
    s += F("(proby naprzemiennie co 12 s). Po polaczeniu hotspot ");
    s += F("<b>"); s += AP_SSID; s += F("</b> zniknie z listy sieci, a panel bedzie pod adresem ");
    s += F("<code>http://&lt;IP z routera&gt;/</code>.</div></div>");

    s += F("<div class=card><b>Aktualizacja firmware przez WiFi (OTA)</b>");
    s += F("<div class=note>Plik <code>hf_pa_firmware_ota.bin</code> = <code>firmware.bin</code> z budowania (~1,2 MB). ");
    s += F("Nie wgrywaj tu scalonego <code>hf_pa_merged_ota.bin</code> (ten jest do USB od 0x0).</div>");
    s += F("<a class=btn href='/ota'>OTA &mdash; wgraj firmware</a></div>");

    s += F("<div class=card><b>Test: symulacja automatycznego przelaczania pasm</b>");
    s += F("<div class=warn><b>UWAGA!</b> Test przelacza przekazniki filtrow LPF (co 1,5 s kolejne pasmo). ");
    s += F("Przeprowadzaj go WYLACZNIE z podlaczona antena lub sztucznym obciazeniem (dummy load)!</div>");
    s += F("<button class=btn onclick=\"if(confirm('UWAGA! Test przelacza przekazniki pasm - tylko z antena lub sztucznym obciazeniem. Uruchomic?'))location='/cmd?action=bandtest'\">TEST PASM (AUTO)</button>");
    s += F("<button class=btn onclick=\"location='/cmd?action=bandtest_stop'\">STOP TESTU</button></div>");

    s += F("<div class=card><b>Test: przekazniki filtrow LPF (klikanie pojedynczo)</b>");
    s += F("<div class=warn><b>UWAGA!</b> Test klika kolejno K1..K4 (0,6 s ON / 0,3 s OFF). ");
    s += F("Wykonuj WYLACZNIE z podlaczona antena lub sztucznym obciazeniem (dummy load)!</div>");
    s += F("<button class=btn onclick=\"if(confirm('UWAGA! Test klika przekaznikami filtrow - tylko z antena lub sztucznym obciazeniem. Uruchomic?'))location='/cmd?action=filttest'\">TEST PRZEKAZNIKOW</button>");
    s += F("<button class=btn onclick=\"location='/cmd?action=filttest_stop'\">STOP</button></div>");

    s += F("<div class=card><a class=btn href='/dash'>Panel (kafelki)</a>");
    s += F("<a class=btn href='/log'>&rarr; Log diagnostyczny</a></div>");
    s += F("</div></body></html>");
    return s;
}

static String pageSaved(const String &ssid, const String &ssid2) {
    String s;
    s.reserve(1200);
    s += F("<!DOCTYPE html><html lang=pl><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>");
    s += F("<meta http-equiv=refresh content='5;url=/'>");
    s += F("<title>Zapisano</title><style>");
    s += F("body{margin:0;min-height:100vh;display:flex;align-items:center;justify-content:center;padding:20px;box-sizing:border-box;");
    s += F("background:#070d16;background-image:radial-gradient(900px 520px at 15% -10%,#0e2c44 0,#070d16 62%);");
    s += F("color:#eaf4ff;font:15px/1.5 system-ui,-apple-system,Segoe UI,Roboto,Arial,sans-serif}");
    s += F(".card{max-width:520px;background:linear-gradient(180deg,#142840 0,#0e1c2e 46%);border:1px solid #1d3c58;");
    s += F("border-radius:16px;padding:22px 24px;box-shadow:0 8px 22px rgba(0,0,0,.3)}");
    s += F("h2{margin:0 0 12px;font-size:20px;color:#2ee06a}p{margin:8px 0;font-size:14px}");
    s += F("b{color:#2dd4e8}.m{color:#8fa9c4;font-size:12.5px}.ic{display:inline-block;width:34px;height:34px;line-height:34px;");
    s += F("text-align:center;border-radius:50%;background:#0a1c12;border:1px solid #1d5c39;color:#2ee06a;font-size:18px;margin-bottom:10px}");
    s += F("</style></head><body><div class=card><div class=ic>&#10003;</div>");
    s += F("<h2>Zapisano konfigurację</h2><p>Łączę z siecią <b>");
    htmlEsc(s, ssid.length() ? ssid.c_str() : "(brak)");
    s += F("</b>");
    if (ssid2.length()) {
        s += F(", a w razie braku zasięgu z <b>");
        htmlEsc(s, ssid2.c_str());
        s += F("</b>");
    }
    s += F("...</p><p>Jeśli się połączy &mdash; hotspot <b>");
    s += AP_SSID;
    s += F("</b> zniknie, a panel będzie pod adresem IP z routera.</p>");
    s += F("<p class=m>Strona odświeży się za 5 s.</p></div></body></html>");
    return s;
}

/* ------------------------- OTA z przegladarki -------------------------- */
static String pageOta() {
    String s;
    s.reserve(1700);
    s += F("<!DOCTYPE html><html><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>");
    s += F("<title>OTA - firmware</title><style>");
    s += F("body{background:#0c1420;color:#eaf4ff;font-family:Segoe UI,Arial,sans-serif;margin:0}");
    s += F(".wrap{max-width:520px;margin:0 auto;padding:16px}");
    s += F(".card{background:#0c1c2e;border:1px solid #1b3b58;border-radius:12px;padding:16px;margin-bottom:14px}");
    s += F("input[type=file]{width:100%;box-sizing:border-box;padding:10px;border-radius:8px;border:1px solid #3a4f6a;background:#101a26;color:#eaf4ff}");
    s += F("button{margin-top:14px;width:100%;padding:12px;border-radius:8px;border:0;background:#2dd4e8;color:#05202a;font-size:16px;font-weight:bold}");
    s += F(".warn{color:#ffb400;font-size:13px;line-height:1.5;margin-top:8px}");
    s += F(".note{font-size:12px;color:#8fa3b8;line-height:1.55;margin-top:10px}");
    s += F("a{color:#2dd4e8}code{background:#1b2b3c;padding:1px 5px;border-radius:4px}");
    s += F("</style></head><body><div class=wrap>");
    s += F("<div class=card><b>Wgrywanie firmware przez WiFi (OTA)</b>");
    s += F("<div class=note>Plik: <code>hf_pa_firmware_ota.bin</code> &mdash; to <code>firmware.bin</code> z budowania (~1,2 MB). ");
    s += F("NIE wgrywaj tu pliku scalonego <code>hf_pa_merged_ota.bin</code> (ten jest do USB od adresu 0x0).</div>");
    s += F("<form method=post action=/update enctype='multipart/form-data'>");
    s += F("<input type=file name=firmware accept='.bin' required>");
    s += F("<button type=submit>Wgraj firmware i zrestartuj</button></form>");
    s += F("<div class=warn><b>UWAGA:</b> nie odlaczaj zasilania i nie zamykaj strony w trakcie wgrywania ");
    s += F("(moze trwac 20-90 s). Po zapisie urzadzenie samo sie zrestartuje.</div></div>");
    s += F("<div class=card><div class=warn><b>Przypomnienie:</b> test przelaczania pasm (przekazniki LPF) ");
    s += F("wykonuj WYLACZNIE z podlaczona antena lub sztucznym obciazeniem (dummy load).</div></div>");
    s += F("<div class=card><a href='/'>wroc do panelu</a></div>");
    s += F("</div></body></html>");
    return s;
}

static String pageOtaResult(bool ok) {
    String s;
    s.reserve(900);
    s += F("<!DOCTYPE html><html><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>");
    s += F("<title>OTA</title><style>body{background:#0c1420;color:#eaf4ff;font-family:Segoe UI,Arial,sans-serif;margin:0;padding:24px}");
    s += F(".card{max-width:520px;margin:0 auto;background:#0c1c2e;border:1px solid #1b3b58;border-radius:12px;padding:18px}");
    s += F("b.ok{color:#2ee06a}b.err{color:#ff5a5a}a{color:#2dd4e8}</style></head><body><div class=card>");
    if (ok) {
        s += F("<h2><b class=ok>Firmware zapisany &#10003;</b></h2>");
        s += F("<p>Urzadzenie restartuje sie do nowego firmware <b>");
        s += FW_VERSION;
        s += F("</b>...</p><p style='color:#8fa3b8;font-size:13px'>Odswiez strone po ok. 10 s.</p>");
    } else {
        s += F("<h2><b class=err>Blad wgrywania</b></h2>");
        s += F("<p>Nie udalo sie zapisac firmware. Sprawdz plik (czy to <code>firmware.bin</code>, nie scalony bin) ");
        s += F("i sprobuj ponownie. Stary firmware pozostal aktywny.</p>");
        s += F("<p><a href='/ota'>wroc do OTA</a></p>");
    }
    s += F("</div></body></html>");
    return s;
}

/* --------------------- odroczony zapis WiFi z WWW ----------------------- */
static bool     s_savePending = false;
static uint32_t s_saveAt = 0;
static char     s_saveSsid[33]  = "";
static char     s_savePass[65]  = "";
static char     s_saveSsid2[33] = "";
static char     s_savePass2[65] = "";

/* --------------------------- start serwera ------------------------------ */
static String pageDash() {
    String s = PAGE_DASH;
    s.replace("@@FW@@", FW_VERSION);
    String e;
    htmlEsc(e, net_ssid());  s.replace("@@SSID1@@", e); e = "";
    htmlEsc(e, net_ssid2()); s.replace("@@SSID2@@", e);
    return s;
}

void wd_begin() {
    s_srv.on("/", HTTP_GET, []() {
        s_hits++;
        if (net_apActive()) s_srv.send(200, "text/html", pageCfg());
        else                s_srv.send(200, "text/html", pageDash());
    });
    s_srv.on("/dash", HTTP_GET, []() { s_hits++; s_srv.send(200, "text/html", pageDash()); });
    s_srv.on("/config", HTTP_GET, []() { s_hits++; s_srv.send(200, "text/html", pageCfg()); });
    s_srv.on("/save", HTTP_POST, []() {
        s_hits++;
        String ssid  = s_srv.arg("ssid");
        String pass  = s_srv.arg("pass");
        String ssid2 = s_srv.arg("ssid2");
        String pass2 = s_srv.arg("pass2");
        strlcpy(s_saveSsid,  ssid.c_str(),  sizeof(s_saveSsid));
        strlcpy(s_savePass,  pass.c_str(),  sizeof(s_savePass));
        strlcpy(s_saveSsid2, ssid2.c_str(), sizeof(s_saveSsid2));
        strlcpy(s_savePass2, pass2.c_str(), sizeof(s_savePass2));
        s_saveAt = millis() + 500;
        s_savePending = true;
        s_srv.send(200, "text/html", pageSaved(ssid, ssid2));
    });
    s_srv.on("/log", HTTP_GET, []() { s_hits++; s_srv.send(200, "text/plain", logDump()); });
    s_srv.on("/ota", HTTP_GET, []() { s_hits++; s_srv.send(200, "text/html", pageOta()); });
    s_srv.on("/update", HTTP_POST,
        []() {                                   /* po zakonczeniu wgrywania */
            s_hits++;
            bool ok = !Update.hasError() && s_otaWwwOk;
            s_srv.sendHeader("Connection", "close");
            s_srv.send(200, "text/html", pageOtaResult(ok));
            if (ok) {
                wd_log("OTA www: OK - restart");
                s_srv.client().setNoDelay(true);
                delay(150);
                s_srv.client().stop();
                ESP.restart();
            }
        },
        []() {                                   /* kolejne fragmenty pliku */
            HTTPUpload &up = s_srv.upload();
            if (up.status == UPLOAD_FILE_START) {
                s_otaWwwOk = false;
                wd_log("OTA www: start '%s'", up.filename.c_str());
                uint32_t maxSketch = ESP.getFreeSketchSpace() & 0xFFFFF000UL;
                if (!Update.begin(maxSketch, U_FLASH))
                    wd_log("OTA www: begin FAIL: %s (max=%u B)", Update.errorString(),
                           (unsigned)maxSketch);
            } else if (up.status == UPLOAD_FILE_WRITE) {
                if (!Update.hasError() &&
                    Update.write(up.buf, up.currentSize) != up.currentSize)
                    wd_log("OTA www: write FAIL: %s", Update.errorString());
            } else if (up.status == UPLOAD_FILE_END) {
                if (Update.end(true)) {
                    s_otaWwwOk = true;
                    wd_log("OTA www: zapisane %u B - OK", (unsigned)up.totalSize);
                } else {
                    wd_log("OTA www: end FAIL: %s", Update.errorString());
                }
            } else if (up.status == UPLOAD_FILE_ABORTED) {
                Update.abort();
                wd_log("OTA www: przerwane (bledy: %s)", Update.errorString());
            }
        });
    s_srv.on("/status", HTTP_GET, []() {
        s_hits++;
        int tb = bandTestBand();
        String j = String("{\"ip\":\"") + net_ip()
                 + "\",\"ssid\":\"" + net_ssid()
                 + "\",\"up\":" + String(millis() / 1000UL)
                 + ",\"ap\":" + String(net_apActive() ? 1 : 0)
                 + ",\"apClients\":" + String((int)net_apClients())
                 + ",\"test\":" + String(bandTestActive() ? 1 : 0)
                 + ",\"ftest\":" + String(filterTestActive() ? 1 : 0)
                 + ",\"filt\":" + String(filter_current() == 0xFF ? -1 : (int)filter_current())
                 + ",\"fhold\":" + String(filterHoldActive() ? 1 : 0)
                 + ",\"inv\":" + String(filter_activeLow() ? 1 : 0)
                 + ",\"t\":" + String(s_tempC, 1)
                 + ",\"tok\":" + String(s_tempOk ? 1 : 0)
                 + ",\"hs\":" + String(s_hsC, 1)
                 + ",\"hsok\":" + String(s_hsOk ? 1 : 0)
                 + ",\"band\":\"" + String((tb >= 0 && tb < NUM_BANDS) ? BANDS[tb].name : "-") + "\"}";
        s_srv.send(200, "application/json", j);
    });
    s_srv.on("/cmd", HTTP_GET, []() {
        s_hits++;
        String a = s_srv.arg("action");
        if (a == "reboot") {
            s_srv.send(200, "text/plain", "ok\n");
            delay(100);
            ESP.restart();
        } else if (a == "bandtest") {
            bandTestStart();
            s_srv.send(200, "text/plain", "test pasm: START (tylko z antena / dummy load)\n");
        } else if (a == "bandtest_stop") {
            bandTestStop();
            s_srv.send(200, "text/plain", "test pasm: STOP\n");
        } else if (a == "filttest") {
            filterTestStart();
            s_srv.send(200, "text/plain", "test filtrow: START (tylko z antena / dummy load)\n");
        } else if (a == "filttest_stop") {
            filterTestStop();
            s_srv.send(200, "text/plain", "test filtrow: STOP\n");
        } else if (a == "filtinv") {
            bool v = (s_srv.arg("v").toInt() != 0);
            filter_setActiveLow(v);
            s_srv.send(200, "text/plain", v ? "aktywny LOW\n" : "aktywny HIGH\n");
        } else if (a == "filt") {
            String v = s_srv.arg("i");
            if (v == "auto") {
                filterHoldRelease();
                s_srv.send(200, "text/plain", "filtry: AUTO (wg pasma)\n");
            } else if (v == "off") {
                filterHold(-1);
                s_srv.send(200, "text/plain", "filtry: OFF (hold)\n");
            } else {
                int i = v.toInt();
                if (i >= 0 && i < FILTER_COUNT) {
                    filterHold(i);
                    s_srv.send(200, "text/plain", "filtr: HOLD (wlaczony na stale)\n");
                } else {
                    s_srv.send(400, "text/plain", "i=0..3, off albo auto\n");
                }
            }
        } else {
            s_srv.send(400, "text/plain", "bad cmd\n");
        }
    });
    s_srv.onNotFound([]() {
        s_hits++;
        if (net_apActive()) {                /* captive portal -> strona konfiguracji */
            s_srv.sendHeader("Location", String("http://") + net_ap_ip() + "/");
            s_srv.send(302, "text/plain", "");
        } else {
            s_srv.send(404, "text/plain", "not found\n");
        }
    });
    s_srv.begin();
    s_wdBegun = true;

    ArduinoOTA.setHostname("hf-pa-controller");
    ArduinoOTA.onStart([]() { wd_log("OTA: start"); });
    ArduinoOTA.onEnd([]() { wd_log("OTA: done"); });
    ArduinoOTA.onError([](ota_error_t e) { wd_log("OTA: blad %d", (int)e); });

    wd_log("WebDiag na porcie 80");
}

/* Po resecie WiFi (zmiana trybu AP <-> STA) stare gniazdo TCP moze byc martwe -
 * zamykamy je i otwieramy na nowo. */
void wd_netChanged() {
    if (!s_wdBegun) return;
    if (s_dnsOn) {
        s_dns.stop();
        s_dnsOn = false;
    }
    s_srv.stop();
    s_srv.begin();
    wd_log("web: gniazdo HTTP odtworzone");
}

void wd_loop() {
    /* portal w trybie AP: DNS przekierowuje wszystko na 192.168.4.1 */
    if (net_apActive()) {
        if (!s_dnsOn) {
            s_dns.start(53, "*", WiFi.softAPIP());
            s_dnsOn = true;
            wd_log("portal DNS -> %s", net_ap_ip());
        }
        s_dns.processNextRequest();
    } else if (s_dnsOn) {
        s_dns.stop();
        s_dnsOn = false;
        wd_log("portal AP OFF (STA ip=%s)", net_ip());
    }

    s_srv.handleClient();

    if (s_savePending && (int32_t)(millis() - s_saveAt) >= 0) {
        s_savePending = false;
        wd_log("WIFI-> %s / %s", s_saveSsid, s_saveSsid2);
        net_setCredentials2(s_saveSsid2, s_savePass2);
        net_setCredentials(s_saveSsid, s_savePass);
    }

    if (net_connected() && !s_otaStarted) {
        ArduinoOTA.begin();
        s_otaStarted = true;
        wd_log("OTA gotowe (port 3232)");
    }
    if (s_otaStarted) ArduinoOTA.handle();
}
#else
void wd_begin() {}
void wd_loop() {}
void wd_netChanged() {}
uint32_t wd_hits() { return 0; }
void wd_log(const char* fmt, ...) { (void)fmt; }
#endif
