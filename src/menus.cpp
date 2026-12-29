#include <menus.hpp>
#include <imgui.h>
#include <SDL3/SDL_timer.h>
#include <glm/common.hpp>
#include <glm/exponential.hpp>

/* === Base Menu ===*/
CMenu::CMenu()
{
    Enable(true);
}

CMenu::~CMenu()
{
    Enable(false);
}

void CMenu::Update()
{
    if (!IsEnabled())
        return;

    Construct();
}

void CMenu::Construct()
{
    for (auto &pSubmenu : GetSubmenus())
    {
        if (!pSubmenu.get())
            continue;
        pSubmenu->Update();
    }
}

std::string_view CMenu::GetName()
{
    return m_Name;
}

void CMenu::SetName(const std::string Name)
{
    m_Name = std::move(Name);
}

const std::vector<std::unique_ptr<CMenu>> &CMenu::GetSubmenus()
{
    return m_pSubmenus;
}

void CMenu::Enable(const bool bEnabled)
{
    m_bEnabled = bEnabled;
}

bool CMenu::IsEnabled()
{
    return m_bEnabled;
}

/* =================*/

/* === CMandlMenu ===*/
#define MANDLMENU_DEFAULT_ITER_COUNT (std::uint16_t)1000

CMandlMenu::CMandlMenu()
{
    SetName("Mandelbrot Set Menu");

    m_pSettingsMenu = &AddSubmenu<CSettingsMenu>();
    m_pAboutMenu = &AddSubmenu<CAboutMenu>();
}

CMandlMenu::~CMandlMenu()
{
    m_pSettingsMenu = nullptr;
    m_pAboutMenu = nullptr;
}

void CMandlMenu::Construct()
{
    if (!ImGui::BeginMainMenuBar())
        return;

    ImGui::Text("%s", std::string(GetName()).c_str());
    ImGui::Separator();

    CMenu::Construct();

    // m_bWasGenPressed = ImGui::Button("Generate");
    m_bWasGenPressed = false;
#ifndef NDEBUG
    if (HasRequestedGeneration())
        ImGui::DebugLog("Requested Generation!\n");
#endif

    Uint32 iIterCount = 0;
    if(GetSettingsMenu().IsShowingIterations(iIterCount))
    {
        ImGui::Separator();
        ImGui::Text("Iterations: %u", iIterCount);
    }

    glm::dvec2 vecViewPos = glm::dvec2(0.0, 0.0);
    if (GetSettingsMenu().IsShowingViewPos(vecViewPos))
    {
        ImGui::Separator();
        ImGui::Text("View Position: (%lf, %lf)", vecViewPos.x, vecViewPos.y);
    }

    double flZoomFactor = 1.0;
    if (GetSettingsMenu().IsShowingZoomFactor(flZoomFactor))
    {
        ImGui::Separator();
        ImGui::Text("Zoom: %lf", 1.0 / flZoomFactor);
    }

    Uint64 iFPSCount = 0;
    if (GetSettingsMenu().IsShowingFPS(iFPSCount))
    {
        ImGui::Separator();
        ImGui::Text("%lu FPS", iFPSCount);
    }

    ImGui::EndMainMenuBar();
}

bool CMandlMenu::HasRequestedGeneration()
{
    return m_bWasGenPressed;
}

CSettingsMenu &CMandlMenu::GetSettingsMenu()
{
    if (!m_pSettingsMenu)
        throw std::runtime_error(std::string("Failed to get the settings menu!\n"));

    return *m_pSettingsMenu;
}
/* =================*/

/* === CAboutMenu ===*/

CAboutMenu::CAboutMenu()
{
    SetName("About");
}
CAboutMenu::~CAboutMenu()
{
}

void CAboutMenu::Construct()
{
    if (!ImGui::BeginMenu(std::string(GetName()).c_str()))
        return;

    ImGui::Text("Mandelbrot Set Visualizer / Generator\nMade by HoBoJoSins 2026-");
    ImGui::Separator();
    ImGui::Text("Usage:\n\nYou can toggle this menu by using the ESC key.\n\nYou can change the generation settings such as the iteration count in the Settings tab.");

    CMenu::Construct();
    ImGui::EndMenu();
}

/* =================*/

/* === CSettingsMenu === */

#define SETTINGS_DEFAULT_ITERATIONS (Uint32)500
#define SETTINGS_AUTO_ITERATIONS_BASE (Uint32)50
#define SETTINGS_FPS_REFRESH_TIME_INTERVAL (1.f / 3.f) // 1/3 of a second.

CSettingsMenu::CSettingsMenu()
{
    SetName("Settings");

    m_bAutoIter = true;
    SetIterCount(SETTINGS_DEFAULT_ITERATIONS);
    m_iFPSCount = 0;

    m_bShowFPS = false;
    m_bShowViewPos = false;
    m_bShowZoom = false;
    m_bShowIterations = false;

    m_pViewPos = nullptr;
    m_pZoomFactor = nullptr;

    m_iPrevTime = SDL_GetTicks();
    m_iNextFPSRefreshTime = m_iPrevTime;
}
CSettingsMenu::~CSettingsMenu()
{
}

void CSettingsMenu::Construct()
{
    if (!ImGui::BeginMenu(std::string(GetName()).c_str()))
        return;

    ImGui::Checkbox("Auto Iterations", &m_bAutoIter);
    if (!m_bAutoIter)
    {
        ImGui::Text("Iterations: ");

        ImGui::SameLine();

        int iTempIterCount = m_iIterCount;
        ImGui::InputInt("##CSettingsMenu_Input_IterCounter", &iTempIterCount, 50, 200);
        SetIterCount(iTempIterCount);

        m_iIterCount = GetIterCount();
    }

    // HACK AF
    if (m_pZoomFactor && m_pViewPos)
    {
        double flTempZoomFactor = 1.0 / *m_pZoomFactor;

        ImGui::Text("View Position X: ");
        ImGui::SameLine();

        ImGui::InputDouble("##CSettingsMenu_Input_ViewX", &m_pViewPos->x);

        ImGui::Text("View Position Y: ");
        ImGui::SameLine();
        ImGui::InputDouble("##CSettingsMenu_Input_ViewY", &m_pViewPos->y);

        ImGui::Text("Zoom: ");
        ImGui::SameLine();

        ImGui::InputDouble("##CSettingsMenu_Input_Zoom", &flTempZoomFactor);

        m_pViewPos->x = m_pViewPos->x >= -1.0 && m_pViewPos->x <= 1.0 ? m_pViewPos->x : m_pViewPos->x > 0.0 ? 1.0
                                                                                                            : -1.0;
        m_pViewPos->y = m_pViewPos->y >= -1.0 && m_pViewPos->y <= 1.0 ? m_pViewPos->y : m_pViewPos->y > 0.0 ? 1.0
                                                                                                            : -1.0;
        flTempZoomFactor = flTempZoomFactor > 0.0 && flTempZoomFactor < DBL_MAX ? flTempZoomFactor : 1.0;

        *m_pZoomFactor = 1.0 / flTempZoomFactor;
    }

    ImGui::Checkbox("Show Iterations", &m_bShowIterations);
    ImGui::Checkbox("Show View Position", &m_bShowViewPos);
    ImGui::Checkbox("Show Zoom", &m_bShowZoom);
    ImGui::Checkbox("Show FPS", &m_bShowFPS);

    CMenu::Construct();
    ImGui::EndMenu();
}

void CSettingsMenu::SetIterCount(const Uint32 iIters)
{
    m_iIterCount = static_cast<Uint32>(iIters) > 0 ? iIters : 50;
}

Uint32 CSettingsMenu::GetIterCount()
{
    if(m_bAutoIter && m_pZoomFactor)
    {
        return *m_pZoomFactor < 1.0 ? static_cast<Uint32>(static_cast<double>(SETTINGS_AUTO_ITERATIONS_BASE) + (100.0 * glm::log(1.0 / *m_pZoomFactor))) : SETTINGS_AUTO_ITERATIONS_BASE;
    }
    return m_iIterCount;
}

bool CSettingsMenu::IsShowingFPS(Uint64 &iFPSCount)
{
    const Uint64 iCurTime = SDL_GetTicks();
    if (m_bShowFPS && iCurTime >= m_iNextFPSRefreshTime)
    {
        const float flDeltaTime = static_cast<float>(iCurTime - m_iPrevTime) / static_cast<float>(SDL_MS_PER_SECOND);

        m_iFPSCount = static_cast<Uint64>(1.f / flDeltaTime);
        m_iNextFPSRefreshTime = iCurTime + static_cast<Uint64>(static_cast<float>(SDL_MS_PER_SECOND) * SETTINGS_FPS_REFRESH_TIME_INTERVAL);
    }
    m_iPrevTime = iCurTime;
    
    iFPSCount = m_iFPSCount;
    return m_bShowFPS;
}

void CSettingsMenu::SetViewPosPtr(glm::dvec2 *pViewPos)
{
    m_pViewPos = pViewPos;
}

bool CSettingsMenu::IsShowingViewPos(glm::dvec2 &vecViewPos)
{
    if (m_bShowViewPos && m_pViewPos != nullptr)
    {
        vecViewPos = *m_pViewPos;
        return true;
    }
    return false;
}

void CSettingsMenu::SetZoomFactorPtr(double *pZoomFactor)
{
    m_pZoomFactor = pZoomFactor;
}

bool CSettingsMenu::IsShowingZoomFactor(double &flZoomFactor)
{
    if (m_bShowZoom && m_pZoomFactor != nullptr)
    {
        flZoomFactor = *m_pZoomFactor;
        return true;
    }
    return false;
}

bool CSettingsMenu::IsShowingIterations(Uint32 &iIterCount)
{
    if(m_bShowIterations)
    {
        iIterCount = GetIterCount();
        return true;
    }
    return false;
}

/* =================*/
