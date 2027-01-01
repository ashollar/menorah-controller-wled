/* The simulated menorah (Aharon, Jan 1). This page is the board's own page, and everything it asks the menorah goes to the real firmware, built to WebAssembly from
   nano-flash/menorah-tests/browser_sim.cpp, on a made-up menorah with a power meter. The Simulate menu changes the made-up hardware, never the firmware's decisions.
   It runs before the page's own scripts, so the page never knows it isn't on a menorah. */
(() => {
  window.SIM = 1;
  const realFetch = window.fetch.bind(window);
  let sim = null, speed = 1;
  const call = (f, r, t, a) => sim.ccall(f, r, t, a);
  const ready = new Promise(ok => {
    const s = document.createElement('script');
    s.src = 'menorah-sim.js';
    s.onload = async () => { sim = await MenorahSim(); call('sim_start', null, ['number', 'number', 'number'], [0, 0, 7]); call('sim_run', null, ['number'], [1]); ok(); };
    document.head.appendChild(s);
  });
  const text = b => b == null ? '' : typeof b === 'string' ? b : b instanceof URLSearchParams ? b.toString() : b instanceof FormData ? new URLSearchParams([...b].filter(([, v]) => typeof v === 'string')).toString() : String(b);
  // what the page asks the menorah: paths that start with /. Anything else (the update files on GitHub) goes out as usual
  window.fetch = async (to, o = {}) => {
    const u = typeof to === 'string' ? to : to.url;
    if (!u.startsWith('/')) return realFetch(to, o);
    await ready;
    const a = call('sim_request', 'string', ['string', 'string', 'string'], [(o.method || 'GET').toUpperCase(), u, text(o.body)]).split('\t');
    return new Response(a.slice(2).join('\t'), {status: +a[0] || 200, headers: {'Content-Type': a[1] || 'text/plain'}});
  };
  // a firmware update can't be tried here
  const open = XMLHttpRequest.prototype.open, send = XMLHttpRequest.prototype.send;
  XMLHttpRequest.prototype.open = function (m, u, ...r) { this.simulated = typeof u === 'string' && u.startsWith('/'); if (!this.simulated) return open.call(this, m, u, ...r); };
  XMLHttpRequest.prototype.send = function (b) { if (!this.simulated) return send.call(this, b); setTimeout(() => { this.onerror && this.onerror(new Event('error')); }, 300); };
  // the time goes on, at the speed picked in the menu
  let last = performance.now();
  setInterval(() => { const now = performance.now(), dt = Math.min(2, (now - last) / 1000) * speed; last = now; if (sim) call('sim_run', null, ['number'], [dt]); }, 50);

  // ---- the Simulate menu
  const set = (what, k, v) => { call('sim_set', null, ['string', 'number', 'number'], [what, k, +v]); draw(); };
  const state = () => JSON.parse(call('sim_state', 'string', [], []));
  const css = `#simb{position:fixed;left:12px;bottom:12px;z-index:9999;padding:10px 14px;border-radius:20px;border:0;background:#ffb400;color:#000;font:600 14px system-ui;box-shadow:0 2px 8px #0006}
#simp{position:fixed;left:8px;bottom:60px;z-index:9999;width:min(340px,calc(100vw - 16px));max-height:75vh;overflow:auto;background:#1c1c22;color:#eee;border-radius:12px;padding:12px 14px;font:13px/1.4 system-ui;box-shadow:0 4px 20px #000a}
#simp h3{margin:12px 0 6px;font-size:13px;color:#ffb400}#simp h3:first-child{margin-top:0}#simp label{display:flex;align-items:center;gap:6px;margin:4px 0}#simp input[type=range]{flex:1}
#simp button,#simp select{font:inherit;padding:4px 8px;border-radius:6px;border:1px solid #555;background:#2a2a33;color:#eee;margin:2px 4px 2px 0}#simp .now{font-variant-numeric:tabular-nums;color:#9fd}#simp small{color:#aaa;display:block}`;
  const html = `<h3>Now</h3><div class="now" id="simnow"></div>
<h3>Power</h3>
<label><input type="radio" name="simsrc" value="0" checked> 12 V supply</label>
<label>Volts <input type="range" id="simsup" min="8" max="18" step="0.1" value="12"> <span id="simsupv">12.0</span></label>
<label><input type="radio" name="simsrc" value="1"> 12 V battery</label>
<label>Size, Ah <input type="number" id="simah" min="1" max="1000" value="100" style="width:70px"></label>
<label>Charge <input type="range" id="simch" min="0" max="100" value="100"> <span id="simchv">100%</span></label>
<label>Wires, ohms <input type="number" id="simohm" min="0" max="1" step="0.01" value="0.03" style="width:70px"></label>
<h3>Strips</h3>
<label>One LED, full white, mA <input type="number" id="simled" min="1" max="100" step="0.1" value="18.8" style="width:70px"></label>
<label>One dark LED, mA <input type="number" id="simidle" min="0" max="10" step="0.1" value="1.1" style="width:70px"></label>
<label>The box itself, mA <input type="number" id="simbox" min="0" max="2000" value="80" style="width:70px"></label>
<h3>Chips and sensors</h3>
<label><input type="checkbox" id="simmeter" checked> Power meter</label>
<label><input type="checkbox" id="simclock" checked> Clock chip</label>
<label><input type="checkbox" id="simuv" checked> UV sensor</label>
<label><input type="checkbox" id="simsun"> Sun is up</label>
<h3>DIP switches <small>read at the next start</small></h3>
<label><input type="checkbox" id="simdip1"> Size switch closed (6 ft)</label>
<label><input type="checkbox" id="simdip2"> Spare switch closed</label>
<h3>Faults</h3>
<label>Branch <select id="simk"></select></label>
<div><button data-f="gone">Unplug</button><button data-f="fuse">Fuse pops</button><button data-f="nodata">No data</button><button data-f="deadbulb">Dead bulb</button><button data-f="fix">Fix it</button></div>
<label><input type="checkbox" id="simleak"> Water in a plug (3 A leak)</label>
<label><input type="checkbox" id="simshort"> Short circuit</label>
<label><input type="checkbox" id="simstuck"> MOSFET stuck on</label>
<h3>Time</h3>
<div><button data-sp="1">Normal</button><button data-sp="10">10 times</button><button data-sp="30">30 times</button></div>
<div><button id="simrs">Pull the plug and put it back</button></div>
<small>A simulated menorah: the real firmware, on made-up hardware. Its numbers are only as right as the made-up strips and battery above.</small>`;
  const $ = id => document.getElementById(id);
  const draw = () => {
    if (!sim || $('simp').hidden) return;
    const s = state(), A = (s.ma / 1000).toFixed(2);
    $('simnow').textContent = `${s.v.toFixed(2)} V, ${A} A, strips ${s.tripped ? 'cut by the meter' : s.on ? 'on' : 'off'}` + (s.battery ? `, battery ${(s.left * 100).toFixed(1)}%` : '');
    $('simchv').textContent = Math.round(s.left * 100) + '%';
  };
  const branches = () => {
    const L = JSON.parse(call('sim_branches', 'string', [], [])), was = $('simk').value;
    $('simk').innerHTML = L.filter(b => b[2]).map(([k, p]) => `<option value="${k}">${k === 9 ? 'Top, with the shamash' : k === 4 ? 'Stem, with the shamash' : 'Branch ' + p}</option>`).join('');
    if (was) $('simk').value = was;
  };
  const build = async () => {
    const st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);
    const b = document.createElement('button'); b.id = 'simb'; b.textContent = 'Simulate'; document.body.appendChild(b);
    const p = document.createElement('div'); p.id = 'simp'; p.hidden = true; p.innerHTML = html; document.body.appendChild(p);
    b.onclick = () => { p.hidden = !p.hidden; draw(); };
    await ready;
    branches();
    for (const r of document.getElementsByName('simsrc')) r.onchange = () => set('battery', -1, r.value);
    $('simsup').oninput = e => { $('simsupv').textContent = (+e.target.value).toFixed(1); set('supply', -1, e.target.value); };
    $('simah').onchange = e => set('ah', -1, e.target.value);
    $('simch').oninput = e => set('charge', -1, e.target.value / 100);
    $('simohm').onchange = e => set('ohms', -1, e.target.value);
    $('simled').onchange = e => set('led', -1, e.target.value);
    $('simidle').onchange = e => set('idle', -1, e.target.value);
    $('simbox').onchange = e => set('box', -1, e.target.value);
    for (const [id, what] of [['simmeter', 'meter'], ['simclock', 'clock'], ['simuv', 'uv'], ['simsun', 'sun'], ['simdip1', 'dip1'], ['simdip2', 'dip2'], ['simleak', 'leak'], ['simshort', 'short'], ['simstuck', 'stuck']])
      $(id).onchange = e => set(what, -1, e.target.checked ? 1 : 0);
    p.querySelectorAll('[data-f]').forEach(x => x.onclick = () => {
      const k = +$('simk').value, f = x.dataset.f;
      if (f === 'fix') for (const w of ['gone', 'nodata', 'deadbulb']) set(w, k, 0); else set(f, k, 1);
    });
    p.querySelectorAll('[data-sp]').forEach(x => x.onclick = () => { speed = +x.dataset.sp; p.querySelectorAll('[data-sp]').forEach(y => y.style.outline = y === x ? '2px solid #ffb400' : ''); });
    p.querySelector('[data-sp="1"]').style.outline = '2px solid #ffb400';
    $('simrs').onclick = () => { call('sim_restart', null, [], []); branches(); draw(); };
    setInterval(draw, 500);
  };
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', build); else build();
})();
