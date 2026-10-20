for (const w of workspace.windowList()) {
    const g = w.frameGeometry, c = w.clientGeometry;
    print("TSE|" + w.resourceClass + "|" + w.caption + "|" + w.pid + "|" + g.x + "," + g.y + "," + g.width + "," + g.height + "|client " + c.x + "," + c.y + "," + c.width + "," + c.height + "|min=" + w.minimized + "|fs=" + w.fullScreen);
}
