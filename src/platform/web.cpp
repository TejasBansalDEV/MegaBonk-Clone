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

// ---- Online duels: a WebRTC data channel, introduced by copy and paste -------
EM_JS(int, js_net_ok, (), { return typeof RTCPeerConnection === 'function' ? 1 : 0; });
EM_JS(int, js_net_invited, (), { return /^#join=/.test(location.hash) ? 1 : 0; });
EM_JS(void, js_net_close, (), { const N = Module.net; if (!N) return; Module.net = null; try { N.pc && N.pc.close(); } catch (e) {} N.ui && N.ui.remove(); });
EM_JS(void, js_net_open, (int host), {
    const N = Module.net = { state: 1, inbox: [], ch: null, pc: null, ui: null };
    const b64 = u => btoa(String.fromCharCode(...u)).split('+').join('-').split('/').join('_').split('=').join("");
    const un64 = s => Uint8Array.from(atob(s.split('-').join('+').split('_').join('/')), c => c.charCodeAt(0));
    const pipe = async (u, t) => new Uint8Array(await new Response(new Blob([u]).stream().pipeThrough(t)).arrayBuffer());
    const pack = async d => { const u = new TextEncoder().encode(JSON.stringify([d.type, d.sdp])); return typeof CompressionStream === 'function' ? 'z' + b64(await pipe(u, new CompressionStream('deflate'))) : 'p' + b64(u); };
    const unpack = async s => { s = s.split('#join=').pop().split(' ').join("").trim(); const u = un64(s.slice(1)); const [type, sdp] = JSON.parse(new TextDecoder().decode(s[0] === 'z' ? await pipe(u, new DecompressionStream('deflate')) : u)); return { type, sdp }; };
    const el = (tag, css, text) => { const e = document.createElement(tag); e.style.cssText = css; if (text) e.textContent = text; return e; };
    const root = N.ui = el('div', 'position:fixed;left:50%;top:54%;transform:translate(-50%,-50%);width:min(520px,88vw);box-sizing:border-box;padding:18px 22px;background:#fff4df;border:4px solid #2b2140;border-radius:22px;font:600 16px system-ui,sans-serif;color:#2b2140;display:grid;gap:10px;z-index:5;max-height:82vh;overflow:auto');
    const label = t => { const e = el('div', 'line-height:1.35', t); root.append(e); return e; };
    const area = (ro, hint) => { const e = el('textarea', 'width:100%;box-sizing:border-box;height:64px;border-radius:12px;border:3px solid #cdb890;background:#fffdf7;padding:8px;font:13px ui-monospace,monospace;color:#2b2140;resize:none'); e.readOnly = ro; e.placeholder = hint; e.setAttribute('aria-label', hint); root.append(e); return e; };
    const button = (t, f) => { const e = el('button', 'justify-self:start;border:3px solid #2b2140;border-radius:14px;background:#ffd23f;padding:9px 18px;font:700 16px system-ui,sans-serif;color:#2b2140;cursor:pointer', t); e.onclick = f; root.append(e); return e; };
    const copy = async (box, btn) => { box.select(); try { await navigator.clipboard.writeText(box.value); } catch (e) { document.execCommand('copy'); } btn.textContent = 'Copied!'; };
    root.addEventListener('keydown', e => e.stopPropagation()); root.addEventListener('keyup', e => e.stopPropagation());
    const pc = N.pc = new RTCPeerConnection({ iceServers: [{ urls: ['stun:stun.l.google.com:19302', 'stun:stun.cloudflare.com:3478'] }] });
    window.addEventListener('pagehide', () => { try { N.ch && N.ch.close(); pc.close(); } catch (e) {} });
    const wire = ch => { N.ch = ch; ch.binaryType = 'arraybuffer'; ch.onopen = () => { N.state = 2; root.style.display = 'none'; }; ch.onclose = () => { if (N.state === 2) N.state = 3; }; ch.onmessage = e => { if (e.data instanceof ArrayBuffer && N.inbox.length < 240) N.inbox.push(new Uint8Array(e.data)); }; };
    pc.onconnectionstatechange = () => { if (pc.connectionState === 'failed') { if (N.state === 2) N.state = 3; else status.textContent = 'Could not reach your friend. Some networks block direct connections; try another network.'; } };
    const ready = () => new Promise(r => { if (pc.iceGatheringState === 'complete') return r(); const t = setTimeout(r, 3500); pc.onicegatheringstatechange = () => { if (pc.iceGatheringState === 'complete') { clearTimeout(t); r(); } }; });
    let status;
    if (host) {
        wire(pc.createDataChannel('duel')); label('1. Send this invite to your friend.'); const out = area(true, 'Making an invite…'); const b = button('Copy invite', () => copy(out, b)); b.disabled = true;
        label('2. Paste the reply they send back.'); const inp = area(false, 'Paste the reply here'); button('Connect', async () => { try { await pc.setRemoteDescription(await unpack(inp.value)); status.textContent = 'Connecting…'; } catch (e) { status.textContent = 'That does not look like a reply. Copy the whole thing and try again.'; } }); status = label("");
        (async () => { await pc.setLocalDescription(await pc.createOffer()); await ready(); const c = await pack(pc.localDescription); out.value = location.protocol.startsWith('http') ? location.href.split('#')[0] + '#join=' + c : c; b.disabled = false; })().catch(() => { status.textContent = 'This browser would not make an invite.'; });
    } else {
        pc.ondatachannel = e => wire(e.channel); label('1. Paste the invite from your friend.'); const inp = area(false, 'Paste the invite here'); let out, b;
        const join = async () => { try { await pc.setRemoteDescription(await unpack(inp.value)); await pc.setLocalDescription(await pc.createAnswer()); status.textContent = 'Making a reply…'; await ready(); out.value = await pack(pc.localDescription); b.disabled = false; status.textContent = 'Send the reply back. The duel starts when your friend pastes it.'; } catch (e) { status.textContent = 'That does not look like an invite. Copy the whole thing and try again.'; } };
        button('Use invite', join); label('2. Send this reply back.'); out = area(true, 'Your reply appears here'); b = button('Copy reply', () => copy(out, b)); b.disabled = true; status = label("");
        if (location.hash.startsWith('#join=')) { inp.value = location.hash.slice(6); history.replaceState(null, "", location.pathname + location.search); join(); }
    }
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
bool netAvailable() { return js_net_ok(); } void netOpen(bool h) { js_net_close(); js_net_open(h); } void netClose() { js_net_close(); } int netState() { return js_net_state(); } bool netInvited() { return js_net_invited(); }
void netSend(const std::vector<uint8_t>& d) { js_net_send(d.data(), (int)d.size()); } bool netReceive(std::vector<uint8_t>& d) { int n = js_net_size(); if (n < 0) return false; d.resize(n); js_net_take(d.data()); return true; }
}
