#include "app/application.h"
#include "app/config.h"
#include "app/connection_screen.h"
#include "app/direct_session.h"
#include "app/recovery.h"
#include "app/settings.h"
#include "app/usb_shell_lock.h"
#include "inputs/vita_input.h"
#include "transport/wireless_status.h"
#include "transport/usb_transport.h"
#include "video/video_pipeline.h"
#include "video/video_presenter.h"
#include "logger/performance.h"
#include "logger/vita_log.h"

#include <psp2/ctrl.h>
#include <psp2/power.h>
#include <cstring>
#include <cstdio>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

namespace app {

int run()
{
    constexpr uint64_t RETRY_DELAY_US = 3000000;
    constexpr uint64_t UI_POLL_US = 16000;
    constexpr uint64_t SCREEN_REFRESH_US = 250000;
    constexpr uint32_t DISCONNECT_COMBO = SCE_CTRL_START | SCE_CTRL_SELECT;
    UsbShellLock shellLock;
    bool running = false;
    bool inputWorker = false;
    bool streaming = false;
    bool exiting = false;
    bool restartAllowed = true;
    bool retryPending = false;
    bool automaticRetry = false;
    bool disconnectRequested = false;
    Settings settings = loadSettings();
    bool settingsSaved = true;
    const bool usbAvailable = UsbTransport::pluginAvailable();
    auto activeSettings = [&]() {
        Settings active = settings;
        // Some phones may end projection when Bluetooth drops. Do not
        // repeat the disconnect on an automatic retry.
        if (automaticRetry)
            active.releasePhoneAudio = false;
        if (!usbAvailable)
            active.connection = ConnectionMode::Wireless;
        return active;
    };

    bool modeSwitchPending = false;
    AppError lastError = AppError::None;
    AppError cleanupError = AppError::None;
    uint32_t previousButtons = 0;
    uint64_t retryAtUs = 0;
    uint64_t nextUiPollUs = 0;
    uint64_t nextScreenUs = 0;
    uint64_t nextPowerTickUs = 0;
    int loggedPower = -1;

    auto releaseHome = [&]() {
        if (!shellLock.releaseHome()) {
            if (lastError == AppError::None)
                lastError = shellLock.lastError();
            restartAllowed = false;
            retryPending = false;
        }
    };

    auto finishAttempt = [&]() {
        vitaLogInfo("cleanup: joining input and IO threads");
        inputs::stopWorker();
        direct_session::join();
        vitaLog("app: session closed; stopping video");
        inputs::stop();
        vitaLogInfo("cleanup: stopping video decoder");
        video::pipeline::stop();
        vitaLogInfo("cleanup: stopping display");
        const bool displayStopped = video::presenter::shutdown();
        vitaLog("app: video stopped (display %s)", displayStopped ? "ok" : "failed");
        running = false;
        streaming = false;
        lastError = direct_session::lastError();
        const bool usbStopped = direct_session::canRestart();
        cleanupError = !usbStopped ? AppError::UsbStopFailed
            : !displayStopped ? AppError::GraphicsShutdownFailed : AppError::None;
        if (!displayStopped && lastError == AppError::None)
            lastError = AppError::GraphicsShutdownFailed;
        const Recovery recovery = recoveryAfterSession(
            lastError, usbStopped && displayStopped);
        restartAllowed = recovery != Recovery::RestartRequired;
        retryPending = recovery == Recovery::AutomaticRetry &&
                         !disconnectRequested && !exiting;
        automaticRetry = retryPending && !modeSwitchPending;
        const bool switchRestart = modeSwitchPending && restartAllowed && !exiting;
        modeSwitchPending = false;
        if (switchRestart) {
            retryPending = true;
            disconnectRequested = false;
        }
        if (restartAllowed && !retryPending)
            releaseHome();
        vitaLogInfo("cleanup: complete restart_allowed=%u", restartAllowed ? 1u : 0u);
        retryAtUs = switchRestart ? 0 : sceKernelGetSystemTimeWide() + RETRY_DELAY_US;
        nextScreenUs = 0;
    };

    auto beginAttempt = [&]() {
        lastError = AppError::None;
        cleanupError = AppError::None;
        retryPending = false;
        disconnectRequested = false;
        nextScreenUs = 0;
        if (!shellLock.acquire()) {
            lastError = shellLock.lastError();
            releaseHome();
            return;
        }
        logger::performance::reset();
        inputs::init();
        video::presenter::init();
        streaming = false;
        inputWorker = false;
        nextScreenUs = 0;
        running = direct_session::start(activeSettings());
        if (running)
            inputWorker = inputs::startWorker();
        else
            finishAttempt();
    };

    // The Vita is renamed while Bluetooth runs; keep its own name in the
    // settings file until it is restored, so a crash cannot lose it.
    const auto syncDeviceName = [&]() {
        char original[64];
        const wireless_status::NameState nameState =
            wireless_status::nameState(original, sizeof(original));
        if (nameState == wireless_status::NameState::Changed &&
            std::strcmp(settings.wireless.recoverDeviceName, original) != 0) {
            std::snprintf(settings.wireless.recoverDeviceName, sizeof(settings.wireless.recoverDeviceName),
                          "%s", original);
            settingsSaved = saveSettings(settings);
        } else if (nameState == wireless_status::NameState::Restored &&
                   settings.wireless.recoverDeviceName[0] != '\0') {
            settings.wireless.recoverDeviceName[0] = '\0';
            settingsSaved = saveSettings(settings);
        }
        uint32_t phone[2] = {};
        if (wireless_status::phone(phone[0], phone[1]) &&
            (phone[0] != settings.wireless.lastPhone[0] || phone[1] != settings.wireless.lastPhone[1])) {
            settings.wireless.lastPhone[0] = phone[0];
            settings.wireless.lastPhone[1] = phone[1];
            settingsSaved = saveSettings(settings);
        }
    };

    vitaLogInfo("DIRECT USB runner start");
    beginAttempt();
    while (true) {
        if (running && direct_session::finished())
            finishAttempt();
        if (exiting && !running) {
            syncDeviceName();
            break;
        }

        const uint64_t nowUs = sceKernelGetSystemTimeWide();
        if (running) {
            if (nowUs >= nextPowerTickUs) {
                sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
                nextPowerTickUs = nowUs + 1000000;
                const int power = (scePowerIsPowerOnline() ? 1 : 0) | (scePowerIsBatteryCharging() ? 2 : 0);
                if (power != loggedPower) {
                    vitaLog("power: external=%d charging=%d battery=%d%%", power & 1, power >> 1,
                            scePowerGetBatteryLifePercent());
                    loggedPower = power;
                }
            }
            if (!inputWorker)
                inputs::sample();
            if (!disconnectRequested && video::pipeline::present())
                streaming = true;
        }

        if (nowUs >= nextUiPollUs) {
            nextUiPollUs = nowUs + UI_POLL_US;
            syncDeviceName();
            SceCtrlData pad{};
            if (sceCtrlPeekBufferPositive(0, &pad, 1) > 0) {
                const uint32_t pressed = pad.buttons & ~previousButtons;
                const bool disconnectCombo =
                    (pad.buttons & DISCONNECT_COMBO) == DISCONNECT_COMBO &&
                    (previousButtons & DISCONNECT_COMBO) != DISCONNECT_COMBO;
                previousButtons = pad.buttons;
                if (!streaming && (pressed & SCE_CTRL_CIRCLE)) {
                    exiting = true;
                    if (running)
                        direct_session::requestStop();
                } else if (disconnectCombo) {
                    vitaLog("app: disconnect requested%s", running ? "" : " (not running)");
                    disconnectRequested = true;
                    modeSwitchPending = false;
                    retryPending = false;
                    if (running)
                        direct_session::requestStop();
                    else if (restartAllowed)
                        releaseHome();
                    nextScreenUs = 0;
                } else if ((pressed & SCE_CTRL_TRIANGLE) && !streaming &&
                           (running ? !modeSwitchPending && !disconnectRequested : restartAllowed)) {
                    settings.audioOnVita = !settings.audioOnVita;
                    settingsSaved = saveSettings(settings);
                    if (running) {
                        modeSwitchPending = true;
                        direct_session::requestStop();
                    } else {
                        retryPending = false;
                        releaseHome();
                    }
                    nextScreenUs = 0;
                } else if (usbAvailable && (pressed & SCE_CTRL_SQUARE) && !streaming &&
                           !disconnectRequested &&
                           (running ? !modeSwitchPending : restartAllowed)) {
                    settings.connection = settings.connection == ConnectionMode::Auto ? ConnectionMode::Usb
                        : settings.connection == ConnectionMode::Usb ? ConnectionMode::Wireless
                                                                     : ConnectionMode::Auto;
                    settingsSaved = saveSettings(settings);
                    if (running) {
                        modeSwitchPending = true;
                        direct_session::requestStop();
                    } else {
                        disconnectRequested = false;
                        retryPending = true;
                        retryAtUs = 0;
                        automaticRetry = false;
                    }
                    nextScreenUs = 0;
                } else if (!running && restartAllowed && (pressed & SCE_CTRL_CROSS)) {
                    disconnectRequested = false;
                    automaticRetry = false;
                    retryPending = true;
                    retryAtUs = 0;
                    nextScreenUs = 0;
                }
            }
        }

        if (!exiting && !running && retryPending && nowUs >= retryAtUs)
            beginAttempt();

        if (!exiting && (!streaming || disconnectRequested) &&
            nowUs >= nextScreenUs) {
            ConnectionScreen screen;
            if (running)
                screen = disconnectRequested ? ConnectionScreen::Disconnecting
                    : direct_session::status() == direct_session::Status::WaitingForPhone
                        ? ConnectionScreen::WaitingForPhone : ConnectionScreen::Connecting;
            else if (!restartAllowed)
                screen = ConnectionScreen::RestartRequired;
            else if (disconnectRequested)
                screen = ConnectionScreen::Disconnected;
            else
                screen = retryPending ? ConnectionScreen::Retrying : ConnectionScreen::Error;
            const unsigned seconds = nowUs < retryAtUs
                ? static_cast<unsigned>((retryAtUs - nowUs + 999999) / 1000000) : 0;
            showConnectionScreen(
                screen,
                screen == ConnectionScreen::RestartRequired &&
                        cleanupError != AppError::None ? cleanupError : lastError,
                seconds,
                settings.audioOnVita,
                settingsSaved,
                activeSettings().connection,
                usbAvailable,
                direct_session::carplayActive() && (running || disconnectRequested)
            );
            nextScreenUs = nowUs + SCREEN_REFRESH_US;
        }
        sceKernelDelayThread(config::IDLE_POLL_US);
    }

    if (restartAllowed && !shellLock.release())
        restartAllowed = false;
    vitaLog("app: exiting");
    return restartAllowed ? 0 : 1;
}

} // namespace app
