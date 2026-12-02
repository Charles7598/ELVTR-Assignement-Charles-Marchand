/* Cast simulator for the mockups. Rules from canon.md only:
   Deathbolt 1.75 s cast, 1 s GCD, a hit pushes the cast back 1.5 s,
   only a stun interrupts, moving cancels a cast (plan.md: "move cancel").
   Assumptions to confirm with the designer (listed on the page):
   - the GCD starts when the cast starts (WoW convention);
   - pushback cannot go below 0 s of progress, and has no limit per cast. */
(function () {
  /* queueWindow > 0 turns on the WoW-style spell queue (the validated page only; demo value) */
  const CFG = Object.assign({ castTime: 1.75, gcd: 1.0, pushback: 1.5, spell: "Deathbolt", endHold: 1.4, queueWindow: 0 }, window.DT_CFG || {});
  const S = { t: 0, state: "idle", elapsed: 0, gcdStart: -99, push: null, endAt: -99, endProg: 0, pushes: 0, queued: false, log: [] };
  let speed = 1, auto = true, autoT = 0, autoIdx = 0, last = performance.now();
  const SCEN = CFG.scen || [[0.3, "cast"], [1.95, "hit"], [5.2, "cast"], [6.2, "stun"], [8.0, "cast"], [8.7, "move"], [10.0, "cast"], [13.6, "loop"]];

  function gcdLeft() { return Math.max(0, CFG.gcd - (S.t - S.gcdStart)); }
  function end(kind) { S.state = kind; S.endAt = S.t; S.endProg = S.elapsed / CFG.castTime; if (kind === "success") S.lastSuccess = S.t; }
  const A = {
    cast() {
      if (S.state === "casting") { if (CFG.queueWindow && CFG.castTime - S.elapsed <= CFG.queueWindow) S.queued = true; return; }
      const g = gcdLeft(); if (g > 0) { if (CFG.queueWindow && g <= CFG.queueWindow) S.queued = true; return; }
      S.queued = false; S.state = "casting"; S.elapsed = 0; S.gcdStart = S.t; S.push = null; S.pushes = 0; S.log = []; },
    hit() { if (S.state !== "casting") return; const from = S.elapsed; S.elapsed = Math.max(0, from - CFG.pushback); S.push = { at: S.t, from, to: S.elapsed }; S.log.push(S.push); S.pushes++; },
    stun() { if (S.state === "casting") end("interrupted"); S.queued = false; },
    move() { if (S.state === "casting") end("cancelled"); S.queued = false; }
  };
  const FREEZE = {
    casting() { S.lastSuccess = -99; S.state = "casting"; S.elapsed = 0.62; S.gcdStart = S.t - 0.62; S.push = null; S.pushes = 0; S.log = []; S.queued = false; },
    pushback() { S.lastSuccess = -99; S.state = "casting"; S.push = { at: S.t - 0.1, from: 1.62, to: 0.12 }; S.elapsed = 0.22; S.gcdStart = S.t - 5; S.pushes = 1; S.log = [S.push]; S.queued = false; },
    interrupted() { S.lastSuccess = -99; S.state = "interrupted"; S.endAt = S.t - 0.25; S.endProg = 0.58; S.elapsed = 1.02; S.gcdStart = S.t - 5; S.push = null; S.queued = false; },
    success() { S.state = "success"; S.endAt = S.t - 0.12; S.lastSuccess = S.t - 0.12; S.endProg = 1; S.elapsed = CFG.castTime; S.gcdStart = S.t - 5; S.push = null; S.queued = false; },
    cancelled() { S.lastSuccess = -99; S.state = "cancelled"; S.endAt = S.t - 0.25; S.endProg = 0.35; S.elapsed = 0.61; S.gcdStart = S.t - 5; S.push = null; S.queued = false; },
    queued() { S.lastSuccess = -99; S.state = "casting"; S.elapsed = 1.5; S.gcdStart = S.t - 5; S.push = null; S.pushes = 0; S.log = []; S.queued = true; },
    pushback2() { S.lastSuccess = -99; S.state = "casting"; S.push = { at: S.t - 0.12, from: 0.95, to: 0 }; S.elapsed = 0.12; S.gcdStart = S.t - 5; S.pushes = 2; S.log = [{ at: S.t - 0.4, from: 1.62, to: 0.12 }, S.push]; }
  };

  function step(dt) {
    S.t += dt;
    if (S.state === "casting") {
      S.elapsed += dt;
      if (S.elapsed >= CFG.castTime) { S.elapsed = CFG.castTime; end("success"); }
    } else if (S.state !== "idle" && S.t - S.endAt > CFG.endHold) { S.state = "idle"; }
    if (S.queued && S.state !== "casting" && gcdLeft() <= 0) A.cast();
    if (auto) {
      autoT += dt;
      while (autoIdx < SCEN.length && autoT >= SCEN[autoIdx][0]) {
        const a = SCEN[autoIdx][1];
        if (a === "loop") { autoT = 0; autoIdx = 0; break; }
        A[a](); autoIdx++;
      }
    }
  }
  function view() {
    const g = gcdLeft();
    return {
      state: S.state, spell: CFG.spell, castTime: CFG.castTime, elapsed: S.elapsed,
      progress: Math.min(1, S.elapsed / CFG.castTime), remaining: Math.max(0, CFG.castTime - S.elapsed),
      sincePush: S.push ? S.t - S.push.at : Infinity,
      pushFrom: S.push ? S.push.from / CFG.castTime : 0, pushTo: S.push ? S.push.to / CFG.castTime : 0,
      pushback: CFG.pushback, pushes: S.pushes, sinceEnd: S.t - S.endAt, endProg: S.endProg,
      gcdLeft: g, gcdFrac: g / CFG.gcd, gcd: CFG.gcd, t: S.t, queued: S.queued, log: S.log, sinceSuccess: S.t - (S.lastSuccess === undefined ? -99 : S.lastSuccess)
    };
  }

  /* helpers shared by the mockups */
  window.DT = {
    clamp: (x, a, b) => Math.max(a, Math.min(b, x)),
    ease: (x) => 1 - Math.pow(1 - Math.max(0, Math.min(1, x)), 3),
    fmt: (x) => x.toFixed(1),
    swipe(slotEl, v) {
      const sw = slotEl.querySelector(".swipe"), hand = slotEl.querySelector(".hand");
      sw.style.setProperty("--g", v.gcdFrac.toFixed(4));
      if (hand) { hand.style.opacity = v.gcdFrac > 0 ? 1 : 0; hand.style.transform = "rotate(" + ((1 - v.gcdFrac) * 360).toFixed(1) + "deg)"; }
      slotEl.classList.toggle("is-casting", v.state === "casting");
    }
  };

  const frame = document.getElementById("frame"), wrap = document.getElementById("stageWrap");
  function fit() { const k = wrap.clientWidth / 1920; frame.style.transform = "scale(" + k + ")"; wrap.style.height = (1080 * k) + "px"; }
  window.addEventListener("resize", fit); fit();

  const btnAuto = document.getElementById("btnAuto"), btnSlow = document.getElementById("btnSlow"), btnBusy = document.getElementById("btnBusy"), readout = document.getElementById("readout");
  function setAuto(on) { auto = on; if (on) { autoT = 0; autoIdx = 0; S.state = "idle"; S.queued = false; S.log = []; if (speed === 0) speed = 1; } btnAuto.setAttribute("aria-pressed", String(on)); }
  btnAuto.addEventListener("click", () => setAuto(!auto || speed === 0));
  btnSlow.addEventListener("click", () => { const slow = speed !== 0.25; speed = slow ? 0.25 : 1; btnSlow.setAttribute("aria-pressed", String(slow)); });
  btnBusy.addEventListener("click", () => { const on = !frame.classList.contains("is-busy"); frame.classList.toggle("is-busy", on); btnBusy.setAttribute("aria-pressed", String(on)); });
  document.querySelectorAll("[data-freeze]").forEach((b) => b.addEventListener("click", () => {
    setAuto(false); FREEZE[b.dataset.freeze](); speed = 0; btnSlow.setAttribute("aria-pressed", "false");
  }));
  function play(a) { setAuto(false); if (speed === 0) speed = 1; A[a](); }
  document.querySelectorAll("[data-act]").forEach((b) => b.addEventListener("click", () => play(b.dataset.act)));
  window.addEventListener("keydown", (e) => {
    const k = { "1": "cast", "3": "cast", h: "hit", s: "stun", z: "move", w: "move" }[e.key.toLowerCase()];
    if (k) { play(k); e.preventDefault(); }
  });

  function loop(now) {
    const dt = Math.min(0.05, (now - last) / 1000) * speed; last = now;
    step(dt);
    const v = view();
    if (window.DT_RENDER) window.DT_RENDER(v);
    readout.textContent = (speed === 0 ? "figé · " : "") + "état : " + v.state + " · GCD " + v.gcdLeft.toFixed(2) + " s";
    requestAnimationFrame(loop);
  }
  requestAnimationFrame(loop);
})();
