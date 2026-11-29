#include <program.hpp>
#include <SDL3/SDL.h>

#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlgpu3.h>
#include <imgui.h>

#include <iostream>
#include <stdexcept>

#define PROGRAM_DEFAULT_WINDOW_WIDTH (int)1280
#define PROGRAM_DEFAULT_WINDOW_HEIGHT (int)720

bool IsDebugBuild()
{
#ifndef NDEBUG
    return true;
#else
    return false;
#endif
}

CMandelbrotProgram::CMandelbrotProgram()
{
    try
    {
        InternalInitialize("Mandelbrot Program", PROGRAM_DEFAULT_WINDOW_WIDTH, PROGRAM_DEFAULT_WINDOW_HEIGHT);
    }
    catch (std::exception &e)
    {
        throw e;
    }
}

CMandelbrotProgram::CMandelbrotProgram(const std::string &ProgramName, const int iWindowWidth, const int iWindowHeight)
{
    try
    {
        InternalInitialize(ProgramName, iWindowWidth, iWindowHeight);
    }
    catch (std::exception &e)
    {
        throw e;
    }
}

void CMandelbrotProgram::InternalInitialize(const std::string &ProgramName, const int iWindowWidth, const int iWindowHeight)
{
    SetName(ProgramName);
    try
    {
        SetWindowSize(iWindowWidth, iWindowHeight);
        InitializeSubs();
    }
    catch (std::exception &e)
    {
        throw e;
    }

    Start();
}

void CMandelbrotProgram::InitializeSubs()
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
    {
        throw std::runtime_error(
            std::string("Failed to initialize SDL subsystems: ") +
            SDL_GetError());
    }

    int iWindowWidth, iWindowHeight;
    GetWindowSize(iWindowWidth, iWindowHeight);

    if (iWindowWidth <= 0 || iWindowHeight <= 0)
    {
        throw std::out_of_range(
            std::string("Invalid window size! (X: ") +
            std::to_string(iWindowWidth) +
            std::string(" ; Y: ") +
            std::to_string(iWindowHeight) +
            std::string(")\n"));
    }

    SDL_Window *pWindow = SDL_CreateWindow(GetName().cbegin(), iWindowWidth, iWindowHeight, SDL_WINDOW_RESIZABLE);
    if (!pWindow)
    {
        throw std::runtime_error(
            std::string("Failed to create the SDL window: ") +
            SDL_GetError());
    }
    SDL_SetWindowPosition(pWindow, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

    SDL_GPUDevice *pGPUDevice = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, IsDebugBuild(), NULL);
    if (!pGPUDevice)
    {
        throw std::runtime_error(
            std::string("Failed to create the SDL GPU device: ") +
            SDL_GetError());
    }

    SDL_Renderer *pRenderer = SDL_CreateGPURenderer(pGPUDevice, pWindow);
    if (!pRenderer)
    {
        throw std::runtime_error(
            std::string("Failed to create the SDL renderer: ") +
            SDL_GetError());
    }

    try
    {
        m_pWindow.reset(pWindow);
        m_pGPUDevice.reset(pGPUDevice);
        m_pRenderer.reset(pRenderer);
    }
    catch (std::exception &e)
    {
        throw e;
    }
}

void CMandelbrotProgram::SetName(const std::string ProgramName)
{
    m_ProgramName = std::move(ProgramName);

    SDL_Window *pWindow = m_pWindow.get();
    if (!pWindow && IsInitialized())
        throw std::runtime_error("m_pWindow is nullptr!\n");

    if (IsInitialized())
    {
        SDL_SetWindowTitle(pWindow, m_ProgramName.c_str());
    }
}

std::string_view CMandelbrotProgram::GetName()
{
    return m_ProgramName;
}

void CMandelbrotProgram::GetWindowSize(int &iWindowWidth, int &iWindowHeight)
{
    iWindowWidth = m_iWindowWidth;
    iWindowHeight = m_iWindowHeight;
}

void CMandelbrotProgram::SetWindowSize(const int iWindowWidth, const int iWindowHeight)
{
    if (iWindowWidth <= 0 || iWindowHeight <= 0)
    {
        throw std::out_of_range(
            std::string("Invalid window size! (X: ") +
            std::to_string(iWindowWidth) +
            std::string(" ; Y: ") +
            std::to_string(iWindowHeight) +
            std::string(")\n"));
    }

    SDL_Window *pWindow = m_pWindow.get();
    if (!pWindow && IsInitialized())
        throw std::runtime_error("m_pWindow is nullptr!\n");

    m_iWindowWidth = iWindowWidth;
    m_iWindowHeight = iWindowHeight;
    if (IsInitialized())
    {
        SDL_SetWindowSize(pWindow, m_iWindowWidth, m_iWindowHeight);
    }
}

bool CMandelbrotProgram::IsInitialized()
{
    return m_pWindow.get() && m_pGPUDevice.get() && m_pRenderer.get() && SDL_WasInit(SDL_INIT_VIDEO | SDL_INIT_EVENTS);
}

bool CMandelbrotProgram::IsRunning()
{
    return m_bRunning;
}

void CMandelbrotProgram::Start()
{
    m_bRunning = true;
}

void CMandelbrotProgram::Stop()
{
    m_bRunning = false;
}

void CMandelbrotProgram::Run()
{
    if(!IsInitialized())
        throw std::runtime_error("The program is not initialized!\n");

    static SDL_Renderer *pRenderer = m_pRenderer.get();
    static SDL_Window *pWindow = m_pWindow.get();
    if(!pRenderer || !pWindow)
    {
        throw std::runtime_error("m_pRenderer or m_pWindow is/are nullptr!\n");
    }

    while (IsRunning())
    {
        SDL_SetRenderDrawColor(pRenderer, 0, 0 ,0, 255);
        SDL_RenderClear(pRenderer);

        SDL_RenderPresent(pRenderer);

        PollEvents();
    }
}

void CMandelbrotProgram::PollEvents()
{
    if(!IsInitialized())
        throw std::runtime_error("The program is not initialized!\n");
    
    SDL_Event event;
    while(SDL_PollEvent(&event))
    {
        switch(event.type)
        {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            case SDL_EVENT_WINDOW_DESTROYED:
            case SDL_EVENT_TERMINATING:
            {
                Terminate();
                break;
            }
            default:
                break;
        }
    }
}

void CMandelbrotProgram::Terminate()
{
    Stop();
    
    m_pRenderer.release();
    m_pGPUDevice.release();
    m_pWindow.release();

    SDL_Quit();
}

CMandelbrotProgram::~CMandelbrotProgram()
{   
    Terminate();
}