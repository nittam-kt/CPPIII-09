#pragma once

#include "D3DManager.h"

class Cube
{
public:
	void OnEnable();
	void Render();

private:
	ComPtr<ID3D11Buffer> vertexBuffer;
};

