#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;



// =====================================================================
//  FOOTER (HUD) - no global variables: every value is a parameter
// =====================================================================
// All footer pictures come from ONE image: Data/hud_black.png
// It is a "sprite sheet": letters, numbers, icons, health ticks and
// weapon boxes are stored side by side in that single image.
// To draw one small piece we tell the sprite which rectangle to show:
//        sprite.setTextureRect(IntRect(x, y, width, height))
//
// The footer is a grid. One cell = one letter = 8 sheet pixels.
// Every sheet pixel is drawn 4x bigger (hudSprite.setScale(4, 4)),
// so one cell = 32 screen pixels.
//        column: 0..31 (left to right)      row: 0..2 (top to bottom)
//
//   row 0:  SCORE      [gun] bullets   TIME 200     P3    [circle] extra HP
//   row 1:  000000     [icon] grenades [W1][W2][W3]  P  |||||||||||||||| health
//   row 2:  STAGE 1-1                                E  |||||||||||||||| enemy
// ---------------------------------------------------------------------

// ---------- drawing ----------

// draws ONE letter / number / '-' from the sheet. x, y = top-left corner on screen
void drawChar(RenderWindow &window, Sprite &hudSprite, char c, int x, int y)
{
	int col;
	int row;
	if (c >= '0' && c <= '9')      { col = c - '0';     row = 3; }
	else if (c == '-')             { col = 11;          row = 3; }
	else if (c >= 'A' && c <= 'O') { col = c - 'A' + 1; row = 4; }
	else if (c >= 'P' && c <= 'Z') { col = c - 'P';     row = 5; }
	else
		return;   // space or unknown character: draw nothing

	hudSprite.setTextureRect(IntRect(col * 8, row * 8, 8, 8));
	hudSprite.setPosition(x, y);
	window.draw(hudSprite);
}

// draws a word (capital letters, numbers and '-' only), one cell per character
void drawText(RenderWindow &window, Sprite &hudSprite, string text, int x, int y)
{
	const int cell = 32;
	for (int i = 0; i < (int)text.size(); i++)
		drawChar(window, hudSprite, text[i], x + i * cell, y);
}

// draws a number with leading zeros, e.g. 7 with 2 digits -> 07
void drawNumber(RenderWindow &window, Sprite &hudSprite, int number, int digits, int x, int y)
{
	int biggest = 1;
	for (int i = 0; i < digits; i++)
		biggest = biggest * 10;
	biggest = biggest - 1;                 // 3 digits -> 999
	if (number > biggest) number = biggest;
	if (number < 0) number = 0;

	string s = to_string(number);
	while ((int)s.size() < digits)
		s = "0" + s;
	drawText(window, hudSprite, s, x, y);
}

// draws a piece of the sheet (an icon). sheetX, sheetY, w, h = rectangle inside the sheet
void drawIcon(RenderWindow &window, Sprite &hudSprite, int sheetX, int sheetY, int w, int h, int x, int y)
{
	hudSprite.setTextureRect(IntRect(sheetX, sheetY, w, h));
	hudSprite.setPosition(x, y);
	window.draw(hudSprite);
}

// y position (on screen) of a footer row. top = where the footer starts
int rowY(int top, int row)
{
	const int pad = 16;     // empty space above the first row
	const int cell = 32;
	return top + pad + row * cell;
}

void drawHudBackground(RenderWindow &window, int width, int top, int hudHeight)
{
	RectangleShape bar(Vector2f(width, hudHeight));
	bar.setPosition(0, top);
	bar.setFillColor(Color::Black);
	window.draw(bar);
}

// SCORE, the score under it (lined up on the right, at least 2 digits like "00"), and STAGE
void drawScoreAndStage(RenderWindow &window, Sprite &hudSprite, int top, int score, int level, int stageNo)
{
	const int cell = 32;
	drawText(window, hudSprite, "SCORE", 1 * cell, rowY(top, 0));

	string s = to_string(score);
	if (s.size() < 2)
		s = "0" + s;
	if (s.size() > 6)
		s = "999999";
	drawText(window, hudSprite, s, 7 * cell - (int)s.size() * cell, rowY(top, 1));

	drawText(window, hudSprite, "STAGE " + to_string(level) + "-" + to_string(stageNo), 1 * cell, rowY(top, 2));
}

// gun icon + magnum bullets (row 0), second icon + grenades (row 1)
void drawAmmo(RenderWindow &window, Sprite &hudSprite, int top, int magnumAmmo, int grenades)
{
	const int cell = 32;
	drawIcon(window, hudSprite, 24, 16, 8, 8, 8 * cell, rowY(top, 0));
	drawNumber(window, hudSprite, magnumAmmo, 2, 9 * cell, rowY(top, 0));

	drawIcon(window, hudSprite, 32, 16, 8, 8, 8 * cell, rowY(top, 1));
	drawNumber(window, hudSprite, grenades, 2, 9 * cell, rowY(top, 1));
}

// TIME (row 0, middle). When the game is over it shows GAME OVER instead
void drawTime(RenderWindow &window, Sprite &hudSprite, int top, int timeLeft, bool gameOver)
{
	const int cell = 32;
	if (gameOver)
	{
		drawText(window, hudSprite, "GAME OVER", 12 * cell, rowY(top, 0));
		return;
	}
	drawText(window, hudSprite, "TIME", 12 * cell, rowY(top, 0));
	drawNumber(window, hudSprite, timeLeft, 3, 17 * cell, rowY(top, 0));
}

// the three weapon boxes. The selected one is orange.
// 0 = Laser Whip, 1 = .44 Magnum, 2 = Grenades
void drawWeaponBoxes(RenderWindow &window, Sprite &hudSprite, int top, int currentWeapon)
{
	const int cell = 32;
	for (int i = 0; i < 3; i++)
	{
		int sheetX = i * 16;           // plain box
		if (i == currentWeapon)
			sheetX = sheetX + 48;      // orange (selected) box is 48 pixels further right
		drawIcon(window, hudSprite, sheetX, 113, 15, 15, (12 + i * 2) * cell, rowY(top, 1));
	}
}

// lives "P3" and the round icon with the extra HP number (both on row 0, right side)
void drawLivesAndExtraHealth(RenderWindow &window, Sprite &hudSprite, int top, int lives, int extraHealth)
{
	const int cell = 32;
	drawText(window, hudSprite, "P" + to_string(lives), 21 * cell, rowY(top, 0));
	drawIcon(window, hudSprite, 40, 16, 8, 8, 25 * cell, rowY(top, 0));
	drawText(window, hudSprite, to_string(extraHealth), 26 * cell, rowY(top, 0));
}

// a bar with 20 ticks. label = 'P' (player, row 1) or 'E' (enemy, row 2).
// The label is always drawn. The ticks are only drawn when maxValue > 0
// (so the E bar stays hidden until you give it a real enemy health)
void drawBar(RenderWindow &window, Sprite &hudSprite, char label, int top, int row, int value, int maxValue)
{
	const int cell = 32;
	drawChar(window, hudSprite, label, 19 * cell, rowY(top, row));
	if (maxValue <= 0)
		return;

	const int ticks = 20;
	int filled = (value * ticks + maxValue - 1) / maxValue;   // round up: 1 HP still shows 1 tick
	if (filled > ticks) filled = ticks;
	if (filled < 0) filled = 0;

	for (int i = 0; i < ticks; i++)
	{
		int sheetX = 76;                                      // empty tick
		if (i < filled)
			sheetX = 64;                                      // orange tick
		// a tick is 3x7 sheet pixels, one tick every 4 sheet pixels (x4 on screen)
		drawIcon(window, hudSprite, sheetX, 17, 3, 7, 20 * cell + i * 16, rowY(top, row) + 4);
	}
}

// one pickup status: a letter and a bar that gets shorter while the timer runs out
void drawPickupBar(RenderWindow &window, Sprite &hudSprite, char letter, float timeLeft, float maxTime, Color color, int x, int y)
{
	const int cell = 32;
	if (timeLeft <= 0)
		return;                                           // pickup not active: draw nothing
	drawChar(window, hudSprite, letter, x, y);

	RectangleShape bar(Vector2f(2 * cell * timeLeft / maxTime, cell / 2));
	bar.setPosition(x + cell, y + cell / 4);
	bar.setFillColor(color);
	window.draw(bar);
}

// active pickups, drawn in a small strip just ABOVE the footer (bottom right of the level):
// T = Time Dilation (7s), H = Health Regeneration shield (4s),
// A = Ammo Drop damage boost (5s), D = Double Jump (no timer)
void drawPickups(RenderWindow &window, Sprite &hudSprite, int top, float slowTimeLeft, float shieldTimeLeft,
				 float boostTimeLeft, bool hasDoubleJump)
{
	const int cell = 32;
	int y = top - cell;
	drawPickupBar(window, hudSprite, 'T', slowTimeLeft, 7, Color(0, 180, 255), 19 * cell, y);
	drawPickupBar(window, hudSprite, 'H', shieldTimeLeft, 4, Color(255, 80, 80), 22 * cell, y);
	drawPickupBar(window, hudSprite, 'A', boostTimeLeft, 5, Color(255, 160, 0), 25 * cell, y);
	if (hasDoubleJump)
		drawPickupBar(window, hudSprite, 'D', 1, 1, Color(80, 220, 80), 28 * cell, y);
}

// ---------- health ----------

// health over maxHealth is saved as extra HP (it is shown by the round icon)
void gainHealth(int &health, int &extraHealth, int amount, int maxHealth)
{
	health = health + amount;
	if (health > maxHealth)
	{
		extraHealth = extraHealth + (health - maxHealth);
		health = maxHealth;
	}
}

// call this whenever the player gets hit. Extra HP is used up first.
void loseHealth(int &health, int &extraHealth, int amount, float shieldTimeLeft)
{
	if (shieldTimeLeft > 0)
		amount = amount / 4;               // shield is on: only 25% damage

	if (extraHealth >= amount)
	{
		extraHealth = extraHealth - amount;
		return;
	}
	amount = amount - extraHealth;
	extraHealth = 0;

	health = health - amount;
	if (health < 0)
		health = 0;
}

// ---------- pickups: call these when the player touches a pickup ----------

void collectHealthRegen(int &health, int &extraHealth, int maxHealth, float &shieldTimeLeft)
{
	gainHealth(health, extraHealth, 100, maxHealth);
	shieldTimeLeft = 4;
}

void collectTimeDilation(float &slowTimeLeft)
{
	// enemies, projectiles and bullets should move at half speed while slowTimeLeft > 0
	slowTimeLeft = 7;
}

void collectAmmoDrop(int &magnumAmmo)
{
	magnumAmmo++;
}

void collectDamageBoost(float &boostTimeLeft)
{
	boostTimeLeft = 5;     // the rules don't say how long, change it if you like
}

void collectDoubleJump(bool &hasDoubleJump)
{
	hasDoubleJump = true;
}

// runs every frame: pickup timers count down to 0
void updatePickupTimers(float deltaTime, float &slowTimeLeft, float &shieldTimeLeft, float &boostTimeLeft)
{
	slowTimeLeft = slowTimeLeft - deltaTime;
	shieldTimeLeft = shieldTimeLeft - deltaTime;
	boostTimeLeft = boostTimeLeft - deltaTime;
	if (slowTimeLeft < 0) slowTimeLeft = 0;
	if (shieldTimeLeft < 0) shieldTimeLeft = 0;
	if (boostTimeLeft < 0) boostTimeLeft = 0;
}

// ---------- time and lives ----------

int getTimeLeft(Clock &levelTimer, int timeLimit)
{
	int timeLeft = timeLimit - (int)levelTimer.getElapsedTime().asSeconds();
	if (timeLeft < 0)
		timeLeft = 0;
	return timeLeft;
}

// A life is lost when health or time reaches 0.
// The new life starts with full health and a fresh timer.
void checkPlayerDeath(int &health, int maxHealth, int &lives, bool &gameOver, Clock &levelTimer, int timeLimit)
{
	if (gameOver)
		return;
	if (health <= 0 || getTimeLeft(levelTimer, timeLimit) <= 0)
	{
		lives--;
		if (lives <= 0)
		{
			lives = 0;
			gameOver = true;
		}
		else
		{
			health = maxHealth;
			levelTimer.restart();
		}
	}
}

// press 1, 2 or 3 to choose the weapon
void handleWeaponKeys(int &currentWeapon)
{
	if (Keyboard::isKeyPressed(Keyboard::Num1)) currentWeapon = 0;
	if (Keyboard::isKeyPressed(Keyboard::Num2)) currentWeapon = 1;
	if (Keyboard::isKeyPressed(Keyboard::Num3)) currentWeapon = 2;
}

// ---------------------------------------------------------------------
// TEST KEYS - only to try the footer while there are no pickups/enemies yet.
// Delete this function (and its call in main) when the real ones exist.
//   H = take damage     K = heal (extra goes to the round icon)
//   T = time dilation   Y = health shield    U = damage boost    I / O = double jump on / off
//   B = use a bullet    G = use a grenade
// Keys repeat 6 times a second while held.
// ---------------------------------------------------------------------
void footerTestKeys(Clock &testClock, int &health, int &extraHealth, int maxHealth, float &shieldTimeLeft,
					float &slowTimeLeft, float &boostTimeLeft, bool &hasDoubleJump, int &magnumAmmo, int &grenades)
{
	if (testClock.getElapsedTime().asSeconds() < 0.15f)
		return;
	testClock.restart();

	if (Keyboard::isKeyPressed(Keyboard::H)) loseHealth(health, extraHealth, 5, shieldTimeLeft);
	if (Keyboard::isKeyPressed(Keyboard::K)) gainHealth(health, extraHealth, 5, maxHealth);
	if (Keyboard::isKeyPressed(Keyboard::T)) collectTimeDilation(slowTimeLeft);
	if (Keyboard::isKeyPressed(Keyboard::Y)) shieldTimeLeft = 4;
	if (Keyboard::isKeyPressed(Keyboard::U)) collectDamageBoost(boostTimeLeft);
	if (Keyboard::isKeyPressed(Keyboard::I)) collectDoubleJump(hasDoubleJump);
	if (Keyboard::isKeyPressed(Keyboard::O)) hasDoubleJump = false;
	if (Keyboard::isKeyPressed(Keyboard::B) && magnumAmmo > 0) magnumAmmo--;
	if (Keyboard::isKeyPressed(Keyboard::G) && grenades > 0) grenades--;
}


// LEVEL
void initLevel1S1(char **lvl, const int height, const int width)
{
	
	
}
// Setting BackGround and Boxex of level 1
//==============================================================================================
void setLevel1Scr0(char **lvl, const int height, const int width){
	for (int j = 0; j <= 12; j++)
		lvl[10][j] = '#'; 
    for (int j = 12; j < width; j++)
		lvl[9][j] = '#';
	
}
void setLevel1Scr1(char **lvl, const int height, const int width){
	for (int j = 0; j <= 4; j++)
		lvl[9][j] = '#'; 

	for (int j = 7; j <= 10; j++)
		lvl[11][j] = '#';
	for (int j = 11; j < width; j++)
		lvl[10][j] = '#';
}
void setLevel1Scr2(char **lvl, const int height, const int width){
    for (int j = 0; j <= 2; j++)
	   	lvl[10][j] = '#';
    for (int j = 4; j < width; j++)
	    lvl[9][j] = '#';

}
void setLevel1Scr3(char **lvl, const int height, const int width){
	lvl[9][0] = '#';
	lvl[9][1] = '#';
	for(int j = 4; j <= 8; j++)
		lvl[10][j] = '#';
	for(int j = 7; j <= 10; j++)
		lvl[9][j] = '#';
	for(int j = 14; j < width; j++)
		lvl[11][j] = '#';	
}
void setLevel1Scr4(char **lvl, const int height, const int width){
	for(int j = 0; j < 3; j++)
		lvl[11][j] = '#';
	for(int j = 3; j <= 7; j++)
		lvl[9][j] = '#';
	lvl[10][8] = '#';	
	lvl[9][9] = '#';

	for(int j = 11; j <= 13; j++)
		lvl[10][j] = '#';
}
void setLevel1Scr5(char **lvl, const int height, const int width){
	for (int j = 0; j < 6; j++)
		lvl[6][j] = '#'; 

	for (int j = 7; j < 12; j++)
		lvl[12][j] = '#';
	for (int j = 13; j < 18; j++)
		lvl[10][j] = '#';
    
    for(int i = 10; i < 12 ; i++)
	    lvl[i][10] = 'L';
}
//==============================================================================================


void initialCrawler(float crawlerTime[], bool crawlerActive[], int CCount){
	for(int i = 0; i < CCount; i++)
		crawlerActive[i] = false;
	for(int i = 0; i < CCount; i++)
	   crawlerTime[i] = 1 + rand() % 5;

}

void updateCrawler(float crawlerX[], float crawlerY[], float crawlerBaseY[], float crawlerVX[], float crawlerVY[],
                    float crawlerTime[], bool crawlerActive[], const int CCount, const float levelTime, const int screen_x){
	
	
	for(int i = 0; i < CCount; i++){
		if(!crawlerActive[i]){
			if(levelTime >= crawlerTime[i]){
				crawlerActive[i] = true;
				bool fromRight = (rand() % 2 == 0);
				crawlerX[i] = fromRight ? screen_x : -80;
				crawlerVX[i] = fromRight ? -3 : 3;
				crawlerBaseY[i] = 150 + rand() % 300;
				crawlerY[i] = crawlerBaseY[i];
				crawlerVY[i] = 3;
			}
			continue;
		}
		crawlerX[i] += crawlerVX[i];
        crawlerY[i] += crawlerVY[i];

		if(crawlerY[i] > crawlerBaseY[i] + 40 || crawlerY[i] < crawlerBaseY[i] - 40)
		   crawlerVY[i] = -crawlerVY[i];
		if(crawlerX[i] < -100 || crawlerX[i] > screen_x + 100){
			crawlerActive[i] = false;
			crawlerTime[i] = levelTime + 2 +rand()% 5;
		} 
	}
}

int movingTowards(float &player_x, const int screen_x, const int PlayerWidth){
	
	if(screen_x - (player_x + PlayerWidth) < 0 ) return 1;        // means move to right side screen
	else if(player_x  < 0) return -1;  // means move to left screen
	else return 0;                    // means stay in current screen

}
void clearLevel(char **lvl, const int height, const int width){
    for (int i = 0; i < height; i++)
        for (int j = 0; j < width; j++)
            lvl[i][j] = ' ';
}
void display_level(RenderWindow &window, char **lvl, Sprite &bgSprite, Sprite &blockSprite,
				   const int height, const int width, const int cell_size){
	window.draw(bgSprite);
	for (int i = 0; i < height; i++){
		for (int j = 0; j < width; j++){
			switch(lvl[i][j]){
				case '#':
				    blockSprite.setPosition(j * cell_size, i * cell_size);
				    window.draw(blockSprite);
				    break;
				
			}
		}
	}
}

void loadScreen(int currentScreen, char **lvl, const int height, const int width){
    clearLevel(lvl, height, width);   // reset everything to ' '
    switch(currentScreen){
        case 0: setLevel1Scr0(lvl, height, width); break;
        case 1: setLevel1Scr1(lvl, height, width); break;
        case 2: setLevel1Scr2(lvl, height, width); break;
        case 3: setLevel1Scr3(lvl, height, width); break;
        case 4: setLevel1Scr4(lvl, height, width); break;
        case 5: setLevel1Scr5(lvl, height, width); break;
    }
}

	
          
bool isSolid(char **lvl, int row, int col, const int height, const int width){
	if (row < 0 || row >= height || col < 0 || col >= width || lvl[row][col] == ' ')
		return false;
	    return lvl[row][col] == '#';
	}

//input
void handleEvents(RenderWindow &window, bool &jumpPressed, bool &attackPressed, bool &crouchPressed)
{
	Event ev;
	while (window.pollEvent(ev))
	{
		if (ev.type == Event::Closed)
			window.close();

		if (ev.type == Event::KeyPressed)
		{
			if (ev.key.code == Keyboard::Escape)
				window.close();
			if (ev.key.code == Keyboard::A) 
				jumpPressed = true;
			if (ev.key.code == Keyboard::S)
			  attackPressed = true;
			if (ev.key.code == Keyboard::Down)
			  crouchPressed = true;  	
		}
	}
}

void handleMovement(float &player_x, const float speed, const float deltaTime, bool &moving, bool &facingRight,
					const int PlayerWidth){
	moving = false;

	if (Keyboard::isKeyPressed(Keyboard::Left)){
		player_x -= speed * deltaTime;
		moving = true;
		facingRight = false;
	}
	else if (Keyboard::isKeyPressed(Keyboard::Right) ){
		player_x += speed * deltaTime;
		moving = true;
		facingRight = true;
	}
}

void tryJump(bool jumpPressed, bool &onGround, float &velocityY, const float jumpSpeed){
	if (jumpPressed && onGround){
		velocityY = jumpSpeed; 
		onGround = false;
	}
}
void tryCrouch(bool &crouchPressed, bool &onGround, bool &crouching){
	if (crouchPressed && onGround)
		 crouching = true;
	else
	   crouching = false;
}

void player_gravity(char **lvl, float &velocityY, bool &onGround, const float gravity,const float terminal_Velocity, const float player_x, float &player_y,
					const int cell_size, const int Pheight, const int Pwidth, const int height, const int width, const int screen_y){

	float newY = player_y + velocityY;

	if (velocityY >= 0){
		int feetRow = (int)(newY + Pheight) / cell_size;
		int leftCol = (int)(player_x) / cell_size;
		int midCol = (int)(player_x + Pwidth / 2) / cell_size;
		int rightCol = (int)(player_x + Pwidth - 1) / cell_size;

		if (isSolid(lvl, feetRow, leftCol, height, width) || isSolid(lvl, feetRow, midCol, height, width) || isSolid(lvl, feetRow, rightCol, height, width)){
			player_y = feetRow * cell_size - Pheight;
			velocityY = 0;
			onGround = true;
			return;
		}
	}
	// in the air
	player_y = newY;
	onGround = false;
	velocityY += gravity;
	if (velocityY > terminal_Velocity)
		velocityY = terminal_Velocity;

	if(newY > screen_y) player_y = 0;

}
void startAttack(bool attackPressed, bool &attacking, int &attackFrame, Clock &attackClock, int currentWeapon){
	
	if(attackPressed && !attacking && currentWeapon == 0){
		attacking = true;
		attackFrame = 0;
		attackClock.restart();
	}
}
void updateAttack(bool &attacking, int &attackFrame, Clock &attackClock , const float whipFrameDuration, const int whipFrames){
	if(!attacking)
	   return;
	
	   if(attackClock.getElapsedTime().asSeconds() >= whipFrameDuration){
		attackFrame++;
		attackClock.restart();
		  if(attackFrame >= whipFrames){
			attacking = false;
			attackFrame = 0;
		  }
	   }

}
// ANIMATION
void updateAnimation(Sprite &sprite, Texture &standTex, Texture crouchTex[],Texture runTex[], Texture whipTex[], int &frame,
					 Clock &animationClock, const float frameDuration,
					 bool moving, bool facingRight, bool attacking, int attackFrame, bool &crouching, float player_x, float player_y, int playerWidth){
    if(attacking)
	   sprite.setTexture(whipTex[attackFrame], true);
	else if (crouching)
          sprite.setTexture(crouchTex[frame]);
	else if (moving){
		if (animationClock.getElapsedTime().asSeconds() >= frameDuration){
			frame = (frame + 1) % 4;
			animationClock.restart();
		}
		sprite.setTexture(runTex[frame], true);
	}
	else{
		frame = 0;
		sprite.setTexture(standTex, true);
	}
	float w = sprite.getTexture()->getSize().x;
	if (facingRight){
		sprite.setScale(3.f, 3.f);
		sprite.setOrigin(0.f, 0.f);
	}
	else{
		sprite.setScale(-3.f, 3.f);
		sprite.setOrigin(w, 0.f);
	}
}

int main()
{
	// screen size (local to main, no global variables)
	const int screen_x = 1024;
	const int screen_y = 768;
	const int hudHeight = 128;
	RenderWindow window(VideoMode(screen_x, screen_y + hudHeight), "VICE: Project Doom", Style::Resize);

	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);

	//level specifics
	const int cell_size = 64;
	const int height = 12;
	const int width = 16;

	//background and block
   const int numScreens = 5;
   Texture bgTex[numScreens];
   Texture blockTex;
   Sprite bgSprite, blockSprite;

   for (int i = 0; i < numScreens; i++) {
        string path = "Data/bgL0Scr" + to_string(i) + ".png";
        bgTex[i].loadFromFile(path);
    }
    bgSprite.setTexture(bgTex[0]);   // start on screen 0
    bgSprite.setScale((float)screen_x / bgTex[0].getSize().x, (float)screen_y / bgTex[0].getSize().y);
	blockTex.loadFromFile("Data/block1.png");
	blockSprite.setTexture(blockTex);

	//music
	Music lvlMusic;
	//lvlMusic.openFromFile("Data/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.setLoop(true);
	lvlMusic.play();

	// footer picture (sprite sheet) - each piece is shown 4x bigger
	Texture hudTex;
	hudTex.loadFromFile("Data/hud_black.png");
	Sprite hudSprite;
	hudSprite.setTexture(hudTex);
	hudSprite.setScale(4, 4);

	int score = 0;
	const int maxHealth = 100;
	int health = maxHealth;
	int extraHealth = 0;         // health over maxHealth is saved here (round icon)
	int lives = 3;
	bool gameOver = false;
	int level = 1;               // set it to 2 when level 2 starts -> "STAGE 2-1"
	int magnumAmmo = 10;         // 10 bullets per level
	int grenades = 3;            // 3 grenades per level
	int enemyHealth = 0;         // E bar (boss/enemy health). Stays hidden while enemyMaxHealth is 0
	int enemyMaxHealth = 0;
	float slowTimeLeft = 0;      // Time Dilation timer
	float shieldTimeLeft = 0;    // Health Regeneration timer
	float boostTimeLeft = 0;     // Ammo Drop damage boost timer
	bool hasDoubleJump = false;
	Clock levelTimer;            // counts the level time down
	const int timeLimit = 200;   // seconds the player gets
	const bool footerTesting = true;   // set to false when real pickups/enemies exist
	Clock testClock;

	//player data
	float player_x = 0;
	float player_y = 0;
	int PlayerHeight = 96;
	int PlayerWidth = 64;

	const float gravity = 1;
	const float terminal_Velocity = 20;
	const float jumpSpeed = -20;
	const float horizontalSpeed = 300.f; // pixels per second
	const int whipFrames = 4;
	const float whipFrameDuration = 0.08f;
	const float whipRange = 90.f;
	const float whipThickness = 40.f;
	const int whipActiveFrom = 1;
	const bool ShowHitBox = true;
	float velocityY = 0;
	bool onGround = false;
	bool moving = false;
	bool facingRight = true;

	//animation data: loading every texture
	Texture standTex;
	Texture runTex[4];
	standTex.loadFromFile("Data/playerstanding.png");
	for (int i = 0; i < 4; i++)
		runTex[i].loadFromFile("Data/playerRunningRight" + to_string(i + 1) + ".png");

	Texture whipTex[4];
	for (int i = 0; i < 4; i++)
		whipTex[i].loadFromFile("Quinn_Hart_sprites/facing_right/row03_0"+ to_string(i + 1) + "_right.png");

	Texture crouchTex[5];
	for (int i = 0; i < 5; i++)
		crouchTex[i].loadFromFile("Quinn_Hart_sprites/facing_right/row02_0"+ to_string(i + 1) + "_right.png");
	
		// enemy1 data
	Texture crawlerTex;	
    crawlerTex.loadFromFile("Data/crawler.png");
	Sprite crawlerSprite;
	crawlerSprite.setTexture(crawlerTex);
	crawlerSprite. setScale(0.25f, 0.25f);

	const int CCount = 4;
	float crawlerX[CCount], crawlerY[CCount];
	float crawlerBaseY[CCount];
	float crawlerVX[CCount], crawlerVY[CCount];
	float crawlerTime[CCount];
	bool crawlerActive[CCount];
	Clock levelClock;


	initialCrawler(crawlerTime, crawlerActive, CCount);


	Texture enemy2Tex;	
    enemy2Tex.loadFromFile("Data/enemy2.jpeg");

	Sprite PlayerSprite;
	PlayerSprite.setTexture(standTex);
	PlayerSprite.setScale(3.f, 3.f);

	Clock movementClock;
	Clock animationClock;
	Clock attackClock;
	const float animationFrameDuration = 0.15f;
	int frame = 0;

	bool attacking = false;
	int attackFrame = 0;
	int currentWeapon = 0;

	//create level array
	char **lvl = new char *[height];
	for (int i = 0; i < height; i++)
		lvl[i] = new char[width];

	for (int i = 0; i < height; i++)
		for (int j = 0; j < width; j++)
			lvl[i][j] = ' ';

	// for screen change
	int currentScreen = 0;
	loadScreen(currentScreen, lvl, height, width);
	bgSprite.setTexture(bgTex[currentScreen], true);
    bgSprite.setScale((float)screen_x / bgTex[currentScreen].getSize().x,
                  (float)screen_y / bgTex[currentScreen].getSize().y);


	// main loop
	while (window.isOpen())
	{
		float deltaTime = movementClock.restart().asSeconds();
		if (deltaTime > 0.05f)
			deltaTime = 0.05f;

		//input
		bool jumpPressed = false;
		bool attackPressed = false;
		bool crouchPressed = false;
		bool crouching = false;
		handleEvents(window, jumpPressed, attackPressed, crouchPressed);
		handleMovement(player_x, horizontalSpeed, deltaTime, moving, facingRight, PlayerWidth);
		handleWeaponKeys(currentWeapon);

		if(attacking && onGround)
		    moving = false;

		//Updating

		int direction = movingTowards(player_x, screen_x, PlayerWidth); // -1 means move to left screen, 1 means move to right screen, 0 means stay in current screen
        if (direction == 1 && currentScreen < 5) {
            currentScreen++;
            player_x = 0;
            loadScreen(currentScreen, lvl, height, width);
			bgSprite.setTexture(bgTex[currentScreen], true);
			bgSprite.setScale((float)screen_x / bgTex[currentScreen].getSize().x, (float)screen_y / bgTex[currentScreen].getSize().y);
           }
         else if (direction == -1 && currentScreen > 0){
                currentScreen--;
                player_x = screen_x - PlayerWidth;
                loadScreen(currentScreen, lvl, height, width);
                bgSprite.setTexture(bgTex[currentScreen], true);
                bgSprite.setScale((float)screen_x / bgTex[currentScreen].getSize().x, (float)screen_y / bgTex[currentScreen].getSize().y);
            }
		startAttack(attackPressed, attacking, attackFrame, attackClock, currentWeapon);
		updateAttack(attacking, attackFrame, attackClock, whipFrameDuration, whipFrames);
		tryJump(jumpPressed, onGround, velocityY, jumpSpeed);
		tryCrouch(crouchPressed, onGround, crouching);

		player_gravity(lvl, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y,
					   cell_size, PlayerHeight, PlayerWidth, height, width, screen_y);
		updateAnimation(PlayerSprite, standTex, crouchTex, runTex, whipTex, frame, animationClock,
						animationFrameDuration, moving, facingRight, attacking, attackFrame, crouching, player_x, player_y, PlayerWidth );
		
		float levelTime = levelClock.getElapsedTime(). asSeconds();
	    updateCrawler(crawlerX, crawlerY, crawlerBaseY, crawlerVX, crawlerVY,crawlerTime, crawlerActive, CCount, levelTime, screen_x);
		
		PlayerSprite.setPosition(player_x, player_y);

		updatePickupTimers(deltaTime, slowTimeLeft, shieldTimeLeft, boostTimeLeft);
		if (footerTesting)
			footerTestKeys(testClock, health, extraHealth, maxHealth, shieldTimeLeft, slowTimeLeft, boostTimeLeft, hasDoubleJump, magnumAmmo, grenades);
		checkPlayerDeath(health, maxHealth, lives, gameOver, levelTimer, timeLimit);

		//Draw
		window.clear();
		display_level(window, lvl, bgSprite, blockSprite, height, width, cell_size);

		for(int i = 0; i < CCount; i++){
			if(crawlerActive[i]){
				crawlerSprite.setPosition(crawlerX[i], crawlerY[i]);
				window.draw(crawlerSprite);
			}
		}
		window.draw(PlayerSprite);
        
		int timeLeft = getTimeLeft(levelTimer, timeLimit);
		drawHudBackground(window, screen_x, screen_y, hudHeight);
		drawScoreAndStage(window, hudSprite, screen_y, score, level, currentScreen);
		drawAmmo(window, hudSprite, screen_y, magnumAmmo, grenades);
		drawTime(window, hudSprite, screen_y, timeLeft, gameOver);
		drawLivesAndExtraHealth(window, hudSprite, screen_y, lives, extraHealth);
		drawWeaponBoxes(window, hudSprite, screen_y, currentWeapon);
		drawBar(window, hudSprite, 'P', screen_y, 1, health, maxHealth);
		drawBar(window, hudSprite, 'E', screen_y, 2, enemyHealth, enemyMaxHealth);
		drawPickups(window, hudSprite, screen_y, slowTimeLeft, shieldTimeLeft, boostTimeLeft, hasDoubleJump);

		window.display();
	}

	// cleanup
	//lvlMusic.stop();
	for (int i = 0; i < height; i++)
		delete[] lvl[i];
	delete[] lvl;

	return 0;
}