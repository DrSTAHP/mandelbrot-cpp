#pragma once

#include <memory>
#include <string>
#include <SDL3/SDL_render.h>

bool IsDebugBuild();

class CMandelbrotProgram
{
private:
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> m_pWindow = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(nullptr, SDL_DestroyWindow);
    std::unique_ptr<SDL_GPUDevice, decltype(&SDL_DestroyGPUDevice)> m_pGPUDevice = std::unique_ptr<SDL_GPUDevice, decltype(&SDL_DestroyGPUDevice)>(nullptr, SDL_DestroyGPUDevice);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> m_pRenderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(nullptr, SDL_DestroyRenderer);

    std::string m_ProgramName;
    int m_iWindowWidth;
    int m_iWindowHeight;

    bool m_bRunning = false;

    void InternalInitialize(const std::string &ProgramName, const int iWindowWidth, const int iWindowHeight);
    void InitializeSubs();

    void Start();
    void Stop();

    void PollEvents();

    void Terminate();
    bool m_bTerminated = false;
public:
    CMandelbrotProgram();
    CMandelbrotProgram(const std::string &ProgramName, const int iWindowWidth, const int iWindowHeight);
    ~CMandelbrotProgram();
    bool IsInitialized();
    bool IsRunning();

    void Run();

    void SetName(const std::string ProgramName);
    std::string_view GetName();

    void GetWindowSize(int &iWindowWidth, int &iWindowHeight);
    void SetWindowSize(const int iWindowWidth, const int iWindowHeight);
};