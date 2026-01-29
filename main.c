#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include "beehive.h"
#include "glider.h"
#include "grower_fix.h"

#define ROWS 3000
#define COLS 3000
#define BORDER 4
#define CENTER 1500
#define ITERATIONS 5000

// Macro updated to use a pointer 'g' and explicit 'width' for 2D-to-1D mapping
#define COUNT_NEIGHBOURS(g, r, c, w) \
(g[(r-1)*w + (c-1)] + g[(r-1)*w + c] + g[(r-1)*w + (c+1)] + \
 g[r*w + (c-1)]     +                  g[r*w + (c+1)]     + \
 g[(r+1)*w + (c-1)] + g[(r+1)*w + c] + g[(r+1)*w + (c+1)])

void InitializeGrid(uint8_t* grid, size_t total_cols, const size_t rows, const size_t cols, uint8_t initState[rows][cols])
{
    for (size_t i = 0; i < rows; i++)
        for (size_t j = 0; j < cols; j++)
        {
            grid[(CENTER + BORDER + i) * total_cols + (CENTER + BORDER + j)] = initState[i][j];
        }
}

int main(int argc, char* argv[])
{
    uint16_t threads = omp_get_max_threads();
    int opt;
    char* endptr;

    while ((opt = getopt(argc, argv, "t:")) != -1) {
        switch (opt) {
        case 't':
            threads = (uint16_t) strtoul(optarg, &endptr, 10);
            if (optarg == endptr || *endptr != '\0' || errno == ERANGE || threads < 1) {
                fprintf(stderr, "Invalid thread count.\n");
                exit(EXIT_FAILURE);
            }
            break;
        default:
            exit(EXIT_FAILURE);
        }
    }

    omp_set_num_threads(threads);

    // 1. Local allocation to allow pointer swapping
    size_t total_rows = ROWS + 2 * BORDER;
    size_t total_cols = COLS + 2 * BORDER;
    size_t grid_size = total_rows * total_cols;

    uint8_t* grid = (uint8_t*)calloc(grid_size, sizeof(uint8_t));
    uint8_t* nextGrid = (uint8_t*)calloc(grid_size, sizeof(uint8_t));

    //InitializeGrid(grid, total_cols, BEEHIVE_HEIGHT, BEEHIVE_WIDTH, beehive);
    //InitializeGrid(grid, total_cols, GLIDER_HEIGHT, GLIDER_WIDTH, glider);
    InitializeGrid(grid, total_cols, GROWER_HEIGHT, GROWER_WIDTH, grower);
    
    double start = omp_get_wtime();

    for (size_t it = 0; it < ITERATIONS; it++)
    {
        #pragma omp parallel for collapse(2) schedule(static)
        for (size_t r = 1; r < total_rows - 1; r++)
        {
            for (size_t c = 1; c < total_cols - 1; c++)
            {
                uint8_t neighbours = COUNT_NEIGHBOURS(grid, r, c, total_cols);
                nextGrid[r * total_cols + c] = (neighbours == 3 || (grid[r * total_cols + c] && neighbours == 2));
            }
        }

        // Swapt pointers for grids
        uint8_t* temp = grid;
        grid = nextGrid;
        nextGrid = temp;
    }

    double end = omp_get_wtime();

    // Population count using the current 'grid' pointer
    size_t pop = 0;
    #pragma omp parallel for reduction(+:pop) collapse(2)
    for (size_t r = BORDER; r < total_rows - BORDER; r++)
        for (size_t c = BORDER; c < total_cols - BORDER; c++)
        {
            pop += grid[r * total_cols + c];
        }

    printf("Population: %zu\n", pop);
    printf("Time taken: %.6fs\n", end - start);

    free(grid);
    free(nextGrid);
    return 0;
}

