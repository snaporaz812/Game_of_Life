#include <stdio.h>
#include <stdlib.h> //needed for clearing the screen
#include <unistd.h> //needed for sleep()

//// DEFINING GLOBAL VARIABLES
#define X_AXIS 100		// HARDCODED
#define Y_AXIS 25		// HARDCODED
#define CELLS (X_AXIS*Y_AXIS)

#define DEAD '.'	// HARDCODED
#define ALIVE '#'	// HARDCODED

#define ENDLESS_MODE 0 // set to 1 to activate endless mode				//HARDCODED
static unsigned int gametick = 0;
#define GAMETICK_LIMIT 2000												// HARDCODED 

////

/* ---- TO DO LIST ----
 * Rewrite the whole code to adapt it to Structs.
 * The main goal is to make extensive use of structs, malloc() and free()
 * to manage the grids.
*/


typedef struct Grid {
	// Dimensions
	int x_axis, y_axis;
	int cell_num;

	int refcount;

	// 
	char *cell_array; // array of cells

} Grid;



void retain(Grid *o) { // per incrementare refcount
	o->refcount++;
};

Grid *create_grid(int x_axis, int y_axis) {
	Grid *o = xmalloc(sizeof(*o));
	o->x_axis = x_axis;
	o->y_axis = y_axis;
	o->cell_num = x_axis * y_axis;
	retain(o);
	return o;
}; 

void release(Grid *o) { // per decrementare refcount
	if (o->refcount > 0) {o->refcount--;}
	else {
		fprintf(stderr, "Error decreayog refcount\n");
		exit(1);
	}

	if (o->refcount == 0) {free(o);}
};

// ------------ ALLOCATION WRAPPERS --------------

// Try to allocate n bytes, else close the program
void *xmalloc(size_t size) {
	void *ptr = malloc(size);
	if (ptr == NULL) {
		fprintf(stderr, "Out of memory allocating %zu bytes\n", size);
		exit(1);
	}
	return ptr;
}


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
void set_grid(Grid *g, unsigned char state) {
	for (int i=0; i<CELLS; i++) g->[i] = state;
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

 /*
// Copies old grid state into new grid
void copy_grid(char *source, char *destination) {
	for (int x=0; x<X_AXIS; x++) {
		for (int y=0;y<Y_AXIS; y++) {
			set_cell(destination,x,y, get_cell(source,x,y));
		}
	}

	return;
}*/

// Returns the number of living cells around a cell (max 8)
int count_living_neighbors(char *grid, int x, int y) {
	int living_neighbors = 0;

	// Check offset on the x and y axis around the cell (from -1 to +1 in the 2 axes)	
	for (int xo=(-1); xo<=(+1);xo++) {
		for (int yo=(-1); yo<=(+1);yo++) {

			if (xo==0 && yo==0) continue;
			if ((get_cell(grid, x+xo, y+yo) == ALIVE)) living_neighbors++;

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

	if (direction == "nw") {x_direction = north;}
	else if (direction == "ne") {x_direction = north; y_direction = east;}
	else if (direction == "se") {y_direction = east;}
	else if (direction != "sw") {goto safe_landing;} // No acceptable string --> glider won't be spawned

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
	Grid *grid_a = create_grid(X_AXIS, Y_AXIS);
	Grid *grid_b = create_grid(X_AXIS, Y_AXIS);

	// =========== inizialize grid ==============
	set_grid(grid_a, DEAD); // TO DO 

	// Set initial gamestate
	spawn_blinker(grid_a, X_AXIS-1, Y_AXIS-2);	// HARDCODED
	//spawn_glider(grid_a, -20, -3, "nw");		// HARDCODED
	spawn_glider(grid_a, -45, -45, "sw");			// HARDCODED

	// top half of grid will be set to ALIVE
	//for (int x=0; x<(X_AXIS); x++) {for (int y=0; y<(Y_AXIS/2); y++) set_cell(grid_a, x,y, ALIVE);} // HARDCODED

	//left third of grid will be set top alive
	for (int x=0; x<(X_AXIS/3); x++) {for (int y=0; y<(Y_AXIS); y++) set_cell(grid_a, x,y, ALIVE);}	// HARDCODED

	
	// ================== Game Loop =================	
	while ((gametick <= GAMETICK_LIMIT) || (ENDLESS_MODE==1)) {

		// Show current gamestate
		print_grid(grid_a, gametick);
		
		// Develop gamestate into the placeholder 
		develop(grid_a, grid_b);
		
		// Copy the new gamestate from the placeholder to the main grid
		copy_grid(grid_b, grid_a); // TO DO

		usleep(100000);
		gametick++;
	}

	//printf("\n");
	return 0;
}