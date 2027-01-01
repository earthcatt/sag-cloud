(() => {
  'use strict';

  // =========================================================================
  // 1. JUCE 9 NATIVE RELAY BRIDGE + STANDALONE BROWSER PREVIEW FALLBACK
  // =========================================================================
  const hasJuce = typeof window.__JUCE__ !== 'undefined' && window.__JUCE__?.backend;

  function emitNative(eventId, payload) {
    if (hasJuce) {
      window.__JUCE__.backend.emitEvent(eventId, payload);
    }
  }

  function onNative(eventId, handler) {
    if (hasJuce) {
      window.__JUCE__.backend.addEventListener(eventId, handler);
    }
  }

  // Parameter metadata registry (exact APVTS IDs & denormalized ranges)
  const PARAMS = {
    // Primary 7 + Transport
    sag:             { type: 'slider', min: 0, max: 1, def: 0.68, fmt: v => `${Math.round(v * 100)}%` },
    cloud:           { type: 'slider', min: 0, max: 1, def: 0.22, fmt: v => `${Math.round(v * 100)}%` },
    drift:           { type: 'slider', min: 0, max: 1, def: 0.58, fmt: v => `${Math.round(v * 100)}%` },
    murk:            { type: 'slider', min: 0, max: 1, def: 0.62, fmt: v => `${Math.round(v * 100)}%` },
    mix:             { type: 'slider', min: 0, max: 1, def: 0.85, fmt: v => `${Math.round(v * 100)}%` },
    feedback:        { type: 'slider', min: 0, max: 0.88, def: 0.24, fmt: v => `${Math.round(v * 100)}%` },
    output:          { type: 'slider', min: -18, max: 12, def: 0.0, fmt: v => `${v >= 0 ? '+' : ''}${v.toFixed(1)} dB` },
    halftime:        { type: 'toggle', def: false },
    scratchTrigger:  { type: 'toggle', def: false },
    scratchPosition: { type: 'slider', min: -1, max: 1, def: 0.0, fmt: v => v.toFixed(2) },
    manualBpm:       { type: 'slider', min: 40, max: 240, def: 120.0, fmt: v => v.toFixed(1) },
    hostBpmSync:     { type: 'toggle', def: false },
    latencyMode:     { type: 'toggle', def: false },

    // SAG Drawer
    sagMix:         { type: 'slider', min: 0, max: 1, def: 1.0, fmt: v => `${Math.round(v * 100)}%` },
    inputGain:      { type: 'slider', min: -12, max: 12, def: 0.0, fmt: v => `${v >= 0 ? '+' : ''}${v.toFixed(1)}dB` },
    sagAttack:      { type: 'slider', min: 1, max: 80, def: 10, fmt: v => `${Math.round(v)}ms` },
    sagRelease:     { type: 'slider', min: 30, max: 800, def: 280, fmt: v => `${Math.round(v)}ms` },
    sagPitch:       { type: 'slider', min: 0, max: 180, def: 85, fmt: v => `${Math.round(v)}ct` },
    sagChoke:       { type: 'slider', min: 0, max: 1, def: 0.62, fmt: v => `${Math.round(v * 100)}%` },
    sagPowerMode:   { type: 'combo',  def: 0, choices: ['classic battery', 'diode glue', 'tube bloom'] },
    sagSplitHz:     { type: 'slider', min: 80, max: 500, def: 180, fmt: v => `${Math.round(v)}Hz` },
    sagCrossStarve: { type: 'slider', min: 0, max: 1, def: 0.0, fmt: v => `${Math.round(v * 100)}%` },

    // CLOUD Drawer
    cloudMix:        { type: 'slider', min: 0, max: 1, def: 1.0, fmt: v => `${Math.round(v * 100)}%` },
    cloudSize:       { type: 'slider', min: 50, max: 600, def: 240, fmt: v => `${Math.round(v)}ms` },
    cloudDensity:    { type: 'slider', min: 1, max: 6, def: 5, fmt: v => `${Math.round(v)}` },
    cloudSpread:     { type: 'slider', min: 0, max: 1, def: 0.60, fmt: v => `${Math.round(v * 100)}%` },
    cloudScatter:    { type: 'slider', min: 0, max: 1, def: 0.30, fmt: v => `${Math.round(v * 100)}%` },
    cloudSmear:      { type: 'slider', min: 0, max: 1, def: 0.80, fmt: v => `${Math.round(v * 100)}%` },
    cloudSkip:       { type: 'slider', min: 0, max: 1, def: 0.08, fmt: v => `${Math.round(v * 100)}%` },
    cloudInterval:   { type: 'combo',  def: 3, choices: ['unison', 'octaves ±12', 'fifth +7', 'oct + fifth'] },
    cloudEngineMode: { type: 'combo',  def: 0, choices: ['classic cloud', 'reverse swell', 'resonate'] },
    cloudBitDepth:   { type: 'combo',  def: 0, choices: ['clean 24', 'vintage 10'] },
    cloudMidiLock:   { type: 'toggle', def: false },
    cloudFreeze:     { type: 'toggle', def: false },

    // DRIFT Drawer
    driftMix:          { type: 'slider', min: 0, max: 1, def: 1.0, fmt: v => `${Math.round(v * 100)}%` },
    driftWowRate:      { type: 'slider', min: 0.05, max: 1.5, def: 0.32, fmt: v => `${v.toFixed(2)}Hz` },
    driftWowDepth:     { type: 'slider', min: 0, max: 1, def: 0.82, fmt: v => `${Math.round(v * 100)}%` },
    driftFlutterRate:  { type: 'slider', min: 1.5, max: 10.0, def: 3.4, fmt: v => `${v.toFixed(1)}Hz` },
    driftFlutterDepth: { type: 'slider', min: 0, max: 1, def: 0.36, fmt: v => `${Math.round(v * 100)}%` },
    driftPhase:        { type: 'slider', min: 0, max: 180, def: 60, fmt: v => `${Math.round(v)}°` },
    driftDimMode:      { type: 'combo',  def: 0, choices: ['off', 'dim i', 'dim ii'] },

    // MURK Drawer
    murkMix:         { type: 'slider', min: 0, max: 1, def: 1.0, fmt: v => `${Math.round(v * 100)}%` },
    murkCutoff:      { type: 'slider', min: 3000, max: 16000, def: 10500, fmt: v => `${(v / 1000).toFixed(1)}k` },
    murkResonance:   { type: 'slider', min: 0.5, max: 3.5, def: 0.9, fmt: v => `${v.toFixed(2)}Q` },
    murkDrive:       { type: 'slider', min: 0, max: 1, def: 0.62, fmt: v => `${Math.round(v * 100)}%` },
    murkGrit:        { type: 'slider', min: 0, max: 1, def: 0.38, fmt: v => `${Math.round(v * 100)}%` },
    murkLrOffset:    { type: 'slider', min: 0, max: 1, def: 0.55, fmt: v => `${Math.round(v * 100)}%` },
    murkTapeBias:    { type: 'slider', min: 0, max: 1, def: 0.50, fmt: v => `${Math.round(v * 100)}%` },
    murkTapeWear:    { type: 'slider', min: 0, max: 1, def: 0.00, fmt: v => `${Math.round(v * 100)}%` },
    murkFilterSlope: { type: 'combo',  def: 0, choices: ['12 dB', '24 dB'] },

    // FEEDBACK Drawer
    fbMix:        { type: 'slider', min: 0, max: 1, def: 1.0, fmt: v => `${Math.round(v * 100)}%` },
    fbDelay:      { type: 'slider', min: 10, max: 800, def: 210, fmt: v => `${Math.round(v)}ms` },
    fbHpf:        { type: 'slider', min: 60, max: 800, def: 180, fmt: v => `${Math.round(v)}Hz` },
    fbLpf:        { type: 'slider', min: 1200, max: 12000, def: 3800, fmt: v => `${(v / 1000).toFixed(1)}k` },
    preEchoBleed: { type: 'slider', min: 0, max: 1, def: 0.0, fmt: v => `${Math.round(v * 100)}%` },
    preEchoTime:  { type: 'slider', min: 30, max: 120, def: 75, fmt: v => `${Math.round(v)}ms` },
    fbPingPong:   { type: 'toggle', def: false },

    // HALF-TIME & SCRATCH Drawer
    halfTimeMix:     { type: 'slider', min: 0, max: 1, def: 1.0, fmt: v => `${Math.round(v * 100)}%` },
    halfTimeRatio:   { type: 'combo',  def: 0, choices: ['0.5x', '0.75x', '0.25x'] },
    halfTimeWindow:  { type: 'slider', min: 80, max: 600, def: 400, fmt: v => `${Math.round(v)}ms` },
    glideTime:       { type: 'slider', min: 10, max: 800, def: 240, fmt: v => `${Math.round(v)}ms` },
    reelMass:        { type: 'slider', min: 0, max: 1, def: 0.0, fmt: v => `${Math.round(v * 100)}%` },
    halfTimeReverse: { type: 'toggle', def: false },
    reelBrake:       { type: 'toggle', def: false },
    scratchMix:      { type: 'slider', min: 0, max: 1, def: 1.0, fmt: v => `${Math.round(v * 100)}%` },
    scratchPattern:  { type: 'combo',  def: 0, choices: ['rewind dip', 'baby scratch', 'drag stop'] },
    scratchSync:     { type: 'combo',  def: 0, choices: ['free (hz)', '1/2', '1/4', '1/8', '1/16', '1/8T'] },
    scratchRate:     { type: 'slider', min: 0.25, max: 6.0, def: 1.5, fmt: v => `${v.toFixed(2)}Hz` },
    scratchDepth:    { type: 'slider', min: 20, max: 250, def: 120, fmt: v => `${Math.round(v)}ms` }
  };

  const state = {};
  for (const [id, meta] of Object.entries(PARAMS)) state[id] = meta.def;

  // Bind JUCE 9 native parameter relays
  function bindRelays() {
    for (const [id, meta] of Object.entries(PARAMS)) {
      if (meta.type === 'slider') {
        onNative(`__juce__slider${id}`, ev => {
          if (ev && ev.eventType === 'valueChanged') {
            state[id] = ev.value;
            onParamUpdated(id);
          }
        });
        emitNative(`__juce__slider${id}`, { eventType: 'requestInitialUpdate' });
      } else if (meta.type === 'toggle') {
        onNative(`__juce__toggle${id}`, ev => {
          if (ev && ev.eventType === 'valueChanged') {
            state[id] = !!ev.value;
            onParamUpdated(id);
          }
        });
        emitNative(`__juce__toggle${id}`, { eventType: 'requestInitialUpdate' });
      } else if (meta.type === 'combo') {
        onNative(`__juce__comboBox${id}`, ev => {
          if (ev && ev.eventType === 'valueChanged') {
            state[id] = Math.round(ev.value);
            onParamUpdated(id);
          }
        });
        emitNative(`__juce__comboBox${id}`, { eventType: 'requestInitialUpdate' });
      }
    }
  }

  function setParam(id, val, notify = true) {
    const meta = PARAMS[id];
    if (!meta) return;
    if (meta.type === 'slider') {
      val = Math.max(meta.min, Math.min(meta.max, val));
      state[id] = val;
      if (notify) emitNative(`__juce__slider${id}`, { eventType: 'valueChanged', value: val });
    } else if (meta.type === 'toggle') {
      val = !!val;
      state[id] = val;
      if (notify) emitNative(`__juce__toggle${id}`, { eventType: 'valueChanged', value: val });
    } else if (meta.type === 'combo') {
      val = Math.round(val);
      state[id] = val;
      if (notify) emitNative(`__juce__comboBox${id}`, { eventType: 'valueChanged', value: val });
    }
    onParamUpdated(id);
  }

  function beginGesture(id) {
    if (PARAMS[id]?.type === 'slider') {
      emitNative(`__juce__slider${id}`, { eventType: 'sliderDragStarted' });
    }
  }

  function endGesture(id) {
    if (PARAMS[id]?.type === 'slider') {
      emitNative(`__juce__slider${id}`, { eventType: 'sliderDragEnded' });
    }
  }

  // =========================================================================
  // 2. INSPECTOR DOCUMENTATION DICTIONARY
  // =========================================================================
  const INSPECTOR_DOCS = {
    overview:       { title: 'voltage bloom', cat: 'vb-01 // overview', stage: -1, desc: 'Tape-drenched lo-fi processor combining coupled power-rail sag, varispeed glide, sympathetic granular cloud, wow/flutter drift, and dark murk saturation.', tip: 'Click any knob, label, or [+] drawer button to inspect its DSP stage live.' },
    sag:            { title: 'sag (ভাটা)', cat: 'stage 01 // power rail', stage: 1, desc: 'Dynamic battery/rail droop. Loud hits dip global pitch and apply soft-knee choking. Open [+] for LR4 Cross-Band Starve & Diode/Tube modes.', tip: 'Hold Shift+Drag for 10x fine control. Try Cross-Band Starve at 70% on drum+chord loops.' },
    cloud:          { title: 'cloud (মেঘ)', cat: 'stage 03 // granular', stage: 3, desc: 'Tonal granular halo reading a 1.0s circular buffer locked to musical intervals or live MIDI chords. Open [+] for Reverse Swell, Resonate & Vintage 10.', tip: 'Latch FREEZE to loop the current chord as an infinite ambient bed.' },
    drift:          { title: 'drift (দোল)', cat: 'stage 04 // tape wow', stage: 4, desc: 'Slow capstan wow & flutter modulating both main delay and Cloud grain heads. Open [+] for L/R Phase Offset and Dimension-D BBD widening.', tip: 'Set DIM Mode to I or II for lush stereo BBD width without chorus wobble.' },
    murk:           { title: 'murk (ছায়া)', cat: 'stage 05 // sat + lpf', stage: 5, desc: 'Warm asymmetric tape saturation macro-linked to a dark resonant 12/24 dB low-pass filter. Open [+] for Tape Bias and Wear.', tip: 'Raise Wear to add dynamic HF rolloff and reactive tape cracks on the center display.' },
    mix:            { title: 'mix (মিশ্রণ)', cat: 'master // blend', stage: 7, desc: 'Global parallel dry/wet blend across the entire Voltage Bloom signal chain.', tip: 'Click the padlock beside MIX to preserve your blend when browsing presets.' },
    feedback:       { title: 'fbk (প্রতিধ্বনি)', cat: 'stage 06 // loop', stage: 6, desc: 'Feeds band-limited processed audio back before Cloud and Murk. Open [+] for Ping-Pong, loop HPF/LPF, and Magnetic Print-Through Pre-Echo.', tip: 'Switch header TRK -> MIX (120ms) and raise Pre-Bleed for eerie pre-transient ghosts.' },
    output:         { title: 'out (মাত্রা)', cat: 'master // trim', stage: 7, desc: 'Final output gain trim (-18 to +12 dB) feeding the built-in -0.5 dBFS soft safety limiter.', tip: 'Click the padlock beside OUT to lock level while auditioning presets.' },
    halftime:       { title: 'half-time', cat: 'stage 02 // varispeed', stage: 2, desc: 'Dual-head Hann-crossfaded varispeed buffer (0.5x, 0.75x, 0.25x) with exponential motor Glide and physical Reel Brake inertia.', tip: 'Open [+] to adjust Glide Time, Reel Mass, Reverse, and Ableton Vinyl Scratch.' },
    scratchTrigger: { title: 'vinyl scratch', cat: 'stage 02 // scrub', stage: 2, desc: 'Automation-driven circular-buffer scratch engine. Draw high steps on scratchTrigger or curves on scratchPosition in Ableton.', tip: 'Drag directly on the center tape reels to audition live manual scratching.' },
    cloudFreeze:    { title: 'cloud freeze', cat: 'stage 03 // latch', stage: 3, desc: 'Stops writing new audio into the 1.0s granular circular buffer so the current chord loops continuously.', tip: 'You can also click the tape ribbon at the bottom of the center screen to toggle FREEZE.' },
    cloudMidiLock:  { title: 'midi lock', cat: 'stage 03 // sympathetic', stage: 3, desc: 'Locks Cloud grain playback ratios or Resonate comb-filter tunings to live incoming MIDI notes (up to 6-voice polyphony).', tip: 'Route a MIDI chord track into Voltage Bloom while playing drums or guitar.' },
    hostBpmSync:    { title: 'host bpm sync', cat: 'clock // tempo', stage: 2, desc: 'Locks internal tempo clock to your DAW project BPM for synced Scratch divisions and Cloud Skip beat jumps.', tip: 'Leave off to type a custom polyrhythmic BPM manually.' },
    latencyMode:    { title: 'trk / mix latency', cat: 'stage 06 // pdc', stage: 6, desc: 'TRK = 0 ms zero-latency tracking. MIX = 120 ms lookahead enabling Magnetic Print-Through Pre-Echo with DAW delay compensation.', tip: 'Use MIX during mixdown when engaging Pre-Echo Bleed in the FBK [+] drawer.' },
    abCompare:      { title: 'a / b compare', cat: 'utility // state', stage: 7, desc: 'Instantaneously switches between two UI-side parameter snapshots (Slot A and Slot B).', tip: 'Tweak freely in Slot B, then click A to verify you did not lose punch.' },
    lockMix:        { title: 'lock mix', cat: 'preset lock', stage: 7, desc: 'Prevents switching any of the 16 factory presets from overwriting your Master MIX value.', tip: 'Essential when using Voltage Bloom on a 100% wet parallel return bus.' },
    lockOut:        { title: 'lock out', cat: 'preset lock', stage: 7, desc: 'Prevents switching presets from changing your Output Trim level.', tip: 'Keep locked when gain-staging a hot master or drum bus.' },
    zoom:           { title: 'pixel zoom', cat: 'display // scale', stage: 7, desc: 'Steps the plugin window cleanly across 100%, 125%, and 150% scale.', tip: 'Great for high-DPI Retina and 4K displays.' }
  };

  let inspectedId = 'overview';
  function inspect(id) {
    inspectedId = INSPECTOR_DOCS[id] ? id : 'overview';
    const doc = INSPECTOR_DOCS[inspectedId] || INSPECTOR_DOCS.overview;
    document.getElementById('insp-title').textContent = doc.title;
    document.getElementById('insp-cat').textContent = doc.cat;
    document.getElementById('insp-desc').textContent = doc.desc;
    document.getElementById('insp-tip').textContent = doc.tip;
    updateInspectorValue();

    document.querySelectorAll('#insp-flow .flow-node').forEach(node => {
      node.classList.toggle('active', Number(node.dataset.stage) === doc.stage);
    });
  }

  function updateInspectorValue() {
    const valEl = document.getElementById('insp-val');
    const meta = PARAMS[inspectedId];
    if (!meta) { valEl.textContent = ''; return; }
    if (meta.type === 'slider') valEl.textContent = meta.fmt(state[inspectedId]);
    else if (meta.type === 'toggle') valEl.textContent = state[inspectedId] ? 'on' : 'off';
    else if (meta.type === 'combo') valEl.textContent = meta.choices[state[inspectedId]] || '';
  }

  // =========================================================================
  // 3. CHUNKY FLAT-VECTOR SVG KNOB FACTORY
  // =========================================================================
  const knobInstances = new Map();

  function createSvgKnob(container, paramId, opts = {}) {
    const size = opts.size || 80;
    const isPeach = !!opts.peach;
    const isDrawer = !!opts.drawer;
    const accent = opts.accent || '#E6C384';
    const meta = PARAMS[paramId];
    const cx = size / 2;
    const cy = size / 2;
    const rOuter = size * 0.48;
    const rCap = isDrawer ? size * 0.34 : (isPeach ? size * 0.34 : size * 0.36);

    const startDeg = -135;
    const endDeg = 135;
    const numTicks = isDrawer ? 11 : (isPeach ? 13 : 17);

    let ticksSvg = '';
    for (let i = 0; i < numTicks; i++) {
      const t = i / (numTicks - 1);
      const rad = ((startDeg + t * (endDeg - startDeg)) - 90) * Math.PI / 180;
      const r0 = rOuter - (isDrawer ? 3.5 : 5);
      const x1 = cx + Math.cos(rad) * r0;
      const y1 = cy + Math.sin(rad) * r0;
      const x2 = cx + Math.cos(rad) * rOuter;
      const y2 = cy + Math.sin(rad) * rOuter;
      ticksSvg += `<line class="k-tick" data-t="${t.toFixed(3)}" x1="${x1.toFixed(1)}" y1="${y1.toFixed(1)}" x2="${x2.toFixed(1)}" y2="${y2.toFixed(1)}" stroke-width="${(i === 0 || i === numTicks - 1 || i === Math.floor(numTicks / 2)) ? 2 : 1.3}" stroke-linecap="round"/>`;
    }

    const bodyFill = isPeach ? '#16161D' : (isDrawer ? '#2A2A37' : '#DCD7BA');
    const ptrColor = isPeach ? '#E6C384' : (isDrawer ? '#DCD7BA' : '#16161D');
    const dotColor = isPeach ? '#DCD7BA' : accent;
    const dotR = isDrawer ? 2.5 : (isPeach ? 3.5 : rCap * 0.28);

    const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
    svg.setAttribute('width', size);
    svg.setAttribute('height', size);
    svg.setAttribute('viewBox', `0 0 ${size} ${size}`);
    svg.innerHTML = `
      <g class="k-ticks">${ticksSvg}</g>
      <circle class="k-mod-dot" cx="${cx}" cy="${cy - rOuter}" r="2.6" fill="#98BB6C" opacity="0" />
      <circle class="k-body" cx="${cx}" cy="${cy}" r="${rCap}" fill="${bodyFill}" stroke="${isDrawer ? '#363646' : 'none'}" stroke-width="1.5" />
      <line class="k-ptr" x1="${cx}" y1="${cy}" x2="${cx}" y2="${cy - rCap + 2}" stroke="${ptrColor}" stroke-width="${isDrawer ? 2.6 : (isPeach ? 3.4 : 5.2)}" stroke-linecap="round" />
      <circle cx="${cx}" cy="${cy}" r="${dotR}" fill="${dotColor}" />
    `;
    container.innerHTML = '';
    container.appendChild(svg);

    const ticks = Array.from(svg.querySelectorAll('.k-tick'));
    const ptr = svg.querySelector('.k-ptr');
    const modDot = svg.querySelector('.k-mod-dot');

    function render(val, modOffset = 0) {
      const norm = (val - meta.min) / (meta.max - meta.min);
      const deg = startDeg + norm * (endDeg - startDeg);
      const rad = (deg - 90) * Math.PI / 180;
      ptr.setAttribute('x2', (cx + Math.cos(rad) * (rCap - 2.5)).toFixed(1));
      ptr.setAttribute('y2', (cy + Math.sin(rad) * (rCap - 2.5)).toFixed(1));

      ticks.forEach(tk => {
        const t = parseFloat(tk.dataset.t);
        const lit = t <= norm + 0.015 && norm > 0.005;
        if (isPeach) {
          tk.setAttribute('stroke', lit ? '#16161D' : 'rgba(22,22,29,0.28)');
        } else {
          tk.setAttribute('stroke', lit ? accent : '#363646');
        }
      });

      if (Math.abs(modOffset) > 0.01 && !isPeach && !isDrawer) {
        const mNorm = Math.max(0, Math.min(1, norm + modOffset));
        const mRad = ((startDeg + mNorm * (endDeg - startDeg)) - 90) * Math.PI / 180;
        modDot.setAttribute('cx', (cx + Math.cos(mRad) * (rOuter - 1.5)).toFixed(1));
        modDot.setAttribute('cy', (cy + Math.sin(mRad) * (rOuter - 1.5)).toFixed(1));
        modDot.setAttribute('opacity', '1');
      } else {
        modDot.setAttribute('opacity', '0');
      }
    }

    // Drag, Shift+Drag (10x fine), Double-click reset, Scroll wheel
    let dragging = false;
    let startY = 0;
    let startNorm = 0;

    svg.addEventListener('pointerdown', e => {
      e.preventDefault();
      inspect(paramId);
      dragging = true;
      startY = e.clientY;
      startNorm = (state[paramId] - meta.min) / (meta.max - meta.min);
      svg.setPointerCapture(e.pointerId);
      beginGesture(paramId);
    });

    svg.addEventListener('pointermove', e => {
      if (!dragging) return;
      const sens = e.shiftKey ? 1400 : 150;
      const delta = (startY - e.clientY) / sens;
      const nextNorm = Math.max(0, Math.min(1, startNorm + delta));
      setParam(paramId, meta.min + nextNorm * (meta.max - meta.min), true);
    });

    const endDrag = e => {
      if (!dragging) return;
      dragging = false;
      try { svg.releasePointerCapture(e.pointerId); } catch (_) {}
      endGesture(paramId);
    };
    svg.addEventListener('pointerup', endDrag);
    svg.addEventListener('pointercancel', endDrag);

    svg.addEventListener('dblclick', () => {
      beginGesture(paramId);
      setParam(paramId, meta.def, true);
      endGesture(paramId);
    });

    svg.addEventListener('wheel', e => {
      e.preventDefault();
      const step = (e.shiftKey ? 0.004 : 0.025) * (e.deltaY < 0 ? 1 : -1);
      const curNorm = (state[paramId] - meta.min) / (meta.max - meta.min);
      const nextNorm = Math.max(0, Math.min(1, curNorm + step));
      beginGesture(paramId);
      setParam(paramId, meta.min + nextNorm * (meta.max - meta.min), true);
      endGesture(paramId);
    }, { passive: false });

    const inst = { render, paramId };
    if (!knobInstances.has(paramId)) knobInstances.set(paramId, []);
    knobInstances.get(paramId).push(inst);
    render(state[paramId], 0);
    return inst;
  }

  // Mount the 7 main knobs
  document.querySelectorAll('.knob-slot').forEach(slot => {
    createSvgKnob(slot, slot.dataset.knob, {
      size: Number(slot.dataset.size || 80),
      accent: slot.dataset.accent || '#E6C384',
      peach: slot.dataset.peach === 'true'
    });
  });

  // =========================================================================
  // 4. ACCORDION CALIBRATION DRAWERS (135px)
  // =========================================================================
  const DRAWER_SPECS = {
    sag: {
      title: 'bay 01 // sag, power rail & lr4 cross-band starve',
      accent: '#E6C384',
      items: [
        { id: 'sagMix', label: 'mix' },
        { id: 'inputGain', label: 'in gain' },
        { id: 'sagAttack', label: 'attack' },
        { id: 'sagRelease', label: 'release' },
        { id: 'sagPitch', label: 'pitch' },
        { id: 'sagChoke', label: 'choke' },
        { id: 'sagPowerMode', label: 'power' },
        { id: 'sagSplitHz', label: 'split hz' },
        { id: 'sagCrossStarve', label: 'starve' }
      ]
    },
    cloud: {
      title: 'bay 02 // sympathetic cloud, midi lock & vintage 10',
      accent: '#7E9CD8',
      items: [
        { id: 'cloudMix', label: 'mix' },
        { id: 'cloudSize', label: 'size' },
        { id: 'cloudDensity', label: 'density' },
        { id: 'cloudSpread', label: 'spread' },
        { id: 'cloudScatter', label: 'scatter' },
        { id: 'cloudSmear', label: 'smear' },
        { id: 'cloudSkip', label: 'skip' },
        { id: 'cloudInterval', label: 'interval' },
        { id: 'cloudEngineMode', label: 'engine' },
        { id: 'cloudBitDepth', label: 'tone' }
      ]
    },
    drift: {
      title: 'bay 03 // drift wow, flutter & dim bbd',
      accent: '#98BB6C',
      items: [
        { id: 'driftMix', label: 'mix' },
        { id: 'driftWowRate', label: 'wow hz' },
        { id: 'driftWowDepth', label: 'wow amt' },
        { id: 'driftFlutterRate', label: 'flt hz' },
        { id: 'driftFlutterDepth', label: 'flt amt' },
        { id: 'driftPhase', label: 'phase' },
        { id: 'driftDimMode', label: 'dim bbd' }
      ]
    },
    murk: {
      title: 'bay 04 // murk tape bias, wear & 12/24 dB lpf',
      accent: '#E46876',
      items: [
        { id: 'murkMix', label: 'mix' },
        { id: 'murkCutoff', label: 'cutoff' },
        { id: 'murkResonance', label: 'res q' },
        { id: 'murkDrive', label: 'drive' },
        { id: 'murkGrit', label: 'grit' },
        { id: 'murkLrOffset', label: 'l/r off' },
        { id: 'murkTapeBias', label: 'bias' },
        { id: 'murkTapeWear', label: 'wear' },
        { id: 'murkFilterSlope', label: 'slope' }
      ]
    },
    feedback: {
      title: 'bay 05 // feedback haze, ping-pong & print-through',
      accent: '#E6C384',
      items: [
        { id: 'fbMix', label: 'mix' },
        { id: 'fbDelay', label: 'delay' },
        { id: 'fbHpf', label: 'hpf' },
        { id: 'fbLpf', label: 'lpf' },
        { id: 'preEchoBleed', label: 'pre-bleed' },
        { id: 'preEchoTime', label: 'pre-time' },
        { id: 'fbPingPong', label: 'ping-pong' }
      ]
    },
    halftime: {
      title: 'bay 06 // varispeed glide, reel brake & vinyl scratch',
      accent: '#7E9CD8',
      items: [
        { id: 'halfTimeMix', label: 'mix' },
        { id: 'halfTimeRatio', label: 'ratio' },
        { id: 'halfTimeWindow', label: 'window' },
        { id: 'glideTime', label: 'glide' },
        { id: 'reelMass', label: 'mass' },
        { id: 'halfTimeReverse', label: 'reverse' },
        { id: 'reelBrake', label: 'brake' },
        { id: 'scratchMix', label: 'scr mix' },
        { id: 'scratchPattern', label: 'pattern' },
        { id: 'scratchSync', label: 'sync' },
        { id: 'scratchRate', label: 'rate' },
        { id: 'scratchDepth', label: 'depth' }
      ]
    }
  };

  let activeDrawer = null;
  let inspectorOpen = false;
  let zoomStep = 0; // 0=100%, 1=125%, 2=150%
  const drawerValEls = new Map();
  const drawerControlEls = new Map();

  function notifyHostLayout() {
    const scales = [1.0, 1.25, 1.5];
    document.documentElement.style.zoom = String(scales[zoomStep]);
    emitNative('uiLayoutChanged', {
      drawerOpen: activeDrawer !== null,
      inspectorOpen,
      zoom: scales[zoomStep]
    });
  }

  function openDrawer(name) {
    activeDrawer = (activeDrawer === name) ? null : name;
    const drawerEl = document.getElementById('accordion-drawer');
    const contentEl = document.getElementById('drawer-content');
    const titleEl = document.getElementById('drawer-title');

    // Clear old drawer knob instances
    drawerValEls.clear();
    drawerControlEls.clear();
    for (const [id, list] of knobInstances.entries()) {
      knobInstances.set(id, list.filter(k => !k.isDrawer));
    }

    document.querySelectorAll('.drawer-btn').forEach(btn => {
      const open = btn.dataset.drawer === activeDrawer;
      btn.classList.toggle('open', open);
      btn.textContent = open ? '−' : '+';
    });

    document.querySelectorAll('.module-card').forEach(card => {
      card.classList.remove('active-sag', 'active-murk', 'active-cloud', 'active-drift');
      if (card.dataset.module === activeDrawer) {
        card.classList.add(`active-${activeDrawer}`);
      }
    });

    if (!activeDrawer) {
      drawerEl.classList.add('hidden');
      contentEl.innerHTML = '';
      notifyHostLayout();
      return;
    }

    const spec = DRAWER_SPECS[activeDrawer];
    drawerEl.style.borderColor = spec.accent;
    titleEl.style.color = spec.accent;
    titleEl.textContent = spec.title;
    contentEl.innerHTML = '';

    spec.items.forEach(item => {
      const meta = PARAMS[item.id];
      const wrap = document.createElement('div');
      wrap.className = 'drawer-ctrl';

      const lbl = document.createElement('span');
      lbl.className = 'drawer-lbl';
      lbl.textContent = item.label;
      lbl.addEventListener('click', () => inspect(item.id));

      if (meta.type === 'slider') {
        const slot = document.createElement('div');
        slot.className = 'knob-slot';
        const inst = createSvgKnob(slot, item.id, { size: 48, accent: spec.accent, drawer: true });
        inst.isDrawer = true;
        const valSpan = document.createElement('span');
        valSpan.className = 'drawer-val';
        valSpan.textContent = meta.fmt(state[item.id]);
        drawerValEls.set(item.id, valSpan);
        wrap.append(slot, lbl, valSpan);
      } else if (meta.type === 'combo') {
        const sel = document.createElement('select');
        sel.className = 'drawer-select';
        meta.choices.forEach((ch, idx) => {
          const opt = document.createElement('option');
          opt.value = idx;
          opt.textContent = ch;
          sel.appendChild(opt);
        });
        sel.value = state[item.id];
        sel.addEventListener('change', () => setParam(item.id, Number(sel.value), true));
        drawerControlEls.set(item.id, sel);
        wrap.append(sel, lbl);
      } else if (meta.type === 'toggle') {
        const btn = document.createElement('button');
        btn.className = 'drawer-toggle' + (state[item.id] ? ' active' : '');
        btn.textContent = item.label;
        btn.addEventListener('click', () => setParam(item.id, !state[item.id], true));
        drawerControlEls.set(item.id, btn);
        wrap.append(btn, lbl);
      }

      contentEl.appendChild(wrap);
    });

    drawerEl.classList.remove('hidden');
    notifyHostLayout();
  }

  // =========================================================================
  // 5. UI SYNCHRONIZATION & STATUS LEDs
  // =========================================================================
  function updateLeds() {
    const setLed = (id, mode) => {
      const el = document.getElementById(id);
      if (!el) return;
      el.classList.remove('on', 'special');
      if (mode === 'special') el.classList.add('special');
      else if (mode === 'on') el.classList.add('on');
    };

    const sagSpecial = state.sagPowerMode > 0 || state.sagCrossStarve > 0.02;
    setLed('led-sag', state.sagMix < 0.01 ? '' : (sagSpecial ? 'special' : (state.sag > 0.01 ? 'on' : '')));

    const cloudSpecial = state.cloudEngineMode > 0 || state.cloudBitDepth > 0 || state.cloudMidiLock || state.cloudFreeze;
    setLed('led-cloud', state.cloudMix < 0.01 ? '' : (cloudSpecial ? 'special' : (state.cloud > 0.01 ? 'on' : '')));

    const driftSpecial = state.driftDimMode > 0;
    setLed('led-drift', state.driftMix < 0.01 ? '' : (driftSpecial ? 'special' : (state.drift > 0.01 ? 'on' : '')));

    const murkSpecial = state.murkFilterSlope > 0 || state.murkTapeWear > 0.05 || Math.abs(state.murkTapeBias - 0.5) > 0.15;
    setLed('led-murk', state.murkMix < 0.01 ? '' : (murkSpecial ? 'special' : (state.murk > 0.01 ? 'on' : '')));

    const fbSpecial = state.fbPingPong || (state.latencyMode && state.preEchoBleed > 0.02);
    setLed('led-feedback', state.fbMix < 0.01 ? '' : (fbSpecial ? 'special' : (state.feedback > 0.01 ? 'on' : '')));

    const htActive = state.halftime || state.scratchTrigger || state.reelBrake;
    setLed('led-halftime', htActive ? 'special' : '');
  }

  function onParamUpdated(id) {
    const meta = PARAMS[id];
    if (!meta) return;

    // Update any mounted SVG knobs for this param
    const list = knobInstances.get(id);
    if (list) list.forEach(k => k.render(state[id], 0));

    // Update drawer value or control
    const dVal = drawerValEls.get(id);
    if (dVal && meta.fmt) dVal.textContent = meta.fmt(state[id]);
    const dCtrl = drawerControlEls.get(id);
    if (dCtrl) {
      if (meta.type === 'combo') dCtrl.value = state[id];
      else if (meta.type === 'toggle') dCtrl.classList.toggle('active', !!state[id]);
    }

    // Update main card numeric readouts & toggles
    if (id === 'sag')      document.getElementById('val-sag').textContent = meta.fmt(state.sag);
    if (id === 'cloud')    document.getElementById('val-cloud').textContent = meta.fmt(state.cloud);
    if (id === 'drift')    document.getElementById('val-drift').textContent = meta.fmt(state.drift);
    if (id === 'murk')     document.getElementById('val-murk').textContent = meta.fmt(state.murk);
    if (id === 'mix')      document.getElementById('val-mix').textContent = meta.fmt(state.mix);
    if (id === 'feedback') document.getElementById('val-feedback').textContent = meta.fmt(state.feedback);
    if (id === 'output')   document.getElementById('val-output').textContent = meta.fmt(state.output);

    if (id === 'murkFilterSlope') {
      document.getElementById('val-murk-slope').textContent = state.murkFilterSlope > 0 ? '24 dB' : '12 dB';
    }
    if (id === 'murk' || id === 'murkFilterSlope') {
      const cutX = 24 + (1 - state.murk) * 44;
      const drop = state.murkFilterSlope > 0 ? 10 : 20;
      document.getElementById('svg-murk-curve').setAttribute(
        'd', `M 2 8 L ${cutX.toFixed(1)} 8 Q ${(cutX + 8).toFixed(1)} 8 ${(cutX + drop).toFixed(1)} 23 L 90 23`
      );
    }

    if (id === 'halftime')       document.getElementById('halftime-btn').classList.toggle('active', !!state.halftime);
    if (id === 'scratchTrigger') document.getElementById('scratch-btn').classList.toggle('active', !!state.scratchTrigger);
    if (id === 'cloudFreeze')    document.getElementById('cloud-freeze-pill').classList.toggle('active', !!state.cloudFreeze);
    if (id === 'cloudMidiLock')  document.getElementById('cloud-midi-pill').classList.toggle('active', !!state.cloudMidiLock);
    if (id === 'hostBpmSync')    document.getElementById('host-bpm-btn').classList.toggle('active', !!state.hostBpmSync);
    if (id === 'manualBpm')      document.getElementById('bpm-input').value = Number(state.manualBpm).toFixed(1);
    if (id === 'latencyMode') {
      const btn = document.getElementById('latency-btn');
      btn.textContent = state.latencyMode ? 'mix' : 'trk';
      btn.classList.toggle('gold-active', !!state.latencyMode);
    }

    if (id === inspectedId) updateInspectorValue();
    updateLeds();
  }

  // =========================================================================
  // 6. PRESETS, HEADER BUTTONS & INSPECTOR WIRING
  // =========================================================================
  const FACTORY_PRESETS = [
    'Init', 'Dying 4-Track', 'Bedroom Guitar', 'Worn Rhodes', 'Cassette Piano',
    'Amber Cloud', 'Submerged Hall', 'Octave Halo', 'Melted Loop', 'Half-Time Fog',
    'Heavy Sag', 'Broken Preamp', 'Seasick Pad', 'Dusty Drum Bus', 'Dark Radio', 'Glass Static'
  ];

  const presetSel = document.getElementById('preset-select');
  FACTORY_PRESETS.forEach((name, idx) => {
    const opt = document.createElement('option');
    opt.value = idx;
    opt.textContent = `${String(idx + 1).padStart(2, '0')} · ${name.toLowerCase()}`;
    presetSel.appendChild(opt);
  });
  presetSel.value = 1;

  presetSel.addEventListener('change', () => emitNative('selectPreset', { index: Number(presetSel.value) }));
  document.getElementById('preset-prev-btn').addEventListener('click', () => {
    const next = (Number(presetSel.value) - 1 + FACTORY_PRESETS.length) % FACTORY_PRESETS.length;
    presetSel.value = next;
    emitNative('selectPreset', { index: next });
  });
  document.getElementById('preset-next-btn').addEventListener('click', () => {
    const next = (Number(presetSel.value) + 1) % FACTORY_PRESETS.length;
    presetSel.value = next;
    emitNative('selectPreset', { index: next });
  });
  document.getElementById('preset-save-btn').addEventListener('click', () => emitNative('savePreset', {}));
  document.getElementById('preset-load-btn').addEventListener('click', () => emitNative('loadPreset', {}));

  onNative('presetChanged', ev => {
    if (ev && typeof ev.index === 'number') presetSel.value = ev.index;
  });

  // Header controls
  document.getElementById('bpm-input').addEventListener('change', e => {
    const v = Math.max(40, Math.min(240, parseFloat(e.target.value) || 120));
    setParam('manualBpm', v, true);
  });
  document.getElementById('host-bpm-btn').addEventListener('click', () => setParam('hostBpmSync', !state.hostBpmSync, true));
  document.getElementById('latency-btn').addEventListener('click', () => setParam('latencyMode', !state.latencyMode, true));

  document.getElementById('slot-a-btn').addEventListener('click', () => {
    document.getElementById('slot-a-btn').classList.add('active');
    document.getElementById('slot-b-btn').classList.remove('active');
    emitNative('switchAbSlot', { slotB: false });
  });
  document.getElementById('slot-b-btn').addEventListener('click', () => {
    document.getElementById('slot-b-btn').classList.add('active');
    document.getElementById('slot-a-btn').classList.remove('active');
    emitNative('switchAbSlot', { slotB: true });
  });

  document.getElementById('zoom-btn').addEventListener('click', () => {
    zoomStep = (zoomStep + 1) % 3;
    const labels = ['100%', '125%', '150%'];
    document.getElementById('zoom-btn').textContent = labels[zoomStep];
    notifyHostLayout();
  });

  document.getElementById('info-btn').addEventListener('click', () => {
    inspectorOpen = !inspectorOpen;
    document.getElementById('info-btn').classList.toggle('gold-active', inspectorOpen);
    document.getElementById('inspector-panel').classList.toggle('hidden', !inspectorOpen);
    notifyHostLayout();
  });

  // Transport & Cloud toggles
  document.getElementById('halftime-btn').addEventListener('click', () => {
    inspect('halftime');
    setParam('halftime', !state.halftime, true);
  });
  document.getElementById('scratch-btn').addEventListener('click', () => {
    inspect('scratchTrigger');
    setParam('scratchTrigger', !state.scratchTrigger, true);
  });
  document.getElementById('cloud-freeze-pill').addEventListener('click', () => {
    inspect('cloudFreeze');
    setParam('cloudFreeze', !state.cloudFreeze, true);
  });
  document.getElementById('cloud-midi-pill').addEventListener('click', () => {
    inspect('cloudMidiLock');
    setParam('cloudMidiLock', !state.cloudMidiLock, true);
  });

  // Preset locks
  let lockMix = false, lockOut = false;
  document.getElementById('lock-mix-btn').addEventListener('click', e => {
    lockMix = !lockMix;
    e.currentTarget.classList.toggle('locked', lockMix);
    e.currentTarget.textContent = lockMix ? '🔒' : '🔓';
    emitNative('setLockMix', { locked: lockMix });
  });
  document.getElementById('lock-out-btn').addEventListener('click', e => {
    lockOut = !lockOut;
    e.currentTarget.classList.toggle('locked', lockOut);
    e.currentTarget.textContent = lockOut ? '🔒' : '🔓';
    emitNative('setLockOut', { locked: lockOut });
  });

  // Drawer buttons & inspector label clicks
  document.querySelectorAll('.drawer-btn').forEach(btn => {
    btn.addEventListener('click', () => {
      inspect(btn.dataset.inspect || btn.dataset.drawer);
      openDrawer(btn.dataset.drawer);
    });
  });
  document.getElementById('drawer-close-btn').addEventListener('click', () => openDrawer(null));

  document.querySelectorAll('[data-inspect]').forEach(el => {
    el.addEventListener('click', () => inspect(el.dataset.inspect));
  });

  // Undo / Redo keyboard shortcuts forwarded to JUCE UndoManager
  window.addEventListener('keydown', e => {
    if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'z') {
      e.preventDefault();
      emitNative(e.shiftKey ? 'redo' : 'undo', {});
    }
  });

  // =========================================================================
  // 7. CENTERPIECE: ANIMATED DOT-MATRIX PORTRAIT + TAPE & WILDFLOWERS CANVAS
  // =========================================================================
  const canvas = document.getElementById('portrait-canvas');
  const ctx = canvas.getContext('2d');
  const FOOTER_H = 44;

  // Live telemetry state (updated at 30 Hz from JUCE or mock browser loop)
  const tel = {
    sagEnv: 0.0,
    driftLfo: 0.0,
    driftY: 0.0,
    outPeak: 0.0,
    limiterActive: false,
    reelSpeed: 1.0,
    scratchPos: 0.0,
    isFrozen: false,
    wave: new Array(64).fill(0)
  };

  let reelAngle = 0;
  let animPhase = 0;
  let flowerSway = 0;
  let portraitFrames = []; // Array of Float32Array luminance grids (supports 1 frame or 4-6 frame sprite strip)
  const GRID_COLS = 84;
  const GRID_ROWS = 74;

  function samplePortraitImage(img) {
    const aspect = img.width / Math.max(1, img.height);
    const numFrames = aspect >= 3.2 ? Math.min(6, Math.max(4, Math.round(aspect))) : 1;
    const frameW = img.width / numFrames;
    const frameH = img.height;

    const off = document.createElement('canvas');
    off.width = GRID_COLS;
    off.height = GRID_ROWS;
    const octx = off.getContext('2d', { willReadFrequently: true });

    portraitFrames = [];
    for (let f = 0; f < numFrames; f++) {
      octx.clearRect(0, 0, GRID_COLS, GRID_ROWS);
      octx.drawImage(img, f * frameW, 0, frameW, frameH, 0, 0, GRID_COLS, GRID_ROWS);
      const data = octx.getImageData(0, 0, GRID_COLS, GRID_ROWS).data;
      const lumArr = new Float32Array(GRID_COLS * GRID_ROWS);

      for (let r = 0; r < GRID_ROWS; r++) {
        const nr = r / (GRID_ROWS - 1);
        for (let c = 0; c < GRID_COLS; c++) {
          const nc = c / (GRID_COLS - 1);
          const i = (r * GRID_COLS + c) * 4;
          let lum = (0.299 * data[i] + 0.587 * data[i + 1] + 0.114 * data[i + 2]) / 255;

          // Soft vignette so edges melt cleanly into #121218 black
          const dist = Math.hypot(nc - 0.5, nr - 0.5) * 1.42;
          const vig = Math.max(0, Math.min(1, 1 - Math.pow(Math.max(0, dist - 0.42) / 0.56, 2)));
          lum *= vig;

          // High-contrast S-curve: smoky shadows -> #121218, skin highlights -> crisp #DCD7BA dots
          let p = Math.max(0, Math.min(1, (lum - 0.22) * 2.15));
          p = p * p * (3 - 2 * p);
          lumArr[r * GRID_COLS + c] = p;
        }
      }
      portraitFrames.push(lumArr);
    }
  }

  const portraitImg = new Image();
  portraitImg.onload = () => samplePortraitImage(portraitImg);
  // In JUCE ResourceProvider, "/Assets/portrait.png" is served from BinaryData;
  // in standalone browser preview opening ui/index.html, fall back to "../Assets/portrait.png".
  portraitImg.onerror = () => {
    if (!portraitImg.src.includes('../Assets/portrait.png')) {
      portraitImg.src = '../Assets/portrait.png';
    }
  };
  portraitImg.src = hasJuce ? 'Assets/portrait.png' : '../Assets/portrait.png';

  // Direct Canvas Interaction: Drag reels to scratch, click tape ribbon to toggle FREEZE
  let draggingTape = false;
  let dragStartX = 0;

  canvas.addEventListener('pointerdown', e => {
    const rect = canvas.getBoundingClientRect();
    const yRel = (e.clientY - rect.top) / rect.height;
    const xRel = (e.clientX - rect.left) / rect.width;

    if (yRel > 0.85 && xRel > 0.24 && xRel < 0.76) {
      // Clicked horizontal tape ribbon -> toggle FREEZE
      inspect('cloudFreeze');
      setParam('cloudFreeze', !state.cloudFreeze, true);
      return;
    }

    // Drag anywhere on portrait/reels -> manual scratchPosition
    draggingTape = true;
    dragStartX = e.clientX;
    canvas.setPointerCapture(e.pointerId);
    beginGesture('scratchPosition');
    inspect('scratchTrigger');
  });

  canvas.addEventListener('pointermove', e => {
    if (!draggingTape) return;
    const pos = Math.max(-1, Math.min(1, (e.clientX - dragStartX) / 85));
    setParam('scratchPosition', pos, true);
  });

  const endTapeDrag = e => {
    if (!draggingTape) return;
    draggingTape = false;
    try { canvas.releasePointerCapture(e.pointerId); } catch (_) {}
    setParam('scratchPosition', 0, true);
    endGesture('scratchPosition');
  };
  canvas.addEventListener('pointerup', endTapeDrag);
  canvas.addEventListener('pointercancel', endTapeDrag);

  function renderCanvas() {
    const W = canvas.width;
    const H = canvas.height;
    const portraitH = H - FOOTER_H;

    ctx.fillStyle = '#121218';
    ctx.fillRect(0, 0, W, H);

    const frozen = state.cloudFreeze || tel.isFrozen;
    if (!frozen) {
      animPhase += 0.06;
      const dir = state.halfTimeReverse ? -1 : 1;
      const speed = Math.max(0.2, tel.reelSpeed) * (1 - tel.sagEnv * 0.6);
      reelAngle += draggingTape ? (state.scratchPosition * 0.25) : (dir * speed * 0.075);
      const targetSway = tel.driftLfo * (0.3 + state.drift * 0.7);
      flowerSway = flowerSway * 0.82 + targetSway * 0.18;
    }

    // --- A. Fine 4x4 Animated Dot-Matrix Portrait (#DCD7BA & #9A9584 over #121218) ---
    if (portraitFrames.length > 0) {
      const frameIdx = portraitFrames.length > 1
        ? Math.floor((animPhase * 0.35 + (tel.driftLfo + 1) * 0.5) % portraitFrames.length)
        : 0;
      const grid = portraitFrames[frameIdx];

      const cellX = W / GRID_COLS;
      const cellY = portraitH / GRID_ROWS;
      const shiftX = tel.driftLfo * (1.2 + state.drift * 2.2) + (draggingTape ? state.scratchPosition * 6 : 0);
      const shiftY = tel.driftY * (0.8 + state.drift * 1.4) + tel.sagEnv * 2.2;
      const sagMod = tel.sagEnv * 0.22;

      for (let r = 0; r < GRID_ROWS; r++) {
        const py = r * cellY + cellY * 0.5 + shiftY;
        for (let c = 0; c < GRID_COLS; c++) {
          let lum = grid[r * GRID_COLS + c];
          if (lum < 0.07) continue;

          // Subtle SAG & DRIFT dot breathing
          const breathe = 1 - sagMod * (0.5 + 0.5 * Math.sin(animPhase * 1.7 + (r * 3 + c) * 0.28));
          lum = Math.max(0, Math.min(1, lum * breathe));
          const rad = 0.55 + lum * (Math.min(cellX, cellY) * 0.44);
          const px = c * cellX + cellX * 0.5 + shiftX;

          ctx.fillStyle = lum > 0.56 ? '#DCD7BA' : '#9A9584';
          ctx.beginPath();
          ctx.arc(px, py, rad, 0, Math.PI * 2);
          ctx.fill();
        }
      }
    }

    // --- B. Integrated Tape & Swaying Wildflowers Footer (Bottom 44px) ---
    const fy = portraitH;
    ctx.fillStyle = '#121218';
    ctx.fillRect(0, fy, W, FOOTER_H);
    ctx.fillStyle = '#242430';
    ctx.fillRect(0, fy, W, 1);

    // Mini pixel-art twin reels
    const drawMiniReel = (cx, cy, phaseOff) => {
      const r = 13;
      ctx.strokeStyle = draggingTape ? '#E6C384' : '#727169';
      ctx.lineWidth = 1.5;
      ctx.beginPath();
      ctx.arc(cx, cy, r, 0, Math.PI * 2);
      ctx.stroke();

      ctx.strokeStyle = draggingTape ? '#E6C384' : '#DCD7BA';
      ctx.lineWidth = 1.4;
      for (let s = 0; s < 3; s++) {
        const a = reelAngle + phaseOff + s * (Math.PI * 2 / 3);
        ctx.beginPath();
        ctx.moveTo(cx + Math.cos(a) * 3, cy + Math.sin(a) * 3);
        ctx.lineTo(cx + Math.cos(a) * (r - 2), cy + Math.sin(a) * (r - 2));
        ctx.stroke();
      }
      ctx.fillStyle = '#E6C384';
      ctx.fillRect(cx - 2, cy - 2, 4, 4);
    };

    const leftReelX = 36;
    const rightReelX = W - 36;
    const reelY = fy + 22;
    drawMiniReel(leftReelX, reelY, 0);
    drawMiniReel(rightReelX, reelY, 0.7);

    // Tape ribbon + live subtle waveform trace
    const ribX0 = leftReelX + 18;
    const ribX1 = rightReelX - 18;
    const ribY = fy + 18 + tel.sagEnv * 3;
    ctx.strokeStyle = frozen ? '#7E9CD8' : '#7E9CD8';
    ctx.lineWidth = 1.4;
    ctx.beginPath();
    const wLen = tel.wave.length;
    for (let i = 0; i < wLen; i++) {
      const x = ribX0 + (i / (wLen - 1)) * (ribX1 - ribX0);
      const y = ribY - tel.wave[i] * 9;
      if (i === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    }
    ctx.stroke();

    // Reactive Tape Cracks scaling with MURK Wear + SAG Drive
    const wear = state.murkTapeWear;
    if (wear > 0.01) {
      const stress = Math.min(1, wear * (0.65 + tel.sagEnv * 0.75));
      const count = Math.max(1, Math.ceil(stress * 5));
      const crackXs = [88, 134, 178, 224, 266];
      for (let k = 0; k < count; k++) {
        const cx = crackXs[k];
        const flicker = tel.sagEnv > 0.25 && ((k + Math.floor(animPhase * 3)) & 1) === 0;
        ctx.fillStyle = flicker ? '#E6C384' : '#5C594E';
        ctx.fillRect(cx, ribY - 2, 2, 2);
        ctx.fillRect(cx + 2, ribY - 4, 2, 2);
        ctx.fillRect(cx + 4, ribY - 2, 2, 2);
        if (stress > 0.45) ctx.fillRect(cx + 6, ribY, 2, 2);
      }
    }

    // 4 Tiny Pixel Wildflowers anchored beneath the tape ribbon
    const flowerXs = [92, 146, 210, 264];
    const flowerHs = [10, 12, 11, 9];
    const droop = Math.round(tel.sagEnv * 3);
    const groundY = H - 3;

    for (let f = 0; f < 4; f++) {
      const bx = flowerXs[f];
      const h = Math.max(5, flowerHs[f] - droop);
      const sway = flowerSway * 5 + Math.sin(f * 1.1) * flowerSway * 1.5;
      let tx = bx, ty = groundY - h;
      ctx.fillStyle = '#98BB6C';
      for (let s = 0; s < h; s += 2) {
        const frac = s / h;
        const sx = Math.round(bx + sway * frac * frac);
        const sy = groundY - s;
        ctx.fillRect(sx, sy, 2, 2);
        tx = sx; ty = sy;
      }
      ctx.fillStyle = (f % 2 === 0) ? '#E6C384' : '#DCD7BA';
      ctx.fillRect(tx, ty - 2, 2, 2);
      ctx.fillRect(tx - 2, ty, 2, 2);
      ctx.fillRect(tx + 2, ty, 2, 2);
      ctx.fillStyle = '#E6C384';
      ctx.fillRect(tx, ty, 2, 2);
    }

    // HUD chips
    const hudStatus = document.getElementById('hud-status');
    hudStatus.textContent = frozen ? 'frozen' : (draggingTape || state.scratchTrigger ? 'scrub' : 'live');
    hudStatus.className = 'hud-chip' + (frozen ? ' frozen' : ((draggingTape || state.scratchTrigger) ? ' scrub' : ''));
    document.getElementById('hud-motor').textContent = state.reelBrake ? 'brake' : `${tel.reelSpeed.toFixed(2)}x`;
  }

  function applyTelemetry(data) {
    if (!data) return;
    if (typeof data.sagEnv === 'number') tel.sagEnv = data.sagEnv;
    if (typeof data.driftLfo === 'number') tel.driftLfo = data.driftLfo;
    if (typeof data.driftY === 'number') tel.driftY = data.driftY;
    if (typeof data.outPeak === 'number') tel.outPeak = data.outPeak;
    if (typeof data.limiterActive === 'boolean') tel.limiterActive = data.limiterActive;
    if (typeof data.reelSpeed === 'number') tel.reelSpeed = data.reelSpeed;
    if (typeof data.scratchPos === 'number') tel.scratchPos = data.scratchPos;
    if (typeof data.isFrozen === 'boolean') tel.isFrozen = data.isFrozen;
    if (Array.isArray(data.wave) && data.wave.length > 0) tel.wave = data.wave;

    // Update live readouts, SVG mini-visuals & meter bars
    document.getElementById('val-sag-db').textContent = `${(-tel.sagEnv * 12).toFixed(1)} dB`;

    const sagDip = 10 + tel.sagEnv * 12;
    document.getElementById('svg-sag-curve').setAttribute(
      'd', `M 2 22 C 18 22, 22 6, 40 8 C 54 10, 62 ${sagDip.toFixed(1)}, 90 20`
    );

    const outDb = tel.outPeak > 0.0001 ? 20 * Math.log10(tel.outPeak) : -60;
    const outPct = Math.max(0, Math.min(100, ((outDb + 48) / 48) * 100));
    const meterOut = document.getElementById('meter-out');
    meterOut.style.width = `${outPct.toFixed(1)}%`;
    meterOut.className = 'meter-fill ' + (tel.limiterActive ? 'fill-rose' : 'fill-blue');
    document.getElementById('meter-sag').style.width = `${Math.min(100, tel.sagEnv * 100).toFixed(1)}%`;

    // Animated secondary modulation tick on SAG & DRIFT knobs
    const sagKnobs = knobInstances.get('sag');
    if (sagKnobs) sagKnobs.forEach(k => k.render(state.sag, -tel.sagEnv * 0.22));
    const driftKnobs = knobInstances.get('drift');
    if (driftKnobs) driftKnobs.forEach(k => k.render(state.drift, tel.driftLfo * 0.14));

    renderCanvas();
  }

  // Subscribe to 30 Hz JUCE telemetry OR run standalone browser preview mock loop
  if (hasJuce) {
    onNative('telemetry', applyTelemetry);
    bindRelays();
  } else {
    let t = 0;
    setInterval(() => {
      t += 0.033;
      const pulse = Math.pow(Math.max(0, Math.sin(t * 2.4)), 6) * state.sag;
      const wave = Array.from({ length: 64 }, (_, i) =>
        Math.sin(i * 0.28 + t * 8) * (0.25 + 0.55 * pulse) * Math.sin((i / 63) * Math.PI)
      );
      applyTelemetry({
        sagEnv: pulse * 0.72,
        driftLfo: Math.sin(t * 1.1) * 0.85,
        driftY: Math.cos(t * 0.8) * 0.7,
        outPeak: 0.22 + pulse * 0.58,
        limiterActive: pulse > 0.82,
        reelSpeed: state.halftime ? 0.5 : 1.0,
        scratchPos: state.scratchPosition,
        isFrozen: state.cloudFreeze,
        wave
      });
    }, 33);
  }

  // Initial UI sync
  for (const id of Object.keys(PARAMS)) onParamUpdated(id);
  inspect('overview');
  renderCanvas();
})();
