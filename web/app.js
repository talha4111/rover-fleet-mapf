(() => {
  "use strict";

  const ROVER_COLORS = [
    "#ff6b6b", "#fcc419", "#51cf66", "#4dabf7",
    "#cc5de8", "#20c997", "#ff922b", "#f06595", "#94d82d"
  ];

  const TERRAIN_INFO = [
    { sym: ".", nameEn: "Plain", nameTr: "Düz Zemin", color: "#161e2e", border: "#26344f", label: "." },
    { sym: "T", nameEn: "Dust Storm", nameTr: "Toz Fırtınası", color: "#3a2b1c", border: "#73512a", label: "T" },
    { sym: "K", nameEn: "Cratered Rock", nameTr: "Kraterli Kaya", color: "#3a404d", border: "#5b6477", label: "K" },
    { sym: "~", nameEn: "Methane Lake", nameTr: "Metan Gölü", color: "#0e3e4d", border: "#1c7e96", label: "~" },
    { sym: "I", nameEn: "Ice Crust", nameTr: "Buz Kabuğu", color: "#7ccae6", border: "#b8ecfc", label: "I" },
    { sym: "X", nameEn: "Obstacle", nameTr: "Engel", color: "#20242e", border: "#485062", label: "X" },
    { sym: "L", nameEn: "Lava Trench", nameTr: "Lav Hendeği", color: "#4e1612", border: "#e64919", label: "L" },
    { sym: "C", nameEn: "Charging Pad", nameTr: "Şarj İstasyonu", color: "#123d28", border: "#34d399", label: "C" },
    { sym: "H", nameEn: "Delivery Ramp", nameTr: "Teslim Rampası", color: "#443012", border: "#d99216", label: "H" }
  ];

  const CHASSIS_TYPES = ["TRACKED", "JUMPER", "HOVER", "SLED", "ACROBAT"];

  const I18N = {
    en: {
      subtitle: "Multi-Robot Path Planning & Collision Avoidance (C++20)",
      connecting: "Connecting C++20 Engine...",
      nativeOnline: ms => `C++20 Engine (${ms} ms)`,
      demoMode: "Demo Mode (Browser)",
      scenario: "Scenario",
      seed: "Seed",
      generate: "Random Map",
      compare: "Compare Solvers",
      tabs: {
        cbs: "CBS (Best & Safe)",
        prioritized: "Prioritized A*",
        astar: "A* (Single)",
        dijkstra: "Dijkstra"
      },
      exploredArea: "Explored Area",
      showPaths: "Show Paths",
      editMap: "Edit Map",
      closeEditor: "Close Editor",
      mapText: "Map Text",
      terrainBrush: "Terrain Brush:",
      roverBrush: "Place / Remove Rover:",
      removeRover: "Remove Rover",
      energy: "Energy",
      solveMap: "Solve Map",
      reset: "Reset",
      prev: "Prev",
      play: "Play",
      pause: "Pause",
      next: "Next",
      end: "End",
      speed: "Speed",
      stepOf: (a, b) => `Step ${a} / ${b}`,
      frontierCells: n => `${n} cells checked`,
      stepLog: "Step Log",
      runSummary: "Run Summary",
      safeZero: "0 Collisions (Safe)",
      collisionWarn: "Collision Detected",
      singleAgentWarn: "No Collision Check",
      planTime: "Plan Time",
      cellsChecked: "Cells Checked",
      delivered: "Delivered",
      energyUsed: "Energy Used",
      totalSteps: "Total Steps",
      conflictsFixed: "Conflicts Fixed",
      stepsUnit: n => `${n} steps`,
      fleetTitle: "Rover Fleet",
      roversCount: n => `${n} Rovers`,
      battery: "Battery",
      spent: "Used",
      statusDelivered: "DELIVERED",
      statusUnreachable: "UNREACHABLE",
      statusWait: "WAITING",
      statusEnRoute: "EN ROUTE",
      benchmarkTitle: "Solver Comparison",
      benchmarkHint: "Click \"Compare Solvers\" to compare Dijkstra, A*, Prioritized A*, and CBS.",
      benchNodesHdr: "Cells Checked (Lower = Faster)",
      benchTimeHdr: "Plan Time (microseconds)",
      benchCols: ["Solver", "Deliv", "Energy", "Steps", "Fixed", "Safe"],
      yes: "YES",
      no: "NO",
      legendTitle: "Terrain Guide",
      modalTitle: "Scenario Map Text (.map)",
      close: "Close",
      loadSolve: "Load & Solve",
      scenarios: {
        bottleneck_cbs: "Bottleneck Bridge (CBS)",
        planetary_classic: "Planetary Classic",
        volcano_charging: "Volcano & Charging",
        warehouse_fleet: "Warehouse Fleet"
      },
      chassisNames: {
        TRACKED: "Tracked", JUMPER: "Jumper", HOVER: "Hover", SLED: "Sled", ACROBAT: "Acrobat"
      },
      capabilities: {
        TRACKED: "all-terrain", JUMPER: "vault-jump", HOVER: "aerial fly", SLED: "ice slide", ACROBAT: "jump + slide"
      }
    },
    tr: {
      subtitle: "Çoklu Robot Rota Planlama ve Çarpışma Önleme (C++20)",
      connecting: "C++20 Motoruna Bağlanılıyor...",
      nativeOnline: ms => `C++20 Yerel Motor (${ms} ms)`,
      demoMode: "Demo Modu (Tarayıcı)",
      scenario: "Senaryo",
      seed: "Tohum",
      generate: "Rastgele Harita",
      compare: "Çözücüleri Kıyasla",
      tabs: {
        cbs: "CBS (En İyi & Güvenli)",
        prioritized: "Öncelikli A*",
        astar: "A* (Tekil)",
        dijkstra: "Dijkstra"
      },
      exploredArea: "Taranan Alan",
      showPaths: "Rota İzleri",
      editMap: "Haritayı Düzenle",
      closeEditor: "Editörü Kapat",
      mapText: "Harita Metni",
      terrainBrush: "Zemin Fırçası:",
      roverBrush: "Robot Ekle / Sil:",
      removeRover: "Robot Sil",
      energy: "Enerji",
      solveMap: "Haritayı Çöz",
      reset: "Başa",
      prev: "Geri",
      play: "Oynat",
      pause: "Duraklat",
      next: "İleri",
      end: "Sona",
      speed: "Hız",
      stepOf: (a, b) => `Adım ${a} / ${b}`,
      frontierCells: n => `${n} taralı hücre`,
      stepLog: "Adım Olayları",
      runSummary: "Çözüm Özeti",
      safeZero: "0 Çarpışma (Güvenli)",
      collisionWarn: "Çarpışma Tespit Edildi",
      singleAgentWarn: "Çarpışma Kontrolü Yok",
      planTime: "Planlama Süresi",
      cellsChecked: "Taranan Hücre",
      delivered: "Teslim Edilen",
      energyUsed: "Harcanan Enerji",
      totalSteps: "Toplam Adım",
      conflictsFixed: "Çözülen Çakışma",
      stepsUnit: n => `${n} adım`,
      fleetTitle: "Robot Filosu",
      roversCount: n => `${n} Robot`,
      battery: "Batarya",
      spent: "Harcanan",
      statusDelivered: "TESLİM ETTİ",
      statusUnreachable: "ULAŞILAMIYOR",
      statusWait: "BEKLİYOR",
      statusEnRoute: "YOLDA",
      benchmarkTitle: "Çözücü Kıyaslaması",
      benchmarkHint: "Dijkstra, A*, Öncelikli A* ve CBS kıyaslaması için \"Çözücüleri Kıyasla\" butonuna basın.",
      benchNodesHdr: "Taranan Hücre (Az = Daha Hızlı)",
      benchTimeHdr: "Planlama Süresi (mikrosaniye)",
      benchCols: ["Çözücü", "Teslim", "Enerji", "Adım", "Çakışma", "Güvenli"],
      yes: "EVET",
      no: "HAYIR",
      legendTitle: "Zemin Rehberi",
      modalTitle: "Harita Metni (.map)",
      close: "Kapat",
      loadSolve: "Yükle ve Çöz",
      scenarios: {
        bottleneck_cbs: "Dar Geçit (CBS)",
        planetary_classic: "Klasik Gezegen",
        volcano_charging: "Volkan ve Şarj",
        warehouse_fleet: "Depo Filosu"
      },
      chassisNames: {
        TRACKED: "Paletli", JUMPER: "Sıçrayan", HOVER: "Havalı", SLED: "Kızaklı", ACROBAT: "Akrobat"
      },
      capabilities: {
        TRACKED: "standart", JUMPER: "atlayabilir", HOVER: "uçabilir", SLED: "kayabilir", ACROBAT: "atlar + kayar"
      }
    }
  };

  function translateNote(note, lang) {
    if (lang !== "tr" || !note) return note;
    const slidMatch = note.match(/^slid (\d+) ice cells$/);
    if (slidMatch) return `${slidMatch[1]} buz hücresinde kaydı`;
    const map = {
      "start": "başlangıç",
      "moved across plain": "düz zeminde ilerledi",
      "crossed dust storm": "toz fırtınasından geçti",
      "climbed cratered rock": "kraterli kayayı aştı",
      "vaulted cratered rock": "kraterli kayanın üzerinden atladı",
      "vaulted cratered rock and delivered": "kayanın üzerinden atlayıp teslim etti",
      "flew over cratered rock": "kraterli kayanın üzerinden uçtu",
      "flew across methane lake": "metan gölünün üzerinden uçtu",
      "flew over ice crust": "buz kabuğunun üzerinden uçtu",
      "slid across ice crust": "buz kabuğunda kaydı",
      "crossed ice crust": "buz kabuğundan geçti",
      "flew over lava trench": "lav hendeğinin üzerinden uçtu",
      "vaulted lava trench": "lav hendeğinin üzerinden atladı",
      "vaulted lava trench and delivered": "lavın üzerinden atlayıp teslim etti",
      "entered solar charging pad": "şarj istasyonuna girdi (+12 batarya)",
      "delivered payload at ramp": "teslim rampasına ulaştı",
      "waited for traffic clearance": "yolun açılmasını bekledi (WAIT)",
      "waited": "bekledi",
      "recharged +12": "şarj oldu (+12)",
      "no reachable ramp path": "ulaşılabilir yol bulunamadı",
      "no collision-free path found": "çarpışmasız yol bulunamadı",
      "unreachable": "ulaşılamıyor"
    };
    return map[note] || note;
  }

  const FALLBACK_PRESETS = [
    {
      name: "planetary_classic",
      mapText: [
        "SIZE 12 8", "ENERGY 20",
        "ROVER 1 SLED", "ROVER 2 TRACKED", "ROVER 3 HOVER", "ROVER 4 JUMPER",
        "MAP",
        "1.I.TTTT.IIH",
        "..IK.......H",
        "2.IK.IIX...H",
        "..I.K......H",
        "3...K..III.H",
        ".........T.H",
        "4.~~~~IIII.H",
        "..KKKK...T.H"
      ].join("\n")
    },
    {
      name: "volcano_charging",
      mapText: [
        "SIZE 14 9", "ENERGY 12",
        "ROVER 1 SLED", "ROVER 2 TRACKED", "ROVER 3 HOVER", "ROVER 4 JUMPER", "ROVER 5 ACROBAT",
        "MAP",
        "1.IIII..C..IIH",
        "..XK...X.....H",
        "2..K..C..K...H",
        "..X.~~~X.....H",
        "3..L..~..L...H",
        "..X....X.....H",
        "4..L.C.K..L..H",
        "..X...X......H",
        "5.K.L..C..IIIH"
      ].join("\n")
    },
    {
      name: "bottleneck_cbs",
      mapText: [
        "SIZE 12 7", "ENERGY 26",
        "ROVER 1 TRACKED", "ROVER 2 SLED", "ROVER 3 JUMPER", "ROVER 4 ACROBAT",
        "MAP",
        ".....X.....H",
        "1....X.....H",
        "2....X.....H",
        "...........H",
        "3....X.....H",
        "4....X.....H",
        ".....X.....H"
      ].join("\n")
    },
    {
      name: "warehouse_fleet",
      mapText: [
        "SIZE 18 11", "ENERGY 24",
        "ROVER 1 SLED", "ROVER 2 TRACKED", "ROVER 3 HOVER", "ROVER 4 JUMPER", "ROVER 5 ACROBAT", "ROVER 6 HOVER",
        "MAP",
        "1.III..TT..C..IIIH",
        "..X..K....X......H",
        "2...K..I..C..K...H",
        "....X..~~.X......H",
        "3..~~~~.L...~..~~H",
        "..X......X.......H",
        "4..K..X..K..L....H",
        ".....C....X......H",
        "5.K.IIII..L.C.IIIH",
        "..T....X....T....H",
        "6...L..~~.L....~~H"
      ].join("\n")
    }
  ];

  const state = {
    lang: "en",
    nativeEngine: false,
    lastPingMs: 0,
    presets: [],
    currentMapName: "planetary_classic",
    currentMapText: FALLBACK_PRESETS[0].mapText,
    algorithm: "cbs",
    data: null,
    lastBenchRows: [],
    playing: false,
    playTime: 0.0,
    speed: 2.5,
    frontierReveal: 0,
    showFrontier: true,
    showTrails: true,
    editMode: false,
    activeBrush: { kind: "terrain", value: "X" },
    isPainting: false,
    lastFrameTs: null,
    gridRect: null
  };

  const els = {
    appSubtitle: document.getElementById("appSubtitle"),
    engineBadge: document.getElementById("engineBadge"),
    engineStatusText: document.getElementById("engineStatusText"),
    lblScenario: document.getElementById("lblScenario"),
    presetSelect: document.getElementById("presetSelect"),
    lblSeed: document.getElementById("lblSeed"),
    seedInput: document.getElementById("seedInput"),
    btnGenerate: document.getElementById("btnGenerate"),
    btnBenchmark: document.getElementById("btnBenchmark"),
    btnLangEn: document.getElementById("btnLangEn"),
    btnLangTr: document.getElementById("btnLangTr"),
    solverTabs: document.querySelectorAll(".solver-tab"),
    tabCbs: document.getElementById("tabCbs"),
    tabPrio: document.getElementById("tabPrio"),
    tabAstar: document.getElementById("tabAstar"),
    tabDijkstra: document.getElementById("tabDijkstra"),
    chkFrontier: document.getElementById("chkFrontier"),
    lblFrontier: document.getElementById("lblFrontier"),
    chkTrails: document.getElementById("chkTrails"),
    lblTrails: document.getElementById("lblTrails"),
    btnToggleEditor: document.getElementById("btnToggleEditor"),
    btnRawMap: document.getElementById("btnRawMap"),
    editorPalette: document.getElementById("editorPalette"),
    lblTerrainBrush: document.getElementById("lblTerrainBrush"),
    lblRoverBrush: document.getElementById("lblRoverBrush"),
    lblEditEnergy: document.getElementById("lblEditEnergy"),
    terrainBrushes: document.getElementById("terrainBrushes"),
    roverBrushes: document.getElementById("roverBrushes"),
    editEnergyInput: document.getElementById("editEnergyInput"),
    btnSolveEdited: document.getElementById("btnSolveEdited"),
    canvas: document.getElementById("mapCanvas"),
    errorBanner: document.getElementById("errorBanner"),
    btnReset: document.getElementById("btnReset"),
    btnStepBack: document.getElementById("btnStepBack"),
    btnPlay: document.getElementById("btnPlay"),
    btnStepForward: document.getElementById("btnStepForward"),
    btnEnd: document.getElementById("btnEnd"),
    lblSpeed: document.getElementById("lblSpeed"),
    speedSlider: document.getElementById("speedSlider"),
    speedLabel: document.getElementById("speedLabel"),
    tickCounter: document.getElementById("tickCounter"),
    frontierStatus: document.getElementById("frontierStatus"),
    hdrStepLog: document.getElementById("hdrStepLog"),
    tickEvents: document.getElementById("tickEvents"),
    logTickBadge: document.getElementById("logTickBadge"),
    hdrSummary: document.getElementById("hdrSummary"),
    collisionBadge: document.getElementById("collisionBadge"),
    lblMTime: document.getElementById("lblMTime"),
    lblMNodes: document.getElementById("lblMNodes"),
    lblMDelivered: document.getElementById("lblMDelivered"),
    lblMEnergy: document.getElementById("lblMEnergy"),
    lblMMakespan: document.getElementById("lblMMakespan"),
    lblMConflicts: document.getElementById("lblMConflicts"),
    mTime: document.getElementById("mTime"),
    mNodes: document.getElementById("mNodes"),
    mDelivered: document.getElementById("mDelivered"),
    mEnergySpent: document.getElementById("mEnergySpent"),
    mMakespan: document.getElementById("mMakespan"),
    mConflicts: document.getElementById("mConflicts"),
    hdrFleet: document.getElementById("hdrFleet"),
    fleetSummary: document.getElementById("fleetSummary"),
    roverCards: document.getElementById("roverCards"),
    hdrBenchmark: document.getElementById("hdrBenchmark"),
    benchmarkContainer: document.getElementById("benchmarkContainer"),
    benchmarkMapTag: document.getElementById("benchmarkMapTag"),
    hdrLegend: document.getElementById("hdrLegend"),
    terrainLegend: document.getElementById("terrainLegend"),
    rawMapModal: document.getElementById("rawMapModal"),
    rawModalTitle: document.getElementById("rawModalTitle"),
    rawMapTextarea: document.getElementById("rawMapTextarea"),
    btnCloseModal: document.getElementById("btnCloseModal"),
    btnLoadRawMap: document.getElementById("btnLoadRawMap")
  };

  const ctx = els.canvas.getContext("2d");

  function t() {
    return I18N[state.lang] || I18N.en;
  }

  function roverColor(id) {
    return ROVER_COLORS[(id - 1) % ROVER_COLORS.length];
  }

  function scenarioDisplayName(name) {
    const dict = t().scenarios;
    if (dict[name]) return dict[name];
    return name.replace(/_/g, " ");
  }

  function refreshScenarioOptions() {
    const prev = state.currentMapName;
    els.presetSelect.innerHTML = "";
    for (const p of state.presets) {
      const opt = document.createElement("option");
      opt.value = p.name;
      opt.textContent = scenarioDisplayName(p.name);
      els.presetSelect.appendChild(opt);
    }
    els.presetSelect.value = prev;
  }

  function applyLanguage() {
    const L = t();
    document.documentElement.lang = state.lang;
    els.btnLangEn.classList.toggle("active", state.lang === "en");
    els.btnLangTr.classList.toggle("active", state.lang === "tr");

    els.appSubtitle.textContent = L.subtitle;
    els.engineStatusText.textContent = state.nativeEngine ? L.nativeOnline(state.lastPingMs) : L.demoMode;
    els.lblScenario.textContent = L.scenario;
    els.lblSeed.textContent = L.seed;
    els.btnGenerate.textContent = L.generate;
    els.btnBenchmark.textContent = L.compare;

    els.tabCbs.textContent = L.tabs.cbs;
    els.tabPrio.textContent = L.tabs.prioritized;
    els.tabAstar.textContent = L.tabs.astar;
    els.tabDijkstra.textContent = L.tabs.dijkstra;

    els.lblFrontier.textContent = L.exploredArea;
    els.lblTrails.textContent = L.showPaths;
    els.btnToggleEditor.textContent = state.editMode ? L.closeEditor : L.editMap;
    els.btnRawMap.textContent = L.mapText;

    els.lblTerrainBrush.textContent = L.terrainBrush;
    els.lblRoverBrush.textContent = L.roverBrush;
    els.lblEditEnergy.textContent = L.energy;
    els.btnSolveEdited.textContent = L.solveMap;

    els.btnReset.textContent = L.reset;
    els.btnStepBack.textContent = L.prev;
    els.btnPlay.textContent = state.playing ? L.pause : L.play;
    els.btnStepForward.textContent = L.next;
    els.btnEnd.textContent = L.end;
    els.lblSpeed.textContent = L.speed;
    els.hdrStepLog.textContent = L.stepLog;

    els.hdrSummary.textContent = L.runSummary;
    els.lblMTime.textContent = L.planTime;
    els.lblMNodes.textContent = L.cellsChecked;
    els.lblMDelivered.textContent = L.delivered;
    els.lblMEnergy.textContent = L.energyUsed;
    els.lblMMakespan.textContent = L.totalSteps;
    els.lblMConflicts.textContent = L.conflictsFixed;

    els.hdrFleet.textContent = L.fleetTitle;
    els.hdrBenchmark.textContent = L.benchmarkTitle;
    els.hdrLegend.textContent = L.legendTitle;
    els.rawModalTitle.textContent = L.modalTitle;
    els.btnCloseModal.textContent = L.close;
    els.btnLoadRawMap.textContent = L.loadSolve;

    refreshScenarioOptions();
    buildEditorUI();
    updateTelemetry();
    updateTickUI();
    renderBenchmarkChart(state.lastBenchRows);
    renderCanvas();
  }

  function showError(msg) {
    els.errorBanner.textContent = msg;
    els.errorBanner.classList.remove("hidden");
  }

  function clearError() {
    els.errorBanner.classList.add("hidden");
    els.errorBanner.textContent = "";
  }

  function parseMapStandalone(mapText) {
    const lines = mapText.split(/\r?\n/).map(l => l.split("#")[0].trim()).filter(Boolean);
    let width = 0, height = 0, energy = 20, inGrid = false;
    const roversMap = new Map();
    const grid = [];

    for (let i = 0; i < lines.length; i++) {
      const line = lines[i];
      if (!inGrid) {
        const parts = line.split(/\s+/);
        const key = parts[0].toUpperCase();
        if (key === "SIZE" || key === "BOYUT") {
          width = parseInt(parts[1], 10);
          height = parseInt(parts[2], 10);
        } else if (key === "ENERGY" || key === "ENERJI") {
          energy = parseInt(parts[1], 10);
        } else if (key === "ROVER" || key === "ROBOT") {
          const id = parseInt(parts[1], 10);
          roversMap.set(id, { id, chassis: parts[2].toUpperCase(), startX: 0, startY: 0, maxEnergy: energy });
        } else if (key === "MAP" || key === "HARITA") {
          inGrid = true;
        }
      } else {
        const row = line.split("");
        for (let x = 0; x < row.length; x++) {
          if (row[x] >= "1" && row[x] <= "9") {
            const id = parseInt(row[x], 10);
            if (roversMap.has(id)) {
              roversMap.get(id).startX = x;
              roversMap.get(id).startY = grid.length;
            }
            row[x] = ".";
          }
        }
        grid.push(row.join(""));
      }
    }

    const rovers = Array.from(roversMap.values()).sort((a, b) => a.id - b.id).map(r => ({
      ...r,
      displayName: r.chassis[0] + r.chassis.slice(1).toLowerCase(),
      capabilities: r.chassis === "HOVER" ? "aerial hover" : r.chassis === "SLED" ? "ballistic slide" : r.chassis === "JUMPER" ? "vault-jump" : r.chassis === "ACROBAT" ? "jump + slide" : "all-terrain",
      canFly: r.chassis === "HOVER",
      canJump: r.chassis === "JUMPER" || r.chassis === "ACROBAT",
      canSlide: r.chassis === "SLED" || r.chassis === "ACROBAT"
    }));

    return { width, height, initialEnergy: energy, maxIceRunLength: 4, mapText, grid, rovers };
  }

  function solveStandalone(mapText, algorithm) {
    const t0 = performance.now();
    const map = parseMapStandalone(mapText);
    const dirs = [[1, 0, "E"], [0, 1, "S"], [-1, 0, "W"], [0, -1, "N"]];
    const evalStep = (ch, x, y, dx, dy) => {
      const nx = x + dx, ny = y + dy;
      if (nx < 0 || nx >= map.width || ny < 0 || ny >= map.height) return null;
      const sym = map.grid[ny][nx];
      if (sym === "X") return null;
      if (sym === ".") return { x: nx, y: ny, cost: 1, gain: 0, swept: [[nx, ny]], note: "moved across plain" };
      if (sym === "H") return { x: nx, y: ny, cost: 1, gain: 0, delivered: true, swept: [[nx, ny]], note: "delivered payload at ramp" };
      if (sym === "C") return { x: nx, y: ny, cost: 1, gain: 12, swept: [[nx, ny]], note: "entered solar charging pad" };
      if (sym === "T") return ch.canFly ? null : { x: nx, y: ny, cost: 2, gain: 0, swept: [[nx, ny]], note: "crossed dust storm" };
      if (sym === "~") return ch.canFly ? { x: nx, y: ny, cost: 1, gain: 0, swept: [[nx, ny]], note: "flew across methane lake" } : null;
      if (sym === "K" || sym === "L") {
        if (ch.canFly) return { x: nx, y: ny, cost: 1, gain: 0, swept: [[nx, ny]], note: sym === "K" ? "flew over cratered rock" : "flew over lava trench" };
        if (ch.canJump) {
          const lx = nx + dx, ly = ny + dy;
          if (lx >= 0 && lx < map.width && ly >= 0 && ly < map.height) {
            const ls = map.grid[ly][lx];
            if (!"X~KL".includes(ls)) {
              return { x: lx, y: ly, cost: 2, gain: 0, delivered: ls === "H", swept: [[nx, ny], [lx, ly]], note: sym === "K" ? "vaulted cratered rock" : "vaulted lava trench" };
            }
          }
        }
        return sym === "K" ? { x: nx, y: ny, cost: 3, gain: 0, swept: [[nx, ny]], note: "climbed cratered rock" } : null;
      }
      if (sym === "I") {
        if (ch.canFly) return { x: nx, y: ny, cost: 1, gain: 0, swept: [[nx, ny]], note: "flew over ice crust" };
        if (ch.canSlide) {
          let cx = nx, cy = ny;
          const swept = [[cx, cy]];
          while (cx + dx >= 0 && cx + dx < map.width && cy + dy >= 0 && cy + dy < map.height && map.grid[cy + dy][cx + dx] === "I") {
            cx += dx; cy += dy; swept.push([cx, cy]);
          }
          return { x: cx, y: cy, cost: 1, gain: 0, swept, note: `slid ${swept.length} ice cells` };
        }
        return { x: nx, y: ny, cost: 2, gain: 0, swept: [[nx, ny]], note: "crossed ice crust" };
      }
      return null;
    };

    const reserved = new Set();
    const roverResults = [];
    let makespan = 0, spentSum = 0, remSum = 0, delivered = 0, nodesSum = 0;

    for (const r of map.rovers) {
      const pq = [{ f: 0, g: 0, t: 0, x: r.startX, y: r.startY, dir: "E", rem: r.maxEnergy, parent: -1, swept: [], note: "start", delta: 0 }];
      const closed = new Set();
      const explored = [];
      const exploredSeen = new Set();
      const nodes = [];
      let goalNode = null;

      while (pq.length && nodesSum < 60000) {
        pq.sort((a, b) => a.f - b.f || a.t - b.t);
        const cur = pq.shift();
        const key = `${cur.x},${cur.y},${algorithm === "cbs" || algorithm === "prioritized" ? cur.t : 0}`;
        if (closed.has(key)) continue;
        closed.add(key);
        nodesSum++;
        const posKey = `${cur.x},${cur.y}`;
        if (!exploredSeen.has(posKey)) {
          exploredSeen.add(posKey);
          explored.push([cur.x, cur.y]);
        }
        const idx = nodes.length;
        nodes.push(cur);
        if (map.grid[cur.y][cur.x] === "H") {
          goalNode = cur;
          break;
        }
        if (cur.t >= 50) continue;

        if (algorithm === "cbs" || algorithm === "prioritized") {
          if (!reserved.has(`${cur.x},${cur.y},${cur.t + 1}`)) {
            pq.push({ f: cur.g + Math.max(0, map.width - 1 - cur.x), g: cur.g, t: cur.t + 1, x: cur.x, y: cur.y, dir: cur.dir, rem: cur.rem, parent: idx, swept: [[cur.x, cur.y]], note: "waited for traffic clearance", delta: 0 });
          }
        }
        for (const [dx, dy, dStr] of dirs) {
          const out = evalStep(r, cur.x, cur.y, dx, dy);
          if (!out || cur.rem < out.cost) continue;
          if (algorithm === "cbs" || algorithm === "prioritized") {
            if (out.swept.some(([sx, sy]) => reserved.has(`${sx},${sy},${cur.t + 1}`))) continue;
          }
          const nrem = Math.min(r.maxEnergy, cur.rem - out.cost + out.gain);
          const ng = cur.g + out.cost;
          const h = algorithm === "dijkstra" ? 0 : Math.max(0, map.width - 1 - out.x);
          pq.push({ f: ng + h, g: ng, t: cur.t + 1, x: out.x, y: out.y, dir: dStr, rem: nrem, parent: idx, swept: out.swept, note: out.note, delta: nrem - cur.rem });
        }
      }

      const path = [];
      if (goalNode) {
        let cur = goalNode;
        while (cur) {
          path.push({ t: cur.t, x: cur.x, y: cur.y, dir: cur.dir, energy: cur.rem, delta: cur.delta, delivered: map.grid[cur.y][cur.x] === "H", note: cur.note, swept: cur.swept });
          cur = cur.parent >= 0 ? nodes[cur.parent] : null;
        }
        path.reverse();
        if (algorithm === "cbs" || algorithm === "prioritized") {
          for (const st of path) {
            for (const [sx, sy] of (st.swept.length ? st.swept : [[st.x, st.y]])) {
              reserved.add(`${sx},${sy},${st.t}`);
            }
          }
        }
        delivered++;
        spentSum += goalNode.g;
        remSum += goalNode.rem;
        makespan = Math.max(makespan, goalNode.t);
      } else {
        path.push({ t: 0, x: r.startX, y: r.startY, dir: "E", energy: r.maxEnergy, delta: 0, delivered: false, note: "unreachable", swept: [] });
        remSum += r.maxEnergy;
      }

      roverResults.push({
        roverId: r.id,
        chassis: r.chassis,
        found: !!goalNode,
        delivered: !!goalNode,
        totalEnergySpent: goalNode ? goalNode.g : 0,
        remainingEnergy: goalNode ? goalNode.rem : r.maxEnergy,
        nodesExpanded: nodes.length,
        planningTimeUs: 0,
        path,
        explored
      });
    }

    return {
      map,
      solution: {
        algorithm,
        allDelivered: delivered === map.rovers.length,
        deliveredCount: delivered,
        totalRovers: map.rovers.length,
        totalEnergySpent: spentSum,
        totalRemainingEnergy: remSum,
        makespan,
        totalNodesExpanded: nodesSum,
        conflictsResolved: 0,
        ctNodesExpanded: 1,
        planningTimeUs: (performance.now() - t0) * 1000,
        collisionFree: algorithm === "cbs" || algorithm === "prioritized",
        roverResults
      }
    };
  }

  async function checkBackend() {
    try {
      const t0 = performance.now();
      const res = await fetch("/api/health");
      if (!res.ok) throw new Error("not ok");
      state.lastPingMs = Math.max(1, Math.round(performance.now() - t0));
      state.nativeEngine = true;
      els.engineBadge.className = "engine-badge online";
      els.engineStatusText.textContent = t().nativeOnline(state.lastPingMs);
    } catch {
      state.nativeEngine = false;
      els.engineBadge.className = "engine-badge offline";
      els.engineStatusText.textContent = t().demoMode;
    }
  }

  async function loadPresets() {
    if (state.nativeEngine) {
      try {
        const res = await fetch("/api/presets");
        const json = await res.json();
        if (json.presets && json.presets.length > 0) {
          state.presets = json.presets;
        }
      } catch {
        state.presets = FALLBACK_PRESETS;
      }
    } else {
      state.presets = FALLBACK_PRESETS;
    }

    state.currentMapName = state.presets[0].name;
    state.currentMapText = state.presets[0].mapText;
    refreshScenarioOptions();
  }

  async function solveCurrentMap() {
    clearError();
    if (state.nativeEngine) {
      try {
        const res = await fetch("/api/solve", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ algorithm: state.algorithm, mapText: state.currentMapText })
        });
        const json = await res.json();
        if (!res.ok) {
          showError(json.error || "Invalid map definition.");
          return;
        }
        state.data = json;
      } catch (err) {
        showError("Engine request failed: " + err.message);
        return;
      }
    } else {
      state.data = solveStandalone(state.currentMapText, state.algorithm);
    }

    state.playTime = 0;
    state.playing = false;
    state.frontierReveal = 0;
    els.btnPlay.textContent = t().play;
    els.editEnergyInput.value = state.data.map.initialEnergy;
    updateTelemetry();
    updateTickUI();
    renderCanvas();
  }

  async function runBenchmark() {
    els.benchmarkMapTag.textContent = scenarioDisplayName(state.currentMapName);
    let rows = [];
    if (state.nativeEngine) {
      try {
        const res = await fetch("/api/benchmark", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ mapText: state.currentMapText, mapName: state.currentMapName })
        });
        const json = await res.json();
        rows = json.results || [];
      } catch {
        rows = [];
      }
    } else {
      for (const alg of ["dijkstra", "astar", "prioritized", "cbs"]) {
        const out = solveStandalone(state.currentMapText, alg);
        rows.push({
          algorithm: alg,
          delivered: out.solution.deliveredCount,
          totalRovers: out.solution.totalRovers,
          energySpent: out.solution.totalEnergySpent,
          makespan: out.solution.makespan,
          nodesExpanded: out.solution.totalNodesExpanded,
          conflictsResolved: out.solution.conflictsResolved,
          collisionFree: out.solution.collisionFree,
          timeUs: out.solution.planningTimeUs
        });
      }
    }

    state.lastBenchRows = rows;
    renderBenchmarkChart(rows);
  }

  function renderBenchmarkChart(rows) {
    const L = t();
    els.benchmarkMapTag.textContent = scenarioDisplayName(state.currentMapName);
    if (!rows || !rows.length) {
      els.benchmarkContainer.innerHTML = `<p class="muted-hint">${L.benchmarkHint}</p>`;
      return;
    }

    const maxNodes = Math.max(1, ...rows.map(r => r.nodesExpanded));
    const maxTime = Math.max(1, ...rows.map(r => r.timeUs));
    const algoColors = {
      dijkstra: "#94a3b8",
      astar: "#38bdf8",
      prioritized: "#f59e0b",
      cbs: "#4ade80"
    };

    let html = `<div><div class="bench-group-title">${L.benchNodesHdr}</div>`;
    for (const r of rows) {
      const pct = Math.max(4, Math.round((r.nodesExpanded / maxNodes) * 100));
      html += `
        <div class="bench-row">
          <span>${r.algorithm.toUpperCase()}</span>
          <div class="bench-bar-bg"><div class="bench-bar-fill" style="width:${pct}%;background:${algoColors[r.algorithm] || "#38bdf8"}"></div></div>
          <span>${r.nodesExpanded}</span>
        </div>`;
    }
    html += `</div><div><div class="bench-group-title">${L.benchTimeHdr}</div>`;
    for (const r of rows) {
      const pct = Math.max(4, Math.round((r.timeUs / maxTime) * 100));
      html += `
        <div class="bench-row">
          <span>${r.algorithm.toUpperCase()}</span>
          <div class="bench-bar-bg"><div class="bench-bar-fill" style="width:${pct}%;background:${algoColors[r.algorithm] || "#38bdf8"}"></div></div>
          <span>${r.timeUs.toFixed(0)} &mu;s</span>
        </div>`;
    }
    html += `</div>`;

    html += `
      <table class="bench-table">
        <thead>
          <tr>${L.benchCols.map(c => `<th>${c}</th>`).join("")}</tr>
        </thead>
        <tbody>
          ${rows.map(r => `
            <tr>
              <td><b>${r.algorithm}</b></td>
              <td>${r.delivered}/${r.totalRovers}</td>
              <td>${r.energySpent}</td>
              <td>${r.makespan}</td>
              <td>${r.conflictsResolved}</td>
              <td>${r.collisionFree ? L.yes : L.no}</td>
            </tr>`).join("")}
        </tbody>
      </table>`;

    els.benchmarkContainer.innerHTML = html;
  }

  function updateTelemetry() {
    if (!state.data) return;
    const L = t();
    const sol = state.data.solution;

    els.mTime.textContent = `${sol.planningTimeUs.toFixed(0)} \u00b5s`;
    els.mNodes.textContent = sol.totalNodesExpanded;
    els.mDelivered.textContent = `${sol.deliveredCount} / ${sol.totalRovers}`;
    els.mEnergySpent.textContent = sol.totalEnergySpent;
    els.mMakespan.textContent = L.stepsUnit(sol.makespan);
    els.mConflicts.textContent = sol.conflictsResolved;

    if (sol.algorithm === "cbs" || sol.algorithm === "prioritized") {
      els.collisionBadge.className = sol.collisionFree ? "status-pill ok" : "status-pill warn";
      els.collisionBadge.textContent = sol.collisionFree ? L.safeZero : L.collisionWarn;
    } else {
      els.collisionBadge.className = "status-pill warn";
      els.collisionBadge.textContent = L.singleAgentWarn;
    }

    els.fleetSummary.textContent = L.roversCount(sol.totalRovers);
  }

  function getRoverAtTime(rr, roverMeta, tFloat) {
    const path = rr.path;
    if (!path || path.length === 0) {
      return { x: roverMeta.startX, y: roverMeta.startY, dir: "E", energy: roverMeta.maxEnergy, delivered: false, waiting: false, note: "idle", trail: [] };
    }
    const tFloor = Math.min(path.length - 1, Math.floor(tFloat));
    const tCeil = Math.min(path.length - 1, tFloor + 1);
    const frac = tFloat - Math.floor(tFloat);

    const s0 = path[tFloor];
    const s1 = path[tCeil];
    const isWait = (tCeil > tFloor) && (s0.x === s1.x && s0.y === s1.y);
    const x = s0.x + (s1.x - s0.x) * frac;
    const y = s0.y + (s1.y - s0.y) * frac;

    const trail = [];
    for (let i = 0; i <= tFloor; i++) {
      const st = path[i];
      if (i > 0 && st.swept && st.swept.length > 0) {
        for (const [sx, sy] of st.swept) trail.push([sx, sy]);
      } else {
        trail.push([st.x, st.y]);
      }
    }

    const activeStep = frac > 0.25 ? s1 : s0;
    return {
      x, y,
      dir: activeStep.dir,
      energy: activeStep.energy,
      delivered: s0.delivered && tFloat >= s0.t,
      waiting: isWait && frac > 0.05 && frac < 0.95,
      note: activeStep.note,
      trail
    };
  }

  function updateTickUI() {
    if (!state.data) return;
    const L = t();
    const sol = state.data.solution;
    const tickInt = Math.min(sol.makespan, Math.floor(state.playTime));
    els.tickCounter.textContent = L.stepOf(tickInt, sol.makespan);
    els.logTickBadge.textContent = `t = ${tickInt}`;

    els.roverCards.innerHTML = state.data.map.rovers.map((r, idx) => {
      const rr = sol.roverResults[idx];
      const cur = getRoverAtTime(rr, r, state.playTime);
      const col = roverColor(r.id);
      const pct = Math.max(0, Math.min(100, Math.round((cur.energy / r.maxEnergy) * 100)));
      const statusText = cur.delivered ? L.statusDelivered : (!rr.delivered ? L.statusUnreachable : (cur.waiting ? L.statusWait : L.statusEnRoute));
      const statusColor = cur.delivered ? "#4ade80" : (!rr.delivered ? "#f87171" : (cur.waiting ? "#f59e0b" : "#94a3b8"));
      const rName = L.chassisNames[r.chassis] || r.displayName;
      const rCap = L.capabilities[r.chassis] || r.capabilities;
      return `
        <div class="rover-card">
          <div class="rover-head">
            <div class="rover-title">
              <span class="rover-dot" style="background:${col}"></span>
              <span>R${r.id} ${rName}</span>
            </div>
            <span class="cap-tag">${rCap}</span>
          </div>
          <div class="energy-track">
            <div class="energy-fill" style="width:${pct}%;background:${col}"></div>
          </div>
          <div class="rover-meta">
            <span>${L.battery}: <b>${cur.energy}/${r.maxEnergy}</b> &bull; ${L.spent}: ${rr.totalEnergySpent}</span>
            <span style="color:${statusColor};font-weight:700">${statusText}</span>
          </div>
        </div>`;
    }).join("");

    els.tickEvents.innerHTML = state.data.map.rovers.map((r, idx) => {
      const rr = sol.roverResults[idx];
      const st = rr.path[Math.min(rr.path.length - 1, tickInt)];
      const col = roverColor(r.id);
      const rName = L.chassisNames[r.chassis] || r.displayName;
      const noteText = translateNote(st ? st.note : "idle", state.lang);
      return `
        <div class="tick-event-row">
          <span><b style="color:${col}">R${r.id} (${rName})</b>: ${noteText}</span>
          <span class="badge-muted">(${st ? st.x : r.startX}, ${st ? st.y : r.startY}) &bull; E=${st ? st.energy : r.maxEnergy}</span>
        </div>`;
    }).join("");
  }

  function drawTerrainTile(sym, x, y, size) {
    const r = 6;
    const drawRounded = (fill, stroke, lw = 1) => {
      ctx.beginPath();
      ctx.roundRect(x, y, size, size, r);
      ctx.fillStyle = fill;
      ctx.fill();
      if (stroke) {
        ctx.strokeStyle = stroke;
        ctx.lineWidth = lw;
        ctx.stroke();
      }
    };

    switch (sym) {
      case ".":
        drawRounded("#161e2e", "#25324a");
        break;
      case "T":
        drawRounded("#3a2b1c", "#6e4e2a");
        ctx.fillStyle = "#e69138";
        for (const [px, py] of [[0.25, 0.3], [0.68, 0.25], [0.45, 0.55], [0.75, 0.68], [0.28, 0.75]]) {
          ctx.beginPath();
          ctx.arc(x + size * px, y + size * py, Math.max(1.5, size * 0.045), 0, Math.PI * 2);
          ctx.fill();
        }
        break;
      case "K":
        drawRounded("#3a404d", "#586173");
        ctx.strokeStyle = "#768299";
        ctx.lineWidth = 1.4;
        for (const [cx, cy, cr] of [[0.38, 0.38, 0.19], [0.66, 0.66, 0.13]]) {
          ctx.beginPath();
          ctx.arc(x + size * cx, y + size * cy, size * cr, 0, Math.PI * 2);
          ctx.fillStyle = "#2a2f3a";
          ctx.fill();
          ctx.stroke();
        }
        break;
      case "~":
        drawRounded("#0e3e4d", "#1c7e96");
        ctx.strokeStyle = "#38d9eb";
        ctx.lineWidth = Math.max(1.5, size * 0.05);
        for (const ry of [0.38, 0.64]) {
          ctx.beginPath();
          ctx.moveTo(x + size * 0.18, y + size * ry);
          ctx.bezierCurveTo(x + size * 0.38, y + size * (ry - 0.1), x + size * 0.62, y + size * (ry + 0.1), x + size * 0.82, y + size * ry);
          ctx.stroke();
        }
        break;
      case "I":
        drawRounded("#84d2eb", "#baf0fc");
        ctx.strokeStyle = "#ebfaff";
        ctx.lineWidth = Math.max(1.5, size * 0.055);
        ctx.beginPath();
        ctx.moveTo(x + size * 0.22, y + size * 0.72);
        ctx.lineTo(x + size * 0.68, y + size * 0.22);
        ctx.moveTo(x + size * 0.48, y + size * 0.78);
        ctx.lineTo(x + size * 0.8, y + size * 0.44);
        ctx.stroke();
        break;
      case "X":
        drawRounded("#20242e", "#485062");
        ctx.strokeStyle = "#788296";
        ctx.lineWidth = Math.max(2, size * 0.06);
        ctx.beginPath();
        ctx.moveTo(x + size * 0.26, y + size * 0.26);
        ctx.lineTo(x + size * 0.74, y + size * 0.74);
        ctx.moveTo(x + size * 0.74, y + size * 0.26);
        ctx.lineTo(x + size * 0.26, y + size * 0.74);
        ctx.stroke();
        break;
      case "L":
        drawRounded("#4e1612", "#e64919");
        ctx.strokeStyle = "#ff6b23";
        ctx.lineWidth = Math.max(1.6, size * 0.055);
        for (const ry of [0.38, 0.66]) {
          ctx.beginPath();
          ctx.moveTo(x + size * 0.16, y + size * ry);
          ctx.bezierCurveTo(x + size * 0.4, y + size * (ry - 0.14), x + size * 0.64, y + size * (ry + 0.14), x + size * 0.84, y + size * ry);
          ctx.stroke();
        }
        break;
      case "C":
        drawRounded("#103b26", "#34d399", 1.5);
        ctx.fillStyle = "#4ade80";
        ctx.beginPath();
        ctx.moveTo(x + size * 0.56, y + size * 0.18);
        ctx.lineTo(x + size * 0.30, y + size * 0.54);
        ctx.lineTo(x + size * 0.48, y + size * 0.54);
        ctx.lineTo(x + size * 0.42, y + size * 0.84);
        ctx.lineTo(x + size * 0.70, y + size * 0.46);
        ctx.lineTo(x + size * 0.52, y + size * 0.46);
        ctx.closePath();
        ctx.fill();
        break;
      case "H":
        drawRounded("#443012", "#d99216", 1.4);
        ctx.save();
        ctx.beginPath();
        ctx.roundRect(x, y, size, size, r);
        ctx.clip();
        ctx.strokeStyle = "rgba(245, 159, 0, 0.78)";
        ctx.lineWidth = Math.max(2.5, size * 0.1);
        for (let i = -2; i <= 4; i++) {
          const offset = i * size * 0.28;
          ctx.beginPath();
          ctx.moveTo(x + offset, y + size);
          ctx.lineTo(x + offset + size * 0.65, y);
          ctx.stroke();
        }
        ctx.restore();
        break;
      default:
        drawRounded("#161e2e", "#25324a");
    }
  }

  function renderCanvas() {
    if (!state.data) return;
    const L = t();
    const map = state.data.map;
    const sol = state.data.solution;

    const dpr = window.devicePixelRatio || 1;
    const cssW = els.canvas.parentElement.clientWidth - 24;
    const cellGap = 4;
    const padX = 32, padY = 28;
    const maxCell = Math.floor(Math.min((cssW - padX * 2 - (map.width - 1) * cellGap) / map.width, 54));
    const cellSize = Math.max(22, Math.min(54, maxCell));
    const gridW = map.width * cellSize + (map.width - 1) * cellGap;
    const gridH = map.height * cellSize + (map.height - 1) * cellGap;
    const cssH = gridH + padY * 2;

    els.canvas.width = cssW * dpr;
    els.canvas.height = cssH * dpr;
    els.canvas.style.height = `${cssH}px`;

    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.fillStyle = "#0b101b";
    ctx.fillRect(0, 0, cssW, cssH);

    const originX = Math.floor((cssW - gridW) / 2) + 8;
    const originY = padY;
    state.gridRect = { originX, originY, cellSize, cellGap, width: map.width, height: map.height };

    ctx.fillStyle = "#64748b";
    ctx.font = "600 11px Inter, Segoe UI, sans-serif";
    ctx.textAlign = "center";
    ctx.textBaseline = "middle";
    for (let x = 0; x < map.width; x++) {
      ctx.fillText(String(x), originX + x * (cellSize + cellGap) + cellSize / 2, originY - 12);
    }
    for (let y = 0; y < map.height; y++) {
      ctx.fillText(String(y), originX - 16, originY + y * (cellSize + cellGap) + cellSize / 2);
    }

    for (let y = 0; y < map.height; y++) {
      for (let x = 0; x < map.width; x++) {
        const cx = originX + x * (cellSize + cellGap);
        const cy = originY + y * (cellSize + cellGap);
        drawTerrainTile(map.grid[y][x], cx, cy, cellSize);
      }
    }

    if (state.showFrontier) {
      const totalExp = sol.roverResults.reduce((acc, rr) => acc + rr.explored.length, 0);
      const revealLimit = state.frontierReveal > 0 ? state.frontierReveal : totalExp;
      let counter = 0;
      for (let i = 0; i < sol.roverResults.length; i++) {
        const rr = sol.roverResults[i];
        const col = roverColor(rr.roverId);
        for (let k = 0; k < rr.explored.length; k++) {
          if (counter >= revealLimit) break;
          counter++;
          const [ex, ey] = rr.explored[k];
          const cx = originX + ex * (cellSize + cellGap);
          const cy = originY + ey * (cellSize + cellGap);
          ctx.fillStyle = col + "26";
          ctx.beginPath();
          ctx.roundRect(cx + 2, cy + 2, cellSize - 4, cellSize - 4, 4);
          ctx.fill();
        }
      }
      els.frontierStatus.textContent = L.frontierCells(Math.min(revealLimit, totalExp));
    } else {
      els.frontierStatus.textContent = "";
    }

    for (const r of map.rovers) {
      const sx = originX + r.startX * (cellSize + cellGap);
      const sy = originY + r.startY * (cellSize + cellGap);
      ctx.strokeStyle = "rgba(74, 222, 128, 0.5)";
      ctx.lineWidth = 1.2;
      ctx.strokeRect(sx + 2, sy + 2, cellSize - 4, cellSize - 4);
    }

    const centerOf = (gx, gy) => [
      originX + gx * (cellSize + cellGap) + cellSize / 2,
      originY + gy * (cellSize + cellGap) + cellSize / 2
    ];

    map.rovers.forEach((r, idx) => {
      const rr = sol.roverResults[idx];
      const cur = getRoverAtTime(rr, r, state.playTime);
      const col = roverColor(r.id);

      if (state.showTrails && cur.trail.length > 1) {
        ctx.save();
        ctx.strokeStyle = col + "99";
        ctx.lineWidth = Math.max(2, cellSize * 0.065);
        ctx.setLineDash([4, 4]);
        ctx.beginPath();
        cur.trail.forEach(([tx, ty], pIdx) => {
          const [px, py] = centerOf(tx, ty);
          if (pIdx === 0) ctx.moveTo(px, py);
          else ctx.lineTo(px, py);
        });
        ctx.stroke();
        ctx.restore();
      }

      const [rx, ry] = centerOf(cur.x, cur.y);
      const rad = cellSize * 0.35;

      if (cur.waiting) {
        ctx.strokeStyle = "#f59e0b";
        ctx.lineWidth = 2.5;
        ctx.beginPath();
        ctx.arc(rx, ry, rad * 1.38, 0, Math.PI * 2);
        ctx.stroke();
      }

      ctx.fillStyle = col + "33";
      ctx.beginPath();
      ctx.arc(rx, ry, rad * 1.25, 0, Math.PI * 2);
      ctx.fill();

      ctx.fillStyle = "#0f172a";
      ctx.beginPath();
      ctx.arc(rx, ry, rad, 0, Math.PI * 2);
      ctx.fill();
      ctx.strokeStyle = col;
      ctx.lineWidth = Math.max(2.2, rad * 0.22);
      ctx.stroke();

      ctx.fillStyle = col;
      ctx.font = `700 ${Math.max(10, Math.round(rad * 0.9))}px Inter, sans-serif`;
      ctx.textAlign = "center";
      ctx.textBaseline = "middle";
      ctx.fillText(String(r.id), rx, ry - rad * 0.16);

      ctx.fillStyle = col;
      const ay = ry + rad * 0.45;
      const as = rad * 0.34;
      ctx.beginPath();
      if (cur.dir === "E") {
        ctx.moveTo(rx + as, ay); ctx.lineTo(rx - as * 0.7, ay - as * 0.6); ctx.lineTo(rx - as * 0.7, ay + as * 0.6);
      } else if (cur.dir === "W") {
        ctx.moveTo(rx - as, ay); ctx.lineTo(rx + as * 0.7, ay - as * 0.6); ctx.lineTo(rx + as * 0.7, ay + as * 0.6);
      } else if (cur.dir === "S") {
        ctx.moveTo(rx, ay + as * 0.85); ctx.lineTo(rx - as * 0.7, ay - as * 0.5); ctx.lineTo(rx + as * 0.7, ay - as * 0.5);
      } else {
        ctx.moveTo(rx, ay - as * 0.85); ctx.lineTo(rx - as * 0.7, ay + as * 0.5); ctx.lineTo(rx + as * 0.7, ay + as * 0.5);
      }
      ctx.closePath();
      ctx.fill();
    });
  }

  function animationLoop(ts) {
    if (state.playing && state.data) {
      if (state.lastFrameTs === null) state.lastFrameTs = ts;
      const dt = (ts - state.lastFrameTs) / 1000;
      state.lastFrameTs = ts;

      state.playTime += dt * state.speed;
      if (state.playTime >= state.data.solution.makespan) {
        state.playTime = state.data.solution.makespan;
        state.playing = false;
        els.btnPlay.textContent = t().play;
      }
      updateTickUI();
      renderCanvas();
    } else {
      state.lastFrameTs = null;
    }
    requestAnimationFrame(animationLoop);
  }

  function buildEditorUI() {
    const L = t();
    const isTr = state.lang === "tr";

    els.terrainBrushes.innerHTML = TERRAIN_INFO.map(item => {
      const label = isTr ? item.nameTr : item.nameEn;
      const active = state.activeBrush.kind === "terrain" && state.activeBrush.value === item.sym;
      return `<button class="brush-btn ${active ? "active" : ""}" data-kind="terrain" data-val="${item.sym}">${item.sym} ${label}</button>`;
    }).join("");

    els.roverBrushes.innerHTML = CHASSIS_TYPES.map(ch => {
      const chLabel = L.chassisNames[ch] || ch;
      const active = state.activeBrush.kind === "rover" && state.activeBrush.value === ch;
      return `<button class="brush-btn ${active ? "active" : ""}" data-kind="rover" data-val="${ch}">+ ${chLabel}</button>`;
    }).join("") +
      `<button class="brush-btn ${state.activeBrush.kind === "erase_rover" ? "active" : ""}" data-kind="erase_rover" data-val="">${L.removeRover}</button>`;

    document.querySelectorAll(".brush-btn").forEach(btn => {
      btn.addEventListener("click", () => {
        document.querySelectorAll(".brush-btn").forEach(b => b.classList.remove("active"));
        btn.classList.add("active");
        state.activeBrush = { kind: btn.dataset.kind, value: btn.dataset.val };
      });
    });

    els.terrainLegend.innerHTML = TERRAIN_INFO.map(item => {
      const label = isTr ? item.nameTr : item.nameEn;
      return `
        <div class="legend-item">
          <span class="legend-swatch" style="background:${item.color};border-color:${item.border}">${item.label}</span>
          <span>${label}</span>
        </div>`;
    }).join("");
  }

  function applyBrushAtCanvasEvent(evt) {
    if (!state.editMode || !state.data || !state.gridRect) return;
    const rect = els.canvas.getBoundingClientRect();
    const mx = evt.clientX - rect.left;
    const my = evt.clientY - rect.top;
    const { originX, originY, cellSize, cellGap, width, height } = state.gridRect;

    const gx = Math.floor((mx - originX) / (cellSize + cellGap));
    const gy = Math.floor((my - originY) / (cellSize + cellGap));
    if (gx < 0 || gx >= width || gy < 0 || gy >= height) return;

    const map = state.data.map;
    const rows = map.grid.map(row => row.split(""));
    const energy = Math.max(5, parseInt(els.editEnergyInput.value, 10) || map.initialEnergy);

    if (state.activeBrush.kind === "terrain") {
      rows[gy][gx] = state.activeBrush.value;
    } else if (state.activeBrush.kind === "rover") {
      const existing = map.rovers.find(r => r.startX === gx && r.startY === gy);
      if (existing) {
        existing.chassis = state.activeBrush.value;
      } else if (map.rovers.length < 9) {
        let nextId = 1;
        const usedIds = new Set(map.rovers.map(r => r.id));
        while (usedIds.has(nextId)) nextId++;
        map.rovers.push({
          id: nextId,
          chassis: state.activeBrush.value,
          displayName: state.activeBrush.value,
          capabilities: state.activeBrush.value.toLowerCase(),
          startX: gx,
          startY: gy,
          maxEnergy: energy
        });
      }
      rows[gy][gx] = ".";
    } else if (state.activeBrush.kind === "erase_rover") {
      if (map.rovers.length > 1) {
        map.rovers = map.rovers.filter(r => !(r.startX === gx && r.startY === gy));
      }
    }

    map.grid = rows.map(r => r.join(""));
    map.initialEnergy = energy;

    const gridOut = rows.map(r => [...r]);
    for (const r of map.rovers) {
      gridOut[r.startY][r.startX] = String(r.id);
    }
    const header = [
      `SIZE ${map.width} ${map.height}`,
      `ENERGY ${energy}`,
      ...map.rovers.sort((a, b) => a.id - b.id).map(r => `ROVER ${r.id} ${r.chassis}`),
      "MAP",
      ...gridOut.map(r => r.join(""))
    ];
    state.currentMapText = header.join("\n") + "\n";
    renderCanvas();
  }

  function bindEvents() {
    els.btnLangEn.addEventListener("click", () => {
      state.lang = "en";
      localStorage.setItem("roverfleet_lang", "en");
      applyLanguage();
    });

    els.btnLangTr.addEventListener("click", () => {
      state.lang = "tr";
      localStorage.setItem("roverfleet_lang", "tr");
      applyLanguage();
    });

    els.presetSelect.addEventListener("change", () => {
      const found = state.presets.find(p => p.name === els.presetSelect.value);
      if (found) {
        state.currentMapName = found.name;
        state.currentMapText = found.mapText;
        solveCurrentMap().then(runBenchmark);
      }
    });

    els.solverTabs.forEach(tab => {
      tab.addEventListener("click", () => {
        els.solverTabs.forEach(t => t.classList.remove("active"));
        tab.classList.add("active");
        state.algorithm = tab.dataset.algo;
        solveCurrentMap();
      });
    });

    els.btnGenerate.addEventListener("click", async () => {
      const seed = parseInt(els.seedInput.value, 10) || 42;
      els.seedInput.value = seed + 1;
      if (state.nativeEngine) {
        const res = await fetch("/api/generate", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ width: 15, height: 9, rovers: 5, energy: 22, seed, density: 0.34 })
        });
        const json = await res.json();
        state.currentMapName = `procedural_seed_${seed}`;
        state.currentMapText = json.mapText;
      } else {
        state.currentMapName = `procedural_seed_${seed}`;
        state.currentMapText = FALLBACK_PRESETS[seed % FALLBACK_PRESETS.length].mapText;
      }
      await solveCurrentMap();
      await runBenchmark();
    });

    els.btnBenchmark.addEventListener("click", runBenchmark);

    els.chkFrontier.addEventListener("change", () => {
      state.showFrontier = els.chkFrontier.checked;
      renderCanvas();
    });

    els.chkTrails.addEventListener("change", () => {
      state.showTrails = els.chkTrails.checked;
      renderCanvas();
    });

    els.btnToggleEditor.addEventListener("click", () => {
      state.editMode = !state.editMode;
      els.editorPalette.classList.toggle("hidden", !state.editMode);
      els.btnToggleEditor.textContent = state.editMode ? t().closeEditor : t().editMap;
    });

    els.btnSolveEdited.addEventListener("click", async () => {
      await solveCurrentMap();
      await runBenchmark();
    });

    els.btnRawMap.addEventListener("click", () => {
      els.rawMapTextarea.value = state.currentMapText;
      els.rawMapModal.classList.remove("hidden");
    });

    els.btnCloseModal.addEventListener("click", () => els.rawMapModal.classList.add("hidden"));
    els.btnLoadRawMap.addEventListener("click", async () => {
      state.currentMapText = els.rawMapTextarea.value;
      state.currentMapName = "custom_map";
      els.rawMapModal.classList.add("hidden");
      await solveCurrentMap();
      await runBenchmark();
    });

    els.btnReset.addEventListener("click", () => {
      state.playing = false;
      state.playTime = 0;
      els.btnPlay.textContent = t().play;
      updateTickUI();
      renderCanvas();
    });

    els.btnStepBack.addEventListener("click", () => {
      state.playing = false;
      state.playTime = Math.max(0, Math.floor(state.playTime) - 1);
      els.btnPlay.textContent = t().play;
      updateTickUI();
      renderCanvas();
    });

    els.btnStepForward.addEventListener("click", () => {
      if (!state.data) return;
      state.playing = false;
      state.playTime = Math.min(state.data.solution.makespan, Math.floor(state.playTime) + 1);
      els.btnPlay.textContent = t().play;
      updateTickUI();
      renderCanvas();
    });

    els.btnEnd.addEventListener("click", () => {
      if (!state.data) return;
      state.playing = false;
      state.playTime = state.data.solution.makespan;
      els.btnPlay.textContent = t().play;
      updateTickUI();
      renderCanvas();
    });

    els.btnPlay.addEventListener("click", () => {
      if (!state.data) return;
      if (!state.playing && state.playTime >= state.data.solution.makespan) {
        state.playTime = 0;
      }
      state.playing = !state.playing;
      els.btnPlay.textContent = state.playing ? t().pause : t().play;
    });

    els.speedSlider.addEventListener("input", () => {
      state.speed = parseFloat(els.speedSlider.value) * 0.5;
      els.speedLabel.textContent = `${state.speed.toFixed(1)}x`;
    });

    els.canvas.addEventListener("mousedown", e => {
      if (state.editMode) {
        state.isPainting = true;
        applyBrushAtCanvasEvent(e);
      }
    });
    els.canvas.addEventListener("mousemove", e => {
      if (state.editMode && state.isPainting) {
        applyBrushAtCanvasEvent(e);
      }
    });
    window.addEventListener("mouseup", () => { state.isPainting = false; });
    window.addEventListener("resize", renderCanvas);
  }

  async function init() {
    const params = new URLSearchParams(window.location.search);
    const reqLang = params.get("lang") || localStorage.getItem("roverfleet_lang");
    if (reqLang === "tr" || reqLang === "en") {
      state.lang = reqLang;
    }

    buildEditorUI();
    bindEvents();
    await checkBackend();
    await loadPresets();

    const reqScenario = params.get("scenario");
    const reqAlgo = params.get("algo");
    const reqTick = params.get("tick");

    if (reqAlgo && ["cbs", "prioritized", "astar", "dijkstra"].includes(reqAlgo)) {
      state.algorithm = reqAlgo;
      els.solverTabs.forEach(tab => {
        tab.classList.toggle("active", tab.dataset.algo === reqAlgo);
      });
    }
    if (reqScenario) {
      const found = state.presets.find(p => p.name === reqScenario);
      if (found) {
        state.currentMapName = found.name;
        state.currentMapText = found.mapText;
        els.presetSelect.value = found.name;
      }
    }

    applyLanguage();
    await solveCurrentMap();
    await runBenchmark();

    if (reqTick !== null && state.data) {
      const targetTick = Math.max(0, Math.min(state.data.solution.makespan, parseInt(reqTick, 10) || 0));
      state.playTime = targetTick;
      updateTickUI();
      renderCanvas();
    }

    requestAnimationFrame(animationLoop);
  }

  init();
})();
