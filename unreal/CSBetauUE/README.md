# CS Betau UE

Unreal Engine 5.4 rebuild path for CS Betau.

Open with:

```powershell
E:\software\UE_5.4\Engine\Binaries\Win64\UnrealEditor.exe .\CSBetauUE.uproject
```

The first C++ pass spawns a runtime Dust-II-style blockout, first-person pawn, lighting, sky light, and height fog on top of UE 5.4's DX12/Lumen renderer.

Build the game target:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\BuildGame.ps1
```

Run an uncooked development session through the editor runtime:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\RunUncooked.ps1
```

Create a standalone Win64 package:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\PackageWin64.ps1
```

Do not run `Binaries\Win64\CSBetauUE.exe` directly unless the project has been cooked/staged first. That exe is only the compiled game binary; without cooked `Content` and shader libraries it will fail with a missing global shader library.

Current local note: `CSBetauUE`, `CSBetauUEEditor`, and Win64 `BuildCookRun` packaging all complete successfully on this machine as of 2026-06-06. UnrealBuildTool still warns that MSVC 14.44 is not UE 5.4's preferred 14.38 toolchain, but the current development build and cooked package are valid.
