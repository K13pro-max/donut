#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <math.h>
#include <stdio.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "user32.lib")

const char* shaderCode =
"cbuffer Params : register(b0) { float time; float aspect; float2 res; };"
"struct VS_OUT { float4 pos : SV_POSITION; float2 uv : TEXCOORD; };"

"VS_OUT VS(uint id : SV_VertexID) {"
"    VS_OUT o;"
"    o.uv = float2((id << 1) & 2, id & 2);"
"    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);"
"    return o;"
"}"

"static const uint glyphs[32] = {"
"    0x00000004, 0x00002004, 0x00000014, 0x00002000, 0x00000440, 0x00007000,"
"    0x00005400, 0x00001010, 0x00001014, 0x00002220, 0x000022A0, 0x00001510,"
"    0x000701C0, 0x00210804, 0x00221112, 0x00111111, 0x00210842, 0x00210806,"
"    0x00741047, 0x00711117, 0x00744447, 0x00747447, 0x00744747, 0x00771747,"
"    0x0054E550, 0x00747577, 0x00557557, 0x00577755, 0x00775757, 0x00AFABEA,"
"    0x007E97D8, 0x00E957C6"
"};"

"float getGlyphPixel(int idx, int2 p) {"
"    if (p.x < 0 || p.x >= 5 || p.y < 0 || p.y >= 5) return 0.0;"
"    uint bit = (glyphs[clamp(idx, 0, 31)] >> (p.y * 5 + p.x)) & 1u;"
"    return float(bit);"
"}"

"float2x2 rot(float a) { float s = sin(a), c = cos(a); return float2x2(c, -s, s, c); }"

"float sdTorus(float3 p, float2 t) {"
"    float2 q = float2(length(p.xz) - t.x, p.y);"
"    return length(q) - t.y;"
"}"

"float3 transform(float3 p) {"
"    p.yz = mul(p.yz, rot(-0.75 + sin(time * 1.4) * 0.3));"
"    p.xy = mul(p.xy, rot(cos(time * 1.1) * 0.35));"
"    p.xz = mul(p.xz, rot(time * 1.5));"
"    return p;"
"}"

"float mapEyes(float3 lp) {"
"    float3 eyeL = float3(-0.34, 0.44, 0.95);"
"    float3 eyeR = float3( 0.34, 0.44, 0.95);"
"    return min(length(lp - eyeL) - 0.17, length(lp - eyeR) - 0.17);"
"}"


"float map(float3 p) {"
"    float3 lp = transform(p);"
"    return min(sdTorus(lp, float2(1.1, 0.48)), mapEyes(lp));"
"}"

"float3 getNormal(float3 p) {"
"    float2 e = float2(0.001, 0.0);"
"    return normalize(float3("
"        map(p + e.xyy) - map(p - e.xyy),"
"        map(p + e.yxy) - map(p - e.yxy),"
"        map(p + e.yyx) - map(p - e.yyx)"
"    ));"
"}"

"float hash21(float2 p) {"
"    p = frac(p * float2(123.34, 456.21));"
"    p += dot(p, p + 45.32);"
"    return frac(p.x * p.y);"
"}"

"float4 PS(VS_OUT i) : SV_TARGET {"
"    float2 cellSize = float2(8.0, 14.0);"
"    float2 pixelPos = i.uv * res;"
"    float2 cellIdx = floor(pixelPos / cellSize);"
"    float2 localUV = frac(pixelPos / cellSize);"
"    float2 gridRes = floor(res / cellSize);"

"    float2 cellUV = ((cellIdx + 0.5) / gridRes * 2.0 - 1.0) * float2(aspect, -1.0);"
"    float3 ro = float3(0, 0, -3.5);"
"    float3 rd = normalize(float3(cellUV, 1.5));"
"    float t = 0.0;"

"    for(int step = 0; step < 52; step++) {"
"        float d = map(ro + rd * t);"
"        if(d < 0.002 || t > 10.0) break;"
"        t += d;"
"    }"

"    if(t > 10.0) return float4(0.04, 0.04, 0.06, 1.0);"

"    float3 p = ro + rd * t;"
"    float3 n = getNormal(p);"
"    float3 lp = transform(p);"
"    float3 light = normalize(float3(0.4, 0.85, -0.7));"
"    float diff = max(dot(n, light), 0.0);"

"    int charIdx = int(diff * 31.99);"
"    int2 glyphCoord = int2(localUV * float2(6.0, 7.0)) - int2(0, 1);"

"    float3 baseCol;"
"    if (mapEyes(lp) < 0.005) {"
"        float3 pupilL = float3(-0.31, 0.57, 1.01);"
"        float3 pupilR = float3( 0.31, 0.57, 1.01);"
"        if (min(length(lp - pupilL), length(lp - pupilR)) < 0.085) {"
"            baseCol = float3(0.05, 0.05, 0.08);"
"            charIdx = 31;"
"            diff = 0.8;"
"        } else {"
"            baseCol = float3(1.0, 1.0, 1.0);"
"            charIdx = max(charIdx, 24);"
"        }"
"    } else {"
"        float wave = sin(atan2(lp.z, lp.x) * 6.0) * 0.06;"
"        if (lp.y > 0.05 + wave) {"
"            baseCol = float3(1.0, 0.25, 0.65);"
"            if (lp.z < -0.05) {"
"                float2 grid = floor(float2(atan2(lp.z, lp.x) * 18.0, length(lp.xz) * 28.0));"
"                float rnd = hash21(grid);"
"                if (rnd > 0.42) {"
"                    charIdx = max(charIdx, 26);"
"                    if (rnd < 0.54) baseCol = float3(1.0, 0.95, 0.2);"
"                    else if (rnd < 0.66) baseCol = float3(0.2, 0.9, 1.0);"
"                    else if (rnd < 0.78) baseCol = float3(0.3, 1.0, 0.45);"
"                    else if (rnd < 0.90) baseCol = float3(1.0, 1.0, 1.0);"
"                    else baseCol = float3(1.0, 0.45, 0.15);"
"                }"
"            }"
"        } else {"
"            baseCol = float3(0.95, 0.65, 0.25);"
"        }"
"    }"


"    float mask = getGlyphPixel(charIdx, glyphCoord);"
"    float3 finalCol = baseCol * (0.45 + 0.55 * diff) * mask;"
"    return float4(finalCol + float3(0.04, 0.04, 0.06) * (1.0 - mask), 1.0);"
"}";

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int main() {
    HINSTANCE hInst = GetModuleHandle(NULL);
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = "DonutASCII_GPU";
    RegisterClass(&wc);

    RECT rc = {0, 0, 1280, 720};
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindow("DonutASCII_GPU", "Donut ASCII z oczkami - 240 FPS",
                             WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100,
                             rc.right - rc.left, rc.bottom - rc.top, 0, 0, hInst, 0);

    int W = 1280, H = 720;

    DXGI_SWAP_CHAIN_DESC scd = {0};
    scd.BufferCount = 2;
    scd.BufferDesc.Width = W;
    scd.BufferDesc.Height = H;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hwnd;
    scd.SampleDesc.Count = 1;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    IDXGISwapChain* sc = 0;
    ID3D11Device* dev = 0;
    ID3D11DeviceContext* ctx = 0;
    D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0,
                                  D3D11_SDK_VERSION, &scd, &sc, &dev, 0, &ctx);

    ID3D11Texture2D* bb = 0;
    ID3D11RenderTargetView* rtv = 0;
    sc->lpVtbl->GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void**)&bb);
    dev->lpVtbl->CreateRenderTargetView(dev, (ID3D11Resource*)bb, 0, &rtv);
    bb->lpVtbl->Release(bb);

    ID3DBlob *vsBlob = 0, *psBlob = 0, *errBlob = 0;
    if (FAILED(D3DCompile(shaderCode, strlen(shaderCode), 0, 0, 0, "VS", "vs_4_0", 0, 0, &vsBlob, &errBlob))) {
        MessageBoxA(hwnd, (char*)errBlob->lpVtbl->GetBufferPointer(errBlob), "VS Error", MB_OK);
        return 1;
    }
    if (FAILED(D3DCompile(shaderCode, strlen(shaderCode), 0, 0, 0, "PS", "ps_4_0", 0, 0, &psBlob, &errBlob))) {
        MessageBoxA(hwnd, (char*)errBlob->lpVtbl->GetBufferPointer(errBlob), "PS Error", MB_OK);
        return 1;
    }

    ID3D11VertexShader* vs = 0;
    ID3D11PixelShader* ps = 0;
    dev->lpVtbl->CreateVertexShader(dev, vsBlob->lpVtbl->GetBufferPointer(vsBlob), vsBlob->lpVtbl->GetBufferSize(vsBlob), 0, &vs);
    dev->lpVtbl->CreatePixelShader(dev, psBlob->lpVtbl->GetBufferPointer(psBlob), psBlob->lpVtbl->GetBufferSize(psBlob), 0, &ps);

    D3D11_BUFFER_DESC cbd = {16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    ID3D11Buffer* cb = 0;
    dev->lpVtbl->CreateBuffer(dev, &cbd, 0, &cb);

    D3D11_VIEWPORT vp = {0, 0, (float)W, (float)H, 0, 1};
    ctx->lpVtbl->RSSetViewports(ctx, 1, &vp);
    ctx->lpVtbl->VSSetShader(ctx, vs, 0, 0);
    ctx->lpVtbl->PSSetShader(ctx, ps, 0, 0);
    ctx->lpVtbl->IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    struct { float time; float aspect; float resX; float resY; } params;
    ULONGLONG startTime = GetTickCount64();

    MSG msg = {0};
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            params.time = (float)(GetTickCount64() - startTime) / 1000.0f;
            params.aspect = (float)W / (float)H;
            params.resX = (float)W;
            params.resY = (float)H;

            ctx->lpVtbl->OMSetRenderTargets(ctx, 1, &rtv, 0);
            ctx->lpVtbl->UpdateSubresource(ctx, (ID3D11Resource*)cb, 0, 0, &params, 0, 0);
            ctx->lpVtbl->PSSetConstantBuffers(ctx, 0, 1, &cb);

            ctx->lpVtbl->Draw(ctx, 3, 0);
            sc->lpVtbl->Present(sc, 1, 0);
        }
    }
    return 0;
}
