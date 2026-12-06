# Diagrame UML

Diagrama Use Case de mai jos e scrisa in [Mermaid](https://mermaid.js.org/), ca text; GitHub o deseneaza
direct. Ambele diagrame (Use Case si diagrama de clase) sunt si in Visual Paradigm: `docs/ChessDiagrams.vpp`.

## 1. Use Case

Un singur tip de actor: **jucatorul**. Cei doi jucatori (alb si negru) joaca pe rand la acelasi
calculator, prin aceeasi interfata.

```mermaid
flowchart LR
    player["&lt;&lt;actor&gt;&gt;<br/>Player"]

    subgraph system["Chess Game"]
        direction TB
        startGame(["Player starts a new game"])
        makeMove(["Player makes a move"])
        selectPiece(["Player selects a piece<br/>and sees its legal moves"])
        promotePawn(["Player promotes a pawn"])
        seeState(["Player sees the game state<br/>(turn, check, checkmate,<br/>stalemate, draw)"])
        seeHistory(["Player sees the move history"])
        gameOverChoice(["Player plays again or<br/>returns to the menu"])
        restartGame(["Player restarts the game (F5)"])
        chooseTheme(["Player chooses a theme"])
        backToMenu(["Player returns to the main menu"])
        toggleFullscreen(["Player toggles fullscreen (F11)"])
        exitApp(["Player exits the application"])
    end

    player --- startGame
    player --- makeMove
    player --- seeState
    player --- seeHistory
    player --- restartGame
    player --- chooseTheme
    player --- backToMenu
    player --- toggleFullscreen
    player --- exitApp

    makeMove -. "&lt;&lt;include&gt;&gt;" .-> selectPiece
    promotePawn -. "&lt;&lt;extend&gt;&gt;<br/>pawn reaches the last rank" .-> makeMove
    gameOverChoice -. "&lt;&lt;extend&gt;&gt;<br/>checkmate, stalemate or draw" .-> makeMove
```

Numele cazurilor de utilizare sunt de forma **subiect + predicat** (cine face si ce face).

| Use case | Ce face sistemul |
|---|---|
| Player starts a new game | Meniul "Play" porneste o partida noua; albul muta primul. |
| Player makes a move | Jucatorul la mutare alege piesa si destinatia. O mutare ilegala e refuzata cu un mesaj, fara sa schimbe nimic. Dupa mutare, tura trece la celalalt jucator. |
| Player selects a piece and sees its legal moves | Se afiseaza doar mutarile legale ale piesei (cele care nu-si lasa propriul rege in sah). |
| Player promotes a pawn | Cand un pion ajunge pe ultimul rand, jucatorul alege dama, tura, nebunul sau calul (click sau Q/R/B/N). Tura trece abia dupa alegere. |
| Player sees the game state | Bara de jos arata cine muta, sah, mat (cu castigatorul), pat sau remiza (material insuficient, repetitie de 3 ori, regula celor 50 de mutari). |
| Player sees the move history | Panoul din dreapta listeaza mutarile partidei si cat a durat fiecare; se deruleaza cu rotita mouse-ului. |
| Player plays again or returns to the menu | Cand partida se termina, peste tabla apare un panou cu rezultatul si butoanele "Play again" si "Main menu". |
| Player chooses a theme | Din Settings > Themes sau cu tasta T: Minecraft, Classic Wood, Cyber Neon sau Ocean (culorile tablei si piesele). |
| Player restarts the game / returns to the main menu / toggles fullscreen / exits the application | Comenzi ale interfetei. |

## 2. Class diagram

Diagrama de clase e in Visual Paradigm: `docs/ChessDiagrams.vpp`, diagrama **Chess Class Diagram**.
Pachetele sunt cadre: `ChessLogic` (verde) cu `API` (galben, evidentiat) in el, `ChessUI` (piersica)
si `ChessTests` (gri). Modelul e generat din cod cu `tools/uml/generate_xmi.py` (vezi `docs/VisualParadigm.md`).

### Cum se citeste

- **Observer**: `Game` (subiectul) tine o lista de `weak_ptr<IGameListener>` si ii anunta pe toti prin
  `NotifyListeners()`. `UIGameListener` din interfata e un observator; in teste, `MockGameListener`.
- **Factory**: `IGame::Produce()` creeaza un `Game`, iar `Piece::Produce(type, color)` piesa potrivita.
  Interfata grafica nu vede niciodata `Game`, `Board` sau `Piece`, doar interfetele din API: include
  un singur fisier, `ChessLogicAPI.h`, care aduna toate headerele din `ChessLogic/API/`.
- **UI fara logica de joc**: `UIGameListener` doar tine minte ce i-a spus jocul (ultima mutare,
  istoricul, sah, final), ca sa le deseneze `BoardView`, `MoveHistoryView` si `GameOverOverlay`.
  Toate regulile raman in `Game` si `Board`.
- **Fara cod duplicat**: tura, nebunul, dama, regele si calul folosesc aceeasi functie,
  `Piece::GetMovesInDirections()`; difera doar prin lista de directii si numarul maxim de pasi
  (7 pentru tura, nebun, dama; 1 pentru rege si cal). Pionul are regulile lui.
- `Board::GetLegalMoves()` incearca fiecare mutare pe o copie a tablei si o pastreaza doar daca propriul
  rege nu ramane in sah.
