#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

// =====================================================================
// NO GLOBAL VARIABLES in this file. Everything lives inside main()
// and is given to the functions as parameters.
//
// Data tables (plain 2D float arrays, so no structs are needed):
//
//  enemies[i][...]
//     0 = type (0 spiked crawler, 1 blue jumper, 2 flying insect)
//     1 = x      2 = y      3 = speed x     4 = speed y
//     5 = screen number where it lives
//     6 = spawn time (seconds after level start)
//     7 = state (0 waiting to spawn, 1 alive, 2 dead)
//     8 = extra (jumper: wait timer, insect: flying height)
//
//  bullets[i][...]   0 = x, 1 = y, 2 = direction (+1/-1), 3 = active
//  grenades[i][...]  0 = x, 1 = y, 2 = speed x, 3 = speed y,
//                    4 = state (0 free, 1 flying, 2 exploding), 5 = timer
//
// Level tiles:  ' ' empty   '#' girder (solid)   'C' crumbling girder
//               'H' ladder  'T' ladder top (solid, you can stand on it)
// =====================================================================

// ---------------------------------------------------------------------
// SMALL HELPERS
// ---------------------------------------------------------------------

// true if rectangle A touches rectangle B (just numbers, nothing is drawn)
bool overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh)
{
	return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

// size of each enemy type (change these to fit your sprites)
float enemyW(int type)
{
	return 64;
}

float enemyH(int type)
{
	if (type == 1)
		return 96; // blue jumper is tall
	return 48;
}

// safe way to read the level: outside the array we just say "empty"
char tileAt(char **lvl, int row, int col, const int height, const int totalWidth)
{
	if (row < 0 || row >= height || col < 0 || col >= totalWidth)
		return ' ';
	return lvl[row][col];
}

bool isSolid(char t)
{
	return t == '#' || t == 'C' || t == 'T';
}

// ---------------------------------------------------------------------
// LEVEL
// ---------------------------------------------------------------------

// The level is 3 screens placed side by side (3 * 18 = 54 columns).
// Screen 0 = columns 0-17, screen 1 = columns 18-35, screen 2 = columns 36-53
void initLevel(char **lvl, int **crumble, const int height, const int totalWidth, const int screenCols)
{
	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < totalWidth; j++)
		{
			lvl[i][j] = ' ';
			crumble[i][j] = 0;
		}
	}

	// floor on every screen
	for (int j = 0; j < totalWidth; j++)
		lvl[10][j] = '#';

	// ----- SCREEN 0 -----
	for (int j = 4; j <= 8; j++)
		lvl[7][j] = '#'; // platform
	lvl[7][9] = 'T';	 // ladder top
	lvl[8][9] = 'H';
	lvl[9][9] = 'H';
	for (int j = 11; j <= 15; j++)
		lvl[5][j] = '#'; // high platform

	// ----- SCREEN 1 (has a pit crossed with crumbling girders) -----
	int s1 = screenCols;
	for (int j = 6; j <= 9; j++)
	{
		lvl[10][s1 + j] = ' '; // hole in the floor
		lvl[8][s1 + j] = 'C';  // crumbling girders over the hole
	}
	for (int j = 12; j <= 16; j++)
		lvl[6][s1 + j] = '#';
	lvl[6][s1 + 11] = 'T';
	lvl[7][s1 + 11] = 'H';
	lvl[8][s1 + 11] = 'H';
	lvl[9][s1 + 11] = 'H';

	// ----- SCREEN 2 -----
	int s2 = screenCols * 2;
	for (int j = 3; j <= 6; j++)
		lvl[8][s2 + j] = '#';
	for (int j = 8; j <= 12; j++)
		lvl[6][s2 + j] = '#';
	for (int j = 14; j <= 16; j++)
		lvl[8][s2 + j] = '#';
}

// draws only the 18 columns of the current screen
void display_level(RenderWindow &window, char **lvl, Sprite &bgSprite, Sprite &blockSprite,
				   const int colOffset, const int screenCols, const int height, const int cell_size)
{
	window.draw(bgSprite);

	RectangleShape rail(Vector2f(6, cell_size));
	rail.setFillColor(Color(200, 200, 200));
	RectangleShape rung(Vector2f(cell_size - 20, 6));
	rung.setFillColor(Color(200, 200, 200));

	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < screenCols; j++)
		{
			char t = lvl[i][colOffset + j];
			float x = j * cell_size;
			float y = i * cell_size;

			if (t == '#' || t == 'C' || t == 'T')
			{
				blockSprite.setPosition(x, y);
				if (t == 'C')
					blockSprite.setColor(Color(255, 170, 90)); // crumbling = orange
				else if (t == 'T')
					blockSprite.setColor(Color(180, 180, 255));
				else
					blockSprite.setColor(Color::White);
				window.draw(blockSprite);
			}

			if (t == 'H' || t == 'T')
			{
				rail.setPosition(x + 10, y);
				window.draw(rail);
				rail.setPosition(x + cell_size - 16, y);
				window.draw(rail);
				rung.setPosition(x + 10, y + cell_size / 2);
				window.draw(rung);
			}
		}
	}
}

// Crumbling girders: stand on one for ~0.5 s and it disappears,
// after ~3 s it grows back.  crumble[][] is the timer of each tile:
//   0 = idle, >0 = about to break, <0 = broken and waiting to regrow
void updateCrumble(char **lvl, int **crumble, const float player_x, const float player_y,
				   const bool onGround, const int colOffset, const int cell_size,
				   const int PlayerWidth, const int PlayerHeight, const int height, const int totalWidth)
{
	if (onGround)
	{
		int row = (int)(player_y + PlayerHeight + 1) / cell_size;
		int col = (int)(player_x + PlayerWidth / 2) / cell_size + colOffset;
		if (tileAt(lvl, row, col, height, totalWidth) == 'C' && crumble[row][col] == 0)
			crumble[row][col] = 1;
	}

	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < totalWidth; j++)
		{
			if (crumble[i][j] > 0)
			{
				crumble[i][j]++;
				if (crumble[i][j] > 30) // 30 frames = 0.5 s
				{
					lvl[i][j] = ' ';
					crumble[i][j] = -180; // 180 frames = 3 s
				}
			}
			else if (crumble[i][j] < 0)
			{
				crumble[i][j]++;
				if (crumble[i][j] == 0)
					lvl[i][j] = 'C';
			}
		}
	}
}

// ---------------------------------------------------------------------
// INPUT
// ---------------------------------------------------------------------

// Space = attack, Up/W = jump, keys 1/2/3 = choose weapon
void handleEvents(RenderWindow &window, bool &jumpPressed, bool &attackPressed,
				  int &currentWeapon, const bool attacking)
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

			if (!attacking) // do not change weapon in the middle of a whip swing
			{
				if (ev.key.code == Keyboard::Num1)
					currentWeapon = 0; // laser whip
				if (ev.key.code == Keyboard::Num2)
					currentWeapon = 1; // .44 magnum
				if (ev.key.code == Keyboard::Num3)
					currentWeapon = 2; // grenades
			}
		}
	}
}

void handleMovement(float &player_x, const float speed, const float deltaTime,
					bool &moving, bool &facingRight)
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

// FLIP SCREEN: at the right edge go to the next screen (player appears at its
// left edge), at the left edge go back. Returns true if the screen changed.
bool checkScreenChange(float &player_x, int &currentScreen, const int totalScreens,
					   const int PlayerWidth, const int screen_x)
{
	if (player_x + PlayerWidth > screen_x)
	{
		if (currentScreen < totalScreens - 1)
		{
			currentScreen++;
			player_x = 0;
			return true;
		}
		player_x = screen_x - PlayerWidth; // last screen: stop at the wall
	}

	if (player_x < 0)
	{
		if (currentScreen > 0)
		{
			currentScreen--;
			player_x = screen_x - PlayerWidth;
			return true;
		}
		player_x = 0;
	}
	return false;
}

// ---------------------------------------------------------------------
// LADDER
// ---------------------------------------------------------------------

// Up/W near a ladder = start climbing, Down/S on a ladder top = climb down,
// left/right = let go. While onLadder is true there is no gravity.
void handleLadder(char **lvl, float &player_x, float &player_y, float &velocityY,
				  bool &onLadder, bool &onGround, const int colOffset, const float climbSpeed,
				  const float deltaTime, const int cell_size, const int PlayerWidth,
				  const int PlayerHeight, const int height, const int totalWidth)
{
	bool up = Keyboard::isKeyPressed(Keyboard::Up) || Keyboard::isKeyPressed(Keyboard::W);
	bool down = Keyboard::isKeyPressed(Keyboard::Down) || Keyboard::isKeyPressed(Keyboard::S);
	bool sideways = Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A) ||
					Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D);

	int col = (int)(player_x + PlayerWidth / 2) / cell_size + colOffset;
	char bodyTile = tileAt(lvl, (int)(player_y + PlayerHeight / 2) / cell_size, col, height, totalWidth);
	char feetTile = tileAt(lvl, (int)(player_y + PlayerHeight - 1) / cell_size, col, height, totalWidth);
	char belowTile = tileAt(lvl, (int)(player_y + PlayerHeight + 2) / cell_size, col, height, totalWidth);

	if (!onLadder)
	{
		if (up && (bodyTile == 'H' || bodyTile == 'T'))
			onLadder = true;
		else if (down && onGround && belowTile == 'T') // go down from the top
		{
			onLadder = true;
			player_y += 10;
		}
	}
	else
	{
		bool stillOnLadder = (bodyTile == 'H' || bodyTile == 'T' || feetTile == 'H' || feetTile == 'T');
		if (!stillOnLadder || sideways)
			onLadder = false;
	}

	if (onLadder)
	{
		velocityY = 0;
		onGround = false;

		if (up)
			player_y -= climbSpeed * deltaTime;

		if (down)
		{
			int nextRow = (int)(player_y + PlayerHeight + climbSpeed * deltaTime) / cell_size;
			char next = tileAt(lvl, nextRow, col, height, totalWidth);
			if (next == '#' || next == 'C') // reached the floor
			{
				player_y = nextRow * cell_size - PlayerHeight;
				onLadder = false;
				onGround = true;
			}
			else
				player_y += climbSpeed * deltaTime;
		}
	}
}

// ---------------------------------------------------------------------
// JUMP + GRAVITY
// ---------------------------------------------------------------------

void tryJump(const bool jumpPressed, const bool onGround, const bool onLadder,
			 const bool ducking, float &velocityY, const float jumpSpeed)
{
	if (jumpPressed && onGround && !onLadder && !ducking)
		velocityY = jumpSpeed; // negative = upward
}

// Platforms are "one way": you can jump up through them and land on top.
void player_gravity(char **lvl, float &velocityY, bool &onGround, const float gravity,
					const float terminal_Velocity, const float player_x, float &player_y,
					const int cell_size, const int Pheight, const int Pwidth,
					const int height, const int totalWidth, const int colOffset)
{
	float newY = player_y + velocityY;

	if (velocityY >= 0)
	{
		int feetRow = (int)(newY + Pheight) / cell_size;
		int leftCol = (int)(player_x) / cell_size + colOffset;
		int midCol = (int)(player_x + Pwidth / 2) / cell_size + colOffset;
		int rightCol = (int)(player_x + Pwidth - 1) / cell_size + colOffset;

		bool wasAbove = (player_y + Pheight <= feetRow * cell_size); // feet were above the tile top

		if (wasAbove && (isSolid(tileAt(lvl, feetRow, leftCol, height, totalWidth)) ||
						 isSolid(tileAt(lvl, feetRow, midCol, height, totalWidth)) ||
						 isSolid(tileAt(lvl, feetRow, rightCol, height, totalWidth))))
		{
			player_y = feetRow * cell_size - Pheight; // stand exactly on top
			velocityY = 0;
			onGround = true;
			return;
		}
	}

	player_y = newY;
	onGround = false;
	velocityY += gravity;
	if (velocityY > terminal_Velocity)
		velocityY = terminal_Velocity;
}

// ---------------------------------------------------------------------
// ENEMIES
// ---------------------------------------------------------------------

void initEnemies(float enemies[][9], const int eCount, const int totalScreens)
{
	float t = 1; // first enemy appears after about 2 seconds
	for (int i = 0; i < eCount; i++)
	{
		int type;
		if (i < 4)
			type = 0; // 4 spiked crawlers
		else if (i < 9)
			type = 1; // 5 blue jumpers
		else
			type = 2; // 6 flying insects

		enemies[i][0] = type;
		enemies[i][1] = 0;
		enemies[i][2] = 0;
		enemies[i][3] = 0;
		enemies[i][4] = 0;
		enemies[i][5] = rand() % totalScreens; // RANDOM POSITION: which screen
		t += 1 + rand() % 3;				   // RANDOM TIME: 2-5 s after the previous one
		enemies[i][6] = t;
		enemies[i][7] = 0;
		enemies[i][8] = 0;
	}
}

// puts an enemy into the world at a random spot
void spawnEnemy(float enemies[][9], const int i, const int screen_x, const int cell_size, const int currentScreen)
{
	int type = (int)enemies[i][0];
	float w = enemyW(type);
	float h = enemyH(type);
	enemies[i][8] = 0;

	if (type == 0 || type == 1) // ground enemies
	{
		if (currentScreen == 1)
			enemies[i][1] = 720 + rand() % 250; // right of the pit
		else
			enemies[i][1] = 100 + rand() % 900;

		enemies[i][2] = 10 * cell_size - h; // on the floor
		enemies[i][4] = 0;

		if (type == 0)
			enemies[i][3] = (rand() % 2 == 0) ? 2 : -2; // crawler walks
		else
			enemies[i][3] = 0;
	}
	else // flying insect
	{
		bool fromRight = (rand() % 2 == 0);
		enemies[i][1] = fromRight ? screen_x : -w;
		enemies[i][3] = fromRight ? -3 : 3;
		enemies[i][8] = 120 + rand() % 280; // random flying height
		enemies[i][2] = enemies[i][8];
	}

	enemies[i][7] = 1;
}

void updateEnemies(float enemies[][9], const int eCount, const int currentScreen, const float levelTime,
				   const float player_x, char **lvl, const int colOffset, const int screen_x,
				   const int cell_size, const int height, const int totalWidth)
{
	for (int i = 0; i < eCount; i++)
	{
		if ((int)enemies[i][5] != currentScreen)
			continue; // only enemies on this screen are active

		if (enemies[i][7] == 0) // waiting: spawn when its time has come
		{
			if (levelTime >= enemies[i][6])
				spawnEnemy(enemies, i, screen_x, cell_size, currentScreen);
			continue;
		}
		if (enemies[i][7] != 1)
			continue; // dead

		int type = (int)enemies[i][0];
		float w = enemyW(type);
		float h = enemyH(type);
		float &x = enemies[i][1];
		float &y = enemies[i][2];
		float &vx = enemies[i][3];
		float &vy = enemies[i][4];

		if (type == 0) // SPIKED CRAWLER: walks and turns at edges / walls
		{
			x += vx;
			if (x < 0)
			{
				x = 0;
				vx = -vx;
			}
			if (x + w > screen_x)
			{
				x = screen_x - w;
				vx = -vx;
			}

			float probeX = (vx > 0) ? x + w + 4 : x - 4; // tile just in front
			if (probeX >= 0 && probeX < screen_x)
			{
				int col = (int)probeX / cell_size + colOffset;
				int row = (int)(y + h + 2) / cell_size;
				if (!isSolid(tileAt(lvl, row, col, height, totalWidth)))
					vx = -vx; // no floor ahead: turn around
			}
		}
		else if (type == 1) // BLUE JUMPER: keeps hopping towards Hart
		{
			float oldFeet = y + h;
			x += vx;
			y += vy;
			vy += 1; // gravity

			if (x < 0)
				x = 0;
			if (x + w > screen_x)
				x = screen_x - w;

			int row = (int)(y + h) / cell_size;
			int col = (int)(x + w / 2) / cell_size + colOffset;

			if (vy >= 0 && oldFeet <= row * cell_size && isSolid(tileAt(lvl, row, col, height, totalWidth)))
			{
				y = row * cell_size - h; // landed
				vy = 0;
				vx = 0;
				enemies[i][8] += 1; // wait a little, then hop again
				if (enemies[i][8] > 30)
				{
					enemies[i][8] = 0;
					vy = -14;
					vx = (player_x > x) ? 4 : -4;
				}
			}

			if (y > height * cell_size)
				enemies[i][7] = 2; // fell into the pit
		}
		else // FLYING INSECT: flies across in a wave
		{
			x += vx;
			y = enemies[i][8] + 40 * sin(x * 0.02f);
			if (x < -w - 20 || x > screen_x + 20)
				enemies[i][7] = 2; // left the screen
		}
	}
}

void drawEnemies(RenderWindow &window, float enemies[][9], const int eCount,
				 const int currentScreen, Texture enemyTex[])
{
	Sprite enemySprite;

	for (int i = 0; i < eCount; i++)
	{
		if (enemies[i][7] != 1 || (int)enemies[i][5] != currentScreen)
			continue;

		int type = (int)enemies[i][0];
		Vector2u s = enemyTex[type].getSize();
		if (s.x == 0 || s.y == 0)
			continue; // texture did not load

		float w = enemyW(type);
		float h = enemyH(type);
		float dir = (enemies[i][3] < 0) ? -1 : 1;

		enemySprite.setTexture(enemyTex[type], true);
		enemySprite.setScale(dir * w / s.x, h / s.y); // fit the sprite to the enemy size
		enemySprite.setPosition((dir > 0) ? enemies[i][1] : enemies[i][1] + w, enemies[i][2]);
		window.draw(enemySprite);
	}
}

// enemy dies: add points, crawlers may drop ammo
void killEnemy(float enemies[][9], const int i, int &score, int &magnumAmmo)
{
	enemies[i][7] = 2;
	int type = (int)enemies[i][0];

	if (type == 0)
	{
		score += 50;
		if (rand() % 2 == 0 && magnumAmmo < 10)
			magnumAmmo++; // ammo drop
	}
	else
		score += 75; // blue jumper and insect
}

// ---------------------------------------------------------------------
// WEAPONS
// ---------------------------------------------------------------------

// ----- LASER WHIP -----
void startAttack(const bool attackPressed, bool &attacking, int &attackFrame,
				 Clock &attackClock, const int currentWeapon)
{
	if (attackPressed && !attacking && currentWeapon == 0)
	{
		attacking = true;
		attackFrame = 0;
		attackClock.restart();
	}
}

void updateAttack(bool &attacking, int &attackFrame, Clock &attackClock,
				  const float frameDuration, const int frameCount)
{
	if (!attacking)
		return;

	if (attackClock.getElapsedTime().asSeconds() >= frameDuration)
	{
		attackFrame++;
		attackClock.restart();

		if (attackFrame >= frameCount)
		{
			attacking = false;
			attackFrame = 0;
		}
	}
}

// kills every enemy in front of Hart within "range" pixels (nothing is drawn)
void whipHit(float enemies[][9], const int eCount, const int currentScreen, const float player_x,
			 const float player_y, const bool facingRight, const int PlayerWidth,
			 const float range, int &score, int &magnumAmmo)
{
	float wx = facingRight ? player_x + PlayerWidth : player_x - range;
	float wy = player_y + 20;

	for (int i = 0; i < eCount; i++)
	{
		if (enemies[i][7] != 1 || (int)enemies[i][5] != currentScreen)
			continue;

		int type = (int)enemies[i][0];
		if (overlap(wx, wy, range, 50, enemies[i][1], enemies[i][2], enemyW(type), enemyH(type)))
			killEnemy(enemies, i, score, magnumAmmo);
	}
}

// ----- .44 MAGNUM (10 bullets per level) -----
void fireMagnum(float bullets[][4], const int bCount, const float player_x, const float player_y,
				const bool facingRight, const bool ducking, const int PlayerWidth, int &magnumAmmo)
{
	if (magnumAmmo <= 0)
		return;

	for (int i = 0; i < bCount; i++)
	{
		if (bullets[i][3] == 0) // free slot
		{
			bullets[i][0] = facingRight ? player_x + PlayerWidth : player_x - 14;
			bullets[i][1] = ducking ? player_y + 62 : player_y + 34;
			bullets[i][2] = facingRight ? 1 : -1;
			bullets[i][3] = 1;
			magnumAmmo--;
			return;
		}
	}
}

void updateBullets(float bullets[][4], const int bCount, float enemies[][9], const int eCount,
				   const int currentScreen, const int screen_x, int &score, int &magnumAmmo)
{
	for (int b = 0; b < bCount; b++)
	{
		if (bullets[b][3] == 0)
			continue;

		bullets[b][0] += 12 * bullets[b][2];

		if (bullets[b][0] < 0 || bullets[b][0] > screen_x)
		{
			bullets[b][3] = 0;
			continue;
		}

		for (int e = 0; e < eCount; e++)
		{
			if (enemies[e][7] != 1 || (int)enemies[e][5] != currentScreen)
				continue;

			int type = (int)enemies[e][0];
			if (overlap(bullets[b][0], bullets[b][1], 14, 6, enemies[e][1], enemies[e][2], enemyW(type), enemyH(type)))
			{
				killEnemy(enemies, e, score, magnumAmmo);
				bullets[b][3] = 0;
				break;
			}
		}
	}
}

// ----- GRENADES (3 per level, 40 HP = kills everything in Level 1) -----
void throwGrenade(float grenades[][6], const int gCount, const float player_x, const float player_y,
				  const bool facingRight, const int PlayerWidth, int &grenadeAmmo)
{
	if (grenadeAmmo <= 0)
		return;

	for (int i = 0; i < gCount; i++)
	{
		if (grenades[i][4] == 0) // free slot
		{
			grenades[i][0] = player_x + PlayerWidth / 2;
			grenades[i][1] = player_y + 20;
			grenades[i][2] = facingRight ? 7 : -7;
			grenades[i][3] = -9; // thrown upwards, then falls
			grenades[i][4] = 1;
			grenades[i][5] = 0;
			grenadeAmmo--;
			return;
		}
	}
}

void updateGrenades(float grenades[][6], const int gCount, float enemies[][9], const int eCount,
					const int currentScreen, char **lvl, const int colOffset, const int cell_size,
					const int height, const int totalWidth, const int screen_x,
					int &score, int &magnumAmmo)
{
	for (int g = 0; g < gCount; g++)
	{
		if (grenades[g][4] == 1) // flying
		{
			grenades[g][0] += grenades[g][2];
			grenades[g][3] += 0.5f; // gravity
			grenades[g][1] += grenades[g][3];

			float gx = grenades[g][0];
			float gy = grenades[g][1];

			if (gx < 0 || gx >= screen_x || gy > height * cell_size)
			{
				grenades[g][4] = 0; // left the screen
				continue;
			}

			bool explode = isSolid(tileAt(lvl, (int)gy / cell_size, (int)gx / cell_size + colOffset, height, totalWidth));

			for (int e = 0; e < eCount; e++)
			{
				if (enemies[e][7] != 1 || (int)enemies[e][5] != currentScreen)
					continue;
				int type = (int)enemies[e][0];
				if (overlap(gx - 6, gy - 6, 12, 12, enemies[e][1], enemies[e][2], enemyW(type), enemyH(type)))
					explode = true;
			}

			if (explode)
			{
				grenades[g][4] = 2;
				grenades[g][5] = 0;

				// everything within 120 pixels dies
				for (int e = 0; e < eCount; e++)
				{
					if (enemies[e][7] != 1 || (int)enemies[e][5] != currentScreen)
						continue;
					int type = (int)enemies[e][0];
					float dx = (enemies[e][1] + enemyW(type) / 2) - gx;
					float dy = (enemies[e][2] + enemyH(type) / 2) - gy;
					if (sqrt(dx * dx + dy * dy) < 120)
						killEnemy(enemies, e, score, magnumAmmo);
				}
			}
		}
		else if (grenades[g][4] == 2) // exploding (just a visual effect for 20 frames)
		{
			grenades[g][5]++;
			if (grenades[g][5] >= 20)
				grenades[g][4] = 0;
		}
	}
}

void drawProjectiles(RenderWindow &window, float bullets[][4], const int bCount,
					 float grenades[][6], const int gCount)
{
	RectangleShape bulletShape(Vector2f(14, 6));
	bulletShape.setFillColor(Color::Yellow);

	CircleShape grenadeShape(8);
	grenadeShape.setFillColor(Color(60, 110, 40));

	CircleShape blast(120);
	blast.setOrigin(120, 120);
	blast.setFillColor(Color(255, 140, 0, 130));

	for (int b = 0; b < bCount; b++)
	{
		if (bullets[b][3] == 1)
		{
			bulletShape.setPosition(bullets[b][0], bullets[b][1]);
			window.draw(bulletShape);
		}
	}

	for (int g = 0; g < gCount; g++)
	{
		if (grenades[g][4] == 1)
		{
			grenadeShape.setPosition(grenades[g][0] - 8, grenades[g][1] - 8);
			window.draw(grenadeShape);
		}
		else if (grenades[g][4] == 2)
		{
			blast.setPosition(grenades[g][0], grenades[g][1]);
			window.draw(blast);
		}
	}
}

// ---------------------------------------------------------------------
// PLAYER ANIMATION
// ---------------------------------------------------------------------

// Priority: attacking > ducking > running > standing.
// The sprite is anchored to Hart's FEET and body, so images of different
// size (crouch, whip) still line up with the ground.
void updateAnimation(Sprite &sprite, Texture &standTex, Texture runTex[], Texture whipTex[],
					 Texture &crouchTex, int &frame, Clock &animationClock, const float frameDuration,
					 const bool moving, const bool facingRight, const bool attacking, const int attackFrame,
					 const bool ducking, const float player_x, const float player_y,
					 const int PlayerWidth, const int PlayerHeight)
{
	if (attacking)
	{
		sprite.setTexture(whipTex[attackFrame], true);
	}
	else if (ducking)
	{
		sprite.setTexture(crouchTex, true);
	}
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

	sprite.setOrigin(0.f, 0.f);
	sprite.setScale(facingRight ? 3.f : -3.f, 3.f);

	float h = sprite.getGlobalBounds().height;
	float drawY = player_y + PlayerHeight - h; // feet stay on the ground

	if (facingRight)
		sprite.setPosition(player_x, drawY);
	else
		sprite.setPosition(player_x + PlayerWidth, drawY);
}

// ---------------------------------------------------------------------
// MAIN
// ---------------------------------------------------------------------

int main()
{
	srand((unsigned)time(0)); // different random enemies every run

	// ----- screen and level sizes (local, not global) -----
	const int screen_x = 1136;
	const int screen_y = 896;
	const int cell_size = 64;
	const int height = 14;
	const int screenCols = 18;
	const int totalScreens = 3;
	const int totalWidth = screenCols * totalScreens;

	RenderWindow window(VideoMode(screen_x, screen_y), "VICE: Project Doom", Style::Resize);
	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);
	window.setKeyRepeatEnabled(false);

	// ----- textures: change the file names to match YOUR sprites -----
	Texture bgTex, blockTexture;
	Sprite bgSprite, blockSprite;

	bgTex.loadFromFile("Data/BGL1.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setScale((float)screen_x / bgTex.getSize().x, (float)screen_y / bgTex.getSize().y);

	blockTexture.loadFromFile("Data/block1.png");
	blockSprite.setTexture(blockTexture);

	const int whipFrames = 4;
	Texture standTex, crouchTex;
	Texture runTex[4];
	Texture whipTex[4];
	Texture enemyTex[3];

	standTex.loadFromFile("Data/playerstanding.png");
	crouchTex.loadFromFile("Data/playerCrouch.png");
	for (int i = 0; i < 4; i++)
		runTex[i].loadFromFile("Data/playerRunningRight" + to_string(i + 1) + ".png");
	for (int i = 0; i < 4; i++)
		whipTex[i].loadFromFile("Data/playerWhip" + to_string(i + 1) + ".png");

	enemyTex[0].loadFromFile("files/spikedCrawler.png");
	enemyTex[1].loadFromFile("files/blueJumper.png");
	enemyTex[2].loadFromFile("files/flyingInsect.png");

	// ----- music -----
	Music lvlMusic;
	lvlMusic.openFromFile("Data/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.setLoop(true);
	lvlMusic.play();

	// ----- player data -----
	float player_x = 0;
	float player_y = 0;
	const int PlayerHeight = 96;
	const int PlayerWidth = 64;

	const float gravity = 1;
	const float terminal_Velocity = 20;
	const float jumpSpeed = -20;
	const float horizontalSpeed = 300.f; // pixels per second
	const float climbSpeed = 200.f;
	float velocityY = 0;

	bool onGround = false;
	bool onLadder = false;
	bool ducking = false;
	bool moving = false;
	bool facingRight = true;

	int health = 100;
	int lives = 3;
	int score = 0;
	int currentWeapon = 0; // 0 whip, 1 magnum, 2 grenades
	int magnumAmmo = 10;
	int grenadeAmmo = 3;
	int currentScreen = 0;

	Sprite PlayerSprite;
	PlayerSprite.setTexture(standTex);

	// ----- whip settings -----
	const float whipFrameDuration = 0.08f;
	const int whipActiveFrom = 1; // whip hurts from this frame on
	const float whipRange = 90.f;
	bool attacking = false;
	int attackFrame = 0;

	// ----- clocks -----
	Clock movementClock, animationClock, attackClock, levelClock, invulClock, shieldClock, pickupClock;
	const float animationFrameDuration = 0.15f;
	int frame = 0;

	// ----- health pickup (appears every 25 s, stays 6 s) -----
	bool healthActive = false;
	float healthX = 0;
	float healthY = 0;
	int healthScreen = 0;
	bool shieldOn = false; // 75% less damage for 4 s after a pickup
	RectangleShape healthShape(Vector2f(30, 30));
	healthShape.setFillColor(Color(0, 220, 80));

	// ----- enemies, bullets, grenades -----
	const int enemyCount = 15; // 4 crawlers + 5 jumpers + 6 insects
	const int bulletCount = 5;
	const int grenadeCount = 3;
	float enemies[enemyCount][9];
	float bullets[bulletCount][4] = {0};
	float grenades[grenadeCount][6] = {0};
	initEnemies(enemies, enemyCount, totalScreens);

	// ----- level arrays (pointer to pointers, like your starter code) -----
	char **lvl = new char *[height];
	int **crumble = new int *[height];
	for (int i = 0; i < height; i++)
	{
		lvl[i] = new char[totalWidth];
		crumble[i] = new int[totalWidth];
	}
	initLevel(lvl, crumble, height, totalWidth, screenCols);

	invulClock.restart();
	levelClock.restart();
	pickupClock.restart();

	// =================== GAME LOOP ===================
	while (window.isOpen())
	{
		float deltaTime = movementClock.restart().asSeconds();
		if (deltaTime > 0.05f)
			deltaTime = 0.05f;
		float levelTime = levelClock.getElapsedTime().asSeconds();
		int colOffset = currentScreen * screenCols;

		// ---------- 1. INPUT ----------
		bool jumpPressed = false;
		bool attackPressed = false;
		handleEvents(window, jumpPressed, attackPressed, currentWeapon, attacking);

		handleLadder(lvl, player_x, player_y, velocityY, onLadder, onGround, colOffset, climbSpeed,
					 deltaTime, cell_size, PlayerWidth, PlayerHeight, height, totalWidth);

		bool downHeld = Keyboard::isKeyPressed(Keyboard::Down) || Keyboard::isKeyPressed(Keyboard::S);
		ducking = onGround && !onLadder && downHeld;

		moving = false;
		if (!onLadder && !(attacking && onGround)) // standing still while whipping on the ground
		{
			float speed = ducking ? horizontalSpeed * 0.5f : horizontalSpeed; // crouch-run is slower
			handleMovement(player_x, speed, deltaTime, moving, facingRight);
		}

		// flip screen
		if (checkScreenChange(player_x, currentScreen, totalScreens, PlayerWidth, screen_x))
		{
			for (int b = 0; b < bulletCount; b++)
				bullets[b][3] = 0;
			for (int g = 0; g < grenadeCount; g++)
				grenades[g][4] = 0;
			colOffset = currentScreen * screenCols;
		}

		// ---------- 2. UPDATE ----------
		startAttack(attackPressed, attacking, attackFrame, attackClock, currentWeapon);
		updateAttack(attacking, attackFrame, attackClock, whipFrameDuration, whipFrames);

		if (attackPressed && currentWeapon == 1)
			fireMagnum(bullets, bulletCount, player_x, player_y, facingRight, ducking, PlayerWidth, magnumAmmo);
		if (attackPressed && currentWeapon == 2)
			throwGrenade(grenades, grenadeCount, player_x, player_y, facingRight, PlayerWidth, grenadeAmmo);

		if (!onLadder)
		{
			tryJump(jumpPressed, onGround, onLadder, ducking, velocityY, jumpSpeed);
			player_gravity(lvl, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y,
						   cell_size, PlayerHeight, PlayerWidth, height, totalWidth, colOffset);
		}

		updateCrumble(lvl, crumble, player_x, player_y, onGround, colOffset, cell_size,
					  PlayerWidth, PlayerHeight, height, totalWidth);

		if (attacking && attackFrame >= whipActiveFrom)
			whipHit(enemies, enemyCount, currentScreen, player_x, player_y, facingRight,
					PlayerWidth, whipRange, score, magnumAmmo);

		updateEnemies(enemies, enemyCount, currentScreen, levelTime, player_x, lvl, colOffset,
					  screen_x, cell_size, height, totalWidth);
		updateBullets(bullets, bulletCount, enemies, enemyCount, currentScreen, screen_x, score, magnumAmmo);
		updateGrenades(grenades, grenadeCount, enemies, enemyCount, currentScreen, lvl, colOffset,
					   cell_size, height, totalWidth, screen_x, score, magnumAmmo);

		// ----- enemies hurt Hart on contact (ducking makes him a smaller target) -----
		float bodyY = ducking ? player_y + 48 : player_y;
		float bodyH = ducking ? 48 : PlayerHeight;

		if (shieldOn && shieldClock.getElapsedTime().asSeconds() > 4)
			shieldOn = false;

		if (invulClock.getElapsedTime().asSeconds() > 1.5f)
		{
			for (int e = 0; e < enemyCount; e++)
			{
				if (enemies[e][7] != 1 || (int)enemies[e][5] != currentScreen)
					continue;

				int type = (int)enemies[e][0];
				if (overlap(player_x, bodyY, PlayerWidth, bodyH, enemies[e][1], enemies[e][2], enemyW(type), enemyH(type)))
				{
					health -= shieldOn ? 5 : 20;
					invulClock.restart();
					break;
				}
			}
		}

		// ----- health pickup -----
		if (!healthActive && pickupClock.getElapsedTime().asSeconds() >= 25)
		{
			healthActive = true;
			healthScreen = currentScreen;
			healthX = (currentScreen == 1) ? 720 + rand() % 250 : 100 + rand() % 900; // random spot
			healthY = 10 * cell_size - 30;
			pickupClock.restart();
		}
		else if (healthActive && pickupClock.getElapsedTime().asSeconds() >= 6)
		{
			healthActive = false;
			pickupClock.restart();
		}

		if (healthActive && healthScreen == currentScreen &&
			overlap(player_x, player_y, PlayerWidth, PlayerHeight, healthX, healthY, 30, 30))
		{
			health += 100; // extra HP is allowed to stay above 100
			shieldOn = true;
			shieldClock.restart();
			healthActive = false;
			pickupClock.restart();
		}

		// ----- death: no health or fell into the pit -----
		if (health <= 0 || player_y > screen_y)
		{
			lives--;
			health = 100;
			player_x = 0;
			player_y = 0;
			velocityY = 0;
			onLadder = false;

			if (lives <= 0)
			{
				cout << "GAME OVER. Score: " << score << endl;
				window.close();
			}
		}

		// ----- level clear: reach the right end of the last screen -----
		if (currentScreen == totalScreens - 1 && player_x + PlayerWidth >= screen_x - 2)
		{
			score += 1000;
			if (levelTime < 30)
				score += 1200;
			else if (levelTime < 45)
				score += 1000;
			else if (levelTime < 60)
				score += 500;

			cout << "LEVEL 1 CLEAR! Time: " << levelTime << "s  Score: " << score << endl;
			window.close();
		}

		updateAnimation(PlayerSprite, standTex, runTex, whipTex, crouchTex, frame, animationClock,
						animationFrameDuration, moving, facingRight, attacking, attackFrame, ducking,
						player_x, player_y, PlayerWidth, PlayerHeight);

		// blink while Hart cannot be hurt again
		if (invulClock.getElapsedTime().asSeconds() < 1.5f)
			PlayerSprite.setColor(Color(255, 255, 255, 120));
		else
			PlayerSprite.setColor(Color::White);

		// ---------- 3. DRAW ----------
		window.clear();
		display_level(window, lvl, bgSprite, blockSprite, currentScreen * screenCols, screenCols, height, cell_size);

		if (healthActive && healthScreen == currentScreen)
		{
			healthShape.setPosition(healthX, healthY);
			window.draw(healthShape);
		}

		drawEnemies(window, enemies, enemyCount, currentScreen, enemyTex);
		window.draw(PlayerSprite);
		drawProjectiles(window, bullets, bulletCount, grenades, grenadeCount);
		window.display();

		// simple HUD in the window title (no font file needed)
		string weaponName = (currentWeapon == 0) ? "Whip" : (currentWeapon == 1) ? "Magnum" : "Grenade";
		window.setTitle("HP:" + to_string(health) + "  Lives:" + to_string(lives) + "  Score:" + to_string(score) +
						"  Weapon:" + weaponName + "  Magnum:" + to_string(magnumAmmo) +
						"  Grenades:" + to_string(grenadeAmmo) + "  Screen:" + to_string(currentScreen + 1) + "/3");
	}

	// ----- cleanup -----
	lvlMusic.stop();
	for (int i = 0; i < height; i++)
	{
		delete[] lvl[i];
		delete[] crumble[i];
	}
	delete[] lvl;
	delete[] crumble;

	return 0;
}