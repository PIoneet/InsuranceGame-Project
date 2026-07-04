#include "TextureLoader.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

LoadedTexture TextureLoader::LoadFromFile(
    ID3D11Device* device,
    const std::string& path)
{
    LoadedTexture result{};

    int w, h, channels;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &channels, 4);
    if (!data) {
        return result;  // loaded = false
    }

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = w;
    desc.Height = h;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA subResource{};
    subResource.pSysMem = data;
    subResource.SysMemPitch = w * 4;

    ID3D11Texture2D* texture = nullptr;
    HRESULT hr = device->CreateTexture2D(&desc, &subResource, &texture);
    if (FAILED(hr)) {
        stbi_image_free(data);
        return result;
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    hr = device->CreateShaderResourceView(texture, &srvDesc, &result.srv);
    texture->Release();
    stbi_image_free(data);

    if (FAILED(hr)) {
        return result;
    }

    result.width = w;
    result.height = h;
    result.loaded = true;
    return result;
}

void TextureLoader::Release(LoadedTexture& tex)
{
    if (tex.srv) {
        tex.srv->Release();
        tex.srv = nullptr;
    }
    tex.loaded = false;
}