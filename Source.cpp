//#define _WIN32_WINNT 0x0500
//#include<iostream>
//#include<Windows.h>
//#include<conio.h>
//#include"myconsole.h"
//#include"mygraphics.h"
//#include<ctime>
//#include<cstdlib>
//
//using namespace std;
//
//const int N = 15;
//const int CELL = 40;		// size of one square in pixels
//
//// every cell of the board has ONE colour type
//const int PATH = 0, RED = 1, GREEN = 2, BLUE = 3, YELLOW = 4, YARD = 5, CENTER = 6, STAR = 7;
//
//// colour of every type (use the type number as index)
//const int typeColour[8] = { RGB(255,255,255), RGB(220,40,40), RGB(40,170,70), RGB(40,90,210),
//							RGB(255,215,0), RGB(255,255,255), RGB(60,60,60), RGB(255,255,255) };
//
//// players : 0 = red, 1 = green, 2 = yellow, 3 = blue  (clockwise)
//const int playerType[4] = { RED, GREEN, YELLOW, BLUE };
//const int startIndex[4] = { 0, 13, 26, 39 };	// where each colour enters the path
//
//// the 52 squares of the common path, in walking order
//const int pathRow[52] = { 6, 6, 6, 6, 6,   5, 4, 3, 2, 1, 0,   0,   0, 1, 2, 3, 4, 5,
//6, 6, 6, 6, 6, 6,   7,   8, 8, 8, 8, 8, 8,   9, 10, 11, 12, 13, 14,
//14,   14, 13, 12, 11, 10, 9,   8, 8, 8, 8, 8, 8,   7,   6 };
//
//const int pathCol[52] = { 1, 2, 3, 4, 5,   6, 6, 6, 6, 6, 6,   7,   8, 8, 8, 8, 8, 8,
//9, 10, 11, 12, 13, 14,   14,   14, 13, 12, 11, 10, 9,   8, 8, 8, 8, 8, 8,
//7,   6, 6, 6, 6, 6, 6,   5, 4, 3, 2, 1, 0,   0,   0 };
//
//// home lane of every colour : first square before the lane + direction of walking
//const int laneR0[4] = { 7, 0, 7, 14 };
//const int laneC0[4] = { 0, 7, 14, 7 };
//const int laneDr[4] = { 0, 1, 0, -1 };
//const int laneDc[4] = { 1, 0, -1, 0 };
//
//int board[N][N];		// colour type of every cell
//int boardLeft, boardTop;	// where the board starts on the screen
//
//// position of every token:  -1 = in yard, 0 to 50 = on the path,
//// 51 to 55 = inside own home lane, 56 = reached the centre (home)
//int pos[4][4];
//
//int black() { return RGB(0, 0, 0); }
//int white() { return RGB(255, 255, 255); }
//
//int playerColour(int p)
//{
//	return typeColour[playerType[p]];
//}
//
//// text colour that can be read on the player's colour
//int textColour(int p)
//{
//	if (p == 2)
//		return black();		// black on yellow
//	return white();
//}
//
//char turnTxt[4][13] = { "RED    turn", "GREEN  turn", "YELLOW turn", "BLUE   turn" };
//char winTxt[4][13] = { "RED    WINS", "GREEN  WINS", "YELLOW WINS", "BLUE   WINS" };
//char msgTxt[3][20] = { "press d to  roll", "choose token 1-4", "press esc to exit" };
//
//// which of the 9 spots of the dice have a dot, for numbers 0 to 6
//const int diceDots[7][9] = {
//	{ 0,0,0, 0,0,0, 0,0,0 },
//	{ 0,0,0, 0,1,0, 0,0,0 },
//	{ 1,0,0, 0,0,0, 0,0,1 },
//	{ 1,0,0, 0,1,0, 0,0,1 },
//	{ 1,0,1, 0,0,0, 1,0,1 },
//	{ 1,0,1, 0,1,0, 1,0,1 },
//	{ 1,0,1, 1,0,1, 1,0,1 } };

// draws the face of the dice (0 = nothing rolled yet)
void drawDice(int number)
{
	if (number == 0)
		return;

	myRect(1020, 480, 1150, 610, black(), white());

	for (int r = 0; r < 3; r++)
	{
		for (int c = 0; c < 3; c++)
		{
			if (diceDots[number][r * 3 + c] == 1)
			{
				int x = 1030 + c * 40;
				int y = 490 + r * 40;
				myEllipse(x, y, x + 30, y + 30, black(), typeColour[RED]);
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
			board[pathRow[i]][pathCol[i]] = STAR;
	}
}

// Draws ONE square. (boardLeft, boardTop) is where the board starts on the screen.
void drawCell(int r, int c)
{
	int x = boardLeft + c * CELL;	// column -> x (across)
	int y = boardTop + r * CELL;	// row -> y (down)
	myRect(x, y, x + CELL, y + CELL, black(), typeColour[board[r][c]]);

	if (board[r][c] == STAR)		// black dot on a star square
		myEllipse(x + 15, y + 15, x + CELL - 15, y + CELL - 15, black(), black());
}

void drawBoard()
{
	for (int r = 0; r < N; r++)
		for (int c = 0; c < N; c++)
			drawCell(r, c);
}

void Second_board()		// right side board : turn, dice, messages
{
	myRect(975, 128, 1200, 720, black(), white());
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
		r = pathRow[i];
		c = pathCol[i];
	}
	else				// in the home lane
	{
		int k = s - 50;
		r = laneR0[p] + laneDr[p] * k;
		c = laneC0[p] + laneDc[p] * k;
	}
}

void InitialiseTokensPositions()
{
	for (int p = 0; p < 4; p++)
		for (int t = 0; t < 4; t++)
			pos[p][t] = -1;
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
			myEllipse(x + 7, y + 7, x + CELL - 7, y + CELL - 7, black(), playerColour(p));
			myDrawText(x + 14, y + 11, 14, num, white(), playerColour(p));
		}
	}
}

// repaints EVERYTHING on the screen (board, title, side board, turn, dice, messages)
// message : 1 = press d to roll,  2 = choose token,  3 = game over
void drawScreen(int player, int diceNumber, int message)
{
	char title[] = "LUDO";
	char esc[] = "ESC = exit game";

	drawBoard();
	drawAllTokens();
	myDrawText(boardLeft, boardTop - 30, 20, title, white(), black());
	Second_board();
	myDrawText(985, 150, 20, turnTxt[player], textColour(player), playerColour(player));
	drawDice(diceNumber);
	myDrawText(985, 650, 20, esc, black(), white());

	if (message == 3)
	{
		myDrawText(985, 200, 20, winTxt[player], textColour(player), playerColour(player));
		myDrawTextWithFont(380, 725, 56, msgTxt[2], white(), typeColour[RED]);
	}
	else
		myDrawTextWithFont(380, 725, 56, msgTxt[message - 1], white(), typeColour[RED]);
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

// waits for ONE key press.
// old key presses are thrown away first, and while waiting the whole screen is
// repainted every 2 seconds so it comes back if the window was minimised or covered
int getKey(int player, int diceNumber, int message)
{
	int count = 0;

	while (_kbhit())
		_getch();

	while (true)
	{
		if (_kbhit())
			return _getch();

		Sleep(200);
		count++;

		if (count % 10 == 0)
			drawScreen(player, diceNumber, message);
	}
}

// waits for d, returns the dice number (1 to 6), or 0 if escape was pressed
int rollDice(int player, int diceNumber)
{
	int key = 0;

	while (key != 'd' && key != 'D' && key != 27)
		key = getKey(player, diceNumber, 1);

	if (key == 27)
		return 0;

	return rand() % 6 + 1;
}

// waits for a token key (1-4) that can really move, returns 0 to 3, or -1 if escape was pressed
int chooseToken(int player, int diceNumber)
{
	while (true)
	{
		int key = getKey(player, diceNumber, 2);

		if (key == 27)
			return -1;

		if (key >= '1' && key <= '4' && canMove(player, key - '1', diceNumber) == true)
			return key - '1';
	}
}

// sends opponent tokens back to their yard if they are on the same square
// a square with a colour or a star is safe, only a plain white PATH square can kill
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
				if (pos[q][k] >= 0 && pos[q][k] <= 50)
				{
					int r2, c2;
					getCell(q, k, r2, c2);

					if (r2 == r && c2 == c)
						pos[q][k] = -1;
				}
			}
		}
	}
}

void moveToken(int p, int t, int diceNumber)
{
	if (pos[p][t] == -1)
		pos[p][t] = 0;
	else
		pos[p][t] += diceNumber;

	capture(p, t);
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
	bool won = false;
	srand(time(0));
	grid();
	InitialiseTokensPositions();

	while (game == true)
	{
		message = 1;
		drawScreen(player, diceNumber, message);

		int roll = rollDice(player, diceNumber);

		if (roll == 0)		// escape pressed
		{
			game = false;
			break;
		}

		diceNumber = roll;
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

			if (hasWon(player) == true)
			{
				won = true;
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

	if (won == true)		// show the winner until escape is pressed
	{
		int key = 0;
		while (key != 27)
			key = getKey(player, diceNumber, 3);
	}

	return 0;
}