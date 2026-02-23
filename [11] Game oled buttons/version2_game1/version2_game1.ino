#include <U8g2lib.h>
#include <Wire.h>
#include <EEPROM.h>

// OLED settings (SH1106, 128x64, I2C, rotated 180 degrees)
#define OLED_SDA 21
#define OLED_SCL 22
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R2, /* reset=*/ U8X8_PIN_NONE, OLED_SCL, OLED_SDA);

// Button pins
#define LEFT_BUTTON 33
#define CENTER_BUTTON 26
#define RIGHT_BUTTON 12

// Buzzer pin
#define BUZZER_PIN 15

// EEPROM settings
#define EEPROM_SIZE 4
#define HIGH_SCORE_ADDR 0

// Game variables
enum GameState { MENU, PLAYING, GAME_OVER };
GameState gameState = MENU;
int playerPos = 1; // 0 = left, 1 = center, 2 = right
int playerX[3] = {20, 60, 100}; // X positions
int playerY = 8; // Player Y (top, physical bottom)
int score = 0;
int highScore = 0;
bool gameOver = false; // Added missing declaration
struct Obstacle {
  int x, y;
  bool active;
  int type; // 0 = square, 1 = circle
};
Obstacle obstacles[3];
int obstacleSpeed = -2;
int spawnCounter = 0;
int spawnInterval = 40; // Frames between spawns
struct PowerUp {
  int x, y;
  bool active;
};
PowerUp powerUp;
unsigned long powerUpTimer = 0;
bool slowMode = false;
int menuOption = 0; // 0 = Start, 1 = High Score
unsigned long lastButtonTimes[3] = {0, 0, 0}; // For debouncing
const int debounceDelay = 200;

// Player sprite (triangle, 5x5)
const uint8_t playerSprite[] = {
  0b00100,
  0b01110,
  0b11111,
  0b01110,
  0b00100
};

// Setup function
void setup() {
  // Initialize buttons
  pinMode(LEFT_BUTTON, INPUT_PULLUP);
  pinMode(CENTER_BUTTON, INPUT_PULLUP);
  pinMode(RIGHT_BUTTON, INPUT_PULLUP);
  
  // Initialize buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);
  
  // Initialize OLED
  u8g2.begin();
  u8g2.setFont(u8g2_font_ncenB08_tr);
  
  // Initialize EEPROM
  EEPROM.begin(EEPROM_SIZE);
  highScore = EEPROM.read(HIGH_SCORE_ADDR) | (EEPROM.read(HIGH_SCORE_ADDR + 1) << 8);
  
  // Initialize random seed
  randomSeed(analogRead(0));
}

// Sound functions
void playMoveSound() {
  tone(BUZZER_PIN, 1000, 100);
}
void playScoreSound() {
  tone(BUZZER_PIN, 1200, 150);
}
void playPowerUpSound() {
  tone(BUZZER_PIN, 1500, 200);
}
void playLevelUpSound() {
  tone(BUZZER_PIN, 1400, 100);
  delay(120);
  tone(BUZZER_PIN, 1600, 100);
}
void playGameOverSound() {
  tone(BUZZER_PIN, 800, 200);
  delay(250);
  tone(BUZZER_PIN, 600, 200);
  delay(250);
  tone(BUZZER_PIN, 400, 300);
}

// Create new obstacle
void newObstacle() {
  for (int i = 0; i < 3; i++) {
    if (!obstacles[i].active) {
      obstacles[i].x = playerX[random(0, 3)];
      obstacles[i].y = 64;
      obstacles[i].active = true;
      obstacles[i].type = random(0, 2); // Square or circle
      break;
    }
  }
}

// Create new power-up
void newPowerUp() {
  if (!powerUp.active && random(0, 100) < 5) { // 5% chance
    powerUp.x = playerX[random(0, 3)];
    powerUp.y = 64;
    powerUp.active = true;
  }
}

// Reset game
void resetGame() {
  score = 0;
  playerPos = 1;
  obstacleSpeed = -2;
  spawnInterval = 40;
  slowMode = false;
  powerUpTimer = 0;
  gameOver = false;
  for (int i = 0; i < 3; i++) {
    obstacles[i].active = false;
  }
  powerUp.active = false;
  newObstacle();
  gameState = PLAYING;
}

// Main loop
void loop() {
  unsigned long currentTime = millis();
  
  switch (gameState) {
    case MENU:
      // Handle menu navigation
      if (digitalRead(LEFT_BUTTON) == LOW && currentTime - lastButtonTimes[0] > debounceDelay) {
        menuOption = 0;
        lastButtonTimes[0] = currentTime;
        playMoveSound();
      }
      if (digitalRead(RIGHT_BUTTON) == LOW && currentTime - lastButtonTimes[2] > debounceDelay) {
        menuOption = 1;
        lastButtonTimes[2] = currentTime;
        playMoveSound();
      }
      if (digitalRead(CENTER_BUTTON) == LOW && currentTime - lastButtonTimes[1] > debounceDelay) {
        lastButtonTimes[1] = currentTime;
        playMoveSound();
        if (menuOption == 0) {
          resetGame();
        } else {
          gameState = GAME_OVER; // Show high score
        }
      }
      
      // Draw menu
      u8g2.clearBuffer();
      u8g2.drawStr(20, 20, "Dodge Game");
      u8g2.drawStr(menuOption == 0 ? 10 : 20, 30, menuOption == 0 ? "> Start Game" : "Start Game");
      u8g2.drawStr(menuOption == 1 ? 10 : 20, 40, menuOption == 1 ? "> High Score" : "High Score");
      // Simple animation: moving dot
      static int animX = 0;
      animX = (animX + 1) % 128;
      u8g2.drawPixel(animX, 50);
      u8g2.sendBuffer();
      delay(50);
      break;
      
    case PLAYING:
      // Handle player movement
      if (digitalRead(LEFT_BUTTON) == LOW && playerPos != 0 && currentTime - lastButtonTimes[0] > debounceDelay) {
        playerPos = 0;
        lastButtonTimes[0] = currentTime;
        playMoveSound();
      }
      if (digitalRead(CENTER_BUTTON) == LOW && playerPos != 1 && currentTime - lastButtonTimes[1] > debounceDelay) {
        playerPos = 1;
        lastButtonTimes[1] = currentTime;
        playMoveSound();
      }
      if (digitalRead(RIGHT_BUTTON) == LOW && playerPos != 2 && currentTime - lastButtonTimes[2] > debounceDelay) {
        playerPos = 2;
        lastButtonTimes[2] = currentTime;
        playMoveSound();
      }
      
      // Update obstacles
      for (int i = 0; i < 3; i++) {
        if (obstacles[i].active) {
          obstacles[i].y += slowMode ? obstacleSpeed / 2 : obstacleSpeed;
          if (obstacles[i].y <= 0) {
            obstacles[i].active = false;
            score++;
            playScoreSound();
          }
        }
      }
      
      // Update power-up
      if (powerUp.active) {
        powerUp.y += slowMode ? obstacleSpeed / 2 : obstacleSpeed;
        if (powerUp.y <= 0) {
          powerUp.active = false;
        }
        // Check power-up collection
        if (powerUp.y <= playerY + 4 && powerUp.y >= playerY - 4 && powerUp.x == playerX[playerPos]) {
          powerUp.active = false;
          slowMode = true;
          powerUpTimer = millis();
          score += 5;
          playPowerUpSound();
        }
      }
      
      // Check slow mode timer
      if (slowMode && millis() - powerUpTimer > 5000) {
        slowMode = false;
      }
      
      // Spawn new obstacles
      spawnCounter++;
      if (spawnCounter >= spawnInterval) {
        newObstacle();
        newPowerUp();
        spawnCounter = 0;
      }
      
      // Increase difficulty
      if (score % 10 == 0 && score > 0 && spawnCounter == 0) {
        obstacleSpeed--;
        spawnInterval = max(20, spawnInterval - 5);
        playLevelUpSound();
      }
      
      // Check collisions
      for (int i = 0; i < 3; i++) {
        if (obstacles[i].active && obstacles[i].y <= playerY + 4 && obstacles[i].y >= playerY - 4 &&
            obstacles[i].x == playerX[playerPos]) {
          gameOver = true;
          playGameOverSound();
          if (score > highScore) {
            highScore = score;
            EEPROM.write(HIGH_SCORE_ADDR, highScore & 0xFF);
            EEPROM.write(HIGH_SCORE_ADDR + 1, (highScore >> 8) & 0xFF);
            EEPROM.commit();
          }
          gameState = GAME_OVER;
        }
      }
      
      // Draw game
      u8g2.clearBuffer();
      // Draw player
      for (int y = 0; y < 5; y++) {
        for (int x = 0; x < 5; x++) {
          if (playerSprite[y] & (1 << (4 - x))) {
            u8g2.drawPixel(playerX[playerPos] + x, playerY + y);
          }
        }
      }
      // Draw obstacles
      for (int i = 0; i < 3; i++) {
        if (obstacles[i].active) {
          if (obstacles[i].type == 0) {
            u8g2.drawBox(obstacles[i].x, obstacles[i].y, 4, 4);
          } else {
            u8g2.drawDisc(obstacles[i].x + 2, obstacles[i].y + 2, 2);
          }
        }
      }
      // Draw power-up
      if (powerUp.active) {
        u8g2.drawPixel(powerUp.x, powerUp.y);
        u8g2.drawPixel(powerUp.x + 4, powerUp.y);
        u8g2.drawPixel(powerUp.x + 2, powerUp.y - 2);
        u8g2.drawPixel(powerUp.x + 2, powerUp.y + 2);
      }
      // Draw score
      u8g2.setCursor(0, 64);
      u8g2.print("Score: ");
      u8g2.print(score);
      u8g2.sendBuffer();
      delay(50);
      break;
      
    case GAME_OVER:
      // Handle restart
      if (digitalRead(CENTER_BUTTON) == LOW && currentTime - lastButtonTimes[1] > debounceDelay) {
        lastButtonTimes[1] = currentTime;
        playMoveSound();
        gameState = MENU;
      }
      
      // Draw game over
      u8g2.clearBuffer();
      u8g2.drawStr(20, 20, "Game Over!");
      u8g2.drawStr(20, 30, "Score: ");
      u8g2.print(score);
      u8g2.drawStr(20, 40, "High: ");
      u8g2.print(highScore);
      u8g2.drawStr(20, 50, "Press OK to Menu");
      u8g2.sendBuffer();
      delay(50);
      break;
  }
}