#include "web.hpp"
#include <algorithm>
#include <cstring>
#include <emscripten.h>
#include <emscripten/html5.h>

EM_JS_DEPS(web, "$UTF8ToString,$stringToNewUTF8");

// ---- Sound -----------------------------------------------------------------
EM_JS(void, js_audio_init, (), {
    const A = Module.snd = { raw: {}, buf: {}, music: {}, vol: {}, ctx: null, voices: 0 };
    A.start = () => {
        if (!A.ctx) {
            const C = window.AudioContext || window.webkitAudioContext; if (!C) return;
            try { A.ctx = new C(); } catch (e) { return; }
            A.out = A.ctx.createDynamicsCompressor(); A.out.threshold.value = -10; A.out.ratio.value = 5; A.out.connect(A.ctx.destination);
            for (const id in A.raw) A.make(id);
            const t = A.ctx.currentTime + 0.08; for (const id in A.music) A.play(id, t);
        }
        if (A.ctx.state !== 'running') A.ctx.resume().catch(() => {});
    };
    A.make = id => { const r = A.raw[id], b = A.ctx.createBuffer(1, r.d.length, r.rate); b.copyToChannel(r.d, 0); A.buf[id] = b; };
    A.play = (id, t) => { const m = A.music[id], b = A.ctx.createBuffer(2, m.l.length, m.rate); b.copyToChannel(m.l, 0); b.copyToChannel(m.r, 1); m.gain = A.ctx.createGain(); m.gain.gain.value = A.vol[id] || 0; m.gain.connect(A.out); m.src = A.ctx.createBufferSource(); m.src.buffer = b; m.src.loop = true; m.src.connect(m.gain); m.src.start(t); };
    for (const e of ['pointerdown', 'mousedown', 'keydown', 'touchend']) window.addEventListener(e, A.start, { capture: true, passive: true }); // browsers only allow sound after a press
    document.addEventListener('visibilitychange', () => { if (A.ctx) (document.hidden ? A.ctx.suspend() : A.ctx.resume()).catch(() => {}); });
});
EM_JS(void, js_sound, (int id, const float* p, int n, int rate), { const A = Module.snd; A.raw[id] = { d: HEAPF32.slice(p >> 2, (p >> 2) + n), rate }; if (A.ctx) A.make(id); });
EM_JS(void, js_music, (int id, const float* l, const float* r, int n, int rate), { const A = Module.snd; A.music[id] = { l: HEAPF32.slice(l >> 2, (l >> 2) + n), r: HEAPF32.slice(r >> 2, (r >> 2) + n), rate }; if (A.ctx) A.play(id, A.ctx.currentTime + 0.05); });
EM_JS(void, js_play, (int id, float vol, float rate, float pan), {
    const A = Module.snd; if (!A.ctx || A.ctx.state !== 'running' || !A.buf[id] || A.voices > 26) return;
    const s = A.ctx.createBufferSource(), g = A.ctx.createGain(); s.buffer = A.buf[id]; s.playbackRate.value = rate; g.gain.value = vol; s.connect(g);
    if (A.ctx.createStereoPanner) { const p = A.ctx.createStereoPanner(); p.pan.value = pan; g.connect(p); p.connect(A.out); } else g.connect(A.out);
    A.voices++; s.onended = () => { A.voices--; }; s.start();
});
EM_JS(void, js_music_vol, (int id, float v), { const A = Module.snd, m = A.music[id]; if (A.vol[id] === v) return; A.vol[id] = v; if (m && m.gain) m.gain.gain.setTargetAtTime(v, A.ctx.currentTime, 0.05); });

// ---- Saved settings ----------------------------------------------------------
EM_JS(char*, js_load, (), { let s = ""; try { s = localStorage.getItem('meowbonk') || ""; } catch (e) {} return stringToNewUTF8(s); });
EM_JS(void, js_save, (const char* s), { try { localStorage.setItem('meowbonk', UTF8ToString(s)); } catch (e) {} });

// ---- Online duels: a WebRTC data channel between two browsers ----------------
// A six digit code is all the players share. The public PeerJS broker matches it up and passes one
// message each way; after that the browsers talk directly. Long copy-and-paste codes need no broker.
EM_JS(int, js_net_ok, (), { return typeof RTCPeerConnection === 'function' ? 1 : 0; });
EM_JS(int, js_net_invited, (), { return /^#(join=.+|[0-9]{6})$/.test(location.hash) ? 1 : 0; });
EM_JS(void, js_net_close, (), { const N = Module.net; if (!N) return; Module.net = null; N.link && N.link.close(); try { N.pc && N.pc.close(); } catch (e) {} N.ui && N.ui.remove(); });
EM_JS(void, js_net_open, (int host, int longCode), {
    const N = Module.net = { state: 1, inbox: [], ch: null, pc: null, ui: null, link: null };
    if (location.hash.startsWith('#join=')) longCode = 1;
    const el = (tag, css, text) => { const e = document.createElement(tag); e.style.cssText = css; if (text) e.textContent = text; return e; };
    const root = N.ui = el('div', 'position:fixed;left:50%;top:54%;transform:translate(-50%,-50%);width:min(520px,88vw);box-sizing:border-box;padding:18px 22px;background:#fff4df;border:4px solid #2b2140;border-radius:22px;font:600 16px system-ui,sans-serif;color:#2b2140;display:grid;gap:10px;z-index:5;max-height:82vh;overflow:auto');
    root.addEventListener('keydown', e => e.stopPropagation()); root.addEventListener('keyup', e => e.stopPropagation());
    const label = t => { const e = el('div', 'line-height:1.35', t); root.append(e); return e; };
    const row = el('div', 'display:flex;flex-wrap:wrap;gap:10px');
    const button = (t, f, into) => { const e = el('button', 'justify-self:start;border:3px solid #2b2140;border-radius:14px;background:#ffd23f;padding:9px 18px;font:700 16px system-ui,sans-serif;color:#2b2140;cursor:pointer', t); e.onclick = f; (into || root).append(e); return e; };
    const enable = (b, on) => { b.disabled = !on; b.style.opacity = on ? 1 : 0.45; };
    const copy = async (text, btn) => { try { await navigator.clipboard.writeText(text); } catch (e) { const a = el('textarea', 'position:fixed;opacity:0'); a.value = text; document.body.append(a); a.select(); document.execCommand('copy'); a.remove(); } btn.textContent = 'Copied!'; };
    let status; const say = t => { status.textContent = t; };

    const fresh = () => {
        if (N.pc) { N.pc.onconnectionstatechange = null; N.pc.close(); }
        const pc = N.pc = new RTCPeerConnection({ iceServers: [{ urls: ['stun:stun.l.google.com:19302', 'stun:stun.cloudflare.com:3478'] }] });
        pc.onconnectionstatechange = () => { if (pc.connectionState !== 'failed') return; if (N.state === 2) N.state = 3; else say('Could not reach your friend. Some networks block direct connections; try another network.'); };
        return pc;
    };
    const wire = ch => {
        N.ch = ch; ch.binaryType = 'arraybuffer';
        ch.onopen = () => { N.state = 2; root.style.display = 'none'; N.link && N.link.close(); if (document.hidden) { const was = document.title; document.title = 'Your friend is here! - ' + was; document.addEventListener('visibilitychange', () => { document.title = was; }, { once: true }); } };
        ch.onclose = () => { if (N.ch === ch && N.state === 2) N.state = 3; };
        ch.onmessage = e => { if (e.data instanceof ArrayBuffer && N.inbox.length < 240) N.inbox.push(new Uint8Array(e.data)); };
    };
    const ready = pc => new Promise(r => { if (pc.iceGatheringState === 'complete') return r(); const t = setTimeout(r, 2500); pc.onicegatheringstatechange = () => { if (pc.iceGatheringState === 'complete') { clearTimeout(t); r(); } }; });
    window.addEventListener('pagehide', () => { try { N.link && N.link.close(); N.ch && N.ch.close(); N.pc && N.pc.close(); } catch (e) {} });

    if (longCode) {
        const b64 = u => btoa(String.fromCharCode(...u)).split('+').join('-').split('/').join('_').split('=').join("");
        const un64 = s => Uint8Array.from(atob(s.split('-').join('+').split('_').join('/')), c => c.charCodeAt(0));
        const pipe = async (u, t) => new Uint8Array(await new Response(new Blob([u]).stream().pipeThrough(t)).arrayBuffer());
        const pack = async d => { const u = new TextEncoder().encode(JSON.stringify([d.type, d.sdp])); return typeof CompressionStream === 'function' ? 'z' + b64(await pipe(u, new CompressionStream('deflate'))) : 'p' + b64(u); };
        const unpack = async s => { s = s.split('#join=').pop().split(' ').join("").trim(); const u = un64(s.slice(1)); const [type, sdp] = JSON.parse(new TextDecoder().decode(s[0] === 'z' ? await pipe(u, new DecompressionStream('deflate')) : u)); return { type, sdp }; };
        const area = (ro, hint) => { const e = el('textarea', 'width:100%;box-sizing:border-box;height:64px;border-radius:12px;border:3px solid #cdb890;background:#fffdf7;padding:8px;font:13px ui-monospace,monospace;color:#2b2140;resize:none'); e.readOnly = ro; e.placeholder = hint; e.setAttribute('aria-label', hint); root.append(e); return e; };
        const pc = fresh();
        if (host) {
            wire(pc.createDataChannel('duel')); label('1. Send this long code to your friend.'); const out = area(true, 'Making a code…'); const b = button('Copy code', () => copy(out.value, b)); enable(b, false);
            label('2. Paste the reply they send back.'); const inp = area(false, 'Paste the reply here'); button('Connect', async () => { try { await pc.setRemoteDescription(await unpack(inp.value)); say('Connecting…'); } catch (e) { say('That does not look like a reply. Copy the whole thing and try again.'); } }); status = label("");
            (async () => { await pc.setLocalDescription(await pc.createOffer()); await ready(pc); out.value = await pack(pc.localDescription); enable(b, true); })().catch(() => say('This browser would not make a code.'));
        } else {
            pc.ondatachannel = e => wire(e.channel); label('1. Paste the long code from your friend.'); const inp = area(false, 'Paste the code here'); let out, b;
            const join = async () => { try { await pc.setRemoteDescription(await unpack(inp.value)); await pc.setLocalDescription(await pc.createAnswer()); say('Making a reply…'); await ready(pc); out.value = await pack(pc.localDescription); enable(b, true); say('Send the reply back. The duel starts when your friend pastes it.'); } catch (e) { say('That does not look like a code. Copy the whole thing and try again.'); } };
            button('Use code', join); label('2. Send this reply back.'); out = area(true, 'Your reply appears here'); b = button('Copy reply', () => copy(out.value, b)); enable(b, false); status = label("");
            if (location.hash.startsWith('#join=')) { inp.value = location.hash.slice(6); history.replaceState(null, "", location.pathname + location.search); join(); }
        }
        document.body.append(root); return;
    }

    const NAME = 'meowbonk-duel-', random = () => Math.random().toString(36).slice(2, 12);
    const barred = () => { if (Module.net !== N) return; N.link && N.link.close(); say('This page does not allow online duels. Open the downloaded game file instead.'); };
    document.addEventListener('securitypolicyviolation', e => { if (e.effectiveDirective === 'connect-src') barred(); });
    const meet = (id, on) => { // one line to the broker, kept open until the cats have met
        const token = random(); let ws = null, beat = 0, again = 0, misses = 0, over = false;
        const link = { send: (type, dst, payload) => { if (ws && ws.readyState === 1) ws.send(JSON.stringify({ type, dst, payload })); }, close: () => { over = true; clearInterval(beat); clearTimeout(again); try { ws && ws.close(); } catch (e) {} } };
        const lost = () => { clearInterval(beat); if (over) return; misses++; if (misses > 2) say('Cannot reach the code service. Check your internet, or use long codes.'); again = setTimeout(open, Math.min(5000, 600 * misses)); };
        const open = () => {
            try { ws = new WebSocket('wss://0.peerjs.com/peerjs?key=peerjs&version=1.5.4&id=' + id + '&token=' + token); } catch (e) { barred(); return; }
            ws.onmessage = e => { let m; try { m = JSON.parse(e.data); } catch (x) { return; } if (over || !m) return; if (m.type === 'OPEN') misses = 0; on(m); };
            ws.onclose = lost; clearInterval(beat); beat = setInterval(() => link.send('HEARTBEAT'), 5000);
        };
        again = setTimeout(open, 0); return link;
    };
    if (host) {
        label('Tell your friend this code:'); const box = el('div', 'font:800 58px/1.1 ui-monospace,monospace;letter-spacing:4px;text-align:center;padding:10px 0;background:#fffdf7;border:3px solid #cdb890;border-radius:16px;user-select:all', '··· ···'); root.append(box); root.append(row);
        let code = "", shown = false, clashes = 0; const b = button('Copy code', () => copy(code, b), row); enable(b, false); let b2 = null;
        if (location.protocol.startsWith('http') && window.top === window) { b2 = button('Copy link', () => copy(location.href.split('#')[0] + '#' + code, b2), row); enable(b2, false); }
        status = label('Getting a code…');
        const answer = async m => {
            const pc = fresh(); pc.ondatachannel = e => wire(e.channel); say('Found your friend! Connecting…');
            try { await pc.setRemoteDescription(m.payload.sdp); await pc.setLocalDescription(await pc.createAnswer()); await ready(pc); if (N.pc === pc) N.link.send('ANSWER', m.src, { sdp: pc.localDescription, type: 'data', connectionId: m.payload.connectionId }); } catch (e) { if (N.pc === pc) say('Waiting for your friend to type it in…'); }
        };
        const start = () => {
            const u = new Uint32Array(1); crypto.getRandomValues(u); code = String(u[0] % 1000000).padStart(6, '0');
            N.link = meet(NAME + code, m => {
                if (m.type === 'OPEN') { shown = true; clashes = 0; box.textContent = code.slice(0, 3) + ' ' + code.slice(3); enable(b, true); if (b2) enable(b2, true); say('Waiting for your friend to type it in…'); }
                else if (m.type === 'ID-TAKEN' && (!shown || ++clashes > 6)) { shown = false; clashes = 0; N.link.close(); start(); } // after a dropout the broker may still hold our own code for a moment
                else if (m.type === 'OFFER' && N.state === 1 && m.payload && m.payload.sdp) answer(m);
            });
        };
        start();
    } else {
        label('Type the 6 numbers from your friend:'); const inp = el('input', 'width:100%;box-sizing:border-box;font:800 50px/1.1 ui-monospace,monospace;letter-spacing:4px;text-align:center;padding:10px 0;background:#fffdf7;border:3px solid #cdb890;border-radius:16px;color:#2b2140'); inp.inputMode = 'numeric'; inp.autocomplete = 'off'; inp.placeholder = '000 000'; inp.setAttribute('aria-label', 'Code from your friend'); root.append(inp);
        const digits = () => Array.from(inp.value.split('#').pop()).filter(c => c >= '0' && c <= '9').join("").slice(0, 6); let trying = "";
        const join = async () => {
            const code = trying = digits(); if (code.length !== 6) { say('The code has 6 numbers.'); return; }
            if (N.link) N.link.close(); const pc = fresh(), id = 'dc_' + random(); let answered = false, wait = 0; wire(pc.createDataChannel('duel')); say('Looking for your friend…');
            const nobody = () => { clearTimeout(wait); if (N.pc !== pc || answered) return; N.link && N.link.close(); say('No cat is waiting with that code. Check the numbers and try again.'); };
            try { await pc.setLocalDescription(await pc.createOffer()); await ready(pc); } catch (e) { say('This browser would not start a duel.'); return; }
            if (N.pc !== pc || Module.net !== N) return;
            N.link = meet(NAME + 'guest-' + random(), m => {
                if (answered || N.pc !== pc) return;
                if (m.type === 'OPEN') { N.link.send('OFFER', NAME + code, { sdp: pc.localDescription, type: 'data', connectionId: id, label: 'duel', reliable: true, serialization: 'raw' }); clearTimeout(wait); wait = setTimeout(nobody, 12000); }
                else if (m.type === 'EXPIRE') nobody();
                else if (m.type === 'ANSWER' && m.src === NAME + code && m.payload) { answered = true; clearTimeout(wait); say('Found your friend! Connecting…'); pc.setRemoteDescription(m.payload.sdp).catch(() => say('That did not work. Try the code once more.')); }
            });
        };
        inp.oninput = () => { const d = digits(); if (d.length === 6 && d !== trying) join(); else if (d.length < 6) trying = ""; }; inp.onkeydown = e => { if (e.key === 'Enter') join(); };
        root.append(row); button('Join', join, row); status = label("");
        if (js_net_invited()) { inp.value = location.hash.slice(1); history.replaceState(null, "", location.pathname + location.search); join(); } else setTimeout(() => inp.focus(), 50);
    }
    const alt = el('button', 'justify-self:start;border:0;background:none;padding:0;font:600 13px system-ui,sans-serif;color:#7a6a58;text-decoration:underline;cursor:pointer', 'Code not working? Use long codes instead'); alt.onclick = () => { js_net_close(); js_net_open(host, 1); }; root.append(alt);
    document.body.append(root);
});
EM_JS(int, js_net_state, (), { return Module.net ? Module.net.state : 0; });
EM_JS(void, js_net_send, (const uint8_t* p, int n), { const N = Module.net; if (N && N.state === 2 && N.ch.readyState === 'open' && N.ch.bufferedAmount < 200000) try { N.ch.send(HEAPU8.slice(p, p + n)); } catch (e) {} });
EM_JS(int, js_net_size, (), { const N = Module.net; return N && N.inbox.length ? N.inbox[0].length : -1; });
EM_JS(void, js_net_take, (uint8_t* p), { HEAPU8.set(Module.net.inbox.shift(), p); });

namespace web {
Vec2 mouse, mouseDelta; bool mouseDown = false, mouseHit = false, locked = false, usedMouse = false, usedTouch = false, blurred = false; float wheel = 0; std::vector<Finger> fingers;
static std::vector<std::string> held, fresh;
static bool has(const std::vector<std::string>& v, const char* c) { return std::find(v.begin(), v.end(), c) != v.end(); }
bool down(const char* c) { return has(held, c); } bool hit(const char* c) { return has(fresh, c); } bool anyKey() { return !fresh.empty(); }

static bool onKey(int type, const EmscriptenKeyboardEvent* e, void*) {
    if (type == EMSCRIPTEN_EVENT_KEYUP) { std::erase(held, std::string(e->code)); return false; }
    if (e->ctrlKey || e->metaKey || e->altKey) return false; if (!e->repeat) { if (!has(held, e->code)) held.push_back(e->code); fresh.push_back(e->code); usedMouse = false; }
    static const char* eat[] = {"Space", "ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "Tab", "Slash", "Quote", "Backspace", "Enter", "NumpadEnter"}; for (auto k : eat) if (!std::strcmp(e->code, k)) return true; return false;
}
static bool onMouse(int type, const EmscriptenMouseEvent* e, void*) {
    if (type == EMSCRIPTEN_EVENT_MOUSEUP) { mouseDown = false; return false; } usedMouse = true;
    if (!locked) mouse = {(float)e->clientX, (float)e->clientY}; if (type == EMSCRIPTEN_EVENT_MOUSEMOVE) { float dx = clampf((float)e->movementX, -300, 300), dy = clampf((float)e->movementY, -300, 300); mouseDelta = mouseDelta + Vec2{dx, dy}; return false; }
    if (type == EMSCRIPTEN_EVENT_MOUSEDOWN) { mouseDown = true; if (e->button == 0) mouseHit = true; EM_ASM({ if (document.activeElement && document.activeElement !== document.body) document.activeElement.blur(); window.focus(); }); } return true;
}
static bool onTouch(int type, const EmscriptenTouchEvent* e, void*) {
    usedTouch = true; for (int i = 0; i < e->numTouches; i++) { auto& t = e->touches[i]; if (!t.isChanged) continue; Vec2 p{(float)t.clientX, (float)t.clientY};
        if (type == EMSCRIPTEN_EVENT_TOUCHSTART) { fingers.push_back({t.identifier, p, p, p}); mouse = p; mouseHit = true; mouseDown = true; usedMouse = true; } else for (auto& f : fingers) if (f.id == t.identifier) { if (type == EMSCRIPTEN_EVENT_TOUCHMOVE) { f.pos = p; if (&f == &fingers[0]) { mouse = p; } } else f.gone = true, mouseDown = false; } }
    return true;
}
static bool onLock(int, const EmscriptenPointerlockChangeEvent* e, void*) { locked = e->isActive; return false; }
static bool onWheel(int, const EmscriptenWheelEvent* e, void*) { wheel += clampf((float)e->deltaY * (e->deltaMode ? 30.f : 1.f), -200, 200); return true; }
static bool onBlur(int, const EmscriptenFocusEvent*, void*) { held.clear(); mouseDown = false; blurred = true; return false; }
static bool onHide(int, const EmscriptenVisibilityChangeEvent* e, void*) { if (e->hidden) { held.clear(); blurred = true; } return false; }

void init() {
    auto W = EMSCRIPTEN_EVENT_TARGET_WINDOW; js_audio_init(); emscripten_set_keydown_callback(W, nullptr, false, onKey); emscripten_set_keyup_callback(W, nullptr, false, onKey); emscripten_set_mousedown_callback("#canvas", nullptr, false, onMouse); emscripten_set_mouseup_callback(W, nullptr, false, onMouse); emscripten_set_mousemove_callback(W, nullptr, false, onMouse);
    emscripten_set_touchstart_callback("#canvas", nullptr, false, onTouch); emscripten_set_touchmove_callback("#canvas", nullptr, false, onTouch); emscripten_set_touchend_callback("#canvas", nullptr, false, onTouch); emscripten_set_touchcancel_callback("#canvas", nullptr, false, onTouch); emscripten_set_wheel_callback("#canvas", nullptr, false, onWheel); emscripten_set_blur_callback(W, nullptr, false, onBlur); emscripten_set_visibilitychange_callback(nullptr, false, onHide); emscripten_set_pointerlockchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, false, onLock);
    EM_ASM({ document.getElementById('canvas').addEventListener('contextmenu', e => e.preventDefault()); });
}
void endFrame() { fresh.clear(); mouseDelta = {}; mouseHit = false; wheel = 0; blurred = false; std::erase_if(fingers, [](const Finger& f) { return f.gone; }); for (auto& f : fingers) f.fresh = false, f.last = f.pos; }

static bool padsOk = false; void startFrame() { padsOk = emscripten_sample_gamepad_data() == EMSCRIPTEN_RESULT_SUCCESS; }
int padCount() { if (!padsOk) return 0; int n = 0; for (int i = 0; i < emscripten_get_num_gamepads(); i++) { EmscriptenGamepadEvent g; if (emscripten_get_gamepad_status(i, &g) == EMSCRIPTEN_RESULT_SUCCESS && g.connected && g.numButtons >= 10) n++; } return n; }
Pad pad(int want) {
    Pad p; int n = 0; if (!padsOk) return p; for (int i = 0; i < emscripten_get_num_gamepads(); i++) { EmscriptenGamepadEvent g; if (emscripten_get_gamepad_status(i, &g) != EMSCRIPTEN_RESULT_SUCCESS || !g.connected || g.numButtons < 10) continue; if (n++ != want) continue; p.on = true; auto dz = [](double a, double b) { Vec2 v{(float)a, (float)b}; float l = length(v); return l < .2f ? Vec2{} : v * (std::min(1.f, (l - .2f) / .75f) / l); }; p.move = dz(g.axis[0], -g.axis[1]); if (g.numAxes >= 4) p.look = dz(g.axis[2], g.axis[3]); auto b = [&](int k) { return k < g.numButtons && g.digitalButton[k]; };
        if (b(12)) p.move.y = 1; if (b(13)) p.move.y = -1; if (b(14)) p.move.x = -1; if (b(15)) p.move.x = 1; p.jump = p.accept = b(0); p.back = b(1); p.slide = b(1) || b(7) || b(6); p.attack = b(2) || b(5); p.special = b(3) || b(4); p.start = b(9); p.navX = p.move.x > .6f ? 1 : p.move.x < -.6f ? -1 : 0; p.navY = p.move.y > .6f ? -1 : p.move.y < -.6f ? 1 : 0; }
    return p;
}
void lockPointer(bool on) { if (on && !locked && !usedTouch) EM_ASM({ try { const p = document.getElementById('canvas').requestPointerLock(); if (p && p.catch) p.catch(() => {}); } catch (e) {} }); else if (!on && locked) emscripten_exit_pointerlock(); }
void fullscreen() { EM_ASM({ try { const p = document.fullscreenElement ? document.exitFullscreen() : document.documentElement.requestFullscreen(); if (p && p.catch) p.catch(() => {}); } catch (e) {} }); }
bool isFullscreen() { return EM_ASM_INT({ return document.fullscreenElement ? 1 : 0; }); }
Vec2 windowSize() { return {(float)EM_ASM_DOUBLE({ return window.innerWidth; }), (float)EM_ASM_DOUBLE({ return window.innerHeight; })}; }
float pixelRatio() { return (float)emscripten_get_device_pixel_ratio(); }
void setCanvas(int w, int h) { emscripten_set_canvas_element_size("#canvas", w, h); }
std::string load() { char* c = js_load(); std::string s = c; std::free(c); return s; } void save(const std::string& s) { js_save(s.c_str()); }
void loadSound(int id, const std::vector<float>& p, int rate) { js_sound(id, p.data(), (int)p.size(), rate); } void playSound(int id, float v, float r, float pan) { js_play(id, v, r, pan); }
void loadMusic(int id, const std::vector<float>& l, const std::vector<float>& r, int rate) { js_music(id, l.data(), r.data(), (int)l.size(), rate); } void musicVolume(int id, float v) { js_music_vol(id, std::round(v * 200) / 200); }
bool netAvailable() { return js_net_ok(); } void netOpen(bool h) { js_net_close(); js_net_open(h, 0); } void netClose() { js_net_close(); } int netState() { return js_net_state(); } bool netInvited() { return js_net_invited(); }
void netSend(const std::vector<uint8_t>& d) { js_net_send(d.data(), (int)d.size()); } bool netReceive(std::vector<uint8_t>& d) { int n = js_net_size(); if (n < 0) return false; d.resize(n); js_net_take(d.data()); return true; }
}
