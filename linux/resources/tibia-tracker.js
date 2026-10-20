// Script do KWin: avisa o Tibia Scarab Eye (D-Bus) sempre que a janela do cliente do Tibia aparece, some, muda de lugar,
// de tamanho, de titulo ou de estado. Substitui EnumWindows/GetWindowRect do app Windows; no Wayland so o compositor sabe isso.
const SERVICE = "br.tibiascarabeye.Tracker";
const PATH = "/Tracker";
const watched = [];

function isTibia(w) {
    return w && w.normalWindow && String(w.resourceClass).toLowerCase() === "com.tibia.client" && String(w.caption).indexOf("Tibia") === 0;
}
function rect(r) { return {x: r.x, y: r.y, w: r.width, h: r.height}; }
function findTibia() {
    const list = workspace.windowList();
    for (let i = 0; i < list.length; i++) if (isTibia(list[i])) return list[i];
    return null;
}
function report() {
    const w = findTibia();
    const msg = w ? {
        found: true, caption: String(w.caption), pid: w.pid, frame: rect(w.frameGeometry), client: rect(w.clientGeometry),
        minimized: !!w.minimized, fullscreen: !!w.fullScreen, active: !!w.active
    } : {found: false};
    callDBus(SERVICE, PATH, SERVICE, "Update", JSON.stringify(msg));
}
function watch(w) {
    if (!w || watched.indexOf(w) >= 0) return;
    watched.push(w);
    ["frameGeometryChanged", "clientGeometryChanged", "minimizedChanged", "fullScreenChanged", "activeChanged", "captionChanged"].forEach(function (name) {
        if (w[name]) w[name].connect(function () { if (isTibia(w)) report(); else if (name === "captionChanged") report(); });
    });
}
workspace.windowAdded.connect(function (w) { watch(w); report(); });
workspace.windowRemoved.connect(function (w) { const i = watched.indexOf(w); if (i >= 0) watched.splice(i, 1); report(); });
const initial = workspace.windowList();
for (let i = 0; i < initial.length; i++) watch(initial[i]);
report();
