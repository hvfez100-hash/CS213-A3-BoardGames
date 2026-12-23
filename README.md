# Board Games (CS213 – Assignment 3)

11 board games in one Windows GUI app, written in C++17 with the Win32 API.
No external libraries are needed.

## 1. Games

SUS · Four-in-a-row · 5x5 Tic-Tac-Toe · Word · Misère · Diamond · 4x4 Tic-Tac-Toe · Pyramid · Numerical · Memory · Infinity

## 2. Before you start

Check that the folder has these files:

- `GuiMain.cpp`, `IGame.h`, `Games.h` (the GUI)
- `BoardGames.pro` (project file for Qt Creator)
- `BoardGame_Framework.h`
- The `.h` and `.cpp` files of all the games
- `dic.txt` (word list, needed only for the Word game)

If you got a `.zip` file, right-click it and choose **Extract All** first.
Use a simple path such as `C:\BoardGames_GUI` (no spaces, no Arabic letters).

## 3. Run the game

Choose **one** of these ways.

### Way A: Qt Creator (easiest)

Qt Creator is only used as the editor. The app does not use Qt libraries.

1. Install Qt with a **MinGW 64-bit** kit.
2. Open Qt Creator and press `Ctrl+O`.
3. Choose `BoardGames.pro`.
4. Select **Desktop Qt MinGW 64-bit**, then click **Configure Project**.
5. Click **Projects → Run → Working directory** and choose the game folder.
6. Press `Ctrl+R` to build and run.

### Way B: PowerShell with MinGW

1. Open PowerShell inside the game folder.
2. Build:

```powershell
g++ -std=c++17 -mwindows (Get-ChildItem *.cpp -Exclude main*,XO-Windows.cpp).Name -o game.exe -static -lgdi32
```

3. Run:

```powershell
.\game.exe
```

### Way C: WSL (Ubuntu) with Wine

Use this if Windows blocks `game.exe`.

1. Open PowerShell and type `wsl`.
2. Install the tools (only the first time):

```bash
sudo apt update
sudo apt install -y g++-mingw-w64-x86-64 wine
```

3. Go to the game folder. Change `YOUR_NAME` to your Windows user name:

```bash
cd /mnt/c/Users/YOUR_NAME/Downloads/BoardGames_GUI
```

4. Build and run:

```bash
x86_64-w64-mingw32-g++ -std=c++17 -mwindows $(ls *.cpp | grep -vE '^(main|XO-Windows)') -o game.exe -static -lgdi32
wine game.exe
```

The first run can be slow. Look for the Wine icon in the taskbar.

## 4. How to play

1. Choose the type of each player: **Human**, **Random** or **Smart AI**.
2. Click the name of a game.
3. Click a cell to play.
4. Click **Menu** to go back.

| Game | Special control |
|---|---|
| Word | Type a letter, then click a cell |
| Numerical | Type a number (odd or even), then click a cell |
| 4x4 Tic-Tac-Toe | Click your piece, then click an empty cell next to it |

**Note:** in Numerical, Memory and Infinity, "Smart AI" plays random moves.

## 5. Common problems

| Problem | Solution |
|---|---|
| "Application Control policy has blocked this file" | Smart App Control blocked the app. Use Way C, or another computer |
| The Word game never finds a winner | Put `dic.txt` in the game folder and run from that folder |
| "multiple definition of main" or "WinMain" | Do not add `main.cpp` or `XO-Windows.cpp` to the GUI build |
| "Permission denied" while building | Close the old game window, then build again |
| No kit in Qt Creator | Add **MinGW 64-bit** with the Qt Maintenance Tool |
