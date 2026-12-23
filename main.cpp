#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/music_player.h>
#include <plugin-sdk/game_sa/Events.h>
#include <plugin-sdk/game_sa/engine/RsGlobal.h>
#include <plugin-sdk/renderware/imgui/imgui_impl_renderware.h>

#include <mod/thirdparty/imgui/imgui.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

MYMOD(net.jhonny.bocinas, Bocinas, 1.0, Jhonny)

namespace {
constexpr int kButtonCount = 5;
constexpr float kButtonWidth = 86.0f;
constexpr float kButtonHeight = 72.0f;

MusicPlayer g_players[kButtonCount];
int g_currentTrack = -1;
ImVec2 g_positions[kButtonCount] = {
    ImVec2(24.0f, 240.0f), ImVec2(24.0f, 320.0f),
    ImVec2(24.0f, 400.0f), ImVec2(24.0f, 480.0f),
    ImVec2(24.0f, 560.0f)
};
std::string g_bocinaDir;
std::string g_positionsFile;
bool g_pathsReady = false;
bool g_positionsLoaded = false;

void PreparePaths() {
    if (g_pathsReady)
        return;
    g_pathsReady = true;

    const char *base = aml ? aml->GetAndroidDataPath() : nullptr;
    if (!base || !*base) {
        logger->Error("Bocinas: AML Android data path unavailable");
        return;
    }

    g_bocinaDir = std::string(base) + "/bocina";
    if (mkdir(g_bocinaDir.c_str(), 0775) != 0 && access(g_bocinaDir.c_str(), F_OK) != 0)
        logger->Error("Bocinas: cannot create folder %s", g_bocinaDir.c_str());

    g_positionsFile = g_bocinaDir + "/positions.ini";
    logger->Info("Bocinas: audio folder %s", g_bocinaDir.c_str());
}

void LoadPositions() {
    if (g_positionsLoaded)
        return;
    g_positionsLoaded = true;
    PreparePaths();
    if (g_positionsFile.empty())
        return;

    FILE *file = std::fopen(g_positionsFile.c_str(), "r");
    if (!file)
        return;

    for (int i = 0; i < kButtonCount; ++i) {
        float x = 0.0f, y = 0.0f;
        if (std::fscanf(file, "%f %f", &x, &y) == 2 && x >= 0.0f && y >= 0.0f) {
            g_positions[i] = ImVec2(x, y);
        }
    }
    std::fclose(file);
    logger->Info("Bocinas: button positions loaded");
}

void SavePositions() {
    if (g_positionsFile.empty())
        return;
    FILE *file = std::fopen(g_positionsFile.c_str(), "w");
    if (!file) {
        logger->Error("Bocinas: cannot save button positions");
        return;
    }
    for (int i = 0; i < kButtonCount; ++i)
        std::fprintf(file, "%.1f %.1f\n", g_positions[i].x, g_positions[i].y);
    std::fclose(file);
}

void StopAll() {
    for (int i = 0; i < kButtonCount; ++i) {
        if (g_players[i].IsLoaded())
            g_players[i].Stop();
    }
    g_currentTrack = -1;
}

void ToggleTrack(int index) {
    if (index < 0 || index >= kButtonCount)
        return;

    if (g_currentTrack == index && g_players[index].IsPlaying()) {
        g_players[index].Stop();
        g_currentTrack = -1;
        logger->Info("Bocinas: track %d stopped", index + 1);
        return;
    }

    StopAll();
    PreparePaths();
    if (g_bocinaDir.empty())
        return;

    const std::string path = g_bocinaDir + "/" + std::to_string(index + 1) + ".mp3";
    if (access(path.c_str(), R_OK) != 0) {
        logger->Error("Bocinas: missing MP3 %s", path.c_str());
        return;
    }

    if (!g_players[index].Load(path.c_str())) {
        logger->Error("Bocinas: MediaPlayer could not load %s", path.c_str());
        return;
    }

    g_players[index].SetLooping(true);
    g_players[index].SetVolume(1.0f);
    g_players[index].Play();
    g_currentTrack = index;
    logger->Info("Bocinas: playing track %d", index + 1);
}

void DrawButtons() {
    LoadPositions();
    ImGuiIO &io = ImGui::GetIO();
    const float screenW = io.DisplaySize.x;
    const float screenH = io.DisplaySize.y;

    for (int i = 0; i < kButtonCount; ++i) {
        char windowName[32];
        std::snprintf(windowName, sizeof(windowName), "%d##BocinaButton%d", i + 1, i);

        g_positions[i].x = (g_positions[i].x > screenW - kButtonWidth)
                               ? screenW - kButtonWidth : g_positions[i].x;
        g_positions[i].y = (g_positions[i].y > screenH - kButtonHeight)
                               ? screenH - kButtonHeight : g_positions[i].y;
        if (g_positions[i].x < 0.0f) g_positions[i].x = 0.0f;
        if (g_positions[i].y < 0.0f) g_positions[i].y = 0.0f;

        ImGui::SetNextWindowPos(g_positions[i], ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(kButtonWidth, kButtonHeight), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.88f);

        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize |
                                       ImGuiWindowFlags_NoCollapse |
                                       ImGuiWindowFlags_NoScrollbar |
                                       ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoFocusOnAppearing;
        if (ImGui::Begin(windowName, nullptr, flags)) {
            const bool active = (g_currentTrack == i);
            ImGui::PushStyleColor(ImGuiCol_Button, active ? ImVec4(0.08f, 0.55f, 0.18f, 1.0f)
                                                         : ImVec4(0.16f, 0.28f, 0.48f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.48f, 0.72f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f, 0.65f, 0.25f, 1.0f));
            if (ImGui::Button(active ? "STOP" : "PLAY", ImVec2(-1.0f, 32.0f)))
                ToggleTrack(i);
            ImGui::PopStyleColor(3);
        }
        g_positions[i] = ImGui::GetWindowPos();
        ImGui::End();
    }

    if (ImGui::IsMouseReleased(0))
        SavePositions();
}

void Shutdown() {
    SavePositions();
    StopAll();
    for (int i = 0; i < kButtonCount; ++i)
        if (g_players[i].IsLoaded())
            g_players[i].Unload();
}
} // namespace

ON_MOD_LOAD() {
    logger->SetTag("Bocinas");
    logger->Info("Bocinas AML 0.1.0 loading");
    PreparePaths();
    ImGui_ImplRenderWare_Init(DrawButtons);
    Events::shutdownRwEvent += Shutdown;
    logger->Info("Bocinas AML loaded; expected files: bocina/1.mp3 ... bocina/5.mp3");
}
