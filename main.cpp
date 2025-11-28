#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <iostream>
#include <fstream>
#include <filesystem>

#include "main.h"
#include "leaderboard.h"
#include "screen.h"

#define WINDOW_WIDTH 985 
#define WINDOW_HEIGHT 768 

using namespace std;

int main(int argc, char *argv[])
{
    // SDL management variables
    SDL_Window   *window;
    SDL_Renderer *renderer;
    
    if(InitialiseSDL(&renderer, &window) < 0)
    {
        cerr << "Failed to initialise SDL! Exiting...\n";
        return -1;
    }

    // Storing the word the user has to guess, the guesses and leaderboard
    string        guesses[6];
    Leaderboard  *leaderboard    = new Leaderboard();
    Screen::State currentState   = Screen::State::MENU;
    Screen       *screen         = new Screen(window, renderer, WINDOW_WIDTH, WINDOW_HEIGHT, guesses);
    int           currentAttempt = 0;
    bool          gameOver       = false;
    string        playerName;
    string        targetWord;

    bool quit = false;
    while (!quit)
    {
        SDL_Event e;
        SDL_WaitEvent(&e);

        if(e.type == SDL_EVENT_QUIT)
        {
            quit = true;
            continue;
        }

        if(e.type == SDL_EVENT_WINDOW_RESIZED)
            screen->UpdateTextSize();

        // background
        SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
        SDL_RenderClear(renderer);

        switch (currentState)
        {
        case Screen::State::GAME_RESTART:
            if(LoadRandomWord(targetWord) < 0) // Load the random word from our wordlist
            {
                cerr << "Failed to load word! Exiting...\n";
                return -1;
            }
            
            currentAttempt = 0;
            gameOver = false;

            for(int i = 0; i < 6; i++)
                guesses[i].clear();

        case Screen::State::GAME:
            currentState = screen->RenderGame(&e, targetWord, playerName, currentAttempt, gameOver, leaderboard, IsWordValid);
            break;
        
        case Screen::State::MENU:
            currentState = screen->RenderTitle(&e, playerName);
            break;
            
        default: // How on earth?
            cerr << "Undefined screen? Abort.\n";
        case Screen::State::QUIT:
            quit = true;
            continue;
            break;
        }

        // Update screen
        // Debug(renderer);
        SDL_RenderPresent(renderer);
    }

    delete screen;
    screen = nullptr;

    delete leaderboard;
    leaderboard = nullptr;

    CleanSDL(renderer, window);

    return 0;
}

int InitialiseSDL(SDL_Renderer **outRenderer, SDL_Window **outWindow)
{
    // Initialize SDL
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        cerr << "Initialisation error: " << SDL_GetError() << std::endl;
        return -1;
    }

    if (!TTF_Init())
    {
        cerr << "Initialisation error: " << SDL_GetError() << std::endl;
        return -1;
    }

    // Create window
    SDL_Window *window = SDL_CreateWindow("Wordle", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window)
    {
        cerr << "Window could not be created!\nSDL_Error: " << SDL_GetError() << std::endl;
        return -1;
    }

    // Create renderer
    SDL_Renderer *renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer)
    {
        cerr << "Renderer could not be created!\nSDL_Error: " << SDL_GetError() << std::endl;
        return -2;
    }

    // Set resolution and have it scale automatically
    SDL_SetRenderLogicalPresentation(renderer, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    SDL_srand(0);

    *outRenderer = renderer;
    *outWindow = window;

    return 0;
}

void CleanSDL(SDL_Renderer *renderer, SDL_Window *window)
{
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    TTF_Quit();
}

int LoadRandomWord(string &outWord)
{
    const int WORD_COUNT = 3103;
    const char *WORD_FILE_PATH = "resources/words.txt";

    int randomLine = SDL_rand(WORD_COUNT); // Generate random number from 0 -> WORD_COUNT - 1

#ifdef _DEBUG
    cout << "[LoadRandomWord] Loading word from line: " << randomLine + 1 << " index: " << randomLine << "\n"; 
#endif

    if(!filesystem::exists(WORD_FILE_PATH))
    {
        cerr << "[LoadRandomWord] FATAL! word file not found." << endl;
        return -3;
    }

    ifstream wordFile(WORD_FILE_PATH);
    if(!wordFile.good()) // Vague but better than nothing
    {
        cerr << "[LoadRandomWord] FATAL! failed to open word file." << endl;
        return -2;
    }

    string line;
    for(int i = 0; i < randomLine; i++) // Increment randomLine - 1 times
        getline(wordFile, line); // getline increments file pointer for us

    getline(wordFile, outWord);

#ifdef _DEBUG
    cout << "[LoadRandomWord] Loaded word \'" << outWord << "\' successfully\n";
#endif

    return 0;
}

bool IsWordValid(string testWord)
{
    const char *WORD_FILE_PATH = "resources/words.txt";

    if(!filesystem::exists(WORD_FILE_PATH))
    {
        cerr << "[LoadRandomWord] FATAL! word file not found." << endl;
        return -3;
    }

    ifstream wordFile(WORD_FILE_PATH);
    if(!wordFile.good()) // Vague but better than nothing.... file corrupt or permission error
    {
        cerr << "[LoadRandomWord] FATAL! failed to open word file." << endl;
        return -2;
    }

    string line;
    do{
        getline(wordFile, line); // getline increments file pointer for us
        if(line == testWord) // checking if its in word list
            return true;
    } while(wordFile.peek() != EOF); // till not reach end of file

    return false;
}