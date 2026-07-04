#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <string>

// ============================================================
//  PNG 이미지를 DX11 텍스처로 로드하는 헬퍼
// ============================================================

struct LoadedTexture
{
    ID3D11ShaderResourceView* srv = nullptr;
    int                       width = 0;
    int                       height = 0;
    bool                      loaded = false;
};

class TextureLoader
{
public:
    // path의 PNG 파일을 로드해서 DX11 텍스처 생성
    static LoadedTexture LoadFromFile(
        ID3D11Device* device,
        const std::string& path);

    static void Release(LoadedTexture& tex);
};