#pragma once
#include <Arduino.h>
static const char VLS_WEBPAGE[] PROGMEM = R"VLSHTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>Vinyl Light Studio · Dual Kitchen Hue + Organic Pulse</title><style>
:root{color-scheme:dark;--bg:#11101a;--p:#211e2d;--p2:#2c2838;--line:#413a53;--text:#f1edf5;--muted:#b5a8c5;--accent:#bca0e5}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(circle at 90% 0%,#292139,transparent 40%),var(--bg);color:var(--text);font:14px/1.45 system-ui,-apple-system,Segoe UI,sans-serif}button,input,select{font:inherit}button{cursor:pointer}button:disabled{opacity:.5;cursor:not-allowed}
header{border-bottom:1px solid var(--line);padding:18px max(16px,calc((100% - 1240px)/2));display:flex;align-items:center;justify-content:space-between;gap:12px}header h1{font-size:20px;letter-spacing:.3px;margin:0}header p{color:var(--muted);margin:3px 0 0;font-size:12px}.status-pill{font-size:12px;border:1px solid var(--line);border-radius:30px;padding:7px 11px;background:var(--p);white-space:nowrap}
main{max-width:1240px;margin:0 auto;padding:20px 16px 56px;display:grid;grid-template-columns:minmax(0,1.1fr) minmax(290px,.9fr);gap:18px}.panel{background:var(--p);border:1px solid var(--line);border-radius:16px;padding:18px;min-width:0}.panel h2{font-size:17px;margin:0 0 12px}.span{grid-column:1/-1}.tip{font-size:12px;color:var(--muted);margin:8px 0}.row{display:flex;align-items:center;gap:10px;flex-wrap:wrap}.row.space{justify-content:space-between}.button,button{border:1px solid #605176;color:var(--text);background:#423655;border-radius:9px;padding:9px 12px;font-weight:600}.primary{background:#7455a5;border-color:#9674c7}.secondary{background:transparent;border-color:#685b79}.danger{border-color:#7f454e;background:#492a35;color:#ffcdd3}.small{padding:5px 8px;font-size:12px}button:hover{filter:brightness(1.13)}input,select{width:100%;padding:9px 10px;color:var(--text);background:#171521;border:1px solid var(--line);border-radius:8px}input[type=color]{width:46px;height:36px;border:0;padding:2px;background:none;cursor:pointer}input[type=file]{font-size:12px}.field{display:grid;gap:5px}.field label,.label{color:var(--muted);font-size:12px;font-weight:600}.fields{display:grid;grid-template-columns:1fr 1fr;gap:12px}.fields .full{grid-column:1/-1}.hero{display:flex;align-items:center;gap:16px;min-height:105px}.hero img{width:100px;height:100px;object-fit:cover;border-radius:8px;background:#332c3a}.hero h2{font-size:20px;margin:0 0 4px}.hero .artist{color:var(--muted)}.meta{color:var(--muted);font-size:12px;margin-top:6px}#hexSvg{width:100%;display:block;background:#181621;border:1px solid #44384f;border-radius:10px;max-height:430px}.swatches{display:flex;gap:9px;flex-wrap:wrap;margin:12px 0}.swatch{text-align:center;color:var(--muted);font-size:11px}.swatch b{display:block;width:33px;height:29px;border:1px solid #ffffff4a;border-radius:5px;margin-bottom:3px}.head-actions{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap;margin-bottom:11px}.album-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(117px,1fr));gap:10px;max-height:520px;overflow-y:auto;padding:3px}.album-card{display:flex;flex-direction:column;text-align:left;align-items:stretch;min-width:0;gap:4px;padding:7px;background:#2b2637;border:1px solid #463d57;border-radius:10px}.album-card.selected{outline:2px solid var(--accent)}.album-card img{width:100%;aspect-ratio:1;object-fit:cover;border-radius:6px;background:#393342}.album-card strong{font-size:12px;line-height:1.3}.album-card span{font-size:11px;color:var(--muted);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.colors-editor{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:6px}.color-field{min-width:0;display:grid;justify-items:center;gap:5px}.color-field label{font-size:11px;color:var(--muted)}.color-field input[type=text]{font-size:10px;padding:5px 2px;text-align:center}.notice{padding:11px 13px;background:#35293f;border:1px solid #51415a;border-radius:9px;color:#e3d5ef;font-size:12px;margin:12px 0}.message{color:#d3bee7;font-size:13px;min-height:20px;padding:6px 0;white-space:pre-wrap}.storage{font-size:12px;color:var(--muted)}.editor-cover{width:70px;height:70px;object-fit:cover;border-radius:7px;border:1px solid var(--line)}.mini{display:flex;gap:12px;align-items:center}.hide{display:none!important}.file-tools{display:flex;gap:8px;flex-wrap:wrap}.file-tools button{font-size:12px}.fullwidth{width:100%}footer{max-width:1240px;margin:0 auto 24px;padding:0 16px;color:var(--muted);font-size:12px}

/* Dual-light Hue switch: LEFT = steady beige; RIGHT = album colours and pulse. */
.hue-control{display:flex;align-items:center;justify-content:space-between;gap:14px;padding:12px 14px;margin:12px 0 14px;background:#292338;border:1px solid #665679;border-radius:12px}
.hue-control strong{font-size:14px;display:block}.hue-control small{display:block;color:var(--muted);font-size:12px;margin-top:3px}
.hue-switch{display:inline-flex;position:relative;flex:none;cursor:pointer;width:58px;height:32px;align-items:center}
.hue-switch input{position:absolute;opacity:0;width:100%;height:100%;margin:0;cursor:pointer}
.hue-track{width:58px;height:32px;border-radius:25px;background:#555064;border:1px solid #857495;display:block;position:relative;transition:background .15s}
.hue-track::after{content:"";display:block;position:absolute;left:3px;top:3px;width:24px;height:24px;border-radius:100%;background:#f6f2fb;box-shadow:0 1px 3px #0006;transition:transform .18s}
.hue-switch input:checked+.hue-track{background:#8365b7;border-color:#c4a7f2}
.hue-switch input:checked+.hue-track::after{transform:translateX(26px)}
.hue-switch input:focus-visible+.hue-track{outline:3px solid #e8d4ff;outline-offset:3px}
.hue-switch input:disabled+.hue-track{opacity:.5}

/* Organic Pulse is generated as independent per-panel keyframes in JavaScript. */
.hue-edit-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:11px}
.hue-device{border:1px solid #51445f;border-radius:11px;padding:11px;background:#282238;min-width:0;display:grid;gap:8px}
.hue-device h3{font-size:13px;margin:0}
.hue-preview{height:36px;border:1px solid #ffffff44;border-radius:6px}
.hue-picker-row{display:flex;align-items:center;gap:8px}.hue-picker-row input[type=text]{min-width:0;flex:1}
@keyframes vlsHueBreath{0%,100%{filter:brightness(1)}50%{filter:brightness(var(--hue-min,.55))}}
@media(max-width:440px){.hue-edit-grid{grid-template-columns:1fr}}
@media(max-width:790px){main{grid-template-columns:1fr;padding-top:12px}.fields{grid-template-columns:1fr}.fields .full{grid-column:auto}.panel{padding:14px}.hero img{width:78px;height:78px}header h1{font-size:18px}.colors-editor{grid-template-columns:repeat(4,minmax(0,1fr))}.album-grid{max-height:420px}}

/* Collapsible editors: isolate saved palettes for three separate lighting systems. */
.vls-section{grid-column:1/-1;border:1px solid #564766;background:#252131;border-radius:12px;overflow:hidden;margin:4px 0 9px}
.vls-section>summary{cursor:pointer;padding:13px 14px;font-weight:700;list-style:none;display:flex;align-items:center;justify-content:space-between;gap:12px}
.vls-section>summary::-webkit-details-marker{display:none}.vls-section>summary:after{content:"▾";color:#cfb8e9}
.vls-section:not([open])>summary:after{content:"▸"}.vls-section[open]>summary{border-bottom:1px solid #564766}
.vls-fold-body{padding:13px;display:grid;gap:11px}.vls-two-fields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
.vls-two-fields>.full{grid-column:1/-1}.vls-fold-description{font-size:11px;color:var(--muted)}
.vls-mapping{border:1px solid #655674;background:#30273e;border-radius:10px;padding:12px;display:grid;gap:8px}
.vls-mapping-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:9px}
.vls-mapping-grid .field{min-width:0}.vls-three-devices{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:9px}
.vls-section .hue-device{background:#30283e}.vls-section .hue-edit-grid{margin-top:8px}
@media(max-width:790px){.vls-mapping-grid,.vls-three-devices{grid-template-columns:1fr}.vls-two-fields{grid-template-columns:1fr}.vls-two-fields>.full{grid-column:auto}}
/* v0.8.5: isolated three-room standby palette editor in Configure. */
.vls-standby-editor{border:1px solid #564766;background:#252131;border-radius:13px;overflow:hidden}
.vls-standby-editor>summary{cursor:pointer;padding:17px 18px;font-weight:700;list-style:none;display:flex;justify-content:space-between;align-items:center;gap:12px}
.vls-standby-editor>summary::-webkit-details-marker{display:none}
.vls-standby-editor>summary::after{content:'▸';color:#cbb3ec}
.vls-standby-editor[open]>summary::after{content:'▾'}
.vls-standby-content{border-top:1px solid #51445f;padding:16px;display:grid;gap:16px}
.vls-standby-group{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:10px}
.vls-standby-group-heading{font-size:14px;margin:0 0 10px}
.vls-standby-field{display:grid;gap:6px;padding:10px;border:1px solid #4c415a;border-radius:10px;background:#30273e;font-size:12px;color:#eae1f1}
.vls-standby-inputs{display:flex;gap:7px;min-width:0}
.vls-standby-inputs input[type=color]{flex:none;width:42px;height:36px;border-radius:4px}
.vls-standby-inputs input[type=text]{flex:1;min-width:0;font-size:12px;font-family:monospace}
/* V8 honeycomb editor — isolated styles; original v0.7.5 controls untouched. */
.vls-layout-toolbar{display:flex;justify-content:space-between;align-items:center;gap:9px;flex-wrap:wrap;margin:10px 0 8px}
.vls-layout-toolbar strong{font-size:12px}.vls-layout-actions{display:flex;gap:6px;flex-wrap:wrap}
.vls-layout-actions button{padding:6px 9px;font-size:11px}.vls-layout-active{background:#58416f!important;border-color:#cbb3ec!important}
.vls-layout-help{border:1px solid #75628c;background:#30283e;border-radius:9px;padding:9px 11px;font-size:11px;color:#e5d2fa;margin:8px 0}
.vls-board-help{font-size:11px;color:var(--muted);margin:5px 0 9px}
#hexSvg.vls-arranging{max-height:none;min-height:300px;touch-action:none;user-select:none;cursor:grab}
#hexSvg.vls-arranging.vls-panning{cursor:grabbing}
#hexSvg.vls-arranging [data-panel],#hexSvg.vls-arranging [data-q]{cursor:pointer}
#hexSvg.vls-arranging .vls-available polygon{stroke:#b49ac9;stroke-width:2;stroke-dasharray:6 5;fill:#aa8cc125}
#hexSvg.vls-arranging .vls-available:hover polygon,#hexSvg.vls-arranging .vls-drop-hover polygon{stroke:#ead2ff;stroke-width:3.5;fill:#bba1d13d}
#hexSvg.vls-arranging .vls-blocked polygon{stroke:#594b65;stroke-dasharray:3 6;fill:#8468950c}
#hexSvg.vls-arranging .vls-dragging{opacity:.72;filter:drop-shadow(0 7px 11px #0009)}
#hexSvg.vls-arranging .vls-selected polygon{stroke:#fff!important;stroke-width:4!important}
.vls-layout-message{font-size:11px;color:#d6c5e4;min-height:15px}
@media(max-width:790px){#hexSvg.vls-arranging{min-height:240px}.vls-layout-actions button{padding:6px 8px}}

/* v0.7.8: Everyday interface only. Existing Configure page styles and hardware controls remain unchanged. */
.vls-everyday{max-width:1240px;margin:0 auto;padding:24px 16px 48px;display:grid;gap:18px}
.vls-home-top{display:grid;grid-template-columns:minmax(0,1fr) 286px;gap:18px;align-items:stretch}
.vls-home-showcase{min-width:0;display:flex;align-items:center;justify-content:center;min-height:500px;padding:28px 20px;position:relative}
/* v0.8.4: optional, read-only gesture legend on the seven everyday tiles. */
.vls-home-actions{position:absolute;right:14px;top:13px;z-index:2;display:flex;align-items:center;justify-content:flex-end;gap:8px;flex-wrap:wrap;max-width:calc(100% - 28px)}
.vls-gesture-toggle{background:#292537ba;border:1px solid #5a5068;border-radius:9px;padding:6px 10px;color:#cbbfdc;font-size:11px;font-weight:650;line-height:1.3;letter-spacing:.01em;box-shadow:none}
.vls-standby-action{background:#352c42ae;border:1px solid #706082;border-radius:9px;padding:6px 10px;color:#f0e9f6;font-size:11px;font-weight:650;line-height:1.3;letter-spacing:.01em;box-shadow:none}
.vls-standby-action:hover{background:#4d3b5d;filter:none}.vls-standby-action:disabled{opacity:.6;cursor:wait}.vls-standby-action:focus-visible{outline:2px solid #d4b7f1;outline-offset:2px}
.vls-gesture-toggle:hover{background:#39304a;color:#f1e9fa;filter:none}
.vls-gesture-toggle[aria-pressed="true"]{background:#43344f;border-color:#8e78a3;color:#f3e9ff}
.vls-gesture-toggle:focus-visible{outline:2px solid #d4b7f1;outline-offset:2px}
.vls-home-gesture-number,.vls-home-gesture-caption,.vls-home-gesture-tap-label{fill:#fff;text-anchor:middle;paint-order:stroke;stroke:#1c1524;stroke-linejoin:round;pointer-events:none}
.vls-home-gesture-number{font-size:24px;font-weight:800;stroke-width:2.8px}
.vls-home-gesture-caption{font-size:8.3px;font-weight:720;stroke-width:1.45px}
.vls-home-gesture-tap-label{font-size:7.6px;font-weight:800;fill:#e0d2ef;stroke-width:1.3px}
.vls-home-gesture-divider{stroke:#f5d9ff;stroke-opacity:.9;stroke-width:1.1;pointer-events:none}
.vls-creative-btn{padding:6px 10px;font-size:11px;font-weight:650;border:1px solid #665477;background:#342b43;border-radius:8px;color:#eddef9;white-space:nowrap}
.vls-creative-btn.is-active{background:#634b82;border-color:#c4a6f6;color:#fff}
.vls-candle-editor{grid-column:1/-1;border:1px solid #5a4a65;background:#26202f;border-radius:12px;overflow:hidden;margin:8px 0 12px}
.vls-candle-editor>summary{cursor:pointer;padding:14px;font-weight:700;list-style:none}
.vls-candle-editor>summary::-webkit-details-marker{display:none}
.vls-candle-editor .vls-standby-content{padding:14px;display:grid;gap:14px}
@media(max-width:660px){.vls-home-actions{flex-wrap:wrap;justify-content:flex-end;gap:6px;max-width:calc(100% - 18px)}.vls-creative-btn{font-size:10px;padding:6px 8px}}

.vls-home-presentation{width:100%;display:grid;grid-template-columns:minmax(140px,220px) minmax(0,1fr);align-items:center;gap:26px}
.vls-home-art{width:100%;aspect-ratio:1;border:1px solid #574965;border-radius:12px;overflow:hidden;background:#332c42;box-shadow:0 14px 35px #08071054;position:relative}
.vls-home-art img{display:block;width:100%;height:100%;object-fit:cover}
.vls-home-art.vls-no-album{background:radial-gradient(circle at center,#423552 0%,#272134 68%)}
.vls-home-art.vls-no-album img{visibility:hidden}
.vls-home-art.vls-no-album::after{content:'♪';position:absolute;inset:0;display:grid;place-items:center;font-size:55px;color:#a98fc7}
.vls-home-art-stack{display:flex;flex-direction:column;gap:13px;align-self:center;min-width:0}
.vls-home-right{display:flex;flex-direction:column;min-width:0;align-items:center}
.vls-home-hex{width:100%;height:auto;max-height:400px;display:block;overflow:visible}
.vls-home-hex polygon{stroke:#f5e8ff;stroke-width:2.5;stroke-linejoin:round}
.vls-home-meta{width:100%;text-align:center;padding:0 8px 0}
.vls-home-meta h2{font-size:clamp(20px,2.2vw,27px);line-height:1.2;margin:0 0 6px;font-weight:760;overflow-wrap:anywhere}
.vls-home-meta p{font-size:16px;line-height:1.4;margin:0;color:var(--muted);overflow-wrap:anywhere}
.vls-home-meta .vls-home-album-line{font-size:13px;margin-top:5px;color:#a99ab8}
.vls-home-hue{display:flex;flex-direction:column;padding:23px 18px;gap:20px}
.vls-home-hue h2{font-size:19px;margin:0 0 6px}
.vls-home-room{border:1px solid #665679;border-radius:14px;padding:17px 14px;background:#292338;display:flex;align-items:center;justify-content:space-between;gap:10px}
.vls-home-room h3{font-size:15px;font-weight:700;margin:0 0 6px}
.vls-home-room p{font-size:12px;color:var(--muted);margin:0}
.vls-home-room .hue-switch{width:58px}
.vls-home-message{font-size:12px;color:#d5c2e5;min-height:16px;line-height:1.4;overflow-wrap:anywhere}
.vls-home-room-info{flex:1;min-width:0}
.vls-home-light-list{display:grid;gap:9px;margin-top:15px}
.vls-home-light-row{display:flex;align-items:center;gap:10px;min-width:0;color:#eae4f1;font-size:12px;font-weight:550;line-height:1.3}
.vls-home-light-swatch{width:42px;height:24px;flex:0 0 42px;border-radius:5px;border:1px solid #ffffff5e;background:#dcccb7;box-shadow:inset 0 0 0 1px #00000015}
.vls-home-light-swatch.vls-not-mapped{background:repeating-linear-gradient(135deg,#403848 0,#403848 5px,#655c70 5px,#655c70 10px);border-style:dashed}
.vls-home-light-swatch.vls-light-pulse{animation:vlsHueBreath var(--home-pulse-period,8s) ease-in-out infinite;animation-delay:var(--home-pulse-delay,0s)}
.vls-home-room .hue-switch{align-self:flex-start;margin-top:2px}
.vls-home-library{padding:20px}
.vls-home-library .album-grid{max-height:520px}
/* Website-only playback history; the existing album library is untouched. */
.vls-recent-section{border-bottom:1px solid var(--line);padding-bottom:21px;margin-bottom:22px}
.vls-recent-section h2{font-size:17px;margin:0}
.vls-recent-row{display:flex;gap:12px;overflow-x:auto;overscroll-behavior-x:contain;padding:4px 3px 12px;scroll-snap-type:x proximity}
.vls-recent-row .album-card{flex:0 0 132px;width:132px;scroll-snap-align:start}
.vls-recent-empty{font-size:12px;color:var(--muted);padding:12px 2px}

.vls-home-bottom{display:flex;justify-content:center;padding:12px 0 0}
.vls-home-configure{display:inline-flex;align-items:center;justify-content:center;gap:10px;font-size:15px;padding:13px 25px;border-radius:12px;background:#49385f;border:1px solid #8e72ab}
.vls-home-configure svg{width:20px;height:20px;flex:none}
.vls-config-back{max-width:1240px;margin:18px auto -8px;padding:0 16px;display:flex;justify-content:flex-start}
.vls-config-back button{display:inline-flex;align-items:center;gap:8px}
@media(max-width:1020px){.vls-home-top{grid-template-columns:minmax(0,1fr)}.vls-home-hue{display:grid;grid-template-columns:1fr 1fr;gap:12px}.vls-home-hue>h2{grid-column:1/-1}.vls-home-message{grid-column:1/-1}}
@media(max-width:660px){.vls-everyday{padding:14px 12px 32px;gap:12px}.vls-home-showcase{padding:90px 11px 18px;min-height:0}.vls-home-presentation{grid-template-columns:1fr;gap:13px}.vls-home-art{width:min(200px,60%);margin:0 auto}.vls-home-hex{max-height:380px}.vls-home-meta{padding:0 5px 8px}.vls-home-hue{display:flex;padding:16px}.vls-home-library{padding:14px}.vls-home-library .head-actions input{max-width:100%!important;width:100%}.vls-home-library .head-actions{align-items:stretch;flex-direction:column}}
/* v0.9.4 per-light brightness and pulse settings */
.vls-mood-slider{width:100%;accent-color:#bca0e5;cursor:pointer}
.vls-mood-setting{display:grid;gap:5px;font-size:11px;color:#cbbcd8}
.vls-mood-setting select{padding:6px 8px;font-size:11px}
.vls-mood-setting>span{display:flex;justify-content:space-between;gap:8px}
.vls-mood-setting output{color:#f8eefc;font-variant-numeric:tabular-nums}
.vls-mood-pulse-params{display:grid;gap:7px}

.vls-tag-list{display:flex;flex-wrap:wrap;gap:8px;margin:7px 0 10px}
.vls-tag{display:inline-flex;align-items:center;gap:8px;border:1px solid #826b9d;background:#332742;border-radius:9px;padding:7px 9px;min-width:0}
.vls-tag code{font-size:12px;overflow-wrap:anywhere;color:#f1ddff}.vls-tag button{padding:2px 7px;font-size:12px}
.vls-alt-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:9px}
.vls-alt-field{display:flex;align-items:center;min-width:0;gap:6px;padding:6px;border:1px solid #544763;border-radius:8px}
.vls-alt-field label{font-size:11px;flex:1;color:var(--muted);min-width:0;white-space:nowrap}
.vls-alt-field input[type=color]{width:33px;min-width:33px;height:34px;padding:2px;border-radius:6px}
.vls-alt-field input[type=text]{width:79px;min-width:0;font-size:11px;padding:5px}
.vls-alt-field.vls-bright-card{display:flex;flex-direction:column;align-items:stretch;gap:8px;padding:10px}
.vls-alt-field.vls-bright-card .vls-alt-colour{display:flex;align-items:center;gap:7px}
.vls-alt-field.vls-bright-card .vls-alt-colour label{flex:1}
.vls-alt-field.vls-bright-card .vls-alt-colour input[type=text]{flex:1;max-width:none}
.vls-album-brightness{width:100%;display:grid;gap:7px}
.vls-album-brightness .vls-mood-setting{display:grid;gap:4px}
.vls-album-brightness .vls-mood-setting span{display:flex;justify-content:space-between;gap:10px;font-size:11px}
.vls-album-brightness .vls-mood-setting output{font-weight:700}
.vls-album-brightness input[type=range]{width:100%;accent-color:#bca0e5;padding:0}
.vls-brightness-note{color:var(--muted);font-size:11px}
#colorEditors.vls-standby-group{display:grid;grid-template-columns:repeat(auto-fit,minmax(168px,1fr));gap:10px}
@media(max-width:730px){.vls-alt-grid{grid-template-columns:1fr 1fr}}
@media(max-width:450px){.vls-alt-grid{grid-template-columns:1fr}}

/* v1.0b: NFC label overlays, switched only from Configure; applies to every library card. */
.vls-tag-display-setting{display:flex;align-items:center;justify-content:space-between;gap:12px;margin:4px 0 13px;padding:11px 13px;border-radius:11px;background:#2c263a;border:1px solid #574769}
.vls-tag-display-setting strong{display:block;font-size:12px;color:#f3ecfb}
.vls-tag-display-setting small{display:block;margin-top:3px;font-size:11px;color:var(--muted)}
.vls-tag-cover{position:relative;min-width:0;width:100%;aspect-ratio:1;overflow:hidden;border-radius:6px;background:#393342;flex:none}
.album-card .vls-tag-cover img{display:block;width:100%;height:100%;aspect-ratio:auto;object-fit:cover;border-radius:6px}
.vls-tag-cover .vls-tag-overlay{position:absolute;inset:auto 0 0 0;display:flex;flex-direction:column;gap:2px;padding:13px 4px 4px;background:linear-gradient(0deg,#10091af2 0%,#10091ad8 64%,#10091a00 100%);pointer-events:none;max-height:100%;overflow:hidden}
.vls-tag-overlay .vls-tag-overlay-line{display:flex;align-items:center;gap:3px;min-width:0;padding:2px 3px;border:1px solid #ffffff2c;border-radius:4px;background:#0d0b16e6;text-align:left}
.vls-tag-overlay .vls-tag-overlay-index{font:700 8px/1.25 ui-monospace,SFMono-Regular,Menlo,monospace;color:#e5c8ff;flex:none}
.vls-tag-overlay .vls-tag-overlay-code{font:700 8.2px/1.25 ui-monospace,SFMono-Regular,Menlo,monospace;letter-spacing:-.25px;color:#fff;min-width:0;overflow:hidden;text-overflow:clip;white-space:nowrap}
.vls-tag-overlay .vls-tag-overlay-none{font:650 9px/1.3 system-ui,-apple-system,sans-serif;color:#f4e5ff;text-align:center}
@media(min-width:580px){.vls-tag-overlay .vls-tag-overlay-code{font-size:8.8px}}

.vls-spotify{display:flex;align-items:center;gap:14px;margin:12px auto 0;max-width:1240px;padding:16px;border:1px solid #5b4d6f;border-radius:14px;background:#211b2d}
.vls-spotify img{width:75px;height:75px;border-radius:8px;object-fit:cover;background:#33283c}
.vls-spotify strong{font-size:15px;display:block}.vls-spotify small{display:block;color:#b5a8c5;margin-top:3px}
.vls-spotify a{color:#d8c0f7}.vls-spotify .vls-sp-track{flex:1;min-width:0;overflow-wrap:anywhere}
.vls-dhbtn{padding:8px 14px;border:1px solid #c0a9a2;background:#493d48;color:#fff;border-radius:9px;font-size:13px}
.vls-dhbtn.active{background:#dcccba;color:#392d35}
@media(max-width:650px){.vls-spotify{margin:12px 0 0;padding:12px}.vls-spotify img{width:62px;height:62px}}

/* v1.0b: full-page player; scoped to avoid affecting existing editors. */
.vls-now-entry{display:flex;max-width:1240px;margin:12px auto 0;align-items:stretch;gap:10px;padding:0 0}
.vls-now-open{flex:1;text-align:left;display:flex;gap:14px;align-items:center;padding:16px 20px;background:linear-gradient(110deg,#34263f,#261e32);border:1px solid #775c92;border-radius:14px;cursor:pointer;min-height:78px}
.vls-now-open strong{font-size:17px}.vls-now-open small{display:block;color:#ac9dba;margin-top:4px;font-size:12px}
.vls-now-open .vls-now-ico{font-size:28px;line-height:1;color:#cbb1e8}
.vls-now-entry .vls-dhbtn{margin:0;min-width:155px}
.vls-player-page{position:fixed;inset:0;z-index:990;background:radial-gradient(ellipse at 20% 4%,#3c2b48 0%,#17121f 63%,#120f18 100%);overflow:hidden;color:#faf4ff;display:flex;flex-direction:column}
.vls-player-page.hide{display:none!important}
.vls-player-bar{display:flex;align-items:center;justify-content:space-between;padding:14px 28px;gap:12px;border-bottom:1px solid #ffffff13;min-height:64px}
.vls-player-bar .vls-player-label{letter-spacing:.12em;font-size:12px;font-weight:700;color:#d8c4f3;text-transform:uppercase}
.vls-player-bar button{font-size:12px}
.vls-player-panes{flex:1;min-height:0;display:grid;grid-template-columns:minmax(0,1.1fr) minmax(330px,.9fr);gap:36px;padding:clamp(18px,3vw,45px);padding-bottom:16px}
.vls-player-left{min-width:0;min-height:0;display:flex;flex-direction:column;justify-content:center;align-items:center;text-align:center;gap:12px}
.vls-player-cover{width:min(100%,42vh,440px);max-height:49vh;aspect-ratio:1;object-fit:cover;border-radius:14px;box-shadow:0 22px 75px #0009;border:1px solid #ffffff12;background:#383049}
.vls-player-source{font-size:10px;letter-spacing:.14em;text-transform:uppercase;color:#bea4d6;font-weight:700}
.vls-player-song{font-size:clamp(24px,3.1vw,43px);line-height:1.07;font-weight:800;letter-spacing:-.028em;overflow-wrap:anywhere;max-width:100%;margin:0}
.vls-player-artist{font-size:clamp(14px,1.4vw,20px);color:#c9bcd6;margin:0}
.vls-player-album{font-size:12px;color:#988ba6}
.vls-player-right{display:flex;flex-direction:column;min-width:0;min-height:0;background:#211b2b92;border:1px solid #594a6c;border-radius:18px;overflow:hidden}
.vls-player-queue-top{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:21px 22px 14px;border-bottom:1px solid #ffffff15}
.vls-player-queue-top strong{font-size:20px}
.vls-player-queue-body{overflow:auto;min-height:0;flex:1;padding:12px 14px 28px}
.vls-player-empty{padding:25px 12px;color:#ac9dbd;line-height:1.6;font-size:14px}
.vls-player-side{margin:8px 4px 20px}.vls-player-side h3{font-size:11px;letter-spacing:.12em;text-transform:uppercase;color:#b399cc;margin:0 0 9px;padding:0 8px}
.vls-player-track{display:flex;align-items:center;gap:11px;width:100%;text-align:left;min-height:51px;border:0;border-radius:9px;padding:9px 11px;background:transparent;color:#f0e8f7;font-weight:400;cursor:default}
.vls-player-track.clickable{cursor:pointer}.vls-player-track.clickable:hover{background:#382b4a}
.vls-player-track.current{background:#49345b;border:1px solid #805ca2}
.vls-track-num{font-size:12px;color:#8f82a3;width:20px;flex:none;text-align:center}
.vls-player-track .vls-track-info{flex:1;min-width:0;font-size:13px;font-weight:600;overflow-wrap:anywhere}
.vls-track-info small{display:block;font-size:11px;color:#9f90af;font-weight:400;margin-top:4px}
.vls-track-duration{font-size:11px;color:#a998b7;white-space:nowrap}
/* v1.0b.1: 12 full-bleed light swatches: no footer chrome, labels, inset or bottom gap. */
.vls-player-footer{padding:0;margin:0;border:0;background:transparent;flex:none;width:100%;min-height:0}
.vls-colour-bar{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:4px;height:26px;width:100%;margin:0;padding:0;align-items:stretch}
.vls-colour-bar div{border-radius:0;min-width:0;min-height:100%;box-shadow:none}
/* Four or more vinyl sides: reading order Side A | Side B, then Side C | Side D. */
#vlsNowQueue.vls-four-side-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px 14px;align-content:start;padding:12px 12px 24px}
#vlsNowQueue.vls-four-side-grid .vls-player-side{min-width:0;margin:8px 0 4px}
#vlsNowQueue.vls-four-side-grid .vls-player-side h3{margin-bottom:11px;padding:0 6px;font-size:11px}
#vlsNowQueue.vls-four-side-grid .vls-player-track{gap:5px;min-height:40px;padding:7px 5px}
#vlsNowQueue.vls-four-side-grid .vls-track-num{width:13px;font-size:10px}
#vlsNowQueue.vls-four-side-grid .vls-track-info{font-size:11.5px;line-height:1.35}
#vlsNowQueue.vls-four-side-grid .vls-track-duration{font-size:10px}
#vlsSideEditorList.vls-four-side-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;align-items:start}
#vlsSideEditorList.vls-four-side-grid .vls-side-card{min-width:0;margin:0}
#vlsSideEditorList.vls-four-side-grid .vls-side-song{grid-template-columns:minmax(70px,1fr) 70px auto;gap:5px}
@media(max-width:690px){#vlsNowQueue.vls-four-side-grid,#vlsSideEditorList.vls-four-side-grid{grid-template-columns:1fr}}
.vls-side-editor{grid-column:1/-1;border:1px solid #5b4a6b;background:#252031;border-radius:11px;padding:14px;margin-top:6px}
.vls-side-heading{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:9px}.vls-side-heading h3{margin:0;font-size:16px}
.vls-side-card{background:#1c1727;border:1px solid #554363;border-radius:10px;padding:12px;margin:9px 0}
.vls-side-card>div:first-child{display:flex;gap:8px;align-items:center;margin-bottom:10px}
.vls-side-card input.side-title{max-width:250px}
.vls-side-song{display:grid;grid-template-columns:minmax(170px,1fr) 104px auto;gap:8px;align-items:center;margin:7px 0}
.vls-side-song input{font-size:12px}.vls-side-song .time-field{text-align:center}
.vls-sides-help{font-size:12px;color:#b9a9c8;line-height:1.5}
@media(max-width:800px){.vls-now-entry{margin:12px 0 0;padding:0}.vls-player-panes{grid-template-columns:1fr;gap:15px;padding:12px 14px 4px;overflow:auto}.vls-player-left{justify-content:start;gap:5px}.vls-player-cover{width:min(42vw,180px);max-height:27vh}.vls-player-song{font-size:23px}.vls-player-right{min-height:220px;max-height:40vh}.vls-player-bar{padding:10px 14px}.vls-player-footer{padding:0}.vls-now-entry .vls-dhbtn{min-width:120px}}
@media(max-width:470px){.vls-side-song{grid-template-columns:minmax(120px,1fr) 75px auto}.vls-now-open{padding:9px}.vls-now-entry .vls-dhbtn{font-size:11px;min-width:105px}.vls-player-queue-top{padding:13px}.vls-player-panes{gap:10px}.vls-colour-bar{gap:3px}}
</style></head><body>
<header><div><h1>Vinyl Light Studio <span style="color:#a887d1;font-size:12px">v1.0u</span></h1><p>Example records · Organic Pulse · Kitchen + Bedroom Hue</p></div><div class="status-pill" id="conn">Checking ESP32…</div></header>
<div id="vlsEverydayView" class="vls-everyday">
  <div class="vls-home-top">
    <section class="panel vls-home-showcase" aria-label="Currently playing album and seven-panel Nanoleaf display">
      <div class="vls-home-actions">
        <button type="button" id="vlsCarouselBtn" class="vls-creative-btn" aria-pressed="false">Palette Carousel</button>
        <button type="button" id="vlsCandleBtn" class="vls-creative-btn" aria-pressed="false">Candlelight</button>
        <button type="button" id="vlsHomeStandbyBtn" class="vls-standby-action" aria-label="Enable standby lighting">Enable standby</button>
        <button type="button" id="vlsGestureGuideToggle" class="vls-gesture-toggle" aria-pressed="false" aria-controls="vlsHomeHexSvg">Show gesture controls</button>
      </div>
      <div class="vls-home-presentation">
        <div class="vls-home-art-stack">
          <div class="vls-home-art vls-no-album" id="vlsHomeCoverFrame"><img id="vlsHomeCover" alt="Current album artwork"></div>
          <div class="vls-home-meta"><h2 id="vlsHomeAlbumTitle">Standby</h2><p id="vlsHomeAlbumArtist">No vinyl selected</p><p id="vlsHomeAlbumLine" class="vls-home-album-line" hidden></p></div>
        </div>
        <div class="vls-home-right">
          <svg id="vlsHomeHexSvg" class="vls-home-hex" viewBox="0 0 540 390" role="img" aria-label="Seven active Nanoleaf panels with saved album colours"></svg>
        </div>
      </div>
    </section>
    <aside class="panel vls-home-hue" aria-label="Philips Hue Integration">
      <h2>Philips Hue Integration</h2>
      <div class="vls-home-room"><div class="vls-home-room-info"><h3>Kitchen (2 lights)</h3><p id="vlsHomeKitchenText">Off · Saved standby</p><div class="vls-home-light-list" aria-label="Kitchen light colours"><div class="vls-home-light-row"><span class="vls-home-light-swatch" id="vlsHomeKitchenColour0" aria-hidden="true"></span><span>Countertop lightstrip</span></div><div class="vls-home-light-row"><span class="vls-home-light-swatch" id="vlsHomeKitchenColour1" aria-hidden="true"></span><span>Floor lamp</span></div></div></div><label class="hue-switch" title="Toggle Kitchen Philips Hue"><input type="checkbox" id="vlsHomeKitchenToggle" role="switch" aria-label="Kitchen Philips Hue"><span class="hue-track" aria-hidden="true"></span></label></div>
      <div class="vls-home-room"><div class="vls-home-room-info"><h3>Bedroom (3 Lights)</h3><p id="vlsHomeBedroomText">Off · Saved standby</p><div class="vls-home-light-list" aria-label="Bedroom light colours"><div class="vls-home-light-row"><span class="vls-home-light-swatch" id="vlsHomeBedroomColour0" aria-hidden="true"></span><span>Left desk lamp</span></div><div class="vls-home-light-row"><span class="vls-home-light-swatch" id="vlsHomeBedroomColour1" aria-hidden="true"></span><span>Right desk lamp</span></div><div class="vls-home-light-row"><span class="vls-home-light-swatch" id="vlsHomeBedroomColour2" aria-hidden="true"></span><span>Floor lamp</span></div></div></div><label class="hue-switch" title="Toggle Bedroom Philips Hue"><input type="checkbox" id="vlsHomeBedroomToggle" role="switch" aria-label="Bedroom Philips Hue"><span class="hue-track" aria-hidden="true"></span></label></div>
      <div class="vls-home-message" id="vlsHomeHueMessage" role="status" aria-live="polite"></div>
    </aside>
  </div>
  <section class="vls-now-entry" aria-label="Now Playing and voice protocol">
    <button type="button" class="vls-now-open" id="vlsNowOpen"><span class="vls-now-ico">♫</span><span><strong>Open Now Playing</strong><small>Full-screen artwork · Spotify queue · Vinyl sides · 12 light colours</small></span><span style="margin-left:auto;color:#ae8dc6;font-size:20px">↗</span></button>
    <button type="button" class="vls-dhbtn" id="vlsDHButton" title="Temporary beige lighting, does not change album settings">Daddy's Home</button>
  </section>
  <section class="panel vls-home-library" aria-label="Album library">
    <section class="vls-recent-section" aria-label="Recently played albums">
      <div class="head-actions"><h2>Recently played</h2><span class="storage">Most recent first</span></div>
      <div class="vls-recent-row" id="vlsRecentAlbumGrid"></div>
    </section>
    <div class="head-actions"><div><h2>Album library <span id="vlsHomeCount" class="storage"></span></h2><div class="storage">Sorted by artist's first name</div></div><input id="vlsHomeSearch" type="search" placeholder="Search by artist or album" style="max-width:260px" aria-label="Search album library"></div>
    <div class="album-grid" id="vlsHomeAlbumGrid"></div>
  </section>
  <div class="vls-home-bottom"><button type="button" class="vls-home-configure" id="vlsConfigureBtn"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round" stroke-linecap="round" aria-hidden="true"><path d="M12 3l1.2 1.7 2.2.3 1.7-1 2.1 2.1-1 1.7.3 2.2L20 12l-1.5 2 .3 2.2 1 1.7-2.1 2.1-1.7-1-2.2.3L12 21l-2-1.7-2.2-.3-1.7 1L4 17.9l1-1.7-.3-2.2L3 12l1.7-2-.3-2.2-1-1.7L5.5 4l1.7 1 2.2-.3z"/><circle cx="12" cy="12" r="3.2"/></svg>Configure</button></div>
</div>
<section id="vlsNowPlayingView" class="vls-player-page hide" aria-label="Full screen Now Playing" aria-hidden="true">
  <div class="vls-player-bar"><button type="button" class="secondary" id="vlsNowBack">← Back to Vinyl Light Studio</button><span class="vls-player-label">Now Playing</span><div class="row"><select id="vlsNowSource" style="width:125px;padding:7px;font-size:12px" aria-label="Choose listening source"><option value="auto">Auto</option><option value="vinyl">Vinyl</option><option value="spotify">Spotify</option></select><button type="button" class="secondary small" id="vlsNowFullscreen" title="Browser fullscreen">⛶</button></div></div>
  <div class="vls-player-panes"><div class="vls-player-left">
    <img class="vls-player-cover" id="vlsNowCover" alt="Current album artwork">
    <div class="vls-player-source" id="vlsNowSourceLabel">VINYL</div>
    <h1 class="vls-player-song" id="vlsNowSong">No active album</h1>
    <p class="vls-player-artist" id="vlsNowArtist"></p>
    <div class="vls-player-album" id="vlsNowAlbum"></div><a class="vls-player-spotify-link hide" id="vlsNowSpotifyLink" href="https://open.spotify.com/" target="_blank" rel="noopener noreferrer" style="font-size:12px;color:#bea4d6">View on Spotify ↗</a>
  </div><aside class="vls-player-right" aria-label="Playback queue / vinyl tracklist">
    <div class="vls-player-queue-top"><strong id="vlsNowQueueTitle">Tracklist</strong><span class="storage" id="vlsNowQueueMeta">—</span></div>
    <div class="vls-player-queue-body" id="vlsNowQueue"></div>
  </aside></div>
  <div class="vls-player-footer" aria-label="Twelve light colours: seven Nanoleaf panels, two Kitchen lights, three Bedroom lights"><div class="vls-colour-bar" id="vlsNowColorBar" role="group" aria-label="Current 12 light colours"></div></div>
</section>
<div id="vlsConfigureView" class="hide">
<div class="vls-config-back"><button type="button" class="secondary" id="vlsEverydayBtn">← Everyday view</button></div>
<main>
<section class="panel"><div class="head-actions"><h2>Now displaying</h2><div class="row"><button id="standby" class="secondary">Enable standby</button><button id="hideSleeve" class="secondary">Hide sleeve</button></div></div>
<div class="hero"><img id="heroCover" alt="Album artwork"><div><div id="heroTitle" style="font-weight:700;font-size:21px">Standby</div><div id="heroArtist" class="artist">No vinyl selected</div><div id="heroMode" class="meta">Beige palette</div></div></div>
<div class="hue-control"><div><strong>Kitchen Philips Hue</strong><small id="hueToggleDescription">Off · both Kitchen lights in saved standby</small></div><label class="hue-switch" title="Include Kitchen Philips Hue"><input id="hueToggle" type="checkbox" role="switch" aria-label="Include Kitchen Philips Hue"><span class="hue-track" aria-hidden="true"></span></label></div>
<div id="hueFeedback" class="storage" role="status" aria-live="polite"></div>
<div class="hue-control"><div><strong>Bedroom Philips Hue</strong><small id="bedroomToggleDescription">Off · all three lights steady beige</small></div><label class="hue-switch" title="Include Bedroom Philips Hue"><input id="bedroomHueToggle" type="checkbox" role="switch" aria-label="Include Bedroom Philips Hue"><span class="hue-track" aria-hidden="true"></span></label></div>
<div id="bedroomFeedback" class="storage" role="status" aria-live="polite"></div>

<div class="vls-layout-toolbar"><strong>Seven-panel wall arrangement</strong><div class="vls-layout-actions">
<button type="button" id="vlsArrange" class="secondary">✥ Rearrange panels</button>
<button type="button" id="vlsRotateLeft" class="secondary hide">↶ Layout 60°</button>
<button type="button" id="vlsRotateRight" class="secondary hide">↷ Layout 60°</button>
<button type="button" id="vlsTurnHex" class="secondary hide">⬡ Turn panels 30°</button>
<button type="button" id="vlsResetLayout" class="secondary hide">Reset arrangement</button>
<button type="button" id="vlsResetGrid" class="secondary hide">⌖ Reset grid position</button>
</div></div>
<div class="vls-layout-help hide" id="vlsLayoutHelp">The LP sleeve stays <b>fixed in the middle</b>. Drag the blank honeycomb to reposition the whole grid behind it; drag a numbered tile onto any available cell, including behind the sleeve, or onto another tile to swap. Use the existing <b>Hide sleeve</b> button to reveal covered panels. All seven tiles must remain edge-connected. Arrangements apply to every album and save to ESP32 immediately.</div>
<div id="vlsLayoutMessage" class="vls-layout-message" role="status"></div>
<svg id="hexSvg" viewBox="0 0 560 420" aria-label="Saved seven-panel layout, with centred album sleeve"></svg><div id="swatches" class="swatches"></div><div id="lightingStatus" class="storage"></div><div id="gestureStatus" class="storage" style="margin-top:5px"></div></section>
<section class="panel"><div class="head-actions"><h2 id="editTitle">Album editor</h2><button class="primary" id="newAlbum">+ Add vinyl</button></div>
<div class="notice">Nanoleaf, Kitchen and Bedroom Hue editor previews update immediately. Click <strong>Save to ESP32</strong> to persist your choices. If the album is active, saving also updates the real lights. Your factory 38 albums remain available as a fallback.</div>
<form id="editForm"><div class="fields">
<div class="field"><label for="artist">Artist</label><input required maxlength="140" id="artist" autocomplete="off" placeholder="Artist or group"></div>
<div class="field"><label for="title">Album title</label><input required maxlength="140" id="title" autocomplete="off" placeholder="Vinyl album title"></div>
<details class="vls-section" id="nanoleafEditor" open><summary>Nanoleaf Hexagons · 7 panels</summary><div class="vls-fold-body vls-two-fields">
<div class="field"><label for="mode">Lighting mode</label><select id="mode"><option value="static">Static: seven saved colours</option><option value="pulse">Organic Pulse: each panel breathes independently</option></select></div>
<div class="field pulse-setting"><label for="pulsePeriod">Average pulse cycle</label><select id="pulsePeriod"><option value="2">2 seconds · rapid</option><option value="3">3 seconds · quick</option><option value="4">4 seconds · lively</option><option value="5">5 seconds · moderately quick</option><option value="6">6 seconds · flowing</option><option value="8">8 seconds · balanced (default)</option><option value="12">12 seconds · slow</option><option value="16">16 seconds · very slow</option></select></div>
<div class="field pulse-setting hide" style="display:none"><label for="pulseMinPercent">Legacy variation (unused)</label><select id="pulseMinPercent"><option value="40">Pronounced · 40% to full</option><option value="55">Gentle · 55% to full (default)</option><option value="70">Subtle · 70% to full</option></select></div>
<div class="field full"><label>Tags Assigned</label><div class="vls-tag-list" id="assignedTagBoxes"></div>
<div class="row"><input id="newNfcTag" maxlength="30" style="max-width:230px" placeholder="UID (8–20 hex characters)" aria-label="Add NFC UID manually"><button type="button" class="small secondary" id="nfcAddManual">Add tag ID</button><button type="button" class="small secondary" id="nfcUseLastTag">Use recently scanned NFC tag</button></div><div class="storage" id="nfcTagMessage"></div><div class="tip">Up to eight tags per album. Remove buttons and new assignments take effect after Save to ESP32. A tag cannot be assigned to two albums.</div><div class="tip" id="sceneHint">Organic Pulse keeps each album colour while each hexagon changes brightness at a different speed, depth and phase. No microphone, music or ongoing Wi-Fi stream.</div></div>
<div class="field full"><label>Seven independent panel colours and brightness ranges</label><div class="vls-brightness-note">Static uses Maximum brightness. Organic Pulse breathes between Minimum and Maximum; every percentage is an absolute brightness level.</div><div id="colorEditors" class="vls-standby-group"></div><div class="row"><button type="button" id="generatePalette" class="small secondary">Generate colours from cover</button><button type="button" id="restoreColors" class="small secondary">Restore saved colours</button></div></div>
</div></details>
<details class="vls-section" id="alternateEditor"><summary>Alternative colour schemes · hold tiles 6 / 7</summary><div class="vls-fold-body">
<div class="vls-fold-description">Create up to two additional schemes per album. Hold physical tile 6 for Alternative colour scheme 1, or tile 7 for Alternative colour scheme 7 (750 ms). Each scheme has independent colours, minimum and maximum brightness for all 12 lights. Main album pulse modes and timings are retained; the schemes do not overwrite each other. Short taps still toggle their respective Hue rooms.</div>
<div class="row"><button type="button" class="small secondary" id="addAlt6">+ Add alternative colour scheme 1 (hold 6)</button><button type="button" class="small secondary" id="addAlt7">+ Add alternative colour scheme 7 (hold 7)</button></div>
<div id="alternateSchemes"></div><div class="tip">Alternative schemes apply to the selected album only. Click Save to ESP32 to keep changes across restarts. Tile 5 short press restores the album's original colours.</div>
</div></details>
<details class="vls-section" id="kitchenEditor"><summary>Kitchen Philips Hue · 2 lights</summary><div class="vls-fold-body">
<div class="field full"><label>Kitchen Philips Hue · two independent lights</label>
<div class="tip">When enabled, each light uses its own saved colour and lighting mode. Switching OFF sets both Kitchen lights to steady beige (#DCCCB7), without saving or restoring their previous states. Short-tap Nanoleaf tile 7 to toggle without opening this page.</div>
<div class="row"><button type="button" id="hueSuggest" class="small secondary">Suggested colours from seven-panel palette</button></div>
<div class="hue-edit-grid">
<div class="hue-device"><h3>Countertop lightstrip</h3><div class="hue-preview" id="huePreview0"></div>
<div class="hue-picker-row"><input type="color" id="huePick0" aria-label="Countertop colour"><input id="hueHex0" type="text" maxlength="7" placeholder="#RRGGBB" aria-label="Countertop hex colour"></div>
<div class="field"><label for="hueMode0">Lighting mode</label><select id="hueMode0"><option value="static">Static</option><option value="pulse">Organic Pulse</option></select></div>
<div class="field hue-pulse-0"><label for="huePeriod0">Average pulse cycle</label><select id="huePeriod0"><option value="2">2 seconds · rapid</option><option value="3">3 seconds · quick</option><option value="4">4 seconds · lively</option><option value="5">5 seconds · moderately quick</option><option value="6">6 seconds · flowing</option><option value="8">8 seconds · balanced</option><option value="12">12 seconds · slow</option><option value="16">16 seconds · very slow</option></select></div>
<div class="field hue-pulse-0 hide" style="display:none"><label for="hueMin0">Legacy variation (unused)</label><select id="hueMin0"><option value="40">Pronounced · 40% to full</option><option value="55">Gentle · 55% to full</option><option value="70">Subtle · 70% to full</option></select></div>
</div>
<div class="hue-device"><h3>Kitchen floor lamp</h3><div class="hue-preview" id="huePreview1"></div>
<div class="hue-picker-row"><input type="color" id="huePick1" aria-label="Floor lamp colour"><input id="hueHex1" type="text" maxlength="7" placeholder="#RRGGBB" aria-label="Floor lamp hex colour"></div>
<div class="field"><label for="hueMode1">Lighting mode</label><select id="hueMode1"><option value="static">Static</option><option value="pulse">Organic Pulse</option></select></div>
<div class="field hue-pulse-1"><label for="huePeriod1">Average pulse cycle</label><select id="huePeriod1"><option value="2">2 seconds · rapid</option><option value="3">3 seconds · quick</option><option value="4">4 seconds · lively</option><option value="5">5 seconds · moderately quick</option><option value="6">6 seconds · flowing</option><option value="8">8 seconds · balanced</option><option value="12">12 seconds · slow</option><option value="16">16 seconds · very slow</option></select></div>
<div class="field hue-pulse-1 hide" style="display:none"><label for="hueMin1">Legacy variation (unused)</label><select id="hueMin1"><option value="40">Pronounced · 40% to full</option><option value="55">Gentle · 55% to full</option><option value="70">Subtle · 70% to full</option></select></div>
</div></div>
<div class="tip">Hue Organic Pulse uses gradual Hue Bridge transitions, updated periodically by the ESP32, rather than the Nanoleaf controller-side animation. Each light can pulse at a different speed.</div></div>
</div></details>
<details class="vls-section" id="bedroomEditor"><summary>Bedroom Philips Hue · 3 lights</summary><div class="vls-fold-body">
<div class="vls-fold-description">Set suggested or custom colours for the Left desk lamp, Right desk lamp and Bedroom floor lamp. Each can use Static or its own Organic Pulse. Short-tap physical Nanoleaf tile 6 to toggle Bedroom independently of tile 7 (Kitchen). OFF sends all three Bedroom lights to steady beige.</div>
<div class="vls-mapping"><strong>One-time Bedroom light setup</strong><div class="vls-fold-description">Discover lights assigned to the Bedroom room in your Philips Hue app. Select the correct device for each role, then save. Discovery never changes the lights.</div>
<div class="row"><button type="button" class="small secondary" id="bedroomDiscover">Find Bedroom Hue lights</button><button type="button" class="small primary" id="bedroomSaveMapping">Save device assignments</button></div>
<div class="vls-mapping-grid">
<div class="field"><label for="bedroomDevice0">Left desk lamp</label><select id="bedroomDevice0" aria-label="Assign left desk lamp"><option value="">Discover devices first</option></select></div>
<div class="field"><label for="bedroomDevice1">Right desk lamp</label><select id="bedroomDevice1" aria-label="Assign right desk lamp"><option value="">Discover devices first</option></select></div>
<div class="field"><label for="bedroomDevice2">Floor lamp</label><select id="bedroomDevice2" aria-label="Assign bedroom floor lamp"><option value="">Discover devices first</option></select></div>
</div><div id="bedroomMappingMessage" class="storage" role="status"></div></div>
<div class="row"><button type="button" id="bedroomSuggest" class="small secondary">Suggested colours from Nanoleaf palette</button></div>
<div class="vls-three-devices">
<div class="hue-device"><h3>Left desk lamp</h3><div class="hue-preview" id="bedPreview0"></div>
<div class="hue-picker-row"><input type="color" id="bedPick0" aria-label="Left desk lamp colour"><input id="bedHex0" type="text" maxlength="7" placeholder="#RRGGBB" aria-label="Left desk lamp HEX colour"></div>
<div class="field"><label for="bedMode0">Lighting mode</label><select id="bedMode0"><option value="static">Static</option><option value="pulse">Organic Pulse</option></select></div>
<div class="field bed-pulse-0"><label for="bedPeriod0">Average pulse cycle</label><select id="bedPeriod0"><option value="2">2 seconds · rapid</option><option value="3">3 seconds · quick</option><option value="4">4 seconds · lively</option><option value="5">5 seconds · moderately quick</option><option value="6">6 seconds · flowing</option><option value="8">8 seconds · balanced</option><option value="12">12 seconds · slow</option><option value="16">16 seconds · very slow</option></select></div><div class="field bed-pulse-0 hide" style="display:none"><label for="bedMin0">Legacy variation (unused)</label><select id="bedMin0"><option value="40">Pronounced · 40% to full</option><option value="55">Gentle · 55% to full</option><option value="70">Subtle · 70% to full</option></select></div></div>
<div class="hue-device"><h3>Right desk lamp</h3><div class="hue-preview" id="bedPreview1"></div>
<div class="hue-picker-row"><input type="color" id="bedPick1" aria-label="Right desk lamp colour"><input id="bedHex1" type="text" maxlength="7" placeholder="#RRGGBB" aria-label="Right desk lamp HEX colour"></div>
<div class="field"><label for="bedMode1">Lighting mode</label><select id="bedMode1"><option value="static">Static</option><option value="pulse">Organic Pulse</option></select></div>
<div class="field bed-pulse-1"><label for="bedPeriod1">Average pulse cycle</label><select id="bedPeriod1"><option value="2">2 seconds · rapid</option><option value="3">3 seconds · quick</option><option value="4">4 seconds · lively</option><option value="5">5 seconds · moderately quick</option><option value="6">6 seconds · flowing</option><option value="8">8 seconds · balanced</option><option value="12">12 seconds · slow</option><option value="16">16 seconds · very slow</option></select></div><div class="field bed-pulse-1 hide" style="display:none"><label for="bedMin1">Legacy variation (unused)</label><select id="bedMin1"><option value="40">Pronounced · 40% to full</option><option value="55">Gentle · 55% to full</option><option value="70">Subtle · 70% to full</option></select></div></div>
<div class="hue-device"><h3>Bedroom floor lamp</h3><div class="hue-preview" id="bedPreview2"></div>
<div class="hue-picker-row"><input type="color" id="bedPick2" aria-label="Bedroom floor lamp colour"><input id="bedHex2" type="text" maxlength="7" placeholder="#RRGGBB" aria-label="Bedroom floor lamp HEX colour"></div>
<div class="field"><label for="bedMode2">Lighting mode</label><select id="bedMode2"><option value="static">Static</option><option value="pulse">Organic Pulse</option></select></div>
<div class="field bed-pulse-2"><label for="bedPeriod2">Average pulse cycle</label><select id="bedPeriod2"><option value="2">2 seconds · rapid</option><option value="3">3 seconds · quick</option><option value="4">4 seconds · lively</option><option value="5">5 seconds · moderately quick</option><option value="6">6 seconds · flowing</option><option value="8">8 seconds · balanced</option><option value="12">12 seconds · slow</option><option value="16">16 seconds · very slow</option></select></div><div class="field bed-pulse-2 hide" style="display:none"><label for="bedMin2">Legacy variation (unused)</label><select id="bedMin2"><option value="40">Pronounced · 40% to full</option><option value="55">Gentle · 55% to full</option><option value="70">Subtle · 70% to full</option></select></div></div>
</div><div class="vls-fold-description">As with Kitchen Hue, Bedroom Organic Pulse uses gentle Hue Bridge brightness transitions. Nanoleaf's independent controller-side pulse and the existing panel arrangement are unchanged.</div>
</div></details>
<section class="vls-side-editor" aria-label="Vinyl sides and tracklist">
 <div class="vls-side-heading"><div><h3>Vinyl sides &amp; tracklist</h3><div class="vls-sides-help">Add Side to choose a heading (Side A, Side 1, etc.), then Add Song and enter its title and duration (mm:ss).</div></div><button type="button" id="vlsAddSide" class="secondary small">+ Add Side</button></div>
 <div id="vlsSideEditorList"></div><div class="vls-sides-help">Saved with this album when you select “Save to ESP32”. Vinyl songs are selected manually; the NFC reader cannot detect the stylus's track position.</div>
</section>
<div class="field full"><label>Album cover (optimized to 240 × 240 JPEG before saving)</label><div class="mini"><img id="editCover" class="editor-cover" alt="Cover preview"><input id="coverUpload" type="file" accept="image/png,image/jpeg,image/webp"></div><div class="tip">A new vinyl can be added without reinstalling firmware. Cover art can be changed independently.</div></div>
</div><div class="row" style="margin-top:15px"><button class="primary" type="submit" id="saveBtn">Save to ESP32</button><button class="danger" id="deleteBtn" type="button">Delete vinyl</button></div><div class="message" id="editMsg" role="status"></div></form>
</section>
<section class="panel span" aria-label="Spotify and voice protocol settings"><h2>Spotify / Music / Daddy's Home</h2>
  <p class="tip">Spotify Now Playing reads account metadata over Wi-Fi. Credentials are paired only through USB and never included in album backups. Music Pulse needs your ordered microphone hardware before activation.</p>
  <div class="row"><strong id="vlsSpotifyCfgStatus">Spotify status loading…</strong><button type="button" id="vlsSpotifyRefresh" class="small secondary">Refresh status</button></div>
  <div class="fields" style="margin-top:12px">
    <div class="field"><label for="spotifyPeriod">Spotify pulse cycle (seconds)</label><input id="spotifyPeriod" type="number" min="2" max="16" value="8"></div>
    <div class="field"><label for="spotifyMinimum">Minimum brightness (%)</label><input id="spotifyMinimum" type="number" min="20" max="80" value="55"></div>
    <div class="field"><label for="spotifyMaximum">Maximum brightness (%)</label><input id="spotifyMaximum" type="number" min="40" max="100" value="85"></div>
    <div class="field"><label for="spotifyKitchenMode">Kitchen Hue with Spotify</label><select id="spotifyKitchenMode"><option value="auto">Saved vinyl setting (pulse for new songs)</option><option value="static">Static colours</option><option value="pulse">Organic Pulse</option></select></div>
    <div class="field"><label for="spotifyBedroomMode">Bedroom Hue with Spotify</label><select id="spotifyBedroomMode"><option value="auto">Saved vinyl setting (pulse for new songs)</option><option value="static">Static colours</option><option value="pulse">Organic Pulse</option></select></div>
  </div>
  <div class="row"><button type="button" id="spotifyPulseSave" class="small primary">Save Spotify lighting</button><span id="spotifyPulseMessage" class="tip"></span></div>
  <div class="fields" style="margin-top:12px"><div class="field"><label>Nanoleaf audio mode</label><select disabled><option>Regular Pulse (current)</option><option>Music Pulse (requires microphone; unavailable)</option></select></div><div class="field"><label>Daddy's Home protocol</label><div class="tip">Manual activation available now. Phrase-only voice recognition will need microphone and speaker verification.</div></div></div>
  <div class="row"><button type="button" id="vlsDHConfigButton" class="small primary">Activate / dismiss Daddy's Home</button><span id="vlsDHMessage" class="tip"></span></div>
</section>
<section class="panel span"><div class="head-actions"><div><h2>Album library <span id="count" class="storage"></span></h2><div class="storage">Sorted by artist's first name</div></div><input id="search" type="search" placeholder="Search by artist or album" style="max-width:260px"></div>
<div class="vls-tag-display-setting"><div><strong>Show NFC tag numbers on vinyl covers</strong><small>Overlay saved tag IDs on all album thumbnails (including Everyday and Recently played). Display only; no tag assignments change.</small></div><label class="hue-switch" title="Show NFC tag numbers on album artwork"><input id="vlsShowTagsOnCovers" type="checkbox" role="switch" aria-label="Show NFC tag numbers on vinyl covers"><span class="hue-track" aria-hidden="true"></span></label></div>
<div class="album-grid" id="albumGrid"></div></section>
<section class="panel span" aria-label="Standby colours">
 <details class="vls-standby-editor" id="standbyColourEditor">
  <summary>Standby colours, brightness &amp; pulse <span class="storage">12 independent lights</span></summary>
  <div class="vls-standby-content">
   <div class="tip">Customize colour, brightness and optional sound-independent Organic Pulse for each light. The default remains static beige (#DCCCB7); genuine OFF and album palettes stay unchanged. Saved settings apply next time standby is activated.</div>
   <div><h3 class="vls-standby-group-heading">Nanoleaf · 7 panels</h3><div class="vls-standby-group" id="standbyGroup_nanoleaf"></div></div>
   <div><h3 class="vls-standby-group-heading">Kitchen Hue · 2 lights</h3><div class="vls-standby-group" id="standbyGroup_kitchen"></div></div>
   <div><h3 class="vls-standby-group-heading">Bedroom Hue · 3 lights</h3><div class="vls-standby-group" id="standbyGroup_bedroom"></div></div>
   <div class="row"><button type="button" id="standbySaveBtn" class="primary">Save standby settings to ESP32</button><button type="button" id="standbyResetBtn" class="secondary">Reset standby defaults</button></div>
   <div id="standbySaveMessage" class="storage" role="status" aria-live="polite">Loading saved standby colours…</div>
  </div>
 </details>
</section>
<details class="vls-candle-editor" id="candlelightEditor">
 <summary>Candlelight colours, brightness &amp; pulse · 12 lights</summary>
 <div class="vls-standby-content">
  <div class="tip">Customize colour, brightness, Static/Organic Pulse mode, pulse speed and minimum brightness for each light. Enabled Hue rooms participate; existing album palettes remain unchanged. Saving does not interrupt the current scene.</div>
  <div><h3 class="vls-standby-group-heading">Nanoleaf · 7 panels</h3><div class="vls-standby-group" id="candleGroup_nanoleaf"></div></div>
  <div><h3 class="vls-standby-group-heading">Kitchen Hue · 2 lights</h3><div class="vls-standby-group" id="candleGroup_kitchen"></div></div>
  <div><h3 class="vls-standby-group-heading">Bedroom Hue · 3 lights</h3><div class="vls-standby-group" id="candleGroup_bedroom"></div></div>
  <div class="row"><button type="button" id="candleSaveBtn" class="primary">Save Candlelight settings</button><button type="button" id="candleResetBtn" class="secondary">Restore warm defaults</button></div>
  <div id="candleSaveMessage" class="storage" role="status" aria-live="polite">Loading Candlelight colours…</div>
 </div>
</details>
<section class="panel span"><div class="head-actions"><h2>Backups and storage</h2><div id="storage" class="storage">Storage loading…</div></div><div class="file-tools"><button id="export" type="button">Export complete JSON backup</button><button id="import" type="button" class="secondary">Import v8 / v0.3 / v0.4 / v0.5 backup</button><input type="file" id="backupFile" accept=".json,application/json" hidden></div><div class="tip">The export includes album metadata, custom vinyl-side tracklists and cover artwork. Import merges records with matching IDs and adds missing records. The shared seven-panel arrangement is included in backups; restoring it during import is optional. Back up before changing board partition schemes.</div><div class="tip"><a href="/update-firmware" target="_blank" rel="noopener" style="color:#e0c9ff">Update ESP32 firmware (.bin) over Wi-Fi</a> &middot; <a href="/storage-migration" target="_blank" rel="noopener" style="color:#e0c9ff">OTA storage conversion</a>. Firmware uploads require a separate administrator password and the dual-OTA partition layout.</div><div class="message" id="backupMsg"></div></section>
</main></div><footer>Trusted local network only. No login is built in. Organic Pulse is timed by the Nanoleaf controller and does not listen to audio. PN532 tag selection and debounced sleeve-removal standby are available when the NFC reader is enabled.</footer>
<script>
/* VLS_OFFLINE_BOOTSTRAP */
(()=>{'use strict';
const demo=!!window.__VLS_DEMO__,boot=window.__VLS_DEMO_DATA__||[],demoCovers=window.__VLS_DEMO_COVERS__||[];
const $=id=>document.getElementById(id),idle='#dcccb7';
window.vlsSetSpotifyPlayerData=d=>{
 const old=vlsSpotifyNow||{},next=d||{};
 const trackChanged=old.trackId!==next.trackId;
 const visibleChanged=trackChanged||old.playing!==next.playing||old.title!==next.title||
   old.artist!==next.artist||old.album!==next.album||old.artworkUrl!==next.artworkUrl||old.matchedVinylIndex!==next.matchedVinylIndex||
   JSON.stringify(old.colors)!==JSON.stringify(next.colors)||
   JSON.stringify(old.hueColors)!==JSON.stringify(next.hueColors)||
   JSON.stringify(old.bedroomColors)!==JSON.stringify(next.bedroomColors);
 vlsSpotifyNow=next;
 if(visibleChanged){vlsRenderPlayer();vlsDrawHome();vlsSyncHomeHue();}
 if(trackChanged&&vlsNowIsOpen&&vlsDecideMode()==='spotify')vlsLoadQueue();
};
// v0.8.5: Three independent standby palettes saved by the ESP32.
let standbySettings={nanoleaf:Array(7).fill(idle),kitchen:Array(2).fill(idle),bedroom:Array(3).fill(idle)};
const candleWarmDefaults={nanoleaf:['#BA5A1A','#D78328','#9C4317','#F3A43C','#BF6C23','#E6A45A','#8E3C19'],kitchen:['#DA8534','#C56A2B'],bedroom:['#C26828','#E5A45B','#A44C1F']};
let candleSettings=JSON.parse(JSON.stringify(candleWarmDefaults));
const originalLayout=[[-1,0],[-1,-1],[-2,-1],[-1,-2],[0,-2],[1,-2],[1,-1]];
const defaultGridOffset={x:0.04740571450427922,y:56.7571121204877};
let layout=originalLayout.map(p=>[...p]),orientation=30,gridOffset={...defaultGridOffset};
let arranging=false,selectedPanel=0,dragTile=null,dragGrid=null,displayCells=[],layoutSaving=Promise.resolve(),layoutRevision=0;
const NEIGHBORS=[[1,0],[-1,0],[0,1],[0,-1],[1,-1],[-1,1]];
const GRID_RADIUS=18;
const cellKey=p=>p[0]+','+p[1];
function connectedLayout(p){if(p.length!==7||new Set(p.map(cellKey)).size!==7)return false;
 const seen=new Set([cellKey(p[0])]);let changed=true;while(changed){changed=false;
 for(const a of p)if(seen.has(cellKey(a)))for(const b of p)
 if(!seen.has(cellKey(b))&&NEIGHBORS.some(d=>a[0]+d[0]===b[0]&&a[1]+d[1]===b[1])){seen.add(cellKey(b));changed=true;}}
 return seen.size===7;}
function layoutPayload(){return {layout:layout.map(([q,r])=>({q,r})),panelOrientation:orientation,gridOffset:{...gridOffset}};}
function consumeLayout(v){if(!v||!Array.isArray(v.layout)||v.layout.length!==7)return false;
 const next=v.layout.map(p=>[Number(p.q),Number(p.r)]);
 if(next.some(p=>p.some(n=>!Number.isInteger(n)||Math.abs(n)>12))||!connectedLayout(next))return false;
 if(![0,30].includes(v.panelOrientation)||!Number.isFinite(Number(v.gridOffset?.x))||!Number.isFinite(Number(v.gridOffset?.y)))return false;
 layout=next;orientation=v.panelOrientation;gridOffset={x:Number(v.gridOffset.x),y:Number(v.gridOffset.y)};return true;}
function layoutMessage(s){$('vlsLayoutMessage').textContent=s;}
function saveLayout(){const payload=JSON.stringify(layoutPayload());let revision=++layoutRevision;
 layoutSaving=layoutSaving.catch(()=>{}).then(async()=>{
 try{const result=await api('/api/layout',{method:'POST',headers:{'Content-Type':'application/json'},body:payload});
 if(revision===layoutRevision)layoutMessage(demo?'Arrangement saved in Mac preview only.':'Arrangement saved to ESP32 for every album.');
 }catch(e){layoutMessage('Could not save arrangement: '+e.message+'; reload before editing further.');}
 });return layoutSaving;}

let albums=[],selected=-1,editing=-1,standbyColors=[...standbySettings.nanoleaf],selectedColors=standbyColors,sleeveVisible=true,pendingCover=null,state={},demoHueEnabled=false,demoBedroomEnabled=false,demoBedroomMapped=["","",""];
const coverVersions={};
let draftTags=[];
let draftAlternatives=[null,null];
const normalizeTag=x=>String(x||'').trim().toUpperCase().replace(/[:\-\s]/g,'');
function tagList(a){return [...new Set((Array.isArray(a?.uids)?a.uids:(a?.uid?[a.uid]:[])).map(normalizeTag).filter(Boolean))];}
// Visual preference lives only in this browser (not in the album database or NFC firmware).
const VLS_TAG_OVERLAY_STORAGE_KEY='vls-show-nfc-tag-numbers-v1';
let vlsShowTagNumbers=false;
try{vlsShowTagNumbers=localStorage.getItem(VLS_TAG_OVERLAY_STORAGE_KEY)==='1';}catch(e){}
function vlsAlbumCoverWithTags(a){
 const frame=document.createElement('div');frame.className='vls-tag-cover';
 const im=document.createElement('img');im.src=poster(a.index);im.loading='lazy';im.alt='';frame.append(im);
 if(!vlsShowTagNumbers)return frame;
 const tagIds=tagList(a),overlay=document.createElement('div');overlay.className='vls-tag-overlay';
 overlay.setAttribute('aria-hidden','true');
 if(!tagIds.length){
  const none=document.createElement('div');none.className='vls-tag-overlay-none';none.textContent='No NFC tag';overlay.append(none);
 }else{
  tagIds.forEach((uid,i)=>{
   const row=document.createElement('div');row.className='vls-tag-overlay-line';
   const number=document.createElement('b');number.className='vls-tag-overlay-index';number.textContent='#'+(i+1);
   const code=document.createElement('code');code.className='vls-tag-overlay-code';code.textContent=uid;
   row.append(number,code);overlay.append(row);
  });
 }
 frame.append(overlay);return frame;
}
function vlsLabelAlbumCard(button,a){
 if(!vlsShowTagNumbers)return;
 const tags=tagList(a);
 button.title=(a.artist||'')+' — '+(a.title||'')+' — '+(tags.length?tags.map((id,i)=>'Tag '+(i+1)+': '+id).join('; '):'No NFC tag');
 button.setAttribute('aria-label',(a.title||'Album')+' by '+(a.artist||'Unknown artist')+'. '+(tags.length?tags.length+' assigned NFC tag'+(tags.length===1?'':'s'):'No assigned NFC tags'));
}
function renderTagBoxes(){
 const list=$('assignedTagBoxes');list.replaceChildren();
 if(!draftTags.length){const no=document.createElement('span');no.className='storage';no.textContent='No tags assigned yet';list.append(no);return;}
 for(const uid of draftTags){
  const chip=document.createElement('span');chip.className='vls-tag';
  const code=document.createElement('code');code.textContent=uid;
  const remove=document.createElement('button');remove.type='button';remove.className='small danger';remove.textContent='Remove';
  remove.setAttribute('aria-label','Remove tag '+uid);remove.onclick=()=>{draftTags=draftTags.filter(x=>x!==uid);renderTagBoxes();say('nfcTagMessage','Click Save to ESP32 to persist tag removals.');};
  chip.append(code,remove);list.append(chip);
 }
}
function addDraftTag(raw){
 const tag=normalizeTag(raw);
 if(!/^(?:[0-9A-F]{2}){4,10}$/.test(tag))throw Error('UID must be 8–20 hexadecimal characters (whole bytes).');
 if(draftTags.includes(tag))throw Error('Tag is already assigned to this album.');
 if(draftTags.length>=8)throw Error('Maximum eight tags per album.');
 draftTags.push(tag);renderTagBoxes();say('nfcTagMessage','Tag added to draft. Click Save to ESP32 to assign it.');
}
$('nfcAddManual').onclick=()=>{try{addDraftTag($('newNfcTag').value);$('newNfcTag').value='';}catch(e){say('nfcTagMessage',e.message)}};
// v0.9.9: exact, per-light absolute maximum/minimum percentages.
function levelArray(src,n,fallback){return Array.from({length:n},(_,i)=>{
 const v=Number(Array.isArray(src)?src[i]:NaN);return Number.isInteger(v)&&v>=1&&v<=100?v:fallback(i);
});}
function albumLevels(a){
 const hm=hueDefaults(a),bm=bedroomDefaults(a);
 const oldPulse=a?.mode==='pulse'||a?.mode==='rhythm',tops=[99,94,100,92,97,100,95],offsets=[-9,9,-4,5,-12,3,-6];
 const nanoMax=levelArray(a?.nanoMax,7,i=>oldPulse?tops[i]:100);
 const nanoMin=levelArray(a?.nanoMin,7,i=>Math.min(nanoMax[i],oldPulse?
   Math.max(20,Math.min(80,(Number(a?.pulseMinPercent)||55)+offsets[i])):(Number(a?.pulseMinPercent)||55)));
 return {nanoMax,nanoMin,hueMax:hm.hueMax,hueMin:hm.hueMin,bedroomMax:bm.bedroomMax,bedroomMin:bm.bedroomMin};
}
function brightnessPair(parent,maximum,minimum,change){
 const wrap=document.createElement('div');wrap.className='vls-album-brightness';
 const sliders={};
 for(const kind of ['max','min']){
  const lab=document.createElement('label');lab.className='vls-mood-setting';
  const title=document.createElement('span');title.textContent=kind==='max'?'Maximum brightness':'Minimum brightness';
  const value=document.createElement('output');title.append(value);
  const slide=document.createElement('input');slide.type='range';slide.className='vls-mood-slider';slide.min='1';slide.max='100';slide.step='1';
  slide.value=kind==='max'?maximum:minimum;value.textContent=slide.value+'%';
  sliders[kind]={slide,value};lab.append(title,slide);wrap.append(lab);
 }
 function update(kind){let hi=Number(sliders.max.slide.value),lo=Number(sliders.min.slide.value);
  if(lo>hi){if(kind==='min')hi=lo;else lo=hi;sliders.max.slide.value=hi;sliders.min.slide.value=lo;}
  sliders.max.value.textContent=hi+'%';sliders.min.value.textContent=lo+'%';change(hi,lo);
 }
 sliders.max.slide.oninput=()=>update('max');sliders.min.slide.oninput=()=>update('min');
 parent.append(wrap);return {max:sliders.max.slide,min:sliders.min.slide};
}
function editorLevels(){
 const nanoMax=[],nanoMin=[];for(let i=0;i<7;i++){
  nanoMax.push(Number($('nanoMax_'+i)?.value)||100);
  nanoMin.push(Number($('nanoMin_'+i)?.value)||55);
 }
 return {nanoMax,nanoMin,
  hueMax:[0,1].map(i=>Number($('hueMax_'+i).value)),
  hueMin:[0,1].map(i=>Number($('hueLevelMin_'+i).value)),
  bedroomMax:[0,1,2].map(i=>Number($('bedroomMax_'+i).value)),
  bedroomMin:[0,1,2].map(i=>Number($('bedroomLevelMin_'+i).value))};
}
function ensureAlbumHueBrightness(){
 for(const [prefix,typ,count] of [['hue','hue',2],['bed','bedroom',3]])for(let i=0;i<count;i++){
  const holder=$(prefix+'Hex'+i).closest('.hue-device');
  const section=document.createElement('div');holder.append(section);
  const pair=brightnessPair(section,typ==='hue'?75:75,41,()=>{
    if(prefix==='hue')hueEditorPreview();else bedroomEditorPreview();
  });
  pair.max.id=typ+'Max_'+i;pair.min.id=typ+'LevelMin_'+i;
 }
}
ensureAlbumHueBrightness();
function normalPaletteDraft(){let lvl=editorLevels();return {enabled:true,nanoleaf:editorColors(),kitchen:hueDraft().hueColors,bedroom:bedroomDraft().bedroomColors,
 nanoMax:[...lvl.nanoMax],nanoMin:[...lvl.nanoMin],kitchenMax:[...lvl.hueMax],kitchenMin:[...lvl.hueMin],bedroomMax:[...lvl.bedroomMax],bedroomMin:[...lvl.bedroomMin]};}
function savedAlternative(a,slot){const x=a?.alternatives?.[slot];if(!x?.enabled)return null;
 const lvl=albumLevels(a),normal={nanoleaf:a?.colors||[],kitchen:hueDefaults(a).hueColors,bedroom:bedroomDefaults(a).bedroomColors};
 return {enabled:true,...Object.fromEntries(['nanoleaf','kitchen','bedroom'].map(k=>[k,Array.isArray(x[k])&&x[k].length===normal[k].length?[...x[k]]:[...normal[k]]])),
 ...Object.fromEntries([['nanoMax',7,'nanoMax'],['nanoMin',7,'nanoMin'],['kitchenMax',2,'hueMax'],['kitchenMin',2,'hueMin'],['bedroomMax',3,'bedroomMax'],['bedroomMin',3,'bedroomMin']].map(([key,n,fallback])=>[key,levelArray(x[key],n,i=>lvl[fallback][i])] ))};
}
function renderAlternateSchemes(){
 const host=$('alternateSchemes');host.replaceChildren();
 for(const [slot,tile,name] of [[0,6,'Alternative colour scheme 1'],[1,7,'Alternative colour scheme 7']]){
  $('addAlt'+tile).disabled=!!draftAlternatives[slot];const a=draftAlternatives[slot];if(!a)continue;
  const panel=document.createElement('div');panel.className='vls-mapping';panel.style.marginTop='11px';
  const head=document.createElement('div');head.className='row space';
  const title=document.createElement('strong');title.textContent=name+' · hold tile '+tile;
  const remove=document.createElement('button');remove.type='button';remove.className='small danger';remove.textContent='Remove scheme';
  remove.onclick=()=>{draftAlternatives[slot]=null;renderAlternateSchemes();};head.append(title,remove);panel.append(head);
  const actions=document.createElement('div');actions.className='row';
  const suggest=document.createElement('button');suggest.type='button';suggest.className='small secondary';suggest.textContent='Suggested Hue colours for this scheme';
  suggest.onclick=()=>{if(!a.nanoleaf.every(validHex)){say('editMsg','Enter seven valid alternative Nanoleaf colours first.');return;}
   a.kitchen=[...suggestedHue(a.nanoleaf)];a.bedroom=[...suggestedBedroom(a.nanoleaf)];renderAlternateSchemes();
   say('editMsg',name+': suggestions applied to this scheme only. Save to persist.');};
  const cover=document.createElement('button');cover.type='button';cover.className='small secondary';cover.textContent='Generate this scheme from cover';
  cover.onclick=async()=>{try{a.nanoleaf=await coloursFromCover();renderAlternateSchemes();say('editMsg',name+': colours generated without changing the main album or other scheme.');}
   catch(e){say('editMsg',e.message);}};
  actions.append(suggest,cover);panel.append(actions);
  const groupData=[['nanoleaf','nanoMax','nanoMin',Array.from({length:7},(_,i)=>'Nanoleaf panel '+(i+1))],
   ['kitchen','kitchenMax','kitchenMin',['Countertop lightstrip','Kitchen floor lamp']],
   ['bedroom','bedroomMax','bedroomMin',['Left desk lamp','Right desk lamp','Bedroom floor lamp']]];
  for(const [key,mx,mn,labels] of groupData){
   const group=document.createElement('div');const heading=document.createElement('div');heading.className='tip';
   heading.textContent=key==='nanoleaf'?'Nanoleaf · 7 panels':key==='kitchen'?'Kitchen Hue · 2 lights':'Bedroom Hue · 3 lights';group.append(heading);
   const grid=document.createElement('div');grid.className='vls-standby-group';
   labels.forEach((label,k)=>{
    const entry=document.createElement('div');entry.className='vls-standby-field';
    const text=document.createElement('strong');text.textContent=label;entry.append(text);
    const colour=document.createElement('div');colour.className='vls-standby-inputs';
    const pick=document.createElement('input');pick.type='color';pick.value=validHex(a[key][k])?a[key][k]:'#DCCCB7';
    const hex=document.createElement('input');hex.type='text';hex.maxLength=7;hex.value=a[key][k];
    pick.oninput=()=>{a[key][k]=pick.value.toUpperCase();hex.value=a[key][k];};
    hex.oninput=()=>{a[key][k]=hex.value;if(validHex(hex.value))pick.value=hex.value;};
    colour.append(pick,hex);entry.append(colour);
    brightnessPair(entry,a[mx][k],a[mn][k],(hi,lo)=>{a[mx][k]=hi;a[mn][k]=lo;});
    grid.append(entry);
   });group.append(grid);panel.append(group);
  }
  host.append(panel);
 }
}
for(const [slot,tile] of [[0,6],[1,7]])$('addAlt'+tile).onclick=()=>{draftAlternatives[slot]=normalPaletteDraft();renderAlternateSchemes();$('alternateEditor').open=true;};
function alternateDraft(){return draftAlternatives.map(x=>x?{
 enabled:true,...Object.fromEntries(['nanoleaf','kitchen','bedroom','nanoMax','nanoMin','kitchenMax','kitchenMin','bedroomMax','bedroomMin'].map(k=>[k,[...x[k]]]))
}:{enabled:false});}
function validateAlternateDraft(){for(const alt of draftAlternatives)if(alt){
 if(![...alt.nanoleaf,...alt.kitchen,...alt.bedroom].every(validHex))throw Error('All alternative scheme colours must be valid #RRGGBB values.');
 for(const [mx,mn] of [['nanoMax','nanoMin'],['kitchenMax','kitchenMin'],['bedroomMax','bedroomMin']])
  if(!alt[mx].every((x,i)=>Number.isInteger(x)&&x>=1&&x<=100&&Number.isInteger(alt[mn][i])&&alt[mn][i]>=1&&alt[mn][i]<=x))
   throw Error('Alternative brightness minimum must not exceed maximum.');
}}
function suggestedHue(cols){return [cols?.[3]||idle,cols?.[1]||idle];}
function hueDefaults(a){return {
  hueColors:(Array.isArray(a?.hueColors)&&a.hueColors.length===2)?a.hueColors:suggestedHue(a?.colors),
  hueModes:(Array.isArray(a?.hueModes)&&a.hueModes.length===2)?a.hueModes:Array(2).fill((a?.mode==='pulse'||a?.mode==='rhythm')?'pulse':'static'),
  huePulsePeriods:(Array.isArray(a?.huePulsePeriods)&&a.huePulsePeriods.length===2)?a.huePulsePeriods:[a?.pulsePeriod||8,a?.pulsePeriod||8],
  huePulseMins:(Array.isArray(a?.huePulseMins)&&a.huePulseMins.length===2)?a.huePulseMins:[a?.pulseMinPercent||55,a?.pulseMinPercent||55],
  hueMax:levelArray(a?.hueMax,2,()=>75),
  hueMin:levelArray(a?.hueMin,2,i=>Math.min(levelArray(a?.hueMax,2,()=>75)[i],Math.round(75*(Number(a?.huePulseMins?.[i])||55)/100)))
};}
function hueDraft(){return {
  hueColors:[0,1].map(k=>$('hueHex'+k).value),
  hueModes:[0,1].map(k=>$('hueMode'+k).value),
  huePulsePeriods:[0,1].map(k=>Number($('huePeriod'+k).value)||8),
  huePulseMins:[0,1].map(k=>Number($('hueMin'+k).value)||55),
  hueMax:[0,1].map(k=>Number($('hueMax_'+k).value)),
  hueMin:[0,1].map(k=>Number($('hueLevelMin_'+k).value))
};}
function hueEditorPreview(){for(let k=0;k<2;k++){
  const hex=$('hueHex'+k).value,mode=$('hueMode'+k).value,el=$('huePreview'+k);
  if(validHex(hex))el.style.background=hex;
  document.querySelectorAll('.hue-pulse-'+k).forEach(x=>x.classList.toggle('hide',mode!=='pulse'));
  el.style.setProperty('--hue-min',String((Number($('hueLevelMin_'+k).value)||41)/(Number($('hueMax_'+k).value)||75)));
  el.style.filter='brightness('+((Number($('hueMax_'+k).value)||75)/100)+')';
  el.style.animation=mode==='pulse'?`vlsHueBreath ${Number($('huePeriod'+k).value)||8}s ease-in-out infinite`:'';
  el.style.animationDelay=k===1?'-1.7s':'0s';
}}

function suggestedBedroom(cols){return [cols?.[2]||idle,cols?.[4]||idle,cols?.[1]||idle];}
function bedroomDefaults(a){const mode=(a?.mode==='pulse'||a?.mode==='rhythm')?'pulse':'static';return {
 bedroomColors:(Array.isArray(a?.bedroomColors)&&a.bedroomColors.length===3)?a.bedroomColors:suggestedBedroom(a?.colors),
 bedroomModes:(Array.isArray(a?.bedroomModes)&&a.bedroomModes.length===3)?a.bedroomModes:Array(3).fill(mode),
 bedroomPulsePeriods:(Array.isArray(a?.bedroomPulsePeriods)&&a.bedroomPulsePeriods.length===3)?a.bedroomPulsePeriods:Array(3).fill(a?.pulsePeriod||8),
 bedroomPulseMins:(Array.isArray(a?.bedroomPulseMins)&&a.bedroomPulseMins.length===3)?a.bedroomPulseMins:Array(3).fill(a?.pulseMinPercent||55),
 bedroomMax:levelArray(a?.bedroomMax,3,()=>75),
 bedroomMin:levelArray(a?.bedroomMin,3,i=>Math.min(levelArray(a?.bedroomMax,3,()=>75)[i],Math.round(75*(Number(a?.bedroomPulseMins?.[i])||55)/100)))
};}
function bedroomDraft(){return {
 bedroomColors:[0,1,2].map(k=>$('bedHex'+k).value),
 bedroomModes:[0,1,2].map(k=>$('bedMode'+k).value),
 bedroomPulsePeriods:[0,1,2].map(k=>Number($('bedPeriod'+k).value)||8),
 bedroomPulseMins:[0,1,2].map(k=>Number($('bedMin'+k).value)||55),
 bedroomMax:[0,1,2].map(k=>Number($('bedroomMax_'+k).value)),
 bedroomMin:[0,1,2].map(k=>Number($('bedroomLevelMin_'+k).value))
};}
function bedroomEditorPreview(){for(let k=0;k<3;k++){
 const hex=$('bedHex'+k).value,mode=$('bedMode'+k).value,preview=$('bedPreview'+k);
 if(validHex(hex))preview.style.background=hex;
 document.querySelectorAll('.bed-pulse-'+k).forEach(e=>e.classList.toggle('hide',mode!=='pulse'));
 preview.style.setProperty('--hue-min',String((Number($('bedroomLevelMin_'+k).value)||41)/(Number($('bedroomMax_'+k).value)||75)));
 preview.style.filter='brightness('+((Number($('bedroomMax_'+k).value)||75)/100)+')';
 preview.style.animation=mode==='pulse'?`vlsHueBreath ${Number($('bedPeriod'+k).value)||8}s ease-in-out infinite`:'';
 preview.style.animationDelay=(-k*1.1)+'s';
}}
let simulation=new Map();boot.forEach((a,i)=>simulation.set(i,{...a,index:i,deleted:false}));
const vlsDemoTracklists=new Map(Object.entries(window.__VLS_DEMO_TRACKLISTS__||{}).map(([k,v])=>[Number(k),v]));
const cover=i=>demo?(demoCovers[i]||''):'/covers/'+i+'.jpg?v='+(coverVersions[i]||0);
const say=(id,msg)=>{$(id).textContent=msg};
function escaped(s){return String(s||'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));}
async function api(path,init={}){
 if(demo){const q=new URL(path,'https://demo.local/'),p=q.pathname,params=new URLSearchParams(init.body||'');
  if(p==='/api/albums')return [...simulation.values()].filter(a=>!a.deleted);
  if(p==='/api/status')return {bedroomEnabled:demoBedroomEnabled,bedroomConfigured:demoBedroomMapped.every(Boolean),bedroomMessage:"Mac preview only",bedroomGestureCount:0,selectedIndex:selected,albumCount:simulation.size,mode:'demo',nanoleafConfigured:false,nfcEnabled:false,storageReady:true,storageTotal:1048576,storageUsed:332640,lightingMode:'preview',hueEnabled:demoHueEnabled,hueConfigured:false,hueBeigeOnDisable:true,gestureConnected:false,gestureCount:0,hueMessage:demoHueEnabled?'Demo: Kitchen Hue on':'Demo: Kitchen Hue beige standby'};
  if(p==='/api/select'){selected=Number(params.get('index'));return {ok:true,selectedIndex:selected};}
  if(p==='/api/clear'){selected=-1;return {ok:true};}
  if(p==='/api/layout'&&(!init.method||init.method==='GET'))return layoutPayload();
  if(p==='/api/layout'&&init.method==='POST'){return JSON.parse(init.body);}
  if(p==='/api/hue/toggle'){demoHueEnabled=params.get('enabled')==='1';return {ok:true,hueEnabled:demoHueEnabled,hueConfigured:false,hueMessage:demoHueEnabled?'Offline preview: album colours enabled':'Offline preview: two lights set to beige'};}
  if(p==='/api/bedroom/discover')return {ok:true,configured:demoBedroomMapped.every(Boolean),mapped:demoBedroomMapped,lights:[{id:'00000000-0000-4000-8000-000000000001',name:'Example desk lamp 1',color:true},{id:'00000000-0000-4000-8000-000000000002',name:'Example desk lamp 2',color:true},{id:'00000000-0000-4000-8000-000000000003',name:'Example bedroom floor lamp',color:true}],message:'Demo Hue devices — sample only'};
  if(p==='/api/bedroom/mapping'&&(!init.method||init.method==='GET'))return {ok:true,mapped:demoBedroomMapped,configured:demoBedroomMapped.every(Boolean),lights:[],message:'Mac preview'};
  if(p==='/api/bedroom/mapping'){demoBedroomMapped=JSON.parse(init.body).ids;return {ok:true,mapped:demoBedroomMapped,configured:true,message:'Demo assignments saved'};}
  if(p==='/api/bedroom/toggle'){if(!demoBedroomMapped.every(Boolean))throw Error('Assign three bedroom lights first');demoBedroomEnabled=params.get('enabled')==='1';return {ok:true,bedroomEnabled:demoBedroomEnabled,bedroomConfigured:true,bedroomMessage:demoBedroomEnabled?'Demo Bedroom album colours':'Demo Bedroom beige'};}
  
  if(p==='/api/tracklist'&&(!init.method||init.method==='GET'))return vlsDemoTracklists.get(Number(q.searchParams.get('index')))||{sides:[]};
  if(p==='/api/tracklist/save'){vlsDemoTracklists.set(Number(q.searchParams.get('index')),JSON.parse(init.body));return {ok:true};}
  if(p==='/api/spotify/queue')return window.__VLS_DEMO_QUEUE__||{queue:[],message:'Sample queue not loaded'};
  if(p==='/api/album/save'){const a=JSON.parse(init.body);let idx=Number(a.index);if(idx<0){idx=Math.max(37,...simulation.keys())+1;a.id='local-demo-'+idx;}a.index=idx;simulation.set(idx,a);return {ok:true,index:idx};}
  if(p==='/api/cover/save'){const idx=Number(q.searchParams.get('index'));demoCovers[idx]=init.body;return {ok:true};}
  if(p==='/api/album/delete'){const idx=Number(params.get('index'));simulation.get(idx).deleted=true;if(selected===idx)selected=-1;return {ok:true};}
  throw Error('Unsupported demo request '+p);
 }
  // Do not let a stalled HTTP connection freeze the entire editor.
  // GET/status is short; mutating Hue actions may require longer HTTPS operations.
  const timeoutMs=(init.method&&init.method.toUpperCase()!=='GET')?30000:8500;
  const aborter=new AbortController();
  const externalSignal=init.signal;
  if(externalSignal?.aborted)throw Error('Request was cancelled');
  const abortFromExternal=()=>aborter.abort();
  externalSignal?.addEventListener('abort',abortFromExternal,{once:true});
  const timer=setTimeout(()=>aborter.abort(),timeoutMs);
  try{
   const resp=await fetch(path,{...init,signal:aborter.signal,cache:'no-store'});
   const body=await resp.text();let data;
   try{data=JSON.parse(body)}catch{data={error:body||'Invalid response'}}
   if(!resp.ok)throw Error(data.error||'HTTP '+resp.status);
   return data;
  }catch(e){
   if(e.name==='AbortError')throw Error('ESP32 request timed out after '+Math.round(timeoutMs/1000)+' seconds; it may still finish on the device.');
   throw e;
  }finally{
   clearTimeout(timer);
   externalSignal?.removeEventListener('abort',abortFromExternal);
  }
}
function poster(i){return i>=0&&albums.some(a=>a.index===i)?cover(i):'';}
function recordAt(i){return albums.find(a=>a.index===i)||null;}
const svgNS='http://www.w3.org/2000/svg',R=41,SH=(31.5/23)*(Math.sqrt(3)*R)/2;
function hexXY(q,r){const t=orientation*Math.PI/180,x=Math.sqrt(3)*R*(q+r/2),y=1.5*R*r;return {x:x*Math.cos(t)-y*Math.sin(t)+gridOffset.x,y:x*Math.sin(t)+y*Math.cos(t)+gridOffset.y};}
function pts(x,y,r){return Array.from({length:6},(_,k)=>{const a=(orientation-90+k*60)*Math.PI/180;return `${(x+r*Math.cos(a)).toFixed(1)},${(y+r*Math.sin(a)).toFixed(1)}`;}).join(' ');}
function node(n,a={}){const e=document.createElementNS(svgNS,n);for(const [k,v] of Object.entries(a))e.setAttribute(k,String(v));return e;}
function draw(colors,displayAlbum=null){
 const s=$('hexSvg'),W=arranging?700:560,H=arranging?560:420;
 s.setAttribute('viewBox',`0 0 ${W} ${H}`);
 s.classList.toggle('vls-arranging',arranging);
 const points=layout.map(p=>hexXY(...p));s.replaceChildren();displayCells=[];
 const active=displayAlbum||recordAt(selected),isPulse=!!active&&(active.mode==='pulse'||active.mode==='rhythm');
 updateOrganicStyle(active);
 const activeMax=albumLevels(active).nanoMax;
 s.style.setProperty('--pulse-time',(active?.pulsePeriod||8)+'s');
 s.style.setProperty('--pulse-dim',String((active?.pulseMinPercent||55)/100));
 const maxX=Math.max(SH,...points.map(p=>Math.abs(p.x)+R));
 const maxY=Math.max(SH,...points.map(p=>Math.abs(p.y)+R));
 const scale=arranging?1.12:Math.min(1.45,(W-55)/(2*maxX),(H-55)/(2*maxY));
 const X=x=>W/2+x*scale,Y=y=>H/2+y*scale;
 const bg=node('g',{'aria-hidden':'true'});
 const rad=arranging?GRID_RADIUS:8;
 for(let q=-rad;q<=rad;q++)for(let r=-rad;r<=rad;r++){
  if(Math.abs(q+r)>rad)continue;
  const {x,y}=hexXY(q,r),px=X(x),py=Y(y);
  if(px < -60||px>W+60||py < -60||py>H+60)continue;
  bg.append(node('polygon',{points:pts(px,py,R*scale*.965),fill:'#24212b',stroke:'#8e7b9a','stroke-opacity':'.55','stroke-dasharray':'7 5','stroke-width':1.5}));
  if(arranging){displayCells.push({q,r,x:px,y:py,kind:'grid'});}
 }
 s.append(bg);
 if(arranging){
  const occupied=new Set(layout.map(cellKey));
  const choices=node('g');
  for(const cell of displayCells){
   const p=[cell.q,cell.r];if(occupied.has(cellKey(p)))continue;
   const permitted=canPlace(selectedPanel,p);
   const g=node('g',{'data-q':cell.q,'data-r':cell.r,'data-allowed':permitted?'1':'0',class:permitted?'vls-available':'vls-blocked',role:'button',tabindex:'0','aria-label':permitted?'Move selected panel here':'Not edge-connected'});
   g.append(node('polygon',{points:pts(cell.x,cell.y,R*scale*.965),fill:'transparent',stroke:'transparent'}));
   if(permitted){const t=node('text',{x:cell.x,y:cell.y+5,'font-size':19,'text-anchor':'middle',fill:'#bda8cf'});t.textContent='+';g.append(t);}
   choices.append(g);
  }
  s.append(choices);
 }
 points.forEach((p,i)=>{
  const x=X(p.x),y=Y(p.y),g=node('g',{'data-panel':i,'role':'button',tabindex:'0',
   class:arranging&&i===selectedPanel?'vls-selected':'','aria-label':'Panel '+(i+1)});
  g.append(node('polygon',{points:pts(x,y,R*scale*.975),fill:colors[i],stroke:'#f5ecfc','stroke-width':3,'class':isPulse?('vls-org-'+i):'',style:isPulse?'':'filter:brightness('+(activeMax[i]/100)+')'}));
  const t=node('text',{x,y:y+6,'font-size':19,'text-anchor':'middle',fill:'white','font-weight':700,'paint-order':'stroke',stroke:'#21152c','stroke-width':2});
  t.textContent=i+1;g.append(t);s.append(g);
  if(arranging)displayCells.push({q:layout[i][0],r:layout[i][1],x,y,kind:'panel',panel:i});
 });
 if(sleeveVisible){const side=2*SH*scale,l=X(-SH),t=Y(-SH),g=node('g',{id:'sleeve','pointer-events':'none'});
  g.append(node('rect',{x:l-2,y:t-2,width:side+4,height:side+4,rx:3,fill:'#17131e',stroke:'#cabbd6','stroke-width':1.8}));
  if(selected>=0){const im=node('image',{x:l,y:t,width:side,height:side,preserveAspectRatio:'xMidYMid slice'});im.setAttribute('href',poster(selected));g.append(im);}
  else{g.append(node('rect',{x:l,y:t,width:side,height:side,fill:'#544956'}));const label=node('text',{x:W/2,y:H/2,'font-size':12,'text-anchor':'middle',fill:'#ddd'});label.textContent='LP SLEEVE';g.append(label);}s.append(g);
 }
 $('swatches').replaceChildren();colors.forEach((c,i)=>{const box=document.createElement('span');box.className='swatch';box.innerHTML=`<b style="background:${c}"></b>${i+1}`;$('swatches').append(box)});
}

// Port of v8 connected-grid move / swap / pan / rotation behaviour.
function canPlace(panel,p){const proposal=layout.map(q=>[...q]);const other=proposal.findIndex((q,i)=>i!==panel&&cellKey(q)===cellKey(p));
 if(other>=0){proposal[other]=[...proposal[panel]];proposal[panel]=[...p];}
 else proposal[panel]=[...p];return connectedLayout(proposal);}
function movePanel(panel,p){if(!canPlace(panel,p)){layoutMessage('All seven panels must stay edge-connected.');return;}
 const other=layout.findIndex((q,i)=>i!==panel&&cellKey(q)===cellKey(p));
 if(other>=0){const old=[...layout[panel]];layout[panel]=[...p];layout[other]=old;}
 else layout[panel]=[...p];
 selectedPanel=panel;hero();saveLayout();}
function svgPoint(e){const s=$('hexSvg'),matrix=s.getScreenCTM();if(!matrix)return null;
 const p=s.createSVGPoint();p.x=e.clientX;p.y=e.clientY;return p.matrixTransform(matrix.inverse());}
function nearestCell(p){let best=null,d=Infinity;
 for(const c of displayCells){const dist=Math.hypot(c.x-p.x,c.y-p.y);if(dist<d){best=c;d=dist;}}
 return d<55?best:null;}
function endGridPan(e,cancel){if(!dragGrid||dragGrid.id!==e.pointerId)return;
 const d=dragGrid;dragGrid=null;$('hexSvg').classList.remove('vls-panning');
 try{$('hexSvg').releasePointerCapture(e.pointerId)}catch{}
 if(cancel){gridOffset={...d.start};hero();return;}
 if(d.moved){saveLayout();hero();return;}
 if(d.slot){movePanel(selectedPanel,d.slot);}
}
const layoutSVG=$('hexSvg');
layoutSVG.addEventListener('pointerdown',e=>{
 if(!arranging)return;
 if(e.pointerType==='mouse'&&e.button!==0&&e.button!==1)return;
 const elem=e.target.closest('[data-panel],[data-q]');
 const loc=svgPoint(e);if(!loc)return;
 if(elem&&elem.hasAttribute('data-panel')){
  selectedPanel=Number(elem.dataset.panel);
  dragTile={id:e.pointerId,panel:selectedPanel,start:loc,moved:false,candidate:null};
  hero();
 }else{
  dragGrid={id:e.pointerId,clientX:e.clientX,clientY:e.clientY,start:{...gridOffset},moved:false,
   slot:elem?.hasAttribute('data-q')&&elem.dataset.allowed==='1'?[Number(elem.dataset.q),Number(elem.dataset.r)]:null};
  layoutSVG.classList.add('vls-panning');
 }
 layoutSVG.setPointerCapture(e.pointerId);e.preventDefault();
});
layoutSVG.addEventListener('pointermove',e=>{
 if(!arranging)return;
 if(dragGrid&&dragGrid.id===e.pointerId){
  const d=dragGrid,rect=layoutSVG.getBoundingClientRect(),vb=layoutSVG.viewBox.baseVal;
  const dx=e.clientX-d.clientX,dy=e.clientY-d.clientY;
  if(Math.hypot(dx,dy)>5)d.moved=true;
  if(d.moved){gridOffset.x=Math.max(-700,Math.min(700,d.start.x+dx*(vb.width/Math.max(1,rect.width))/1.12));
   gridOffset.y=Math.max(-700,Math.min(700,d.start.y+dy*(vb.height/Math.max(1,rect.height))/1.12));
   hero();layoutSVG.classList.add('vls-panning');}
  return;
 }
 if(!dragTile||dragTile.id!==e.pointerId)return;
 const now=svgPoint(e);if(!now)return;
 const d=dragTile,dx=now.x-d.start.x,dy=now.y-d.start.y;
 if(!d.moved&&Math.hypot(dx,dy)<7)return;d.moved=true;
 const elem=layoutSVG.querySelector('[data-panel="'+d.panel+'"]');
 if(elem){elem.classList.add('vls-dragging');elem.setAttribute('transform',`translate(${dx} ${dy})`);}
 const candidate=nearestCell(now);
 d.candidate=candidate;
 layoutSVG.querySelectorAll('.vls-drop-hover').forEach(n=>n.classList.remove('vls-drop-hover'));
 if(candidate&&(candidate.kind==='panel'||canPlace(d.panel,[candidate.q,candidate.r]))){
  const target=candidate.kind==='panel'?`[data-panel="${candidate.panel}"]`:`[data-q="${candidate.q}"][data-r="${candidate.r}"]`;
  layoutSVG.querySelector(target)?.classList.add('vls-drop-hover');
 }
});
layoutSVG.addEventListener('pointerup',e=>{
 if(dragGrid?.id===e.pointerId){endGridPan(e,false);return;}
 if(!dragTile||dragTile.id!==e.pointerId)return;
 const d=dragTile;dragTile=null;
 try{layoutSVG.releasePointerCapture(e.pointerId)}catch{}
 const c=d.candidate;
 if(d.moved&&c&&cellKey([c.q,c.r])!==cellKey(layout[d.panel]))movePanel(d.panel,[c.q,c.r]);
 else hero();
});
layoutSVG.addEventListener('pointercancel',e=>{
 if(dragGrid?.id===e.pointerId)endGridPan(e,true);
 if(dragTile?.id===e.pointerId){dragTile=null;hero();}
});
layoutSVG.addEventListener('keydown',e=>{
 if(!arranging||!['Enter',' '].includes(e.key))return;
 const el=e.target.closest('[data-panel],[data-q]');if(!el)return;
 e.preventDefault();
 if(el.hasAttribute('data-panel')){selectedPanel=Number(el.dataset.panel);hero();}
 else if(el.dataset.allowed==='1')movePanel(selectedPanel,[Number(el.dataset.q),Number(el.dataset.r)]);
});
function updateArrangeUI(){const ids=['vlsRotateLeft','vlsRotateRight','vlsTurnHex','vlsResetLayout','vlsResetGrid'];
 ids.forEach(id=>$(id).classList.toggle('hide',!arranging));
 $('vlsLayoutHelp').classList.toggle('hide',!arranging);
 $('vlsArrange').classList.toggle('vls-layout-active',arranging);
 $('vlsArrange').textContent=arranging?'✓ Done arranging':'✥ Rearrange panels';
 $('vlsTurnHex').textContent=orientation===0?'⬡ Turn panels flat-top':'⬡ Turn panels point-up';
}
$('vlsArrange').onclick=()=>{arranging=!arranging;dragTile=null;dragGrid=null;updateArrangeUI();layoutMessage(arranging?'Select a panel, then drag it. Pan the grid by dragging blank cells.':'');hero();};
function rotateLayout(sign){const proposed=layout.map(([q,r])=>sign>0?[-r,q+r]:[q+r,-q]);
 if(!connectedLayout(proposed)||proposed.some(p=>p.some(v=>Math.abs(v)>12))){layoutMessage('Layout rotation exceeds the grid bounds.');return;}
 layout=proposed;hero();saveLayout();}
$('vlsRotateLeft').onclick=()=>rotateLayout(-1);
$('vlsRotateRight').onclick=()=>rotateLayout(1);
$('vlsTurnHex').onclick=()=>{orientation=orientation===0?30:0;updateArrangeUI();hero();saveLayout();};
$('vlsResetLayout').onclick=()=>{if(!confirm('Reset the seven panels to your original saved v8 arrangement?'))return;
 layout=originalLayout.map(p=>[...p]);hero();saveLayout();};
$('vlsResetGrid').onclick=()=>{gridOffset={...defaultGridOffset};hero();saveLayout();};
async function loadLayout(){try{const current=await api('/api/layout');
 if(!consumeLayout(current))throw Error('Invalid saved seven-panel layout');
 hero();
 }catch(e){layoutMessage('Could not load layout: '+e.message+'; original arrangement shown. Do not rearrange until connected.');}}
function organicWave(panel,seconds,minimum,t,maximum=100,absoluteMinimum=null) {
 const offsets=[-1,0,1,0,-1,1,0], phases=[.07,.39,.73,.15,.57,.87,.27];
 const minimums=[-9,9,-4,5,-12,3,-6], maximums=[99,94,100,92,97,100,95];
 seconds=Math.max(2,Math.min(16,seconds));
 const duration=seconds<=5?24:48;
 const base=Math.floor((duration+Math.floor(seconds/2))/seconds);
 const cycles=Math.max(1,Math.min(24,base+offsets[panel]));
 const low=Math.max(20,Math.min(80,minimum+minimums[panel]));
 const w=.5-.5*Math.cos(Math.PI*2*(cycles*t/duration+phases[panel]));
 return absoluteMinimum!==null?(absoluteMinimum+(maximum-absoluteMinimum)*w)/100:(low+(maximums[panel]-low)*w)/100;
}
function updateOrganicStyle(album){
 let style=document.getElementById('organicStyle');
 if(!style){style=document.createElement('style');style.id='organicStyle';document.head.appendChild(style)}
 if(!album || (album.mode!=='pulse' && album.mode!=='rhythm')){style.textContent='';return}
 const seconds=Number(album.pulsePeriod||8),minimum=Number(album.pulseMinPercent||55);
 const levels=albumLevels(album);
 const duration=seconds<=5?24:48;
 const chunks=[];
 for(let i=0;i<7;i++){
  let keys=[];
  for(let k=0;k<=48;k++){
   keys.push((k*100/48).toFixed(4)+'%{filter:brightness('+organicWave(i,seconds,minimum,k*duration/48,levels.nanoMax[i],levels.nanoMin[i]).toFixed(4)+')}');
  }
  chunks.push('@keyframes vlsOrg'+i+'{'+keys.join('')+'}');
  chunks.push('#hexSvg polygon.vls-org-'+i+',#vlsHomeHexSvg polygon.vls-org-'+i+'{animation:vlsOrg'+i+' '+duration+'s linear infinite}');
 }
 style.textContent=chunks.join('\n');
}
function liveEditorAlbum(){
 const saved=recordAt(selected);
 const slot=Number(state?.activeAlternateSlot);
 if(saved&&(slot===0||slot===1)&&saved.alternatives?.[slot]?.enabled){
  const alt=saved.alternatives[slot];
  return {saved,shown:{...saved,colors:alt.nanoleaf,hueColors:alt.kitchen,bedroomColors:alt.bedroom,nanoMax:alt.nanoMax,nanoMin:alt.nanoMin},modified:false};
 }
 if(!saved||editing!==selected)return {saved,shown:saved,modified:false};
 const fields=editorColors();
 const cols=fields.length===7&&fields.every(validHex)?fields:saved.colors;
 const shown={...saved,colors:cols,mode:$('mode').value,pulsePeriod:Number($('pulsePeriod').value)||8,pulseMinPercent:Number($('pulseMinPercent').value)||55,nanoMax:editorLevels().nanoMax,nanoMin:editorLevels().nanoMin};
 const modified=shown.mode!==(saved.mode==='rhythm'?'pulse':saved.mode)
   ||shown.pulsePeriod!==(Number(saved.pulsePeriod)||8)
   ||shown.pulseMinPercent!==(Number(saved.pulseMinPercent)||55)
   ||shown.colors.some((c,i)=>c.toLowerCase()!==saved.colors[i].toLowerCase())
   ||shown.nanoMax.some((x,i)=>x!==albumLevels(saved).nanoMax[i])||shown.nanoMin.some((x,i)=>x!==albumLevels(saved).nanoMin[i]);
 return {saved,shown,modified};
}

// v0.7.8 everyday presentation. This is read-only visualization of the EXISTING seven-panel layout;
// both Hue switches delegate to the unchanged v0.7.7 controls and their API handlers.
// Guide labels describe the CURRENT v0.8.6 SINGLE-TOUCH actions (not the older double-tap actions).
// The order is by logical tile number, independent of wall-layout positions.
const vlsSingleGestureLabels=[
 ['Standby','colours'],['Active','off'],['Nano','off'],['All','off'],
 ['Restore','album'],['Bedroom','toggle'],['Kitchen','toggle']
];
const vlsLongGestureLabels=[
 ['Candle','light'],['—'],['—'],['—'],['Colour','carousel'],['Alt','scheme 1'],['Alt','scheme 7']
];
let vlsGestureGuideVisible=false;
$('vlsGestureGuideToggle').onclick=()=>{
 vlsGestureGuideVisible=!vlsGestureGuideVisible;
 const btn=$('vlsGestureGuideToggle');
 btn.textContent=vlsGestureGuideVisible?'Hide gesture controls':'Show gesture controls';
 btn.setAttribute('aria-pressed',String(vlsGestureGuideVisible));
 vlsDrawHome();
};
function vlsDrawHome(){
 const art=recordAt(selected);
 const live=!art && !state.spotifyStandby && vlsSpotifyNow.title?vlsSpotifyNow:null;
 const spotifyPalette=live?vlsSpotifyPaletteSource():null;
 const altSlot=Number(state?.activeAlternateSlot);
 const activeAlt=art&&(altSlot===0||altSlot===1)&&art.alternatives?.[altSlot]?.enabled?art.alternatives[altSlot]:null;
 const cols=state.creativeMode==='candlelight'?candleSettings.nanoleaf:(activeAlt?.nanoleaf||art?.colors||spotifyPalette?.colors||standbyColors);
 const maxima=state.creativeMode==='candlelight'?(candleSettings.nanoleafBrightness||Array(7).fill(100)):
   (activeAlt?.nanoMax||(art?albumLevels(art).nanoMax:(spotifyPalette?(live.matchedVinylIndex>=0?albumLevels(spotifyPalette).nanoMax:Array(7).fill(Number(live.pulseMaximum)||85)):(standbySettings.nanoleafBrightness||Array(7).fill(100)))));
 const img=$('vlsHomeCover'),frame=$('vlsHomeCoverFrame');
 const cover=art?poster(art.index):(live?.artworkUrl||'');
 if(img.getAttribute('src')!==cover){if(cover)img.src=cover;else img.removeAttribute('src');}
 frame.classList.toggle('vls-no-album',!cover);
 say('vlsHomeAlbumTitle',art?art.title:(live?live.title:'Standby'));
 say('vlsHomeAlbumArtist',art?art.artist:(live?live.artist:'No vinyl selected'));
 say('vlsHomeAlbumLine',live?live.album:'');$('vlsHomeAlbumLine').hidden=!live;
 if(live && spotifyPalette && state.creativeMode==='normal'){
  updateOrganicStyle(live.matchedVinylIndex>=0?spotifyPalette:{mode:'pulse',pulsePeriod:live.pulseSeconds||8,pulseMinPercent:live.pulseMinimum||55,
   nanoMax:Array(7).fill(Number(live.pulseMaximum)||85),nanoMin:Array(7).fill(Number(live.pulseMinimum)||55)});
 }
 const svg=$('vlsHomeHexSvg'),W=540,H=390;
 svg.replaceChildren();
 const raw=layout.map(p=>hexXY(...p));
 const minX=Math.min(...raw.map(p=>p.x-R)),maxX=Math.max(...raw.map(p=>p.x+R));
 const minY=Math.min(...raw.map(p=>p.y-R)),maxY=Math.max(...raw.map(p=>p.y+R));
 const scale=Math.min((W-20)/Math.max(1,maxX-minX),(H-24)/Math.max(1,maxY-minY),1.55);
 const X=x=>(W/2+(x-(minX+maxX)/2)*scale),Y=y=>(H/2+(y-(minY+maxY)/2)*scale);
 const pulse=state.creativeMode==='candlelight'||(state.creativeMode!=='carousel'&&((!!art&&(art.mode==='pulse'||art.mode==='rhythm'))||!!spotifyPalette&&(live.matchedVinylIndex<0||spotifyPalette.mode==='pulse'||spotifyPalette.mode==='rhythm')));
 raw.forEach((p,i)=>svg.append(node('polygon',{
   points:pts(X(p.x),Y(p.y),R*scale*.975),fill:cols[i]||idle,
   stroke:'#f5ecfc','stroke-width':2.5,
   class:pulse?'vls-org-'+i:'',style:pulse?'':'filter:brightness('+(maxima[i]/100)+')'
 })));
 // Read-only SVG annotations, drawn AFTER the coloured panels. Panel layout and lighting stay unchanged.
 if(vlsGestureGuideVisible){
  raw.forEach((p,i)=>{
   const cx=X(p.x),cy=Y(p.y);
   const number=node('text',{x:cx,y:cy-22,class:'vls-home-gesture-number','aria-hidden':'true'});
   number.textContent=String(i+1);svg.append(number);
   svg.append(node('line',{x1:cx,y1:cy-12,x2:cx,y2:cy+40,class:'vls-home-gesture-divider','aria-hidden':'true'}));
   const writeHalf=(lines,offset,kind)=>{
    const hx=cx+offset;
    const header=node('text',{x:hx,y:cy-2,class:'vls-home-gesture-tap-label','aria-hidden':'true'});
    header.textContent=kind;svg.append(header);
    const label=node('text',{x:hx,y:cy+13,class:'vls-home-gesture-caption','aria-hidden':'true'});
    lines.forEach((line,j)=>{const span=node('tspan',{x:hx,dy:j===0?0:11});span.textContent=line;label.append(span)});
    svg.append(label);
   };
   writeHalf(vlsSingleGestureLabels[i],-24,'SINGLE');
   writeHalf(vlsLongGestureLabels[i],24,'HOLD');
  });
 }
 svg.setAttribute('aria-label',vlsGestureGuideVisible?'Seven Nanoleaf panels with tile numbers and gesture actions':'Seven active Nanoleaf panels with saved album colours');
}
// v0.7.8.1: Browser-local recently selected albums. Existing /api/albums and /api/status
// continue to provide the actual album library and active selection; no firmware/API changes.
const VLS_RECENT_STORAGE_KEY='vls-recent-albums-v1';
const VLS_RECENT_MAX=8;
let vlsRecentIds=[];
let vlsLastObservedSelection=null;
try{
 const saved=JSON.parse(localStorage.getItem(VLS_RECENT_STORAGE_KEY)||'[]');
 if(Array.isArray(saved))vlsRecentIds=saved.filter(v=>typeof v==='string').slice(0,VLS_RECENT_MAX);
}catch(e){}
function vlsDrawRecentlyPlayed(){
 const container=$('vlsRecentAlbumGrid');
 container.replaceChildren();
 const seen=new Set();
 const recent=vlsRecentIds.map(id=>albums.find(a=>a.id===id)).filter(a=>{
  if(!a||seen.has(a.id))return false;
  seen.add(a.id);return true;
 });
 if(!recent.length){
  const empty=document.createElement('div');empty.className='vls-recent-empty';
  empty.textContent='Select an album to start your recently played list.';
  container.append(empty);return;
 }
 for(const a of recent){
  const button=document.createElement('button');
  button.type='button';button.className='album-card'+(selected===a.index?' selected':'');
  const coverImage=vlsAlbumCoverWithTags(a);vlsLabelAlbumCard(button,a);
  const title=document.createElement('strong');title.textContent=a.title;
  const artist=document.createElement('span');artist.textContent=a.artist;
  button.append(coverImage,title,artist);
  button.onclick=()=>choose(a.index);
  container.append(button);
 }
}
function vlsRememberRecentlyPlayed(index){
 const a=recordAt(index);
 if(!a)return;
 vlsRecentIds=[a.id,...vlsRecentIds.filter(id=>id!==a.id)].slice(0,VLS_RECENT_MAX);
 try{localStorage.setItem(VLS_RECENT_STORAGE_KEY,JSON.stringify(vlsRecentIds))}catch(e){}
 vlsDrawRecentlyPlayed();
}
function vlsDrawHomeLibrary(){
 const target=$('vlsHomeAlbumGrid'),query=$('vlsHomeSearch').value.toLowerCase().trim();
 target.replaceChildren();let n=0;
 [...albums].sort((a,b)=>a.artist.localeCompare(b.artist)||a.title.localeCompare(b.title)).forEach(a=>{
  if(!(a.artist+' '+a.title).toLowerCase().includes(query))return;
  n++;const b=document.createElement('button');b.className='album-card'+(selected===a.index?' selected':'');
  const im=vlsAlbumCoverWithTags(a);vlsLabelAlbumCard(b,a);
  const name=document.createElement('strong');name.textContent=a.title;
  const artist=document.createElement('span');artist.textContent=a.artist;
  b.append(im,name,artist);b.onclick=()=>choose(a.index);target.append(b);
 });
 say('vlsHomeCount',`(${n} / ${albums.length})`);
 vlsDrawRecentlyPlayed();
}
function vlsSyncHomeHue(){
 const kitchen=$('vlsHomeKitchenToggle'),bedroom=$('vlsHomeBedroomToggle');
 kitchen.checked=!!state.hueEnabled;bedroom.checked=!!state.bedroomEnabled;
 kitchen.setAttribute('aria-checked',String(kitchen.checked));
 bedroom.setAttribute('aria-checked',String(bedroom.checked));
 const live=!recordAt(selected)&&!state.spotifyStandby&&vlsSpotifyNow.title?vlsSpotifyNow:null;
 say('vlsHomeKitchenText',kitchen.checked?(live?'On · Spotify lighting':'On · Album lighting'):'Off · Saved standby');
 say('vlsHomeBedroomText',bedroom.checked?(live?'On · Spotify lighting':'On · Album lighting'):'Off · Saved standby');
 // Read only the album's SAVED palettes. When a room is OFF it is instructed
 // to display steady beige; when ON, display the assigned colour family.
 // An Organic Pulse swatch is animated as a visual approximation of brightness
 // variation, not a live measurement of the physical Hue bulb.
 const album=recordAt(selected);
  const spotifyPalette=live?vlsSpotifyPaletteSource():null;
  const k=hueDefaults(album||spotifyPalette),b=bedroomDefaults(album||spotifyPalette);
  if(live&&spotifyPalette&&live.matchedVinylIndex<0){
    const maximum=Number(live.pulseMaximum)||85,minimum=Number(live.pulseMinimum)||55,period=Number(live.pulseSeconds)||8;
    k.hueModes=['pulse','pulse'];b.bedroomModes=['pulse','pulse','pulse'];
    k.hueMax=[maximum,maximum];b.bedroomMax=[maximum,maximum,maximum];
    k.hueMin=[Math.round(minimum*maximum/100),Math.round(minimum*maximum/100)];
    b.bedroomMin=Array(3).fill(Math.round(minimum*maximum/100));
    k.huePulsePeriods=[period,period];b.bedroomPulsePeriods=[period,period,period];
  }
  if(live&&spotifyPalette){
    const maximum=Number(live.pulseMaximum)||85,minimum=Number(live.pulseMinimum)||55,period=Number(live.pulseSeconds)||8;
    if(vlsSpotifyHueModes.kitchen!=='auto'){
      k.hueModes=Array(2).fill(vlsSpotifyHueModes.kitchen);
      k.hueMax=Array(2).fill(maximum);k.hueMin=Array(2).fill(Math.round(minimum*maximum/100));
      k.huePulsePeriods=Array(2).fill(period);k.huePulseMins=Array(2).fill(minimum);
    }
    if(vlsSpotifyHueModes.bedroom!=='auto'){
      b.bedroomModes=Array(3).fill(vlsSpotifyHueModes.bedroom);
      b.bedroomMax=Array(3).fill(maximum);b.bedroomMin=Array(3).fill(Math.round(minimum*maximum/100));
      b.bedroomPulsePeriods=Array(3).fill(period);b.bedroomPulseMins=Array(3).fill(minimum);
    }
  }
  const altSlot=Number(state?.activeAlternateSlot);
  if(album && (altSlot===0||altSlot===1) && album.alternatives?.[altSlot]?.enabled){
    k.hueColors=[...album.alternatives[altSlot].kitchen];
    b.bedroomColors=[...album.alternatives[altSlot].bedroom];
    k.hueMax=[...album.alternatives[altSlot].kitchenMax];k.hueMin=[...album.alternatives[altSlot].kitchenMin];
    b.bedroomMax=[...album.alternatives[altSlot].bedroomMax];b.bedroomMin=[...album.alternatives[altSlot].bedroomMin];
  }
  if(state.creativeMode==='candlelight'){
    k.hueColors=[...candleSettings.kitchen];b.bedroomColors=[...candleSettings.bedroom];
    k.hueModes=['pulse','pulse'];b.bedroomModes=['pulse','pulse','pulse'];
    k.huePulsePeriods=[16,16];b.bedroomPulsePeriods=[16,16,16];
    k.huePulseMins=[68,68];b.bedroomPulseMins=[68,68,68];
  }
 const show=(prefix,count,enabled,configured,colours,modes,periods,mins,maxima,absoluteMin)=>{
  for(let i=0;i<count;i++){
   const swatch=$(prefix+i),mapped=!!configured || (demo && prefix==='vlsHomeKitchenColour');
   const standbyForRoom=prefix==='vlsHomeKitchenColour'?standbySettings.kitchen:standbySettings.bedroom;
   const col=enabled && (album||spotifyPalette||state.creativeMode==='candlelight') ? colours[i] : standbyForRoom[i];
   swatch.classList.toggle('vls-not-mapped',!mapped);
   swatch.classList.remove('vls-light-pulse');
   swatch.style.backgroundColor=mapped && validHex(col)?col:'';
   if(!mapped){swatch.style.removeProperty('background-color');swatch.title='Light not configured';continue;}
   const pulse=!!(enabled && (album||spotifyPalette) && modes[i]==='pulse');
   const high=Number(maxima?.[i])||75,low=Number(absoluteMin?.[i])||Math.round(high*(Number(mins[i])||55)/100);
   swatch.style.filter='brightness('+((enabled?(high):(prefix==='vlsHomeKitchenColour'?standbySettings.kitchenBrightness?.[i]:standbySettings.bedroomBrightness?.[i])||75)/100)+')';
   swatch.style.setProperty('--hue-min',String(low/high));
   swatch.style.setProperty('--home-pulse-period',(Number(periods[i])||8)+'s');
   swatch.style.setProperty('--home-pulse-delay',(-1.1*i)+'s');
   swatch.title=pulse?'Current palette '+col+' · Organic Pulse brightness varies':(enabled && (album||spotifyPalette)?'Current palette '+col:'Saved standby colour '+col);
   swatch.classList.toggle('vls-light-pulse',pulse);
  }
 };
 show('vlsHomeKitchenColour',2,kitchen.checked,!!state.hueConfigured,k.hueColors,k.hueModes,k.huePulsePeriods,k.huePulseMins,k.hueMax,k.hueMin);
 show('vlsHomeBedroomColour',3,bedroom.checked,!!state.bedroomConfigured,b.bedroomColors,b.bedroomModes,b.bedroomPulsePeriods,b.bedroomPulseMins,b.bedroomMax,b.bedroomMin);
}
async function vlsHomeSwitch(homeId,originalId,want){
 const home=$(homeId),original=$(originalId);home.disabled=true;
 say('vlsHomeHueMessage','Updating Philips Hue…');
 try{
  original.checked=want;
  await original.onchange(); // Delegate to existing real v0.7.7 API behaviour, including errors and persistence.
  const feedback=$(originalId==='hueToggle'?'hueFeedback':'bedroomFeedback').textContent;
  await refreshStatus();
  say('vlsHomeHueMessage',feedback);
 }catch(e){say('vlsHomeHueMessage','Unable to update Hue: '+e.message);vlsSyncHomeHue();}
 finally{home.disabled=false;}
}
$('vlsHomeKitchenToggle').onchange=()=>vlsHomeSwitch('vlsHomeKitchenToggle','hueToggle',$('vlsHomeKitchenToggle').checked);
$('vlsHomeBedroomToggle').onchange=()=>vlsHomeSwitch('vlsHomeBedroomToggle','bedroomHueToggle',$('vlsHomeBedroomToggle').checked);
$('nfcUseLastTag').onclick=async()=>{
 try{
  const status=await api('/api/status');
  if(!status.nfcEnabled)throw Error('PN532 not detected; check reader and SPI wiring.');
  if(!status.nfcPresent||!status.nfcLastUid)throw Error('Hold an NFC tag on the reader, then try again.');
  addDraftTag(status.nfcLastUid);
 }catch(e){say('nfcTagMessage',e.message)}
};
$('vlsHomeSearch').oninput=vlsDrawHomeLibrary;
function vlsShowInterface(config){
 $('vlsEverydayView').classList.toggle('hide',config);
 $('vlsConfigureView').classList.toggle('hide',!config);
 if(!config){vlsDrawHome();vlsDrawHomeLibrary();vlsSyncHomeHue();}
 window.scrollTo(0,0);
}
$('vlsConfigureBtn').onclick=()=>vlsShowInterface(true);
$('vlsEverydayBtn').onclick=()=>vlsShowInterface(false);

function hero(){
 const {saved,shown,modified}=liveEditorAlbum(),a=shown;
 selectedColors=a?.colors||standbyColors;
 say('heroTitle',saved?saved.title:'Standby');
 say('heroArtist',saved?saved.artist:'No vinyl selected');
 const altSlot=Number(state?.activeAlternateSlot);
 const altSuffix=saved&&(altSlot===0||altSlot===1)&&saved.alternatives?.[altSlot]?.enabled?' · Alternative scheme '+(altSlot===0?'1 (tile 6)':'7 (tile 7)'):'';
 const suffix=(modified?' · Live preview (not saved)':'')+altSuffix;
 say('heroMode',a?((a.mode==='pulse'||a.mode==='rhythm')?`Organic Pulse · ~${a.pulsePeriod||8}s; each panel varies independently${suffix}`:`Seven static colours${suffix}`):'Beige standby');
 $('heroCover').src=saved?poster(saved.index):'';
 $('heroCover').style.visibility=saved?'visible':'hidden';
 draw(selectedColors,a);
 vlsDrawHome();
}
function library(){const grid=$('albumGrid'),s=$('search').value.toLowerCase().trim();grid.replaceChildren();let n=0;[...albums].sort((a,b)=>a.artist.localeCompare(b.artist)||a.title.localeCompare(b.title)).forEach(a=>{if(!(a.artist+' '+a.title).toLowerCase().includes(s))return;n++;const b=document.createElement('button');b.className='album-card'+(selected===a.index?' selected':'');const im=vlsAlbumCoverWithTags(a);vlsLabelAlbumCard(b,a);const name=document.createElement('strong');name.textContent=a.title;const art=document.createElement('span');art.textContent=a.artist;b.append(im,name,art);b.onclick=()=>choose(a.index);grid.append(b);});say('count',`(${n} / ${albums.length})`);vlsDrawHomeLibrary();}
function validHex(v){return /^#[0-9a-fA-F]{6}$/.test(v);}
// Dedicated accordion in Configure. Drafts do not affect any light until Save,
// and the saved values take effect on the next ordinary standby command.
const standbyGroups=[
 {key:'nanoleaf',names:Array.from({length:7},(_,i)=>'Nanoleaf panel '+(i+1))},
 {key:'kitchen',names:['Countertop lightstrip','Kitchen floor lamp']},
 {key:'bedroom',names:['Left desk lamp','Right desk lamp','Bedroom floor lamp']}
];
// Both mood editors use the same stored JSON structure and preserve v1 HEX values.
const moodKinds=['standby','candle'];
const moodNames={standby:'standby',candle:'Candlelight'};
function moodDefaults(kind){
 const result=JSON.parse(JSON.stringify(kind==='standby'?{
  nanoleaf:Array(7).fill(idle),kitchen:Array(2).fill(idle),bedroom:Array(3).fill(idle)
 }:candleWarmDefaults));
 for(const g of standbyGroups){
  result[g.key+'Brightness']=Array(g.names.length).fill(g.key==='nanoleaf'?100:(kind==='candle'?64:75));
  result[g.key+'Modes']=Array(g.names.length).fill(kind==='candle'?'pulse':'static');
  result[g.key+'Periods']=Array(g.names.length).fill(g.key==='nanoleaf'?16:8);
  result[g.key+'Mins']=Array(g.names.length).fill(kind==='candle'?68:70);
 }
 return result;
}
function mergeMoodSettings(kind,data){
 const out=moodDefaults(kind);
 for(const g of standbyGroups){
  for(const suffix of ['', 'Brightness','Modes','Periods','Mins']){
   const k=g.key+suffix;
   if(Array.isArray(data[k])&&data[k].length===g.names.length)out[k]=[...data[k]];
  }
 }
 return out;
}
standbySettings=moodDefaults('standby');
candleSettings=moodDefaults('candle');
function moodControl(kind,key,i,suffix){return $(kind+'_'+suffix+'_'+key+'_'+i);}
function moodDraft(kind){
 const out={};
 for(const g of standbyGroups){
  const key=g.key;
  out[key]=g.names.map((_,i)=>moodControl(kind,key,i,'Hex').value.trim());
  out[key+'Brightness']=g.names.map((_,i)=>Number(moodControl(kind,key,i,'Brightness').value));
  out[key+'Modes']=g.names.map((_,i)=>moodControl(kind,key,i,'Mode').value);
  out[key+'Periods']=g.names.map((_,i)=>Number(moodControl(kind,key,i,'Period').value));
  out[key+'Mins']=g.names.map((_,i)=>Number(moodControl(kind,key,i,'Min').value));
 }
 return out;
}
function renderMoodControls(kind){
 const settings=kind==='standby'?standbySettings:candleSettings;
 const prefix=kind==='standby'?'standby':'candle';
 for(const g of standbyGroups){
  const holder=$(prefix+'Group_'+g.key);holder.replaceChildren();
  g.names.forEach((name,i)=>{
   const key=g.key;
   const field=document.createElement('div');field.className='vls-standby-field';
   const heading=document.createElement('strong');heading.textContent=name;field.append(heading);
   const colorRow=document.createElement('div');colorRow.className='vls-standby-inputs';
   const pick=document.createElement('input');pick.type='color';pick.id=prefix+'Pick_'+key+'_'+i;
   pick.setAttribute('aria-label',name+' colour');
   const hex=document.createElement('input');hex.type='text';hex.id=prefix+'_Hex_'+key+'_'+i;
   hex.maxLength=7;hex.setAttribute('aria-label',name+' HEX colour');
   const color=settings[key][i];pick.value=validHex(color)?color:idle;hex.value=pick.value;
   pick.oninput=()=>{hex.value=pick.value};
   hex.oninput=()=>{if(validHex(hex.value))pick.value=hex.value};
   colorRow.append(pick,hex);field.append(colorRow);
   const sliderLabel=document.createElement('label');sliderLabel.className='vls-mood-setting';
   const header=document.createElement('span');header.innerHTML='<span>Brightness</span>';
   const output=document.createElement('output');output.textContent=settings[key+'Brightness'][i]+'%';header.append(output);
   const slider=document.createElement('input');slider.type='range';slider.min='1';slider.max='100';slider.step='1';
   slider.value=settings[key+'Brightness'][i];slider.id=prefix+'_Brightness_'+key+'_'+i;slider.className='vls-mood-slider';
   slider.oninput=()=>{output.textContent=slider.value+'%'};
   sliderLabel.append(header,slider);field.append(sliderLabel);
   const modeLabel=document.createElement('label');modeLabel.className='vls-mood-setting';
   const modeText=document.createElement('span');modeText.textContent='Lighting mode';
   const mode=document.createElement('select');mode.id=prefix+'_Mode_'+key+'_'+i;
   for(const [v,label] of [['static','Static'],['pulse','Organic Pulse']]){
    const opt=document.createElement('option');opt.value=v;opt.textContent=label;mode.append(opt);
   }
   mode.value=settings[key+'Modes'][i];modeLabel.append(modeText,mode);field.append(modeLabel);
   const params=document.createElement('div');params.className='vls-mood-pulse-params';
   const periodLabel=document.createElement('label');periodLabel.className='vls-mood-setting';
   const periodText=document.createElement('span');periodText.textContent='Pulse cycle';
   const period=document.createElement('select');period.id=prefix+'_Period_'+key+'_'+i;
   for(const n of [2,3,4,5,6,8,12,16]){
     const opt=document.createElement('option');opt.value=String(n);opt.textContent=n+' seconds';period.append(opt);
   }
   period.value=String(settings[key+'Periods'][i]);periodLabel.append(periodText,period);params.append(periodLabel);
   const depthLabel=document.createElement('label');depthLabel.className='vls-mood-setting';
   const depthText=document.createElement('span');depthText.innerHTML='<span>Minimum brightness</span>';
   const depthVal=document.createElement('output');depthVal.textContent=settings[key+'Mins'][i]+'%';depthText.append(depthVal);
   const depth=document.createElement('input');depth.type='range';depth.min='20';depth.max='100';depth.step='1';
   depth.className='vls-mood-slider';depth.id=prefix+'_Min_'+key+'_'+i;depth.value=settings[key+'Mins'][i];
   depth.oninput=()=>{depthVal.textContent=depth.value+'%'};
   depthLabel.append(depthText,depth);params.append(depthLabel);field.append(params);
   const syncMode=()=>params.classList.toggle('hide',mode.value!=='pulse');
   mode.onchange=syncMode;syncMode();holder.append(field);
  });
 }
}
function renderStandbyControls(){renderMoodControls('standby')}
function renderCandleControls(){renderMoodControls('candle')}
async function loadStandbySettings(){
 try{
  const data=await api('/api/standby');standbySettings=mergeMoodSettings('standby',data);
  standbyColors=[...standbySettings.nanoleaf];renderStandbyControls();
  say('standbySaveMessage','Saved standby settings loaded.');
  if(selected<0){hero();library();}else vlsSyncHomeHue();
 }catch(e){renderStandbyControls();say('standbySaveMessage','Standby unavailable: '+e.message);}
}
$('standbySaveBtn').onclick=async()=>{
 const draft=moodDraft('standby');
 if(!standbyGroups.every(g=>draft[g.key].every(validHex))){say('standbySaveMessage','Use valid HEX colours.');return;}
 const button=$('standbySaveBtn');button.disabled=true;
 try{
  const saved=await api('/api/standby',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(draft)});
  standbySettings=mergeMoodSettings('standby',saved);standbyColors=[...standbySettings.nanoleaf];
  renderStandbyControls();hero();library();vlsSyncHomeHue();
  say('standbySaveMessage','Saved. Settings apply next time standby starts.');
 }catch(e){say('standbySaveMessage','Save failed: '+e.message)}finally{button.disabled=false}
};
$('standbyResetBtn').onclick=()=>{
 if(!confirm('Restore the original standby defaults in the editor? Click Save to persist.'))return;
 standbySettings=moodDefaults('standby');renderStandbyControls();
 say('standbySaveMessage','Standby defaults selected. Click Save to persist.');
};
async function loadCandleSettings(){
 try{
  const data=await api('/api/candlelight');candleSettings=mergeMoodSettings('candle',data);
  renderCandleControls();say('candleSaveMessage','Candlelight settings loaded.');
 }catch(e){renderCandleControls();say('candleSaveMessage','Using warm defaults: '+e.message);}
}
$('candleSaveBtn').onclick=async()=>{
 const draft=moodDraft('candle');
 if(!standbyGroups.every(g=>draft[g.key].every(validHex))){say('candleSaveMessage','Use valid HEX colours.');return;}
 const button=$('candleSaveBtn');button.disabled=true;
 try{
  const saved=await api('/api/candlelight',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(draft)});
  candleSettings=mergeMoodSettings('candle',saved);renderCandleControls();
  say('candleSaveMessage','Saved. Applies next time Candlelight starts.');
 }catch(e){say('candleSaveMessage','Save failed: '+e.message)}finally{button.disabled=false}
};
$('candleResetBtn').onclick=()=>{
 candleSettings=moodDefaults('candle');renderCandleControls();
 say('candleSaveMessage','Warm defaults selected. Click Save to persist.');
};
function syncCreativeButtons(){
 const mode=state.creativeMode||'normal';
 for(const [id,active,normal] of [['vlsCandleBtn','candlelight','Candlelight'],['vlsCarouselBtn','carousel','Palette Carousel']]){
 const b=$(id),isOn=mode===active;b.classList.toggle('is-active',isOn);
 b.setAttribute('aria-pressed',String(isOn));b.textContent=isOn?'Disable '+normal:normal;
 }
}
async function toggleCreative(mode){
 const buttons=[$('vlsCandleBtn'),$('vlsCarouselBtn')];buttons.forEach(b=>b.disabled=true);
 try{await api('/api/creative',{method:'POST',body:new URLSearchParams({mode})});
  say('vlsHomeHueMessage','Applying '+(mode==='candlelight'?'Candlelight':'Palette Carousel')+'…');
  await refreshStatus();setTimeout(()=>refreshStatus(),1900);
 }catch(e){say('vlsHomeHueMessage','Could not update mode: '+e.message)}finally{buttons.forEach(b=>b.disabled=false)}
}
$('vlsCandleBtn').onclick=()=>toggleCreative('candlelight');
$('vlsCarouselBtn').onclick=()=>toggleCreative('carousel');

function setColorEditor(cols,levels){
 const current=levels||{nanoMax:Array(7).fill(100),nanoMin:Array(7).fill(55)};
 const g=$('colorEditors');g.replaceChildren();
 for(let i=0;i<7;i++){
  const d=document.createElement('div');d.className='vls-standby-field';
  const label=document.createElement('strong');label.textContent='Nanoleaf panel '+(i+1);d.append(label);
  const row=document.createElement('div');row.className='vls-standby-inputs';
  const picker=document.createElement('input');picker.type='color';picker.value=validHex(cols[i])?cols[i]:idle;
  const hex=document.createElement('input');hex.type='text';hex.maxLength=7;hex.value=cols[i]||picker.value;
  picker.oninput=()=>{hex.value=picker.value;previewColours();};
  hex.oninput=()=>{if(validHex(hex.value)){picker.value=hex.value;previewColours();}};
  row.append(picker,hex);d.append(row);
  const pair=brightnessPair(d,current.nanoMax[i],current.nanoMin[i],()=>previewColours());
  pair.max.id='nanoMax_'+i;pair.min.id='nanoMin_'+i;g.append(d);
 }
}
function editorColors(){return [...$('colorEditors').querySelectorAll('input[type=text]')].map(e=>e.value);}
function previewColours(){
 const cols=editorColors();
 if(cols.length!==7||!cols.every(validHex))return;
 if(editing===selected && selected>=0){hero();return;}
 const draft={mode:$('mode').value,pulsePeriod:Number($('pulsePeriod').value)||8,pulseMinPercent:Number($('pulseMinPercent').value)||55,...editorLevels()};
 draw(cols,draft);
 say('heroMode','Editor preview · changes not saved to ESP32');
}

// --- Vinyl side editor (v1.0b) ---
let vlsSideDraft=[],vlsSideCache=new Map(),vlsManualTrack=new Map();
const vlsTimeText=n=>`${Math.floor(Number(n)/60)}:${String(Number(n)%60).padStart(2,'0')}`;
const vlsReadTime=text=>{const m=/^(\d{1,2}):([0-5]\d)$/.exec(String(text).trim());return m?Number(m[1])*60+Number(m[2]):NaN;};
function vlsCleanSides(value){return (Array.isArray(value?.sides)?value.sides:[]).map(side=>({name:String(side.name||''),songs:(Array.isArray(side.songs)?side.songs:[]).map(t=>({title:String(t.title||''),durationSec:Number(t.durationSec)||0}))}));}
async function vlsLoadSides(i){
 const list=$('vlsSideEditorList');
 if(i<0){vlsSideDraft=[];vlsRenderSideEditor();return;}
 if(vlsSideCache.has(i)){vlsSideDraft=JSON.parse(JSON.stringify(vlsSideCache.get(i)));vlsRenderSideEditor();return;}
 try{const response=await api('/api/tracklist?index='+i);
  vlsSideCache.set(i,vlsCleanSides(response));
  if(editing===i){vlsSideDraft=JSON.parse(JSON.stringify(vlsSideCache.get(i)));vlsRenderSideEditor();}
 }catch(err){if(editing===i){list.textContent='Unable to load tracklist: '+err.message;}}
}
function vlsRenderSideEditor(){
 const el=$('vlsSideEditorList');el.replaceChildren();el.classList.toggle('vls-four-side-grid',vlsSideDraft.length>=4);
 if(!vlsSideDraft.length){const p=document.createElement('p');p.className='vls-sides-help';p.textContent='No vinyl sides entered yet. Choose “Add Side” to start.';el.append(p);}
 vlsSideDraft.forEach((side,si)=>{
  const wrap=document.createElement('div');wrap.className='vls-side-card';
  const top=document.createElement('div');
  const name=document.createElement('input');name.className='side-title';name.placeholder='Side A';name.maxLength=48;name.value=side.name;name.setAttribute('aria-label','Side heading');name.oninput=()=>side.name=name.value;
  const remove=document.createElement('button');remove.type='button';remove.className='small danger';remove.textContent='Remove Side';remove.onclick=()=>{vlsSideDraft.splice(si,1);vlsRenderSideEditor();};
  top.append(name,remove);wrap.append(top);
  side.songs.forEach((track,ti)=>{
    const row=document.createElement('div');row.className='vls-side-song';
    const title=document.createElement('input');title.placeholder='Song name';title.maxLength=140;title.value=track.title;title.setAttribute('aria-label','Track title');title.oninput=()=>track.title=title.value;
    const time=document.createElement('input');time.className='time-field';time.placeholder='m:ss';time.inputMode='numeric';time.value=track._rawDuration??(track.durationSec?vlsTimeText(track.durationSec):'');time.setAttribute('aria-label','Duration minutes colon seconds');time.oninput=()=>{track._rawDuration=time.value;track.durationSec=vlsReadTime(time.value);};
    const del=document.createElement('button');del.type='button';del.className='small secondary';del.textContent='×';del.title='Remove song';del.onclick=()=>{side.songs.splice(ti,1);vlsRenderSideEditor();};
    row.append(title,time,del);wrap.append(row);
  });
  const add=document.createElement('button');add.type='button';add.className='small secondary';add.textContent='+ Add Song';add.onclick=()=>{if(side.songs.length>=40){alert('Maximum 40 songs per side');return;}side.songs.push({title:'',durationSec:0,_rawDuration:''});vlsRenderSideEditor();};
  wrap.append(add);el.append(wrap);
 });
}
$('vlsAddSide').onclick=()=>{if(vlsSideDraft.length>=8){alert('Maximum 8 sides');return;}vlsSideDraft.push({name:'Side '+String.fromCharCode(65+vlsSideDraft.length),songs:[]});vlsRenderSideEditor();};
function vlsValidateSideDraft(){
 const sides=vlsSideDraft.map(s=>({name:s.name.trim(),songs:s.songs.map(t=>({title:t.title.trim(),durationSec:(t._rawDuration!==undefined?vlsReadTime(t._rawDuration):t.durationSec)}))}));
 for(const side of sides){if(!side.name||side.name.length>48)throw Error('Give each side a heading (1–48 characters).');
  for(const t of side.songs)if(!t.title||!Number.isInteger(t.durationSec)||t.durationSec<1||t.durationSec>5999)throw Error('Every song needs a title and a duration such as 3:42.');}
 return {sides};
}
// --- Full-page Now Playing (v1.0b) ---
let vlsSpotifyNow={},vlsQueueCache={queue:[],message:'Waiting for Spotify'},vlsNowIsOpen=false;
let vlsSpotifyHueModes={kitchen:'auto',bedroom:'auto'};
let vlsCurrentMode='vinyl';
function vlsAlbumForPlayer(){return albums.find(a=>a.index===selected&&!a.deleted)||null;}
function vlsDecideMode(){const wanted=$('vlsNowSource').value;
 if(wanted!=='auto')return wanted;
 return vlsAlbumForPlayer()?'vinyl':'spotify';
}
function vlsPlayerColourList(a){
 const nano=(Array.isArray(a?.colors)&&a.colors.length===7)?a.colors:Array(7).fill(idle);
 const kitchen=(Array.isArray(a?.hueColors)&&a.hueColors.length===2)?a.hueColors:[nano[3],nano[1]];
 const bedroom=(Array.isArray(a?.bedroomColors)&&a.bedroomColors.length===3)?a.bedroomColors:[nano[2],nano[4],nano[1]];
 return [...nano,...kitchen,...bedroom];
}
function vlsFindSpotifyAlbum(){if(!vlsSpotifyNow.album)return null;
 const norm=s=>String(s||'').toLowerCase().replace(/[^a-z0-9]/g,'');
 return albums.find(a=>norm(a.title)===norm(vlsSpotifyNow.album) && norm(vlsSpotifyNow.artist).includes(norm(a.artist)))||null;
}
function vlsSpotifyPaletteSource(){const s=vlsSpotifyNow;
 if(Number.isInteger(s.matchedVinylIndex)&&s.matchedVinylIndex>=0){const saved=recordAt(s.matchedVinylIndex);if(saved)return saved;}
 return Array.isArray(s.colors)&&s.colors.length===7?{colors:s.colors,hueColors:s.hueColors,bedroomColors:s.bedroomColors}:vlsFindSpotifyAlbum();
}
function vlsDrawColours(a){
 const colors=vlsPlayerColourList(a),bar=$('vlsNowColorBar');bar.replaceChildren();
 const names=['Nanoleaf 1','Nanoleaf 2','Nanoleaf 3','Nanoleaf 4','Nanoleaf 5','Nanoleaf 6','Nanoleaf 7','Kitchen countertop','Kitchen floor','Bedroom left desk','Bedroom right desk','Bedroom floor'];
 colors.forEach((c,i)=>{const chip=document.createElement('div');chip.style.backgroundColor=/^#[\da-f]{6}$/i.test(c)?c:idle;chip.title=names[i]+' · '+c.toUpperCase();chip.setAttribute('aria-label',chip.title);bar.append(chip);});

}
function vlsMakeTrack(title,meta,num,duration,selectedTrack=false,onPick=null){
 const b=document.createElement(onPick?'button':'div');b.className='vls-player-track'+(selectedTrack?' current':'')+(onPick?' clickable':'');
 if(onPick){b.type='button';b.onclick=onPick;}
 const n=document.createElement('span');n.className='vls-track-num';n.textContent=String(num);
 const info=document.createElement('span');info.className='vls-track-info';info.textContent=title||'Untitled';
 if(meta){const sub=document.createElement('small');sub.textContent=meta;info.append(sub);}
 const time=document.createElement('span');time.className='vls-track-duration';time.textContent=duration||'';
 b.append(n,info,time);return b;
}
function vlsRenderPlayer(){if(!vlsNowIsOpen)return;
 const mode=vlsDecideMode(),alb=vlsAlbumForPlayer(),queue=$('vlsNowQueue');queue.replaceChildren();queue.classList.remove('vls-four-side-grid');
 if(mode==='vinyl'){
   $('vlsNowSpotifyLink').classList.add('hide');
   $('vlsNowSourceLabel').textContent='VINYL RECORD';
   $('vlsNowQueueTitle').textContent='Record tracklist';
   if(alb){
     $('vlsNowCover').src=poster(alb.index);
     $('vlsNowCover').style.display='block';
     $('vlsNowAlbum').textContent=alb.title;
     $('vlsNowArtist').textContent=alb.artist;
     const sides=vlsSideCache.get(alb.index)||[];queue.classList.toggle('vls-four-side-grid',sides.length>=4);const flat=sides.flatMap((s,si)=>s.songs.map((t,ti)=>({si,ti,t})));
     const picked=vlsManualTrack.get(alb.index)||{si:0,ti:0};
     const active=flat.find(x=>x.si===picked.si&&x.ti===picked.ti);
     $('vlsNowSong').textContent=active?.t.title||alb.title;
     $('vlsNowQueueMeta').textContent=sides.length+' side'+(sides.length===1?'':'s');
     if(!sides.length){const message=document.createElement('p');message.className='vls-player-empty';message.textContent='No tracklist entered. Open Configure → Album editor → Vinyl sides & tracklist, then add your sides and songs.';queue.append(message);}
     sides.forEach((side,si)=>{const group=document.createElement('section');group.className='vls-player-side';const h=document.createElement('h3');h.textContent=side.name;group.append(h);
       side.songs.forEach((track,ti)=>group.append(vlsMakeTrack(track.title,'',ti+1,vlsTimeText(track.durationSec),picked.si===si&&picked.ti===ti,()=>{vlsManualTrack.set(alb.index,{si,ti});vlsRenderPlayer();})));
       queue.append(group);
     });
     vlsDrawColours(alb);
   }else{
     $('vlsNowCover').style.display='none';$('vlsNowSong').textContent='No vinyl selected';$('vlsNowArtist').textContent='';$('vlsNowAlbum').textContent='';$('vlsNowQueueMeta').textContent='';queue.innerHTML='<p class="vls-player-empty">Select a vinyl from the album library to view its tracklist.</p>';vlsDrawColours(null);
   }
 }else{
   const externalLink=$('vlsNowSpotifyLink');const href=vlsSpotifyNow.spotifyUrl||'';externalLink.href=/^https:\/\/open\.spotify\.com\//.test(href)?href:'https://open.spotify.com/';externalLink.classList.remove('hide');
   $('vlsNowSourceLabel').textContent='SPOTIFY · LIVE METADATA';$('vlsNowQueueTitle').textContent='Up next';
   const title=vlsSpotifyNow.title||'Nothing playing on Spotify';
   $('vlsNowSong').textContent=title;$('vlsNowArtist').textContent=vlsSpotifyNow.artist||'';$('vlsNowAlbum').textContent=vlsSpotifyNow.album||'';
   $('vlsNowQueueMeta').textContent=vlsQueueCache.queue?.length ? vlsQueueCache.queue.length+' queued':'';
   const img=vlsSpotifyNow.artworkUrl||'';
   if(/^https:\/\//.test(img) || (demo && /^data:image\//.test(img))){if($('vlsNowCover').src!==img)$('vlsNowCover').src=img;$('vlsNowCover').style.display='block'}else $('vlsNowCover').style.display='none';
   const q=Array.isArray(vlsQueueCache.queue)?vlsQueueCache.queue:[];
   if(q.length){q.forEach((t,i)=>queue.append(vlsMakeTrack(t.title,t.artist,i+1,t.durationMs?vlsTimeText(Math.floor(t.durationMs/1000)):'',false,null)));}
   else {const message=document.createElement('p');message.className='vls-player-empty';message.textContent=vlsQueueCache.message||'No upcoming tracks returned by Spotify.';queue.append(message);}
   const live=vlsSpotifyNow;
   vlsDrawColours(vlsSpotifyPaletteSource());
 }
}
async function vlsLoadQueue(){
 if(vlsQueueBusy)return;
 vlsQueueBusy=true;
 try{vlsQueueCache=await api('/api/spotify/queue');}catch(e){vlsQueueCache={queue:[],message:'Spotify queue unavailable: '+e.message};}
 finally{vlsQueueBusy=false;}
 vlsRenderPlayer();
}
let vlsQueueBusy=false;
if(!demo)setInterval(()=>{if(vlsNowIsOpen&&!document.hidden&&vlsDecideMode()==='spotify')vlsLoadQueue();},6500);
async function vlsOpenPlayer(){vlsNowIsOpen=true;const el=$('vlsNowPlayingView');el.classList.remove('hide');el.setAttribute('aria-hidden','false');document.body.style.overflow='hidden';
 // If a non-default source is selected, leave its choice in place.
 if($('vlsNowSource').value==='auto')$('vlsNowSource').value='auto';
 const a=vlsAlbumForPlayer();if(a&&!vlsSideCache.has(a.index)){
   try{vlsSideCache.set(a.index,vlsCleanSides(await api('/api/tracklist?index='+a.index)));}catch(e){}
 }
 vlsRenderPlayer();if(vlsDecideMode()==='spotify')await vlsLoadQueue();
}
function vlsClosePlayer(){vlsNowIsOpen=false;$('vlsNowPlayingView').classList.add('hide');$('vlsNowPlayingView').setAttribute('aria-hidden','true');document.body.style.overflow='';}
$('vlsNowOpen').onclick=vlsOpenPlayer;
$('vlsNowBack').onclick=vlsClosePlayer;
$('vlsNowSource').onchange=()=>{vlsRenderPlayer();if(vlsDecideMode()==='spotify')vlsLoadQueue();};
$('vlsNowFullscreen').onclick=()=>{const el=$('vlsNowPlayingView');if(document.fullscreenElement)document.exitFullscreen();else if(el.requestFullscreen)el.requestFullscreen();};
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&vlsNowIsOpen&&!document.fullscreenElement)vlsClosePlayer();});

function edit(i){editing=i;pendingCover=null;$('coverUpload').value='';say('editMsg','');const a=recordAt(i);say('editTitle',a?'Edit vinyl':'Add new vinyl');$('artist').value=a?.artist||'';$('title').value=a?.title||'';$('mode').value=(a?.mode==='rhythm'?'pulse':a?.mode)||'static';draftTags=tagList(a);renderTagBoxes();draftAlternatives=[savedAlternative(a,0),savedAlternative(a,1)];renderAlternateSchemes();$('newNfcTag').value='';$('pulsePeriod').value=String(a?.pulsePeriod||8);$('pulseMinPercent').value=String(a?.pulseMinPercent||55);setColorEditor(a?.colors||['#745ca9','#8865b8','#ad91ca','#a5a2bb','#8f75aa','#695a8c','#4d4276'],albumLevels(a));$('editCover').src=a?poster(i):'';$('deleteBtn').disabled=!a;sceneHint();vlsSideDraft=[];vlsRenderSideEditor();vlsLoadSides(i);
const h=hueDefaults(a||{colors:['#745ca9','#8865b8','#ad91ca','#a5a2bb','#8f75aa','#695a8c','#4d4276'],mode:'static'});for(let k=0;k<2;k++){
  $('hueHex'+k).value=h.hueColors[k];$('huePick'+k).value=validHex(h.hueColors[k])?h.hueColors[k]:idle;
  $('hueMode'+k).value=h.hueModes[k];$('huePeriod'+k).value=String(h.huePulsePeriods[k]);
  $('hueMin'+k).value=String(h.huePulseMins[k]);
  $('hueMax_'+k).value=String(h.hueMax[k]);$('hueLevelMin_'+k).value=String(h.hueMin[k]);
  $('hueMax_'+k).dispatchEvent(new Event('input'));
}hueEditorPreview();
const b=bedroomDefaults(a||{colors:['#745ca9','#8865b8','#ad91ca','#a5a2bb','#8f75aa','#695a8c','#4d4276'],mode:'static'});
for(let k=0;k<3;k++){
 $('bedHex'+k).value=b.bedroomColors[k];$('bedPick'+k).value=validHex(b.bedroomColors[k])?b.bedroomColors[k]:idle;
 $('bedMode'+k).value=b.bedroomModes[k];$('bedPeriod'+k).value=String(b.bedroomPulsePeriods[k]);$('bedMin'+k).value=String(b.bedroomPulseMins[k]);
 $('bedroomMax_'+k).value=String(b.bedroomMax[k]);$('bedroomLevelMin_'+k).value=String(b.bedroomMin[k]);
 $('bedroomMax_'+k).dispatchEvent(new Event('input'));
}bedroomEditorPreview();if(editing===selected)hero();}
function sceneHint(){const pulse=$('mode').value==='pulse';document.querySelectorAll('.pulse-setting').forEach(e=>e.classList.toggle('hide',!pulse));say('sceneHint',pulse?'Each panel breathes independently in its saved colour. No music or microphone input, and no continuous ESP32 streaming.':'Static keeps all seven saved colours steady.');}
async function choose(i){try{say('editMsg','');await api('/api/select',{method:'POST',body:new URLSearchParams({index:i})});selected=i;vlsLastObservedSelection=i;vlsRememberRecentlyPlayed(i);hero();library();edit(i);await refreshStatus();}catch(e){say('editMsg',e.message)}}
async function refreshAlbums(){
 // Fetch small ranges. A 52-album response now contains separate brightness
 // arrays and alternative palettes, so one giant response can exhaust ESP32 RAM.
 const loaded=[];let cursor=0,done=false;
 for(let page=0;page<17;page++){
  const part=await api('/api/albums?offset='+cursor+'&limit=6');
  // Compatibility with any older endpoint or stand-alone test stub.
  if(Array.isArray(part)){loaded.push(...part);done=true;break;}
  if(!part||!Array.isArray(part.albums)||!Number.isInteger(part.nextOffset)||
     part.nextOffset<=cursor||part.nextOffset>96)
   throw Error('Album library returned an invalid page at index '+cursor);
  loaded.push(...part.albums);cursor=part.nextOffset;
  if(part.complete){done=true;break;}
 }
 if(!done)throw Error('Album library exceeded the maximum permitted pages');
 albums=loaded.filter(a=>!a.deleted);hero();library();
}
function updateHueUI(){
 const enabled=!!state.hueEnabled,control=$('hueToggle');
 control.checked=enabled;control.setAttribute('aria-checked',enabled?'true':'false');
 say('hueToggleDescription',enabled?'On · independent Kitchen album colours':'Off · saved standby colours');
 const message=demo?'Offline Mac preview (no Hue commands)':(enabled?(state.hueConfigured?'Two Kitchen lights follow this album. Short-tap Nanoleaf tile 7 to return both to beige.':'Kitchen Hue is ON but not configured in Config.h'): 'Kitchen Hue OFF: both lights stay on in their saved standby colours. Short-tap tile 7 to apply album colours.');
 say('hueFeedback',message);
 vlsSyncHomeHue();
}
function updateBedroomUI(){
 const enabled=!!state.bedroomEnabled,control=$('bedroomHueToggle');
 control.checked=enabled;control.setAttribute('aria-checked',enabled?'true':'false');
 say('bedroomToggleDescription',enabled?'On · three individual album colours':'Off · all three lights steady beige');
 say('bedroomFeedback',demo?'Offline preview (no real Hue commands)':(state.bedroomConfigured?
   (enabled?'Bedroom follows this album. Short-tap Nanoleaf tile 6 to return to beige.':'Bedroom is ready. Short-tap tile 6 to use saved colours.'):
   'Bedroom not mapped yet — open Bedroom editor and assign three lights.'));
 vlsSyncHomeHue();
}
let vlsStatusInFlight=false;
function vlsSyncStandbyButtons(){
 const held=!!state.spotifyStandby;
 for(const id of ['standby','vlsHomeStandbyBtn']){
  const button=$(id);if(button){button.textContent=held?'Resume Spotify lighting':'Enable standby';button.setAttribute('aria-label',button.textContent);}
 }
}
async function refreshStatus(){if(vlsStatusInFlight)return;vlsStatusInFlight=true;const wasSelected=selected,wasMode=state.creativeMode,wasAlternate=state.activeAlternateSlot,wasStandby=state.spotifyStandby;try{state=await api('/api/status');say('gestureStatus',demo?'Tile 7 gesture · Mac preview only':((state.gestureConnected?'Tile 7 / 6 gesture ready':'Tile 7 / 6 gesture not connected')+' · '+(state.gestureMessage||'')+' · tile 7 '+(state.gestureCount||0)+' taps; tile 6 '+(state.bedroomGestureCount||0)+' taps (native '+(state.gestureNativeDoubleTaps||0)+', two-tap '+(state.gestureInferredDoubleTaps||0)+')'));selected=Number(state.selectedIndex);if(vlsLastObservedSelection!==selected){vlsLastObservedSelection=selected;if(selected>=0)vlsRememberRecentlyPlayed(selected)}say('conn',demo?'Mac preview':(state.mode==='station'?'ESP32 online':'ESP32 direct Wi-Fi'));$('conn').style.color='#e5cbff';say('storage',state.storageReady?`Flash files: ${Math.round((state.storageUsed||0)/1024)} KB / ${Math.round((state.storageTotal||0)/1024)} KB`:'Storage unavailable');updateHueUI();updateBedroomUI();syncCreativeButtons();vlsSyncStandbyButtons();say('lightingStatus',state.nanoleafConfigured?'Nanoleaf configured · '+(state.lightingMode||'static')+((state.nanoleafMessage||'').includes('fallback')?' · '+state.nanoleafMessage:''):'Static preview only · Nanoleaf not configured');}catch(e){say('conn','ESP32 reconnecting…');say('lightingStatus',e.message)}finally{vlsStatusInFlight=false;}
 // Refresh both album grids only when their selection changed, not on every status poll.
 if(selected!==wasSelected||state.spotifyStandby!==wasStandby){hero();library();vlsSyncHomeHue();}else if(state.creativeMode!==wasMode||state.activeAlternateSlot!==wasAlternate){hero();vlsSyncHomeHue();}
}
function fileToDataURL(file){return new Promise((res,rej)=>{const r=new FileReader();r.onload=()=>res(r.result);r.onerror=rej;r.readAsDataURL(file)});}
function imageToJpg(data){return new Promise((res,rej)=>{const im=new Image();im.onload=()=>{const c=document.createElement('canvas');c.width=240;c.height=240;const x=c.getContext('2d');x.drawImage(im,0,0,240,240);const out=c.toDataURL('image/jpeg',.74);if(out.length>69000)rej(Error('Cover too large after optimization'));else res(out);};im.onerror=()=>rej(Error('Image could not load'));im.src=data;});}
$('coverUpload').onchange=async e=>{const file=e.target.files?.[0];if(!file)return;try{pendingCover=await imageToJpg(await fileToDataURL(file));$('editCover').src=pendingCover;say('editMsg','Artwork ready; click Save to ESP32.');}catch(err){say('editMsg',err.message)}};
$('newAlbum').onclick=()=>{edit(-1);$('artist').focus();document.getElementById('editForm').scrollIntoView({behavior:'smooth',block:'nearest'});};
$('mode').onchange=()=>{sceneHint();previewColours()};
$('pulsePeriod').onchange=previewColours;
$('pulseMinPercent').onchange=previewColours;
$('restoreColors').onclick=()=>{setColorEditor(recordAt(editing)?.colors||standbyColors);previewColours();};
for(let k=0;k<2;k++){
  $('huePick'+k).oninput=()=>{$('hueHex'+k).value=$('huePick'+k).value;hueEditorPreview();};
  $('hueHex'+k).oninput=()=>{if(validHex($('hueHex'+k).value))$('huePick'+k).value=$('hueHex'+k).value;hueEditorPreview();};
  ['hueMode','huePeriod','hueMin'].forEach(prefix=>{$(prefix+k).onchange=hueEditorPreview;});
}
for(let k=0;k<3;k++){
 $('bedPick'+k).oninput=()=>{$('bedHex'+k).value=$('bedPick'+k).value;bedroomEditorPreview();};
 $('bedHex'+k).oninput=()=>{if(validHex($('bedHex'+k).value))$('bedPick'+k).value=$('bedHex'+k).value;bedroomEditorPreview();};
 ['bedMode','bedPeriod','bedMin'].forEach(prefix=>{$(prefix+k).onchange=bedroomEditorPreview;});
}
$('bedroomSuggest').onclick=()=>{
 const cols=editorColors();if(cols.length!==7||!cols.every(validHex))return;
 const suggest=suggestedBedroom(cols);
 for(let k=0;k<3;k++){$('bedHex'+k).value=suggest[k];$('bedPick'+k).value=suggest[k];}
 bedroomEditorPreview();say('editMsg','Suggested Bedroom colours set from panels 3, 5 and 2. Save to ESP32 to apply.');
};
let discoveredBedroom=[];let bedroomMapped=['','',''];
function renderBedroomMapping(){
 for(let k=0;k<3;k++){
  const el=$('bedroomDevice'+k),value=bedroomMapped[k]||el.value;
  el.replaceChildren();const blank=document.createElement('option');blank.value='';blank.textContent='Choose a Bedroom light';el.append(blank);
  for(const d of discoveredBedroom.filter(x=>x.color)){
   const option=document.createElement('option');option.value=d.id;option.textContent=d.name+' · '+d.id.slice(0,8);el.append(option);
  }
  if(value&&!discoveredBedroom.some(x=>x.id===value)){
   const option=document.createElement('option');option.value=value;option.textContent='Previously saved · '+value.slice(0,8);el.append(option);
  }
  el.value=value;
 }
}
async function discoverBedroom(showMessage=true){
 if(showMessage)say('bedroomMappingMessage','Reading Bedroom Hue room…');
 try{const d=await api('/api/bedroom/discover');
  discoveredBedroom=d.lights||[];bedroomMapped=d.mapped||['','',''];renderBedroomMapping();
  say('bedroomMappingMessage',`${discoveredBedroom.length} Bedroom devices found. Assign Left, Right, Floor then Save.`);
 }catch(e){say('bedroomMappingMessage','Discovery failed: '+e.message);}
}
async function loadBedroomMapping(){
 try{const data=await api('/api/bedroom/mapping');bedroomMapped=data.mapped||['','',''];renderBedroomMapping();
 if(data.configured)say('bedroomMappingMessage','Three Bedroom roles saved; click Find Bedroom Hue lights to view device names or change them.');
 }catch(e){say('bedroomMappingMessage','Could not load Bedroom mapping: '+e.message);}
}
$('bedroomDiscover').onclick=()=>discoverBedroom(true);
$('bedroomSaveMapping').onclick=async()=>{
 const ids=[0,1,2].map(k=>$('bedroomDevice'+k).value);
 if(ids.some(id=>!id)||new Set(ids).size!==3){say('bedroomMappingMessage','Select three different Bedroom lights first.');return;}
 say('bedroomMappingMessage','Saving Bedroom device assignments…');
 try{const result=await api('/api/bedroom/mapping',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ids})});
  bedroomMapped=result.mapped;renderBedroomMapping();say('bedroomMappingMessage',result.message||'Assignments saved');await refreshStatus();
 }catch(e){say('bedroomMappingMessage','Could not save: '+e.message);}
};
$('hueSuggest').onclick=()=>{
  const colors=editorColors();if(colors.length!==7||!colors.every(validHex))return;
  const suggested=suggestedHue(colors);
  for(let k=0;k<2;k++){$('hueHex'+k).value=suggested[k];$('huePick'+k).value=suggested[k];}
  hueEditorPreview();say('editMsg','Suggested Kitchen colours set from panels 4 and 2. Save to ESP32 to apply.');
};
function mix(a,b,f){return a.map((n,i)=>Math.min(255,Math.max(0,Math.round(n*(1-f)+b[i]*f))));}
function toHex(rgb){return '#'+rgb.map(x=>x.toString(16).padStart(2,'0')).join('');}
async function coloursFromCover(){
   const src=pendingCover||($('editCover').src||'');if(!src)throw Error('Upload a cover first.');
   const im=new Image();await new Promise((res,rej)=>{im.onload=res;im.onerror=()=>rej(Error('Could not read cover'));im.src=src;});
   const c=document.createElement('canvas');c.width=c.height=64;const x=c.getContext('2d');x.drawImage(im,0,0,64,64);
   const pix=x.getImageData(0,0,64,64).data,bin=new Map();
   for(let i=0;i<pix.length;i+=16){const r=pix[i],g=pix[i+1],b=pix[i+2],k=[r>>5,g>>5,b>>5].join(',');if(!bin.has(k))bin.set(k,{sum:[0,0,0],n:0});let v=bin.get(k);v.sum[0]+=r;v.sum[1]+=g;v.sum[2]+=b;v.n++;}
   const top=[...bin.values()].sort((a,b)=>b.n-a.n).slice(0,8),a=top[0].sum.map(t=>Math.round(t/top[0].n));
   const second=(top.find(t=>{let b=t.sum.map(n=>n/t.n);return Math.abs(b[0]-a[0])+Math.abs(b[1]-a[1])+Math.abs(b[2]-a[2])>130;})||top[1]||top[0]);
   const b=second.sum.map(t=>Math.round(t/second.n));
   const palette=[mix(a,[20,15,35],.20),mix(a,[255,255,255],.24),mix(a,[255,255,255],.48),mix(a,b,.35),mix(b,[25,18,35],.07),mix(b,[14,10,25],.28),mix(b,[8,5,18],.52)].map(toHex);
   return palette;
}
$('generatePalette').onclick=async()=>{try{const levels=editorLevels();setColorEditor(await coloursFromCover(),levels);previewColours();say('editMsg','Seven colours generated from cover for the main album. Alternative schemes are unchanged.');}catch(e){say('editMsg',e.message);}};
$('editForm').onsubmit=async e=>{e.preventDefault();let vlsSidesToSave;try{vlsSidesToSave=vlsValidateSideDraft();validateAlternateDraft();}catch(err){say('editMsg',err.message);return;}const colours=editorColors();if(!colours.every(validHex)){say('editMsg','Every panel must have a valid #RRGGBB colour.');return;}const original=recordAt(editing),r={index:editing,id:original?.id||'',title:$('title').value.trim(),artist:$('artist').value.trim(),uid:draftTags[0]||'',uids:[...draftTags],alternatives:alternateDraft(),mode:$('mode').value,rhythmScene:original?.rhythmScene||'',pulsePeriod:Number($('pulsePeriod').value),pulseMinPercent:Number($('pulseMinPercent').value),colors:colours,nanoMax:editorLevels().nanoMax,nanoMin:editorLevels().nanoMin,...hueDraft(),...bedroomDraft()};
 $('saveBtn').disabled=true;say('editMsg','Saving metadata…');
 try{const saved=await api('/api/album/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(r)});say('editMsg','Saving vinyl tracklist…');await api('/api/tracklist/save?index='+saved.index,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(vlsSidesToSave)});vlsSideCache.set(saved.index,JSON.parse(JSON.stringify(vlsSidesToSave.sides)));if(pendingCover){say('editMsg','Saving artwork…');await api('/api/cover/save?index='+saved.index,{method:'POST',headers:{'Content-Type':'text/plain'},body:pendingCover});coverVersions[saved.index]=(coverVersions[saved.index]||0)+1;}await refreshAlbums();edit(saved.index);if(selected===saved.index)hero();say('editMsg',demo?'Saved in the offline Mac preview only.':'Saved to ESP32. The album and colours will survive restart.');}
 catch(err){say('editMsg','Save failed: '+err.message+' (check storage status).');}finally{$('saveBtn').disabled=false;}
};
$('deleteBtn').onclick=async()=>{if(editing<0||!confirm('Delete this album from the active library?'))return;try{await api('/api/album/delete',{method:'POST',body:new URLSearchParams({index:editing})});selected=selected===editing?-1:selected;await refreshAlbums();edit(-1);say('editMsg','Album removed. Export a fresh backup.');}catch(e){say('editMsg',e.message)}};
$('hueToggle').onchange=async()=>{
 const control=$('hueToggle'),want=control.checked;
 control.disabled=true;
 say('hueFeedback','Saving Kitchen Hue preference…');
 try{
  const result=await api('/api/hue/toggle',{method:'POST',body:new URLSearchParams({enabled:want?'1':'0'})});
  state.hueEnabled=result.pending?want:!!result.hueEnabled;
  state.hueConfigured=!!result.hueConfigured;
  state.hueMessage=result.pending?'Kitchen Hue command queued; waiting for memory':(result.hueMessage||'');
  updateHueUI();
  if(!demo)say('hueFeedback',state.hueMessage||'');
 }catch(e){control.checked=!want;say('hueFeedback','Could not update: '+e.message);}
 finally{control.disabled=false;}
};
$('bedroomHueToggle').onchange=async()=>{
 const control=$('bedroomHueToggle'),want=control.checked;control.disabled=true;
 say('bedroomFeedback','Applying Bedroom Hue setting…');
 try{const result=await api('/api/bedroom/toggle',{method:'POST',body:new URLSearchParams({enabled:want?'1':'0'})});
  state.bedroomEnabled=result.pending?want:!!result.bedroomEnabled;state.bedroomConfigured=!!result.bedroomConfigured;
  state.bedroomMessage=result.pending?'Bedroom Hue command queued; waiting for memory':(result.bedroomMessage||'');updateBedroomUI();
  if(!demo)say('bedroomFeedback',state.bedroomMessage);
 }catch(e){control.checked=!want;say('bedroomFeedback','Cannot update Bedroom: '+e.message);}
 finally{control.disabled=false;}
};
// Explicit standby holds the saved palette until a vinyl is selected or resumed.
let vlsStandbyBusy=false;
async function vlsEnableStandby(){
 if(vlsStandbyBusy)return;
 vlsStandbyBusy=true;
 const home=$('vlsHomeStandbyBtn'),config=$('standby');
 home.disabled=true;config.disabled=true;
 try{
  if(state.spotifyStandby){
   await api('/api/spotify/standby',{method:'POST',body:new URLSearchParams({enabled:'0'})});
   state.spotifyStandby=false;
  }else{
   await api('/api/clear',{method:'POST'});
   state.spotifyStandby=true;selected=-1;
  }
  hero();library();
  await refreshStatus();
  say('vlsHomeHueMessage','');
 }catch(e){
  const msg='Unable to change standby: '+e.message;
  say('editMsg',msg);say('vlsHomeHueMessage',msg);
 }finally{
  home.disabled=false;config.disabled=false;vlsStandbyBusy=false;
 }
}
$('standby').onclick=vlsEnableStandby;
$('vlsHomeStandbyBtn').onclick=vlsEnableStandby;
$('hideSleeve').onclick=()=>{sleeveVisible=!sleeveVisible;say('hideSleeve',sleeveVisible?'Hide sleeve':'Show sleeve');hero()};
$('search').oninput=library;
// Configure is the sole location of the switch; overlays render in both libraries.
$('vlsShowTagsOnCovers').checked=vlsShowTagNumbers;
$('vlsShowTagsOnCovers').onchange=()=>{
 vlsShowTagNumbers=$('vlsShowTagsOnCovers').checked;
 try{localStorage.setItem(VLS_TAG_OVERLAY_STORAGE_KEY,vlsShowTagNumbers?'1':'0');}catch(e){}
 library(); // Also rebuilds Everyday and Recently played thumbnails without touching ESP32 storage.
};

async function asDataUrl(i){if(demo)return demoCovers[i]||'';const r=await fetch('/covers/'+i+'.jpg');if(!r.ok)return '';return fileToDataURL(await r.blob());}
function downloadJSON(data,name){const blob=new Blob([JSON.stringify(data,null,2)],{type:'application/json'}),url=URL.createObjectURL(blob),a=document.createElement('a');a.href=url;a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(url),3000);}
$('export').onclick=async()=>{say('backupMsg','Preparing backup with cover artwork…');$('export').disabled=true;try{const out=[];for(let j=0;j<albums.length;j++){const a=albums[j];out.push({id:a.id,title:a.title,artist:a.artist,uid:a.uid,uids:tagList(a),alternatives:a.alternatives||[],mode:a.mode,rhythmScene:a.rhythmScene,pulsePeriod:a.pulsePeriod||8,pulseMinPercent:a.pulseMinPercent||55,colors:a.colors,nanoMax:albumLevels(a).nanoMax,nanoMin:albumLevels(a).nanoMin,...hueDefaults(a),...bedroomDefaults(a),tracklist:await api('/api/tracklist?index='+a.index),cover:await asDataUrl(a.index),coverAnchors:[],gradientStyle:''});if(j%8===0)say('backupMsg',`Collecting ${j+1}/${albums.length} artwork files…`);}const backup={format:'Vinyl Light Studio',version:12,exportedAt:new Date().toISOString(),albums:out,settings:{idleColor:idle,standbyColours:standbySettings,candlelightColours:candleSettings,removalDelay:2,layout:layout.map(([q,r])=>({q,r})),panelOrientation:orientation,gridOffset,siteTitle:'Vinyl Light Studio',librarySort:'artist-asc'}};downloadJSON(backup,'vinyl-light-studio-v098-backup.json');say('backupMsg',`Backup created with ${out.length} albums and artworks.`);}catch(e){say('backupMsg','Backup failed: '+e.message)}finally{$('export').disabled=false}};
$('import').onclick=()=>$('backupFile').click();
$('backupFile').onchange=async e=>{const file=e.target.files?.[0];if(!file)return;if(!confirm('Import album records from this JSON? Matching IDs will be updated. This can take several minutes. Export your current backup first.'))return;
 try{const backup=JSON.parse(await file.text());if(backup.format!=='Vinyl Light Studio'||!Array.isArray(backup.albums))throw Error('Not a Vinyl Light Studio backup');if(backup.albums.length>96)throw Error('Too many albums');let done=0;for(const a of backup.albums){const match=albums.find(x=>x.id===a.id);const r={index:match?.index??-1,id:a.id,title:a.title,artist:a.artist,uid:a.uid||'',uids:tagList(a),...(Array.isArray(a.alternatives)?{alternatives:a.alternatives}:{}),mode:(a.mode==='rhythm'?'pulse':a.mode)||'static',rhythmScene:a.rhythmScene||'',pulsePeriod:a.pulsePeriod||8,pulseMinPercent:a.pulseMinPercent||55,colors:a.colors,nanoMax:albumLevels(a).nanoMax,nanoMin:albumLevels(a).nanoMin,...hueDefaults(a),...(Array.isArray(a.bedroomColors)&&a.bedroomColors.length===3?bedroomDefaults(a):{})};const saved=await api('/api/album/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(r)});if(a.tracklist && Array.isArray(a.tracklist.sides)){await api('/api/tracklist/save?index='+saved.index,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(a.tracklist)});vlsSideCache.set(saved.index,vlsCleanSides(a.tracklist));}if(a.cover&&String(a.cover).startsWith('data:image/')){const jpeg=await imageToJpg(a.cover);await api('/api/cover/save?index='+saved.index,{method:'POST',headers:{'Content-Type':'text/plain'},body:jpeg});coverVersions[saved.index]=(coverVersions[saved.index]||0)+1;}done++;say('backupMsg',`Imported ${done}/${backup.albums.length}…`);}if(backup.settings?.standbyColours&&confirm('Restore the 12 saved standby colours from this backup too?')){const c=backup.settings.standbyColours;if(standbyGroups.every(g=>Array.isArray(c[g.key])&&c[g.key].length===g.names.length&&c[g.key].every(validHex))){await api('/api/standby',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(c)});await loadStandbySettings();}else throw Error('Imported albums, but standby colours in backup are invalid');}if(backup.settings?.candlelightColours&&confirm('Restore the 12 Candlelight colours from this backup too?')){const c=backup.settings.candlelightColours;if(standbyGroups.every(g=>Array.isArray(c[g.key])&&c[g.key].length===g.names.length&&c[g.key].every(validHex))){await api('/api/candlelight',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(c)});await loadCandleSettings();}else throw Error('Imported albums, but Candlelight colours are invalid');}if(backup.settings?.layout&&confirm('Restore the seven-panel wall arrangement from this backup too? Choose Cancel to keep your current layout.')){if(!consumeLayout(backup.settings)){throw Error('Albums imported, but the backup layout is invalid');}await saveLayout();hero();}await refreshAlbums();say('backupMsg',`Import complete: ${done} records. Verify colours and export a fresh backup.`);}catch(err){say('backupMsg','Import interrupted: '+err.message+'; completed items remain saved.')}finally{$('backupFile').value=''}
};
// Limit background traffic: a second hidden tab should not poll the same ESP32.
// Stagger the visible tabs so iPhone + Mac do not burst at the same instant.
let vlsBootComplete=false,vlsBootBusy=false,vlsBootRetry=null;
async function vlsBoot(){
 if(vlsBootBusy||vlsBootComplete)return;
 vlsBootBusy=true;
 try{
  await loadLayout();
  await refreshAlbums();
  edit(albums[0]?.index??-1);
  // Load settings independently, without delaying the live album library.
  loadStandbySettings().catch(()=>{});
  loadCandleSettings().catch(()=>{});
  vlsBootComplete=true;
  await refreshStatus();
  // Bedroom mapping is only needed for Configure; let that delayed request
  // fail independently instead of blocking the main album library.
  loadBedroomMapping().catch(()=>{});
 }catch(e){
  say('conn','Album library not loaded');
  say('editMsg','Startup retrying: '+e.message+' — the ESP32 may still be online.');
  if(!demo&&!vlsBootRetry)vlsBootRetry=setTimeout(()=>{vlsBootRetry=null;vlsBoot()},6500);
 }finally{vlsBootBusy=false;}
}
vlsBoot();
if(!demo){
 const pollInterval=12000+Math.floor(Math.random()*5000);
 setInterval(()=>{if(document.hidden)return;if(!vlsBootComplete)vlsBoot();else refreshStatus()},pollInterval);
 document.addEventListener('visibilitychange',()=>{
  if(!document.hidden){if(!vlsBootComplete)vlsBoot();else refreshStatus();}
 });
}

})();

// v1.0b: read-only Spotify widget + authenticated manual beige protocol.
(function(){
 const by=id=>document.getElementById(id);
 let dhState=false;
 let spotifyRefreshBusy=false;
 async function refreshSpotify(){
  if(spotifyRefreshBusy)return;
  spotifyRefreshBusy=true;
  try{
   const res=await fetch('/api/spotify/status',{cache:'no-store'});
   if(!res.ok)throw new Error('HTTP '+res.status);
   const data=(await res.json()).spotify||{};
   if(window.vlsSetSpotifyPlayerData)window.vlsSetSpotifyPlayerData(data);
   if(by('vlsSpotifyArtist'))by('vlsSpotifyArtist').textContent=data.title?(data.artist+' · '+data.album):(data.message||'Pair with USB provisioning utility');
   const image=by('vlsSpotifyArt');if(image){
    const src=(data.artworkUrl||'');
    // URL obtained from Spotify; only unmodified image linked to Spotify is displayed.
    if(src.startsWith('https://')){if(image.src!==src)image.src=src;image.style.display='block'}else{image.removeAttribute('src');image.style.display='none'}
   }
   const l=by('vlsSpotifyLink');if(l)l.href=(data.spotifyUrl||'').startsWith('https://open.spotify.com/')?data.spotifyUrl:'https://open.spotify.com/';
   if(by('vlsSpotifyCfgStatus'))by('vlsSpotifyCfgStatus').textContent=data.paired?'Spotify paired · '+(data.message|| (data.playing?'Playing':'Paused/idle')):'Spotify not paired · run USB pairing utility';
  }catch(err){if(by('vlsSpotifyCfgStatus'))by('vlsSpotifyCfgStatus').textContent='Spotify connection error: '+err.message}
  finally{spotifyRefreshBusy=false;}
 }
 async function refreshDaddy(){
  try{const d=await(await fetch('/api/daddy-home/status',{cache:'no-store'})).json();dhState=!!d.active;
   const b=by('vlsDHButton');if(b){b.classList.toggle('active',dhState);b.textContent=dhState?'Dismiss Daddy’s Home':'Daddy’s Home'}
  }catch(err){}
 }
 async function toggleDaddy(){
  const password=window.prompt('Enter your Vinyl Light Studio OTA administrator password to '+(dhState?'dismiss':'activate')+' Daddy’s Home.');
  if(password===null)return;
  const response=await fetch('/api/daddy-home',{method:'POST',headers:{'Authorization':'Basic '+btoa('ota:'+password),'Content-Type':'application/x-www-form-urlencoded'},body:'enabled='+(dhState?'0':'1')});
  if(!response.ok){const msg=by('vlsDHMessage');if(msg)msg.textContent='Command failed (HTTP '+response.status+').';window.alert('Command failed: HTTP '+response.status);return}
  const d=await response.json();dhState=!!d.active;
  const msg=by('vlsDHMessage');if(msg)msg.textContent=dhState?'Beige override active':'Previous lighting restored';
  await refreshDaddy();
 }
 async function loadSpotifyPulse(){
  try{const r=await fetch('/api/spotify/pulse',{cache:'no-store'});if(!r.ok)return;
   const s=await r.json();by('spotifyPeriod').value=s.periodSeconds;by('spotifyMinimum').value=s.minimumPercent;by('spotifyMaximum').value=s.maximumPercent;
   by('spotifyKitchenMode').value=s.kitchenMode||'auto';by('spotifyBedroomMode').value=s.bedroomMode||'auto';
   vlsSpotifyHueModes={kitchen:by('spotifyKitchenMode').value,bedroom:by('spotifyBedroomMode').value};vlsSyncHomeHue();
  }catch(e){}
 }
 async function saveSpotifyPulse(){
  const period=Number(by('spotifyPeriod').value),minimum=Number(by('spotifyMinimum').value),maximum=Number(by('spotifyMaximum').value);
  if(period<2||period>16||minimum<20||minimum>80||maximum<40||maximum>100||minimum>=maximum){by('spotifyPulseMessage').textContent='Use 2–16 seconds, minimum 20–80%, maximum 40–100%; minimum below maximum.';return;}
  const password=window.prompt('Enter the Vinyl Light Studio administrator password to save Spotify lighting.');if(password===null)return;
  try{const body=new URLSearchParams({periodSeconds:String(period),minimumPercent:String(minimum),maximumPercent:String(maximum),kitchenMode:by('spotifyKitchenMode').value,bedroomMode:by('spotifyBedroomMode').value});
   const r=await fetch('/api/spotify/pulse',{method:'POST',headers:{'Authorization':'Basic '+btoa('ota:'+password),'Content-Type':'application/x-www-form-urlencoded'},body});
   if(!r.ok)throw Error('HTTP '+r.status);vlsSpotifyHueModes={kitchen:by('spotifyKitchenMode').value,bedroom:by('spotifyBedroomMode').value};vlsSyncHomeHue();by('spotifyPulseMessage').textContent='Saved. Current Spotify lighting updates automatically.';
  }catch(e){by('spotifyPulseMessage').textContent='Could not save: '+e.message;}
 }
 by('spotifyPulseSave')?.addEventListener('click',saveSpotifyPulse);loadSpotifyPulse();
 by('vlsSpotifyRefresh')?.addEventListener('click',refreshSpotify);
 by('vlsDHButton')?.addEventListener('click',toggleDaddy);
 by('vlsDHConfigButton')?.addEventListener('click',toggleDaddy);
 refreshSpotify();refreshDaddy();
 setInterval(()=>{if(!document.hidden)refreshSpotify();},3000);setInterval(refreshDaddy,12000);
})();
</script></body></html>
)VLSHTML";
