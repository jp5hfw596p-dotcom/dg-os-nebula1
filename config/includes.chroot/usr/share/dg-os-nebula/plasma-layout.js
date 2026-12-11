// DG OS NEBULA — compact centered Plasma 6 floating dock.
var oldPanels = panels();
for (var i = oldPanels.length - 1; i >= 0; --i) oldPanels[i].remove();

var panel = new Panel();
panel.location = "bottom";
panel.height = 56;
panel.alignment = "center";
panel.floating = true;
// Plasma panel length is expressed as a percentage of the available screen width.
panel.length = 68;
panel.minimumLength = 68;
panel.maximumLength = 68;

var menu = panel.addWidget("org.kde.plasma.kickoff");
menu.currentConfigGroup = ["General"];
menu.writeConfig("icon", "dg-os-nebula");
menu.writeConfig("showAppsByName", true);

var leftSpacer = panel.addWidget("org.kde.plasma.panelspacer");
leftSpacer.currentConfigGroup = ["General"];
leftSpacer.writeConfig("expanding", true);

var tasks = panel.addWidget("org.kde.plasma.icontasks");
tasks.currentConfigGroup = ["General"];
tasks.writeConfig("launchers", [
  "applications:org.kde.dolphin.desktop",
  "applications:firefox-esr.desktop",
  "applications:org.kde.discover.desktop",
  "applications:vlc.desktop",
  "applications:org.kde.gwenview.desktop",
  "applications:org.kde.kate.desktop",
  "applications:org.kde.konsole.desktop",
  "applications:systemsettings.desktop"
].join(","));
tasks.writeConfig("showOnlyCurrentDesktop", false);
tasks.writeConfig("showOnlyCurrentActivity", false);

var rightSpacer = panel.addWidget("org.kde.plasma.panelspacer");
rightSpacer.currentConfigGroup = ["General"];
rightSpacer.writeConfig("expanding", true);

panel.addWidget("org.kde.plasma.systemtray");
var clock = panel.addWidget("org.kde.plasma.digitalclock");
clock.currentConfigGroup = ["Appearance"];
clock.writeConfig("showDate", true);
clock.writeConfig("use24hFormat", true);
clock.writeConfig("dateFormat", "shortDate");
