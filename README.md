# Chess Game

Joc de sah in C++, impartit in 3 proiecte:

| Proiect | Ce contine |
|---|---|
| `ChessLogic` | Logica jocului (static library). Folderul `API/` e singura parte vizibila din afara. |
| `ChessUI` | Interfata grafica. Include **doar** headere din `ChessLogic/API/`. |
| `ChessTests` | Unit teste cu GTest + GMock. |

## API (`ChessLogic/API/`)

- Interfete: `IGame`, `IGameListener` (Observer), `IPieceInfo`
- Enum-uri: `EColor`, `EPieceType`, `EGameState`
- Elementare: `Position`, exceptiile din `ChessExceptions.h`

API-ul se schimba doar cu acordul intregii echipe.

## Conventie coordonate

`row 0` = linia 1 (randul de baza al albului), `col 0` = coloana a.

## Reguli Git

- Nu se lucreaza direct pe `main`: fiecare pe branch-ul lui, apoi pull request.
- Fiecare PR e verificat de colegul din aceeasi pereche.

## Build

- Se deschide `ChessGame.sln` in Visual Studio 2022 sau 2026 (x64). Nu trebuie instalat nimic separat.
- Dependintele vin din vcpkg-ul inclus in Visual Studio, dupa `vcpkg.json`:
  - `ChessTests` foloseste feature-ul `tests` (GTest + GMock, legat static, ca Test Explorer sa gaseasca testele);
  - `ChessUI` foloseste feature-ul `ui` (SFML, ca DLL-uri copiate langa `ChessUI.exe`).
- Primul build descarca si compileaza dependintele (cateva minute pentru SFML), in `vcpkg_installed/`.
- Pentru a porni jocul: click dreapta pe `ChessUI` > Set as Startup Project, apoi F5.

