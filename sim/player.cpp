#include "engine.h"
#include <SDL.h>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <thread>

namespace {
using Clock = std::chrono::steady_clock;
int key(SDL_Keycode k) {
    switch(k) {
        case SDLK_RIGHT: case SDLK_d: return 1;
        case SDLK_LEFT: case SDLK_a: return 2;
        case SDLK_DOWN: case SDLK_s: return 4;
        case SDLK_UP: case SDLK_w: return 8;
        case SDLK_j: case SDLK_z: return 16;
        case SDLK_k: case SDLK_x: return 32;
        case SDLK_RETURN: return 64;
        case SDLK_TAB: return 128;
        default: return 0;
    }
}
int button(int index) {
    switch (index) {
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return 1;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return 2;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return 4;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return 8;
        case SDL_CONTROLLER_BUTTON_A: return 16;
        case SDL_CONTROLLER_BUTTON_B: return 32;
        case SDL_CONTROLLER_BUTTON_START: return 64;
        case SDL_CONTROLLER_BUTTON_BACK: return 128;
        default: return 0;
    }
}

struct Player {
    SDL_Window *window=nullptr;
    SDL_Renderer *renderer=nullptr;
    SDL_Texture *texture=nullptr;
    SDL_GameController *pad=nullptr;
    SDL_AudioDeviceID device=0;
    Engine engine;
    bool smoke=std::getenv("VAULT_SMOKE") && std::string(std::getenv("VAULT_SMOKE"))=="1";
    bool variant=std::getenv("VAULT_TEST_MODE") && std::string(std::getenv("VAULT_TEST_MODE"))=="1";
    int virtualPad=-1;
    bool active=true;
    std::array<int,SDL_NUM_SCANCODES> held{};
    unsigned gamepad=0;

    ~Player() {
        if (device) SDL_CloseAudioDevice(device);
        if (pad) SDL_GameControllerClose(pad);
        if (virtualPad>=0) SDL_JoystickDetachVirtual(virtualPad);
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    void start() {
        require(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)==0,SDL_GetError());
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
        window=SDL_CreateWindow("The Ember Vault   |   Z  Strike    X  Dash    Return  Pause    R  Reset",
            SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,720,
            SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
#ifdef ARENA
        if (window) SDL_SetWindowTitle(window, "Three Seals   |   Left / Right  Build    Z  Start / Strike    X  Dash    Enter  Pause    R  Reset");
#endif
        if (window && variant) SDL_SetWindowTitle(window,"The Ember Vault   |   Test firmware rules");
        if (window) renderer=SDL_CreateRenderer(window,-1,0);
        if (renderer) texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB888,
            SDL_TEXTUREACCESS_STREAMING,320,240);
        require(texture && SDL_RenderSetLogicalSize(renderer,320,240)==0,SDL_GetError());
        if (smoke && SDL_NumJoysticks()==0) {
            // Test windows can open behind Terminal. Only the synthetic
            // controller test permits background events in this process.
            SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
            virtualPad=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
                SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
            require(virtualPad>=0,"SDL virtual controller");
        }
#ifdef FAST
        SDL_AudioSpec spec{};
        spec.freq=48000; spec.format=AUDIO_S16SYS; spec.channels=2; spec.samples=512;
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) device=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
        if (!device) std::cerr<<"Audio unavailable: "<<SDL_GetError()<<"\n";
#else
        std::cout<<"Full RTL debug mode. Audio is checked offscreen at simulation speed.\n";
#endif
        std::cout<<"The Ember Vault | arrows/WASD, Z/J attack, X/K dash, Return pause, Tab overflow, R reset, Esc exit\n";
        engine.restart();
    }

    void inject(int frame) {
        if (virtualPad>=0 && (frame==100 || frame==101)) {
            require(pad && !SDL_JoystickSetVirtualButton(SDL_GameControllerGetJoystick(pad),
                    SDL_CONTROLLER_BUTTON_B,frame==100),"virtual dash button");
            SDL_JoystickUpdate();
            return;
        }
        SDL_Event ev{};
        switch(frame) {
#ifdef ARENA
            case 1: case 2: ev.key.keysym.sym=SDLK_z; break;
#endif
            case 5: case 47: ev.key.keysym.sym=SDLK_UP; break;
            case 49: case 50: case 72: case 73: ev.key.keysym.sym=SDLK_z; break;
            case 100: case 101: ev.key.keysym.sym=SDLK_x; break;
            case 110: case 111: ev.key.keysym.sym=SDLK_RETURN; break;
            case 120: case 121: ev.key.keysym.sym=SDLK_r; break;
            default: return;
        }
        ev.type=(frame==1 || frame==5 || frame==49 || frame==72 || frame==100 || frame==110 || frame==120)
            ? SDL_KEYDOWN : SDL_KEYUP;
        ev.key.keysym.scancode=SDL_GetScancodeFromKey(ev.key.keysym.sym);
        require(SDL_PushEvent(&ev)==1,"test key injection");
    }

    void run() {
        auto next=Clock::now(), begin=next;
        constexpr double period=834208.0/50000000;
        bool playing=false;
        unsigned heard=0;
        for (unsigned frame=0;;) {
            if (smoke) inject(frame);
            SDL_Event ev;
            unsigned tap=0;
            bool reset=false;
            while (SDL_PollEvent(&ev)) {
                switch (ev.type) {
                    case SDL_QUIT: require(!smoke,"test interrupted"); return;
                    case SDL_WINDOWEVENT:
                        if (ev.window.event==SDL_WINDOWEVENT_FOCUS_LOST && !smoke) {
                            held.fill(0); gamepad=0; tap=0;
                            active=false;
                            if (device) SDL_PauseAudioDevice(device,1);
                        }
                        if (ev.window.event==SDL_WINDOWEVENT_FOCUS_GAINED && !active) {
                            active=true; next=Clock::now();
                            if (device && playing) SDL_PauseAudioDevice(device,0);
                        }
                        break;
                    case SDL_KEYDOWN: case SDL_KEYUP:
                        if (ev.key.repeat || !active) break;
                        if (ev.key.keysym.sym==SDLK_ESCAPE) { require(!smoke,"test interrupted"); return; }
                        if (ev.type==SDL_KEYDOWN && ev.key.keysym.sym==SDLK_r) reset=true;
                        if (unsigned(ev.key.keysym.scancode)<held.size()) {
                            auto &mask=held[ev.key.keysym.scancode];
                            mask=ev.type==SDL_KEYDOWN ? key(ev.key.keysym.sym) : 0;
                            tap|=mask;
                        }
                        break;
                    case SDL_CONTROLLERDEVICEADDED:
                        if (!pad) pad=SDL_GameControllerOpen(ev.cdevice.which);
                        break;
                    case SDL_CONTROLLERDEVICEREMOVED:
                        if (pad && !SDL_GameControllerGetAttached(pad)) {
                            SDL_GameControllerClose(pad); pad=nullptr; gamepad=0;
                        }
                        break;
                    case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP:
                        if (pad && active && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))==ev.cbutton.which) {
                            unsigned mask=button(ev.cbutton.button);
                            if (ev.type==SDL_CONTROLLERBUTTONDOWN) { gamepad|=mask; tap|=mask; }
                            else gamepad&=~mask;
                        }
                        break;
                }
            }
            if (!active) { SDL_Delay(40); continue; }
            unsigned input=tap|gamepad;
            for (auto k:held) input|=k;
            if (reset) {
                engine.restart(input);
                if (device) { SDL_PauseAudioDevice(device,1); SDL_ClearQueuedAudio(device); }
                playing=false;
            }
            engine.step(input);
            heard|=engine.triggered;
            if (device) {
                if (SDL_GetQueuedAudioSize(device)>48000*4/8) SDL_ClearQueuedAudio(device);
                require(!SDL_QueueAudio(device,engine.audio.data(),engine.audio.size()*2),SDL_GetError());
                if (!playing && SDL_GetQueuedAudioSize(device)>=4096) {
                    SDL_PauseAudioDevice(device,0);
                    playing=true;
                }
            }
            require(!SDL_UpdateTexture(texture,nullptr,engine.image.data(),320*4) &&
                    !SDL_RenderClear(renderer) && !SDL_RenderCopy(renderer,texture,nullptr,nullptr), SDL_GetError());
            SDL_RenderPresent(renderer);
            if (smoke) {
                if (frame==48) require(engine.state().py==(variant ? 78 : 99),"move");
#ifdef ARENA
                if (frame==49) require(engine.state().action==18,"strike");
#else
                if (frame==90) require(engine.state().alive==3,"crystal");
#endif
                if (frame==100) require(engine.state().action>>5,"dash");
                if (frame==110) require(engine.state().paused,"pause");
                if (frame==120) require(!engine.state().paused && engine.state().py==162,"reset");
            }
            ++frame;
            next+=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(period));
            if (Clock::now()>next+std::chrono::milliseconds(33)) next=Clock::now();
            std::this_thread::sleep_until(next);
            if (smoke && frame==150) {
#ifdef ARENA
                require((heard&43)==43,"missing arena event");
#else
                require((heard&31)==31,"missing game event");
#endif
#ifdef FAST
                require(device && playing,"SDL audio device");
#endif
                if (virtualPad>=0) std::cout<<"Virtual gamepad dash OK\n";
                std::cout<<"SDL smoke OK, "<<frame<<" frames, "
                         <<frame/std::chrono::duration<double>(Clock::now()-begin).count()<<" fps\n";
                return;
            }
        }
    }
};
}
int main(int, char **) try {
    auto player=std::make_unique<Player>();
    player->start(); player->run();
    return 0;
} catch(const std::exception &e) {
    std::cerr<<"Player failed: "<<e.what()<<"\n";
    return 1;
}
