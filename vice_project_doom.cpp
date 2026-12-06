#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

int screen_x = 1136;
int screen_y = 896;

// Number ko fixed digits mein badalta hai (maslan 5 ko "05" bana deta hai)
string pad_number(int value, int digits)
{
	string s = to_string(value);
	while ((int)s.size() < digits)
		s = "0" + s;
	return s;
}

// hud_black.png ek sprite sheet hai (8x8 ke tiles). Yeh function batata hai
// ke koi character sheet mein kahan hai (srcX, srcY = pixels mein)
void findGlyph(char c, int &srcX, int &srcY){
	if (c >= '0' && c <= '9')       // digits: 1st row of numbers
	{
		srcX = (c - '0') * 8;
		srcY = 24;
	}
	else if (c >= 'A' && c <= 'O')  // letters A..O
	{
		srcX = (c - 'A' + 1) * 8;
		srcY = 32;
	}
	else if (c >= 'P' && c <= 'Z')  // letters P..Z
	{
		srcX = (c - 'P') * 8;
		srcY = 40;
	}
	else if (c == '-')
	{
		srcX = 11 * 8;
		srcY = 24;
	}
	else                            // space ya koi aur character = khali tile
	{
		srcX = 0;
		srcY = 16;
	}
}

// Sheet ka ek tukra (srcX, srcY, w, h) screen par x, y par draw karta hai
void drawTile(RenderWindow &window, Texture &hudTex,
			  int srcX, int srcY, int w, int h,
			  float x, float y, float scale)
{
	Sprite tile;
	tile.setTexture(hudTex);
	tile.setTextureRect(IntRect(srcX, srcY, w, h));
	tile.setScale(scale, scale);
	tile.setPosition(x, y);
	window.draw(tile);
}

// Text ko sheet ke letters se likhta hai (har letter 8x8 ka hota hai)
void drawHudText(RenderWindow &window, Texture &hudTex, string text,
				 float x, float y, float scale)
{
	for (int i = 0; i < (int)text.size(); i++)
	{
		int srcX = 0;
		int srcY = 0;
		findGlyph(text[i], srcX, srcY);
		drawTile(window, hudTex, srcX, srcY, 8, 8, x + i * 8 * scale, y, scale);
	}
}

// Health bar: har segment 4 pixel chaura hai.
// Bhara hua segment = orange, khali segment = safaid khana
void drawBar(RenderWindow &window, Texture &hudTex,
			 float x, float y, float scale, int value, int maxValue)
{
	for (int i = 0; i < maxValue; i++)
	{
		int srcX = 76;          // khali segment
		if (i < value)
			srcX = 64;          // bhara hua segment
		drawTile(window, hudTex, srcX, 16, 4, 8, x + i * 4 * scale, y, scale);
	}
}

// 3 weapon boxes (16x16). Jo weapon select ho uska box orange hota hai
void drawWeaponBoxes(RenderWindow &window, Texture &hudTex,
					 float x, float y, float scale, int currentWeapon)
{
	for (int w = 0; w < 3; w++)
	{
		int srcX = w * 16;              // normal (kala) box
		if (w == currentWeapon)
			srcX = 48 + w * 16;         // selected (orange) box
		drawTile(window, hudTex, srcX, 112, 16, 16, x + w * 16 * scale, y, scale);
	}
}

// Neeche wala footer (HUD) – picture jaisa
// Line 1: SCORE | gun icon + ammo | TIME | P(lives) | ring icon + count
// Line 2: score number | icon + grenades | 3 weapon boxes | P + player health bar
// Line 3: STAGE | E + enemy health bar
//
// Saari positions 256 pixel chaori NES screen ke hisaab se hain,
// "scale" unhein apni window ke size tak barha deta hai.
void draw_hud(RenderWindow &window, Texture &hudTex,
			  int levelWidth, int levelHeight, int hudHeight,
			  int score, int timeLeft, int lives,
			  int health, int maxHealth,
			  int enemyHealth, int maxEnemyHealth,
			  int level, int stage, int currentWeapon,
			  int ammoMagnum, int grenades, int ringCount)
{
	float s = (float)levelWidth / 256.f;
	float top = (float)levelHeight;

	// 1) kala background
	RectangleShape bar(Vector2f((float)levelWidth, (float)hudHeight));
	bar.setPosition(0.f, top);
	bar.setFillColor(Color::Black);
	window.draw(bar);

	// teen lines ki y positions
	float line1 = top + 5.f * s;
	float line2 = top + 13.f * s;
	float line3 = top + 21.f * s;

	drawHudText(window, hudTex, "SCORE", 9.f * s, line1, s);

	drawTile(window, hudTex, 24, 16, 8, 8, 64.f * s, line1, s);       // gun icon
	drawHudText(window, hudTex, pad_number(ammoMagnum, 2), 72.f * s, line1, s);

	drawHudText(window, hudTex, "TIME", 96.f * s, line1, s);
	drawHudText(window, hudTex, pad_number(timeLeft, 3), 136.f * s, line1, s);

	drawHudText(window, hudTex, "P" + to_string(lives), 168.f * s, line1, s);

	drawTile(window, hudTex, 40, 16, 8, 8, 200.f * s, line1, s);      // ring icon
	drawHudText(window, hudTex, pad_number(ringCount, 2), 208.f * s, line1, s);

	// ========== LINE 2 ==========
	// score ka number right side se align hota hai (56 pixel par khatam)
	string scoreText = pad_number(score, 2);
	float scoreX = 56.f * s - (float)scoreText.size() * 8.f * s;
	drawHudText(window, hudTex, scoreText, scoreX, line2, s);

	drawTile(window, hudTex, 32, 16, 8, 8, 64.f * s, line2, s);       // grenade icon
	drawHudText(window, hudTex, pad_number(grenades, 2), 72.f * s, line2, s);

	drawWeaponBoxes(window, hudTex, 96.f * s, line2, s, currentWeapon);

	drawHudText(window, hudTex, "P", 152.f * s, line2, s);
	drawBar(window, hudTex, 160.f * s, line2, s, health, maxHealth);

	// ========== LINE 3 ==========
	drawHudText(window, hudTex, "STAGE " + to_string(level) + "-" + to_string(stage),
				9.f * s, line3, s);

	drawHudText(window, hudTex, "E", 152.f * s, line3, s);
}

// Ek life kam karo aur health dobara poori kar do
void loseLife(int &health, int &lives, const int maxHealth)
{
	if (lives > 0)
		lives--;
	health = maxHealth;
}

// Player ko damage do. damageClock se ek sath bohat saari hits nahi lagti.
// Health 0 ho jaye to life kam hoti hai.
void hurtPlayer(int &health, int &lives, const int maxHealth, int damage,
				Clock &damageClock, const float damageCooldown)
{
	if (damageClock.getElapsedTime().asSeconds() < damageCooldown)
		return;

	damageClock.restart();
	health -= damage;
	if (health <= 0)
		loseLife(health, lives, maxHealth);
}

// Bacha hua time (kabhi 0 se neeche nahi jata)
int getTimeLeft(Clock &timeClock, const int totalTime)
{
	int timeLeft = totalTime - (int)timeClock.getElapsedTime().asSeconds();
	if (timeLeft < 0)
		timeLeft = 0;
	return timeLeft;
}

// ===== HUD END =====

// ===== COLLISION / ENEMY HIT START =====
// Do boxes ek dusre ko touch kar rahe hain? (collision ka sab se asaan tareeqa)
bool boxesTouch(float x1, float y1, float w1, float h1,
				float x2, float y2, float w2, float h2)
{
	if (x1 + w1 <= x2) return false;   // pehla box dusre se left mein hai
	if (x2 + w2 <= x1) return false;   // pehla box dusre se right mein hai
	if (y1 + h1 <= y2) return false;   // pehla box dusre se upar hai
	if (y2 + h2 <= y1) return false;   // pehla box dusre se neeche hai
	return true;
}

// Kya player kisi active crawler se takra raha hai?
bool touchingCrawler(float playerX, float playerY, int playerW, int playerH,
					 float crawlerX[], float crawlerY[], bool crawlerActive[],
					 const int crawlerCount, float crawlerW, float crawlerH)
{
	for (int i = 0; i < crawlerCount; i++)
	{
		if (!crawlerActive[i])
			continue;
		if (boxesTouch(playerX, playerY, (float)playerW, (float)playerH,
					   crawlerX[i], crawlerY[i], crawlerW, crawlerH))
			return true;
	}
	return false;
}

// LEVEL 0
// Setting BackGround and Boxex of level 0
//==============================================================================================
void setLevel0Scr0(char **lvl, const int height, const int width){
	for (int j = 0; j <= 14; j++)
		lvl[12][j] = '#';
	for (int j = 12; j < width; j++)
		lvl[11][j] = '#';
}
void setLevel0Scr1(char **lvl, const int height, const int width){
	for (int j = 0; j <= 4; j++)
		lvl[11][j] = '#';
	for (int j = 6; j <= 11; j++)
		lvl[height-1][j] = '#';
	for (int j = 11; j < width; j++)
		lvl[12][j] = '#';
}
void setLevel0Scr2(char **lvl, const int height, const int width){
	for (int j = 0; j <= 2; j++)
		lvl[12][j] = '#';
	for (int j = 5; j < width; j++)
		lvl[11][j] = '#';
}
void setLevel0Scr3(char **lvl, const int height, const int width){
	lvl[11][0] = '#';
	lvl[11][1] = '#';
	for (int j = 6; j <= 9; j++)
		lvl[12][j] = '#';
	for (int j = 8; j <= 12; j++)
		lvl[11][j] = '#';
	for (int j = 16; j < width; j++)
		lvl[13][j] = '#';
}
void setLevel0Scr4(char **lvl, const int height, const int width){
	for (int j = 0; j <= 3; j++)
		lvl[13][j] = 'X';
	for (int j = 3; j <= 7; j++)
		lvl[11][j] = 'X';
	for (int j = 12; j <= 15; j++)
		lvl[12][j] = 'X';
}
void setLevel0Scr5(char **lvl, const int height, const int width){
	for (int j = 0; j <= 2; j++)
		lvl[13][j] = 'X';
	for (int j = 4; j <= 6; j++)
		lvl[11][j] = 'X';
	for (int j = 10; j <= 14; j++)
		lvl[13][j] = 'X';
	lvl[11][17] = 'X';
}
void setLevel0Scr6(char **lvl, const int height, const int width){
	for (int j = 0; j <= 2; j++)
		lvl[11][j] = 'X';
	for (int j = 3; j <= 5; j++)
		lvl[13][j] = 'X';
	for (int j = 11; j < width; j++)
		lvl[11][j] = '#';

	for (int i = 11; i < height; i++)
		lvl[i][9] = 'L';
}
//==============================================================================================
// Setting BackGround and Boxes of level 1
//==============================================================================================
void setLevel1Scr0(char **lvl, const int height, const int width){
	for (int j = 0; j < width; j++)
		lvl[12][j] = 'G';
}
void setLevel1Scr1(char **lvl, const int height, const int width){
	for (int j = 1; j <= 15; j++)
		lvl[12][j] = 'G';

	for (int j = 7; j <= 15; j++)
		lvl[8][j] = 'T';
	
}
void setLevel1Scr2(char **lvl, const int height, const int width){
	for (int j = 2; j <= 8; j++)
		lvl[9][j] = 'G';
	for (int j = 11; j < width; j++)
		lvl[10][j] = 'G';
	for(int j = 11; j <= 15; j++)
		lvl[7][j] = 'T';
}
void setLevel1Scr3(char **lvl, const int height, const int width){
	lvl[11][0] = 'G';
	lvl[11][1] = 'G';
	for (int j = 7; j <= 12; j++)
		lvl[12][j] = 'G';
	for (int j = 7; j <= 12; j++)
		lvl[6][j] = 'T';
	lvl[10][15] = 'G';
	lvl[10][16] = 'G';

	lvl[5][17] = 'G';
}
void setLevel1Scr4(char **lvl, const int height, const int width){
	for (int j = 0; j <= 7 ; j++)
		lvl[5][j] = 'G';
	for (int j = 11; j < width; j++)
		lvl[12][j] = 'G';
	for (int j = 4; j <= 9; j++)
		lvl[9][j] = 'G';	
	for (int j = 14; j < width; j++)
		lvl[7][j] = 'T';
}
void setLevel1Scr5(char **lvl, const int height, const int width){
	for (int j = 0; j < 4; j++)
		lvl[12][j] = 'G';
	for (int j = 3; j <= 14; j++)
		lvl[6][j] = 'G';
	for (int j = 7; j <= 16; j++)
		lvl[13][j] = 'G';
	for(int j = 10; j < height; j++)
		lvl[j][6] = 'L';
}
//==============================================================================================
// Setting BackGround and Boxes of level 2
//==============================================================================================
void setLevel2Scr0(char **lvl, const int height, const int width){
	for (int j = 0; j <= 5; j++)
		lvl[6][j] = 'O';
	for(int j = 9; j <= 11; j++)
		lvl[9][j] = 'O';
	lvl[8][7] = 'O';
	lvl[8][8] = 'O';
	lvl[11][16] = 'O';
	lvl[11][17] = 'O';
}
void setLevel2Scr1(char **lvl, const int height, const int width){
	lvl[10][0] = 'O';
	lvl[10][1] = 'O';

	lvl[9][2] = 'O';
	lvl[9][3] = 'O';
	for (int j = 5; j < width; j++)
		lvl[8][j] = 'O';

}
void setLevel2Scr2(char **lvl, const int height, const int width){
	for (int j = 0; j <= 3; j++)
		lvl[8][j] = 'O';
	for (int j = 4; j <= 8; j++)
		lvl[10][j] = 'O';
	lvl[12][9] = 'O';
	lvl[12][10] = 'O';
	for (int j = 14; j < width; j++)
		lvl[9][j] = 'O';
}
void setLevel2Scr3(char **lvl, const int height, const int width){
	lvl[9][0] = 'O';
	lvl[9][1] = 'O';
	lvl[9][2] = 'O';
	for (int j = 4; j <= 8; j++)
		lvl[6][j] = 'O';
	lvl[9][11] = 'O';
	lvl[9][12] = 'O';
	lvl[9][13] = 'O';	
	for (int j = 13; j < width; j++)
		lvl[6][j] = 'O';
}
void setLevel2Scr4(char **lvl, const int height, const int width){
	lvl[6][0] = 'O';
	lvl[6][1] = 'O';
	for (int j = 2; j <= 6; j++)
		lvl[11][j] = 'O';
	for (int j = 7; j <= 9; j++)
		lvl[13][j] = 'O';	
	for (int j = 10; j <= 14; j++)
		lvl[12][j] = 'O';
	for (int j = 15; j < width; j++)
		lvl[9][j] = 'O';	
}
void setLevel2Scr5(char **lvl, const int height, const int width){
	for (int j = 0; j <= 9 ; j++)
		lvl[9][j] = 'O';
	for (int j = 15; j < width; j++)
		lvl[9][j] = 'O';
}
void setLevel2Scr6(char **lvl, const int height, const int width){
	for (int j = 0; j <= 15; j++)
		lvl[9][j] = 'O';
	lvl[6][9] = 'O';
	for (int j = 13; j <= 16 ; j++)
		lvl[5][j] = 'O';
}
void setLevel2Scr7(char **lvl, const int height, const int width){
	for (int j = 3; j <= 7; j++)
		lvl[8][j] = 'O';
	for (int j = 10; j <= 12; j++)
		lvl[6][j] = 'O';
	lvl[11][16] = 'O';
	lvl[11][17] = 'O';
	lvl[9][13] = 'O';
}
//==============================================================================================

void updateFlyer(float flyerX[], float flyerY[], float flyerBaseY[], float flyerVX[], float flyerVY[],
				 float flyerTime[], bool flyerActive[], const int CCount, const float levelTime, const int screen_x){
    for (int i = 0; i < CCount; i++){
		if (!flyerActive[i]){
			if (levelTime >= flyerTime[i]){
				flyerActive[i] = true;
				bool fromRight = (rand() % 2 == 0);
				flyerX[i] = fromRight ? screen_x : -80;
				flyerVX[i] = fromRight ? -3 : 3;
				flyerBaseY[i] = 150 + rand() % 300;
				flyerY[i] = flyerBaseY[i];
				flyerVY[i] = 3;
			}
			continue;
		}
		flyerX[i] += flyerVX[i];
		flyerY[i] += flyerVY[i];

		if (flyerY[i] > flyerBaseY[i] + 40 || flyerY[i] < flyerBaseY[i] - 40)
			flyerVY[i] = -flyerVY[i];
		if (flyerX[i] < -100 || flyerX[i] > screen_x + 100)
		{
			flyerActive[i] = false;
			flyerTime[i] = levelTime + 2 + rand() % 5;
		}
	}
}

// ===== ENEMY SPAWNING START =====
// 0,1,2,...,count-1 ko random tarteeb mein mix karta hai (Fisher-Yates shuffle)
void shuffleOrder(int order[], const int count)
{
	for (int i = 0; i < count; i++)
		order[i] = i;
	for (int i = count - 1; i > 0; i--)
	{
		int j = rand() % (i + 1);
		int temp = order[i];
		order[i] = order[j];
		order[j] = temp;
	}
}

// Har enemy ka spawn time set karta hai. Time ek ke baad ek aate hain
// (firstDelay, phir +gap, phir +gap...) lekin kis enemy ko kaun sa number milega, yeh random hai.
void setSpawnTimes(float spawnTime[], const int count, const float firstDelay, const float gap)
{
	int order[10];
	shuffleOrder(order, count);
	for (int k = 0; k < count; k++)
		spawnTime[order[k]] = firstDelay + k * gap;
}

// Jab enemy ka time aa jaye to woh spawn hota hai (sirf ek baar,
// taake maare gaye enemy dobara zinda na ho jayen)
void updateSpawns(bool spawned[], bool alive[], const float spawnTime[], const int count, const float levelTime)
{
	for (int i = 0; i < count; i++)
	{
		if (!spawned[i] && levelTime >= spawnTime[i])
		{
			spawned[i] = true;
			alive[i] = true;
		}
	}
}
// ===== ENEMY SPAWNING END =====

// ===== CAT START =====
// Cat ka hit box. Zameen par low profile (sirf neeche ke 45 pixel), hawa mein poora jism.
FloatRect catHitBox(float x, float y, int catW, int catH, int state)
{
	if (state == 0)
		return FloatRect(x + 8.f, y + catH - 45.f, catW - 16.f, 45.f);
	return FloatRect(x + 8.f, y + 8.f, catW - 16.f, catH - 8.f);
}

// Cat ka behaviour. state: 0 = player ki taraf sprint, 1 = jhuk kar tayyar (leap se pehle), 2 = leap (hawa mein)
// Jab player leapRange ke andar aa jaye to cat jhukti hai aur phir seedha player ki taraf ek neecha (flat) leap lagati hai.
// Leap ki raftaar (leapVX) leap shuru hote waqt is tarah nikalti hai ke cat player ki jagah tak pahunch jaye.
// Leap ke baad landing par cooldownTime tak dobara leap nahi karti.
void updateCat(float &x, float &y, float &velocityY, bool onGround, int &state, bool &facingRight,
			   float &leapVX, Clock &stateClock, float playerCenterX, const int catW,
			   const float runSpeed, const float leapRange, const float maxLeapSpeedX, const float leapSpeedY,
			   const float gravity, const float windupTime, const float cooldownTime)
{
	float distance = playerCenterX - (x + catW / 2.f);   // + matlab player right side par hai
	float absDistance = distance;
	if (absDistance < 0)
		absDistance = -absDistance;

	if (state == 0)                                      // sprint
	{
		facingRight = (distance > 0);
		if (onGround && absDistance <= leapRange && stateClock.getElapsedTime().asSeconds() >= cooldownTime)
		{
			state = 1;                                   // leap se pehle jhuko
			stateClock.restart();
		}
		else if (absDistance > 5.f)
		{
			if (facingRight)
				x += runSpeed;
			else
				x -= runSpeed;
		}
	}
	else if (state == 1)                                 // jhuki hui, thori der baad leap
	{
		if (stateClock.getElapsedTime().asSeconds() >= windupTime)
		{
			state = 2;
			facingRight = (distance > 0);                // player ab jahan hai usi taraf
			velocityY = leapSpeedY;                      // halka sa upar (neecha arc)

			// hawa mein kitne frames rahegi, us se aage ki raftaar nikalo taake player tak pahunche
			float flightFrames = -2.f * leapSpeedY / gravity + 1.f;
			float speed = (absDistance + 30.f) / flightFrames;   // +30 taake player ke andar tak jaye
			if (speed > maxLeapSpeedX)
				speed = maxLeapSpeedX;
			leapVX = facingRight ? speed : -speed;
		}
	}
	else                                                 // hawa mein
	{
		x += leapVX;
		if (onGround && velocityY >= 0)                  // zameen par utar gayi
		{
			state = 0;
			stateClock.restart();
		}
	}

	if (x < 0)
		x = 0;
	if (x > screen_x - catW)
		x = screen_x - catW;
}

// Cat ki animation: sprint = 4 run frames, jhukna = jump[0], upar jana = jump[1], neeche aana = jump[2]
void updateCatAnimation(Sprite &sprite, Texture runTex[], Texture jumpTex[], int state, bool onGround, float velocityY,
						bool facingRight, int &frame, Clock &animClock, const int catW)
{
	if (state == 1)
		sprite.setTexture(jumpTex[0], true);
	else if (state == 2 || !onGround)
	{
		if (velocityY < 0)
			sprite.setTexture(jumpTex[1], true);
		else
			sprite.setTexture(jumpTex[2], true);
	}
	else
	{
		if (animClock.getElapsedTime().asSeconds() >= 0.06f)
		{
			frame = (frame + 1) % 4;
			animClock.restart();
		}
		sprite.setTexture(runTex[frame], true);
	}

	if (facingRight)
	{
		sprite.setScale(1.f, 1.f);
		sprite.setOrigin(0.f, 0.f);
	}
	else
	{
		sprite.setScale(-1.f, 1.f);
		sprite.setOrigin((float)catW, 0.f);
	}
}
// ===== CAT END =====

int movingTowards(float &player_x, const int screen_x, const int PlayerWidth){

	if (screen_x - (player_x + PlayerWidth) < 0)
		return 1; // means move to right side screen
	else if (player_x < 0)
		return -1; // means move to left screen
	else
		return 0; // means stay in current screen
}
void clearLevel(char **lvl, const int height, const int width)
{
	for (int i = 0; i < height; i++)
		for (int j = 0; j < width; j++)
			lvl[i][j] = ' ';
}
void display_level(RenderWindow &window, char **lvl, Sprite &bgSprite, Sprite &blockSprite, Sprite &crackedBlockSprite, Sprite &ladderSprite, Sprite &girnder1Sprite, Sprite &girnder2Sprite,
				   const int height, const int width, const int cell_size, float crackedOffset[][18]){
	window.draw(bgSprite);
	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			switch (lvl[i][j])
			{
			case '#':
				blockSprite.setPosition(j * cell_size, i * cell_size);
				window.draw(blockSprite);
				break;
			case 'X':
				crackedBlockSprite.setPosition(j * cell_size, i * cell_size + crackedOffset[i][j]);
				window.draw(crackedBlockSprite);
				break;
			case 'L':
				ladderSprite.setPosition(j * cell_size, i * cell_size);
				window.draw(ladderSprite);
				break;
			case 'G':
				girnder1Sprite.setPosition(j * cell_size, i * cell_size);
				window.draw(girnder1Sprite);
				break;
			case 'O':
				girnder2Sprite.setPosition(j * cell_size, i * cell_size);
				girnder2Sprite.setScale(0.2f, 0.2f);
				window.draw(girnder2Sprite);
				break;
			}
		}
	}
}

void loadScreen(int level, int currentScreen, char **lvl, const int height, const int width){
	clearLevel(lvl, height, width); // reset everything to ' '

	if (level == 0){
		switch (currentScreen){
		case 0:
			setLevel0Scr0(lvl, height, width);
			break;
		case 1:
			setLevel0Scr1(lvl, height, width);
			break;
		case 2:
			setLevel0Scr2(lvl, height, width);
			break;
		case 3:
			setLevel0Scr3(lvl, height, width);
			break;
		case 4:
			setLevel0Scr4(lvl, height, width);
			break;
		case 5:
			setLevel0Scr5(lvl, height, width);
			break;
		case 6:
			setLevel0Scr6(lvl, height, width);
			break;
		}
	}
	else if (level == 1){
		switch (currentScreen){
		case 0:
			setLevel1Scr0(lvl, height, width);
			break;
		case 1:
			setLevel1Scr1(lvl, height, width);
			break;
		case 2:
			setLevel1Scr2(lvl, height, width);
			break;
		case 3:
			setLevel1Scr3(lvl, height, width);
			break;
		case 4:
			setLevel1Scr4(lvl, height, width);
			break;
		case 5:
			setLevel1Scr5(lvl, height, width);
			break;
		}
	}
	else if (level == 2){
		switch (currentScreen){
		case 0:
			setLevel2Scr0(lvl, height, width);
			break;
		case 1:
			setLevel2Scr1(lvl, height, width);
			break;
		case 2:
			setLevel2Scr2(lvl, height, width);
			break;
		case 3:
			setLevel2Scr3(lvl, height, width);
			break;
		case 4:
			setLevel2Scr4(lvl, height, width);
			break;
		case 5:
			setLevel2Scr5(lvl, height, width);
			break;
		
		case 6:
			setLevel2Scr6(lvl, height, width);
			break;
		case 7:
			setLevel2Scr7(lvl, height, width);
			break;	

	}
	
}
}

void goToScreen(int level, int screen, char **lvl, int h, int w,
				Sprite &bgSprite, Texture bgTex[][8])
{
	loadScreen(level, screen, lvl, h, w);
	Texture &tex = bgTex[level][screen];
	bgSprite.setTexture(tex, true);
	if (tex.getSize().x > 0 && tex.getSize().y > 0)
		bgSprite.setScale((float)screen_x / tex.getSize().x,
						  (float)screen_y / tex.getSize().y);
}

bool isSolid(char **lvl, int row, int col, const int height, const int width)
{
	if (row < 0 || row >= height || col < 0 || col >= width || lvl[row][col] == ' ')
		return false;
	return lvl[row][col] == '#' || lvl[row][col] == 'X' || lvl[row][col] == 'G' || lvl[row][col] == 'T' || lvl[row][col] == 'O';
}

void handleEvents(RenderWindow &window, bool &jumpPressed, bool &attackPressed, bool &crouchPressed, int &currentWeapon, bool &hurtPressed, int &ammoMagnum, int &grenades)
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
			if (ev.key.code == Keyboard::Up || ev.key.code == Keyboard::W) 
				jumpPressed = true;
			if (ev.key.code == Keyboard::Space)
				attackPressed = true;
			// weapon badalna: 1 / 2 / 3 ya RShift (agla weapon)
			if (ev.key.code == Keyboard::Num1)
				currentWeapon = 0;          // Whip
			if (ev.key.code == Keyboard::Num2)
				currentWeapon = 1;          // Magnum
			if (ev.key.code == Keyboard::Num3)
				currentWeapon = 2;          // Grenades
			if (ev.key.code == Keyboard::RShift)
				currentWeapon = (currentWeapon + 1) % 3;
			if (ev.key.code == Keyboard::F)
				attackPressed = true;
			// TEST KEY: H dabao to player ko damage lagta hai (enemy add hone par hata dena)
			if (ev.key.code == Keyboard::H)
				hurtPressed = true;
			if(ev.key.code==Keyboard::B)
		                      ammoMagnum++;
		        if(ev.key.code==Keyboard::G)
		                      grenades++;
		}
	}
}

void handleMovement(float &player_x, const float speed, const float deltaTime, bool &moving, bool &facingRight,
					const int PlayerWidth)
{
	moving = false;

	if (Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A))
	{
		player_x -= speed * deltaTime;
		moving = true;
		facingRight = false;
	}
	else if (Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D))
	{
		player_x += speed * deltaTime;
		moving = true;
		facingRight = true;
	}
}

void tryJump(bool jumpPressed, bool &onGround, float &velocityY, const float jumpSpeed)
{
	if (jumpPressed && onGround)
	{
		velocityY = jumpSpeed;
		onGround = false;
	}
}
void tryCrouch(bool &crouchPressed, bool &onGround, bool &crouching)
{
	if (crouchPressed && onGround)
		crouching = true;
	else
		crouching = false;
}
// Is the middle of the player's body inside a ladder tile?
// (we pass y separately so we can also test a position BEFORE moving there)
bool onLadder(char **lvl, float player_x, float player_y, int PlayerWidth, int PlayerHeight,
			  int cell_size, const int height, const int width)
{
	int col = (int)(player_x + PlayerWidth / 2) / cell_size;
	int row = (int)(player_y + PlayerHeight / 2) / cell_size;

	if (row < 0 || row >= height || col < 0 || col >= width)
		return false;
	return lvl[row][col] == 'L';
}

// Climbing picture: one image only, so we flip it left-right while moving
void updateClimbAnimation(Sprite &sprite, Texture &climbTex, bool climbMoving,
						  bool &climbFlip, Clock &climbClock, const float flipDuration)
{
	if (climbMoving && climbClock.getElapsedTime().asSeconds() >= flipDuration)
	{
		climbFlip = !climbFlip;
		climbClock.restart();
	}
	sprite.setTexture(climbTex, true);
	float w = climbTex.getSize().x;
	if (climbFlip)
	{
		sprite.setScale(-3.f, 3.f);
		sprite.setOrigin(w, 0.f);
	}
	else
	{
		sprite.setScale(3.f, 3.f);
		sprite.setOrigin(0.f, 0.f);
	}
}

void player_gravity(char **lvl, float &velocityY, bool &onGround, const float gravity, const float terminal_Velocity, const float player_x, float &player_y,
					const int cell_size, const int Pheight, const int Pwidth, const int height, const int width, float crackedOffset[][18])
{

	float newY = player_y + velocityY;

	if (velocityY >= 0)
	{
		int feetRow = (int)(newY + Pheight) / cell_size;
		int leftCol = (int)(player_x) / cell_size;
		int midCol = (int)(player_x + Pwidth / 2) / cell_size;
		int rightCol = (int)(player_x + Pwidth - 1) / cell_size;

		if (isSolid(lvl, feetRow, leftCol, height, width) || isSolid(lvl, feetRow, midCol, height, width) || isSolid(lvl, feetRow, rightCol, height, width))
		{
			player_y = feetRow * cell_size - Pheight;
			velocityY = 0;
			onGround = true;
			return;
		}
		// Check collision with moving cracked girders
		float oldFeet = player_y + Pheight;
		float newFeet = newY + Pheight;

		for (int i = 0; i < height; i++){
			for (int j = 0; j < width; j++){
				if (lvl[i][j] == 'X'){
					float tileLeft = j * cell_size;
					float tileRight = tileLeft + cell_size;
					float tileTop = i * cell_size + crackedOffset[i][j];

					bool horizontalOverlap = player_x < tileRight && player_x + Pwidth > tileLeft;

					bool verticalCollision = oldFeet <= tileTop + 1.5f && newFeet >= tileTop - 1.5f;

					if (horizontalOverlap && verticalCollision){
						player_y = tileTop - Pheight;
						velocityY = 0;
						onGround = true;
						return;
					}
				}
			}
		}
	}
	// in the air
	player_y = newY;
	onGround = false;
	velocityY += gravity;
	if (velocityY > terminal_Velocity)
		velocityY = terminal_Velocity;
	if (player_y > screen_y - Pheight)
	{
		player_y = 0;
		velocityY = 0;
		onGround = true;
	}	

}
void startAttack(bool attackPressed, bool &attacking, int &attackFrame, Clock &attackClock, int currentWeapon)
{

	if (attackPressed && !attacking && currentWeapon == 0)
	{
		attacking = true;
		attackFrame = 0;
		attackClock.restart();
	}
}
void updateAttack(bool &attacking, int &attackFrame, Clock &attackClock, const float whipFrameDuration, const int whipFrames)
{
	if (!attacking)
		return;

	if (attackClock.getElapsedTime().asSeconds() >= whipFrameDuration)
	{
		attackFrame++;
		attackClock.restart();
		if (attackFrame >= whipFrames)
		{
			attacking = false;
			attackFrame = 0;
		}
	}
}
// ANIMATION
void updateAnimation(Sprite &sprite, Texture &standTex, Texture crouchTex[], Texture runTex[], Texture whipTex[], Texture &gunTex, bool shooting, Texture generadeTex[], bool generade, int generadeFrame, int &frame, Clock &animationClock, const float frameDuration, bool moving, bool facingRight, bool attacking, int attackFrame, bool &crouching, float player_x, float player_y, int playerWidth, int crouchFrame){
	if (attacking)
		sprite.setTexture(whipTex[attackFrame], true);
	else if (crouching)
    sprite.setTexture(crouchTex[crouchFrame], true);
	else if(shooting)
		sprite.setTexture(gunTex, true);
	else if(generade)
		sprite.setTexture(generadeTex[generadeFrame], true);
	else if (moving)
	{
		if (animationClock.getElapsedTime().asSeconds() >= frameDuration)
		{
			frame = (frame + 1) % 4;
			animationClock.restart();
		}
		sprite.setTexture(runTex[frame], true);
	}
	else
	{
		frame = 0;
		sprite.setTexture(standTex, true);
	}
	float w = sprite.getTexture()->getSize().x;
	if (facingRight)
	{
		sprite.setScale(3.f, 3.f);
		sprite.setOrigin(0.f, 0.f);
	}
	else
	{
		sprite.setScale(-3.f, 3.f);
		sprite.setOrigin(w, 0.f);
	}
}

bool getCrackedTileUnderPlayer(char **lvl, float player_x, float player_y, int PlayerWidth, int PlayerHeight,int cell_size,
    float crackedOffset[][18], int &row, int &col){

    float playerFeet = player_y + PlayerHeight;

    // Use player's horizontal centre to identify the tile
    col = (int)(player_x + PlayerWidth / 2) / cell_size;

    for (int i = 0; i < 14; i++){
        if (col < 0 || col >= 18)
            return false;

        if (lvl[i][col] == 'X'){
            float tileTop = i * cell_size + crackedOffset[i][col];
            if (abs(playerFeet - tileTop) <= 1.5f){
                row = i;
                return true;
            }
        }
    }

    return false;
}

void updateCrackedGirders(char **lvl, float crackedOffset[][18], bool crackedFalling[][18], float &player_x, float &player_y, int PlayerWidth, int PlayerHeight, int cell_size)
{
    int row = -1;
    int col = -1;

    bool standingOnCracked = getCrackedTileUnderPlayer(lvl, player_x, player_y,PlayerWidth, PlayerHeight,cell_size, crackedOffset, row, col);

    // Start falling when the player touches the tile
    if (standingOnCracked){
        crackedFalling[row][col] = true;
    }
    // Move every activated cracked tile down
    for (int i = 0; i < 14; i++){
        for (int j = 0; j < 18; j++){
            if (crackedFalling[i][j]){
                crackedOffset[i][j] += 1.f;

                // Carry the player along with this tile
                if (standingOnCracked && row == i && col == j){
                    player_y += 1.f;
                }

                // Remove the tile after it falls off the screen
                if (i * cell_size + crackedOffset[i][j] >= screen_y){
                    lvl[i][j] = ' ';
                    crackedFalling[i][j] = false;
                    crackedOffset[i][j] = 0;
                }
            }
        }
    }
}


int main()
{
	// Keep the window at 1136 x 896 and reserve its bottom 140 pixels for the HUD.
	const int hudHeight = 140;
	RenderWindow window(VideoMode(screen_x, screen_y), "VICE: Project Doom", Style::Resize);

	// The game view uses the upper part of the window; the HUD gets its own bottom view.
	float gameViewRatio = (float)screen_y / (screen_y + hudHeight);
	float hudViewRatio = (float)hudHeight / (screen_y + hudHeight);
	View gameView(FloatRect(0.f, 0.f, (float)screen_x, (float)screen_y));
	gameView.setViewport(FloatRect(0.f, 0.f, 1.f, gameViewRatio));
	View hudView(FloatRect(0.f, (float)screen_y, (float)screen_x, (float)hudHeight));
	hudView.setViewport(FloatRect(0.f, gameViewRatio, 1.f, hudViewRatio));
	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);

	srand(time(0));

	while (window.isOpen())
	{
	bool restartRequested = false;

	// level specifics
	const int cell_size = 64;
	const int height = 14;
	const int width = 18;


	// background and block
	const int NUM_LEVELS = 3;
	const int MAX_SCREENS = 8;
	int screensInLevel[NUM_LEVELS] = {7, 6, 8};
	int currentLevel = 2, currentScreen = 3 ;

	Texture bgTex[NUM_LEVELS][MAX_SCREENS];

	for (int L = 0; L < NUM_LEVELS; L++)
	{
		for (int S = 0; S < screensInLevel[L]; S++)

			bgTex[L][S].loadFromFile("Data/bgL" + to_string(L) + "Scr" + to_string(S) + ".png");
		
	}
	Texture blockTex, crackedBlockTex, ladderTex, girder1Tex, girder2Tex;
	Sprite bgSprite, blockSprite, crackedBlockSprite, ladderSprite, girder1Sprite, girder2Sprite;
	blockTex.loadFromFile("Data/girder.png");
	blockSprite.setTexture(blockTex);
	crackedBlockTex.loadFromFile("Data/girder_cracked.png");
	crackedBlockSprite.setTexture(crackedBlockTex);
	ladderTex.loadFromFile("Data/ladder.png");
	ladderSprite.setTexture(ladderTex);
	girder1Tex.loadFromFile("Data/girder1.png");
	girder1Sprite.setTexture(girder1Tex);
	girder2Tex.loadFromFile("Data/girder2.png");
	girder2Sprite.setTexture(girder2Tex);
	// music
	Music lvlMusic;
	// lvlMusic.openFromFile("Data/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.setLoop(true);
	lvlMusic.play();
	// footer ki saari images (icons, letters, health segments) is ek sheet mein hain
	Texture hudTex;
	if (!hudTex.loadFromFile("Data/hud_black.png"))
	{
		cerr << "Error: Could not load Data/hud_black.png" << endl;
	}
	// footer / HUD ka data
	int score = 0;
	const int maxHealth = 20;        // health bar ke 20 segments
	int health = maxHealth;
	const int startLives = 3;
	int lives = startLives;          // "P3" – health khatam hone par 1 life kam hoti hai
	int level = 1;
	int stage = 1;                   // "STAGE 1-1"
	// weapon / ammo template values
	int currentWeapon = 0;   // 0 = Whip, 1 = Magnum, 2 = Grenades
	int ammoMagnum = 10;     // .44 Magnum ke bullets (design doc se)
	int grenades = 3;        // har level mein grenades (design doc se)
	int ringCount = 0;      // footer ke ring icon wala counter (abhi sirf display hai)

	// TEMPLATE: enemy / boss ki health bar ("E"). Abhi enemy nahi hai isliye khali hai.
	// Jab boss aaye to enemyHealth = maxEnemyHealth kar do aur hit par kam karo.
	const int maxEnemyHealth = 20;
	int enemyHealth = 0;

	// gameClock poore game ka time ginta hai
	Clock gameClock;
	// damageClock se ek second mein sirf ek baar health kam hoti hai
	Clock damageClock;
	const float damageCooldown = 1.0f;
	const int enemyDamage = 2;   // ek hit se kitne segments kam hon
	// level ka total time (seconds) – sirf TIME display ke liye
	const int totalLevelTime = 240;
	

	// player data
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

	float velocityY = 0;
	bool onGround = false;
	bool moving = false;
	bool facingRight = true;

		// ladder data
	bool climbing = false;
	bool climbFlip = false;
	const float climbSpeed = 3.f;           // pixels per frame
	const float climbFlipDuration = 0.15f;  // seconds between the two poses
	Clock climbClock;
	Texture climbTex;
	climbTex.loadFromFile("Data/playerClimbing.png");

	// animation data: loading every texture
	Texture standTex;
	Texture runTex[4];
	standTex.loadFromFile("Data/playerstanding.png");
	for (int i = 0; i < 4; i++)
		runTex[i].loadFromFile("Data/playerRunningRight" + to_string(i + 1) + ".png");

	Texture whipTex[4];
	for (int i = 0; i < 4; i++)
		whipTex[i].loadFromFile("Quinn_Hart_sprites/facing_right/row03_0" + to_string(i + 1) + "_right.png");
	Texture gunTex;
	gunTex.loadFromFile("Data/playerGunRight.png");
	bool shooting=false;
	Clock shootClock;
	const float shootDuration=0.25f;

	Texture bulletTex;
	bulletTex.loadFromFile("Data/bullet.jpeg");
	Sprite Bullet;
	Bullet.setTexture(bulletTex);
	Bullet.setScale(2.5f,2.5f);
	float bullet_x=0;
	float bullet_y=0;
	float bullet_speed=700;
	bool bullet_active=false;
	bool bullet_right=true;

	Texture generadeTex[4];
	for(int i=0; i<4; i++)
		generadeTex[i].loadFromFile("Data/playerGenerade"+to_string(i+1)+".png");
	bool generade=false;
	const float generadeDuration=0.75;

	Texture GeneradeTex[8];
	for(int i=0; i<8; i++)
		GeneradeTex[i].loadFromFile("Data/generade"+to_string(i+1)+".png");
	Sprite Generade;
	Generade.setTexture(GeneradeTex[0]);
	Generade.setScale(4.f,4.f);
	float generade_x=0;
	float generade_y=0;
	float generade_vx=0;
	float generade_vy=0;
	bool generade_active=false;
	bool generade_thrown=true;
	bool generade_right=true;
	int generade_spinframe=0;
	Clock generadeSpinClock;
	float generade_gravity=1400;
	float generade_throwx=450;
	float generade_throwy=-700;

	Texture crouchTex[5];
	for (int i = 0; i < 5; i++)
		crouchTex[i].loadFromFile("Quinn_Hart_sprites/facing_right/row02_0" + to_string(i + 1) + "_right.png");

	
	//Crawler's Data
	Texture CrawlerTexture;
	Sprite CrawlerSprite[4];
	
	float Crawler_x[4]={850,850,500,300};
	int Crawler_height[4]={52,52,52,52};
	float Crawler_y[4]={200,200,200,200};
	float Crawler_speed[4]={3,3,3,3};
	float Crawler_minx[4]={300,190,980,420};
	float Crawler_maxx[4]={770,770,500,270};
	float Crawler_velocityY[4]={0,0,0,0};
	bool Crawler_onGround[4]={false, false, false, false};
	int Crawler_screen[4]={0,1,2,3};
	int Crawler_width[4];
	int Crawler_Route[2]={0,1};
	// SPAWN: shuru mein koi crawler zinda nahi, spawn time aane par zinda hota hai
	bool Crawler_alive[4]={false, false, false, false};
	bool Crawler_spawned[4]={false, false, false, false};
	float Crawler_spawnTime[4];
	
	CrawlerTexture.loadFromFile("Data/crawler.png");
	for(int i=0; i<4; i++){
		CrawlerSprite[i].setTexture(CrawlerTexture);
		CrawlerSprite[i].setScale(1.0f,1.0f);
		CrawlerSprite[i].setPosition(Crawler_x[i], Crawler_y[i]);
		Crawler_width[i]=CrawlerSprite[i].getGlobalBounds().width;
	}

	//Blue Jumping Data
	Texture BlueJumpingTexture;
	Sprite BlueJumpingSprite[5];
	
	float BlueJumping_x[5]={1000,500,300,450,600};
	int BlueJumping_height[5]={100,100,100,100,100};
	float BlueJumping_y[5]={500,500,500,500,500};
	float BlueJumping_minx[5]={300,190,300,300,300};
	float BlueJumping_maxx[5]={770,770,1000,1000,1000};
	float BlueJumping_speed[5]={-3,-3,-3,-3,-3};
	float BlueJumping_velocityY[5]={0,0,0,0,0};
	int BlueJumping_screen[5]={0,1,2,2,2};
	bool BlueJumping_onGround[5]={false,false,false,false,false};
	int BlueJumping_width[5];
	int BlueJumping_Route[2]={0,1};
	// SPAWN: shuru mein koi blue jumper zinda nahi, spawn time aane par zinda hota hai
	bool BlueJumping_alive[5]={false, false, false, false, false};
	bool BlueJumping_spawned[5]={false, false, false, false, false};
	float BlueJumping_spawnTime[5];

	BlueJumpingTexture.loadFromFile("Data/blue_jumper.png");
	for(int i=0; i<5; i++){
		BlueJumpingSprite[i].setTexture(BlueJumpingTexture);
		BlueJumpingSprite[i].setScale(1.0f,1.0f);
		BlueJumping_width[i]=BlueJumpingSprite[i].getGlobalBounds().width;
		BlueJumpingSprite[i].setPosition(BlueJumping_x[i], BlueJumping_y[i]);  
	}
        
	
	// Cat data: tez raftaar predator. Player ki taraf sprint karti hai aur qareeb aane par leap karti hai.
	// Whip ya Magnum ke ek hit se mar jati hai.
	const int CatCount = 3;
	Texture catRunTex[4], catJumpTex[3];
	for (int i = 0; i < 4; i++)
		catRunTex[i].loadFromFile("Data/cat_run_" + to_string(i) + ".png");
	for (int i = 0; i < 3; i++)
		catJumpTex[i].loadFromFile("Data/cat_jump_" + to_string(i) + ".png");
	const int catW = catRunTex[0].getSize().x;   // sab frames ka size same hai (x3 set: 93)
	const int catH = catRunTex[0].getSize().y;   // x3 set: 66, paon picture ke bilkul neeche hain

	const float catRunSpeed = 9.f;       // pixels per frame (crawler 3, player ~5 se bohat tez)
	const float catLeapRange = 210.f;    // is distance ke andar aate hi leap
	const float catMaxLeapSpeedX = 14.f; // leap mein aage ki sab se zyada raftaar
	const float catLeapSpeedY = -8.f;    // leap mein upar ki raftaar (chota = neecha leap, ~36 pixel upar)
	const float catWindupTime = 0.15f;   // leap se pehle jhukne ka time (seconds)
	const float catCooldownTime = 1.0f;  // landing ke baad dobara leap se pehle ka time
	const int catDamage = 4;

	Sprite CatSprite[CatCount];
	// Cats level 2 mein aati hain (currentLevel == 1), us level ki seedhi zameen wali screens par
	float Cat_x[CatCount] = {900, 850, 600};
	float Cat_y[CatCount] = {0, 0, 0};
	int Cat_screen[CatCount] = {0, 1, 1};
	int Cat_level[CatCount] = {1, 1, 1};
	float Cat_velocityY[CatCount] = {0, 0, 0};
	bool Cat_onGround[CatCount] = {false, false, false};
	int Cat_state[CatCount] = {0, 0, 0};              // 0 = sprint, 1 = jhukna, 2 = leap
	bool Cat_facingRight[CatCount] = {false, false, false};
	float Cat_leapVX[CatCount] = {0, 0, 0};
	int Cat_frame[CatCount] = {0, 0, 0};
	Clock Cat_stateClock[CatCount];
	Clock Cat_animClock[CatCount];
	// SPAWN: baqi enemies ki tarah cats bhi random tarteeb mein ek ke baad ek spawn hoti hain
	bool Cat_alive[CatCount] = {false, false, false};
	bool Cat_spawned[CatCount] = {false, false, false};
	float Cat_spawnTime[CatCount];
	for (int i = 0; i < CatCount; i++)
	{
		CatSprite[i].setTexture(catRunTex[0]);
		CatSprite[i].setPosition(Cat_x[i], Cat_y[i]);
	}

	// Flyer enemy data
	Texture flyerTex;
	flyerTex.loadFromFile("Data/flyer.png");
	Sprite flyerSprite;
	flyerSprite.setTexture(flyerTex);
	flyerSprite.setScale(0.25f, 0.25f);

	const int FCount = 6;
	float flyerX[FCount], flyerY[FCount];
	float flyerBaseY[FCount];
	float flyerVX[FCount], flyerVY[FCount];
	float flyerTime[FCount];
	bool flyerActive[FCount];
	Clock levelClock;

	for (int i = 0; i < FCount; i++)
		flyerActive[i] = false;

	// SPAWN ORDER: har game (aur har restart) par naye sire se random tarteeb banti hai.
	// (pehle spawn ka time, do spawns ke beech ka gap) seconds mein
	setSpawnTimes(Crawler_spawnTime,     4,      2.f, 4.f);   // 2s, 6s, 10s, 14s
	setSpawnTimes(BlueJumping_spawnTime, 5,      3.f, 4.f);   // 3s, 7s, 11s, 15s, 19s
	setSpawnTimes(flyerTime,             FCount, 1.f, 3.f);   // 1s, 4s, 7s, 10s, 13s, 16s
	setSpawnTimes(Cat_spawnTime,         CatCount, 5.f, 6.f); // 5s, 11s, 17s
    
	Sprite PlayerSprite;
	PlayerSprite.setTexture(standTex);
	PlayerSprite.setScale(3.f, 3.f);

	Clock movementClock;
	Clock animationClock;
	Clock attackClock;
	const float animationFrameDuration = 0.15f;
	int frame = 0;
	int crouchFrame = 0;

	bool attacking = false;
	int attackFrame = 0;

	// create level array
	char **lvl = new char *[height];
	for (int i = 0; i < height; i++)
		lvl[i] = new char[width];

	for (int i = 0; i < height; i++)
		for (int j = 0; j < width; j++)
			lvl[i][j] = ' ';

	//cracked block data
	float crackedOffset[14][18] = {0};
	bool crackedFalling[14][18] = {false};		

	goToScreen(currentLevel, currentScreen, lvl, height, width, bgSprite, bgTex);

	// main loop
	while (window.isOpen() && lives > 0)
	{
		float deltaTime = movementClock.restart().asSeconds();
		if (deltaTime > 0.05f)
			deltaTime = 0.05f;

		// SPAWN: jin enemies ka time aa gaya unhein spawn karo
		float levelTime = levelClock.getElapsedTime().asSeconds();
		updateSpawns(Crawler_spawned,     Crawler_alive,     Crawler_spawnTime,     4, levelTime);
		updateSpawns(BlueJumping_spawned, BlueJumping_alive, BlueJumping_spawnTime, 5, levelTime);
		updateSpawns(Cat_spawned,         Cat_alive,         Cat_spawnTime,         CatCount, levelTime);

		//Crawler Movement
		for(int i=0; i<4; i++){
			if(!Crawler_spawned[i])
				continue;
			Crawler_x[i]+=Crawler_speed[i];
			//Crawler Speed <0 means left and Speed>0 means right
			if(i<2){
				if(Crawler_speed[i]>0){  
					if(Crawler_screen[i]==Crawler_Route[i] && Crawler_x[i]>screen_x) {     
						Crawler_screen[i]++;
						Crawler_x[i]=-Crawler_width[i];
					}
					else if (Crawler_screen[i]==Crawler_Route[i]+1 && Crawler_x[i]>=Crawler_minx[i]) {
						Crawler_speed[i]=-3;
						CrawlerSprite[i].setScale(-1.0f,1.0f);
					}
				} 
				else{
					if(Crawler_screen[i]==Crawler_Route[i]+1 && Crawler_x[i]+Crawler_width[i]<0){
						Crawler_screen[i]--;
						Crawler_x[i]=screen_x;
					}
					else if (Crawler_screen[i]==Crawler_Route[i] && Crawler_x[i]<=Crawler_maxx[i]){
						Crawler_speed[i]=3;
						CrawlerSprite[i].setScale(1.0f,1.0f);
					}
				}
			}
			else{
				if(Crawler_x[i]+Crawler_width[i]>=Crawler_minx[i]){
					Crawler_speed[i]=-3;
					//CrawlerTexture.loadFromFile("Data/spiked_crawler_left.png");
					CrawlerSprite[i].setScale(-1.0f,1.0f);
				}
				else if(Crawler_x[i]<=Crawler_maxx[i]){
					Crawler_speed[i]=3;
					CrawlerSprite[i].setScale(1.0f,1.0f);
					//CrawlerTexture.loadFromFile("Data/spiked_crawler.png");
				}
			}
		}

		//Blue Jumping Movement
		float BlueJumpingFloorY[5]={500,500,500,500,500};
		for(int i=0; i<5; i++){
			if(!BlueJumping_spawned[i])
				continue;
			BlueJumping_x[i]+=BlueJumping_speed[i];
			if(i<2){
				if(BlueJumping_speed[i]>0){  
					if(BlueJumping_screen[i]==BlueJumping_Route[i] && BlueJumping_x[i]>screen_x) {     
						BlueJumping_screen[i]++;
						BlueJumping_x[i]=-BlueJumping_width[i];
					}
					else if (BlueJumping_screen[i]==BlueJumping_Route[i]+1 && BlueJumping_x[i]>=BlueJumping_minx[i]) {
						BlueJumping_speed[i]=-3;
						BlueJumpingSprite[i].setScale(-1.0f,1.0f);
					}
				} 
				else{
					if(BlueJumping_screen[i]==BlueJumping_Route[i]+1 && BlueJumping_x[i]+BlueJumping_width[i]<0){
						BlueJumping_screen[i]--;
						BlueJumping_x[i]=screen_x;
					}
					else if (BlueJumping_screen[i]==BlueJumping_Route[i] && BlueJumping_x[i]<=BlueJumping_maxx[i]){
						BlueJumping_speed[i]=3;
						BlueJumpingSprite[i].setScale(1.0f,1.0f);
					}
				}
			}
			else{
				if(BlueJumping_x[i]+BlueJumping_width[i]>=BlueJumping_maxx[i]){
					BlueJumping_speed[i]=-3;
					BlueJumpingSprite[i].setScale(-1.0f,1.0f);
				}
				else if(BlueJumping_x[i]<=BlueJumping_minx[i]){
					BlueJumping_speed[i]=3;
					BlueJumpingSprite[i].setScale(1.0f,1.0f);
				}
			}
		}	

		// input
		bool jumpPressed = false;
		bool attackPressed = false;
		bool crouchPressed = false;
		bool crouching = false;
		bool hurtPressed = false;

		handleEvents(window, jumpPressed, attackPressed, crouchPressed, currentWeapon, hurtPressed, ammoMagnum, grenades);

        crouchPressed = Keyboard::isKeyPressed(Keyboard::M);
		handleMovement(player_x, horizontalSpeed, deltaTime, moving, facingRight, PlayerWidth);

				// ===== LADDER CLIMBING =====
		bool climbUp = Keyboard::isKeyPressed(Keyboard::U);
		bool climbDown = Keyboard::isKeyPressed(Keyboard::N);
		bool climbMoving = false;

		if (!climbing)
		{
			// start climbing: standing at a ladder and U or N pressed
			if ((climbUp || climbDown) &&
				onLadder(lvl, player_x, player_y, PlayerWidth, PlayerHeight, cell_size, height, width))
			{
				climbing = true;
				velocityY = 0;
				onGround = false;
				// snap to the middle of the ladder column
				int ladderCol = (int)(player_x + PlayerWidth / 2) / cell_size;
				player_x = ladderCol * cell_size + cell_size / 2 - PlayerWidth / 2;
			}
		}
		else
		{
			bool leave = Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A) ||
						 Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D);

			if (leave || jumpPressed){
				climbing = false;             // get off the ladder
				if (jumpPressed)
					velocityY = jumpSpeed;    // jump off
			}
			else if (climbUp)
			{
				float newY = player_y - climbSpeed;
				if (onLadder(lvl, player_x, newY, PlayerWidth, PlayerHeight, cell_size, height, width)){
					player_y = newY;          // ladder continues, go up
					climbMoving = true;
				}
				// else: top of the ladder, stay here
			}
			else if (climbDown)
			{
				float newY = player_y + climbSpeed;
				if (onLadder(lvl, player_x, newY, PlayerWidth, PlayerHeight, cell_size, height, width))
{
					player_y = newY;          // ladder continues, go down
					climbMoving = true;
				}
				else
					climbing = false;         // bottom of the ladder, gravity takes over
			}
		}
		
		if(attackPressed==true && currentWeapon==1){
			shooting=true;
			shootClock.restart();
			bullet_active=true;
			bullet_y=player_y+10;
			bullet_right=facingRight;
			if(facingRight)
				bullet_x=player_x+PlayerWidth;
			else
				bullet_x=player_x-20;
			ammoMagnum--;
		}
		  
		if(shooting==true && shootClock.getElapsedTime().asSeconds()>=shootDuration)
			shooting = false;
                          
		if(bullet_active==true){
			if(bullet_right)
				bullet_x+=bullet_speed*deltaTime;
			else
				bullet_x-=bullet_speed*deltaTime;
			if (bullet_x<-100 || bullet_x>screen_x+100)
				bullet_active=false;
			Bullet.setPosition(bullet_x, bullet_y);
			for(int i=0; i<4; i++){
				if(Crawler_alive[i]==false || currentScreen!=Crawler_screen[i])
					continue;
				if(Bullet.getGlobalBounds().intersects(CrawlerSprite[i].getGlobalBounds())){
					Crawler_alive[i]=false;
					bullet_active=false;
					score+=50;
					break;
				}
			}
			for(int i=0; i<5; i++){
				if(BlueJumping_alive[i]==false || currentScreen!=BlueJumping_screen[i])
					continue;
				if(Bullet.getGlobalBounds().intersects(BlueJumpingSprite[i].getGlobalBounds())){
					BlueJumping_alive[i]=false;
					bullet_active=false;
					score+=75;
					break;
				}
			}
			for(int i=0; i<4; i++){
                                    if(flyerActive[i]==false)
                                                continue;
                                    flyerSprite.setPosition(flyerX[i], flyerY[i]);
                                    if(Bullet.getGlobalBounds().intersects(flyerSprite.getGlobalBounds())){
                                                flyerActive[i]=false;
                                                bullet_active=false;
                                                score+=75;
                                                break;
                                    }
                          }
			for(int i=0; i<CatCount; i++){
				if(Cat_alive[i]==false || currentScreen!=Cat_screen[i] || currentLevel!=Cat_level[i])
					continue;
				if(Bullet.getGlobalBounds().intersects(catHitBox(Cat_x[i], Cat_y[i], catW, catH, Cat_state[i]))){
					Cat_alive[i]=false;
					bullet_active=false;
					score+=100;
					break;
				}
			}
		}
		if(ammoMagnum<=0){
			bullet_active=false;
			ammoMagnum=0;
		}
                  
		if(attackPressed==true && currentWeapon==2 && generade_active==false && generade==false && grenades>0){
			generade=true;
			generade_thrown=false;
			shootClock.restart();
		}
		if(generade==true && shootClock.getElapsedTime().asSeconds()>=generadeDuration)
			generade=false;
		int generadeFrame = (int)(shootClock.getElapsedTime().asSeconds() / (generadeDuration / 4.f));
		if (generadeFrame > 3)
			generadeFrame = 3;
                          
		if(generade==true && generade_thrown==false && generadeFrame>=3){
			generade_thrown=true;
			generade_active=true;
			generade_right=facingRight;
			if(facingRight){
				generade_x=player_x+PlayerWidth;
				generade_vx=generade_throwx;
			}
			else{
				generade_x=player_x-30;
				generade_vx=-generade_throwx;
			}
			generade_y=player_y+10;
			generade_vy=generade_throwy;
			grenades--;
		}
		if(generade_active==true){
			generade_vy+=generade_gravity*deltaTime;
			generade_x+=generade_vx*deltaTime;
			generade_y+=generade_vy*deltaTime;
			if (generadeSpinClock.getElapsedTime().asSeconds()>=0.05f){
				generade_spinframe=(generade_spinframe+1)%8;
				Generade.setTexture(GeneradeTex[generade_spinframe], true);
				generadeSpinClock.restart();
			}
			if(generade_x<-100 || generade_x>screen_x+100 || generade_y>screen_y+100)
				generade_active=false;
		}
		if(grenades<0){
			grenades=0;
			generade_active=false;
			generade_thrown=false;
			generade=false;
		}
		if (attacking && onGround)
			moving = false;

		// Updating

		int direction = movingTowards(player_x, screen_x, PlayerWidth);
		bool changed = false;

		if (direction == 1)
		{
			if (currentScreen < screensInLevel[currentLevel] - 1)
			{
				currentScreen++; // next screen, same level
				player_x = 0;
				changed = true;
			}
			else if (currentLevel < NUM_LEVELS - 1)
			{
			        score+=1000;
				currentLevel++; // next level, first screen
				currentScreen = 0;
				player_x = 0;
				player_y = 0;
				velocityY = 0;
				changed = true;
			}

			else
				player_x = screen_x - PlayerWidth; // last screen of last level: wall
		}
		else if (direction == -1)
		{
			if (currentScreen > 0)
			{
				currentScreen--;
				player_x = screen_x - PlayerWidth;
				changed = true;
			}
			else
				player_x = 0; // first screen: wall (can't go back a level)
		}

		if (changed){
			for (int i = 0; i < height; i++){
				for (int j = 0; j < width; j++){
					crackedOffset[i][j] = 0;
					crackedFalling[i][j] = false;
				}
			}
			goToScreen(currentLevel, currentScreen, lvl, height, width, bgSprite, bgTex);
		}

		startAttack(attackPressed, attacking, attackFrame, attackClock, currentWeapon);
		updateAttack(attacking, attackFrame, attackClock, whipFrameDuration, whipFrames);
		tryJump(jumpPressed, onGround, velocityY, jumpSpeed);
		tryCrouch(crouchPressed, onGround, crouching);
		if (crouching){
        	crouchFrame++;

    		if (crouchFrame >= 5)
        		crouchFrame = 0;
		}
		else{
    		crouchFrame = 0;
			}
        if(!climbing)
		player_gravity(lvl, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y,
					   cell_size, PlayerHeight, PlayerWidth, height, width, crackedOffset);
		if (player_y > screen_y)
		{
			loseLife(health, lives, maxHealth);
			player_x = 0;
			player_y = 0;
			velocityY = 0;
			onGround = false;
		}

		updateCrackedGirders( lvl, crackedOffset, crackedFalling, player_x, player_y, PlayerWidth, PlayerHeight, cell_size);			   

		for(int i=0; i<4; i++)
			if(Crawler_spawned[i] && currentScreen==Crawler_screen[i]){
				player_gravity(lvl, Crawler_velocityY[i], Crawler_onGround[i], gravity, terminal_Velocity, Crawler_x[i], Crawler_y[i], cell_size, Crawler_height[i], Crawler_width[i], height, width, crackedOffset);}
		for(int i=0; i<5; i++)
			if(BlueJumping_spawned[i] && currentScreen==BlueJumping_screen[i]){
				player_gravity(lvl, BlueJumping_velocityY[i], BlueJumping_onGround[i], gravity, terminal_Velocity, BlueJumping_x[i], BlueJumping_y[i], cell_size, BlueJumping_height[i], BlueJumping_width[i], height, width, crackedOffset);
				if (BlueJumping_onGround[i]) {
					BlueJumping_velocityY[i]=-15.f;
					BlueJumping_onGround[i]=false;
				}
			}	   
		// ===== CAT UPDATE =====
		for(int i=0; i<CatCount; i++){
			if(!Cat_alive[i] || currentScreen!=Cat_screen[i] || currentLevel!=Cat_level[i])
				continue;
			updateCat(Cat_x[i], Cat_y[i], Cat_velocityY[i], Cat_onGround[i], Cat_state[i], Cat_facingRight[i],
					  Cat_leapVX[i], Cat_stateClock[i], player_x + PlayerWidth / 2.f, catW,
					  catRunSpeed, catLeapRange, catMaxLeapSpeedX, catLeapSpeedY, gravity, catWindupTime, catCooldownTime);
			player_gravity(lvl, Cat_velocityY[i], Cat_onGround[i], gravity, terminal_Velocity, Cat_x[i], Cat_y[i],
						   cell_size, catH, catW, height, width, crackedOffset);
			if(Cat_y[i] > screen_y)
				Cat_alive[i] = false;            // neeche gir gayi
			updateCatAnimation(CatSprite[i], catRunTex, catJumpTex, Cat_state[i], Cat_onGround[i], Cat_velocityY[i],
							   Cat_facingRight[i], Cat_frame[i], Cat_animClock[i], catW);
			CatSprite[i].setPosition(Cat_x[i], Cat_y[i]);
		}

				// ===== WHIP KILLS ALL ENEMIES IN RANGE =====
		if (attacking && attackFrame >= whipActiveFrom)
		{
			// box = player's body + whipRange in front of him
			float hitX = facingRight ? player_x : player_x - whipRange;
			float hitY = player_y;
			float hitW = PlayerWidth + whipRange;
			float hitH = PlayerHeight;

			// spiked crawlers (Level 1 only)
			for (int i = 0; i < 4; i++)
			{
				if (!Crawler_alive[i] || currentScreen != Crawler_screen[i] || currentLevel != 0)
					continue;
				FloatRect b = CrawlerSprite[i].getGlobalBounds();
				if (boxesTouch(hitX, hitY, hitW, hitH, b.left, b.top, b.width, b.height))
				{
					Crawler_alive[i] = false;
					score += 50;
				}
			}

			// blue jumping enemies (Level 1 only)
			for (int i = 0; i < 5; i++)
			{
				if (!BlueJumping_alive[i] || currentScreen != BlueJumping_screen[i] || currentLevel != 0)
					continue;
				FloatRect b = BlueJumpingSprite[i].getGlobalBounds();
				if (boxesTouch(hitX, hitY, hitW, hitH, b.left, b.top, b.width, b.height))
				{
					BlueJumping_alive[i] = false;
					score += 75;
				}
			}

			// flying insects
			for (int i = 0; i < FCount; i++)
			{
				if (!flyerActive[i])
					continue;
				float fw = flyerTex.getSize().x * 0.25f;
				float fh = flyerTex.getSize().y * 0.25f;
				if (boxesTouch(hitX, hitY, hitW, hitH, flyerX[i], flyerY[i], fw, fh))
				{
					flyerActive[i] = false;
					flyerTime[i] = levelTime + 2 + rand() % 5;   // do not respawn instantly
					score += 75;
				}
			}

			// leopards
			for (int i = 0; i < CatCount; i++)
			{
				if (!Cat_alive[i] || currentScreen != Cat_screen[i] || currentLevel != Cat_level[i])
					continue;
				FloatRect b = catHitBox(Cat_x[i], Cat_y[i], catW, catH, Cat_state[i]);
				if (boxesTouch(hitX, hitY, hitW, hitH, b.left, b.top, b.width, b.height))
				{
					Cat_alive[i] = false;
					score += 100;
				}
			}
		}
		updateAnimation(PlayerSprite, standTex, crouchTex, runTex, whipTex, gunTex, shooting, generadeTex, generade,generadeFrame, frame, animationClock,
						animationFrameDuration, moving, facingRight, attacking, attackFrame, crouching, player_x, player_y, PlayerWidth,crouchFrame);

		if (climbing)
			updateClimbAnimation(PlayerSprite, climbTex, climbMoving, climbFlip, climbClock, climbFlipDuration);				

		// (levelTime upar spawn wale hisse mein pehle hi ban chuka hai)
		updateFlyer(flyerX, flyerY, flyerBaseY, flyerVX, flyerVY, flyerTime, flyerActive, FCount, levelTime, screen_x);

		PlayerSprite.setPosition(player_x, player_y);

		for(int i=0; i<4; i++)
			CrawlerSprite[i].setPosition(Crawler_x[i], Crawler_y[i]);
		for(int i=0; i<5; i++)
			BlueJumpingSprite[i].setPosition(BlueJumping_x[i], BlueJumping_y[i]);
		
		// Draw the game inside the upper viewport.
		window.clear();
		window.setView(gameView);
		display_level(window, lvl, bgSprite, blockSprite, crackedBlockSprite, ladderSprite, girder1Sprite, girder2Sprite, height, width, cell_size, crackedOffset);

		for (int i = 0; i < FCount; i++)
		{
			if (flyerActive[i])
			{
				flyerSprite.setPosition(flyerX[i], flyerY[i]);
				window.draw(flyerSprite);
			}
		}
		window.draw(PlayerSprite);
		for(int i=0; i<4; i++)
			if(currentScreen==Crawler_screen[i] && Crawler_alive[i] && currentLevel==0){
				window.draw(CrawlerSprite[i]);}
		for(int i=0; i<5; i++)
			if(currentScreen==BlueJumping_screen[i] && BlueJumping_alive[i] && currentLevel==0)
				window.draw(BlueJumpingSprite[i]);
		for(int i=0; i<CatCount; i++)
			if(Cat_alive[i] && currentScreen==Cat_screen[i] && currentLevel==Cat_level[i])
				window.draw(CatSprite[i]);
		if(bullet_active){
			Bullet.setPosition(bullet_x, bullet_y);
			window.draw(Bullet);
		}
		if(generade_active){
			Generade.setPosition(generade_x, generade_y);
			window.draw(Generade);
		}
		
		// ===== FOOTER UPDATE =====
		int timeLeft = getTimeLeft(gameClock, totalLevelTime);

		// TEST: H key se damage (jab enemy add ho jaye to is ki jagah niche wala template use karo)
		if (hurtPressed)
			hurtPlayer(health, lives, maxHealth, enemyDamage, damageClock, damageCooldown);

		// crawler se takrane par damage (1 second mein sirf ek hit)
		float crawlerW = flyerTex.getSize().x * 0.25f;
		float crawlerH = flyerTex.getSize().y * 0.25f;
		if (touchingCrawler(player_x, player_y, PlayerWidth, PlayerHeight,
							flyerX, flyerY, flyerActive, FCount, crawlerW, crawlerH))
			hurtPlayer(health, lives, maxHealth, enemyDamage, damageClock, damageCooldown);

		// cat se takrane par damage (1 second mein sirf ek hit)
		for(int i=0; i<CatCount; i++){
			if(!Cat_alive[i] || currentScreen!=Cat_screen[i] || currentLevel!=Cat_level[i])
				continue;
			FloatRect box = catHitBox(Cat_x[i], Cat_y[i], catW, catH, Cat_state[i]);
			if(boxesTouch(player_x, player_y, (float)PlayerWidth, (float)PlayerHeight, box.left, box.top, box.width, box.height))
				hurtPlayer(health, lives, maxHealth, catDamage, damageClock, damageCooldown);
		}

		// TEMPLATE: enemy ko hit karne par (jab enemy ka health system add ho)
		// enemyHealth--;   // aur enemy mar jaye to score += 100;

		// TEMPLATE: gun / grenade chalane par
		// ammoMagnum--;    // grenades--;

		// time khatam to ek life kam, time dobara shuru
		if (timeLeft == 0)
		{
			loseLife(health, lives, maxHealth);
			gameClock.restart();
		}
                level=currentLevel+1;
                stage=currentScreen+1;
		// Draw the footer in its own bottom viewport, above all game objects.
		window.setView(hudView);
		draw_hud(window, hudTex, screen_x, screen_y, hudHeight, score, timeLeft, lives, health, maxHealth, enemyHealth, maxEnemyHealth, level, stage, currentWeapon, ammoMagnum, grenades, ringCount);
        

		window.display();
	}

	if (lives == 0 && window.isOpen())
	{
		const float textScale = (float)screen_x / 256.f;
		const string gameOverText = "GAME OVER";
		const string restartPrompt = "PRESS ENTER TO RESTART";
		const float titleWidth = static_cast<float>(gameOverText.size()) * 8.f * textScale;
		const float promptWidth = static_cast<float>(restartPrompt.size()) * 8.f * textScale;

		while (window.isOpen() && !restartRequested)
		{
			Event event;
			while (window.pollEvent(event))
			{
				if (event.type == Event::Closed ||
					(event.type == Event::KeyPressed && event.key.code == Keyboard::Escape))
					window.close();
				else if (event.type == Event::KeyPressed && event.key.code == Keyboard::Enter)
				{
					restartRequested = true;
					break;
				}
			}

			if (restartRequested || !window.isOpen())
				break;

			window.clear(Color::Black);
			window.setView(gameView);
			drawHudText(window, hudTex, gameOverText,
						(screen_x - titleWidth) / 2.f, screen_y / 2.f - 8.f * textScale, textScale);
			drawHudText(window, hudTex, restartPrompt,
						(screen_x - promptWidth) / 2.f, screen_y / 2.f + 8.f * textScale, textScale);
			window.display();
		}
	}

	   // cleanup
	   // lvlMusic.stop();
	   for (int i = 0; i < height; i++)
		delete[] lvl[i];
	  delete[] lvl;

	   if (!restartRequested)
		break;
  }

	return 0;
}