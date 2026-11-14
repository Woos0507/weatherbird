#pragma once
const char DASHBOARD[] PROGMEM = R"HTML(<!doctype html>
<html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>WeatherBird</title><style>
*{box-sizing:border-box}body{margin:0;background:#f3f6f5;color:#18352c;font:16px system-ui,sans-serif}main{max-width:760px;margin:32px auto;padding:0 20px}h1{font-size:32px;margin-bottom:4px}.sub{color:#52695f}section{background:white;border-radius:16px;padding:22px;margin:20px 0}.grid{display:grid;grid-template-columns:1fr 1fr;gap:16px}.metric{font-size:26px;margin-top:6px}label{display:block;margin:14px 0 6px}input{width:100%;padding:12px;border:1px solid #b6c8c0;border-radius:8px;font:inherit}button{background:#185c47;color:white;border:0;border-radius:8px;padding:12px 16px;font:inherit;cursor:pointer;margin:8px 6px 0 0}button:disabled{opacity:.5}small{color:#52695f}.message{min-height:24px}#mode{font-weight:600}a{color:inherit}@media(max-width:480px){.grid{grid-template-columns:1fr}main{margin:20px auto}}
</style><main><h1>WeatherBird</h1><p class="sub">날씨는 빛으로, 먼지는 날갯짓으로</p>
<section><div id="mode">연결 중…</div><p id="network" class="sub"></p><div class="grid">
<div>날씨<div id="weather" class="metric">—</div></div><div>기온<div id="temp" class="metric">—</div></div>
<div>미세먼지 PM10<div id="pm10" class="metric">—</div></div><div>초미세먼지 PM2.5<div id="pm25" class="metric">—</div></div></div>
<p id="wings"></p><p id="times" class="sub"></p><small id="apiMessage"></small>
<p><button type="button" id="demo">시험 모드</button><button type="button" id="live">실제 API 모드</button><button type="button" id="refresh">다시 조회</button></p>
<p id="actionMessage" class="message" role="status"></p></section>
<section><h2>연결과 지역 설정</h2><p class="sub">빈 비밀번호·인증키 칸은 기존 값을 유지합니다.</p>
<form id="settings"><label for="ssid">Wi-Fi 이름 · 2.4GHz</label><input id="ssid" name="ssid" maxlength="32" autocomplete="off">
<label for="password">Wi-Fi 비밀번호</label><input id="password" name="password" type="password" maxlength="63" autocomplete="new-password">
<label for="kma">기상청 Decoding 인증키</label><input id="kma" name="kma" type="password" maxlength="256" autocomplete="new-password">
<label for="air">에어코리아 Decoding 인증키</label><input id="air" name="air" type="password" maxlength="256" autocomplete="new-password">
<label for="region">표시 지역</label><input id="region" name="region" maxlength="60" value="광주 북구 임동" required>
<div class="grid"><div><label for="nx">기상청 격자 X</label><input id="nx" name="nx" type="number" min="1" max="149" value="59" required></div>
<div><label for="ny">기상청 격자 Y</label><input id="ny" name="ny" type="number" min="1" max="253" value="74" required></div></div>
<label for="station">미세먼지 측정소</label><input id="station" name="station" maxlength="60" value="운암동" required>
<div class="grid"><div><label for="count">네오픽셀 LED 개수</label><input id="count" name="count" type="number" min="1" max="64" value="12" required></div>
<div><label for="brightness">밝기 · 1~64</label><input id="brightness" name="brightness" type="number" min="1" max="64" value="25" required></div></div>
<p><small id="savedKeys"></small></p><button type="submit">저장하고 재시작</button><p id="saveMessage" class="message" role="status"></p></form></section>
<p class="sub">예보와 인근 측정소 자료를 사용합니다. 현장 실측값이 아닙니다.</p></main>
<script>
const $=id=>document.getElementById(id);let loaded=false,polling=false;
async function request(path,options={}){const r=await fetch(path,{cache:'no-store',...options});if(!r.ok){throw new Error(await r.text())}return r.json()}
async function poll(){if(polling)return;polling=true;try{const s=await request('/api/status');
$('mode').textContent=s.demo?'시험 모드 · 가상 데이터':'실제 API 모드';
$('network').textContent=s.region+' · '+(s.connected?'Wi-Fi 연결됨':'Wi-Fi 연결 대기')+' · '+s.ip;
$('weather').textContent=s.weather;$('temp').textContent=s.temp===null?'—':s.temp.toFixed(1)+' °C';
$('pm10').textContent=s.pm10===null?'—':s.pm10+' µg/m³';$('pm25').textContent=s.pm25===null?'—':s.pm25+' µg/m³';
$('wings').textContent=s.servoReady?(s.badAir?'날개짓 · 기본 위치 ±15° 이내':'날개 기본 위치에서 대기'):'서보 출력 비활성 / 초기화 확인 필요';
$('times').textContent='예보 '+s.forecast+' · 먼지 측정 '+(s.airAge<0?'자료 없음':Math.floor(s.airAge/60)+'분 전');
$('apiMessage').textContent=s.message;
if(!loaded){const c=await request('/api/settings');for(const k of ['ssid','region','nx','ny','station','count','brightness'])$(k).value=c[k];$('savedKeys').textContent='기상청 키: '+(c.hasKma?'저장됨':'없음')+' / 에어코리아 키: '+(c.hasAir?'저장됨':'없음');loaded=true}
}catch(e){$('network').textContent='장치 연결 확인: '+e.message}finally{polling=false}}
async function mode(value){try{await request('/api/mode',{method:'POST',body:new URLSearchParams({mode:value})});$('actionMessage').textContent='모드를 변경했습니다.';await poll()}catch(e){$('actionMessage').textContent=e.message}}
$('demo').onclick=()=>mode('demo');$('live').onclick=()=>mode('live');
$('refresh').onclick=async()=>{try{await request('/api/refresh',{method:'POST'});$('actionMessage').textContent='조회 요청 완료. 결과를 기다려주세요.'}catch(e){$('actionMessage').textContent=e.message}};
$('settings').onsubmit=async e=>{e.preventDefault();const b=e.submitter;b.disabled=true;try{await request('/api/settings',{method:'POST',body:new URLSearchParams(new FormData(e.target))});$('saveMessage').textContent='저장했습니다. 재시작 후 다시 연결하세요.';loaded=false;['password','kma','air'].forEach(k=>$(k).value='')}catch(err){$('saveMessage').textContent=err.message}finally{b.disabled=false}};
poll();setInterval(poll,3000);
</script></html>)HTML";
