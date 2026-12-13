// Webinterface: http://pongklok.local, bij een eigen naam http://pongklok-<naam>.local (of het IP-adres). Inloggen: admin + portalwachtwoord.

static PlatWebServer web(80);
static String page;                       // wordt in stukken verstuurd
static char webToken[9];                  // tegen formulieren van andere websites

static void flush_page(bool force) {
  if (page.length() > 1000 || (force && page.length())) { web.sendContent(page); page = ""; }
}
static void out(const __FlashStringHelper *s) { page += s; flush_page(false); }
static void out(const char *s)                { page += s; flush_page(false); }
static void out(long v)                       { page += String(v); }

static void out_esc(const char *s) {
  for (; *s; s++) {
    switch (*s) {
      case '&': page += F("&amp;"); break;
      case '<': page += F("&lt;"); break;
      case '>': page += F("&gt;"); break;
      case '"': page += F("&quot;"); break;
      case '\'': page += F("&#39;"); break;
      default: page += *s;
    }
  }
  flush_page(false);
}

static void option(long value, const __FlashStringHelper *label, long current) {
  out(F("<option value='")); out(value); out(value == current ? F("' selected>") : F("'>"));
  out(label); out(F("</option>"));
}

// kaart die altijd open staat
static void card(const __FlashStringHelper *id, const __FlashStringHelper *title) {
  out(F("<section id='")); out(id); out(F("'><h2>")); out(title); out(F("</h2>"));
}
static void card_end() { out(F("</section>")); }

// ingeklapt blok; info staat rechts in de titelregel
static void fold(const __FlashStringHelper *id, const __FlashStringHelper *title, const char *info) {
  out(F("<details id='")); out(id); out(F("'><summary>")); out(title); out(F("<i>")); out_esc(info); out(F("</i></summary>"));
}
static void fold_end() { out(F("</details>")); }

static void form_open(const __FlashStringHelper *action) {
  out(F("<form method='post' action='/")); out(action);
  out(F("'><input type='hidden' name='t' value='")); out(webToken); out(F("'>"));
}
static void form_end(const __FlashStringHelper *button) {
  out(F("<button>")); out(button); out(F("</button></form>"));
}

static void select_start(const __FlashStringHelper *label, const __FlashStringHelper *name) {
  out(F("<label class='r'><span>")); out(label); out(F("</span><select name='")); out(name); out(F("'>"));
}
static void select_end() { out(F("</select></label>")); }

static void text_field(const __FlashStringHelper *label, const __FlashStringHelper *name, const char *value,
                       int maxlen, const __FlashStringHelper *type) {
  out(F("<label class='r'><span>")); out(label); out(F("</span><input type='")); out(type); out(F("' name='")); out(name);
  out(F("' maxlength='")); out((long)maxlen); out(F("' value='")); out_esc(value); out(F("'></label>"));
}

// zelfde, met een naam uit RAM (voor de herhaalde velden van de MQTT-waarden)
static void text_field_n(const __FlashStringHelper *label, const char *name, const char *value, int maxlen) {
  out(F("<label class='r'><span>")); out(label); out(F("</span><input type='text' name='")); out(name);
  out(F("' maxlength='")); out((long)maxlen); out(F("' value='")); out_esc(value); out(F("'></label>"));
}
static void select_start_n(const __FlashStringHelper *label, const char *name) {
  out(F("<label class='r'><span>")); out(label); out(F("</span><select name='")); out(name); out(F("'>"));
}

// aan/uit als schakelaar
static void check_field(const __FlashStringHelper *label, const __FlashStringHelper *name, bool on) {
  out(F("<label class='r'><span>")); out(label); out(F("</span><input type='checkbox' name='")); out(name);
  out(on ? F("' checked></label>") : F("'></label>"));
}

static void hhmm(char *b, size_t n, int minutes) { snprintf(b, n, "%02d:%02d", minutes / 60, minutes % 60); }

static void page_head() {
  web.sendHeader(F("Cache-Control"), F("no-store"));
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
#if BOARD_CYD
  web.send(200, "text/html; charset=utf-8", "");   // ESP32: send_P met lege tekst sluit het antwoord meteen af
#else
  web.send_P(200, PSTR("text/html; charset=utf-8"), PSTR(""));
#endif
  page = "";
  page.reserve(1500);
  out(F("<!doctype html><html lang='nl'><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'><title>"));
  out_esc(clock_name());
  out(F("</title><style>"
        "body{font-family:sans-serif;background:#111;color:#eee;margin:0 auto;max-width:34em;padding:0 12px 24px}"
        "h1{font-size:1em;font-weight:400;color:#aaa;text-align:center;margin:10px 0 0}a{color:#ff9d2e}"
        "section,details{background:#1d1d1d;border-radius:10px;padding:10px 14px 14px;margin:10px 0}"
        "h2,summary{font-size:1.05em;font-weight:700;color:#ff9d2e;margin:2px 0 6px}"
        "details{padding:12px 14px}details[open]{padding-bottom:14px}summary{cursor:pointer;margin:0;list-style:none}"
        "summary::-webkit-details-marker{display:none}summary i{float:right;font-style:normal;font-weight:400;font-size:.8em;color:#999;max-width:55%;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}"
        "summary i:after{content:' \\25B8'}details[open] summary{margin-bottom:8px}details[open] summary i:after{content:' \\25BE'}"
        ".r{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:7px 0;border-top:1px solid #2c2c2c}"
        ".r:first-of-type{border:0}.v{flex-direction:column;align-items:stretch;gap:4px}"
        "input,select{font-size:1em;padding:6px 8px;background:#000;color:#eee;border:1px solid #555;border-radius:6px;box-sizing:border-box;min-width:0}"
        ".r input,.r select{width:58%}.v input,.v select{width:100%}"
        "input[type=checkbox]{appearance:none;-webkit-appearance:none;width:42px;height:24px;flex:none;padding:0;border:0;border-radius:20px;background:#444;position:relative;cursor:pointer}"
        "input[type=checkbox]:after{content:'';position:absolute;width:20px;height:20px;border-radius:50%;background:#fff;top:2px;left:2px;transition:left .15s}"
        "input[type=checkbox]:checked{background:#ff9d2e}input[type=checkbox]:checked:after{left:20px}.r input[type=checkbox]{width:42px}"
        "input[type=range]{padding:0;border:0;background:none;accent-color:#ff9d2e}.sl{display:flex;align-items:center;gap:8px;width:58%}.sl input{flex:1}.r .sl input{width:auto}output{min-width:1.4em;text-align:right}"
        ".mm{display:flex;align-items:center;gap:6px;width:58%}.r .mm input{width:50%}.mm.s{width:auto;flex:none}.r .mm.s input{width:3.2em;text-align:center}"
        "button{font-size:1em;padding:8px 16px;margin:8px 6px 0 0;border:0;border-radius:6px;background:#ff9d2e;color:#000;cursor:pointer}"
        "button.g{background:#333;color:#eee}button.red{background:#4a2323;color:#eee}"
        ".d{display:flex;gap:4px;margin:4px 0}.d .n{width:3.8em}.d .tx{flex:1}"
        "#ib{position:fixed;left:0;right:0;bottom:0;z-index:4;max-width:34em;margin:0 auto;background:#262626;border-top:1px solid #555;border-radius:10px 10px 0 0;padding:6px;box-shadow:0 -2px 12px #000}"
        "#ib[hidden]{display:none}#ib div{display:grid;grid-template-columns:repeat(10,1fr);gap:3px;max-height:38vh;overflow:auto}#ib.s div{display:flex;flex-wrap:wrap;padding:2px}"
        "#ib button{display:flex;align-items:center;justify-content:center;gap:6px;margin:0;padding:6px 0;background:#111;color:#eee}#ib.s button{padding:6px 9px;font-size:.85em}"
        "#ib button.on{outline:2px solid #ff9d2e}#ib svg{width:21px;height:21px;flex:none;fill:#ff9d2e}#ib small{margin:4px 2px 0;color:#ffb4ae}#ib small:empty{display:none}"
        "small{display:block;color:#999;margin-top:8px}table{width:100%;border-collapse:collapse}"
        "td{padding:7px 0;border-top:1px solid #2c2c2c;vertical-align:top}tr:first-child td{border:0}td+td{text-align:right;padding-left:10px}"
        "header{text-align:center}#t{font-size:3.4em;font-weight:700;color:#ff9d2e;font-variant-numeric:tabular-nums;line-height:1.15}"
        "#dt{color:#ccc;min-height:1.2em}header.off #t,header.off #dt{opacity:.35}"
        ".chips{display:flex;flex-wrap:wrap;gap:6px;justify-content:center;margin-top:8px}.chips span,.chips a{font-size:.75em;background:#1d1d1d;border-radius:20px;padding:3px 10px}.chips a{color:inherit;text-decoration:none;padding:6px 12px}.chips a:hover{background:#333}"
        ".chips span:before,.chips a:before{content:'\\25CF';color:#777;margin-right:5px}.chips .ok:before{color:#4cc25a}.chips .bad:before{color:#e5534b}#off{display:none}header.off #off{display:inline}"
        "nav{display:none;grid-template-columns:repeat(4,1fr);gap:4px;margin:12px 0;background:#1d1d1d;border-radius:10px;padding:4px;position:sticky;top:4px;z-index:2;box-shadow:0 0 0 4px #111}"
        "nav a{text-align:center;padding:9px 0;border-radius:7px;font-size:.85em;color:#bbb;text-decoration:none}nav a.on{background:#ff9d2e;color:#000;font-weight:700}"
        ".js nav{display:grid}.js .p{display:none}.js .p.on{display:block}section,details,form{scroll-margin-top:70px}"
        ".sg{display:inline-flex;align-items:flex-end;gap:3px;height:18px;vertical-align:-3px;margin-right:10px}"
        ".sg b{width:5px;height:6px;border-radius:1px;background:#444}.sg b:nth-child(2){height:10px}.sg b:nth-child(3){height:14px}.sg b:nth-child(4){height:18px}"
        ".sg.n2 b:nth-child(-n+2){background:#ff9d2e}.sg.n1 b:first-child{background:#e5534b}"
        ".sg.n3 b:nth-child(-n+3),.sg.n4 b{background:#4cc25a}"
        ".m{background:#263d26;padding:10px 12px;border-radius:8px}.f{background:#4a2323}"
        ".toast{position:fixed;left:12px;right:12px;bottom:12px;max-width:32em;margin:0 auto;z-index:3;box-shadow:0 2px 12px #000;cursor:pointer}"
        "</style></head><body><h1>"));
  out_esc(clock_name());
#if BOARD_CYD
  if (strstr(clock_name(), "CYD")) out(F(" " FW_NUMBER "</h1>"));   // "Pong CYD v15.59", geen dubbele CYD
  else out(F(" CYD " FW_NUMBER "</h1>"));                            // "Keuken CYD v15.59"
#else
  out(F(" " FW_NUMBER "</h1>"));
#endif
}

static void page_foot() {
  out(F("</body></html>"));
  flush_page(true);
  web.sendContent("");                    // einde van het antwoord
}

static void row(const __FlashStringHelper *a, const char *b) {
  out(F("<tr><td>")); out(a); out(F("</td><td>")); out_esc(b); out(F("</td></tr>"));
}
// regel die de pagina zelf bijwerkt
static void row_live(const __FlashStringHelper *a, const __FlashStringHelper *id, const char *b) {
  out(F("<tr><td>")); out(a); out(F("</td><td id='")); out(id); out(F("'>")); out_esc(b); out(F("</td></tr>"));
}

// melding over het resultaat, met een link terug (ook voor herstel en update)
static void result_page(const char *msg, bool error) {
  page_head();
  out(error ? F("<p class='m f'>") : F("<p class='m'>"));
  out_esc(msg);
  out(F("</p><p><a href='/'>Terug naar de klok</a></p>"));
  page_foot();
}

// formulier met een bestand: het token staat in het adres, zodat het al tijdens het ontvangen bekend is
static void file_form(const __FlashStringHelper *action) {
  out(F("<form method='post' enctype='multipart/form-data' action='/")); out(action);
  out(F("?t=")); out(webToken); out(F("'>"));
}

// datum en tijd in de ingestelde tijdzone
static void format_time(char *b, size_t size, time_t t) {
  struct tm lt;
  localtime_r(&t, &lt);
  snprintf(b, size, "%02d-%02d-%04d %02d:%02d:%02d", lt.tm_mday, lt.tm_mon + 1, lt.tm_year + 1900, lt.tm_hour, lt.tm_min, lt.tm_sec);
}

// teksten over NTP, voor de pagina en voor /tijd
static void ntp_texts(char *last, char *next, size_t size) {
  time_t t = ntp_last_time();
  if (t) format_time(last, size, t);
  else strlcpy(last, "nog niet gelukt sinds opstarten", size);
  t = ntp_next_time();
  if (t) format_time(next, size, t);
  else strlcpy(next, WiFi.status() == WL_CONNECTED ? "wordt geprobeerd" : "wacht op WiFi", size);
}

// tekst over de RTC: de tijd die de chip nu zelf telt en het verschil met de klok (in hele seconden)
static void rtc_text(char *b, size_t size) {
  time_t r;
  if (!rtc_available()) { strlcpy(b, "niet gevonden", size); return; }
  if (!rtc_now(r)) { strlcpy(b, "aanwezig, maar geen geldige tijd (batterij leeg of nog nooit gezet)", size); return; }
  char t[24];
  format_time(t, sizeof(t), r);
  if (!time_valid()) { snprintf(b, size, "%s (klok zelf nog zonder tijd)", t); return; }
  long d = (long)(r - time(nullptr));
  snprintf(b, size, "%s (verschil %s%ld s)", t, d > 0 ? "+" : "", d);
}

// 0 = MQTT uit, 1 = verbonden, 2 = niet verbonden
static int ha_state() { return !ex.mqttHost[0] ? 0 : mqtt_connected() ? 1 : 2; }

// De tijd van de klok tot op de milliseconde, voor de meelopende klok op de pagina.
// WiFi-signaal: 4 tot 1 staafjes (0 = onbekend), met de waarde en een oordeel erbij
static int wifi_level(char *text, size_t size) {
  int db = WiFi.RSSI();
  if (db >= 0) { strlcpy(text, "onbekend", size); return 0; }     // niet verbonden
  int n = db >= -60 ? 4 : db >= -67 ? 3 : db >= -75 ? 2 : 1;
  snprintf(text, size, "%d dBm \xc2\xb7 %s", db, n == 4 ? "uitstekend" : n == 3 ? "goed" : n == 2 ? "matig" : "slecht");
  return n;
}

static void handle_time() {
  if (!web_guard(false)) return;
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  time_t t = tv.tv_sec;
  struct tm lt;
  localtime_r(&t, &lt);
  char last[40], next[40], wt[32], rt[80], hk[40] = "";
  static char j[490];
#if BOARD_CYD
  hw_last_text(hk, sizeof(hk));
#endif
  rtc_text(rt, sizeof(rt));
  int wn = wifi_level(wt, sizeof(wt));
  ntp_texts(last, next, sizeof(last));
  snprintf(j, sizeof(j), "{\"v\":%d,\"l\":[%d,%d,%d,%d,%d,%d],\"ms\":%d,\"a\":%d,\"n\":%d,\"h\":%d,\"nl\":\"%s\",\"nv\":\"%s\",\"wn\":%d,\"wt\":\"%s\",\"rt\":\"%s\",\"hk\":\"%s\"}",
           time_valid() ? 1 : 0, lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min, lt.tm_sec,
           (int)(tv.tv_usec / 1000), ampm ? 1 : 0, ntp_fresh() ? 1 : 0, ha_state(), last, next, wn, wt, rt, hk);
  web.sendHeader(F("Cache-Control"), F("no-store"));
  web.send(200, "application/json", j);
}

// de icoontjesbalk (verborgen); naam en tekening komen uit dezelfde tabellen als op de klok
static void icon_bar() {
  out(F("<div id='ib' hidden data-i='"));
  for (int i = 0; i < ICON_COUNT; i++) {
    if (i) out(",");
    out(ICON_NAMES[i]); out(":");
    for (int y = 0; y < 7; y++) {
      char h[3];
      snprintf(h, sizeof(h), "%02x", pgm_read_byte(&ICON_BIG[i][y]));
      out(h);
    }
  }
  out(F("'><div></div><small></small></div>"));
}

// tabbladen, meelopende klok, meldingen en kleine hulpjes; zonder JavaScript staat alles onder elkaar
static void page_script() {
  icon_bar();
  out(F("<script>(function(){var d=document,$=function(i){return d.getElementById(i)},P=d.querySelectorAll('.p'),N=d.querySelectorAll('nav a');"
        "d.body.className='js';"
        "function show(i){for(var k=0;k<P.length;k++){P[k].classList.toggle('on',k==i);N[k].classList.toggle('on',k==i)}try{sessionStorage.setItem('tab',i)}catch(e){}}"
        "N.forEach(function(a,i){a.onclick=function(e){e.preventDefault();show(i);scrollTo(0,0)}});"
        "var i=0;try{i=+sessionStorage.getItem('tab')||0}catch(e){}"
        // naar een blok springen: juiste tabblad, uitgeklapt en in beeld
        "function go(h){var el=h&&$(h),p=el&&el.closest('.p');if(p)i=[].indexOf.call(P,p);var f=el&&el.closest('details');if(f)f.open=true;"
        "show(i);if(p)setTimeout(function(){el.scrollIntoView()},0)}go(location.hash.slice(1));"
        "d.querySelectorAll('.chips a').forEach(function(a){a.onclick=function(e){e.preventDefault();go(a.hash.slice(1))}});"));
  out(F("var m=d.querySelector('.toast');if(m){m.onclick=function(){m.remove()};setTimeout(function(){m.remove()},m.classList.contains('f')?12000:5000)}"
        "if(location.search&&history.replaceState)history.replaceState(null,'',location.pathname+location.hash);"
        "d.querySelectorAll('input[type=range]').forEach(function(r){r.oninput=function(){r.nextElementSibling.value=r.value}});"
        "d.querySelectorAll('form[data-q]').forEach(function(f){f.onsubmit=function(){return confirm(f.dataset.q)}});"));
  // Weergave: elke keuze (en de helderheid bij loslaten van de schuif) gaat meteen naar de klok.
  // Een verzoek tegelijk; per instelling telt alleen de laatste stand. Mislukt het, dan springt
  // een keuzelijst of schakelaar terug.
  out(F("var R=d.querySelector('input[name=licht]'),want={},kv={},busy=0,warn=null;"
        "function val(e){return e.type=='checkbox'?e.checked?'1':'0':e.value}"
        "function send(){var n=Object.keys(want)[0];if(busy||!n)return;var e=R.form.elements[n],v=want[n],c=new AbortController(),"
        "q=setTimeout(function(){c.abort()},10000),b={t:R.form.elements.t.value},isR=n.length<=3&&n.charAt(0)=='r';"
        "if(isR){for(var i=0;i<=16;i++){b['r'+i]=R.form.elements['r'+i].checked?'1':'0';delete want['r'+i]}}else{delete want[n];b[n]=v}"
        "busy=1;"
        "fetch(n=='licht'?'/licht':'/klok',{method:'POST',body:new URLSearchParams(b),signal:c.signal})"
        ".then(function(r){if(!r.ok)throw r.status;if(isR){for(var i=0;i<=16;i++)kv['r'+i]=b['r'+i]}else kv[n]=v;if(warn){warn.remove();warn=null}})"
        ".catch(function(s){if(n in want)return;if(n!='licht'){if(isR){for(var i=0;i<=16;i++)R.form.elements['r'+i].checked=kv['r'+i]=='1'}else if(e.type=='checkbox')e.checked=kv[n]=='1';else e.value=kv[n]}"
        "if(warn)warn.remove();var w=warn=d.createElement('p');w.className='m f toast';"
        "w.textContent=e.closest('label').querySelector('span').textContent.split(' (')[0]+' niet aangepast: '"
        "+(s==401||s==403?'ververs de pagina.':'klok niet bereikbaar.');"
        "w.onclick=function(){w.remove()};d.body.appendChild(w);setTimeout(function(){w.remove()},12000)})"
        ".then(function(){clearTimeout(q);busy=0;send()})}"
        "if(R){R.form.onsubmit=function(e){e.preventDefault()};"
        "['modus','licht','ampm','random','randomuren','randommin','pongknipper','autodatum','nieuwjaar'" LIJST_JS "].forEach(function(n){var e=R.form.elements[n];kv[n]=val(e);"
        "e.onchange=function(){want[n]=val(e);send()}});"
        "for(var i=0;i<=16;i++){(function(i){var e=R.form.elements['r'+i];if(!e)return;kv['r'+i]=e.checked?'1':'0';"
        "e.onchange=function(){want['r'+i]=e.checked?'1':'0';send()}})(i)}}"));
  // Slaapstand: elke wijziging gaat meteen naar de klok (het hele blok). Een verzoek tegelijk, de laatste telt.
  // Bij een fout (bijv. Van en Tot gelijk) komen de oude waarden terug.
  out(F("var SF=d.querySelector('form[action=\"/slaap\"]');if(SF){var sg=null,sb=0,sw=0,sn=null;"
        "function sv(){var o={};[].forEach.call(SF.elements,function(e){if(e.name&&e.name!='t')o[e.name]=e.type=='checkbox'?e.checked:e.value});return o}"
        "function sput(o){[].forEach.call(SF.elements,function(e){if(e.name&&e.name in o){if(e.type=='checkbox')e.checked=o[e.name];else e.value=o[e.name]}})}"
        "sg=sv();"
        "function ss(){if(sb||!sw)return;sw=0;sb=1;var f=new FormData(SF),c=new AbortController(),q=setTimeout(function(){c.abort()},10000),cur=sv();"
        "fetch('/slaap',{method:'POST',body:new URLSearchParams(f),signal:c.signal})"
        ".then(function(r){if(!r.ok)throw r.status;sg=cur;if(sn){sn.remove();sn=null}})"
        ".catch(function(s){if(sw)return;sput(sg);if(sn)sn.remove();var w=sn=d.createElement('p');w.className='m f toast';"
        "w.textContent='Slaapstand niet aangepast: '+(s==400?'Van en Tot moeten verschillen.':s==401||s==403?'ververs de pagina.':'klok niet bereikbaar.');"
        "w.onclick=function(){w.remove()};d.body.appendChild(w);setTimeout(function(){w.remove()},12000)})"
        ".then(function(){clearTimeout(q);sb=0;ss()})}"
        "SF.onsubmit=function(e){e.preventDefault()};SF.onchange=function(){sw=1;ss()}}"));
  // Icoontjes: een balk onderaan zolang je in een tekstveld staat. Na "{" worden passende namen
  // voorgesteld (tik, Enter of Tab; pijltjes omhoog/omlaag kiezen).
  out(F("var ib=$('ib'),ibG=ib.firstChild,ibN=ib.lastChild,ibL=ib.dataset.i.split(',').map(function(s){return s.split(':')}),"
        "ibQ='input[name=tekst],input.tx',ibF=null,ibS=[],ibK=0,ibW='';"
        "function ibPic(h){var p='';for(var y=0;y<7;y++){var r=parseInt(h.substr(y*2,2),16);for(var x=0;x<7;x++)if(r&64>>x)p+='M'+x+' '+y+'h.85v.85h-.85z'}"
        "return\"<svg viewBox='0 0 7 7'><path d='\"+p+\"'/></svg>\"}"
        "function ibPart(){var t=ibF,a=t.selectionStart;if(a!==t.selectionEnd)return null;var m=/\\{([a-z]*)$/i.exec(t.value.slice(0,a));"
        "return m&&!/^[a-z}]/i.test(t.value.slice(a))?[a-m[0].length,m[1].toLowerCase()]:null}"));
  out(F("function ibDraw(){var p=ibPart();ibS=p?ibL.filter(function(i){return!i[0].indexOf(p[1])}):[];if(ibK>=ibS.length)ibK=0;"
        "var w=ibS.length?ibS.map(function(i){return i[0]}).join()+ibK:'*';if(w==ibW)return;ibW=w;ib.className=ibS.length?'s':'';"
        "ibG.innerHTML=(ibS.length?ibS:ibL).map(function(i,k){return\"<button type='button' tabindex='-1' data-n='\"+i[0]+\"' title='{\"+i[0]+\"}'\"+"
        "(ibS.length&&k==ibK?\" class='on'\":'')+'>'+ibPic(i[1])+(ibS.length?'{'+i[0]+'}':'')+'</button>'}).join('');"
        "var o=ibG.querySelector('.on');if(o&&o.scrollIntoView)ibG.scrollTop=Math.max(0,o.offsetTop-ibG.offsetTop-ibG.clientHeight+o.offsetHeight+2)}"));
  out(F("function ibPut(n){var t=ibF,p=ibPart(),a=p?p[0]:t.selectionStart,r=t.value.slice(t.selectionEnd),v='{'+n+'}',h=t.value.slice(0,a)+v,m=t.maxLength;"
        "if((h+r).length>m){ibN.textContent='Past niet: '+v+' telt als '+v.length+' tekens (maximaal '+m+').';ibPlace();return}"
        "if(r.charAt(0)!=' '&&(h+r).length<m)h+=' ';t.value=h+r;t.focus();t.setSelectionRange(h.length,h.length);ibN.textContent='';ibK=0;ibDraw()}"
        "function ibPlace(s){if(ib.hidden)return;var v=window.visualViewport;ib.style.bottom=(v?Math.max(0,innerHeight-v.height-v.offsetTop):0)+'px';"
        "d.body.style.paddingBottom=ib.offsetHeight+24+'px';if(s){var o=ibF.getBoundingClientRect().bottom-ib.getBoundingClientRect().top+8;if(o>0)scrollBy(0,o)}}"
        "function ibHide(){ib.hidden=true;d.body.style.paddingBottom=''}"
        "function ibShow(){ib.hidden=false;ibDraw();ibPlace(1)}"));
  out(F("d.addEventListener('focusin',function(e){if(e.target.matches(ibQ)){ibF=e.target;ibK=0;ibN.textContent='';setTimeout(function(){if(d.activeElement===ibF)ibShow()},0)}});"
        "d.addEventListener('focusout',function(){setTimeout(function(){var a=d.activeElement;if(!a||!a.matches(ibQ))ibHide()},0)});"
        "d.addEventListener('input',function(e){if(e.target===ibF){ibK=0;ibN.textContent='';ibShow()}});"
        "['keyup','click'].forEach(function(n){d.addEventListener(n,function(e){if(e.target===ibF&&!ib.hidden&&e.key!='Escape'){ibDraw();ibPlace()}})});"
        "d.addEventListener('keydown',function(e){if(e.target!==ibF||ib.hidden)return;var k=e.key,n=ibS.length;if(k=='Escape'){e.preventDefault();ibHide()}"
        "else if(n&&(k=='ArrowDown'||k=='ArrowUp')){e.preventDefault();ibK=(ibK+(k=='ArrowDown'?1:n-1))%n;ibDraw()}"
        "else if(n&&(k=='Enter'||k=='Tab'&&!e.shiftKey)){e.preventDefault();ibPut(ibS[ibK][0])}});"
        "ib.onmousedown=function(e){e.preventDefault()};ib.onclick=function(e){var b=e.target.closest('button');if(b&&ibF)ibPut(b.dataset.n)};"
        "if(window.visualViewport){visualViewport.addEventListener('resize',function(){ibPlace(1)});visualViewport.addEventListener('scroll',function(){ibPlace()})}"));
  // Tijd ophalen: bij openen twee keer, daarna elke minuut. Nooit twee verzoeken tegelijk; na een mislukte
  // poging steeds langer wachten (15 s tot 2 min), en even niets doen als er een formulier verstuurd wordt.
  out(F("var base=null,at=0,best=1e9,bt=-1e9,am=0,fail=0,ok=0,last=-1e9,tm=0,cur=null,H=d.querySelector('header'),"
        "W=['zondag','maandag','dinsdag','woensdag','donderdag','vrijdag','zaterdag'],"
        "M=['januari','februari','maart','april','mei','juni','juli','augustus','september','oktober','november','december'];"
        "function two(n){return(n<10?'0':'')+n}"
        "function draw(){if(base===null)return;var t=new Date(base+performance.now()-at),u=t.getUTCHours();if(am)u=u%12||12;"
        "var s=two(u)+':'+two(t.getUTCMinutes())+':'+two(t.getUTCSeconds());if($('t').textContent!=s){$('t').textContent=s;"
        "$('dt').textContent=W[t.getUTCDay()]+' '+t.getUTCDate()+' '+M[t.getUTCMonth()]+' '+t.getUTCFullYear()}}"));
  out(F("function chip(i,s){$(i).className=['off','ok','bad'][s]}"
        "function plan(ms){clearTimeout(tm);tm=setTimeout(sync,ms)}"
        "function sync(){if(cur||d.hidden)return;var c=cur=new AbortController(),q=setTimeout(function(){c.abort()},10000),s=performance.now();"
        "fetch('/tijd',{cache:'no-store',signal:c.signal}).then(function(r){if(!r.ok)throw 0;return r.json()}).then(function(j){"
        "var e=performance.now(),rtt=e-s,l=j.l,n=Date.UTC(l[0],l[1]-1,l[2],l[3],l[4],l[5])+j.ms+rtt/2;clearTimeout(q);cur=null;fail=0;last=e;H.classList.remove('off');"
        "am=j.a;if(!j.v){base=null;$('t').textContent='--:--:--';$('dt').textContent='tijd nog niet bekend'}"
        "else if(base===null||rtt<best+150||e-bt>150000||Math.abs(base+e-at-n)>1500){best=rtt;bt=e;base=n;at=e}"
        "chip('c0',1);chip('c1',j.n?1:2);chip('c2',j.h);$('nl').textContent=j.nl;$('nv').textContent=j.nv;$('ns').textContent=j.n?'actueel':'niet ontvangen';$('rt').textContent=j.rt;if($('hk'))$('hk').textContent=j.hk;draw();"
        "$('wg').className='sg n'+j.wn;$('wt').textContent=j.wt;"
        "plan(ok++?60000:3000)"
        "}).catch(function(){clearTimeout(q);if(cur!==c)return;cur=null;if(++fail>1){H.classList.add('off');chip('c0',2);chip('c1',0);chip('c2',0);$('wg').className='sg n0';$('wt').textContent='onbekend'}"
        "plan(Math.min(15000*Math.pow(2,fail-1),120000))})}"));
  out(F("d.querySelectorAll('form').forEach(function(f){f.addEventListener('submit',function(e){if(e.defaultPrevented)return;var c=cur;cur=null;if(c)c.abort();plan(30000)})});"
        "sync();d.addEventListener('visibilitychange',function(){if(!d.hidden&&(fail||performance.now()-last>10000)){best=1e9;plan(0)}});setInterval(draw,50)})();</script>"));
}

static void handle_root() {
  if (!web_guard(false)) return;
  page_head();

  if (web.hasArg("ok"))   out(F("<p class='m toast'>Opgeslagen.</p>"));
  if (web.hasArg("ntp")) {
    long r = parse_int(web.arg("ntp").c_str(), 0, 2, 0);
    if (r == 0) out(F("<p class='m toast'>NTP-sync gevraagd.</p>"));
    else if (r == 1) out(F("<p class='m f toast'>Geen WiFi: NTP-sync kan niet.</p>"));
    else out(F("<p class='m f toast'>Er is net al gesynchroniseerd. Probeer het over 15 seconden nog eens.</p>"));
  }
#if BOARD_CYD
  if (web.hasArg("ha")) {
    long c = web.arg("ha").toInt();
    char n[48];
    snprintf(n, sizeof(n), "Opgeslagen: %d pagina's, %d knoppen. ", hd_page_count(), hd_key_count());
    bool missing = hd_test_info().indexOf("niet gevonden") >= 0;
    out(c == 200 && !missing ? F("<p class='m toast'>") : F("<p class='m f toast'>"));
    out(n);
    if (hd_test_info().length()) out_esc(hd_test_info().c_str());
    else out(c == 200 ? F("Verbinding met Home Assistant gelukt.") : F("Home Assistant niet bereikbaar."));
    out(F("</p>"));
  }
#endif
  if (web.hasArg("fout")) {
    long f = parse_int(web.arg("fout").c_str(), 1, 6, 0);
    out(F("<p class='m f toast'>Niet opgeslagen: "));
    out(f == 1 ? F("controleer de datum en tijd.") : f == 2 ? F("begin- en eindtijd moeten geldig en verschillend zijn.") :
        f == 3 ? F("een speciale dag heeft een ongeldige datum of geen tekst.") :
        f == 4 ? F("het wachtwoord moet 8 tot 63 tekens zijn en twee keer gelijk.") :
        f == 5 ? F("kies een timertijd van 1 seconde tot 180 minuten.") :
        f == 6 ? F("de opslag werkt niet (Partition Scheme: Minimal SPIFFS?).") : F("ongeldige invoer."));
    out(F("</p>"));
  }

  // kop: klok en status
  char b[64];
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  if (time_valid()) snprintf(b, sizeof(b), "%02d:%02d:%02d", lt.tm_hour, lt.tm_min, lt.tm_sec);
  else strlcpy(b, "--:--:--", sizeof(b));
  out(F("<header><div id='t'>")); out(b);
  out(F("</div><div id='dt'></div><div class='chips'><a id='c0' href='#status' class='ok'>WiFi</a><a id='c1' href='#sync' class='"));
  out(ntp_fresh() ? F("ok") : F("bad"));
  out(F("'>NTP</a><a id='c2' href='#mqtt' class='"));
  int ha = ha_state();
  out(ha == 1 ? F("ok") : ha == 2 ? F("bad") : F("off"));
  out(F("'>Home Assistant</a><span id='off' class='bad'>Klok niet bereikbaar</span></div></header>"
        "<nav><a href='#p0'>Klok</a><a href='#p1'>Meldingen</a><a href='#p2'>Tijd</a><a href='#p3'>Systeem</a></nav>"));

  // ---- tabblad Klok
  out(F("<div class='p' id='p0'>"));
  card(F("klok"), F("Weergave"));
  form_open(F("klok"));
  int mode = clock_mode <= NUM_DISPLAY_MODES ? clock_mode : cfg.mode;
  select_start(F("Modus"), F("modus"));
  for (int i = 0; i <= NUM_DISPLAY_MODES; i++) {
    out(F("<option value='")); out((long)i); out(i == mode ? F("' selected>") : F("'>"));
    out(MODE_NAMES[i]); out(F("</option>"));
  }
  select_end();
  out(F("<label class='r'><span>Helderheid</span><span class='sl'><input type='range' name='licht' min='0' max='15' value='"));
  out((long)brightness); out(F("'><output>")); out((long)brightness); out(F("</output></span></label>"));
  select_start(F("Tijdweergave"), F("ampm"));
  option(0, F("24 uur"), ampm); option(1, F("12 uur"), ampm);
  select_end();
#if BOARD_CYD
  select_start(F("Lijst om de klok"), F("lijst"));
  for (int i = 0; i < FRAME_COUNT; i++) {
    out(F("<option value='")); out((long)i); out(i == wx._p[0] ? F("' selected>") : F("'>"));
    out(FRAME_NAMES[i]); out(F("</option>"));
  }
  select_end();
  select_start(F("LED-kleur"), F("ledkleur"));
  for (int i = 0; i < LED_COLOR_COUNT; i++) {
    out(F("<option value='")); out((long)i); out(i == cy.ledColor ? F("' selected>") : F("'>"));
    out(LED_COLOR_NAMES[i]); out(F("</option>"));
  }
  select_end();
  out(F("<label class='r'><span>Tekst boven de klok</span><input type='text' name='titel' maxlength='"));
  out((long)TITLE_MAX); out(F("' value='")); out_esc(cy.title); out(F("' placeholder='leeg = geen tekst'></label>"));
  out(F("<div style='padding:6px 0 2px;color:#aaa;font-size:.9em'>Aanraken (buiten de menu's)</div>"));
  for (byte g = 0; g < TOUCH_GESTURES; g++) {
    char nm[6];
    snprintf(nm, sizeof(nm), "tik%d", g);
    out(F("<label class='r'><span>")); out(TOUCH_GESTURE_NAMES[g]); out(F("</span><select name='")); out(nm); out(F("'>"));
    for (byte a = 0; a < TACT_COUNT; a++) {
      out(F("<option value='")); out((long)a); out(a == touch_act(g) ? F("' selected>") : F("'>"));
      out(TOUCH_ACT_NAMES[a]); out(F("</option>"));
    }
    out(F("</select></label>"));
  }
  out(F("<small>Standaard: tik links = knop A, tik rechts = knop B, dubbele tik = timer stoppen, vasthouden (0,8 s) = "
        "Home Assistant-scherm. Heeft de dubbele tik een actie, dan telt een enkele tik pas na 0,35 s. In een menu "
        "blijft links knop A en rechts knop B; daar opent links 3 s vasthouden het Home Assistant-scherm.</small>"));
  out(F("<div class='r'><span>Kalibratie</span><span>"));
  out(touch_calibrated() ? F("gekalibreerd") : F("standaard"));
  out(F("</span></div><button class='g' form='ftcal'>Scherm kalibreren</button> <button class='g' form='ftstd'>Standaard</button>"
        "<small>Op de klok verschijnen 4 kruisjes in de hoeken: tik er precies op. Gebruikt voor het Home Assistant-scherm "
        "en de grens tussen links en rechts.</small>"));
#endif
  check_field(F("Random (wisselt automatisch van modus)"), F("random"), random_mode);
  {
    int rm = ex.randomMins;
    if (rm < 1) rm = 180;
    out(F("<div class='r'><span>Random-interval</span><span class='mm s'><input type='number' name='randomuren' min='0' max='24' value='"));
    out((long)(rm / 60));
    out(F("' aria-label='uren'>:<input type='number' name='randommin' min='0' max='59' value='"));
    out((long)(rm % 60));
    out(F("' aria-label='minuten'></span></div>"));
    out(F("<small>Uren : minuten. Minimaal 1 minuut, maximaal 24 uur. Standaard 3:00.</small>"));
  }
  out(F("<div style='padding:6px 0 2px;color:#aaa;font-size:.9em'>Meedoen met random</div>"));
  out(F("<div style='display:grid;grid-template-columns:1fr 1fr;gap:0 12px'>"));
  for (int i = 0; i <= NUM_DISPLAY_MODES; i++) {
    bool on = (rmask_get() & (1UL << i)) != 0;
    out(F("<label class='r' style='border:0;padding:4px 0'><span>"));
    out(MODE_NAMES[i]);
    out(F("</span><input type='checkbox' name='r"));
    out((long)i);
    out(F("' value='1'"));
    if (on) out(F(" checked"));
    out(F("></label>"));
  }
  out(F("</div>"));
  out(F("<small>Minstens één modus. Alleen aangevinkte modi komen in de random-wisseling.</small>"));
  check_field(F("Pong knipper op score"), F("pongknipper"), ex.pongBlink);
  check_field(F("Datum automatisch tonen (om de 10-15 min)"), F("autodatum"), ex.autoDate);
  check_field(F("Nieuwjaarsmelding (1 jan: vuurwerk en tekst)"), F("nieuwjaar"), !ex.nyOff);
  out(F("<button class='g' form='fdatum'>Toon datum</button> <button class='g' form='fny'>Test nieuwjaar</button></form>"));
  out(F("<form id='fdatum' method='post' action='/datum'><input type='hidden' name='t' value='")); out(webToken); out(F("'></form>"));
  out(F("<form id='fny' method='post' action='/nieuwjaartest'><input type='hidden' name='t' value='")); out(webToken); out(F("'></form>"));
#if BOARD_CYD
  out(F("<form id='ftcal' method='post' action='/aanraakcal'><input type='hidden' name='actie' value='start'><input type='hidden' name='t' value='")); out(webToken); out(F("'></form>"));
  out(F("<form id='ftstd' method='post' action='/aanraakcal'><input type='hidden' name='actie' value='standaard'><input type='hidden' name='t' value='")); out(webToken); out(F("'></form>"));
#endif
  card_end();

  card(F("wekker"), F("Timer"));
  long left = timer_remaining();
  if (timerOn) snprintf(b, sizeof(b), "loopt, nog %ld:%02ld", left / 60, left % 60);
  else strlcpy(b, alarmOn ? "tijd is om" : "uit", sizeof(b));
  out(F("<table>")); row(F("Nu"), b); out(F("</table>"));
  form_open(F("wekker"));
  out(F("<div class='r'><span>Minuten : seconden</span><span class='mm'><input type='number' name='min' min='0' max='180' value='5' aria-label='minuten'>:"
        "<input type='number' name='sec' min='0' max='59' value='0' aria-label='seconden'></span></div>"
        "<button name='actie' value='start'>Start</button> <button class='g' name='actie' value='stop'>Stop</button>"
#if BOARD_CYD
        "<small>Op de klok: dubbele tik = stoppen (in te stellen bij Aanraken).</small></form>"));
#else
        "<small>Op de klok: knop 1,5 s vasthouden = stoppen.</small></form>"));
#endif
  card_end();

  char from[6], to[6];
  hhmm(from, sizeof(from), ex.sleepStart); hhmm(to, sizeof(to), ex.sleepEnd);
  if (ex.sleepOn) snprintf(b, sizeof(b), "%s - %s%s", from, to, sleep_active() ? ", nu actief" : "");
  else strlcpy(b, "uit", sizeof(b));
  fold(F("slaap"), F("Slaapstand"), b);
  form_open(F("slaap"));
  check_field(F("Aan"), F("aan"), ex.sleepOn);
  text_field(F("Van"), F("van"), from, 5, F("time"));
  text_field(F("Tot"), F("tot"), to, 5, F("time"));
  select_start(F("Soort"), F("soort"));
  option(0, F("Scherm uit (puntje rechtsonder)"), ex.sleepDim); option(1, F("Gedimd (klok blijft zichtbaar)"), ex.sleepDim);
  option(2, F("Klok klein (minste licht)"), ex.sleepDim);
  select_end();
  snprintf(b, sizeof(b), "%d", ex.dimLevel);
  text_field(F("Helderheid bij gedimd (0-15)"), F("dim"), b, 2, F("number"));
  check_field(F("Meldingen ook tijdens de slaapstand tonen"), F("meld"), ex.sleepNotify);
  out(F("<small>Bij scherm uit en klok klein maakt een knop de klok wakker tot de volgende slaapperiode.</small>"));
  out(F("</form>"));
  fold_end();
  out(F("</div>"));

  // ---- tabblad Meldingen
  out(F("<div class='p' id='p1'>"));
  card(F("melding"), F("Melding versturen"));
  form_open(F("melding"));
  out(F("<label class='r v'><span>Tekst</span><input type='text' name='tekst' maxlength='")); out((long)MSG_MAX); out(F("' value=''></label><small>Tik in het veld: onderaan verschijnt de icoontjesbalk. Of typ { om een icoontje aan te vullen; emoji kan ook.</small>"));
  select_start(F("Stijl"), F("stijl"));
  for (int i = 0; i < NOTIFY_STYLES; i++) {
    out(F("<option value='")); out((long)i); out(i == ex.notifyStyle ? F("' selected>") : F("'>"));
    out(STYLE_NAMES[i]); out(F("</option>"));
  }
  select_end();
  select_start(F("Icoontjes bewegen"), F("beweeg"));
  for (int i = 0; i < ICON_MOVE_CHOICES; i++) {
    int v = ICON_MOVE_ORDER[i];
    out(F("<option value='")); out((long)v); out(v == ex.iconStill ? F("' selected>") : F("'>"));
    out(ICON_MOVE_NAMES[v]); out(F("</option>"));
  }
  select_end();
  out(F("<small>De stijl geldt voor alle meldingen. Laat de tekst leeg om alleen de instellingen op te slaan.</small>"));
  form_end(F("Opslaan en tonen"));
  card_end();

  int used = 0, count = 0;
  for (int i = 0; i < EVENT_COUNT; i++) if (ex.events[i].text[0]) { used = i + 1; count++; }
  snprintf(b, sizeof(b), "%d ingesteld", count);
  fold(F("dagen"), F("Speciale dagen"), b);
  form_open(F("dagen"));
  select_start(F("Tonen"), F("elke"));
  for (int i = 0; i < EVERY_CHOICES; i++) {
    out(F("<option value='")); out((long)EVERY_MIN[i]); out(EVERY_MIN[i] == ex.eventsEvery ? F("' selected>") : F("'>"));
    out(EVERY_NAMES[i]); out(F("</option>"));
  }
  select_end();
  out(F("<small>Dag, maand, tekst. Maak de tekst leeg om een regel te wissen. "
        "Na opslaan komen er weer lege regels bij (maximaal 20). "
        "Icoontjes: tik in een tekstveld of typ {.</small>"));
  int rows = used + 3 > EVENT_COUNT ? EVENT_COUNT : used + 3;
  for (int i = 0; i < rows; i++) {
    const Event &e = ex.events[i];
    String n(i);
    out(F("<div class='d'><input class='n' type='number' min='1' max='31' placeholder='dag' name='d")); out(n.c_str());
    out(F("' value='")); if (e.text[0]) out((long)e.day);
    out(F("'><input class='n' type='number' min='1' max='12' placeholder='mnd' name='m")); out(n.c_str());
    out(F("' value='")); if (e.text[0]) out((long)e.month);
    out(F("'><input class='tx' maxlength='36' placeholder='tekst' name='x")); out(n.c_str());
    out(F("' value='")); out_esc(e.text); out(F("'></div>"));
  }
  form_end(F("Opslaan"));
  fold_end();
  out(F("</div>"));

  // ---- tabblad Tijd
  out(F("<div class='p' id='p2'>"));
  char last[40], next[40];
  ntp_texts(last, next, sizeof(last));
  card(F("sync"), F("Synchronisatie"));
  out(F("<table>"));
  row_live(F("NTP"), F("ns"), ntp_fresh() ? "actueel" : "niet ontvangen");
  row_live(F("Laatste NTP"), F("nl"), last);
  row_live(F("Volgende NTP"), F("nv"), next);
  char rt[80];
  rtc_text(rt, sizeof(rt));
  row_live(F("RTC"), F("rt"), rt);
  out(F("</table>"));
  if (rtc_available())
    out(F("<small>RTC = de tijd die de klokchip zelf telt, ook zonder stroom (op de batterij). "
          "Verschil = RTC min de tijd van de klok; 0 of &plusmn;1 s is normaal. Bij elke NTP-tijd wordt de RTC opnieuw gezet.</small>"));
  form_open(F("ntp"));
  form_end(F("NTP sync"));
  card_end();

  card(F("bron"), F("Tijdzone"));
  form_open(F("bron"));
  bool autoDst;
  int zone = tz_find(cfg.tz, &autoDst);
  out(F("<label class='r v'><span>Zone</span><select name='zone'>"));
  if (zone < 0) { out(F("<option value='-1' selected>Eigen instelling: ")); out_esc(cfg.tz); out(F("</option>")); }
  for (int i = 0; i < TIME_ZONE_COUNT; i++) {
    out(F("<option value='")); out((long)i); out(i == zone ? F("' selected>") : F("'>"));
    TimeZoneChoice z = tz_get(i);
    out_esc(z.label); out(F("</option>"));
  }
  out(F("</select></label>"));
  check_field(F("Automatisch aanpassen aan zomer-/wintertijd"), F("zomer"), autoDst);
  text_field(F("NTP-server"), F("ntp"), cfg.ntp, sizeof(cfg.ntp) - 1, F("text"));
  form_end(F("Opslaan"));
  card_end();

  fold(F("tijd"), F("Handmatig tijd instellen"), "zonder NTP");
  form_open(F("tijd"));
  snprintf(b, sizeof(b), "%04d-%02d-%02dT%02d:%02d", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min);
  text_field(F("Datum en tijd"), F("wanneer"), time_valid() ? b : "", 16, F("datetime-local"));
  out(F("<small>Zodra NTP weer binnenkomt, geldt die tijd.</small>"));
  form_end(F("Tijd zetten"));
  fold_end();
  out(F("</div>"));

  // ---- tabblad Systeem
  out(F("<div class='p' id='p3'>"));
  card(F("status"), F("Status"));
  out(F("<table>"));
  int wn = wifi_level(b, sizeof(b));
  out(F("<tr><td>")); out(F("WiFi-signaal")); out(F("</td><td><span id='wg' class='sg n")); out((long)wn);
  out(F("'><b></b><b></b><b></b><b></b></span><span id='wt'>")); out_esc(b); out(F("</span></td></tr>"));
  if (wifiDrops) {
    snprintf(b, sizeof(b), "%u keer, laatste: %s (code %d)", wifiDrops, wifi_reason_text(), wifiReason);
    row(F("WiFi-storingen"), b);
  }
  row(F("Home Assistant"), ha == 0 ? "MQTT uit" : ha == 1 ? "verbonden" : "niet verbonden");
  if (ha != 0) row(F("MQTT-voorvoegsel"), mqtt_prefix());
  row(F("Slaapstand"), !ex.sleepOn ? "uit" : sleep_active() ? "nu actief" : "ingeschakeld");
  if (timerOn) snprintf(b, sizeof(b), "loopt, nog %ld:%02ld", left / 60, left % 60);
  row(F("Timer"), timerOn ? b : alarmOn ? "tijd is om" : "uit");
  unsigned long up = millis() / 60000UL;
  snprintf(b, sizeof(b), "%lu u %lu min", up / 60, up % 60);
  row(F("Aan sinds de start"), b);
  row(F("Versie"), FW_VERSION);
  snprintf(b, sizeof(b), "%u bytes", (unsigned)ESP.getFreeHeap());
  row(F("Vrij geheugen"), b);
  snprintf(b, sizeof(b), "http://%s.local", host_name());
  row(F("Webadres"), b);
  out(F("</table>"));
  card_end();

  fold(F("naam"), F("Naam van de klok"), clock_name());
  form_open(F("naam"));
  text_field(F("Naam"), F("naam"), clock_name(), NAME_MAX, F("text"));
  out(F("<small>Te zien in Home Assistant en in het webadres. Geef elke klok een andere naam.</small>"));
  form_end(F("Naam opslaan"));
  fold_end();

  fold(F("mqtt"), F("Home Assistant (MQTT)"), ha == 0 ? "uit" : ha == 1 ? "verbonden" : "niet verbonden");
  out(F("<p>MQTT-voorvoegsel van deze klok: <b>")); out_esc(mqtt_prefix());
  out(F("</b><br>Bijvoorbeeld <b>")); out_esc(mqtt_prefix()); out(F("/waarde1/set</b> voor de MQTT-modus.</p>"));
  form_open(F("mqtt"));
  text_field(F("Broker (IP-adres of naam, leeg = uit)"), F("host"), ex.mqttHost, 63, F("text"));
  snprintf(b, sizeof(b), "%u", ex.mqttPort);
  text_field(F("Poort"), F("poort"), b, 5, F("number"));
  text_field(F("Gebruiker"), F("gebruiker"), ex.mqttUser, 32, F("text"));
  text_field(ex.mqttPass[0] ? F("Wachtwoord (leeg = ongewijzigd)") : F("Wachtwoord"), F("ww"), "", 64, F("password"));
  check_field(F("Opgeslagen wachtwoord wissen"), F("wis"), false);
  form_end(F("Opslaan"));
  fold_end();

#if BOARD_CYD
  web_hd_fold();
  web_hw_fold();
#endif

  fold(F("waarden"), F("MQTT-modus: waarden"), "");
  out(F("<small>Voor de modus MQTT: de klok luistert op deze topics en toont de payload live. "
        "Prefix = label links van de klok (max 7 tekens), Suffix = eenheid achter de waarde (bijv. W of &deg;C). "
        "Is de payload JSON, vul dan de sleutel in. Leeg topic = niet gebruikt. Zonder deze topics kun je ook "));
  out_esc(mqtt_prefix()); out(F("/waarde1/set gebruiken.</small>"));
  form_open(F("waarden"));
  select_start(F("Weergave"), F("w"));
  option(0, F("Klein (twee regels)"), vb.style); option(1, F("Scrollend"), vb.style);
  select_end();
  snprintf(b, sizeof(b), "%u", vb.speed);
  text_field(F("Scrolsnelheid (pixels per seconde, 3-30)"), F("sn"), b, 2, F("number"));
  snprintf(b, sizeof(b), "%u", vb.every);
  text_field(F("Wisselinterval (seconden, 2-255)"), F("wi"), b, 3, F("number"));
  check_field(F("Willekeurige volgorde"), F("ro"), vb.flags & VB_RANDOM);
  for (int i = 0; i < 4; i++) {
    char nt[3] = { 't', (char)('1' + i), 0 }, nv[3] = { 'v', (char)('1' + i), 0 }, nn[3] = { 'n', (char)('1' + i), 0 };
    char nk[3] = { 'k', (char)('1' + i), 0 }, nd[3] = { 'd', (char)('1' + i), 0 };
    char na_[3] = { 'a', (char)('1' + i), 0 };
    out(F("<label class='r'><span><b>Waarde ")); out((long)(i + 1)); out(F("</b> &middot; Aan/uit</span><input type='checkbox' name='"));
    out(na_); out((vb.flags & VB_ON(i)) ? F("' checked></label>") : F("'></label>"));
    text_field_n(F("Topic"), nt, vb.s[i].topic, 63);
    text_field_n(F("Prefix"), nv, vb.s[i].pre, 7);
    text_field_n(F("Suffix"), nn, vb.s[i].post, 7);
    text_field_n(F("JSON-sleutel (optioneel)"), nk, vb.s[i].key, 15);
    select_start_n(F("Decimalen"), nd);
    option(0, F("0"), vb.s[i].dec); option(1, F("1"), vb.s[i].dec); option(2, F("2"), vb.s[i].dec);
    option(3, F("3"), vb.s[i].dec); option(4, F("zoals ontvangen"), vb.s[i].dec);
    select_end();
  }
  form_end(F("Opslaan"));
  fold_end();

  fold(F("weer"), F("Weer-modus"), wx.source ? "internet" : "Home Assistant");
  if (wx.source) { out(F("<small>Laatste poging: ")); out_esc(wx_status()); out(F("</small>")); }
  out(F("<small>Bron Home Assistant: de klok luistert op twee topics (bijv. via mqtt_statestream: het topic van weather.thuis en van een temperatuursensor). "
        "Bron Internet: de klok vraagt het weer elke 15 minuten op bij wttr.in voor de plaats hieronder (naam of breedte,lengte).</small>"));
  form_open(F("weer"));
  select_start(F("Bron"), F("wb"));
  option(0, F("Home Assistant (MQTT)"), wx.source); option(1, F("Internet (wttr.in)"), wx.source);
  select_end();
  text_field(F("Plaats (internet)"), F("wp"), wx.place, 31, F("text"));
  text_field(F("Topic temperatuur (MQTT)"), F("wt"), wx.tempTopic, 63, F("text"));
  text_field(F("JSON-sleutel temperatuur (optioneel)"), F("wk"), wx.tempKey, 15, F("text"));
  text_field(F("Topic weertoestand (MQTT)"), F("wc"), wx.condTopic, 63, F("text"));
  form_end(F("Opslaan"));
  fold_end();

  fold(F("veilig"), F("Wachtwoord en WiFi"), "");
  out(F("<div id='wachtwoord'>"));
  form_open(F("wachtwoord"));
  text_field(F("Nieuw wachtwoord (min. 8 tekens)"), F("nieuw"), "", 63, F("password"));
  text_field(F("Nogmaals"), F("nogmaals"), "", 63, F("password"));
  out(F("<small>Geldt voor deze pagina en voor het setup-netwerk.</small>"));
  form_end(F("Wachtwoord wijzigen"));
  out(F("</div><form method='post' action='/portal' data-q='WiFi-setup openen? Deze pagina is dan even niet bereikbaar.'><input type='hidden' name='t' value='"));
  out(webToken);
  out(F("'><small>Ander WiFi-netwerk: de klok opent het netwerk PongClock-Setup.</small><button class='g'>WiFi-setup openen</button></form>"));
  fold_end();

  fold(F("backup"), F("Back-up"), "download / terugzetten");
  out(F("<p><a href='/backup'>Instellingen downloaden</a></p><small>Tekstbestand zonder wachtwoorden.</small>"));
  file_form(F("herstel"));
  out(F("<label class='r v'><span>Terugzetten uit bestand</span><input type='file' name='bestand' accept='.txt' required></label>"
        "<label class='r'><span>Ook de naam overnemen</span><input type='checkbox' name='naam'></label>"
        "<button>Terugzetten</button></form>"));
  fold_end();

  fold(F("update"), F("Firmware bijwerken"), FW_VERSION);
  file_form(F("update"));
  out(F("<label class='r v'><span>Firmwarebestand (.bin)</span><input type='file' name='firmware' accept='.bin' required></label>"
        "<small>Nu: " FW_VERSION ". Je instellingen blijven bewaard. Haal tijdens de update de stroom er niet af.</small>"
        "<button>Update</button></form>"
        "<div id='upv' hidden><progress id='upp' max='100' value='0' style='width:100%;height:18px;accent-color:#ff9d2e'></progress>"
        "<small id='upt'>Versturen...</small></div>"
        // voortgang in de browser: zelfde formulier, maar via XMLHttpRequest zodat we de upload kunnen volgen
        "<script>(function(){var f=document.querySelector('form[action^=\"/update\"]');if(!f||!window.FormData)return;"
        "f.onsubmit=function(e){e.preventDefault();var fn=(f.elements.firmware.files[0]||{}).name||'';fn=fn.toLowerCase();"
        FW_NAME_CHECK_JS
        "var b=f.querySelector('button'),v=document.getElementById('upv'),"
        "p=document.getElementById('upp'),t=document.getElementById('upt'),x=new XMLHttpRequest();"
        "b.disabled=true;v.hidden=false;"
        "x.upload.onprogress=function(ev){if(ev.lengthComputable){var n=Math.round(ev.loaded*100/ev.total);p.value=n;"
        "t.textContent=n<100?'Versturen: '+n+'%':'Ontvangen, de klok controleert en schrijft de firmware...'}};"
        "x.onload=function(){document.open();document.write(x.responseText);document.close()};"
        "x.onerror=function(){b.disabled=false;t.textContent='Versturen mislukt: klok niet bereikbaar.'};"
        "x.open('POST',f.action);x.send(new FormData(f))}})()</script>"));
  fold_end();

  out(F("<form id='herstart' method='post' action='/herstart' data-q='De klok herstarten?'><input type='hidden' name='t' value='"));
  out(webToken);
  out(F("'><button class='red'>Klok herstarten</button></form></div>"));

  page_script();
  page_foot();
}

// wachtwoord en (bij formulieren) token controleren
static bool web_guard(bool post) {
#if !BOARD_CYD
  web.keepAlive(false);                   // na elk antwoord de verbinding sluiten: de klok bedient er maar een tegelijk
#endif
  if (strlen(cfg.portalPw) < 8) {                                       // nog geen wachtwoord: hier meteen een kiezen
    web.send_P(403, PSTR("text/html; charset=utf-8"), PSTR("<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<title>Pong Klok</title></head><body style='font-family:sans-serif;max-width:420px;margin:2em auto;padding:0 1em'>"
               "<h2>Pong Klok: eerste keer</h2>"
               "<p>Er is nog geen portalwachtwoord. Kies er hier een (8 tot 63 tekens). Daarmee log je daarna in op deze pagina "
               "(gebruikersnaam: <b>admin</b>).</p>"
               "<form method='post' action='/eerstewachtwoord'>"
               "<input type='password' name='pw' minlength='8' maxlength='63' required style='width:100%;padding:8px;font-size:1em'><br><br>"
               "<button style='padding:10px 20px;font-size:1em'>Opslaan</button></form></body></html>"));
    return false;
  }
  if (!web.authenticate("admin", cfg.portalPw)) {
    web.requestAuthentication(BASIC_AUTH, "Pong Klok", "Inloggen mislukt (gebruiker: admin)");
    return false;
  }
  if (post && web.arg("t") != webToken) {
    web.send_P(403, PSTR("text/plain; charset=utf-8"), PSTR("Pagina verlopen: ga terug, ververs en probeer opnieuw."));
    return false;
  }
  return true;
}

// mag dit bestand ontvangen worden? (wachtwoord en token, vóór er iets mee gebeurt)
static bool upload_allowed() {
  return strlen(cfg.portalPw) >= 8 && web.authenticate("admin", cfg.portalPw) && web.arg("t") == webToken;
}

static void done(const char *section, int error = 0) {
  char loc[40];
  if (error) snprintf(loc, sizeof(loc), "/?fout=%d#%s", error, section);
  else snprintf(loc, sizeof(loc), "/?ok=1#%s", section);
  web.sendHeader(F("Location"), loc);
  web.send_P(303, PSTR("text/plain"), PSTR(""));
}

static void copy_arg(const char *name, char *dst, size_t size) {
  String v = web.arg(name);
  v.trim();
  size_t n = v.length();
  if (n >= size) {                        // niet midden in een UTF-8 teken afbreken
    n = size - 1;
    while (n && ((uint8_t)v[n] & 0xC0) == 0x80) n--;
  }
  memcpy(dst, v.c_str(), n);
  dst[n] = 0;
}

// Weergave: elke keuze komt meteen binnen, zonder de pagina opnieuw te laden.
// Alleen wat is meegestuurd verandert; een oude pagina zet de rest dus niet terug.
static void post_klok() {
  if (!web_guard(true)) return;
  long m = parse_int(web.arg("modus").c_str(), 0, NUM_DISPLAY_MODES, -1);
  long a = parse_int(web.arg("ampm").c_str(), 0, 1, -1);
  long r = parse_int(web.arg("random").c_str(), 0, 1, -1);
  long rh = web.arg("randomuren").length() ? parse_int(web.arg("randomuren").c_str(), 0, 24, -1) : -1;
  long rmin = web.arg("randommin").length() ? parse_int(web.arg("randommin").c_str(), 0, 59, -1) : -1;
  long p = parse_int(web.arg("pongknipper").c_str(), 0, 1, -1);
  long d = parse_int(web.arg("autodatum").c_str(), 0, 1, -1);
  long ny = parse_int(web.arg("nieuwjaar").c_str(), 0, 1, -1);
  long fr = parse_int(web.arg("lijst").c_str(), 0, FRAME_COUNT - 1, -1);
#if BOARD_CYD
  bool hasT = web.hasArg("titel");
  long lc = parse_int(web.arg("ledkleur").c_str(), 0, LED_COLOR_COUNT - 1, -1);
  long tk[TOUCH_GESTURES];
  bool anyTk = false;
  for (byte g = 0; g < TOUCH_GESTURES; g++) {
    char nm[6];
    snprintf(nm, sizeof(nm), "tik%d", g);
    tk[g] = parse_int(web.arg(nm).c_str(), 0, TACT_COUNT - 1, -1);
    if (tk[g] >= 0) anyTk = true;
  }
#else
  bool hasT = false;
  long lc = -1;
  bool anyTk = false;
#endif
  bool anyR = false;
  for (int i = 0; i <= NUM_DISPLAY_MODES; i++) {
    char key[4]; snprintf(key, sizeof(key), "r%d", i);
    if (web.hasArg(key)) { anyR = true; break; }
  }
  if (m < 0 && a < 0 && r < 0 && rh < 0 && rmin < 0 && p < 0 && d < 0 && ny < 0 && fr < 0 && !hasT && lc < 0 && !anyTk && !anyR) { web.send_P(400, PSTR("text/plain"), PSTR("ongeldig")); return; }
  int current = pendingMode >= 0 ? pendingMode : clock_mode <= NUM_DISPLAY_MODES ? clock_mode : cfg.mode;
  if (r >= 0) apply_random(r);
  if (rh >= 0 || rmin >= 0) {
    int hours = rh >= 0 ? rh : (ex.randomMins / 60);
    int mins = rmin >= 0 ? rmin : (ex.randomMins % 60);
    long total = hours * 60L + mins;
    if (total < 1) total = 1;
    if (total > 1440) total = 1440;
    apply_random_mins(total);
  }
  // random-masker: als minstens één r0..r9 is meegestuurd, bouw het masker op
  if (anyR) {
    uint32_t mask = 0;
    for (int i = 0; i <= NUM_DISPLAY_MODES; i++) {
      char key[4];
      snprintf(key, sizeof(key), "r%d", i);
      // live-js stuurt '0' of '1'; klassiek form alleen aanwezige checkboxes
      if (web.hasArg(key)) {
        long v = parse_int(web.arg(key).c_str(), 0, 1, 0);
        if (v) mask |= (1UL << i);
      }
    }
    apply_random_mask(mask);
  }
  if (p >= 0) apply_pong_blink(p);
  if (d >= 0) apply_auto_date(d);
  if (ny >= 0) apply_ny(ny);
  if (fr >= 0) apply_frame(fr);
#if BOARD_CYD
  if (hasT) apply_title(web.arg("titel").c_str());
  if (lc >= 0) apply_led_color(lc);
  for (byte g = 0; g < TOUCH_GESTURES; g++) if (tk[g] >= 0) apply_touch_act(g, tk[g]);
#endif
  if (m >= 0 && m != current) request_mode(m);
  if (a >= 0 && a != ampm) apply_ampm(a);
  web.send_P(200, PSTR("text/plain"), PSTR("ok"));
}

// de helderheidsschuif: meteen toepassen, zonder de pagina opnieuw te laden
static void post_licht() {
  if (!web_guard(true)) return;
  long l = parse_int(web.arg("licht").c_str(), 0, 15, -1);
  if (l < 0) { web.send_P(400, PSTR("text/plain"), PSTR("ongeldig")); return; }
  if (l != brightness) apply_brightness(l);
  web.send_P(200, PSTR("text/plain"), PSTR("ok"));
}

static void post_wekker() {
  if (!web_guard(true)) return;
  if (web.arg("actie") == "stop") request_timer(0);
  else {
    long m = web.arg("min").length() ? parse_int(web.arg("min").c_str(), 0, TIMER_MAX_MIN, -1) : 0;
    long sec = web.arg("sec").length() ? parse_int(web.arg("sec").c_str(), 0, 59, -1) : 0;
    long total = m * 60 + sec;
    if (m < 0 || sec < 0 || total <= 0 || total > TIMER_MAX_MIN * 60L) { done("wekker", 5); return; }
    request_timer(total);
  }
  done("wekker");
}

static void post_datum() {
  if (!web_guard(true)) return;
  request_date();
  done("klok");
}

#if BOARD_CYD
static void post_aanraakcal() {
  if (!web_guard(true)) return;
  if (web.arg("actie") == "standaard") touch_cal_reset();
  else touch_cal_request();
  done("klok");
}
#endif

static void post_nytest() {
  if (!web_guard(true)) return;
  request_ny_test();
  done("klok");
}

static void post_tijd() {
  if (!web_guard(true)) return;
  int y, mo, d, h, mi;
  if (sscanf(web.arg("wanneer").c_str(), "%d-%d-%dT%d:%d", &y, &mo, &d, &h, &mi) != 5 || y < 2024 || y > 2099 ||
      !date_valid(d, mo) || (mo == 2 && d == 29 && y % 4) || h < 0 || h > 23 || mi < 0 || mi > 59) { done("tijd", 1); return; }
  time_set_local(y, mo, d, h, mi);
  pendingRefresh = true;
  done("tijd");
}

static void post_slaap() {
  if (!web_guard(true)) return;
  int from = parse_hhmm(web.arg("van").c_str()), to = parse_hhmm(web.arg("tot").c_str());
  if (from < 0 || to < 0 || from == to) { web.send_P(400, PSTR("text/plain"), PSTR("ongeldig")); return; }
  ex.sleepStart = from;
  ex.sleepEnd = to;
  ex.sleepDim = parse_int(web.arg("soort").c_str(), 0, 2, ex.sleepDim);
  ex.dimLevel = parse_int(web.arg("dim").c_str(), 0, 15, ex.dimLevel);
  ex.sleepNotify = web.hasArg("meld");
  apply_sleep(web.hasArg("aan"));       // slaat ook op
  pendingRefresh = true;
  web.send_P(200, PSTR("text/plain"), PSTR("ok"));
}

static void post_dagen() {
  if (!web_guard(true)) return;
  Event (&list)[EVENT_COUNT] = evWork;
  memset(list, 0, sizeof(list));
  int n = 0;
  for (int i = 0; i < EVENT_COUNT; i++) {
    char key[5], text[EVENT_TEXT + 1];
    snprintf(key, sizeof(key), "x%d", i);
    copy_arg(key, text, sizeof(text));
    snprintf(key, sizeof(key), "d%d", i);
    long d = parse_int(web.arg(key).c_str(), 1, 31, 0);
    snprintf(key, sizeof(key), "m%d", i);
    long m = parse_int(web.arg(key).c_str(), 1, 12, 0);
    if (!text[0]) continue;
    if (!date_valid(d, m)) { done("dagen", 3); return; }
    list[n].day = d;
    list[n].month = m;
    strlcpy(list[n].text, text, sizeof(list[n].text));
    n++;
  }
  memcpy(ex.events, list, sizeof(ex.events));
  ex.eventsEvery = parse_int(web.arg("elke").c_str(), 0, 60, ex.eventsEvery);
  settings_save();
  done("dagen");
}

static void post_melding() {
  if (!web_guard(true)) return;
  apply_notify_style(parse_int(web.arg("stijl").c_str(), 0, NOTIFY_STYLES - 1, ex.notifyStyle));
  apply_icon_move(parse_int(web.arg("beweeg").c_str(), 0, ICON_MOVE_CHOICES - 1, ex.iconStill));
  request_notification(web.arg("tekst").c_str());
  done("melding");
}

static void post_naam() {
  if (!web_guard(true)) return;
  char raw[NAME_MAX + 1], clean[NAME_MAX + 1];
  copy_arg("naam", raw, sizeof(raw));
  name_clean(raw, clean, sizeof(clean));
  if (!strcmp(clean, DEFAULT_NAME)) clean[0] = 0;
  if (!strcmp(clean, nm.name)) { done("naam"); return; }
  memset(nm.name, 0, sizeof(nm.name));
  strlcpy(nm.name, clean, sizeof(nm.name));
  settings_save();
  // het oude .local-adres vervalt: daarom geen doorverwijzing maar links naar het nieuwe adres
  page_head();
  out(F("<p class='m'>Naam opgeslagen.</p><p>Nieuw adres: <a href='http://"));
  out(host_name()); out(F(".local/'>http://")); out(host_name()); out(F(".local</a></p><p>Of via het IP-adres: <a href='http://"));
  String ip = WiFi.localIP().toString();
  out(ip.c_str()); out(F("/'>http://")); out(ip.c_str()); out(F("</a></p>"));
  page_foot();
  net_rename();
}

static void post_mqtt() {
  if (!web_guard(true)) return;
  mqtt_stop();
  copy_arg("host", ex.mqttHost, sizeof(ex.mqttHost));
  ex.mqttPort = parse_int(web.arg("poort").c_str(), 1, 65535, 1883);
  copy_arg("gebruiker", ex.mqttUser, sizeof(ex.mqttUser));
  if (web.hasArg("wis")) ex.mqttPass[0] = 0;
  else if (web.arg("ww").length()) strlcpy(ex.mqttPass, web.arg("ww").c_str(), sizeof(ex.mqttPass));
  settings_save();
  mqtt_reconfigure();
  done("mqtt");
}

// zonder trim: spaties voor/na de waarde horen erbij (bijv. " W")
static void copy_arg_raw(const char *name, char *dst, size_t size) {
  String v = web.arg(name);
  size_t n = v.length();
  if (n >= size) {
    n = size - 1;
    while (n && ((uint8_t)v[n] & 0xC0) == 0x80) n--;
  }
  memcpy(dst, v.c_str(), n);
  dst[n] = 0;
}

static void post_waarden() {
  if (!web_guard(true)) return;
  vb.style = parse_int(web.arg("w").c_str(), 0, 1, 0);
  vb.speed = parse_int(web.arg("sn").c_str(), 3, 30, 8);
  vb.every = parse_int(web.arg("wi").c_str(), 2, 255, 4);
  vb.flags = VB_INIT | (web.hasArg("ro") ? VB_RANDOM : 0);
  for (int i = 0; i < 4; i++) {
    char nt[3] = { 't', (char)('1' + i), 0 }, nv[3] = { 'v', (char)('1' + i), 0 }, nn[3] = { 'n', (char)('1' + i), 0 };
    char nk[3] = { 'k', (char)('1' + i), 0 }, nd[3] = { 'd', (char)('1' + i), 0 };
    copy_arg(nt, vb.s[i].topic, sizeof(vb.s[i].topic));
    copy_arg_raw(nv, vb.s[i].pre, sizeof(vb.s[i].pre));
    copy_arg_raw(nn, vb.s[i].post, sizeof(vb.s[i].post));
    copy_arg(nk, vb.s[i].key, sizeof(vb.s[i].key));
    vb.s[i].dec = parse_int(web.arg(nd).c_str(), 0, 4, 1);
    char na_[3] = { 'a', (char)('1' + i), 0 };
    if (web.hasArg(na_)) vb.flags |= VB_ON(i);
    mqtt_value_clear(i);                      // oude waarde weg: de nieuwe komt met het volgende bericht
  }
  settings_save();
  mqtt_value_subscribe();
  done("waarden");
}

static void post_weer() {
  if (!web_guard(true)) return;
  byte src = parse_int(web.arg("wb").c_str(), 0, 1, 1);
  copy_arg("wp", wx.place, sizeof(wx.place));
  copy_arg("wt", wx.tempTopic, sizeof(wx.tempTopic));
  copy_arg("wk", wx.tempKey, sizeof(wx.tempKey));
  copy_arg("wc", wx.condTopic, sizeof(wx.condTopic));
  wx.source = src;
  wx_refresh();
  settings_save();
  mqtt_wx_subscribe();
  done("weer");
}

static void post_ntp() {
  if (!web_guard(true)) return;
  char loc[20];
  snprintf(loc, sizeof(loc), "/?ntp=%d#sync", ntp_sync_request());
  web.sendHeader(F("Location"), loc);
  web.send_P(303, PSTR("text/plain"), PSTR(""));
}

static void post_bron() {
  if (!web_guard(true)) return;
  char ntp[sizeof(cfg.ntp)];
  copy_arg("ntp", ntp, sizeof(ntp));
  long zone = parse_int(web.arg("zone").c_str(), 0, TIME_ZONE_COUNT - 1, -1);     // -1 = niet wijzigen
  if (zone >= 0) tz_string(zone, web.hasArg("zomer"), cfg.tz, sizeof(cfg.tz));
  if (ntp[0]) strlcpy(cfg.ntp, ntp, sizeof(cfg.ntp));
  settings_save();
  time_apply_settings();
  pendingRefresh = true;
  done("bron");
}

static void post_wachtwoord() {
  if (!web_guard(true)) return;
  String a = web.arg("nieuw");
  if (a.length() < 8 || a.length() >= sizeof(cfg.portalPw) || a != web.arg("nogmaals")) { done("wachtwoord", 4); return; }
  strlcpy(cfg.portalPw, a.c_str(), sizeof(cfg.portalPw));
  settings_save();
  done("wachtwoord");
}

// eerste keer: een portalwachtwoord kiezen via de webpagina (alleen zolang er nog geen is)
static void post_eerstewachtwoord() {
#if !BOARD_CYD
  web.keepAlive(false);
#endif
  if (strlen(cfg.portalPw) >= 8) { web.send_P(403, PSTR("text/plain; charset=utf-8"), PSTR("Er is al een portalwachtwoord.")); return; }
  String pw = web.arg("pw");
  if (pw.length() < 8 || pw.length() >= sizeof(cfg.portalPw)) {
    web.send_P(400, PSTR("text/plain; charset=utf-8"), PSTR("Het wachtwoord moet 8 tot 63 tekens lang zijn."));
    return;
  }
  strlcpy(cfg.portalPw, pw.c_str(), sizeof(cfg.portalPw));
  settings_save();
  web.send_P(200, PSTR("text/html; charset=utf-8"), PSTR("<!DOCTYPE html><html><head><meta charset='utf-8'><meta http-equiv='refresh' content='2;url=/'></head>"
             "<body style='font-family:sans-serif;margin:2em'>Wachtwoord opgeslagen. Je gaat zo naar de klok: log in met gebruikersnaam <b>admin</b>.</body></html>"));
}

static void post_portal() {
  if (!web_guard(true)) return;
  web.send_P(200, PSTR("text/plain; charset=utf-8"), PSTR("De klok opent nu het netwerk PongClock-Setup (wachtwoord: je portalwachtwoord)."));
  request_portal();
}

static void post_herstart() {
  if (!web_guard(true)) return;
  web.send_P(200, PSTR("text/plain; charset=utf-8"), PSTR("De klok herstart. Ververs de pagina over een halve minuut."));
  request_restart();
}

#if BOARD_CYD
// ---- Home Assistant-scherm (hadash.ino)
// De knop "Dashboards ophalen" draait in de browser: die praat via de WebSocket-API met Home Assistant
// (lovelace/dashboards/list en lovelace/config) en zet per dashboard de gevonden entiteiten in het tekstvak.
// Zo hoeft de klok zelf geen grote JSON te lezen.
static void web_hd_fold() {
  char info[32];
  if (!hd_url()[0] || !hd_has_token()) strlcpy(info, "niet ingesteld", sizeof(info));
  else snprintf(info, sizeof(info), "%d pagina's", hd_page_count());
  fold(F("hadash"), F("Home Assistant-scherm"), info);
  out(F("<small>Houd je vinger even op het scherm van de klok: het wisselt naar Home Assistant. Linksboven op <b>&lt; Klok</b> tikken = terug. "
        "Tik op een tegel om te schakelen. Thermostaat, gordijnen, kranen, media, alarm, slot, getallen en tellers hebben een eigen scherm; "
        "een lamp ook, als je de tegel even vasthoudt (helderheid). Een tegel zonder actie (sensor) of even vasthouden: infoscherm. Na de time-out hieronder zonder aanraken gaat de klok terug.</small>"));
  if (!hd_fs_ok()) out(F("<p class='m f'>De opslag werkt niet: kies bij het uploaden Partition Scheme \"Minimal SPIFFS\".</p>"));
  form_open(F("hadash"));
  text_field(F("Adres van Home Assistant"), F("hu"), hd_url(), HD_URL_MAX - 1, F("text"));
  out(F("<small>Bijvoorbeeld http://192.168.1.10:8123 (een IP-adres werkt het betrouwbaarst) of https://... (zonder certificaatcontrole).</small>"));
  text_field(hd_has_token() ? F("Token (leeg = ongewijzigd)") : F("Token"), F("ht"), "", HD_TOKEN_MAX - 1, F("password"));
  out(F("<small>In Home Assistant: klik linksonder op je naam > Beveiliging > Langlevende toegangstokens > Token aanmaken.</small>"));
  check_field(F("Opgeslagen token wissen"), F("hw"), false);
  {
    char v[8];
    snprintf(v, sizeof(v), "%d", hd_timeout());
    text_field(F("Time-out (seconden, 0 = uit)"), F("hto"), v, 4, F("number"));
    out(F("<small>Zo lang niets aangeraakt: het scherm gaat terug naar de klok. 0 = nooit vanzelf terug.</small>"));
  }
  out(F("<button type='button' id='haf' class='g'>Dashboards ophalen uit Home Assistant</button><small id='has'></small><div id='hak'></div>"
        "<label class='r v'><span>Pagina's (# Titel, daaronder een entiteit per regel; eigen naam: entiteit | Naam)</span>"
        "<textarea name='hp' id='hap' rows='12' data-max='" ));
  out((long)HD_TEXT_MAX);
  out(F("' spellcheck='false' autocomplete='off' style='width:100%;box-sizing:border-box;font-family:monospace;font-size:.85em' "
        "placeholder='# Verlichting&#10;light.woonkamer&#10;light.tas_keuken_keuken_licht | Keuken&#10;&#10;# Thermostaat&#10;climate.woonkamer'>"));
  out_esc(hd_pages_text().c_str());
  out(F("</textarea></label><small id='hal'></small><small>Wil je een andere naam op de tegel dan die uit Home Assistant, zet die dan achter een | "
        "(bijvoorbeeld <b>light.tas_keuken_keuken_licht | Keuken</b>). Op een tegel passen 12 tekens; een langere naam wordt afgekapt. "
        "<br><b>Knoppenpagina</b> (bijv. een afstandsbediening): een regel die met &gt; begint is een knop: "
        "<b>&gt; Label | domein.dienst | entiteit | {data}</b>, eventueel met <b>|| domein.dienst | entiteit | {data}</b> voor lang indrukken. "
        "Korter: zet onder de titel een standaard-regel <b>= domein.dienst | entiteit | {data}</b>; dan is een knop alleen "
        "<b>&gt; Label | {data}</b> (en <b>|| {data}</b>), en komt de data van de knop bij die van de standaard. "
        "Een regel met alleen <b>-</b> begint een nieuwe rij (hooguit 6 knoppen per rij, 8 rijen). Symbolen als label: [op] [neer] [links] [rechts] "
        "[ok] [play] [vorige] [volgende] [aan]. Voorbeeld: <b>&gt; [op] | remote.send_command | remote.tv | {\"command\":\"DPAD_UP\"}</b>. "
        "<b>Dashboards ophalen</b> haalt al je dashboards op (ook het Overzicht en verborgen dashboards, per tabblad) en daarnaast alles "
        "per ruimte. Vink daarna aan welke pagina's, tegels en knoppenrijen je wilt (klik op een pagina om de inhoud te zien, de titel kun je "
        "aanpassen) en klik op Lijst maken. Knoppen met een actie (call-service) worden knoppenpagina's. "
        "<b>Tegels en knoppen samen</b> op een pagina kan ook: alles komt in de volgorde van de lijst, tegels twee naast elkaar, "
        "elke groep knoppen op een eigen rij, 4 rijen per scherm (meer: rechtsboven bladeren).<br>"
        "Hooguit 10 pagina's met elk 24 entiteiten. Elke soort entiteit wordt getoond; wat je per soort kunt bedienen staat in de README "
        "(tabel Home Assistant-soorten). Camerabeeld kan het scherm niet laten zien.</small>"));
  out(F("<p id='hav' class='m' style='margin:.5em 0'></p>"));
  form_end(F("Opslaan en verbinding testen"));
  out(F(R"JS(<script>(function(){var d=document,b=d.getElementById('haf'),s=d.getElementById('has'),K=d.getElementById('hak');if(!b)return;)JS" "\n"
        R"JS(var DOM='light|switch|input_boolean|fan|climate|water_heater|cover|valve|scene|script|button|input_button|alarm_control_panel|lock|media_player|vacuum|lawn_mower|humidifier|siren|automation|remote|number|input_number|select|input_select|counter|timer|group|sensor|binary_sensor|weather|camera|image|person|device_tracker|sun|update|event|input_text|input_datetime|text|date|time|datetime|todo|calendar|air_quality|schedule',)JS" "\n"
        R"JS(RE=new RegExp('^('+DOM+')\\.[a-z0-9_]+$'),MP=10,ME=24,MR=8,MK=200;)JS" "\n"
        R"JS(var A=d.getElementById('hap'),V=d.getElementById('hav'),N=d.getElementById('hal'),MX=A?+A.getAttribute('data-max'):0;)JS" "\n"
        R"JS(function bytes(t){return unescape(encodeURIComponent(t)).length})JS" "\n"
        R"JS(function upd(){if(!A||!N)return;var n=bytes(A.value);N.textContent=n+' van '+MX+' tekens'+(n>MX?': te lang, haal regels weg of gebruik de korte vorm (= standaard-regel).':'');N.style.color=n>MX?'#f66':''}if(A){A.oninput=upd;upd()})JS" "\n"
        R"JS(function say(t,bad){if(!V)return;V.textContent=t;V.style.color=bad?'#f66':'';V.scrollIntoView({block:'center'})})JS" "\n"
        R"JS(if(A&&A.form)A.form.onsubmit=function(e){var f=A.form;if(!A.name)return true;e.preventDefault();)JS" "\n"
        R"JS(var n=bytes(A.value);if(n>MX){say('Niet opgeslagen: de lijst is te lang ('+n+' tekens, hooguit '+MX+'). Haal regels weg of gebruik de korte vorm.',1);return false})JS" "\n"
        R"JS(if(!A.value.trim()){A.value='';say('Opslaan (lege lijst)...');f.submit();return false})JS" "\n"
        R"JS(say('Opslaan...');fetch('/hapages?t='+encodeURIComponent(f.elements.t.value),{method:'POST',)JS" "\n"
        R"JS(headers:{'Content-Type':'text/plain;charset=utf-8'},body:A.value}).then(function(r){if(!r.ok)return r.text().then(function(x){throw r.status+' '+x});)JS" "\n"
        R"JS(say('Pagina\'s opgeslagen, nu de rest en de verbinding testen...');A.removeAttribute('name');f.submit()}))JS" "\n"
        R"JS(.catch(function(x){say('Niet opgeslagen: '+x+'. Probeer opnieuw (of ververs de pagina).',1)});return false};)JS" "\n"
        R"JS(b.onclick=function(){var f=b.form||d.querySelector('form[action^="/hadash"]'),u=f.elements.hu.value.trim().replace(/\/+$/,''),)JS" "\n"
        R"JS(t=f.elements.ht.value.trim();if(!/^https?:\/\//.test(u))u='http://'+u;s.textContent='Verbinden met '+u+' ...';)JS" "\n"
        R"JS((t?Promise.resolve(t):fetch('/hatoken').then(function(r){return r.text()})).then(function(k){go(u,k)})};)JS" "\n"
        R"JS(// ---- knoppen (call-service / perform-action) uit een dashboard)JS" "\n"
        R"JS(function act(a){if(!a||!/^(call-service|perform-action)$/.test(a.action))return null;var s=a.service||a.perform_action;if(!s)return null;)JS" "\n"
        R"JS(var d=JSON.parse(JSON.stringify(a.data||a.service_data||{})),t=a.target||{},e=t.entity_id||d.entity_id||'';delete d.entity_id;delete d.hold_action;delete d.tap_action;)JS" "\n"
        R"JS(if(Array.isArray(e))e=e[0];return{s:s,e:e,d:d}})JS" "\n"
        R"JS(var OWN=['command','hold_secs','num_repeats','activity'];function rest(d){var r={};for(var q in d)if(OWN.indexOf(q)<0)r[q]=d[q];return r})JS" "\n"
        R"JS(function own(d){var r={};for(var q in d)if(OWN.indexOf(q)>=0)r[q]=d[q];return r})JS" "\n"
        R"JS(function sig(a){return a.s+'|'+a.e+'|'+JSON.stringify(rest(a.d))})JS" "\n"
        R"JS(function full(a){var j=JSON.stringify(a.d);return a.s+' | '+a.e+(j=='{}'?'':' | '+j)})JS" "\n"
        R"JS(function isKey(o){return o&&o.type=='button'&&!o.entity&&act(o.tap_action)})JS" "\n"
        R"JS(var CM={DPAD_UP:'[op]',DPAD_DOWN:'[neer]',DPAD_LEFT:'[links]',DPAD_RIGHT:'[rechts]',DPAD_CENTER:'[ok]',BACK:'Terug',HOME:'Home',)JS" "\n"
        R"JS(MEDIA_PLAY_PAUSE:'[play]',MEDIA_PREVIOUS:'[vorige]',MEDIA_NEXT:'[volgende]',MEDIA_REWIND:'<<',MEDIA_FAST_FORWARD:'>>',MEDIA_STOP:'Stop',)JS" "\n"
        R"JS(Mute:'Stil',VolumeDown:'Vol-',VolumeUp:'Vol+',Source:'Bron',PowerToggle:'[aan]',ChannelUp:'K+',ChannelDown:'K-',Ambilight:'Ambi',)JS" "\n"
        R"JS(VOLUME_UP:'Vol+',VOLUME_DOWN:'Vol-',VOLUME_MUTE:'Stil',POWER:'[aan]',MENU:'Menu',CHANNEL_UP:'K+',CHANNEL_DOWN:'K-'},)JS" "\n"
        R"JS(IM={'arrow-up-bold':'[op]','arrow-down-bold':'[neer]','arrow-left-bold':'[links]','arrow-right-bold':'[rechts]','chevron-up':'[op]',)JS" "\n"
        R"JS('chevron-down':'[neer]','chevron-left':'[links]','chevron-right':'[rechts]',circle:'[ok]','play-pause':'[play]',play:'[play]',)JS" "\n"
        R"JS('skip-previous':'[vorige]','skip-next':'[volgende]',power:'[aan]','volume-off':'Stil','volume-mute':'Stil','volume-high':'Vol+',)JS" "\n"
        R"JS('volume-plus':'Vol+','volume-medium':'Vol-','volume-minus':'Vol-',home:'Home','home-outline':'Home','import':'Bron',)JS" "\n"
        R"JS('arrow-collapse-up':'K+','arrow-collapse-down':'K-',youtube:'YouTube',netflix:'Netflix','television-ambient-light':'Ambi'};)JS" "\n"
        R"JS(function lab(b){var a=b.tap_action,dd=a.data||a.service_data||{},c=dd.command,ic=(b.icon||'').replace(/^.*:/,'');)JS" "\n"
        R"JS(if(b.name&&typeof b.name=='string')return b.name;if(Array.isArray(c))c=c[0];if(c&&CM[c])return CM[c];if(IM[ic])return IM[ic];)JS" "\n"
        R"JS(if(c)return String(c).slice(0,10);if(ic)return ic.charAt(0).toUpperCase()+ic.slice(1,8);)JS" "\n"
        R"JS(return(a.service||a.perform_action||'?').replace(/^.*\./,'').slice(0,10)})JS" "\n"
        R"JS(function keys(c){var R=[];(function walk(o){if(!o||typeof o!='object')return;)JS" "\n"
        R"JS(if((o.type=='grid'||o.type=='horizontal-stack')&&Array.isArray(o.cards)&&o.cards.some(isKey)){)JS" "\n"
        R"JS(var n=o.type=='grid'?(o.columns||3):o.cards.length,row=[];o.cards.forEach(function(b){if(!isKey(b))return;var h=act(b.hold_action);)JS" "\n"
        R"JS(row.push({l:lab(b).replace(/[|>\r\n]/g,' ').trim()||'?',t:act(b.tap_action),h:h});if(row.length>=n){R.push(row);row=[]}});)JS" "\n"
        R"JS(if(row.length)R.push(row);return}for(var q in o)walk(o[q])})(c);return R})JS" "\n"
        R"JS(function kpage(title,rows){var c={};rows.forEach(function(r){r.forEach(function(k){[k.t,k.h].forEach(function(a){if(a){var g=sig(a);c[g]=(c[g]||0)+1}})})});)JS" "\n"
        R"JS(var cur='',o='# '+title+'\n';function one(a){return sig(a)==cur?JSON.stringify(own(a.d)):full(a)})JS" "\n"
        R"JS(rows.forEach(function(r,ri){if(ri)o+='-\n';r.forEach(function(k){var g=sig(k.t);if(g!=cur&&c[g]>=2){cur=g;var j=JSON.stringify(rest(k.t.d));)JS" "\n"
        R"JS(o+='= '+k.t.s+' | '+k.t.e+(j=='{}'?'':' | '+j)+'\n'}o+='> '+k.l+' | '+one(k.t)+(k.h?' || '+one(k.h):'')+'\n';)JS" "\n"
        R"JS([k.t,k.h].forEach(function(a){if(a)c[sig(a)]--})})});return o+'\n'})JS" "\n"
        R"JS(// ---- entiteiten uit een dashboard: elke tekst die op een entiteit lijkt, met de eigen naam van de kaart als die er is)JS" "\n"
        R"JS(function ents(c){var r=[],z={};(function walk(o){if(typeof o=='string'){if(RE.test(o)&&!z[o]){z[o]=1;r.push({id:o})}})JS" "\n"
        R"JS(else if(o&&typeof o=='object'){if(isKey(o))return;if(typeof o.entity=='string'&&typeof o.name=='string'&&o.name.trim()&&RE.test(o.entity)&&!z[o.entity]){)JS" "\n"
        R"JS(z[o.entity]=1;r.push({id:o.entity,n:o.name.trim().replace(/[|\s]+/g,' ')})}for(var q in o)walk(o[q])}})(c);return r})JS" "\n"
        R"JS(// ---- ophalen via de WebSocket-API van Home Assistant)JS" "\n"
        R"JS(var P=[],ST={},REG=null,DEV={},AR=[],DL=[],DC={},err=[];)JS" "\n"
        R"JS(function go(u,k){var w,id=0,wait={};try{w=new WebSocket(u.replace(/^http/,'ws')+'/api/websocket')}catch(e){s.textContent='Ongeldig adres.';return})JS" "\n"
        R"JS(P=[];ST={};REG=null;DEV={};AR=[];DL=[];DC={};err=[];)JS" "\n"
        R"JS(function ask(m,cb){m.id=++id;wait[id]=cb;w.send(JSON.stringify(m))})JS" "\n"
        R"JS(var open=0;function done(){if(--open==0){w.close();build()}})JS" "\n"
        R"JS(function q(m,cb){open++;ask(m,function(r){try{cb(r)}catch(e){err.push(String(e))}done()})})JS" "\n"
        R"JS(w.onerror=function(){s.textContent='Geen verbinding met '+u+'. Klopt het adres (http of https, poort 8123)?'};)JS" "\n"
        R"JS(w.onmessage=function(ev){var m=JSON.parse(ev.data);)JS" "\n"
        R"JS(if(m.type=='auth_required')w.send(JSON.stringify({type:'auth',access_token:k}));)JS" "\n"
        R"JS(else if(m.type=='auth_invalid'){s.textContent='Het token klopt niet.';w.close()})JS" "\n"
        R"JS(else if(m.type=='auth_ok'){s.textContent='Verbonden, dashboards ophalen...';)JS" "\n"
        R"JS(q({type:'get_states'},function(r){if(r.success)r.result.forEach(function(x){ST[x.entity_id]=x})});)JS" "\n"
        R"JS(q({type:'config/area_registry/list'},function(r){if(r.success)AR=r.result});)JS" "\n"
        R"JS(q({type:'config/device_registry/list'},function(r){if(r.success)r.result.forEach(function(x){DEV[x.id]=x})});)JS" "\n"
        R"JS(q({type:'config/entity_registry/list'},function(r){if(r.success)REG=r.result});)JS" "\n"
        R"JS(q({type:'lovelace/config'},function(r){DC['']=r});                        // het standaard-dashboard (Overzicht))JS" "\n"
        R"JS(q({type:'lovelace/dashboards/list'},function(r){if(!r.success){err.push('dashboards: '+(r.error&&r.error.message));return})JS" "\n"
        R"JS(DL=r.result||[];DL.forEach(function(x){q({type:'lovelace/config',url_path:x.url_path},function(c){DC[x.url_path]=c})})})})JS" "\n"
        R"JS(else if(m.type=='result'&&wait[m.id]){var cb=wait[m.id];delete wait[m.id];cb(m)}}})JS" "\n"
        R"JS(// ---- de gevonden pagina's)JS" "\n"
        R"JS(function clean(t){return String(t||'').replace(/[#|\r\n]+/g,' ').replace(/\s+/g,' ').trim()})JS" "\n"
        R"JS(function fname(i){var x=ST[i];return x&&x.attributes&&x.attributes.friendly_name||''})JS" "\n"
        R"JS(function add(src,title,es,rows,on,note){es=es||[];rows=rows||[];if(!es.length&&!rows.length)return;)JS" "\n"
        R"JS(var p={src:src,title:clean(title)||'Pagina',on:on,note:note||'',e:es.map(function(x){return{id:x.id,n:x.n||'',on:true}}),)JS" "\n"
        R"JS(k:rows.map(function(r){return{r:r,on:true}})};P.push(p)})JS" "\n"
        R"JS(var NL={light:'Lampen',switch:'Schakelaars',input_boolean:'Schakelaars',fan:'Ventilatoren',climate:'Klimaat',cover:'Gordijnen',)JS" "\n"
        R"JS(scene:'Scenes',script:'Scripts',media_player:'Media',sensor:'Sensoren',binary_sensor:'Sensoren aan/uit',lock:'Sloten',)JS" "\n"
        R"JS(automation:'Automatiseringen',person:'Personen',device_tracker:'Apparaten',weather:'Weer',camera:'Camera',select:'Keuzes',)JS" "\n"
        R"JS(number:'Getallen',button:'Knoppen',update:'Updates',vacuum:'Stofzuiger'};)JS" "\n"
        R"JS(function vis(x){return!x.disabled_by&&!x.hidden_by&&!x.entity_category&&RE.test(x.entity_id)})JS" "\n"
        R"JS(function auto(){                                                // alles per ruimte, zoals het automatische Overzicht)JS" "\n"
        R"JS(if(!REG){var g={};Object.keys(ST).sort().forEach(function(i){var dm=i.split('.')[0];if(!RE.test(i))return;(g[dm]=g[dm]||[]).push({id:i})});)JS" "\n"
        R"JS(Object.keys(g).forEach(function(dm){add('Alles uit Home Assistant (per soort)',NL[dm]||dm,g[dm],null,false)});return})JS" "\n"
        R"JS(var by={},none={};REG.forEach(function(x){if(!vis(x))return;)JS" "\n"
        R"JS(var dv=DEV[x.device_id],a=x.area_id||(dv&&dv.area_id);if(a)(by[a]=by[a]||[]).push({id:x.entity_id});)JS" "\n"
        R"JS(else{var dm=x.entity_id.split('.')[0];(none[dm]=none[dm]||[]).push({id:x.entity_id})}});)JS" "\n"
        R"JS(AR.slice().sort(function(a,b){return a.name.localeCompare(b.name)}).forEach(function(a){add('Alles uit Home Assistant (per ruimte)',a.name,by[a.area_id],null,false)});)JS" "\n"
        R"JS(Object.keys(none).sort().forEach(function(dm){add('Alles uit Home Assistant (zonder ruimte)',NL[dm]||dm,none[dm],null,false)})})JS" "\n"
        R"JS(function dash(title,r,on,note){if(r&&!r.success&&r.error&&r.error.code=='config_not_found'){AU.push(title);return -1}if(!r||!r.success){err.push(title+': '+(r&&r.error&&r.error.message||'niet gelezen'));return 0})JS" "\n"
        R"JS(var c=r.result||{};if(c.strategy){AU.push(title);return -1}var V=c.views||[],n=0;)JS" "\n"
        R"JS(V.forEach(function(v,i){var vt=V.length>1?(v.title||v.path||('Tab '+(i+1))):title,es,ks;)JS" "\n"
        R"JS(if(v.strategy){if(v.strategy.area){var a=v.strategy.area,L=(REG||[]).filter(function(x){var dv=DEV[x.device_id];return vis(x)&&(x.area_id||(dv&&dv.area_id))==a});)JS" "\n"
        R"JS(add(title,vt,L.map(function(x){return{id:x.entity_id}}),null,on,note);n++}return})JS" "\n"
        R"JS(es=ents(v);ks=keys(v);if(es.length){add(title,vt,es,null,on,note);n++}if(ks.length){add(title,vt+(es.length?' knoppen':''),null,ks,on,note);n++}});return n})JS" "\n"
        R"JS(var AU=[];)JS" "\n"
        R"JS(function build(){var autoUsed=false,manual=0,t;AU=[];)JS" "\n"
        R"JS(t=dash('Overzicht',DC[''],true);if(t<0)autoUsed=true;else manual+=t;)JS" "\n"
        R"JS(DL.forEach(function(x){var h=x.show_in_sidebar===false;t=dash(x.title||x.url_path,DC[x.url_path],!h,h?'verborgen in de zijbalk':'');if(t<0)autoUsed=true;else manual+=t});)JS" "\n"
        R"JS(auto();if(!manual)P.forEach(function(p){if(/per ruimte/.test(p.src))p.on=true});)JS" "\n"
        R"JS(s.textContent=P.length?'Gevonden: '+P.length+' pagina\'s. Kies hieronder wat er op de klok moet en klik op Lijst maken.':'Niets gevonden.';)JS" "\n"
        R"JS(if(AU.length)s.textContent+=' Automatisch gemaakt (staan onder "Alles uit Home Assistant"): '+AU.join(', ')+'.';)JS" "\n"
        R"JS(if(err.length)s.textContent+=' Niet gelukt: '+err.join('; ');show()})JS" "\n"
        R"JS(// ---- kiezen: vinkjes per pagina, per tegel en per knoppenrij)JS" "\n"
        R"JS(function el(t,p,x){var e=d.createElement(t);if(x)e.textContent=x;if(p)p.appendChild(e);return e})JS" "\n"
        R"JS(function box(p,on,f){var c=el('input',p);c.type='checkbox';c.checked=on;c.onchange=function(){f(c.checked);count()};c.style.width='auto';return c})JS" "\n"
        R"JS(function show(){K.innerHTML='';if(!P.length)return;var src='',fs;)JS" "\n"
        R"JS(P.forEach(function(p){if(p.src!=src){src=p.src;fs=el('fieldset',K);fs.style.margin='.6em 0';var lg=el('legend',fs);)JS" "\n"
        R"JS(var all=P.filter(function(q){return q.src==src});box(lg,all.some(function(q){return q.on}),function(v){all.forEach(function(q){q.on=v;q.cb.checked=v})});el('b',lg,' '+src)})JS" "\n"
        R"JS(var row=el('div',fs),dt=el('details',row),sm=el('summary',dt);sm.style.cursor='pointer';)JS" "\n"
        R"JS(p.cb=box(sm,p.on,function(v){p.on=v});var ti=el('input',sm);ti.value=p.title;ti.maxLength=30;ti.style.width='12em';ti.onclick=function(e){e.preventDefault();e.stopPropagation()};ti.onkeydown=function(e){if(e.key=='Enter')e.preventDefault()};ti.onkeyup=function(e){e.preventDefault()};)JS" "\n"
        R"JS(ti.oninput=function(){p.title=clean(ti.value)||'Pagina';count()};)JS" "\n"
        R"JS(var inf=el('small',sm,' '+[p.e.length?p.e.length+' tegels':'',p.k.length?p.k.length+' knoppenrijen':''].filter(String).join(', ')+(p.note?' ('+p.note+')':''));)JS" "\n"
        R"JS(p.e.forEach(function(x){var l=el('label',dt);l.style.display='block';box(l,x.on,function(v){x.on=v});var n=x.n||fname(x.id);el('span',l,' '+x.id+(n?' - '+n:''))});)JS" "\n"
        R"JS(p.k.forEach(function(x){var l=el('label',dt);l.style.display='block';box(l,x.on,function(v){x.on=v});el('span',l,' knoppen: '+x.r.map(function(k){return k.l}).join('  '))})});)JS" "\n"
        R"JS(var bar=el('div',K),b1=el('button',bar,'Lijst maken (vervangen)'),b2=el('button',bar,'Toevoegen aan de lijst');b1.type=b2.type='button';b1.className=b2.className='g';)JS" "\n"
        R"JS(b1.onclick=function(){make(false)};b2.onclick=function(){make(true)};var c=el('small',K);c.id='hac';count()})JS" "\n"
        R"JS(function gen(){var t='',pg=0,ti=0,ky=0,big=[];P.forEach(function(p){if(!p.on)return;)JS" "\n"
        R"JS(var es=p.e.filter(function(x){return x.on});for(var i=0;i<es.length;i+=ME){pg++;t+='# '+p.title+(i?' '+(i/ME+1):'')+'\n'+es.slice(i,i+ME).map(function(x){return x.id+(x.n?' | '+x.n:'')}).join('\n')+'\n\n'})JS" "\n"
        R"JS(if(es.length>ME)big.push(p.title);ti+=es.length;)JS" "\n"
        R"JS(var rs=p.k.filter(function(x){return x.on}).map(function(x){return x.r});for(i=0;i<rs.length;i+=MR){pg++;t+=kpage(p.title+(i?' '+(i/MR+1):''),rs.slice(i,i+MR))})JS" "\n"
        R"JS(rs.forEach(function(r){ky+=r.length})});return{t:t.trim(),p:pg,e:ti,k:ky,big:big}})JS" "\n"
        R"JS(function count(){var c=d.getElementById('hac');if(!c)return;var g=gen(),n=bytes(g.t),w=[];)JS" "\n"
        R"JS(if(g.p>MP)w.push('meer dan '+MP+' pagina\'s: de klok toont alleen de eerste '+MP);if(g.k>MK)w.push('meer dan '+MK+' knoppen: de rest werkt niet');)JS" "\n"
        R"JS(if(n>MX)w.push('te lang om op te slaan (hooguit '+MX+' tekens)');if(g.big.length)w.push('meer dan '+ME+' tegels, wordt in delen gesplitst: '+g.big.join(', '));)JS" "\n"
        R"JS(c.textContent='Keuze: '+g.p+' pagina\'s, '+g.e+' tegels, '+g.k+' knoppen, '+n+' tekens.'+(w.length?' Let op: '+w.join('; ')+'.':'');c.style.color=(g.p>MP||g.k>MK||n>MX)?'#f66':''})JS" "\n"
        R"JS(function make(plus){var g=gen();if(!g.t){say('Niets aangevinkt.',1);return}A.value=plus&&A.value.trim()?A.value.trim()+'\n\n'+g.t:g.t;upd();)JS" "\n"
        R"JS(say('De lijst staat in het tekstvak. Kijk hem na en klik op Opslaan en verbinding testen.'+(bytes(A.value)>MX?' Hij is te lang: vink minder aan.':''),bytes(A.value)>MX)})JS" "\n"
        R"JS(})())JS" "\n"
        "</script>"));
  fold_end();
}

static void post_hadash() {
  if (!web_guard(true)) return;
  int to = web.hasArg("hto") ? web.arg("hto").toInt() : hd_timeout();
  // De pagina's stuurt de browser eerst los naar /hapages (zie het script). Alleen zonder JavaScript zitten ze
  // nog in dit formulier: dan kost een lange lijst (url-gecodeerd tot 3x zo groot) te veel geheugen.
  String pages;
  bool withPages = web.hasArg("hp");
  if (withPages) pages = web.arg("hp");
  hd_save(web.arg("hu").c_str(), web.arg("ht").c_str(), web.hasArg("hw"), withPages ? &pages : nullptr, to);
  int code = hd_test_full();
  char loc[32];
  snprintf(loc, sizeof(loc), "/?ha=%d#hadash", code);
  web.sendHeader(F("Location"), loc);
  web.send_P(303, PSTR("text/plain"), PSTR(""));
}

// de pagina's als platte tekst (POST /hapages?t=..., Content-Type text/plain), vlak voor het formulier
static void handle_hapages() {
  if (!web_guard(true)) return;
  String text = web.hasArg("plain") ? web.arg("plain") : String();   // lege lijst: geen tekst, ook goed
  bool ok = hd_save_pages(text);
  if (!ok && !hd_fs_ok()) { web.send(500, F("text/plain"), F("de opslag werkt niet (Partition Scheme: Minimal SPIFFS?)")); return; }
  web.send(ok ? 200 : 500, F("text/plain"), ok ? F("ok") : F("opslaan mislukt"));
}

// ---- Hardwareknoppen op een MCP23017 (hwkeys.ino)
static void web_hw_fold() {
  const char *st = hw_status();
  char info[32];
  if (!st[0]) strlcpy(info, "geen MCP23017", sizeof(info));
  else snprintf(info, sizeof(info), "MCP23017 op %s", st);
  fold(F("hwknop"), F("Hardwareknoppen"), info);
  out(F("<small>Voor een afstandsbediening met echte knoppen: een MCP23017 op de I2C-bus van de RTC (connector CN1: "
        "GPIO27 = SDA, GPIO22 = SCL, adres 0x20-0x27). Elke knop tussen een pin en GND. "
        "Pinnen: <b>GPA0</b> omhoog, <b>GPA1</b> omlaag, <b>GPA2</b> links, <b>GPA3</b> rechts, <b>GPA4</b> ok, <b>GPA5</b> terug, "
        "<b>GPA6</b> vol+, <b>GPB6</b> vol-, <b>GPB0-GPB5</b> f1-f6 (anders: HW_KEY_PINS in config.h). Zonder MCP23017 werkt de klok gewoon zoals altijd.<br>"
        "<b>Zonder regel in de lijst</b>: op de klok is links knop A, rechts knop B en ok opent het Home Assistant-scherm. "
        "In dat scherm verplaatsen de pijltjes een geel kader, ok drukt in (vasthouden = lang indrukken) en terug gaat een scherm terug "
        "(in het menu: terug naar de klok). Op een knoppenpagina met [op] [neer] [links] [rechts] [ok] drukken de pijltjes en ok die "
        "knoppen meteen in (afstandsbediening), vol+ en vol- de knoppen Vol+ en Vol-.</small>"));
  out(F("<div class='r'><span>Laatst ingedrukt</span><span id='hk'>"));
  {
    char t[40];
    hw_last_text(t, sizeof(t));
    out_esc(t);
  }
  out(F("</span></div>"
        "<script>setInterval(function(){var d=document,f=d.getElementById('hwknop'),e=d.getElementById('hk');"
        "if(!f||!f.open||d.hidden)return;fetch('/tijd',{cache:'no-store'}).then(function(r){return r.json()})"
        ".then(function(j){e.textContent=j.hk}).catch(function(){})},1000)</script>"));   // live zolang het blok open is
  form_open(F("hwkeys"));
  out(F("<label class='r v'><span>Acties (een regel per knop: naam | domein.dienst | entiteit | {data})</span>"
        "<textarea name='hk' rows='8' maxlength='3000' spellcheck='false' autocomplete='off' "
        "style='width:100%;box-sizing:border-box;font-family:monospace;font-size:.85em' "
        "placeholder='= remote.send_command | remote.tv&#10;vol+ | {\"command\":\"VOLUME_UP\"}&#10;vol- | {\"command\":\"VOLUME_DOWN\"}&#10;f1 | light.toggle | light.woonkamer'>"));
  out_esc(hw_text().c_str());
  out(F("</textarea></label><small>Namen: omhoog, omlaag, links, rechts, ok, terug, vol+, vol-, f1 tot f6. Een knop met een regel doet "
        "altijd die actie in Home Assistant, ook op de klok (dus ook pijltjes en terug, als je die een regel geeft). "
        "Zelfde vorm als op een knoppenpagina: met <b>|| domein.dienst | entiteit | {data}</b> voor lang indrukken, en een standaard-regel "
        "<b>= domein.dienst | entiteit | {data}</b> voor de korte vorm <b>vol+ | {data}</b>. Vasthouden herhaalt bij pijltjes en volume "
        "(behalve als de knop een actie voor lang indrukken heeft). Regels met # zijn commentaar.</small>"));
  form_end(F("Opslaan"));
  fold_end();
}

static void post_hwkeys() {
  if (!web_guard(true)) return;
  String t = web.arg("hk");
  done("hwknop", hw_save(t) ? 0 : 6);
}

// het opgeslagen token, voor de knop "Dashboards ophalen" (alleen na inloggen)
static void handle_hatoken() {
  if (!web_guard(false)) return;
  web.sendHeader(F("Cache-Control"), F("no-store"));
  web.send(200, F("text/plain"), hd_token());
}
#endif

void web_begin() {
  static bool routes = false;
  if (!routes) {
    routes = true;
    snprintf(webToken, sizeof(webToken), "%08x", (unsigned)plat_random());
    web.on("/", HTTP_GET, handle_root);
    web.on("/tijd", HTTP_GET, handle_time);
    web.on("/klok", HTTP_POST, post_klok);
    web.on("/licht", HTTP_POST, post_licht);
    web.on("/datum", HTTP_POST, post_datum);
    web.on("/nieuwjaartest", HTTP_POST, post_nytest);
#if BOARD_CYD
    web.on("/aanraakcal", HTTP_POST, post_aanraakcal);
#endif
    web.on("/wekker", HTTP_POST, post_wekker);
    web.on("/backup", HTTP_GET, handle_backup);
    web.on("/herstel", HTTP_POST, post_herstel, upload_restore);
    web.on("/update", HTTP_POST, post_update, upload_firmware);
    web.on("/tijd", HTTP_POST, post_tijd);
    web.on("/slaap", HTTP_POST, post_slaap);
    web.on("/dagen", HTTP_POST, post_dagen);
    web.on("/melding", HTTP_POST, post_melding);
    web.on("/naam", HTTP_POST, post_naam);
    web.on("/mqtt", HTTP_POST, post_mqtt);
    web.on("/waarden", HTTP_POST, post_waarden);
    web.on("/weer", HTTP_POST, post_weer);
    web.on("/bron", HTTP_POST, post_bron);
    web.on("/ntp", HTTP_POST, post_ntp);
    web.on("/wachtwoord", HTTP_POST, post_wachtwoord);
    web.on("/eerstewachtwoord", HTTP_POST, post_eerstewachtwoord);
    web.on("/portal", HTTP_POST, post_portal);
    web.on("/herstart", HTTP_POST, post_herstart);
#if BOARD_CYD
    web.on("/hadash", HTTP_POST, post_hadash);
    web.on("/hatoken", HTTP_GET, handle_hatoken);
    web.on("/hapages", HTTP_POST, handle_hapages);
    web.on("/hwkeys", HTTP_POST, post_hwkeys);
#endif
  }
  web.begin();
}

void web_handle() { web.handleClient(); }
void web_stop()   { web.stop(); }
