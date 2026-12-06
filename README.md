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

## Structura

| Folder | Ce e acolo |
|---|---|
| `ChessLogic/API/` | `IGame` (cu `IGame::Produce()`), `IGameListener`, `IPieceInfo`, enum-urile, `Position`, exceptiile |
| `ChessLogic/` | `Game` (ture, stari, Observer), `Board` (tabla si mutarile legale), `Piece` si cele 6 piese |
| `ChessUI/` | `App` (ferestre si meniuri), `BoardView`, `PromotionPickerView`, `PlayerBarView`, `UIGameListener` |
| `ChessTests/` | `GameTest`, `GameListenerTest` (cu `MockGameListener`), `BoardTest`, `PieceTest` |
| `docs/ChessDiagrams.vpp` | Diagramele in Visual Paradigm: Use Case si diagrama de clase (API-ul evidentiat) |
| `docs/UML.md` | Diagrama Use Case in Mermaid si explicatii despre design |

## Ce stie jocul

- Toate mutarile, inclusiv rocada, en passant si promovarea (click pe piesa sau Q/R/B/N).
- O mutare care si-ar lasa propriul rege in sah nu e permisa.
- Final de partida: mat, pat si remiza prin material insuficient, repetitia aceleiasi pozitii de 3 ori
  si regula celor 50 de mutari.
- Taste: F5 partida noua, F11 fullscreen, Esc meniul principal.

## Design

- **Observer**: `Game` e subiectul, `IGameListener` observatorul. Toate notificarile trec prin
  `Game::NotifyListeners()`; listenerii sunt tinuti ca `weak_ptr`.
- **Factory**: `IGame::Produce()` si `Piece::Produce(type, color)`.
- Interfata grafica nu contine reguli de sah: intreaba `IGame` ce mutari sunt posibile si ii trimite
  click-urile jucatorului.
- Erorile se semnaleaza cu exceptiile din `ChessExceptions.h`.

## Conventie coordonate

`row 0` = linia 1 (randul de baza al albului), `col 0` = coloana a.

## Reguli Git

- Nu se lucreaza direct pe `main`: fiecare pe branch-ul lui, apoi pull request.
- Fiecare PR e verificat de colegul din aceeasi pereche.

## Build

- Se deschide `ChessGame.sln` in Visual Studio 2022 sau 2026 (x64). Nu trebuie instalat nimic separat.
- Dependintele (GTest + GMock, SFML) vin din vcpkg-ul inclus in Visual Studio, dupa `vcpkg.json`.
  Setarile sunt in `vcpkg-setup.props`, comune pentru `ChessTests` si `ChessUI`.
- Totul e legat static (`x64-windows-static-md`): `ChessUI.exe` nu are nevoie de DLL-uri, iar Test
  Explorer gaseste testele pentru ca GTest e in `ChessTests.exe`.
- Primul build descarca si compileaza dependintele (cateva minute pentru SFML), in `vcpkg_installed/`.
  Dupa ce iei aceasta versiune, sterge o data folderul vechi `vcpkg_installed/`.
- Pentru a porni jocul: click dreapta pe `ChessUI` > Set as Startup Project, apoi F5.

