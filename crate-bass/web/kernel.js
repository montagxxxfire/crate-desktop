// Runs the WebAssembly engine. Loaded twice: in the page (printing, previews) and in the audio thread.
function makeKernel(bytes) {
  const x = new WebAssembly.Instance(new WebAssembly.Module(bytes), {}).exports; if (x._initialize) x._initialize(); else if (x.__wasm_call_ctors) x.__wasm_call_ctors();
  const k = { x, cap: x.cap(),
    f32: (which, c, n) => new Float32Array(x.memory.buffer, x.buf(which, c), n),
    get text() { const m = new Uint8Array(x.memory.buffer), a = x.text(); let s = '', i = a; while (m[i]) s += String.fromCharCode(m[i++]); return s; },
    set text(s) { const m = new Uint8Array(x.memory.buffer), a = x.text(); s = s.slice(0, 4000); for (let i = 0; i < s.length; i++) m[a + i] = s.charCodeAt(i) & 127; m[a + s.length] = 0; },
    patch(s) { k.text = s; x.setPatch(); },
    sample(c) { k.f32(0, 0, c.L.length).set(c.L); k.f32(0, 1, c.R.length).set(c.R); x.setSample(c.L.length, c.sr, c.beats); },
    msg(m) { if (m.t === 'patch') k.patch(m.v); else if (m.t === 'sample') k.sample(m.v); else if (m.t === 'beats') x.setSample(m.n, m.sr, m.b); else if (m.t === 'macro') x.setMacro(m.i, m.v); else if (m.t === 'base') x.setBase(m.i, m.v); else if (m.t === 'cmd') x.cmd(m.c, m.a | 0); else if (m.t === 'bpm') k.bpm = m.v; },
    bpm: 140 };
  return k;
}
if (typeof registerProcessor !== 'undefined') registerProcessor('crate-bass', class extends AudioWorkletProcessor {
  constructor(o) { super(); this.k = makeKernel(o.processorOptions.bytes); this.k.x.prepare(sampleRate); this.n = 0; this.port.onmessage = e => this.k.msg(e.data); }
  process(_, out) { const o = out[0], n = o[0].length; this.k.x.process(n, this.k.bpm); o[0].set(this.k.f32(2, 0, n)); if (o[1]) o[1].set(this.k.f32(2, 1, n)); if (++this.n % 8 === 0) this.port.postMessage(this.k.x.phase()); return true; }
});
