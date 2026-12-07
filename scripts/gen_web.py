#!/usr/bin/env python3
"""Generates web/index.html from config/form_generated.json and lang/web/en.toml.

    scripts/gen_web.py           # regenerate web/index.html
    scripts/gen_web.py --check   # exit 1 if web/index.html is out of date

Exits with 1 when the output is out of date (--check) or on any error.

The generated page is a single-file SPA: all CSS and JS inline, no external
resources, no libraries.  Every visible string is looked up in the language
catalog at run time (key → value from /api/lang/<code>); no literal English
text appears in the HTML.
"""
import argparse
import json
import os
import sys
import tomllib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# All catalog keys used by the web page (web.* from lang/web/en.toml).
# This list is the authoritative reference for check_i18n.py --usage.
# The first choice of a language select that may stay empty (the SMS language): the interface language is used then.
SAME_AS_INTERFACE = "config.sms.language.same.label"

WEB_KEYS = [
    "web.title",
    "web.tab.status",
    "web.tab.basics",
    "web.tab.school-time",
    "web.tab.advanced",
    "web.settings.advanced-note",
    "web.day.mon",
    "web.day.tue",
    "web.day.wed",
    "web.day.thu",
    "web.day.fri",
    "web.day.sat",
    "web.day.sun",
    "web.tab.contacts",
    "web.tab.secrets",
    "web.tab.files",
    "web.tab.log",
    "web.tab.backup",
    "web.status.wifi-mode",
    "web.status.address",
    "web.status.firmware",
    "web.status.time",
    "web.status.mode-off",
    "web.status.mode-ap",
    "web.status.mode-home",
    "web.status.restart",
    "web.status.wifi-off-btn",
    "web.status.wifi-extend-btn",
    "web.status.wifi-left",
    "web.status.minutes",
    "web.status.mode-connecting",
    "web.status.mode-failed",
    "web.form.save",
    "web.form.add",
    "web.form.remove",
    "web.form.saved",
    "web.form.error",
    "web.form.unsaved",
    "web.form.apply-restart",
    "web.form.apply-immediate",
    "web.form.true",
    "web.form.false",
    "web.form.confirm-remove",
    "web.files.path",
    "web.files.size",
    "web.files.delete",
    "web.files.download",
    "web.files.upload",
    "web.files.edit",
    "web.files.save",
    "web.files.cancel",
    "web.files.confirm-delete",
    "web.files.empty",
    "web.files.show-hidden",
    "web.files.remove-mac",
    "web.files.confirm-remove-mac",
    "web.files.removed-mac",
    "web.files.mac-folders-left",
    "web.files.unused-32",
    "web.files.rename",
    "web.files.new-folder",
    "web.files.prompt-rename",
    "web.files.prompt-folder",
    "web.files.uploading",
    "web.files.uploaded",
    "web.files.downloading",
    "web.files.too-long",
    "web.files.preview",
    "web.preview.close",
    "web.preview.loading",
    "web.preview.viewer",
    "web.preview.viewer-missing",
    "web.preview.prev",
    "web.preview.next",
    "web.preview.page",
    "web.preview.zoom-in",
    "web.preview.zoom-out",
    "web.preview.too-large",
    "web.preview.no-preview",
    "web.preview.pdf-failed",
    "web.preview.cut",
    "web.preview.type",
    "web.tab.write",
    "web.write.project",
    "web.write.document",
    "web.write.new-project",
    "web.write.new-document",
    "web.write.prompt-project",
    "web.write.prompt-document",
    "web.write.bad-name",
    "web.write.font",
    "web.write.font-sans",
    "web.write.font-serif",
    "web.write.font-mono",
    "web.write.preview",
    "web.write.edit",
    "web.write.save",
    "web.write.saving",
    "web.write.saved",
    "web.write.unsaved",
    "web.write.failed",
    "web.write.loading",
    "web.write.empty",
    "web.log.refresh",
    "web.log.whole",
    "web.log.empty",
    "web.log.clear",
    "web.log.confirm-clear",
    "web.backup.export",
    "web.backup.import",
    "web.backup.choose",
    "web.backup.restore",
    "web.backup.restored",
    "web.auth.title",
    "web.auth.password",
    "web.auth.enter",
    "web.auth.wrong",
    "web.auth.locked",
    "web.lang.label",
]

# Draftling variant: the file manager's preview. A plain string (not an f-string, so its braces are single),
# appended inside the page's script after the main code; its functions are hoisted, so fileRow calls them.
#
# Every file comes down through the same pieces as a download (/api/file?from=), then:
#   pictures   shown in grey and a little harder, multiplied onto the paper colour (CSS filter)
#   text       as it is, in the writer's font; Markdown as the Write tab's preview; the first 1 MB of a longer file
#   PDF        PDF.js from the firmware (/pdfjs/, loaded at the first PDF and kept by the browser), one page at a
#              time on a canvas, fitted to the width; Previous/Next, a tap on the left/right half, the arrow keys;
#              Larger/Smaller. Scripts in a PDF are not run (isEvalSupported: false). The last page seen is kept
#              per file in the browser (localStorage).
#   other      what the file is, and the Download button
PREVIEW_JS = r'''
// ---------- Preview (Draftling variant) ----------
var PV = { path: '', name: '', url: '', pdf: null, page: 1, zoom: 1, token: 0, rendering: false, pending: false };
var PV_IMAGE = /\.(jpe?g|png|gif|bmp|webp)$/i;
var PV_TEXT = /\.(txt|md|markdown|csv|log|toml|ini|json|ics|fountain|xml|html?|css|js|ya?ml|pos)$/i;
var PV_MD = /\.(md|markdown)$/i;
var PV_PDF = /\.pdf$/i;
var PV_LIMIT = { image: 12000000, pdf: 40000000 };
var PV_TEXT_SHOWN = 1048576;
var pdfJsLoading = null;

function pvKind(name) {
  if (PV_PDF.test(name)) return 'pdf';
  if (PV_IMAGE.test(name)) return 'image';
  if (PV_TEXT.test(name)) return 'text';
  return 'other';
}
function pvStatus(text) {
  var el = document.getElementById('pv-status');
  el.textContent = text || ''; el.hidden = !text;
}
function pvSize(n) {
  n = Number(n) || 0;
  if (n >= 1048576) return (n / 1048576).toFixed(1) + ' MB';
  if (n >= 1024) return Math.round(n / 1024) + ' KB';
  return n + ' B';
}
function pvMime(name) {
  var ext = (name.split('.').pop() || '').toLowerCase();
  if (ext === 'jpg' || ext === 'jpeg') return 'image/jpeg';
  if (ext === 'png' || ext === 'gif' || ext === 'bmp' || ext === 'webp') return 'image/' + ext;
  return 'application/octet-stream';
}
function pvMessage(body, text) {
  body.innerHTML = '';
  var p = document.createElement('p'); p.className = 'pv-info'; p.textContent = text;
  body.appendChild(p);
}
function pvInfo(body, name, size) {
  body.innerHTML = '';
  var info = document.createElement('div'); info.className = 'pv-info';
  [[t('web.files.path'), name], [t('web.files.size'), pvSize(size)],
   [t('web.preview.type'), (name.indexOf('.') > 0 ? name.split('.').pop() : '-').toUpperCase()]].forEach(function(row) {
    var line = document.createElement('div');
    var b = document.createElement('b'); b.textContent = row[0];
    line.appendChild(b); line.appendChild(document.createTextNode(' ' + row[1]));
    info.appendChild(line);
  });
  var note = document.createElement('p'); note.style.marginTop = '.6rem'; note.textContent = t('web.preview.no-preview');
  info.appendChild(note);
  body.appendChild(info);
}

// The file in pieces, as the download does; `limit` > 0 stops after that many bytes. Stops when the preview was
// closed or another file opened (the token changed).
function pvFetch(path, limit, token, onProgress) {
  var parts = [], got = 0, size = 0;
  function next() {
    if (token !== PV.token) return Promise.reject(new Error('cancelled'));
    return api('GET', '/api/file?path=' + encodeURIComponent(path) + '&from=' + got).then(filesOk).then(function(r) {
      size = parseInt(r.headers.get('X-File-Size') || '0', 10);
      return r.arrayBuffer().then(function(buf) {
        parts.push(buf); got += buf.byteLength;
        onProgress(got, size);
        if (buf.byteLength === 0 || got >= size || (limit > 0 && got >= limit)) return null;
        return next();
      });
    });
  }
  return next().then(function() { return { parts: parts, got: got, size: size }; });
}

function closePreview() {
  PV.token++;
  if (PV.pdf) { try { PV.pdf.destroy(); } catch (e) {} PV.pdf = null; }
  if (PV.url) { URL.revokeObjectURL(PV.url); PV.url = ''; }
  document.getElementById('pv-body').innerHTML = '';
  document.getElementById('pv-pdf-tools').hidden = true;
  document.getElementById('preview').hidden = true;
  pvStatus('');
}

function openPreview(path, name, size) {
  closePreview();
  var token = PV.token;
  PV.path = path; PV.name = name;
  var kind = pvKind(name);
  var box = document.getElementById('preview');
  var body = document.getElementById('pv-body');
  document.getElementById('pv-name').textContent = name + ' (' + pvSize(size) + ')';
  document.getElementById('pv-close').onclick = closePreview;
  document.getElementById('pv-download').onclick = function() { filesError(''); downloadFile(path, name); };
  box.hidden = false;
  if (box.scrollIntoView) box.scrollIntoView({ block: 'start', behavior: 'smooth' });
  if (kind === 'other') { pvInfo(body, name, size); return; }
  if (PV_LIMIT[kind] && Number(size) > PV_LIMIT[kind]) {
    pvMessage(body, t('web.preview.too-large').replace('{size}', pvSize(size)));
    return;
  }
  var ready = kind === 'pdf' ? loadPdfJs() : Promise.resolve();
  ready.then(function() {
    return pvFetch(path, kind === 'text' ? PV_TEXT_SHOWN : 0, token, function(got, total) {
      if (token === PV.token)
        pvStatus(t('web.preview.loading').replace('{name}', name).replace('{percent}', percent(got, total)));
    });
  }).then(function(res) {
    if (token !== PV.token) return;
    pvStatus('');
    if (kind === 'image') return pvImage(body, res.parts, name);
    if (kind === 'text') return pvText(body, res, name);
    return pvPdf(body, res.parts, token);
  }).catch(function(e) {
    if (token !== PV.token) return;
    pvStatus('');
    var why = e && e.message ? e.message : t('web.form.error');
    pvMessage(body, kind === 'pdf' ? t('web.preview.pdf-failed') + ': ' + why : t('web.form.error') + ': ' + why);
  });
}

function pvImage(body, parts, name) {
  PV.url = URL.createObjectURL(new Blob(parts, { type: pvMime(name) }));
  var img = new Image();
  img.alt = name;
  img.onerror = function() { pvMessage(body, t('web.preview.no-preview')); };
  img.src = PV.url;
  body.innerHTML = '';
  body.appendChild(img);
}

function pvText(body, res, name) {
  return new Blob(res.parts).text().then(function(text) {
    var font = localStorage.getItem('w_font') || 'sans';
    body.innerHTML = '';
    var el = document.createElement('div');
    if (PV_MD.test(name)) {
      el.className = 'w-preview font-' + font;
      el.innerHTML = renderMarkdown(text.replace(/\r\n/g, '\n'));   // every character escaped by renderMarkdown
    } else {
      el.className = 'pv-text font-' + font;
      el.textContent = text;
    }
    body.appendChild(el);
    if (res.got < res.size) {
      var cut = document.createElement('p'); cut.className = 'pv-info'; cut.style.marginTop = '.6rem';
      cut.textContent = t('web.preview.cut');
      body.appendChild(cut);
    }
  });
}

// ---- PDF ----
function pdfLib() { return window.pdfjsLib || window['pdfjs-dist/build/pdf']; }
function loadPdfJs() {
  if (pdfLib()) return Promise.resolve();
  if (pdfJsLoading) return pdfJsLoading;
  pvStatus(t('web.preview.viewer'));
  pdfJsLoading = new Promise(function(resolve, reject) {
    var s = document.createElement('script');
    s.src = '/pdfjs/pdf.min.js';
    s.onload = function() {
      var lib = pdfLib();
      if (!lib) { pdfJsLoading = null; reject(new Error(t('web.preview.viewer-missing'))); return; }
      lib.GlobalWorkerOptions.workerSrc = '/pdfjs/pdf.worker.min.js';
      resolve();
    };
    s.onerror = function() { pdfJsLoading = null; reject(new Error(t('web.preview.viewer-missing'))); };
    document.head.appendChild(s);
  });
  return pdfJsLoading;
}

function pvPdf(body, parts, token) {
  var total = 0;
  parts.forEach(function(p) { total += p.byteLength; });
  var data = new Uint8Array(total), at = 0;
  parts.forEach(function(p) { data.set(new Uint8Array(p), at); at += p.byteLength; });
  var task = pdfLib().getDocument({ data: data, isEvalSupported: false });
  return task.promise.then(function(pdf) {
    if (token !== PV.token) { pdf.destroy(); return; }
    PV.pdf = pdf;
    PV.zoom = 1;
    var kept = parseInt(localStorage.getItem('pv_page:' + PV.path) || '1', 10);
    PV.page = kept >= 1 && kept <= pdf.numPages ? kept : 1;
    body.innerHTML = '';
    var canvas = document.createElement('canvas');
    canvas.id = 'pv-canvas';
    canvas.addEventListener('click', function(ev) {
      var r = canvas.getBoundingClientRect();
      pvTurn(ev.clientX - r.left < r.width / 2 ? -1 : 1);
    });
    body.appendChild(canvas);
    document.getElementById('pv-pdf-tools').hidden = false;
    document.getElementById('pv-prev').onclick = function() { pvTurn(-1); };
    document.getElementById('pv-next').onclick = function() { pvTurn(1); };
    document.getElementById('pv-zoom-in').onclick = function() { PV.zoom = Math.min(4, PV.zoom * 1.25); pvRender(); };
    document.getElementById('pv-zoom-out').onclick = function() { PV.zoom = Math.max(0.5, PV.zoom / 1.25); pvRender(); };
    pvRender();
  });
}

function pvTurn(step) {
  if (!PV.pdf) return;
  var n = Math.max(1, Math.min(PV.pdf.numPages, PV.page + step));
  if (n === PV.page) return;
  PV.page = n;
  pvRender();
  document.getElementById('pv-body').scrollTop = 0;
}

// One page at a time; a turn asked for while a page is being drawn draws the newest page after it.
function pvRender() {
  if (!PV.pdf) return;
  if (PV.rendering) { PV.pending = true; return; }
  PV.rendering = true;
  var pdf = PV.pdf, n = PV.page;
  pdf.getPage(n).then(function(page) {
    var canvas = document.getElementById('pv-canvas');
    var body = document.getElementById('pv-body');
    if (!canvas || PV.pdf !== pdf) return;
    var base = page.getViewport({ scale: 1 });
    var width = Math.max(200, body.clientWidth - 26) * PV.zoom;
    var ratio = window.devicePixelRatio || 1;
    var viewport = page.getViewport({ scale: width / base.width * ratio });
    canvas.width = Math.floor(viewport.width);
    canvas.height = Math.floor(viewport.height);
    canvas.style.width = Math.floor(viewport.width / ratio) + 'px';
    canvas.style.maxWidth = PV.zoom > 1 ? 'none' : '100%';
    return page.render({ canvasContext: canvas.getContext('2d'), viewport: viewport }).promise.then(function() {
      document.getElementById('pv-page').textContent =
        t('web.preview.page').replace('{n}', n).replace('{total}', pdf.numPages);
      try { localStorage.setItem('pv_page:' + PV.path, String(n)); } catch (e) {}
    });
  }).catch(function(e) {
    pvStatus(t('web.preview.pdf-failed') + ': ' + (e && e.message ? e.message : ''));
  }).then(function() {
    PV.rendering = false;
    if (PV.pending) { PV.pending = false; pvRender(); }
  });
}

document.addEventListener('keydown', function(ev) {
  if (!PV.pdf || document.getElementById('preview').hidden) return;
  var tag = (ev.target && ev.target.tagName) || '';
  if (tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT') return;
  if (ev.key === 'ArrowRight' || ev.key === 'PageDown') { pvTurn(1); ev.preventDefault(); }
  else if (ev.key === 'ArrowLeft' || ev.key === 'PageUp') { pvTurn(-1); ev.preventDefault(); }
});
'''


def load_schema():
    path = os.path.join(ROOT, "config", "form_generated.json")
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def load_en_toml():
    path = os.path.join(ROOT, "lang", "web", "en.toml")
    with open(path, "rb") as f:
        data = tomllib.load(f)
    strings = data.get("strings", {})
    # flatten nested TOML table into dot-separated keys
    out = {}
    def flatten(d, prefix=""):
        for k, v in d.items():
            full = f"{prefix}{k}"
            if isinstance(v, dict):
                flatten(v, full + ".")
            else:
                out[full] = v
    flatten(strings)
    return out


def js_str(s):
    return "'" + s.replace("\\", "\\\\").replace("'", "\\'") + "'"


def settings_groups(schema):
    """The tabs of settings.toml (config/schema.toml [[group]]). A tab's id is also the id of its panel and its
    form, so it must not be the name of another tab; its words must be keys the page knows."""
    groups = schema["files"]["settings"].get("groups", [])
    fixed = {"status", "contacts", "secrets", "files", "log", "backup"}
    for g in groups:
        if g["id"] in fixed:
            raise ValueError(f"settings group `{g['id']}` has the name of another tab")
        for key in (g["label"], g["note"]):
            if key and key not in WEB_KEYS:
                raise ValueError(f"settings group `{g['id']}`: `{key}` is not in WEB_KEYS")
    return groups


def generate(schema, en_strings):
    form_json = json.dumps(schema, separators=(",", ":"))
    groups = settings_groups(schema)

    # Build inline CSS
    css = """\
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:system-ui,sans-serif;font-size:15px;background:#f5f5f5;color:#222}
#auth-overlay{display:flex;flex-direction:column;align-items:center;justify-content:center;
  min-height:100vh;gap:1rem;padding:2rem}
#auth-overlay h1{font-size:1.5rem}
#auth-form{display:flex;flex-direction:column;gap:.75rem;width:100%;max-width:320px}
#auth-form input{padding:.5rem;border:1px solid #ccc;border-radius:4px;font-size:1rem}
#auth-form button{padding:.5rem 1rem;background:#0057b7;color:#fff;border:none;
  border-radius:4px;cursor:pointer;font-size:1rem}
#auth-error{color:#c00;font-size:.9rem}
#app{display:none;flex-direction:column;min-height:100vh}
header{background:#0057b7;color:#fff;padding:.75rem 1rem;display:flex;
  align-items:center;gap:1rem}
header h1{font-size:1.1rem;flex:1}
header label{display:flex;align-items:center;gap:.4rem;font-size:.9rem}
header select{padding:.2rem .4rem;border-radius:4px;border:none;font-size:.9rem}
#tabs{display:flex;flex-wrap:wrap;gap:2px;background:#0046a0;padding:0 .5rem}
#tabs button{padding:.5rem .75rem;background:none;border:none;color:#aad0ff;
  cursor:pointer;font-size:.85rem;border-bottom:3px solid transparent}
#tabs button.active{color:#fff;border-bottom-color:#fff}
main{padding:1rem;max-width:860px;width:100%}
.panel{display:none}.panel.active{display:block}
fieldset{border:1px solid #ddd;border-radius:6px;padding:.75rem;margin-bottom:1rem}
legend{font-weight:600;padding:0 .5rem;color:#444}
.field{margin-bottom:.75rem}
.field label{display:block;font-size:.85rem;color:#555;margin-bottom:.2rem}
.field input,.field select,.field textarea{width:100%;padding:.4rem;border:1px solid #ccc;
  border-radius:4px;font-size:.9rem}
.field .hint{font-size:.78rem;color:#777;margin-top:.2rem}
.list-entry{border:1px solid #ddd;border-radius:6px;padding:.75rem;margin-bottom:.5rem;
  position:relative}
.list-entry .remove-btn{position:absolute;top:.4rem;right:.4rem;background:#c00;
  color:#fff;border:none;border-radius:4px;cursor:pointer;font-size:.8rem;padding:.2rem .5rem}
.form-actions{display:flex;align-items:center;gap:.75rem;margin-top:.5rem}
.form-actions button{padding:.4rem .9rem;border:none;border-radius:4px;cursor:pointer;
  font-size:.9rem}
.btn-primary{background:#0057b7;color:#fff}
.btn-secondary{background:#666;color:#fff}
.status-msg{font-size:.85rem;color:#080}
.status-err{font-size:.85rem;color:#c00}
table{width:100%;border-collapse:collapse;margin-bottom:.75rem}
th,td{padding:.4rem .6rem;text-align:left;border-bottom:1px solid #eee;font-size:.85rem}
th{background:#f0f0f0;font-weight:600}
.action-btn{padding:.2rem .5rem;border:none;border-radius:4px;cursor:pointer;
  font-size:.8rem;margin-right:.25rem}
.btn-del{background:#c00;color:#fff}
.btn-edit{background:#0057b7;color:#fff}
.btn-dl{background:#555;color:#fff}
pre{background:#222;color:#eee;padding:1rem;border-radius:6px;overflow:auto;
  font-size:.8rem;max-height:400px;white-space:pre-wrap}
#file-editor textarea{font-family:monospace;font-size:.85rem;min-height:200px;
  resize:vertical}
.dl-list{display:grid;gap:.75rem}
.dl-row{display:flex;gap:.5rem;font-size:.9rem}
.dl-label{color:#555;min-width:140px}
.dl-value{font-weight:500}
.note{font-size:.85rem;color:#555;margin-bottom:.75rem}
.field input[type=checkbox]{width:auto;margin:0 .3rem}
.days{display:flex;flex-wrap:wrap;gap:.3rem .8rem;margin-top:.25rem}
.day{display:inline-flex;align-items:center;gap:.25rem;font-size:.9rem;color:#222}
.entry-row{display:flex;flex-wrap:wrap;gap:.5rem 1rem;align-items:flex-end}
.entry-row .field{margin-bottom:0}
.entry-row .field input[type=time]{width:auto}
.list-entry.compact .field{margin-bottom:.5rem}
fieldset > .hint{font-size:.78rem;color:#777;margin-bottom:.5rem}
.list-entry.compact .remove-btn{position:static;margin-left:auto}
/* Draftling variant: the device's e-ink look. Black on white, no grey and no colour; outlined boxes with
   rounded corners; a button is raised by a one-pixel shadow like the device's tiles; what is chosen is
   inverted. Helvetica, the family of the device's own bitmap fonts. */
body{font-family:Helvetica,"Helvetica Neue",Arial,sans-serif;background:#fff;color:#000}
header{background:#000;color:#fff;border-bottom:2px solid #000}
header select{background:#fff;color:#000;border:1px solid #fff}
#tabs{background:#fff;border-bottom:2px solid #000;padding:.35rem .5rem;gap:.35rem}
#tabs button{color:#000;background:#fff;border:1px solid #000;border-radius:6px;box-shadow:1px 1px 0 #000;
  padding:.35rem .7rem;font-weight:700}
#tabs button.active{background:#000;color:#fff;box-shadow:none}
button,.action-btn,.form-actions button,.btn-primary,.btn-secondary,.btn-del,.btn-edit,.btn-dl,.btn-open,.btn-up,
.btn-ren,.list-entry .remove-btn,#auth-form button{background:#fff;color:#000;border:1px solid #000;
  border-radius:6px;box-shadow:1px 1px 0 #000;font-weight:700;cursor:pointer}
button:active,.action-btn:active{background:#000;color:#fff;box-shadow:none}
.btn-primary,#auth-form button{background:#000;color:#fff}
fieldset,.list-entry{border:1px solid #000;border-radius:8px}
legend{color:#000;font-weight:700}
.field label,.dl-label,.note,.day{color:#000}
.field .hint,fieldset > .hint{color:#000;opacity:1}
.field input,.field select,.field textarea,#auth-form input,select,input[type=text],input[type=password]{
  border:1px solid #000;border-radius:4px;background:#fff;color:#000}
input:focus,select:focus,textarea:focus{outline:2px solid #000;outline-offset:1px}
.status-msg{color:#000;font-weight:700}
.status-err,#auth-error{background:#000;color:#fff;padding:.3rem .6rem;border-radius:4px}
table{border:1px solid #000}
th{background:#000;color:#fff}
th,td{border-bottom:1px solid #000}
pre{background:#fff;color:#000;border:1px solid #000;border-radius:6px}
/* The writer */
.write-bar{display:flex;flex-wrap:wrap;gap:.5rem;align-items:center;margin-bottom:.6rem}
.write-bar select{padding:.35rem;font-size:.95rem}
.w-status{font-size:.85rem;font-weight:700;margin-left:auto}
.w-text,.w-preview{width:100%;min-height:60vh;border:2px solid #000;border-radius:8px;padding:1rem;
  font-size:1.05rem;line-height:1.55;background:#fff;color:#000}
.w-text{resize:vertical}
.w-preview{overflow:auto}
.w-preview h1{font-size:1.6rem;margin:.6rem 0 .4rem}
.w-preview h2{font-size:1.35rem;margin:.6rem 0 .4rem}
.w-preview h3,.w-preview h4{font-size:1.1rem;margin:.5rem 0 .3rem}
.w-preview p,.w-preview ul,.w-preview ol,.w-preview blockquote,.w-preview pre{margin:0 0 .6rem}
.w-preview ul,.w-preview ol{padding-left:1.5rem}
.w-preview blockquote{border-left:3px solid #000;padding-left:.8rem}
.w-preview code{font-family:"Courier New",monospace;border:1px solid #000;border-radius:3px;padding:0 .2rem}
.w-preview pre code{border:none;padding:0}
.w-preview hr{border:none;border-top:2px solid #000;margin:.8rem 0}
.font-sans{font-family:Helvetica,"Helvetica Neue",Arial,sans-serif}
.font-serif{font-family:Georgia,"Times New Roman",serif}
.font-mono{font-family:"Courier New",Courier,monospace}
/* The file manager's preview: the file on paper. Pictures and PDF pages in grey, a little harder, multiplied
   onto the paper colour so that their white is the paper's. */
#preview{border:2px solid #000;border-radius:8px;padding:.6rem;margin:.6rem 0 1rem;background:#fff}
.pv-bar{display:flex;flex-wrap:wrap;gap:.4rem;align-items:center;margin-bottom:.5rem}
.pv-name{font-weight:700;flex:1 1 12rem;overflow-wrap:anywhere}
.pv-tools{display:inline-flex;flex-wrap:wrap;gap:.3rem;align-items:center}
.pv-page{font-weight:700;font-size:.85rem;padding:0 .3rem}
.pv-body{background:#f2efe6;border:1px solid #000;border-radius:6px;padding:.75rem;max-height:80vh;overflow:auto}
.pv-body img,.pv-body canvas{display:block;margin:0 auto;max-width:100%;height:auto;
  filter:grayscale(1) contrast(1.15);mix-blend-mode:multiply}
.pv-body canvas{cursor:pointer}
.pv-text{white-space:pre-wrap;overflow-wrap:anywhere;font-size:1rem;line-height:1.5;color:#000}
.pv-body .w-preview{border:none;min-height:0;padding:0;background:transparent}
.pv-info{font-size:.95rem;line-height:1.5}
.pv-info b{display:inline-block;min-width:4.5rem}
.btn-pv{background:#fff;color:#000}
"""

    # Build the JS
    js = f"""\
'use strict';
var SCHEMA = {form_json};
// Every /api/ route, the catalogs included, needs the password, so before the login there is no
// catalog: the login overlay and its messages use these English words, and the real catalog is
// fetched only after a successful login.
var FALLBACK = {{
  'web.title': 'Draftling',
  'web.auth.title': 'Password',
  'web.auth.password': 'Web password',
  'web.auth.enter': 'Enter',
  'web.auth.wrong': 'Wrong password.',
  'web.auth.locked': 'Too many attempts, wait one minute.',
  'web.form.error': 'Error'
}};
var T = FALLBACK;
var authHeader = '';
var currentLang = '';

function t(key) {{ return T[key] !== undefined ? T[key] : key; }}

function applyTranslations() {{
  document.querySelectorAll('[data-t]').forEach(function(el) {{
    el.textContent = t(el.getAttribute('data-t'));
  }});
  document.title = t('web.title');
}}

function api(method, path, body) {{
  var opts = {{ method: method, headers: {{ Authorization: authHeader }} }};
  if (body !== undefined) {{
    opts.headers['Content-Type'] = 'application/json';
    opts.headers['X-Phone-OS'] = '1';
    opts.body = JSON.stringify(body);
  }}
  return fetch(path, opts);
}}

function showPanel(name) {{
  document.querySelectorAll('.panel').forEach(function(p) {{ p.classList.remove('active'); }});
  document.querySelectorAll('#tabs button').forEach(function(b) {{
    b.classList.toggle('active', b.getAttribute('data-tab') === name);
  }});
  var p = document.getElementById('panel-' + name);
  if (p) {{ p.classList.add('active'); loadPanel(name); }}
}}

// The tabs that show a part of settings.toml: the [[group]] entries of config/schema.toml, a tab per group.
var SETTINGS_TABS = {{}};
(SCHEMA.files.settings.groups || []).forEach(function(g) {{ SETTINGS_TABS[g.id] = true; }});

// The help texts of a tab come with the tab, not with the language: one answer for all of them would not
// fit the response buffer of the device with room to spare. They are asked for when the tab is first
// shown, and again after a new language replaces the words (helpLoaded is emptied then). A failed answer
// leaves the fields without a hint and is tried again when the tab is shown next; the page never shows a
// catalog key as text.
var helpLoaded = {{}};
function loadHelp(tab) {{
  if (helpLoaded[tab]) return Promise.resolve();
  var code = currentLang;
  return api('GET', '/api/lang/' + code + '/help?tab=' + encodeURIComponent(tab)).then(function(h) {{
    return h.ok ? h.json() : null;
  }}).catch(function() {{ return null; }}).then(function(help) {{
    if (!help || code !== currentLang) return;
    for (var k in help) T[k] = help[k];
    helpLoaded[tab] = true;
  }});
}}

// force: build the form again even when it holds changes that are not saved (a new language).
function loadPanel(name, force) {{
  if (name === 'status') loadStatus();
  else if (SETTINGS_TABS[name]) loadHelp(name).then(function() {{ loadConfigForm('settings', name, force); }});
  else if (name === 'contacts') loadHelp(name).then(function() {{ loadConfigForm('contacts', null, force); }});
  else if (name === 'secrets') loadHelp(name).then(function() {{ loadConfigForm('secrets', null, force); }});
  else if (name === 'files') loadFiles();
  else if (name === 'write') loadWrite();
  else if (name === 'log') loadLog();
  else if (name === 'backup') {{}};
}}

// ---------- Status ----------
function loadStatus() {{
  api('GET', '/api/state').then(function(r) {{ return r.json(); }}).then(function(d) {{
    var dl = document.getElementById('status-dl');
    dl.innerHTML = '';
    function row(labelKey, value) {{
      var dt = document.createElement('dt'); dt.className = 'dl-label';
      dt.textContent = t(labelKey);
      var dd = document.createElement('dd'); dd.className = 'dl-value';
      dd.textContent = value;
      dl.appendChild(dt); dl.appendChild(dd);
    }}
    var w = d.wifi || {{}};
    var modeMap = {{ off: t('web.status.mode-off'), access_point: t('web.status.mode-ap'),
                     station: t('web.status.mode-home'), connecting: t('web.status.mode-connecting'),
                     failed: t('web.status.mode-failed') }};
    row('web.status.wifi-mode', modeMap[w.state] || w.state || '');
    row('web.status.address', w.address || '');
    if (w.state && w.state !== 'off')
      row('web.status.wifi-left', t('web.status.minutes').replace('{{n}}', Math.ceil((w.seconds_left || 0) / 60)));
    row('web.status.firmware', d.firmware || '');
    if (d.epoch) {{
      var dt2 = new Date(d.epoch * 1000);
      row('web.status.time', dt2.toLocaleString());
    }}
  }}).catch(function() {{}});
}}

document.getElementById('restart-btn').addEventListener('click', function() {{
  api('POST', '/api/restart', {{}}).then(function() {{ loadStatus(); }});
}});
document.getElementById('wifi-off-btn').addEventListener('click', function() {{
  api('POST', '/api/wifi-off', {{}}).then(function() {{ loadStatus(); }});
}});
document.getElementById('wifi-extend-btn').addEventListener('click', function() {{
  api('POST', '/api/wifi-extend', {{}}).then(function() {{ loadStatus(); }});
}});

// ---------- Config forms ----------
function getNestedValue(obj, path) {{
  if (!path) return obj;
  var parts = path.split('.');
  for (var i = 0; i < parts.length; i++) {{
    if (obj == null || typeof obj !== 'object') return undefined;
    obj = obj[parts[i]];
  }}
  return obj;
}}

function setNestedValue(obj, path, value) {{
  if (!path) return;
  var parts = path.split('.');
  for (var i = 0; i < parts.length - 1; i++) {{
    if (obj[parts[i]] == null || typeof obj[parts[i]] !== 'object') obj[parts[i]] = {{}};
    obj = obj[parts[i]];
  }}
  obj[parts[parts.length - 1]] = value;
}}

// The days of a school-time window as the file writes them ("mon-fri", "fri-mon" across the weekend, "mon,wed",
// "daily"; docs/quiet-hours.md) and the seven boxes of the page. parseDays gives the days, or null for a text the
// page does not understand: that one stays a text field, so that saving never loses it.
var DAYS = ['mon', 'tue', 'wed', 'thu', 'fri', 'sat', 'sun'];
function parseDays(text) {{
  var s = String(text === undefined || text === null ? '' : text).trim().toLowerCase();
  if (s === 'daily') return DAYS.slice();
  var out = [];
  if (!s) return out;
  var parts = s.split(',');
  for (var i = 0; i < parts.length; i++) {{
    var range = parts[i].trim().split('-');
    if (range.length > 2) return null;
    var a = DAYS.indexOf(range[0].trim()), b = DAYS.indexOf(range[range.length - 1].trim());
    if (a < 0 || b < 0) return null;
    for (var d = a; ; d = (d + 1) % 7) {{
      if (out.indexOf(DAYS[d]) < 0) out.push(DAYS[d]);
      if (d === b) break;
    }}
  }}
  return out;
}}
function writeDays(days) {{
  var set = DAYS.filter(function(d) {{ return days.indexOf(d) >= 0; }});
  if (set.length === 7) return 'daily';
  if (set.join(',') === 'mon,tue,wed,thu,fri') return 'mon-fri';
  return set.join(',');
}}

// noHint: the field stands in a compact row (a school-time window); its section says once what it is for.
// The name of a field or a box: its catalog word, or, when the labels did not arrive, its name in the file
// ("timezone"), which a parent can read; a raw catalog key never is.
function label(key, name) {{ return T[key] !== undefined ? T[key] : name; }}

function buildField(key, value, namePrefix, noHint) {{
  var wrap = document.createElement('div'); wrap.className = 'field';
  var days = key.type === 'weekday_set' ? parseDays(value) : null;
  // Seven boxes are not one control: a <label> around them would tick Monday at every click on a day's word.
  var lbl = document.createElement(days ? 'div' : 'label');
  lbl.textContent = label(key.label, key.name);
  wrap.appendChild(lbl);
  var input;
  if (days) {{
    // The owner's wish of 2026-10-08: the days are ticked, not typed.
    input = document.createElement('span'); input.className = 'days';
    input.setAttribute('name', namePrefix + key.name); input.name = namePrefix + key.name;
    input.setAttribute('data-days', '1');
    DAYS.forEach(function(d) {{
      var item = document.createElement('label'); item.className = 'day';
      var box = document.createElement('input'); box.type = 'checkbox'; box.className = 'day-box';
      box.setAttribute('data-day', d);
      box.checked = days.indexOf(d) >= 0;
      var word = document.createElement('span'); word.textContent = t('web.day.' + d);
      item.appendChild(box); item.appendChild(word);
      input.appendChild(item);
    }});
  }} else if (key.type === 'bool' && key.widget === 'checkbox') {{
    // A switch the parent ticks (school-time window "active"). A key that is missing from the file has
    // the schema's default, not "off": a window written before the key existed is on.
    input = document.createElement('input');
    input.name = namePrefix + key.name;
    input.type = 'checkbox';
    input.checked = value === undefined || value === null ? key['default'] === 'true' : value === true || value === 'true';
  }} else if (key.type === 'bool') {{
    input = document.createElement('select');
    input.name = namePrefix + key.name;
    var yes = document.createElement('option'); yes.value = 'true';
    yes.textContent = t('web.form.true');
    var no = document.createElement('option'); no.value = 'false';
    no.textContent = t('web.form.false');
    input.appendChild(yes); input.appendChild(no);
    input.value = (value === true || value === 'true') ? 'true' : 'false';
  }} else if (key.type === 'enum') {{
    input = document.createElement('select');
    input.name = namePrefix + key.name;
    key.enums.split('|').forEach(function(v) {{
      // The parent reads the catalog word; the value that is saved is the raw one.
      var opt = document.createElement('option'); opt.value = v;
      opt.textContent = T[key.option_labels[v]] !== undefined ? T[key.option_labels[v]] : v;
      if (v === value) opt.selected = true;
      input.appendChild(opt);
    }});
  }} else if (key.type === 'catalog_code') {{
    input = document.createElement('select');
    input.name = namePrefix + key.name;
    input.setAttribute('data-catalog-select', '1');
    var cur = document.createElement('option'); cur.value = value || '';
    cur.textContent = value || '';
    input.appendChild(cur);
    // A key whose default is empty may stay unset: the first choice says what an empty value means.
    var sameAsInterface = key['default'] === '';
    api('GET', '/api/languages').then(function(r) {{ return r.json(); }}).then(function(langs) {{
      input.innerHTML = '';
      if (sameAsInterface) {{
        var none = document.createElement('option'); none.value = '';
        none.textContent = t('{SAME_AS_INTERFACE}');
        if (!value) none.selected = true;
        input.appendChild(none);
      }}
      langs.forEach(function(l) {{
        var opt = document.createElement('option');
        opt.value = l.code; opt.textContent = l.native;
        if (l.code === (value || '')) opt.selected = true;
        input.appendChild(opt);
      }});
    }});
  }} else {{
    input = document.createElement('input');
    input.name = namePrefix + key.name;
    input.type = key.secret ? 'password' : 'text';
    // A list of words is typed as words separated by commas and sent back as an array, never as a string.
    input.value = Array.isArray(value) ? value.join(', ')
      : value !== undefined && value !== null ? String(value) : (key['default'] || '');
    // A time of day gets the browser's time field; a text it would not show ("8:00") stays a text field.
    if (key.type === 'time_of_day' && /^([01][0-9]|2[0-3]):[0-5][0-9]$|^$/.test(input.value)) input.type = 'time';
    if (key.max_val) input.maxLength = key.max_val;
  }}
  lbl.appendChild(input);
  // A hint whose text did not arrive is left out; a raw key is never shown to the parent.
  if (!noHint && key.help && T[key.help] !== undefined) {{
    var hint = document.createElement('div'); hint.className = 'hint';
    hint.textContent = t(key.help);
    wrap.appendChild(hint);
  }}
  return wrap;
}}

function readField(input, keyDef) {{
  if (keyDef.type === 'weekday_set' && input.getAttribute('data-days')) {{
    var on = [];
    input.querySelectorAll('.day-box').forEach(function(b) {{ if (b.checked) on.push(b.getAttribute('data-day')); }});
    return writeDays(on);
  }}
  if (keyDef.type === 'bool' && keyDef.widget === 'checkbox') return !!input.checked;
  if (keyDef.type === 'bool') return input.value === 'true';
  if (keyDef.type === 'integer') return parseInt(input.value, 10) || 0;
  // The schema type is a list of strings: an empty field is [] ("" is the wrong type and the device
  // reports it at every start).
  if (keyDef.type === 'string_list')
    return input.value.split(',').map(function(w) {{ return w.trim(); }}).filter(function(w) {{ return w; }});
  return input.value;
}}

// changed: called when an entry is added or removed, which no input event reports.
function buildSection(section, sectionData, changed) {{
  var fs = document.createElement('fieldset');
  // Two sections can have a key of the same name ([interface] language and [sms] language): the page reads
  // a field back from its own section's box, never the first of that name in the form.
  fs.setAttribute('data-section', section.id);
  var leg = document.createElement('legend');
  leg.textContent = label(section.label, section.id);
  if (section.label) fs.appendChild(leg);
  // A compact section says once what its entries are for, in place of a hint under every field.
  if (compactSection(section) && section.help && T[section.help] !== undefined) {{
    var about = document.createElement('div'); about.className = 'hint';
    about.textContent = t(section.help);
    fs.appendChild(about);
  }}
  if (section.list) {{
    var entries = Array.isArray(sectionData) ? sectionData : [];
    // The device uses the schema's entry when the card has none; the page shows the same one, so that
    // saving writes it to the card (the school-time window, switched off).
    if (entries.length === 0 && section.default_entry) entries = [section.default_entry];
    var container = document.createElement('div');
    container.setAttribute('data-list-section', section.id);
    entries.forEach(function(entry, idx) {{
      container.appendChild(buildListEntry(section, entry, idx, changed));
    }});
    fs.appendChild(container);
    var addBtn = document.createElement('button');
    addBtn.type = 'button'; addBtn.className = 'action-btn btn-edit';
    addBtn.textContent = t('web.form.add');
    addBtn.addEventListener('click', function() {{
      var count = container.querySelectorAll('.list-entry').length;
      container.appendChild(buildListEntry(section, {{}}, count, changed));
      changed();
    }});
    fs.appendChild(addBtn);
  }} else {{
    section.keys.forEach(function(key) {{
      var val = sectionData ? sectionData[key.name] : undefined;
      fs.appendChild(buildField(key, val, ''));
    }});
  }}
  return fs;
}}

// A section with a set of weekdays (the school-time windows) is compact: the days in one row, everything else
// (from, to, active, remove) in the row below, and no hint under each field (owner, 2026-10-08: a window took
// a whole screen).
function compactSection(section) {{
  return section.keys.some(function(k) {{ return k.type === 'weekday_set'; }});
}}

function buildListEntry(section, entry, idx, changed) {{
  var wrap = document.createElement('div'); wrap.className = 'list-entry';
  var compact = compactSection(section);
  var row = wrap;
  if (compact) {{
    wrap.className = 'list-entry compact';
    row = document.createElement('div'); row.className = 'entry-row';
  }}
  section.keys.forEach(function(key) {{
    var field = buildField(key, entry[key.name], '', compact);
    (compact && key.type !== 'weekday_set' ? row : wrap).appendChild(field);
  }});
  if (compact) wrap.appendChild(row);
  var rmBtn = document.createElement('button');
  rmBtn.type = 'button'; rmBtn.className = 'remove-btn';
  rmBtn.textContent = t('web.form.remove');
  rmBtn.addEventListener('click', function() {{
    if (confirm(t('web.form.confirm-remove'))) {{ wrap.remove(); changed(); }}
  }});
  row.appendChild(rmBtn);
  return wrap;
}}

function collectFormData(form, fileSections) {{
  var result = {{}};
  fileSections.forEach(function(sec) {{
    if (sec.list) {{
      var container = form.querySelector('[data-list-section="' + sec.id + '"]');
      if (!container) return;
      var entries = [];
      container.querySelectorAll('.list-entry').forEach(function(entry) {{
        var obj = {{}};
        sec.keys.forEach(function(k) {{
          var inp = entry.querySelector('[name="' + k.name + '"]');
          if (inp) obj[k.name] = readField(inp, k);
        }});
        entries.push(obj);
      }});
      setNestedValue(result, sec.id, entries);
    }} else {{
      var val = {{}};
      var box = form.querySelector('[data-section="' + sec.id + '"]');
      if (!box) return;
      sec.keys.forEach(function(k) {{
        var inp = box.querySelector('[name="' + k.name + '"]');
        if (inp) val[k.name] = readField(inp, k);
      }});
      if (sec.id) setNestedValue(result, sec.id, val);
      else Object.assign(result, val);
    }}
  }});
  return result;
}}

// group: the tab of settings.toml to show (null: the whole file). A form with changes that are not saved is
// left as it is when the parent comes back to its tab, so that looking at another tab loses nothing.
function loadConfigForm(fileId, group, force) {{
  var formEl = document.getElementById('form-' + (group || fileId));
  if (!formEl) return;
  if (!force && formEl.getAttribute('data-unsaved') === '1') return;
  formEl.innerHTML = '';
  formEl.setAttribute('data-unsaved', '');
  var fileDef = SCHEMA.files[fileId];
  if (!fileDef) return;
  var sections = fileDef.sections.filter(function(sec) {{ return !group || sec.group === group; }});
  api('GET', '/api/' + fileId).then(function(r) {{ return r.json(); }}).then(function(data) {{
    var statusEl = document.createElement('span');
    function changed() {{
      formEl.setAttribute('data-unsaved', '1');
      statusEl.className = 'status-err'; statusEl.textContent = t('web.form.unsaved');
    }}
    formEl.oninput = changed; formEl.onchange = changed;
    sections.forEach(function(sec) {{
      var secData = sec.id ? getNestedValue(data, sec.id) : data;
      formEl.appendChild(buildSection(sec, secData, changed));
    }});
    var actions = document.createElement('div'); actions.className = 'form-actions';
    var saveBtn = document.createElement('button');
    saveBtn.type = 'button'; saveBtn.className = 'btn-primary';
    saveBtn.textContent = t('web.form.save');
    saveBtn.addEventListener('click', function() {{
      var payload = collectFormData(formEl, sections);
      // The device stores a whole file. A tab holds only some of its sections, so they go into what the file
      // holds at this moment: saving one tab keeps what was saved on the others. Without the file there is
      // nothing to save into, and nothing is sent.
      var whole = !group ? Promise.resolve(payload) : api('GET', '/api/' + fileId).then(function(r) {{
        if (!r.ok) throw new Error('HTTP ' + r.status);
        return r.json();
      }}).then(function(current) {{
        sections.forEach(function(sec) {{ setNestedValue(current, sec.id, getNestedValue(payload, sec.id)); }});
        return current;
      }});
      whole.then(function(body) {{ return api('PUT', '/api/' + fileId, body); }})
        .then(function(r) {{ return r.json(); }})
        .then(function(d) {{
          if (d.ok) {{
            formEl.setAttribute('data-unsaved', '');
            statusEl.className = 'status-msg';
            statusEl.textContent = t('web.form.saved') + (d.restart_required ? ' ' + t('web.form.apply-restart') : ' ' + t('web.form.apply-immediate'));
          }} else {{
            statusEl.className = 'status-err';
            statusEl.textContent = t('web.form.error') + (d.error ? ': ' + d.error : '');
          }}
        }}).catch(function(e) {{
          statusEl.className = 'status-err'; statusEl.textContent = t('web.form.error');
        }});
    }});
    actions.appendChild(saveBtn); actions.appendChild(statusEl);
    formEl.appendChild(actions);
  }}).catch(function() {{}});
}}

// ---------- Files ----------
// The device answers {{"path":"/config","entries":[{{"name","size","dir"}}...]}}: one directory at a time. The
// page keeps the directory it shows; a file's own path is that directory and its name.
var filesDir = '/';
function joinPath(dir, name) {{ return (dir === '/' ? '' : dir) + '/' + name; }}
function parentDir(dir) {{ var i = dir.lastIndexOf('/'); return i <= 0 ? '/' : dir.slice(0, i); }}

// What the parent sees when the device refuses (403 on secrets.toml, 404, 400): the device's own words.
function filesError(msg) {{
  var el = document.getElementById('files-error');
  el.textContent = msg ? t('web.form.error') + ': ' + msg : '';
  el.hidden = !msg;
}}
function filesOk(r) {{
  if (r.ok) return r;
  return r.json().catch(function() {{ return {{}}; }}).then(function(d) {{
    throw new Error(d.error || ('HTTP ' + r.status));
  }});
}}
function filesFailed(e) {{ filesError(e && e.message ? e.message : t('web.form.error')); }}

function fileRow(dir, e) {{
  var tr = document.createElement('tr');
  var td1 = document.createElement('td');
  var td2 = document.createElement('td');
  var td3 = document.createElement('td');
  if (e.up) {{
    var upBtn = document.createElement('button'); upBtn.className = 'action-btn btn-up';
    upBtn.textContent = '..';
    upBtn.addEventListener('click', function() {{ loadFiles(parentDir(dir)); }});
    td1.appendChild(upBtn);
  }} else if (e.dir) {{
    var openBtn = document.createElement('button'); openBtn.className = 'action-btn btn-open';
    openBtn.textContent = e.name + '/';
    openBtn.addEventListener('click', function() {{ loadFiles(joinPath(dir, e.name)); }});
    td1.appendChild(openBtn);
  }} else {{
    td1.textContent = e.name;
    if (dir === '/' && UNUSED_32.indexOf(e.name) >= 0) {{
      var note = document.createElement('span'); note.className = 'hint';
      note.textContent = ' ' + t('web.files.unused-32');
      td1.appendChild(note);
    }}
    td2.textContent = e.size;
    var path = joinPath(dir, e.name);
    var dlBtn = document.createElement('button'); dlBtn.className = 'action-btn btn-dl';
    dlBtn.textContent = t('web.files.download');
    dlBtn.addEventListener('click', function() {{ filesError(''); downloadFile(path, e.name); }});
    var editBtn = document.createElement('button'); editBtn.className = 'action-btn btn-edit';
    editBtn.textContent = t('web.files.edit');
    editBtn.addEventListener('click', function() {{
      filesError('');
      api('GET', '/api/file?path=' + encodeURIComponent(path)).then(filesOk)
        .then(function(r) {{ return r.text(); }}).then(function(text) {{
          showEditor(path, text);
        }}).catch(filesFailed);
    }});
    var delBtn = document.createElement('button'); delBtn.className = 'action-btn btn-del';
    delBtn.textContent = t('web.files.delete');
    delBtn.addEventListener('click', function() {{
      if (!confirm(t('web.files.confirm-delete'))) return;
      filesError('');
      api('DELETE', '/api/file?path=' + encodeURIComponent(path), {{}}).then(filesOk)
        .then(function() {{ loadFiles(); }}).catch(filesFailed);
    }});
    var pvBtn = document.createElement('button'); pvBtn.className = 'action-btn btn-pv';
    pvBtn.textContent = t('web.files.preview');
    pvBtn.addEventListener('click', function() {{ filesError(''); openPreview(path, e.name, e.size); }});
    td3.appendChild(pvBtn);
    td3.appendChild(dlBtn); td3.appendChild(editBtn); td3.appendChild(delBtn);
  }}
  if (!e.up && !(dir === '/' && e.dir && e.name.toLowerCase() === 'config') && dir.toLowerCase().indexOf('/config') !== 0) {{
    var renBtn = document.createElement('button'); renBtn.className = 'action-btn btn-ren';
    renBtn.textContent = t('web.files.rename');
    renBtn.addEventListener('click', function() {{ renameEntry(dir, e.name); }});
    td3.appendChild(renBtn);
  }}
  tr.appendChild(td1); tr.appendChild(td2); tr.appendChild(td3);
  return tr;
}}

// Draftling variant: the device takes at most 8 KB in one request and answers at most 12 KB, so a file goes up
// and comes down in pieces. A name is made into one the card's path rules allow: letters, digits, '.', '_' and
// '-', at most 40 characters, a whole path at most 64.
var PIECE = 8000;
function safeName(name) {{
  var dot = name.lastIndexOf('.');
  var base = dot > 0 ? name.slice(0, dot) : name;
  var ext = dot > 0 ? name.slice(dot + 1) : '';
  function clean(s) {{ return s.replace(/[^A-Za-z0-9_-]+/g, '-').replace(/^-+|-+$/g, ''); }}
  base = clean(base) || 'file';
  ext = clean(ext).slice(0, 10);
  if (ext) ext = '.' + ext;
  return base.slice(0, 40 - ext.length) + ext;
}}
function filesStatus(text) {{
  var st = document.getElementById('files-status');
  st.textContent = text || ''; st.hidden = !text;
}}
function percent(done, total) {{ return total > 0 ? Math.floor(done * 100 / total) : 100; }}
function uploadFile(file) {{
  var name = safeName(file.name);
  var path = joinPath(filesDir, name);
  if (path.length > 64) {{ filesError(t('web.files.too-long')); return Promise.resolve(); }}
  return file.arrayBuffer().then(function(buf) {{
    var bytes = new Uint8Array(buf);
    var at = 0;
    function next() {{
      var end = Math.min(at + PIECE, bytes.length);
      var last = end >= bytes.length;
      var url = '/api/file-part?path=' + encodeURIComponent(path) + '&at=' + at + (last ? '&last=1' : '');
      var opts = {{ method: 'PUT', headers: {{ Authorization: authHeader, 'Content-Type': 'application/octet-stream',
          'X-Phone-OS': '1' }}, body: bytes.subarray(at, end) }};
      return fetch(url, opts).then(filesOk).then(function() {{
        at = end;
        filesStatus(t('web.files.uploading').replace('{{name}}', name).replace('{{percent}}', percent(at, bytes.length)));
        return last ? null : next();
      }});
    }}
    return next();
  }}).then(function() {{
    filesStatus(t('web.files.uploaded').replace('{{name}}', name));
  }});
}}
function downloadFile(path, name) {{
  var parts = [], got = 0;
  function next() {{
    return api('GET', '/api/file?path=' + encodeURIComponent(path) + '&from=' + got).then(filesOk).then(function(r) {{
      var size = parseInt(r.headers.get('X-File-Size') || '0', 10);
      return r.arrayBuffer().then(function(buf) {{
        parts.push(buf); got += buf.byteLength;
        filesStatus(t('web.files.downloading').replace('{{name}}', name).replace('{{percent}}', percent(got, size)));
        if (buf.byteLength === 0 || got >= size) return null;
        return next();
      }});
    }});
  }}
  next().then(function() {{
    var a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob(parts));
    a.download = name; a.click();
    filesStatus('');
  }}).catch(filesFailed);
}}
function renameEntry(dir, oldName) {{
  var typed = prompt(t('web.files.prompt-rename'), oldName);
  if (!typed) return;
  var to = joinPath(dir, safeName(typed));
  if (to.length > 64) {{ filesError(t('web.files.too-long')); return; }}
  filesError('');
  fetch('/api/rename?path=' + encodeURIComponent(joinPath(dir, oldName)) + '&to=' + encodeURIComponent(to),
        {{ method: 'POST', headers: {{ Authorization: authHeader, 'X-Phone-OS': '1' }} }})
    .then(filesOk).then(function() {{ loadFiles(); }}).catch(filesFailed);
}}
function newFolder() {{
  var typed = prompt(t('web.files.prompt-folder'), '');
  if (!typed) return;
  var path = joinPath(filesDir, safeName(typed).replace(/\\./g, '-'));
  if (path.length > 64) {{ filesError(t('web.files.too-long')); return; }}
  filesError('');
  fetch('/api/mkdir?path=' + encodeURIComponent(path),
        {{ method: 'POST', headers: {{ Authorization: authHeader, 'X-Phone-OS': '1' }} }})
    .then(filesOk).then(function() {{ loadFiles(); }}).catch(filesFailed);
}}

// What a Mac leaves on a card: AppleDouble files ("._name") and four folders of Spotlight, the file system
// events, the trash and scratch files. Hidden unless "show hidden files" is ticked (owner, 2026-10-08).
// .metadata_never_index is a Mac file too, but it keeps Spotlight away from the card, so it stays and shows.
var MAC_FOLDERS = ['.Spotlight-V100', '.fseventsd', '.Trashes', '.TemporaryItems'];
function macLeftover(e) {{ return (!e.dir && e.name.indexOf('._') === 0) || (e.dir && MAC_FOLDERS.indexOf(e.name) >= 0); }}
// Files of 3.2 that 4.0 neither reads nor writes (docs/upgrading.md); they may be deleted.
var UNUSED_32 = ['firmware.txt'];

function loadFiles(dir) {{
  if (typeof dir === 'string') filesDir = dir;
  var showHidden = document.getElementById('files-show-hidden').checked;
  var shown = filesDir;
  var tbody = document.getElementById('files-tbody');
  var emptyEl = document.getElementById('files-empty');
  tbody.innerHTML = '';
  emptyEl.hidden = true;
  filesError('');
  document.getElementById('files-path').textContent = shown;
  api('GET', '/api/files?path=' + encodeURIComponent(shown)).then(filesOk)
    .then(function(r) {{ return r.json(); }}).then(function(d) {{
      var entries = (d.entries || []).filter(function(e) {{ return showHidden || !macLeftover(e); }});
      emptyEl.hidden = entries.length > 0;
      if (shown !== '/') tbody.appendChild(fileRow(shown, {{ up: true }}));
      entries.forEach(function(e) {{ tbody.appendChild(fileRow(shown, e)); }});
    }}).catch(filesFailed);
  var uploadInput = document.getElementById('files-upload-input');
  uploadInput.onchange = function() {{
    if (!uploadInput.files.length) return;
    filesError('');
    // Several files, one after the other: the device serves one connection at a time.
    var files = Array.prototype.slice.call(uploadInput.files);
    files.reduce(function(p, file) {{ return p.then(function() {{ return uploadFile(file); }}); }}, Promise.resolve())
      .then(function() {{ loadFiles(); uploadInput.value = ''; }})
      .catch(function(e) {{ filesFailed(e); uploadInput.value = ''; }});
  }};
}}

// "Remove Mac leftovers": the AppleDouble files ("._name") of the root and of the folders below it, two levels
// deep, through the device's own delete route, which checks every path and logs every file it deletes. Exactly
// those: never .metadata_never_index, nothing else under /config/. The four Mac folders stay: the device has no
// route that deletes a folder, and the page names them so that a computer can remove them.
function removeMacLeftovers() {{
  if (!confirm(t('web.files.confirm-remove-mac'))) return;
  filesError('');
  var files = [], folders = [];
  function walk(dir, depth) {{
    return api('GET', '/api/files?path=' + encodeURIComponent(dir)).then(filesOk)
      .then(function(r) {{ return r.json(); }}).then(function(d) {{
        var below = [];
        (d.entries || []).forEach(function(e) {{
          if (!e.dir && e.name.indexOf('._') === 0) files.push(joinPath(dir, e.name));
          else if (e.dir && MAC_FOLDERS.indexOf(e.name) >= 0) folders.push(joinPath(dir, e.name));
          else if (e.dir && depth < 2) below.push(joinPath(dir, e.name));
        }});
        return below.reduce(function(p, sub) {{ return p.then(function() {{ return walk(sub, depth + 1); }}); }}, Promise.resolve());
      }});
  }}
  walk('/', 0).then(function() {{
    return files.reduce(function(p, path) {{
      return p.then(function() {{ return api('DELETE', '/api/file?path=' + encodeURIComponent(path), {{}}).then(filesOk); }});
    }}, Promise.resolve());
  }}).then(function() {{
    var said = t('web.files.removed-mac').replace('{{n}}', files.length);
    if (folders.length) said += ' ' + t('web.files.mac-folders-left').replace('{{folders}}', folders.join(', '));
    var st = document.getElementById('files-status');
    st.textContent = said; st.hidden = false;
    loadFiles();
  }}).catch(filesFailed);
}}

function showEditor(path, text) {{
  var editorDiv = document.getElementById('file-editor');
  var textArea = document.getElementById('file-editor-text');
  textArea.value = text;
  editorDiv.hidden = false;
  document.getElementById('file-editor-save').onclick = function() {{
    var opts = {{ method: 'PUT', headers: {{ Authorization: authHeader,
        'Content-Type': 'text/plain', 'X-Phone-OS': '1' }},
        body: textArea.value }};
    fetch('/api/file?path=' + encodeURIComponent(path), opts).then(filesOk)
      .then(function() {{ editorDiv.hidden = true; loadFiles(); }}).catch(filesFailed);
  }};
  document.getElementById('file-editor-cancel').onclick = function() {{
    editorDiv.hidden = true;
  }};
}}

// ---------- Write (Draftling variant) ----------
// The projects and documents of the card in the device's layout: one folder per project in the root, the
// documents (.md, .txt, .fountain) in it. A text that fits one request goes through the device's safe write; a
// larger one goes in pieces to name.up and is then put in place with rename?replace=1, so the old text stays
// whole on the card until the new one is complete. Saved three seconds after the last key and with the button.
var W = {{ project: '', doc: '', dirty: false, saving: false, again: false, timer: null, preview: false }};
var RESERVED_DIRS = ['config', 'lang', 'memos', 'calendar', 'books', 'lost.dir', 'trash', 'trashes'];
function wStatus(key) {{ document.getElementById('w-status').textContent = key ? t(key) : ''; }}
function wError(msg) {{
  var el = document.getElementById('w-error');
  el.textContent = msg ? t('web.form.error') + ': ' + msg : '';
  el.hidden = !msg;
}}
function validProject(n) {{ return /^[A-Za-z0-9_-]{{1,20}}$/.test(n) && RESERVED_DIRS.indexOf(n.toLowerCase()) < 0; }}
function isDoc(n) {{ return /\\.(md|txt|fountain)$/i.test(n); }}
function byName(a, b) {{ return a.toLowerCase() < b.toLowerCase() ? -1 : a.toLowerCase() > b.toLowerCase() ? 1 : 0; }}
function listDir(dir) {{
  return api('GET', '/api/files?path=' + encodeURIComponent(dir)).then(function(r) {{
    if (r.status === 404) return [];
    // filesOk gives the answer itself when it is fine and a promise only when it is not: Promise.resolve takes both.
    return Promise.resolve(filesOk(r)).then(function(r2) {{ return r2.json(); }}).then(function(d) {{ return d.entries || []; }});
  }});
}}
function fillSelect(sel, names, chosen) {{
  sel.innerHTML = '';
  names.forEach(function(n) {{
    var o = document.createElement('option'); o.value = n; o.textContent = n; sel.appendChild(o);
  }});
  if (chosen && names.indexOf(chosen) >= 0) sel.value = chosen;
}}
function applyFont(font) {{
  ['w-text', 'w-preview'].forEach(function(id) {{
    var el = document.getElementById(id);
    el.classList.remove('font-sans', 'font-serif', 'font-mono');
    el.classList.add('font-' + font);
  }});
}}
function readWhole(path) {{
  var parts = [], got = 0;
  function next() {{
    return api('GET', '/api/file?path=' + encodeURIComponent(path) + '&from=' + got).then(filesOk).then(function(r) {{
      var size = parseInt(r.headers.get('X-File-Size') || '0', 10);
      return r.arrayBuffer().then(function(buf) {{
        parts.push(buf); got += buf.byteLength;
        if (buf.byteLength === 0 || got >= size) return null;
        return next();
      }});
    }});
  }}
  return next().then(function() {{ return new Blob(parts).text(); }});
}}
function sendPieces(path, bytes) {{
  var at = 0;
  function next() {{
    var end = Math.min(at + PIECE, bytes.length);
    var last = end >= bytes.length;
    var url = '/api/file-part?path=' + encodeURIComponent(path) + '&at=' + at + (last ? '&last=1' : '');
    var opts = {{ method: 'PUT', headers: {{ Authorization: authHeader, 'Content-Type': 'application/octet-stream',
        'X-Phone-OS': '1' }}, body: bytes.subarray(at, end) }};
    return fetch(url, opts).then(filesOk).then(function() {{ at = end; return last ? null : next(); }});
  }}
  return next();
}}
function post(url) {{
  return fetch(url, {{ method: 'POST', headers: {{ Authorization: authHeader, 'X-Phone-OS': '1' }} }});
}}

function loadWrite() {{
  var font = localStorage.getItem('w_font') || 'sans';
  document.getElementById('w-font').value = font;
  applyFont(font);
  wError('');
  listDir('/').then(function(entries) {{
    var names = entries.filter(function(e) {{ return e.dir && validProject(e.name); }})
                       .map(function(e) {{ return e.name; }}).sort(byName);
    if (!names.length) names = ['MyDrafts'];
    if (W.project && names.indexOf(W.project) < 0) names.push(W.project);
    var want = W.project || localStorage.getItem('w_project') || names[0];
    if (names.indexOf(want) < 0) want = names[0];
    fillSelect(document.getElementById('w-project'), names, want);
    return loadDocs(want);
  }}).catch(function(e) {{ wError(e.message); }});
}}
function loadDocs(project, chosen) {{
  W.project = project;
  localStorage.setItem('w_project', project);
  return listDir('/' + project).then(function(entries) {{
    var names = entries.filter(function(e) {{ return !e.dir && isDoc(e.name); }})
                       .map(function(e) {{ return e.name; }}).sort(byName);
    var sel = document.getElementById('w-doc');
    fillSelect(sel, names, chosen || W.doc || localStorage.getItem('w_doc'));
    document.getElementById('w-empty').hidden = names.length > 0;
    if (!names.length) {{ showDoc('', ''); return null; }}
    return openDoc(sel.value);
  }});
}}
function showDoc(name, text) {{
  W.doc = name; W.dirty = false;
  var area = document.getElementById('w-text');
  area.value = text; area.disabled = !name;
  if (W.preview) renderPreview();
  wStatus('');
}}
function openDoc(name) {{
  if (!name) {{ showDoc('', ''); return Promise.resolve(); }}
  localStorage.setItem('w_doc', name);
  wStatus('web.write.loading');
  return readWhole('/' + W.project + '/' + name).then(function(text) {{ showDoc(name, text); }})
    .catch(function(e) {{ wStatus(''); wError(e.message); }});
}}
function saveNow() {{
  if (W.timer) {{ clearTimeout(W.timer); W.timer = null; }}
  if (!W.doc || !W.dirty) return Promise.resolve();
  if (W.saving) {{ W.again = true; return W.saving; }}
  var path = '/' + W.project + '/' + W.doc;
  var bytes = new TextEncoder().encode(document.getElementById('w-text').value);
  W.dirty = false;
  wStatus('web.write.saving');
  wError('');
  var p;
  if (bytes.length <= PIECE) {{
    p = fetch('/api/file?path=' + encodeURIComponent(path), {{ method: 'PUT', headers: {{ Authorization: authHeader,
        'Content-Type': 'text/plain; charset=utf-8', 'X-Phone-OS': '1' }}, body: bytes }}).then(filesOk);
  }} else {{
    var temp = path + '.up';
    p = sendPieces(temp, bytes).then(function() {{
      return post('/api/rename?path=' + encodeURIComponent(temp) + '&to=' + encodeURIComponent(path) + '&replace=1');
    }}).then(filesOk);
  }}
  W.saving = p.then(function() {{ wStatus(W.dirty ? 'web.write.unsaved' : 'web.write.saved'); }},
                    function(e) {{ W.dirty = true; wStatus('web.write.failed'); wError(e.message); }})
    .then(function() {{
      W.saving = false;
      if (W.again) {{ W.again = false; return saveNow(); }}
      return null;
    }});
  return W.saving;
}}
function newProject() {{
  var typed = prompt(t('web.write.prompt-project'), '');
  if (!typed) return;
  var name = typed.replace(/[^A-Za-z0-9_-]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 20);
  if (!validProject(name)) {{ wError(t('web.write.bad-name')); return; }}
  saveNow().then(function() {{ return post('/api/mkdir?path=' + encodeURIComponent('/' + name)); }})
    .then(function(r) {{ return (!r.ok && r.status !== 409) ? filesOk(r) : null; }})
    .then(function() {{ W.project = name; W.doc = ''; loadWrite(); }})
    .catch(function(e) {{ wError(e.message); }});
}}
function newDocument() {{
  var typed = prompt(t('web.write.prompt-document'), '');
  if (!typed) return;
  var name = safeName(typed);
  if (!isDoc(name)) name = name.slice(0, 33) + '.md';
  if (name.length > 36) {{ wError(t('web.write.bad-name')); return; }}
  var path = '/' + W.project + '/' + name;
  saveNow().then(function() {{ return post('/api/mkdir?path=' + encodeURIComponent('/' + W.project)); }})
    .then(function() {{
      return fetch('/api/file?path=' + encodeURIComponent(path), {{ method: 'PUT', headers: {{
          Authorization: authHeader, 'Content-Type': 'text/plain', 'X-Phone-OS': '1' }}, body: '' }});
    }}).then(filesOk)
    .then(function() {{ return loadDocs(W.project, name); }})
    .catch(function(e) {{ wError(e.message); }});
}}

// The preview: the device's Markdown, as HTML. Every character of the text is escaped before a tag is added.
function esc(s) {{ return s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;'); }}
function inline(s) {{
  s = esc(s);
  s = s.replace(/`([^`]+)`/g, '<code>$1</code>');
  s = s.replace(/\\*\\*([^*]+)\\*\\*/g, '<b>$1</b>').replace(/__([^_]+)__/g, '<b>$1</b>');
  s = s.replace(/\\*([^*\\s][^*]*)\\*/g, '<i>$1</i>');
  s = s.replace(/~~([^~]+)~~/g, '<s>$1</s>');
  return s;
}}
function renderMarkdown(text) {{
  var out = [], list = null, inCode = false, para = [];
  function flushPara() {{ if (para.length) {{ out.push('<p>' + para.map(inline).join('<br>') + '</p>'); para = []; }} }}
  function closeList() {{ if (list) {{ out.push('</' + list + '>'); list = null; }} }}
  function item(kind, body) {{
    flushPara();
    if (list !== kind) {{ closeList(); out.push('<' + kind + '>'); list = kind; }}
    out.push('<li>' + inline(body) + '</li>');
  }}
  text.split('\\n').forEach(function(line) {{
    var m;
    if (/^\\s*```/.test(line)) {{
      flushPara(); closeList();
      out.push(inCode ? '</code></pre>' : '<pre><code>');
      inCode = !inCode;
      return;
    }}
    if (inCode) {{ out.push(esc(line) + '\\n'); return; }}
    if (!line.trim()) {{ flushPara(); closeList(); return; }}
    if ((m = /^(#{{1,4}})\\s+(.*)$/.exec(line))) {{
      flushPara(); closeList();
      out.push('<h' + m[1].length + '>' + inline(m[2]) + '</h' + m[1].length + '>');
      return;
    }}
    if (/^\\s*([-*_])(\\s*\\1){{2,}}\\s*$/.test(line)) {{ flushPara(); closeList(); out.push('<hr>'); return; }}
    if ((m = /^\\s*[-*+]\\s+(.*)$/.exec(line))) {{ item('ul', m[1]); return; }}
    if ((m = /^\\s*\\d+\\.\\s+(.*)$/.exec(line))) {{ item('ol', m[1]); return; }}
    if ((m = /^>\\s?(.*)$/.exec(line))) {{
      flushPara(); closeList();
      out.push('<blockquote>' + inline(m[1]) + '</blockquote>');
      return;
    }}
    closeList();
    para.push(line);
  }});
  flushPara(); closeList();
  if (inCode) out.push('</code></pre>');
  return out.join('');
}}
function renderPreview() {{
  document.getElementById('w-preview').innerHTML = renderMarkdown(document.getElementById('w-text').value);
}}
function togglePreview() {{
  W.preview = !W.preview;
  if (W.preview) renderPreview();
  document.getElementById('w-preview').hidden = !W.preview;
  document.getElementById('w-text').hidden = W.preview;
  var btn = document.getElementById('w-preview-btn');
  btn.setAttribute('data-t', W.preview ? 'web.write.edit' : 'web.write.preview');
  btn.textContent = t(btn.getAttribute('data-t'));
}}

document.getElementById('w-text').addEventListener('input', function() {{
  W.dirty = true;
  wStatus('web.write.unsaved');
  if (W.timer) clearTimeout(W.timer);
  W.timer = setTimeout(saveNow, 3000);
}});
document.getElementById('w-save').addEventListener('click', function() {{ saveNow(); }});
document.getElementById('w-project').addEventListener('change', function(ev) {{
  var project = ev.target.value;
  saveNow().then(function() {{ W.doc = ''; return loadDocs(project); }}).catch(function(e) {{ wError(e.message); }});
}});
document.getElementById('w-doc').addEventListener('change', function(ev) {{
  var name = ev.target.value;
  saveNow().then(function() {{ return openDoc(name); }});
}});
document.getElementById('w-font').addEventListener('change', function(ev) {{
  localStorage.setItem('w_font', ev.target.value);
  applyFont(ev.target.value);
}});
document.getElementById('w-preview-btn').addEventListener('click', togglePreview);
document.getElementById('w-new-project').addEventListener('click', newProject);
document.getElementById('w-new-doc').addEventListener('click', newDocument);
window.addEventListener('beforeunload', function(ev) {{
  if (W.dirty || W.saving) {{ ev.preventDefault(); ev.returnValue = ''; }}
}});

// ---------- Log ----------
var LOG_PATH = '/system.log';
function showLog(text) {{
  var pre = document.getElementById('log-content');
  var emptyEl = document.getElementById('log-empty');
  var lines = text.split('\\n').filter(function(l) {{ return l.length > 0; }});
  if (lines.length === 0) {{ pre.textContent = ''; emptyEl.hidden = false; return; }}
  emptyEl.hidden = true;
  pre.textContent = lines.join('\\n');
}}
function loadLog() {{
  api('GET', '/api/file?path=' + LOG_PATH).then(function(r) {{
    // No log file yet is an empty log, not an error. The device sends the end of a long log.
    return r.ok ? r.text() : '';
  }}).then(showLog).catch(function() {{}});
}}
// The whole log: one answer holds only the end of a long log, so the pieces are asked for from 0 (from=) up to the
// size the device names in X-File-Size. The bytes are joined before they are decoded, because a piece may end in
// the middle of a character. A device that does not name the offset it answered from has no from= and is left at
// the end it showed.
function loadWholeLog() {{
  var button = document.getElementById('log-whole');
  var pieces = [], received = 0;
  button.disabled = true;
  function next() {{
    return api('GET', '/api/file?path=' + LOG_PATH + '&from=' + received).then(function(r) {{
      if (!r.ok || r.headers.get('X-File-From') !== String(received)) return false;
      var size = Number(r.headers.get('X-File-Size'));
      return r.arrayBuffer().then(function(buffer) {{
        var bytes = new Uint8Array(buffer);
        pieces.push(bytes);
        received += bytes.length;
        return bytes.length > 0 && received < size ? next() : true;
      }});
    }});
  }}
  next().then(function(done) {{
    button.disabled = false;
    if (!done) return;
    var all = new Uint8Array(received), at = 0;
    pieces.forEach(function(p) {{ all.set(p, at); at += p.length; }});
    showLog(new TextDecoder().decode(all));
  }}).catch(function() {{ button.disabled = false; }});
}}

document.getElementById('files-show-hidden').addEventListener('change', function() {{ loadFiles(); }});
document.getElementById('files-remove-mac').addEventListener('click', removeMacLeftovers);
document.getElementById('files-new-folder').addEventListener('click', newFolder);
document.getElementById('log-refresh').addEventListener('click', loadLog);
document.getElementById('log-whole').addEventListener('click', loadWholeLog);
document.getElementById('log-clear').addEventListener('click', function() {{
  if (!confirm(t('web.log.confirm-clear'))) return;
  api('DELETE', '/api/file?path=' + LOG_PATH, {{}}).then(function() {{ loadLog(); }});
}});

// ---------- Backup ----------
// The backup is a ZIP archive of settings.toml and contacts.toml as the device has them (WebApi::backup), saved
// as it comes; a restore sends the file back as it is, and the device checks everything before it writes.
// 4.0 sent its restore to /api/backup, a route the device does not have, so restoring never worked there.
document.getElementById('backup-export').addEventListener('click', function() {{
  var status = document.getElementById('backup-status');
  status.textContent = '';
  fetch('/api/backup', {{ headers: {{ Authorization: authHeader }} }}).then(function(r) {{
    if (!r.ok) throw new Error('HTTP ' + r.status);
    return r.blob();
  }}).then(function(blob) {{
    var a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'phone-os-backup.zip'; a.click();
  }}).catch(function(e) {{ status.textContent = t('web.form.error') + ': ' + e.message; }});
}});
document.getElementById('backup-restore').addEventListener('click', function() {{
  var input = document.getElementById('backup-import-input');
  if (!input.files.length) return;
  var status = document.getElementById('backup-status');
  var reader = new FileReader();
  reader.onload = function(e) {{
    var opts = {{ method: 'POST', headers: {{ Authorization: authHeader, 'X-Phone-OS': '1',
        'Content-Type': 'application/zip' }}, body: e.target.result }};
    fetch('/api/restore', opts).then(function(r) {{ return r.json(); }}).then(function(d) {{
      status.textContent = d.ok ? t('web.backup.restored') : (t('web.form.error') + ': ' + (d.error || ''));
    }}).catch(function() {{ status.textContent = t('web.form.error'); }});
  }};
  reader.readAsArrayBuffer(input.files[0]);
}});

// ---------- Language ----------
// An answer that is not ok (401, 404, 429) is an error object, never a catalog; a language the
// device does not have falls back to English.
function loadLang(code) {{
  return api('GET', '/api/lang/' + code).then(function(r) {{
    if (r.status === 404 && code !== 'en') return loadLang('en');
    if (!r.ok) throw new Error('lang ' + r.status);
    return r.json().then(function(d) {{
      // A language comes in pieces, because all of it does not fit one response buffer on the device: the
      // page's words, the labels of the form and, per tab, the help texts under its fields (loadHelp).
      // Without the labels a field is named by its key in the file (label()), without the help texts it
      // has no hint.
      return api('GET', '/api/lang/' + code + '/labels').then(function(l) {{
        return l.ok ? l.json() : {{}};
      }}).catch(function() {{ return {{}}; }}).then(function(labels) {{
        for (var k in labels) d[k] = labels[k];
        T = d; currentLang = code; helpLoaded = {{}}; applyTranslations();
      }});
    }});
  }});
}}

function populateLangSelect(langs) {{
  var sel = document.getElementById('lang-select');
  sel.innerHTML = '';
  langs.forEach(function(l) {{
    var opt = document.createElement('option');
    opt.value = l.code; opt.textContent = l.native;
    if (l.code === currentLang) opt.selected = true;
    sel.appendChild(opt);
  }});
}}

document.getElementById('lang-select').addEventListener('change', function() {{
  var code = this.value;
  loadLang(code).then(function() {{
    localStorage.setItem('pp_lang', code);
    populateLangSelect(window._langs || []);
    var active = document.querySelector('.panel.active');
    if (active) loadPanel(active.id.replace('panel-', ''), true);
  }});
}});

// ---------- Auth ----------
// The credential lives in sessionStorage: it dies with the tab. localStorage would keep it on the parent's
// phone for good, under an origin (http://192.168.4.1) that every ESP32 access point shares, so any page served
// at that address later could read it (decision D-26).
document.getElementById('auth-form').addEventListener('submit', function(e) {{
  e.preventDefault();
  var pw = document.getElementById('auth-pw').value;
  var errEl = document.getElementById('auth-error');
  errEl.hidden = true;
  authHeader = 'Basic ' + btoa(':' + pw);
  api('GET', '/api/state').then(function(r) {{
    if (r.ok) {{
      sessionStorage.setItem('pp_auth', authHeader);
      document.getElementById('auth-overlay').style.display = 'none';
      document.getElementById('app').style.display = 'flex';
      r.json().catch(function() {{ return {{}}; }}).then(init);
    }} else if (r.status === 429) {{
      errEl.textContent = t('web.auth.locked'); errEl.hidden = false;
    }} else {{
      errEl.textContent = t('web.auth.wrong'); errEl.hidden = false;
    }}
  }}).catch(function() {{
    errEl.textContent = t('web.form.error'); errEl.hidden = false;
  }});
}});

// ---------- Init ----------
// Runs once the password has been accepted, from the login form and from the stored credential,
// with the answer of /api/state. The language is, in this order: the one the parent chose on the page
// (pp_lang), the device's own interface language (the parents read the page in the language the child's
// device speaks), the browser's, English.
function init(state) {{
  var code = localStorage.getItem('pp_lang')
    || (state && state.language)
    || (navigator.language || '').split('-')[0] || 'en';
  loadLang(code).catch(function() {{}}).then(function() {{
    return api('GET', '/api/languages').then(function(r) {{ return r.json(); }});
  }}).then(function(langs) {{
    window._langs = langs;
    populateLangSelect(langs);
    showPanel('status');
  }});
}}

(function() {{
  applyTranslations();
  var storedAuth = sessionStorage.getItem('pp_auth');
  if (!storedAuth) return;
  authHeader = storedAuth;
  api('GET', '/api/state').then(function(r) {{
    if (r.ok) {{
      document.getElementById('auth-overlay').style.display = 'none';
      document.getElementById('app').style.display = 'flex';
      r.json().catch(function() {{ return {{}}; }}).then(init);
    }} else {{
      sessionStorage.removeItem('pp_auth');
    }}
  }}).catch(function() {{}});
}})();
"""

    # Build full HTML
    lines = [
        "<!doctype html>",
        '<html lang="en">',
        "<head>",
        '<meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width,initial-scale=1">',
        "<title>Draftling</title>",
        f"<style>{css}</style>",
        "</head>",
        "<body>",
        "",
        '<div id="auth-overlay">',
        '  <h1 data-t="web.auth.title"></h1>',
        '  <form id="auth-form">',
        '    <label data-t="web.auth.password"></label>',
        '    <input type="password" id="auth-pw" autocomplete="current-password">',
        '    <button type="submit" data-t="web.auth.enter"></button>',
        "  </form>",
        '  <p id="auth-error" hidden></p>',
        "</div>",
        "",
        '<div id="app">',
        "  <header>",
        '    <h1 data-t="web.title"></h1>',
        '    <label>',
        '      <span data-t="web.lang.label"></span>',
        '      <select id="lang-select"></select>',
        "    </label>",
        "  </header>",
        "",
        '  <nav id="tabs">',
        '    <button data-tab="status"   data-t="web.tab.status"></button>',
        '    <button data-tab="write"    data-t="web.tab.write"></button>',
    ]
    lines += [f'    <button data-tab="{g["id"]}" data-t="{g["label"]}"></button>' for g in groups]
    lines += [
        '    <button data-tab="contacts" data-t="web.tab.contacts"></button>',
        '    <button data-tab="secrets"  data-t="web.tab.secrets"></button>',
        '    <button data-tab="files"    data-t="web.tab.files"></button>',
        '    <button data-tab="log"      data-t="web.tab.log"></button>',
        '    <button data-tab="backup"   data-t="web.tab.backup"></button>',
        "  </nav>",
        "",
        "  <main>",
        "",
        '    <div id="panel-write" class="panel">',
        '      <div class="write-bar">',
        '        <label><span data-t="web.write.project"></span> <select id="w-project"></select></label>',
        '        <button id="w-new-project" class="action-btn" data-t="web.write.new-project"></button>',
        '        <label><span data-t="web.write.document"></span> <select id="w-doc"></select></label>',
        '        <button id="w-new-doc" class="action-btn" data-t="web.write.new-document"></button>',
        "      </div>",
        '      <div class="write-bar">',
        '        <label><span data-t="web.write.font"></span> <select id="w-font">',
        '          <option value="sans" data-t="web.write.font-sans"></option>',
        '          <option value="serif" data-t="web.write.font-serif"></option>',
        '          <option value="mono" data-t="web.write.font-mono"></option>',
        "        </select></label>",
        '        <button id="w-preview-btn" class="action-btn" data-t="web.write.preview"></button>',
        '        <button id="w-save" class="btn-primary action-btn" data-t="web.write.save"></button>',
        '        <span id="w-status" class="w-status"></span>',
        "      </div>",
        '      <p id="w-error" class="status-err" hidden></p>',
        '      <textarea id="w-text" class="w-text font-sans" spellcheck="true"></textarea>',
        '      <div id="w-preview" class="w-preview font-sans" hidden></div>',
        '      <p id="w-empty" class="note" data-t="web.write.empty" hidden></p>',
        "    </div>",
        "",
        '    <div id="panel-status" class="panel">',
        '      <dl id="status-dl" class="dl-list"></dl>',
        '      <div style="display:flex;gap:.5rem;margin-top:1rem">',
        '        <button id="restart-btn"  class="btn-primary action-btn"',
        '                data-t="web.status.restart"></button>',
        '        <button id="wifi-extend-btn" class="btn-primary action-btn"',
        '                data-t="web.status.wifi-extend-btn"></button>',
        '        <button id="wifi-off-btn" class="btn-secondary action-btn"',
        '                data-t="web.status.wifi-off-btn"></button>',
        "      </div>",
        "    </div>",
        "",
    ]
    for g in groups:
        lines.append(f'    <div id="panel-{g["id"]}" class="panel">')
        if g["note"]:
            lines.append(f'      <p class="note" data-t="{g["note"]}"></p>')
        lines += [f'      <form id="form-{g["id"]}"></form>', "    </div>", ""]
    lines += [
        '    <div id="panel-contacts" class="panel">',
        '      <form id="form-contacts"></form>',
        "    </div>",
        "",
        '    <div id="panel-secrets" class="panel">',
        '      <form id="form-secrets"></form>',
        "    </div>",
        "",
        '    <div id="panel-files" class="panel">',
        '      <p id="files-path"></p>',
        '      <p id="files-error" class="status-err" hidden></p>',
        '      <p id="files-status" class="status-msg" hidden></p>',
        '      <div id="preview" hidden>',
        '        <div class="pv-bar">',
        '          <span id="pv-name" class="pv-name"></span>',
        '          <span id="pv-pdf-tools" class="pv-tools" hidden>',
        '            <button id="pv-prev" class="action-btn" data-t="web.preview.prev"></button>',
        '            <span id="pv-page" class="pv-page"></span>',
        '            <button id="pv-next" class="action-btn" data-t="web.preview.next"></button>',
        '            <button id="pv-zoom-out" class="action-btn" data-t="web.preview.zoom-out"></button>',
        '            <button id="pv-zoom-in" class="action-btn" data-t="web.preview.zoom-in"></button>',
        "          </span>",
        '          <button id="pv-download" class="action-btn" data-t="web.files.download"></button>',
        '          <button id="pv-close" class="action-btn" data-t="web.preview.close"></button>',
        "        </div>",
        '        <p id="pv-status" class="status-msg" hidden></p>',
        '        <div id="pv-body" class="pv-body"></div>',
        "      </div>",
        '      <div class="form-actions" style="margin-bottom:.5rem">',
        '        <label><input type="checkbox" id="files-show-hidden"> <span data-t="web.files.show-hidden"></span></label>',
        '        <button id="files-remove-mac" class="btn-secondary action-btn" data-t="web.files.remove-mac"></button>',
        "      </div>",
        "      <table>",
        "        <thead><tr>",
        '          <th data-t="web.files.path"></th>',
        '          <th data-t="web.files.size"></th>',
        "          <th></th>",
        "        </tr></thead>",
        '        <tbody id="files-tbody"></tbody>',
        "      </table>",
        '      <p id="files-empty" data-t="web.files.empty" hidden></p>',
        "      <div>",
        '        <label>',
        '          <span data-t="web.files.upload"></span>',
        '          <input type="file" id="files-upload-input" multiple>',
        "        </label>",
        '        <button id="files-new-folder" class="btn-secondary action-btn" data-t="web.files.new-folder"></button>',
        "      </div>",
        '      <div id="file-editor" hidden style="margin-top:1rem">',
        '        <textarea id="file-editor-text" class="field" style="width:100%"></textarea>',
        '        <div class="form-actions">',
        '          <button id="file-editor-save"   class="btn-primary action-btn"',
        '                  data-t="web.files.save"></button>',
        '          <button id="file-editor-cancel" class="btn-secondary action-btn"',
        '                  data-t="web.files.cancel"></button>',
        "        </div>",
        "      </div>",
        "    </div>",
        "",
        '    <div id="panel-log" class="panel">',
        '      <div class="form-actions" style="margin-bottom:.5rem">',
        '        <button id="log-refresh" class="btn-primary action-btn"',
        '                data-t="web.log.refresh"></button>',
        '        <button id="log-whole"   class="btn-secondary action-btn"',
        '                data-t="web.log.whole"></button>',
        '        <button id="log-clear"   class="btn-secondary action-btn"',
        '                data-t="web.log.clear"></button>',
        "      </div>",
        '      <pre id="log-content"></pre>',
        '      <p id="log-empty" data-t="web.log.empty" hidden></p>',
        "    </div>",
        "",
        '    <div id="panel-backup" class="panel">',
        "      <div class='form-actions'>",
        '        <button id="backup-export" class="btn-primary action-btn"',
        '                data-t="web.backup.export"></button>',
        "      </div>",
        '      <div style="margin-top:1rem">',
        '        <label>',
        '          <span data-t="web.backup.import"></span>',
        '          <input type="file" id="backup-import-input" accept=".zip"',
        '                 style="display:block;margin-top:.3rem">',
        "        </label>",
        '        <button id="backup-restore" class="btn-secondary action-btn"',
        '                style="margin-top:.5rem" data-t="web.backup.restore"></button>',
        '        <p id="backup-status" style="margin-top:.5rem"></p>',
        "      </div>",
        "    </div>",
        "",
        "  </main>",
        "</div>",
        "",
        "<script>",
        "(function() {",
    ]

    # Embed tab switching (needs to be before main JS so buttons exist)
    lines += [
        "document.querySelectorAll('#tabs button').forEach(function(btn) {",
        "  btn.addEventListener('click', function() { showPanel(btn.getAttribute('data-tab')); });",
        "});",
        "",
    ]

    lines += [js, PREVIEW_JS, "})();", "</script>", "</body>", "</html>", ""]
    return "\n".join(lines)


def run(check_mode):
    schema = load_schema()
    en_strings = load_en_toml()
    content = generate(schema, en_strings)

    out_path = os.path.join(ROOT, "web", "index.html")
    if check_mode:
        if not os.path.exists(out_path):
            print(f"gen_web --check: web/index.html missing", file=sys.stderr)
            print("Run scripts/gen_web.py to regenerate.", file=sys.stderr)
            return 1
        with open(out_path, encoding="utf-8") as f:
            existing = f.read()
        if existing != content:
            print("gen_web --check: web/index.html out of date", file=sys.stderr)
            print("Run scripts/gen_web.py to regenerate.", file=sys.stderr)
            return 1
        print("gen_web --check: web/index.html up to date")
        return 0
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as f:
        f.write(content)
    print(f"wrote web/index.html ({len(content)} bytes)")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--check", action="store_true",
                    help="fail if web/index.html is out of date")
    args = ap.parse_args()
    sys.exit(run(args.check))


if __name__ == "__main__":
    main()
