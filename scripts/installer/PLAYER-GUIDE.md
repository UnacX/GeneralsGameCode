# Play together: install guide

You need your own copy of Command and Conquer Generals Zero Hour.

## Install

1. Run GenPatcher.
2. Close the game.
3. Close GameRanger and the ShockWave launcher.
4. Get the installer file from your friend.
5. Get the long check number (SHA-256) from your friend's message.
6. Open the folder with the installer file.
7. Hold Shift and right-click an empty space.
8. Click "Open PowerShell window here" (or "Open in Terminal").
9. Type this and press Enter:

   ```
   Get-FileHash .\ZeroHour-Friends-Setup*.exe
   ```

10. Compare the long number with your friend's number.
11. If it is different, delete the file. Stop.
12. Double-click the installer file.
13. Windows may say "Windows protected your PC". This file is not signed.
14. Only if the numbers were the same: click "More info".
15. Click "Run anyway".
16. Click "Yes" when Windows asks for permission.
17. Check the folder. It should be your Zero Hour folder.
18. Click "Install".
19. Read the check code, for example `DA8B-0731`.
20. Ask your friends for their check code. All codes must be the same.

Do not turn your antivirus off. If it blocks the file, tell your friend.

## Undo

1. Close the game.
2. Open Windows Settings.
3. Click "Apps".
4. Click "Installed apps".
5. Find "Zero Hour Friends Build".
6. Click "Uninstall".

Your old game files come back.
