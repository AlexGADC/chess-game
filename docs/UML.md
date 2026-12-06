# Diagrame UML

Diagramele sunt scrise in [Mermaid](https://mermaid.js.org/), ca text. GitHub le deseneaza direct
cand deschizi acest fisier. Pentru o imagine (PNG/SVG) pentru prezentare: se copiaza blocul de cod in
[mermaid.live](https://mermaid.live) si se apasa "Export".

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

**API-ul** (`ChessLogic/API/`, singura parte vizibila din afara lui `ChessLogic`) e marcat cu
**albastru**. Clasele interne ale logicii sunt **verzi**, cele ale interfetei grafice **portocalii**.

```mermaid
classDiagram
    direction TB

    namespace API {
        class IGame {
            <<interface>>
            +Produce()$ IGamePtr
            +AddListener(listener: IGameListenerWeakPtr)
            +RemoveListener(listener: IGameListener*)
            +MakeMove(from: Position, to: Position)
            +PromotePawn(newType: EPieceType)
            +Restart()
            +GetPieceInfo(position: Position) IPieceInfoPtr
            +GetPossibleMoves(from: Position) PositionList
            +GetCurrentPlayer() EColor
            +GetState() EGameState
            +IsGameOver() bool
        }
        class IGameListener {
            <<interface>>
            +OnMoveMade(from: Position, to: Position)
            +OnPawnPromotionRequired(position: Position)
            +OnCheck(colorInCheck: EColor)
            +OnGameOver(finalState: EGameState)
            +OnGameRestarted()
        }
        class IPieceInfo {
            <<interface>>
            +GetType() EPieceType
            +GetColor() EColor
        }
        class Position {
            <<struct>>
            +row: int
            +col: int
        }
        class EColor {
            <<enumeration>>
            White
            Black
        }
        class EPieceType {
            <<enumeration>>
            King
            Queen
            Rook
            Bishop
            Knight
            Pawn
        }
        class EGameState {
            <<enumeration>>
            Playing
            Check
            WaitingForPromotion
            Checkmate
            Stalemate
            Draw
        }
        class ChessException
        class InvalidMoveException
        class OutOfBoundsException
        class InvalidStateException
    }

    namespace ChessLogic {
        class Game {
            -m_board: Board
            -m_currentPlayer: EColor
            -m_state: EGameState
            -m_promotionPosition: optional~Position~
            -m_halfMoveClock: int
            -m_positionCounts: map~string, int~
            -m_listeners: vector~IGameListenerWeakPtr~
            -NotifyListeners(notification)
            -ValidateMove(from, to)
            -FinishTurn()
            -EvaluateState() EGameState
            -IsDraw() bool
        }
        class Board {
            -m_squares: PiecePtr[8][8]
            -m_enPassantTarget: optional~Position~
            +Reset()
            +Clear()
            +GetPiece(position) PiecePtr
            +PlacePiece(position, piece)
            +MovePiece(from, to)
            +GetLegalMoves(from) PositionList
            +HasAnyLegalMove(color) bool
            +IsSquareAttacked(position, attackerColor) bool
            +IsInCheck(color) bool
            +HasInsufficientMaterial() bool
            +GetPositionKey() string
        }
        class Piece {
            <<abstract>>
            -m_type: EPieceType
            -m_color: EColor
            -m_hasMoved: bool
            +Produce(type, color)$ PiecePtr
            +Clone() PiecePtr
            +GetAttackedSquares(board, from)* PositionList
            +GetPseudoLegalMoves(board, from) PositionList
            #GetMovesInDirections(board, from, directions, maxSteps) PositionList
        }
        class King
        class Queen
        class Rook
        class Bishop
        class Knight
        class Pawn
    }

    namespace ChessUI {
        class App {
            -m_game: IGamePtr
            -m_listener: shared_ptr~UIGameListener~
            -m_theme: ETheme
            +Run()
            -TryMove(from, to)
            -TryPromote(type)
            -ApplyTheme(theme)
        }
        class UIGameListener {
            -m_history: vector~MoveRecord~
            +GetLastMove() optional~Move~
            +GetMoveHistory() vector~MoveRecord~
            +IsInCheck() bool
            +IsGameOver() bool
            +GetFinalGameState() EGameState
        }
        class MoveRecord {
            <<struct>>
            +from: Position
            +to: Position
            +durationSeconds: float
        }
        class BoardView {
            +Draw(target, game: IGame)
            +PixelToPosition(pixel) optional~Position~
            +StartMoveAnimation(type, color, from, to)
            +SetTheme(theme)
        }
        class PieceRenderer {
            +LoadTextures(textureFolder)
            +Draw(target, type, color, center, squareSize)
        }
        class PromotionPickerView {
            +GetClickedType(pixel) optional~EPieceType~
        }
        class GameOverOverlay {
            +GetClickedAction(pixel) EGameOverAction
            +Draw(target, state, currentPlayer)
        }
        class MoveHistoryView {
            +Scroll(wheelDelta, totalMoves)
            +Draw(target, history)
        }
        class ThemePickerScreen {
            +GetClickedTheme(pixel) optional~ETheme~
        }
        class Theme {
            <<struct>>
            +id: ETheme
            +pieceFolder: string
            +lightSquare, darkSquare: Color
        }
        class PlayerBarView
        class MenuScreen
        class Button
    }

    %% API: interfaces, exceptions
    ChessException <|-- InvalidMoveException
    ChessException <|-- OutOfBoundsException
    ChessException <|-- InvalidStateException
    IGame ..> IGameListener : notifies
    IGame ..> IPieceInfo : returns

    %% Logic implements the API
    IGame <|.. Game
    IPieceInfo <|.. Piece
    Game *-- Board
    Game o-- "0..*" IGameListener : weak_ptr
    Game ..> ChessException : throws
    Board *-- "0..32" Piece
    Piece ..> Board : reads
    Piece <|-- King
    Piece <|-- Queen
    Piece <|-- Rook
    Piece <|-- Bishop
    Piece <|-- Knight
    Piece <|-- Pawn

    %% UI uses only the API (it includes ChessLogicAPI.h)
    App --> IGame : uses
    App *-- UIGameListener
    App *-- PieceRenderer
    App *-- BoardView
    App *-- PromotionPickerView
    App *-- GameOverOverlay
    App *-- MoveHistoryView
    App *-- "2" PlayerBarView
    App *-- "2" MenuScreen
    App *-- ThemePickerScreen
    App ..> Theme : applies
    IGameListener <|.. UIGameListener
    UIGameListener *-- "0..*" MoveRecord
    BoardView ..> IGame : reads
    BoardView --> PieceRenderer
    PromotionPickerView --> PieceRenderer
    ThemePickerScreen *-- "4" PieceRenderer : previews
    MoveHistoryView ..> MoveRecord : shows
    App *-- "2" Button : theme, exit
    MenuScreen *-- "1..*" Button
    GameOverOverlay *-- "2" Button

    style IGame fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style IGameListener fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style IPieceInfo fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style Position fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style EColor fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style EPieceType fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style EGameState fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style ChessException fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style InvalidMoveException fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style OutOfBoundsException fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px
    style InvalidStateException fill:#cfe2ff,stroke:#0d6efd,stroke-width:2px

    style Game fill:#d1e7dd,stroke:#198754
    style Board fill:#d1e7dd,stroke:#198754
    style Piece fill:#d1e7dd,stroke:#198754
    style King fill:#d1e7dd,stroke:#198754
    style Queen fill:#d1e7dd,stroke:#198754
    style Rook fill:#d1e7dd,stroke:#198754
    style Bishop fill:#d1e7dd,stroke:#198754
    style Knight fill:#d1e7dd,stroke:#198754
    style Pawn fill:#d1e7dd,stroke:#198754

    style App fill:#ffe5d0,stroke:#fd7e14
    style UIGameListener fill:#ffe5d0,stroke:#fd7e14
    style BoardView fill:#ffe5d0,stroke:#fd7e14
    style PromotionPickerView fill:#ffe5d0,stroke:#fd7e14
    style PlayerBarView fill:#ffe5d0,stroke:#fd7e14
    style MenuScreen fill:#ffe5d0,stroke:#fd7e14
    style MoveRecord fill:#ffe5d0,stroke:#fd7e14
    style PieceRenderer fill:#ffe5d0,stroke:#fd7e14
    style GameOverOverlay fill:#ffe5d0,stroke:#fd7e14
    style MoveHistoryView fill:#ffe5d0,stroke:#fd7e14
    style ThemePickerScreen fill:#ffe5d0,stroke:#fd7e14
    style Theme fill:#ffe5d0,stroke:#fd7e14
    style Button fill:#ffe5d0,stroke:#fd7e14
```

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
