#define _WIN32_WINNT 0x0500
#include<iostream>
#include<Windows.h>
#include"myconsole.h"
#include"mygraphics.h"
#include<ctime>
#include<cstdlib>

using namespace std;

/*
=====================================================================
 WORK FLOW OF THE WHOLE PROGRAM  (the code below is arranged in this order)
=====================================================================
 STEP 1  : Constants and global variables (colours, paths, tokens, flags)
 STEP 2  : Game setup functions (build board, put tokens in yards, place special tiles)
 STEP 3  : Position helper (getCell : token -> row and column)
 STEP 4  : Drawing functions (dice, board, tokens, side board, messages, full screen)
 STEP 5  : Rules of the game (canMove, capture, special tile powers, moveToken, win check)
 STEP 6  : Leaderboard records (who has how many tokens home, and who got there first)
 STEP 7  : Extra screens (menu, rules, pause, leaderboard)
 STEP 8  : Keyboard input (getKey, rollDice, chooseToken)
 STEP 9  : Sounds
 STEP 10 : main() : setup -> menu -> turn loop -> game over

 TURN FLOW inside main() :
   skipped turn?  ->  show screen  ->  roll dice (D)  ->  find movable tokens
   ->  choose token (1-4) if more than one  ->  move token (capture + special tile)
   ->  check win  ->  next player (a 6 gives another turn)

 KEYS : D = roll, 1-4 = choose token, P = pause, M = menu, R = rules,
		L = leaderboard, ESC = exit
=====================================================================
*/

// =====================================================================
// STEP 1 : CONSTANTS AND GLOBAL VARIABLES
// =====================================================================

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
	RGB(150, 40, 170),		// 10 PURPLE (special tiles)
	RGB(0, 190, 200) };		// 11 CYAN (message bar when the game is paused)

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

// position of every token : -1 = in yard, 0 to 50 = on the path,
// 51 to 55 = inside own home lane, 56 = reached the centre (home)
int tokenPos[4][4];

int shield[4][4];		// turns left of the shield of every token (0 = no shield)

// FLAGS : a colour flag becomes true when all 4 tokens of that colour are home
bool flagRed = false, flagGreen = false, flagYellow = false, flagBlue = false;
bool flagGameOver = false;		// true when the game is over (one colour has won)

bool skipNextTurn[4] = { false, false, false, false };		// true = this player loses his next turn
bool killHappened = false;		// true when the last move killed an opponent token (the killer gets an extra turn)
bool homeReached = false;		// true when the last move brought a token home (the player gets an extra turn)

// SPECIAL TILES : 4 special tiles on the common path, every tile is { row, column }
// special[tile][0] = row of the tile,  special[tile][1] = column of the tile
// a tile moves to a new random square of the path after it is used
int special[4][2];
int specialEvent = 0;		// what just happened : 0 = nothing, 1 = teleport, 2 = boost, 3 = shield ... (shown on the side board)

// LEADERBOARD RECORDS (see STEP 6)
int moveCounter = 0;			// number of token moves made so far in the game (works like a clock)
int homeCount[4];				// how many tokens of every player are home
int homeTime[4][4];				// homeTime[player][n] = moveCounter when the (n+1)th token of that player reached home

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

// colour of player (used for tokens, turn text, leaderboard rows)
int playerColour(int player)
{
	return typeColour[playerType[player]];
}

// text colour that can be read on the player's colour (black on yellow, white on the rest)
int textColour(int player)
{
	if (player == 2)
		return typeColour[BLACK];
	return typeColour[WHITE];
}

// =====================================================================
// STEP 2 : GAME SETUP FUNCTIONS
// =====================================================================

// fills board[][] : colour boxes, white yards, home lanes, start squares and star squares
void grid()
{
	for (int row = 0; row < N; row++)
	{
		for (int col = 0; col < N; col++)
		{
			if (row <= 5 && col <= 5)
				board[row][col] = RED;
			else if (row <= 5 && col >= 9)
				board[row][col] = GREEN;
			else if (row >= 9 && col <= 5)
				board[row][col] = BLUE;
			else if (row >= 9 && col >= 9)
				board[row][col] = YELLOW;
			else if (row >= 6 && row <= 8 && col >= 6 && col <= 8)
				board[row][col] = CENTER;
			else
				board[row][col] = PATH;
		}
	}

	for (int row = 1; row <= 4; row++)		// smaller white box in the main colour box
	{
		for (int col = 1; col <= 4; col++)
		{
			board[row][col] = YARD;
			board[row][col + 9] = YARD;
			board[row + 9][col] = YARD;
			board[row + 9][col + 9] = YARD;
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

// puts all 16 tokens in their yards, removes all shields, clears the leaderboard records
void InitialiseTokensPositions()
{
	for (int player = 0; player < 4; player++)
	{
		for (int token = 0; token < 4; token++)
		{
			tokenPos[player][token] = -1;
			shield[player][token] = 0;
			homeTime[player][token] = 0;
		}
		homeCount[player] = 0;
	}
}

// puts special tile number "tile" on a new random square of the path
// the square must not already have a special tile
void newSpecial(int tile)
{
	bool ok = false;

	while (ok == false)
	{
		int squareNumber = rand() % 52;		// a random square of the path
		ok = true;

		for (int otherTile = 0; otherTile < 4; otherTile++)
		{
			if (special[otherTile][0] == path[squareNumber][0] && special[otherTile][1] == path[squareNumber][1])
				ok = false;
		}

		if (ok == true)
		{
			special[tile][0] = path[squareNumber][0];
			special[tile][1] = path[squareNumber][1];
		}
	}
}

// places the first 4 special tiles on the path
void InitialiseSpecials()
{
	for (int tile = 0; tile < 4; tile++)
	{
		special[tile][0] = -1;
		special[tile][1] = -1;
	}

	for (int tile = 0; tile < 4; tile++)
		newSpecial(tile);
}

// =====================================================================
// STEP 3 : POSITION HELPER
// =====================================================================

// gives the row and column on the board of token "token" of player "player"
void getCell(int player, int token, int& row, int& col)
{
	int steps = tokenPos[player][token];

	if (steps == -1)		// in the yard
	{
		int yardRow = 10, yardCol = 10;
		if (player == 0 || player == 1)
			yardRow = 1;
		if (player == 0 || player == 3)
			yardCol = 1;
		row = yardRow + 3 * (token / 2);
		col = yardCol + 3 * (token % 2);
	}
	else if (steps <= 50)	// on the common path
	{
		int squareNumber = (startIndex[player] + steps) % 52;
		row = path[squareNumber][0];
		col = path[squareNumber][1];
	}
	else				// in the home lane (51 = first square of the lane, 56 = centre)
	{
		int laneSquare = laneStart[player] + (steps - 51);
		row = lane[laneSquare][0];
		col = lane[laneSquare][1];
	}
}

// =====================================================================
// STEP 4 : DRAWING FUNCTIONS
// (the screen is repainted only when something changed, so it does not blink)
// =====================================================================

// draws the face of the dice (0 = nothing rolled yet)
void drawDice(int number)
{
	if (number == 0)
		return;

	myRect(1020, 480, 1150, 610, typeColour[BLACK], typeColour[WHITE]);

	for (int row = 0; row < 3; row++)
	{
		for (int col = 0; col < 3; col++)
		{
			if (diceDots[number][row * 3 + col] == 1)
			{
				int x = 1030 + col * 40;
				int y = 490 + row * 40;
				myEllipse(x, y, x + 30, y + 30, typeColour[BLACK], typeColour[RED]);
			}
		}
	}
}

// draws ONE square. (boardLeft, boardTop) is where the board starts on the screen.
void drawCell(int row, int col)
{
	int x = boardLeft + col * CELL;	// column -> x (across)
	int y = boardTop + row * CELL;	// row -> y (down)
	myRect(x, y, x + CELL, y + CELL, typeColour[BLACK], typeColour[board[row][col]]);

	if (board[row][col] == STAR)		// star : two thin bars crossing + a circle in the middle
	{
		myEllipse(x + 3, y + 16, x + CELL - 3, y + CELL - 16, typeColour[BLACK], typeColour[BLACK]);	// horizontal
		myEllipse(x + 16, y + 3, x + CELL - 16, y + CELL - 3, typeColour[BLACK], typeColour[BLACK]);	// vertical
		myEllipse(x + 11, y + 11, x + CELL - 11, y + CELL - 11, typeColour[BLACK], typeColour[RED]);	// centre
	}
}

// draws all 225 squares and then the 4 special tiles on top
void drawBoard()
{
	char mark[] = "?";

	for (int row = 0; row < N; row++)
		for (int col = 0; col < N; col++)
			drawCell(row, col);

	for (int tile = 0; tile < 4; tile++)		// the 4 special tiles : purple square with a ? on it
	{
		int x = boardLeft + special[tile][1] * CELL;
		int y = boardTop + special[tile][0] * CELL;
		myRect(x, y, x + CELL, y + CELL, typeColour[BLACK], typeColour[PURPLE]);
		myDrawTextWithFont(x + 13, y + 9, 22, mark, typeColour[WHITE], typeColour[PURPLE]);
	}
}

// right side board : white panel for turn, dice, messages
void Second_board()
{
	myRect(975, 128, 1200, 720, typeColour[BLACK], typeColour[WHITE]);
}

// draws all 16 tokens with their number (1-4) written on them
void drawAllTokens()
{
	for (int player = 0; player < 4; player++)
	{
		for (int token = 0; token < 4; token++)
		{
			int row, col;
			getCell(player, token, row, col);

			char number[2];
			number[0] = '1' + token;
			number[1] = '\0';

			int x = boardLeft + col * CELL;
			int y = boardTop + row * CELL;

			if (shield[player][token] > 0)		// shield ring : a purple circle around the token
				myEllipse(x + 2, y + 2, x + CELL - 2, y + CELL - 2, typeColour[BLACK], typeColour[PURPLE]);

			myEllipse(x + 5, y + 5, x + CELL - 5, y + CELL - 5, typeColour[BLACK], playerColour(player));		// token
			myDrawTextWithFont(x + 14, y + 8, 22, number, textColour(player), playerColour(player));			// token number
		}
	}
}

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

	int backColour = typeColour[msgColour[message - 1]];		// colour of the bar
	int frontColour = typeColour[WHITE];						// colour of the letters
	if (message == 4)
		frontColour = typeColour[BLACK];						// black letters can be read on cyan

	myRect(370, 722, 970, 800, typeColour[BLACK], backColour);		// the bar also wipes the old message
	myDrawTextWithFont(380, 725, 56, msgTxt[message - 1], frontColour, backColour);

	if (message == 4)		// paused : small help text next to (PAUSED)
	{
		myDrawTextWithFont(620, 727, 28, help1, frontColour, backColour);
		myDrawTextWithFont(620, 755, 28, help2, frontColour, backColour);
	}
}

// repaints EVERYTHING on the screen (board, title, side board, turn, dice, messages)
// it is called only when something changed (new turn, dice rolled, token moved, window came back)
void drawScreen(int player, int diceNumber, int message)
{
	char title[] = "LUDO";
	char esc[] = "ESC = exit game";
	char skipNote[] = "TURN SKIPPED";
	char extraNote[] = "6 = EXTRA TURN";
	char killNote[] = "KILL = EXTRA TURN";
	char homeNote[] = "HOME = EXTRA TURN";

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
	else if (killHappened == true)	// a kill gives an extra turn
		myDrawTextWithFont(985, 195, 20, killNote, typeColour[WHITE], typeColour[PURPLE]);
	else if (homeReached == true)	// a token reaching home gives an extra turn
		myDrawTextWithFont(985, 195, 20, homeNote, typeColour[WHITE], typeColour[PURPLE]);

	drawEvent();
	drawMessage(message);

	if (message == 3)
		myDrawTextWithFont(985, 240, 30, winTxt[player], textColour(player), playerColour(player));
}

// =====================================================================
// STEP 5 : RULES OF THE GAME
// =====================================================================

// can token "token" of player "player" move with this dice number
bool canMove(int player, int token, int diceNumber)
{
	if (tokenPos[player][token] == -1)
		return diceNumber == 6;		// only a 6 brings a token out of the yard
	if (tokenPos[player][token] + diceNumber > 56)
		return false;				// exact number needed to reach home
	return true;
}

// sends opponent tokens back to their yard if they are on the same square
// a square with a colour or a star is safe, only a plain white PATH square can kill
// a token with a shield can not be killed
void capture(int player, int token)
{
	if (tokenPos[player][token] < 0 || tokenPos[player][token] > 50)
		return;

	int row, col;
	getCell(player, token, row, col);

	if (board[row][col] != PATH)
		return;

	for (int otherPlayer = 0; otherPlayer < 4; otherPlayer++)
	{
		if (otherPlayer != player)
		{
			for (int otherToken = 0; otherToken < 4; otherToken++)
			{
				if (tokenPos[otherPlayer][otherToken] >= 0 && tokenPos[otherPlayer][otherToken] <= 50 && shield[otherPlayer][otherToken] == 0)
				{
					int otherRow, otherCol;
					getCell(otherPlayer, otherToken, otherRow, otherCol);

					if (otherRow == row && otherCol == col)
					{
						tokenPos[otherPlayer][otherToken] = -1;
						killHappened = true;		// the killer will get an extra turn
						Beep(400, 150);		// lose sound
						Beep(300, 150);
						Beep(200, 300);
					}
				}
			}
		}
	}
}

// ability 1 : the token jumps to a new random square of the path
// (0 to 50 only, so it never goes to a yard and never reaches home directly)
void teleport(int player, int token)
{
	specialEvent = 1;

	int newPos = rand() % 51;		// 0 to 50 are the squares of the path

	while (newPos == tokenPos[player][token])
		newPos = rand() % 51;

	tokenPos[player][token] = newPos;
	capture(player, token);
}

// ability 2 : every token of this player that is out of the yard moves 2 steps forward
void boost(int player)
{
	specialEvent = 2;

	for (int token = 0; token < 4; token++)
	{
		if (tokenPos[player][token] >= 0 && tokenPos[player][token] < 56)
		{
			tokenPos[player][token] += 2;

			if (tokenPos[player][token] > 56)		// can not go past home
				tokenPos[player][token] = 56;

			capture(player, token);
		}
	}
}

// ability 3 : the token gets a shield for 2 turns
void giveShield(int player, int token)
{
	specialEvent = 3;
	shield[player][token] = 2;
}

// called at the start of every turn of this player, his shields lose one turn
void reduceShield(int player)
{
	for (int token = 0; token < 4; token++)
	{
		if (shield[player][token] > 0)
			shield[player][token]--;
	}
}

// ability 4 : only this token jumps 1 to 10 steps forward (can not go past home)
void bigJump(int player, int token)
{
	specialEvent = 4;

	tokenPos[player][token] += rand() % 10 + 1;

	if (tokenPos[player][token] > 56)
		tokenPos[player][token] = 56;

	capture(player, token);
}

// ability 5 : this player loses his next turn (main() checks the skip flag)
void skipTurn(int player)
{
	specialEvent = 5;
	skipNextTurn[player] = true;
}

// gives the number of the special tile under the token (-1 = no tile)
int specialUnder(int player, int token)
{
	if (tokenPos[player][token] < 0 || tokenPos[player][token] > 50)		// only the path has special tiles
		return -1;

	int row, col;
	getCell(player, token, row, col);

	for (int tile = 0; tile < 4; tile++)
	{
		if (special[tile][0] == row && special[tile][1] == col)
			return tile;
	}

	return -1;
}

// if the token is standing on a special tile, it gets one random ability
// a teleport can land on ANOTHER special tile, then the loop runs again and that tile is used too
void useSpecial(int player, int token)
{
	int tile = specialUnder(player, token);

	while (tile != -1)
	{
		newSpecial(tile);		// the used tile comes back on a new place

		int ability = rand() % 5;		// 0 = teleport, 1 = boost, 2 = shield, 3 = big jump, 4 = skip turn

		if (ability == 0)
			teleport(player, token);
		else if (ability == 1)
			boost(player);
		else if (ability == 2)
			giveShield(player, token);
		else if (ability == 3)
			bigJump(player, token);
		else
			skipTurn(player);

		if (ability == 0)
			tile = specialUnder(player, token);		// teleport : look at the new square
		else
			tile = -1;								// other abilities : finished
	}
}

// =====================================================================
// STEP 6 : LEADERBOARD RECORDS
// the leaderboard is ordered by : 1) tokens at home  2) who got that many home FIRST
// 3) if nobody has a token home yet, total steps of all tokens
// =====================================================================

// after a move : notes the moment when a player gets a new token home
void updateHomeRecord(int player)
{
	int homeNow = 0;		// tokens of this player at home right now

	for (int token = 0; token < 4; token++)
	{
		if (tokenPos[player][token] == 56)
			homeNow++;
	}

	while (homeCount[player] < homeNow)		// a new token reached home (boost can bring more than one)
	{
		homeTime[player][homeCount[player]] = moveCounter;
		homeCount[player]++;
	}
}

// total steps of the 4 tokens of a player (token in yard = 0, token at home = 57)
int totalSteps(int player)
{
	int steps = 0;

	for (int token = 0; token < 4; token++)
		steps = steps + tokenPos[player][token] + 1;

	return steps;
}

// true if player "first" must be above player "second" in the leaderboard
bool isBetter(int first, int second)
{
	if (homeCount[first] != homeCount[second])
		return homeCount[first] > homeCount[second];		// more tokens at home is better

	if (homeCount[first] > 0)		// same number at home : the one who got there earlier is better
		return homeTime[first][homeCount[first] - 1] < homeTime[second][homeCount[second] - 1];

	return totalSteps(first) > totalSteps(second);		// nobody has a token home : more steps is better
}

// moves token "token" of player "player" by the dice number, then handles kill, special tile and leaderboard record
void moveToken(int player, int token, int diceNumber)
{
	if (tokenPos[player][token] == -1)
	{
		tokenPos[player][token] = 0;
		Beep(784, 150);		// out of the yard sound
	}
	else
		tokenPos[player][token] += diceNumber;

	moveCounter++;
	capture(player, token);
	useSpecial(player, token);
	updateHomeRecord(player);
}

// true when all 4 tokens of the player are at home
bool hasWon(int player)
{
	for (int token = 0; token < 4; token++)
	{
		if (tokenPos[player][token] != 56)
			return false;
	}
	return true;
}

// =====================================================================
// STEP 7 : EXTRA SCREENS (MENU, RULES, PAUSE, LEADERBOARD)
// these screens use only myRect and myDrawTextWithFont
// IMPORTANT : myDrawTextWithFont shows garbage if a text has 20 or more letters,
// so every text of this game has 18 letters or less
// =====================================================================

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

	for (int player = 0; player < 4; player++)		// red, green, yellow, blue squares
		myRect(955 + player * 50, 100, 995 + player * 50, 140, typeColour[BLACK], playerColour(player));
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

// main menu (M) : list of all keys, ESC goes back to the game
void showMenu()
{
	char title[] = "MAIN MENU";
	char back[] = "ESC = back to game";
	char keyTxt[7][4] = { "D", "1-4", "P", "R", "L", "M", "ESC" };
	char descTxt[7][20] = { "roll the dice", "choose a token", "pause / resume", "rules", "leaderboard", "this menu", "exit (in the game)" };

	drawPage(title);

	for (int i = 0; i < 7; i++)
	{
		int y = 185 + i * 70;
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
		"6/kill/home=again",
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
	char keyTxt[3][12] = { "P = pause", "M = menu", "L = board" };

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

// leaderboard screen : ranking of the 4 players (see STEP 6 for the rules of ranking)
// gameOver = true  : shown at the end of the game, winner is announced, ESC exits the program
// gameOver = false : shown in the middle of the game with the L key, ESC goes back to the game
void showLeaderboard(bool gameOver)
{
	char title[] = "LEADERBOARD";
	char congrats[] = "CONGRATULATIONS !";
	char current[] = "CURRENT RANKING";
	char note[] = "tokens at home";
	char backGame[] = "ESC = back to game";
	char backExit[] = "ESC = exit game";
	char colourName[4][7] = { "RED", "GREEN", "YELLOW", "BLUE" };
	char rankTxt[4][4] = { "1st", "2nd", "3rd", "4th" };

	// ranking[0] = best player, ranking[3] = worst player (bubble sort using isBetter)
	int ranking[4] = { 0, 1, 2, 3 };
	for (int round = 0; round < 3; round++)
	{
		for (int index = 0; index < 3 - round; index++)
		{
			if (isBetter(ranking[index + 1], ranking[index]) == true)
			{
				int temp = ranking[index];
				ranking[index] = ranking[index + 1];
				ranking[index + 1] = temp;
			}
		}
	}

	drawPage(title);

	if (gameOver == true)
	{
		myDrawTextWithFont(560, 185, 40, congrats, typeColour[YELLOW], typeColour[CENTER]);
		myDrawTextWithFont(595, 245, 40, winTxt[ranking[0]], textColour(ranking[0]), playerColour(ranking[0]));
	}
	else
		myDrawTextWithFont(595, 215, 40, current, typeColour[YELLOW], typeColour[CENTER]);

	for (int rank = 0; rank < 4; rank++)		// one coloured row for every rank
	{
		int player = ranking[rank];
		int y = 320 + rank * 80;

		char homeTxt[4];		// shows for example 2/4
		homeTxt[0] = '0' + homeCount[player];
		homeTxt[1] = '/';
		homeTxt[2] = '4';
		homeTxt[3] = '\0';

		myRect(275, y, 1075, y + 60, typeColour[BLACK], playerColour(player));
		myDrawTextWithFont(310, y + 12, 30, rankTxt[rank], textColour(player), playerColour(player));
		myDrawTextWithFont(450, y + 12, 30, colourName[player], textColour(player), playerColour(player));
		myDrawTextWithFont(900, y + 12, 30, homeTxt, textColour(player), playerColour(player));
	}

	myDrawTextWithFont(560, 640, 20, note, typeColour[WHITE], typeColour[CENTER]);

	if (gameOver == true)
		drawButton(backExit);
	else
		drawButton(backGame);

	waitForEsc();

	if (gameOver == false)
		clearScreen();		// the page is gone, the game can be painted again
}

// =====================================================================
// STEP 8 : KEYBOARD INPUT
// =====================================================================

// waits for ONE key press (uses CheckKeyPressed() of myconsole.h, it gives 0 if no key was pressed)
// old key presses are thrown away first.
// P, M, R and L open their screens and the game screen is repainted only after they close
// (nothing is repainted while just waiting, so the board does not blink)
int getKey(int player, int diceNumber, int message)
{
	int key = 0;

	while (CheckKeyPressed() != 0)		// throw away old key presses
	{
	}

	while (key == 0)
	{
		key = CheckKeyPressed();

		if (key == 0)
			Sleep(100);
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
		else if (key == 'l' || key == 'L')		// leaderboard
		{
			showLeaderboard(false);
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

// =====================================================================
// STEP 9 : SOUNDS (Beep( frequency, time in milliseconds ))
// (the out sound and the lose sound are played inside moveToken and capture)
// =====================================================================

// a player won the game
void playWinSound()
{
	Beep(523, 200);
	Beep(659, 200);
	Beep(784, 200);
	Beep(1047, 500);
}

// =====================================================================
// STEP 10 : MAIN
// =====================================================================

int main()
{
	// 10.1 maximize the console window, then give Windows a moment to finish
	ShowWindow(GetConsoleWindow(), SW_MAXIMIZE);
	Sleep(500);

	// 10.2 find the drawing area size and centre the board in it
	RECT area;
	GetClientRect(GetConsoleWindow(), &area);
	boardLeft = (area.right - N * CELL) / 2;
	boardTop = (area.bottom - N * CELL) / 2;

	// 10.3 game variables
	int player = 0;			// whose turn it is (0 red, 1 green, 2 yellow, 3 blue)
	int diceNumber = 0;		// 0 = nothing rolled yet
	int message = 1;		// which message the bottom bar shows
	bool game = true;		// false = game stops

	// 10.4 setup : board, tokens, special tiles
	srand(time(0));
	grid();
	InitialiseTokensPositions();
	InitialiseSpecials();

	// 10.5 the game starts with the main menu, ESC starts the game
	showMenu();

	// 10.6 TURN LOOP : one round of this loop = one turn of one player
	while (game == true)
	{
		// 10.6.1 skipped turn : a special tile took this turn away
		if (skipNextTurn[player] == true)
		{
			skipNextTurn[player] = false;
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

		// 10.6.2 show the screen of the new turn (the only repaint at the start of a turn)
		message = 1;
		drawScreen(player, diceNumber, message);

		// 10.6.3 roll the dice (D)
		int roll = rollDice(player, diceNumber);

		if (roll == 0)		// escape pressed
		{
			game = false;
			break;
		}

		diceNumber = roll;
		specialEvent = 0;		// forget the message of the last turn
		killHappened = false;	// forget the kill of the last turn
		homeReached = false;	// forget the home of the last turn
		reduceShield(player);	// shields of this player get older by one turn
		drawScreen(player, diceNumber, message);

		// 10.6.4 count the tokens that can move with this dice number
		int movable = 0, lastMovable = 0;
		for (int token = 0; token < 4; token++)
		{
			if (canMove(player, token, diceNumber) == true)
			{
				movable++;
				lastMovable = token;
			}
		}

		if (movable > 0)
		{
			// 10.6.5 choose the token (asked only when more than one can move)
			int choice = lastMovable;	// only one possible token so no need to ask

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

			// 10.6.6 move the token (kill, special tile and leaderboard record are inside)
			int homeBefore = homeCount[player];		// tokens at home before the move
			moveToken(player, choice, diceNumber);
			homeReached = homeCount[player] > homeBefore;		// true if a token reached home with this move

			// 10.6.7 check if someone has won
			flagRed = hasWon(0);
			flagGreen = hasWon(1);
			flagYellow = hasWon(2);
			flagBlue = hasWon(3);
			flagGameOver = flagRed || flagGreen || flagYellow || flagBlue;

			if (flagGameOver == true)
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

		// 10.6.8 next player (a 6, a kill or a token reaching home gives another turn)
		if (game == true && diceNumber != 6 && killHappened == false && homeReached == false)
			player = (player + 1) % 4;
	}

	// 10.7 game over : leaderboard, ESC closes the program
	if (flagGameOver == true)
	{
		playWinSound();
		Sleep(1500);		// let the player see the last move
		showLeaderboard(true);
	}

	return 0;
}