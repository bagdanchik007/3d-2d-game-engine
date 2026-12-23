#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>

#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/Scene.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using Engine::Math::Vec3;
    using Engine::ECS::Entity;
    constexpr COLORREF kBackground = RGB(15, 21, 31);
    constexpr COLORREF kPanel = RGB(23, 31, 44);
    constexpr COLORREF kBorder = RGB(45, 59, 75);
    constexpr COLORREF kText = RGB(225, 233, 241);
    constexpr COLORREF kMuted = RGB(146, 164, 183);
    constexpr COLORREF kAccent = RGB(48, 191, 176);
    constexpr COLORREF kGold = RGB(250, 188, 76);

    struct Object
    {
        Entity entity;
        COLORREF color;
        Engine::Physics::RigidBody* body = nullptr;
    };
    struct Hit
    {
        RECT rect;
        int action;
    };
    struct Shape
    {
        std::array<POINT, 4> points;
        COLORREF color;
        float depth;
        int object;
    };

    COLORREF Shade(COLORREF c, float f)
    {
        return RGB(static_cast<int>(GetRValue(c) * f), static_cast<int>(GetGValue(c) * f),
            static_cast<int>(GetBValue(c) * f));
    }

    class Showcase
    {
    public:
        int Run(HINSTANCE instance)
        {
            WNDCLASSW cls{};
            cls.lpfnWndProc = WindowProc;
            cls.hInstance = instance;
            cls.lpszClassName = L"EnginePortfolioSoftware";
            cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
            if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
                return 1;
            HWND window = CreateWindowExW(0, cls.lpszClassName, L"Engine Lab - Software Preview",
                WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1240, 800,
                nullptr, nullptr, instance, this);
            if (!window) return 1;
            ShowWindow(window, SW_SHOW);
            UpdateWindow(window);
            MSG message{};
            while (GetMessageW(&message, nullptr, 0, 0) > 0)
            {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            return static_cast<int>(message.wParam);
        }

    private:
        static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
        {
            auto* self = reinterpret_cast<Showcase*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            if (msg == WM_NCCREATE)
            {
                self = static_cast<Showcase*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            }
            return self ? self->Handle(hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
        }

        LRESULT Handle(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
        {
            switch (msg)
            {
            case WM_CREATE:
                m_Font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
                m_TitleFont = CreateFontW(-24, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
                Reset();
                m_Last = GetTickCount64();
                SetTimer(hwnd, 1, 16, nullptr);
                return 0;
            case WM_TIMER:
            {
                const auto now = GetTickCount64();
                const float dt = std::min(static_cast<float>(now - m_Last) / 1000.0f, 0.1f);
                m_Last = now;
                if (m_Mode == 2 && m_Playing)
                {
                    m_World->Update(dt);
                    for (const auto& object : m_Objects)
                    {
                        if (object.body)
                            m_Scene->GetRegistry().GetComponent<Engine::Scene::TransformComponent>(object.entity).Position =
                                object.body->GetPosition();
                    }
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            case WM_GETMINMAXINFO:
                reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = {900, 550};
                return 0;
            case WM_PAINT:
            {
                PAINTSTRUCT ps{};
                HDC screen = BeginPaint(hwnd, &ps);
                RECT client{};
                GetClientRect(hwnd, &client);
                m_Width = client.right;
                m_Height = client.bottom;
                if (m_Width > 0 && m_Height > 0)
                {
                    HDC dc = CreateCompatibleDC(screen);
                    HBITMAP bitmap = CreateCompatibleBitmap(screen, m_Width, m_Height);
                    auto old = SelectObject(dc, bitmap);
                    Draw(dc, client);
                    BitBlt(screen, 0, 0, m_Width, m_Height, dc, 0, 0, SRCCOPY);
                    SelectObject(dc, old);
                    DeleteObject(bitmap);
                    DeleteDC(dc);
                }
                EndPaint(hwnd, &ps);
                return 0;
            }
            case WM_LBUTTONDOWN:
            {
                const POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
                for (const auto& hit : m_Hits)
                {
                    if (PtInRect(&hit.rect, p))
                    {
                        Action(hit.action);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                for (auto it = m_Shapes.rbegin(); it != m_Shapes.rend(); ++it)
                {
                    HRGN region = CreatePolygonRgn(it->points.data(), 4, WINDING);
                    const bool contains = region && PtInRegion(region, p.x, p.y);
                    if (region) DeleteObject(region);
                    if (contains)
                    {
                        m_Selected = it->object;
                        break;
                    }
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            case WM_RBUTTONDOWN:
                m_Dragging = true;
                m_MouseX = GET_X_LPARAM(lp);
                SetCapture(hwnd);
                return 0;
            case WM_MOUSEMOVE:
                if (m_Dragging)
                {
                    const int x = GET_X_LPARAM(lp);
                    m_Yaw += static_cast<float>(x - m_MouseX) * 0.01f;
                    m_MouseX = x;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            case WM_RBUTTONUP:
            case WM_CAPTURECHANGED:
                m_Dragging = false;
                if (GetCapture() == hwnd) ReleaseCapture();
                return 0;
            case WM_MOUSEWHEEL:
                m_Zoom = std::clamp(m_Zoom * (GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1.1f : 0.9f), 0.5f, 2.0f);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            case WM_DESTROY:
                KillTimer(hwnd, 1);
                DeleteObject(m_Font);
                DeleteObject(m_TitleFont);
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcW(hwnd, msg, wp, lp);
            }
        }

        void Add(const char* name, Vec3 pos, Vec3 scale, COLORREF color,
            const Engine::Physics::RigidBodyDef* body = nullptr)
        {
            const Entity entity = m_Scene->CreateEntity(name);
            auto& t = m_Scene->GetRegistry().GetComponent<Engine::Scene::TransformComponent>(entity);
            t.Position = pos;
            t.Scale = scale;
            m_Objects.push_back({entity, color, body ? m_World->CreateBody(*body) : nullptr});
        }

        void Reset()
        {
            m_Objects.clear();
            m_Scene = std::make_unique<Engine::Scene::Scene>();
            m_World = std::make_unique<Engine::Physics::PhysicsWorld>();
            m_Selected = -1;
            m_Yaw = 0.60f;
            m_Zoom = 1.0f;
            m_Playing = m_Mode == 2;
            if (m_Mode == 0)
            {
                Add("Platform", {0,-0.5f,0}, {8.4f,0.6f,8.4f}, RGB(47,76,96));
                for (int x = -4; x <= 4; ++x)
                    for (int z = -4; z <= 4; ++z)
                        Add("Tile", {static_cast<float>(x) * 0.9f,-0.13f,static_cast<float>(z) * 0.9f}, {0.86f,0.12f,0.86f},
                            (std::abs(x) == 4 || std::abs(z) == 4) ? RGB(40,160,151) : RGB(61,88,108));
                Add("Core pedestal", {0,0.15f,0}, {2.1f,0.4f,2.1f}, RGB(40,170,160));
                Add("Core housing", {0,1.2f,0}, {1.5f,1.7f,1.5f}, RGB(239,135,47));
                Add("Core cap", {0,2.15f,0}, {1.7f,0.25f,1.7f}, kGold);
                for (int i = 0; i < 4; ++i)
                    Add("Beacon", {(i & 1) ? 2.6f : -2.6f,0.4f,(i & 2) ? 2.6f : -2.6f},
                        {0.6f,0.9f,0.6f}, kAccent);
                m_Selected = 83;
            }
            else
            {
                Engine::Physics::RigidBodyDef floor;
                floor.Position = {0,-0.5f,0};
                floor.HalfExtents = {5,0.5f,2};
                floor.IsStatic = true;
                Add("Floor", floor.Position, floor.HalfExtents * 2.0f, kAccent, &floor);
                for (int i = 0; i < 7; ++i)
                {
                    Engine::Physics::RigidBodyDef box;
                    box.Position = {static_cast<float>(i-3)*1.25f,3.0f+static_cast<float>(i%3)*0.5f,0};
                    box.HalfExtents = {0.38f,0.38f,0.38f};
                    box.Restitution = static_cast<float>(i)/7.0f;
                    Add("Dynamic box", box.Position, box.HalfExtents * 2.0f,
                        RGB(245-i*20,130,55+i*20), &box);
                }
            }
        }

        void Action(int action)
        {
            if (action == 0 || action == 2) { m_Mode = action; Reset(); }
            else if (action == 3) Reset();
            else if (action == 4)
            {
                Engine::Physics::RigidBodyDef box;
                box.Position = {0,3,0};
                box.HalfExtents = {0.3f,0.3f,0.3f};
                Add("New object", box.Position, {0.6f,0.6f,0.6f}, kGold, m_Mode == 2 ? &box : nullptr);
                m_Selected = static_cast<int>(m_Objects.size()) - 1;
            }
            else if (action == 5) m_Playing = !m_Playing;
            else if (action >= 100) m_Selected = action - 100;
            else if (action >= 10 && action <= 15 && m_Selected >= 0 &&
                static_cast<size_t>(m_Selected) < m_Objects.size())
            {
                auto& object = m_Objects[static_cast<size_t>(m_Selected)];
                auto& t = m_Scene->GetRegistry().GetComponent<Engine::Scene::TransformComponent>(object.entity);
                float* axis = action < 12 ? &t.Position.x : action < 14 ? &t.Position.y : &t.Position.z;
                *axis += (action % 2 == 0 ? -0.25f : 0.25f);
                if (object.body) object.body->SetPosition(t.Position);
            }
        }

        static void Fill(HDC dc, RECT r, COLORREF color)
        {
            HBRUSH brush = CreateSolidBrush(color);
            FillRect(dc, &r, brush);
            DeleteObject(brush);
        }

        void Text(HDC dc, int x, int y, const std::wstring& text, COLORREF color = kText, bool title = false)
        {
            SelectObject(dc, title ? m_TitleFont : m_Font);
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, color);
            TextOutW(dc, x, y, text.c_str(), static_cast<int>(text.size()));
        }

        void Button(HDC dc, RECT r, const std::wstring& label, int action, bool active = false)
        {
            Fill(dc, r, active ? RGB(25,112,106) : RGB(39,53,69));
            Text(dc, r.left+9, r.top+6, label, active ? RGB(255,255,255) : kText);
            m_Hits.push_back({r, action});
        }

        POINT Project(float x, float y, float z) const
        {
            const float depth = std::sin(m_Yaw)*x + std::cos(m_Yaw)*z;
            const float horizontal = std::cos(m_Yaw)*x - std::sin(m_Yaw)*z;
            const float scale = m_Scale * m_Zoom;
            return {static_cast<LONG>(m_CenterX + horizontal*scale),
                static_cast<LONG>(m_CenterY + (depth*0.43f-y*0.9f)*scale)};
        }

        void DrawScene(HDC dc, RECT view)
        {
            m_CenterX = static_cast<float>(view.left+view.right)*0.5f;
            m_CenterY = static_cast<float>(view.top+view.bottom)*0.5f + 15.0f;
            const float width = static_cast<float>(view.right-view.left);
            const float height = static_cast<float>(view.bottom-view.top);
            m_Scale = std::max(8.0f, std::min(width/15.0f, height/9.0f));
            m_Shapes.clear();
            for (size_t i = 0; i < m_Objects.size(); ++i)
            {
                const auto& obj = m_Objects[i];
                auto& t = m_Scene->GetRegistry().GetComponent<Engine::Scene::TransformComponent>(obj.entity);
                const Vec3 p = obj.body ? obj.body->GetPosition() : t.Position;
                const Vec3 h = t.Scale * 0.5f;
                const float x0=p.x-h.x, x1=p.x+h.x, y0=p.y-h.y, y1=p.y+h.y, z0=p.z-h.z, z1=p.z+h.z;
                const float depth = (std::sin(m_Yaw)*p.x + std::cos(m_Yaw)*p.z)*0.9f + p.y*0.43f;
                auto face = [&](std::array<POINT,4> points, float shade, float offset)
                {
                    const float order = i == 0 ? -1000.0f : depth + offset;
                    m_Shapes.push_back({points,Shade(obj.color,shade),order,static_cast<int>(i)});
                };
                if (std::sin(m_Yaw) >= 0)
                    face({Project(x1,y0,z0),Project(x1,y0,z1),Project(x1,y1,z1),Project(x1,y1,z0)},0.70f,h.x*std::sin(m_Yaw)*0.9f);
                else
                    face({Project(x0,y0,z0),Project(x0,y0,z1),Project(x0,y1,z1),Project(x0,y1,z0)},0.70f,-h.x*std::sin(m_Yaw)*0.9f);
                if (std::cos(m_Yaw) >= 0)
                    face({Project(x0,y0,z1),Project(x1,y0,z1),Project(x1,y1,z1),Project(x0,y1,z1)},0.82f,h.z*std::cos(m_Yaw)*0.9f);
                else
                    face({Project(x0,y0,z0),Project(x1,y0,z0),Project(x1,y1,z0),Project(x0,y1,z0)},0.82f,-h.z*std::cos(m_Yaw)*0.9f);
                face({Project(x0,y1,z0),Project(x1,y1,z0),Project(x1,y1,z1),Project(x0,y1,z1)},1.0f,h.y*0.43f);
            }
            std::stable_sort(m_Shapes.begin(), m_Shapes.end(), [](const Shape& a, const Shape& b) { return a.depth < b.depth; });
            for (const auto& shape : m_Shapes)
            {
                HBRUSH brush = CreateSolidBrush(shape.color);
                HPEN pen = CreatePen(PS_SOLID, 1, shape.object == m_Selected ? kGold : shape.color);
                auto oldBrush = SelectObject(dc, brush);
                auto oldPen = SelectObject(dc, pen);
                Polygon(dc, shape.points.data(), 4);
                SelectObject(dc, oldPen);
                SelectObject(dc, oldBrush);
                DeleteObject(pen);
                DeleteObject(brush);
            }
        }

        void Draw(HDC dc, RECT client)
        {
            m_Hits.clear();
            Fill(dc, client, kBackground);
            const int w=m_Width, h=m_Height, left=190, right=235, top=94, footer=44;
            Fill(dc,{0,0,w,top},kPanel);
            Text(dc,18,8,L"ENGINE LAB",kAccent,true);
            Text(dc,188,16,L"C++20  /  Software preview",kMuted);
            Button(dc,{18,47,105,82},L"3D Scene",0,m_Mode==0);
            Button(dc,{113,47,230,82},L"Physics",2,m_Mode==2);
            Button(dc,{342,47,445,82},L"Reset",3);
            Button(dc,{453,47,564,82},L"Add Object",4);
            if (m_Mode==2) Button(dc,{572,47,652,82},m_Playing?L"Pause":L"Play",5);
            Fill(dc,{0,top,left,h-footer},kPanel);
            Fill(dc,{w-right,top,w,h-footer},kPanel);
            Text(dc,12,top+12,L"Scene hierarchy",kAccent);
            int y=top+40;
            for (size_t i=0; i<m_Objects.size() && y<h-footer-20; ++i)
            {
                if (m_Mode==0 && i>=1 && i<=81) continue;
                if (static_cast<int>(i)==m_Selected) Fill(dc,{6,y-2,left-6,y+20},RGB(25,87,86));
                const auto& tag=m_Scene->GetRegistry().GetComponent<Engine::Scene::TagComponent>(m_Objects[i].entity);
                Text(dc,14,y,std::wstring(tag.Name.begin(),tag.Name.end()));
                m_Hits.push_back({{6,y-2,left-6,y+20},100+static_cast<int>(i)});
                y += 23;
            }
            RECT view{left+1,top+1,w-right-1,h-footer-1};
            const int saved=SaveDC(dc);
            IntersectClipRect(dc,view.left,view.top,view.right,view.bottom);
            DrawScene(dc,view);
            RestoreDC(dc,saved);
            Text(dc,w-right+12,top+12,L"Inspector",kAccent);
            if (m_Selected>=0 && static_cast<size_t>(m_Selected)<m_Objects.size())
            {
                const auto& obj=m_Objects[static_cast<size_t>(m_Selected)];
                const auto& tag=m_Scene->GetRegistry().GetComponent<Engine::Scene::TagComponent>(obj.entity);
                const auto& t=m_Scene->GetRegistry().GetComponent<Engine::Scene::TransformComponent>(obj.entity);
                Text(dc,w-right+12,top+43,std::wstring(tag.Name.begin(),tag.Name.end()));
                Text(dc,w-right+12,top+75,L"Position",kMuted);
                const float axes[3]={t.Position.x,t.Position.y,t.Position.z};
                for(int i=0;i<3;++i)
                {
                    const int yy=top+105+i*38;
                    wchar_t label[64]{};
                    swprintf_s(label,64,L"%c  %.2f",L"XYZ"[i],static_cast<double>(axes[i]));
                    Text(dc,w-right+12,yy+5,label);
                    Button(dc,{w-82,yy,w-52,yy+28},L"-",10+i*2);
                    Button(dc,{w-45,yy,w-15,yy+28},L"+",11+i*2);
                }
            }
            else Text(dc,w-right+12,top+43,L"Select an object",kMuted);
            Fill(dc,{0,h-footer,w,h},kPanel);
            Text(dc,15,h-footer+12,L"Software preview  |  Engine ECS + AABB physics  |  Right drag: rotate  |  Wheel: zoom",kMuted);
        }

        int m_Mode=0, m_Selected=-1, m_Width=0, m_Height=0, m_MouseX=0;
        bool m_Playing=false, m_Dragging=false;
        float m_Yaw=0.6f, m_Zoom=1, m_Scale=1, m_CenterX=0, m_CenterY=0;
        ULONGLONG m_Last=0;
        HFONT m_Font=nullptr, m_TitleFont=nullptr;
        std::unique_ptr<Engine::Scene::Scene> m_Scene;
        std::unique_ptr<Engine::Physics::PhysicsWorld> m_World;
        std::vector<Object> m_Objects;
        std::vector<Hit> m_Hits;
        std::vector<Shape> m_Shapes;
    };
}

int RunSoftwareShowcase()
{
    Showcase showcase;
    return showcase.Run(GetModuleHandleW(nullptr));
}
#endif
