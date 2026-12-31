// LINE under Wine draws its window shadow with 8 thin, untitled windows.
// After line_strip_fixer makes them managed, KWin flags them "demands
// attention" every time they are shown, which turns LINE's taskbar entry
// orange. Clear the flag on those windows only; the real LINE window keeps
// its normal notification behaviour.
const THIN_PX = 32;

function isLineShadow(w) {
    return w && w.resourceClass === "line.exe" &&
           w.caption.trim() === "" &&
           (w.width <= THIN_PX || w.height <= THIN_PX);
}

function clear(w) {
    if (isLineShadow(w) && w.demandsAttention) w.demandsAttention = false;
}

function watch(w) {
    if (!w || w.resourceClass !== "line.exe") return;
    w.demandsAttentionChanged.connect(() => clear(w));
    clear(w);
}

workspace.windowList().forEach(watch);
workspace.windowAdded.connect(watch);

// Plasma's taskbar activates a window's transient child instead of the window
// itself (libtaskmanager, WaylandTasksModel::requestActivate). For LINE that
// child is a shadow window, so clicking the taskbar icon did nothing. Pass the
// focus on to the real LINE window. The KWin rule for these windows must not
// force "accept focus = no", or KWin ignores the click before this can run.
workspace.windowActivated.connect(w => {
    if (!isLineShadow(w)) return;
    // While LINE is being minimized, KWin briefly focuses a shadow. Leave that
    // alone, or LINE would pop straight back up.
    const main = w.transientFor;
    if (main && !main.minimized && !w.minimized) workspace.activeWindow = main;
});
