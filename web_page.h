#pragma once
// Контрольная панель PlantStation. Отдаётся по GET /. Не требует интернета:
// всё (стили, скрипт, иконки) встроено в страницу.

const char WEB_PAGE[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="color-scheme" content="light dark">
<title>PlantStation</title>
<link rel="icon" type="image/png" sizes="32x32" href="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAACAAAAAgCAYAAABzenr0AAAEOUlEQVR42tVVW0gcZxReGxNjmqRpIVhysUZn1uCm0ezM7GLizq6GmoKaRNLVndlL2moUrPaCQSikMA+h3d3Z+eeeC2i3EgKpTVtK6I0SliSu7kWTViuUti99KMWnNhDoQwjTMwZaAg1udUfowHkZzuU73znn+222/93HcU/s4IhNmIKVuTPBreR04Cg1FThsm/CvW5P6Dt23uSbqGcHjHr7+i+PDVIadJNPMiAlsTQD4oVMs1jSA8Z5f9l1pu0ekmazJgs0wSohrHZtavw4/aTNsJZaCwN71bMfj3pG6ZOvP9dc6BfcM2+zKh1Qqz94GMG9VpV7eaDkT5vwP3OweIie7R6kce909HzHcc+EUNcV412QUjVM9zzinmbNklvmdmg09cN0J3SEzzAlLltGX8pVWib5tle+1PW27SKx/yABTQWZYjcoGF8ksO05Mh92Wzd6OWnbWCLSMJ+hf7Qn6ek2U7t//cYeTyjBvQ/EeE6Dlt4/Hm9px0Zur1ZoNu+i7b1ebv234svNDYor1L50n59hQlfDtxRHN2nnPIICld6HG8uKBAHprec9+TKCjeMJzCwAsPH+1/abzRldXbexQbU2ClnDBs2iXfAYuNd8FAGdMwbKGEbh56hZbDed3uv7z42cwnr6MC/QDHHkNsD9xnr6wJ3HwOUunQuUCu8kb3WfrLr34ExS/t9Q58i7agaHqaFOlBV0/uuHu+d4K51edUl3yyG9Y3JMBEGJN3HMIG8LKinjr/nJXNtAG236JzDHpJd3Ps+NUJhhyZ/x1IMPDxGR3r42z6AqImb71ZDbEuL4Lz7u/P2m4bofAwoZrNnifyDAL5DT7jSvL9Fqq/b4UV+qcZVqg689Acu9SM0GDyoPl2D+AkR+J6cDr1uuA+S04NtT+0LFn75zfu28+cLByrq3ame8ebMgE+oCB4gOYmJhYJ8vaYVE8J0qS9r6E1FGJ1y6osfO6zuu6IMmjkY9OpyNXh9MxWfxAFJQx4W/TxkRRS0KcKIrnW8xcK8FQoijKdoTkAEJKXBD0CCR1/mOic2j8nQNvJrmG+CP/NSfEnBQENQYNBMwcZq4VM6Fpmh2KnwIQBT+zCJ3zSpJyCpiwr3oUCKGd0FWfIEjthcZA4Xbw71dVdceqAQDV2xBSe4DSE4XHKC+ZMdHoxadWDQBmWAZ0RoBWluO4Zbed41KlACAIrIXN2CK8O0aJJKl+2O5XdV3fvJx/LBbbIsvqKwhpXUU7SUh2DAD0S5JUsZxvPK4/a+4MXMKxIgJQWmGmAwjp2HK+sizjpm8iob1QNADQUSPPS4PmjS/nm0jIBPi9xvNiYzFH4IDuBwrRAlMDHrKlOYoGAIRoNyR9A7abgc3eGouNbXmcgR9r+oLfrqIBSKVSpaADRyVJHwd5/QQK/KuJov6p6aMoekchJ7siIKCM5Y+zZDK58b8W/gu7wgsB7bWDRAAAAABJRU5ErkJggg==">
<link rel="apple-touch-icon" sizes="180x180" href="data:image/png;base64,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">
<script>(function(){var t=null;try{t=localStorage.getItem("ps_theme")}catch(e){}
if(!t)t=window.matchMedia&&matchMedia("(prefers-color-scheme: dark)").matches?"dark":"light";
document.documentElement.setAttribute("data-theme",t)})();</script>
<style>
:root{
  --bg:#edf4ee;--card:#fff;--text:#1c1c1e;--muted:#8e8e93;--line:#e5e5ea;
  --green:#34c759;--green-dark:#248a3d;--red:#ff3b30;--chip:#eef9f1;--chip-text:#1f7a37;
  --ring:#d1d1d6;--shadow:0 1px 3px rgba(0,0,0,.06),0 6px 20px rgba(0,0,0,.05);
  --glow:52,199,89;  /* RGB-тройка цвета свечения блоков (зелёный сайта) */
  --card-glass:rgba(255,255,255,.3);  /* фон блоков и кнопок шапки — прозрачность 70% */
}
:root[data-theme="dark"]{
  --card-glass:rgba(28,28,30,.3);
  --bg:#0b1324;--card:#1c1c1e;--text:#f2f2f7;--muted:#8e8e93;--line:#2c2c2e;
  --green:#30d158;--green-dark:#30d158;--red:#ff453a;--chip:#173b22;--chip-text:#7ee29a;
  --ring:#3a3a3c;--shadow:none;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{margin:0;background:var(--bg);color:var(--text);min-height:100%}
body{margin:0;background:transparent;min-height:100vh}
/* Фон — диагональный градиент: светлая тема — блёклые зелёные оттенки, тёмная — оттенки тёмно-синего.
   Градиенты не умеют плавно перетекать друг в друга, поэтому это два слоя, которые меняются прозрачностью. */
:root{--grad-light:linear-gradient(135deg,#f7fbef 0%,#dcefe0 45%,#bfe0c9 100%);
  --grad-dark:linear-gradient(135deg,#071a2e 0%,#10203d 50%,#0a1222 100%)}
body::before,body::after{content:"";position:fixed;inset:0;z-index:-1;pointer-events:none;transition:opacity .5s ease}
body::before{background:var(--grad-light)}
body::after{background:var(--grad-dark);opacity:0}
:root[data-theme="dark"] body::before{opacity:0}
:root[data-theme="dark"] body::after{opacity:1}
body{font:15px/1.35 -apple-system,BlinkMacSystemFont,"SF Pro Text","Segoe UI",Roboto,Helvetica,Arial,sans-serif;
  padding:max(12px,env(safe-area-inset-top)) 16px 32px;touch-action:manipulation}
.wrap{max-width:720px;margin:0 auto}
button{font:inherit;color:inherit;border:0;background:none;cursor:pointer}
.num{font-variant-numeric:tabular-nums}

/* ---------- 1. Верхняя секция ---------- */
.top{display:grid;grid-template-columns:1fr auto 1fr;align-items:center;gap:8px;margin-bottom:18px}
.next{min-width:0;font-size:12px;color:var(--muted);line-height:1.25}
.next>span:first-child{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.next b{display:block;font-size:20px;color:var(--text);font-weight:600;white-space:nowrap}
.next b small{font-size:12px;font-weight:500;color:var(--muted)}
.next .pumpline{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.next.running b{color:var(--green)}
.clock{text-align:center}
.clock .brand{font-size:11px;font-weight:700;letter-spacing:1.5px;text-transform:uppercase;color:var(--green-dark);line-height:1.2}
.clock .time{font-size:34px;font-weight:600;letter-spacing:.5px;line-height:1.1}
.clock .date{font-size:12px;color:var(--muted)}
/* батарея под датой: значок как на телефоне + проценты */
.bat{display:inline-flex;align-items:center;gap:4px;margin-top:3px;font-size:12px;font-weight:600;color:var(--muted)}
.bat svg{width:24px;height:12px;display:block}
.bat .lvl{fill:var(--green)}
.bat.low .lvl{fill:var(--red)}
.bat.low{color:var(--red)}
.bat .bolt{fill:rgb(var(--warn))}
.actions{display:flex;justify-content:flex-end;gap:6px}
.icon-btn{width:38px;height:38px;border-radius:50%;background:var(--card-glass);box-shadow:var(--shadow);
  display:grid;place-items:center;font-size:13px;font-weight:600}
.icon-btn svg{width:19px;height:19px}
.offline{color:var(--red)}

/* ---------- 2. Помпы ---------- */
/* затухание краёв у прокручиваемых рядов: --fl/--fr = ширина затухания слева/справа */
.fade-x{--fl:0px;--fr:0px;overflow-x:auto;scrollbar-width:none;-webkit-overflow-scrolling:touch;
  -webkit-mask-image:linear-gradient(to right,transparent,#000 var(--fl),#000 calc(100% - var(--fr)),transparent);
  mask-image:linear-gradient(to right,transparent,#000 var(--fl),#000 calc(100% - var(--fr)),transparent)}
.fade-x::-webkit-scrollbar{display:none}
.fade-x.fl{--fl:28px}.fade-x.fr{--fr:28px}
.pump-card{margin-bottom:14px;padding-bottom:10px}
.pumps{display:flex;gap:12px;margin:-4px -12px -6px;padding:12px 14px 10px;scroll-snap-type:x proximity}
.pump{flex:0 0 64px;display:flex;flex-direction:column;align-items:center;gap:5px;scroll-snap-align:center}
.pump .dot{width:64px;height:64px;border-radius:50%;display:grid;place-items:center;
  background:var(--card);border:2px solid var(--ring);color:var(--muted);
  transition:background-color .3s ease,border-color .3s ease,color .3s ease,transform .2s ease}
.pump .dot svg{width:66%;height:66%}
/* кнопка сброса времён всех помп — в конце ряда */
.pump.reset .dot{--c:255,59,48!important;color:var(--red);border-color:rgba(255,59,48,.45)!important}
.pump.reset:disabled .dot{transform:none!important;box-shadow:none!important}
.pump.reset .dot svg{width:46%;height:46%}
.pump.reset:disabled{opacity:.35;cursor:default}
.pump.reset .n{font-size:12px}
.pump.has .dot{border-color:var(--green);color:var(--green)}
.pump.sel .dot{background:var(--green);border-color:var(--green);color:#fff}
.pump.run .dot{animation:pulse 1.2s ease-in-out infinite}
.pump .n{font-size:14px;font-weight:600;color:var(--muted);transition:color .3s ease}
.pump.sel .n{color:var(--text)}
@keyframes pulse{0%,100%{box-shadow:0 0 0 0 rgba(52,199,89,.55)}50%{box-shadow:0 0 0 6px rgba(52,199,89,0)}}

/* ---------- 3. Расписание ---------- */
.card{background:var(--card-glass);border-radius:18px;padding:14px 12px 14px;box-shadow:var(--shadow)}
.card h2,.sec-title{margin:0 0 2px;text-align:center;font-size:16px;font-weight:600;color:var(--muted);
  text-transform:uppercase;letter-spacing:.6px}
.card{transition:height .3s ease,box-shadow .2s ease}
/* смена помпы: старые времена «волной» исчезают, новые «волной» появляются */
.chip.enter,.times .empty.enter{animation:chipIn .32s ease backwards}
.chip.leave,.times .empty.leave{animation:chipOut .22s ease both}
@keyframes chipIn{from{opacity:0;transform:translateY(-6px) scale(.92)}to{opacity:1;transform:none}}
@keyframes chipOut{from{opacity:1;transform:none}to{opacity:0;transform:translateY(-6px) scale(.92)}}
.card h2{margin-bottom:6px}
.sec-title{margin-bottom:4px}
/* дни недели — строками: [день] [времена в ряд с переносом] [+] */
.days{display:flex;flex-direction:column}
.drow{display:grid;grid-template-columns:36px 1fr 34px;align-items:center;gap:10px;padding:10px 0}
.day{width:36px;height:36px;border-radius:50%;display:grid;place-items:center;
  font-weight:600;background:var(--bg);font-size:15px}
.day.today{background:var(--green);color:#fff}
.times{display:flex;flex-wrap:wrap;align-items:center;gap:8px 6px;min-height:26px}
.times .empty{color:var(--ring);font-size:14px;padding-left:2px}
.chip{display:inline-flex;align-items:center;padding:0;line-height:1.2;white-space:nowrap;border-radius:8px}
.chip .ct{background:var(--chip);color:var(--chip-text);font-size:13px;font-weight:600;padding:4px 4px 4px 6px;
  border:1px solid rgba(var(--glow),.6);  /* контур секции времени со всех сторон */
  border-radius:8px 0 0 8px;transition:background-color .15s,color .15s,border-color .15s}
.chip .cd{background:var(--green);color:#fff;font-size:11px;font-weight:600;padding:2px 6px 2px 4px;
  border-radius:0 7px 7px 0;box-shadow:inset 2px 0 0 rgba(0,0,0,.12);transition:background-color .15s}
.chip.armed .ct{background:var(--red);color:#fff;border-color:var(--red)}
.chip.armed .cd{background:#c4271e}
.add{width:34px;height:34px;border-radius:50%;background:var(--green);color:#fff;font-size:24px;line-height:1;
  display:grid;place-items:center;box-shadow:0 2px 8px rgba(52,199,89,.35)}
.add svg{width:16px;height:16px;display:block}
.add:disabled{opacity:.35;box-shadow:none}
.hint{text-align:center;font-size:12px;color:var(--muted);margin:10px 8px 0}

/* ---------- 4. Сохранение ---------- */
.save{margin-top:18px;display:flex;justify-content:center}
.save button{min-width:200px;height:50px;border-radius:25px;background:var(--green);color:#fff;font-size:17px;
  font-weight:600;box-shadow:0 4px 14px rgba(52,199,89,.35);transition:background-color .15s,box-shadow .15s,opacity .25s}
.save button:disabled{background:var(--ring);color:var(--muted);box-shadow:none;cursor:default}

/* ---------- Барабан выбора времени ---------- */
.modal{position:fixed;inset:0;background:rgba(0,0,0,.4);display:none;align-items:flex-end;justify-content:center;z-index:10}
.modal.open{display:flex;animation:veilIn .25s ease both}
/* пока открыто окно, остальной экран размыт — вдвое слабее, чем фон под самим окном (8 px против 16 px) */
.modal{-webkit-backdrop-filter:blur(8px);backdrop-filter:blur(8px)}
@keyframes veilIn{from{opacity:0}to{opacity:1}}
.sheet{width:100%;max-width:420px;background:var(--card);border-radius:18px 18px 0 0;
  padding:12px 16px max(18px,env(safe-area-inset-bottom));animation:up .22s ease-out}
@media(min-width:600px){.modal{align-items:center}.sheet{border-radius:18px}}
@keyframes up{from{transform:translateY(40px);opacity:.4}to{transform:none;opacity:1}}
/* плавное закрытие окон: затемнение гаснет, окно уезжает вниз */
.modal.closing{animation:veilOut .25s ease both;pointer-events:none}
.modal.closing .sheet{animation:down .25s ease both}
@keyframes veilOut{from{opacity:1}to{opacity:0}}
@keyframes down{from{transform:none;opacity:1}to{transform:translateY(40px);opacity:0}}
.sheet-head{display:flex;justify-content:space-between;align-items:center;margin-bottom:6px}
.sheet-head b{font-size:16px}
.sheet-head button{color:var(--green-dark);font-size:16px;padding:6px 4px}
.sheet-head button.cancel{color:var(--muted)}
.picker{display:flex;justify-content:center;gap:10px}
.pgroup{border:1px solid rgba(var(--glow),.6);border-radius:14px;padding:8px 6px 4px}
.ptitle{text-align:center;font-size:12px;font-weight:600;color:var(--muted);text-transform:uppercase;letter-spacing:.4px;
  margin-bottom:2px;white-space:nowrap}
.pwheels{position:relative;display:flex;justify-content:center;gap:2px;height:220px;overflow:hidden;
  -webkit-mask-image:linear-gradient(transparent,#000 30%,#000 70%,transparent);
  mask-image:linear-gradient(transparent,#000 30%,#000 70%,transparent)}
.pwheels::before{content:"";position:absolute;left:2px;right:2px;top:90px;height:40px;border-radius:10px;
  background:var(--bg);pointer-events:none}
.pwheels .colon{position:relative;align-self:center;font-size:24px;font-weight:600}
.pwheels .unit{position:relative;align-self:center;font-size:17px;color:var(--muted);min-width:18px;padding-right:4px}
.wheel{position:relative;width:60px;height:220px;overflow-y:scroll;scroll-snap-type:y mandatory;
  scrollbar-width:none;overscroll-behavior:contain;padding:90px 0}
.wheel::-webkit-scrollbar{display:none}
.wheel div{height:40px;line-height:40px;text-align:center;font-size:23px;scroll-snap-align:center;
  color:var(--muted);transition:color .1s;user-select:none}
.wheel div.on{color:var(--text);font-weight:600}

/* баннер новой прошивки и версия внизу */
.fwbar{display:flex;align-items:center;justify-content:space-between;gap:10px;background:var(--card-glass);border-radius:14px;
  padding:10px 10px 10px 14px;margin-bottom:14px;box-shadow:var(--shadow);font-size:14px;border:1.5px solid var(--green)}
.fwbar[hidden]{display:none}
.fwbar.err{border-color:var(--red)}
.pill{background:var(--green);color:#fff;border-radius:16px;padding:7px 14px;font-weight:600;font-size:14px;white-space:nowrap}
.pill[hidden]{display:none}
.ver{text-align:center;color:var(--muted);font-size:12px;margin-top:14px}
/* ---------- Окно «Wi-Fi» (как в fw_update.html): домашняя сеть, к которой подключается PlantStation ---------- */
:root{--warn:224,161,0}
:root[data-theme="dark"]{--warn:255,214,10}
.icon-btn.off svg{stroke:rgb(var(--warn))}  /* значок Wi-Fi жёлтый, пока нет подключения к домашней сети */
:root[data-theme="dark"] .icon-btn.off{--c:var(--warn)}
.sheet.wifi{max-height:90vh;overflow-y:auto;padding-top:18px}
:root[data-theme="dark"] .sheet.wifi{background:rgba(28,28,30,.5)}  /* окно Wi-Fi в тёмной теме — прозрачность 50% */
#modal .sheet{background:#fff}  /* светлая тема: окно белое, блоки внутри — бледно-зелёные */
:root[data-theme="light"] #modal .pgroup{background:#eef6ef}
:root[data-theme="light"] #modal .pwheels::before{background:#fff}  /* полоса выбранного значения — белая на зелёном */
:root[data-theme="dark"] #modal .sheet{background:rgba(28,28,30,.3)}  /* тёмная тема — прозрачность 70% */
/* матовое стекло: то, что за окнами, размыто — фон просвечивает, но не мешает тексту */
#modal .sheet,.sheet.wifi{-webkit-backdrop-filter:blur(16px) saturate(1.2);backdrop-filter:blur(16px) saturate(1.2)}
/* свечение окон — как у карточек: зелёная рамка и мягкий ореол, в тёмной теме неон */
#modal .sheet,.sheet.wifi{--c:var(--glow)}
:root[data-theme="light"] :is(#modal .sheet,.sheet.wifi){border:1px solid rgba(var(--c),.45);
  box-shadow:0 0 6px rgba(var(--c),.3),0 0 16px rgba(var(--c),.2)}
:root[data-theme="dark"] :is(#modal .sheet,.sheet.wifi){border:1px solid rgba(var(--c),.35);
  box-shadow:0 0 6px rgba(var(--c),.25),0 0 18px rgba(var(--c),.18),inset 0 0 10px rgba(var(--c),.06)}
@media(max-width:599px){:is(#modal .sheet,.sheet.wifi){border-bottom:0}}  /* снизу окно прилегает к краю экрана */
.sheet.wifi h3{margin:0 0 4px;font-size:17px;text-align:center}
/* окна настроек открываются поверх окна «Настройки» */
#wifiModal,#tgModal,#apModal{z-index:11}
/* ---------- Окно «Настройки»: строки разделов ---------- */
.srows{display:flex;flex-direction:column;margin:8px 0 14px}
.srow{display:flex;align-items:center;gap:12px;padding:11px 4px;text-align:left;border-bottom:1px solid var(--line);width:100%}
.srow:last-child{border-bottom:0}
.srow .si{flex:none;width:34px;height:34px;border-radius:50%;display:grid;place-items:center;background:rgba(var(--glow),.14);color:var(--green-dark)}
.srow .si svg{width:18px;height:18px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
.srow .sx{flex:1;min-width:0;display:flex;flex-direction:column;gap:1px}
.srow .sx b{font-size:15px;font-weight:600}
.srow .sx span{font-size:13px;color:var(--muted);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.srow .sx span.ok{color:var(--green-dark)}.srow .sx span.bad{color:var(--red)}.srow .sx span.warn{color:rgb(var(--warn))}
.srow .chev{flex:none;color:var(--muted);font-size:20px;line-height:1}
.srow select{flex:none;max-width:52%;padding:8px 10px;border-radius:10px;border:1px solid var(--line);background:var(--bg);color:var(--text);font:inherit;font-size:14px}
.tzhint{font-size:12px;color:var(--muted);margin:-8px 4px 8px 50px}
.tzhint button{color:var(--green-dark);font-weight:600;font-size:12px;padding:0}
.seg{flex:none;display:flex;background:var(--bg);border:1px solid var(--line);border-radius:10px;padding:2px}
.seg button{padding:6px 10px;border-radius:8px;font-size:13px;color:var(--muted)}
.seg button.on{background:var(--green);color:#fff;font-weight:600}
.warnbox{font-size:12px;color:rgb(var(--warn));margin:0 0 12px}
.wst{text-align:center;color:var(--muted);font-size:14px;margin:0 0 14px;min-height:1.3em}
.wst.ok{color:var(--green-dark)}.wst.bad{color:var(--red)}
.fld{margin-bottom:12px}
.fld>span{display:block;font-size:13px;color:var(--muted);margin-bottom:4px}
.fld .row{display:flex;gap:6px}
.sheet.wifi input{flex:1;min-width:0;padding:9px 11px;border-radius:10px;border:1px solid var(--line);
  background:var(--bg);color:var(--text);font:inherit;font-size:16px;outline:none}
.sheet.wifi input:focus{border-color:var(--green)}
.ico{flex:none;width:42px;border-radius:10px;border:1px solid var(--line);background:var(--bg);color:var(--text);
  display:inline-flex;align-items:center;justify-content:center}
.ico svg{width:18px;height:18px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
.ico.spin svg{animation:w-spin 1s linear infinite}
@keyframes w-spin{to{transform:rotate(360deg)}}
.nets{list-style:none;margin:6px 0 0;padding:0;max-height:168px;overflow-y:auto;border-radius:10px;border:1px solid var(--line)}
.nets:empty{display:none}
.nets li{display:flex;align-items:center;gap:8px;padding:9px 11px;cursor:pointer;font-size:15px}
.nets li+li{border-top:1px solid var(--line)}
.nets li:hover,.nets li.sel{background:rgba(var(--glow),.14)}
.nets li b{flex:1;font-weight:400;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.nets li i{font-style:normal;color:var(--muted);font-size:12px}
.nets .msg{cursor:default;color:var(--muted)}
.sheet.wifi .hint{font-size:12px;color:var(--muted);margin:0 0 14px;text-align:left}
.dlg-btns{display:flex;gap:10px;justify-content:center}
.dlg-btns button{min-width:110px;padding:10px 16px;border-radius:12px;font-size:15px;font-weight:600;
  border:1px solid var(--line);background:var(--bg);color:var(--text)}
.dlg-btns button.yes{background:var(--green);border-color:var(--green);color:#fff}
.forget{display:block;margin:12px auto 0;padding:6px 10px;color:var(--red);font-size:14px;font-weight:600}
.forget[hidden]{display:none}
.toast{position:fixed;left:50%;bottom:28px;transform:translateX(-50%) translateY(20px);background:var(--text);
  color:var(--bg);padding:10px 18px;border-radius:20px;font-size:14px;opacity:0;transition:.25s;pointer-events:none;z-index:20}
.toast.show{opacity:1;transform:translateX(-50%)}
.toast.err{background:var(--red);color:#fff}

/* смена языка: текст гаснет за 0.25 с и проявляется за 0.25 с */
[data-t],#next,#date,.day,#pickTitle,#fwText,#wifiSt,#wifiHint{transition:opacity .25s ease}
/* время и длительность в плашке гаснут вместе; цветовые переходы плашки (выделение красным) сохраняем */
.chip .ct,.chip .cd{transition:opacity .25s ease,background-color .15s,color .15s,border-color .15s}
.lang-out [data-t],.lang-out #next,.lang-out #date,.lang-out .day,.lang-out .chip .ct,.lang-out .chip .cd,
.lang-out #pickTitle,.lang-out #fwText,.lang-out #wifiSt,.lang-out #wifiHint{opacity:0}
/* смена темы: все цвета перетекают за 0.5 с */
html.theme-anim,html.theme-anim body,html.theme-anim *,html.theme-anim *::before,html.theme-anim *::after{
  transition:background-color .5s ease,color .5s ease,border-color .5s ease,box-shadow .5s ease,fill .5s ease,stroke .5s ease,opacity .5s ease!important}

@media(max-width:380px){.clock .time{font-size:30px}.next b{font-size:17px}.next{font-size:11px}.icon-btn{width:34px;height:34px}}

/* ---------- Заставка (4,5 с): зёрнышко падает в центр и вырастает в цветок ---------- */
.splash{position:fixed;inset:0;z-index:100;background:var(--grad-light);overflow:hidden;
  animation:splashOut 2s ease 2.5s forwards}
.splash .seed{position:absolute;left:50%;top:50%;width:11px;height:15px;margin:-15px 0 0 -5.5px;
  border-radius:50% 50% 50% 50%/62% 62% 38% 38%;background:var(--green-dark);
  animation:seedFall .9s cubic-bezier(.55,0,1,.45) both,seedLand .35s ease-out .9s forwards}
.splash svg{position:absolute;left:50%;top:50%;width:160px;height:213px;margin:-133px 0 0 -80px;overflow:visible}
.splash .pot{fill:none;stroke:var(--muted);stroke-width:2.5;stroke-linecap:round;stroke-linejoin:round;
  stroke-dasharray:1;stroke-dashoffset:1;opacity:0;animation:draw .5s ease-out .95s forwards}
.splash .stem{fill:none;stroke:var(--green);stroke-width:3;stroke-linecap:round;
  stroke-dasharray:1;stroke-dashoffset:1;opacity:0;animation:draw .7s ease-out 1.15s forwards}
.splash .leaf{fill:var(--green);transform:scale(0);animation:leafGrow .45s cubic-bezier(.3,1.6,.6,1) forwards}
.splash .leaf.l2{fill:var(--green-dark)}
.splash .plant{transform-origin:60px 100px;transform-box:view-box;animation:sway 1s ease-in-out 2.1s}
.splash .name{position:absolute;left:0;right:0;top:50%;margin-top:72px;text-align:center;font-size:13px;
  font-weight:600;letter-spacing:3px;text-transform:uppercase;color:var(--muted);opacity:0;
  animation:fadeUp .4s ease 1.9s forwards}
@keyframes seedFall{from{transform:translateY(calc(-50vh - 24px)) rotate(-160deg)}to{transform:none}}
@keyframes seedLand{0%{transform:none}40%{transform:scale(1.35,.65)}100%{transform:scale(.4);opacity:0}}
/* скругленный конец линии нулевой длины виден точкой — до старта линия скрыта */
@keyframes draw{from{stroke-dashoffset:1;opacity:1}to{stroke-dashoffset:0;opacity:1}}
@keyframes leafGrow{to{transform:scale(1)}}
@keyframes sway{0%,100%{transform:none}35%{transform:rotate(-3deg)}70%{transform:rotate(2deg)}}
@keyframes fadeUp{from{opacity:0;transform:translateY(6px)}to{opacity:1;transform:none}}
:root[data-theme="dark"] .splash{background:var(--grad-dark)}
@keyframes splashOut{to{opacity:0;visibility:hidden}}
@media(prefers-reduced-motion:reduce){.splash{display:none}}
/* листики, разлетающиеся от кнопки «Сохранить» */
.burst-leaf{position:fixed;width:26px;height:26px;margin:-13px 0 0 -13px;pointer-events:none;z-index:30;color:var(--green)}
.burst-leaf.l2{color:var(--green-dark)}
.burst-leaf svg{display:block;width:100%;height:100%}

/* ---------- Наведение (перенесено из index.html): увеличение + блик-полоса слева направо ---------- */
.icon-btn,.pump .dot,.add,.chip,.save button,.pill{position:relative;overflow:hidden;--shine:rgba(0,0,0,.06)}
:root[data-theme="dark"] :is(.icon-btn,.pump .dot){--shine:rgba(255,255,255,.08)}
.pump.sel .dot,.add,.chip,.save button,.pill{--shine:rgba(255,255,255,.35)}  /* на зелёном блик светлый */
.icon-btn{transition:transform .2s ease,box-shadow .2s ease}
.add{transition:transform .2s ease,box-shadow .2s ease,opacity .2s}
.chip,.pill{transition:transform .2s ease,box-shadow .2s ease}
.save button{transition:background-color .15s,box-shadow .2s ease,opacity .25s,transform .2s ease}
:is(.icon-btn,.pump .dot,.add,.chip,.save button,.pill)::after{content:"";position:absolute;top:-50%;left:-30px;width:14px;height:200%;
  background:var(--shine);transform:rotate(35deg);pointer-events:none;transition:left 550ms cubic-bezier(.19,1,.22,1)}
.save button::after{width:50px;left:-75px}  /* большая кнопка — полоса шире, как у карточек */
@media(hover:hover){  /* только мышь: на телефоне «залипшее» наведение после касания не нужно */
  .icon-btn:hover{transform:scale(1.08);box-shadow:0 4px 12px rgba(0,0,0,.14)}
  .pump:hover .dot{transform:scale(1.08)}
  .add:not(:disabled):hover{transform:scale(1.08);box-shadow:0 4px 14px rgba(52,199,89,.5)}
  .chip:hover{transform:scale(1.06);box-shadow:0 3px 10px rgba(0,0,0,.12)}
  .pill:hover{transform:scale(1.06);box-shadow:0 4px 14px rgba(52,199,89,.45)}
  .save button:not(:disabled):hover{transform:scale(1.04)}
  :is(.icon-btn,.chip,.pill):hover::after,.pump:hover .dot::after,
  :is(.add,.save button):not(:disabled):hover::after{left:120%}
}
/* телефон: тот же эффект по касанию (увеличение + блик), без наведения */
.chip.tap,.add.tap,.pill.tap{animation:tapPop .55s ease}
.save button.tap{animation:tapPopSave .55s ease}
.pump .dot.tap{animation:tapPop .55s ease}
:is(.chip,.add,.pump .dot,.pill).tap::after{animation:shineSweep 550ms cubic-bezier(.19,1,.22,1)}
.save button.tap::after{animation:shineSweepWide 550ms cubic-bezier(.19,1,.22,1)}
@keyframes tapPop{0%{transform:none}35%{transform:scale(1.08)}100%{transform:none}}
@keyframes tapPopSave{0%{transform:none}35%{transform:scale(1.04)}100%{transform:none}}
@keyframes shineSweep{from{left:-30px}to{left:120%}}
@keyframes shineSweepWide{from{left:-75px}to{left:120%}}
@media(prefers-reduced-motion:reduce){
  :is(.icon-btn,.pump .dot,.add,.chip,.save button,.pill){transition:none}
  :is(.icon-btn,.pump .dot,.add,.chip,.save button,.pill)::after{transition:none}
  .icon-btn:hover,.pump:hover .dot,.add:hover,.chip:hover,.save button:hover,.pill:hover{transform:none}
}

/* ---------- Свечение блоков (перенесено из fw_update.html) ----------
   Цвет — RGB-тройка --c. Блоки (карточки помп и расписания, плашка обновления) светятся зелёным
   в обеих темах — как карточки со шкалой; кнопки темы и языка — белым неоном только в тёмной теме. */
:root[data-theme="dark"]{--glow:48,209,88}
.card,.fwbar{--c:var(--glow)}
.icon-btn{--c:255,255,255}
/* светлая тема: свечение цветом блока */
:root[data-theme="light"] :is(.card,.fwbar){border:1px solid rgba(var(--c),.45);
  box-shadow:0 0 6px rgba(var(--c),.3),0 0 16px rgba(var(--c),.2)}
/* тёмная тема: неон — внешнее свечение в два слоя и лёгкое внутреннее */
:root[data-theme="dark"] :is(.card,.fwbar){border:1px solid rgba(var(--c),.35);
  box-shadow:0 0 6px rgba(var(--c),.25),0 0 18px rgba(var(--c),.18),inset 0 0 10px rgba(var(--c),.06)}
:root[data-theme="dark"] .icon-btn{border:1px solid rgba(var(--c),.35);text-shadow:0 0 6px rgba(var(--c),.8);
  box-shadow:0 0 6px rgba(var(--c),.25),0 0 18px rgba(var(--c),.18),inset 0 0 10px rgba(var(--c),.06)}
:root[data-theme="dark"] .icon-btn svg{filter:drop-shadow(0 0 4px rgba(var(--c),.8))}
.fwbar.err{--c:255,59,48}
/* кнопка «Сохранить»: зелёное свечение, пока есть что сохранять; неактивная — без свечения */
.save button{--c:var(--glow)}
:root[data-theme="light"] .save button:not(:disabled){box-shadow:0 0 8px rgba(var(--c),.4),0 0 20px rgba(var(--c),.25)}
:root[data-theme="dark"] .save button:not(:disabled){box-shadow:0 0 8px rgba(var(--c),.45),0 0 24px rgba(var(--c),.3)}
@media(hover:hover){
  :root[data-theme="light"] .save button:not(:disabled):hover{box-shadow:0 0 10px rgba(var(--c),.55),0 0 28px rgba(var(--c),.35)}
  :root[data-theme="dark"] .save button:not(:disabled):hover{box-shadow:0 0 10px rgba(var(--c),.6),0 0 32px rgba(var(--c),.42)}
}
/* иконки помп: с расписанием и выбранная — зелёным; без расписания — белым неоном в тёмной теме.
   Только внешнее свечение, слабее, чем у карточек; внутри кружка и у иконки растения свечения нет. */
.pump .dot{--c:255,255,255;transition:background-color .3s ease,border-color .3s ease,color .3s ease,transform .2s ease,box-shadow .3s ease}
:is(.pump.has,.pump.sel) .dot{--c:var(--glow)}
:root[data-theme="light"] :is(.pump.has,.pump.sel) .dot{box-shadow:0 0 4px rgba(var(--c),.18),0 0 10px rgba(var(--c),.12)}
:root[data-theme="light"] .pump.sel .dot{box-shadow:0 0 5px rgba(var(--c),.28),0 0 12px rgba(var(--c),.18)}
:root[data-theme="dark"] .pump .dot{box-shadow:0 0 4px rgba(var(--c),.15),0 0 10px rgba(var(--c),.1)}
:root[data-theme="dark"] .pump:not(.has):not(.sel) .dot{border-color:rgba(var(--c),.35)}
:root[data-theme="dark"] .pump.sel .dot{box-shadow:0 0 5px rgba(var(--c),.3),0 0 12px rgba(var(--c),.2)}
@media(hover:hover){  /* при наведении свечение усиливается */
  :root[data-theme="light"] :is(.card,.fwbar):hover{box-shadow:0 0 8px rgba(var(--c),.45),0 0 24px rgba(var(--c),.3)}
  .pump:hover .dot{box-shadow:0 0 6px rgba(var(--c),.3),0 0 14px rgba(var(--c),.2)!important}
  :root[data-theme="light"] .pump:not(.has):not(.sel):hover .dot{--c:142,142,147}  /* белое на светлом не видно */
  :root[data-theme="dark"] :is(.card,.fwbar,.icon-btn):hover{
    box-shadow:0 0 8px rgba(var(--c),.45),0 0 28px rgba(var(--c),.32),inset 0 0 14px rgba(var(--c),.1)}
}
</style>
</head>
<body>
<div class="splash" id="splash" aria-hidden="true">
  <div class="seed"></div>
  <svg viewBox="0 0 120 160">
    <path class="pot" pathLength="1" d="M33 100h54M38 100l4.5 36a3 3 0 0 0 3 2.6h29a3 3 0 0 0 3-2.6L82 100"/>
    <g class="plant">
      <path class="stem" pathLength="1" d="M60 100c0-14-2-24 0-46"/>
      <g transform="translate(60 92) rotate(200)"><path class="leaf" style="animation-delay:1.45s" d="M0 0c6-9 19-10 26-4C19 3 7 4 0 0z"/></g>
      <g transform="translate(60 84) rotate(-22)"><path class="leaf l2" style="animation-delay:1.6s" d="M0 0c6-9 19-10 26-4C19 3 7 4 0 0z"/></g>
      <g transform="translate(59 73) rotate(212)"><path class="leaf l2" style="animation-delay:1.75s" d="M0 0c5-7 15-8 20-3C15 2 5 3 0 0z"/></g>
      <g transform="translate(60 65) rotate(-32)"><path class="leaf" style="animation-delay:1.9s" d="M0 0c5-7 15-8 20-3C15 2 5 3 0 0z"/></g>
      <g transform="translate(60 55) rotate(-62)"><path class="leaf" style="animation-delay:2.05s" d="M0 0c3-5 10-6 13-2C10 1 3 2 0 0z"/></g>
      <g transform="translate(60 55) rotate(242)"><path class="leaf l2" style="animation-delay:2.1s" d="M0 0c3-5 10-6 13-2C10 1 3 2 0 0z"/></g>
    </g>
  </svg>
  <div class="name">PlantStation</div>
</div>
<div class="wrap">

  <header class="top">
    <div class="next" id="next">
      <span data-t="next"></span>
      <b class="num" id="nextTime">--:--</b>
      <span class="pumpline" id="nextPump"></span>
    </div>
    <div class="clock">
      <div class="brand">PlantStation</div>
      <div class="time num" id="clock">--:--</div>
      <div class="date" id="date">&nbsp;</div>
      <div class="bat num" id="bat" hidden></div>
    </div>
    <div class="actions">
      <button class="icon-btn" id="setBtn" aria-label="Settings"></button>
      <button class="icon-btn" id="langBtn" aria-label="Language"></button>
      <button class="icon-btn" id="themeBtn" aria-label="Theme"></button>
    </div>
  </header>

  <div class="fwbar" id="fwBar" hidden><span id="fwText"></span><button class="pill" id="fwBtn" data-t="install"></button></div>

  <section class="card pump-card">
    <h2 class="sec-title" data-t="pumpTitle"></h2>
    <div class="pumps fade-x" id="pumps"></div>
  </section>

  <section class="card" id="card">
    <h2 data-t="weekdays"></h2>
    <div class="days" id="days"></div>
    <div class="hint" data-t="hint"></div>
  </section>

  <section class="save"><button id="saveBtn" disabled data-t="save"></button></section>
  <div class="ver" id="fwVer"></div>
</div>

<div class="modal" id="modal">
  <div class="sheet">
    <div class="sheet-head">
      <button class="cancel" id="pickCancel" data-t="cancel"></button>
      <b id="pickTitle"></b>
      <button id="pickOk" data-t="add"></button>
    </div>
    <div class="picker">
      <div class="pgroup">
        <div class="ptitle" data-t="trigger"></div>
        <div class="pwheels">
          <div class="wheel num" id="wheelH"></div>
          <div class="colon">:</div>
          <div class="wheel num" id="wheelM"></div>
        </div>
      </div>
      <div class="pgroup">
        <div class="ptitle" data-t="duration"></div>
        <div class="pwheels">
          <div class="wheel num" id="wheelS"></div>
          <div class="unit" data-t="sec"></div>
        </div>
      </div>
    </div>
  </div>
</div>
<div class="modal" id="setModal">
  <div class="sheet wifi">
    <h3 data-t="setTitle"></h3>
    <div class="srows">
      <button class="srow" id="rowWifi" type="button"><span class="si" id="icoWifi"></span>
        <span class="sx"><b data-t="setWifi"></b><span id="rowWifiSt"></span></span><span class="chev">›</span></button>
      <button class="srow" id="rowTg" type="button"><span class="si" id="icoTg"></span>
        <span class="sx"><b data-t="setTg"></b><span id="rowTgSt"></span></span><span class="chev">›</span></button>
      <button class="srow" id="rowAp" type="button"><span class="si" id="icoAp"></span>
        <span class="sx"><b data-t="setAp"></b><span id="rowApSt"></span></span><span class="chev">›</span></button>
      <div class="srow"><span class="si" id="icoTz"></span>
        <span class="sx"><b data-t="setTz"></b><span id="rowTzSt"></span></span><select id="tzSel" aria-label="Time zone"></select></div>
      <div class="tzhint" id="tzHint" hidden></div>
      <div class="srow"><span class="si" id="icoRot"></span>
        <span class="sx"><b data-t="setRot"></b><span data-t="setRotSub"></span></span>
        <div class="seg"><button type="button" id="rot0" data-t="rotNormal"></button><button type="button" id="rot2">180°</button></div></div>
    </div>
    <div class="dlg-btns"><button id="setClose" type="button" data-t="close"></button></div>
  </div>
</div>

<div class="modal" id="tgModal">
  <form class="sheet wifi" id="tgForm" autocomplete="off" novalidate>
    <h3 data-t="setTg"></h3>
    <p class="wst" id="tgSt"></p>
    <div class="fld"><span data-t="tgToken"></span>
      <div class="row"><input id="tgToken" type="password" maxlength="64" autocapitalize="off" spellcheck="false" autocomplete="off">
        <button class="ico" id="tgEye" type="button" aria-label="Show token"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"/><circle cx="12" cy="12" r="3"/></svg></button></div></div>
    <div class="fld"><span data-t="tgChat"></span>
      <div class="row"><input id="tgChat" inputmode="numeric" maxlength="20" autocapitalize="off" spellcheck="false"></div></div>
    <p class="hint" data-t="tgHint"></p>
    <div class="dlg-btns"><button class="yes" type="submit" data-t="save"></button><button id="tgCancel" type="button" data-t="cancel"></button></div>
    <button class="forget" id="tgOff" type="button" data-t="tgOffBtn"></button>
  </form>
</div>

<div class="modal" id="apModal">
  <form class="sheet wifi" id="apForm" autocomplete="off" novalidate>
    <h3 data-t="setAp"></h3>
    <p class="wst" id="apSsid"></p>
    <div class="fld"><span data-t="apNewPass"></span>
      <div class="row"><input id="apPass" type="password" maxlength="63" autocapitalize="off" spellcheck="false" autocomplete="new-password">
        <button class="ico" id="apEye" type="button" aria-label="Show password"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"/><circle cx="12" cy="12" r="3"/></svg></button></div></div>
    <p class="warnbox" id="apWarn"></p>
    <div class="dlg-btns"><button class="yes" type="submit" data-t="save"></button><button id="apCancel" type="button" data-t="cancel"></button></div>
  </form>
</div>

<div class="modal" id="wifiModal">
  <form class="sheet wifi" id="wifiForm" autocomplete="off" novalidate>
    <h3 data-t="wifiTitle"></h3>
    <p class="wst" id="wifiSt"></p>
    <div class="fld"><span data-t="wifiSsid"></span>
      <div class="row"><input id="wifiSsid" maxlength="32" autocapitalize="off" autocorrect="off" spellcheck="false">
        <button class="ico" id="wifiScan" type="button" aria-label="Scan"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M21 12a9 9 0 1 1-2.64-6.36M21 3v6h-6"/></svg></button></div>
      <ul class="nets" id="wifiNets"></ul></div>
    <div class="fld"><span data-t="wifiPass"></span>
      <div class="row"><input id="wifiPass" type="password" maxlength="63" autocapitalize="off" spellcheck="false" autocomplete="new-password">
        <button class="ico" id="wifiEye" type="button" aria-label="Show password"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"/><circle cx="12" cy="12" r="3"/></svg></button></div></div>
    <p class="hint" id="wifiHint"></p>
    <div class="dlg-btns"><button class="yes" type="submit" data-t="save"></button><button id="wifiCancel" type="button" data-t="cancel"></button></div>
    <button class="forget" id="wifiForget" type="button" data-t="wifiForget"></button>
  </form>
</div>
<div class="toast" id="toast"></div>

<script>
(function(){
"use strict";
var T={
 en:{next:"Next watering",weekdays:"Weekdays",save:"Save",cancel:"Cancel",add:"Add",pump:"Pump",pumpTitle:"Pump",install:"Install",wifiTitle:"Home Wi-Fi network",wifiSsid:"Network",wifiPass:"Password",
   wifiHint:"Stored in PlantStation memory. If this page is open over the home network, the connection may drop after the change — then join the “%ap” network (%ip).",
   wifiOk:"Connected to “%s” · %ip",wifiConnecting:"Connecting to “%s”…",wifiNoSsid:"Network “%s” not found",
   wifiFail:"Could not connect to “%s” — check the password",wifiNone:"No network set",
   wifiScanning:"Searching…",wifiScanFail:"Search failed — type the name manually",wifiEmpty:"No networks found",
   wifiBadSsid:"Enter the network name",wifiBadPass:"Password must be 8–63 characters (or empty for an open network)",
   wifiSaved:"Saved, connecting to “%s”",
   setTitle:"Settings",setWifi:"Home Wi-Fi",setTg:"Telegram bot",setAp:"Access point",setTz:"Time zone",setRot:"Display",
   setRotSub:"image orientation",rotNormal:"Normal",close:"Close",setSaved:"Saved",
   tgOk:"Connected as @%s",tgOkNoName:"Connected",tgConnecting:"Connecting…",tgBad:"Invalid token",tgNoNet:"No connection to Telegram",
   tgOff:"Bot is off",tgToken:"Bot token",tgChat:"Chat ID (0 — reply to everyone)",tgKeep:"leave empty to keep the current one",
   tgHint:"Get a token from @BotFather in Telegram. Your chat ID is shown by @userinfobot.",tgOffBtn:"Turn the bot off",
   tgOffQ:"Turn the Telegram bot off? Notifications and commands will stop.",tgBadToken:"The token looks like 123456789:AAE…",
   tgBadChat:"Chat ID must be a number",tgNeedToken:"Enter the bot token",tgSavedOff:"Bot turned off",
   apSsid:"Network “%s”",apNewPass:"New password",apBad:"Password must be 8–63 characters",
   apWarn:"After saving, the controller restarts its access point: devices connected to “%s” will disconnect. Reconnect with the new password.",
   apSaved:"Password changed. Reconnect to “%s” with the new password",apSet:"Password set",
   tzCustom:"Other: %s",tzPhone:"Your phone: %s.",tzApply:"Use it",wifiForget:"Forget network",wifiForgot:"Network forgotten",
   wifiForgetQ:"Forget “%s”? PlantStation will stay an access point only: no time sync, Telegram or updates until you set a network again.",
   reset:"Reset",resetQ:"Remove all watering times of all pumps? The change applies after “Save”.",fwNew:"Firmware v%s is available",
   fwInstalling:"Installing v%s, PlantStation will restart…",fwFailed:"Update to v%s failed",
   fwConfirm:"Install firmware v%s? The controller will restart.",
   today:"today",tomorrow:"tomorrow",none:"No schedule",trigger:"Start time",duration:"Duration",sec:"s",updated:"Duration updated",
   hint:"Tap a time twice to remove it",saved:"Schedule saved",saveErr:"Save failed",
   offline:"No connection",full:"Too many times for this day",
   watering:"watering",left:"s left",unsaved:"Unsaved changes will be lost",
   days:["M","T","W","T","F","S","S"],
   short:["Mon","Tue","Wed","Thu","Fri","Sat","Sun"],
   long:["Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"],
   months:["Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"]},
 ru:{next:"Следующий полив",weekdays:"Дни недели",save:"Сохранить",cancel:"Отмена",add:"Добавить",pump:"Помпа",pumpTitle:"Помпа",install:"Установить",wifiTitle:"Домашняя сеть Wi-Fi",wifiSsid:"Сеть",wifiPass:"Пароль",
   wifiHint:"Сохраняется в памяти PlantStation. Если страница открыта через домашнюю сеть, после смены связь может пропасть — тогда подключитесь к сети «%ap» (%ip).",
   wifiOk:"Подключено к «%s» · %ip",wifiConnecting:"Подключаюсь к «%s»…",wifiNoSsid:"Сеть «%s» не найдена",
   wifiFail:"Не удалось подключиться к «%s» — проверьте пароль",wifiNone:"Сеть не задана",
   wifiScanning:"Ищу сети…",wifiScanFail:"Не удалось найти сети — введите имя вручную",wifiEmpty:"Сетей не найдено",
   wifiBadSsid:"Введите имя сети",wifiBadPass:"Пароль — от 8 до 63 символов (или пустой для открытой сети)",
   wifiSaved:"Сохранено, подключаюсь к «%s»",
   setTitle:"Настройки",setWifi:"Домашняя сеть",setTg:"Telegram-бот",setAp:"Точка доступа",setTz:"Часовой пояс",setRot:"Дисплей",
   setRotSub:"ориентация изображения",rotNormal:"Обычно",close:"Закрыть",setSaved:"Сохранено",
   tgOk:"На связи как @%s",tgOkNoName:"На связи",tgConnecting:"Подключается…",tgBad:"Неверный токен",tgNoNet:"Нет связи с Telegram",
   tgOff:"Бот выключен",tgToken:"Токен бота",tgChat:"ID чата (0 — отвечать всем)",tgKeep:"оставьте пустым, чтобы не менять",
   tgHint:"Токен выдаёт @BotFather в Telegram. Свой ID чата можно узнать у @userinfobot.",tgOffBtn:"Выключить бота",
   tgOffQ:"Выключить Telegram-бота? Уведомления и команды перестанут работать.",tgBadToken:"Токен выглядит так: 123456789:AAE…",
   tgBadChat:"ID чата — это число",tgNeedToken:"Введите токен бота",tgSavedOff:"Бот выключен",
   apSsid:"Сеть «%s»",apNewPass:"Новый пароль",apBad:"Пароль — от 8 до 63 символов",
   apWarn:"После сохранения контроллер перезапустит точку доступа: устройства, подключённые к «%s», отключатся. Подключитесь заново с новым паролем.",
   apSaved:"Пароль изменён. Подключитесь к «%s» с новым паролем",apSet:"Пароль задан",
   tzCustom:"Другой: %s",tzPhone:"На телефоне: %s.",tzApply:"Применить",wifiForget:"Забыть сеть",wifiForgot:"Сеть забыта",
   wifiForgetQ:"Забыть сеть «%s»? PlantStation останется только точкой доступа: без синхронизации времени, Telegram и обновлений, пока не зададите сеть снова.",
   reset:"Сброс",resetQ:"Удалить все времена полива у всех помп? Изменение применится после «Сохранить».",fwNew:"Доступна прошивка v%s",
   fwInstalling:"Устанавливаю v%s, контроллер перезагрузится…",fwFailed:"Не удалось установить v%s",
   fwConfirm:"Установить прошивку v%s? Контроллер перезагрузится.",
   today:"сегодня",tomorrow:"завтра",none:"Нет расписания",trigger:"Время срабатывания",duration:"Длительность",sec:"с",updated:"Длительность обновлена",
   hint:"Нажмите на время дважды, чтобы удалить",saved:"Расписание сохранено",saveErr:"Ошибка сохранения",
   offline:"Нет связи",full:"Слишком много времён в этот день",
   watering:"поливает",left:"с осталось",unsaved:"Несохранённые изменения пропадут",
   days:["П","В","С","Ч","П","С","В"],
   short:["Пн","Вт","Ср","Чт","Пт","Сб","Вс"],
   long:["Понедельник","Вторник","Среда","Четверг","Пятница","Суббота","Воскресенье"],
   months:["янв","фев","мар","апр","мая","июн","июл","авг","сен","окт","ноя","дек"]}
};
var PUMPS=10, DAYS=7, ITEM=40;
var DUR_ALL=(function(){var a=[],i;for(i=1;i<=30;i++)a.push(i);for(i=35;i<=60;i+=5)a.push(i);
  for(i=70;i<=120;i+=10)a.push(i);for(i=150;i<=300;i+=30)a.push(i);return a})();

function $(id){return document.getElementById(id)}
function store(k,v){try{if(v===undefined)return localStorage.getItem(k);localStorage.setItem(k,v)}catch(e){return null}}
function pad(n){return (n<10?"0":"")+n}
function fmt(m){return pad(Math.floor(m/60))+":"+pad(m%60)}
function clone(o){return JSON.parse(JSON.stringify(o))}

var lang=store("ps_lang")||((navigator.language||"en").toLowerCase().indexOf("ru")===0?"ru":"en");
var theme=store("ps_theme")||(window.matchMedia&&matchMedia("(prefers-color-scheme: dark)").matches?"dark":"light");
var saved=null, cur=null, maxPerDay=12, durVals=DUR_ALL, defDur=10;
var sel=0, armed=null, state=null, base=null, baseAt=0, online=true, timeSent=false, pickDay=0, lastPick=null, lastDur=null;
// cur.pumps[p].days[d] = [[минуты, секунды], ...] по возрастанию времени

/* ---------- тема и язык ---------- */
var SUN='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="4.5"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/></svg>';
var MOON='<svg viewBox="0 0 24 24" fill="currentColor"><path d="M21 12.8A9 9 0 1 1 11.2 3a7 7 0 0 0 9.8 9.8z"/></svg>';
var GLOBE='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3c2.5 2.6 3.8 5.6 3.8 9s-1.3 6.4-3.8 9M12 3C9.5 5.6 8.2 8.6 8.2 12s1.3 6.4 3.8 9"/></svg>';
var PLUS='<svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"><path d="M8 2.5v11M2.5 8h11"/></svg>';
var DROP='<svg viewBox="0 0 48 48" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">'+
  '<path d="M19 6.5H6.5a1 1 0 0 0-1 1v6a1 1 0 0 0 1 1H19M29 6.5h12.5a1 1 0 0 1 1 1v6a1 1 0 0 1-1 1H29"/>'+
  '<path d="M19 4h10v12l-2.4 2.6h-5.2L19 16z"/>'+
  '<path d="M24 22.2c-1.7 2.1-3 3.8-3 5.2a3 3 0 0 0 6 0c0-1.4-1.3-3.1-3-5.2z" fill="currentColor" stroke="none"/>'+
  '<path d="M24.4 46c0-3.2-.3-5.4-1.2-7.4"/>'+
  '<path d="M23.2 38.6c-6.8.2-11.3-3.3-12.2-8.9 6.1-.2 10.7 3 12.2 8.9z"/><path d="M23.2 38.6l-7.4-5.6"/>'+
  '<path d="M24.6 40.6c7 0 11.8-3.9 12.4-10 -6.4 0-11 3.7-12.4 10z"/><path d="M24.6 40.6l7.6-6.2"/></svg>';

function applyTheme(){
  document.documentElement.setAttribute("data-theme",theme);
  $("themeBtn").innerHTML=theme==="dark"?SUN:MOON;
}
function applyLang(){
  document.documentElement.lang=lang;
  var els=document.querySelectorAll("[data-t]");
  for(var i=0;i<els.length;i++)els[i].textContent=T[lang][els[i].getAttribute("data-t")];
  $("langBtn").title=lang==="en"?"Русский":"English";
  render();renderState();tick();
  if($("wifiNets").querySelector(".msg"))$("wifiNets").innerHTML="";
}
var root=document.documentElement, themeTimer=0, langBusy=false;
$("themeBtn").onclick=function(){
  root.classList.add("theme-anim");  // переход цветов 0.5 с только на время переключения
  theme=theme==="dark"?"light":"dark";store("ps_theme",theme);applyTheme();
  clearTimeout(themeTimer);themeTimer=setTimeout(function(){root.classList.remove("theme-anim")},550);
};
$("langBtn").onclick=function(){
  if(langBusy)return;langBusy=true;
  var g=this.querySelector("svg");  // глобус делает полный оборот за то же время, что и смена языка
  if(g&&g.animate&&!(window.matchMedia&&matchMedia("(prefers-reduced-motion: reduce)").matches))
    g.animate([{transform:"rotate(0)"},{transform:"rotate(360deg)"}],{duration:500,easing:"ease-in-out"});
  root.classList.add("lang-out");  // 0.25 с текст гаснет …
  setTimeout(function(){
    lang=lang==="en"?"ru":"en";store("ps_lang",lang);applyLang();
    void root.offsetWidth;  // новые элементы сначала отрисуются прозрачными
    root.classList.remove("lang-out");  // … и 0.25 с проявляется на новом языке
    setTimeout(function(){langBusy=false},250);
  },250);
};

/* ---------- отрисовка расписания ---------- */
function isDirty(){return saved&&cur&&JSON.stringify(saved.pumps)!==JSON.stringify(cur.pumps)}
function today(){if(!base)return -1;var d=new Date(base).getUTCDay();return (d+6)%7}

function render(){
  var t=T[lang], i, d, html, pb=$("pumps").children;
  for(i=0;i<PUMPS;i++){
    var has=cur&&cur.pumps[i].days.some(function(x){return x.length});
    pb[i].classList.toggle("sel",i===sel);
    pb[i].classList.toggle("has",!!has);
    pb[i].classList.toggle("run",!!(state&&state.running===i+1));
    pb[i].setAttribute("aria-label",t.pump+" "+(i+1));
  }

  var anyHas=cur&&cur.pumps.some(function(p){return p.days.some(function(x){return x.length})});
  $("resetBtn").disabled=!anyHas;  // нечего сбрасывать — кнопка бледная
  var td=today();
  html="";
  for(d=0;d<DAYS;d++){
    var list=cur?cur.pumps[sel].days[d]:[];
    html+='<div class="drow"><div class="day'+(d===td?" today":"")+'" title="'+t.long[d]+'">'+t.days[d]+'</div><div class="times">';
    if(!list.length)html+='<span class="empty">—</span>';
    for(i=0;i<list.length;i++){
      var m=list[i][0], a=armed&&armed.d===d&&armed.m===m;
      html+='<button class="chip num'+(a?" armed":"")+'" data-d="'+d+'" data-m="'+m+'">'+
        '<span class="ct">'+fmt(m)+'</span><span class="cd">'+(a?"&#x2715;":list[i][1]+t.sec)+'</span></button>';
    }
    html+='</div><button class="add" data-add="'+d+'" aria-label="+ '+t.long[d]+'"'+(cur&&list.length>=maxPerDay?" disabled":"")+'>'+PLUS+'</button></div>';
  }
  var changed=!switching&&setHtml($("days"),html);  // пока старые времена исчезают — таблицу не трогаем
  if(changed&&animateChips){  // при смене помпы времена появляются «волной»
    var chips=$("days").querySelectorAll(".chip,.times .empty");
    for(i=0;i<chips.length;i++){chips[i].style.animationDelay=(i*25)+"ms";chips[i].classList.add("enter")}
  }
  animateChips=false;

  $("saveBtn").disabled=!isDirty();
  updateFades();
}

// Меняем DOM только если содержимое правда изменилось — периодические обновления не сбивают анимации
function setHtml(el,html){if(el._html===html)return false;el._html=html;el.innerHTML=html;return true}

// Плавно подстраивает высоту карточки расписания под новое содержимое
function renderAnimated(){
  var card=$("card"), from=card.offsetHeight;
  card.style.height="";
  render();
  var to=card.offsetHeight;
  if(from===to)return;
  card.style.height=from+"px";
  void card.offsetHeight;
  card.style.height=to+"px";
  clearTimeout(card._t);card._t=setTimeout(function(){card.style.height=""},320);
}
var animateChips=false, switching=false;

// Эффект касания на телефоне (на компьютере работает наведение)
var touchUI=window.matchMedia&&matchMedia("(hover: none)").matches;
var calmUI=window.matchMedia&&matchMedia("(prefers-reduced-motion: reduce)").matches;
function tapFx(el){
  if(!el||!touchUI||calmUI)return;
  el.classList.remove("tap");void el.offsetWidth;el.classList.add("tap");  // перезапуск при повторном касании
  clearTimeout(el._tap);el._tap=setTimeout(function(){el.classList.remove("tap")},600);
}

// Смена помпы: подсветка — сразу, старые времена плавно исчезают, затем появляются новые
function selectPump(np){
  sel=np;armed=null;
  var pb=$("pumps").children, i;
  for(i=0;i<pb.length;i++)pb[i].classList.toggle("sel",i===sel);
  scrollPumpIntoView(sel);
  if(switching)return;  // уже идёт исчезновение — по его окончании покажем последнюю выбранную помпу
  var old=$("days").querySelectorAll(".chip,.times .empty");
  for(i=0;i<old.length;i++){
    old[i].classList.remove("enter");
    old[i].style.animationDelay=(i*20)+"ms";
    old[i].classList.add("leave");
  }
  switching=true;
  setTimeout(function(){
    switching=false;animateChips=true;
    $("days")._html=null;  // старые элементы погашены — перерисовать обязательно, даже если разметка совпадает
    renderAnimated();
  },220+old.length*20);
}

/* ряды шире экрана листаются вбок; затухание у края, за которым есть ещё содержимое */
function updateFade(el){
  el.classList.toggle("fl",el.scrollLeft>2);
  el.classList.toggle("fr",el.scrollLeft+el.clientWidth<el.scrollWidth-2);
}
function updateFades(){updateFade($("pumps"))}
$("pumps").addEventListener("scroll",function(){updateFade($("pumps"))},{passive:true});
window.addEventListener("resize",updateFades);

var RESET_ICON='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M3 12a9 9 0 1 0 3-6.7L3 8"/><path d="M3 3v5h5"/><path d="M9.5 9.5l5 5M14.5 9.5l-5 5"/></svg>';
(function(){  // кнопки помп создаются один раз
  var h="";
  for(var i=0;i<PUMPS;i++)h+='<button class="pump" data-p="'+i+'"><span class="dot">'+DROP+'</span><span class="n">'+(i+1)+'</span></button>';
  h+='<button class="pump reset" id="resetBtn"><span class="dot">'+RESET_ICON+'</span><span class="n" data-t="reset"></span></button>';
  $("pumps").innerHTML=h;
})();
function scrollPumpIntoView(i){
  var row=$("pumps"), b=row.children[i], l=b.offsetLeft-row.offsetLeft;
  var target=l-(row.clientWidth-b.offsetWidth)/2;
  row.scrollTo({left:Math.max(0,target),behavior:"smooth"});
}

document.addEventListener("click",function(e){
  var b=e.target.closest("button");
  if(!b){if(armed){armed=null;render()}return}
  if(b.hasAttribute("data-p")){
    var np=+b.getAttribute("data-p");
    tapFx(b.querySelector(".dot"));
    if(np!==sel)selectPump(np);
    return;
  }
  if(b.hasAttribute("data-m")){
    var d=+b.getAttribute("data-d"), m=+b.getAttribute("data-m");
    if(armed&&armed.d===d&&armed.m===m){
      cur.pumps[sel].days[d]=cur.pumps[sel].days[d].filter(function(x){return x[0]!==m});armed=null;
    }else armed={d:d,m:m};
    render();
    tapFx($("days").querySelector('.chip[data-d="'+d+'"][data-m="'+m+'"]'));  // после перерисовки — новый элемент
    return;
  }
  if(armed&&!b.closest(".sheet")){armed=null;render()}
  if(b.hasAttribute("data-add")){
    var dd=+b.getAttribute("data-add");
    tapFx($("days").querySelector('[data-add="'+dd+'"]'));
    openPicker(dd);
  }
});

/* ---------- барабан: часы, минуты, длительность ---------- */
function range(n){var a=[];for(var i=0;i<n;i++)a.push(i);return a}
var W={H:{el:$("wheelH"),vals:range(24),label:pad},M:{el:$("wheelM"),vals:range(60),label:pad},
       S:{el:$("wheelS"),vals:durVals,label:String}};
function fillWheel(w){w.el.innerHTML=w.vals.map(function(v){return "<div>"+w.label(v)+"</div>"}).join("")}
function wheelIdx(w){return Math.max(0,Math.min(w.vals.length-1,Math.round(w.el.scrollTop/ITEM)))}
function wheelGet(w){return w.vals[wheelIdx(w)]}
function wheelSet(w,v){  // ближайшее значение из списка
  var best=0;for(var i=0;i<w.vals.length;i++)if(Math.abs(w.vals[i]-v)<Math.abs(w.vals[best]-v))best=i;
  w.el.scrollTop=best*ITEM;markWheel(w);
}
function markWheel(w){var v=wheelIdx(w),c=w.el.children;for(var i=0;i<c.length;i++)c[i].className=i===v?"on":""}
Object.keys(W).forEach(function(k){
  var w=W[k],raf=0;fillWheel(w);
  w.el.addEventListener("scroll",function(){if(!raf)raf=requestAnimationFrame(function(){raf=0;markWheel(w)})});
  w.el.addEventListener("click",function(e){var i=[].indexOf.call(w.el.children,e.target);if(i>=0)w.el.scrollTo({top:i*ITEM,behavior:"smooth"})});
});
function openPicker(d){
  pickDay=d;
  $("pickTitle").textContent=T[lang].long[d];
  var m=lastPick;
  if(m===null){m=base?new Date(base).getUTCHours()*60:9*60}
  openModal($("modal"));
  requestAnimationFrame(function(){
    wheelSet(W.H,Math.floor(m/60));wheelSet(W.M,m%60);wheelSet(W.S,lastDur===null?defDur:lastDur);
  });
}
// Закрыть окно с анимацией: класс closing проигрывает исчезновение, потом окно прячется
function closeModal(m){
  if(!m.classList.contains("open")||m.classList.contains("closing"))return;
  if(calmUI){m.classList.remove("open");return}
  m.classList.add("closing");
  m._t=setTimeout(function(){m.classList.remove("open","closing")},250);
}
function openModal(m){clearTimeout(m._t);m.classList.remove("closing");m.classList.add("open")}  // повторное открытие во время закрытия
function closePicker(){closeModal($("modal"))}
$("pickCancel").onclick=closePicker;
$("modal").addEventListener("click",function(e){if(e.target===this)closePicker()});
$("pickOk").onclick=function(){
  var m=wheelGet(W.H)*60+wheelGet(W.M), dur=wheelGet(W.S), l=cur.pumps[sel].days[pickDay];
  var ex=l.filter(function(x){return x[0]===m})[0];
  if(ex){ex[1]=dur;toast(T[lang].updated)}  // такое время уже есть — меняем ему длительность
  else{
    if(l.length>=maxPerDay){toast(T[lang].full,true);return}
    l.push([m,dur]);l.sort(function(a,b){return a[0]-b[0]});
  }
  lastPick=m;lastDur=dur;
  closePicker();render();
};
document.addEventListener("keydown",function(e){
  if(e.key!=="Escape")return;
  var top=["tgModal","apModal","wifiModal","setModal","modal"].filter(function(id){return $(id).classList.contains("open")})[0];
  if(top)closeModal($(top));
});

/* ---------- связь с контроллером ---------- */
function toast(msg,err){
  var el=$("toast");el.textContent=msg;el.className="toast show"+(err?" err":"");
  clearTimeout(el._t);el._t=setTimeout(function(){el.className="toast"+(err?" err":"")},2200);
}
function setOnline(v){online=v;renderState()}

function loadSchedule(data){
  saved=data;maxPerDay=data.maxPerDay||12;defDur=data.defDuration||10;
  var md=data.maxDuration||300, nv=DUR_ALL.filter(function(v){return v<=md});
  if(nv.length!==W.S.vals.length){W.S.vals=durVals=nv;fillWheel(W.S)}
  cur=clone(data);armed=null;render();
}

function fetchSchedule(){
  return fetch("/api/schedule",{cache:"no-store"}).then(function(r){if(!r.ok)throw 0;return r.json()})
    .then(function(d){loadSchedule(d);setOnline(true)}).catch(function(){setOnline(false)});
}

function fetchState(){
  return fetch("/api/state",{cache:"no-store"}).then(function(r){if(!r.ok)throw 0;return r.json()})
    .then(function(s){
      state=s;setOnline(true);
      if(s.timeValid&&s.local){
        var p=s.local.split(/[-T:]/).map(Number);
        base=Date.UTC(p[0],p[1]-1,p[2],p[3],p[4],p[5]);baseAt=Date.now();
      }else{
        base=null;
        if(!timeSent){  // часы контроллера не выставлены — отдаём ему время телефона
          timeSent=true;
          fetch("/api/time",{method:"POST",body:String(Math.floor(Date.now()/1000))}).then(fetchState);
        }
      }
      render();renderState();tick();
    }).catch(function(){setOnline(false)});
}

/* ---------- прошивка: баннер о новой версии ---------- */
function renderFw(){
  var t=T[lang], fw=state&&state.fw, bar=$("fwBar");
  $("fwVer").textContent=fw?"PlantStation v"+fw.v:"";
  if(!fw||(!fw["new"]&&fw.st!=="installing")){bar.hidden=true;return}
  var v=fw["new"]||"";
  bar.hidden=false;
  bar.classList.toggle("err",fw.st==="failed");
  $("fwText").textContent=(fw.st==="installing"?t.fwInstalling:fw.st==="failed"?t.fwFailed:t.fwNew).replace("%s",v);
  $("fwBtn").hidden=fw.st==="installing";
}
$("fwBtn").onclick=function(){
  var fw=state&&state.fw;if(!fw||!fw["new"])return;
  tapFx(this);
  // confirm() замораживает страницу — на телефоне сначала даём проиграть анимации касания
  setTimeout(function(){
    if(!confirm(T[lang].fwConfirm.replace("%s",fw["new"])))return;
    fetch("/api/fw/install",{method:"POST"}).then(function(r){
      if(r.ok){fw.st="installing";renderFw()}else toast(T[lang].saveErr,true);
    }).catch(function(){toast(T[lang].offline,true)});
  },touchUI&&!calmUI?550:0);
};

/* ---------- Wi-Fi: домашняя сеть (как в fw_update.html). Состояние приходит в /api/state, пароль плата не отдаёт ---------- */
var WIFI_ICON='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12.55a11 11 0 0 1 14.08 0M1.42 9a16 16 0 0 1 21.16 0M8.53 16.11a6 6 0 0 1 6.95 0M12 20h.01"/></svg>';
var WIFI_TEXT={ok:"wifiOk",connecting:"wifiConnecting",nossid:"wifiNoSsid",fail:"wifiFail",none:"wifiNone"};
var wifiScanning=false;
function renderWifi(){
  var w=state&&state.wifi;if(!w)return;
  var st=$("wifiSt"), txt=T[lang][WIFI_TEXT[w.st]||"wifiConnecting"].replace("%s",w.ssid||"").replace("%ip",state.sta||"");
  st.textContent=txt;
  st.className="wst"+(w.st==="ok"?" ok":w.st==="nossid"||w.st==="fail"?" bad":"");
  $("wifiForget").hidden=!w.ssid;
  var rs=$("rowWifiSt");rs.textContent=w.st==="ok"?txt.replace(/ · .*$/,""):txt;rs.className=st.className.replace("wst","").trim();
  renderGear();
  var ap=state.ap||{};
  $("wifiHint").textContent=T[lang].wifiHint.replace("%ap",ap.ssid||"PlantStation").replace("%ip",ap.ip||"192.168.4.1");
}
function closeWifi(){closeModal($("wifiModal"))}
$("resetBtn").onclick=function(){
  if(!cur||switching)return;
  tapFx(this.querySelector(".dot"));
  if(!confirm(T[lang].resetQ))return;
  armed=null;
  var old=$("days").querySelectorAll(".chip"), i;
  for(i=0;i<old.length;i++){old[i].classList.remove("enter");old[i].style.animationDelay=(i*20)+"ms";old[i].classList.add("leave")}
  switching=true;  // пока времена гаснут, таблицу не перерисовываем
  setTimeout(function(){
    switching=false;
    cur.pumps.forEach(function(p){p.days=[[],[],[],[],[],[],[]]});  // все помпы
    animateChips=true;$("days")._html=null;renderAnimated();
  },220+old.length*20);
};
function openWifi(){
  $("wifiSsid").value=state&&state.wifi&&state.wifi.ssid||"";
  $("wifiPass").value="";$("wifiPass").type="password";
  renderWifi();
  openModal($("wifiModal"));
  wifiScan();
}

/* ---------- Окно «Настройки» (шестерёнка в шапке) ---------- */
var ICO={
  gear:'<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06A1.65 1.65 0 0 0 4.68 15a1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06A1.65 1.65 0 0 0 9 4.68a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06A1.65 1.65 0 0 0 19.4 9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg>',
  wifi:WIFI_ICON,
  tg:'<svg viewBox="0 0 24 24"><path d="M21.5 4.5 2.8 11.7c-.8.3-.8 1.4 0 1.7l4.6 1.6 1.8 5.5c.2.7 1.1.9 1.6.4l2.6-2.5 4.7 3.5c.6.4 1.4.1 1.6-.6L23 5.8c.2-.9-.7-1.6-1.5-1.3zM9.5 14.6l8.6-7.4-6.9 8.8"/></svg>',
  ap:'<svg viewBox="0 0 24 24"><path d="M12 20v-6"/><circle cx="12" cy="12" r="2"/><path d="M16.24 7.76a6 6 0 0 1 0 8.49M7.76 16.24a6 6 0 0 1 0-8.49M19.07 4.93a10 10 0 0 1 0 14.14M4.93 19.07a10 10 0 0 1 0-14.14"/></svg>',
  tz:'<svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg>',
  rot:'<svg viewBox="0 0 24 24"><rect x="5" y="3" width="14" height="18" rx="2"/><path d="M9 17h6"/></svg>'
};
$("setBtn").innerHTML=ICO.gear;
$("icoWifi").innerHTML=ICO.wifi;$("icoTg").innerHTML=ICO.tg;$("icoAp").innerHTML=ICO.ap;$("icoTz").innerHTML=ICO.tz;$("icoRot").innerHTML=ICO.rot;

// Часовые пояса: IANA (для подсказки по телефону), POSIX TZ (его понимает ESP32), подписи
var TZS=[
 ["Europe/Kaliningrad","EET-2","Калининград","Kaliningrad"],["Europe/Moscow","MSK-3","Москва","Moscow"],
 ["Europe/Minsk","<+03>-3","Минск","Minsk"],["Europe/Istanbul","<+03>-3","Стамбул","Istanbul"],
 ["Europe/Samara","<+04>-4","Самара","Samara"],["Asia/Tbilisi","<+04>-4","Тбилиси","Tbilisi"],
 ["Asia/Yerevan","<+04>-4","Ереван","Yerevan"],["Asia/Baku","<+04>-4","Баку","Baku"],["Asia/Dubai","<+04>-4","Дубай","Dubai"],
 ["Asia/Yekaterinburg","<+05>-5","Екатеринбург","Yekaterinburg"],["Asia/Tashkent","<+05>-5","Ташкент","Tashkent"],
 ["Asia/Almaty","<+05>-5","Алматы","Almaty"],["Asia/Omsk","<+06>-6","Омск","Omsk"],
 ["Asia/Novosibirsk","<+07>-7","Новосибирск","Novosibirsk"],["Asia/Krasnoyarsk","<+07>-7","Красноярск","Krasnoyarsk"],
 ["Asia/Irkutsk","<+08>-8","Иркутск","Irkutsk"],["Asia/Yakutsk","<+09>-9","Якутск","Yakutsk"],
 ["Asia/Vladivostok","<+10>-10","Владивосток","Vladivostok"],["Asia/Magadan","<+11>-11","Магадан","Magadan"],
 ["Asia/Kamchatka","<+12>-12","Камчатка","Kamchatka"],["Europe/Kyiv","EET-2EEST,M3.5.0/3,M10.5.0/4","Киев","Kyiv"],
 ["Europe/Berlin","CET-1CEST,M3.5.0,M10.5.0/3","Берлин, Париж","Berlin, Paris"],
 ["Europe/London","GMT0BST,M3.5.0/1,M10.5.0","Лондон","London"],
 ["America/New_York","EST5EDT,M3.2.0,M11.1.0","Нью-Йорк","New York"],["UTC","UTC0","UTC","UTC"]
];
function tzOffset(posix){var m=/^(?:<[^>]+>|[A-Z]+)([-+]?\d+)/.exec(posix);if(!m)return"";var h=-parseInt(m[1],10);return"UTC"+(h>=0?"+":"")+h}
function tzLabel(e){return e[lang==="ru"?2:3]+" ("+tzOffset(e[1])+")"}
var settings=null;
function renderGear(){
  var w=state&&state.wifi, tg=state&&state.tg, bad=(w&&w.st!=="ok")||(tg&&(tg.st===3||tg.st===4));
  $("setBtn").classList.toggle("off",!!bad);
}
function renderSettings(){
  var t=T[lang];if(!settings)return;
  var tg=state&&state.tg||settings.tg, ts=$("rowTgSt");
  ts.textContent=tgStatusText(tg,settings.tg.token);
  ts.className=!settings.tg.token?"":tg.st===2?"ok":tg.st===3||tg.st===4?"bad":"warn";
  $("rowApSt").textContent="«"+settings.ap.ssid+"»";
  // у нескольких городов одно смещение (Самара, Тбилиси, Ереван…): если совпадает с телефоном — показываем его город
  var phone="";try{phone=Intl.DateTimeFormat().resolvedOptions().timeZone}catch(e){}
  var pe=TZS.filter(function(e){return e[0]===phone})[0], hint=$("tzHint");
  var pick=pe&&pe[1]===settings.tz?TZS.indexOf(pe):-1;
  if(pick<0)TZS.some(function(e,i){if(e[1]===settings.tz){pick=i;return true}});
  var sel=$("tzSel"), h="";
  TZS.forEach(function(e,i){h+='<option value="'+i+'"'+(i===pick?" selected":"")+">"+tzLabel(e)+"</option>"});
  if(pick<0)h='<option value="custom" selected>'+t.tzCustom.replace("%s",settings.tz)+"</option>"+h;
  sel.innerHTML=h;
  $("rowTzSt").textContent=pick>=0?tzOffset(settings.tz):settings.tz;
  // подсказка: пояс телефона, если он из списка и отличается от текущего
  if(pe&&pe[1]!==settings.tz){hint.innerHTML="";hint.appendChild(document.createTextNode(t.tzPhone.replace("%s",tzLabel(pe))+" "));
    var b=document.createElement("button");b.type="button";b.textContent=t.tzApply;b.onclick=function(){saveSettings({tz:pe[1]})};hint.appendChild(b);hint.hidden=false}
  else hint.hidden=true;
  $("rot0").classList.toggle("on",settings.rot!==2);$("rot2").classList.toggle("on",settings.rot===2);
}
function tgStatusText(tg,hasToken){
  var t=T[lang];if(!hasToken||!tg||tg.st===0)return t.tgOff;
  return tg.st===2?(tg.bot?t.tgOk.replace("%s",tg.bot):t.tgOkNoName):tg.st===3?t.tgBad:tg.st===4?t.tgNoNet:t.tgConnecting;
}
function loadSettings(){
  return fetch("/api/settings",{cache:"no-store"}).then(function(r){return r.json()}).then(function(d){settings=d;renderSettings()}).catch(function(){});
}
function saveSettings(params,okMsg){
  return fetch("/api/settings",{method:"POST",headers:{"Content-Type":"application/x-www-form-urlencoded"},body:new URLSearchParams(params).toString()})
    .then(function(r){if(!r.ok)throw 0;return r.json()})
    .then(function(d){settings=d;renderSettings();toast(okMsg||T[lang].setSaved);return true})
    .catch(function(){toast(T[lang].saveErr,true);return false});
}
$("setBtn").onclick=function(){tapFx(this);renderSettings();openModal($("setModal"));loadSettings()};
$("setClose").onclick=function(){closeModal($("setModal"))};
$("setModal").addEventListener("click",function(e){if(e.target===this)closeModal(this)});
$("rowWifi").onclick=openWifi;
$("tzSel").onchange=function(){var v=this.value;if(v!=="custom")saveSettings({tz:TZS[+v][1]})};
$("rot0").onclick=function(){if(settings&&settings.rot!==0)saveSettings({rot:0})};
$("rot2").onclick=function(){if(settings&&settings.rot!==2)saveSettings({rot:2})};

// Telegram-бот
function renderTg(){
  if(!settings)return;
  var t=T[lang], tg=state&&state.tg||settings.tg, st=$("tgSt");
  st.textContent=tgStatusText(tg,settings.tg.token);
  st.className="wst"+(!settings.tg.token?"":tg.st===2?" ok":tg.st===3||tg.st===4?" bad":"");
  $("tgToken").placeholder=settings.tg.token?t.tgKeep:"123456789:AAE…";
  $("tgOff").hidden=!settings.tg.token;
}
$("rowTg").onclick=function(){
  $("tgToken").value="";$("tgToken").type="password";
  $("tgChat").value=settings?settings.tg.chat:"0";
  renderTg();openModal($("tgModal"));
};
$("tgEye").onclick=function(){var p=$("tgToken");p.type=p.type==="password"?"text":"password"};
$("tgCancel").onclick=function(){closeModal($("tgModal"))};
$("tgModal").addEventListener("click",function(e){if(e.target===this)closeModal(this)});
$("tgForm").addEventListener("submit",function(e){
  e.preventDefault();
  var t=T[lang], token=$("tgToken").value.trim(), chat=$("tgChat").value.trim()||"0";
  if(!token&&!(settings&&settings.tg.token)){toast(t.tgNeedToken,true);$("tgToken").focus();return}
  if(token&&!/^\d{5,}:[\w-]{20,}$/.test(token)){toast(t.tgBadToken,true);$("tgToken").focus();return}
  if(!/^-?\d+$/.test(chat)){toast(t.tgBadChat,true);$("tgChat").focus();return}
  saveSettings({tgToken:token,tgChat:chat}).then(function(ok){
    if(!ok)return;if(state)state.tg={st:1,bot:""};closeModal($("tgModal"));renderSettings();renderGear();
  });
});
$("tgOff").onclick=function(){
  if(!confirm(T[lang].tgOffQ))return;
  saveSettings({tgOff:"1"},T[lang].tgSavedOff).then(function(ok){if(ok){if(state)state.tg={st:0,bot:""};closeModal($("tgModal"));renderSettings();renderGear()}});
};

// Точка доступа
$("rowAp").onclick=function(){
  if(!settings)return;
  var t=T[lang];
  $("apSsid").textContent=t.apSsid.replace("%s",settings.ap.ssid);
  $("apWarn").textContent=t.apWarn.replace("%s",settings.ap.ssid);
  $("apPass").value="";$("apPass").type="password";
  openModal($("apModal"));
};
$("apEye").onclick=function(){var p=$("apPass");p.type=p.type==="password"?"text":"password"};
$("apCancel").onclick=function(){closeModal($("apModal"))};
$("apModal").addEventListener("click",function(e){if(e.target===this)closeModal(this)});
$("apForm").addEventListener("submit",function(e){
  e.preventDefault();
  var t=T[lang], pass=$("apPass").value;
  if(pass.length<8||pass.length>63){toast(t.apBad,true);$("apPass").focus();return}
  saveSettings({apPass:pass},t.apSaved.replace("%s",settings.ap.ssid)).then(function(ok){if(ok)closeModal($("apModal"))});
});
$("wifiCancel").onclick=closeWifi;
$("wifiModal").addEventListener("click",function(e){if(e.target===this)closeWifi()});
$("wifiEye").onclick=function(){var p=$("wifiPass");p.type=p.type==="password"?"text":"password"};
$("wifiScan").onclick=wifiScan;
// Поиск сетей идёт на плате в фоне: запускаем и спрашиваем результат раз в секунду (до 15 раз)
var retried=false;
function wifiScan(again){
  if(again!==true)retried=false;
  if(wifiScanning)return;
  wifiScanning=true;$("wifiScan").classList.add("spin");
  var list=$("wifiNets"), tries=0;
  function msg(k){list.innerHTML='<li class="msg">'+T[lang][k]+'</li>'}
  function done(){wifiScanning=false;$("wifiScan").classList.remove("spin")}
  function show(r){
    done();
    if((!r.nets||r.error)&&!retried){retried=true;wifiScan(true);return}  // одна повторная попытка
    if(!r.nets||r.error){msg("wifiScanFail");return}
    if(!r.nets.length){msg("wifiEmpty");return}
    list.innerHTML="";
    r.nets.forEach(function(n){
      var li=document.createElement("li"), b=document.createElement("b"), i=document.createElement("i");
      b.textContent=n.s;
      i.textContent=(n.l?"🔒 ":"")+(n.r>=-60?"▂▄▆":n.r>=-75?"▂▄":"▂");  // уровень сигнала
      li.appendChild(b);li.appendChild(i);li.classList.toggle("sel",n.s===$("wifiSsid").value);
      li.onclick=function(){
        $("wifiSsid").value=n.s;
        [].forEach.call(list.querySelectorAll("li"),function(x){x.classList.toggle("sel",x===li)});
        $("wifiPass").value="";$("wifiPass").focus();
      };
      list.appendChild(li);
    });
  }
  function poll(){
    fetch("/api/wifi/scan",{cache:"no-store"}).then(function(r){return r.json()}).then(function(r){
      if(r.scanning&&++tries<15)setTimeout(poll,1000);else show(r);
    }).catch(function(){done();msg("wifiScanFail")});
  }
  msg("wifiScanning");
  fetch("/api/wifi/scan?start=1",{cache:"no-store"}).then(function(r){return r.json()}).then(function(r){
    if(r.error)show(r);else setTimeout(poll,1000);
  })
    .catch(function(){done();msg("wifiScanFail")});
}
$("wifiForget").onclick=function(){
  var t=T[lang], w=state&&state.wifi;if(!w||!w.ssid)return;
  if(!confirm(t.wifiForgetQ.replace("%s",w.ssid)))return;
  fetch("/api/wifi",{method:"POST",headers:{"Content-Type":"application/x-www-form-urlencoded"},body:"forget=1"})
    .then(function(r){
      if(!r.ok){toast(t.saveErr,true);return}
      closeWifi();toast(t.wifiForgot);
      w.ssid="";w.st="none";state.sta="";renderWifi();
    }).catch(function(){toast(t.offline,true)});
};
$("wifiForm").addEventListener("submit",function(e){
  e.preventDefault();
  var t=T[lang], ssid=$("wifiSsid").value.trim(), pass=$("wifiPass").value;
  if(!ssid){toast(t.wifiBadSsid,true);$("wifiSsid").focus();return}
  if(pass&&(pass.length<8||pass.length>63)){toast(t.wifiBadPass,true);$("wifiPass").focus();return}
  fetch("/api/wifi",{method:"POST",headers:{"Content-Type":"application/x-www-form-urlencoded"},
    body:new URLSearchParams({ssid:ssid,pass:pass}).toString()})
    .then(function(r){
      if(!r.ok){toast(t.saveErr,true);return}
      closeWifi();toast(t.wifiSaved.replace("%s",ssid));
      if(state&&state.wifi){state.wifi.ssid=ssid;state.wifi.st="connecting";state.sta="";renderWifi()}
    }).catch(function(){toast(t.offline,true)});
});

/* ---------- батарея: значок с уровнем, молния при зарядке ---------- */
function renderBat(){
  var b=state&&state.bat, el=$("bat");
  if(!b||!b.on){el.hidden=true;return}
  var w=Math.max(1.5,17*b.p/100);  // ширина заливки внутри корпуса
  el.hidden=false;
  el.classList.toggle("low",b.p<=15&&!b.usb);
  el.title=(b.mv/1000).toFixed(2)+" V";
  el.innerHTML='<svg viewBox="0 0 24 12"><rect x=".75" y=".75" width="20.5" height="10.5" rx="2.5" fill="none" stroke="currentColor" stroke-width="1.5"/>'+
    '<rect x="22" y="4" width="1.6" height="4" rx=".8" fill="currentColor"/>'+
    '<rect class="lvl" x="2.5" y="2.5" width="'+w.toFixed(1)+'" height="7" rx="1.2"/>'+
    (b.chg?'<path class="bolt" d="M12.2 1.2 7.6 6.8h3l-1 4 4.6-5.6h-3z" stroke="var(--card)" stroke-width=".8"/>':'')+
    '</svg>'+b.p+'%';
}

function renderState(){
  renderFw();renderWifi();renderGear();renderBat();
  if($("setModal").classList.contains("open"))renderSettings();
  if($("tgModal").classList.contains("open"))renderTg();
  var t=T[lang], nt=$("nextTime"), np=$("nextPump"), box=$("next");
  box.classList.remove("running");
  if(!online){nt.textContent="--:--";np.textContent=t.offline;np.className="pumpline offline";return}
  np.className="pumpline";
  if(!state){return}
  if(state.running){
    box.classList.add("running");
    nt.textContent=t.pump+" "+state.running;
    np.textContent=t.watering+", "+state.left+" "+t.left;
    return;
  }
  if(!state.next){nt.textContent="--:--";np.textContent=t.none;return}
  var n=state.next, when=n.dayOffset===0?t.today:n.dayOffset===1?t.tomorrow:t.short[n.day];
  nt.innerHTML=fmt(n.minute)+(n.dur?" <small>"+n.dur+" "+t.sec+"</small>":"");
  np.textContent=t.pump+" "+n.pump+" · "+when;
}

function tick(){
  if(!base){$("clock").textContent="--:--";$("date").innerHTML="&nbsp;";return}
  var d=new Date(base+(Date.now()-baseAt)), t=T[lang];
  $("clock").textContent=pad(d.getUTCHours())+":"+pad(d.getUTCMinutes());
  $("date").textContent=t.short[(d.getUTCDay()+6)%7]+", "+d.getUTCDate()+" "+t.months[d.getUTCMonth()];
}

// 4 листика разлетаются веером вверх от кнопки за 1 с
var LEAF='<svg viewBox="0 0 24 24"><path fill="currentColor" d="M3 21C3 11 9 4 21 3c-1 12-8 18-18 18z"/><path d="M3 21L14 10" stroke="rgba(255,255,255,.55)" stroke-width="1.4" stroke-linecap="round"/></svg>';
function leafBurst(btn){
  if(!btn.animate||(window.matchMedia&&matchMedia("(prefers-reduced-motion: reduce)").matches))return;
  var r=btn.getBoundingClientRect(), cx=r.left+r.width/2, cy=r.top+r.height/2;
  var angles=[-160,-115,-65,-20];  // градусы: влево, вверх-влево, вверх-вправо, вправо
  angles.forEach(function(a,i){
    var el=document.createElement("span");
    el.className="burst-leaf"+(i%2?" l2":"");el.innerHTML=LEAF;
    el.style.left=cx+"px";el.style.top=cy+"px";
    document.body.appendChild(el);
    var rad=(a+(Math.random()*16-8))*Math.PI/180, dist=90+Math.random()*35;
    var dx=Math.cos(rad)*dist, dy=Math.sin(rad)*dist, rot=(i<2?-1:1)*(120+Math.random()*120);
    el.animate([
      {transform:"translate(0,0) rotate(0) scale(.3)",easing:"cubic-bezier(.2,.7,.4,1)"},
      {transform:"translate("+dx*.55+"px,"+dy*.55+"px) rotate("+rot*.5+"deg) scale(1)",offset:.35,easing:"ease-in-out"},
      {transform:"translate("+dx+"px,"+(dy+28)+"px) rotate("+rot+"deg) scale(.85)"}  // в конце листик чуть опускается
    ],{duration:1000,easing:"linear"});
    el.animate([{opacity:0},{opacity:1,offset:.2},{opacity:1,offset:.7},{opacity:0}],
      {duration:1000,easing:"linear"}).onfinish=function(){el.remove()};
  });
}

$("saveBtn").onclick=function(){
  if(!isDirty())return;
  var btn=this;leafBurst(btn);tapFx(btn);btn.disabled=true;
  var body=cur.pumps.map(function(p){
    return p.days.map(function(l){return l.map(function(x){return x[0]+":"+x[1]}).join(",")}).join("|");
  }).join("\n");
  fetch("/api/schedule",{method:"POST",headers:{"Content-Type":"text/plain"},body:body})
    .then(function(r){if(!r.ok)throw 0;return r.json()})
    .then(function(d){loadSchedule(d);toast(T[lang].saved);fetchState()})  // показываем то, что вернул контроллер из памяти
    .catch(function(){toast(T[lang].saveErr,true);render()});
};

window.addEventListener("beforeunload",function(e){if(isDirty()){e.preventDefault();e.returnValue=T[lang].unsaved}});

$("langBtn").innerHTML=GLOBE;
applyTheme();applyLang();
setTimeout(function(){var sp=$("splash");if(sp)sp.parentNode.removeChild(sp)},4550);  // заставка отыграла 4,5 с
fetchSchedule();fetchState();
setInterval(tick,1000);
setInterval(function(){
  if(document.hidden)return;
  fetchState();          // время, ближайший полив, работающая помпа
  if(!cur)fetchSchedule(); // расписание не загрузилось при старте — пробуем снова
},5000);
})();
</script>
</body>
</html>
)rawliteral";
