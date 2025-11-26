#include <math.h>
#include <string.h>
#include <time.h>
#include <cstdlib>    // for srand, rand
#include <ctime>
#include <GL/glut.h>
#include <cmath>
#include <cstdio>

#define PI 3.14159265358979323846
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define TIMER_PERIOD 25 //how often onTimer() is called (msec)
#define SCALE_SPEED 1.02 //the scale amount applied to the hexagons in every frame
#define HEXAGON_DELAY 1250 //how long between hexagon appearances(msec)
#define NUM_STARS 100

typedef struct {
    float x, y;
    float phase; // for twinkle animation offset
} star_t;

typedef struct {
	float r, g, b;
} color_t;

typedef struct {
	color_t color;
	float scale;
	int missingPart;
} hexagon_t;

typedef struct {
    bool isStarted,
         pause;
} game_control_t;

typedef struct {
	int current,
        max = -1;
} score_t;

typedef struct {
    float x, y, width, height;
    const char* text;
    bool hovered;
    color_t normalColor;
    color_t hoverColor;
} Button;

typedef enum {
    MENU_STATE,
    GAME_STATE,
    PAUSE_STATE,
    GAMEOVER_STATE
} GameState;

GameState currentState = MENU_STATE;

Button startButton;
Button exitButton;
Button playAgainButton;
Button gameOverMenuButton;
int mouseX = 0, mouseY = 0;

score_t score;
game_control_t game;
hexagon_t hexagons[4];
star_t stars[NUM_STARS];
int width, height;
int input = 0;	   //value changes based on player moving (0 --> 5)
int timerCount = 0;

float maxScale; //after this scale, the scale of the hexagons will be initialized to initialScale
float initialScale;
float rotation;	   //rotation of all objects
float scale;	  //scale of the whole screen
float rotateSpeed; //dependent on next 2 vars
float baseRotateSpeed;
bool  isRotatingClockwise;
float speedIncreaseTimer;

void initializeGlobals() {
    input = 0;
    scale = 1;
    score.current = 0;
    timerCount = 0;
    game.isStarted = false;
    game.pause = false;

    // Rotation system
    baseRotateSpeed = 1.5f;
    isRotatingClockwise = rand() % 2 == 0;
    rotateSpeed = isRotatingClockwise ? baseRotateSpeed : -baseRotateSpeed;
    speedIncreaseTimer = 0.0f;
    rotation = 0.0f;

    // Background stars
    srand(time(NULL));
    for (int i = 0; i < NUM_STARS; i++) {
        stars[i].x = ((float)(rand() % WINDOW_WIDTH) - WINDOW_WIDTH / 2);
        stars[i].y = ((float)(rand() % WINDOW_HEIGHT) - WINDOW_HEIGHT / 2);
        stars[i].phase = ((float)(rand() % 1000)) / 1000.0f * PI * 2;
    }

    // Hexagon scaling
    float frameNeeded = HEXAGON_DELAY / TIMER_PERIOD; //1 new hexagon/50 frames
    float scaleMultiplier = powf(SCALE_SPEED, frameNeeded); //how much hexagon grows/50 frames
    float hexagonScales[4];
    hexagonScales[3] = 0.2;
    for (int i = 2; i >= 0; i--)
        hexagonScales[i] = hexagonScales[i + 1] / scaleMultiplier;

    initialScale = hexagonScales[2]; //to line up perfectly in scale with the others after a few frames
    maxScale = hexagonScales[3] * pow(scaleMultiplier, 3);

    for (int i = 0; i < 4; i++) {
        hexagons[i].color = { //bright colors (0.5 ->1)
            rand() % 100 / 200.0f + 0.5f, //r
            rand() % 100 / 200.0f + 0.5f, //g
            rand() % 100 / 200.0f + 0.5f  //b
        };
        hexagons[i].scale = hexagonScales[i];
        hexagons[i].missingPart = rand() % 6;
    }
}
void initButtons() {

    startButton = (Button){
        -100, 50, 200, 60,
        "START GAME",
        false,               //hovered
        {0.2f, 0.2f, 0.6f},  // normal color
        {0.3f, 0.3f, 0.8f}   // hover color
    };

    exitButton = (Button){
        -100, -50, 200, 60,
        "EXIT",
        false,
        {0.6f, 0.2f, 0.2f},
        {0.8f, 0.3f, 0.3f}
    };

     playAgainButton = (Button){
        -120, -20, 240, 60,
        "PLAY AGAIN",
        false,
        {0.2f, 0.6f, 0.2f},
        {0.3f, 0.8f, 0.3f}
    };

    gameOverMenuButton = (Button){
        -120, -100, 240, 60,
        "MAIN MENU",
        false,
        {0.6f, 0.2f, 0.2f},
        {0.8f, 0.3f, 0.3f}
    };
}

//HELPER FUNCTIONS//
void drawCircle(float cx, float cy, float r, int segments = 100) {
    glBegin(GL_POLYGON);
    for (int i = 0; i <= segments; ++i) {
        float theta = 2.0f * PI * float(i) / float(segments);
        glVertex2f(cx + r * cosf(theta), cy + r * sinf(theta));
    }
    glEnd();
}
void drawEllipse(float cx, float cy, float radiusX, float radiusY, int numSegments = 40) {
    glBegin(GL_POLYGON);
    for(int i = 0; i < numSegments; i++) {
        float theta = 2.0f * PI * float(i) / float(numSegments);
        float x = radiusX * cosf(theta);
        float y = radiusY * sinf(theta);
        glVertex2f(cx + x, cy + y);
    }
    glEnd();
}
void drawRotatedEllipse(float cx, float cy, float rx, float ry, float angle, int segments = 40) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < segments; ++i) {
        float theta = 2.0f * PI * i / segments;
        float x = rx * cosf(theta);
        float y = ry * sinf(theta);

        // Rotate (x, y)
        float xr = x * cosf(angle) - y * sinf(angle);
        float yr = x * sinf(angle) + y * cosf(angle);

        glVertex2f(cx + xr, cy + yr);
    }
    glEnd();
}

void drawString(const char* string)
{
	glPushMatrix();
	while (*string)
		glutStrokeCharacter(GLUT_STROKE_ROMAN, *string++);
	glPopMatrix();
}
/////////
//BACKGROUND
void drawGradientBackground()
{
    glBegin(GL_QUADS); //1 shape -> opengl interpolates the colors
    // Top color (dark purple)
    glColor3f(0.1f, 0.0f, 0.2f);
    glVertex2f(-WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);
    glVertex2f(WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);

    // Bottom color (dark blue)
    glColor3f(0.0f, 0.0f, 0.05f);
    glVertex2f(WINDOW_WIDTH / 2, -WINDOW_HEIGHT / 2);
    glVertex2f(-WINDOW_WIDTH / 2, -WINDOW_HEIGHT / 2);
    glEnd();
}

void drawStars()
{
    glPointSize(2.0f); //2 pixels/point
    glBegin(GL_POINTS);
    for (int i = 0; i < NUM_STARS; i++) {
        // Twinkle effect
        float brightness = 0.1f + 0.9f * fabs(sin(timerCount * 0.05f + stars[i].phase));
        glColor4f(brightness, brightness, brightness, 1.0f);

        // Slight movement to simulate drifting
        float driftX = 0.5f * sin(timerCount * 0.01f + stars[i].phase);
        float driftY = 0.5f * cos(timerCount * 0.008f + stars[i].phase);
        glVertex2f(stars[i].x + driftX, stars[i].y + driftY);
    }
    glEnd();
}

void displayBackground()
{
    glClear(GL_COLOR_BUFFER_BIT);
    drawGradientBackground();
    drawStars();
}
/////////////
void displayHexagons()
{
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 6; j++)
		{
			if (j == hexagons[i].missingPart)
				continue;
			glColor3f(hexagons[i].color.r, hexagons[i].color.g, hexagons[i].color.b);
			glPushMatrix();
			glScalef(hexagons[i].scale, hexagons[i].scale, 0);
			glRotatef(j * 60.0 + rotation, 0, 0, 1);//around the Z-axis -> perpendicular to the screen
			glTranslatef(0, -100 * sqrt(3), 0);
			glRectf(-100, 0, 100, -5);
			glPopMatrix();
		}
	}
}
/////////////
void drawAstronaut(float x, float y, float scale) {
    float headRadius = 0.2f * scale;
    float headCenterX = x;
    float headCenterY = y + 0.4f * scale;

    float helmetOuterRadius = headRadius * 1.15f;
    float helmetInnerRadius = headRadius * 1.1f;
    float helmetThickness = helmetOuterRadius - helmetInnerRadius;

    float earLeft[3][2] = {
        {x - headRadius*0.7f, headCenterY + headRadius*0.6f},
        {x - headRadius*0.4f, headCenterY + headRadius*1.3f},
        {x - headRadius*0.05f, headCenterY + headRadius*0.8f}
    };
    float earRight[3][2] = {
        {x + headRadius*0.05f, headCenterY + headRadius*0.8f},
        {x + headRadius*0.4f, headCenterY + headRadius*1.3f},
        {x + headRadius*0.7f, headCenterY + headRadius*0.6f}
    };

    float torsoWidth = headRadius * 1.8f;
    float torsoHeight = headRadius * 2.2f;
    float torsoTop = headCenterY - headRadius * 0.7f;
    float torsoBottom = torsoTop - torsoHeight;
    float torsoCenterY = (torsoTop + torsoBottom) / 2.0f;

    float neckRingTop = torsoTop;
    float neckRingBottom = torsoTop - headRadius * 0.15f;
    float neckRingWidth = headRadius * 1.2f;

    float armRadiusX = headRadius * 0.35f;
    float armRadiusY = headRadius * 0.8f;
    float armCenterY = torsoTop - armRadiusY * 1.0f;
    float armOffsetX = torsoWidth / 2.0f + armRadiusX * 0.7f;

    float legRadiusX = headRadius * 0.4f;
    float legRadiusY = headRadius * 0.6f;
    float legCenterY = torsoBottom - legRadiusY * 0.5f;
    float legOffsetX = torsoWidth * 0.3f;

    float beltHeight = headRadius * 0.15f;
    float beltYTop = torsoTop - torsoHeight * 0.6f;
    float beltYBottom = beltYTop - beltHeight;
    float beltWidth = torsoWidth;

    float backpackWidth = headRadius * 0.8f;
    float backpackHeight = headRadius * 1.0f;
    float backpackX = x - torsoWidth / 2.0f - backpackWidth * 0.3f;
    float backpackY = torsoCenterY;

    glColor3f(0.7f, 0.7f, 0.7f);
    drawEllipse(x - legOffsetX, legCenterY, legRadiusX, legRadiusY);
    drawEllipse(x + legOffsetX, legCenterY, legRadiusX, legRadiusY);

    glColor3f(0.8f, 0.8f, 0.8f);
    glBegin(GL_POLYGON);
        glVertex2f(x - torsoWidth/2.0f, torsoTop);
        glVertex2f(x + torsoWidth/2.0f, torsoTop);
        glVertex2f(x + torsoWidth/2.0f, torsoBottom);
        glVertex2f(x - torsoWidth/2.0f, torsoBottom);
    glEnd();

    glColor3f(0.6f, 0.6f, 0.6f);
    glBegin(GL_LINES);
        glVertex2f(x, torsoTop - torsoHeight*0.1f);
        glVertex2f(x, torsoBottom + torsoHeight*0.1f);
        glVertex2f(x - torsoWidth*0.3f, torsoTop - torsoHeight*0.1f);
        glVertex2f(x + torsoWidth*0.3f, torsoTop - torsoHeight*0.1f);
        float pocketY = (torsoTop + torsoBottom) / 2.0f;
        glVertex2f(x - torsoWidth*0.2f, pocketY);
        glVertex2f(x - torsoWidth*0.4f, pocketY);
        glVertex2f(x + torsoWidth*0.2f, pocketY);
        glVertex2f(x + torsoWidth*0.4f, pocketY);
    glEnd();

    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_POLYGON);
        glVertex2f(x - beltWidth/2.0f, beltYTop);
        glVertex2f(x + beltWidth/2.0f, beltYTop);
        glVertex2f(x + beltWidth/2.0f, beltYBottom);
        glVertex2f(x - beltWidth/2.0f, beltYBottom);
    glEnd();

    glColor3f(0.8f, 0.8f, 0.0f);
    float buckleSize = beltHeight * 0.8f;
    glBegin(GL_POLYGON);
        glVertex2f(x - buckleSize/2.0f, (beltYTop + beltYBottom)/2.0f - buckleSize/2.0f);
        glVertex2f(x + buckleSize/2.0f, (beltYTop + beltYBottom)/2.0f - buckleSize/2.0f);
        glVertex2f(x + buckleSize/2.0f, (beltYTop + beltYBottom)/2.0f + buckleSize/2.0f);
        glVertex2f(x - buckleSize/2.0f, (beltYTop + beltYBottom)/2.0f + buckleSize/2.0f);
    glEnd();

    glColor3f(0.7f, 0.7f, 0.7f);
    float leftArmAngle = -M_PI / 6.0f;
    float rightArmAngle = M_PI / 6.0f;
    drawRotatedEllipse(x - armOffsetX, armCenterY, armRadiusX, armRadiusY, leftArmAngle);
    drawRotatedEllipse(x + armOffsetX, armCenterY, armRadiusX, armRadiusY, rightArmAngle);

    glColor3f(0.5f, 0.5f, 0.5f);
    glBegin(GL_POLYGON);
        glVertex2f(x - neckRingWidth/2.0f, neckRingTop);
        glVertex2f(x + neckRingWidth/2.0f, neckRingTop);
        glVertex2f(x + neckRingWidth/2.0f, neckRingBottom);
        glVertex2f(x - neckRingWidth/2.0f, neckRingBottom);
    glEnd();

    glColor3f(0.3f, 0.3f, 0.3f);
    drawCircle(headCenterX, headCenterY, helmetOuterRadius);

    glColor3f(0.4f, 0.4f, 0.4f);
    drawCircle(headCenterX, headCenterY, helmetInnerRadius - helmetThickness*0.3f);
    for(int i = 0; i < 8; i++) {
        float angle = 2.0f * M_PI * i / 8.0f;
        float bx = headCenterX + helmetOuterRadius * cosf(angle);
        float by = headCenterY + helmetOuterRadius * sinf(angle);
        drawCircle(bx, by, helmetThickness*0.3f, 6);
    }

    glColor3f(0.6f, 0.8f, 0.9f);
    drawCircle(headCenterX, headCenterY, helmetInnerRadius);

    glColor3f(0.9f, 0.7f, 0.5f);
    drawCircle(headCenterX, headCenterY, headRadius*0.9f);

    glBegin(GL_TRIANGLES);
        glVertex2fv(earLeft[0]); glVertex2fv(earLeft[1]); glVertex2fv(earLeft[2]);
        glVertex2fv(earRight[0]); glVertex2fv(earRight[1]); glVertex2fv(earRight[2]);
    glEnd();

    glColor3f(0.0f, 0.0f, 0.0f);
    float eyeRadius = headRadius * 0.08f;
    drawCircle(headCenterX - headRadius*0.25f, headCenterY + headRadius*0.1f, eyeRadius);
    drawCircle(headCenterX + headRadius*0.25f, headCenterY + headRadius*0.1f, eyeRadius);

    glBegin(GL_TRIANGLES);
        glVertex2f(headCenterX, headCenterY);
        glVertex2f(headCenterX - headRadius*0.1f, headCenterY - headRadius*0.1f);
        glVertex2f(headCenterX + headRadius*0.1f, headCenterY - headRadius*0.1f);
    glEnd();
    glBegin(GL_LINES);
        glVertex2f(headCenterX, headCenterY - headRadius*0.1f);
        glVertex2f(headCenterX, headCenterY - headRadius*0.2f);
        glVertex2f(headCenterX, headCenterY - headRadius*0.2f);
        glVertex2f(headCenterX - headRadius*0.15f, headCenterY - headRadius*0.25f);
        glVertex2f(headCenterX, headCenterY - headRadius*0.2f);
        glVertex2f(headCenterX + headRadius*0.15f, headCenterY - headRadius*0.25f);
    glEnd();
}

void displayPlayer(){
    glPushMatrix();
    glRotatef(input * 60.0 + rotation, 0, 0, 1); // rotate around center
    glTranslatef(0, -200, 0); // move outward
    drawAstronaut(0, 0, 40.0f); // scale = 40x
    glPopMatrix();
}
/////////////
void drawButton(Button* button) {
    // Draw button rectangle
    if (button->hovered) {
        glColor3f(button->hoverColor.r, button->hoverColor.g, button->hoverColor.b);
    } else {
        glColor3f(button->normalColor.r, button->normalColor.g, button->normalColor.b);
    }

    glBegin(GL_QUADS);
    glVertex2f(button->x, button->y);
    glVertex2f(button->x + button->width, button->y);
    glVertex2f(button->x + button->width, button->y + button->height);
    glVertex2f(button->x, button->y + button->height);
    glEnd();

    // Draw button text
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(button->x + button->width/2 - strlen(button->text)*5, button->y + button->height/2 - 8, 0);
    glScalef(0.1f, 0.1f, 0.1f);
    drawString(button->text);
    glPopMatrix();
}

/////////////

void displayUI() {
    glPushMatrix();

    if (currentState == GAME_STATE) {
        // ===== IN-GAME UI =====
        glColor3f(1, 1, 1);

        // Pause/Continue text (top-left)
        glTranslatef(-290, 280, 0);
        glScalef(0.1, 0.1, 0);
        drawString(game.pause ? "Space to Continue" : "Space to Pause");

        // Score (top-right)
        glPopMatrix();
        glPushMatrix();
        char scoreStr[50];
        sprintf(scoreStr, "Score: %d", score.current); //formatting
        glTranslatef(230, 280, 0);
        glScalef(0.1, 0.1, 0);
        drawString(scoreStr);

        // Timer (top-middle)
        glPopMatrix();
        glPushMatrix();
        char timerStr[50];
        int totalSeconds = timerCount * TIMER_PERIOD / 1000;
        sprintf(timerStr, "Time: %02d:%02d", totalSeconds / 60, totalSeconds % 60);
        glTranslatef(0, 280, 0);
        glScalef(0.1, 0.1, 0);
        drawString(timerStr);

        // Reset instruction (bottom-right)
        glPopMatrix();
        glPushMatrix();
        glTranslatef(230, -280, 0);
        glScalef(0.1, 0.1, 0);
        drawString("Enter to Menu");
    }
    else if (currentState == MENU_STATE) {
        // ===== MENU UI =====
        // Title
        glColor3f(1.0f, 1.0f, 1.0f);
        glTranslatef(-97, 150, 0);
        glScalef(0.2f, 0.2f, 0.2f);
        drawString("HEXAGON GAME");
        glPopMatrix();
        glPushMatrix();

        // Buttons
        drawButton(&startButton);
        drawButton(&exitButton);

        // High score (if available)
        if (score.max != -1) {
            glColor3f(1.0f, 1.0f, 1.0f);
            glTranslatef(-100, -150, 0);
            glScalef(0.08f, 0.08f, 0.08f);
            char maxScoreStr[50];
            sprintf(maxScoreStr, "High Score: %d", score.max);
            drawString(maxScoreStr);
            glPopMatrix();
            glPushMatrix();
        }

        // Instructions
        glTranslatef(-100, -100, 0);
        glScalef(0.12f, 0.12f, 0.12f);
        drawString("Use arrow keys to rotate");
    }
    else if (currentState == GAMEOVER_STATE) {
    glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
    glRectf(-400, -300, 400, 300);

    // Game Over text
    glColor3f(1.0f, 0.2f, 0.2f);
    glPushMatrix();
    glTranslatef(-100, 200, 0);
    glScalef(0.3f, 0.3f, 0.3f);
    drawString("GAME OVER");
    glPopMatrix();

    // Current Score
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(-100, 120, 0);
    glScalef(0.12f, 0.12f, 0.12f);
    char scoreStr[50];
    sprintf(scoreStr, "YOUR SCORE: %d", score.current);
    drawString(scoreStr);
    glPopMatrix();

    // High Score
    glPushMatrix();
    glTranslatef(-100, 80, 0);
    glScalef(0.12f, 0.12f, 0.12f);
    char highScoreStr[50];
    sprintf(highScoreStr, "HIGH SCORE: %d", score.max);
    drawString(highScoreStr);
    glPopMatrix();

    // Buttons
    drawButton(&playAgainButton);
    drawButton(&gameOverMenuButton);
    }

}
//////////////
void display() {
    glClear(GL_COLOR_BUFFER_BIT); //wipe the screen -> prevents leftover graphics from previous frame
    glLoadIdentity(); //I-matrix -> reset transformations

    displayBackground();

    if (currentState == GAME_STATE) {
        displayHexagons();
        displayPlayer();
    }

    displayUI();
    glutSwapBuffers();
}
////////////

void mouseMotion(int x, int y) {
    // Convert mouse coordinates to our coordinate system
    mouseX = x - width/2;
    mouseY = height/2 - y;

    // Check button hover states
    if (currentState == MENU_STATE) {
        startButton.hovered = //check within button boundaries
            mouseX >= startButton.x &&
            mouseX <= startButton.x + startButton.width &&
            mouseY >= startButton.y &&
            mouseY <= startButton.y + startButton.height;

        exitButton.hovered =
            mouseX >= exitButton.x &&
            mouseX <= exitButton.x + exitButton.width &&
            mouseY >= exitButton.y &&
            mouseY <= exitButton.y + exitButton.height;
    }
    else if(currentState == GAMEOVER_STATE){
            playAgainButton.hovered =
                mouseX >= playAgainButton.x &&
                mouseX <= playAgainButton.x + playAgainButton.width &&
                mouseY >= playAgainButton.y &&
                mouseY <= playAgainButton.y + playAgainButton.height;

            gameOverMenuButton.hovered =
                mouseX >= gameOverMenuButton.x &&
                mouseX <= gameOverMenuButton.x + gameOverMenuButton.width &&
                mouseY >= gameOverMenuButton.y &&
                mouseY <= gameOverMenuButton.y + gameOverMenuButton.height;
    }

    glutPostRedisplay();
}

void mouseClick(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        // Update mouse position for hover checks
        mouseMotion(x, y);

        // Handle clicks based on current game state
        switch (currentState) {
            case MENU_STATE:
                if (startButton.hovered) {
                    currentState = GAME_STATE;
                    game.isStarted = true;
                    initializeGlobals(); //reset game
                } else if (exitButton.hovered) {
                    exit(0);
                }
                break;

            case GAMEOVER_STATE:
                if (playAgainButton.hovered) {
                    currentState = GAME_STATE;
                    game.isStarted = true;
                    initializeGlobals();
                } else if (gameOverMenuButton.hovered) {
                    currentState = MENU_STATE;
                }
                break;

            default:
                break;
        }
    }
}
/////////////
//ENTER, SPACE Keys
void ControllerKeyDown(unsigned char key, int x, int y) {
    if (key == 13) { // ENTER key
        if (currentState == GAME_STATE) {
            currentState = MENU_STATE;
            game.isStarted = false;
        }
    }
    else if (key == 32) { // SPACE key
        if (currentState == GAME_STATE) {
            game.pause = !game.pause; //toggle
        }
    }
}
//Arrow Keys
void SpecialKeyDown(int key, int x, int y)
{
	if (currentState == GAME_STATE && !game.pause)
	{
		switch (key) {
		case GLUT_KEY_LEFT:
			input = (input + 5) % 6;
			break;
		case GLUT_KEY_RIGHT:
			input = (input + 1) % 6;
			break;
		}
	}
}
/////////////

void reshape(int w, int h)
{
	width = w;
	height = h;
	glViewport(0, 0, w, h); //sets full window as rendering area -> (0,0)bottom left corner
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity(); //I matrix -> clean slate
	glOrtho(-w / 2, w / 2, -h / 2, h / 2, -1, 1); //(0,0) center of the screen
	glMatrixMode(GL_MODELVIEW); //used for transformations
	glLoadIdentity();

}

void onTimer(int v) {
    glutTimerFunc(TIMER_PERIOD, onTimer, 0); //repost self to run again

    if (currentState == GAME_STATE && !game.pause) {
        timerCount++;
        float deltaTime = TIMER_PERIOD / 1000.0f; // convert to seconds

        rotation += rotateSpeed;

        //speed increases every 7 seconds
        speedIncreaseTimer += deltaTime;
        if (speedIncreaseTimer >= 7.0f) {
            speedIncreaseTimer = 0.0f;  // reset timer

            baseRotateSpeed *= 2.0f;
            if (baseRotateSpeed > 4.5f) {  // cap at 3x original
                baseRotateSpeed = 4.5f;
            }

            rotateSpeed = isRotatingClockwise ? baseRotateSpeed : -baseRotateSpeed;
        }

        // random direction flips
        if (rand() % 100 < 5) {
            isRotatingClockwise = !isRotatingClockwise;
            rotateSpeed *= -1;   // flip direction
        }

        //collision detection
        for (int i = 0; i < 4; i++) {
            // check proper hexagon to run collision check
            if (hexagons[i].scale > 1.120f && hexagons[i].scale < 1.140f) {
                // calculate angle difference between player and missing part
                float playerAngle = fmod(input * 60.0f + rotation, 360.0f);
                float missingAngle = fmod(hexagons[i].missingPart * 60.0f + rotation, 360.0f);
                float angleDiff = fabs(playerAngle - missingAngle);
                angleDiff = fmin(angleDiff, 360.0f - angleDiff); //e.g.difference between 350� and 10� is 20�, not 340�

                if (angleDiff < 5.0f) { //error tolerance
                    score.current++;
                } else {
                    currentState = GAMEOVER_STATE;
                    if (score.current > score.max) {
                        score.max = score.current;
                    }
                }
            }

            hexagons[i].scale *= SCALE_SPEED;
            if (hexagons[i].scale >= maxScale) {
                hexagons[i].scale = initialScale;
                hexagons[i].missingPart = rand() % 6; // reset missing part
            }
        }

        // random color changes every 25 frames
        if (timerCount % 25 == 0) {
            for (int i = 0; i < 4; i++) {
                hexagons[i].color = {
                    rand() % 100 / 200.0f + 0.5f,
                    rand() % 100 / 200.0f + 0.5f,
                    rand() % 100 / 200.0f + 0.5f
                };
            }
        }
        // random rotation jumps every 50 frames
        else if (timerCount % 50 == 0) {
            int rnd = rand() % 60 - 30;
            if (rnd == 0) rnd = 180;
            rotation += rnd;
        }
    }
    glutPostRedisplay();
}
////////////////

int main(int argc, char *argv[])
{
	initializeGlobals();
    initButtons();
	srand(time(NULL)); //ensures random outcome at each run
	currentState = MENU_STATE;

    glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE); //double buffering -> smoother animation
	glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
	glutCreateWindow("Hexagon Game");

	glutDisplayFunc(display);
	glutReshapeFunc(reshape);

	glutMotionFunc(mouseMotion);
    glutPassiveMotionFunc(mouseMotion); //for hover effect
    glutMouseFunc(mouseClick);

	glutSpecialFunc(SpecialKeyDown);
	glutKeyboardFunc(ControllerKeyDown);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glutTimerFunc(TIMER_PERIOD, onTimer, 0); //for real time updates

	glutMainLoop();
	return 0;
}
