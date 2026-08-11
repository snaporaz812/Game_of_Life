#include <stdio.h>
#include <stdlib.h> //needed for clearing the screen
#include <unistd.h> //needed for sleep()
#include <string.h> //needed for strcmp()

//// DEFINING GLOBAL VARIABLES
#define X_AXIS 100		// HARDCODED
#define Y_AXIS 25		// HARDCODED
#define CELLS (X_AXIS*Y_AXIS)

#define DEAD '.'	// HARDCODED
#define ALIVE '#'	// HARDCODED

#define ENDLESS_MODE 0 // set to 1 to activate endless mode				// HARDCODED
static unsigned int gametick = 0;
#define GAMETICK_LIMIT 2000												// HARDCODED 


/* GAME RULES:
 *
 * less than 2 neighbors: death (UNDERPOPULATION) 
 * 2 or 3: lives on 
 * exactly 3: dead comes to life (REPRODUCTION)
 * more than 3: death (OVERPOPULATION)
 *
*/

////

/* Doesn't let coordinates go out of index in the array.
 * Instead, it places them in the opposite side of the grid.
*/
int wrap_around(signed int idx, int axis) {
	// wrap-around in case the coordinates go over the grid
	idx = idx %axis;
	if (idx < 0) idx = axis +idx;
	
	return idx;
}

// Translates the x,y coordinates into the index of the grid's linear array
int matrix_to_array(int x, int y) {
	x = wrap_around(x, X_AXIS);
	y = wrap_around(y, Y_AXIS);

	return x + y*X_AXIS;
}

// Sets the state of the cell (DEAD or ALIVE (or the desired char))
void set_cell(char *grid, signed int x, signed int y, unsigned char state) {
	grid[matrix_to_array(x,y)] = state;
	return;
}

// Returns the state of a cell (DEAD/ALIVE/custom char).
char get_cell(char *grid, int x, int y) {
	// return the state of the cell
	return grid[matrix_to_array(x,y)];
}

// Sets all cells to the specified state
void set_grid(char *grid, unsigned char state) {
	for (int i=0; i<CELLS; i++) grid[i] = state;
}

// Clears the terminal, then prints the state of the game on screen 
void print_grid(char *grid, int gen) {
	// clear screen
	system("clear");

	printf("______________________________\n\n");
	printf("Generation: %i\n", gen);
	//gen = 0; // to prevent unused variable warning

	// move through the array linearly
	for (int i=0; i < CELLS; i++) {

		// go to newline each time a full row is printed
		if (i % X_AXIS == 0) printf("\n");

		printf("%c", grid[i]);
	}

	printf("\n\n"); return;
}

// Copies old grid state into new grid
void copy_grid(char *source, char *destination) {
	for (int x=0; x<X_AXIS; x++) {
		for (int y=0;y<Y_AXIS; y++) {
			set_cell(destination,x,y, get_cell(source,x,y));
		}
	}

	return;
}

// Returns the number of living cells around a cell (max 8)
int count_living_neighbors(char *grid, int x, int y) {
	int living_neighbors = 0;

	// Check offset on the x and y axis around the cell (from -1 to +1 in the 2 axes)	
	for (int cos=(-1); cos<=(+1);cos++) {
		for (int sin=(-1); sin<=(+1);sin++) {

			if (cos==0 && sin==0) continue;
			if ((get_cell(grid, x+cos, y+sin) == ALIVE)) living_neighbors++;

				/*	(x-1,y-1)	(x,y-1)		(x+1,y-1)
				**	(x-1,y)		(x,y)		(x+1,y)
				**	(x-1,y+1)	(x,y+1)		(x+1,y+1)
				*/
		}
	}

	return living_neighbors;
}

// Let the game evolve following the rules of Conway's Game of Life 
void develop(char *source, char* destination) {

	for (int x=0; x<X_AXIS; x++) {
		for (int y=0; y<Y_AXIS; y++) {

			char newstate = DEAD; // Assumes the next state of the cell will be DEAD unless conditions are met
			char cell = get_cell(source,x,y);
			int neighbors = count_living_neighbors(source, x, y);

			if ((cell==ALIVE) && ((neighbors==2) || (neighbors==3))) newstate = ALIVE;
			else if ((cell==DEAD) && (neighbors==3)) newstate = ALIVE;

			set_cell(destination, x, y, newstate);
		}
	}

	return;
}

// Spawns a blinker oscillator. The given coordinate will be the oscillator's top cell.
void spawn_blinker(char *grid, int x, int y) {
	set_cell(grid, x, y, ALIVE);
	set_cell(grid, x, y+1, ALIVE);
	set_cell(grid, x, y+2, ALIVE);

	/*      #
	 *		#		-->		# # #
	 *		#
	*/

	return;
}


// Spawns a glider spaceship. Enter a combination of 'n'/'s' and 'w'/'e' to determine its direction. 
void spawn_glider(char *grid, int x, int y, char direction[]) {
	//x
	signed int north = -1;
	signed int y_direction = +1; // We assume the default direction is south

	//y
	signed int east = -1;
	signed int x_direction = +1; // We assume the default direction is west

	if (strcmp(direction,"nw") == 0) {x_direction = north;}
	else if (strcmp(direction, "ne") == 0) {x_direction = north; y_direction = east;}
	else if (strcmp(direction, "se") == 0) {y_direction = east;}
	else if (strcmp(direction, "sw") != 0) {goto safe_landing;} // No acceptable string --> glider won't be spawned

	// Spawn_glider
	//default == sw
	set_cell(grid, x, y, ALIVE);
	set_cell(grid, x+1*x_direction, y+1*y_direction, ALIVE);
	set_cell(grid, x+1*x_direction, y+2*y_direction, ALIVE);
	set_cell(grid, x, y+2*y_direction, ALIVE);
	set_cell(grid, x-1*x_direction, y+2*y_direction, ALIVE);

	safe_landing:
	return;
}


int main() {
	//printf("---CONWAY'S GAME OF LIFE---\n"); // useless, it gets cleared right-away

	// creating space and time
	char grid[CELLS]; // main game grid
	char lorem_grid[CELLS]; // placeholder grid

	// inizialize grid
	set_grid(grid, DEAD);

	// Set initial gamestate
	spawn_blinker(grid, X_AXIS-2, Y_AXIS-3);	// HARDCODED
	//spawn_glider(grid, -20, -3, "nw");		// HARDCODED
	spawn_glider(grid, -45, -45, "sw");			// HARDCODED

	// top half of grid will be set to ALIVE
	//for (int x=0; x<(X_AXIS); x++) {for (int y=0; y<(Y_AXIS/2); y++) set_cell(grid, x,y, ALIVE);} // HARDCODED

	//left third of grid will be set top alive
	//for (int x=0; x<(X_AXIS/3); x++) {for (int y=0; y<(Y_AXIS); y++) set_cell(grid, x,y, ALIVE);}	// HARDCODED

	
	

	// Game Loop
	while ((gametick <= GAMETICK_LIMIT) || (ENDLESS_MODE==1)) {

		// Show current gamestate
		print_grid(grid, gametick);
		
		// Develop gamestate into the placeholder 
		develop(grid, lorem_grid);
		
		// Copy the new gamestate from the placeholder to the main grid
		copy_grid(lorem_grid, grid);

		usleep(10000);
		gametick++;
	}

	//printf("\n");
	return 0;
}