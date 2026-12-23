#pragma once
#include <Arduino.h>
static const char VLS_STORAGE_MIGRATION_PAGE[] PROGMEM = R"STORAGEMIGRATION(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Vinyl Light Studio — 16 MB OTA Storage Conversion</title>
<style>body{font:16px/1.55 system-ui;background:#14111c;color:#ece5f4;padding:28px;max-width:750px;margin:auto}h1{font-size:26px}code,pre{background:#2a2437;color:#e8d3ff;padding:3px 5px;border-radius:4px}pre{padding:12px;white-space:pre-wrap;overflow-wrap:anywhere}button{font:inherit;background:#8561b3;color:white;border:0;border-radius:9px;padding:12px 18px;cursor:pointer}button:disabled{opacity:.45}a{color:#c7a9ff}strong{color:#ffd7c5}</style>
</head><body><h1>Vinyl Light Studio — guarded 16 MB OTA conversion</h1>
<p><strong>Startup protection is active:</strong> the previous 12MB LittleFS is intentionally NOT mounted until you authorize a new 9MB filesystem initialization.</p>
<p>This screen does not automatically erase or format anything. The old 4 MB flash region is left untouched when <strong>Erase All Flash is disabled</strong>. However, the current 12 MB LittleFS filesystem cannot be kept at its former size while adding a safe second application slot. <strong>The first OTA conversion WILL ERASE all records and artwork from the current 12 MB filesystem.</strong> Your verified backup is required to restore them.</p>
<p>Do not proceed until a downloaded, verified JSON backup is safely stored on your Mac. Export a NEW complete backup before converting; older backups may not contain your latest albums, artwork or NFC tags. Also save <code>/api/bedroom/mapping</code> and note Hue room enable switches.</p>
<h2>Storage check</h2><pre id="status">Checking partition...</pre>
<p id="instructions"></p>
<p><label for="migrationPassword">Firmware admin password (set in Config.h): </label>
<input id="migrationPassword" type="password" autocomplete="off" minlength="16" style="font:inherit;padding:10px;background:#292438;color:#fff;border:1px solid #655771;border-radius:6px"></p>
<button id="initialize" type="button" disabled>Initialize 9 MB OTA-compatible storage</button>
<p id="result"></p>
<p><a href="/">Back to Vinyl Light Studio</a></p>
<script>
(async()=>{const status=document.getElementById('status'),button=document.getElementById('initialize'),instructions=document.getElementById('instructions'),result=document.getElementById('result');
try{const r=await fetch('/api/storage/migration',{cache:'no-store'});const d=await r.json();status.textContent=JSON.stringify(d,null,2);
 if(!d.targetVerified){instructions.textContent='STOP: New 16 MB partition table not detected. Do not initialize. Check Arduino Flash Size and custom CSV build.';return;}
 if(d.storageReady){instructions.textContent='New 9 MB storage is mounted. No formatting required. After an initial conversion, import your verified backup only if the records are absent.';return;}
 instructions.textContent='Dual OTA partition layout confirmed. Formatting the 9 MB filesystem at 0x400000 WILL ERASE your existing 12 MB LittleFS contents, including saved albums, NFC UIDs, covers and preferences. Your backup must be stored outside this device.';
 if(!d.canInitialize){instructions.textContent='Initialization unavailable. Check migration guard, OTA password configuration, and partition status.';return;}
 button.disabled=false;
 button.onclick=async()=>{if(!confirm('This will ERASE the current 12MB album filesystem. I have a CURRENT verified full JSON backup and saved my Bedroom Hue mapping. Continue?'))return;
 if(prompt('Type MIGRATE to confirm that the 12MB filesystem will be ERASED and restored from backup:')!=='MIGRATE')return;
 button.disabled=true;result.textContent='Initializing new filesystem...';
 try{const password=document.getElementById('migrationPassword').value;
 if(password.length<16)throw Error('Enter the 16+ character admin password before initializing');
 const rr=await fetch('/api/storage/migration/initialize',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded','Authorization':'Basic '+btoa('ota:'+password)},body:'confirm=I_ACCEPT_LOSS_OF_CURRENT_12MB_FILESYSTEM_AND_HAVE_BACKUPS'});const data=await rr.json();if(!rr.ok)throw Error(data.error||'Initialization failed');result.textContent='9 MB storage initialized. ESP32 restarting. Wait ~15 seconds, import your newest full JSON backup, then restore bedroom mapping and Hue enable switches.';}
 catch(e){result.textContent='ERROR: '+e.message;button.disabled=false;}
 };
 }catch(e){status.textContent='Could not query migration status: '+e.message;}
})();</script></body></html>)STORAGEMIGRATION";
