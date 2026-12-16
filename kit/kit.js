/*! plainkit kit.js: opt-in behaviours. No dependencies.
 *
 * Load it in <head> WITHOUT defer:  <script src="kit/kit.js"></script>
 * It sets the saved theme on <html> before the first paint (no flash), then
 * wires everything else up once the DOM is ready. Every behaviour is opt-in
 * through an attribute; pages without those attributes are untouched.
 *
 *   [data-pick="theme|palette|density"]   select, radios or buttons that set <html data-*>, remembered
 *   pre[data-copy]                        adds a Copy button (data-copy="name" labels it)
 *   [data-copy-target="#id"]              a button that copies another element's text
 *   nav[data-toc]                         filled with links to the article's h2/h3, highlights the current one
 *   nav[data-current]                     marks the link to this page with aria-current="page"
 *   table[data-src="file.json"]           fills <tbody> from JSON using th[data-key] (+ data-format)
 *   table[data-sortable]                  column headers become sort buttons with aria-sort
 *   [data-filter="#table-or-list"]        input/select that filters rows; data-column limits it to one column
 *   [data-open="#dialog"], [data-close]   open/close a <dialog> as a modal
 *   form[data-validate]                   accessible inline errors + error summary; data-done="#id" for static demos
 */
(() => {
  'use strict';

  const root = document.documentElement;
  root.classList.add('js');

  const KEY = 'plainkit:';
  const PREFS = ['theme', 'palette', 'density'];
  const store = {
    get: (k) => { try { return localStorage.getItem(KEY + k); } catch { return null; } },
    set: (k, v) => { try { v ? localStorage.setItem(KEY + k, v) : localStorage.removeItem(KEY + k); } catch { /* private mode */ } },
  };

  /* 1. Preferences: applied immediately, before <body> exists. ------------- */
  const authored = {};
  for (const p of PREFS) {
    authored[p] = root.getAttribute('data-' + p) || '';
    const saved = store.get(p);
    if (saved !== null) setPref(p, saved, false);
  }

  function setPref(name, value, save = true) {
    const v = value || authored[name];
    v ? root.setAttribute('data-' + name, v) : root.removeAttribute('data-' + name);
    if (save) store.set(name, value);
    syncPickers(name);
  }

  function syncPickers(name) {
    if (!document.body) return;
    const current = store.get(name) ?? '';
    for (const el of document.querySelectorAll(`[data-pick="${name}"]`)) {
      if (el.matches('select')) el.value = current;
      else if (el.matches('input[type="radio"]')) el.checked = el.value === current;
      else if (el.matches('button')) el.setAttribute('aria-pressed', String(el.value === current));
    }
  }

  /* Helpers ----------------------------------------------------------------- */
  const $ = (sel, ctx = document) => ctx.querySelector(sel);
  const $$ = (sel, ctx = document) => [...ctx.querySelectorAll(sel)];
  const onReady = (fn) => document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', fn, { once: true }) : fn();
  const slug = (s) => s.toLowerCase().trim().replace(/[^\w\s-]/g, '').replace(/\s+/g, '-').slice(0, 60) || 'section';

  let live;
  function announce(msg) {
    if (!live) {
      live = document.createElement('div');
      live.className = 'visually-hidden';
      live.setAttribute('role', 'status');
      document.body.append(live);
    }
    live.textContent = '';
    setTimeout(() => { live.textContent = msg; }, 60);
  }

  onReady(() => {
    initPickers();
    initCopy();
    initScrollablePre();
    initCurrent();
    initToc();
    $$('table[data-src]').forEach(loadTable);
    $$('table[data-sortable]').forEach(initSort);
    initFilters();
    initDialogs();
    $$('form[data-validate]').forEach(initValidation);
  });

  /* 2. Pickers -------------------------------------------------------------- */
  function initPickers() {
    for (const p of PREFS) syncPickers(p);
    document.addEventListener('change', (e) => {
      const el = e.target.closest('select[data-pick], input[data-pick]');
      if (el) setPref(el.dataset.pick, el.value);
    });
    document.addEventListener('click', (e) => {
      const el = e.target.closest('button[data-pick]');
      if (el) setPref(el.dataset.pick, el.value);
    });
    // A form reset puts radios back to their markup state; re-sync them with the saved choice.
    document.addEventListener('reset', () => setTimeout(() => PREFS.forEach(syncPickers)));
    window.addEventListener('storage', (e) => {
      const name = e.key?.startsWith(KEY) && e.key.slice(KEY.length);
      if (PREFS.includes(name)) setPref(name, e.newValue || '', false);
    });
  }

  /* 3. Copy ----------------------------------------------------------------- */
  function initCopy() {
    for (const pre of $$('pre[data-copy]')) {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'copy-button secondary';
      btn.textContent = 'Copy';
      btn.setAttribute('aria-label', 'Copy ' + (pre.dataset.copy || 'code'));
      btn.addEventListener('click', () => copy((pre.querySelector('code') || pre).textContent, btn));
      pre.append(btn);
    }
    document.addEventListener('click', (e) => {
      const btn = e.target.closest('[data-copy-target]');
      const src = btn && $(btn.dataset.copyTarget);
      if (src) copy('value' in src ? src.value : src.textContent, btn);
    });
  }

  async function copy(text, btn) {
    let ok = false;
    try { await navigator.clipboard.writeText(text); ok = true; } catch {
      const ta = Object.assign(document.createElement('textarea'), { value: text });
      ta.style.cssText = 'position:fixed;opacity:0';
      document.body.append(ta); ta.select();
      try { ok = document.execCommand('copy'); } catch { /* give up */ }
      ta.remove();
    }
    const label = btn.textContent;
    btn.textContent = ok ? 'Copied' : 'Copy failed';
    announce(ok ? 'Copied to clipboard' : 'Copy failed. Select the text and copy it manually.');
    setTimeout(() => { btn.textContent = label === 'Copied' ? 'Copy' : label; }, 2000);
  }

  /* Scrollable code blocks must be reachable by keyboard (WCAG 2.1.1). */
  function initScrollablePre() {
    for (const pre of $$('pre:not([tabindex])')) {
      if (pre.scrollWidth > pre.clientWidth + 1) pre.tabIndex = 0;
    }
  }

  /* 4. Current page --------------------------------------------------------- */
  function initCurrent() {
    const here = location.pathname.replace(/index\.html$/, '');
    for (const nav of $$('nav[data-current]')) {
      if ($('[aria-current]', nav)) continue;
      const a = $$('a[href]', nav).find((a) => new URL(a.href).pathname.replace(/index\.html$/, '') === here);
      if (a) a.setAttribute('aria-current', 'page');
    }
  }

  /* 5. Table of contents ---------------------------------------------------- */
  function initToc() {
    for (const nav of $$('nav[data-toc]')) {
      const scope = $(nav.dataset.toc || 'main article') || $('main');
      const heads = scope ? $$('h2, h3', scope).filter((h) => !h.closest('nav, aside, .card, dialog')) : [];
      if (!heads.length) { nav.hidden = true; continue; }
      if (!nav.hasAttribute('aria-label') && !nav.hasAttribute('aria-labelledby')) nav.setAttribute('aria-label', 'On this page');

      let list = $('ul, ol', nav);
      const links = new Map();
      if (!list) {
        list = document.createElement('ul');
        let parent = list, lastH2Item = null;
        for (const h of heads) {
          if (!h.id) { let id = slug(h.textContent), n = 2; while (document.getElementById(id)) id = `${slug(h.textContent)}-${n++}`; h.id = id; }
          const li = document.createElement('li');
          const a = Object.assign(document.createElement('a'), { href: '#' + h.id, textContent: h.textContent.trim() });
          li.append(a);
          if (h.tagName === 'H3' && lastH2Item) {
            let sub = $('ul', lastH2Item);
            if (!sub) { sub = document.createElement('ul'); lastH2Item.append(sub); }
            parent = sub;
          } else { parent = list; lastH2Item = li; }
          parent.append(li);
          links.set(h, a);
        }
        nav.append(list);
      } else {
        for (const a of $$('a[href^="#"]', nav)) { const h = document.getElementById(decodeURIComponent(a.hash.slice(1))); if (h) links.set(h, a); }
      }

      // Highlight the section being read.
      if (!('IntersectionObserver' in window)) continue;
      const visible = new Set();
      const io = new IntersectionObserver((entries) => {
        for (const en of entries) en.isIntersecting ? visible.add(en.target) : visible.delete(en.target);
        const first = heads.find((h) => visible.has(h));
        if (!first) return;
        for (const a of links.values()) a.removeAttribute('aria-current');
        links.get(first)?.setAttribute('aria-current', 'location');
      }, { rootMargin: '0px 0px -65% 0px' });
      links.forEach((_, h) => io.observe(h));
    }
  }

  /* 6. Tables from JSON ----------------------------------------------------- */
  const TONES = { ok: /^(ok|success|succeeded|passed|healthy|up|done|active)$/i, warn: /^(warn|warning|running|pending|degraded|queued|paused)$/i, bad: /^(bad|fail|failed|error|down|critical|cancelled)$/i };
  const dateFmt = new Intl.DateTimeFormat(undefined, { dateStyle: 'medium', timeStyle: 'short' });
  const numFmt = new Intl.NumberFormat();

  function formatCell(td, value, format) {
    if (value === null || value === undefined || value === '') { td.textContent = '—'; return; }
    switch (format) {
      case 'badge': {
        const span = Object.assign(document.createElement('span'), { className: 'badge', textContent: value });
        const tone = Object.keys(TONES).find((t) => TONES[t].test(String(value)));
        if (tone) span.dataset.tone = tone;
        td.append(span); td.dataset.value = value; break;
      }
      case 'date': {
        const d = new Date(value);
        const t = Object.assign(document.createElement('time'), { dateTime: d.toISOString(), textContent: dateFmt.format(d) });
        td.append(t); td.dataset.value = d.getTime(); break;
      }
      case 'duration': {
        const s = Number(value);
        td.textContent = s >= 60 ? `${Math.floor(s / 60)}m ${String(Math.round(s % 60)).padStart(2, '0')}s` : `${s}s`;
        td.dataset.value = s; break;
      }
      case 'number': td.textContent = numFmt.format(value); td.dataset.value = value; break;
      case 'code': td.append(Object.assign(document.createElement('code'), { textContent: value })); break;
      default: td.textContent = value;
    }
  }

  async function loadTable(table) {
    const cols = $$('thead th', table).map((th) => ({ key: th.dataset.key, format: th.dataset.format, num: th.hasAttribute('data-num') }));
    const tbody = table.tBodies[0] || table.createTBody();
    const message = (text) => {
      tbody.replaceChildren();
      const td = tbody.insertRow().insertCell();
      td.colSpan = cols.length; td.textContent = text;
    };
    table.setAttribute('aria-busy', 'true');
    if (!tbody.rows.length) message('Loading…');
    try {
      const res = await fetch(table.dataset.src);
      if (!res.ok) throw new Error(`${res.status} ${res.statusText}`);
      const json = await res.json();
      const rows = Array.isArray(json) ? json : json.rows || [];
      tbody.replaceChildren();
      for (const row of rows) {
        const tr = tbody.insertRow();
        for (const c of cols) {
          const td = tr.insertCell();
          if (c.num) td.dataset.num = '';
          formatCell(td, c.key ? row[c.key] : '', c.format);
        }
      }
      if (!rows.length) message('No rows.');
    } catch (err) {
      message(`Couldn't load ${table.dataset.src} (${err.message}). Pages that fetch data must be served over http, not opened as files.`);
    } finally {
      table.removeAttribute('aria-busy');
      table.dispatchEvent(new CustomEvent('kit:loaded', { bubbles: true }));
    }
  }

  /* 7. Sortable tables ------------------------------------------------------ */
  function cellValue(tr, i) {
    const td = tr.cells[i];
    if (!td) return '';
    return td.dataset.value ?? td.textContent.trim();
  }
  function initSort(table) {
    const ths = $$('thead th', table);
    ths.forEach((th, i) => {
      if (th.hasAttribute('data-nosort')) return;
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.dataset.sort = '';
      btn.append(...th.childNodes);
      th.append(btn);
      btn.addEventListener('click', () => {
        const dir = th.getAttribute('aria-sort') === 'ascending' ? 'descending' : 'ascending';
        ths.forEach((h) => h.removeAttribute('aria-sort'));
        th.setAttribute('aria-sort', dir);
        const tbody = table.tBodies[0];
        const rows = [...tbody.rows];
        const vals = rows.map((r) => cellValue(r, i));
        const toNum = (v) => Number(String(v).replace(/[,%\s]/g, ''));
        const numeric = vals.every((v) => v === '' || v === '—' || !isNaN(toNum(v)));
        const key = (v) => numeric ? toNum(v) || 0 : String(v);
        const coll = new Intl.Collator(undefined, { numeric: true, sensitivity: 'base' });
        rows.map((r, n) => [r, key(vals[n])])
          .sort(([, a], [, b]) => (numeric ? a - b : coll.compare(a, b)) * (dir === 'ascending' ? 1 : -1))
          .forEach(([r]) => tbody.append(r));
        announce(`Sorted by ${btn.textContent.trim()}, ${dir}`);
      });
    });
  }

  /* 8. Filters -------------------------------------------------------------- */
  function initFilters() {
    const controls = $$('[data-filter]');
    if (!controls.length) return;
    const targets = new Map();
    for (const c of controls) {
      const t = $(c.dataset.filter);
      if (!t) continue;
      if (!targets.has(t)) targets.set(t, []);
      targets.get(t).push(c);
    }
    let timer;
    const run = (target, speak) => {
      const ctrls = targets.get(target);
      const isTable = target.matches('table');
      const items = isTable ? [...target.tBodies[0]?.rows || []].filter((r) => r.cells.length > 1 || !r.cells[0]?.colSpan || r.cells[0].colSpan === 1) : [...target.children];
      const keys = isTable ? $$('thead th', target).map((th) => th.dataset.key || th.textContent.trim().toLowerCase()) : [];
      let shown = 0;
      for (const item of items) {
        const pass = ctrls.every((c) => {
          const q = c.value.trim().toLowerCase();
          if (!q) return true;
          const col = c.dataset.column;
          if (isTable && col) {
            const i = isNaN(col) ? keys.indexOf(col) : Number(col);
            const cell = item.cells[i];
            const text = (cell?.dataset.value ?? cell?.textContent ?? '').toString().toLowerCase();
            return c.matches('select') ? text === q : text.includes(q);
          }
          return item.textContent.toLowerCase().includes(q);
        });
        item.hidden = !pass;
        if (pass) shown++;
      }
      if (speak) {
        clearTimeout(timer);
        timer = setTimeout(() => announce(`${shown} of ${items.length} ${isTable ? 'rows' : 'items'} shown`), 400);
      }
    };
    for (const [t, ctrls] of targets) {
      ctrls.forEach((c) => c.addEventListener('input', () => run(t, true)));
      t.addEventListener('kit:loaded', () => run(t, false));
      run(t, false);
    }
  }

  /* 9. Dialogs -------------------------------------------------------------- */
  function initDialogs() {
    document.addEventListener('click', (e) => {
      const opener = e.target.closest('[data-open]');
      if (opener) { const d = $(opener.dataset.open); if (d?.showModal) { e.preventDefault(); d.showModal(); } return; }
      const closer = e.target.closest('[data-close]');
      if (closer) closer.closest('dialog')?.close(closer.value || '');
    });
  }

  /* 10. Form validation ----------------------------------------------------- */
  function initValidation(form) {
    form.noValidate = true;
    const summary = $('[data-error-summary]', form);
    let submitted = false;

    const errorFor = (el) => {
      const grouped = el.type === 'radio' || (el.type === 'checkbox' && el.name && form.elements[el.name]?.length > 1);
      const base = grouped ? el.name : el.id || el.name;
      const id = base + '-error';
      let err = document.getElementById(id);
      if (!err) {
        err = Object.assign(document.createElement('p'), { id, className: 'error' });
        const group = el.type === 'radio' ? el.closest('fieldset') : null;
        if (group) group.append(err);
        else {
          let after = el;
          while (after.nextElementSibling?.matches('small, .hint')) after = after.nextElementSibling;
          after.after(err);
        }
      }
      const ids = new Set((el.getAttribute('aria-describedby') || '').split(/\s+/).filter(Boolean));
      ids.add(id);
      el.setAttribute('aria-describedby', [...ids].join(' '));
      return err;
    };

    const check = (el) => {
      const valid = el.checkValidity();
      const group = el.type === 'radio' && el.name ? $$(`input[type="radio"][name="${CSS.escape(el.name)}"]`, form) : [el];
      const err = errorFor(el);
      group.forEach((g) => valid ? g.removeAttribute('aria-invalid') : g.setAttribute('aria-invalid', 'true'));
      if (group.length > 1) group.forEach((g) => g.setAttribute('aria-describedby', el.getAttribute('aria-describedby')));
      err.textContent = valid ? '' : (el.dataset.error || el.validationMessage);
      return valid;
    };

    const fields = () => [...form.elements].filter((el) => el.willValidate && !el.matches('button, [type="submit"], [type="reset"]'));

    form.addEventListener('submit', (e) => {
      submitted = true;
      const seen = new Set();
      const invalid = fields().filter((el) => {
        if (el.type === 'radio') { if (seen.has(el.name)) return false; seen.add(el.name); }
        return !check(el);
      });
      if (invalid.length) {
        e.preventDefault();
        if (summary) {
          summary.hidden = false;
          summary.tabIndex = -1;
          const h = Object.assign(document.createElement('h2'), { textContent: invalid.length === 1 ? 'There is 1 problem' : `There are ${invalid.length} problems` });
          const ul = document.createElement('ul');
          for (const el of invalid) {
            const li = document.createElement('li');
            const a = Object.assign(document.createElement('a'), { href: '#' + (el.id || ''), textContent: errorFor(el).textContent || el.validationMessage });
            const legend = el.closest('fieldset')?.querySelector('legend');
            const label = ((el.type === 'radio' ? legend : el.labels?.[0]) || legend)?.textContent.trim().replace(/\s*\*$/, '');
            if (label) a.prepend(label + ': ');
            a.addEventListener('click', (ev) => { ev.preventDefault(); el.focus(); });
            li.append(a); ul.append(li);
          }
          summary.replaceChildren(h, ul);
          summary.focus();
        } else invalid[0].focus();
        return;
      }
      if (summary) summary.hidden = true;
      const done = form.dataset.done && $(form.dataset.done);
      if (done) {
        e.preventDefault();
        done.hidden = false;
        done.tabIndex = -1;
        done.focus();
      }
    });

    form.addEventListener('input', (e) => { if (submitted && e.target.willValidate) check(e.target); });
    form.addEventListener('change', (e) => { if (submitted && e.target.willValidate) check(e.target); });
    form.addEventListener('reset', () => {
      submitted = false;
      if (summary) summary.hidden = true;
      for (const el of fields()) el.removeAttribute('aria-invalid');
      $$('.error', form).forEach((p) => { p.textContent = ''; });
    });
  }
})();
