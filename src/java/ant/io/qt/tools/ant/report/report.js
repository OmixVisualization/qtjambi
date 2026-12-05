/* QtJambi test report: renders window.QTJ_REPORT (data.js) as overview, matrix, problems and detail views. */
(function () {
  "use strict";
  var D = window.QTJ_REPORT;
  var view = document.getElementById("view");
  if (!D) {
    view.innerHTML = '<p class="empty">data.js is missing or incomplete.</p>';
    return;
  }

  // ------------------------------------------------------------ status meta data
  var STATUS = {
    P: { label: "passed", rank: 2 },
    F: { label: "failed", rank: 6 },
    E: { label: "error", rank: 7 },
    C: { label: "crash", rank: 9 },
    T: { label: "timeout", rank: 8 },
    S: { label: "skipped", rank: 1 },
    N: { label: "not run", rank: 3 },
    f: { label: "known: failed", rank: 4 },
    e: { label: "known: error", rank: 4 },
    c: { label: "known: crash", rank: 4 },
    t: { label: "known: timeout", rank: 4 },
    "-": { label: "not present", rank: 0 },
    ".": { label: "", rank: 0 }
  };
  function rank(s) { return (STATUS[s] || STATUS["-"]).rank; }
  function isProblem(s) { return rank(s) >= 6; }
  function isKnown(s) { return s === "f" || s === "e" || s === "c" || s === "t"; }
  function worse(a, b) { return rank(b) > rank(a) ? b : a; }

  function esc(s) {
    return String(s == null ? "" : s).replace(/[&<>"']/g, function (c) {
      return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c];
    });
  }
  function str(i) { return i == null ? null : D.strings[i]; }
  function store(key, value) { try { localStorage.setItem("qtj-report-" + key, JSON.stringify(value)); } catch (e) { /* ignore */ } }
  function load(key, fallback) {
    try { var v = localStorage.getItem("qtj-report-" + key); return v == null ? fallback : JSON.parse(v); } catch (e) { return fallback; }
  }
  /** Result timestamps are UTC (as written by Ant's XML formatter): shown in the viewer's local time. */
  function fmtTime(utc) {
    if (!utc) return "";
    var d = new Date(utc + "Z");
    if (isNaN(d.getTime())) return utc.replace("T", " ");
    var pad = function (n) { return (n < 10 ? "0" : "") + n; };
    return d.getFullYear() + "-" + pad(d.getMonth() + 1) + "-" + pad(d.getDate()) + " " + pad(d.getHours()) + ":" + pad(d.getMinutes());
  }
  function fmtDuration(sec) {
    sec = Math.round(sec || 0);
    var h = Math.floor(sec / 3600), m = Math.floor(sec % 3600 / 60), s = sec % 60;
    return h ? h + " h " + m + " min" : m ? m + " min " + s + " s" : s + " s";
  }
  function badge(s, text) {
    return '<span class="badge st-' + esc(s) + '">' + esc(text || STATUS[s].label) + "</span>";
  }

  // ------------------------------------------------------------ configurations
  var configs = D.configs;
  var multiVersion = configs.some(function (c) { return c.version !== configs[0].version; });
  configs.forEach(function (c) {
    // nearly everything is tested as release: only debug is named (windows-x64 debug)
    var kind = c.kind === "release" ? "" : c.kind;
    var parts = [c.os];
    if (c.arch) parts.push(c.arch);
    if (kind) parts.push(kind);
    if (c.jdk) parts.push("JDK " + c.jdk);
    c.label = (multiVersion ? c.version + " " : "") + parts.join(" ");
    // matrix columns are grouped by OS family; the column label is the rest of the configuration
    var variant = c.os.indexOf(c.family + "-") === 0 ? c.os.substring(c.family.length + 1) : (c.os === c.family ? "" : c.os);
    c.short = [variant, c.arch, kind, c.jdk ? "jdk" + c.jdk : ""].filter(Boolean).join(" ") || c.os;
    c.group = c.family;
  });

  // QtJambi versions in configuration order, each with the Qt version(s) its configurations ran with
  var versions = [];
  configs.forEach(function (c, k) {
    var v = versions.length && versions[versions.length - 1];
    if (!v || v.name !== c.version) versions.push(v = { name: c.version, cfgs: [], qt: [] });
    v.cfgs.push(k);
    if (c.qt && v.qt.indexOf(c.qt) < 0) v.qt.push(c.qt);
  });
  versions.forEach(function (v) {
    v.label = "QtJambi " + v.name + (v.qt.length ? " · Qt " + v.qt.join(", ") : "");
  });

  // ------------------------------------------------------------ per class aggregation
  D.classes.forEach(function (cls, ci) {
    cls.index = ci;
    var dot = cls.n.lastIndexOf(".");
    cls.simple = cls.n.substring(dot + 1);
    cls.pkg = cls.n.substring(0, dot);
    cls.agg = [];
    for (var k = 0; k < configs.length; k++) {
      var w = cls.c.charAt(k) === "." ? "-" : cls.c.charAt(k);
      var present = cls.c.charAt(k) !== "-";
      if (w === "-" && present) w = cls.m.length ? "-" : "P";
      cls.m.forEach(function (m) { w = worse(w, m[1].charAt(k)); });
      if (present && w === "-") w = "P";
      cls.agg.push(w);
    }
    // changes since the previous run ("mi:cfg" -> n new problem, f fixed) and history ("mi:cfg" -> statuses)
    cls.changes = {};
    (cls.x || "").split(",").forEach(function (e) {
      if (!e) return;
      var p = e.split("=");
      cls.changes[p[0]] = p[1];
    });
    cls.h = cls.h || {};
  });
  var hasHistory = configs.some(function (c) { return c.history && c.history.length; });

  // ------------------------------------------------------------ routing
  var routes = { "": renderOverview, matrix: renderMatrix, problems: renderProblems, known: renderKnown, test: renderTest };
  function route() {
    var hash = location.hash.replace(/^#\/?/, "");
    var parts = hash.split("/");
    var name = parts[0] || "";
    var fn = routes[name] || renderOverview;
    Array.prototype.forEach.call(document.querySelectorAll("#nav a[data-view]"), function (a) {
      var v = a.getAttribute("data-view");
      a.classList.toggle("active", v === (name || "overview") || (name === "test" && v === "matrix"));
    });
    fn(parts.slice(1));
    if (name !== "matrix") window.scrollTo(0, 0);
  }
  window.addEventListener("hashchange", route);

  document.getElementById("title").textContent = D.title || "QtJambi Test Results";
  document.getElementById("meta").textContent = versions.map(function (v) { return v.label; }).join(" | ") +
    " · generated " + D.generated + " · " + configs.length + " configurations · " + D.classes.length + " test classes";

  // ------------------------------------------------------------ overview
  function totals() {
    var t = { P: 0, F: 0, E: 0, C: 0, T: 0, S: 0, N: 0, K: 0 };
    configs.forEach(function (c) {
      Object.keys(c.counts).forEach(function (s) {
        if (isKnown(s)) t.K += c.counts[s];
        else t[s] = (t[s] || 0) + c.counts[s];
      });
    });
    return t;
  }

  function problemEntries() {
    // one entry per test (class level or method) with all configurations where it is a problem
    var list = [];
    D.classes.forEach(function (cls) {
      var classCfgs = [];
      for (var k = 0; k < configs.length; k++) if (isProblem(cls.c.charAt(k))) classCfgs.push(k);
      if (classCfgs.length) list.push({ cls: cls, mi: -1, cfgs: classCfgs });
      cls.m.forEach(function (m, mi) {
        var cfgs = [];
        for (var k = 0; k < configs.length; k++) if (isProblem(m[1].charAt(k))) cfgs.push(k);
        if (cfgs.length) list.push({ cls: cls, mi: mi, cfgs: cfgs });
      });
    });
    return list;
  }

  function renderOverview() {
    var t = totals();
    var executed = t.P + t.F + t.E + t.C + t.T + t.K;
    var html = '<h2>Total</h2><div class="tiles">' +
      tile(executed, "tests run", "") +
      tile(t.P, "passed", "good") +
      tile(t.F + t.E, "failed", t.F + t.E ? "bad" : "") +
      tile(t.C + t.T, "crashes / timeouts", t.C + t.T ? "crash" : "") +
      tile(t.K, "known failures", "") +
      tile(t.S, "skipped", "") +
      tile(t.N, "not run", "") +
      "</div>";

    var problems = problemEntries();
    html += "<h2>Problems (" + problems.length + ")</h2>";
    if (!problems.length) {
      html += '<div class="list"><div class="empty">No failures, crashes or timeouts.</div></div>';
    } else {
      html += '<div class="list">';
      problems.slice(0, 40).forEach(function (p) { html += problemItem(p); });
      if (problems.length > 40) html += '<div class="item"><a href="#/problems">show all ' + problems.length + " …</a></div>";
      html += "</div>";
    }

    if (hasHistory) html += renderChanges();

    html += "<h2>Configurations</h2>";
    versions.forEach(function (v) {
      if (multiVersion) html += "<h3 class=\"version\">" + esc(v.label) + "</h3>";
      html += "<div class=\"cards\">";
      v.cfgs.forEach(function (k) { html += configCard(configs[k], k); });
      html += "</div>";
    });
    view.innerHTML = html;
    Array.prototype.forEach.call(view.querySelectorAll("a[data-only]"), function (a) {
      a.addEventListener("click", function () {
        var k = +a.getAttribute("data-only");
        store("hidden", configs.map(function (c, i) { return i !== k; }));
        store("filter", "problems");
      });
    });
  }

  /** Tests that became a problem or were fixed since the previous run of their configuration. */
  function renderChanges() {
    var groups = { n: [], f: [] };
    D.classes.forEach(function (cls) {
      var byTest = {};
      Object.keys(cls.changes).forEach(function (key) {
        var p = key.split(":"), mi = +p[0], k = +p[1], type = cls.changes[key];
        var id = type + mi;
        (byTest[id] = byTest[id] || { cls: cls, mi: mi, type: type, cfgs: [] }).cfgs.push(k);
      });
      Object.keys(byTest).forEach(function (id) { groups[byTest[id].type].push(byTest[id]); });
    });
    var html = "<h2>Changes since the previous run</h2>";
    if (!groups.n.length && !groups.f.length)
      return html + '<div class="list"><div class="empty">No new problems and nothing fixed.</div></div>';
    [["n", "new problems"], ["f", "fixed"]].forEach(function (g) {
      var list = groups[g[0]];
      if (!list.length) return;
      html += '<h3 class="version">' + list.length + " " + esc(g[1]) + '</h3><div class="list">';
      list.slice(0, 60).forEach(function (t) {
        var statuses = t.mi < 0 ? t.cls.c : t.cls.m[t.mi][1];
        html += '<div class="item"><div class="head">' +
          (g[0] === "n" ? badge(t.cfgs.reduce(function (w, k) { return worse(w, statuses.charAt(k)); }, "-")) : badge("P", "fixed")) +
          ' <a class="mono" href="' + testLink(t.cls, t.mi) + '">' + esc(testName(t.cls, t.mi)) + "</a>" +
          ' <span class="muted">' + esc(t.cls.pkg) + "</span></div>" +
          '<div class="cfgs">' + t.cfgs.map(function (k) { return '<span class="chip">' + esc(configs[k].label) + "</span>"; }).join("") + "</div></div>";
      });
      if (list.length > 60) html += '<div class="item muted">… and ' + (list.length - 60) + " more (matrix filter \"changed since the previous run\")</div>";
      html += "</div>";
    });
    return html;
  }

  function configCard(c, k) {
    var n = c.counts, bad = (n.F || 0) + (n.E || 0) + (n.C || 0) + (n.T || 0);
    var total = Object.keys(n).reduce(function (a, s) { return a + n[s]; }, 0) || 1;
    var previous = c.history && c.history.length ? c.history[c.history.length - 1] : null;
    return '<div class="card ' + (bad ? "has-problems" : "ok") + '">' +
      "<h3>" + esc(c.label) + "</h3>" +
      '<div class="sub">' + esc([c.qt ? "Qt " + c.qt + (c.qtInferred ? " (assumed)" : "") : "", c.toolchain, c.host,
        c.launcher === "platform" ? "JUnit Platform" : "Ant junit",
        c.newest && c.newest !== c.timestamp ? fmtTime(c.timestamp) + " – " + fmtTime(c.newest) : fmtTime(c.timestamp),
        c.wall != null ? fmtDuration(c.wall) + " wall clock" : fmtDuration(c.duration),
        c.crashedJvms ? c.crashedJvms + " crashed JVMs" : ""].filter(Boolean).join(" · ")) + "</div>" +
      (previous ? '<div class="sub">since ' + esc(fmtTime(previous)) + ": " +
        '<span class="' + (c.newProblems ? "warn" : "") + '">+' + (c.newProblems || 0) + " new</span>, " + (c.fixed || 0) + " fixed</div>" : "") +
      '<div class="counts">' + ["P", "F", "E", "C", "T", "f", "e", "c", "t", "S", "N"].filter(function (s) { return n[s]; }).map(function (s) {
        return '<span><span class="dot st-' + s + '"></span> ' + n[s] + " " + esc(STATUS[s].label) + "</span>";
      }).join("") + "</div>" +
      '<div class="bar">' + ["P", "F", "E", "C", "T", "f", "e", "c", "t", "N", "S"].filter(function (s) { return n[s]; }).map(function (s) {
        return '<span class="st-' + s + '" style="width:' + (100 * n[s] / total).toFixed(2) + '%"></span>';
      }).join("") + "</div>" +
      '<div class="sub" style="margin-top:6px"><a href="#/matrix" data-only="' + k + '">show in matrix</a></div>' +
      "</div>";
  }

  function tile(num, label, cls) {
    return '<div class="tile ' + cls + '"><div class="num">' + num.toLocaleString("en-US") + '</div><div class="lbl">' + esc(label) + "</div></div>";
  }

  function testName(cls, mi) {
    return mi < 0 ? cls.simple + " (class)" : cls.simple + "." + cls.m[mi][0];
  }
  function testLink(cls, mi) {
    return "#/test/" + cls.index + "/" + mi;
  }

  function problemItem(p) {
    var cls = p.cls, first = cls.d[p.mi + ":" + p.cfgs[0]] || {};
    var status = p.cfgs.reduce(function (w, k) {
      return worse(w, p.mi < 0 ? cls.c.charAt(k) : cls.m[p.mi][1].charAt(k));
    }, "-");
    var msg = str(first.msg) || str(first.y) || "";
    return '<div class="item"><div class="head">' + badge(status) +
      ' <a class="mono" href="' + testLink(cls, p.mi) + '">' + esc(testName(cls, p.mi)) + "</a>" +
      ' <span class="muted">' + esc(cls.pkg) + "</span>" +
      ' <span class="muted">· ' + p.cfgs.length + " of " + configs.length + " configurations</span></div>" +
      (msg ? '<div class="msg">' + esc(msg.length > 300 ? msg.substring(0, 300) + " …" : msg) + "</div>" : "") +
      '<div class="cfgs">' + p.cfgs.map(function (k) { return '<span class="chip">' + esc(configs[k].label) + "</span>"; }).join("") + "</div></div>";
  }

  // ------------------------------------------------------------ matrix
  var FILTERS = {
    problems: "problems only",
    changed: "changed since the previous run",
    diff: "differences between configurations",
    known: "problems incl. known failures",
    skipped: "skipped only",
    all: "all"
  };

  function rowMatches(statuses, filter, hidden) {
    var visible = [];
    for (var k = 0; k < configs.length; k++) if (!hidden[k]) visible.push(statuses.charAt ? statuses.charAt(k) : statuses[k]);
    switch (filter) {
      case "all": return true;
      case "problems": return visible.some(isProblem);
      case "known": return visible.some(function (s) { return isProblem(s) || isKnown(s); });
      case "skipped": return visible.some(function (s) { return s === "S"; });
      case "diff":
        var seen = {};
        visible.forEach(function (s) {
          if (s === "-") return;
          seen[isKnown(s) ? "K" : s === "N" ? "N" : s] = true;
        });
        return Object.keys(seen).length > 1;
    }
    return true;
  }

  function renderMatrix() {
    var filter = load("filter", "problems");
    if (!FILTERS[filter]) filter = "problems";
    var hidden = load("hidden", []);
    if (hidden.length !== configs.length) hidden = configs.map(function () { return false; });
    var text = load("text", "");
    var open = load("open", {});

    var groups = [];
    configs.forEach(function (c, k) {
      var g = groups.length && groups[groups.length - 1];
      if (!g || g.name !== c.group) groups.push(g = { name: c.group, cfgs: [] });
      g.cfgs.push(k);
    });

    var html = '<div class="controls">' +
      '<select id="f-filter">' + Object.keys(FILTERS).map(function (f) {
        return '<option value="' + f + '"' + (f === filter ? " selected" : "") + ">" + esc(FILTERS[f]) + "</option>";
      }).join("") + "</select>" +
      '<input type="search" id="f-text" placeholder="filter by class or method" value="' + esc(text) + '">' +
      '<button id="f-expand" class="chip" type="button">expand all</button>' +
      '<button id="f-collapse" class="chip" type="button">collapse all</button>' +
      "</div>" +
      versions.map(function (v, vi) {
        var allShown = v.cfgs.every(function (k) { return !hidden[k]; });
        return '<div class="controls chips" id="f-cfgs-' + vi + '">' +
          (multiVersion ? '<label class="chip version"><input type="checkbox" data-version="' + vi + '"' + (allShown ? " checked" : "") + "> " + esc(v.label) + "</label>" : "") +
          v.cfgs.map(function (k) {
            return '<label class="chip"><input type="checkbox" data-k="' + k + '"' + (hidden[k] ? "" : " checked") + "> " + esc(configs[k].label) + "</label>";
          }).join("") + "</div>";
      }).join("") +
      '<div class="controls legend">' + ["P", "F", "E", "C", "T", "f", "S", "N"].map(function (s) {
        return '<span><span class="cell st-' + s + '"></span>' + esc(STATUS[s].label) + "</span>";
      }).join("") + "</div>";

    var visibleCfgs = [];
    configs.forEach(function (c, k) { if (!hidden[k]) visibleCfgs.push(k); });

    // header: version row (several versions only), OS family row and configuration row
    var headRows = multiVersion ? 3 : 2;
    var head = '<thead><tr><th class="name" rowspan="' + headRows + '">Test</th>';
    if (multiVersion) {
      versions.forEach(function (v) {
        var n = v.cfgs.filter(function (k) { return !hidden[k]; }).length;
        if (n) head += '<th class="grp ver" colspan="' + n + '" title="' + esc(v.label) + '">' + esc(v.name) + "</th>";
      });
      head += '<th rowspan="' + headRows + '"></th></tr><tr>';
    }
    groups.forEach(function (g) {
      var n = g.cfgs.filter(function (k) { return !hidden[k]; }).length;
      if (n) head += '<th class="grp" colspan="' + n + '" title="' + esc(g.name) + '">' + esc(g.name) + "</th>";
    });
    head += (multiVersion ? "" : '<th rowspan="2"></th>') + "</tr><tr>";
    var firstOfGroup = {};
    groups.forEach(function (g) {
      var vis = g.cfgs.filter(function (k) { return !hidden[k]; });
      if (vis.length) firstOfGroup[vis[0]] = true;
    });
    visibleCfgs.forEach(function (k) {
      head += '<th class="cfg' + (firstOfGroup[k] ? " first" : "") + '" title="' + esc(configs[k].label) + '">' + esc(configs[k].short) + "</th>";
    });
    head += "</tr></thead>";

    var needle = text.trim().toLowerCase();
    var body = "", shownClasses = 0, shownMethods = 0;
    D.classes.forEach(function (cls) {
      var classText = cls.n.toLowerCase();
      var classHit = !needle || classText.indexOf(needle) >= 0;
      var methods = [];
      var changed = function (mi) {
        for (var k = 0; k < configs.length; k++) if (!hidden[k] && cls.changes[mi + ":" + k]) return true;
        return false;
      };
      cls.m.forEach(function (m, mi) {
        if (!classHit && m[0].toLowerCase().indexOf(needle) < 0) return;
        if (filter === "changed" ? !changed(mi) : !rowMatches(m[1], filter, hidden)) return;
        methods.push(mi);
      });
      if (!methods.length) {
        // no matching method: show the class only for its own (class level) result
        if (!classHit) return;
        if (filter === "changed" ? !changed(-1)
            : filter !== "all" && !rowMatches(cls.c.replace(/\./g, "-"), filter, hidden) && !(cls.m.length === 0 && rowMatches(cls.agg, filter, hidden))) return;
      }
      shownClasses++;
      var isOpen = !!open[cls.n] || (needle && !classHit);
      body += '<tr class="cls' + (isOpen ? " open" : "") + '" data-cls="' + esc(cls.n) + '"><td class="name" title="' + esc(cls.n) + '">' +
        esc(cls.simple) + ' <span class="pkg">' + esc(cls.pkg) + "</span></td>";
      visibleCfgs.forEach(function (k) {
        body += cell(cls.agg[k], testLink(cls, isProblem(cls.c.charAt(k)) ? -1 : firstProblemMethod(cls, k)), configs[k].label, firstOfGroup[k]);
      });
      body += '<td class="sum">' + cls.m.length + " Tests</td></tr>";
      if (isOpen) {
        methods.forEach(function (mi) {
          shownMethods++;
          var m = cls.m[mi];
          body += '<tr class="meth"><td class="name" title="' + esc(cls.n + "." + m[0]) + '"><a href="' + testLink(cls, mi) + '">' + esc(m[0]) + "</a></td>";
          visibleCfgs.forEach(function (k) {
            body += cell(m[1].charAt(k), testLink(cls, mi), configs[k].label, firstOfGroup[k]);
          });
          body += '<td class="sum"></td></tr>';
        });
      }
    });
    if (!shownClasses) body = '<tr><td class="empty" colspan="' + (visibleCfgs.length + 2) + '">No tests match this filter.</td></tr>';

    html += '<div class="matrix-wrap"><table class="matrix">' + head + "<tbody>" + body + "</tbody></table></div>" +
      '<p class="muted">' + shownClasses + " classes shown. Click a class to expand its methods, click a cell to open the details.</p>";
    var scroll = window.scrollY;
    view.innerHTML = html;
    window.scrollTo(0, scroll);

    document.getElementById("f-filter").addEventListener("change", function (e) { store("filter", e.target.value); renderMatrix(); });
    var textInput = document.getElementById("f-text"), timer = null;
    textInput.addEventListener("input", function () {
      clearTimeout(timer);
      timer = setTimeout(function () {
        store("text", textInput.value);
        renderMatrix();
        var t = document.getElementById("f-text");
        t.focus();
        t.setSelectionRange(t.value.length, t.value.length);
      }, 250);
    });
    document.getElementById("f-expand").addEventListener("click", function () {
      D.classes.forEach(function (c) { open[c.n] = true; });
      store("open", open);
      renderMatrix();
    });
    document.getElementById("f-collapse").addEventListener("click", function () { store("open", {}); renderMatrix(); });
    Array.prototype.forEach.call(document.querySelectorAll("[id^=f-cfgs] input"), function (box) {
      box.addEventListener("change", function () {
        if (box.hasAttribute("data-version")) {
          versions[+box.getAttribute("data-version")].cfgs.forEach(function (k) { hidden[k] = !box.checked; });
        } else {
          hidden[+box.getAttribute("data-k")] = !box.checked;
        }
        store("hidden", hidden);
        renderMatrix();
      });
    });
    Array.prototype.forEach.call(view.querySelectorAll("tr.cls td.name"), function (td) {
      td.addEventListener("click", function () {
        var name = td.parentNode.getAttribute("data-cls");
        if (open[name]) delete open[name]; else open[name] = true;
        store("open", open);
        renderMatrix();
      });
    });
  }

  function firstProblemMethod(cls, k) {
    var best = -1, bestRank = 0;
    cls.m.forEach(function (m, mi) {
      var r = rank(m[1].charAt(k));
      if (r > bestRank) { bestRank = r; best = mi; }
    });
    return best >= 0 && bestRank > rank("P") ? best : (cls.m.length ? 0 : -1);
  }

  function cell(s, href, cfgLabel, first) {
    var cls = "c" + (first ? " first" : "");
    if (s === "-") return '<td class="' + cls + '" title="' + esc(cfgLabel) + ': not present"></td>';
    return '<td class="' + cls + '"><a class="st-' + esc(s) + '" href="' + href + '" title="' + esc(cfgLabel + ": " + STATUS[s].label) + '"></a></td>';
  }

  // ------------------------------------------------------------ problems, grouped by message
  function normalize(msg) {
    return String(msg || "").replace(/0x[0-9a-fA-F]+/g, "0x…").replace(/\d+/g, "#").replace(/\s+/g, " ").trim().substring(0, 400);
  }

  function renderProblems() {
    var clusters = {};
    D.classes.forEach(function (cls) {
      Object.keys(cls.d).forEach(function (key) {
        var d = cls.d[key];
        if (!isProblem(d.s) && !isKnown(d.s)) return;
        var parts = key.split(":"), mi = +parts[0], k = +parts[1];
        var label = str(d.msg) || str(d.y) || "(no message)";
        var id = d.s.toUpperCase() + "|" + (str(d.y) || "") + "|" + normalize(label);
        var c = clusters[id] || (clusters[id] = { id: id, status: d.s, type: str(d.y), message: label, known: str(d.k), hits: [], cfgs: {} });
        c.status = worse(c.status, d.s);
        c.hits.push({ cls: cls, mi: mi, k: k });
        c.cfgs[k] = true;
      });
    });
    var list = Object.keys(clusters).map(function (id) { return clusters[id]; });
    list.sort(function (a, b) { return rank(b.status) - rank(a.status) || b.hits.length - a.hits.length; });
    var html = "<h2>Problems by cause (" + list.length + ")</h2>" +
      '<p class="muted">Identical messages (ignoring numbers and addresses) grouped across all configurations.</p>';
    if (!list.length) {
      view.innerHTML = html + '<div class="list"><div class="empty">No failures, crashes or timeouts.</div></div>';
      return;
    }
    html += '<div class="list">';
    list.forEach(function (c) {
      var tests = {};
      c.hits.forEach(function (h) {
        var key = h.cls.index + "/" + h.mi;
        (tests[key] = tests[key] || { cls: h.cls, mi: h.mi, cfgs: [] }).cfgs.push(h.k);
      });
      var testList = Object.keys(tests).map(function (key) { return tests[key]; });
      html += '<div class="item"><div class="head">' + badge(c.status) +
        (c.type ? ' <span class="mono muted">' + esc(c.type) + "</span>" : "") +
        ' <span class="muted">· ' + testList.length + " tests · " + Object.keys(c.cfgs).length + " configurations</span></div>" +
        (c.known ? '<div class="known-note">known: ' + esc(c.known) + "</div>" : "") +
        '<div class="msg">' + esc(c.message.length > 600 ? c.message.substring(0, 600) + " …" : c.message) + "</div>" +
        '<div class="tests">' + testList.slice(0, 30).map(function (t) {
          return '<div><a class="mono" href="' + testLink(t.cls, t.mi) + '">' + esc(testName(t.cls, t.mi)) + "</a> " +
            '<span class="muted">' + t.cfgs.map(function (k) { return esc(configs[k].label); }).join(", ") + "</span></div>";
        }).join("") + (testList.length > 30 ? '<div class="muted">… and ' + (testList.length - 30) + " more</div>" : "") + "</div></div>";
    });
    view.innerHTML = html + "</div>";
  }

  // ------------------------------------------------------------ test detail
  function renderTest(args) {
    var cls = D.classes[+args[0]], mi = +args[1];
    if (!cls || isNaN(mi)) { view.innerHTML = '<p class="empty">Test not found.</p>'; return; }
    var statuses = mi < 0 ? cls.c : cls.m[mi][1];
    var html = '<div class="detail-head"><h2>' + esc(cls.n + (mi < 0 ? "" : "." + cls.m[mi][0])) + "</h2>" +
      '<a href="#/matrix">back to matrix</a></div>';
    if (mi < 0) html += '<p class="muted">Problems of the class outside of individual test methods (e.g. JVM crash, failure in @BeforeClass).</p>';
    else if (cls.m.length > 1) {
      html += '<p class="muted">Other methods: ' + cls.m.map(function (m, i) {
        return i === mi ? "<strong>" + esc(m[0]) + "</strong>" : '<a href="' + testLink(cls, i) + '">' + esc(m[0]) + "</a>";
      }).join(" · ") + "</p>";
    }
    // problems first, then the rest in configuration order
    var order = configs.map(function (c, k) { return k; });
    order.sort(function (a, b) { return rank(statuses.charAt(b)) - rank(statuses.charAt(a)) || a - b; });
    order.forEach(function (k) {
      var s = statuses.charAt(k);
      if (mi < 0 && s === ".") s = cls.c.charAt(k) === "-" ? "-" : "P";
      var d = cls.d[mi + ":" + k] || {};
      var log = cls.l[k];
      var hist = cls.h[mi + ":" + k];
      var change = cls.changes[mi + ":" + k];
      html += '<div class="res"><div class="head">' + (s === "-" ? '<span class="badge st-N">not present</span>' : badge(s)) +
        ' <span class="cfg">' + esc(configs[k].label) + "</span>" +
        (change ? ' <span class="' + (change === "n" ? "warn" : "muted") + '">' + (change === "n" ? "new since the previous run" : "fixed since the previous run") + "</span>" : "") +
        (hist ? ' <span class="hist" title="earlier runs, oldest first">' + hist.split("").map(function (h, i) {
          var st = h === "." ? "P" : h;
          var when = fmtTime(configs[k].history[i]);
          return '<span class="cell st-' + esc(st) + '" title="' + esc(when + ": " + (STATUS[st] ? STATUS[st].label : st)) + '"></span>';
        }).join("") + '<span class="cell now st-' + esc(s === "." ? "P" : s) + '" title="this run"></span></span>' : "") +
        (d.t ? ' <span class="muted">' + d.t + " s</span>" : cls.t[k] != null && mi < 0 ? ' <span class="muted">' + cls.t[k] + " s</span>" : "") +
        (log ? ' <a href="' + esc(log) + '" target="_blank" rel="noopener">full class log</a>' : "") +
        "</div>";
      var body = "";
      if (d.k != null) body += '<div class="known-note">known: ' + esc(str(d.k)) + "</div>";
      if (d.msg != null || d.y != null) {
        body += '<div class="msg mono">' + (d.y != null ? '<span class="muted">' + esc(str(d.y)) + "</span>\n" : "") + esc(str(d.msg) || "") + "</div>";
      }
      if (s === "N") body += '<div class="muted">The class aborted earlier in this configuration; the test did not run.</div>';
      if (d.st) body += "<details" + (isProblem(s) ? " open" : "") + "><summary>Stack trace / output</summary><pre>" + esc(d.st) + "</pre></details>";
      if (d.log) body += "<details><summary>Log of this test</summary><pre>" + esc(d.log) + "</pre></details>";
      if (body) html += '<div class="body">' + body + "</div>";
      html += "</div>";
    });
    view.innerHTML = html;
  }

  // ------------------------------------------------------------ known issues
  function renderKnown() {
    var html = "<h2>Known failures</h2>" +
      '<p class="muted">From <code>tests.known-issues</code>. Matching results are shown muted and do not count as problems. Entries without hits are probably outdated.</p>';
    if (!D.known.length) {
      view.innerHTML = html + '<div class="list"><div class="empty">No entries.</div></div>';
      return;
    }
    html += '<table class="plain"><thead><tr><th>Line</th><th>Configuration</th><th>Test</th><th>Message (regex)</th><th>Reason</th><th>Hits</th></tr></thead><tbody>';
    D.known.forEach(function (k) {
      html += "<tr><td>" + k.line + '</td><td class="mono">' + esc(k.config) + '</td><td class="mono">' + esc(k.test) + '</td><td class="mono">' + esc(k.regex) +
        "</td><td>" + esc(k.reason) + "</td><td" + (k.hits ? "" : ' class="warn" title="no hits"') + ">" + k.hits + "</td></tr>";
    });
    view.innerHTML = html + "</tbody></table>";
  }

  route();
})();
