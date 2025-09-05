# Arduino Mini Game Engine su LCD con scheduler cooperativo

## Descrizione:
Questo progetto implementa un piccolo game engine per Arduino con display LCD 16x2.
È un esempio di gestione di grafica, input e logica di gioco tramite un mini-scheduler cooperativo, utile per dimostrare competenze in embedded C++, gestione di microcontrollori e programmazione a basso livello.

## Caratteristiche principali:

- Gestione di sprite personalizzati su LCD.

- Logica di gioco con player, ostacoli e punteggio.

- Mini-scheduler cooperativo per task di input e aggiornamento gioco.

- Codice strutturato con classi modulari (GraphicEntity, ScreenManager, GameManager) per chiarezza e manutenzione.

- Sistema di input tramite pulsante digitale.

- Funzionamento completamente non-bloccante, adatto per microcontrollori con risorse limitate.

- Struttura del progetto:

- GraphicEntity: rappresenta gli elementi grafici (sprite o caratteri).

- ScreenManager: gestisce il buffer video e l’aggiornamento del display.

- GameManager: gestisce la logica di gioco, collisioni e punteggio.

- Mini-scheduler cooperativo che esegue i task a intervalli prefissati.

## Scopo del progetto:
Questo progetto non è pensato per la distribuzione commerciale, ma come dimostrazione pratica delle capacità di programmazione embedded, C++ su Arduino e progettazione di piccoli motori di gioco.
