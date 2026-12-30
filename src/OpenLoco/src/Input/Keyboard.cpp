#include "Audio/Audio.h"
#include "Config.h"
#include "Entities/EntityManager.h"
#include "GameCommands/Cheats/Cheat.h"
#include "GameCommands/GameCommands.h"
#include "Input.h"
#include "Input/Shortcuts.h"
#include "Intro.h"
#include "Localisation/StringIds.h"
#include "Logging.h"
#include "OpenLoco.h"
#include "SceneManager.h"
#include "Tutorial.h"
#include "Ui.h"
#include "Ui/Screenshot.h"
#include "Ui/WindowManager.h"
#include "Vehicles/Vehicle.h"
#include "World/CompanyManager.h"
#include <Localisation/Conversion.h>
#include <Localisation/Unicode.h>
#include <OpenLoco/Core/BitSet.hpp>
#include <OpenLoco/Engine/Input/ShortcutManager.h>
#include <SDL3/SDL_keyboard.h>
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>

using namespace OpenLoco::Ui;
using namespace OpenLoco::GameCommands;

namespace OpenLoco::Input
{

    struct Key
    {
        uint32_t keyCode;
        uint32_t charCode;
        KeyModifier modifiers;
    };

    static void normalKey();
    static void cheat();
    static void loc_4BECDE();
    static void loc_4BED04();
    static void loc_4BED79();

    static KeyModifier _keyModifier;
    static Ui::Point _pendingPan{};
    static std::string _cheatBuffer; // 0x0011364A5
    static std::array<Key, 64> _keyQueue;
    static uint32_t _keyQueueReadIndex;
    static uint32_t _keyQueueWriteIndex;
    static BitSet<SDL_SCANCODE_COUNT> _keyboardState;
    static bool _hasKeyboardState = false;

    static const std::pair<std::string, std::function<void()>> kCheats[] = {
        { "DRIVER", loc_4BECDE },
        { "SHUNT", loc_4BED04 },
        { "FREECASH", loc_4BED79 }
    };

    bool hasKeyModifier(KeyModifier modifier)
    {
        KeyModifier keyModifier = _keyModifier;
        return (keyModifier & modifier) != KeyModifier::none;
    }

    KeyModifier getKeyModifier()
    {
        return _keyModifier;
    }

    static void loc_4BECDE()
    {
        SceneManager::addSceneFlags(SceneManager::Flags::driverCheatEnabled);

        Audio::playSound(Audio::SoundId::clickPress, Audio::ChannelId::ui, Ui::width() / 2);
    }

    static void loc_4BED04()
    {
        if (!SceneManager::isDriverCheatEnabled())
        {
            return;
            // Only works when DRIVER mode is active
        }

        for (auto i = (int32_t)WindowManager::count() - 1; i >= 0; i--)
        {
            auto w = WindowManager::get(i);

            if (w->type != WindowType::vehicle)
            {
                continue;
            }

            auto t = EntityManager::get<Vehicles::VehicleBase>(EntityId(w->number));
            if (t == nullptr)
            {
                continue;
            }

            if (t->owner != CompanyManager::getControllingId())
            {
                continue;
            }

            if (t->getTransportMode() != TransportMode::rail)
            {
                continue;
            }

            GameCommands::VehicleApplyShuntCheatArgs args;
            args.head = EntityId(w->number);
            GameCommands::doCommand(args, GameCommands::Flags::apply);
            Audio::playSound(Audio::SoundId::clickPress, Audio::ChannelId::ui, Ui::width() / 2);

            return;
        }
    }

    static void loc_4BED79()
    {
        GameCommands::doCommand(GameCommands::ApplyFreeCashCheatArgs(), GameCommands::Flags::apply);

        Audio::playSound(Audio::SoundId::clickPress, Audio::ChannelId::ui, Ui::width() / 2);
    }

    static void loc_4BEFEF()
    {
        switch (Tutorial::state())
        {
            case Tutorial::State::none:
            case Tutorial::State::initialising:
            case Tutorial::State::standby:
                break;

            case Tutorial::State::playing:
            {
                _keyModifier = static_cast<KeyModifier>(Tutorial::nextInput());
                if (!hasKeyModifier(KeyModifier::unknown))
                {
                    return;
                }

                Windows::ToolTip::closeAndReset();

                auto tutStringId = Tutorial::nextString();
                auto main = WindowManager::getMainWindow();
                auto cursor = getMouseLocation();

                Windows::ToolTip::update(main, 0, tutStringId, cursor.x, cursor.y);
                break;
            }

            case Tutorial::State::recording:
            {
                // Vanilla had tutorial recording here at 0x004BF005
                // as tutorials are fixed mouse position there isn't much
                // point implementing this code as per vanilla.
                break;
            }
        }
    }

    // 0x0040477F
    void readKeyboardState()
    {
        _hasKeyboardState = false;

        // Reset state.
        _keyboardState.reset();

        int numKeys;
        auto sdlKeyboardState = SDL_GetKeyboardState(&numKeys);
        if (sdlKeyboardState != nullptr)
        {
            for (int scanCode = 0; scanCode < numKeys; scanCode++)
            {
                bool isDown = sdlKeyboardState[scanCode] != 0;
                if (!isDown)
                {
                    continue;
                }

                _keyboardState.set(scanCode, true);
            }
            _hasKeyboardState = 1;
        }
    }

    // 0x00406FBA
    static void enqueueInput(uint32_t keycode, uint32_t character, KeyModifier modifiers)
    {
        uint32_t writeIndex = _keyQueueWriteIndex;
        auto nextWriteIndex = static_cast<uint32_t>((writeIndex + 1) % std::size(_keyQueue));
        if (nextWriteIndex == _keyQueueReadIndex)
        {
            return;
        }
        _keyQueue[writeIndex] = { keycode, character, modifiers };
        _keyQueueWriteIndex = nextWriteIndex;
    }

    // 0x00406FBA
    void handleKeyInput(uint32_t keycode, uint16_t modifiers)
    {
        // The key and the release of its modifiers can arrive in the same frame.
        KeyModifier pressed = KeyModifier::none;
        if (modifiers & SDL_KMOD_SHIFT)
            pressed |= KeyModifier::shift;
        if (modifiers & SDL_KMOD_LCTRL)
            pressed |= KeyModifier::leftControl;
        if (modifiers & SDL_KMOD_RCTRL)
            pressed |= KeyModifier::rightControl;
        if (modifiers & SDL_KMOD_LALT)
            pressed |= KeyModifier::leftAlt;
        if (modifiers & SDL_KMOD_RALT)
            pressed |= KeyModifier::rightAlt;

        switch (keycode)
        {
            case SDLK_RETURN:
            case SDLK_BACKSPACE:
            case SDLK_ESCAPE:
            case SDLK_DELETE:
                enqueueInput(keycode, keycode, pressed);
                break;
            default:
                enqueueInput(keycode, 0, pressed);
                break;
        }
    }

    void enqueueText(const char* text)
    {
        if (text == nullptr)
        {
            return;
        }

        // An IME may commit several characters without a matching key-down.
        // Never overwrite the previous key, which may already have been read.
        auto ptr = reinterpret_cast<const uint8_t*>(text);
        while (const auto codepoint = Localisation::readCodePoint(&ptr))
        {
            if (codepoint >= 32 && codepoint != SDLK_DELETE)
            {
                enqueueInput(SDLK_UNKNOWN, codepoint, KeyModifier::none);
            }
        }
    }

    // 0x00407028
    static std::optional<Key> getNextKey()
    {
        uint32_t readIndex = _keyQueueReadIndex;
        if (readIndex == _keyQueueWriteIndex)
        {
            return std::nullopt;
        }

        const auto nextKey = _keyQueue[readIndex];
        readIndex++;

        // Wrap around at _keyQueue size
        readIndex %= std::size(_keyQueue);
        _keyQueueReadIndex = readIndex;

        return nextKey;
    }

    static bool tryShortcut(Shortcut sc, uint32_t keyCode, KeyModifier modifiers)
    {
        const auto& binding = Shortcuts::getBinding(sc);
        if (binding.keyCode == keyCode && binding.modifiers == (modifiers & ~KeyModifier::cheat))
        {
            // A short tap may already have been released by the next keyboard poll.
            // Continuous scrolling uses the polled state and ignores auto-repeat.
            const auto scan = SDL_GetScancodeFromKey(keyCode, nullptr);
            if (scan != SDL_SCANCODE_UNKNOWN && !_keyboardState[scan])
            {
                switch (sc)
                {
                    case Shortcut::scrollMapLeft: _pendingPan.x = -1; break;
                    case Shortcut::scrollMapRight: _pendingPan.x = 1; break;
                    case Shortcut::scrollMapUp: _pendingPan.y = -1; break;
                    case Shortcut::scrollMapDown: _pendingPan.y = 1; break;
                    default: break;
                }
            }
            ShortcutManager::execute(sc);
            return true;
        }

        return false;
    }

    // 0x004BEC5B
    void processKeyboardInput()
    {
        cheat();
        normalKey();
    }

    // 0x004BEC5B
    static void cheat()
    {
        // Used to handle INSERT cheat
        if (_keyboardState[SDL_SCANCODE_INSERT] || _keyboardState[SDL_SCANCODE_LALT] || _keyboardState[SDL_SCANCODE_RALT])
        {
            if (hasKeyModifier(KeyModifier::cheat))
            {
                return;
            }
            else
            {
                _keyModifier |= KeyModifier::cheat;
                _cheatBuffer.clear();
                return;
            }
        }

        if (!hasKeyModifier(KeyModifier::cheat))
        {
            return;
        }

        _keyModifier = _keyModifier & (~KeyModifier::cheat);

        if (SceneManager::isTitleMode())
        {
            return;
        }

        for (const auto& cheat : kCheats)
        {
            if (strcmp(_cheatBuffer.c_str(), cheat.first.c_str()) == 0)
            {
                cheat.second();
                break;
            }
        }
    }

    // 0x004BEDA0
    static void normalKey()
    {
        while (true)
        {
            auto nextKey = getNextKey();
            if (!nextKey.has_value())
            {
                loc_4BEFEF();
                break;
            }

            if (nextKey->keyCode == SDLK_LSHIFT || nextKey->keyCode == SDLK_RSHIFT)
            {
                continue;
            }

            if (nextKey->keyCode == SDLK_LCTRL || nextKey->keyCode == SDLK_RCTRL)
            {
                continue;
            }

            if (nextKey->keyCode == SDLK_LALT || nextKey->keyCode == SDLK_RALT)
            {
                continue;
            }

            // Outside text fields SDL no longer sends an accompanying text event.
            if (hasKeyModifier(KeyModifier::cheat) && !Input::hasFlag(Flags::widgetFocused))
            {
                if (nextKey->keyCode >= SDLK_A && nextKey->keyCode <= SDLK_Z)
                {
                    nextKey->charCode = nextKey->keyCode;
                }
                if (nextKey->charCode >= 'a' && nextKey->charCode <= 'z')
                {
                    nextKey->charCode = toupper(nextKey->charCode);
                }

                if (nextKey->charCode >= 'A' && nextKey->charCode <= 'Z')
                {
                    _cheatBuffer += nextKey->charCode;
                }

                if ((_keyModifier & KeyModifier::alt) == KeyModifier::none)
                {
                    continue;
                }
            }

            const auto heldModifiers = _keyModifier;
            _keyModifier = nextKey->modifiers | (heldModifiers & KeyModifier::cheat);
            const bool handled = WindowManager::callKeyUpEventBackToFront(nextKey->charCode, nextKey->keyCode);
            _keyModifier = heldModifiers;
            if (handled)
            {
                continue;
            }

            if (nextKey->keyCode == SDLK_UNKNOWN)
            {
                continue;
            }

            if (tryShortcut(Shortcut::screenshot, nextKey->keyCode, nextKey->modifiers))
            {
                continue;
            }

            if (Tutorial::state() == Tutorial::State::playing)
            {
                Tutorial::stop();
                continue;
            }

            if (tryShortcut(Shortcut::openDebugWindow, nextKey->keyCode, nextKey->modifiers))
            {
                continue;
            }

            if (Intro::isActive())
            {
                if (Intro::state() == Intro::State::displayNotice)
                {
                    Intro::state(Intro::State::end);
                    continue;
                }

                Intro::state(Intro::State::displayNoticeBegin);
            }
            else if (!SceneManager::isTitleMode())
            {
                for (const auto& shortcut : ShortcutManager::getList())
                {
                    if (tryShortcut(shortcut.id, nextKey->keyCode, nextKey->modifiers))
                    {
                        break;
                    }
                }
                continue;
            }

            if (tryShortcut(Shortcut::sendMessage, nextKey->keyCode, nextKey->modifiers))
            {
                continue;
            }

            if (tryShortcut(Shortcut::screenshot, nextKey->keyCode, nextKey->modifiers))
            {
                continue;
            }

            if (tryShortcut(Shortcut::showOptionsWindow, nextKey->keyCode, nextKey->modifiers))
            {
                continue;
            }
        }
    }

    static float _edgeScrollRemainderX;
    static float _edgeScrollRemainderY;
    static float _keyScrollRemainderX;
    static float _keyScrollRemainderY;

    static void edgeScroll()
    {
        if (!Ui::hasInputFocus())
        {
            return;
        }

        if (Tutorial::state() != Tutorial::State::none)
        {
            return;
        }

        if (!Config::get().edgeScrolling)
        {
            return;
        }

        if (Input::state() != State::normal && Input::state() != State::dropdownActive)
        {
            return;
        }

        if (hasKeyModifier(KeyModifier::shift) || hasKeyModifier(KeyModifier::control))
        {
            return;
        }

        Ui::Point delta = { 0, 0 };
        auto cursor = getCursorPosScaled();

        if (cursor.x == 0)
        {
            delta.x -= Config::get().edgeScrollingSpeed;
        }

        if (cursor.x >= Ui::width() - 1)
        {
            delta.x += Config::get().edgeScrollingSpeed;
        }

        if (cursor.y == 0)
        {
            delta.y -= Config::get().edgeScrollingSpeed;
        }

        if (cursor.y >= Ui::height() - 1)
        {
            delta.y += Config::get().edgeScrollingSpeed;
        }

        if (delta.x == 0 && delta.y == 0)
        {
            _edgeScrollRemainderX = 0.0f;
            _edgeScrollRemainderY = 0.0f;
            return;
        }

        auto main = WindowManager::getMainWindow();
        if (main->hasFlags(WindowFlags::viewportNoScrolling))
        {
            return;
        }

        if (SceneManager::isTitleMode())
        {
            return;
        }

        auto viewport = main->viewports[0];
        if (viewport == nullptr)
        {
            return;
        }

        const auto frameScale = getInputFrameTime() / Engine::UpdateRateInMs;
        const auto scrollX = viewport->zoom.applyTo(delta.x) * frameScale + _edgeScrollRemainderX;
        const auto scrollY = viewport->zoom.applyTo(delta.y) * frameScale + _edgeScrollRemainderY;
        const auto stepX = static_cast<int32_t>(scrollX);
        const auto stepY = static_cast<int32_t>(scrollY);
        _edgeScrollRemainderX = scrollX - stepX;
        _edgeScrollRemainderY = scrollY - stepY;

        main->viewportConfigurations[0].savedViewX += stepX;
        main->viewportConfigurations[0].savedViewY += stepY;
        Input::setFlag(Flags::viewportScrolling);
    }

    static bool isPanKeyDown(Shortcut shortcut)
    {
        const auto& binding = Shortcuts::getBinding(shortcut);
        if (binding.keyCode == kInvalidKeyCode || binding.modifiers != (_keyModifier & ~KeyModifier::cheat))
        {
            return false;
        }

        const auto scan = SDL_GetScancodeFromKey(binding.keyCode, nullptr);
        return scan != SDL_SCANCODE_UNKNOWN && _keyboardState[scan];
    }

    static void keyScroll()
    {
        const auto tap = std::exchange(_pendingPan, Ui::Point{});
        if (Tutorial::state() != Tutorial::State::none)
        {
            return;
        }

        if (WindowManager::getCurrentModalType() != WindowType::undefined)
        {
            return;
        }

        if (!Ui::hasInputFocus() || Input::hasFlag(Flags::widgetFocused)
            || WindowManager::find(WindowType::textInput) != nullptr
            || WindowManager::find(WindowType::editKeyboardShortcut) != nullptr)
        {
            return;
        }

        Ui::Point delta = { 0, 0 };

        if (tap.x < 0 || _keyboardState[SDL_SCANCODE_LEFT] || isPanKeyDown(Shortcut::scrollMapLeft))
        {
            delta.x -= Config::get().edgeScrollingSpeed;
        }

        if (tap.y < 0 || _keyboardState[SDL_SCANCODE_UP] || isPanKeyDown(Shortcut::scrollMapUp))
        {
            delta.y -= Config::get().edgeScrollingSpeed;
        }

        if (tap.y > 0 || _keyboardState[SDL_SCANCODE_DOWN] || isPanKeyDown(Shortcut::scrollMapDown))
        {
            delta.y += Config::get().edgeScrollingSpeed;
        }

        if (tap.x > 0 || _keyboardState[SDL_SCANCODE_RIGHT] || isPanKeyDown(Shortcut::scrollMapRight))
        {
            delta.x += Config::get().edgeScrollingSpeed;
        }

        if (delta.x == 0 && delta.y == 0)
        {
            _keyScrollRemainderX = 0.0f;
            _keyScrollRemainderY = 0.0f;
            return;
        }

        auto main = WindowManager::getMainWindow();
        if (main->hasFlags(WindowFlags::viewportNoScrolling))
        {
            return;
        }

        if (SceneManager::isTitleMode())
        {
            return;
        }

        auto viewport = main->viewports[0];
        if (viewport == nullptr)
        {
            return;
        }

        const auto frameScale = getInputFrameTime() / Engine::UpdateRateInMs;
        const auto scrollX = viewport->zoom.applyTo(delta.x) * (tap.x ? 1.0f : frameScale) + _keyScrollRemainderX;
        const auto scrollY = viewport->zoom.applyTo(delta.y) * (tap.y ? 1.0f : frameScale) + _keyScrollRemainderY;
        const auto stepX = static_cast<int32_t>(scrollX);
        const auto stepY = static_cast<int32_t>(scrollY);
        _keyScrollRemainderX = scrollX - stepX;
        _keyScrollRemainderY = scrollY - stepY;

        main->viewportConfigurations[0].savedViewX += stepX;
        main->viewportConfigurations[0].savedViewY += stepY;
        Input::setFlag(Flags::viewportScrolling);
    }

    // 0x004BE92A
    void handleKeyboard()
    {
        for (auto i = 0U; i < getInputTickDelta(); i++)
        {
            handleScreenshotCountdown();
        }
        edgeScroll();

        _keyModifier = _keyModifier & ~(KeyModifier::shift | KeyModifier::control | KeyModifier::alt | KeyModifier::unknown);

        if (!_hasKeyboardState)
        {
            return;
        }

        if (_keyboardState[SDL_SCANCODE_LSHIFT])
        {
            _keyModifier |= KeyModifier::shift;
        }

        if (_keyboardState[SDL_SCANCODE_RSHIFT])
        {
            _keyModifier |= KeyModifier::shift;
        }

        if (_keyboardState[SDL_SCANCODE_LCTRL])
        {
            _keyModifier |= KeyModifier::leftControl;
        }

        if (_keyboardState[SDL_SCANCODE_RCTRL])
        {
            _keyModifier |= KeyModifier::rightControl;
        }

        if (_keyboardState[SDL_SCANCODE_LALT])
        {
            _keyModifier |= KeyModifier::leftAlt;
        }

        if (_keyboardState[SDL_SCANCODE_RALT])
        {
            _keyModifier |= KeyModifier::rightAlt;
        }

        keyScroll();
    }
}
