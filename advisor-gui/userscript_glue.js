// ---- Digit Party advisor: page glue (reads the board from digit.party, shows the advisor's pick; never clicks anything) ----
(function () {
  const MAX_MS = 12000;          // per-move time cap of the search (it usually stops much sooner)
  let enabled = true, token = 0, lastKey = '', timer = null, worker = null;
  // the engine runs in a background worker (WORKER_SRC is added by build_userscript.py), so the page never freezes during the long exact endgame calculation
  const workerURL = URL.createObjectURL(new Blob([WORKER_SRC], { type: 'text/javascript' }));
  function stopWorker() { if (worker) { worker.terminate(); worker = null; } }

  const css = document.createElement('style');
  css.textContent =
    '[data-dpa="best"]{outline:6px solid rgba(20,150,70,.95)!important;outline-offset:-6px!important;}' +
    '[data-dpa="alt"]{outline:4px dashed rgba(235,150,0,.95)!important;outline-offset:-4px!important;}' +
    '#dpa-panel{position:fixed;top:8px;left:8px;z-index:2147483647;max-width:270px;padding:8px 10px;' +
    'font:13px/1.35 system-ui,sans-serif;color:#222;background:rgba(255,255,255,.94);border:1px solid #bbb;' +
    'border-radius:8px;box-shadow:0 1px 6px rgba(0,0,0,.2);pointer-events:none;white-space:pre-line}';
  document.head.appendChild(css);
  const panel = document.createElement('div'); panel.id = 'dpa-panel'; document.body.appendChild(panel);

  const rc = (i) => 'row ' + (Math.floor(i / 5) + 1) + ', col ' + ((i % 5) + 1);

  function readState() {
    const cells = Array.from(document.querySelectorAll('[role="gridcell"]'));
    if (cells.length !== 25) return null;
    const board = new Array(25).fill(0), els = new Array(25);
    for (const c of cells) {
      const r = +c.getAttribute('aria-rowindex'), k = +c.getAttribute('aria-colindex');
      if (!(r >= 1 && r <= 5 && k >= 1 && k <= 5)) return null;
      const i = (r - 1) * 5 + (k - 1), label = c.getAttribute('aria-label') || '';
      const m = /^Digit (\d) placed/.exec(label);
      if (m) board[i] = +m[1]; else if (!/^Empty cell/.test(label)) return null;
      els[i] = c;
    }
    let cur = 0, nxt = 0;
    for (const s of document.querySelectorAll('.sr-only')) {
      const t = (s.textContent || '').trim(); let m;
      if ((m = /^Now:\s*(\d)/.exec(t))) cur = +m[1];
      else if ((m = /^Next:\s*(\d)/.exec(t))) nxt = +m[1];
    }
    return { board, els, cur, nxt };
  }

  function clearMarks() { document.querySelectorAll('[data-dpa]').forEach((e) => e.removeAttribute('data-dpa')); }

  function show(st, p, e) {
    clearMarks();
    const cand = [];
    for (let c = 0; c < 25; c++) if (!st.board[c] && p.Q && p.Q[c] > -1e8) cand.push(c);
    cand.sort((a, b) => p.Q[b] - p.Q[a]);
    if (!cand.length) return;
    const top = cand[0]; st.els[top].setAttribute('data-dpa', 'best');
    const lines = [];
    for (let j = 0; j < Math.min(3, cand.length); j++) {
      const c = cand[j], d = p.Q[c] - p.Q[top];
      if (j > 0 && d < -1.5) break;
      if (j > 0 && d > -0.35) st.els[c].setAttribute('data-dpa', 'alt');
      lines.push((j === 0 ? 'Play ' : 'or ') + rc(c) + (j ? '  (' + d.toFixed(2) + ')' : ''));
    }
    let status = p.book ? 'opening book' : p.exact ? 'exact' : p.done ? 'search done, ' + p.n + ' futures' : e === 7 ? 'estimate (' + p.n + ' futures); exact answer in about 30 s' : 'thinking... ' + p.n + ' futures';
    panel.textContent = 'Advisor: digit ' + st.cur + (st.nxt ? ', next ' + st.nxt : '') + '\n' + lines.join('\n') + '\n[' + status + ']';
  }

  async function run() {
    timer = null;
    if (!enabled) return;
    const st = readState();
    if (!st) { return; }
    const e = st.board.filter((x) => !x).length;
    if (e === 0 || !st.cur) { stopWorker(); clearMarks(); panel.textContent = 'Advisor: game over'; lastKey = ''; return; }
    if (e > 1 && !st.nxt) return;                  // next digit not on the page yet
    const key = st.board.join('') + '|' + st.cur + '|' + (e === 1 ? 0 : st.nxt);
    if (key === lastKey) return;
    lastKey = key; const my = ++token; clearMarks(); panel.textContent = 'Advisor: thinking...';
    stopWorker();
    worker = new Worker(workerURL);
    worker.onmessage = (ev) => { const p = ev.data; if (my === token && p && p.Q) show(st, p, e); };
    worker.onerror = (err) => { if (my === token) panel.textContent = 'Advisor error: ' + (err.message || err); };
    worker.postMessage({ board: st.board, cur: st.cur, nxt: e === 1 ? 0 : st.nxt, opts: { maxMs: MAX_MS } });
  }

  function schedule() { if (timer) clearTimeout(timer); timer = setTimeout(run, 150); }

  new MutationObserver(schedule).observe(document.body, { subtree: true, childList: true, characterData: true, attributes: true, attributeFilter: ['aria-label'] });
  document.addEventListener('keydown', (ev) => {
    if (ev.key !== 'a' && ev.key !== 'A') return;
    if (ev.target && /^(INPUT|TEXTAREA|SELECT)$/.test(ev.target.tagName)) return;
    if (ev.metaKey || ev.ctrlKey || ev.altKey) return;
    enabled = !enabled; token++; stopWorker();
    if (enabled) { lastKey = ''; panel.style.display = ''; schedule(); } else { clearMarks(); panel.style.display = 'none'; }
  });
  schedule();
})();
