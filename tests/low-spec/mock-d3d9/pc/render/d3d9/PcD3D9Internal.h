#pragma once
#include "pc/render/d3d9/PcD3D9Matrix.h"
IDirect3DDevice9* pcD3D9Device();
bool pcD3D9SetFvf(DWORD);
bool pcD3D9SetVertexStream(IDirect3DVertexBuffer9*, UINT);
bool pcD3D9SetIndexBuffer(IDirect3DIndexBuffer9*);
void pcD3D9InvalidateVertexBindings();

struct PcD3D9PreparedMesh;
void pcD3D9ApplyDrawState(const PcD3D9PreparedMesh&);
