#include <iostream>
#include <string>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

int screen_x = 1136;
int screen_y = 896;

// LEVEL
void initLevel(char **lvl, const int height, const int width)
{
	for (int i = 0; i < height; i++)
		for (int j = 0; j < width; j++)
			lvl[i][j] = ' ';

	for (int j = 0; j < 6; j++)
		lvl[10][j] = '#'; 

	for (int j = 7; j < 12; j++)
		lvl[12][j] = '#';
	for (int j = 13; j < 18; j++)
		lvl[10][j] = '#';
    
    for(int i = 3; i < 9 ; i++)
	    lvl[i][15] = 'L';
}

void display_level(RenderWindow &window, char **lvl, Sprite &bgSprite, Sprite &blockSprite,
				   const int height, const int width, const int cell_size)
{
	window.draw(bgSprite);

	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			if (lvl[i][j] == '#')
			{
				blockSprite.setPosition(j * cell_size, i * cell_size);
				window.draw(blockSprite); // was commented out before
			}
			if(lvl[i][j] == 'L'){
				//ladderSprite.setPsition(j * cell_size, i * cell_size);
				//window.draw(ladderSprite);
			}
		}
	}
}

// Safe tile check: returns true only if (row, col) is inside the grid AND solid.
bool isSolid(char **lvl, int row, int col, const int height, const int width)
{
	if (row < 0 || row >= height || col < 0 || col >= width)
		return false;
	return lvl[row][col] == '#';
}

// INPUT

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

			if (ev.key.code == Keyboard::Up || ev.key.code == Keyboard::W) 
				jumpPressed = true;
			if (ev.key.code == Keyboard::Space)
			  attackPressed = true;
			if (ev.key.code == Keyboard::M)
			  crouchPressed = true;  	
		}
	}
}

// Held keys: left / right. Uses deltaTime so speed is the same on any PC.
void handleMovement(float &player_x, const float speed, const float deltaTime,
					bool &moving, bool &facingRight,
					const int PlayerWidth)
{
	moving = false;

	if (Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A))
	{
		player_x -= speed * deltaTime;
		moving = true;
		facingRight = false;
	}
	else if (Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D)){
		player_x += speed * deltaTime;
		moving = true;
		facingRight = true;
	}

	// keep the player inside the screen
	if (player_x < 0)
		player_x = 0;
	if (player_x + PlayerWidth > screen_x)
		player_x = screen_x - PlayerWidth;
}
// JUMP + GRAVITY
// Only starts a jump; gravity function does the actual movement.
void tryJump(bool jumpPressed, bool &onGround, float &velocityY, const float jumpSpeed)
{
	if (jumpPressed && onGround)
	{
		velocityY = jumpSpeed; // negative = upward
		onGround = false;
	}
}
void tryCrouch(bool crouchPressed, bool &onGround, float &player_x)
{
	if (crouchPressed && onGround)
	{
	
	}
}

void player_gravity(char **lvl, float &velocityY, bool &onGround, const float gravity,
					const float terminal_Velocity, const float player_x, float &player_y,
					const int cell_size, const int Pheight, const int Pwidth,
					const int height, const int width)
{
	float newY = player_y + velocityY;

	// Only check the floor when moving down (or standing still)
	if (velocityY >= 0)
	{
		int feetRow = (int)(newY + Pheight) / cell_size;
		int leftCol = (int)(player_x) / cell_size;
		int midCol = (int)(player_x + Pwidth / 2) / cell_size;
		int rightCol = (int)(player_x + Pwidth - 1) / cell_size;

		if (isSolid(lvl, feetRow, leftCol, height, width) ||
			isSolid(lvl, feetRow, midCol, height, width) ||
			isSolid(lvl, feetRow, rightCol, height, width))
		{
			// land exactly on top of the tile (no floating gap)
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
void updateAnimation(Sprite &sprite, Texture &standTex, Texture runTex[], Texture whipTex[], int &frame,
					 Clock &animationClock, const float frameDuration,
					 bool moving, bool facingRight, bool attacking, int attackFrame, float player_x, float player_y, int playerWidth){
    if(attacking)
	   sprite.setTexture(whipTex[attackFrame], true);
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

	// Flip: a negative scale mirrors the sprite around its origin.
	// Setting origin to the texture width keeps it from jumping sideways.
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

int main()
{
	RenderWindow window(VideoMode(screen_x, screen_y), "VICE: Project Doom", Style::Resize);
	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);

	// level specifics
	const int cell_size = 64;
	const int height = 14;
	const int width = 18;

	// background and block
	Texture bgTex, blockTexture, ladderTex;
	Sprite bgSprite, blockSprite, ladderSprite;

	bgTex.loadFromFile("Data/bg_level1.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setScale((float)screen_x / bgTex.getSize().x, (float)screen_y / bgTex.getSize().y);

    blockTexture.loadFromFile("Data/girder.png");
	blockSprite.setTexture(blockTexture);

	ladderTex.loadFromFile("Assets/Sprites/ladder.png");
	ladderSprite.setTexture(ladderTex);

	// music
	Music lvlMusic;
	lvlMusic.openFromFile("Data/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.setLoop(true);
	lvlMusic.play();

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
	const bool ShowHitBox = true;
	float velocityY = 0;
	bool onGround = false;
	bool moving = false;
	bool facingRight = true;

	// animation data: load every texture ONCE here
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
	
	Texture enemy1Tex;	
    enemy1Tex.loadFromFile("Data/enemy1.jpeg");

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

	// create level array
	char **lvl = new char *[height];
	for (int i = 0; i < height; i++)
		lvl[i] = new char[width];
	initLevel(lvl, height, width);

	// main loop: input -> update -> draw
	while (window.isOpen())
	{
		float deltaTime = movementClock.restart().asSeconds();
		if (deltaTime > 0.05f)
			deltaTime = 0.05f;

		// 1. INPUT
		bool jumpPressed = false;
		bool attackPressed = false;
		bool crouchPressed = false;
		handleEvents(window, jumpPressed, attackPressed, crouchPressed);
		handleMovement(player_x, horizontalSpeed, deltaTime, moving, facingRight, PlayerWidth);

		if(attacking && onGround)
		    moving = false;
        else 
		    handleMovement(player_x, horizontalSpeed, deltaTime, moving, facingRight, PlayerWidth);

		// 2. UPDATE
		startAttack(attackPressed, attacking, attackFrame, attackClock, currentWeapon);
		updateAttack(attacking, attackFrame, attackClock, whipFrameDuration, whipFrames);
		tryJump(jumpPressed, onGround, velocityY, jumpSpeed);
		tryCrouch(crouchPressed, onGround, player_x);

		player_gravity(lvl, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y,
					   cell_size, PlayerHeight, PlayerWidth, height, width);
		updateAnimation(PlayerSprite, standTex, runTex, whipTex, frame, animationClock,
						animationFrameDuration, moving, facingRight, attacking, attackFrame, player_x, player_y, PlayerWidth );
		PlayerSprite.setPosition(player_x, player_y);

		// 3. DRAW
		window.clear();
		display_level(window, lvl, bgSprite, blockSprite, height, width, cell_size);
		window.draw(PlayerSprite);
        
		


		window.display();
	}

	// cleanup
	//lvlMusic.stop();
	for (int i = 0; i < height; i++)
		delete[] lvl[i];
	delete[] lvl;

	return 0;
}