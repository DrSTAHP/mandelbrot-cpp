#include <program.hpp>
#include <SDL3/SDL.h>

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlgpu3.h>

#include <iostream>
#include <stdexcept>

#include <shaders/vert.h>
#include <shaders/frag.h>
// #include <shaders/compute.h>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/common.hpp>

#define PROGRAM_DEFAULT_WINDOW_WIDTH (int)1280
#define PROGRAM_DEFAULT_WINDOW_HEIGHT (int)720
#define PROGRAM_GPU_BACKEND_STRING "vulkan"

CMandelbrotProgram::VertexData CMandelbrotProgram::m_pVecQuad[4] = {
    {.vecPosition = {-1.f, -1.f, 0.f}},
    {.vecPosition = {1.f, -1.f, 0.f}},
    {.vecPosition = {-1.f, 1.f, 0.f}},
    {.vecPosition = {1.f, 1.f, 0.f}}};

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

    bool bIsDebug = true;
#ifdef NDEBUG
    bIsDebug = false;
#endif

    SDL_GPUDevice *pGPUDevice = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, bIsDebug, PROGRAM_GPU_BACKEND_STRING);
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

    if (!SDL_SetGPUSwapchainParameters(pGPUDevice, pWindow, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC))
    {
        throw std::runtime_error(
            std::string("Failed to enable V-Sync / Mailbox: ") +
            SDL_GetError());
    }

    SDL_GPUShaderCreateInfo SharedShaderCreateInfo = {
        .code_size = sizeof(pVertShaderBytes),
        .code = reinterpret_cast<uint8_t *>(const_cast<uint32_t *>(pVertShaderBytes)),
        .entrypoint = "main",
        .format = SDL_GPU_SHADERFORMAT_SPIRV,
        .stage = SDL_GPU_SHADERSTAGE_VERTEX,
        .num_samplers = 0,
        .num_storage_textures = 0,
        .num_storage_buffers = 0,
        .num_uniform_buffers = 1};

    SDL_GPUShader *pVertexShader = SDL_CreateGPUShader(pGPUDevice, &SharedShaderCreateInfo);
    if (!pVertexShader)
    {
        throw std::runtime_error(std::string("Failed to create the vertex shader: ") + SDL_GetError());
    }

    SharedShaderCreateInfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    SharedShaderCreateInfo.code = reinterpret_cast<uint8_t *>(const_cast<uint32_t *>(pFragShaderBytes));
    SharedShaderCreateInfo.code_size = sizeof(pFragShaderBytes);
    SDL_GPUShader *pFragShader = SDL_CreateGPUShader(pGPUDevice, &SharedShaderCreateInfo);
    if (!pFragShader)
    {
        SDL_ReleaseGPUShader(pGPUDevice, pVertexShader);
        throw std::runtime_error(std::string("Failed to create the fragment shader: ") + SDL_GetError());
    }

    SDL_GPUVertexBufferDescription VertexBufferDescription = {
        .slot = 0,
        .pitch = sizeof(VertexData),
        .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX};

    SDL_GPUVertexAttribute VertexAttributes[] = {
        {.location = 0,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = offsetof(VertexData, vecPosition)}};

    SDL_GPUColorTargetDescription GraphicsColorTargetDescription = {
        .format = SDL_GetGPUSwapchainTextureFormat(pGPUDevice, pWindow)};

    SDL_GPUGraphicsPipelineCreateInfo GraphicsPipelineInfo = {
        .vertex_shader = pVertexShader,
        .fragment_shader = pFragShader,
        .vertex_input_state = {
            .vertex_buffer_descriptions = &VertexBufferDescription,
            .num_vertex_buffers = 1,

            .vertex_attributes = VertexAttributes,
            .num_vertex_attributes = (sizeof(VertexAttributes) / sizeof(*VertexAttributes))},
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP,
        .rasterizer_state = {.fill_mode = SDL_GPU_FILLMODE_FILL, .cull_mode = SDL_GPU_CULLMODE_NONE, .front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE},
        .target_info = {.color_target_descriptions = &GraphicsColorTargetDescription, .num_color_targets = 1}};

    m_pGPUGraphicsPipeline.reset(SDL_CreateGPUGraphicsPipeline(pGPUDevice, &GraphicsPipelineInfo));
    SDL_ReleaseGPUShader(pGPUDevice, pVertexShader);
    SDL_ReleaseGPUShader(pGPUDevice, pFragShader);

    if (!m_pGPUGraphicsPipeline.get())
    {
        throw std::runtime_error(std::string("Failed to create the graphics pipeline: ") + SDL_GetError());
    }

    SDL_GPUBufferCreateInfo VertexBufferCreateInfo = {
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size = sizeof(m_pVecQuad)};

    m_pVertexBuffer.reset(SDL_CreateGPUBuffer(m_pGPUDevice.get(), &VertexBufferCreateInfo));
    if (!m_pVertexBuffer.get())
    {
        throw std::runtime_error(std::string("Failed to allocate the vertex buffer: ") + SDL_GetError());
    }

    SDL_GPUTransferBufferCreateInfo TransferBufferCreateInfo = {
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = VertexBufferCreateInfo.size};

    m_pTransferBuffer.reset(SDL_CreateGPUTransferBuffer(m_pGPUDevice.get(), &TransferBufferCreateInfo));
    if (!m_pTransferBuffer.get())
    {
        throw std::runtime_error(std::string("Failed to allocate the transfer buffer: ") + SDL_GetError());
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
#ifdef NDEBUG
    io.IniFilename = nullptr;
#endif
    ImGui_ImplSDLGPU3_InitInfo imInitInfo = {};
    imInitInfo.Device = pGPUDevice;
    imInitInfo.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(pGPUDevice, pWindow);
    imInitInfo.MSAASamples = SDL_GPU_SAMPLECOUNT_1;
    imInitInfo.SwapchainComposition = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;
    imInitInfo.PresentMode = SDL_GPU_PRESENTMODE_VSYNC;
    if (!ImGui_ImplSDL3_InitForSDLGPU(pWindow) || !ImGui_ImplSDLGPU3_Init(&imInitInfo))
    {
        throw std::runtime_error("Failed to initialize the ImGui subsystem!");
    }

    // Main menu bar
    m_pMainMenu = &AddMenu<CMandlMenu>();
    if(m_pMainMenu)
    {
        CSettingsMenu &SettingsMenu = m_pMainMenu->GetSettingsMenu();
        SettingsMenu.SetViewPosPtr(&m_vecViewPos);
        SettingsMenu.SetZoomFactorPtr(&m_flZoomFactor);
    }
}

const std::vector<std::unique_ptr<CMenu>> &CMandelbrotProgram::GetMenus()
{
    return m_pMenus;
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

bool CMandelbrotProgram::HasScheduledGeneration()
{
    return m_bScheduledGeneration;
}

void CMandelbrotProgram::ScheduleGeneration()
{
    m_bScheduledGeneration = true;
}

void CMandelbrotProgram::Start()
{
    m_bRunning = true;
}

void CMandelbrotProgram::Stop()
{
    m_bRunning = false;
}

bool CMandelbrotProgram::WasQuadBuffered()
{
    return m_bQuadBuffered;
}

void CMandelbrotProgram::SetZoomFactor(const double flZoomFactor)
{
    m_flZoomFactor = flZoomFactor > DBL_EPSILON && flZoomFactor < DBL_MAX ? flZoomFactor : 1.0;
}

const double CMandelbrotProgram::GetZoomFactor()
{
    return m_flZoomFactor;
}

void CMandelbrotProgram::SetViewPos(const glm::dvec2 &vecViewPos)
{
    m_vecViewPos.x = vecViewPos.x <= 1.0 && vecViewPos.x >= -1.0 ? vecViewPos.x : vecViewPos.x > 0.0 ? 1.0
                                                                                                     : -1.0;
    m_vecViewPos.y = vecViewPos.y <= 1.0 && vecViewPos.y >= -1.0 ? vecViewPos.y : vecViewPos.y > 0.0 ? 1.0
                                                                                                     : -1.0;
}

const glm::dvec2 CMandelbrotProgram::GetViewPos()
{
    return m_vecViewPos;
}

void CMandelbrotProgram::Run()
{
    if (!IsInitialized())
        throw std::runtime_error("The program is not initialized!\n");

    SDL_Renderer *pRenderer = m_pRenderer.get();
    SDL_Window *pWindow = m_pWindow.get();
    SDL_GPUDevice *pGPUDevice = m_pGPUDevice.get();
    if (!pRenderer || !pWindow || !pGPUDevice)
    {
        throw std::runtime_error("m_pRenderer or m_pWindow is/are nullptr!\n");
    }

    while (IsRunning())
    {
        PollEvents();
        try
        {
            Draw();
        }
        catch (std::exception &e)
        {
            Terminate();
            throw e;
        }
    }

    Terminate();
}

void CMandelbrotProgram::PollEvents()
{
    if (!IsInitialized())
        throw std::runtime_error("The program is not initialized!\n");

    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        ImGui_ImplSDL3_ProcessEvent(&event);
        switch (event.type)
        {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        case SDL_EVENT_WINDOW_DESTROYED:
        case SDL_EVENT_TERMINATING:
        {
            if (IsRunning())
                Stop();
            break;
        }
        case SDL_EVENT_KEY_UP:
        {
            if (event.key.key == SDLK_ESCAPE && m_pMainMenu)
            {
                m_pMainMenu->Enable(!m_pMainMenu->IsEnabled());
            }
#ifndef NDEBUG
            if (event.key.key == SDLK_F1)
            {
                m_bShowDebugWindow = !m_bShowDebugWindow;
            }
#endif
            break;
        }
        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
        case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
        {
            if(m_pWindow.get())
            {
                SDL_GetWindowSize(m_pWindow.get(), &m_iWindowWidth, &m_iWindowHeight);
            }
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP:
        {
            if (event.button.button == SDL_BUTTON_RIGHT)
            {
                int iWindowX, iWindowY;
                GetWindowSize(iWindowX, iWindowY);

                const double flAspectRatio = static_cast<double>(iWindowX) / static_cast<double>(iWindowY);

                const glm::dvec2 vecMousePosNormalized(2.0 * (static_cast<double>(event.button.x) / static_cast<double>(iWindowX)) - 1.0, 2.0 * (static_cast<double>(event.button.y) / static_cast<double>(iWindowY)) - 1.0);
                glm::dvec2 vecViewPos = vecMousePosNormalized * GetZoomFactor();
                vecViewPos.x *= flAspectRatio;
                vecViewPos.y = -vecViewPos.y;

                SetViewPos(GetViewPos() + vecViewPos);
            }
            break;
        }

        case SDL_EVENT_MOUSE_WHEEL:
        {
            const double flZoomFactorMultiplier = 0.9;
            if (event.wheel.y != 0)
            {
                SetZoomFactor(event.wheel.y < 0 ? GetZoomFactor() / flZoomFactorMultiplier : GetZoomFactor() * flZoomFactorMultiplier);
            }
            break;
        }
        default:
            break;
        }
    }
}

void CMandelbrotProgram::Draw()
{
    SDL_Renderer *pRenderer = m_pRenderer.get();
    SDL_Window *pWindow = m_pWindow.get();
    SDL_GPUDevice *pGPUDevice = m_pGPUDevice.get();
    SDL_GPUGraphicsPipeline *pGPUGraphicsPipeline = m_pGPUGraphicsPipeline.get();
    if (!pRenderer || !pWindow || !pGPUDevice || !pGPUGraphicsPipeline)
    {
        throw std::runtime_error("m_pRenderer or m_pWindow or m_pGPUDevice or m_pGPUGraphicsPipeline is/are nullptr!\n");
    }

    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    for (auto &pMenu : GetMenus())
    {
        if (!pMenu.get())
            continue;
        pMenu->Update();
    }

#ifndef NDEBUG
    if (m_bShowDebugWindow)
        ImGui::ShowDebugLogWindow();
#endif

    ImGui::Render();

    SDL_GPUCommandBuffer *pCommandBuffer = SDL_AcquireGPUCommandBuffer(pGPUDevice); // Acquire a GPU command buffer
    if (!pCommandBuffer)
    {
        throw std::runtime_error("pCommandBuffer is NULL!\n");
    }

    SDL_GPUTexture *pSwapchainTexture = nullptr;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(pCommandBuffer, pWindow, &pSwapchainTexture, nullptr, nullptr))
    {
        throw std::runtime_error("Failed to acquire pSwapchainTexture!\n");
    }

    if (pSwapchainTexture)
    {
        ImDrawData *pDrawData = ImGui::GetDrawData();
        if (!pDrawData)
        {
            throw std::runtime_error("pDrawData is nullptr!\n");
        }
        ImGui_ImplSDLGPU3_PrepareDrawData(pDrawData, pCommandBuffer);

        if (!WasQuadBuffered())
        {
            SDL_GPUTransferBuffer *pTransferBuffer = m_pTransferBuffer.get();
            SDL_GPUBuffer *pVertexBuffer = m_pVertexBuffer.get();

            if (!pTransferBuffer || !pVertexBuffer)
            {
                throw std::runtime_error("Vertex buffer or transfer buffer is/are nullptr!\n");
            }

            uint8_t *pTransferBufferData = static_cast<uint8_t *>(SDL_MapGPUTransferBuffer(pGPUDevice, pTransferBuffer, false));
            if (!pTransferBufferData)
            {
                throw std::runtime_error("Failed to access the transfer buffer data!\n");
            }

            SDL_memcpy(pTransferBufferData, m_pVecQuad, sizeof(m_pVecQuad));
            SDL_UnmapGPUTransferBuffer(pGPUDevice, pTransferBuffer);

            SDL_GPUCopyPass *pCopyPass = SDL_BeginGPUCopyPass(pCommandBuffer);
            if (!pCopyPass)
            {
                throw std::runtime_error("Failed to begin the copy pass!\n");
            }

            SDL_GPUTransferBufferLocation TransferBufferLocation = {
                .transfer_buffer = pTransferBuffer,
                .offset = 0};

            SDL_GPUBufferRegion BufferRegion = {
                .buffer = pVertexBuffer,
                .offset = 0,
                .size = sizeof(m_pVecQuad)};

            SDL_UploadToGPUBuffer(pCopyPass, &TransferBufferLocation, &BufferRegion, true);

            SDL_EndGPUCopyPass(pCopyPass);
            m_bQuadBuffered = true;
        }

        /*if (m_pMainMenu && m_pMainMenu->HasRequestedGeneration())
        {
            ScheduleGeneration();
        }*/

        // Setup and start a render pass
        SDL_GPUColorTargetInfo target_info = {
            .texture = pSwapchainTexture,
            .mip_level = 0,
            .layer_or_depth_plane = 0,
            .clear_color = SDL_FColor{0.5f, 0.5f, 0.5f, 1.f},
            .load_op = SDL_GPU_LOADOP_CLEAR,
            .store_op = SDL_GPU_STOREOP_STORE,
            .cycle = false};

        SDL_GPURenderPass *pRenderPass = SDL_BeginGPURenderPass(pCommandBuffer, &target_info, 1, nullptr);
        if (!pRenderPass)
        {
            throw std::runtime_error("pRenderPass is NULL!\n");
        }

        SDL_BindGPUGraphicsPipeline(pRenderPass, pGPUGraphicsPipeline);
        Generate(*pCommandBuffer, *pRenderPass);

        ImGui_ImplSDLGPU3_RenderDrawData(pDrawData, pCommandBuffer, pRenderPass);

        SDL_EndGPURenderPass(pRenderPass);
    }

    SDL_SubmitGPUCommandBuffer(pCommandBuffer);
}

void CMandelbrotProgram::Generate(SDL_GPUCommandBuffer &CommandBuffer, SDL_GPURenderPass &RenderPass)
{
    if (!IsInitialized() || !m_pMainMenu || !m_pVertexBuffer.get())
        return;

    SDL_GPUBuffer *pVertexBuffer = m_pVertexBuffer.get();

    SDL_GPUBufferBinding BufferBinding = {
        .buffer = pVertexBuffer,
        .offset = 0};

    const Uint32 iNumVerts = static_cast<Uint32>(sizeof(m_pVecQuad) / sizeof(*m_pVecQuad));

    int vecResX, vecResY;
    GetWindowSize(vecResX, vecResY);

    FragmentUniformBufferObject UBO = {
        .vecViewPos = GetViewPos(),
        .vecResolution = glm::vec2(static_cast<float>(vecResX), static_cast<float>(vecResY)),
        .iIterations = m_pMainMenu->GetSettingsMenu().GetIterCount(),
        .flZoomFactor = GetZoomFactor()};

    SDL_BindGPUVertexBuffers(&RenderPass, 0, &BufferBinding, 1);

    SDL_PushGPUFragmentUniformData(&CommandBuffer, 0, &UBO, sizeof(UBO));

    SDL_DrawGPUPrimitives(&RenderPass, iNumVerts, 1, 0, 0);
}

void CMandelbrotProgram::Terminate()
{
    if (!IsInitialized())
        return;

    if (IsRunning())
        Stop();

    if (m_pMainMenu)
    {
        CSettingsMenu &SettingsMenu = m_pMainMenu->GetSettingsMenu();
        SettingsMenu.SetViewPosPtr(nullptr);
        SettingsMenu.SetZoomFactorPtr(nullptr);
        m_pMainMenu = nullptr;
    }

    ImGui_ImplSDLGPU3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    if (m_pGPUDevice.get())
    {
        if (m_pTransferBuffer.get())
            m_pTransferBuffer.release();
        if (m_pVertexBuffer.get())
            m_pVertexBuffer.release();
        if (m_pGPUGraphicsPipeline.get())
            m_pGPUGraphicsPipeline.release();
    }

    m_pRenderer.release();
    m_pGPUDevice.release();
    m_pWindow.release();

    SDL_Quit();
}

CMandelbrotProgram::~CMandelbrotProgram()
{
    Terminate();
}