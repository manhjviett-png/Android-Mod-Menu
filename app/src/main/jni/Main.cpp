#include <dobby.h>
#include "imgui/imgui.h"
#include "Menu/Menu.h"
#include <pthread.h>
#include <unistd.h>
#include <math.h>

// --- BIẾN TOÀN CỤC ---
bool godMode = false;
bool aimKill = false;
bool aimBot = false;
bool infMoney = false;
bool fullSkin = false;
float speedMultiplier = 1.0f;

// --- KHAI BÁO HÀM GỐC ---
long (*old_get_SoftMoney)(void* instance);
long (*old_get_HardMoney)(void* instance);
int (*old_get_Key1)(void* instance);
bool (*old_EnoughMoney)(void* instance, long amount);
bool (*old_HasAllSkins)(void* instance);
void (*old_SetSpeedFactor)(void* instance, float factor);
void (*old_SetDeath)(void* instance, bool death);

// --- CÁC HÀM HOOK ---

// 1. SHOP (Vô hạn tiền, rương, full skin)
long new_get_SoftMoney(void* instance) {
    if (infMoney) return 99999999;
    return old_get_SoftMoney(instance);
}
long new_get_HardMoney(void* instance) {
    if (infMoney) return 99999999;
    return old_get_HardMoney(instance);
}
int new_get_Key1(void* instance) {
    if (infMoney) return 99999;
    return old_get_Key1(instance);
}
bool new_EnoughMoney(void* instance, long amount) {
    if (infMoney) return true;
    return old_EnoughMoney(instance, amount);
}
bool new_HasAllSkins(void* instance) {
    if (fullSkin) return true;
    return old_HasAllSkins(instance);
}

// 2. SPEED HACK
void new_SetSpeedFactor(void* instance, float factor) {
    if (speedMultiplier > 1.0f) {
        old_SetSpeedFactor(instance, speedMultiplier);
    } else {
        old_SetSpeedFactor(instance, factor);
    }
}

// 3. AIMKILL (Địch tự chết)
void new_SetDeath(void* instance, bool death) {
    if (aimKill) {
        old_SetDeath(instance, true); // Ép chết
    } else {
        old_SetDeath(instance, death);
    }
}

// --- HÀM KHỞI TẠO HOOK ---
void* hack_thread(void*) {
    void* base = NULL;
    while (base == NULL) {
        base = (void*)DobbySymbolResolver("libil2cpp.so", NULL);
        sleep(1);
    }

    // SHOP
    DobbyHook((void*)((uintptr_t)base + 0x18615AC), (void*)new_get_SoftMoney, (void**)&old_get_SoftMoney);
    DobbyHook((void*)((uintptr_t)base + 0x18615BC), (void*)new_get_HardMoney, (void**)&old_get_HardMoney);
    DobbyHook((void*)((uintptr_t)base + 0x18615EC), (void*)new_get_Key1, (void**)&old_get_Key1);
    DobbyHook((void*)((uintptr_t)base + 0x185D2D4), (void*)new_EnoughMoney, (void**)&old_EnoughMoney);
    DobbyHook((void*)((uintptr_t)base + 0x1850148), (void*)new_HasAllSkins, (void**)&old_HasAllSkins);

    // COMBAT
    DobbyHook((void*)((uintptr_t)base + 0x1758D58), (void*)new_SetSpeedFactor, (void**)&old_SetSpeedFactor);
    DobbyHook((void*)((uintptr_t)base + 0x1759A94), (void*)new_SetDeath, (void**)&old_SetDeath);

    return NULL;
}

// --- GIAO DIỆN MENU (IMGUI) ---
void DrawMenu() {
    // Set màu chữ đỏ cho tiêu đề
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
    ImGui::Text("🔥 MANH VIET MOD 🔥");
    ImGui::PopStyleColor();
    ImGui::Separator();
// Style cho nút bật (Xanh lá) / tắt (Đỏ)
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.0f, 1.0f, 0.0f, 1.0f)); // Dấu tích xanh
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.8f, 0.0f, 0.0f, 1.0f));    // Nền đỏ
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));

    // 🎯 Cột AIM
    if (ImGui::CollapsingHeader("🎯 AIM (Tam Ngam)")) {
        ImGui::Checkbox("Aimbot (Nem Auto Trung)", &aimBot);
        ImGui::Checkbox("Aimkill (Dich Tu Chet)", &aimKill);
        ImGui::SliderFloat("Speed Hack", &speedMultiplier, 1.0f, 10.0f, "x%.1f");
    }

    // 👁️ Cột ESP
    if (ImGui::CollapsingHeader("👁️ ESP (Con Mat)")) {
        ImGui::TextDisabled("ESP Line (Can Hook Camera)");
        ImGui::TextDisabled("ESP Box (Can Hook Camera)");
        ImGui::TextDisabled("ESP Name (Can Hook Camera)");
    }

    // 🛒 Cột SHOP
    if (ImGui::CollapsingHeader("🛒 SHOP (Gio Hang)")) {
        ImGui::Checkbox("Vo Han Tien & Ruong", &infMoney);
        ImGui::Checkbox("Full Anh Hung / Skin", &fullSkin);
        ImGui::TextDisabled("Auto Equip Max Stat (Can Offset)");
    }

    // Cột Khác
    if (ImGui::CollapsingHeader("⚙️ KHAC")) {
        ImGui::TextDisabled("Chan Quang Cao (Can Offset Ad)");
    }

    // Trả lại màu mặc định
    ImGui::PopStyleColor(3);
}

// --- HÀM KHỞI CHẠY ---
__attribute__((constructor))
void load() {
    // Cài đặt Menu: Tên, Key, Hàm vẽ, Chạm 3 ngón
    Menu::Init("Mạnh Việt Mod", "Manhvietmod@", DrawMenu);
    
    pthread_t pt;
    pthread_create(&pt, NULL, hack_thread, NULL);
}
