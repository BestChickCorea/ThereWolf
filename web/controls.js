// SPDX-License-Identifier: MPL-2.0
/* CONTROLS: everything ThereWolf can be set to, on one page, for the emulator and for a real FM-1 over USB. What each control is called, what it can
 * be, how its value reads and why it can't be heard now all come from the firmware itself (docs/PROTOCOL.md, 14 and 1F); this has only where it stands and
 * what it does, in a line. A change here is a knob turned there, and the other way round. */
const CONTROLS = (() => {
  const P = /*PARAMS*/{};
  const mod = s => P.M0 + 2 * s, MOVES = ['How far you tilt the phone, or how high your hand is.', 'The phone rolled, or your flat hand turned over.', 'How near the phone is to the FM-1.', 'Your thumb on the phone, left to right.', 'Your thumb on the phone, up and down.', 'The phone shaken, or your hand waved.', 'How open your hand is.', 'Your hand moved left or right.', 'The other hand resting on the FM-1’s keys.'];
  const MOVE_NAME = ['Tilt or height', 'Roll', 'Phone near', 'Thumb across', 'Thumb up', 'Shake', 'Hand open', 'Hand slide', 'Keys hand'];
  const G = [
    ['The sound', [
      ['Voice', 'What makes the sound. Its own controls change their names with it.', [['VOICE', 'The kind of sound.'], ['BRIGHT', 'Low is dark and soft, high is open.'], ['VOWEL', 'The voice’s own control: a vowel, a wave, what a bell is made of.'], ['SIZE', 'The voice’s second control.'], ['WHISP', 'Breath for the singer. For the painted voice, all four tones at once.']]],
      ['Second sound', 'Another voice along with the first.', [['V2', 'Which voice it is.'], ['V2TO', 'Who plays it.'], ['V2LV', 'How loud it is.'], ['V2BR', 'How bright it is.']]],
      ['Painted tones', 'What the voice Painted sings with. Draw or scan them on the phone, or start from a ready shape.', [['PLACE', 'Which one a drawing goes to.'], ['SH0', 'The first tone.', 'Tone 1'], ['SH0+1', 'The second.', 'Tone 2'], ['SH0+2', 'The third.', 'Tone 3'], ['SH0+3', 'The fourth.', 'Tone 4']]],
      ['Echo and space', 'The room around it.', [['ECHO', 'How much comes back.'], ['ETIME', 'How long until it does.'], ['SPACE', 'A big, slow room.'], ['SHIM', 'The room sings an octave up.']]],
      ['Drive and mix', 'How hard it is pushed, and how it sits together.', [['DRIVE', 'Rough and growling.'], ['PUNCH', 'Glues everything together. Off leaves only the balance.'], ['HAND', 'How loud you are beside the music. It never turns the music down.'], ['DSEND', 'How much the drums ring in the room.']]],
    ]],
    ['The notes', [
      ['Notes', 'Which notes you can reach.', [['BY', 'Who chooses the notes.'], ['KEY', 'The note a scale starts from.'], ['SCALE', 'Free glides everywhere.'], ['PULL', 'How strongly the scale’s notes pull you in.'], ['OCT', 'Where the lowest note is.'], ['RANGE', 'From your lowest reach to your highest.', 'Range, wand and hand'], ['MRANGE', 'The same, over the keys.', 'Range, mini'], ['SRANGE', 'The same, along the keys.', 'Range, slide']]],
      ['Choir', 'Hold a chord on the keys, and your hand sings it.', [['CCHD', 'What one key alone makes.'], ['CSPR', 'How far apart its notes are.'], ['CHOLD', 'What happens when you let go of the keys.'], ['BLEND', 'How loose the singers are together. Painted: each note gets a tone of its own.']]],
      ['Glide', 'How a note gets to the next.', [['GLUP', 'Time on the way up.'], ['GLDN', 'Time on the way down.'], ['CURVE', 'Where in the movement the notes sit closer.'], ['DIR', 'Which way is up.']]],
      ['Fade', 'How a note comes and goes.', [['VOLW', 'What lets the sound out, with the wand.', 'Sound by, wand'], ['VOLH', 'What lets it out, with a bare hand.', 'Sound by, hand'], ['RISE', 'How slowly it comes in.'], ['FALL', 'How slowly it goes.'], ['KEYS', 'How loud the FM-1’s own keys play.']]],
      ['Vibrato', 'A quick waver of the note.', [['VMODE', 'Yours alone, or its own too.'], ['VDEPTH', 'How wide.'], ['VRATE', 'How fast.'], ['VWAIT', 'How long you hold still before it starts.']]],
    ]],
    ['Your movements', [
      ['Movements', 'Any movement can do a job. Choose what it changes, and by how much; below zero, it does the opposite.', 'MOVES'],
      ['Wobble', 'A slow shape that moves something by itself.', [['WTO', 'What it moves.'], ['WDEP', 'How much.'], ['WTIME', 'How long one turn takes.'], ['SH0+4', 'The shape it follows.', 'Its shape']]],
      ['Reach and fingers', 'How it follows you.', [['RESP', 'Smooth is steady, fastest is quick.'], ['STEADY', 'Calms a hand that trembles.'], ['FING', 'What fingers you hold up let in.'], ['PINCH', 'What pinching two fingers does.']]],
    ]],
    ['Patterns', [
      ['Track', 'A piece that writes itself: chords, bass, drums and a tune. You play over it, and it makes room for you. The last eight sounds in the list each have one. After those tracks come twelve genres, which write a new song at every shake.', [['TRACK', 'Any sound can play over any track or genre. A genre sets up your gestures too.']]],
      ['Time', 'For the arpeggio, the drums and the wobble. A MIDI clock takes over.', [['ATMP', 'Beats a minute.'], ['ASWG', 'Makes every other step late.']]],
      ['Arpeggio', 'Runs of notes from yours.', [['APAT', 'The way it runs.'], ['ASPD', 'How long a step is.'], ['ACHD', 'Which notes it uses.'], ['AOCT', 'How many octaves it covers.'], ['ALEN', 'Short, or running into the next.'], ['ARHY', 'Which steps sound.'], ['ARING', 'How long each note rings.'], ['AACC', 'How much the first note stands out.'], ['ALEV', 'How loud it is.'], ['ALEAD', 'How loud your own note stays under it.'], ['AAIR', 'Whether your hand moves its notes or its speed.']]],
      ['Strum', 'Strings for your thumb on the phone, or for a hand sliding over it. Its level, its ring and how much of your own note stays are the arpeggio’s.', [['STRUM', 'How many strings. More go higher.']]],
      ['Song', 'Up to eight chords, one after another, for the strings, the choir and the arpeggio. The FM-1’s white keys pick one.', [['SONG', 'Ready ones follow your key. Yours are kept.'], ['SNXT', 'What brings the next chord.'], ['SORD', 'The way through them.']]],
      ['Song’s chords', 'Choose a chord, then say what it is. Changing a ready-made song makes a copy, one of yours.', [['CPL', 'Which of the eight.'], ['CRT', 'The note it stands on.'], ['CKD', 'From scale fits your scale. Left out skips it.'], ['CLN', 'How many turns: strums, or bars.']]],
      ['Turing', 'A tune that rewrites itself, one of the arpeggio’s patterns.', [['TCHG', 'How often a note changes.'], ['TLOOP', 'How many steps before it comes round.']]],
      ['Drums', 'Four drums on their own.', [['DRON', 'On or off.'], ['BUSY', 'From a bare kick to very full.'], ['DLEV', 'How loud they are.'], ['DUCK', 'How far your sound steps back for the kick.'], ['KIT', 'Which drums.']]],
      ['Drum pattern', 'Hits spread evenly over some steps, then turned.', 'DRUMS'],
      ['Shake', 'Throws the pattern about.', [['WILD', 'How wild it may get.'], ['THROW', 'Which throw it is.'], ['SHWHAT', 'What a shake changes. Nothing turns shaking off.'], ['KEPT', 'Plain, or the one you kept.']]],
    ]],
    ['The FM-1', [
      ['MIDI', 'Plays your computer over USB, and sends it your tempo.', [['MOUT', 'One channel suits nearly everything.'], ['MCH', 'Which channel, in and out.'], ['MOWN', 'Whether the FM-1 sounds too.'], ['MSOLO', 'Only one thing, for MIDI learn.']]],
      ['Screen and buttons', 'Easier to see and to press.', [['PRINT', 'Large fills the screen.'], ['COLOR', 'The screen’s color.'], ['MOTION', 'Calm has nothing blinking.'], ['HOLD', 'How long a held button takes.']]],
    ]],
  ];
  const DRUMS = ['Kick', 'Snare', 'Hat', 'Tuned'], at = n => { const [a, b] = n.split('+'); return P[a] + (+b || 0); };
  const LIST = new Set(['VOICE', 'V2', 'V2TO', 'PLACE', 'SH0', 'SH0+1', 'SH0+2', 'SH0+3', 'SH0+4', 'BY', 'KEY', 'SCALE', 'RANGE', 'MRANGE', 'SRANGE', 'CCHD', 'CSPR', 'CHOLD', 'CURVE', 'DIR', 'VOLW', 'VOLH', 'VMODE', 'WTO', 'WTIME', 'RESP', 'FING', 'PINCH', 'APAT', 'ASPD', 'ACHD', 'ARHY', 'AAIR', 'DRON', 'KIT', 'SHWHAT', 'KEPT', 'MOUT', 'MOWN', 'MSOLO', 'PRINT', 'COLOR', 'MOTION', 'HOLD', 'STRUM', 'SONG', 'SNXT', 'SORD', 'CRT', 'CKD', 'TRACK'].map(at));
  for (let s = 0; s < 9; s++) LIST.add(mod(s));
  const nice = t => t ? t.charAt(0) + t.slice(1).toLowerCase().replace(/\bmidi\b/, 'MIDI').replace(/\bmpe\b/, 'MPE').replace(/\bfm\b/, 'FM') : t;
  const word = t => /^[A-G]#?$/.test(t) || /^(FM|MPE)$/.test(t) ? t : nice(t);
  const val = t => t.replace(/ (MS|S|HZ|BPM|CENTS|OCT|KEYS)$/, (_, u) => ({ MS: ' ms', S: ' s', HZ: ' Hz', BPM: ' BPM', CENTS: ' cents', OCT: ' oct', KEYS: ' keys' })[u]).replace(/^OFF$/, 'Off').replace(/^[A-Z]{3,}/, x => nice(x));
  /* why a control can't be heard now: the firmware says it for its own knobs and buttons; here they have names */
  const WHY = { 'FIRST: HOME, PLAY, KNOB 4: CHOIR': 'Set Notes by to Choir first', 'KNOB 1: CHOOSE A SOUND': 'Choose a second sound first', 'KNOB 1: WHAT IT MOVES': 'Choose what it wobbles first', 'DRUMS ARE OFF: PRESS SEQ': 'Turn the drums on first', 'THE ARP IS OFF': 'Choose a pattern first',
    'TURN ALGORITHM TO PAINTED': 'Set the voice to Painted first', 'START ARP OR THE DRUMS FIRST': 'Start the arpeggio or the drums first', 'FOR THE TURING PATTERN': 'Set the arpeggio’s pattern to Turing first', 'MIDI OUT IS OFF': 'Turn MIDI out on first', 'MORPH IS NOT ON IT NOW': 'Morph is not on it now', 'THIS SOUND HAS NONE': 'Not for this voice',
    'ONLY SINGER HAS A MOUTH': 'Not for this voice', 'ONLY THE CLOCK GOES OUT': 'Only the clock goes out: choose ONE CHANNEL or MPE', 'TURN WILD UP FIRST': 'Turn Wild up first', 'CHOOSE A SONG FIRST': 'Choose a song first', 'NEEDS STRUM, CHOIR OR ARP': 'Turn on Strum, the choir or the arpeggio first', 'TURN ON A TRACK FIRST': 'Choose a track first', 'IT COMES IN LATER': 'Comes in later in the track', 'THE KEYS PICK THE CHORDS': 'The keys pick the chords', 'STRUM PLAYS INSTEAD': 'Strum plays in its place', 'AIR VOICE IS OFF: SEE STRUM': 'Turn up Air voice first' };
  const strings = (d, i) => { const o = []; let s = ''; for (; i < d.length; i++) if (d[i]) s += String.fromCharCode(d[i]); else { o.push(s); s = ''; } return o; };
  const CSS = `
.tc { --row: 12px; } .tc [hidden] { display: none !important; }
.tc .bar { position: sticky; top: 0; z-index: 5; display: flex; flex-wrap: wrap; gap: 10px; align-items: center; padding: 10px 0; background: var(--page); border-bottom: 2px solid var(--line); }
.tc button, .tc select { font: 700 17px/1.1 "Alegreya Sans", system-ui, sans-serif; min-height: 44px; padding: 8px 14px; border: 2px solid var(--line); background: var(--card); color: var(--ink); border-radius: 12px 3px 12px 3px; cursor: pointer; max-width: 100%; }
.tc button.main, .tc button[aria-pressed="true"] { background: var(--go); color: var(--on-go); border-color: var(--go); } .tc button:disabled, .tc select:disabled { opacity: .5; cursor: default; }
.tc .set { display: flex; } .tc .set button { border-radius: 0; margin-left: -2px; } .tc .grow { flex: 1; }
.tc .state { margin: 10px 0; } .tc .state.bad { color: var(--bad); font-weight: 700; }
.tc nav { display: flex; flex-wrap: wrap; gap: 6px 18px; margin: 0 0 4px; } .tc nav a { padding: 6px 0; }
.tc h2 { font-size: 32px; margin: 30px 0 10px; scroll-margin-top: 90px; }
.tc .cards { columns: 340px; column-gap: 18px; } .tc .card { break-inside: avoid; margin: 0 0 18px; padding: 16px 18px 6px; background: var(--card); border-radius: 22px 4px 22px 4px; } .tc .card.wide { column-span: all; }
.tc h3 { font-size: 24px; margin: 0 0 2px; } .tc .card > p { margin: 0 0 12px; color: var(--dim); font-size: 17px; line-height: 1.3; }
.tc .c { margin: 0 0 var(--row); } .tc .c .h { display: flex; justify-content: space-between; gap: 10px; align-items: baseline; } .tc .c label { font-weight: 700; } .tc .c output { white-space: nowrap; }
.tc .c small { display: block; color: var(--dim); font-size: 15.5px; line-height: 1.25; } .tc .c .why { color: var(--accent); font-weight: 700; } .tc .c.idle label, .tc .c.idle output { opacity: .6; } .tc .card > .why, .tc .move > .why { margin: 0 0 10px; color: var(--accent); font-weight: 700; font-size: 17px; line-height: 1.25; }
.tc .c select { width: 100%; margin: 4px 0 3px; } .tc input[type=range] { width: 100%; height: 34px; margin: 0; accent-color: var(--accent); cursor: pointer; }
.tc .moves { display: grid; grid-template-columns: repeat(auto-fit, minmax(290px, 1fr)); gap: 6px 26px; } .tc .move { padding: 8px 0 10px; border-top: 1px solid var(--line); } .tc .move h4 { margin: 0; font-size: 19px; } .tc .move .pair { display: grid; grid-template-columns: 1fr 1fr; gap: 14px; align-items: end; } .tc .move .c { margin: 4px 0 0; min-width: 0; } .tc .moves.four { grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); }
.tc .steps { display: flex; gap: 3px; margin: 4px 0 8px; } .tc .steps i { flex: 1; max-width: 22px; height: 16px; border: 1px solid var(--line); border-radius: 3px; } .tc .steps i.on { background: var(--accent); border-color: var(--accent); }
@media (max-width: 560px) { .tc .bar { position: static; } }`;
  let uid = 0;
  const el = (t, a = {}, ...kids) => { const e = document.createElement(t); for (const [k, v] of Object.entries(a)) if (k in e && k !== 'list') e[k] = v; else e.setAttribute(k, v); e.append(...kids); return e; };

  /* root: where it goes. o.write(bytes between F0 and F7) sends one frame; o.start() is called when nobody is there yet; o.snap: what to show until then;
   * o.word: how the button that starts it reads */
  function panel(root, o) {
    if (!document.getElementById('tc-css')) document.head.append(el('style', { id: 'tc-css', textContent: CSS }));
    const c = new Map(); let live = false, vals = [], state = null, sounds = [], undo = [], held = null, undoing = false, stale = new Set(), away = 0, gone = false;
    /* ---- asking: a few at a time, each until it is answered */
    const wait = new Map(), queue = []; const key = (cmd, ...b) => cmd === 0x14 ? `14.${b[0]}` : cmd === 0x1F ? `1f.${b[0]}.${b[0] === 6 || b[0] === 0 ? b[1] : ''}` : cmd.toString(16);
    const pump = () => { while (wait.size < 6 && queue.length) { const i = queue.findIndex(q => !wait.has(q.k)); if (i < 0) break; const [q] = queue.splice(i, 1); wait.set(q.k, q); q.t = performance.now(); o.write([0x7D, 0x54, 0x57, ...q.b]); } };
    const ask = (...b) => new Promise(ok => { const k = key(...b); if (b[0] !== 0x1F || b[1] >= 6) { const same = queue.find(q => q.k === k); if (same) { same.oks.push(ok); return; } } const q = { k, b, oks: [ok], n: 0 }; if (b[0] === 0x14 || b[0] === 0x1F && b[1] === 6) queue.push(q); else queue.unshift(q); pump(); });
    const heard = d => {                  // a whole frame, F0 to F7
      if (d.length < 7 || d[1] !== 0x7D || d[2] !== 0x54 || d[3] !== 0x57 || d[4] < 0x51 || d[4] > 0x5F) return; const b = Array.from(d.slice(5, -1)), cmd = d[4] - 0x40, k = cmd === 0x14 ? key(cmd, b[0]) : cmd === 0x1F ? key(cmd, b[0], b[2]) : key(cmd);
      const q = wait.get(k); away = performance.now(); if (!q) return; wait.delete(k); q.oks.forEach(f => f(b)); pump();
    };
    /* ---- drawing */
    const box = (p, help, name) => {
      const id = `tc${++uid}`, list = LIST.has(p), lab = el('label', { htmlFor: id, textContent: name ?? '' }), out = el('output', { htmlFor: id }), why = el('small', { className: 'why', hidden: true, id: id + 'w' });
      const inp = list ? el('select', { id }) : el('input', { id, type: 'range' }); inp.setAttribute('aria-describedby', `${id}h ${id}w`); inp.disabled = true;
      const e = el('div', { className: 'c' }, el('div', { className: 'h' }, lab, list ? '' : out), inp, el('small', { id: id + 'h', textContent: help }), why), x = { p, e, inp, lab, out, why, list, name, opts: null, busy: false, next: null }; c.set(p, x);
      inp.addEventListener('input', () => put(x, +inp.value)); inp.addEventListener('pointerdown', () => { held = x; }); for (const t of ['pointerup', 'pointercancel', 'blur', 'change']) inp.addEventListener(t, () => { if (held === x) held = null; });
      return e;
    };
    const steps = [], same = {};
    const special = {
      MOVES: () => el('div', { className: 'moves' }, ...MOVES.map((h, s) => { const m = el('div', { className: 'move' }, el('h4', { textContent: MOVE_NAME[s] }), el('small', { textContent: h, className: 'dim' }), el('div', { className: 'pair' }, box(mod(s), '', 'Changes'), box(mod(s) + 1, '', 'Amount')));
        if (s === 1 || s === 7) { const b = el('button', { type: 'button', disabled: true }); b.onclick = () => { if (state) act(5, s, state.same & (s === 7 ? 2 : 1) ? 0 : 1); }; same[s] = b; m.append(b); } return m; })),
      DRUMS: () => el('div', { className: 'moves four' }, ...DRUMS.map((n, d) => { const s = steps[d] = el('div', { className: 'steps' }); s.setAttribute('aria-hidden', 'true'); return el('div', { className: 'move' }, el('h4', { textContent: n }), s, box(P.D0 + 3 * d, 'How many hits.', 'Hits'), box(P.D0 + 3 * d + 1, 'Over how many steps.', 'Out of'), box(P.D0 + 3 * d + 2, 'Moved along by so many.', 'Turn')); })),
    };
    const go = el('button', { type: 'button', className: 'main', textContent: o.word }), pick = el('select', { disabled: true }), save = el('button', { type: 'button', textContent: 'Save', disabled: true }), back = el('button', { type: 'button', textContent: 'Undo', disabled: true }), on = el('button', { type: 'button', textContent: 'Sound on', disabled: true });
    pick.setAttribute('aria-label', 'Built-in sound'); on.setAttribute('aria-pressed', 'false');
    const ways = ['Wand', 'Hand', 'Mini'].map((n, m) => { const b = el('button', { type: 'button', textContent: n, disabled: true }); b.setAttribute('aria-pressed', 'false'); b.onclick = () => act(2, m); return b; }), set = el('div', { className: 'set' }, ...ways); set.setAttribute('role', 'group'); set.setAttribute('aria-label', 'How to play');
    const st = el('p', { className: 'state' }); st.setAttribute('role', 'status'); const say = (t, bad) => { if (st.textContent !== t) st.textContent = t; st.classList.toggle('bad', !!bad); };
    const nav = el('nav'); nav.setAttribute('aria-label', 'Kinds of controls'); const body = G.map(([n, cards], g) => { const h = `tcg${g}`; nav.append(el('a', { href: '#' + h, textContent: n }));
      return el('section', {}, el('h2', { id: h, textContent: n }), el('div', { className: 'cards' }, ...cards.map(([t, about, list]) => el('div', { className: typeof list === 'string' ? 'card wide' : 'card' }, el('h3', { textContent: t }), el('p', { textContent: about }), el('p', { className: 'why', hidden: true }), ...(typeof list === 'string' ? [special[list]()] : list.map(([p, help, name]) => box(at(p), help, name))))))); });
    root.classList.add('tc'); root.append(el('div', { className: 'bar' }, go, pick, set, on, el('span', { className: 'grow' }), back, save), st, nav, ...body);
    go.onclick = () => o.start(); on.onclick = () => state && act(3, state.playing ? 0 : 1); save.onclick = async () => { const r = await act(4); say(r?.[2] === 0 ? 'Saved on the FM-1.' : 'It could not be saved.', r?.[2] !== 0); };
    pick.onchange = () => { keepWas(); act(1, +pick.value); };
    back.onclick = async () => { const w = undo.pop(); if (!w || undoing) return; undoing = back.disabled = true; try { if (w.sound !== state.sound) await act(1, w.sound, 0, true); let now = await dump(); if (now[P.TRACK] !== w.vals[P.TRACK]) { /* (a genre writes many settings as it comes and goes: that first, then the rest) */ for (const p of [P.THROW, P.TRACK]) await ask(0x1F, 0, p, ...u14(w.vals[p])); await new Promise(r => setTimeout(r, 80)); now = await dump(); } await Promise.all([...c.keys()].filter(p => p !== P.KEPT && now[p] !== w.vals[p]).map(p => ask(0x1F, 0, p, ...u14(w.vals[p])))); await look(); } finally { undoing = false; back.disabled = !live || !undo.length; } };
    /* ---- the values */
    const u14 = v => [v + 8192 & 127, v + 8192 >> 7], s14 = (b, i) => (b[i] | b[i + 1] << 7) - 8192;
    const keepWas = p => { const l = undo.at(-1), t = performance.now(); if (p !== undefined && l && l.p === p && t - l.t < 1500) { l.t = t; return; } undo.push({ p, t, sound: state.sound, vals: vals.slice() }); if (undo.length > 50) undo.shift(); back.disabled = undoing; };
    const act = async (...b) => { if (!live) return null; const r = await ask(0x1F, ...b.slice(0, 3).map(x => x ?? 0)); if (r && !r[1]) say('The FM-1 is being tested by a computer. Try again when that is done.', true); if (!b[3]) look(); return r; };
    const put = async (x, v) => { if (!live) return; if (x.next === null && !x.busy) keepWas(x.p); x.next = v; if (x.busy) return; x.busy = true; while (x.next !== null) { const w = x.next; x.next = null; await ask(0x1F, 0, x.p, ...u14(w)); const t = await ask(0x14, x.p); if (t) text(x, t); } x.busy = false; look(); };
    const text = (x, b) => { const [name, v, why] = strings(b, 5), lo = s14(b, 1), hi = s14(b, 3); x.lab.textContent = x.name ?? nice(name); if (!x.list) { x.inp.min = lo; x.inp.max = hi; } x.out.textContent = val(v); if (!x.list) x.inp.setAttribute('aria-valuetext', val(v)); const y = why ? why === 'THE ARP IS OFF' && (x.p === P.ATMP || x.p === P.ASWG) ? 'Start the arpeggio or the drums first' : WHY[why] ?? nice(why) : ''; if (x.why.textContent !== y) x.why.textContent = y; x.e.classList.toggle('idle', !!y); once(x.e.closest('.card')); };
    /* the same reason for most of a card is said once, at its top */
    const once = card => { const w = [...card.querySelectorAll('.c .why')], n = {}; for (const e of w) if (e.textContent) n[e.textContent] = (n[e.textContent] ?? 0) + 1; const top = Object.keys(n).find(t => n[t] > w.length / 2) ?? '', all = card.querySelector(':scope > .why'); if (all.textContent !== top) all.textContent = top; all.hidden = !top; for (const e of w) e.hidden = !e.textContent || e.textContent === top; };
    const options = (x, names) => { const t = names.join(); if (x.opts === t) return; x.opts = t; x.inp.replaceChildren(...names.map((n, i) => el('option', { value: i, textContent: word(n) }))); };
    const show = () => { for (const [p, x] of c) if (vals[p] !== undefined && held !== x && !x.busy && +x.inp.value !== vals[p]) x.inp.value = vals[p];
      for (let d = 0; d < 4; d++) { const h = vals[P.D0 + 3 * d], n = vals[P.D0 + 3 * d + 1], t = vals[P.D0 + 3 * d + 2]; steps[d].replaceChildren(...Array.from({ length: n || 0 }, (_, i) => el('i', { className: ((i + n - t % n) % n) * h % n < h ? 'on' : '' }))); } };
    const dump = async () => { const b = await ask(0x12), v = []; for (let i = 0; i + 1 < b.length; i += 2) v.push(s14(b, i)); return v; };
    const status = b => { state = { sound: b[2], mode: b[1], playing: !!(b[3] & 1), dirty: !!(b[3] & 2), tested: !!(b[3] & 16), same: b[13] };
      if (+pick.value !== state.sound) pick.value = state.sound; ways.forEach((w, m) => w.setAttribute('aria-pressed', String(m === state.mode))); on.setAttribute('aria-pressed', String(state.playing)); on.textContent = state.playing ? 'Sound on' : 'Sound off'; save.textContent = state.dirty ? 'Save changes' : 'Saved'; save.disabled = !live || !state.dirty;
      for (const s of [1, 7]) same[s].textContent = state.same & (s === 7 ? 2 : 1) ? 'Left does the same as right' : 'Left does the opposite of right'; };
    let looking = false;
    async function look() {              // what has changed, there or here: its value, and then how everything reads (one control can grey another)
      if (looking || !live) return; looking = true;
      try { const was = state ? `${state.mode}.${state.sound}` : ''; status(await ask(0x11)); const v = await dump(), moved = v.some((a, i) => a !== vals[i]) || was !== `${state.mode}.${state.sound}`, voices = [P.VOICE, P.V2].some(p => v[p] !== vals[p]); vals = v; show(); if (moved) { for (const p of c.keys()) stale.add(p); if (voices) names(); } } finally { looking = false; }
      if (stale.size) for (const p of [...stale]) { stale.delete(p); ask(0x14, p).then(b => { const x = c.get(p); if (!x.busy) text(x, b); }); }
    }
    const names = () => { for (const x of c.values()) if (x.list && (x.opts === null || x.p === P.WTO || x.p >= P.M0 && x.p < P.M0 + 18)) ask(0x1F, 6, x.p).then(b => { options(x, strings(b, 3)); if (vals[x.p] !== undefined) x.inp.value = vals[x.p]; }); };
    const able = y => { for (const x of c.values()) x.inp.disabled = !y; for (const b of [pick, on, ...ways, ...Object.values(same)]) b.disabled = !y; if (!y) save.disabled = back.disabled = true; go.hidden = y; };
    async function begin() {             // somebody is there: their sounds, their names, their values
      if (live) return; live = true; gone = false; vals = []; state = null; undo = []; away = performance.now(); wait.clear(); queue.length = 0;
      const s = await Promise.race([ask(0x1F, 7), new Promise(r => setTimeout(r, 2500))]); if (!s) { end(); say('This FM-1 has an older ThereWolf, without this page. Install version 0.9.0 or later first.', true); return false; }
      sounds = strings(s, 2); pick.replaceChildren(...sounds.map((n, i) => el('option', { value: i, textContent: nice(n) }))); able(true); names(); await look(); say('Connected. Change it here or on the FM-1: each follows the other.'); return true;
    }
    function end(t) { live = false; held = null; wait.clear(); queue.length = 0; able(false); if (t) say(t, true); }
    setInterval(() => { if (!live) return; const t = performance.now(); for (const [k, q] of wait) if (t - q.t > 400) { wait.delete(k); if (++q.n < 8 || q.b[0] !== 0x1F || q.b[1] < 6) queue.unshift(q); } pump(); if (wait.size + queue.length && t - away > 3000 && !gone) { gone = true; end('The FM-1 stopped answering. Is it still plugged in?'); o.lost?.(); } }, 100);
    setInterval(() => { if (live && document.visibilityState === 'visible' && !queue.length) look(); }, 250);
    if (o.snap) { const s = o.snap; for (const [p, l] of Object.entries(s.lists)) if (c.has(+p)) options(c.get(+p), l); sounds = s.sounds; pick.replaceChildren(...sounds.map((n, i) => el('option', { value: i, textContent: nice(n) }))); status(s.state); for (const [p, b] of Object.entries(s.texts)) if (c.has(+p)) text(c.get(+p), b); vals = s.vals; show(); }
    say(o.hint ?? '');
    return { heard, begin, end, say, get live() { return live; }, shown: () => [...c.keys()] };
  }
  return { panel, P };
})();
if (typeof module !== 'undefined') module.exports = CONTROLS;
