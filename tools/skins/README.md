# Imaginile pieselor

Imaginile din `ChessUI/assets/pieces/` se fac din `source_sheet.webp` (6 coloane: rege, dama, tura,
nebun, cal, pion; randul de sus albul, cel de jos negrul) in trei pasi, cu Python 3 si Pillow:

```bash
python -I slice_sheet.py source_sheet.webp build/full
```

```bash
python -I draw_knight.py build/full
```

```bash
python -I prepare_assets.py build/full ../../ChessUI/assets/pieces
```

1. `slice_sheet.py` taie foaia in 12 imagini cu fundal transparent.
2. `draw_knight.py` deseneaza calul (cel din foaie era din profil, cu proportii ciudate) si il scrie
   peste calul taiat din foaie.
3. `prepare_assets.py` inlocuieste haloul neregulat din foaie cu un contur curat, de aceeasi grosime,
   si micsoreaza toate piesele la aceeasi scara (de 2 ori marimea de pe tabla), cu Lanczos.

Daca o imagine lipseste, jocul deseneaza piesa cu simbolul de sah din font.
