(() => {
  const bridge = window.ZeroNexBridge || null;
  let currentScene = { name: "NeonHopperDemo", entities: [] };
  let selectedId = 0;
  let expandedViewport = false;
  const logLines = [];

  function appendLog(line) {
    logLines.push(line);
    if (logLines.length > 100) logLines.shift();
    document.getElementById("consoleLog").textContent = logLines.join("\n");
  }

  function callEngine(payload) {
    if (!bridge) {
      appendLog("[WebPreview] ZeroNexBridge unavailable outside Android host.");
      return { ok: false };
    }
    const resp = JSON.parse(bridge.dispatchEngine(JSON.stringify(payload)));
    if (resp.scene) {
      currentScene = resp.scene;
      renderHierarchy();
      renderInspector();
      renderLogic();
    }
    return resp;
  }

  window.onEngineStatus = (status) => {
    const ramMb = status.rssKb ? (status.rssKb / 1024).toFixed(1) : "--";
    document.getElementById("hud").textContent =
      `FPS: ${status.fps ?? "--"} | DC: ${status.drawCalls ?? "--"} | RAM: ${ramMb} MB`;
    if (status.selectedId) selectedId = status.selectedId;
    if (Array.isArray(status.logs)) {
      status.logs.forEach(appendLog);
    }
  };

  function getSelected() {
    return (currentScene.entities || []).find(e => e.id === selectedId) || null;
  }

  function renderHierarchy() {
    const ul = document.getElementById("hierarchyList");
    ul.innerHTML = "";
    (currentScene.entities || []).forEach(e => {
      const li = document.createElement("li");
      li.className = e.id === selectedId ? "selected" : "";
      li.innerHTML = `<span>${e.name} (#${e.id})</span><small>${e.kind} · ${e.bodyType}</small>`;
      li.onclick = () => {
        selectedId = e.id;
        callEngine({ cmd: "select_entity", id: e.id });
      };
      ul.appendChild(li);
    });
  }

  function renderInspector() {
    const box = document.getElementById("inspectorForm");
    const e = getSelected();
    if (!e) {
      box.textContent = "Select an entity in the Scene tab.";
      return;
    }
    box.innerHTML = `
      <div class="form-grid">
        <label>Name <input id="insName" value="${e.name}" /></label>
        <label>Physics Body
          <select id="insBody">
            ${["None","Static","Dynamic","Kinematic"].map(b => `<option ${e.bodyType===b?"selected":""}>${b}</option>`).join("")}
          </select>
        </label>
        <label>Pos X <input id="insPx" type="number" step="0.2" value="${e.position[0]}" /></label>
        <label>Pos Y <input id="insPy" type="number" step="0.2" value="${e.position[1]}" /></label>
        <label>Scale X <input id="insSx" type="number" step="0.2" value="${e.scale[0]}" /></label>
        <label>Scale Y <input id="insSy" type="number" step="0.2" value="${e.scale[1]}" /></label>
      </div>
      <button id="btnApplyInspector" class="accent">Apply Transform & Physics</button>
    `;
    document.getElementById("btnApplyInspector").onclick = () => {
      callEngine({
        cmd: "update_entity",
        id: e.id,
        name: document.getElementById("insName").value,
        bodyType: document.getElementById("insBody").value,
        position: [
          parseFloat(document.getElementById("insPx").value) || 0,
          parseFloat(document.getElementById("insPy").value) || 0,
          e.position[2]
        ],
        scale: [
          parseFloat(document.getElementById("insSx").value) || 1,
          parseFloat(document.getElementById("insSy").value) || 1,
          e.scale[2]
        ]
      });
    };
  }

  function renderLogic() {
    const ul = document.getElementById("logicList");
    ul.innerHTML = "";
    const e = getSelected();
    if (!e) return;
    (e.logic || []).forEach(r => {
      const li = document.createElement("li");
      li.textContent = `${r.trigger} -> ${r.action} (${r.paramA}, ${r.paramB})`;
      ul.appendChild(li);
    });
  }

  function refreshProjects() {
    if (!bridge) return;
    const list = JSON.parse(bridge.listProjects());
    const ul = document.getElementById("projectList");
    ul.innerHTML = "";
    list.forEach(p => {
      const li = document.createElement("li");
      li.innerHTML = `<span>${p.name}</span><button>Open</button>`;
      li.querySelector("button").onclick = () => {
        const loaded = JSON.parse(bridge.loadProject(p.name));
        if (loaded.ok) {
          document.getElementById("projectName").value = p.name;
          callEngine({ cmd: "load_scene", scene: loaded.scene });
        }
      };
      ul.appendChild(li);
    });
  }

  document.querySelectorAll(".tab").forEach(btn => {
    btn.onclick = () => {
      document.querySelectorAll(".tab, .panel").forEach(el => el.classList.remove("active"));
      btn.classList.add("active");
      document.getElementById(`tab-${btn.dataset.tab}`).classList.add("active");
      if (btn.dataset.tab === "projects") refreshProjects();
    };
  });

  document.getElementById("btnPlay").onclick = () => callEngine({ cmd: "play" });
  document.getElementById("btnPause").onclick = () => callEngine({ cmd: "pause" });
  document.getElementById("btnStop").onclick = () => callEngine({ cmd: "stop" });
  document.getElementById("btnExpand").onclick = () => {
    expandedViewport = !expandedViewport;
    if (bridge) bridge.setViewportRatio(expandedViewport ? 72 : 45);
  };

  document.getElementById("btnAddBox").onclick = () => callEngine({ cmd: "add_entity", name: "Cube", kind: "Box3D" });
  document.getElementById("btnAddSprite").onclick = () => callEngine({ cmd: "add_entity", name: "Sprite", kind: "Sprite2D" });
  document.getElementById("btnDelete").onclick = () => callEngine({ cmd: "delete_selected" });
  document.getElementById("btnUndo").onclick = () => callEngine({ cmd: "undo" });
  document.getElementById("btnRedo").onclick = () => callEngine({ cmd: "redo" });

  document.getElementById("btnAttachLogic").onclick = () => {
    if (!selectedId) return;
    callEngine({
      cmd: "add_logic_rule",
      id: selectedId,
      trigger: document.getElementById("logicTrigger").value,
      action: document.getElementById("logicAction").value,
      paramA: parseFloat(document.getElementById("logicParamA").value) || 0,
      paramB: parseFloat(document.getElementById("logicParamB").value) || 0
    });
  };

  document.getElementById("qualitySelect").onchange = (ev) => {
    callEngine({ cmd: "set_quality", preset: parseInt(ev.target.value, 10) });
  };

  document.getElementById("btnSaveProject").onclick = () => {
    if (!bridge) return;
    const name = document.getElementById("projectName").value;
    const res = JSON.parse(bridge.saveProject(name, JSON.stringify(currentScene)));
    appendLog(res.ok ? `[Project] Saved to ${res.path}` : `[Project] Error: ${res.error}`);
    refreshProjects();
  };

  document.getElementById("btnExportBundle").onclick = () => {
    if (!bridge) return;
    const name = document.getElementById("projectName").value;
    const res = JSON.parse(bridge.exportBundle(name));
    appendLog(res.ok ? `[Export] Bundle created: ${res.bundlePath}` : `[Export] Error: ${res.error}`);
  };

  setTimeout(() => callEngine({ cmd: "get_scene" }), 150);
})();
