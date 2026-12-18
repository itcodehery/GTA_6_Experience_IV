#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <cmath>

namespace GTA4 {

struct Vec3 {
    float x, y, z;
};

struct Vec4 {
    float x, y, z, w;
};

struct scrNativeCallContext {
    void*     m_pReturn;
    uint32_t  m_nArgCount;
    void*     m_pArgs;
    uint32_t  m_nDataCount;
    Vec3*     m_pOriginalData[4];
    Vec4      m_TemporaryData[4];
};

class NativeContext : public scrNativeCallContext {
public:
    static constexpr int MaxParams = 16;
    uint32_t m_Stack[MaxParams];

    NativeContext() {
        std::memset(m_Stack, 0, sizeof(m_Stack));
        m_pReturn    = m_Stack;
        m_pArgs      = m_Stack;
        m_nArgCount  = 0;
        m_nDataCount = 0;
    }

    template <typename T>
    void Push(T value) {
        static_assert(sizeof(T) <= 4, "Arg must fit in 32-bit slot");
        uint32_t slot = 0;
        std::memcpy(&slot, &value, sizeof(T));
        if (m_nArgCount < MaxParams) {
            m_Stack[m_nArgCount++] = slot;
        }
    }

    template <typename T>
    T Result() const {
        T val{};
        std::memcpy(&val, m_pReturn, sizeof(T));
        return val;
    }

    void FixVectors() {
        for (uint32_t i = 0; i < m_nDataCount && i < 4; ++i) {
            if (m_pOriginalData[i]) {
                m_pOriginalData[i]->x = m_TemporaryData[i].x;
                m_pOriginalData[i]->y = m_TemporaryData[i].y;
                m_pOriginalData[i]->z = m_TemporaryData[i].z;
            }
        }
        m_nDataCount = 0;
    }
};

using NativeHandler = void(__cdecl*)(scrNativeCallContext*);

// Verified GTA IV Complete Edition (1.2.0.43) native hashes
namespace Hash {
    constexpr uint32_t GET_PLAYER_ID               = 0x62E319C6;
    constexpr uint32_t GET_PLAYER_CHAR             = 0x511454A9;
    constexpr uint32_t GET_CHAR_HEALTH             = 0x4B6C2256;
    constexpr uint32_t GET_CHAR_ARMOUR             = 0x3C756E54;
    constexpr uint32_t STORE_WANTED_LEVEL          = 0x12AA6D71;
    constexpr uint32_t PLAYER_HAS_GREYED_OUT_STARS = 0x2B670CD0;
    constexpr uint32_t GET_TIME_OF_DAY             = 0x384B3876;
    constexpr uint32_t GET_CHAR_HEADING            = 0x057A3AC7;
    constexpr uint32_t GET_CHAR_COORDINATES        = 0x2B5C06E6;
    constexpr uint32_t IS_CHAR_IN_ANY_CAR          = 0x71184DA3;
    constexpr uint32_t GET_CAR_CHAR_IS_USING       = 0x1B067237;
    constexpr uint32_t GET_CAR_SPEED               = 0x16DD2D00;
    constexpr uint32_t GET_CAR_HEALTH              = 0x4D417CD3;
    constexpr uint32_t GET_ENGINE_HEALTH           = 0x2B0A05E0;
    constexpr uint32_t GET_CAR_MODEL               = 0x5FF84497;
    constexpr uint32_t GET_CAR_HEADING             = 0x46803CFA;
    constexpr uint32_t GET_CURRENT_CHAR_WEAPON     = 0x5AB8289F;
    constexpr uint32_t GET_AMMO_IN_CHAR_WEAPON     = 0x23E140A9;
    constexpr uint32_t GET_AMMO_IN_CLIP            = 0x612C748F;
    constexpr uint32_t HAS_CHAR_GOT_WEAPON         = 0x11F759DE;
    constexpr uint32_t SET_CURRENT_CHAR_WEAPON     = 0x6CF44DD6;
    constexpr uint32_t GIVE_WEAPON_TO_CHAR         = 0x03E90416;
    constexpr uint32_t SET_TIME_SCALE              = 0x24D467CC;
    constexpr uint32_t PAUSE_GAME                  = 0x7FB41425;
    constexpr uint32_t UNPAUSE_GAME                = 0x2A783A43;
    constexpr uint32_t STORE_SCORE                 = 0x1E203014;
    constexpr uint32_t GET_NAME_OF_ZONE            = 0x25442DF7;
    constexpr uint32_t FIND_STREET_NAME_AT_POS     = 0x49763A4F;
    constexpr uint32_t GET_STRING_FROM_HASH_KEY    = 0x16E14EA4;
    constexpr uint32_t GET_STRING_FROM_TEXT_FILE   = 0x332F0E9A;
    constexpr uint32_t GET_GAME_CAM                = 0x0B2A2801;
    constexpr uint32_t GET_CAM_ROT                 = 0x51A06698;
    constexpr uint32_t GET_CAM_POS                 = 0x60C22E93;
    constexpr uint32_t GET_CAM_FOV                 = 0x7BF4652D;
    constexpr uint32_t GET_PLAYER_RADIO_INDEX      = 0x4E493AAF;
    constexpr uint32_t GET_PLAYER_RADIO_NAME       = 0x25136AC2;
    constexpr uint32_t GET_AUDIBLE_MUSIC_TRACK_ID  = 0x18246AC8;
    constexpr uint32_t IS_RADIO_RETUNING           = 0x45C344AA;
    constexpr uint32_t CLEAR_CHAR_LAST_DAMAGE_ENT  = 0x0AB9317B;
    constexpr uint32_t GET_FIRST_BLIP_INFO_ID      = 0x3BD729E9;
    constexpr uint32_t GET_NEXT_BLIP_INFO_ID       = 0x154932F0;
    constexpr uint32_t GET_BLIP_COORDS             = 0x4C1E75DB;
    constexpr uint32_t GET_BLIP_SPRITE             = 0x30B1316B;
    constexpr uint32_t GET_BLIP_COLOUR             = 0x59B425DA;
    constexpr uint32_t DOES_BLIP_EXIST             = 0x590A6FF4;
    constexpr uint32_t IS_CHAR_DEAD                = 0x6A6B4F18;
    constexpr uint32_t IS_PLAYER_DEAD              = 0x12AE0E27;
    constexpr uint32_t IS_PLAYER_PLAYING           = 0x08274BA4;
    constexpr uint32_t DOES_VEHICLE_EXIST          = 0x67A42263;
    constexpr uint32_t IS_PAUSE_MENU_ACTIVE        = 0x6C4568A7;
    constexpr uint32_t HAS_CUTSCENE_FINISHED       = 0x4ECE1AD2;
    constexpr uint32_t IS_SCREEN_FADED_OUT         = 0x59EE3A11;
    constexpr uint32_t IS_SCREEN_FADING_OUT        = 0x0A940E03;
    constexpr uint32_t ADD_SCORE                   = 0x537379A8;
    constexpr uint32_t SET_CAR_ENGINE_ON           = 0x0CAA42D0;
    constexpr uint32_t ALTER_WANTED_LEVEL          = 0x60C80EC9;
    constexpr uint32_t APPLY_WANTED_LEVEL_CHANGE   = 0x705A6ED9;
    constexpr uint32_t IS_CHAR_SHOOTING            = 0x324D1594;
    constexpr uint32_t DOES_OBJECT_OF_TYPE_EXIST   = 0x1F881A88;
    constexpr uint32_t SET_CHAR_HEALTH             = 0x575E2880;
    constexpr uint32_t ADD_ARMOUR_TO_CHAR          = 0x1C623537;
    constexpr uint32_t GET_CAR_COORDINATES         = 0x2D432EAB;
    constexpr uint32_t CREATE_CAR                  = 0x2F1D6843;
    constexpr uint32_t REQUEST_MODEL               = 0x502B5185;
    constexpr uint32_t HAS_MODEL_LOADED            = 0x4E61480A;
    constexpr uint32_t MARK_MODEL_NOT_NEEDED       = 0x00FA0E33;
    constexpr uint32_t GET_CAR_COLOURS             = 0x6CAC3D62;
    constexpr uint32_t CHANGE_CAR_COLOUR           = 0x06441EAF;
    constexpr uint32_t OPEN_CAR_DOOR               = 0x1E352CEF;
    constexpr uint32_t SHUT_CAR_DOOR               = 0x5E7A620E;
    constexpr uint32_t SET_CAR_ON_GROUND_PROPERLY  = 0x0E717E98;
    constexpr uint32_t ADD_BLIP_FOR_COORD          = 0x3E7D3074;
    constexpr uint32_t CHANGE_BLIP_SPRITE          = 0x6A90123D;
    constexpr uint32_t CHANGE_BLIP_COLOUR          = 0x1D8800E3;
    constexpr uint32_t CHANGE_BLIP_NAME_FROM_ASCII = 0x6C9F2330;
    constexpr uint32_t SET_BLIP_AS_SHORT_RANGE     = 0x2ED90276;
    constexpr uint32_t REMOVE_BLIP                 = 0x7BBF3625;
    constexpr uint32_t SET_CAR_COORDINATES         = 0x567B6C56;
    constexpr uint32_t ADD_BLIP_FOR_CAR            = 0x6D21564D;
    constexpr uint32_t GET_CURRENT_WEATHER         = 0x27E421EA;
    constexpr uint32_t IS_CAR_UPSIDEDOWN           = 0x2E291239;
    constexpr uint32_t GET_CAR_ROLL                = 0x09C95A65;
    constexpr uint32_t APPLY_FORCE_TO_CAR          = 0x434611A3;
    constexpr uint32_t SET_CAM_FOV                 = 0x55D470C2;
    constexpr uint32_t SET_CAR_HEALTH              = 0x49B6525C;
    constexpr uint32_t SET_ENGINE_HEALTH           = 0x3F413561;
    constexpr uint32_t FIX_CAR                     = 0x3D562F78;
    constexpr uint32_t SET_VEHICLE_DIRT_LEVEL      = 0x02A57428;
    constexpr uint32_t CREATE_CAM                  = 0x694A0DC1;
    constexpr uint32_t SET_CAM_ACTIVE              = 0x43E42686;
    constexpr uint32_t SET_CAM_PROPAGATE           = 0x44414E60;
    constexpr uint32_t SET_CAM_POS                 = 0x152F6314;
    constexpr uint32_t SET_CAM_ROT                 = 0x746744D1;
    constexpr uint32_t ACTIVATE_SCRIPTED_CAMS      = 0x3EBE11B9;
    constexpr uint32_t DESTROY_CAM                 = 0x14334EEE;
    constexpr uint32_t GET_RADIO_NAME              = 0x7EC9580E;
    constexpr uint32_t SET_ROUTE                   = 0x7B8D68E7;
}

struct PoliceUnitInfo {
    Vec3  pos;
    float dist;
    bool  isAir;
    bool  isOnFoot;
};

struct ScannedPedInfo {
    Vec3        pos;
    float       dist;
    bool        isCop;
    bool        inCar;
    const void* ptr;
    uint32_t    handle;
};

struct NativeTable {
    NativeHandler getPlayerId             = nullptr;
    NativeHandler getPlayerChar           = nullptr;
    NativeHandler getCharHealth           = nullptr;
    NativeHandler getCharArmour           = nullptr;
    NativeHandler storeWantedLevel        = nullptr;
    NativeHandler playerHasGreyedOutStars = nullptr;
    NativeHandler getTimeOfDay            = nullptr;
    NativeHandler getCharHeading          = nullptr;
    NativeHandler getCharCoordinates      = nullptr;
    NativeHandler isCharInAnyCar          = nullptr;
    NativeHandler getCarCharIsUsing       = nullptr;
    NativeHandler getCarSpeed             = nullptr;
    NativeHandler getCarHealth            = nullptr;
    NativeHandler getEngineHealth         = nullptr;
    NativeHandler getCarModel             = nullptr;
    NativeHandler getCarHeading           = nullptr;
    NativeHandler getCurrentCharWeapon    = nullptr;
    NativeHandler getAmmoInCharWeapon     = nullptr;
    NativeHandler getAmmoInClip           = nullptr;
    NativeHandler hasCharGotWeapon        = nullptr;
    NativeHandler setCurrentCharWeapon    = nullptr;
    NativeHandler giveWeaponToChar        = nullptr;
    NativeHandler setTimeScale            = nullptr;
    NativeHandler pauseGame               = nullptr;
    NativeHandler unpauseGame             = nullptr;
    NativeHandler storeScore              = nullptr;
    NativeHandler getNameOfZone           = nullptr;
    NativeHandler findStreetNameAtPos     = nullptr;
    NativeHandler getStringFromHashKey    = nullptr;
    NativeHandler getStringFromTextFile   = nullptr;
    NativeHandler getGameCam              = nullptr;
    NativeHandler getCamRot               = nullptr;
    NativeHandler getCamPos               = nullptr;
    NativeHandler getCamFov               = nullptr;
    NativeHandler getPlayerRadioIndex     = nullptr;
    NativeHandler getPlayerRadioName      = nullptr;
    NativeHandler getAudibleMusicTrackId  = nullptr;
    NativeHandler isRadioRetuning         = nullptr;
    NativeHandler clearCharLastDamageEnt  = nullptr;
    NativeHandler getFirstBlipInfoId      = nullptr;
    NativeHandler getNextBlipInfoId       = nullptr;
    NativeHandler getBlipCoords           = nullptr;
    NativeHandler getBlipSprite           = nullptr;
    NativeHandler getBlipColour           = nullptr;
    NativeHandler doesBlipExist           = nullptr;
    NativeHandler isCharDead              = nullptr;
    NativeHandler isPlayerDead            = nullptr;
    NativeHandler isPlayerPlaying         = nullptr;
    NativeHandler doesVehicleExist        = nullptr;
    NativeHandler isPauseMenuActive       = nullptr;
    NativeHandler hasCutsceneFinished     = nullptr;
    NativeHandler isScreenFadedOut        = nullptr;
    NativeHandler isScreenFadingOut       = nullptr;
    NativeHandler addScore                = nullptr;
    NativeHandler setCarEngineOn          = nullptr;
    NativeHandler alterWantedLevel        = nullptr;
    NativeHandler applyWantedLevelChange  = nullptr;
    NativeHandler isCharShooting          = nullptr;
    NativeHandler doesObjectOfTypeExist   = nullptr;
    NativeHandler setCharHealth           = nullptr;
    NativeHandler addArmourToChar         = nullptr;
    NativeHandler getCarCoordinates       = nullptr;
    NativeHandler createCar               = nullptr;
    NativeHandler requestModel            = nullptr;
    NativeHandler hasModelLoaded          = nullptr;
    NativeHandler markModelNotNeeded      = nullptr;
    NativeHandler getCarColours           = nullptr;
    NativeHandler changeCarColour         = nullptr;
    NativeHandler openCarDoor             = nullptr;
    NativeHandler shutCarDoor             = nullptr;
    NativeHandler setCarOnGroundProperly  = nullptr;
    NativeHandler addBlipForCoord         = nullptr;
    NativeHandler changeBlipSprite        = nullptr;
    NativeHandler changeBlipColour        = nullptr;
    NativeHandler changeBlipNameFromAscii = nullptr;
    NativeHandler setBlipAsShortRange     = nullptr;
    NativeHandler removeBlip              = nullptr;
    NativeHandler setCarCoordinates       = nullptr;
    NativeHandler addBlipForCar           = nullptr;
    NativeHandler getCurrentWeather       = nullptr;
    NativeHandler isCarUpsidedown         = nullptr;
    NativeHandler getCarRoll              = nullptr;
    NativeHandler applyForceToCar         = nullptr;
    NativeHandler setCamFov               = nullptr;
    NativeHandler setCarHealth            = nullptr;
    NativeHandler setEngineHealth         = nullptr;
    NativeHandler fixCar                  = nullptr;
    NativeHandler setVehicleDirtLevel     = nullptr;
    NativeHandler createCam               = nullptr;
    NativeHandler setCamActive            = nullptr;
    NativeHandler setCamPropagate         = nullptr;
    NativeHandler setCamPos               = nullptr;
    NativeHandler setCamRot               = nullptr;
    NativeHandler activateScriptedCams    = nullptr;
    NativeHandler destroyCam              = nullptr;
    NativeHandler getRadioName            = nullptr;
    NativeHandler setRoute                = nullptr;

    int32_t*  pPlayerInFocus = nullptr;
    void**    pPlayersArray  = nullptr;

    // Ped pool handle->CPed* resolver extracted from CLEAR_CHAR_LAST_DAMAGE_ENTITY (ASLR-safe!)
    using PedPoolGetAtFn = void*(__thiscall*)(void*, uint32_t);
    void**         ppPedPool      = nullptr;
    PedPoolGetAtFn fnPedPoolGetAt = nullptr;

    // Vehicle pool & CModelInfo::ms_modelInfoPtrs extracted from GET_CAR_MODEL (ASLR-safe!)
    void**         ppVehPool      = nullptr;
    void**         pModelInfoPtrs = nullptr;

    bool initialized = false;

    static uintptr_t GetTextRange(uintptr_t& outSize) {
        HMODULE mod = GetModuleHandleA(nullptr);
        auto base = reinterpret_cast<uintptr_t>(mod);
        auto dos  = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        auto nt   = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        auto sec  = IMAGE_FIRST_SECTION(nt);
        for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
            if (std::memcmp(sec[i].Name, ".text", 5) == 0) {
                outSize = sec[i].Misc.VirtualSize;
                return base + sec[i].VirtualAddress;
            }
        }
        outSize = 0;
        return 0;
    }

    static NativeHandler FindNativeByHash(uintptr_t textStart, uintptr_t textSize, uint32_t hash) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(textStart);
        uint8_t b0 = static_cast<uint8_t>(hash & 0xFF);
        uint8_t b1 = static_cast<uint8_t>((hash >> 8) & 0xFF);
        uint8_t b2 = static_cast<uint8_t>((hash >> 16) & 0xFF);
        uint8_t b3 = static_cast<uint8_t>((hash >> 24) & 0xFF);

        for (uintptr_t i = 5; i + 5 < textSize; ++i) {
            if (p[i] == 0x68 && p[i + 1] == b0 && p[i + 2] == b1 && p[i + 3] == b2 && p[i + 4] == b3) {
                if (p[i - 5] == 0x68) {
                    uintptr_t fnAddr = *reinterpret_cast<const uintptr_t*>(p + i - 4);
                    if (fnAddr >= textStart && fnAddr < textStart + textSize) {
                        return reinterpret_cast<NativeHandler>(fnAddr);
                    }
                }
            }
        }
        return nullptr;
    }

    bool ResolveAll() {
        uintptr_t textSize = 0;
        uintptr_t textStart = GetTextRange(textSize);
        if (!textStart || !textSize) return false;

        auto find = [&](uint32_t h) { return FindNativeByHash(textStart, textSize, h); };

        getPlayerId           = find(Hash::GET_PLAYER_ID);
        getPlayerChar         = find(Hash::GET_PLAYER_CHAR);
        getCharHealth         = find(Hash::GET_CHAR_HEALTH);
        getCharArmour         = find(Hash::GET_CHAR_ARMOUR);
        storeWantedLevel      = find(Hash::STORE_WANTED_LEVEL);
        playerHasGreyedOutStars = find(Hash::PLAYER_HAS_GREYED_OUT_STARS);
        getTimeOfDay          = find(Hash::GET_TIME_OF_DAY);
        getCharHeading        = find(Hash::GET_CHAR_HEADING);
        getCharCoordinates    = find(Hash::GET_CHAR_COORDINATES);
        isCharInAnyCar        = find(Hash::IS_CHAR_IN_ANY_CAR);
        getCarCharIsUsing     = find(Hash::GET_CAR_CHAR_IS_USING);
        getCarSpeed           = find(Hash::GET_CAR_SPEED);
        getCarHealth          = find(Hash::GET_CAR_HEALTH);
        getEngineHealth       = find(Hash::GET_ENGINE_HEALTH);
        getCarModel           = find(Hash::GET_CAR_MODEL);
        getCarHeading         = find(Hash::GET_CAR_HEADING);
        getCurrentCharWeapon  = find(Hash::GET_CURRENT_CHAR_WEAPON);
        getAmmoInCharWeapon   = find(Hash::GET_AMMO_IN_CHAR_WEAPON);
        getAmmoInClip         = find(Hash::GET_AMMO_IN_CLIP);
        hasCharGotWeapon      = find(Hash::HAS_CHAR_GOT_WEAPON);
        setCurrentCharWeapon  = find(Hash::SET_CURRENT_CHAR_WEAPON);
        giveWeaponToChar      = find(Hash::GIVE_WEAPON_TO_CHAR);
        setTimeScale          = find(Hash::SET_TIME_SCALE);
        pauseGame             = find(Hash::PAUSE_GAME);
        unpauseGame           = find(Hash::UNPAUSE_GAME);
        storeScore            = find(Hash::STORE_SCORE);
        getNameOfZone         = find(Hash::GET_NAME_OF_ZONE);
        findStreetNameAtPos   = find(Hash::FIND_STREET_NAME_AT_POS);
        getStringFromHashKey  = find(Hash::GET_STRING_FROM_HASH_KEY);
        getStringFromTextFile = find(Hash::GET_STRING_FROM_TEXT_FILE);
        getGameCam            = find(Hash::GET_GAME_CAM);
        getCamRot             = find(Hash::GET_CAM_ROT);
        getCamPos             = find(Hash::GET_CAM_POS);
        getCamFov             = find(Hash::GET_CAM_FOV);
        getPlayerRadioIndex   = find(Hash::GET_PLAYER_RADIO_INDEX);
        getPlayerRadioName    = find(Hash::GET_PLAYER_RADIO_NAME);
        getAudibleMusicTrackId = find(Hash::GET_AUDIBLE_MUSIC_TRACK_ID);
        isRadioRetuning       = find(Hash::IS_RADIO_RETUNING);
        clearCharLastDamageEnt = find(Hash::CLEAR_CHAR_LAST_DAMAGE_ENT);
        getFirstBlipInfoId    = find(Hash::GET_FIRST_BLIP_INFO_ID);
        getNextBlipInfoId     = find(Hash::GET_NEXT_BLIP_INFO_ID);
        getBlipCoords         = find(Hash::GET_BLIP_COORDS);
        getBlipSprite         = find(Hash::GET_BLIP_SPRITE);
        getBlipColour         = find(Hash::GET_BLIP_COLOUR);
        doesBlipExist         = find(Hash::DOES_BLIP_EXIST);
        isCharDead            = find(Hash::IS_CHAR_DEAD);
        isPlayerDead          = find(Hash::IS_PLAYER_DEAD);
        isPlayerPlaying       = find(Hash::IS_PLAYER_PLAYING);
        doesVehicleExist      = find(Hash::DOES_VEHICLE_EXIST);
        isPauseMenuActive     = find(Hash::IS_PAUSE_MENU_ACTIVE);
        hasCutsceneFinished   = find(Hash::HAS_CUTSCENE_FINISHED);
        isScreenFadedOut      = find(Hash::IS_SCREEN_FADED_OUT);
        isScreenFadingOut     = find(Hash::IS_SCREEN_FADING_OUT);
        addScore              = find(Hash::ADD_SCORE);
        setCarEngineOn        = find(Hash::SET_CAR_ENGINE_ON);
        alterWantedLevel      = find(Hash::ALTER_WANTED_LEVEL);
        applyWantedLevelChange = find(Hash::APPLY_WANTED_LEVEL_CHANGE);
        isCharShooting        = find(Hash::IS_CHAR_SHOOTING);
        doesObjectOfTypeExist = find(Hash::DOES_OBJECT_OF_TYPE_EXIST);
        setCharHealth         = find(Hash::SET_CHAR_HEALTH);
        addArmourToChar       = find(Hash::ADD_ARMOUR_TO_CHAR);
        getCarCoordinates     = find(Hash::GET_CAR_COORDINATES);
        createCar             = find(Hash::CREATE_CAR);
        requestModel          = find(Hash::REQUEST_MODEL);
        hasModelLoaded        = find(Hash::HAS_MODEL_LOADED);
        markModelNotNeeded    = find(Hash::MARK_MODEL_NOT_NEEDED);
        getCarColours         = find(Hash::GET_CAR_COLOURS);
        changeCarColour       = find(Hash::CHANGE_CAR_COLOUR);
        openCarDoor           = find(Hash::OPEN_CAR_DOOR);
        shutCarDoor           = find(Hash::SHUT_CAR_DOOR);
        setCarOnGroundProperly = find(Hash::SET_CAR_ON_GROUND_PROPERLY);
        addBlipForCoord       = find(Hash::ADD_BLIP_FOR_COORD);
        changeBlipSprite      = find(Hash::CHANGE_BLIP_SPRITE);
        changeBlipColour      = find(Hash::CHANGE_BLIP_COLOUR);
        changeBlipNameFromAscii = find(Hash::CHANGE_BLIP_NAME_FROM_ASCII);
        setBlipAsShortRange   = find(Hash::SET_BLIP_AS_SHORT_RANGE);
        removeBlip            = find(Hash::REMOVE_BLIP);
        setCarCoordinates     = find(Hash::SET_CAR_COORDINATES);
        addBlipForCar         = find(Hash::ADD_BLIP_FOR_CAR);
        getCurrentWeather     = find(Hash::GET_CURRENT_WEATHER);
        isCarUpsidedown       = find(Hash::IS_CAR_UPSIDEDOWN);
        getCarRoll            = find(Hash::GET_CAR_ROLL);
        applyForceToCar       = find(Hash::APPLY_FORCE_TO_CAR);
        setCamFov             = find(Hash::SET_CAM_FOV);
        setCarHealth          = find(Hash::SET_CAR_HEALTH);
        setEngineHealth       = find(Hash::SET_ENGINE_HEALTH);
        fixCar                = find(Hash::FIX_CAR);
        setVehicleDirtLevel   = find(Hash::SET_VEHICLE_DIRT_LEVEL);
        createCam             = find(Hash::CREATE_CAM);
        setCamActive          = find(Hash::SET_CAM_ACTIVE);
        setCamPropagate       = find(Hash::SET_CAM_PROPAGATE);
        setCamPos             = find(Hash::SET_CAM_POS);
        setCamRot             = find(Hash::SET_CAM_ROT);
        activateScriptedCams  = find(Hash::ACTIVATE_SCRIPTED_CAMS);
        destroyCam            = find(Hash::DESTROY_CAM);
        getRadioName          = find(Hash::GET_RADIO_NAME);
        setRoute              = find(Hash::SET_ROUTE);

        if (getPlayerId) {
            const uint8_t* w = reinterpret_cast<const uint8_t*>(getPlayerId);
            if (w[0] == 0xE8) {
                int32_t rel = *reinterpret_cast<const int32_t*>(w + 1);
                const uint8_t* impl = w + 5 + rel;
                if (impl[0] == 0xA1 && impl[5] == 0x83 && impl[6] == 0xF8 && impl[7] == 0xFF) {
                    pPlayerInFocus = *reinterpret_cast<int32_t* const*>(impl + 1);
                    if (impl[20] == 0x8B && impl[21] == 0x04 && impl[22] == 0x85) {
                        pPlayersArray = *reinterpret_cast<void** const*>(impl + 23);
                    }
                }
            }
        }

        // Extract CPools::ms_pPedPool & PedPool::GetAt from CLEAR_CHAR_LAST_DAMAGE_ENTITY
        // Wrapper: 8B 44 24 04 8B 40 08 FF 30 E8 <rel32> -> impl: FF 74 24 04 8B 0D <ppPedPool> E8 <fnGetAt>
        if (clearCharLastDamageEnt) {
            const uint8_t* w = reinterpret_cast<const uint8_t*>(clearCharLastDamageEnt);
            if (w[9] == 0xE8) {
                int32_t rel = *reinterpret_cast<const int32_t*>(w + 10);
                const uint8_t* impl = w + 14 + rel;
                if (impl[4] == 0x8B && impl[5] == 0x0D && impl[10] == 0xE8) {
                    ppPedPool = *reinterpret_cast<void** const*>(impl + 6);
                    int32_t relGet = *reinterpret_cast<const int32_t*>(impl + 11);
                    fnPedPoolGetAt = reinterpret_cast<PedPoolGetAtFn>(const_cast<uint8_t*>(impl + 15 + relGet));
                }
            }
        }

        // Extract CPools::ms_pVehiclePool & CModelInfo::ms_modelInfoPtrs from GET_CAR_MODEL (ASLR-safe!)
        // Wrapper: 8B 44 24 04 8B 40 08 FF 70 04 FF 30 E8 <rel32>
        // Impl:    FF 74 24 04 8B 0D <ppVehPool> E8 <GetAt> ... 0F BF 40 2E 8B 04 85 <pModelInfoPtrs>
        if (getCarModel) {
            const uint8_t* w = reinterpret_cast<const uint8_t*>(getCarModel);
            if (w[12] == 0xE8) {
                int32_t rel = *reinterpret_cast<const int32_t*>(w + 13);
                const uint8_t* impl = w + 17 + rel;
                if (impl[4] == 0x8B && impl[5] == 0x0D) {
                    ppVehPool = *reinterpret_cast<void** const*>(impl + 6);
                }
                for (int k = 16; k < 48; ++k) {
                    if (impl[k] == 0x0F && impl[k + 1] == 0xBF && impl[k + 2] == 0x40 && impl[k + 3] == 0x2E &&
                        impl[k + 4] == 0x8B && impl[k + 5] == 0x04 && impl[k + 6] == 0x85) {
                        pModelInfoPtrs = *reinterpret_cast<void** const*>(impl + k + 7);
                        break;
                    }
                }
            }
        }

        initialized = (getPlayerId && getPlayerChar && getCharHealth && getCharArmour && pPlayerInFocus && pPlayersArray);
        return initialized;
    }

    bool GetLastAttackerPosSEH(uint32_t pedHandle, Vec3& outPos) const {
        if (!ppPedPool || !fnPedPoolGetAt || pedHandle == 0) return false;
        __try {
            void* pool = *ppPedPool;
            if (!pool) return false;
            void* pedPtr = fnPedPoolGetAt(pool, pedHandle);
            if (!pedPtr) return false;
            // Verified CPed::m_pLastDamageEntity at +0x01E4 (HAS_CHAR_BEEN_DAMAGED_BY_CHAR 0x00BA796F)
            void* attacker = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(pedPtr) + 0x01E4);
            if (!attacker || attacker == pedPtr) return false;
            // Verified CEntity::m_pMatrix at +0x20, Matrix34::d (position) at +0x30
            const float* mat = *reinterpret_cast<const float* const*>(reinterpret_cast<const uint8_t*>(attacker) + 0x20);
            if (!mat) return false;
            float x = mat[12], y = mat[13], z = mat[14];
            if (x > -10000.0f && x < 10000.0f && y > -10000.0f && y < 10000.0f && z > -2000.0f && z < 5000.0f) {
                outPos = { x, y, z };
                return true;
            }
            return false;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    // Safe live scan of CVehiclePool for active nearby LCPD/NOOSE/FIB ground units & Police Helicopters!
    void ScanNearbyPoliceSEH(const Vec3& playerPos, bool inCar, uint32_t wantedLevel,
                             const uint32_t* groundHashes, int numGround,
                             const uint32_t* airHashes, int numAir,
                             int& outGroundUnits, int& outAirUnits,
                             PoliceUnitInfo* outUnits = nullptr, int maxUnits = 0, int* outUnitCount = nullptr) const {
        outGroundUnits = 0;
        outAirUnits    = 0;
        if (outUnitCount) *outUnitCount = 0;
        if (!ppVehPool || !pModelInfoPtrs) return;
        __try {
            const uint8_t* pool = reinterpret_cast<const uint8_t*>(*ppVehPool);
            if (!pool) return;
            const uint8_t* objects  = *reinterpret_cast<const uint8_t* const*>(pool + 0x00);
            const uint8_t* flags    = *reinterpret_cast<const uint8_t* const*>(pool + 0x04);
            int32_t        maxCount = *reinterpret_cast<const int32_t*>(pool + 0x08);
            int32_t        elemSize = *reinterpret_cast<const int32_t*>(pool + 0x0C);
            if (!objects || !flags || maxCount <= 0 || maxCount > 512 || elemSize < 0x100 || elemSize > 0x4000) {
                return;
            }

            for (int32_t i = 0; i < maxCount; ++i) {
                if (flags[i] & 0x80) continue; // free slot
                const uint8_t* veh = objects + static_cast<size_t>(i) * static_cast<size_t>(elemSize);
                int16_t modelIdx = *reinterpret_cast<const int16_t*>(veh + 0x2E);
                if (modelIdx < 0 || modelIdx >= 31000) continue;
                const uint8_t* mi = reinterpret_cast<const uint8_t*>(pModelInfoPtrs[modelIdx]);
                if (!mi) continue;
                uint32_t hash = *reinterpret_cast<const uint32_t*>(mi + 0x3C);

                bool isAir = false;
                for (int k = 0; k < numAir; ++k) {
                    if (hash == airHashes[k]) { isAir = true; break; }
                }
                bool isGround = false;
                if (!isAir) {
                    for (int k = 0; k < numGround; ++k) {
                        if (hash == groundHashes[k]) { isGround = true; break; }
                    }
                }
                if (!isAir && !isGround) continue;

                const float* mat = *reinterpret_cast<const float* const*>(veh + 0x20);
                if (!mat) continue;
                float vx = mat[12], vy = mat[13], vz = mat[14];
                float dx = vx - playerPos.x;
                float dy = vy - playerPos.y;
                float d2 = dx * dx + dy * dy;

                // Skip player's own vehicle (e.g. if Niko stole a cop car!)
                if (inCar && d2 < 9.0f) continue;

                bool counted = false;
                if (isAir) {
                    // Count police helicopter if nearby and airborne (or high wanted level active)
                    if (d2 < 380.0f * 380.0f && (vz > playerPos.z + 6.5f || wantedLevel >= 3)) {
                        ++outAirUnits;
                        counted = true;
                    }
                } else {
                    if (d2 < 230.0f * 230.0f) {
                        ++outGroundUnits;
                        counted = true;
                    }
                }
                if (counted && outUnits && outUnitCount && *outUnitCount < maxUnits) {
                    outUnits[*outUnitCount] = { { vx, vy, vz }, std::sqrt(d2), isAir, false };
                    ++(*outUnitCount);
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            outGroundUnits = 0;
            outAirUnits    = 0;
            if (outUnitCount) *outUnitCount = 0;
        }
    }

    // Safe live scan of CPedPool for living cops on foot (appends to outUnits, skipping cops inside already-found cop cars!)
    void ScanNearbyCopPedsSEH(uint32_t playerPedHandle, const Vec3& playerPos,
                              const uint32_t* copPedHashes, int numCopPedHashes,
                              PoliceUnitInfo* outUnits, int maxUnits, int& ioUnitCount) const {
        if (!ppPedPool || !fnPedPoolGetAt || !pModelInfoPtrs || !copPedHashes || numCopPedHashes <= 0) return;
        if (!outUnits || ioUnitCount >= maxUnits) return;
        int vehCount = ioUnitCount;
        __try {
            void* poolRaw = *ppPedPool;
            if (!poolRaw) return;
            void* playerPtr = (playerPedHandle != 0) ? fnPedPoolGetAt(poolRaw, playerPedHandle) : nullptr;

            const uint8_t* pool     = reinterpret_cast<const uint8_t*>(poolRaw);
            const uint8_t* objects  = *reinterpret_cast<const uint8_t* const*>(pool + 0x00);
            const uint8_t* flags    = *reinterpret_cast<const uint8_t* const*>(pool + 0x04);
            int32_t        maxCount = *reinterpret_cast<const int32_t*>(pool + 0x08);
            int32_t        elemSize = *reinterpret_cast<const int32_t*>(pool + 0x0C);
            if (!objects || !flags || maxCount <= 0 || maxCount > 512 || elemSize < 0x100 || elemSize > 0x4000) {
                return;
            }

            for (int32_t i = 0; i < maxCount && ioUnitCount < maxUnits; ++i) {
                uint8_t fl = flags[i];
                if (fl & 0x80) continue;
                const uint8_t* ped = objects + static_cast<size_t>(i) * static_cast<size_t>(elemSize);
                if (ped == playerPtr) continue;

                int16_t modelIdx = *reinterpret_cast<const int16_t*>(ped + 0x2E);
                if (modelIdx < 0 || modelIdx >= 31000) continue;
                const uint8_t* mi = reinterpret_cast<const uint8_t*>(pModelInfoPtrs[modelIdx]);
                if (!mi) continue;
                uint32_t hash = *reinterpret_cast<const uint32_t*>(mi + 0x3C);

                bool isCop = false;
                for (int k = 0; k < numCopPedHashes; ++k) {
                    if (hash == copPedHashes[k]) { isCop = true; break; }
                }
                if (!isCop) continue;

                const float* mat = *reinterpret_cast<const float* const*>(ped + 0x20);
                if (!mat) continue;
                float px = mat[12], py = mat[13], pz = mat[14];
                if (px < -10000.0f || px > 10000.0f || py < -10000.0f || py > 10000.0f) continue;

                float dx = px - playerPos.x;
                float dy = py - playerPos.y;
                float d2 = dx * dx + dy * dy;
                if (d2 > 210.0f * 210.0f) continue;

                uint32_t handle = (static_cast<uint32_t>(i) << 8) | static_cast<uint32_t>(fl);
                if (isCharDead && Invoke<uint32_t>(isCharDead, handle) != 0) continue;

                // Skip cops sitting inside an already-tracked police vehicle so we don't double-draw
                bool insideVeh = false;
                for (int v = 0; v < vehCount; ++v) {
                    float vdx = px - outUnits[v].pos.x;
                    float vdy = py - outUnits[v].pos.y;
                    if (vdx * vdx + vdy * vdy < 12.25f) { insideVeh = true; break; }
                }
                if (insideVeh) continue;

                outUnits[ioUnitCount++] = { { px, py, pz }, std::sqrt(d2), false, true };
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            // Keep already-collected vehicle units intact
        }
    }

    // Fast pool check: returns true if (wx, wy) is within maxDist of ANY police vehicle or cop ped!
    // Used to prevent police radar blips (sprite 0) from ever being mistaken for yellow mission objectives!
    bool IsNearAnyPoliceEntitySEH(float wx, float wy, float maxDist,
                                  const uint32_t* groundHashes, int numGround,
                                  const uint32_t* airHashes, int numAir,
                                  const uint32_t* copPedHashes, int numCopPedHashes) const {
        const float maxD2 = maxDist * maxDist;
        __try {
            if (ppVehPool && pModelInfoPtrs) {
                const uint8_t* pool = reinterpret_cast<const uint8_t*>(*ppVehPool);
                if (pool) {
                    const uint8_t* objects  = *reinterpret_cast<const uint8_t* const*>(pool + 0x00);
                    const uint8_t* flags    = *reinterpret_cast<const uint8_t* const*>(pool + 0x04);
                    int32_t        maxCount = *reinterpret_cast<const int32_t*>(pool + 0x08);
                    int32_t        elemSize = *reinterpret_cast<const int32_t*>(pool + 0x0C);
                    if (objects && flags && maxCount > 0 && maxCount <= 512 && elemSize >= 0x100 && elemSize <= 0x4000) {
                        for (int32_t i = 0; i < maxCount; ++i) {
                            if (flags[i] & 0x80) continue;
                            const uint8_t* veh = objects + static_cast<size_t>(i) * static_cast<size_t>(elemSize);
                            int16_t modelIdx = *reinterpret_cast<const int16_t*>(veh + 0x2E);
                            if (modelIdx < 0 || modelIdx >= 31000) continue;
                            const uint8_t* mi = reinterpret_cast<const uint8_t*>(pModelInfoPtrs[modelIdx]);
                            if (!mi) continue;
                            uint32_t hash = *reinterpret_cast<const uint32_t*>(mi + 0x3C);
                            bool isCopVeh = false;
                            for (int k = 0; k < numGround; ++k) if (hash == groundHashes[k]) { isCopVeh = true; break; }
                            if (!isCopVeh) {
                                for (int k = 0; k < numAir; ++k) if (hash == airHashes[k]) { isCopVeh = true; break; }
                            }
                            if (!isCopVeh) continue;
                            const float* mat = *reinterpret_cast<const float* const*>(veh + 0x20);
                            if (!mat) continue;
                            float dx = mat[12] - wx, dy = mat[13] - wy;
                            if (dx * dx + dy * dy <= maxD2) return true;
                        }
                    }
                }
            }
            if (ppPedPool && pModelInfoPtrs && copPedHashes && numCopPedHashes > 0) {
                const uint8_t* pool = reinterpret_cast<const uint8_t*>(*ppPedPool);
                if (pool) {
                    const uint8_t* objects  = *reinterpret_cast<const uint8_t* const*>(pool + 0x00);
                    const uint8_t* flags    = *reinterpret_cast<const uint8_t* const*>(pool + 0x04);
                    int32_t        maxCount = *reinterpret_cast<const int32_t*>(pool + 0x08);
                    int32_t        elemSize = *reinterpret_cast<const int32_t*>(pool + 0x0C);
                    if (objects && flags && maxCount > 0 && maxCount <= 512 && elemSize >= 0x100 && elemSize <= 0x4000) {
                        for (int32_t i = 0; i < maxCount; ++i) {
                            if (flags[i] & 0x80) continue;
                            const uint8_t* ped = objects + static_cast<size_t>(i) * static_cast<size_t>(elemSize);
                            int16_t modelIdx = *reinterpret_cast<const int16_t*>(ped + 0x2E);
                            if (modelIdx < 0 || modelIdx >= 31000) continue;
                            const uint8_t* mi = reinterpret_cast<const uint8_t*>(pModelInfoPtrs[modelIdx]);
                            if (!mi) continue;
                            uint32_t hash = *reinterpret_cast<const uint32_t*>(mi + 0x3C);
                            bool isCopPed = false;
                            for (int k = 0; k < numCopPedHashes; ++k) if (hash == copPedHashes[k]) { isCopPed = true; break; }
                            if (!isCopPed) continue;
                            const float* mat = *reinterpret_cast<const float* const*>(ped + 0x20);
                            if (!mat) continue;
                            float dx = mat[12] - wx, dy = mat[13] - wy;
                            if (dx * dx + dy * dy <= maxD2) return true;
                        }
                    }
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
        return false;
    }

    // Safe live scan of CPedPool for Kill Confirmation (m_pLastDamageEntity == player) & Focus Scanner peds!
    void ScanPedPoolSEH(uint32_t playerPedHandle, const Vec3& playerPos,
                        bool checkKills, bool collectScanner,
                        const uint32_t* copPedHashes, int numCopPedHashes,
                        const void** outKilledPtrs, int maxKilled, int& outKilledCount,
                        ScannedPedInfo* outScanPeds, int maxScanPeds, int& outScanCount) const {
        outKilledCount = 0;
        outScanCount   = 0;
        if (!ppPedPool || !fnPedPoolGetAt || playerPedHandle == 0) return;
        __try {
            void* poolRaw = *ppPedPool;
            if (!poolRaw) return;
            void* playerPtr = fnPedPoolGetAt(poolRaw, playerPedHandle);
            if (!playerPtr) return;

            const uint8_t* pool     = reinterpret_cast<const uint8_t*>(poolRaw);
            const uint8_t* objects  = *reinterpret_cast<const uint8_t* const*>(pool + 0x00);
            const uint8_t* flags    = *reinterpret_cast<const uint8_t* const*>(pool + 0x04);
            int32_t        maxCount = *reinterpret_cast<const int32_t*>(pool + 0x08);
            int32_t        elemSize = *reinterpret_cast<const int32_t*>(pool + 0x0C);
            if (!objects || !flags || maxCount <= 0 || maxCount > 512 || elemSize < 0x100 || elemSize > 0x4000) {
                return;
            }

            for (int32_t i = 0; i < maxCount; ++i) {
                uint8_t fl = flags[i];
                if (fl & 0x80) continue; // free slot
                const uint8_t* ped = objects + static_cast<size_t>(i) * static_cast<size_t>(elemSize);
                if (ped == playerPtr) continue;

                const float* mat = *reinterpret_cast<const float* const*>(ped + 0x20);
                if (!mat) continue;
                float px = mat[12], py = mat[13], pz = mat[14];
                if (px < -10000.0f || px > 10000.0f || py < -10000.0f || py > 10000.0f) continue;

                float dx = px - playerPos.x;
                float dy = py - playerPos.y;
                float d2 = dx * dx + dy * dy;

                uint32_t handle = (static_cast<uint32_t>(i) << 8) | static_cast<uint32_t>(fl);

                // 1) Kill confirmation: ped damaged by player and now dead
                if (checkKills && d2 < 160.0f * 160.0f && outKilledPtrs && outKilledCount < maxKilled) {
                    void* lastDmg = *reinterpret_cast<void* const*>(ped + 0x01E4);
                    if (lastDmg == playerPtr && isCharDead) {
                        if (Invoke<uint32_t>(isCharDead, handle) != 0) {
                            outKilledPtrs[outKilledCount++] = ped;
                            continue; // dead ped doesn't need scanner marker
                        }
                    }
                }

                // 2) Out-of-combat Focus Scanner: living peds within 65m
                if (collectScanner && d2 > 2.25f && d2 < 65.0f * 65.0f && outScanPeds && outScanCount < maxScanPeds) {
                    if (isCharDead && Invoke<uint32_t>(isCharDead, handle) != 0) continue;
                    bool isCop = false;
                    if (pModelInfoPtrs && copPedHashes && numCopPedHashes > 0) {
                        int16_t modelIdx = *reinterpret_cast<const int16_t*>(ped + 0x2E);
                        if (modelIdx >= 0 && modelIdx < 31000) {
                            const uint8_t* mi = reinterpret_cast<const uint8_t*>(pModelInfoPtrs[modelIdx]);
                            if (mi) {
                                uint32_t hash = *reinterpret_cast<const uint32_t*>(mi + 0x3C);
                                for (int k = 0; k < numCopPedHashes; ++k) {
                                    if (hash == copPedHashes[k]) { isCop = true; break; }
                                }
                            }
                        }
                    }
                    outScanPeds[outScanCount++] = { { px, py, pz + 0.85f }, std::sqrt(d2), isCop, false, ped, handle };
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            outKilledCount = 0;
            outScanCount   = 0;
        }
    }

    // Safe Script-Thread scan of CPedPool for nearby dead peds carrying firearms (dropped weapon prompts — weapons ONLY, never cash!)
    struct DroppedWeaponCandidate {
        const void* pedPtr;
        Vec3        pos;
        uint32_t    weaponId;
    };

    void ScanDeadPedWeaponsSEH(uint32_t playerPedHandle, const Vec3& playerPos,
                               DroppedWeaponCandidate* outArr, int maxOut, int& outCount) const {
        outCount = 0;
        if (!ppPedPool || !fnPedPoolGetAt || !isCharDead || !getCurrentCharWeapon || playerPedHandle == 0 || !outArr || maxOut <= 0) return;
        __try {
            void* poolRaw = *ppPedPool;
            if (!poolRaw) return;
            void* playerPtr = fnPedPoolGetAt(poolRaw, playerPedHandle);
            const uint8_t* pool     = reinterpret_cast<const uint8_t*>(poolRaw);
            const uint8_t* objects  = *reinterpret_cast<const uint8_t* const*>(pool + 0x00);
            const uint8_t* flags    = *reinterpret_cast<const uint8_t* const*>(pool + 0x04);
            int32_t        maxCount = *reinterpret_cast<const int32_t*>(pool + 0x08);
            int32_t        elemSize = *reinterpret_cast<const int32_t*>(pool + 0x0C);
            if (!objects || !flags || maxCount <= 0 || maxCount > 256 || elemSize < 0x100 || elemSize > 0x4000) return;

            for (int32_t i = 0; i < maxCount && outCount < maxOut; ++i) {
                uint8_t fl = flags[i];
                if (fl & 0x80) continue;
                const uint8_t* ped = objects + static_cast<size_t>(i) * static_cast<size_t>(elemSize);
                if (ped == playerPtr) continue;
                const uint8_t* mat = *reinterpret_cast<const uint8_t* const*>(ped + 0x20);
                if (!mat) continue;
                float px = *reinterpret_cast<const float*>(mat + 0x30);
                float py = *reinterpret_cast<const float*>(mat + 0x34);
                float pz = *reinterpret_cast<const float*>(mat + 0x38);
                if (!std::isfinite(px) || !std::isfinite(py) || !std::isfinite(pz)) continue;
                float dx = px - playerPos.x, dy = py - playerPos.y, dz = pz - playerPos.z;
                float d2 = dx * dx + dy * dy;
                if (d2 > 14.0f * 14.0f || std::fabs(dz) > 4.0f) continue;

                uint32_t handle = (static_cast<uint32_t>(i) << 8) | static_cast<uint32_t>(fl);
                if (Invoke<uint32_t>(isCharDead, handle) == 0) continue; // Only dead peds with dropped weapons!

                uint32_t wid = 0;
                InvokeVoid(getCurrentCharWeapon, handle, &wid);
                // Weapons ONLY (real firearms + melee weapons, never unarmed=0 or thrown=46)
                if (wid == 0 || wid == 46 || wid > 40) continue;
                outArr[outCount++] = { ped, { px, py, pz }, wid };
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            outCount = 0;
        }
    }

    // Read CPlayerInfo::m_nPlayerState (+0x4E8 on GTA IV 1.2.0.43, verified via IS_PLAYER_DEAD / IS_PLAYER_PLAYING):
    // 2 = PLAYING, 3 = HASDIED (WASTED), 4 = HASBEENARRESTED (BUSTED)
    int32_t GetPlayerStateSEH() const {
        if (!pPlayerInFocus || !pPlayersArray) return -1;
        __try {
            int32_t idx = *pPlayerInFocus;
            if (idx < 0 || idx >= 32) return -1;
            const uint8_t* pInfo = reinterpret_cast<const uint8_t*>(pPlayersArray[idx]);
            if (!pInfo) return -1;
            return *reinterpret_cast<const int32_t*>(pInfo + 0x4E8);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return -1;
        }
    }

    bool IsPlayerSafe() const {
        if (!pPlayerInFocus || !pPlayersArray) return false;
        int32_t idx = *pPlayerInFocus;
        if (idx < 0 || idx >= 32) return false;
        return pPlayersArray[idx] != nullptr;
    }

    template <typename R, typename... Args>
    R Invoke(NativeHandler fn, Args... args) const {
        if (!fn) return R{};
        NativeContext ctx;
        int dummy[] = { 0, ((void)ctx.Push(args), 0)... };
        (void)dummy;
        fn(&ctx);
        ctx.FixVectors();
        return ctx.Result<R>();
    }

    template <typename... Args>
    void InvokeVoid(NativeHandler fn, Args... args) const {
        if (!fn) return;
        NativeContext ctx;
        int dummy[] = { 0, ((void)ctx.Push(args), 0)... };
        (void)dummy;
        fn(&ctx);
        ctx.FixVectors();
    }
};

} // namespace GTA4
