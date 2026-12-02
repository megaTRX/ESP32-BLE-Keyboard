#pragma once

#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="ko">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" />
  <title>ESP32-Combo HID</title>
  <style>
    :root {
      --bg: #121316;
      --chassis: #1b1d22;
      --chassis-sticky: rgba(27, 29, 34, 0.9);
      --border: #2c303a;
      --text: #f3f4f6;
      --muted: #9ca3af;
      --input-bg: #101114;
      --pad-dot: rgba(255, 255, 255, 0.08);
      --key-bg: #2b2f38;
      --key-border: #3a3f4b;
      --key-skirt: #121418;
      --key-hi: rgba(255, 255, 255, 0.08);
      --key-mod-bg: #22252d;
      --key-mod-border: #303440;
      --accent: #f97316;
      --accent-border: #fb923c;
      --accent-skirt: #9a3412;
      --accent-text: #ffffff;
      --ok: #22c55e;
      --warn: #f59e0b;
      --switch-off: #343844;
      --mono: ui-monospace, SFMono-Regular, Menlo, Monaco, Consolas, "Liberation Mono", monospace;
    }
    @media (prefers-color-scheme: light) {
      :root {
        --bg: #e4e6eb;
        --chassis: #f4f5f7;
        --chassis-sticky: rgba(244, 245, 247, 0.92);
        --border: #cfd4dd;
        --text: #18181b;
        --muted: #52525b;
        --input-bg: #ffffff;
        --pad-dot: rgba(24, 24, 27, 0.1);
        --key-bg: #ffffff;
        --key-border: #d4d8e0;
        --key-skirt: #b5bcc9;
        --key-hi: rgba(255, 255, 255, 0.9);
        --key-mod-bg: #dfe3ea;
        --key-mod-border: #c5cbd6;
        --accent: #ea580c;
        --accent-border: #f97316;
        --accent-skirt: #9a3412;
        --accent-text: #ffffff;
        --switch-off: #cbd5e1;
      }
    }
    * {
      box-sizing: border-box;
      -webkit-tap-highlight-color: transparent;
      touch-action: manipulation;
    }
    html, body {
      margin: 0;
      padding: 0;
      background: var(--bg);
      color: var(--text);
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Noto Sans KR", sans-serif;
      line-height: 1.4;
    }
    body {
      padding: 10px 12px 28px;
    }
    .container {
      max-width: 540px;
      margin: 0 auto;
      display: flex;
      flex-direction: column;
      gap: 12px;
    }
    .card {
      background: var(--chassis);
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: 13px;
      box-shadow: 0 2px 8px rgba(0, 0, 0, 0.14);
    }
    .header-sticky {
      position: sticky;
      top: 8px;
      z-index: 50;
      background: var(--chassis-sticky);
      backdrop-filter: blur(10px);
      -webkit-backdrop-filter: blur(10px);
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      padding: 10px 13px;
    }
    .brand {
      display: flex;
      flex-direction: column;
      gap: 1px;
    }
    .title {
      font-size: 1rem;
      font-weight: 700;
      margin: 0;
      letter-spacing: -0.01em;
    }
    .subtitle {
      font-family: var(--mono);
      font-size: 0.68rem;
      color: var(--muted);
      letter-spacing: 0.04em;
    }
    .header-right {
      display: flex;
      align-items: center;
      gap: 6px;
    }
    .badge {
      display: inline-flex;
      align-items: center;
      gap: 5px;
      font-size: 0.76rem;
      font-weight: 700;
      padding: 4px 9px;
      border-radius: 999px;
      background: rgba(245, 158, 11, 0.14);
      border: 1px solid rgba(245, 158, 11, 0.32);
      color: var(--warn);
      white-space: nowrap;
    }
    .badge.connected {
      background: rgba(34, 197, 94, 0.14);
      border-color: rgba(34, 197, 94, 0.35);
      color: var(--ok);
    }
    .ws-pill {
      font-family: var(--mono);
      font-size: 0.68rem;
      font-weight: 700;
      padding: 4px 7px;
      border-radius: 999px;
      border: 1px solid var(--border);
      color: var(--muted);
      background: var(--input-bg);
    }
    .ws-pill.on {
      color: var(--ok);
      border-color: rgba(34, 197, 94, 0.35);
    }
    .dot {
      width: 7px;
      height: 7px;
      border-radius: 50%;
      background: currentColor;
      box-shadow: 0 0 6px currentColor;
    }
    .mode-switch {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 8px;
      padding: 6px;
      background: var(--input-bg);
      border: 1px solid var(--border);
      border-radius: 12px;
    }
    .mode-tab {
      min-height: 40px;
      margin-bottom: 2px;
      font-size: 0.85rem;
    }
    .section-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      margin: 0 0 9px 0;
    }
    .section-label {
      font-family: var(--mono);
      font-size: 0.72rem;
      font-weight: 700;
      text-transform: uppercase;
      letter-spacing: 0.06em;
      color: var(--muted);
      margin: 0 0 9px 0;
    }
    .section-head .section-label {
      margin: 0;
    }
    .rt-feed {
      font-family: var(--mono);
      font-size: 0.72rem;
      color: var(--accent);
      max-width: 58%;
      overflow: hidden;
      text-overflow: ellipsis;
      white-space: nowrap;
    }
    .touchpad {
      width: 100%;
      aspect-ratio: 16 / 10;
      height: auto;
      min-height: 200px;
      max-height: 320px;
      border-radius: 12px;
      border: 1px solid var(--border);
      background-color: var(--input-bg);
      background-image: radial-gradient(var(--pad-dot) 1px, transparent 1px);
      background-size: 16px 16px;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      text-align: center;
      padding: 12px;
      color: var(--muted);
      user-select: none;
      -webkit-user-select: none;
      touch-action: none;
      margin-bottom: 10px;
      transition: border-color 0.12s ease;
    }
    .touchpad.active {
      border-color: var(--accent);
    }
    .touchpad.dragging {
      border-color: var(--accent);
      box-shadow: inset 0 0 0 2px var(--accent);
    }
    .pad-hint {
      font-size: 0.82rem;
      font-weight: 600;
      color: var(--text);
      opacity: 0.75;
    }
    .pad-sub {
      font-family: var(--mono);
      font-size: 0.7rem;
      margin-top: 4px;
      opacity: 0.75;
    }
    .sens-row {
      display: flex;
      align-items: center;
      gap: 10px;
      margin-bottom: 10px;
      font-size: 0.82rem;
      color: var(--muted);
    }
    .sens-row input[type="range"] {
      flex: 1;
      accent-color: var(--accent);
    }
    .sens-val {
      font-family: var(--mono);
      font-weight: 700;
      color: var(--text);
      min-width: 38px;
      text-align: right;
    }
    textarea {
      width: 100%;
      min-height: 78px;
      padding: 11px 12px;
      border-radius: 10px;
      border: 1px solid var(--border);
      background: var(--input-bg);
      color: var(--text);
      font-size: 1rem;
      font-family: inherit;
      resize: vertical;
      outline: none;
    }
    textarea:focus {
      border-color: var(--accent);
    }
    .switch-list {
      display: flex;
      flex-direction: column;
      gap: 8px;
      margin: 10px 0;
    }
    .switch-row {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      font-size: 0.88rem;
      color: var(--text);
      cursor: pointer;
      user-select: none;
      -webkit-user-select: none;
    }
    .switch {
      appearance: none;
      -webkit-appearance: none;
      position: relative;
      width: 44px;
      height: 24px;
      border-radius: 999px;
      background: var(--switch-off);
      border: 1px solid var(--border);
      cursor: pointer;
      flex-shrink: 0;
      transition: background 0.18s ease, border-color 0.18s ease;
    }
    .switch::before {
      content: "";
      position: absolute;
      top: 2px;
      left: 2px;
      width: 18px;
      height: 18px;
      border-radius: 50%;
      background: #ffffff;
      box-shadow: 0 1px 3px rgba(0, 0, 0, 0.35);
      transition: transform 0.18s ease;
    }
    .switch:checked {
      background: var(--accent);
      border-color: var(--accent);
    }
    .switch:checked::before {
      transform: translateX(20px);
    }
    .ime-bar {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      padding-top: 8px;
      margin-bottom: 10px;
      border-top: 1px dashed var(--border);
      font-size: 0.84rem;
      color: var(--muted);
    }
    .ime-actions {
      display: flex;
      align-items: center;
      gap: 6px;
    }
    .ime-sync-btn {
      min-height: 32px;
      padding: 4px 9px;
      font-size: 0.72rem;
      font-weight: 600;
      border-radius: 8px;
      margin-bottom: 2px;
    }
    .preview {
      font-size: 0.86rem;
      background: var(--input-bg);
      border: 1px solid var(--border);
      border-left: 3px solid var(--accent);
      border-radius: 8px;
      padding: 8px 10px;
      margin-bottom: 12px;
      word-break: break-all;
      display: none;
    }
    .preview-main {
      color: var(--text);
      font-weight: 600;
    }
    .preview-sub {
      font-family: var(--mono);
      font-size: 0.74rem;
      color: var(--muted);
      margin-top: 4px;
    }
    .row {
      display: flex;
      gap: 8px;
    }
    .hidden {
      display: none !important;
    }
    /* Tactile Keycap Buttons */
    button {
      display: inline-flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      gap: 2px;
      border: 1px solid var(--key-border);
      border-radius: 9px;
      padding: 9px 7px;
      min-height: 46px;
      font-family: inherit;
      font-size: 0.86rem;
      font-weight: 600;
      color: var(--text);
      background: var(--key-bg);
      box-shadow: inset 0 1px 0 var(--key-hi), 0 3px 0 var(--key-skirt);
      cursor: pointer;
      user-select: none;
      -webkit-user-select: none;
      transition: transform 0.05s ease, box-shadow 0.05s ease;
      margin-bottom: 3px;
    }
    button:active, button.pressed {
      transform: translateY(2px);
      box-shadow: inset 0 1px 2px rgba(0, 0, 0, 0.25), 0 1px 0 var(--key-skirt);
    }
    .key-mod {
      background: var(--key-mod-bg);
      border-color: var(--key-mod-border);
    }
    .key-accent {
      background: var(--accent);
      border-color: var(--accent-border);
      color: var(--accent-text);
      box-shadow: inset 0 1px 0 rgba(255, 255, 255, 0.22), 0 3px 0 var(--accent-skirt);
    }
    .key-accent:active, .key-accent.pressed {
      box-shadow: inset 0 1px 2px rgba(0, 0, 0, 0.25), 0 1px 0 var(--accent-skirt);
    }
    .btn-primary {
      flex: 1;
      font-size: 0.94rem;
    }
    .btn-secondary {
      min-width: 80px;
    }
    .ime-btn {
      min-height: 32px;
      padding: 4px 12px;
      font-family: var(--mono);
      font-size: 0.76rem;
      font-weight: 700;
      border-radius: 8px;
      margin-bottom: 2px;
    }
    .ime-btn.en {
      background: var(--key-mod-bg);
      border-color: var(--key-mod-border);
      color: var(--text);
      box-shadow: inset 0 1px 0 var(--key-hi), 0 2px 0 var(--key-skirt);
    }
    .mono {
      font-family: var(--mono);
      letter-spacing: 0.02em;
    }
    .key-sub {
      font-family: var(--mono);
      font-size: 0.64rem;
      font-weight: 600;
      opacity: 0.72;
      letter-spacing: 0.03em;
    }
    .grid-4 {
      display: grid;
      grid-template-columns: repeat(4, 1fr);
      gap: 8px;
    }
    .grid-3 {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 8px;
    }
    .grid-2 {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 8px;
    }
    .mouse-btns {
      display: grid;
      grid-template-columns: 1.45fr 1.6fr 1.45fr;
      gap: 8px;
      align-items: stretch;
    }
    .mouse-btns button {
      min-height: 145px;
      touch-action: none;
    }
    .wheel-track {
      position: relative;
      min-height: 145px;
      height: 145px;
      border-radius: 10px;
      border: 1px solid var(--key-border);
      background-color: var(--input-bg);
      background-image: repeating-linear-gradient(
        to bottom,
        transparent 0px,
        transparent 11px,
        var(--border) 11px,
        var(--border) 14px
      );
      background-size: 100% 14px;
      background-position: 0 0;
      box-shadow: inset 0 6px 12px rgba(0, 0, 0, 0.28), inset 0 -6px 12px rgba(0, 0, 0, 0.28);
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: space-between;
      padding: 8px 6px;
      color: var(--muted);
      user-select: none;
      -webkit-user-select: none;
      touch-action: none;
      cursor: ns-resize;
      overflow: hidden;
      margin-bottom: 3px;
      transition: border-color 0.12s ease, box-shadow 0.12s ease;
    }
    .wheel-track.active,
    .wheel-track.flinging {
      border-color: var(--accent);
      box-shadow: inset 0 6px 12px rgba(0, 0, 0, 0.28), inset 0 -6px 12px rgba(0, 0, 0, 0.28), 0 0 0 1px var(--accent);
    }
    .wheel-arrow {
      font-size: 0.7rem;
      line-height: 1;
      opacity: 0.7;
      pointer-events: none;
    }
    .wheel-badge {
      font-family: var(--mono);
      font-size: 0.72rem;
      font-weight: 700;
      padding: 4px 8px;
      border-radius: 6px;
      background: var(--chassis-sticky);
      border: 1px solid var(--border);
      color: var(--text);
      pointer-events: none;
      letter-spacing: 0.04em;
      text-align: center;
      line-height: 1.25;
    }
    .wheel-track.active .wheel-badge,
    .wheel-track.flinging .wheel-badge {
      border-color: var(--accent);
      color: var(--accent);
    }
    .dpad {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 8px;
      max-width: 268px;
      margin: 0 auto;
    }
    .dpad button {
      font-family: var(--mono);
      font-size: 1.08rem;
      min-height: 50px;
    }
    .dpad-spacer {
      visibility: hidden;
    }
    .toast {
      position: fixed;
      left: 50%;
      bottom: 18px;
      transform: translateX(-50%);
      background: #090a0c;
      border: 1px solid var(--border);
      color: #f9fafb;
      padding: 9px 16px;
      border-radius: 999px;
      font-size: 0.84rem;
      font-weight: 600;
      opacity: 0;
      pointer-events: none;
      transition: opacity 0.18s ease;
      z-index: 100;
      max-width: 90vw;
      white-space: nowrap;
      overflow: hidden;
      text-overflow: ellipsis;
      box-shadow: 0 6px 18px rgba(0, 0, 0, 0.35);
    }
    .toast.show {
      opacity: 1;
    }
  </style>
</head>
<body>
  <div class="container">
    <div class="card header-sticky">
      <div class="brand">
        <h1 class="title">ESP32-S3 USB Combo</h1>
        <span class="subtitle">USB BOOT HID · BIOS · 192.168.4.1</span>
      </div>
      <div class="header-right">
        <span id="wsPill" class="ws-pill">WS</span>
        <span id="bleBadge" class="badge">
          <span class="dot"></span>
          <span id="bleStatusText">대기 중</span>
        </span>
      </div>
    </div>

    <div class="mode-switch">
      <button type="button" id="rtModeBtn" class="mode-tab key-accent" onclick="setInputMode('realtime')">실시간 입력 모드</button>
      <button type="button" id="batchModeBtn" class="mode-tab key-mod" onclick="setInputMode('batch')">문장 전송 모드</button>
    </div>

    <div class="card">
      <div class="section-head">
        <p class="section-label" id="inputCardLabel">Realtime Keyboard</p>
        <span id="rtFeed" class="rt-feed">즉시 전송 대기</span>
      </div>
      <textarea id="textInput" autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false" placeholder="여기에 입력하면 한 낱자씩 즉시 전송됩니다..."></textarea>
      <div class="switch-list">
        <label class="switch-row hidden" id="enterOptRow">
          <span>전송 후 Enter 포함</span>
          <input type="checkbox" role="switch" class="switch" id="enterOpt" />
        </label>
      </div>
      <div class="ime-bar">
        <span id="imeDesc">영문만 입력 (대상 한/영 전환)</span>
        <div class="ime-actions">
          <button type="button" class="ime-sync-btn key-mod" onclick="syncImeOnly()">표시 맞춤</button>
          <button type="button" id="imeToggleBtn" class="ime-btn en" onclick="sendKey('ralt')">영문 모드</button>
        </div>
      </div>
      <div id="previewBox" class="preview">
        <div id="previewMain" class="preview-main"></div>
        <div id="previewSub" class="preview-sub"></div>
      </div>
      <div class="row">
        <button id="sendBatchBtn" class="key-accent btn-primary hidden" onclick="sendText()">전송 <span class="key-sub">SEND</span></button>
        <button class="key-mod btn-secondary" style="flex: 1;" id="clearBtn" onclick="clearText()">입력창 비우기 <span class="key-sub">CLR</span></button>
      </div>
    </div>

    <div class="card">
      <div class="section-head">
        <p class="section-label">Touchpad Mouse</p>
        <button type="button" id="dragLockBtn" class="ime-btn key-mod" onclick="toggleDragLock()">드래그 모드 OFF</button>
      </div>
      <div id="touchpad" class="touchpad">
        <span id="padHint" class="pad-hint">1손가락: 이동 · 탭: 좌클릭 · 더블탭 후 끌기: 드래그</span>
        <span id="padSub" class="pad-sub">2손가락 드래그: 스크롤 · 2손가락 탭: 우클릭</span>
      </div>
      <div class="sens-row">
        <span>감도</span>
        <input type="range" id="sensRange" min="0.5" max="10.0" step="0.1" value="1.5" />
        <span id="sensVal" class="sens-val">1.5x</span>
      </div>
      <div class="mouse-btns">
        <button id="leftMouseBtn" class="key-mod" onpointerdown="mouseBtnDown('left', event)" onpointerup="mouseBtnUp('left', event)" onpointercancel="mouseBtnUp('left', event)">좌클릭 <span class="key-sub">L-BTN</span></button>
        <div id="wheelTrack" class="wheel-track" role="slider" aria-label="세로 휠 스크롤 및 미들 클릭">
          <span class="wheel-arrow">▲</span>
          <span class="wheel-badge">WHEEL<br />MID</span>
          <span class="wheel-arrow">▼</span>
        </div>
        <button class="key-mod" onclick="mouseClick('right')">우클릭 <span class="key-sub">R-BTN</span></button>
      </div>
    </div>

    <div class="card">
      <p class="section-label">System &amp; Editing Keys</p>
      <div class="grid-3">
        <button class="key-accent" onclick="sendKey('enter')"><span class="mono">ENTER</span><span class="key-sub">줄바꿈</span></button>
        <button class="key-mod" onclick="sendKey('backspace')"><span class="mono">BKSP</span><span class="key-sub">지우기</span></button>
        <button onclick="sendKey('space')"><span class="mono">SPACE</span><span class="key-sub">공백</span></button>
        <button class="key-mod" onclick="sendKey('tab')"><span class="mono">TAB</span><span class="key-sub">이동</span></button>
        <button class="key-mod" onclick="sendKey('esc')"><span class="mono">ESC</span><span class="key-sub">취소</span></button>
        <button class="key-mod" onclick="sendKey('ralt')">한/영<span class="key-sub">R-ALT</span></button>
      </div>
    </div>

    <div class="card">
      <p class="section-label">Navigation Keys</p>
      <div class="grid-4" style="margin-bottom: 10px;">
        <button class="key-mod" onclick="sendKey('delete')"><span class="mono">DEL</span></button>
        <button class="key-mod" onclick="sendKey('home')"><span class="mono">HOME</span></button>
        <button class="key-mod" onclick="sendKey('end')"><span class="mono">END</span></button>
        <button class="key-mod" onclick="sendKey('page_up')"><span class="mono">PGUP</span></button>
      </div>
      <div class="grid-4" style="margin-bottom: 12px;">
        <button class="key-mod" onclick="sendKey('page_down')"><span class="mono">PGDN</span></button>
        <button class="key-mod" onclick="sendKey('ctrl_a')"><span class="mono">^A</span><span class="key-sub">전체</span></button>
        <button class="key-mod" onclick="sendKey('ctrl_z')"><span class="mono">^Z</span><span class="key-sub">실행취소</span></button>
        <button class="key-mod" onclick="sendKey('ctrl_x')"><span class="mono">^X</span><span class="key-sub">잘라내기</span></button>
      </div>
      <div class="grid-2" style="margin-bottom: 12px;">
        <button class="key-mod" onclick="sendKey('ctrl_c')">복사 <span class="key-sub">CTRL + C</span></button>
        <button class="key-mod" onclick="sendKey('ctrl_v')">붙여넣기 <span class="key-sub">CTRL + V</span></button>
      </div>
      <div class="dpad">
        <div class="dpad-spacer"></div>
        <button onclick="sendKey('up')">↑</button>
        <div class="dpad-spacer"></div>
        <button onclick="sendKey('left')">←</button>
        <button onclick="sendKey('down')">↓</button>
        <button onclick="sendKey('right')">→</button>
      </div>
    </div>

    <div class="card">
      <p class="section-label">BIOS &amp; Function Keys</p>
      <div class="grid-4" style="margin-bottom: 10px;">
        <button class="key-mod" onclick="sendKey('f1')"><span class="mono">F1</span></button>
        <button class="key-mod" onclick="sendKey('f2')"><span class="mono">F2</span><span class="key-sub">BIOS</span></button>
        <button class="key-mod" onclick="sendKey('f8')"><span class="mono">F8</span><span class="key-sub">BOOT</span></button>
        <button class="key-mod" onclick="sendKey('f10')"><span class="mono">F10</span><span class="key-sub">SAVE</span></button>
      </div>
      <div class="grid-4" style="margin-bottom: 10px;">
        <button class="key-mod" onclick="sendKey('f11')"><span class="mono">F11</span></button>
        <button class="key-mod" onclick="sendKey('f12')"><span class="mono">F12</span><span class="key-sub">BOOT</span></button>
        <button class="key-mod" onclick="sendKey('alt_tab')"><span class="mono">ALT+TAB</span></button>
        <button class="key-mod" onclick="sendKey('ctrl_alt_del')"><span class="mono">C+A+DEL</span></button>
      </div>
      <div class="row">
        <button class="key-mod" style="flex: 1;" onclick="enterBootloaderMode()">업로드 모드 전환 <span class="key-sub">ROM BOOTLOADER (COM3)</span></button>
      </div>
    </div>
  </div>

  <div id="toast" class="toast"></div>

  <script>
    const CHO = ['r','R','s','e','E','f','a','q','Q','t','T','d','w','W','c','z','x','v','g'];
    const JUNG = ['k','o','i','O','j','p','u','P','h','hk','ho','hl','y','n','nj','np','nl','b','m','ml','l'];
    const JONG = ['','r','R','rt','s','sw','sg','e','f','fr','fa','fq','ft','fx','fv','fg','a','q','qt','t','T','d','w','c','z','x','v','g'];
    const COMPAT_JAMO = {
      'ㄱ':'r','ㄲ':'R','ㄳ':'rt','ㄴ':'s','ㄵ':'sw','ㄶ':'sg','ㄷ':'e','ㄸ':'E','ㄹ':'f',
      'ㄺ':'fr','ㄻ':'fa','ㄼ':'fq','ㄽ':'ft','ㄾ':'fx','ㄿ':'fv','ㅀ':'fg','ㅁ':'a','ㅂ':'q',
      'ㅃ':'Q','ㅄ':'qt','ㅅ':'t','ㅆ':'T','ㅇ':'d','ㅈ':'w','ㅉ':'W','ㅊ':'c','ㅋ':'z',
      'ㅌ':'x','ㅍ':'v','ㅎ':'g',
      'ㅏ':'k','ㅐ':'o','ㅑ':'i','ㅒ':'O','ㅓ':'j','ㅔ':'p','ㅕ':'u','ㅖ':'P','ㅗ':'h',
      'ㅘ':'hk','ㅙ':'ho','ㅚ':'hl','ㅛ':'y','ㅜ':'n','ㅝ':'nj','ㅞ':'np','ㅟ':'nl','ㅠ':'b',
      'ㅡ':'m','ㅢ':'ml','ㅣ':'l'
    };

    function hangulToDubeolsik(input) {
      let out = '';
      for (const ch of input) {
        const code = ch.codePointAt(0);
        if (code >= 0xAC00 && code <= 0xD7A3) {
          const offset = code - 0xAC00;
          const cho = Math.floor(offset / (21 * 28));
          const jung = Math.floor((offset % (21 * 28)) / 28);
          const jong = offset % 28;
          out += CHO[cho] + JUNG[jung] + JONG[jong];
        } else if (COMPAT_JAMO[ch]) {
          out += COMPAT_JAMO[ch];
        } else if (code >= 0x1100 && code <= 0x1112) {
          out += CHO[code - 0x1100];
        } else if (code >= 0x1161 && code <= 0x1175) {
          out += JUNG[code - 0x1161];
        } else if (code >= 0x11A8 && code <= 0x11C2) {
          out += JONG[code - 0x11A7];
        } else {
          out += ch;
        }
      }
      return out;
    }

    function filterByImeMode(input, mode) {
      if (mode === 'ko') {
        return input.replace(/[A-Za-z]/g, '');
      }
      return input.replace(/[^\x00-\x7F]/g, '');
    }

    function toRealtimeKeySeq(input, mode) {
      const filtered = filterByImeMode(input, mode);
      if (mode === 'ko') {
        return hangulToDubeolsik(filtered).replace(/[^\x00-\x7F]/g, '');
      }
      return filtered;
    }

    function computeKeyDiff(prevSeq, nextSeq) {
      let common = 0;
      const minLen = Math.min(prevSeq.length, nextSeq.length);
      while (common < minLen && prevSeq[common] === nextSeq[common]) {
        common++;
      }
      return {
        backspaces: prevSeq.length - common,
        insert: nextSeq.slice(common)
      };
    }

    const CHO_COMPAT = ['ㄱ','ㄲ','ㄴ','ㄷ','ㄸ','ㄹ','ㅁ','ㅂ','ㅃ','ㅅ','ㅆ','ㅇ','ㅈ','ㅉ','ㅊ','ㅋ','ㅌ','ㅍ','ㅎ'];
    const JUNG_COMPAT = ['ㅏ','ㅐ','ㅑ','ㅒ','ㅓ','ㅔ','ㅕ','ㅖ','ㅗ','ㅘ','ㅙ','ㅚ','ㅛ','ㅜ','ㅝ','ㅞ','ㅟ','ㅠ','ㅡ','ㅢ','ㅣ'];
    const KEY_TO_CHO = {
      'r':0,'R':1,'s':2,'e':3,'E':4,'f':5,'a':6,'q':7,'Q':8,'t':9,
      'T':10,'d':11,'w':12,'W':13,'c':14,'z':15,'x':16,'v':17,'g':18
    };
    const KEY_TO_JUNG = {
      'k':0,'o':1,'i':2,'O':3,'j':4,'p':5,'u':6,'P':7,'h':8,
      'y':12,'n':13,'b':17,'m':18,'l':20
    };
    const KEY_TO_JONG = {
      'r':1,'R':2,'s':4,'e':7,'f':8,'a':16,'q':17,'t':19,'T':20,
      'd':21,'w':22,'c':23,'z':24,'x':25,'v':26,'g':27
    };
    const COMBINE_JUNG = {
      '8,0':9, '8,1':10, '8,20':11,
      '13,4':14, '13,5':15, '13,20':16,
      '18,20':19
    };
    const COMBINE_JONG = {
      '1,t':3, '4,w':5, '4,g':6,
      '8,r':9, '8,a':10, '8,q':11, '8,t':12, '8,x':13, '8,v':14, '8,g':15,
      '17,t':18
    };
    const SPLIT_JONG = {
      1:[0,0], 2:[0,1], 3:[1,9], 4:[0,2], 5:[4,12], 6:[4,18], 7:[0,3], 8:[0,5],
      9:[8,0], 10:[8,6], 11:[8,7], 12:[8,9], 13:[8,16], 14:[8,17], 15:[8,18],
      16:[0,6], 17:[0,7], 18:[17,9], 19:[0,9], 20:[0,10], 21:[0,11], 22:[0,12],
      23:[0,14], 24:[0,15], 25:[0,16], 26:[0,17], 27:[0,18]
    };

    function dubeolsikToHangul(keys) {
      let out = '';
      let cho = -1, jung = -1, jong = 0;

      function flush() {
        if (cho >= 0 && jung >= 0) {
          out += String.fromCharCode(0xAC00 + (cho * 21 + jung) * 28 + jong);
        } else if (cho >= 0) {
          out += CHO_COMPAT[cho];
        } else if (jung >= 0) {
          out += JUNG_COMPAT[jung];
        }
        cho = -1; jung = -1; jong = 0;
      }

      for (const rawCh of keys) {
        const ch = (rawCh >= 'A' && rawCh <= 'Z' && !'REQTWOP'.includes(rawCh))
          ? rawCh.toLowerCase() : rawCh;
        const isCho = Object.prototype.hasOwnProperty.call(KEY_TO_CHO, ch);
        const isJung = Object.prototype.hasOwnProperty.call(KEY_TO_JUNG, ch);

        if (!isCho && !isJung) {
          flush();
          out += rawCh;
          continue;
        }

        if (isCho) {
          const cIdx = KEY_TO_CHO[ch];
          if (cho >= 0 && jung >= 0) {
            if (jong === 0) {
              if (Object.prototype.hasOwnProperty.call(KEY_TO_JONG, ch)) {
                jong = KEY_TO_JONG[ch];
                continue;
              }
            } else {
              const comboKey = jong + ',' + ch;
              if (Object.prototype.hasOwnProperty.call(COMBINE_JONG, comboKey)) {
                jong = COMBINE_JONG[comboKey];
                continue;
              }
            }
          }
          flush();
          cho = cIdx;
        } else {
          const jIdx = KEY_TO_JUNG[ch];
          if (cho >= 0 && jung < 0) {
            jung = jIdx;
          } else if (cho >= 0 && jung >= 0 && jong === 0) {
            const comboKey = jung + ',' + jIdx;
            if (Object.prototype.hasOwnProperty.call(COMBINE_JUNG, comboKey)) {
              jung = COMBINE_JUNG[comboKey];
            } else {
              flush();
              jung = jIdx;
            }
          } else if (cho >= 0 && jung >= 0 && jong > 0) {
            const [remJong, nextCho] = SPLIT_JONG[jong];
            jong = remJong;
            flush();
            cho = nextCho;
            jung = jIdx;
          } else {
            flush();
            jung = jIdx;
          }
        }
      }
      flush();
      return out;
    }

    const textInput = document.getElementById('textInput');
    const enterOpt = document.getElementById('enterOpt');
    const enterOptRow = document.getElementById('enterOptRow');
    const imeDesc = document.getElementById('imeDesc');
    const imeToggleBtn = document.getElementById('imeToggleBtn');
    const rtModeBtn = document.getElementById('rtModeBtn');
    const batchModeBtn = document.getElementById('batchModeBtn');
    const inputCardLabel = document.getElementById('inputCardLabel');
    const rtFeed = document.getElementById('rtFeed');
    const sendBatchBtn = document.getElementById('sendBatchBtn');
    const clearBtn = document.getElementById('clearBtn');
    const previewBox = document.getElementById('previewBox');
    const previewMain = document.getElementById('previewMain');
    const previewSub = document.getElementById('previewSub');
    const bleBadge = document.getElementById('bleBadge');
    const bleStatusText = document.getElementById('bleStatusText');
    const wsPill = document.getElementById('wsPill');
    const touchpad = document.getElementById('touchpad');
    const padHint = document.getElementById('padHint');
    const padSub = document.getElementById('padSub');
    const sensRange = document.getElementById('sensRange');
    const sensVal = document.getElementById('sensVal');
    const dragLockBtn = document.getElementById('dragLockBtn');
    const leftMouseBtn = document.getElementById('leftMouseBtn');
    const wheelTrack = document.getElementById('wheelTrack');
    const toastEl = document.getElementById('toast');

    let toastTimer = null;
    let hostImeMode = 'en';
    let inputMode = 'realtime';
    let prevKeySeq = '';
    let isComposing = false;
    let lastEmptyBkspAt = 0;
    let lastEnterAt = 0;
    let lastFilterWarnAt = 0;
    let ws = null;
    let wsConnected = false;
    let bleConnected = false;
    let dragLocked = false;
    let leftBtnHeld = false;
    let sensitivity = parseFloat(sensRange.value) || 1.5;

    function setInputMode(mode) {
      inputMode = mode === 'batch' ? 'batch' : 'realtime';
      const isRt = inputMode === 'realtime';

      rtModeBtn.classList.toggle('key-accent', isRt);
      rtModeBtn.classList.toggle('key-mod', !isRt);
      batchModeBtn.classList.toggle('key-accent', !isRt);
      batchModeBtn.classList.toggle('key-mod', isRt);

      inputCardLabel.textContent = isRt ? 'Realtime Keyboard' : 'Batch Text Input';
      rtFeed.classList.toggle('hidden', !isRt);
      enterOptRow.classList.toggle('hidden', isRt);
      sendBatchBtn.classList.toggle('hidden', isRt);
      clearBtn.style.flex = isRt ? '1' : '';
      updateImeButton();

      prevKeySeq = toRealtimeKeySeq(textInput.value, hostImeMode);
      if (isRt) {
        rtFeed.textContent = '즉시 전송 대기';
      }
      updatePreview();
    }

    function updateImeButton() {
      const isKo = hostImeMode === 'ko';
      imeToggleBtn.textContent = isKo ? '한글 모드' : '영문 모드';
      imeToggleBtn.classList.toggle('key-accent', isKo);
      imeToggleBtn.classList.toggle('en', !isKo);
      imeDesc.textContent = isKo
        ? '한글만 입력 (클릭 시 한/영 전환)'
        : '영문만 입력 (클릭 시 한/영 전환)';
      const isRt = inputMode === 'realtime';
      if (isKo) {
        textInput.placeholder = isRt
          ? '한글 모드: 한글을 입력하면 낱자씩 즉시 전송됩니다...'
          : '한글 모드: 전송할 한글 문장을 입력하세요...';
      } else {
        textInput.placeholder = isRt
          ? '영문 모드: 영어를 입력하면 한 글자씩 즉시 전송됩니다...'
          : '영문 모드: 전송할 영문 문장을 입력하세요...';
      }
    }

    function toggleHostIme() {
      hostImeMode = hostImeMode === 'ko' ? 'en' : 'ko';
      if (inputMode === 'realtime') {
        textInput.value = '';
        prevKeySeq = '';
      } else {
        prevKeySeq = toRealtimeKeySeq(textInput.value, hostImeMode);
      }
      updateImeButton();
      updatePreview();
    }

    function syncImeOnly() {
      toggleHostIme();
      showToast(hostImeMode === 'ko'
        ? '표시를 한글 모드로 맞췄습니다 (키 전송 안 함)'
        : '표시를 영문 모드로 맞췄습니다 (키 전송 안 함)');
    }

    function showToast(msg) {
      toastEl.textContent = msg;
      toastEl.classList.add('show');
      clearTimeout(toastTimer);
      toastTimer = setTimeout(() => toastEl.classList.remove('show'), 2000);
    }

    function updatePreview() {
      const raw = textInput.value;
      if (raw.length === 0) {
        previewBox.style.display = 'none';
        return;
      }

      const filtered = filterByImeMode(raw, hostImeMode);
      const sentKeys = toRealtimeKeySeq(raw, hostImeMode);
      const expected = hostImeMode === 'ko' ? dubeolsikToHangul(sentKeys) : sentKeys;
      const modeLabel = hostImeMode === 'ko' ? '한글' : '영문';

      previewBox.style.display = 'block';
      if (sentKeys.length === 0) {
        previewMain.textContent = '예상 출력 (' + modeLabel + '): (전송 가능한 문자가 없습니다)';
        previewSub.textContent = hostImeMode === 'ko'
          ? '한글 모드에서는 한글·숫자·기호만 전송됩니다.'
          : '영문 모드에서는 영어·숫자·기호만 전송됩니다.';
        return;
      }

      previewMain.textContent = '예상 출력 (' + modeLabel + '): ' + expected;
      if (raw !== filtered) {
        previewSub.textContent = hostImeMode === 'ko'
          ? '한글 모드: 영문 알파벳은 제외됩니다.'
          : '영문 모드: 한글 문자는 제외됩니다.';
      } else if (sentKeys !== expected) {
        previewSub.textContent = '전송 키코드: ' + sentKeys;
      } else {
        previewSub.textContent = '';
      }
    }

    function sendRealtimeDiff(backspaces, insertText) {
      if (backspaces > 0) {
        let rem = backspaces;
        while (rem > 0) {
          const step = Math.min(64, rem);
          if (wsConnected && ws && ws.readyState === WebSocket.OPEN) {
            ws.send('b:' + step);
          } else {
            for (let i = 0; i < step; i++) {
              postForm('/api/key', { key: 'backspace' }, true);
            }
          }
          rem -= step;
        }
      }

      if (insertText.length > 0) {
        if (wsConnected && ws && ws.readyState === WebSocket.OPEN) {
          for (let i = 0; i < insertText.length; i += 160) {
            ws.send('t:' + insertText.slice(i, i + 160));
          }
        } else {
          postForm('/api/text', { text: insertText, enter: '0', hangul: '0' }, true);
        }
      }

      const parts = [];
      if (backspaces > 0) parts.push('BKSP×' + backspaces);
      if (insertText.length > 0) parts.push('"' + insertText.replace(/\n/g, '↵') + '"');
      rtFeed.textContent = parts.length > 0 ? parts.join(' → ') : '즉시 전송 대기';
    }

    function triggerRealtimeEnter() {
      sendKey('enter');
      rtFeed.textContent = 'ENTER';
      textInput.value = '';
      prevKeySeq = '';
      updatePreview();
    }

    function warnFilteredIfNeeded(raw, filtered) {
      if (raw === filtered) return;
      const msg = hostImeMode === 'ko'
        ? '한글 모드에서는 한글만 입력됩니다'
        : '영문 모드에서는 영어만 입력됩니다';
      rtFeed.textContent = hostImeMode === 'ko' ? '영문 제외됨' : '한글 제외됨';
      const now = performance.now();
      if (now - lastFilterWarnAt > 1500) {
        lastFilterWarnAt = now;
        showToast(msg);
      }
    }

    function processRealtimeTextChange() {
      let val = textInput.value;
      if (val.endsWith('\n')) {
        const withoutNl = val.slice(0, -1);
        const filtered = filterByImeMode(withoutNl, hostImeMode);
        warnFilteredIfNeeded(withoutNl, filtered);
        const nextSeq = toRealtimeKeySeq(withoutNl, hostImeMode);
        const diff = computeKeyDiff(prevKeySeq, nextSeq);
        if (diff.backspaces > 0 || diff.insert.length > 0) {
          sendRealtimeDiff(diff.backspaces, diff.insert);
        }
        triggerRealtimeEnter();
        return;
      }

      const filtered = filterByImeMode(val, hostImeMode);
      warnFilteredIfNeeded(val, filtered);
      const nextSeq = toRealtimeKeySeq(val, hostImeMode);
      const diff = computeKeyDiff(prevKeySeq, nextSeq);
      prevKeySeq = nextSeq;

      if (diff.backspaces > 0 || diff.insert.length > 0) {
        sendRealtimeDiff(diff.backspaces, diff.insert);
      }

      // Trim rolling buffer on long sessions when cursor is at the end
      if (!isComposing && val.length > 80 && textInput.selectionStart === val.length) {
        textInput.value = val.slice(40);
        prevKeySeq = toRealtimeKeySeq(textInput.value, hostImeMode);
      }

      updatePreview();
    }

    textInput.addEventListener('compositionstart', () => {
      isComposing = true;
    });

    textInput.addEventListener('compositionend', () => {
      isComposing = false;
      if (inputMode === 'realtime') {
        processRealtimeTextChange();
      }
    });

    textInput.addEventListener('keydown', (e) => {
      if (inputMode !== 'realtime') return;

      if (e.key === 'Tab' || e.keyCode === 9) {
        e.preventDefault();
        sendKey('tab');
        rtFeed.textContent = 'TAB';
        return;
      }

      if ((e.key === 'Enter' || e.keyCode === 13) && !e.isComposing) {
        e.preventDefault();
        lastEnterAt = performance.now();
        triggerRealtimeEnter();
        return;
      }

      if ((e.key === 'Backspace' || e.keyCode === 8) && textInput.value.length === 0) {
        e.preventDefault();
        lastEmptyBkspAt = performance.now();
        sendKey('backspace');
        rtFeed.textContent = 'BKSP';
      }
    });

    textInput.addEventListener('beforeinput', (e) => {
      if (inputMode !== 'realtime') return;

      if (e.inputType === 'insertLineBreak' || e.inputType === 'insertParagraph' ||
          (e.inputType === 'insertText' && e.data === '\n')) {
        e.preventDefault();
        if (performance.now() - lastEnterAt > 60) {
          lastEnterAt = performance.now();
          triggerRealtimeEnter();
        }
        return;
      }

      if (e.inputType === 'deleteContentBackward' && textInput.value.length === 0) {
        e.preventDefault();
        if (performance.now() - lastEmptyBkspAt > 60) {
          lastEmptyBkspAt = performance.now();
          sendKey('backspace');
          rtFeed.textContent = 'BKSP';
        }
      }
    });

    textInput.addEventListener('input', () => {
      if (inputMode === 'realtime') {
        processRealtimeTextChange();
      } else {
        updatePreview();
      }
    });

    sensRange.addEventListener('input', () => {
      sensitivity = parseFloat(sensRange.value) || 1.5;
      sensVal.textContent = sensitivity.toFixed(1) + 'x';
    });

    function clearText() {
      textInput.value = '';
      prevKeySeq = '';
      if (inputMode === 'realtime') {
        rtFeed.textContent = '입력창 비움';
      }
      updatePreview();
      textInput.focus();
    }

    async function postForm(url, params, silent) {
      try {
        const res = await fetch(url, {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: new URLSearchParams(params)
        });
        const data = await res.json();
        if (typeof data.connected === 'boolean') {
          setBleStatus(data.connected);
        }
        if (!silent) {
          showToast(data.message || (data.ok ? '전송 완료' : '전송 실패'));
        }
        return data;
      } catch (err) {
        if (!silent) {
          showToast('ESP32 연결 오류');
        }
        return { ok: false };
      }
    }

    async function sendText() {
      const raw = textInput.value;
      if (!raw && !enterOpt.checked) {
        showToast('입력된 텍스트가 없습니다');
        return;
      }
      const payload = toRealtimeKeySeq(raw, hostImeMode);
      if (!payload && !enterOpt.checked) {
        showToast(hostImeMode === 'ko'
          ? '한글 모드에서는 한글만 입력됩니다'
          : '영문 모드에서는 영어만 입력됩니다');
        return;
      }
      const res = await postForm('/api/text', {
        text: payload,
        enter: enterOpt.checked ? '1' : '0',
        hangul: hostImeMode === 'ko' ? '1' : '0'
      }, false);
      if (res.ok) {
        textInput.value = '';
        prevKeySeq = '';
        updatePreview();
      }
    }

    async function sendKey(key) {
      if (wsConnected && ws && ws.readyState === WebSocket.OPEN) {
        ws.send('k:' + key);
        if (key === 'ralt' && bleConnected) {
          toggleHostIme();
        }
        if (inputMode === 'realtime') {
          rtFeed.textContent = key.toUpperCase();
        }
        return;
      }
      const res = await postForm('/api/key', { key }, false);
      if (res.ok && key === 'ralt') {
        toggleHostIme();
      }
    }

    // --- WebSocket + Touchpad Mouse ---
    function connectWs() {
      const host = location.hostname || '192.168.4.1';
      try {
        ws = new WebSocket('ws://' + host + ':81');
      } catch (_) {
        scheduleWsReconnect();
        return;
      }
      ws.onopen = () => {
        wsConnected = true;
        wsPill.classList.add('on');
        wsPill.textContent = 'WS ON';
        ws.send('p');
      };
      ws.onclose = () => {
        wsConnected = false;
        wsPill.classList.remove('on');
        wsPill.textContent = 'WS';
        scheduleWsReconnect();
      };
      ws.onerror = () => {
        wsConnected = false;
      };
      ws.onmessage = (ev) => {
        if (ev.data === 'ok:1') {
          setBleStatus(true, false);
        } else if (ev.data === 'ok:0') {
          setBleStatus(false, false);
          showToast('USB 미연결 (PC USB 포트를 확인하세요)');
        }
      };
    }

    let wsReconnectTimer = null;
    function scheduleWsReconnect() {
      if (wsReconnectTimer) return;
      wsReconnectTimer = setTimeout(() => {
        wsReconnectTimer = null;
        connectWs();
      }, 1500);
    }

    function sendWsOrHttp(wsMsg, httpUrl, httpParams) {
      if (wsConnected && ws && ws.readyState === WebSocket.OPEN) {
        ws.send(wsMsg);
        return;
      }
      postForm(httpUrl, httpParams, true);
    }

    function clampDelta(v) {
      return Math.max(-127, Math.min(127, Math.trunc(v)));
    }

    function sendMouseMove(dx, dy, wheel) {
      if (dx === 0 && dy === 0 && wheel === 0) return;
      if (wsConnected && ws && ws.readyState === WebSocket.OPEN) {
        if (dx !== 0 || dy !== 0) {
          ws.send('m:' + clampDelta(dx) + ',' + clampDelta(dy));
        }
        if (wheel !== 0) {
          ws.send('w:' + clampDelta(wheel));
        }
      } else {
        postForm('/api/mouse/move', {
          dx: String(clampDelta(dx)),
          dy: String(clampDelta(dy)),
          wheel: String(clampDelta(wheel))
        }, true);
      }
    }

    function mouseBtnChar(btn) {
      return btn === 'right' ? 'r' : (btn === 'middle' ? 'm' : 'l');
    }

    function mouseClick(btn) {
      sendWsOrHttp('c:' + mouseBtnChar(btn), '/api/mouse/click', { btn, action: 'click' });
    }

    function mouseBtnDown(btn, ev) {
      if (ev) {
        ev.preventDefault();
        if (ev.currentTarget && ev.currentTarget.setPointerCapture && ev.pointerId !== undefined) {
          try { ev.currentTarget.setPointerCapture(ev.pointerId); } catch (_) {}
        }
      }
      if (btn === 'left') {
        if (leftBtnHeld) return;
        leftBtnHeld = true;
        updateDragUi();
      }
      sendWsOrHttp('d:' + mouseBtnChar(btn), '/api/mouse/click', { btn, action: 'down' });
    }

    function mouseBtnUp(btn, ev) {
      if (ev) ev.preventDefault();
      if (btn === 'left') {
        if (!leftBtnHeld && !dragLocked) return;
        leftBtnHeld = false;
        dragLocked = false;
        updateDragUi();
      }
      sendWsOrHttp('u:' + mouseBtnChar(btn), '/api/mouse/click', { btn, action: 'up' });
    }

    let tapDragging = false;
    let lastSingleTapAt = 0;
    let tapHoldTimer = null;

    function updateDragUi() {
      const activeDrag = dragLocked || tapDragging || leftBtnHeld;
      dragLockBtn.textContent = dragLocked ? '드래그 모드 ON' : '드래그 모드 OFF';
      dragLockBtn.classList.toggle('key-accent', dragLocked);
      dragLockBtn.classList.toggle('key-mod', !dragLocked);
      leftMouseBtn.classList.toggle('pressed', activeDrag);
      touchpad.classList.toggle('dragging', activeDrag);
      if (leftBtnHeld) {
        padHint.textContent = '좌클릭 누른 채 드래그 중 · 패드에서 이동';
        padSub.textContent = '좌클릭에서 손을 떼면 드래그가 놓아집니다';
      } else if (tapDragging) {
        padHint.textContent = '더블탭 드래그 중 (좌클릭 유지)';
        padSub.textContent = '손가락을 떼면 드래그가 해제됩니다';
      } else if (dragLocked) {
        padHint.textContent = '드래그 모드 ON · 손가락으로 이동';
        padSub.textContent = '상단 버튼 또는 좌클릭을 누르면 해제됩니다';
      } else {
        padHint.textContent = '1손가락: 이동 · 탭: 좌클릭 · 더블탭/좌클릭+끌기: 드래그';
        padSub.textContent = '2손가락 드래그: 스크롤 · 2손가락 탭: 우클릭';
      }
    }

    function toggleDragLock() {
      dragLocked = !dragLocked;
      if (!dragLocked) tapDragging = false;
      updateDragUi();
      const act = dragLocked ? 'down' : 'up';
      const prefix = dragLocked ? 'd:l' : 'u:l';
      sendWsOrHttp(prefix, '/api/mouse/click', { btn: 'left', action: act });
    }

    function startTapDrag() {
      if (tapHoldTimer) {
        clearTimeout(tapHoldTimer);
        tapHoldTimer = null;
      }
      if (tapDragging || dragLocked) return;
      tapDragging = true;
      lastSingleTapAt = 0;
      updateDragUi();
      sendWsOrHttp('d:l', '/api/mouse/click', { btn: 'left', action: 'down' });
    }

    function endTapDrag() {
      if (tapHoldTimer) {
        clearTimeout(tapHoldTimer);
        tapHoldTimer = null;
      }
      if (!tapDragging) return;
      tapDragging = false;
      updateDragUi();
      if (!dragLocked) {
        sendWsOrHttp('u:l', '/api/mouse/click', { btn: 'left', action: 'up' });
      }
    }

    let touchStartTime = 0;
    let lastPadTouchEndAt = 0;
    let maxTouches = 0;
    let totalMove = 0;
    let lastX = 0, lastY = 0;
    let lastTwoY = 0;
    let accX = 0, accY = 0, accWheel = 0;
    let lastSendMs = 0;

    function flushMouse(force) {
      const now = performance.now();
      if (!force && now - lastSendMs < 16) return;
      const dx = Math.trunc(accX);
      const dy = Math.trunc(accY);
      const wheel = Math.trunc(accWheel);
      if (dx !== 0 || dy !== 0 || wheel !== 0) {
        accX -= dx;
        accY -= dy;
        accWheel -= wheel;
        sendMouseMove(dx, dy, wheel);
        lastSendMs = now;
      }
    }

    touchpad.addEventListener('touchstart', (e) => {
      e.preventDefault();
      touchpad.classList.add('active');
      const touches = e.targetTouches;
      if (touches.length === 1) {
        const now = performance.now();
        touchStartTime = now;
        maxTouches = 1;
        totalMove = 0;
        lastX = touches[0].clientX;
        lastY = touches[0].clientY;
        accX = 0; accY = 0; accWheel = 0;
        if (tapHoldTimer) {
          clearTimeout(tapHoldTimer);
          tapHoldTimer = null;
        }
        if (!dragLocked && !leftBtnHeld && (now - lastSingleTapAt) < 280) {
          tapHoldTimer = setTimeout(startTapDrag, 140);
        }
      } else if (touches.length >= 2) {
        if (tapHoldTimer) {
          clearTimeout(tapHoldTimer);
          tapHoldTimer = null;
        }
        maxTouches = 2;
        lastTwoY = (touches[0].clientY + touches[1].clientY) / 2;
      }
    }, { passive: false });

    touchpad.addEventListener('touchmove', (e) => {
      e.preventDefault();
      const touches = e.targetTouches;
      if (touches.length === 1 && maxTouches === 1) {
        const cx = touches[0].clientX;
        const cy = touches[0].clientY;
        const rawDx = cx - lastX;
        const rawDy = cy - lastY;
        lastX = cx;
        lastY = cy;
        totalMove += Math.hypot(rawDx, rawDy);
        if (!dragLocked && !leftBtnHeld && !tapDragging && tapHoldTimer && totalMove >= 4) {
          startTapDrag();
        }
        accX += rawDx * sensitivity;
        accY += rawDy * sensitivity;
        flushMouse(false);
      } else if (touches.length >= 2) {
        const midY = (touches[0].clientY + touches[1].clientY) / 2;
        const dy = midY - lastTwoY;
        lastTwoY = midY;
        totalMove += Math.abs(dy);
        accWheel += dy * 0.12;
        flushMouse(false);
      }
    }, { passive: false });

    touchpad.addEventListener('touchend', (e) => {
      e.preventDefault();
      lastPadTouchEndAt = performance.now();
      flushMouse(true);
      const touches = e.targetTouches;
      if (touches.length === 1) {
        lastX = touches[0].clientX;
        lastY = touches[0].clientY;
      }
      if (touches.length === 0) {
        touchpad.classList.remove('active');
        if (tapDragging) {
          endTapDrag();
          maxTouches = 0;
          return;
        }
        if (tapHoldTimer) {
          clearTimeout(tapHoldTimer);
          tapHoldTimer = null;
        }
        if (!leftBtnHeld) {
          const dt = performance.now() - touchStartTime;
          if (dt < 230 && totalMove < 10) {
            if (maxTouches >= 2) {
              lastSingleTapAt = 0;
              mouseClick('right');
            } else {
              lastSingleTapAt = performance.now();
              mouseClick('left');
            }
          } else {
            lastSingleTapAt = 0;
          }
        }
        maxTouches = 0;
      }
    }, { passive: false });

    touchpad.addEventListener('touchcancel', () => {
      touchpad.classList.remove('active');
      endTapDrag();
      maxTouches = 0;
    });

    // --- Vertical Wheel Track (Tap=MID, Drag=Step Scroll, Fling=Inertia) ---
    const WHEEL_PX_PER_NOTCH = 15;
    let wheelGrooveY = 0;
    let wheelAcc = 0;
    let wheelStartTime = 0;
    let wheelLastY = 0;
    let wheelLastMoveAt = 0;
    let wheelTotalMove = 0;
    let wheelVelY = 0;
    let wheelFlingVel = 0;
    let wheelFlingRaf = null;
    let wheelFlingLastTs = 0;
    let wheelLastTouchEndAt = 0;

    function stopWheelFling() {
      wheelFlingVel = 0;
      if (wheelFlingRaf !== null) {
        cancelAnimationFrame(wheelFlingRaf);
        wheelFlingRaf = null;
      }
      wheelTrack.classList.remove('flinging');
    }

    function applyWheelDeltaPx(dy) {
      wheelGrooveY = (wheelGrooveY + dy) % 1400;
      wheelTrack.style.backgroundPosition = '0 ' + wheelGrooveY.toFixed(1) + 'px';
      // Smartphone-style natural scroll: swipe up (dy < 0) -> wheel < 0 (scroll down)
      wheelAcc += dy / WHEEL_PX_PER_NOTCH;
      const steps = Math.trunc(wheelAcc);
      if (steps !== 0) {
        wheelAcc -= steps;
        sendMouseMove(0, 0, steps);
      }
    }

    function stepWheelFling(ts) {
      if (Math.abs(wheelFlingVel) < 0.04) {
        stopWheelFling();
        return;
      }
      const dt = Math.min(32, Math.max(4, ts - wheelFlingLastTs));
      wheelFlingLastTs = ts;
      applyWheelDeltaPx(wheelFlingVel * dt);
      wheelFlingVel *= Math.pow(0.92, dt / 16.67);
      wheelFlingRaf = requestAnimationFrame(stepWheelFling);
    }

    function startWheelFling(vel) {
      stopWheelFling();
      wheelFlingVel = Math.max(-4.5, Math.min(4.5, vel));
      wheelFlingLastTs = performance.now();
      wheelTrack.classList.add('flinging');
      wheelFlingRaf = requestAnimationFrame(stepWheelFling);
    }

    wheelTrack.addEventListener('touchstart', (e) => {
      e.preventDefault();
      stopWheelFling();
      wheelTrack.classList.add('active');
      const t = e.targetTouches[0];
      if (!t) return;
      const now = performance.now();
      wheelStartTime = now;
      wheelLastMoveAt = now;
      wheelLastY = t.clientY;
      wheelTotalMove = 0;
      wheelVelY = 0;
      wheelAcc = 0;
    }, { passive: false });

    wheelTrack.addEventListener('touchmove', (e) => {
      e.preventDefault();
      const t = e.targetTouches[0];
      if (!t) return;
      const now = performance.now();
      const dy = t.clientY - wheelLastY;
      const dt = Math.max(1, now - wheelLastMoveAt);
      wheelLastY = t.clientY;
      wheelLastMoveAt = now;
      wheelTotalMove += Math.abs(dy);
      wheelVelY = wheelVelY * 0.45 + (dy / dt) * 0.55;
      applyWheelDeltaPx(dy);
    }, { passive: false });

    wheelTrack.addEventListener('touchend', (e) => {
      e.preventDefault();
      const now = performance.now();
      wheelLastTouchEndAt = now;
      if (e.targetTouches.length === 0) {
        wheelTrack.classList.remove('active');
        if (wheelTotalMove < 8 && (now - wheelStartTime) < 240) {
          mouseClick('middle');
          return;
        }
        if ((now - wheelLastMoveAt) < 90 && Math.abs(wheelVelY) > 0.22) {
          startWheelFling(wheelVelY);
        }
      }
    }, { passive: false });

    wheelTrack.addEventListener('touchcancel', () => {
      wheelTrack.classList.remove('active');
      stopWheelFling();
    });

    // Desktop mouse fallback on wheel track
    let wheelDeskDown = false;
    wheelTrack.addEventListener('mousedown', (e) => {
      if (performance.now() - wheelLastTouchEndAt < 600) return;
      stopWheelFling();
      wheelDeskDown = true;
      const now = performance.now();
      wheelStartTime = now;
      wheelLastMoveAt = now;
      wheelLastY = e.clientY;
      wheelTotalMove = 0;
      wheelVelY = 0;
      wheelAcc = 0;
      wheelTrack.classList.add('active');
    });
    window.addEventListener('mousemove', (e) => {
      if (!wheelDeskDown) return;
      const now = performance.now();
      const dy = e.clientY - wheelLastY;
      const dt = Math.max(1, now - wheelLastMoveAt);
      wheelLastY = e.clientY;
      wheelLastMoveAt = now;
      wheelTotalMove += Math.abs(dy);
      wheelVelY = wheelVelY * 0.45 + (dy / dt) * 0.55;
      applyWheelDeltaPx(dy);
    });
    window.addEventListener('mouseup', () => {
      if (!wheelDeskDown) return;
      wheelDeskDown = false;
      wheelTrack.classList.remove('active');
      const now = performance.now();
      if (wheelTotalMove < 6 && (now - wheelStartTime) < 240) {
        mouseClick('middle');
        return;
      }
      if ((now - wheelLastMoveAt) < 90 && Math.abs(wheelVelY) > 0.22) {
        startWheelFling(wheelVelY);
      }
    });

    // Desktop mouse fallback testing on touchpad
    let deskDown = false;
    let deskMoved = 0;
    touchpad.addEventListener('mousedown', (e) => {
      if (performance.now() - lastPadTouchEndAt < 600) return;
      deskDown = true;
      deskMoved = 0;
      lastX = e.clientX;
      lastY = e.clientY;
      touchpad.classList.add('active');
    });
    window.addEventListener('mousemove', (e) => {
      if (!deskDown) return;
      const dx = e.clientX - lastX;
      const dy = e.clientY - lastY;
      lastX = e.clientX;
      lastY = e.clientY;
      deskMoved += Math.hypot(dx, dy);
      accX += dx * sensitivity;
      accY += dy * sensitivity;
      flushMouse(false);
    });
    window.addEventListener('mouseup', () => {
      if (!deskDown) return;
      deskDown = false;
      touchpad.classList.remove('active');
      flushMouse(true);
      if (deskMoved < 4) mouseClick('left');
    });

    async function enterBootloaderMode() {
      if (!confirm('펌웨어 업로드를 위해 ESP32-S3를 ROM 부트로더(COM 포트) 모드로 재부팅할까요?')) {
        return;
      }
      await postForm('/api/bootloader', {}, false);
    }

    function setBleStatus(connected, isBoot) {
      bleConnected = connected;
      bleBadge.classList.toggle('connected', connected);
      bleStatusText.textContent = connected ? (isBoot ? 'USB (BIOS)' : 'USB 연결') : '대기 중';
      if (!connected && (dragLocked || tapDragging || leftBtnHeld)) {
        dragLocked = false;
        tapDragging = false;
        leftBtnHeld = false;
        updateDragUi();
      }
      if (!connected) {
        stopWheelFling();
      }
    }

    async function pollStatus() {
      try {
        const res = await fetch('/api/status');
        const data = await res.json();
        setBleStatus(!!data.connected, !!data.boot);
      } catch (_) {
      }
    }

    setInputMode('realtime');
    connectWs();
    pollStatus();
    setInterval(pollStatus, 1500);
  </script>
</body>
</html>
)rawliteral";
