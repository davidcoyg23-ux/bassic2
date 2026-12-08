# Bassics – disco / funk bass guitar VST3

Fizički modelovana bas gitara (Karplus-Strong žica + sub sinus + slap klik), 6 glasova, 9 presetova,
tastatura unutar plugina. Narandžasta tema.

## Kako dobiti .vst3 (Windows, FL Studio)
1. Napravi besplatan nalog na github.com i novi repozitorijum (npr. "Bassics").
2. Uploaduj sav sadržaj ovog foldera (uključujući skriveni folder `.github`).
3. Otvori tab **Actions** -> workflow "Build Bassics" se pokrene sam (traje ~5-8 min).
4. Kad bude zelen, klikni na run -> dole u **Artifacts** skini `Bassics-VST3-Windows`.
5. Raspakuj i kopiraj folder `Bassics.vst3` u `C:\Program Files\Common Files\VST3\`.
6. FL Studio: Options -> Manage plugins -> Find installed plugins. Bassics se pojavljuje u Add -> Instruments.
   (Ako ga ne nađe, uključi "Verify plugins" i pokreni skeniranje ponovo.)

Uz VST3 dobiješ i `Bassics.exe` (standalone) za brzi test bez FL-a.
