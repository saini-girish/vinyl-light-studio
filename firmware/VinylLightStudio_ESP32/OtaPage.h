#pragma once
#include <Arduino.h>
static const char VLS_OTA_PAGE[] PROGMEM = R"VLS_OTA_HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Vinyl Light Studio — Update Firmware</title>
<style>body{font:16px/1.55 system-ui,-apple-system,sans-serif;background:#14111c;color:#ece5f4;max-width:750px;padding:30px;margin:auto}h1{font-size:26px}a{color:#c7a9ff}pre{background:#2a2437;color:#e9dcff;padding:14px;white-space:pre-wrap;overflow-wrap:anywhere;border-radius:8px;font:13px/1.5 monospace}label{display:block;margin-top:14px}input{background:#24202f;border:1px solid #66567c;border-radius:7px;padding:11px;color:#fff;max-width:98%;width:96%;box-sizing:border-box;font:inherit}button{background:#8561b3;color:white;border:0;border-radius:9px;font:inherit;padding:12px 18px;margin-top:18px;cursor:pointer}button:disabled{opacity:.42;cursor:not-allowed}progress{width:100%;height:18px;margin:15px 0}strong{color:#ffccb6}.hint{color:#bdb2cb}</style>
</head><body>
<h1>Vinyl Light Studio — Update Firmware</h1>
<p>Upload an <strong>ESP32 application .bin</strong> compiled with the SAME <strong>16 MB dual-OTA <code>partitions.csv</code></strong>. Uploads never overwrite LittleFS album storage. Do not upload a ZIP, filesystem image, merged image or partition table.</p>
<p class="hint">This is an administrator feature for your trusted local network. Keep the update password private. Make a fresh full JSON backup before updating.</p>
<h2>Device verification</h2><pre id="status">Checking OTA partitions...</pre>
<form id="otaForm">
<label for="file">Compiled firmware (.bin)</label><input type="file" id="file" accept=".bin,application/octet-stream" required>
<label for="password">Firmware update password (Config.h)</label><input type="password" id="password" autocomplete="off" required>
<button id="upload" disabled type="submit">Verify and upload firmware</button>
</form><progress id="progress" value="0" max="100" hidden></progress>
<p id="message" role="status"></p>
<p><a href="/">Back to Vinyl Light Studio</a> · <a href="/storage-migration">Storage migration page</a></p>
<script>
'use strict';
const st=document.getElementById('status'),f=document.getElementById('file'),pw=document.getElementById('password'),btn=document.getElementById('upload'),msg=document.getElementById('message'),bar=document.getElementById('progress');
let otaInfo=null;
(async()=>{try{const r=await fetch('/api/ota/status',{cache:'no-store'});const d=await r.json();st.textContent=JSON.stringify(d,null,2);otaInfo=d;
 if(!r.ok||!d.available){msg.textContent='OTA is not ready. Check both app partitions, flash size, and set a private VLS_OTA_PASSWORD in Config.h. Do not upload.';return;}
 btn.disabled=false;msg.textContent='Ready to accept a firmware application .bin, maximum '+(d.maxBytes/1048576).toFixed(2)+' MiB.';
}catch(e){st.textContent='OTA diagnostic failed: '+e.message;}})();
document.getElementById('otaForm').addEventListener('submit',e=>{e.preventDefault();
 if(!otaInfo?.available||!f.files.length||!pw.value){msg.textContent='OTA unavailable, firmware missing or password missing.';return;}
 const bin=f.files[0];if(!bin.name.toLowerCase().endsWith('.bin')||bin.size<4096||bin.size>otaInfo.maxBytes){msg.textContent='Invalid .bin or file exceeds OTA app partition.';return;}
 if(!confirm('Update to '+bin.name+' ('+(bin.size/1048576).toFixed(2)+' MiB)? Keep the ESP32 powered throughout.'))return;
 const auth='Basic '+btoa('ota:'+pw.value);pw.value='';btn.disabled=true;bar.hidden=false;bar.value=0;msg.textContent='Uploading. Do not disconnect power...';
 const req=new XMLHttpRequest();req.open('POST','/api/ota/upload',true);req.setRequestHeader('Authorization',auth);req.timeout=180000;
 req.upload.onprogress=event=>{if(event.lengthComputable){bar.value=Math.round(event.loaded/event.total*100);msg.textContent='Sending firmware '+bar.value+'%. Wait for confirmation even after 100%.';}};
 req.onload=()=>{let data={};try{data=JSON.parse(req.responseText)}catch{};if(req.status===200&&data.ok){bar.value=100;msg.textContent='Firmware accepted. ESP32 restarting. Wait about 20 seconds, then refresh the website and confirm the new version.';}else{btn.disabled=false;msg.textContent='Upload NOT accepted (HTTP '+req.status+'): '+(data.error||req.responseText||'Unknown error')+'. Current firmware should remain active.';}};
 req.onerror=()=>{btn.disabled=false;msg.textContent='Connection lost before receiving a success response. Wait 20 seconds, then check /api/status before retrying.';};
 req.ontimeout=()=>{btn.disabled=false;msg.textContent='Timed out; check the firmware version and reboot status before attempting again.';};
 const data=new FormData();data.append('firmware',bin,bin.name);req.send(data);
});
</script></body></html>)VLS_OTA_HTML";
