KotOR co-op test build
======================

This folder holds the game engine only. It contains no game files: it
plays from YOUR copies of Star Wars: Knights of the Old Republic and
Knights of the Old Republic II (Steam versions), and never changes them.

1. Double-click Setup.cmd once. It asks where KotOR and KotOR II are
   installed (it usually finds the Steam folders itself) and for the name
   other players see. It writes reone.cfg in this folder.

2. To host: double-click Host.cmd. On the main menu choose New Game or Load
   Game as usual. Your join code (like K7QM-4TXR) shows on the main menu's
   Co-op screen and in game under Options > Co-op, with a Copy button.
   Send the code to your friend however you like. When they connect you
   get an Accept / Decline prompt.

3. To join: double-click Join.cmd and type or paste the code. Or start the
   game and use Co-op > Join a game on the main menu.

   The first time, Windows may ask whether engine.exe may use the network:
   allow it, or co-op cannot connect.

4. Something went wrong? Double-click ReportBug.cmd right after it happens.
   It makes a zip in the reports folder with the game's log, the co-op
   state recording and your settings (no game files, no saves), and opens
   the folder. Send that zip to the developer with a line about what
   happened.
