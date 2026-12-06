#include "Supervisor.hpp"
#include "SupervisorNetworkService.hpp"
#include "RngRuntimeLeaves.hpp"
#include "AnmManager.hpp"
#include "Controller.hpp"
#include "SupervisorNetworkState.hpp"
#include "SupervisorNetworkPackets.hpp"
#include "SupervisorFrameQueueStorageView.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <stddef.h>
#include "FileSystem.hpp"
#include "ZunMemory.hpp"
#include <stdlib.h>
#include <string.h>
#include "GameErrorContext.hpp"
#include <dplay8.h>
#include <wchar.h>
#include <dxerr8.h>
#include "SupervisorNetworkMessageView.hpp"
#include <new>
#include <stdio.h>
#include "ReplayInputState.hpp"

// --- Merged from src/SupervisorNetwork.cpp ---

namespace
{
// Keep the physical sender's original global symbol identity intact.
struct NetworkHandshakePacket : SupervisorNetworkHandshakeWire {};

// Preserve the original named packet symbol, while sharing its actual
// 12-byte wire payload with the native receive-message state allocation.
struct NetworkFramePacket : SupervisorNetworkState::LastReceivedFramePacketView {};

typedef char NetworkHandshakePacketSizeIs0C[
    (sizeof(NetworkHandshakePacket) == 0x0C) ? 1 : -1];
typedef char NetworkFramePacketSizeIs0C[
    (sizeof(NetworkFramePacket) == 0x0C) ? 1 : -1];
typedef char NetworkFramePacketInputAt08[
    (offsetof(NetworkFramePacket, words.input) == 0x08) ? 1 : -1];
typedef char NetworkFramePacketChecksumAt0A[
    (offsetof(NetworkFramePacket, words.checksum) == 0x0A) ? 1 : -1];
typedef char NetworkFramePacketPackedInputAt08[
    (offsetof(NetworkFramePacket, packedInput) == 0x08) ? 1 : -1];

}

extern RngRuntimeView g_ReplayRng;
NetworkFramePacket g_NetworkFramePacket;
NetworkHandshakePacket g_NetworkHandshakePacket;
SupervisorNetworkState *g_SupervisorNetworkState;
extern const char g_NetworkDisconnectedMessage[] = "\x97\x64\x89\xF6\x82\xA9\x82\xE7\x82\xCC\x92\xCA\x90\x4D\x82\xAA\x93\x72\x90\xE2\x82\xA6\x82\xC4\x82\xA2\x82\xDC\x82\xB7"; // 妖怪からの通信が途絶えています
extern const char g_NetworkWaitingMessage[] = "\x97\x64\x89\xF6\x82\xCC\x90\xDA\x91\xB1\x82\xF0\x91\xD2\x82\xC1\x82\xC4\x82\xA2\x82\xDC\x82\xB7"; // 妖怪の接続を待っています
extern const char g_NetworkSearchingMessage[] = "\x90\xDA\x91\xB1\x89\xC2\x94\x5C\x82\xC8\x97\x64\x89\xF6\x82\xF0\x92\x54\x82\xB5\x82\xC4\x82\xA2\x82\xDC\x82\xB7"; // 接続可能な妖怪を探しています

extern unsigned short __fastcall ApplyNetworkInput(int side, unsigned short input);
extern int __fastcall SupervisorSubthreadIsRunning(Supervisor *supervisor);

// Values are taken from the original network service's state and packet
// transitions. The original identifier spelling is not established.
enum NetworkSessionPhase
{
    NETWORK_SESSION_IDLE = 0,
    NETWORK_SESSION_SEARCHING = 1,
    NETWORK_SESSION_HOST_WAIT = 2,
    NETWORK_SESSION_PEER_READY = 3
};

enum NetworkFramePhase
{
    NETWORK_FRAME_PREPARING = 0,
    NETWORK_FRAME_AWAITING_PACKET = 1,
    NETWORK_FRAME_PREDICTING = 2
};

enum NetworkWireMessageKind
{
    NETWORK_MESSAGE_INPUT_FRAME = 0,
    NETWORK_MESSAGE_HANDSHAKE = 2
};

// timeGetTime is measured in milliseconds; these bounds come from the
// original host/join state machine rather than from a new retry policy.
// The prefill begins at the signed frame index -9998 and uses the matching
// positive offset to count through the native frame queue history.
enum NetworkServiceLimits
{
    NETWORK_HOST_POLL_MS = 100,
    NETWORK_PEER_JITTER_MS = 4000,
    NETWORK_JOIN_RETRY_MS = 4000,
    NETWORK_PEER_RETRY_MS = 6000,
    NETWORK_FRAME_WAIT_MS = 20000,
    NETWORK_DISCONNECT_TIMEOUT_MS = 60000,
    NETWORK_FRAMES_PER_SECOND = 60,
    NETWORK_PREFILL_START_FRAME = -9998,
    NETWORK_PREFILL_FRAME_OFFSET = 9998
};

int Supervisor::UpdateNetworkService()
{
    int frameResult = NETWORK_SERVICE_FRAME_READY;
    int stateReturnValue;

    this->EnterCriticalSectionWrapper(4);

    SupervisorNetworkState *frameNetwork = g_SupervisorNetworkState;
    {
        DWORD (WINAPI *getTime)() = timeGetTime;

    // The initial state/join decisions use the same network object, before
    // the connection callbacks independently reload their live receiver.
    if (frameNetwork->connectionState == NETWORK_SESSION_IDLE)
    {
        if (frameNetwork->joinMode != 0)
        {
            frameNetwork->localSide = 1;
            g_SupervisorNetworkState->CreateDeviceAddress();
            g_SupervisorNetworkState->CreateHostAddress();
            g_SupervisorNetworkState->ConnectSession();
            this->networkConnectStartTime = getTime();
            g_SupervisorNetworkState->connectionState = NETWORK_SESSION_SEARCHING;
            this->networkBusy = 1;
            g_AnmManager->DrawTextCentered(
                this->networkMessageVm, 0xFFFFFF, 0,
                g_NetworkSearchingMessage);
            frameNetwork = g_SupervisorNetworkState;
        }
        else
        {
            goto HOST_SESSION;
        }
    }

    if (frameNetwork->connectionState == NETWORK_SESSION_SEARCHING)
    {
        DWORD now = getTime();
        this->networkBusy = 1;
        if (now < this->networkConnectStartTime)
            this->networkConnectStartTime = now;

        if (now - this->networkConnectStartTime <
                g_ReplayRng.GetRandomU32InRange(NETWORK_PEER_JITTER_MS) + NETWORK_JOIN_RETRY_MS ||
            g_SupervisorNetworkState->joinMode == 1)
            goto NETWORK_WAIT;
        g_SupervisorNetworkState->ResetSession();
        goto HOST_SESSION;
    }
    goto HOST_WAIT_STATE_CHECK;

HOST_SESSION:
    Sleep(NETWORK_HOST_POLL_MS);
    g_SupervisorNetworkState->localSide = 0;
    g_SupervisorNetworkState->CreateDeviceAddress();
    g_SupervisorNetworkState->HostSession();
    g_AnmManager->DrawTextCentered(
        this->networkMessageVm, 0xFFFFFF, 0,
        g_NetworkWaitingMessage);
    g_SupervisorNetworkState->connectionState = NETWORK_SESSION_HOST_WAIT;
    this->networkTiming.connectionTime = getTime();
    frameNetwork = g_SupervisorNetworkState;

HOST_WAIT_STATE_CHECK:
        if (frameNetwork->connectionState == NETWORK_SESSION_HOST_WAIT || frameNetwork->connectionState == NETWORK_SESSION_PEER_READY)
    {
        if (frameNetwork->GetRemotePeerId() == 0)
        {
            if (this->networkTiming.frameCounter != 0)
            {
                stateReturnValue = NETWORK_SERVICE_RESET;
                goto RETURN_STATE;
            }

            this->networkBusy = 1;
            DWORD now = getTime();
            if (now < this->networkTiming.connectionTime)
                this->networkTiming.connectionTime = now;

            if (now - this->networkTiming.connectionTime >
                g_ReplayRng.GetRandomU32InRange(NETWORK_PEER_JITTER_MS) + NETWORK_PEER_RETRY_MS)
            {
                g_SupervisorNetworkState->ResetSession();
                g_SupervisorNetworkState->connectionState = NETWORK_SESSION_IDLE;
                this->networkTiming.connectionTime = getTime();
            }
            goto NETWORK_WAIT;
        }

        this->networkBusy = 0;
        this->networkTiming.connectionTime = getTime();
        frameNetwork = g_SupervisorNetworkState;
                }
        }

    // The native prediction edge is the nonzero, non-sync frame case.
    // Keep that frame in its own branch-local value; the preparing branch has
    // a separate signed prefill induction variable and never needs this value.
    if (this->networkTiming.frameMode == NETWORK_FRAME_PREPARING ||
        this->networkTiming.frameMode == NETWORK_FRAME_PREDICTING)
    {
        const unsigned int frame = static_cast<unsigned int>(
            this->networkTiming.frameCounter);
        if (frame != 0 &&
            frame % (NETWORK_FRAMES_PER_SECOND / frameNetwork->syncRate) != 0)
        {
            const short firstSeed = static_cast<short>(g_ReplayRng.GetSeed());
            this->InsertPredictedFrame(
                frameNetwork->localSide, static_cast<int>(frame), firstSeed);
            const short predictedSeed = static_cast<short>(g_ReplayRng.GetSeed());
            SupervisorNetworkState *predictionNetwork = g_SupervisorNetworkState;
            const int opponentSide = 1 - predictionNetwork->localSide;
            this->InsertPredictedFrame(
                opponentSide, this->networkTiming.frameCounter, predictedSeed);
            ++this->networkTiming.frameCounter;
        }
        else
        {
            if (this->networkTiming.frameMode == NETWORK_FRAME_PREPARING)
            {
                if (frameNetwork->initialFramesQueued == 0)
                {
                    if (frameNetwork->localSide == 0 &&
                        NETWORK_FRAMES_PER_SECOND / frameNetwork->syncRate - 1 > 0)
                    {
                        int queuedFrame = NETWORK_PREFILL_START_FRAME;
                        do
                        {
                            g_Supervisor.InsertReceivedFrame(
                                0, queuedFrame, 0,
                                static_cast<short>(g_ReplayRng.GetSeed()));
                            g_Supervisor.InsertReceivedFrame(
                                1, queuedFrame++, 0,
                                static_cast<short>(g_ReplayRng.GetSeed()));
                        } while (static_cast<int>(
                                     static_cast<unsigned int>(queuedFrame) +
                                     NETWORK_PREFILL_FRAME_OFFSET) <
                                 NETWORK_FRAMES_PER_SECOND / frameNetwork->syncRate - 1);
                    }

                    frameNetwork->packetReady = 0;
                    // Retain the selected packet sender across the seed call.
                    SupervisorNetworkState *handshakeNetwork = g_SupervisorNetworkState;
                    g_NetworkHandshakePacket.type = NETWORK_MESSAGE_HANDSHAKE;
                    g_NetworkHandshakePacket.side =
                        static_cast<unsigned char>(handshakeNetwork->localSide);
                    g_NetworkHandshakePacket.syncRate = handshakeNetwork->syncRate;
                    g_NetworkHandshakePacket.syncValue = handshakeNetwork->syncValue;
                    g_NetworkHandshakePacket.seed = g_ReplayRng.GetSeed();
                    handshakeNetwork->SendPacket(
                        &g_NetworkHandshakePacket,
                        sizeof(g_NetworkHandshakePacket));

                    if (g_SupervisorNetworkState->syncValue != 0)
                    {
                        unsigned short handshakeSeeds[2];
                        unsigned int handshakePrediction;
                        this->PopFrame(0, &handshakeSeeds[0], &handshakePrediction);
                        this->PopFrame(1, &handshakeSeeds[1], &handshakePrediction);
                    }
                    g_SupervisorNetworkState->initialFramesQueued = 1;
                    frameNetwork = g_SupervisorNetworkState;
                }

                if (frameNetwork->packetReady == 0)
                {
                    frameResult = NETWORK_SERVICE_RETRY_FRAME;
                    goto RETURN_FRAME_RESULT;
                }

                g_NetworkFramePacket.words.input =
                    static_cast<unsigned short>(Controller::GetInput(
                        frameNetwork->localSide));
                ++this->networkTiming.frameCounter;
                this->networkTiming.frameStartTime = timeGetTime();
            }

            this->networkTiming.lastFrameTime = timeGetTime();
            g_SupervisorNetworkState->packetReady = 0;
            SupervisorNetworkState *packetNetwork = g_SupervisorNetworkState;
            g_NetworkFramePacket.type = NETWORK_MESSAGE_INPUT_FRAME;
            signed char packetSide = static_cast<signed char>(packetNetwork->localSide);
            g_NetworkFramePacket.side = packetSide;
            g_NetworkFramePacket.frame =
                NETWORK_FRAMES_PER_SECOND / packetNetwork->syncRate - 1 +
                this->networkTiming.frameCounter;
            g_NetworkFramePacket.seed = g_ReplayRng.GetSeed();

            unsigned int checksum =
                static_cast<unsigned int>(packetSide) +
                g_NetworkFramePacket.frame +
                g_NetworkFramePacket.seed +
                g_NetworkFramePacket.words.input;
            g_NetworkFramePacket.words.checksum =
                static_cast<unsigned short>(checksum);

            packetNetwork->SendPacket(
                &g_NetworkFramePacket, sizeof(g_NetworkFramePacket));
            this->networkTiming.frameMode = NETWORK_FRAME_AWAITING_PACKET;
            this->InsertReceivedFrame(
                g_SupervisorNetworkState->localSide,
                g_NetworkFramePacket.frame,
                g_NetworkFramePacket.words.input,
                static_cast<short>(g_NetworkFramePacket.seed));
        }
        frameNetwork = g_SupervisorNetworkState;
    }

    // Publishing and prediction can replace the receiver. The bypass path
    // carries the receiver already selected by the session phase.
    if (!this->AreFrameQueuesSynchronized(1 - frameNetwork->localSide))
    {
        DWORD now = timeGetTime();
        this->networkTiming.waitTime = now;
        if (now < this->networkTiming.frameStartTime)
            this->networkTiming.frameStartTime = now;

        if (now - this->networkTiming.frameStartTime <= NETWORK_FRAME_WAIT_MS)
        {
            frameResult = NETWORK_SERVICE_RETRY_FRAME;
            goto RETURN_FRAME_RESULT;
        }

        if (now - this->networkTiming.frameStartTime > NETWORK_DISCONNECT_TIMEOUT_MS)
        {
            stateReturnValue = NETWORK_SERVICE_RESET;
            goto RETURN_STATE;
        }

        this->networkBusy = 1;
        g_AnmManager->DrawTextCentered(
            this->networkMessageVm, 0xFFFFFF, 0,
            g_NetworkDisconnectedMessage);

    NETWORK_WAIT:
        stateReturnValue = NETWORK_SERVICE_WAIT;

    RETURN_STATE:
        this->LeaveCriticalSectionWrapper(4);
        if ((Controller::GetInput(2) & 2) != 0)
            return NETWORK_SERVICE_RESET;
        if ((this->flagsLowByte & 0x80) == 0 || SupervisorSubthreadIsRunning(this))
            return stateReturnValue;
        return NETWORK_SERVICE_STOP;
    }

    {
        unsigned short inputs[2];
        unsigned short frameSeeds[2];
        unsigned int framePrediction;
        this->networkTiming.confirmedFrame = this->networkTiming.frameCounter;
        this->networkTiming.frameMode = NETWORK_FRAME_PREPARING;
        inputs[0] = this->PopFrame(0, &frameSeeds[0], &framePrediction);
        inputs[1] = this->PopFrame(1, &frameSeeds[1], &framePrediction);
        // Publish each 16-bit input, then publish their combined mask.
        const unsigned short firstInput = inputs[0];
        ApplyNetworkInput(0, firstInput);
        const unsigned short secondInput = inputs[1];
        ApplyNetworkInput(1, secondInput);
        ApplyNetworkInput(2, firstInput | secondInput);
    RETURN_FRAME_RESULT:
        this->LeaveCriticalSectionWrapper(4);
        return frameResult;
    }
}

// --- Merged from src/SupervisorNetworkConfig.cpp ---

static inline bool SkipNetworkValueWhitespace(const char *&cursor, int *remaining, char *out)
{
    while (*cursor == ' ' || *cursor == '\t')
    {
        if (*remaining <= 0)
            return false;

        if (*cursor == '\n')
        {
            *out = 0;
            return false;
        }

        ++cursor;
        --*remaining;
    }
    return true;
}

// IP.txt is the actual file-backed character stream. Advance its
// original cursor directly without inventing a second byte array
// or introducing an additional input-length guard.
static const char *ParseNetworkConfigValue(
    const char *cursor, int *remaining, const char *key, char *out)
{
    memset(out, 0, 0x100);

    if (strncmp(cursor, key, strlen(key)) == 0)
    {
        cursor += strlen(key);
        while (*cursor == ' ' || *cursor == '\t')
        {
            if (*remaining <= 0 || *cursor == '\n')
                return cursor;

            ++cursor;
            --*remaining;
        }

        if (*remaining > 0 && *cursor == '=')
        {
            ++cursor;
            --*remaining;

            if (SkipNetworkValueWhitespace(cursor, remaining, out))
            {
                if (*remaining > 0 && *cursor != ';')
                {
                    int outIndex = 0;
                    while (*cursor != ' ' && *cursor != '\t' &&
                           *cursor != '\n' && *cursor != '\r' &&
                           *cursor != ';' && *remaining > 0 &&
                           outIndex < 255)
                    {
                        out[outIndex] = *cursor;
                        ++cursor;
                        --*remaining;
                        ++outIndex;
                    }
                }
            }
        }

        return cursor;
    }

    return 0;
}

void __fastcall PrepareTitleMode4Network(void *optionState)
{
    SupervisorNetworkState *state =
        static_cast<SupervisorNetworkState *>(optionState);
    char value[256];
    int fileSize;
    unsigned char *allocation;
    const char *cursor;
    const char *next;

    state->active = 0;
    if (!FileSystem::CheckIfFileAlreadyExists("IP.txt"))
        return;

    allocation = FileSystem::OpenFile("IP.txt", &fileSize, 1);
    memset(state->hostname, 0, sizeof(state->hostname));
    state->syncValue = 0;
    state->syncRate = 30;
    cursor = reinterpret_cast<const char *>(allocation);

    while (fileSize > 0)
    {
        char c = *cursor;
        if (c == ' ' || c == '\n' || c == '\t' || c == '\r')
            goto SKIP_CHARACTER;

        if (c == ';')
        {
        SKIP_COMMENT:
            if (fileSize <= 0)
                goto CLEANUP;

            ++cursor;
            --fileSize;
            if (*cursor != '\n')
                goto SKIP_COMMENT;
            continue;
        }

        next = ParseNetworkConfigValue(cursor, &fileSize, "IPAddress", value);
        if (next != 0)
        {
            cursor = next;
            strcpy(state->hostname, value);
        }
        else
        {
            next = ParseNetworkConfigValue(cursor, &fileSize, "Port", value);
            if (next != 0)
            {
                cursor = next;
                state->port = atol(value);
            }
            else
            {
                next = ParseNetworkConfigValue(cursor, &fileSize, "Sync", value);
                if (next != 0)
                {
                    cursor = next;
                    if (strcmp(value, "LAN") == 0)
                    {
                        state->syncValue = 1;
                        state->syncRate = 60;
                    }
                    else if (strcmp(value, "High") == 0)
                    {
                        state->syncValue = 0;
                        state->syncRate = 60;
                    }
                    else if (strcmp(value, "Low") == 0)
                    {
                        state->syncValue = 0;
                        state->syncRate = 30;
                    }
                    else if (strcmp(value, "Bad") == 0)
                    {
                        state->syncValue = 0;
                        state->syncRate = 20;
                    }
                }
                else
                {
                    next = ParseNetworkConfigValue(
                        cursor, &fileSize, "Side", value);
                    if (next == 0)
                        goto SKIP_CHARACTER;

                    cursor = next;
                    if (strcmp(value, "Auto") == 0)
                        state->joinMode = 2;
                    else if (strcmp(value, "1P") == 0)
                        state->joinMode = 0;
                    else if (strcmp(value, "2P") == 0)
                        state->joinMode = 1;
                }
            }
        }
        continue;

    SKIP_CHARACTER:
        ++cursor;
        --fileSize;
    }

CLEANUP:
    g_ZunMemory.Free(allocation);
}

// --- Merged from src/SupervisorNetworkCreateDevice.cpp ---

extern GameErrorContext g_GameErrorContext;
extern const char g_DirectPlayDeviceAddressCreateError[] = "Device Address\x8D\xEC\x90\xAC\x8E\xB8\x94\x73\r\n"; // Device Address作成失敗\r\n
extern const char g_DirectPlayDeviceAddressSetProviderError[] = "\x83\x54\x81\x5B\x83\x72\x83\x58\x83\x76\x83\x8D\x83\x6F\x83\x43\x83\x5F\x90\xDD\x92\xE8\x8E\xB8\x94\x73:\t0x%X\r\n"; // サービスプロバイダ設定失敗:\t0x%X\r\n
extern const char g_DirectPlayDeviceAddressSetPortError[] = "\x83\x7C\x81\x5B\x83\x67\x90\xDD\x92\xE8\x8E\xB8\x94\x73:\t0x%X\r\n"; // ポート設定失敗:\t0x%X\r\n

int SupervisorNetworkState::CreateDeviceAddress()
{
    this->peerIds[0] = 0;
    this->peerIds[1] = 0;

    HRESULT result = CoCreateInstance(
        CLSID_DirectPlay8Address,
        NULL,
        CLSCTX_INPROC_SERVER,
        IID_IDirectPlay8Address,
        reinterpret_cast<void **>(&this->deviceAddress));
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(g_DirectPlayDeviceAddressCreateError);
        return result;
    }

    result =
        this->deviceAddress->
            SetSP(&CLSID_DP8SP_TCPIP);
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(
            g_DirectPlayDeviceAddressSetProviderError,
            result);
        return result;
    }

    result =
        this->deviceAddress->
            AddComponent(
        DPNA_KEY_PORT,
        &this->port,
        sizeof(this->port),
        DPNA_DATATYPE_DWORD);
    if (FAILED(result))
        g_GameErrorContext.Fatal(
            g_DirectPlayDeviceAddressSetPortError,
            result);
    return result;
}

// --- Merged from src/SupervisorNetworkCreateHost.cpp ---

extern GameErrorContext g_GameErrorContext;
extern const char g_DirectPlayHostAddressCreateError[] = "Host Address\x8D\xEC\x90\xAC\x8E\xB8\x94\x73\r\n"; // Host Address作成失敗\r\n
extern const char g_DirectPlayHostAddressSetProviderError[] = "\x83\x54\x81\x5B\x83\x72\x83\x58\x83\x76\x83\x8D\x83\x6F\x83\x43\x83\x5F\x90\xDD\x92\xE8\x8E\xB8\x94\x73:\t0x%X\r\n"; // サービスプロバイダ設定失敗:\t0x%X\r\n
extern const char g_DirectPlayHostAddressSetHostnameError[] = "\x83\x7A\x83\x58\x83\x67\x83\x41\x83\x68\x83\x8C\x83\x58IP\x90\xDD\x92\xE8\x8E\xB8\x94\x73\r\n"; // ホストアドレスIP設定失敗\r\n
extern const char g_DirectPlayHostAddressSetPortError[] = "\x83\x7A\x83\x58\x83\x67\x83\x41\x83\x68\x83\x8C\x83\x58\x83\x7C\x81\x5B\x83\x67\x90\xDD\x92\xE8\x8E\xB8\x94\x73\r\n"; // ホストアドレスポート設定失敗\r\n

int SupervisorNetworkState::CreateHostAddress()
{
    wchar_t hostname[256];
    mbstowcs(hostname, this->hostname, 256);

    HRESULT result = CoCreateInstance(
        CLSID_DirectPlay8Address,
        NULL,
        CLSCTX_INPROC_SERVER,
        IID_IDirectPlay8Address,
        reinterpret_cast<void **>(&this->hostAddress));
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(g_DirectPlayHostAddressCreateError);
        return result;
    }

    result =
        this->hostAddress->
            SetSP(&CLSID_DP8SP_TCPIP);
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(
            g_DirectPlayHostAddressSetProviderError,
            result);
        return result;
    }

    result =
        this->hostAddress->
            AddComponent(
                DPNA_KEY_HOSTNAME,
                hostname,
                (wcslen(hostname) + 1) * sizeof(wchar_t),
                DPNA_DATATYPE_STRING);
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(g_DirectPlayHostAddressSetHostnameError);
        return result;
    }

    result =
        this->hostAddress->
            AddComponent(
                DPNA_KEY_PORT,
                &this->port,
                sizeof(this->port),
                DPNA_DATATYPE_DWORD);
    if (FAILED(result))
        g_GameErrorContext.Fatal(g_DirectPlayHostAddressSetPortError);
    return result;
}

// --- Merged from src/SupervisorNetworkError.cpp ---

extern GameErrorContext g_GameErrorContext;

void __fastcall ReportDirectPlayError(HRESULT error)
{
    char buffer[2048];
    LPSTR systemMessage;

    FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
            FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        error,
        0x400,
        reinterpret_cast<LPSTR>(&systemMessage),
        0,
        NULL);

    if (systemMessage != NULL)
    {
        g_GameErrorContext.Fatal(systemMessage);
        LocalFree(systemMessage);
        return;
    }

    strcpy(buffer, DXGetErrorString8A(error));
    strcat(buffer, "\r\n");
    g_GameErrorContext.Fatal(buffer);
}

// --- Merged from src/SupervisorNetworkInitializePeer.cpp ---

extern GameErrorContext g_GameErrorContext;
extern const char g_DirectPlayPeerCreateError[] = "IDirectPlay8Peer \x8D\xEC\x90\xAC\x8E\xB8\x94\x73:  0x%X\r\n"; // IDirectPlay8Peer 作成失敗:  0x%X\r\n
extern const char g_DirectPlayPeerInitializeError[];
extern const char g_DirectPlayTcpIpUnavailableError[];
extern const char g_DirectPlayInitializedMessage[] = "DirectPlay \x82\xAA\x90\xB3\x8F\xED\x82\xC9\x8F\x89\x8A\xFA\x89\xBB\x82\xB3\x82\xEA\x82\xBD\x82\xE6\x82\xA4\x82\xC9\x8C\xA9\x82\xA6\x82\xBD\r\n"; // DirectPlay が正常に初期化されたように見えた\r\n

int __stdcall SupervisorNetworkMessageThunk(
    void *userContext,
    unsigned long messageId,
    void *message);
void __fastcall ReportDirectPlayError(HRESULT error);

int SupervisorNetworkState::InitializePeer()
{
    HRESULT result = CoCreateInstance(
        CLSID_DirectPlay8Peer,
        NULL,
        CLSCTX_INPROC_SERVER,
        IID_IDirectPlay8Peer,
        reinterpret_cast<void **>(&this->peer));
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(g_DirectPlayPeerCreateError, result);
        ReportDirectPlayError(result);
        return result;
    }

    result = this->peer->Initialize(
        NULL,
        reinterpret_cast<PFNDPNMESSAGEHANDLER>(
            SupervisorNetworkMessageThunk),
        0);
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(g_DirectPlayPeerInitializeError, result);
        ReportDirectPlayError(result);
        return result;
    }

    if (!this->IsServiceProviderAvailable(&CLSID_DP8SP_TCPIP))
    {
        result = E_FAIL;
        g_GameErrorContext.Fatal(g_DirectPlayTcpIpUnavailableError);
    }
    else
    {
        g_GameErrorContext.Log(g_DirectPlayInitializedMessage);
    }

    return result;
}

// --- Merged from src/SupervisorNetworkMessageHandler.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Cirno-Labs/th09 src/network.cpp Network::HandleMessage,
// commit d7653152becabb8c86f2f43d49015ecc11bd0652.
// Original MIT portions retain their grant in LICENSE; see THIRD_PARTY_NOTICES.md.


// The received frame is a field of the native NetworkState, not a second
// anonymous 0xD4-byte network owner. Packet signedness and size are preserved.
typedef SupervisorNetworkState::LastReceivedFramePacketView NetworkFramePacketView;
typedef char NetworkFramePacketViewSizeIs0C[
    (sizeof(NetworkFramePacketView) == 0x0C) ? 1 : -1];

// The receiver reads exactly the same twelve-byte packet as the sender.
typedef SupervisorNetworkHandshakeWire NetworkHandshakePacketView;
typedef char NetworkHandshakePacketViewSizeIs0C[
    (sizeof(NetworkHandshakePacketView) == 0x0C) ? 1 : -1];

extern RngRuntimeView g_ReplayRng;

// DirectPlay local/remote endpoints are the real two peer-ID words.
// Retain the original signed-to-unsigned selection expression.

int SupervisorNetworkMessageView::HandleMessage(void *userContext, unsigned long messageId, void *message)
{
    NetworkFramePacketView *packet;
    DPN_PLAYER_INFO *info;
    DWORD size;
    HRESULT hr;
    int i;

    switch (messageId)
    {
    case DPN_MSGID_RECEIVE:
        g_Supervisor.EnterCriticalSectionWrapper(4);
        packet = (NetworkFramePacketView *)(static_cast<DPNMSG_RECEIVE *>(message))->pReceiveData;
        if (packet->type == 0)
        {
            if (packet->side != g_SupervisorNetworkState->localSide)
            {
                this->lastReceivedC8 = *packet;
                g_Supervisor.InsertReceivedFrame(packet->side, packet->frame, packet->input, packet->seed);
            }
        }
        else if (packet->type == 1)
        {
            if (g_Supervisor.networkTiming.frameCounter == packet->frame && packet->frame == packet->seed)
            {
                this->packetReady = 1;
            }
        }
        else if (packet->type == 2)
        {
            if (packet->side == this->localSide)
            {
                this->localSide = static_cast<int>(
                    1u - static_cast<unsigned int>(packet->side));
            }
            if (this->localSide == 1)
            {
                g_ReplayRng.SetSeed(packet->seed);
                this->syncRate = packet->frame;
                this->syncValue = packet->packedInput;
                if (60 / this->syncRate > 1)
                {
                    for (i = 0; i < 60 / this->syncRate - 1; i++)
                    {
                        g_Supervisor.InsertReceivedFrame(0, static_cast<int>(static_cast<unsigned int>(i) - 9998u), 0, g_ReplayRng.GetSeed());
                        g_Supervisor.InsertReceivedFrame(1, static_cast<int>(static_cast<unsigned int>(i) - 9998u), 0, g_ReplayRng.GetSeed());
                    }
                }
            }
        }
        g_Supervisor.networkTiming.frameStartTime = g_Supervisor.networkTiming.waitTime;
        g_Supervisor.LeaveCriticalSectionWrapper(4);
        break;
    case DPN_MSGID_CREATE_PLAYER:
        g_Supervisor.EnterCriticalSectionWrapper(4);
        size = 0;
        peer->GetPeerInfo((static_cast<DPNMSG_CREATE_PLAYER *>(message))->dpnidPlayer, NULL, &size, 0);
        info = static_cast<DPN_PLAYER_INFO *>(::operator new(size));
        memset(info, 0, size);
        info->dwSize = sizeof(DPN_PLAYER_INFO);
        hr = peer->GetPeerInfo((static_cast<DPNMSG_CREATE_PLAYER *>(message))->dpnidPlayer, info, &size, 0);
        if (hr != DPN_OK)
        {
            delete info;
            g_Supervisor.LeaveCriticalSectionWrapper(4);
            return hr;
        }
        if (info->dwPlayerFlags & DPNPLAYER_LOCAL)
        {
            this->peerIds[static_cast<unsigned int>(this->localSide)] = (static_cast<DPNMSG_CREATE_PLAYER *>(message))->dpnidPlayer;
        }
        else
        {
            this->peerIds[static_cast<unsigned int>(
                static_cast<int>(1u - static_cast<unsigned int>(this->localSide)))] = (static_cast<DPNMSG_CREATE_PLAYER *>(message))->dpnidPlayer;
        }
        delete info;
        g_Supervisor.LeaveCriticalSectionWrapper(4);
        break;
    case DPN_MSGID_DESTROY_PLAYER:
        g_Supervisor.EnterCriticalSectionWrapper(4);
        if (this->peerIds[0] == (static_cast<DPNMSG_DESTROY_PLAYER *>(message))->dpnidPlayer)
        {
            this->peerIds[0] = 0;
        }
        if (this->peerIds[1] == (static_cast<DPNMSG_DESTROY_PLAYER *>(message))->dpnidPlayer)
        {
            this->peerIds[1] = 0;
        }
        g_Supervisor.LeaveCriticalSectionWrapper(4);
        break;
    case DPN_MSGID_SEND_COMPLETE:
        g_Supervisor.EnterCriticalSectionWrapper(4);
        this->packetReady = 1;
        g_Supervisor.LeaveCriticalSectionWrapper(4);
        break;
    case DPN_MSGID_CONNECT_COMPLETE:
        g_Supervisor.EnterCriticalSectionWrapper(4);
        if ((static_cast<DPNMSG_CONNECT_COMPLETE *>(message))->hResultCode == DPN_OK && this->connectionState == 1)
        {
            this->connectionState = 3;
            this->localSide = 1;
        }
        g_Supervisor.LeaveCriticalSectionWrapper(4);
        break;
    }
    return 0;
}

// --- Merged from src/SupervisorNetworkMessageThunk.cpp ---

int __stdcall SupervisorNetworkMessageThunk(
    void *userContext,
    unsigned long messageId,
    void *message)
{
    return static_cast<SupervisorNetworkMessageView *>(
        g_SupervisorNetworkState)->HandleMessage(
            userContext, messageId, message);
}

// --- Merged from src/SupervisorNetworkQueue.cpp ---

// The two side heads at Supervisor +0x480/+0x4F8 are the frame fields
// of entries[0] and entries[10] within the original twenty 0x0C records.
// No separate 0x78-stride view is needed for this exact short predicate.
typedef char SupervisorNativeSyncQueues[
    (offsetof(Supervisor, frameEntries) == 0x47C &&
     sizeof(((Supervisor *)0)->frameEntries[0]) == 0x0C) ? 1 : -1];

int Supervisor::AreFrameQueuesSynchronized(int side)
{
    Supervisor *view = static_cast<Supervisor *>(this);
    if (view->frameEntries[static_cast<unsigned int>(side) * 10u].frame04 != 0 &&
        view->frameEntries[10].frame04 == view->frameEntries[0].frame04)
        return 1;
    return 0;
}

// --- Merged from src/SupervisorNetworkRelease.cpp ---

void SupervisorNetworkState::ReleaseDirectPlayResources()
{
    IDirectPlay8Peer *networkPeer =
        this->peer;
    if (networkPeer != NULL)
        networkPeer->Close(0);

    if (this->deviceAddress != NULL)
    {
        this->deviceAddress->Release();
        this->deviceAddress = NULL;
    }

    if (this->unknown00C != NULL)
    {
        this->unknown00C->Release();
        this->unknown00C = NULL;
    }

    if (this->hostAddress != NULL)
    {
        this->hostAddress->Release();
        this->hostAddress = NULL;
    }

    if (this->peer != NULL)
    {
        this->peer->Release();
        this->peer = NULL;
    }
}

// --- Merged from src/SupervisorNetworkReset.cpp ---

extern GameErrorContext g_GameErrorContext;

int __stdcall SupervisorNetworkMessageThunk(
    void *userContext,
    unsigned long messageId,
    void *message);
void __fastcall ReportDirectPlayError(HRESULT error);

int SupervisorNetworkState::ResetSession()
{
    this->peer->
        CancelAsyncOperation(NULL, DPNCANCEL_ALL_OPERATIONS);
    this->peer->Close(0);

    if (this->deviceAddress != NULL)
    {
        this->deviceAddress->Release();
        this->deviceAddress = NULL;
    }
    if (this->unknown00C != NULL)
    {
        this->unknown00C->Release();
        this->unknown00C = NULL;
    }
    if (this->hostAddress != NULL)
    {
        this->hostAddress->Release();
        this->hostAddress = NULL;
    }

    Sleep(100);

    HRESULT result =
        this->peer->Initialize(
            NULL,
            reinterpret_cast<PFNDPNMESSAGEHANDLER>(
                SupervisorNetworkMessageThunk),
            0);
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(
            "\x49\x44\x69\x72\x65\x63\x74\x50\x6C\x61\x79\x38\x50\x65\x65\x72"
            "\x20\x8F\x89\x8A\xFA\x89\xBB\x8E\xB8\x94\x73\x3A\x20\x20\x30\x78\x25\x58\x0D\x0A",
            result);
        ReportDirectPlayError(result);
        return 1;
    }

    if (!this->IsServiceProviderAvailable(&CLSID_DP8SP_TCPIP))
    {
        g_GameErrorContext.Fatal(
            "\x43\x4C\x53\x49\x44\x5F\x44\x50\x38\x53\x50\x5F\x54\x43\x50\x49\x50"
            "\x20\x8E\x67\x97\x70\x95\x73\x89\xC2\x0D\x0A");
        return 1;
    }

    this->peerIds[0] = 0;
    this->peerIds[1] = 0;
    return 1;
}

// --- Merged from src/SupervisorNetworkSend.cpp ---

int SupervisorNetworkState::SendPacket(void *packet, int size)
{
    if (!this->active)
        return 0;

    unsigned int *remotePeer = &this->peerIds[1u - static_cast<unsigned int>(this->localSide)];
    if (*remotePeer == 0)
        return 0;

    DPN_BUFFER_DESC buffer;
    buffer.dwBufferSize = size;
    buffer.pBufferData = reinterpret_cast<BYTE *>(packet);
    return this->peer->SendTo(
        *remotePeer,
        &buffer,
        1,
        0,
        NULL,
        reinterpret_cast<DPNHANDLE *>(&this->sendAsyncHandle),
        0x9C);
}

// --- Merged from src/SupervisorNetworkServiceProvider.cpp ---

extern GameErrorContext g_GameErrorContext;

int SupervisorNetworkState::IsServiceProviderAvailable(const void *provider)
{
    HRESULT hr = S_OK;
    DPN_SERVICE_PROVIDER_INFO *providers = NULL;
    DWORD providerCount = 0;
    DWORD bufferSize = 0;

    hr = this->peer->
        EnumServiceProviders(
            &CLSID_DP8SP_TCPIP, NULL, NULL,
            &bufferSize, &providerCount, 0);

    if (hr != DPNERR_BUFFERTOOSMALL)
    {
        printf("Failed Enumerating Service Providers:  0x%x\r\n", hr);
        goto CLEANUP;
    }

    providers = static_cast<DPN_SERVICE_PROVIDER_INFO *>(
        g_ZunMemory.Alloc(bufferSize, "./system\\global.h"));

    if (FAILED(
            hr = this->peer->
                EnumServiceProviders(
                    &CLSID_DP8SP_TCPIP, NULL, providers,
                    &bufferSize, &providerCount, 0)))
    {
        g_GameErrorContext.Fatal(
            "\x83\x54\x81\x5B\x83\x72\x83\x58\x83\x76\x83\x8D\x83\x6F\x83\x43"
            "\x83\x5F\x97\xF1\x8B\x93\x8E\xB8\x94\x73:\t0x%x\r\n",
            hr);
    }
    else if (providerCount == 0)
    {
        hr = E_FAIL;
    }

CLEANUP:
    if (providers != NULL)
        g_ZunMemory.Free(providers);

    return SUCCEEDED(hr);
}

// --- Merged from src/SupervisorNetworkSessions.cpp ---

extern GameErrorContext g_GameErrorContext;
extern const char g_DirectPlayHostSessionError[] = "\x90\x56\x82\xB5\x82\xA2\x83\x5A\x83\x62\x83\x56\x83\x87\x83\x93\x8D\xEC\x90\xAC\x8E\xB8\x94\x73:\t 0x%X\r\n"; // 新しいセッション作成失敗:\t 0x%X\r\n
void __fastcall ReportDirectPlayError(HRESULT error);

namespace
{
const GUID g_Th09NetworkApplicationGuid = {
    0x9FD5EC50,
    0x740A,
    0x4FDB,
    {0x90, 0x9D, 0x2F, 0x24, 0xE1, 0x52, 0x82, 0xEA}
};
}

unsigned int SupervisorNetworkState::HostSession()
{
    wchar_t sessionName[128];
    DPN_APPLICATION_DESC appDesc;
    mbstowcs(sessionName, "TH09YoukaiMatch", 128);
    memset(&appDesc, 0, sizeof(appDesc));
    appDesc.dwSize = sizeof(appDesc);
    appDesc.guidApplication = g_Th09NetworkApplicationGuid;
    appDesc.pwszSessionName = sessionName;

    HRESULT result =
        this->peer->Host(
            &appDesc,
            &this->deviceAddress,
            1,
            NULL,
            NULL,
            NULL,
            1);
    if (FAILED(result))
    {
        g_GameErrorContext.Fatal(g_DirectPlayHostSessionError, result);
        ReportDirectPlayError(result);
    }
    return result;
}

unsigned int SupervisorNetworkState::ConnectSession()
{
    wchar_t sessionName[128];
    DPN_APPLICATION_DESC appDesc;

    mbstowcs(sessionName, "TH09YoukaiMatch", 128);
    memset(&appDesc, 0, sizeof(appDesc));
    appDesc.dwSize = sizeof(appDesc);
    appDesc.guidApplication = g_Th09NetworkApplicationGuid;
    appDesc.pwszSessionName = sessionName;

    HRESULT result =
        this->peer->Connect(
            &appDesc,
            this->hostAddress,
            this->deviceAddress,
            NULL,
            NULL,
            NULL,
            0,
            NULL,
            NULL,
            reinterpret_cast<DPNHANDLE *>(&this->connectAsyncHandle),
            1);
    if (result != DPNERR_PENDING && result != S_OK)
        ReportDirectPlayError(result);
    return result;
}

// --- Merged from src/SupervisorNetworkStateCtor.cpp ---

SupervisorNetworkState::SupervisorNetworkState()
{
    memset(this, 0, sizeof(*this));
    syncRate = 60;
}

// --- Merged from src/SupervisorNetworkStateLeaves.cpp ---

void __fastcall SupervisorNetworkMarkActive(void *state)
{
    reinterpret_cast<SupervisorNetworkState *>(state)->active = 1;
}

void __fastcall SupervisorNetworkMarkInactive(void *state)
{
    reinterpret_cast<SupervisorNetworkState *>(state)->active = 0;
}

// --- Merged from src/SupervisorFrameQueueInsert.cpp ---

// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Cirno-Labs/th09 src/app.cpp, App::AddRecord,
// commit d7653152becabb8c86f2f43d49015ecc11bd0652.
// Original MIT portions retain their grant in LICENSE; see THIRD_PARTY_NOTICES.md.

// Both the incoming record and the 20-entry queue belong to the native
// Supervisor object. Preserve the original unsigned flat side/slot index
// calculation and all repeated field reads, with no new range check.

static __forceinline SupervisorFrameEntryView &NativeReceivedFrame(Supervisor *view, int side)
{
    return view->lastReceivedFrames[side];
}

static __forceinline SupervisorFrameEntryView &NativeQueueFrame(Supervisor *view, int side, int index)
{
    return view->frameEntries[static_cast<unsigned int>(side) * 10u +
                            static_cast<unsigned int>(index)];
}


void Supervisor::InsertReceivedFrame(
    int side, int frame, unsigned short packedInput, short seed)
{
    int i;
    int j;
    Supervisor *view = static_cast<Supervisor *>(this);
    NativeReceivedFrame(view, side).frame04 = frame;
    NativeReceivedFrame(view, side).packedInput00 = (short)packedInput;
    NativeReceivedFrame(view, side).seed02 = seed;
    for (i = 0; i < 10; i++)
    {
        if (NativeQueueFrame(view, side, i).frame04 == 0 ||
            NativeQueueFrame(view, side, i).frame04 > frame)
            break;
    }
    if (NativeQueueFrame(view, side, i).frame04 != 0 && i < 9)
    {
        for (j = 9; j > i; j--)
        {
            NativeQueueFrame(view, side, j).packedInput00 = NativeQueueFrame(view, side, j - 1).packedInput00;
            NativeQueueFrame(view, side, j).seed02 = NativeQueueFrame(view, side, j - 1).seed02;
            NativeQueueFrame(view, side, j).frame04 = NativeQueueFrame(view, side, j - 1).frame04;
            NativeQueueFrame(view, side, j).value08 = NativeQueueFrame(view, side, j - 1).value08;
        }
    }
    NativeQueueFrame(view, side, i).packedInput00 = (short)packedInput;
    NativeQueueFrame(view, side, i).frame04 = frame;
    NativeQueueFrame(view, side, i).seed02 = seed;
    NativeQueueFrame(view, side, i).value08 = 0;
}

// --- Merged from src/SupervisorFrameQueueOps.cpp ---

// PopFrame reads the first word of the actual 0x8E-byte Replay input
// state. The original global array and stride are shared with Player,
// Replay playback and GameManager. This is not another private input type.
typedef char SupervisorNativeFrameInputState[
    (sizeof(ReplayInputState) == 0x8E &&
     offsetof(ReplayInputState, currentInput) == 0x00) ? 1 : -1];

// The Supervisor owns twenty actual 0x0C-byte queue elements and two
// last-received records. No duplicate queue representation or range gate.
static __forceinline SupervisorFrameEntryOpsView &NativeFrameQueueEntry(
    Supervisor *owner, unsigned int index)
{
    return owner->frameEntries[index];
}

static __forceinline SupervisorFrameEntryOpsView &NativeLastReceivedFrame(
    Supervisor *owner, int side)
{
    return owner->lastReceivedFrames[side];
}

static __forceinline ReplayInputState &NativeNetworkReplayInput(int side)
{
    return g_ReplayInputStates[side];
}

// Queue shifts walk the real array one 0x0C-byte record at a time.
// Preserve each independent field copy and its original iteration order.
void Supervisor::InsertPredictedFrame(
    int side, int frame, short seed)
{
    Supervisor *view = static_cast<Supervisor *>(this);

    unsigned char *scanCursor = reinterpret_cast<unsigned char *>(this) +
        static_cast<unsigned int>(side) * 0x78u;
    int index = 0;
    unsigned char *sideBase = scanCursor;
    scanCursor += 0x480u;

    for (; index < 10; ++index, scanCursor += sizeof(SupervisorFrameEntryOpsView))
    {
        int queuedFrame = *reinterpret_cast<int *>(scanCursor);
        if (queuedFrame == 0 || queuedFrame > frame)
            break;
    }

    int flatIndex = static_cast<int>(
        static_cast<unsigned int>(side) * 10u + static_cast<unsigned int>(index));
    int *targetFrame = &NativeFrameQueueEntry(view, static_cast<unsigned int>(flatIndex)).frame04;

    if (*targetFrame != 0 && index < 9)
    {
        SupervisorFrameEntryOpsView *dst =
            reinterpret_cast<SupervisorFrameEntryOpsView *>(sideBase + 0x4E8u);
        int count = 9 - index;
        do
        {
            dst->packedInput00 = (dst - 1)->packedInput00;
            dst->seed02 = (dst - 1)->seed02;
            dst->frame04 = (dst - 1)->frame04;
            dst->predicted08 = (dst - 1)->predicted08;
            dst = (dst - 1);
            --count;
        }
        while (count != 0);
    }

    unsigned char *entryCursor = reinterpret_cast<unsigned char *>(this) +
        static_cast<unsigned int>(flatIndex) * sizeof(SupervisorFrameEntryOpsView);
    unsigned short packedInput =
        NativeLastReceivedFrame(view, side).packedInput00;
    *targetFrame = frame;
    *reinterpret_cast<unsigned short *>(entryCursor + 0x47C) = packedInput;
    *reinterpret_cast<unsigned short *>(entryCursor + 0x47E) = seed;
    *reinterpret_cast<unsigned int *>(entryCursor + 0x484) = 1;
}

unsigned short Supervisor::PopFrame(
    int side, unsigned short *seed, unsigned int *predicted)
{
    unsigned short input;
    if (NativeFrameQueueEntry(this, static_cast<unsigned int>(side) * 10u).predicted08 == 0)
        input = NativeFrameQueueEntry(this, static_cast<unsigned int>(side) * 10u).packedInput00;
    else
        input = NativeNetworkReplayInput(side).currentInput;

    *seed = NativeFrameQueueEntry(this, static_cast<unsigned int>(side) * 10u).seed02;
    *predicted = NativeFrameQueueEntry(this, static_cast<unsigned int>(side) * 10u).predicted08;

    SupervisorFrameEntryOpsView *entry =
        &NativeFrameQueueEntry(this, static_cast<unsigned int>(side) * 10u);
    int count = 9;
    do
    {
        entry->packedInput00 = (entry + 1)->packedInput00;
        entry->seed02 = (entry + 1)->seed02;
        entry->frame04 = (entry + 1)->frame04;
        entry->predicted08 = (entry + 1)->predicted08;
        entry = (entry + 1);
        --count;
    }
    while (count != 0);

    return input;
}
