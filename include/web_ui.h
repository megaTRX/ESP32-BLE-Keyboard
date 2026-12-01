#pragma once

#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="ko">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" />
  <title>ESP32 BLE Keyboard</title>
  <style>
    :root {
      --bg: #0f172a;
      --card: #1e293b;
      --card-border: #334155;
      --text: #f8fafc;
      --muted: #94a3b8;
      --accent: #3b82f6;
      --accent-hover: #2563eb;
      --ok: #22c55e;
      --warn: #f59e0b;
      --err: #ef4444;
      --btn: #334155;
      --btn-active: #475569;
    }
    * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
    body {
      margin: 0;
      padding: 14px;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Noto Sans KR", sans-serif;
      background: var(--bg);
      color: var(--text);
      line-height: 1.4;
    }
    .container {
      max-width: 520px;
      margin: 0 auto;
      display: flex;
      flex-direction: column;
      gap: 12px;
    }
    .card {
      background: var(--card);
      border: 1px solid var(--card-border);
      border-radius: 14px;
      padding: 14px;
    }
    .header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
    }
    .title {
      font-size: 1.08rem;
      font-weight: 700;
      margin: 0;
    }
    .badge {
      display: inline-flex;
      align-items: center;
      gap: 6px;
      font-size: 0.85rem;
      font-weight: 600;
      padding: 5px 10px;
      border-radius: 999px;
      background: rgba(245, 158, 11, 0.16);
      color: #fbbf24;
      white-space: nowrap;
    }
    .badge.connected {
      background: rgba(34, 197, 94, 0.16);
      color: #4ade80;
    }
    .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: currentColor;
    }
    textarea {
      width: 100%;
      min-height: 88px;
      padding: 11px;
      border-radius: 10px;
      border: 1px solid var(--card-border);
      background: #0f172a;
      color: var(--text);
      font-size: 1rem;
      resize: vertical;
      outline: none;
    }
    textarea:focus {
      border-color: var(--accent);
    }
    .options {
      display: flex;
      flex-wrap: wrap;
      gap: 12px;
      margin: 10px 0;
      font-size: 0.9rem;
      color: var(--muted);
    }
    .options label {
      display: inline-flex;
      align-items: center;
      gap: 6px;
      cursor: pointer;
      user-select: none;
    }
    .options input[type="checkbox"] {
      width: 18px;
      height: 18px;
      accent-color: var(--accent);
    }
    .preview {
      font-size: 0.85rem;
      color: var(--muted);
      background: rgba(15, 23, 42, 0.7);
      border: 1px solid var(--card-border);
      border-radius: 8px;
      padding: 8px 10px;
      margin-bottom: 10px;
      word-break: break-all;
      display: none;
    }
    .preview-main {
      color: var(--text);
      font-weight: 600;
    }
    .preview-sub {
      font-size: 0.76rem;
      color: var(--muted);
      margin-top: 3px;
    }
    .ime-bar {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      margin-bottom: 10px;
      font-size: 0.85rem;
      color: var(--muted);
    }
    .ime-btn {
      min-height: 32px;
      padding: 4px 12px;
      font-size: 0.82rem;
      border-radius: 999px;
      background: rgba(59, 130, 246, 0.18);
      color: #93c5fd;
      border: 1px solid rgba(59, 130, 246, 0.4);
    }
    .ime-btn.en {
      background: rgba(148, 163, 184, 0.16);
      color: #cbd5e1;
      border-color: var(--card-border);
    }
    .row {
      display: flex;
      gap: 8px;
    }
    button {
      border: none;
      border-radius: 10px;
      padding: 12px 10px;
      font-size: 0.92rem;
      font-weight: 600;
      color: var(--text);
      background: var(--btn);
      cursor: pointer;
      min-height: 46px;
      transition: transform 0.05s ease, background 0.12s ease;
      user-select: none;
    }
    button:active {
      transform: scale(0.97);
      background: var(--btn-active);
    }
    .btn-primary {
      background: var(--accent);
      flex: 1;
    }
    .btn-primary:active {
      background: var(--accent-hover);
    }
    .btn-secondary {
      min-width: 78px;
    }
    .section-label {
      font-size: 0.82rem;
      font-weight: 600;
      color: var(--muted);
      margin: 0 0 8px 0;
      letter-spacing: 0.02em;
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
    .dpad {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 8px;
      max-width: 280px;
      margin: 0 auto;
    }
    .dpad-spacer {
      visibility: hidden;
    }
    .toast {
      position: fixed;
      left: 50%;
      bottom: 18px;
      transform: translateX(-50%);
      background: #020617;
      border: 1px solid var(--card-border);
      color: var(--text);
      padding: 9px 16px;
      border-radius: 999px;
      font-size: 0.86rem;
      opacity: 0;
      pointer-events: none;
      transition: opacity 0.2s ease;
      z-index: 100;
      max-width: 90vw;
      white-space: nowrap;
      overflow: hidden;
      text-overflow: ellipsis;
    }
    .toast.show {
      opacity: 1;
    }
  </style>
</head>
<body>
  <div class="container">
    <div class="card header">
      <h1 class="title">ESP32 BLE 키보드</h1>
      <span id="bleBadge" class="badge">
        <span class="dot"></span>
        <span id="bleStatusText">대기 중</span>
      </span>
    </div>

    <div class="card">
      <p class="section-label">텍스트 입력</p>
      <textarea id="textInput" placeholder="전송할 영문/한글 문장을 입력하세요..."></textarea>
      <div class="options">
        <label><input type="checkbox" id="enterOpt" /> 전송 후 Enter 포함</label>
        <label><input type="checkbox" id="hangulOpt" checked /> 한글 → 두벌식 자동 변환</label>
      </div>
      <div class="ime-bar">
        <span>대상 기기 입력 모드 (미리보기 기준)</span>
        <button type="button" id="imeToggleBtn" class="ime-btn" onclick="toggleHostIme()">한글 모드</button>
      </div>
      <div id="previewBox" class="preview">
        <div id="previewMain" class="preview-main"></div>
        <div id="previewSub" class="preview-sub"></div>
      </div>
      <div class="row">
        <button class="btn-primary" onclick="sendText()">전송</button>
        <button class="btn-secondary" onclick="clearText()">지우기</button>
      </div>
    </div>

    <div class="card">
      <p class="section-label">기본 / 제어 키</p>
      <div class="grid-3">
        <button onclick="sendKey('enter')">Enter</button>
        <button onclick="sendKey('backspace')">Backspace</button>
        <button onclick="sendKey('space')">Space</button>
        <button onclick="sendKey('tab')">Tab</button>
        <button onclick="sendKey('esc')">ESC</button>
        <button onclick="sendKey('ralt')">한/영 (R-Alt)</button>
      </div>
    </div>

    <div class="card">
      <p class="section-label">단축키</p>
      <div class="grid-2">
        <button onclick="sendKey('ctrl_c')">복사 (Ctrl+C)</button>
        <button onclick="sendKey('ctrl_v')">붙여넣기 (Ctrl+V)</button>
      </div>
    </div>

    <div class="card">
      <p class="section-label">방향키</p>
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
      <p class="section-label">볼륨 조절</p>
      <div class="grid-3">
        <button onclick="sendKey('vol_down')">볼륨 -</button>
        <button onclick="sendKey('vol_mute')">음소거</button>
        <button onclick="sendKey('vol_up')">볼륨 +</button>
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
        } else {
          out += ch;
        }
      }
      return out;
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
    const hangulOpt = document.getElementById('hangulOpt');
    const imeToggleBtn = document.getElementById('imeToggleBtn');
    const previewBox = document.getElementById('previewBox');
    const previewMain = document.getElementById('previewMain');
    const previewSub = document.getElementById('previewSub');
    const bleBadge = document.getElementById('bleBadge');
    const bleStatusText = document.getElementById('bleStatusText');
    const toastEl = document.getElementById('toast');
    let toastTimer = null;
    let hostImeMode = 'ko';

    function updateImeButton() {
      const isKo = hostImeMode === 'ko';
      imeToggleBtn.textContent = isKo ? '한글 모드' : '영문 모드';
      imeToggleBtn.classList.toggle('en', !isKo);
    }

    function toggleHostIme() {
      hostImeMode = hostImeMode === 'ko' ? 'en' : 'ko';
      updateImeButton();
      updatePreview();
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

      const sentKeys = hangulOpt.checked
        ? hangulToDubeolsik(raw)
        : raw.replace(/[^\x00-\x7F]/g, '');
      const expected = hostImeMode === 'ko' ? dubeolsikToHangul(sentKeys) : sentKeys;
      const modeLabel = hostImeMode === 'ko' ? '한글' : '영문';

      previewBox.style.display = 'block';
      if (sentKeys.length === 0) {
        previewMain.textContent = '예상 출력: (전송 가능한 문자가 없습니다)';
        previewSub.textContent = '한글 → 두벌식 자동 변환을 켜면 한글을 전송할 수 있습니다.';
        return;
      }

      previewMain.textContent = '예상 출력 (' + modeLabel + '): ' + expected;
      if (sentKeys !== expected) {
        previewSub.textContent = '전송 키코드: ' + sentKeys;
      } else if (!hangulOpt.checked && raw !== sentKeys) {
        previewSub.textContent = '한글 변환 꺼짐: 한글 문자는 제외됩니다.';
      } else {
        previewSub.textContent = '';
      }
    }

    textInput.addEventListener('input', updatePreview);
    hangulOpt.addEventListener('change', updatePreview);

    function clearText() {
      textInput.value = '';
      updatePreview();
      textInput.focus();
    }

    async function postForm(url, params) {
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
        showToast(data.message || (data.ok ? '전송 완료' : '전송 실패'));
        return data;
      } catch (err) {
        showToast('ESP32 연결 오류');
        return { ok: false };
      }
    }

    async function sendText() {
      const raw = textInput.value;
      if (!raw && !enterOpt.checked) {
        showToast('입력된 텍스트가 없습니다');
        return;
      }
      const payload = hangulOpt.checked ? hangulToDubeolsik(raw) : raw;
      const res = await postForm('/api/text', {
        text: payload,
        enter: enterOpt.checked ? '1' : '0',
        hangul: hangulOpt.checked ? '1' : '0'
      });
      if (res.ok) {
        textInput.value = '';
        updatePreview();
      }
    }

    async function sendKey(key) {
      const res = await postForm('/api/key', { key });
      if (res.ok && key === 'ralt') {
        toggleHostIme();
      }
    }

    function setBleStatus(connected) {
      bleBadge.classList.toggle('connected', connected);
      bleStatusText.textContent = connected ? '연결됨' : '대기 중';
    }

    async function pollStatus() {
      try {
        const res = await fetch('/api/status');
        const data = await res.json();
        setBleStatus(!!data.connected);
      } catch (_) {
      }
    }

    pollStatus();
    setInterval(pollStatus, 1500);
  </script>
</body>
</html>
)rawliteral";
