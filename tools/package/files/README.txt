KotOR co-op test build
======================

This folder holds the game engine only. It contains no game files: it
plays from YOUR copies of Star Wars: Knights of the Old Republic and
Knights of the Old Republic II (Steam versions; GOG copies should work
but are untested), and never changes them.

1. Double-click "Play KotOR Co-op.cmd". The first time, it finds your
   KotOR and KotOR II installs by itself (Steam, including libraries on
   other drives, and GOG). If it can't find one, click Change... and pick
   the folder that has swkotor.exe or swkotor2.exe. Your name defaults to
   your Windows user name; change it in the box.
   Display: "Fullscreen windowed" (the default: a borderless window at
   your desktop resolution, easy to Alt+Tab), "Fullscreen" (switches the
   screen to the Size you pick) or "Windowed" (a window of that Size).

2. To host: click "Host a co-op game", then New Game or Load Game as usual.
   Your join code (like K7QM-4TXR) shows on the main menu's Co-op screen
   and in game under Options > Co-op, with a Copy button. Send the code to
   your friend however you like. When they connect you get an Accept /
   Decline prompt.

3. To join: paste the code into the launcher and click Join.

   The first time, Windows may warn that engine.exe is an unrecognised app
   (it isn't code-signed): click "More info", then "Run anyway". Windows
   Firewall may ask whether engine.exe may use the network: allow it, or
   co-op cannot connect.

   Setup.cmd, Host.cmd and Join.cmd do the same from a console window if
   the launcher won't open.

   Optional: "Generate enhanced textures" builds extra surface-detail maps
   from your own KotOR install (used by the Enhanced graphics preset). It
   takes about 10 seconds to a minute and uses about 2 GB of disk space.
   The generated files stay on your PC (in the enhanced_textures folder
   here); nothing is uploaded.

4. Something went wrong? Click "Report a bug" in the launcher (or ReportBug.cmd) right after it happens.
   It makes a zip in the reports folder with the game's log, the co-op
   state recording and your settings (no game files, no saves), and opens
   the folder. Send that zip to the developer with a line about what
   happened.
