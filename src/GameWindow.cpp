#include "GameWindow.hpp"
#include <string.h>
#include <d3d8.h>
#include <stdio.h>
#include "AsciiManager.hpp"
#include "GameErrorContext.hpp"
#include "ScreenEffect.hpp"
#include "Supervisor.hpp"
#include <stddef.h>
#include "AnmManager.hpp"
#include "AsciiInputView.hpp"
#include "FileSystem.hpp"
#include <direct.h>
#include "GameManagerRuntimeView.hpp"
#include "Midi.hpp"
#include <windows.h>
#include <mmsystem.h>
#include "SoundPlayer.hpp"
#include "Chain.hpp"
#include "SupervisorDrawMainViews.hpp"
#include "SupervisorThreadStartView.hpp"
#include "Background.hpp"
#include <shlobj.h>

// --- Merged from src/GameWindowCtor.cpp ---

// The process startup zeroes its actual native 0x44-byte GameWindow object.
GameWindow::GameWindow()
{
    memset(this, 0, sizeof(*this));
}

// --- Merged from src/GameWindowInitD3D.cpp ---

typedef unsigned int u32;

char sCapsStart[] = "\x8C\xBB\x8D\xDD\x82\xCC\x83\x72\x83\x66\x83\x49\x83\x4A\x81\x5B\x83\x68\x81\x41\x8B\x79\x82\xD1\x83\x68\x83\x89\x83\x43\x83\x6F\x82\xCC\x94\x5C\x97\xCD\x8F\xDA\x8D\xD7\r\n"; // 現在のビデオカード、及びドライバの能力詳細\r\n
char sReadScanline[] = "\x81\x40\x91\x96\x8D\xB8\x90\xFC\x8E\xE6\x93\xBE\x94\x5C\x97\xCD : "; // 　走査線取得能力 :
char sWindowed[] = "\x81\x40\x83\x45\x83\x42\x83\x93\x83\x68\x83\x45\x83\x82\x81\x5B\x83\x68\x82\xCC\x83\x8C\x83\x93\x83\x5F\x83\x8A\x83\x93\x83\x4F : "; // 　ウィンドウモードのレンダリング :
char sImmediate[] = "\x81\x40\x83\x76\x83\x8C\x83\x5B\x83\x93\x83\x65\x81\x5B\x83\x56\x83\x87\x83\x93\x8A\xD4\x8A\x75\x81\x69\x92\xBC\x90\xDA\x81\x6A: "; // 　プレゼンテーション間隔（直接）:
char sVsync[] = "\x81\x40\x83\x76\x83\x8C\x83\x5B\x83\x93\x83\x65\x81\x5B\x83\x56\x83\x87\x83\x93\x8A\xD4\x8A\x75\x81\x69\x90\x82\x92\xBC\x93\xAF\x8A\xFA\x81\x6A: "; // 　プレゼンテーション間隔（垂直同期）:
char sDeviceStart[] = "\x81\x40-- \x83\x66\x83\x6F\x83\x43\x83\x58\x94\x5C\x97\xCD ------------------------------\r\n"; // 　-- デバイス能力 ------------------------------\r\n
char sNonlocalBlit[] = "\x81\x40System -> \x94\xF1\x83\x8D\x81\x5B\x83\x4A\x83\x8BVRAM\x83\x75\x83\x8A\x83\x62\x83\x67 : "; // 　System -> 非ローカルVRAMブリット :
char sHardwareTl[] = "\x81\x40\x83\x6E\x81\x5B\x83\x68\x83\x45\x83\x46\x83\x41 T&L : "; // 　ハードウェア T&L :
char sTexNonlocal[] = "\x81\x40\x94\xF1\x83\x8D\x81\x5B\x83\x4A\x83\x8BVRAM\x82\xA9\x82\xE7\x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83\x8E\xE6\x93\xBE : "; // 　非ローカルVRAMからテクスチャ取得 :
char sTexSystem[] = "\x81\x40\x83\x56\x83\x58\x83\x65\x83\x80\x83\x81\x83\x82\x83\x8A\x82\xA9\x82\xE7\x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83\x8E\xE6\x93\xBE : "; // 　システムメモリからテクスチャ取得 :
char sTexVideo[] = "\x81\x40VRAM \x82\xA9\x82\xE7\x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83\x8E\xE6\x93\xBE : "; // 　VRAM からテクスチャ取得 :
char sVertexSystem[] = "\x81\x40\x92\xB8\x93\x5F\x83\x6F\x83\x62\x83\x74\x83\x40\x82\xC9\x83\x56\x83\x58\x83\x65\x83\x80\x83\x81\x83\x82\x83\x8A\x82\xF0\x8E\x67\x97\x70 : "; // 　頂点バッファにシステムメモリを使用 :
char sVertexVideo[] = "\x81\x40\x92\xB8\x93\x5F\x83\x6F\x83\x62\x83\x74\x83\x40\x82\xC9\x83\x72\x83\x66\x83\x49\x83\x81\x83\x82\x83\x8A\x82\xF0\x8E\x67\x97\x70 : "; // 　頂点バッファにビデオメモリを使用 :
char sPrimitiveStart[] = "\x81\x40-- \x83\x76\x83\x8A\x83\x7E\x83\x65\x83\x42\x83\x75\x94\x5C\x97\xCD ---------------------------\r\n"; // 　-- プリミティブ能力 ---------------------------\r\n
char sAlphaBlend[] = "\x81\x40\x94\xBC\x93\xA7\x96\xBE\x8F\x88\x97\x9D : "; // 　半透明処理 :
char sPointClip[] = "\x81\x40\x83\x7C\x83\x43\x83\x93\x83\x67\x82\xCC\x83\x4E\x83\x8A\x83\x62\x83\x73\x83\x93\x83\x4F\x8F\x88\x97\x9D : "; // 　ポイントのクリッピング処理 :
char sPrimitiveClip[] = "\x81\x40\x83\x76\x83\x8A\x83\x7E\x83\x65\x83\x42\x83\x75\x82\xCC\x83\x4E\x83\x8A\x83\x62\x83\x73\x83\x93\x83\x4F\x8F\x88\x97\x9D : "; // 　プリミティブのクリッピング処理 :
char sCullCcw[] = "\x81\x40\x96\x40\x90\xFC\x83\x4E\x83\x8A\x83\x62\x83\x76\x81\x69\x94\xBD\x8E\x9E\x8C\x76\x8E\xFC\x82\xE8\x81\x6A : "; // 　法線クリップ（反時計周り） :
char sCullCw[] = "\x81\x40\x96\x40\x90\xFC\x83\x4E\x83\x8A\x83\x62\x83\x76\x81\x69\x8E\x9E\x8C\x76\x8E\xFC\x82\xE8\x81\x6A : "; // 　法線クリップ（時計周り） :
char sCullNone[] = "\x81\x40\x96\x40\x90\xFC\x83\x4E\x83\x8A\x83\x62\x83\x76\x96\xB3\x82\xB5 : "; // 　法線クリップ無し :
char sMaskZ[] = "\x81\x40\x83\x66\x83\x76\x83\x58\x83\x65\x83\x58\x83\x67ON/OFF\x90\xD8\x82\xE8\x91\xD6\x82\xA6 : "; // 　デプステストON/OFF切り替え :
char sRasterStart[] = "\x81\x40-- \x83\x89\x83\x58\x83\x5E\x94\x5C\x97\xCD --------------------------------\r\n"; // 　-- ラスタ能力 --------------------------------\r\n
char sAnisotropy[] = "\x81\x40\x88\xD9\x95\xFB\x90\xAB\x83\x74\x83\x42\x83\x8B\x83\x5E\x83\x8A\x83\x93\x83\x4F : "; // 　異方性フィルタリング :
char sAntialias[] = "\x81\x40\x83\x41\x83\x93\x83\x60\x83\x47\x83\x43\x83\x8A\x83\x41\x83\x56\x83\x93\x83\x4F : "; // 　アンチエイリアシング :
char sDither[] = "\x81\x40\x83\x66\x83\x42\x83\x55\x8F\x88\x97\x9D : "; // 　ディザ処理 :
char sFogRange[] = "\x81\x40\x94\xCD\x88\xCD\x83\x78\x81\x5B\x83\x58\x82\xCC\x83\x74\x83\x48\x83\x4F : "; // 　範囲ベースのフォグ :
char sZFog[] = "\x81\x40Z\x83\x78\x81\x5B\x83\x58\x82\xCC\x83\x74\x83\x48\x83\x4F : "; // 　Zベースのフォグ :
char sFogTable[] = "\x81\x40\x83\x65\x81\x5B\x83\x75\x83\x8B\x83\x74\x83\x48\x83\x4F : "; // 　テーブルフォグ :
char sFogVertex[] = "\x81\x40\x92\xB8\x93\x5F\x83\x74\x83\x48\x83\x4F : "; // 　頂点フォグ :
char sZTest[] = "\x81\x40\x83\x66\x83\x76\x83\x58\x83\x65\x83\x58\x83\x67 : "; // 　デプステスト :
char sShadeStart[] = "\x81\x40-- \x83\x56\x83\x46\x81\x5B\x83\x66\x83\x42\x83\x93\x83\x4F\x94\x5C\x97\xCD -----------------------\r\n"; // 　-- シェーディング能力 -----------------------\r\n
char sGouraud[] = "\x81\x40\x83\x4F\x81\x5B\x83\x8D\x81\x5B\x83\x56\x83\x46\x81\x5B\x83\x66\x83\x42\x83\x93\x83\x4F : "; // 　グーローシェーディング :
char sAlphaGouraud[] = "\x81\x40\x83\xBF\x90\xAC\x95\xAA\x82\xCC\x83\x4F\x81\x5B\x83\x8D\x81\x5B\x83\x56\x83\x46\x81\x5B\x83\x66\x83\x42\x83\x93\x83\x4F : "; // 　α成分のグーローシェーディング :
char sFogGouraud[] = "\x81\x40\x83\x4F\x81\x5B\x83\x8D\x81\x5B\x83\x56\x83\x46\x81\x5B\x83\x66\x83\x42\x83\x93\x83\x4F\x82\xC5\x83\x74\x83\x48\x83\x4F : "; // 　グーローシェーディングでフォグ :
char sTextureStart[] = "\x81\x40-- \x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83\x94\x5C\x97\xCD ---------------------------\r\n"; // 　-- テクスチャ能力 ---------------------------\r\n
char sMaxTexture[] = "\x81\x40\x8D\xC5\x91\xE5\x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83\x83\x54\x83\x43\x83\x59 : (%d, %d)\r\n"; // 　最大テクスチャサイズ : (%d, %d)\r\n
char sTextureAlpha[] = "\x81\x40\x83\xBF\x95\x74\x82\xAB\x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83 : "; // 　α付きテクスチャ :
char sTextureProjected[] = "\x81\x40\x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83\x83\x67\x83\x89\x83\x93\x83\x58\x83\x74\x83\x48\x81\x5B\x83\x80 : "; // 　テクスチャトランスフォーム :
char sMagLinear[] = "\x81\x40\x83\x6F\x83\x43\x83\x8A\x83\x6A\x83\x41\x95\xE2\x8A\xD4\x81\x69\x8A\x67\x91\xE5\x81\x6A : "; // 　バイリニア補間（拡大） :
char sMinLinear[] = "\x81\x40\x83\x6F\x83\x43\x83\x8A\x83\x6A\x83\x41\x95\xE2\x8A\xD4\x81\x69\x8F\x6B\x8F\xAC\x81\x6A : "; // 　バイリニア補間（縮小） :
char sEnd[] = "--------------------------------------------\r\n"; // --------------------------------------------\r\n
char sCan[] = "\x89\xC2\r\n"; // 可\r\n
char sCannot[] = "\x95\x73\x89\xC2\r\n"; // 不可\r\n

// Capability reports append each formatted line to the original
// character buffer using ordinary pointer arithmetic.
static char *AppendD3DCapabilitySupportLine(
    char *capabilityName, u32 capabilityFlags, u32 mask, char *buf)
{
    buf += sprintf(buf, capabilityName);
    if ((capabilityFlags & mask) == 0)
        buf += sprintf(buf, sCannot);
    else
        buf += sprintf(buf, sCan);
    return buf;
}

static void FormatD3DCapabilities(D3DCAPS8 *caps, char *buf)
{
    char *strPos = buf;

    strPos += sprintf(strPos, sCapsStart);
    strPos = AppendD3DCapabilitySupportLine(sReadScanline, caps->Caps, D3DCAPS_READ_SCANLINE, strPos);
    strPos = AppendD3DCapabilitySupportLine(sWindowed, caps->Caps2, D3DCAPS2_CANRENDERWINDOWED, strPos);
    strPos = AppendD3DCapabilitySupportLine(sImmediate, caps->PresentationIntervals, D3DPRESENT_INTERVAL_IMMEDIATE, strPos);
    strPos = AppendD3DCapabilitySupportLine(sVsync, caps->PresentationIntervals, D3DPRESENT_INTERVAL_ONE, strPos);

    strPos += sprintf(strPos, sDeviceStart);
    strPos = AppendD3DCapabilitySupportLine(sNonlocalBlit, caps->DevCaps, D3DDEVCAPS_CANBLTSYSTONONLOCAL, strPos);
    strPos = AppendD3DCapabilitySupportLine(sHardwareTl, caps->DevCaps, D3DDEVCAPS_HWTRANSFORMANDLIGHT, strPos);
    strPos = AppendD3DCapabilitySupportLine(sTexNonlocal, caps->DevCaps, D3DDEVCAPS_TEXTURENONLOCALVIDMEM, strPos);
    strPos = AppendD3DCapabilitySupportLine(sTexSystem, caps->DevCaps, D3DDEVCAPS_TEXTURESYSTEMMEMORY, strPos);
    strPos = AppendD3DCapabilitySupportLine(sTexVideo, caps->DevCaps, D3DDEVCAPS_TEXTUREVIDEOMEMORY, strPos);
    strPos = AppendD3DCapabilitySupportLine(sVertexSystem, caps->DevCaps, D3DDEVCAPS_TLVERTEXSYSTEMMEMORY, strPos);
    strPos = AppendD3DCapabilitySupportLine(sVertexVideo, caps->DevCaps, D3DDEVCAPS_TLVERTEXVIDEOMEMORY, strPos);

    strPos += sprintf(strPos, sPrimitiveStart);
    strPos = AppendD3DCapabilitySupportLine(sAlphaBlend, caps->PrimitiveMiscCaps, D3DPMISCCAPS_BLENDOP, strPos);
    strPos = AppendD3DCapabilitySupportLine(sPointClip, caps->PrimitiveMiscCaps, D3DPMISCCAPS_CLIPPLANESCALEDPOINTS, strPos);
    strPos = AppendD3DCapabilitySupportLine(sPrimitiveClip, caps->PrimitiveMiscCaps, D3DPMISCCAPS_CLIPTLVERTS, strPos);
    strPos = AppendD3DCapabilitySupportLine(sCullCcw, caps->PrimitiveMiscCaps, D3DPMISCCAPS_CULLCCW, strPos);
    strPos = AppendD3DCapabilitySupportLine(sCullCw, caps->PrimitiveMiscCaps, D3DPMISCCAPS_CULLCW, strPos);
    strPos = AppendD3DCapabilitySupportLine(sCullNone, caps->PrimitiveMiscCaps, D3DPMISCCAPS_CULLNONE, strPos);
    strPos = AppendD3DCapabilitySupportLine(sMaskZ, caps->PrimitiveMiscCaps, D3DPMISCCAPS_MASKZ, strPos);

    strPos += sprintf(strPos, sRasterStart);
    strPos = AppendD3DCapabilitySupportLine(sAnisotropy, caps->RasterCaps, D3DPRASTERCAPS_ANISOTROPY, strPos);
    strPos = AppendD3DCapabilitySupportLine(sAntialias, caps->RasterCaps, D3DPRASTERCAPS_ANTIALIASEDGES, strPos);
    strPos = AppendD3DCapabilitySupportLine(sDither, caps->RasterCaps, D3DPRASTERCAPS_DITHER, strPos);
    strPos = AppendD3DCapabilitySupportLine(sFogRange, caps->RasterCaps, D3DPRASTERCAPS_FOGRANGE, strPos);
    strPos = AppendD3DCapabilitySupportLine(sZFog, caps->RasterCaps, D3DPRASTERCAPS_ZFOG, strPos);
    strPos = AppendD3DCapabilitySupportLine(sFogTable, caps->RasterCaps, D3DPRASTERCAPS_FOGTABLE, strPos);
    strPos = AppendD3DCapabilitySupportLine(sFogVertex, caps->RasterCaps, D3DPRASTERCAPS_FOGVERTEX, strPos);
    strPos = AppendD3DCapabilitySupportLine(sZTest, caps->RasterCaps, D3DPRASTERCAPS_ZTEST, strPos);

    strPos += sprintf(strPos, sShadeStart);
    strPos = AppendD3DCapabilitySupportLine(sGouraud, caps->ShadeCaps, D3DPSHADECAPS_COLORGOURAUDRGB, strPos);
    strPos = AppendD3DCapabilitySupportLine(sAlphaGouraud, caps->ShadeCaps, D3DPSHADECAPS_ALPHAGOURAUDBLEND, strPos);
    strPos = AppendD3DCapabilitySupportLine(sFogGouraud, caps->ShadeCaps, D3DPSHADECAPS_FOGGOURAUD, strPos);

    strPos += sprintf(strPos, sTextureStart);
    strPos += sprintf(strPos, sMaxTexture, caps->MaxTextureWidth, caps->MaxTextureHeight);
    strPos = AppendD3DCapabilitySupportLine(sTextureAlpha, caps->TextureCaps, D3DPTEXTURECAPS_ALPHA, strPos);
    strPos = AppendD3DCapabilitySupportLine(sTextureProjected, caps->TextureCaps, D3DPTEXTURECAPS_PROJECTED, strPos);
    strPos = AppendD3DCapabilitySupportLine(sMagLinear, caps->TextureFilterCaps, D3DPTFILTERCAPS_MAGFLINEAR, strPos);
    strPos = AppendD3DCapabilitySupportLine(sMinLinear, caps->TextureFilterCaps, D3DPTFILTERCAPS_MINFLINEAR, strPos);

    strPos += sprintf(strPos, sEnd);
}



extern GameErrorContext g_GameErrorContext;

char sD3DInit32Bit[] = "\x8F\x89\x89\xF1\x8B\x4E\x93\xAE\x81\x41\x89\xE6\x96\xCA\x82\xF0 32Bits \x82\xC5\x8F\x89\x8A\xFA\x89\xBB\x82\xB5\x82\xDC\x82\xB5\x82\xBD\r\n"; // 初回起動、画面を 32Bits で初期化しました\r\n
char sD3DSetRefresh60Hz[] = "\x83\x8A\x83\x74\x83\x8C\x83\x62\x83\x56\x83\x85\x83\x8C\x81\x5B\x83\x67\x82\xF0" "60Hz\x82\xC9\x95\xCF\x8D\x58\x82\xF0\x8E\x8E\x82\xDD\x82\xDC\x82\xB7\r\n"; // リフレッシュレートを60Hzに変更を試みます\r\n
char sD3DTryAsyncVsync[] = "VSync\x94\xF1\x93\xAF\x8A\xFA\x89\xC2\x94\x5C\x82\xA9\x82\xC7\x82\xA4\x82\xA9\x82\xF0\x8E\x8E\x82\xDD\x82\xDC\x82\xB7\r\n"; // VSync非同期可能かどうかを試みます\r\n
char sD3DTlHalUnavailable[] = "T&L HAL \x82\xCD\x8E\x67\x97\x70\x82\xC5\x82\xAB\x82\xC8\x82\xA2\x82\xE6\x82\xA4\x82\xC5\x82\xB7\r\n"; // T&L HAL は使用できないようです\r\n
char sD3DHalUnavailable[] = "HAL \x82\xE0\x8E\x67\x97\x70\x82\xC5\x82\xAB\x82\xC8\x82\xA2\x82\xE6\x82\xA4\x82\xC5\x82\xB7\r\n"; // HAL も使用できないようです\r\n
char sD3DCannotSetRefresh[] = "\x83\x8A\x83\x74\x83\x8C\x83\x62\x83\x56\x83\x85\x83\x8C\x81\x5B\x83\x67\x82\xAA\x95\xCF\x8D\x58\x82\xC5\x82\xAB\x82\xDC\x82\xB9\x82\xF1\r\n"; // リフレッシュレートが変更できません\r\n
char sD3DAsyncVsyncUnsupported[] = "\x94\xF1\x93\xAF\x8A\xFA\x8D\x58\x90\x56\x82\xE0\x8D\x73\x82\xA6\x82\xDC\x82\xB9\x82\xF1\x81\x42\x88\xEA\x94\xD4\x89\x98\x82\xA2\x83\x82\x81\x5B\x83\x68\x82\xC9\x95\xCF\x8D\x58\x82\xB5\x82\xDC\x82\xB7\r\n"; // 非同期更新も行えません。一番汚いモードに変更します\r\n
char sD3DChangeRefreshRate[] = "*** \x83\x8A\x83\x74\x83\x8C\x83\x62\x83\x56\x83\x85\x83\x8C\x81\x5B\x83\x67\x82\xF0" "60Hz\x82\xC9\x95\xCF\x8D\x58\x82\xB7\x82\xE9\x82\xB1\x82\xC6\x82\xF0\x90\x84\x8F\xA7\x82\xB5\x82\xDC\x82\xB7 ***\r\n"; // *** リフレッシュレートを60Hzに変更することを推奨します ***\r\n
char sD3DInitFailed[] = "Direct3D \x82\xCC\x8F\x89\x8A\xFA\x89\xBB\x82\xC9\x8E\xB8\x94\x73\x81\x41\x82\xB1\x82\xEA\x82\xC5\x82\xCD\x83\x51\x81\x5B\x83\x80\x82\xCD\x8F\x6F\x97\x88\x82\xDC\x82\xB9\x82\xF1\r\n"; // Direct3D の初期化に失敗、これではゲームは出来ません\r\n
char sD3DUsingRef[] = "REF \x82\xC5\x93\xAE\x8D\xEC\x82\xB5\x82\xDC\x82\xB7\x82\xAA\x81\x41\x8F\x64\x82\xB7\x82\xAC\x82\xC4\x8B\xB0\x82\xE7\x82\xAD\x83\x51\x81\x5B\x83\x80\x82\xC9\x82\xC8\x82\xE8\x82\xDC\x82\xB9\x82\xF1...\r\n"; // REF で動作しますが、重すぎて恐らくゲームになりません...\r\n
char sD3DUsingHal[] = "HAL \x82\xC5\x93\xAE\x8D\xEC\x82\xB5\x82\xDC\x82\xB7\r\n"; // HAL で動作します\r\n
char sD3DUsingTlHal[] = "T&L HAL \x82\xC5\x93\xAE\x8D\xEC\x82\xB5\x82\xDC\x81\x60\x82\xB7\r\n"; // T&L HAL で動作しま～す\r\n
char sD3DMaxTextureTooSmall[] = "512 \x88\xC8\x8F\xE3\x82\xCC\x83\x65\x83\x4E\x83\x58\x83\x60\x83\x83\x82\xF0\x83\x54\x83\x7C\x81\x5B\x83\x67\x82\xB5\x82\xC4\x82\xA2\x82\xDC\x82\xB9\x82\xF1\x81\x42\x96\x77\x82\xC7\x82\xCC\x8A\x47\x82\xAA\x83\x7B\x83\x50\x82\xC4\x95\x5C\x8E\xA6\x82\xB3\x82\xEA\x82\xDC\x82\xB7\x81\x42\r\n"; // 512 以上のテクスチャをサポートしていません。殆どの絵がボケて表示されます。\r\n
char sD3DA8R8G8B8Unsupported[] = "D3DFMT_A8R8G8B8 \x82\xF0\x83\x54\x83\x7C\x81\x5B\x83\x67\x82\xB5\x82\xC4\x82\xA2\x82\xDC\x82\xB9\x82\xF1\x81\x41\x8C\xB8\x90\x46\x83\x82\x81\x5B\x83\x68\x82\xC5\x93\xAE\x8D\xEC\x82\xB5\x82\xDC\x82\xB7\r\n"; // D3DFMT_A8R8G8B8 をサポートしていません、減色モードで動作します\r\n

// Only the register-sensitive flags have a local receiver projection.
// Viewport records are the native SupervisorCtorArrayElement array.
struct SupervisorD3DInitView
{
    unsigned char unknown000[0x5D4];
    unsigned int volatileFlags;
};

typedef char SupervisorD3DInitNativeFlags[
    (offsetof(SupervisorD3DInitView, volatileFlags) == 0x5D4 &&
     offsetof(Supervisor, volatileFlags) == 0x5D4) ? 1 : -1];

// The +0x04 closing flag and +0x1C startup path byte belong to the
// single real GameWindow, also referenced from WinMain and Present.
typedef char GameWindowD3DInitClosingAt04[
    (offsetof(GameWindow, windowIsClosing04) == 0x04) ? 1 : -1];
typedef char GameWindowD3DInitPathAt1C[
    (offsetof(GameWindow, startupPathDiffers1C) == 0x1C) ? 1 : -1];

void __fastcall ResetRenderState();

typedef char D3DStartupNativeViewportStorage[
    (offsetof(Supervisor, cameras) == 0x78 &&
     sizeof(SupervisorCtorArrayElement) == 0xF0 &&
     sizeof(((Supervisor *)0)->cameras) == 3 * 0xF0) ? 1 : -1];

// The three fullscreen/gameplay D3D viewports share the genuine +0x78
// SupervisorCtorArrayElement[3] allocation with physical 0xF0 stride.
// Literal indices retain their original Win32 32-bit record addresses.
// The three original 0xF0-byte camera/viewport records are genuine
// SupervisorCtorArrayElement elements in one native C++ array.

int InitializeD3DRendering()
{
    D3DDISPLAYMODE displayMode;
    D3DPRESENT_PARAMETERS presentParameters;
    int failedToSetFramerate;
    unsigned char usingHardwareRenderer;
    char capabilitiesBuffer[0x2000];

    SupervisorD3DInitView *supervisor =
        reinterpret_cast<SupervisorD3DInitView *>(&g_Supervisor);
    SupervisorCtorArrayElement (&viewports)[3] = g_Supervisor.cameras;

    usingHardwareRenderer = 1;
    memset(&presentParameters, 0, sizeof(presentParameters));
    g_Supervisor.d3dIface->GetAdapterDisplayMode(
        D3DADAPTER_DEFAULT, &displayMode);

    if (!g_Supervisor.cfg.windowed)
    {
        if (g_Supervisor.Is16BitTexturesForced() == 1)
        {
            presentParameters.BackBufferFormat = D3DFMT_R5G6B5;
            g_Supervisor.cfg.valueAD = 1;
        }
        else if (g_Supervisor.cfg.valueAD == 0xff)
        {
            presentParameters.BackBufferFormat = D3DFMT_X8R8G8B8;
            g_Supervisor.cfg.valueAD = 0;
            g_GameErrorContext.Log(sD3DInit32Bit);
        }
        else
        {
            presentParameters.BackBufferFormat =
                g_Supervisor.cfg.valueAD != 0 ?
                    D3DFMT_R5G6B5 : D3DFMT_X8R8G8B8;
        }

        if (g_GameWindow.startupPathDiffers1C)
            g_Supervisor.disableVsync = 1;

        if (!g_Supervisor.disableVsync)
        {
            presentParameters.FullScreen_RefreshRateInHz = 60;
            presentParameters.FullScreen_PresentationInterval =
                D3DPRESENT_INTERVAL_ONE;
            g_GameErrorContext.Log(sD3DSetRefresh60Hz);
            presentParameters.SwapEffect =
                g_Supervisor.cfg.valueB2 != 0 ?
                    D3DSWAPEFFECT_COPY_VSYNC : D3DSWAPEFFECT_FLIP;
        }
        else
        {
            presentParameters.FullScreen_RefreshRateInHz =
                D3DPRESENT_RATE_DEFAULT;
            presentParameters.SwapEffect = D3DSWAPEFFECT_COPY;
            presentParameters.FullScreen_PresentationInterval =
                D3DPRESENT_INTERVAL_IMMEDIATE;
            g_GameErrorContext.Log(sD3DTryAsyncVsync);
        }
    }
    else
    {
        presentParameters.BackBufferFormat = displayMode.Format;
        presentParameters.SwapEffect = D3DSWAPEFFECT_COPY;
        presentParameters.Windowed = TRUE;
    }

    presentParameters.BackBufferWidth = 640;
    presentParameters.BackBufferHeight = 480;
    presentParameters.EnableAutoDepthStencil = TRUE;
    presentParameters.AutoDepthStencilFormat = D3DFMT_D16;
    presentParameters.Flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;

    supervisor->volatileFlags |= 2;
    g_Supervisor.couldSetRefreshRate = 1;
    failedToSetFramerate = 0;

    for (;;)
    {
        if (g_Supervisor.IsReferenceRasterizerForced())
        {
            goto REFERENCE_RASTERIZER_MODE;
        }
        else
        {
            if (g_Supervisor.d3dIface->CreateDevice(
                    D3DADAPTER_DEFAULT,
                    D3DDEVTYPE_HAL,
                    g_GameWindow.window00,
                    D3DCREATE_HARDWARE_VERTEXPROCESSING,
                    &presentParameters,
                    &g_Supervisor.d3dDevice) < 0)
            {
                if (failedToSetFramerate)
                    g_GameErrorContext.Log(sD3DTlHalUnavailable);

                if (g_Supervisor.d3dIface->CreateDevice(
                        D3DADAPTER_DEFAULT,
                        D3DDEVTYPE_HAL,
                        g_GameWindow.window00,
                        D3DCREATE_SOFTWARE_VERTEXPROCESSING,
                        &presentParameters,
                        &g_Supervisor.d3dDevice) < 0)
                {
                    if (failedToSetFramerate)
                        g_GameErrorContext.Log(sD3DHalUnavailable);

                REFERENCE_RASTERIZER_MODE:
                    if (g_Supervisor.d3dIface->CreateDevice(
                            D3DADAPTER_DEFAULT,
                            D3DDEVTYPE_REF,
                            g_GameWindow.window00,
                            D3DCREATE_SOFTWARE_VERTEXPROCESSING,
                            &presentParameters,
                            &g_Supervisor.d3dDevice) < 0)
                    {
                        if (!g_Supervisor.disableVsync)
                        {
                            g_GameErrorContext.Log(sD3DCannotSetRefresh);
                            presentParameters.FullScreen_RefreshRateInHz =
                                D3DPRESENT_RATE_DEFAULT;
                            g_Supervisor.couldSetRefreshRate = 0;
                            failedToSetFramerate = 1;
                            continue;
                        }
                        else
                        {
                            if (presentParameters.FullScreen_PresentationInterval ==
                                D3DPRESENT_INTERVAL_IMMEDIATE)
                            {
                                g_GameErrorContext.Log(
                                    sD3DAsyncVsyncUnsupported);
                                g_GameErrorContext.Fatal(
                                    sD3DChangeRefreshRate);
                                presentParameters.FullScreen_PresentationInterval =
                                    D3DPRESENT_INTERVAL_ONE;
                                presentParameters.SwapEffect =
                                    D3DSWAPEFFECT_COPY;
                                continue;
                            }
                            else
                            {
                                g_GameErrorContext.Fatal(sD3DInitFailed);
                                if (g_Supervisor.d3dIface != NULL)
                                {
                                    g_Supervisor.d3dIface->Release();
                                    g_Supervisor.d3dIface = NULL;
                                }
                                return 1;
                            }
                        }
                    }
                    else
                    {
                        g_GameErrorContext.Log(sD3DUsingRef);
                        supervisor->volatileFlags &= ~1u;
                        usingHardwareRenderer = 0;
                    }
                }
                else
                {
                    g_GameErrorContext.Log(sD3DUsingHal);
                    supervisor->volatileFlags &= ~1u;
                }
            }
            else
            {
                g_GameErrorContext.Log(sD3DUsingTlHal);
                supervisor->volatileFlags |= 1;
            }

            break;
        }
    }

    memcpy(
        &g_Supervisor.presentParameters,
        &presentParameters,
        sizeof(presentParameters));

    viewports[2].cameraPosition =
        Float3(0.0f, 0.0f, 1000.0f);
    viewports[2].cameraLookAtOffset =
        Float3(0.0f, 0.0f, 0.0f);
    viewports[2].cameraUp =
        Float3(0.0f, 1.0f, 0.0f);
    viewports[2].fieldOfView = 0.52359879f;
    viewports[2].viewport.X = 0;
    viewports[2].viewport.Y = 0;
    viewports[2].viewport.Width = 640;
    viewports[2].viewport.Height = 480;
    viewports[2].viewport.MinZ = 0.0f;
    viewports[2].viewport.MaxZ = 1.0f;
    viewports[2].viewportMode = 2;

    viewports[0].cameraPosition =
        Float3(0.0f, 0.0f, 1000.0f);
    viewports[0].cameraLookAtOffset =
        Float3(0.0f, 0.0f, 0.0f);
    viewports[0].cameraUp =
        Float3(0.0f, 1.0f, 0.0f);
    viewports[0].fieldOfView = 0.52359879f;
    viewports[0].viewport.X = 16;
    viewports[0].viewport.Y = 16;
    viewports[0].viewport.Width = 288;
    viewports[0].viewport.Height = 448;
    viewports[0].viewport.MinZ = 0.0f;
    viewports[0].viewport.MaxZ = 1.0f;
    viewports[0].viewportMode = 0;

    viewports[1].cameraPosition =
        Float3(0.0f, 0.0f, 1000.0f);
    viewports[1].cameraLookAtOffset =
        Float3(0.0f, 0.0f, 0.0f);
    viewports[1].cameraUp =
        Float3(0.0f, 1.0f, 0.0f);
    viewports[1].fieldOfView = 0.52359879f;
    viewports[1].viewport.X = 336;
    viewports[1].viewport.Y = 16;
    viewports[1].viewport.Width = 288;
    viewports[1].viewport.Height = 448;
    viewports[1].viewport.MinZ = 0.0f;
    viewports[1].viewport.MaxZ = 1.0f;
    viewports[1].viewportMode = 1;

    g_Supervisor.ConfigureScreenViewport(2);
    g_Supervisor.d3dDevice->GetDeviceCaps(&g_Supervisor.d3dCaps);

    if (g_Supervisor.d3dCaps.MaxTextureWidth <= 256)
        g_GameErrorContext.Log(sD3DMaxTextureTooSmall);

    FormatD3DCapabilities(
        &g_Supervisor.d3dCaps, capabilitiesBuffer);
    g_GameErrorContext.Log(capabilitiesBuffer);

    if (!g_Supervisor.Is16BitTexturesForced() && usingHardwareRenderer)
    {
        if (g_Supervisor.d3dIface->CheckDeviceFormat(
                D3DADAPTER_DEFAULT,
                D3DDEVTYPE_HAL,
                presentParameters.BackBufferFormat,
                0,
                D3DRTYPE_TEXTURE,
                D3DFMT_A8R8G8B8) == D3D_OK)
        {
            supervisor->volatileFlags |= 4;
        }
        else
        {
            supervisor->volatileFlags &= ~4u;
            g_Supervisor.cfg.options |= 1;
            g_GameErrorContext.Log(sD3DA8R8G8B8Unsupported);
        }
    }

    ResetRenderState();
    ScreenEffect::SetViewport(0xff000000);
    g_GameWindow.windowIsClosing04 = 0;
    g_Supervisor.lastFrameTime = 0;
    return 0;
}

// --- Merged from src/GameWindowPresent.cpp ---

void ResetRenderState();

void GameWindow::Present()
{
    Supervisor *supervisor = &g_Supervisor;

    char snapshotPath[256];

    if (supervisor->d3dDevice->Present(NULL, NULL, NULL, NULL) < 0)
    {
        g_AnmManager->ReleaseSurfaces();
        supervisor->d3dDevice->Reset(&supervisor->presentParameters);
        ResetRenderState();
        supervisor->screenTransitionCountdown = 2;
    }

    g_AnmManager->ServiceCaptureRequests();

    if (g_AsciiInput.WasPressed(0x800) != 0 &&
        (supervisor->volatileFlags & 0x400) == 0)
    {
        _mkdir("snapshot");

        int i;
        for (i = 0; i < 1000; ++i)
        {
            sprintf(snapshotPath, "snapshot/th%.3d.bmp", i);
            if (!FileSystem::CheckIfFileAlreadyExists(snapshotPath))
                break;
        }

        if (i < 1000)
            g_Supervisor.TakeSnapshot(snapshotPath);
    }

    if (supervisor->screenTransitionCountdown != 0 &&
        g_GameManager.inGameMenu == 0)
    {
        // The original D3D reset/transition countdown is a native
        // i386 DWORD. Keep its wrap without a C++ signed-overflow rule.
        --*reinterpret_cast<unsigned int *>(&supervisor->screenTransitionCountdown);
    }
}

// --- Merged from src/GameWindowProc.cpp ---

extern Supervisor g_Supervisor;

LRESULT CALLBACK GameWindowProc(
    HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_ERASEBKGND:
        return 1;

    case 969:
        if (g_Supervisor.midiOutput != NULL)
            g_Supervisor.midiOutput->UnprepareHeader(
                reinterpret_cast<LPMIDIHDR>(lParam));
        break;

    case WM_ACTIVATEAPP:
        g_GameWindow.isActive08 = static_cast<int>(wParam);
        if (g_GameWindow.isActive08)
            g_GameWindow.isInactive0C = 0;
        else
            g_GameWindow.isInactive0C = 1;
        break;

    case WM_SETCURSOR:
        if (!g_Supervisor.IsWindowed())
        {
            if (g_GameWindow.isInactive0C)
            {
                SetCursor(LoadCursorA(NULL, IDC_ARROW));
                ShowCursor(TRUE);
            }
            else
            {
                ShowCursor(FALSE);
                SetCursor(NULL);
            }
        }
        else
        {
            SetCursor(LoadCursorA(NULL, IDC_ARROW));
            ShowCursor(TRUE);
        }
        return 1;

    case WM_CLOSE:
        g_Supervisor.flags |= 0x80;
        return 1;
    }

    return DefWindowProcA(hWnd, message, wParam, lParam);
}

// --- Merged from src/GameWindowRender.cpp ---

struct GameWindowRenderSupervisorView
{
    unsigned char unknown000[0x08];
    IDirect3DDevice8 *d3dDevice;
    unsigned char unknown00C[0x43A - 0x0C];
    unsigned char frameskipConfig43A;
    unsigned char unknown43B[0x794 - 0x43B];
    int fogState794;
};

typedef char GameWindowRenderFrameskipAt43A[
    (offsetof(GameWindowRenderSupervisorView, frameskipConfig43A) == 0x43A) ? 1 : -1];
typedef char GameWindowRenderFogStateAt794[
    (offsetof(GameWindowRenderSupervisorView, fogState794) == 0x794) ? 1 : -1];

extern Chain g_Chain;

int GameWindow::Render()
{
    GameWindowRenderSupervisorView *supervisor =
        reinterpret_cast<GameWindowRenderSupervisorView *>(&g_Supervisor);

    this->currentTimestamp2C = this->GetTimestamp();
    if (this->lastTimestamp34 > this->currentTimestamp2C)
        this->lastFrameTime3C = this->currentTimestamp2C;
    this->lastTimestamp34 = this->currentTimestamp2C;

    if (this->lastFrameTime3C < this->currentTimestamp2C)
    {
        while (this->lastFrameTime3C < this->currentTimestamp2C)
            this->lastFrameTime3C += 1.0 / 60.0;

        g_AnmManager->FlushVertexBuffer();
        g_Supervisor.ConfigureScreenViewport(2);

        int calcResult = g_Chain.RunCalcChain();
        g_SoundPlayer.ProcessQueues();

        if (calcResult == 0)
        {
            reinterpret_cast<SupervisorThreadStartView *>(
                &g_Supervisor)->ThreadClose();
            return 1;
        }
        if (calcResult == -1)
        {
            reinterpret_cast<SupervisorThreadStartView *>(
                &g_Supervisor)->ThreadClose();
            return 2;
        }

        // The retail frame-skip counter is a live signed BYTE at +0x10.
        // Increment its native bits, preserving i386 8-bit wrap.
        ++*reinterpret_cast<unsigned char *>(&this->framesSinceRedraw10);
        if (supervisor->frameskipConfig43A < this->framesSinceRedraw10)
        {
            supervisor->d3dDevice->BeginScene();
            reinterpret_cast<SupervisorDrawMainAnmManagerView *>(
                g_AnmManager)->ResetDrawState();
            supervisor->fogState794 = 255;
            g_Supervisor.DisableFog();
            g_Chain.RunDrawChain();
            g_AnmManager->FlushVertexBuffer();
            supervisor->d3dDevice->SetTexture(0, NULL);
            supervisor->d3dDevice->EndScene();
            this->framesSinceRedraw10 = 0;
        }

        this->currentTimestamp2C = this->GetTimestamp();
        GameWindow::Present();
    }
    else
    {
        Sleep(0);
    }

    return 0;
}

// --- Merged from src/GameWindowResetRenderState.cpp ---

void ResetRenderState()
{
    float fogValue;

    g_Supervisor.d3dDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_ALPHAREF, 4);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);

    if (!g_Supervisor.IsFogDisabled())
        g_Supervisor.d3dDevice->SetRenderState(D3DRS_FOGENABLE, TRUE);
    else
        g_Supervisor.d3dDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);

    fogValue = 1.0f;
    g_Supervisor.d3dDevice->SetRenderState(
        D3DRS_FOGDENSITY, *reinterpret_cast<DWORD *>(&fogValue));
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    g_Supervisor.d3dDevice->SetRenderState(D3DRS_FOGCOLOR, 0xffa0a0a0);

    fogValue = 1000.0f;
    g_Supervisor.d3dDevice->SetRenderState(
        D3DRS_FOGSTART, *reinterpret_cast<DWORD *>(&fogValue));
    fogValue = 5000.0f;
    g_Supervisor.d3dDevice->SetRenderState(
        D3DRS_FOGEND, *reinterpret_cast<DWORD *>(&fogValue));

    if (g_Supervisor.d3dCaps.RasterCaps | D3DPRASTERCAPS_ANTIALIASEDGES)
    {
        g_Supervisor.d3dDevice->SetRenderState(D3DRS_EDGEANTIALIAS, FALSE);
    }

    g_Supervisor.d3dDevice->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, FALSE);

    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ADDRESSW, D3DTADDRESS_CLAMP);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    g_Supervisor.d3dDevice->SetTextureStageState(
        0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);

    if (g_AnmManager != NULL)
    {
        g_AnmManager->ClearBlendMode();
        g_AnmManager->ClearColorOp();
        g_AnmManager->ClearVertexShader();
        g_AnmManager->ClearTexture();
        g_AnmManager->ClearCameraSettings();
    }

    if (g_GameManager.sides[0].background != NULL)
        g_GameManager.sides[0].background->skyFogNeedsSetup = 1;
}

// --- Merged from src/GameWindowShortcut.cpp ---

int __fastcall ResolveShortcut(
    char *shortcutPath,
    char *destination,
    int destinationSize)
{
    HRESULT result;
    IPersistFile *persistFile;
    IShellLinkA *shellLink;
    int returnValue;
    WIN32_FIND_DATAA findData;
    LPWSTR widePath;

    if (destination == NULL)
        return FALSE;

    returnValue = FALSE;
    CoInitialize(NULL);
    result = CoCreateInstance(
        CLSID_ShellLink,
        NULL,
        CLSCTX_INPROC_SERVER,
        IID_IShellLinkA,
        reinterpret_cast<void **>(&shellLink));
    if (SUCCEEDED(result))
    {
        result = shellLink->QueryInterface(
            IID_IPersistFile,
            reinterpret_cast<void **>(&persistFile));
        if (SUCCEEDED(result))
        {
            widePath = new WCHAR[destinationSize];
            MultiByteToWideChar(
                CP_ACP, 0, shortcutPath, -1, widePath, destinationSize);
            result = persistFile->Load(widePath, STGM_READ);
            if (SUCCEEDED(result))
            {
                result = shellLink->GetPath(
                    destination, destinationSize, &findData, 0);
                if (SUCCEEDED(result))
                    returnValue = TRUE;
            }

            delete widePath;
            persistFile->Release();
        }
        shellLink->Release();
    }
    CoUninitialize();
    return returnValue;
}

// --- Merged from src/GameWindowStartup.cpp ---

HANDLE g_ExclusiveMutex;
extern GameErrorContext g_GameErrorContext;

int __fastcall ResolveShortcut(
    char *shortcutPath, char *destination, int destinationSize);

int CheckForRunningGameInstance()
{
    char consoleTitleBuffer[MAX_PATH + 1];
    char *fileExtension;
    char moduleFilenameBuffer[MAX_PATH + 1];
    STARTUPINFOA startupInfo;

    g_ExclusiveMutex = CreateMutexA(NULL, TRUE, "Touhou 08 App");
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        g_GameErrorContext.Fatal(
            "\x93\xf1\x82\xc2\x82\xcd\x8b\x4e\x93\xae\x82\xc5\x82\xab\x82\xdc\x82\xb9\x82\xf1\r\n");
        return -1;
    }

    startupInfo.cb = sizeof(startupInfo);
    memset(
        &startupInfo.lpReserved,
        0,
        sizeof(startupInfo) - sizeof(startupInfo.cb));
    GetModuleFileNameA(NULL, moduleFilenameBuffer, sizeof(moduleFilenameBuffer));
    GetConsoleTitleA(consoleTitleBuffer, sizeof(consoleTitleBuffer));
    GetStartupInfoA(&startupInfo);

    if (startupInfo.lpTitle != NULL)
    {
        fileExtension = strrchr(startupInfo.lpTitle, '.');
        if (FileSystem::CheckIfFileAlreadyExists(startupInfo.lpTitle) &&
            fileExtension != NULL)
        {
            if (_stricmp(fileExtension, ".lnk") == 0)
            {
                do
                {
                    ResolveShortcut(
                        startupInfo.lpTitle, consoleTitleBuffer, MAX_PATH);
                    fileExtension = strrchr(consoleTitleBuffer, '.');
                } while (_stricmp(fileExtension, ".lnk") == 0);
            }
            else
            {
                strcpy(consoleTitleBuffer, startupInfo.lpTitle);
            }

            if (strcmp(moduleFilenameBuffer, consoleTitleBuffer) != 0)
                g_GameWindow.startupPathDiffers1C = 1;
        }
        g_Supervisor.flags &= ~0x40u;
    }
    else
    {
        g_Supervisor.flags |= 0x40u;
    }

    if (g_ExclusiveMutex == NULL)
        return -1;
    return 0;
}
