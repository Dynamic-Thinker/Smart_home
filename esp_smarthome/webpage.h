#ifndef WEBPAGE_H
#define WEBPAGE_H

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">

<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Gwen Home</title>
    <style>
/* ===========================================================
   GWEN HOME
   =========================================================== */

*{
    margin:0;
    padding:0;
    box-sizing:border-box;
}

:root{

    --bg:#0f172a;
    --card:#1b2535;
    --header:#172135;

    --cyan:#00d4ff;
    --green:#00d26a;
    --orange:#ffb347;
    --red:#ff4d4d;

    --shadow:0 12px 35px rgba(0,0,0,.35);

}

body{

    background:var(--bg);

    font-family:
    "Segoe UI",
    Arial,
    sans-serif;

    color:white;

    min-height:100vh;

    position: relative;

}


/* ===========================================================
   HEADER
   =========================================================== */

header{

    display:flex;

    justify-content:space-between;

    align-items:center;

    padding:24px 40px;

    background:var(--header);

    box-shadow:var(--shadow);

}

.logo h1{

    color:var(--cyan);

    font-size:34px;

    letter-spacing:2px;

}

.logo p{

    opacity:.7;

    margin-top:5px;

}

#connection{

    display:flex;

    align-items:center;

    gap:10px;

    background:#243349;

    padding:10px 18px;

    border-radius:30px;

    transition:.3s;

}

.dot{

    width:10px;

    height:10px;

    border-radius:50%;

    background:var(--green);

    box-shadow:

    0 0 10px var(--green);

    animation:pulse 1.8s infinite;

}

.connected{

    background:#243349;

}

.disconnected{

    background:#4d2020;

}

.disconnected .dot{

    background:var(--red);

    box-shadow:0 0 10px var(--red);

}

@keyframes pulse{

0%{

transform:scale(1);

}

50%{

transform:scale(.7);

}

100%{

transform:scale(1);

}

}


/* ===========================================================
   GRID
   =========================================================== */

.container{

    width:95%;

    max-width:850px;

    margin:40px auto;

    padding:15px;

    display:grid;

    gap:15px;

    grid-template-columns:

    repeat(3,1fr);

}

.mainPower{

    grid-column:1/-1;

}


/* ===========================================================
   CARD
   =========================================================== */

.card{

    background:var(--card);

    border-radius:15px;

    padding:15px;

    box-shadow:var(--shadow);

    position:relative;

    overflow:hidden;

    transition:.3s;

    opacity:0;

    animation:fade .6s forwards;

}

.card:nth-child(1){

animation-delay:.1s;

}

.card:nth-child(2){

animation-delay:.2s;

}

.card:nth-child(3){

animation-delay:.3s;

}

.card:nth-child(4){

animation-delay:.4s;

}

.card:hover{

transform:translateY(-6px);

}

.card::before{

content:"";

position:absolute;

left:0;

top:0;

width:100%;

height:1px;

background:

rgba(255,255,255,.15);

}

@keyframes fade{

to{

opacity:1;

}

}

.card h2{

    text-align:center;

    margin-bottom:15px;
    
    font-size:18px;

}


/* ===========================================================
   MCB
   =========================================================== */

.mcbBox{

    width:60px;

    height:100px;

    margin:auto;

    border-radius:10px;

    background:#333;

    display:flex;

    justify-content:center;

    align-items:center;
    
    box-shadow: inset 0 0 10px rgba(0,0,0,0.5);

}

.mcbLever{

    width:40px;

    height:40px;

    border-radius:8px;

    background:var(--red);

    transition:.35s;

    transform:translateY(22px);
    
    box-shadow: 0 4px 10px rgba(0,0,0,0.4);

}

.mcbLever.on{
    
    background:var(--green);

    transform:translateY(-22px);

}


/* ===========================================================
   TUBE
   =========================================================== */

.tubeContainer{

display:flex;

justify-content:center;

margin:20px 0;

}

.tube{

width:120px;

height:8px;

background:#666;

border-radius:10px;

transition:.35s;

position:relative;

}

.tube::before{

content:"";

position:absolute;

left:-6px;

top:-1px;

width:6px;

height:10px;

background:#999;

}

.tube::after{

content:"";

position:absolute;

right:-6px;

top:-1px;

width:6px;

height:10px;

background:#999;

}

.tube.on{

background:white;

box-shadow:

0 0 6px white,

0 0 12px cyan,

0 0 25px cyan,

0 0 45px cyan;

}


/* ===========================================================
   PLUG
   =========================================================== */

.plugContainer{

height:110px;

display:flex;

flex-direction:column;

justify-content:center;

align-items:center;

position:relative;

gap: 10px;

}

.socket{

width:50px;

height:30px;

background:#ddd;

border-radius:8px;

position:relative;

}

.socket::before{

content:"";

position:absolute;

left:12px;

top:10px;

width:6px;

height:10px;

background:#333;

}

.socket::after{

content:"";

position:absolute;

right:12px;

top:10px;

width:6px;

height:10px;

background:#333;

}

.plug{

width:36px;

height:28px;

background:#222;

border-radius:8px;

position:relative;

transition:.35s;

}

.plug::before{

content:"";

position:absolute;

width:4px;

height:16px;

background:silver;

left:6px;

top:-16px;

}

.plug::after{

content:"";

position:absolute;

width:4px;

height:16px;

background:silver;

right:6px;

top:-16px;

}

.plug.in{

transform:translateY(-38px);

}


/* ===========================================================
   FAN
   =========================================================== */

.fanHolder{

display:flex;

justify-content:center;

align-items:center;

height:110px;

}

.fan{

width:70px;

height:70px;

position:relative;

}

.blade{

position:absolute;

left:29px;

top:0;

width:12px;

height:40px;

background:var(--cyan);

border-radius:10px;

transform-origin:6px 35px;

}

.b2{

transform:rotate(120deg);

}

.b3{

transform:rotate(240deg);

}

.hub{

position:absolute;

left:50%;

top:50%;

margin-left:-8px;

margin-top:-8px;

width:16px;

height:16px;

background:white;

border-radius:50%;

z-index:10;

}

.spin{

animation:spin 1s linear infinite;

}

@keyframes spin{

to{

transform:rotate(360deg);

}

}


/* ===========================================================
   SPEED
   =========================================================== */

.speedBox{

margin-top:25px;

}

.speedBox label{

display:flex;

justify-content:space-between;

margin-bottom:12px;

}

#speedSlider{

width:100%;

height:8px;

appearance:none;

background:#34455d;

border-radius:20px;

outline:none;

}

#speedSlider::-webkit-slider-thumb{

appearance:none;

width:22px;

height:22px;

border-radius:50%;

background:var(--cyan);

cursor:pointer;

box-shadow:

0 0 10px var(--cyan);

}


/* ===========================================================
   SWITCH
   =========================================================== */

.switch{

display:block;

margin:15px auto 0;

position:relative;

width:54px;

height:28px;

}

.switch input{

display:none;

}

.slider{

position:absolute;

inset:0;

background:#555;

border-radius:30px;

transition:.3s;

}

.slider::before{

content:"";

position:absolute;

left:3px;

top:3px;

width:22px;

height:22px;

background:white;

border-radius:50%;

transition:.3s;

}

input:checked + .slider{

background:var(--green);

}

input:checked + .slider::before{

transform:translateX(26px);

}

.switch:active{

transform:scale(.95);

}


/* ===========================================================
   MINI COOLER
   =========================================================== */

.mini-cooler-container{
    grid-column: 1 / -1;
    justify-self: end;
    margin-top: 10px;
    display:flex;
    flex-direction:column;
    align-items:center;
    gap:5px;
    background:rgba(20,30,45,.9);
    padding:6px 10px;
    border-radius:10px;
    box-shadow:var(--shadow);
    border:1px solid rgba(255,255,255,.05);
}

.cooler-switch{
    display:flex;
    background:#111;
    border-radius:15px;
    position:relative;
    padding:3px;
    box-shadow:inset 0 2px 4px rgba(0,0,0,.6);
}

.cooler-option{
    width:24px;
    height:16px;
    display:flex;
    justify-content:center;
    align-items:center;
    font-size:7px;
    font-weight:bold;
    color:#777;
    z-index:2;
    cursor:pointer;
    user-select:none;
    transition:.3s;
}

.cooler-option.active{
    color:white;
}

.cooler-thumb{
    position:absolute;
    top:3px;
    left:3px;
    width:24px;
    height:16px;
    background:var(--cyan);
    border-radius:8px;
    z-index:1;
    transition:.3s cubic-bezier(.4,0,.2,1);
    box-shadow:0 0 8px rgba(0,212,255,.5);
}

.cooler-thumb.pos-0 { transform:translateX(0); background:var(--red); box-shadow:0 0 8px rgba(255,77,77,.5); }
.cooler-thumb.pos-1 { transform:translateX(24px); background:var(--green); box-shadow:0 0 8px rgba(0,210,106,.5); }
.cooler-thumb.pos-2 { transform:translateX(48px); background:var(--cyan); box-shadow:0 0 8px rgba(0,212,255,.5); }

.cooler-text{
    font-size:9px;
    font-weight:bold;
    color:#aaa;
    letter-spacing:1px;
}

/* ===========================================================
   DESKTOP (PC) OVERRIDES
   =========================================================== */
@media(min-width: 901px) {
    .mini-cooler-container {
        position: fixed;
        bottom: 15px;
        right: 15px;
        margin-top: 0;
        z-index: 100;
    }
}

/* ===========================================================
   MOBILE
   =========================================================== */

@media(max-width:900px){

header{

flex-direction:column;

gap:15px;

}

.container{

grid-template-columns:1fr;

width:95%;

padding:15px;

margin:20px auto;

}

.mainPower{

grid-column:auto;

}

}


/* ===========================================================
   NAVIGATION & PORTICO PAGE
   =========================================================== */

.device-nav {
    display: flex;
    gap: 10px;
    padding: 14px 40px;
    background: rgba(23, 33, 53, 0.7);
    border-bottom: 1px solid rgba(255, 255, 255, 0.06);
}

.nav-tab {
    border: 1px solid rgba(255, 255, 255, 0.08);
    background: #1b2535;
    color: #9baabd;
    padding: 10px 18px;
    border-radius: 10px;
    font-size: 14px;
    font-weight: 700;
    cursor: pointer;
    transition: .2s;
}

.nav-tab:hover {
    color: #fff;
    border-color: rgba(0, 212, 255, 0.35);
}

.nav-tab.active {
    background: rgba(0, 212, 255, 0.14);
    color: var(--cyan);
    border-color: rgba(0, 212, 255, 0.4);
}

.page-view {
    display: none;
}

.page-view.active {
    display: block;
}

#roomPage.active {
    display: grid;
}

.portico-wrapper {
    max-width: 1100px;
    margin: 0 auto;
    padding: 28px 24px 50px;
}

.portico-toolbar {
    display: flex;
    justify-content: flex-end;
    align-items: center;
    gap: 12px;
    margin-bottom: 18px;
}

.sub-badge {
    display: inline-flex;
    align-items: center;
    gap: 9px;
    background: #243349;
    padding: 9px 16px;
    border-radius: 30px;
    font-size: 12px;
    font-weight: 700;
    letter-spacing: .7px;
}

.sub-badge.is-offline .dot {
    background: var(--red);
    box-shadow: 0 0 10px var(--red);
}

.refresh-btn {
    width: 40px;
    height: 40px;
    border-radius: 10px;
    border: 1px solid rgba(255, 255, 255, 0.1);
    background: #243349;
    color: #fff;
    font-size: 20px;
    line-height: 1;
    cursor: pointer;
    display: inline-flex;
    align-items: center;
    justify-content: center;
    transition: border-color .2s, color .2s;
}

.refresh-btn:hover {
    border-color: rgba(0, 212, 255, 0.45);
    color: var(--cyan);
}

.portico-grid {
    padding: 0;
    margin: 0;
    max-width: none;
    display: grid;
    grid-template-columns: repeat(4, minmax(0, 1fr));
    gap: 20px;
}

@media (max-width: 900px) {
    .portico-grid {
        grid-template-columns: repeat(2, minmax(0, 1fr));
    }
}

@media (max-width: 600px) {
    .device-nav {
        padding: 12px 18px;
    }
    .portico-grid {
        grid-template-columns: 1fr;
    }
}

.is-device-offline .card {
    filter: grayscale(0.9) brightness(0.75);
    opacity: 0.6;
    pointer-events: none;
}

.bulbContainer {
    height: 90px;
    display: flex;
    align-items: center;
    justify-content: center;
}

.bulb {
    position: relative;
    display: flex;
    flex-direction: column;
    align-items: center;
}

.bulb-glass {
    position: relative;
    width: 36px;
    height: 38px;
    border-radius: 50% 50% 42% 42%;
    background: #5a6578;
    transition: background .3s, box-shadow .3s;
    overflow: hidden;
}

.bulb-glass::after {
    content: '';
    position: absolute;
    top: 6px;
    left: 7px;
    width: 8px;
    height: 12px;
    border-radius: 50%;
    background: rgba(255, 255, 255, 0.22);
    transform: rotate(-20deg);
}

.bulb-filament {
    position: absolute;
    bottom: 5px;
    left: 50%;
    width: 12px;
    height: 10px;
    transform: translateX(-50%);
    border: 2px solid rgba(255, 255, 255, 0.28);
    border-bottom: 0;
    border-radius: 6px 6px 0 0;
}

.bulb-base {
    position: relative;
    width: 16px;
    height: 10px;
    margin-top: -2px;
    border-radius: 2px 2px 5px 5px;
    background: linear-gradient(180deg, #98a2b3 0%, #667184 55%, #8a94a6 100%);
}

.bulb-base::after {
    content: '';
    position: absolute;
    left: 50%;
    bottom: -3px;
    transform: translateX(-50%);
    width: 8px;
    height: 3px;
    border-radius: 0 0 4px 4px;
    background: #4b5565;
}

.bulb.on .bulb-glass {
    background: radial-gradient(circle at 42% 38%, #fffbe6 0%, #ffe066 48%, #f59e0b 100%);
    box-shadow: 0 0 10px rgba(255, 224, 102, 0.9), 0 0 24px rgba(255, 193, 7, 0.65), 0 0 44px rgba(255, 179, 71, 0.35);
}

.bulb.on .bulb-filament {
    border-color: rgba(255, 250, 210, 0.9);
}

</style>
</head>

<body>

<header>
    <div class="logo">
        <h1>GWEN HOME</h1>
        <p>Smart Home Dashboard</p>
    </div>

    <div id="connection">
        <span class="dot"></span>
        <span id="connectionText">CONNECTED</span>
    </div>
</header>

<nav class="device-nav" aria-label="Devices">
    <button type="button" class="nav-tab active" data-page="room">Ashraq's Room</button>
    <button type="button" class="nav-tab" data-page="portico">Portico</button>
</nav>

<!-- ================= ROOM PAGE ================= -->
<main id="roomPage" class="container page-view active">

    <section class="card mainPower">
        <h2>Master Switch</h2>
        <div class="mcbBox">
            <div id="mcbLever" class="mcbLever"></div>
        </div>
        <label class="switch">
            <input id="mainSwitch" type="checkbox">
            <span class="slider"></span>
        </label>
    </section>

    <section class="card">
        <h2>Tube Light</h2>
        <div class="tubeContainer">
            <div id="tube" class="tube"></div>
        </div>
        <label class="switch">
            <input id="tubeSwitch" type="checkbox">
            <span class="slider"></span>
        </label>
    </section>

    <section class="card">
        <h2>Plug Point</h2>
        <div class="plugContainer">
            <div class="socket"></div>
            <div id="plug" class="plug"></div>
        </div>
        <label class="switch">
            <input id="plugSwitch" type="checkbox">
            <span class="slider"></span>
        </label>
    </section>

    <section class="card">
        <h2>Fan</h2>
        <div class="fanHolder">
            <div id="fan" class="fan">
                <div class="blade b1"></div>
                <div class="blade b2"></div>
                <div class="blade b3"></div>
                <div class="hub"></div>
            </div>
        </div>
        <label class="switch">
            <input id="fanSwitch" type="checkbox">
            <span class="slider"></span>
        </label>
        <div class="speedBox">
            <label>
                Speed
                <span id="speedValue">0</span>
            </label>
            <input id="speedSlider" type="range" min="0" max="100" value="0">
        </div>
    </section>

    <div class="mini-cooler-container">
        <div class="cooler-switch">
            <div class="cooler-thumb pos-2" id="coolerThumb"></div>
            <div class="cooler-option" onclick="setCooler(0)" id="cOpt0">OFF</div>
            <div class="cooler-option" onclick="setCooler(1)" id="cOpt1">ON</div>
            <div class="cooler-option active" onclick="setCooler(2)" id="cOpt2">AUTO</div>
        </div>
        <div class="cooler-text" id="coolerText">FAN: AUTO</div>
    </div>

</main>

<!-- ================= PORTICO PAGE ================= -->
<section id="porticoPage" class="page-view portico-wrapper">
    <div class="portico-toolbar">
        <div id="porticoStatusBadge" class="sub-badge is-offline">
            <span class="dot"></span>
            <span id="porticoStatusText">OFFLINE</span>
        </div>
        <button type="button" id="porticoRefreshBtn" class="refresh-btn" title="Refresh Portico" aria-label="Refresh Portico">&#8635;</button>
    </div>

    <div id="porticoGrid" class="container portico-grid is-device-offline">
        <section class="card">
            <h2>Gate Light</h2>
            <div class="bulbContainer">
                <div id="porticoBulb1" class="bulb">
                    <div class="bulb-glass"><span class="bulb-filament"></span></div>
                    <div class="bulb-base"></div>
                </div>
            </div>
            <label class="switch">
                <input id="porticoSwitch1" type="checkbox" disabled>
                <span class="slider"></span>
            </label>
        </section>

        <section class="card">
            <h2>Tube Light 1</h2>
            <div class="tubeContainer">
                <div id="porticoTube2" class="tube"></div>
            </div>
            <label class="switch">
                <input id="porticoSwitch2" type="checkbox" disabled>
                <span class="slider"></span>
            </label>
        </section>

        <section class="card">
            <h2>Tube Light 2</h2>
            <div class="tubeContainer">
                <div id="porticoTube3" class="tube"></div>
            </div>
            <label class="switch">
                <input id="porticoSwitch3" type="checkbox" disabled>
                <span class="slider"></span>
            </label>
        </section>

        <section class="card">
            <h2>Bulb</h2>
            <div class="bulbContainer">
                <div id="porticoBulb4" class="bulb">
                    <div class="bulb-glass"><span class="bulb-filament"></span></div>
                    <div class="bulb-base"></div>
                </div>
            </div>
            <label class="switch">
                <input id="porticoSwitch4" type="checkbox" disabled>
                <span class="slider"></span>
            </label>
        </section>
    </div>
</section>

<script>
/******************************************************************************
 * GWEN HOME
 ******************************************************************************/

const $ = id => document.getElementById(id);

const ui = {

    connection: $("connection"),
    connectionText: $("connectionText"),

    main: $("mainSwitch"),
    tube: $("tubeSwitch"),
    plug: $("plugSwitch"),
    fan: $("fanSwitch"),

    tubeAnim: $("tube"),
    plugAnim: $("plug"),
    fanAnim: $("fan"),
    mcb: $("mcbLever"),

    speed: $("speedSlider"),
    speedValue: $("speedValue"),

    coolerThumb: $("coolerThumb"),
    coolerText: $("coolerText"),
    cOpt0: $("cOpt0"),
    cOpt1: $("cOpt1"),
    cOpt2: $("cOpt2")
};

let state = {

    connected: false,

    main: false,
    tube: false,
    plug: false,
    fan: false,

    speed: 0,
    
    cooler: 2

};

let busy = false;

let eventSource = null;

/******************************************************************************
 * CONNECTION
 ******************************************************************************/

function setConnection(connected)
{
    state.connected = connected;

    if(connected)
    {
        ui.connection.classList.remove("disconnected");
        ui.connection.classList.add("connected");

        ui.connectionText.innerHTML = "CONNECTED";
    }
    else
    {
        ui.connection.classList.remove("connected");
        ui.connection.classList.add("disconnected");

        ui.connectionText.innerHTML = "DISCONNECTED";
    }
}

/******************************************************************************
 * UI
 ******************************************************************************/

function updateUI()
{
    ui.main.checked = state.main;
    ui.tube.checked = state.tube;
    ui.plug.checked = state.plug;
    ui.fan.checked = state.fan;

    ui.speed.value = state.speed;
    ui.speedValue.innerHTML = state.speed;

    ui.tubeAnim.classList.toggle(
        "on",
        state.tube
    );

    ui.plugAnim.classList.toggle(
        "in",
        state.plug
    );

    if(state.fan)
        ui.fanAnim.classList.add("spin");
    else
        ui.fanAnim.classList.remove("spin");

    ui.fanAnim.style.animationDuration =
        Math.max(0.3, 2.0 - state.speed * 0.017) + "s";

    if(state.main)
        ui.mcb.classList.add("on");
    else
        ui.mcb.classList.remove("on");

    ui.coolerThumb.className = "cooler-thumb pos-" + state.cooler;
    
    ui.cOpt0.classList.toggle("active", state.cooler === 0);
    ui.cOpt1.classList.toggle("active", state.cooler === 1);
    ui.cOpt2.classList.toggle("active", state.cooler === 2);
    
    if (state.cooler === 0) ui.coolerText.innerHTML = "FAN: OFF";
    else if (state.cooler === 1) ui.coolerText.innerHTML = "FAN: ON";
    else ui.coolerText.innerHTML = "FAN: AUTO";
}

/******************************************************************************
 * HTTP
 ******************************************************************************/

async function post(url,data)
{
    if(busy)
        return;

    busy=true;

    try{

        await fetch(url,{

            method:"POST",

            headers:{
                "Content-Type":
                "application/x-www-form-urlencoded"
            },

            body:data

        });

    }
    catch(e){

        console.log(e);

    }

    // Wait for Arduino → ESP → SSE

}

/******************************************************************************
 * INITIAL STATE
 ******************************************************************************/

async function requestState()
{
    try{

        const response=
            await fetch("/status");


        state=
            await response.json();

        setConnection(true);

        updateUI();

    }

    catch(e){

        setConnection(false);

    }
}

/******************************************************************************
 * SSE
 ******************************************************************************/

function connectEvents()
{
    if(eventSource)
        eventSource.close();

    eventSource=
        new EventSource("/events");

    eventSource.addEventListener(
        "state",
        function(e){

            state=
                JSON.parse(e.data);

            busy=false;

            setConnection(true);

            updateUI();

        }
    );

    eventSource.addEventListener(
        "ping",
        function(){ }
    );

    eventSource.addEventListener(
        "portico_state",
        function(e){
            try {
                const pData = JSON.parse(e.data);
                updatePorticoUI(pData);
            } catch (err) {
                console.log(err);
            }
        }
    );

    eventSource.addEventListener(
        "portico_availability",
        function(e){
            try {
                const avail = JSON.parse(e.data);
                setPorticoOnline(Boolean(avail && avail.online));
            } catch (err) {
                console.log(err);
            }
        }
    );

    eventSource.onerror=function(){

        setConnection(false);

        busy=false;

        setTimeout(
            connectEvents,
            2000
        );

    };

}

/******************************************************************************
 * SWITCHES
 ******************************************************************************/

ui.main.onchange=function(){

    post(
        "/toggle",
        "d=main"
    );

};

ui.tube.onchange=function(){

    post(
        "/toggle",
        "d=tube"
    );

};

ui.plug.onchange=function(){

    post(
        "/toggle",
        "d=plug"
    );

};

ui.fan.onchange=function(){

    post(
        "/toggle",
        "d=fan"
    );

};

/******************************************************************************
 * FAN SPEED
 ******************************************************************************/

ui.speed.oninput=function(){

    ui.speedValue.innerHTML=
        ui.speed.value;

};

ui.speed.onchange=function(){

    post(
        "/speed",
        "v="+ui.speed.value
    );

};

/******************************************************************************
 * COOLER
 ******************************************************************************/

function setCooler(val) {
    state.cooler = val;
    updateUI(); // optimistic update
    post(
        "/cooler",
        "v=" + val
    );
}

/******************************************************************************
 * STARTUP
 ******************************************************************************/

window.onload=function(){

    requestState();

    connectEvents();

};


/******************************************************************************
 * UNIFIED NAVIGATION & PORTICO GATEWAY
 ******************************************************************************/

const navTabs = document.querySelectorAll(".nav-tab");
const roomPage = $("roomPage");
const porticoPage = $("porticoPage");
const porticoGrid = $("porticoGrid");
const porticoStatusBadge = $("porticoStatusBadge");
const porticoStatusText = $("porticoStatusText");
const porticoRefreshBtn = $("porticoRefreshBtn");

const porticoUI = {
    1: { switchEl: $("porticoSwitch1"), visualEl: $("porticoBulb1") },
    2: { switchEl: $("porticoSwitch2"), visualEl: $("porticoTube2") },
    3: { switchEl: $("porticoSwitch3"), visualEl: $("porticoTube3") },
    4: { switchEl: $("porticoSwitch4"), visualEl: $("porticoBulb4") }
};

let porticoOnline = false;
let porticoBusy = false;
let porticoRot = 0;

function switchPage(page) {
    navTabs.forEach(tab => {
        tab.classList.toggle("active", tab.dataset.page === page);
    });
    roomPage.classList.toggle("active", page === "room");
    porticoPage.classList.toggle("active", page === "portico");
    if (page === "portico") {
        refreshPortico();
    }
}

navTabs.forEach(tab => {
    tab.addEventListener("click", () => switchPage(tab.dataset.page));
});

function setPorticoOnline(online) {
    porticoOnline = online;
    porticoStatusBadge.classList.toggle("is-offline", !online);
    porticoStatusText.textContent = online ? "ONLINE" : "OFFLINE";
    porticoGrid.classList.toggle("is-device-offline", !online);
    for (let i = 1; i <= 4; i++) {
        porticoUI[i].switchEl.disabled = !online;
    }
}

function updatePorticoUI(data) {
    const relays = (data && data.relays) || {};
    for (let i = 1; i <= 4; i++) {
        const isOn = Boolean(relays[String(i)] && relays[String(i)].state);
        porticoUI[i].switchEl.checked = isOn;
        porticoUI[i].visualEl.classList.toggle("on", isOn);
    }
}

async function refreshPortico() {
    porticoRot += 360;
    porticoRefreshBtn.style.transition = "transform 550ms cubic-bezier(0.22, 1, 0.36, 1)";
    porticoRefreshBtn.style.transform = "rotate(" + porticoRot + "deg)";

    try {
        const res = await fetch("/api/devices/portico/status", { cache: "no-store" });
        if (!res.ok) throw new Error("HTTP " + res.status);
        const data = await res.json();
        setPorticoOnline(true);
        updatePorticoUI(data);
    } catch (e) {
        setPorticoOnline(false);
    }
}

porticoRefreshBtn.addEventListener("click", refreshPortico);

for (let relay = 1; relay <= 4; relay++) {
    porticoUI[relay].switchEl.addEventListener("change", async function () {
        if (!porticoOnline || porticoBusy) {
            this.checked = !this.checked;
            return;
        }
        porticoBusy = true;
        const desired = this.checked;
        porticoUI[relay].visualEl.classList.toggle("on", desired);
        try {
            const res = await fetch("/api/devices/portico/relay", {
                method: "POST",
                headers: { "Content-Type": "application/x-www-form-urlencoded" },
                body: "relay=" + relay + "&state=" + desired
            });
            if (!res.ok) throw new Error("HTTP " + res.status);
            const data = await res.json().catch(() => ({}));
            const confirmed = typeof data.state === "boolean" ? data.state : desired;
            this.checked = confirmed;
            porticoUI[relay].visualEl.classList.toggle("on", confirmed);
        } catch (e) {
            console.log(e);
            this.checked = !desired;
            porticoUI[relay].visualEl.classList.toggle("on", !desired);
            refreshPortico();
        } finally {
            porticoBusy = false;
        }
    });
}

</script>

</body>

</html>

)rawliteral";

#endif
