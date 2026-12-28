#pragma once

#include <memory>
#include <string>
#include <SDL3/SDL_render.h>
#include <glm/vec3.hpp>
#include <glm/vec2.hpp>
#include <menus.hpp>

class CMandelbrotProgram
{
private:
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> m_pWindow = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(nullptr, SDL_DestroyWindow);
    std::unique_ptr<SDL_GPUDevice, decltype(&SDL_DestroyGPUDevice)> m_pGPUDevice = std::unique_ptr<SDL_GPUDevice, decltype(&SDL_DestroyGPUDevice)>(nullptr, SDL_DestroyGPUDevice);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> m_pRenderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(nullptr, SDL_DestroyRenderer);

    struct VertexData
    {
        glm::vec3 vecPosition; // Used for quad.
    };

    struct FragmentUniformBufferObject
    {
        glm::dvec2 vecViewPos;
        glm::vec2 vecResolution;

        Uint32 iIterations;
        double flZoomFactor;
    };
    
    static VertexData m_pVecQuad[4];
    
    struct GPUGraphicsPipelineDeleter
    {
        SDL_GPUDevice *pGPUDevice = nullptr;
        void operator()(void *pPipeline)
        {
            if (pGPUDevice && pPipeline)
                SDL_ReleaseGPUGraphicsPipeline(pGPUDevice, static_cast<SDL_GPUGraphicsPipeline *>(pPipeline));
        }
    };
    std::unique_ptr<SDL_GPUGraphicsPipeline, GPUGraphicsPipelineDeleter> m_pGPUGraphicsPipeline = std::unique_ptr<SDL_GPUGraphicsPipeline, GPUGraphicsPipelineDeleter>(nullptr, GPUGraphicsPipelineDeleter{.pGPUDevice = m_pGPUDevice.get()});

    struct GPUBufferDeleter
    {
        SDL_GPUDevice *pGPUDevice = nullptr;
        void operator()(void *pBuffer)
        {
            if (pGPUDevice && pBuffer)
                SDL_ReleaseGPUBuffer(pGPUDevice, static_cast<SDL_GPUBuffer *>(pBuffer));
        }
    };
    std::unique_ptr<SDL_GPUBuffer, GPUBufferDeleter> m_pVertexBuffer = std::unique_ptr<SDL_GPUBuffer, GPUBufferDeleter>(nullptr, GPUBufferDeleter{.pGPUDevice = m_pGPUDevice.get()});

    struct GPUTransferBufferDeleter
    {
        SDL_GPUDevice *pGPUDevice = nullptr;
        void operator()(void *pTransferBuffer)
        {
            if (pGPUDevice && pTransferBuffer)
                SDL_ReleaseGPUTransferBuffer(pGPUDevice, static_cast<SDL_GPUTransferBuffer *>(pTransferBuffer));
        }
    };
    std::unique_ptr<SDL_GPUTransferBuffer, GPUTransferBufferDeleter> m_pTransferBuffer = std::unique_ptr<SDL_GPUTransferBuffer, GPUTransferBufferDeleter>(nullptr, GPUTransferBufferDeleter{.pGPUDevice = m_pGPUDevice.get()});

    std::string m_ProgramName;
    int m_iWindowWidth;
    int m_iWindowHeight;

    std::vector<std::unique_ptr<CMenu>> m_pMenus;
    const std::vector<std::unique_ptr<CMenu>> &GetMenus();

    CMandlMenu *m_pMainMenu = nullptr;

    glm::dvec2 m_vecViewPos = glm::dvec2(0.0, 0.0);
    double m_flZoomFactor = 1.0;

    template <typename MenuSubtype>
    MenuSubtype &AddMenu()
    {
        m_pMenus.push_back(std::make_unique<MenuSubtype>());
        MenuSubtype *pAddedMenu = dynamic_cast<MenuSubtype *>(m_pMenus.back().get());
        if (!pAddedMenu)
            throw std::runtime_error(std::string("Failed to add a menu of class ") + std::string(typeid(MenuSubtype).name()) + std::string("\n"));
        return *pAddedMenu;
    }

    bool m_bRunning = false;
    bool m_bScheduledGeneration = false;
    bool m_bQuadBuffered = false;

#ifndef NDEBUG
    bool m_bShowDebugWindow = false;
#endif

    void InternalInitialize(const std::string &ProgramName, const int iWindowWidth, const int iWindowHeight);
    void InitializeSubs();

    void Start();
    void Stop();

    void PollEvents();

    void Terminate();

    void Draw();

    void SetZoomFactor(const double flZoomFactor);
    const double GetZoomFactor();

    void SetViewPos(const glm::dvec2 &vecViewPos);
    const glm::dvec2 GetViewPos();

    void ScheduleGeneration();
    bool HasScheduledGeneration();

    bool WasQuadBuffered();

    void Generate(SDL_GPUCommandBuffer &CommandBuffer, SDL_GPURenderPass &RenderPass);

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