#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

int screen_x = 1024;
int screen_y = 768;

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
			if (ev.key.code == Keyboard::Up || ev.key.code == Keyboard::W) 
				jumpPressed = true;
			if (ev.key.code == Keyboard::Space)
			  attackPressed = true;
			if (ev.key.code == Keyboard::M)
			  crouchPressed = true;  	
		}
	}
}

void handleMovement(float &player_x, const float speed, const float deltaTime, bool &moving, bool &facingRight,
					const int PlayerWidth){
	moving = false;

	if (Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A)){
		player_x -= speed * deltaTime;
		moving = true;
		facingRight = false;
	}
	else if (Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D)){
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
					const int cell_size, const int Pheight, const int Pwidth, const int height, const int width){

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
	RenderWindow window(VideoMode(screen_x, screen_y), "VICE: Project Doom", Style::Resize);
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
        string path = "Data/bgL1Scr" + to_string(i) + ".png";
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
					   cell_size, PlayerHeight, PlayerWidth, height, width);
		updateAnimation(PlayerSprite, standTex, crouchTex, runTex, whipTex, frame, animationClock,
						animationFrameDuration, moving, facingRight, attacking, attackFrame, crouching, player_x, player_y, PlayerWidth );
		
		float levelTime = levelClock.getElapsedTime(). asSeconds();
	    updateCrawler(crawlerX, crawlerY, crawlerBaseY, crawlerVX, crawlerVY,crawlerTime, crawlerActive, CCount, levelTime, screen_x);
		
		PlayerSprite.setPosition(player_x, player_y);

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
        
		


		window.display();
	}

	// cleanup
	//lvlMusic.stop();
	for (int i = 0; i < height; i++)
		delete[] lvl[i];
	delete[] lvl;

	return 0;
}