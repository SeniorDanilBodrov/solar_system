#include <windows.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

class TBody {
protected:
    std::wstring m_name;
    float m_x;
    float m_y;
    const TBody* m_center;
    float m_orbitRadius;
    std::vector<std::shared_ptr<TBody>> m_satellites;
    float m_speed;
    float m_size;
    COLORREF m_color;
    float m_angleDegrees;

public:
    TBody(const std::wstring& name,
          const TBody* center,
          const float orbitRadius,
          const float speed,
          const float size,
          const COLORREF color)
        : m_name(name),
          m_x(0.0f),
          m_y(0.0f),
          m_center(center),
          m_orbitRadius(orbitRadius),
          m_speed(speed),
          m_size(size),
          m_color(color),
          m_angleDegrees(0.0f) {}

    virtual ~TBody() {}

    void addSatellite(const std::shared_ptr<TBody>& satellite) {
        m_satellites.push_back(satellite);
    }

    virtual std::string bodyType() const = 0;

    virtual void rotate(const float baseStepDegrees) {
        if (m_center != nullptr) {
            m_angleDegrees += baseStepDegrees * m_speed;
            while (m_angleDegrees >= 360.0f) {
                m_angleDegrees -= 360.0f;
            }

            const float angleRad = m_angleDegrees * 3.1415926535f / 180.0f;
            m_x = m_center->getX() + m_orbitRadius * std::cos(angleRad);
            m_y = m_center->getY() + m_orbitRadius * std::sin(angleRad);
        }

        for (std::size_t i = 0; i < m_satellites.size(); ++i) {
            m_satellites[i]->rotate(baseStepDegrees);
        }
    }

    virtual void draw(HDC hdc, const bool drawOrbit) const {
        if (drawOrbit && m_center != nullptr) {
            HPEN orbitPen = CreatePen(PS_SOLID, 1, RGB(90, 90, 90));
            HPEN oldPen = (HPEN)SelectObject(hdc, orbitPen);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));

            Ellipse(hdc,
                    (int)(m_center->getX() - m_orbitRadius),
                    (int)(m_center->getY() - m_orbitRadius),
                    (int)(m_center->getX() + m_orbitRadius),
                    (int)(m_center->getY() + m_orbitRadius));

            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(orbitPen);
        }

        HBRUSH bodyBrush = CreateSolidBrush(m_color);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, bodyBrush);
        HPEN oldPen = (HPEN)SelectObject(hdc, GetStockObject(NULL_PEN));

        Ellipse(hdc,
                (int)(m_x - m_size),
                (int)(m_y - m_size),
                (int)(m_x + m_size),
                (int)(m_y + m_size));

        SelectObject(hdc, oldPen);
        SelectObject(hdc, oldBrush);
        DeleteObject(bodyBrush);


        SetTextColor(hdc, RGB(210, 210, 210));
        SetBkMode(hdc, TRANSPARENT);
        const int tx = (int)(m_x + m_size + 4);
        const int ty = (int)(m_y - m_size - 2);
        TextOutW(hdc, tx, ty, m_name.c_str(), (int)m_name.size());

        for (std::size_t i = 0; i < m_satellites.size(); ++i) {
            m_satellites[i]->draw(hdc, true);
        }
    }

    float getX() const { return m_x; }
    float getY() const { return m_y; }
};

class Sun : public TBody {
public:
    Sun(const std::wstring& name,
        const float x,
        const float y,
        const float size,
        const COLORREF color)
        : TBody(name, nullptr, 0.0f, 0.0f, size, color) {
        m_x = x;
        m_y = y;
    }

    virtual std::string bodyType() const { return "Sun"; }

    virtual void rotate(const float baseStepDegrees) {
        for (std::size_t i = 0; i < m_satellites.size(); ++i) {
            m_satellites[i]->rotate(baseStepDegrees);
        }
    }
};

class Planet : public TBody {
public:
    Planet(const std::wstring& name,
           const TBody* center,
           const float orbitRadius,
           const float speed,
           const float size,
           const COLORREF color)
        : TBody(name, center, orbitRadius, speed, size, color) {}

    virtual std::string bodyType() const { return "Planet"; }
};

class Satellite : public TBody {
public:
    Satellite(const std::wstring& name,
              const TBody* center,
              const float orbitRadius,
              const float speed,
              const float size,
              const COLORREF color)
        : TBody(name, center, orbitRadius, speed, size, color) {}

    virtual std::string bodyType() const { return "Satellite"; }
};

std::shared_ptr<Sun> g_sun;
float g_timeMultiplier = 1.0f;
const float g_baseStepDegrees = 10.0f / 60.0f;

void InitSolarSystem(const int width, const int height) {
    const float cx = (float)width / 2.0f;
    const float cy = (float)height / 2.0f;
    const float maxOrbitRadiusAU = 228.0f;
    const float minDim = (width < height) ? (float)width : (float)height;
    const float marginPx = 60.0f;
    const float maxOrbitPx = (minDim / 2.0f) - marginPx;
    float orbitScale = 1.0f;
    if (maxOrbitPx > 10.0f) {
        orbitScale = maxOrbitPx / maxOrbitRadiusAU;
    }

    g_sun.reset(new Sun(L"Солнце", cx, cy, 16.0f, RGB(255, 215, 0)));

    std::shared_ptr<Planet> mercury(new Planet(L"Меркурий", g_sun.get(), 58.0f * orbitScale, 0.416f, 4.0f, RGB(170, 170, 170)));
    std::shared_ptr<Planet> venus(new Planet(L"Венера", g_sun.get(), 108.0f * orbitScale, 0.416f, 6.0f, RGB(230, 180, 70)));
    std::shared_ptr<Planet> earth(new Planet(L"Земля", g_sun.get(), 150.0f * orbitScale, 0.1f, 7.0f, RGB(70, 130, 255)));
    std::shared_ptr<Planet> mars(new Planet(L"Марс", g_sun.get(), 228.0f * orbitScale, 0.053f, 5.0f, RGB(200, 70, 50)));

    std::shared_ptr<Satellite> moon(new Satellite(L"Луна", earth.get(), 15.0f * orbitScale, 1.3f, 2.0f, RGB(230, 230, 230)));
    std::shared_ptr<Satellite> phobos(new Satellite(L"Фобос", mars.get(), 7.0f * orbitScale, 114.4f, 2.0f, RGB(190, 190, 190)));
    std::shared_ptr<Satellite> deimos(new Satellite(L"Деймос", mars.get(), 12.0f * orbitScale, 30.4f, 2.0f, RGB(160, 160, 160)));

    g_sun->addSatellite(mercury);
    g_sun->addSatellite(venus);
    g_sun->addSatellite(earth);
    g_sun->addSatellite(mars);

    earth->addSatellite(moon);
    mars->addSatellite(phobos);
    mars->addSatellite(deimos);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            InitSolarSystem(rc.right - rc.left, rc.bottom - rc.top);
            SetTimer(hwnd, 1, 16, NULL);
            return 0;
        }
        case WM_SIZE: {
            const int width = LOWORD(lParam);
            const int height = HIWORD(lParam);
            InitSolarSystem(width, height);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_TIMER: {
            if (g_sun) {
                g_sun->rotate(g_baseStepDegrees * g_timeMultiplier);
            }
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_KEYDOWN: {
            if (wParam == VK_UP) {
                g_timeMultiplier += 0.2f;
            } else if (wParam == VK_DOWN) {
                g_timeMultiplier -= 0.2f;
                if (g_timeMultiplier < 0.2f) {
                    g_timeMultiplier = 0.2f;
                }
            } else if (wParam == VK_ESCAPE) {
                DestroyWindow(hwnd);
            }
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            RECT rc;
            GetClientRect(hwnd, &rc);
            HBRUSH bg = CreateSolidBrush(RGB(10, 10, 25));
            FillRect(hdc, &rc, bg);
            DeleteObject(bg);


            HFONT font = CreateFontW(
                18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
                L"Segoe UI");
            HFONT oldFont = (HFONT)SelectObject(hdc, font);

            SetTextColor(hdc, RGB(200, 200, 200));
            SetBkMode(hdc, TRANSPARENT);
            const wchar_t* hint = L"UP/DOWN — скорость, ESC — выход";
            TextOutW(hdc, 10, 10, hint, (int)wcslen(hint));

            if (g_sun) {
                g_sun->draw(hdc, false);
            }

            SelectObject(hdc, oldFont);
            DeleteObject(font);

            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    const char CLASS_NAME[] = "SolarSystemWindowClass";

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0,
        CLASS_NAME,
        "Solar System Simulation - WinAPI/GDI",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1280,
        900,
        NULL,
        NULL,
        hInst,
        NULL);

    if (hwnd == NULL) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
