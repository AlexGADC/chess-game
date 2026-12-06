# Diagramele in Visual Paradigm

`docs/ChessModel.xmi` contine tot modelul UML al proiectului, generat din cod:

- pachetele `ChessLogic` (cu sub-pachetul `API`), `ChessUI`, `ChessTests`;
- toate clasele, interfetele, enum-urile si structurile, cu atributele si metodele lor
  (vizibilitate, parametri, tip returnat, static / abstract);
- mostenirile (`Piece` <- piese, exceptiile), realizarile interfetelor (`Game` -> `IGame`,
  `Piece` -> `IPieceInfo`, `UIGameListener` si `MockGameListener` -> `IGameListener`);
- asocierile cu agregare / compunere si multiplicitate (ex. `Board` contine 0..32 `Piece`,
  `Game` tine 0..* `IGameListener` prin `weak_ptr`);
- actorul `Player` si cele 12 cazuri de utilizare, cu `<<include>>` si `<<extend>>`.

Daca se schimba codul, fisierul se reface din radacina repo-ului:

```bash
python -I tools/uml/generate_xmi.py
```

## Import

1. Visual Paradigm > **File > New Project** (un proiect nou, ca sa nu se amestece cu modelul vechi).
2. **File > Import > XMI...**, se alege `docs/ChessModel.xmi`, apoi **OK**.
3. In **Model Explorer** (stanga) apar pachetele: `ChessLogic (static library)`,
   `ChessUI (SFML)`, `ChessTests (GTest + GMock)`, `Chess Game (use cases)` si `External types`
   (tipurile din afara proiectului, ca `std::string` sau `sf::Font`; nu trebuie puse pe diagrame).

## Diagrama de clase (API evidentiat)

1. **Diagram > New > Class Diagram**, nume: `ChessClassDiagram`.
2. Din Model Explorer se trag pe diagrama **pachetele** `API`, `ChessLogic`, `ChessUI`, `ChessTests`
   (apar ca dreptunghiuri de pachet), apoi **clasele fiecaruia in interiorul pachetului lui**.
   Relatiile dintre clasele trase pe diagrama apar singure.
3. **Diagram > Layout > Auto Layout** (Hierarchic), apoi se aranjeaza putin de mana.
4. API-ul evidentiat: se selecteaza clasele din pachetul `API` > click dreapta > **Styles and Formatting >
   Formats > Fill** > o culoare (ex. albastru deschis). La fel, alta culoare pentru logica si pentru UI.
5. Daca diagrama e prea mare: clasele `Direction`, `CastlingSide`, `Move`, `PiecePlacement`,
   `TiledBackground`, `MenuEntry` se pot lasa deoparte; ele raman in model.

## Diagrama Use Case

1. **Diagram > New > Use Case Diagram**, nume: `Chess Game - Use Case Diagram`.
2. Din bara de unelte se pune un **System** cu numele `Chess Game`.
3. Din pachetul `Chess Game (use cases)` se trag cazurile de utilizare in interiorul lui si actorul
   `Player` in afara lui. Asocierile, `<<include>>` si `<<extend>>` apar singure.

## Proiectul vechi (`ChessClassDiagram.vpp`)

Daca se preda tot el, inainte de predare:

- se sterg `Sequence_Diagram` si `Diagrama_stare`: sunt despre un bancomat (alt proiect);
- se sterge `ChessClassDiagram` (e goala); diagrama buna e `ChessClassDiagramm`, dar are numele
  vechi din cod (`ReplacePiece`, `SwitchPlayer`, `SetMoved`...) si ii lipsesc clasele noi din UI.
  Proiectul nou, din XMI, nu are aceste probleme.
