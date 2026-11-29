#define _WIN32_WINNT 0x0500
#include<iostream>
#include<Windows.h>
#include"myconsole.h"
#include"mygraphics.h"
#include<ctime>
#include<cstdlib>

using namespace std;

const int N = 15;
const int CELL = 40;		// size of one square in pixels

// every colour of the game has a number, and typeColour[number] gives the real colour
// 0 to 7 are the types of the board cells, 8 to 11 are extra colours (for lines, texts, special tiles and the message bar)
const int PATH = 0, RED = 1, GREEN = 2, BLUE = 3, YELLOW = 4, YARD = 5, CENTER = 6, STAR = 7;
const int BLACK = 8, WHITE = 9, PURPLE = 10, CYAN = 11;

const int typeColour[12] = {
	RGB(255, 255, 255),		// 0 PATH
	RGB(220, 40, 40),		// 1 RED
	RGB(40, 170, 70),		// 2 GREEN
	RGB(40, 90, 210),		// 3 BLUE
	RGB(255, 215, 0),		// 4 YELLOW
	RGB(255, 255, 255),		// 5 YARD
	RGB(60, 60, 60),		// 6 CENTER
	RGB(255, 235, 140),		// 7 STAR
	RGB(0, 0, 0),			// 8 BLACK
	RGB(255, 255, 255),		// 9 WHITE
	RGB(150, 40, 170),	// 10 PURPLE (special tiles)
	RGB(0, 190, 200) };	// 11 CYAN (message bar when the game is paused)

// players : 0 = red, 1 = green, 2 = yellow, 3 = blue  (clockwise)
const int playerType[4] = { RED, GREEN, YELLOW, BLUE };
const int startIndex[4] = { 0, 13, 26, 39 };	// where each colour enters the path
const int laneStart[4] = { 0, 6, 12, 18 };		// where the lane of each colour starts in lane[][]

// COMMON PATH : the 52 squares in walking order, every square is { row, column }
// path[i][0] = row of square i,  path[i][1] = column of square i
// every colour has 13 squares, red starts at square 0, green at 13, yellow at 26, blue at 39
const int path[52][2] = {
	{ 6, 1 },{ 6, 2 },{ 6, 3 },{ 6, 4 },{ 6, 5 },{ 5, 6 },{ 4, 6 },
	{ 3, 6 },{ 2, 6 },{ 1, 6 },{ 0, 6 },{ 0, 7 },{ 0, 8 },		// red part
	{ 1, 8 },{ 2, 8 },{ 3, 8 },{ 4, 8 },{ 5, 8 },{ 6, 9 },{ 6, 10 },
	{ 6, 11 },{ 6, 12 },{ 6, 13 },{ 6, 14 },{ 7, 14 },{ 8, 14 },		// green part
	{ 8, 13 },{ 8, 12 },{ 8, 11 },{ 8, 10 },{ 8, 9 },{ 9, 8 },{ 10, 8 },
	{ 11, 8 },{ 12, 8 },{ 13, 8 },{ 14, 8 },{ 14, 7 },{ 14, 6 },		// yellow part
	{ 13, 6 },{ 12, 6 },{ 11, 6 },{ 10, 6 },{ 9, 6 },{ 8, 5 },{ 8, 4 },
	{ 8, 3 },{ 8, 2 },{ 8, 1 },{ 8, 0 },{ 7, 0 },{ 6, 0 } };		// blue part

// HOME LANES : 6 squares for every colour (the last one is the centre), every square is { row, column }
// lane[i][0] = row,  lane[i][1] = column.   red : squares 0-5, green : 6-11, yellow : 12-17, blue : 18-23
const int lane[24][2] = {
	{ 7, 1 },{ 7, 2 },{ 7, 3 },{ 7, 4 },{ 7, 5 },{ 7, 6 },		// red
	{ 1, 7 },{ 2, 7 },{ 3, 7 },{ 4, 7 },{ 5, 7 },{ 6, 7 },		// green
	{ 7, 13 },{ 7, 12 },{ 7, 11 },{ 7, 10 },{ 7, 9 },{ 7, 8 },		// yellow
	{ 13, 7 },{ 12, 7 },{ 11, 7 },{ 10, 7 },{ 9, 7 },{ 8, 7 } };		// blue

int board[N][N];		// colour type of every cell
int boardLeft, boardTop;	// where the board starts on the screen

// position of every token:  -1 = in yard, 0 to 50 = on the path,
// 51 to 55 = inside own home lane, 56 = reached the centre (home)
int pos[4][4];

int shield[4][4];		// turns left of the shield of every token (0 = no shield)

// FLAGS : a colour flag becomes true when all 4 tokens of that colour are home
bool flagRed = false, flagGreen = false, flagYellow = false, flagBlue = false;
bool flagZero = false;		// true when the game is over (one colour has won)


bool skip[4] = { false, false, false, false };		// true = this player loses his next turn

// SPECIAL TILES : 4 special tiles on the common path, every tile is { row, column }
// special[k][0] = row of tile k,  special[k][1] = column of tile k
// a tile moves to a new random square of the path after it is used
int special[4][2];
int specialEvent = 0;		// what just happened : 0 = nothing, 1 = teleport, 2 = boost, 3 = shield (shown on the side board)

int playerColour(int p)
{
	return typeColour[playerType[p]];
}

// text colour that can be read on the player's colour
int textColour(int p)
{
	if (p == 2)
		return typeColour[BLACK];		// black on yellow
	return typeColour[WHITE];
}

char turnTxt[4][13] = { "RED    turn", "GREEN  turn", "YELLOW turn", "BLUE   turn" };
char winTxt[4][13] = { "RED    WINS", "GREEN  WINS", "YELLOW WINS", "BLUE   WINS" };
// what the side board says when a special tile was used (event number = ability number)
// eventTxt = big line, eventNote1 and eventNote2 = small lines under it
char eventTxt[7][14] = { "", "TELEPORT !", "BOOST  +2 !", "SHIELD ON !", "BIG JUMP !", "TURN SKIP !", "SKIPPED !" };
char eventNote1[7][20] = { "", "token jumped to a", "all your tokens", "this token is safe", "this token moved", "next turn will be", "this turn is" };
char eventNote2[7][20] = { "", "new random square", "moved 2 steps", "for 2 turns", "1 to 10 steps", "skipped", "skipped" };
char msgTxt[5][20] = { "press d to  roll", "choose token 1-4", "press esc to exit", "(PAUSED)", "turn skipped" };
// colour of the message bar for every message : green = you can roll, blue = choose a token,
// red = game over, cyan = game paused, purple = turn skipped
const int msgColour[5] = { GREEN, BLUE, RED, CYAN, PURPLE };

// which of the 9 spots of the dice have a dot, for numbers 0 to 6
const int diceDots[7][9] = {
	{ 0,0,0, 0,0,0, 0,0,0 },
	{ 0,0,0, 0,1,0, 0,0,0 },
	{ 1,0,0, 0,0,0, 0,0,1 },
	{ 1,0,0, 0,1,0, 0,0,1 },
	{ 1,0,1, 0,0,0, 1,0,1 },
	{ 1,0,1, 0,1,0, 1,0,1 },
	{ 1,0,1, 1,0,1, 1,0,1 } };

// draws the face of the dice (0 = nothing rolled yet)
void drawDice(int number)
{
	if (number == 0)
		return;

	myRect(1020, 480, 1150, 610, typeColour[BLACK], typeColour[WHITE]);

	for (int r = 0; r < 3; r++)
	{
		for (int c = 0; c < 3; c++)
		{
			if (diceDots[number][r * 3 + c] == 1)
			{
				int x = 1030 + c * 40;
				int y = 490 + r * 40;
				myEllipse(x, y, x + 30, y + 30, typeColour[BLACK], typeColour[RED]);
			}
		}
	}
}

void grid()
{
	for (int r = 0; r < N; r++)
	{
		for (int c = 0; c < N; c++)
		{
			if (r <= 5 && c <= 5)
				board[r][c] = RED;
			else if (r <= 5 && c >= 9)
				board[r][c] = GREEN;
			else if (r >= 9 && c <= 5)
				board[r][c] = BLUE;
			else if (r >= 9 && c >= 9)
				board[r][c] = YELLOW;
			else if (r >= 6 && r <= 8 && c >= 6 && c <= 8)
				board[r][c] = CENTER;
			else
				board[r][c] = PATH;
		}
	}

	for (int r = 1; r <= 4; r++)		// smaller white box in the main colour box
	{
		for (int c = 1; c <= 4; c++)
		{
			board[r][c] = YARD;
			board[r][c + 9] = YARD;
			board[r + 9][c] = YARD;
			board[r + 9][c + 9] = YARD;
		}
	}

	for (int i = 1; i <= 5; i++)		// home lanes
	{
		board[7][i] = RED;
		board[i][7] = GREEN;
		board[7][N - i - 1] = YELLOW;
		board[N - 1 - i][7] = BLUE;
	}

	// starting squares, they have the colour of their player
	board[6][1] = RED;
	board[1][8] = GREEN;
	board[8][13] = YELLOW;
	board[13][6] = BLUE;

	// star squares (safe), 8 steps after every starting square
	for (int i = 0; i < 52; i++)
	{
		if (i % 13 == 8)
			board[path[i][0]][path[i][1]] = STAR;
	}
}

// Draws ONE square. (boardLeft, boardTop) is where the board starts on the screen.
void drawCell(int r, int c)
{
	int x = boardLeft + c * CELL;	// column -> x (across)
	int y = boardTop + r * CELL;	// row -> y (down)
	myRect(x, y, x + CELL, y + CELL, typeColour[BLACK], typeColour[board[r][c]]);

	if (board[r][c] == STAR)		// star : two thin bars crossing + a circle in the middle
	{
		myEllipse(x + 3, y + 16, x + CELL - 3, y + CELL - 16, typeColour[BLACK], typeColour[BLACK]);	// horizontal
		myEllipse(x + 16, y + 3, x + CELL - 16, y + CELL - 3, typeColour[BLACK], typeColour[BLACK]);	// vertical
		myEllipse(x + 11, y + 11, x + CELL - 11, y + CELL - 11, typeColour[BLACK], typeColour[RED]);	// centre
	}
}

void drawBoard()
{
	char mark[] = "?";

	for (int r = 0; r < N; r++)
		for (int c = 0; c < N; c++)
			drawCell(r, c);

	for (int k = 0; k < 4; k++)		// the 4 special tiles : purple square with a ? on it
	{
		int x = boardLeft + special[k][1] * CELL;
		int y = boardTop + special[k][0] * CELL;
		myRect(x, y, x + CELL, y + CELL, typeColour[BLACK], typeColour[PURPLE]);
		myDrawTextWithFont(x + 13, y + 9, 22, mark, typeColour[WHITE], typeColour[PURPLE]);
	}
}

void Second_board()		// right side board : turn, dice, messages
{
	myRect(975, 128, 1200, 720, typeColour[BLACK], typeColour[WHITE]);
}

// gives the row and column of token t of player p on the board
void getCell(int p, int t, int& r, int& c)
{
	int s = pos[p][t];

	if (s == -1)		// in the yard
	{
		int r0 = 10, c0 = 10;
		if (p == 0 || p == 1)
			r0 = 1;
		if (p == 0 || p == 3)
			c0 = 1;
		r = r0 + 3 * (t / 2);
		c = c0 + 3 * (t % 2);
	}
	else if (s <= 50)	// on the common path
	{
		int i = (startIndex[p] + s) % 52;
		r = path[i][0];
		c = path[i][1];
	}
	else				// in the home lane (51 = first square of the lane, 56 = centre)
	{
		int i = laneStart[p] + (s - 51);
		r = lane[i][0];
		c = lane[i][1];
	}
}

void InitialiseTokensPositions()
{
	for (int p = 0; p < 4; p++)
	{
		for (int t = 0; t < 4; t++)
		{
			pos[p][t] = -1;
			shield[p][t] = 0;
		}
	}
}

// draws all 16 tokens with their number (1-4) written on them
void drawAllTokens()
{
	for (int p = 0; p < 4; p++)
	{
		for (int t = 0; t < 4; t++)
		{
			int r, c;
			getCell(p, t, r, c);

			char num[2];
			num[0] = '1' + t;
			num[1] = '\0';

			int x = boardLeft + c * CELL;
			int y = boardTop + r * CELL;

			if (shield[p][t] > 0)		// shield ring : a purple circle around the token
				myEllipse(x + 2, y + 2, x + CELL - 2, y + CELL - 2, typeColour[BLACK], typeColour[PURPLE]);

			myEllipse(x + 5, y + 5, x + CELL - 5, y + CELL - 5, typeColour[BLACK], playerColour(p));		// token thora bara
			myDrawTextWithFont(x + 14, y + 8, 22, num, textColour(p), playerColour(p));		// number bara aur clear
		}
	}
}

// repaints EVERYTHING on the screen (board, title, side board, turn, dice, messages)
// side board : what the special tile did (the event number is the ability number)
void drawEvent()
{
	if (specialEvent == 0)
		return;

	myDrawTextWithFont(985, 300, 20, eventTxt[specialEvent], typeColour[WHITE], typeColour[PURPLE]);
	myDrawTextWithFont(985, 335, 16, eventNote1[specialEvent], typeColour[BLACK], typeColour[WHITE]);
	myDrawTextWithFont(985, 358, 16, eventNote2[specialEvent], typeColour[BLACK], typeColour[WHITE]);
}

// bar under the board : 1 = press d to roll, 2 = choose token, 3 = game over, 4 = paused, 5 = turn skipped
void drawMessage(int message)
{
	char help1[] = "press p again";
	char help2[] = "to resume";

	int back = typeColour[msgColour[message - 1]];		// colour of the bar
	int front = typeColour[WHITE];                        // colour of the letters
	if (message == 4)
		front = typeColour[BLACK];                        // black letters can be read on cyan

	myRect(370, 722, 970, 800, typeColour[BLACK], back);		// the bar also wipes the old message
	myDrawTextWithFont(380, 725, 56, msgTxt[message - 1], front, back);

	if (message == 4)		// paused : small help text next to (PAUSED)
	{
		myDrawTextWithFont(620, 727, 28, help1, front, back);
		myDrawTextWithFont(620, 755, 28, help2, front, back);
	}
}

// repaints EVERYTHING on the screen (board, title, side board, turn, dice, messages)
void drawScreen(int player, int diceNumber, int message)
{
	char title[] = "LUDO";
	char esc[] = "ESC = exit game";
	char skipNote[] = "TURN SKIPPED";
	char extraNote[] = "6 = EXTRA TURN";

	drawBoard();
	drawAllTokens();
	myDrawTextWithFont(boardLeft, boardTop - 30, 20, title, typeColour[WHITE], typeColour[BLACK]);
	Second_board();
	myDrawTextWithFont(985, 140, 40, turnTxt[player], textColour(player), playerColour(player));
	drawDice(diceNumber);
	myDrawTextWithFont(985, 650, 20, esc, typeColour[BLACK], typeColour[WHITE]);

	if (message == 5)            // this turn is skipped
		myDrawTextWithFont(985, 195, 24, skipNote, typeColour[WHITE], typeColour[PURPLE]);
	else if (diceNumber == 6)	// a 6 gives an extra turn
		myDrawTextWithFont(985, 195, 24, extraNote, typeColour[WHITE], typeColour[PURPLE]);

	drawEvent();
	drawMessage(message);

	if (message == 3)
		myDrawTextWithFont(985, 240, 30, winTxt[player], textColour(player), playerColour(player));
}

// can token t of player p move with this dice number
bool canMove(int p, int t, int diceNumber)
{
	if (pos[p][t] == -1)
		return diceNumber == 6;		// only a 6 brings a token out of the yard
	if (pos[p][t] + diceNumber > 56)
		return false;				// exact number needed to reach home
	return true;
}

// ---------- MENU, RULES, PAUSE and LEADERBOARD screens ----------
// these screens use only myRect and myDrawTextWithFont
// IMPORTANT : myDrawTextWithFont shows garbage if a text has 20 or more letters,
// so every text of this game has 18 letters or less

// paints the black background of the pages (this also wipes the old game screen)
void clearScreen()
{
	myRect(0, 0, 1400, 900, typeColour[BLACK], typeColour[BLACK]);
}

// empty page : big grey panel, purple title bar with the title, 4 colour squares
void drawPage(char title[])
{
	clearScreen();

	myRect(175, 75, 1175, 775, typeColour[WHITE], typeColour[CENTER]);		// panel
	myRect(175, 75, 1175, 165, typeColour[WHITE], typeColour[PURPLE]);		// title bar
	myDrawTextWithFont(215, 90, 56, title, typeColour[WHITE], typeColour[PURPLE]);

	for (int i = 0; i < 4; i++)		// red, green, yellow, blue squares
		myRect(955 + i * 50, 100, 995 + i * 50, 140, typeColour[BLACK], playerColour(i));
}

// green button at the bottom of the panel, its text tells what ESC does
void drawButton(char text[])
{
	myRect(305, 690, 1045, 746, typeColour[BLACK], typeColour[GREEN]);
	myDrawTextWithFont(580, 700, 32, text, typeColour[WHITE], typeColour[GREEN]);
}

// waits until ESC is pressed
void waitForEsc()
{
	while (CheckKeyPressed() != 0)		// throw away old key presses
	{
	}

	int key = 0;
	while (key != ESCKEY)
	{
		key = CheckKeyPressed();
		Sleep(50);
	}
}

// main menu (M), ESC goes back to the game
void showMenu()
{
	char title[] = "MAIN MENU";
	char back[] = "ESC = back to game";
	char keyTxt[6][4] = { "D", "1-4", "P", "R", "M", "ESC" };
	char descTxt[6][20] = { "roll the dice", "choose a token", "pause / resume", "rules", "this menu", "exit (in the game)" };

	drawPage(title);

	for (int i = 0; i < 6; i++)
	{
		int y = 200 + i * 70;
		myRect(300, y, 420, y + 50, typeColour[BLACK], typeColour[YELLOW]);		// key box
		myDrawTextWithFont(325, y + 8, 30, keyTxt[i], typeColour[BLACK], typeColour[YELLOW]);
		myDrawTextWithFont(470, y + 8, 30, descTxt[i], typeColour[WHITE], typeColour[CENTER]);
	}

	drawButton(back);
	waitForEsc();
	clearScreen();		// the page is gone, the game can be painted again
}

// rules screen (R) : left side = rules, right side = powers of the ? tile
void showRules()
{
	char title[] = "RULES";
	char back[] = "ESC = back to game";
	char heading[] = "? TILE POWERS";
	char leftTxt[8][20] = {
		"D = roll the dice",
		"6 brings token out",
		"1-4 = choose token",
		"6 = roll again",
		"Exact roll to home",
		"White square kills",
		"Colour/star = safe",
		"All 4 home = WIN" };
	char rightTxt[5][20] = {
		"Teleport: new spot",
		"Boost: all +2",
		"Shield: 2 turns",
		"Big jump: 1 to 10",
		"Skip: lose a turn" };
	char keyTxt[3][12] = { "P = pause", "M = menu", "R = rules" };

	drawPage(title);

	for (int i = 0; i < 8; i++)
		myDrawTextWithFont(235, 200 + i * 55, 30, leftTxt[i], typeColour[WHITE], typeColour[CENTER]);

	myDrawTextWithFont(715, 200, 30, heading, typeColour[YELLOW], typeColour[CENTER]);
	for (int i = 0; i < 5; i++)
		myDrawTextWithFont(715, 255 + i * 55, 30, rightTxt[i], typeColour[WHITE], typeColour[CENTER]);

	for (int i = 0; i < 3; i++)
		myDrawTextWithFont(715 + i * 140, 585, 26, keyTxt[i], typeColour[YELLOW], typeColour[CENTER]);

	drawButton(back);
	waitForEsc();
	clearScreen();		// the page is gone, the game can be painted again
}

// pause (P) : the screen stays the same, only the bottom message changes, P again continues
void pauseGame(int player, int diceNumber)
{
	drawScreen(player, diceNumber, 4);

	while (CheckKeyPressed() != 0)		// throw away old key presses
	{
	}

	int key = 0;
	while (key != 'p' && key != 'P')
	{
		key = CheckKeyPressed();
		Sleep(50);
	}
}

// game over screen : winner and ranking of the 4 players
void showLeaderboard()
{
	char title[] = "LEADERBOARD";
	char congrats[] = "CONGRATULATIONS !";
	char note[] = "points = steps";
	char back[] = "ESC = exit game";
	char colourName[4][7] = { "RED", "GREEN", "YELLOW", "BLUE" };
	char rankTxt[4][4] = { "1st", "2nd", "3rd", "4th" };

	// the winner is the colour whose flag is true
	int winner = 0;
	if (flagGreen == true)
		winner = 1;
	if (flagYellow == true)
		winner = 2;
	if (flagBlue == true)
		winner = 3;

	// points of a player = steps of his 4 tokens (token in yard = 0, token at home = 57)
	int points[4];
	for (int p = 0; p < 4; p++)
	{
		points[p] = 0;
		for (int t = 0; t < 4; t++)
			points[p] = points[p] + pos[p][t] + 1;
	}

	// order[0] = best player, order[3] = worst player (bubble sort)
	int order[4] = { 0, 1, 2, 3 };
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3 - i; j++)
		{
			if (points[order[j]] < points[order[j + 1]])
			{
				int temp = order[j];
				order[j] = order[j + 1];
				order[j + 1] = temp;
			}
		}
	}

	drawPage(title);
	myDrawTextWithFont(560, 185, 40, congrats, typeColour[YELLOW], typeColour[CENTER]);
	myDrawTextWithFont(595, 245, 40, winTxt[winner], textColour(winner), playerColour(winner));

	for (int i = 0; i < 4; i++)		// one coloured row for every rank
	{
		int p = order[i];
		int y = 320 + i * 80;

		char pointsTxt[4];		// the 3 digits of the points : hundreds, tens, ones
		pointsTxt[0] = '0' + points[p] / 100;
		pointsTxt[1] = '0' + points[p] / 10 % 10;
		pointsTxt[2] = '0' + points[p] % 10;
		pointsTxt[3] = '\0';

		myRect(275, y, 1075, y + 60, typeColour[BLACK], playerColour(p));
		myDrawTextWithFont(310, y + 12, 30, rankTxt[i], textColour(p), playerColour(p));
		myDrawTextWithFont(450, y + 12, 30, colourName[p], textColour(p), playerColour(p));
		myDrawTextWithFont(900, y + 12, 30, pointsTxt, textColour(p), playerColour(p));
	}

	myDrawTextWithFont(560, 640, 20, note, typeColour[WHITE], typeColour[CENTER]);
	drawButton(back);
	waitForEsc();
}

// waits for ONE key press (uses CheckKeyPressed() of myconsole.h, it gives 0 if no key was pressed)
// old key presses are thrown away first, and while waiting the whole screen is
// repainted every 2 seconds so it comes back if the window was minimised or covered
int getKey(int player, int diceNumber, int message)
{
	int count = 0;
	int key = 0;

	while (CheckKeyPressed() != 0)		// throw away old key presses
	{
	}

	while (key == 0)
	{
		key = CheckKeyPressed();

		if (key == 0)
		{
			Sleep(200);
			count++;

			if (count % 10 == 0)
				drawScreen(player, diceNumber, message);
		}
		else if (key == 'p' || key == 'P')		// pause
		{
			pauseGame(player, diceNumber);
			key = 0;
			drawScreen(player, diceNumber, message);
		}
		else if (key == 'm' || key == 'M')		// main menu
		{
			showMenu();
			key = 0;
			drawScreen(player, diceNumber, message);
		}
		else if (key == 'r' || key == 'R')		// rules
		{
			showRules();
			key = 0;
			drawScreen(player, diceNumber, message);
		}
	}

	return key;
}

// waits for d, returns the dice number (1 to 6), or 0 if escape was pressed
int rollDice(int player, int diceNumber)
{
	int key = 0;

	while (key != 'd' && key != 'D' && key != ESCKEY)
		key = getKey(player, diceNumber, 1);

	if (key == ESCKEY)
		return 0;

	return rand() % 6 + 1;
}

// waits for a token key (1-4) that can really move, returns 0 to 3, or -1 if escape was pressed
int chooseToken(int player, int diceNumber)
{
	while (true)
	{
		int key = getKey(player, diceNumber, 2);

		if (key == ESCKEY)
			return -1;

		if (key >= '1' && key <= '4' && canMove(player, key - '1', diceNumber) == true)
			return key - '1';
	}
}

// ---------- SOUNDS (Beep( frequency, time in milliseconds )) ----------

// a token came out of the yard
void playOutSound()
{
	Beep(784, 150);
}

// a token was killed and went back to the yard
void playLoseSound()
{
	Beep(400, 150);
	Beep(300, 150);
	Beep(200, 300);
}

// a player won the game
void playWinSound()
{
	Beep(523, 200);
	Beep(659, 200);
	Beep(784, 200);
	Beep(1047, 500);
}

// sends opponent tokens back to their yard if they are on the same square
// a square with a colour or a star is safe, only a plain white PATH square can kill
// a token with a shield can not be killed
void capture(int p, int t)
{
	if (pos[p][t] < 0 || pos[p][t] > 50)
		return;

	int r, c;
	getCell(p, t, r, c);

	if (board[r][c] != PATH)
		return;

	for (int q = 0; q < 4; q++)
	{
		if (q != p)
		{
			for (int k = 0; k < 4; k++)
			{
				if (pos[q][k] >= 0 && pos[q][k] <= 50 && shield[q][k] == 0)	// shielded token can not be killed
				{
					int r2, c2;
					getCell(q, k, r2, c2);

					if (r2 == r && c2 == c)
					{
						pos[q][k] = -1;
						playLoseSound();
					}
				}
			}
		}
	}
}

// puts special tile k on a new random square of the path
// the square must not already have a special tile
void newSpecial(int k)
{
	bool ok = false;

	while (ok == false)
	{
		int i = rand() % 52;		// a random square of the path
		ok = true;

		for (int j = 0; j < 4; j++)
		{
			if (special[j][0] == path[i][0] && special[j][1] == path[i][1])
				ok = false;
		}

		if (ok == true)
		{
			special[k][0] = path[i][0];
			special[k][1] = path[i][1];
		}
	}
}

void InitialiseSpecials()
{
	for (int k = 0; k < 4; k++)
	{
		special[k][0] = -1;
		special[k][1] = -1;
	}

	for (int k = 0; k < 4; k++)
		newSpecial(k);
}

// ability 1 : the token jumps to a new random square of the path
// (0 to 50 only, so it never goes to a yard and never reaches home directly)
void teleport(int p, int t)
{
	specialEvent = 1;

	int newPos = rand() % 51;		// 0 to 50 are the squares of the path

	while (newPos == pos[p][t])
		newPos = rand() % 51;

	pos[p][t] = newPos;
	capture(p, t);
}

// ability 2 : every token of player p that is out of the yard moves 2 steps forward
void boost(int p)
{
	specialEvent = 2;

	for (int t = 0; t < 4; t++)
	{
		if (pos[p][t] >= 0 && pos[p][t] < 56)
		{
			pos[p][t] += 2;

			if (pos[p][t] > 56)		// can not go past home
				pos[p][t] = 56;

			capture(p, t);
		}
	}
}

// ability 3 : the token gets a shield for 2 turns
void giveShield(int p, int t)
{
	specialEvent = 3;
	shield[p][t] = 2;
}

// called at the start of every turn of player p, shields of p lose one turn
void reduceShield(int p)
{
	for (int t = 0; t < 4; t++)
	{
		if (shield[p][t] > 0)
			shield[p][t]--;
	}
}

// ability 4 : only this token jumps 1 to 10 steps forward (can not go past home)
void bigJump(int p, int t)
{
	specialEvent = 4;

	pos[p][t] += rand() % 10 + 1;

	if (pos[p][t] > 56)
		pos[p][t] = 56;

	capture(p, t);
}

// ability 5 : player p loses his next turn (main() checks the skip flag)
void skipTurn(int p)
{
	specialEvent = 5;
	skip[p] = true;
}

// gives the number of the special tile under token t of player p (-1 = no tile)
int specialUnder(int p, int t)
{
	if (pos[p][t] < 0 || pos[p][t] > 50)		// only the path has special tiles
		return -1;

	int r, c;
	getCell(p, t, r, c);

	for (int k = 0; k < 4; k++)
	{
		if (special[k][0] == r && special[k][1] == c)
			return k;
	}

	return -1;
}

// if token t of player p is standing on a special tile, it gets one random ability
// a teleport can land on ANOTHER special tile, then the loop runs again and that tile is used too
void useSpecial(int p, int t)
{
	int k = specialUnder(p, t);

	while (k != -1)
	{
		newSpecial(k);		// the used tile comes back on a new place

		int ability = rand() % 5;		// 0 = teleport, 1 = boost, 2 = shield, 3 = big jump, 4 = skip turn

		if (ability == 0)
			teleport(p, t);
		else if (ability == 1)
			boost(p);
		else if (ability == 2)
			giveShield(p, t);
		else if (ability == 3)
			bigJump(p, t);
		else
			skipTurn(p);

		if (ability == 0)
			k = specialUnder(p, t);		// teleport : look at the new square
		else
			k = -1;                        // other abilities : finished
	}
}

void moveToken(int p, int t, int diceNumber)
{
	if (pos[p][t] == -1)
	{
		pos[p][t] = 0;
		playOutSound();
	}
	else
		pos[p][t] += diceNumber;

	capture(p, t);
	useSpecial(p, t);
}

bool hasWon(int p)
{
	for (int t = 0; t < 4; t++)
	{
		if (pos[p][t] != 56)
			return false;
	}
	return true;
}

int main()
{

	// 1. Maximize the console window, then give Windows a moment to finish
	ShowWindow(GetConsoleWindow(), SW_MAXIMIZE);
	Sleep(500);
	// 2. Find the drawing area size and centre the board in it
	RECT area;
	GetClientRect(GetConsoleWindow(), &area);
	boardLeft = (area.right - N * CELL) / 2;
	boardTop = (area.bottom - N * CELL) / 2;
	// 3. Build the board
	int player = 0;
	int diceNumber = 0;		// 0 = nothing rolled yet
	int message = 1;
	bool game = true;
	srand(time(0));
	grid();
	InitialiseTokensPositions();
	InitialiseSpecials();

	showMenu();		// the game starts with the main menu, ESC starts the game

	while (game == true)
	{
		if (skip[player] == true)		// a special tile took this turn away
		{
			skip[player] = false;
			reduceShield(player);
			diceNumber = 0;
			specialEvent = 6;
			message = 5;
			drawScreen(player, diceNumber, message);
			Sleep(1500);
			specialEvent = 0;
			player = (player + 1) % 4;
			continue;
		}

		message = 1;
		drawScreen(player, diceNumber, message);

		int roll = rollDice(player, diceNumber);

		if (roll == 0)		// escape pressed
		{
			game = false;
			break;
		}

		diceNumber = roll;
		specialEvent = 0;		// forget the message of the last turn
		reduceShield(player);	// shields of this player get older by one turn
		drawScreen(player, diceNumber, message);

		int movable = 0, last = 0;
		for (int t = 0; t < 4; t++)
		{
			if (canMove(player, t, diceNumber) == true)
			{
				movable++;
				last = t;
			}
		}

		if (movable > 0)
		{
			int choice = last;	// only one possible token so no need to ask

			if (movable > 1)
			{
				message = 2;
				drawScreen(player, diceNumber, message);
				choice = chooseToken(player, diceNumber);

				if (choice == -1)		// escape pressed
				{
					game = false;
					break;
				}
			}

			moveToken(player, choice, diceNumber);

			flagRed = hasWon(0);
			flagGreen = hasWon(1);
			flagYellow = hasWon(2);
			flagBlue = hasWon(3);
			flagZero = flagRed || flagGreen || flagYellow || flagBlue;

			if (flagZero == true)
			{
				game = false;
				message = 3;
			}

			drawScreen(player, diceNumber, message);
		}
		else
		{
			Sleep(800);		// no move possible, let the player see the dice
		}

		if (game == true && diceNumber != 6)	// a 6 gives another turn
			player = (player + 1) % 4;
	}

	if (flagZero == true)		// game over : leaderboard, ESC closes the program
	{
		playWinSound();
		Sleep(1500);		// let the player see the last move
		showLeaderboard();
	}

	return 0;
}