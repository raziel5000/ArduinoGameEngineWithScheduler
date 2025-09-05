#include <avr/wdt.h>
// Importa la libreria per la gestione di basso livello dello schermo LCD.
#include <LiquidCrystal.h>

// ============================================================================
// DICHIARAZIONE COSTANTI E VARIABILI GLOBALI
// ============================================================================

// Dimensioni dello schermo
const int SCREEN_WIDTH = 16;
const int SCREEN_HEIGHT = 2;

// Indici sprite
const int PLAYER_INDEX = 0;
const int ROCK1_INDEX = 1;
const int ROCK2_INDEX = 2;
const int GRAVE_INDEX = 3;

// Variabili temporali
unsigned long currentTime = 0;
const unsigned int millisInputCheck = 5;
unsigned long inputCheckCounter = 0;
unsigned long gameClockCounter = 0;
const unsigned int millisGameClock = 500;
int gameClockShifter = 0;

// Stato di gioco e input
bool isGameOver = false;
int buttonPressed = LOW;
const int buttonPin = 13;

// ============================================================================
// STRUTTURE BASE
// ============================================================================

// Task scheduler
struct schedulerTask
{
  unsigned long interval;
  unsigned long lastRun;
  void (*callback)();
  String taskID;
};

// Struttura per gestire i vettori 2D.
struct Vector2D 
{
  int x;
  int y;
};

// ============================================================================
// SPRITES (caratteri custom usati come grafica per gli elementi di gioco)
// ============================================================================

byte playerSprite[8] = {
  B00110,
  B00101,
  B00111,
  B01110,
  B11110,
  B01110,
  B01010,
  B01010
};

byte rock1Sprite[8] = {
  B00000,
  B00000,
  B00100,
  B00110,
  B01110,
  B01110,
  B01111,
  B11111
};

byte rock2Sprite[8] = {
  B00100,
  B00101,
  B00101,
  B10110,
  B10100,
  B01100,
  B00100,
  B00100
};

byte graveSprite[8] = {
  B00000,
  B01110,
  B11011,
  B10001,
  B11011,
  B11011,
  B11111,
  B11111
};

// ============================================================================
// CLASSE GraphicEntity
// Gestisce un elemento grafico (sprite o carattere).
// ============================================================================
class GraphicEntity
{
public:
  String string;
  Vector2D position;
  bool visible;
  bool isGlyph;
  int index = 9;
  bool isJumping = false;
  bool isHit = false;
  bool isPlayer = false;

  // Costruttore per un glifo personalizzato (sprite).
  GraphicEntity(int index)
  {
    this->position.x = 0;
    this->position.y = 0;
    this->visible = true;
    this->isGlyph = true;
    this->index = index;
  }

  // Costruttore per uno sprite rappresentato da un carattere.
  GraphicEntity(String parString)
  {
    this->string = parString;
    this->position.x = 0;
    this->position.y = 0;
    this->visible = true;
    this->isGlyph = false;
  }
};

// ============================================================================
// CLASSE ScreenManager
// Gestore dell'aggiornamento dei caratteri/glyphs sullo schermo, agisce come
// intermediario tra funzioni LCD e gioco.
// ============================================================================
class ScreenManager
{
private:
  int width;
  int height;
  LiquidCrystal* lcd;

public:
  GraphicEntity* bufferMatrix[SCREEN_HEIGHT][SCREEN_WIDTH];
  GraphicEntity defaultEntity;

  ScreenManager() : defaultEntity(" ") 
  {
    lcd = new LiquidCrystal(12, 11, 5, 4, 3, 2);
    width = SCREEN_WIDTH;
    height = SCREEN_HEIGHT;

    for (int h = 0; h < SCREEN_HEIGHT; h++)
    {
      for (int w = 0; w < SCREEN_WIDTH; w++)
      {
        bufferMatrix[h][w] = &defaultEntity;
      }
    }
  }

  // Inizializza lo schermo LCD tramite libreria.
  void begin()
  {
    lcd->begin(SCREEN_WIDTH, SCREEN_HEIGHT);
    lcd->noCursor();
  }

  // Scrive il contenuto del video buffer su ogni cella LCD.
  void refreshScreen()
  {
    for (int h = 0; h < SCREEN_HEIGHT; h++)
    {
      for (int w = 0; w < SCREEN_WIDTH; w++)
      {
        lcd->setCursor(w, h);
        if (bufferMatrix[h][w]->isGlyph) 
        {
          lcd->write(byte(bufferMatrix[h][w]->index));
        } 
        else 
        {
          lcd->print(bufferMatrix[h][w]->string);
        }
      }
    }
  }

  // Carica un carattere personalizzato nella memoria dei caratteri LCD.
  void loadSpriteIntoBufferAtIndex(byte (*sprite)[8], int index)
  {
    lcd->createChar(index, *sprite);
  }

  // Pulisce lo schermo riempiendolo col carattere di fallback.
  void cleanScreen()
  {
    for (int h = 0; h < SCREEN_HEIGHT; h++)
    {
      for (int w = 0; w < SCREEN_WIDTH; w++)
      {
        bufferMatrix[h][w] = &defaultEntity;
      }
    }
  }

  // Stampa il punteggio in alto a destra.
  void printScore(int parScore)
  {
    lcd->setCursor(SCREEN_WIDTH - 3, 0);
    lcd->print(parScore);
  }

  // Stampa una stringa di testo in una posizione specifica.
  void printTextAtPosition(int col, int row, String text)
  {
    lcd->setCursor(col, row);
    lcd->print(text);
  }
};

// ============================================================================
// CLASSE GameManager
// Gestisce il gameplay: player, stage, collisioni e punteggio.
// ============================================================================
class GameManager
{
public:
  GraphicEntity* stage[SCREEN_HEIGHT][SCREEN_WIDTH];
  GraphicEntity* playerStage[SCREEN_HEIGHT][SCREEN_WIDTH];

  GraphicEntity player;
  GraphicEntity grave;
  GraphicEntity rock1;
  GraphicEntity rock2;
  GraphicEntity empty;

  int score = 0;
  bool gameOverSingleFlag = true;

  GameManager() : player(PLAYER_INDEX), grave(GRAVE_INDEX), rock1(ROCK1_INDEX), rock2(ROCK2_INDEX), empty(" ") 
  {
    player.position.x = 2;
    player.position.y = 1;
  }

  void startupStage()
  {
    for (int h = 0; h < SCREEN_HEIGHT; h++)
    {
      for (int w = 0; w < SCREEN_WIDTH; w++)
      {
        stage[h][w] = &empty;
        playerStage[h][w] = &empty;
      }
    }
    playerStage[player.position.y][player.position.x] = &player;
  }

  void loadSpritesIntoVideoBuffer(ScreenManager* scr)
  {
    scr->loadSpriteIntoBufferAtIndex(&playerSprite, PLAYER_INDEX);
    scr->loadSpriteIntoBufferAtIndex(&rock1Sprite, ROCK1_INDEX);
    scr->loadSpriteIntoBufferAtIndex(&rock2Sprite, ROCK2_INDEX);
    scr->loadSpriteIntoBufferAtIndex(&graveSprite, GRAVE_INDEX);
  }

  void loadStageIntoVideoBuffer(ScreenManager* scr)
  {
    for (int h = 0; h < SCREEN_HEIGHT; h++)
    {
      for (int w = 0; w < SCREEN_WIDTH; w++)
      {
        scr->bufferMatrix[h][w] = stage[h][w];
        if (playerStage[h][w] != &empty)
        {
          scr->bufferMatrix[h][w] = playerStage[h][w];
        }
      }
    }
  }

  void generateEntityAndScrollStage()
  {
    for (int h = 0; h < SCREEN_HEIGHT; h++)
    {
      for (int w = 0; w < SCREEN_WIDTH - 1; w++)
      {
        stage[h][w] = stage[h][w + 1];
      }
    }

    if (stage[SCREEN_HEIGHT - 1][SCREEN_WIDTH - 2]->index != ROCK1_INDEX &&
        stage[SCREEN_HEIGHT - 1][SCREEN_WIDTH - 2]->index != ROCK2_INDEX)
    {
      int randRockIndex = random(1, 5);
      GraphicEntity* randRock;
      switch (randRockIndex)
      {
        default:
        case 1:
          randRock = &rock1;
          break;
        case 2:
          randRock = &rock2;
          break;
        case 3:
        case 4:
          randRock = &empty;
          break;
      }
      stage[SCREEN_HEIGHT - 1][SCREEN_WIDTH - 1] = randRock;
    }
    else
    {
      stage[SCREEN_HEIGHT - 1][SCREEN_WIDTH - 1] = &empty;
    }
  }

  void checkInputAndManagePlayerPosition()
  {
    if (!player.isJumping)
    {
      if (buttonPressed == HIGH)
      {
        player.position.y = 0;
        player.isJumping = true;
      }
    }
    else
    {
      player.position.y = 1;
      player.isJumping = false;
      buttonPressed = LOW;
    }
  }

  bool repositionPlayerAndCheckCollision()
  {
    checkInputAndManagePlayerPosition();
    for (int h = 0; h < SCREEN_HEIGHT; h++)
    {
      for (int w = 0; w < SCREEN_WIDTH; w++)
      {
        playerStage[h][w] = &empty;
      }
    }

    if (stage[player.position.y][player.position.x]->index == ROCK1_INDEX ||
        stage[player.position.y][player.position.x]->index == ROCK2_INDEX)
    {
      playerStage[player.position.y][player.position.x] = &grave;
      return true;
    }
    else
    {
      playerStage[player.position.y][player.position.x] = &player;
      return false;
    }
  }

  void refreshScore()
  {
    score += 1;
  }
};

// ============================================================================
// VARIABILI GLOBALI: puntatori ai principali manager
// ============================================================================
ScreenManager* screenManager;
GameManager* gameManager;

// ============================================================================
// TASKS
// ============================================================================

// Task che aggiorna lo stato di gioco e lo schermo a intervalli fissi.
void taskGameClock()
{
  if (!isGameOver)
  {
    screenManager->cleanScreen();
    gameManager->generateEntityAndScrollStage();
    isGameOver = gameManager->repositionPlayerAndCheckCollision();
    gameManager->loadStageIntoVideoBuffer(screenManager);
    screenManager->refreshScreen();
    gameManager->refreshScore();
    screenManager->printScore(gameManager->score);
  }
  else
  {
    if (gameManager->gameOverSingleFlag)
    {
      screenManager->printTextAtPosition(0, 0, "AHIA!");
      gameManager->gameOverSingleFlag = false;
    }
    if(buttonPressed == HIGH)
    {
      wdt_enable(WDTO_250MS); // Imposta il watchdog a 15 ms
      while (1) {}
    }
  }
}

// Task che controlla il bottone di input a un rate più veloce.
void taskInputCheck()
{
  int pressResult = digitalRead(buttonPin);
  if (pressResult == HIGH) buttonPressed = pressResult;  
}

// ============================================================================
// CREAZIONE TASK SCHEDULER
// ============================================================================
schedulerTask tasks[] = 
{
  {5,0, taskInputCheck,"TASK_INPUT"},
  {500,0,taskGameClock,"TASK_GAME"}
};
const int numTasks = sizeof(tasks) / sizeof(schedulerTask);

// ============================================================================
// SETUP INIZIALE DEL GIOCO
// ============================================================================
void setup()
{
  pinMode(buttonPin, INPUT);
  screenManager = new ScreenManager();
  screenManager->cleanScreen();
  gameManager = new GameManager();
  gameManager->startupStage();
  gameManager->loadSpritesIntoVideoBuffer(screenManager);
  screenManager->begin();
  screenManager->cleanScreen();
  gameManager->loadStageIntoVideoBuffer(screenManager);
  screenManager->refreshScreen();
  delay(200);
}

// ============================================================================
// LOOP PRINCIPALE DI ARDUINO
// ============================================================================
void loop()
{
  currentTime = millis();
  for (int i = 0; i < numTasks; i++)
  {
    if (currentTime - tasks[i].lastRun >= tasks[i].interval)
    {
      tasks[i].lastRun = currentTime;
      tasks[i].callback();   // esegue il task

      // velocizza il gioco dopo un'iterazione
      if(tasks[i].taskID == "TASK_GAME" && tasks[i].interval > 0) 
        tasks[i].interval = tasks[i].interval - 1; 
    }
  }
}
