#include <windows.h>
#include <objidl.h>
#include <thumbcache.h>
#include <propsys.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <zlib.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <new>
#include <utility>
#include <vector>
using Microsoft::WRL::ComPtr;
using Bytes = std::vector<unsigned char>;
static const CLSID CLSID_Pgmx = {0x8c3d6c77,0x939b,0x45da,{0xa1,0x9a,0x56,0x8c,0x38,0x7d,0x11,0xe2}};
static std::atomic<long> objects{0}, locks{0};
static uint16_t u16(const unsigned char* p) { return uint16_t(p[0]) | uint16_t(p[1]) << 8; }
static uint32_t u32(const unsigned char* p) { return uint32_t(u16(p)) | uint32_t(u16(p+2)) << 16; }
static bool readAt(IStream* s, uint64_t pos, void* p, ULONG n) {
    LARGE_INTEGER at{}; at.QuadPart=pos; ULONG got=0;
    return SUCCEEDED(s->Seek(at,STREAM_SEEK_SET,nullptr)) && SUCCEEDED(s->Read(p,n,&got)) && got==n;
}
static bool preview(IStream* s, Bytes& out) {
    STATSTG st{}; if (FAILED(s->Stat(&st,STATFLAG_NONAME))) return false;
    uint64_t size=st.cbSize.QuadPart;
    if(size<22 || size>0xffffffffULL) return false;
    size_t tailSize=static_cast<size_t>(std::min<uint64_t>(size,65557));
    Bytes tail(tailSize); if(!readAt(s,size-tailSize,tail.data(),(ULONG)tailSize)) return false;
    size_t e=tailSize-22;
    for(;;) { if(u32(&tail[e])==0x06054b50 && e+22+u16(&tail[e+20])==tailSize) break; if(!e) return false; --e; }
    auto p=&tail[e]; if(u16(p+4)||u16(p+6)||u16(p+8)!=u16(p+10)) return false;
    uint32_t cdSize=u32(p+12), cdOff=u32(p+16);
    if(cdSize>16*1024*1024 || uint64_t(cdOff)+cdSize>size-tailSize+e) return false;
    Bytes cd(cdSize); if(!readAt(s,cdOff,cd.data(),cdSize)) return false;
    for(size_t i=0; i+46<=cd.size();) {
        auto h=&cd[i]; auto flags=u16(h+8), method=u16(h+10), nameLen=u16(h+28);
        if(u32(h)!=0x02014b50) return false;
        size_t next=i+46+nameLen+u16(h+30)+u16(h+32); if(next>cd.size()) return false;
        if(nameLen==12 && _strnicmp(reinterpret_cast<const char*>(h+46),"Progetto.bmp",12)==0) {
            uint32_t packed=u32(h+20), raw=u32(h+24), off=u32(h+42);
            if((flags&1)||u16(h+34)||!raw||!packed||raw>32*1024*1024||packed>32*1024*1024) return false;
            unsigned char local[30]; if(uint64_t(off)+30>size || !readAt(s,off,local,30)||u32(local)!=0x04034b50) return false;
            uint64_t start=uint64_t(off)+30+u16(local+26)+u16(local+28);
            if(start+packed>cdOff) return false;
            Bytes input(packed); if(!readAt(s,start,input.data(),packed)) return false;
            out.resize(raw);
            if(method==0) { if(raw!=packed) return false; out=std::move(input); }
            else if(method==8) {
                z_stream z{}; z.next_in=input.data(); z.avail_in=packed; z.next_out=out.data(); z.avail_out=raw;
                if(inflateInit2(&z,-MAX_WBITS)!=Z_OK) return false;
                int result=inflate(&z,Z_FINISH); bool ok=result==Z_STREAM_END && z.total_out==raw && z.total_in==packed;
                inflateEnd(&z); if(!ok) return false;
            } else return false;
            return crc32(0,out.data(),raw)==u32(h+16);
        }
        i=next;
    }
    return false;
}
static HRESULT bitmap(const Bytes& data, UINT cx, HBITMAP* result) {
    ComPtr<IStream> stream; stream.Attach(SHCreateMemStream(data.data(),(UINT)data.size())); if(!stream) return E_OUTOFMEMORY;
    ComPtr<IWICImagingFactory> factory; HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)); if(FAILED(hr)) return hr;
    ComPtr<IWICBitmapDecoder> decoder; hr=factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder); if(FAILED(hr)) return hr;
    ComPtr<IWICBitmapFrameDecode> frame; hr=decoder->GetFrame(0,&frame); if(FAILED(hr)) return hr;
    UINT w=0,h=0; hr=frame->GetSize(&w,&h); if(FAILED(hr)||!w||!h||w>16384||h>16384||uint64_t(w)*h>64000000) return E_FAIL;
    cx=std::min(cx,2048u); if(!cx) return E_INVALIDARG;
    UINT tw=w,th=h; if(std::max(w,h)>cx) { tw=std::max(1u,UINT(uint64_t(w)*cx/std::max(w,h))); th=std::max(1u,UINT(uint64_t(h)*cx/std::max(w,h))); }
    ComPtr<IWICBitmapSource> source; hr=frame.As(&source); if(FAILED(hr)) return hr;
    if(tw!=w||th!=h) { ComPtr<IWICBitmapScaler> scaler; hr=factory->CreateBitmapScaler(&scaler); if(FAILED(hr)) return hr; hr=scaler->Initialize(frame.Get(),tw,th,WICBitmapInterpolationModeFant); if(FAILED(hr)) return hr; hr=scaler.As(&source); if(FAILED(hr)) return hr; }
    ComPtr<IWICFormatConverter> converter; hr=factory->CreateFormatConverter(&converter); if(FAILED(hr)) return hr;
    hr=converter->Initialize(source.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom); if(FAILED(hr)) return hr;
    BITMAPINFO info{}; info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); info.bmiHeader.biWidth=tw; info.bmiHeader.biHeight=-LONG(th); info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32; info.bmiHeader.biCompression=BI_RGB;
    void* bits=nullptr; HBITMAP bm=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,&bits,nullptr,0); if(!bm) return E_OUTOFMEMORY;
    hr=converter->CopyPixels(nullptr,tw*4,tw*th*4,static_cast<BYTE*>(bits)); if(FAILED(hr)) { DeleteObject(bm); return hr; }
    *result=bm; return S_OK;
}
class Provider final : public IInitializeWithStream, public IThumbnailProvider {
    std::atomic<ULONG> refs{1}; ComPtr<IStream> stream;
public:
    Provider(){++objects;} ~Provider(){--objects;}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** pp) override { if(!pp)return E_POINTER; *pp=nullptr; if(id==IID_IUnknown||id==__uuidof(IInitializeWithStream)) *pp=static_cast<IInitializeWithStream*>(this); else if(id==__uuidof(IThumbnailProvider)) *pp=static_cast<IThumbnailProvider*>(this); else return E_NOINTERFACE; AddRef(); return S_OK; }
    ULONG STDMETHODCALLTYPE AddRef() override {return ++refs;} ULONG STDMETHODCALLTYPE Release() override {auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE Initialize(IStream* s,DWORD) override {if(!s)return E_INVALIDARG;if(stream)return HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED);stream=s;return S_OK;}
    HRESULT STDMETHODCALLTYPE GetThumbnail(UINT cx,HBITMAP* bm,WTS_ALPHATYPE* alpha) override {if(!bm||!alpha)return E_POINTER;*bm=nullptr;*alpha=WTSAT_UNKNOWN;if(!stream)return E_UNEXPECTED;try {Bytes bytes;if(!preview(stream.Get(),bytes))return E_FAIL;HRESULT hr=bitmap(bytes,cx,bm);if(SUCCEEDED(hr))*alpha=WTSAT_ARGB;return hr;}catch(const std::bad_alloc&){return E_OUTOFMEMORY;}catch(...){return E_FAIL;}}
};
class Factory final : public IClassFactory {
    std::atomic<ULONG> refs{1};
public:
    Factory(){++objects;} ~Factory(){--objects;}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** pp) override {if(!pp)return E_POINTER;*pp=nullptr;if(id!=IID_IUnknown&&id!=IID_IClassFactory)return E_NOINTERFACE;*pp=static_cast<IClassFactory*>(this);AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;} ULONG STDMETHODCALLTYPE Release() override{auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer,REFIID id,void** pp) override {if(!pp)return E_POINTER;*pp=nullptr;if(outer)return CLASS_E_NOAGGREGATION;auto obj=new(std::nothrow)Provider;if(!obj)return E_OUTOFMEMORY;auto hr=obj->QueryInterface(id,pp);obj->Release();return hr;}
    HRESULT STDMETHODCALLTYPE LockServer(BOOL lock) override {if(lock)++locks;else --locks;return S_OK;}
};
extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID id,REFIID iid,void** pp){if(!pp)return E_POINTER;*pp=nullptr;if(id!=CLSID_Pgmx)return CLASS_E_CLASSNOTAVAILABLE;auto f=new(std::nothrow)Factory;if(!f)return E_OUTOFMEMORY;auto hr=f->QueryInterface(iid,pp);f->Release();return hr;}
extern "C" HRESULT WINAPI DllCanUnloadNow(){return objects==0&&locks==0?S_OK:S_FALSE;}
