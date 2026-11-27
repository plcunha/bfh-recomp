/* D3D9 interface method tables: name + stdcall argument count ('this' included) */
#ifndef D3D9_TABLES_H
#define D3D9_TABLES_H
typedef struct { const char *name; unsigned char nargs; } Method;

static const Method M_D3D9[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"RegisterSoftwareDevice",2},
 {"GetAdapterCount",1},{"GetAdapterIdentifier",4},{"GetAdapterModeCount",3},
 {"EnumAdapterModes",5},{"GetAdapterDisplayMode",3},{"CheckDeviceType",6},
 {"CheckDeviceFormat",7},{"CheckDeviceMultiSampleType",7},{"CheckDepthStencilMatch",6},
 {"CheckDeviceFormatConversion",5},{"GetDeviceCaps",4},{"GetAdapterMonitor",2},
 {"CreateDevice",7},
};

static const Method M_DEVICE[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"TestCooperativeLevel",1},
 {"GetAvailableTextureMem",1},{"EvictManagedResources",1},{"GetDirect3D",2},
 {"GetDeviceCaps",2},{"GetDisplayMode",3},{"GetCreationParameters",2},
 {"SetCursorProperties",4},{"SetCursorPosition",4},{"ShowCursor",2},
 {"CreateAdditionalSwapChain",3},{"GetSwapChain",3},{"GetNumberOfSwapChains",1},
 {"Reset",2},{"Present",5},{"GetBackBuffer",5},{"GetRasterStatus",3},
 {"SetDialogBoxMode",2},{"SetGammaRamp",4},{"GetGammaRamp",3},
 {"CreateTexture",9},{"CreateVolumeTexture",10},{"CreateCubeTexture",8},
 {"CreateVertexBuffer",7},{"CreateIndexBuffer",7},{"CreateRenderTarget",9},
 {"CreateDepthStencilSurface",9},{"UpdateSurface",5},{"UpdateTexture",3},
 {"GetRenderTargetData",3},{"GetFrontBufferData",3},{"StretchRect",6},
 {"ColorFill",4},{"CreateOffscreenPlainSurface",7},{"SetRenderTarget",3},
 {"GetRenderTarget",3},{"SetDepthStencilSurface",2},{"GetDepthStencilSurface",2},
 {"BeginScene",1},{"EndScene",1},{"Clear",7},{"SetTransform",3},{"GetTransform",3},
 {"MultiplyTransform",3},{"SetViewport",2},{"GetViewport",2},{"SetMaterial",2},
 {"GetMaterial",2},{"SetLight",3},{"GetLight",3},{"LightEnable",3},{"GetLightEnable",3},
 {"SetClipPlane",3},{"GetClipPlane",3},{"SetRenderState",3},{"GetRenderState",3},
 {"CreateStateBlock",3},{"BeginStateBlock",1},{"EndStateBlock",2},
 {"SetClipStatus",2},{"GetClipStatus",2},{"GetTexture",3},{"SetTexture",3},
 {"GetTextureStageState",4},{"SetTextureStageState",4},{"GetSamplerState",4},
 {"SetSamplerState",4},{"ValidateDevice",2},{"SetPaletteEntries",3},
 {"GetPaletteEntries",3},{"SetCurrentTexturePalette",2},{"GetCurrentTexturePalette",2},
 {"SetScissorRect",2},{"GetScissorRect",2},{"SetSoftwareVertexProcessing",2},
 {"GetSoftwareVertexProcessing",1},{"SetNPatchMode",2},{"GetNPatchMode",1},
 {"DrawPrimitive",4},{"DrawIndexedPrimitive",7},{"DrawPrimitiveUP",5},
 {"DrawIndexedPrimitiveUP",9},{"ProcessVertices",7},{"CreateVertexDeclaration",3},
 {"SetVertexDeclaration",2},{"GetVertexDeclaration",2},{"SetFVF",2},{"GetFVF",2},
 {"CreateVertexShader",3},{"SetVertexShader",2},{"GetVertexShader",2},
 {"SetVertexShaderConstantF",4},{"GetVertexShaderConstantF",4},
 {"SetVertexShaderConstantI",4},{"GetVertexShaderConstantI",4},
 {"SetVertexShaderConstantB",4},{"GetVertexShaderConstantB",4},
 {"SetStreamSource",5},{"GetStreamSource",5},{"SetStreamSourceFreq",3},
 {"GetStreamSourceFreq",3},{"SetIndices",2},{"GetIndices",2},
 {"CreatePixelShader",3},{"SetPixelShader",2},{"GetPixelShader",2},
 {"SetPixelShaderConstantF",4},{"GetPixelShaderConstantF",4},
 {"SetPixelShaderConstantI",4},{"GetPixelShaderConstantI",4},
 {"SetPixelShaderConstantB",4},{"GetPixelShaderConstantB",4},
 {"DrawRectPatch",4},{"DrawTriPatch",4},{"DeletePatch",2},{"CreateQuery",3},
};

/* common prefix for the IDirect3DResource9 derivatives */
#define RES_HEAD \
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"GetDevice",2},\
 {"SetPrivateData",5},{"GetPrivateData",4},{"FreePrivateData",2},\
 {"SetPriority",2},{"GetPriority",1},{"PreLoad",1},{"GetType",1}

static const Method M_TEXTURE[] = { RES_HEAD,
 {"SetLOD",2},{"GetLOD",1},{"GetLevelCount",1},{"SetAutoGenFilterType",2},
 {"GetAutoGenFilterType",1},{"GenerateMipSubLevels",1},{"GetLevelDesc",3},
 {"GetSurfaceLevel",3},{"LockRect",5},{"UnlockRect",2},{"AddDirtyRect",2},
};
static const Method M_VBUF[] = { RES_HEAD,
 {"Lock",5},{"Unlock",1},{"GetDesc",2},
};
static const Method M_IBUF[] = { RES_HEAD,
 {"Lock",5},{"Unlock",1},{"GetDesc",2},
};
static const Method M_SURFACE[] = { RES_HEAD,
 {"GetContainer",3},{"GetDesc",2},{"LockRect",4},{"UnlockRect",1},
 {"GetDC",2},{"ReleaseDC",2},
};
/* --- small interfaces: each has its own vtable layout --- */
static const Method M_VSHADER[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"GetDevice",2},{"GetFunction",3},
};
static const Method M_VDECL[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"GetDevice",2},{"GetDeclaration",3},
};
static const Method M_STATEBLOCK[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"GetDevice",2},{"Capture",1},{"Apply",1},
};
static const Method M_SWAPCHAIN[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"Present",6},{"GetFrontBufferData",2},
 {"GetBackBuffer",4},{"GetRasterStatus",2},{"GetDisplayMode",2},{"GetDevice",2},
 {"GetPresentParameters",2},
};
static const Method M_QUERY[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"GetDevice",2},{"GetType",1},
 {"GetDataSize",1},{"Issue",2},{"GetData",4},
};
/* ID3DXBuffer (d3dx9_29): the object D3DXAssembleShader/CreateBuffer hand back.
 * IUnknown at 0/4/8, then GetBufferPointer@0xc and GetBufferSize@0x10 - the
 * renderer calls slot 0xc right after assembling a shader and feeds the result
 * to IDirect3DDevice9::CreateVertexShader/CreatePixelShader. */
static const Method M_D3DXBUF[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"GetBufferPointer",1},{"GetBufferSize",1},
};
/* ID3DXLine (d3dx9_29): the object D3DXCreateLine hands the renderer.
 *
 * The slot order is READ from the DLL, not guessed: D3DXCreateLine (RVA
 * 0x2a4d9) allocates 0x60 bytes, its constructor (0x435801) writes the table
 * at RVA 0x1890, and that table has 20 entries:
 *
 *   0x00 QueryInterface   0x04 AddRef        0x08 Release
 *   0x0c GetDevice        0x10 Begin         0x14 Draw        0x18 DrawTransform
 *   0x1c SetPattern       0x20 GetPattern    0x24 SetPatternScale
 *   0x28 GetPatternScale  0x2c SetWidth      0x30 GetWidth
 *   0x34 SetAntialias     0x38 GetAntialias  0x3c SetGLLines   0x40 GetGLLines
 *   0x44 OnLostDevice     0x48 OnResetDevice 0x4c the private helper (ret 4)
 *
 * RendDX9's renderer init (0x7018b1e9) is the caller that matters: right after
 * D3DXCreateLine(device, &this+0x5c) it does `call [[this+0x5c]]->0x34` and
 * `call [[this+0x5c]]->0x3c` with TRUE, i.e. SetAntialias and SetGLLines.  With
 * no object there those two calls went to heap garbage, the dispatcher popped
 * only their return addresses (+0x10 of esp) and the SEH epilogue restored a
 * zeroed esi -- killing MainMenuLogic::init.  The counts are the stdcall ones
 * INCLUDING `this`, like every other table here. */
static const Method M_D3DXLINE[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"GetDevice",2},{"Begin",1},{"Draw",4},{"DrawTransform",5},
 {"SetPattern",2},{"GetPattern",1},{"SetPatternScale",2},{"GetPatternScale",1},
 {"SetWidth",2},{"GetWidth",1},{"SetAntialias",2},{"GetAntialias",1},
 {"SetGLLines",2},{"GetGLLines",1},{"OnLostDevice",1},{"OnResetDevice",1},
 {"m19",1},
};
/* ---------------------------------------------------------------------------
 * ID3DXFont (d3dx9_29) -- the object D3DXCreateFontA hands the renderer.
 *
 * The layout and EVERY argument count below are MEASURED, not guessed: the
 * real object's constructor (d3dx9_29.dll 0x42e435, called from
 * D3DXCreateFontA's alloc path 0x42a361) writes the vtable pointer 0x401650,
 * and that table holds EXACTLY 18 code pointers followed by string data
 * ("ScreenToSprite...").  Each of the 18 bodies ends in `ret N`, which gives
 * the stdcall count directly (this included, like every table in this file):
 *
 *   slot 0  QueryInterface    ret 0xc   (3)
 *        1  AddRef            ret 0x4   (1)
 *        2  Release           ret 0x4   (1)
 *        3  GetDevice         ret 0x8   (2)   <- 0x42a361: stores [this+8]
 *        4  GetDescA          ret 0x8   (2)
 *        5  GetDescW          ret 0x8   (2)
 *        6  GetTextMetricsA   ret 0x8   (2)
 *        7  GetTextMetricsW   ret 0x8   (2)
 *        8  GetDC             ret 0x4   (1)
 *        9  GetGlyphData      ret 0x14  (5)
 *       10  PreloadCharacters ret 0xc   (3)
 *       11  PreloadGlyphs     ret 0xc   (3)
 *       12  PreloadTextA      ret 0xc   (3)
 *       13  PreloadTextW      ret 0xc   (3)
 *       14  DrawTextA         ret 0x1c  (7)
 *       15  DrawTextW         ret 0x1c  (7)
 *       16  OnLostDevice      ret 0x4   (1)
 *       17  OnResetDevice     ret 0x4   (1)
 * ------------------------------------------------------------------------- */
static const Method M_D3DXFONT[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"GetDevice",2},{"GetDescA",2},{"GetDescW",2},
 {"GetTextMetricsA",2},{"GetTextMetricsW",2},{"GetDC",1},
 {"GetGlyphData",5},{"PreloadCharacters",3},{"PreloadGlyphs",3},
 {"PreloadTextA",3},{"PreloadTextW",3},{"DrawTextA",7},{"DrawTextW",7},
 {"OnLostDevice",1},{"OnResetDevice",1},
};

/* ---------------------------------------------------------------------------
 * ID3DXMesh (d3dx9_29, card t_7ed88b2a) -- the object D3DXCreateBox/Sphere/
 * Cylinder hand back and RendDX9 clones before it binds the world geometry.
 *
 * The table is READ from the DLL, not guessed.  The mesh constructor
 * (0x458a7e for 16-bit indices, 0x458f8f for 32-bit) writes the vtable
 * 0x405950, and that table holds EXACTLY 30 code pointers (slot 30 of the
 * array is the QueryInterface of the NEXT class, 0x405950+0x78).  Each body
 * ends in `ret N`, which gives the stdcall count directly (this included,
 * like every table in this file):
 *
 *   slot 0  QueryInterface          0x44e4c3  ret 0xc   (3)
 *        1  AddRef                  0x44e000  ret 0x4   (1)
 *        2  Release                 0x4589ec  ret 0x4   (1)
 *        3  DrawSubset              0x452bca  ret 0x8   (2)  SetVertexDeclaration+
 *                                                            SetStreamSource+SetIndices+
 *                                                            DrawIndexedPrimitive on [this+0x230]
 *        4  GetNumFaces             0x44e0ad  ret 0x4   (1)
 *        5  GetNumVertices          0x44e0c4  ret 0x4   (1)
 *        6  GetFVF                  0x44e53e  ret 0x4   (1)
 *        7  GetDeclaration          0x44e0db  ret 0x8   (2)
 *        8  GetNumBytesPerVertex    0x44e107  ret 0x4   (1)
 *        9  GetOptions              0x44e11e  ret 0x4   (1)
 *       10  GetDevice               0x44e430  ret 0x8   (2)
 *       11  CloneMeshFVF            0x4539f9  ret 0x14  (5)
 *       12  CloneMesh               0x45e8e9  ret 0x14  (5)
 *       13  GetVertexBuffer         0x44e135  ret 0x8   (2)
 *       14  GetIndexBuffer          0x44e552  ret 0x8   (2)
 *       15  LockVertexBuffer        0x44e467  ret 0xc   (3)
 *       16  UnlockVertexBuffer      0x44e02c  ret 0x4   (1)
 *       17  LockIndexBuffer         0x44e495  ret 0xc   (3)
 *       18  UnlockIndexBuffer       0x44e049  ret 0x4   (1)
 *       19  m19                     0x44e584  ret 0xc   (3)
 *       20  m20                     0x45f00f  ret 0xc   (3)
 *       21  m21                     0x458c8c  ret 0xc   (3)
 *       22  m22                     0x45f0fb  ret 0xc   (3)
 *       23  m23                     0x44e5d5  ret 0x8   (2)
 *       24  m24 (LockAttributeBuffer) 0x44e066 ret 0xc (3)
 *       25  m25 (UnlockAttributeBuffer) 0x5a9f9d ret 0x4 (1)  (xor eax,eax)
 *       26  Optimize               0x465474  ret 0x1c  (7)
 *       27  OptimizeInplace        0x46562c  ret 0x18  (6)
 *       28  m28 (SetAttributeTable) 0x44e167 ret 0xc  (3)
 *       29  m29                    0x4533da  ret 0x4   (1)
 *
 * RendDX9's mesh setup (0x1011a906 of the lifted DLL) is what pins the ones
 * that matter: it calls D3DXCreateSphere/Cylinder/Box, then slot 0x2c (11 =
 * CloneMeshFVF) with (0x660, 2, device, &clone), then slot 0x34 (13 =
 * GetVertexBuffer) and 0x38 (14 = GetIndexBuffer) on the clone, keeps ONLY
 * the VB/IB and the counts (slots 0x14/0x10), and releases every mesh.  So
 * the VBs and IBs handed out here ARE the world geometry the renderer binds.
 * ------------------------------------------------------------------------- */
static const Method M_D3DXMESH[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"DrawSubset",2},{"GetNumFaces",1},{"GetNumVertices",1},{"GetFVF",1},
 {"GetDeclaration",2},{"GetNumBytesPerVertex",1},{"GetOptions",1},{"GetDevice",2},
 {"CloneMeshFVF",5},{"CloneMesh",5},{"GetVertexBuffer",2},{"GetIndexBuffer",2},
 {"LockVertexBuffer",3},{"UnlockVertexBuffer",1},{"LockIndexBuffer",3},{"UnlockIndexBuffer",1},
 {"m19",3},{"m20",3},{"m21",3},{"m22",3},{"m23",2},
 {"LockAttributeBuffer",3},{"UnlockAttributeBuffer",1},
 {"Optimize",7},{"OptimizeInplace",6},{"SetAttributeTable",3},{"m29",1},
};

/* ---------------------------------------------------------------------------
 * ID3DXBaseEffect / ID3DXEffect / ID3DXEffectCompiler / ID3DXEffectPool
 * (d3dx9_29, what RendDX9.dll compiles its .fx with).
 *
 * The slot order is NOT guessed: the vtable the real d3dx9_29.dll installs on
 * an effect object (0x413eb0, written by its constructor at 0x4f9f7c) has
 * exactly 79 entries - IUnknown(3) + ID3DXBaseEffect(54) + ID3DXEffect(22) -
 * and D3DXCreateEffectEx calls the compiler's CompileEffect as `call
 * [ecx+0xec]` with three arguments = slot 59 = 3+54+2, which pins
 * ID3DXBaseEffect at 54 (so there is GetPixelShader/GetVertexShader but no
 * SetPixelShader/SetVertexShader).  The counts are the stdcall argument
 * counts INCLUDING `this`, like every other table in this file.
 *
 *   slots 57.. on ID3DXEffect:  GetPool 57 SetTechnique 58 GetCurrentTechnique 59
 *   ValidateTechnique 60 FindNextValidTechnique 61 IsParameterUsed 62 Begin 63
 *   BeginPass 64 CommitChanges 65 EndPass 66 End 67 GetDevice 68 OnLostDevice 69
 *   OnResetDevice 70 SetStateManager 71 GetStateManager 72 BeginParameterBlock 73
 *   EndParameterBlock 74 ApplyParameterBlock 75 DeleteParameterBlock 76
 *   CloneEffect 77 SetRawValue 78
 * ------------------------------------------------------------------------- */
#define FX_BASE_HEAD \
 {"QueryInterface",3},{"AddRef",1},{"Release",1}, \
 {"GetDesc",2},{"GetParameterDesc",3},{"GetTechniqueDesc",3},{"GetPassDesc",3}, \
 {"GetFunctionDesc",3}, \
 {"GetParameter",3},{"GetParameterByName",3},{"GetParameterBySemantic",3}, \
 {"GetParameterElement",3}, \
 {"GetTechnique",2},{"GetTechniqueByName",2},{"GetPass",3},{"GetPassByName",3}, \
 {"GetFunction",2},{"GetFunctionByName",2}, \
 {"GetAnnotation",3},{"GetAnnotationByName",3}, \
 {"SetValue",4},{"GetValue",4}, \
 {"SetBool",3},{"GetBool",3},{"SetBoolArray",4},{"GetBoolArray",4}, \
 {"SetInt",3},{"GetInt",3},{"SetIntArray",4},{"GetIntArray",4}, \
 {"SetFloat",3},{"GetFloat",3},{"SetFloatArray",4},{"GetFloatArray",4}, \
 {"SetVector",3},{"GetVector",3},{"SetVectorArray",4},{"GetVectorArray",4}, \
 {"SetMatrix",3},{"GetMatrix",3},{"SetMatrixArray",4},{"GetMatrixArray",4}, \
 {"SetMatrixPointerArray",4},{"GetMatrixPointerArray",4}, \
 {"SetMatrixTranspose",3},{"GetMatrixTranspose",3}, \
 {"SetMatrixTransposeArray",4},{"GetMatrixTransposeArray",4}, \
 {"SetMatrixTransposePointerArray",4},{"GetMatrixTransposePointerArray",4}, \
 {"SetString",3},{"GetString",3}, \
 {"SetTexture",3},{"GetTexture",3}, \
 {"GetPixelShader",3},{"GetVertexShader",3}, \
 {"SetArrayRange",4}
#define FX_EFFECT_TAIL \
 {"GetPool",2},{"SetTechnique",2},{"GetCurrentTechnique",1}, \
 {"ValidateTechnique",2},{"FindNextValidTechnique",3},{"IsParameterUsed",3}, \
 {"Begin",3},{"BeginPass",2},{"CommitChanges",1},{"EndPass",1},{"End",1}, \
 {"GetDevice",2},{"OnLostDevice",1},{"OnResetDevice",1}, \
 {"SetStateManager",2},{"GetStateManager",2}, \
 {"BeginParameterBlock",1},{"EndParameterBlock",1}, \
 {"ApplyParameterBlock",2},{"DeleteParameterBlock",2}, \
 {"CloneEffect",3},{"SetRawValue",5}
/* 79 slots: the object RendDX9 gets from D3DXCreateEffect. */
static const Method M_D3DXEFFECT[] = { FX_BASE_HEAD, FX_EFFECT_TAIL };
/* 61 slots: base + SetLiteral 57, GetLiteral 58, CompileEffect 59,
 * CompileShader 60. */
static const Method M_D3DXEFFCOMP[] = {
 FX_BASE_HEAD,
 {"SetLiteral",3},{"GetLiteral",3},{"CompileEffect",4},{"CompileShader",7},
};
/* ID3DXEffectPool: a shared-parameter store, IUnknown only. */
static const Method M_EFFPOOL[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
};
/* wide empty vtable for simple/unknown objects (prevents unresolvable calls) */
static const Method M_SIMPLE[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},{"GetDevice",2},
 {"GetFunction",3},{"GetDeclaration",3},
 {"m6",1},{"m7",1},{"m8",1},{"m9",1},{"m10",1},{"m11",1},{"m12",1},{"m13",1},
 {"m14",1},{"m15",1},
};
/* --- DirectInput8 --- */
static const Method M_DI8[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"CreateDevice",4},{"EnumDevices",5},{"GetDeviceStatus",2},{"RunControlPanel",3},
 {"Initialize",3},{"FindDevice",4},{"EnumDevicesBySemantics",6},{"ConfigureDevices",5},
};
static const Method M_DIDEV[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"GetCapabilities",2},{"EnumObjects",4},{"GetProperty",3},{"SetProperty",3},
 {"Acquire",1},{"Unacquire",1},{"GetDeviceState",3},{"GetDeviceData",5},
 {"SetDataFormat",2},{"SetEventNotification",2},{"SetCooperativeLevel",3},
 {"GetObjectInfo",4},{"GetDeviceInfo",2},{"RunControlPanel",3},{"Initialize",4},
 {"CreateEffect",5},{"EnumEffects",4},{"GetEffectInfo",3},{"GetForceFeedbackState",2},
 {"SendForceFeedbackCommand",2},{"EnumCreatedEffectObjects",4},{"Escape",2},{"Poll",1},
 {"SendDeviceData",5},{"EnumEffectsInFile",5},{"WriteEffectToFile",5},
 {"BuildActionMap",4},{"SetActionMap",4},{"GetImageInfo",2},
};
/* the pad's force-feedback effects (dinput_pad.c) */
static const Method M_DIEFF[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"Initialize",4},{"GetEffectGuid",2},{"GetParameters",3},{"SetParameters",3},
 {"Start",3},{"Stop",1},{"GetEffectStatus",2},{"Download",1},{"Unload",1},{"Escape",2},
};
/* --- DirectSound --- */
static const Method M_DS[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"CreateSoundBuffer",4},{"GetCaps",2},{"DuplicateSoundBuffer",3},
 {"SetCooperativeLevel",3},{"Compact",1},{"GetSpeakerConfig",2},
 {"SetSpeakerConfig",2},{"Initialize",2},
};
static const Method M_DSBUF[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"GetCaps",2},{"GetCurrentPosition",3},{"GetFormat",4},{"GetVolume",2},
 {"GetPan",2},{"GetFrequency",2},{"GetStatus",2},{"Initialize",3},
 {"Lock",8},{"Play",4},{"SetCurrentPosition",2},{"SetFormat",2},
 {"SetVolume",2},{"SetPan",2},{"SetFrequency",2},{"Stop",1},{"Unlock",5},{"Restore",1},
};
/* --- BFH renderer services (F2) -------------------------------------------
 * renddx9.dll does not talk to D3D9 first: initDll() receives a service
 * locator from the exe and asks it for named singletons
 * (SettingsRepostitory, MainConsole, FileManager, ...) through vtable slot
 * 18 (0x48).  A stub object answers every other slot with 0 so the lifted
 * code can run far enough to build its device; the real singletons are the
 * exe's job (not lifted yet). */
#define STUB_METHODS \
 {"s0",1},{"s1",1},{"s2",1},{"s3",1},{"s4",1},{"s5",1},{"s6",1},{"s7",1}, \
 {"s8",1},{"s9",1},{"s10",1},{"s11",1},{"s12",1},{"s13",1},{"s14",1},{"s15",1}, \
 {"s16",1},{"s17",1},{"s18",1},{"s19",1},{"s20",1},{"s21",1},{"s22",1},{"s23",1}, \
 {"s24",1},{"s25",1},{"s26",1},{"s27",1},{"s28",1},{"s29",1},{"s30",1},{"s31",1}, \
 {"s32",1},{"s33",1},{"s34",1},{"s35",1},{"s36",1},{"s37",1},{"s38",1},{"s39",1}, \
 {"s40",1},{"s41",1},{"s42",1},{"s43",1},{"s44",1},{"s45",1},{"s46",1},{"s47",1}, \
 {"s48",1},{"s49",1},{"s50",1},{"s51",1},{"s52",1},{"s53",1},{"s54",1},{"s55",1}, \
 {"s56",1},{"s57",1},{"s58",1},{"s59",1},{"s60",1},{"s61",1},{"s62",1},{"s63",1}
static const Method M_STUB[] = { STUB_METHODS };
/* The locator: slot 18 is GetService(const std::string&) -> object.
 * GetService is the ONE method here that is not called through the vtable
 * pointer: the renderer does
 *     lea  ecx,[ebp-0x1c]          ; the temp std::string
 *     push ecx                     ; ONE stack argument
 *     mov  eax,[locator]           ; vtable ('this' stays in ECX)
 *     call [eax+0x48]
 * so exactly 4 bytes are popped.  Declaring it with 3 (as QueryInterface has)
 * made com_call leave 8 bytes per call in the guest stack: esp walked up into
 * the caller's frame and progressively overwrote the temp string itself --
 * measured with BFH_SVCLOG=1 (the clobbered dword climbs a0+4, a0+8, ... and
 * carries the pushed argument / the return address), which is why the service
 * name used to arrive empty/garbage. */
static const Method M_SVC[] = {
 {"QueryInterface",3},{"AddRef",1},{"Release",1},
 {"q3",1},{"q4",1},{"q5",1},{"q6",1},{"q7",1},{"q8",1},{"q9",1},
 {"q10",1},{"q11",1},{"q12",1},{"q13",1},{"q14",1},{"q15",1},{"q16",1},{"q17",1},
 {"GetService",1},
};
/* --- DxDiag (F2) ----------------------------------------------------------
 * The renderer refuses to create a device unless the machine reports DirectX
 * 9.0c: it CoCreateInstance's CLSID_DxDiagProvider and reads
 *   DxDiag_SystemInfo -> { dwDirectXVersionMajor, dwDirectXVersionMinor,
 *                          szDirectXVersionLetter }
 *   DxDiag_DisplayDevices.0 -> { szDisplayMemoryEnglish }
 * In this runtime the D3D9 implementation IS the runtime (com.c declares
 * vs_3_0/ps_3_0), so the version it reports is the one it implements: 9.0c.
 * The slot numbers below are the ones the lifted renderer calls: provider
 * 0x0C/0x10, container 0x14 (child container, raw out pointer) and 0x20
 * (property, VARIANT). */
#define DXDIAG_PROV \
 {"QueryInterface",3},{"AddRef",1},{"Release",1}, \
 {"Initialize",2},{"GetRootContainer",2},{"m5",1},{"m6",1},{"m7",1}, \
 {"m8",1},{"m9",1},{"m10",1},{"m11",1},{"m12",1},{"m13",1},{"m14",1},{"m15",1}
#define DXDIAG_CONT \
 {"QueryInterface",3},{"AddRef",1},{"Release",1}, \
 {"GetNumberOfChildContainers",2},{"m4",1},{"GetChildContainer",3},{"m6",1},{"m7",1}, \
 {"GetProp",3},{"m9",1},{"m10",1},{"m11",1}, \
 {"m12",1},{"m13",1},{"m14",1},{"m15",1}
static const Method M_DXDIAG[]  = { DXDIAG_PROV };   /* the provider      */
static const Method M_DXDIAGC[] = { DXDIAG_CONT };   /* a child container */
#endif
