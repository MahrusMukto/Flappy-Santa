
#include <stdint.h>

#define MAX_X 160
#define MAX_Y 120
#define YSHIFT 8

#define GAP 60
#define SPACING 75
#define GRAVITY 3
#define JUMP_POWER 3
#define MAX_FALL_SPEED 2
#define CHIMNEY_SPEED 2
#define FRAME_DELAY 180000

#define SANTA_WIDTH 10
#define SANTA_HEIGHT 18
#define GROUND 115

#define SKY     0x1927
#define WHITE   0xFFFF
#define RED     0xD1E6
#define BLACK   0x1082
#define SKIN    0xF674
#define GOLD    0xFE68
#define BROWN   0x8A26

typedef uint16_t pixel_t;

volatile pixel_t *pVGA =
    (pixel_t *)0x08000000;

volatile uint32_t *pKEY =
    (uint32_t *)0xFF200050;

volatile uint32_t *pHEX03 =
    (uint32_t *)0xFF200020;

volatile uint32_t *pHEX45 =
    (uint32_t *)0xFF200030;

pixel_t frame[MAX_Y][MAX_X];
pixel_t previousFrame[MAX_Y][MAX_X];

const uint8_t digits[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

const uint8_t font[10][5] = {
    {7,5,5,5,7},
    {2,6,2,2,7},
    {7,1,7,4,7},
    {7,1,7,1,7},
    {5,5,7,1,1},
    {7,4,7,1,7},
    {7,4,7,5,7},
    {7,1,1,1,1},
    {7,5,7,5,7},
    {7,5,7,1,7}
};

const uint8_t letters[26][5] = {
    {2,5,7,5,5},
    {6,5,6,5,6},
    {7,4,4,4,7},
    {6,5,5,5,6},
    {7,4,6,4,7},
    {7,4,6,4,4},
    {7,4,5,5,7},
    {5,5,7,5,5},
    {7,2,2,2,7},
    {1,1,1,5,7},
    {5,5,6,5,5},
    {4,4,4,4,7},
    {5,7,7,5,5},
    {5,7,7,7,5},
    {7,5,5,5,7},
    {7,5,7,4,4},
    {7,5,5,7,1},
    {6,5,6,5,5},
    {7,4,7,1,7},
    {7,2,2,2,2},
    {5,5,5,5,7},
    {5,5,5,5,2},
    {5,5,7,7,5},
    {5,5,2,5,5},
    {5,5,2,2,2},
    {7,1,2,4,7}
};

void drawPixel(int y, int x, pixel_t colour)
{
    if (x >= 0 && x < MAX_X &&
        y >= 0 && y < MAX_Y)
    {
        frame[y][x] = colour;
    }
}

void box(int x, int y, int w, int h, pixel_t c)
{
    for (int j = y; j < y + h; j++)
    {
        for (int i = x; i < x + w; i++)
        {
            drawPixel(j, i, c);
        }
    }
}

void drawBackground(void)
{
    box(0, 0, MAX_X, MAX_Y, SKY);

    for (int i = 0; i < 40; i++)
    {
        int x = (i * 47 + 7) % 160;
        int y = (i * 31 + 3) % 114;

        box(x, y, 1, 1, WHITE);
    }

    box(0, GROUND, 160, 5, WHITE);
}

void drawSanta(int x, int y)
{
    box(x + 2, y,      4, 2, RED);
    box(x,     y + 2,  8, 2, RED);
    box(x,     y + 4,  8, 2, WHITE);
    box(x + 2, y + 6,  6, 2, SKIN);
    box(x + 2, y + 8,  6, 4, WHITE);
    box(x,     y + 12, 10, 6, RED);
    box(x,     y + 14, 10, 2, BLACK);
    box(x + 4, y + 14,  2, 2, GOLD);
}

void drawChimney(int x, int gapY)
{
    box(x, 0, 12, gapY, BROWN);
    box(x - 1, gapY - 2, 14, 2, WHITE);

    box(x, gapY + GAP, 12,
        GROUND - gapY - GAP, BROWN);

    box(x - 1, gapY + GAP, 14, 2, WHITE);
}

void drawCharacter(int x, int y, char c,
                   int scale, pixel_t colour)
{
    const uint8_t *pattern;

    if (c >= '0' && c <= '9')
        pattern = font[c - '0'];
    else if (c >= 'A' && c <= 'Z')
        pattern = letters[c - 'A'];
    else
        return;

    for (int row = 0; row < 5; row++)
    {
        for (int col = 0; col < 3; col++)
        {
            if (pattern[row] & (1 << (2 - col)))
            {
                box(x + col * scale,
                    y + row * scale,
                    scale, scale, colour);
            }
        }
    }
}

void drawText(int x, int y, const char *text,
              int scale, pixel_t colour)
{
    while (*text)
    {
        drawCharacter(x, y, *text, scale, colour);

        x += 4 * scale;
        text++;
    }
}

void drawCenteredText(int y, const char *text,
                      int scale, pixel_t colour)
{
    int length = 0;

    while (text[length])
        length++;

    int width = (4 * length - 1) * scale;
    int x = (MAX_X - width) / 2;

    drawText(x, y, text, scale, colour);
}

void drawNumber(int x, int y, int number,
                int scale, pixel_t colour)
{
    number %= 1000;

    drawCharacter(x, y,
                  '0' + number / 100,
                  scale, colour);

    drawCharacter(x + 4 * scale, y,
                  '0' + (number / 10) % 10,
                  scale, colour);

    drawCharacter(x + 8 * scale, y,
                  '0' + number % 10,
                  scale, colour);
}

void drawCenteredNumber(int y, int number,
                        int scale, pixel_t colour)
{
    int width = 11 * scale;
    int x = (MAX_X - width) / 2;

    drawNumber(x, y, number, scale, colour);
}

void displayScore(int score, int highScore)
{
    score %= 1000;
    highScore %= 1000;

    *pHEX03 =
        digits[score % 10] |
        ((uint32_t)digits[(score / 10) % 10] << 8) |
        ((uint32_t)digits[score / 100] << 16);

    *pHEX45 =
        digits[highScore % 10] |
        ((uint32_t)digits[(highScore / 10) % 10] << 8);
}

void drawScore(int score, int highScore)
{
    box(2, 2, 28, 20, BLACK);
    box(130, 2, 28, 20, BLACK);

    drawText(7, 4, "SCORE", 1, WHITE);
    drawText(136, 4, "BEST", 1, GOLD);

    drawNumber(5, 10, score, 2, WHITE);
    drawNumber(133, 10, highScore, 2, GOLD);
}

int checkCollision(int x, int y,
                   int chimneyX[], int gapY[])
{
    if (y + SANTA_HEIGHT >= GROUND)
    {
        return 1;
    }

    for (int i = 0; i < 3; i++)
    {
        int left = chimneyX[i] - 1;
        int right = chimneyX[i] + 13;

        if (x + SANTA_WIDTH > left &&
            x < right)
        {
            if (y < gapY[i] ||
                y + SANTA_HEIGHT > gapY[i] + GAP)
            {
                return 1;
            }
        }
    }

    return 0;
}

void drawGameOver(int score, int highScore)
{
    box(26, 20, 108, 80, WHITE);
    box(28, 22, 104, 76, BLACK);

    drawCenteredText(28, "GAME OVER", 2, RED);

    drawCenteredText(43, "SCORE", 1, WHITE);
    drawCenteredNumber(51, score, 3, WHITE);

    drawCenteredText(71, "BEST", 1, GOLD);
    drawCenteredNumber(78, highScore, 2, GOLD);

    drawCenteredText(91, "KEY1 RESTART", 1, WHITE);
}

void renderFrame(int firstFrame)
{
    for (int y = 0; y < MAX_Y; y++)
    {
        for (int x = 0; x < MAX_X; x++)
        {
            if (firstFrame ||
                frame[y][x] != previousFrame[y][x])
            {
                pVGA[(y << YSHIFT) + x] = frame[y][x];
                previousFrame[y][x] = frame[y][x];
            }
        }
    }
}

int main(void)
{
    int highScore = 0;
    int firstFrame = 1;

    uint32_t seed = 12345;

    while (1)
    {
        int santaX = 35;
        int santaY = 49;
        int velocity = 0;
        int gravityCounter = 0;

        int score = 0;
        int gameOver = 0;
        int started = 0;

        int chimneyX[3] = {
            83,
            83 + SPACING,
            83 + 2 * SPACING
        };

        int gapY[3] = {20, 35, 15};
        int passed[3] = {0, 0, 0};

        int previousKeys = *pKEY;

        displayScore(score, highScore);

        while (!gameOver)
        {
            int keys = *pKEY;

            if ((keys & 1) && !(previousKeys & 1))
            {
                started = 1;
                velocity = -JUMP_POWER;
                gravityCounter = 0;
            }

            previousKeys = keys;

            if (started)
            {
                gravityCounter++;

                if (gravityCounter >= GRAVITY)
                {
                    velocity++;
                    gravityCounter = 0;
                }

                if (velocity > MAX_FALL_SPEED)
                {
                    velocity = MAX_FALL_SPEED;
                }

                santaY += velocity;

                if (santaY < 0)
                {
                    santaY = 0;
                    velocity = 0;
                    gravityCounter = 0;
                }

                if (santaY + SANTA_HEIGHT >= GROUND)
                {
                    santaY = GROUND - SANTA_HEIGHT;
                }

                for (int i = 0; i < 3; i++)
                {
                    chimneyX[i] -= CHIMNEY_SPEED;

                    if (chimneyX[i] < -14)
                    {
                        chimneyX[i] += 3 * SPACING;

                        seed = seed * 1664525u +
                               1013904223u;

                        gapY[i] = 10 + (seed % 31);
                        passed[i] = 0;
                    }
                }

                gameOver = checkCollision(
                    santaX, santaY,
                    chimneyX, gapY
                );

                if (!gameOver)
                {
                    for (int i = 0; i < 3; i++)
                    {
                        if (!passed[i] &&
                            chimneyX[i] + 13 <= santaX)
                        {
                            passed[i] = 1;
                            score++;

                            if (score > highScore)
                            {
                                highScore = score;
                            }

                            displayScore(score, highScore);
                        }
                    }
                }
            }

            drawBackground();

            for (int i = 0; i < 3; i++)
            {
                drawChimney(chimneyX[i], gapY[i]);
            }

            drawSanta(santaX, santaY);
            drawScore(score, highScore);

            if (!started)
            {
                box(39, 101, 82, 9, BLACK);
                drawCenteredText(103, "PRESS KEY0", 1, WHITE);
            }

            if (gameOver)
            {
                drawGameOver(score, highScore);
            }

            renderFrame(firstFrame);
            firstFrame = 0;

            for (volatile int i = 0; i < FRAME_DELAY; i++)
            {
            }
        }

        while (*pKEY & 2)
        {
        }

        while (!(*pKEY & 2))
        {
        }

        while (*pKEY & 2)
        {
        }
    }

    return 0;
}
