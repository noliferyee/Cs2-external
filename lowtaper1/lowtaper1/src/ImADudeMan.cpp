#include "../ext/memify.h"
#include <Windows.h>
#include <dwmapi.h>
#include "string"
#include <vector>
#include <iostream>

#pragma comment(lib, "dwmapi.lib")

namespace offsets {
	constexpr std::ptrdiff_t ent = 0x1D05458;
	constexpr std::ptrdiff_t hpawn = 0x6B4;
	constexpr std::ptrdiff_t Health = 0x34C;
	constexpr std::ptrdiff_t oldorigin = 0x15B8;
	constexpr std::ptrdiff_t Viewmatrix = 0x1E22220;
}

struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };
struct Matrix { float m[4][4]; };

bool Eyes(const Vec3& pos, Vec2& out, const Matrix& vm, int w, int h) {
    float X = vm.m[0][0] * pos.x + vm.m[0][1] * pos.y + vm.m[0][2] * pos.z + vm.m[0][3];
    float Y = vm.m[1][0] * pos.x + vm.m[1][1] * pos.y + vm.m[1][2] * pos.z + vm.m[1][3];
    float W = vm.m[3][0] * pos.x + vm.m[3][1] * pos.y + vm.m[3][2] * pos.z + vm.m[3][3];
    if (W < 0.01f) return false;
    float inv = 1.0f / W;
    X *= inv; Y *= inv;
    out.x = w / 2 + (X * w / 2);
    out.y = h / 2 - (Y * h / 2);
    return true;
}

void MoveMouse(int dx, int dy)
{
    INPUT input = { 0 };
    input.type = INPUT_MOUSE;
    input.mi.dx = dx;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &input, sizeof(INPUT));
}

int main() {
    memify mem("cs2.exe");
    uintptr_t client = 0;
    while (!client) { client = mem.GetBase("client.dll"); Sleep(100); }

    HWND game = FindWindow(NULL, "Counter-Strike 2");
    RECT r; GetClientRect(game, &r);
    HWND overlay = CreateWindowEx(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        "Static", "", WS_POPUP, 0, 0, r.right, r.bottom, 0, 0, 0, 0);
    SetLayeredWindowAttributes(overlay, RGB(0, 0, 0), 0, LWA_COLORKEY);
    ShowWindow(overlay, SW_SHOW);
    HDC hdc = GetDC(overlay);

    while(true) {
        GetClientRect(game, &r);
        int w = r.right, h = r.bottom;
        PatBlt(hdc, 0, 0, w, h, BLACKNESS);

        Matrix vm = mem.Read<Matrix>(client + offsets::Viewmatrix);
        uintptr_t entlist = mem.Read<uintptr_t>(client + offsets::ent);
        // like 67??
        for (int i = 1; i < 67; i++) {
            uintptr_t list1 = mem.Read<uintptr_t>(entlist + (8 * (i & 0x7FFF) >> 9) + 16);
            uintptr_t player = mem.Read<uintptr_t>(list1 + 120 * (i & 0x1FF));
            uintptr_t pawn = mem.Read<uintptr_t>(player + offsets::hpawn);
            uintptr_t list2 = mem.Read<uintptr_t>(entlist + 0x8 * ((pawn & 0x7FFF) >> 9) + 16);
            uintptr_t ent = mem.Read<uintptr_t>(list2 + 120 * (pawn & 0x7FF));


            int hp = mem.Read<int>(ent + offsets::Health);
            if (hp <= 0 || hp > 100) continue;

            Vec3 origin = mem.Read<Vec3>(ent + offsets::oldorigin);
            Vec3 head = { origin.x, origin.y, origin.z + 70.f };
  
            Vec2 sFeet, shead;


            if (Eyes(origin, sFeet, vm, w, h) && Eyes(head, shead, vm, w, h)) {
                int hBox = (int)(sFeet.y - shead.y);
                int wBox = hBox / 2;
                int x = (int)(shead.x - wBox / 2);
                int y = (int)shead.y;
                HPEN pen = CreatePen(PS_SOLID, 2, RGB(0, 255, 0));
                SelectObject(hdc, pen);
                SelectObject(hdc, GetStockObject(NULL_BRUSH));
                Rectangle(hdc, x, y, x + wBox, y + hBox);
                std::string text = "Health: " + std::to_string(hp);
                TextOutA(hdc, (int)sFeet.x, (int)sFeet.y, text.c_str(), text.size());
                DeleteObject(pen);
               
            }
        }
        Sleep(5);
    }
}
