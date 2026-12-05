# Imaginile pieselor

Imaginile din `ChessUI/assets/pieces/` (tema Minecraft) se fac din `source_sheet.webp`: 6 coloane
(pion, tura, cal, nebun, dama, rege), randul de sus albul, cel de jos negrul, pe fundal deschis.
Doi pasi, cu Python 3 si Pillow:

```bash
python -I slice_sheet.py source_sheet.webp build/full
```

```bash
python -I prepare_assets.py build/full ../../ChessUI/assets/pieces
```

1. `slice_sheet.py` taie foaia in 12 imagini cu fundal transparent. Scoate si fundalul care se vede
   prin golurile inchise ale pieselor negre (intre brate si corp, intre picioare) si pixelii gri
   dintre contur si fundal, ca sa nu apara un inel deschis pe patratele inchise.
2. `prepare_assets.py` micsoreaza toate piesele la aceeasi scara (de 2 ori marimea de pe tabla),
   cu Lanczos, si netezeste marginea.

Pentru o foaie cu alta ordine a coloanelor sau cu fundal negru: `slice_sheet.py --order ...` si
`--background dark`; pentru figuri fara contur curat: `prepare_assets.py --replace-outline`.

Daca o imagine lipseste, jocul deseneaza piesa cu simbolul de sah din font.
