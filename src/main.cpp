#include <iostream>
#include <program.hpp>

#define PROGRAM_NAME std::string("Mandelbrot Set Visualizer")
#define PROGRAM_WINDOW_WIDTH (int)1280
#define PROGRAM_WINDOW_HEIGHT (int)720

int main(int, char **)
{
    try
    {
        std::cout << "Initializing the program (" << PROGRAM_NAME << ") (X: " << PROGRAM_WINDOW_WIDTH << " ; Y: " << PROGRAM_WINDOW_HEIGHT << ")\n";
        CMandelbrotProgram Program(PROGRAM_NAME, PROGRAM_WINDOW_WIDTH, PROGRAM_WINDOW_HEIGHT);
        if (Program.IsInitialized())
        {
            Program.Run();
        }
    }
    catch (std::exception &e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
