// DG OS NEBULA — Plasma desktop layout matching the approved reference.
var oldPanels = panels();
for (var i = oldPanels.length - 1; i >= 0; --i) {
    oldPanels[i].remove();
}

var nebulaPanel = new Panel();
nebulaPanel.location = "bottom";
nebulaPanel.height = 58;
nebulaPanel.alignment = "center";
nebulaPanel.floating = true;

var menu = nebulaPanel.addWidget("org.kde.plasma.kickoff");
menu.currentConfigGroup = ["General"];
menu.writeConfig("icon", "dg-os-nebula");

var leftSpacer = nebulaPanel.addWidget("org.kde.plasma.panelspacer");
leftSpacer.currentConfigGroup = ["General"];
leftSpacer.writeConfig("expanding", true);

var tasks = nebulaPanel.addWidget("org.kde.plasma.icontasks");
tasks.currentConfigGroup = ["General"];
tasks.writeConfig("launchers", [
    "applications:org.kde.dolphin.desktop",
    "applications:firefox-esr.desktop",
    "applications:org.kde.discover.desktop",
    "applications:org.kde.elisa.desktop",
    "applications:org.kde.kate.desktop",
    "applications:org.kde.konsole.desktop",
    "applications:systemsettings.desktop"
].join(","));

var rightSpacer = nebulaPanel.addWidget("org.kde.plasma.panelspacer");
rightSpacer.currentConfigGroup = ["General"];
rightSpacer.writeConfig("expanding", true);

nebulaPanel.addWidget("org.kde.plasma.systemtray");

var clock = nebulaPanel.addWidget("org.kde.plasma.digitalclock");
clock.currentConfigGroup = ["Appearance"];
clock.writeConfig("showDate", true);
clock.writeConfig("use24hFormat", true);
