#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincodec.h>
#include "s3de/material.h"

#define TRY(expr) do { if(FAILED(expr)) goto done; } while(0)

unsigned texture_load(Renderer *r,const wchar_t *path) {
    if(!r || !path) return MAX_TEXTURES;
    HRESULT init=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    if(FAILED(init) && init!=RPC_E_CHANGED_MODE) return MAX_TEXTURES;
    unsigned result=MAX_TEXTURES;
    IWICImagingFactory *factory=NULL;
    IWICBitmapDecoder *decoder=NULL;
    IWICBitmapFrameDecode *frame=NULL;
    IWICBitmapScaler *scaler=NULL;
    IWICBitmapSource *rgba=NULL;
    uint32_t pixels[TEX_SIZE*TEX_SIZE];

    TRY(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,
        &IID_IWICImagingFactory,(void**)&factory));
    TRY(IWICImagingFactory_CreateDecoderFromFilename(factory,path,NULL,GENERIC_READ,
        WICDecodeMetadataCacheOnDemand,&decoder));
    TRY(IWICBitmapDecoder_GetFrame(decoder,0,&frame));
    TRY(IWICImagingFactory_CreateBitmapScaler(factory,&scaler));
    TRY(IWICBitmapScaler_Initialize(scaler,(IWICBitmapSource*)frame,TEX_SIZE,TEX_SIZE,
        WICBitmapInterpolationModeFant));
    TRY(WICConvertBitmapSource(&GUID_WICPixelFormat32bppRGBA,(IWICBitmapSource*)scaler,&rgba));
    TRY(IWICBitmapSource_CopyPixels(rgba,NULL,TEX_SIZE*4,sizeof(pixels),(BYTE*)pixels));
    result=texture_upload(r,pixels);
done:
    if(rgba) IWICBitmapSource_Release(rgba);
    if(scaler) IWICBitmapScaler_Release(scaler);
    if(frame) IWICBitmapFrameDecode_Release(frame);
    if(decoder) IWICBitmapDecoder_Release(decoder);
    if(factory) IWICImagingFactory_Release(factory);
    if(SUCCEEDED(init)) CoUninitialize();
    return result;
}
