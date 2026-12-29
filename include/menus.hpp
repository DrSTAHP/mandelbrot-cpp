#pragma once

#include <memory>
#include <vector>
#include <string>
#include <stdexcept>
#include <SDL3/SDL_stdinc.h>
#include <glm/vec2.hpp>

class CMenu
{
private:
    std::string m_Name;
    std::vector<std::unique_ptr<CMenu>> m_pSubmenus;
    bool m_bEnabled;

protected:
    template <typename MenuSubtype>
    MenuSubtype &AddSubmenu()
    {
        m_pSubmenus.push_back(std::make_unique<MenuSubtype>());
        MenuSubtype *pAddedSubmenu = dynamic_cast<MenuSubtype *>(m_pSubmenus.back().get());
        if (!pAddedSubmenu)
            throw std::runtime_error(std::string("Failed to add a submenu of class ") + std::string(typeid(MenuSubtype).name()) + std::string("\n"));
        return *pAddedSubmenu;
    }
    void SetName(const std::string Name);

    virtual void Construct();

public:
    CMenu();
    virtual ~CMenu();

    void Update();

    std::string_view GetName();
    const std::vector<std::unique_ptr<CMenu>> &GetSubmenus();

    bool IsEnabled();
    void Enable(const bool bEnabled);
};

// Forwards for main menu submenus

class CSettingsMenu;
class CAboutMenu;

// Main Menu
class CMandlMenu : public CMenu
{
private:
    CSettingsMenu *m_pSettingsMenu = nullptr;
    CAboutMenu *m_pAboutMenu = nullptr;

    bool m_bWasGenPressed = false;

protected:
    void Construct();

public:
    CMandlMenu();
    ~CMandlMenu();

    bool HasRequestedGeneration();
    CSettingsMenu &GetSettingsMenu();
};

class CAboutMenu : public CMenu
{
private:
protected:
    void Construct();

public:
    CAboutMenu();
    ~CAboutMenu();
};

class CSettingsMenu : public CMenu
{
private:
    Uint64 m_iPrevTime;
    Uint64 m_iFPSCount;
    Uint64 m_iNextFPSRefreshTime;
    Uint32 m_iIterCount;

    glm::dvec2 *m_pViewPos;
    double *m_pZoomFactor;

    bool m_bAutoIter;
    bool m_bShowFPS;
    bool m_bShowViewPos;
    bool m_bShowZoom;
    bool m_bShowIterations;

protected:
    void Construct();

public:
    CSettingsMenu();
    ~CSettingsMenu();

    void SetIterCount(const Uint32 iIters);
    Uint32 GetIterCount();

    void SetViewPosPtr(glm::dvec2 *pViewPos);
    void SetZoomFactorPtr(double *pZoomFactor);

    bool IsShowingFPS(Uint64 &iFPSCount);
    bool IsShowingViewPos(glm::dvec2 &vecViewPos);
    bool IsShowingZoomFactor(double &flZoomFactor);
    bool IsShowingIterations(Uint32 &iIterCount);
};
